/**
 * Created by: artDev
 * Copyright (c) 2025 artDev, SerpentSpirale, CADIndie.
 * For use under LGPL-3.0
 */

#include <proc.h>
#include <egl.h>
#include "basevertex.h"
#include "multidraw_log.h"
#include <limits.h>
#include <stdint.h>

void glMultiDrawArrays(GLenum mode, GLint *first, GLsizei *count, GLsizei primcount)
{
    if (!current_context || primcount <= 0) return;
    if (current_context->native_multidraw) {
        LTW_LOG_DRAW(LTW_ARRAYS_NATIVE, "Arrays", "native", "EXT");
        es3_functions.glMultiDrawArraysEXT(mode, first, count, primcount);
        return;
    }
    GLsizei i = 0;
    while (i < primcount && count[i] <= 0) ++i;
    if (i == primcount) return;
    LTW_LOG_DRAW(LTW_ARRAYS_DIRECT, "Arrays", "direct", "ordinary-call");
    for (; i < primcount; ++i)
        if (count[i] > 0) es3_functions.glDrawArrays(mode, first[i], count[i]);
}

void glMultiDrawElements(GLenum mode, GLsizei *count, GLenum type,
                         const void * const *indices, GLsizei primcount)
{
    if (!current_context || primcount <= 0) return;
    if (current_context->native_multidraw) {
        LTW_LOG_DRAW(LTW_ELEMENTS_NATIVE, "Elements", "native", "EXT");
        es3_functions.glMultiDrawElementsEXT(mode, count, type, indices, primcount);
        return;
    }

    const GLint typebytes = type_bytes(type);
    if (typebytes <= 0) return;
    GLsizei total = 0;
    for (GLsizei i = 0; i < primcount; ++i) {
        if (count[i] < 0 || count[i] > INT_MAX - total) return;
        total += count[i];
    }
    if (total == 0 || (uintmax_t)total > (uintmax_t)PTRDIFF_MAX / (unsigned)typebytes)
        return;

    GLint elementbuffer;
    es3_functions.glGetIntegerv(GL_ELEMENT_ARRAY_BUFFER_BINDING, &elementbuffer);

    // Validate byte offsets before modifying driver state.
    if (elementbuffer != 0) {
        for (GLsizei i = 0; i < primcount; ++i) {
            if (!count[i]) continue;
            uintmax_t bytes = (uintmax_t)count[i] * (unsigned)typebytes;
            if ((uintmax_t)(uintptr_t)indices[i] > (uintmax_t)PTRDIFF_MAX - bytes) return;
        }
    }
    // Prefer the application's existing index buffer. This avoids allocating
    // or copying scratch storage, while preserving each draw's primitive
    // assembly and restart boundaries. Staging remains an A/B alternative.
    if (elementbuffer != 0 && (current_context->direct_multidraw ||
        (current_context->optimized_multidraw && primcount == 1))) {
        if (current_context->direct_multidraw)
            LTW_LOG_DRAW(LTW_ELEMENTS_DIRECT, "Elements", "direct", "bound-EBO");
        else
            LTW_LOG_DRAW(LTW_ELEMENTS_SINGLE, "Elements", "direct", "single-draw");
        for (GLsizei i = 0; i < primcount; ++i)
            if (count[i] > 0) es3_functions.glDrawElements(mode, count[i], type, indices[i]);
        return;
    }

    if (elementbuffer)
        LTW_LOG_DRAW(LTW_ELEMENTS_STAGED, "Elements", "staging", "buffer-copy");
    else
        LTW_LOG_DRAW(LTW_ELEMENTS_CLIENT, "Elements", "staging", "no-EBO");
    GLint previous_copy_buffer;
    es3_functions.glGetIntegerv(GL_COPY_WRITE_BUFFER_BINDING, &previous_copy_buffer);
    es3_functions.glBindBuffer(GL_COPY_WRITE_BUFFER, current_context->multidraw_element_buffer);
    es3_functions.glBufferData(GL_COPY_WRITE_BUFFER, (GLsizeiptr)total * typebytes, NULL, GL_STREAM_DRAW);

    GLsizeiptr offset = 0;
    for (GLsizei i = 0; i < primcount;) {
        if (count[i] == 0) { ++i; continue; }
        GLsizeiptr bytes = (GLsizeiptr)count[i] * typebytes;
        GLsizei next = i + 1;
        if (elementbuffer != 0) {
            // Consecutive ranges can be copied together when the optimized
            // staging path is used; the byte order is unchanged.
            if (current_context->optimized_multidraw) {
                uintptr_t start = (uintptr_t)indices[i];
                while (next < primcount) {
                    if (!count[next]) { ++next; continue; }
                    if ((uintmax_t)start + (uintmax_t)bytes > (uintmax_t)PTRDIFF_MAX ||
                        (uintptr_t)indices[next] != start + (uintptr_t)bytes) break;
                    bytes += (GLsizeiptr)count[next] * typebytes;
                    ++next;
                }
            }
            es3_functions.glCopyBufferSubData(GL_ELEMENT_ARRAY_BUFFER, GL_COPY_WRITE_BUFFER,
                                               (GLintptr)(uintptr_t)indices[i], offset, bytes);
        } else {
            es3_functions.glBufferSubData(GL_COPY_WRITE_BUFFER, offset, bytes, indices[i]);
        }
        offset += bytes;
        i = next;
    }
    es3_functions.glBindBuffer(GL_ELEMENT_ARRAY_BUFFER, current_context->multidraw_element_buffer);
    // Copy ranges may be coalesced, but draws must not be: joining index
    // streams changes strip/fan connectivity and incomplete primitives.
    GLsizeiptr draw_offset = 0;
    for (GLsizei i = 0; i < primcount; ++i) {
        if (!count[i]) continue;
        es3_functions.glDrawElements(mode, count[i], type,
                                     (const void *)(uintptr_t)draw_offset);
        draw_offset += (GLsizeiptr)count[i] * typebytes;
    }
    // Always restore BOTH bindings, including an original zero EBO.
    es3_functions.glBindBuffer(GL_ELEMENT_ARRAY_BUFFER, (GLuint)elementbuffer);
    es3_functions.glBindBuffer(GL_COPY_WRITE_BUFFER, (GLuint)previous_copy_buffer);
}

void glMultiDrawElementsIndirect(GLenum mode, GLenum type, const void *indirect, GLsizei drawcount, GLsizei stride){
    if(!current_context) return;
    if(current_context->native_indirect_supported) {
        if (drawcount > 0) LTW_LOG_DRAW(LTW_ELEMENTS_MDI, "ElementsIndirect", "indirect", "EXT");
        es3_functions.glMultiDrawElementsIndirectEXT(mode, type, indirect, drawcount, stride);
    } else if (drawcount > 0) {
        LTW_LOG_DRAW(LTW_ELEMENTS_SKIPPED, "ElementsIndirect", "skipped", "unsupported-MDI");
    }
    // TODO: handle MDI emulation if needed
}

void glMultiDrawArraysIndirect(GLenum mode, const void *indirect, GLsizei drawcount, GLsizei stride) {
    if(!current_context) return;
    if(current_context->native_indirect_supported) {
        if (drawcount > 0) LTW_LOG_DRAW(LTW_ARRAYS_MDI, "ArraysIndirect", "indirect", "EXT");
        es3_functions.glMultiDrawArraysIndirectEXT(mode, indirect, drawcount, stride);
    } else if (drawcount > 0) {
        LTW_LOG_DRAW(LTW_ARRAYS_SKIPPED, "ArraysIndirect", "skipped", "unsupported-MDI");
    }
}
