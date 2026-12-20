#ifndef TEST_PROC_H
#define TEST_PROC_H
#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>
typedef unsigned GLenum;
typedef unsigned GLuint;
typedef int GLint;
typedef int GLsizei;
typedef ptrdiff_t GLintptr;
typedef ptrdiff_t GLsizeiptr;
#define GL_ELEMENT_ARRAY_BUFFER_BINDING 0x8895
#define GL_COPY_WRITE_BUFFER_BINDING 0x8F37
#define GL_ELEMENT_ARRAY_BUFFER 0x8893
#define GL_COPY_WRITE_BUFFER 0x8F37
#define GL_STREAM_DRAW 0x88E0
#define GL_TRIANGLES 4
#define GL_UNSIGNED_SHORT 0x1403
typedef struct {
    void (*glMultiDrawArraysEXT)(GLenum,const GLint*,const GLsizei*,GLsizei);
    void (*glMultiDrawElementsEXT)(GLenum,const GLsizei*,GLenum,const void*const*,GLsizei);
    void (*glDrawArrays)(GLenum,GLint,GLsizei);
    void (*glDrawElements)(GLenum,GLsizei,GLenum,const void*);
    void (*glGetIntegerv)(GLenum,GLint*);
    void (*glBindBuffer)(GLenum,GLuint);
    void (*glBufferData)(GLenum,GLsizeiptr,const void*,GLenum);
    void (*glCopyBufferSubData)(GLenum,GLenum,GLintptr,GLintptr,GLsizeiptr);
    void (*glBufferSubData)(GLenum,GLintptr,GLsizeiptr,const void*);
    void (*glMultiDrawElementsIndirectEXT)(GLenum,GLenum,const void*,GLsizei,GLsizei);
    void (*glMultiDrawArraysIndirectEXT)(GLenum,const void*,GLsizei,GLsizei);
} es3_functions_t;
extern es3_functions_t es3_functions;
#endif
