/* SPDX-License-Identifier: LGPL-3.0-or-later */
#include <assert.h>
#include <limits.h>
#include <stdio.h>
#include <string.h>
#include "proc.h"
#include "egl.h"
#include "multidraw_log.h"

void glMultiDrawArrays(GLenum,GLint*,GLsizei*,GLsizei);
void glMultiDrawElements(GLenum,GLsizei*,GLenum,const void*const*,GLsizei);
void glMultiDrawElementsIndirect(GLenum,GLenum,const void*,GLsizei,GLsizei);
void glMultiDrawArraysIndirect(GLenum,const void*,GLsizei,GLsizei);
GLint type_bytes(GLenum type) { return type == GL_UNSIGNED_SHORT ? 2 : -1; }
static context_t ctx;
context_t *current_context = &ctx;
static GLuint ebo, copy_binding;
static int native_arrays, native_elements, draw_arrays, draws, allocs, copies, uploads, indirect_calls, queries;
static GLsizeiptr alloc_size, copy_size[8];
static GLintptr copy_src[8], copy_dst[8];
static GLsizei last_count;
static const void* last_indices;
static GLsizei draw_counts[8];
static uintptr_t draw_offsets[8];
static GLenum draw_modes[8];

static void native_a(GLenum m,const GLint*f,const GLsizei*c,GLsizei n) {
    (void)m;(void)f;(void)c;(void)n;++native_arrays;
}
static void native_e(GLenum m,const GLsizei*c,GLenum t,const void*const*i,GLsizei n) {
    (void)m;(void)c;(void)t;(void)i;(void)n;++native_elements;
}
static void draw_a(GLenum m,GLint f,GLsizei n) {
    (void)m;(void)f;(void)n;++draw_arrays;
}
static void draw_e(GLenum m,GLsizei n,GLenum t,const void*i) {
    (void)t;assert(draws<8);
    draw_modes[draws]=m;draw_counts[draws]=n;draw_offsets[draws]=(uintptr_t)i;
    ++draws;last_count=n;last_indices=i;
}
static void native_ind_e(GLenum m, GLenum type, const void *offset, GLsizei count, GLsizei stride) {
    (void)m;(void)type;(void)offset;(void)count;(void)stride;++indirect_calls;
}
static void native_ind_a(GLenum m, const void *offset, GLsizei count, GLsizei stride) {
    (void)m;(void)offset;(void)count;(void)stride;++indirect_calls;
}
static void get(GLenum p,GLint *v) {
    ++queries;
    *v=(GLint)(p==GL_ELEMENT_ARRAY_BUFFER_BINDING?ebo:copy_binding);
}
static void bind(GLenum t,GLuint b) {
    if(t==GL_ELEMENT_ARRAY_BUFFER) ebo=b;
    else {assert(t==GL_COPY_WRITE_BUFFER);copy_binding=b;}
}
static void allocate(GLenum t,GLsizeiptr n,const void*p,GLenum u) {
    (void)p;(void)u;assert(t==GL_COPY_WRITE_BUFFER);++allocs;alloc_size=n;
}
static void copy(GLenum r,GLenum w,GLintptr s,GLintptr d,GLsizeiptr n) {
    assert(r==GL_ELEMENT_ARRAY_BUFFER&&w==GL_COPY_WRITE_BUFFER&&copies<8);
    copy_src[copies]=s;copy_dst[copies]=d;copy_size[copies++]=n;
}
static void upload(GLenum t,GLintptr d,GLsizeiptr n,const void*p) {
    (void)d;(void)n;(void)p;assert(t==GL_COPY_WRITE_BUFFER);++uploads;
}
es3_functions_t es3_functions = {
    .glMultiDrawArraysEXT=native_a,.glMultiDrawElementsEXT=native_e,
    .glDrawArrays=draw_a,.glDrawElements=draw_e,.glGetIntegerv=get,
    .glBindBuffer=bind,.glBufferData=allocate,.glCopyBufferSubData=copy,
    .glBufferSubData=upload,
    .glMultiDrawElementsIndirectEXT=native_ind_e,.glMultiDrawArraysIndirectEXT=native_ind_a
};
static void reset(void) {
    memset(&ctx,0,sizeof(ctx));ctx.optimized_multidraw=true;ctx.multidraw_element_buffer=99;
    current_context=&ctx;ebo=7;copy_binding=12;
    native_arrays=native_elements=draw_arrays=draws=allocs=copies=uploads=indirect_calls=queries=0;
    alloc_size=0;last_count=0;last_indices=NULL;
}
int main(void) {
    assert(ltw_has_extension("GL_A GL_EXT_multi_draw_arrays GL_B","GL_EXT_multi_draw_arrays"));
    assert(ltw_has_extension("GL_EXT_multi_draw_arrays","GL_EXT_multi_draw_arrays"));
    assert(!ltw_has_extension("GL_EXT_multi_draw_arrays_extra","GL_EXT_multi_draw_arrays"));
    assert(!ltw_has_extension("XGL_EXT_multi_draw_arrays","GL_EXT_multi_draw_arrays"));
    assert(!ltw_has_extension(NULL,"GL_EXT_multi_draw_arrays"));
    ltw_multidraw_policy p;
    p=ltw_select_multidraw(NULL,true,true,true,true,true);
    assert(p.mode==LTW_MODE_AUTO&&p.direct&&p.native&&p.native_basevertex&&p.indirect);
    p=ltw_select_multidraw("auto",true,true,true,false,true);
    assert(!p.optimized&&!p.direct&&!p.native&&!p.native_basevertex&&p.indirect);
    p=ltw_select_multidraw("direct",true,true,true,false,false);
    assert(p.mode==LTW_MODE_DIRECT&&p.optimized&&p.direct&&!p.native&&!p.indirect);
    p=ltw_select_multidraw("native",false,false,true,true,true);
    assert(p.mode==LTW_MODE_NATIVE&&p.direct&&!p.native&&!p.indirect);
    p=ltw_select_multidraw("native",true,false,true,true,true);
    assert(p.native&&!p.native_basevertex&&p.direct&&!p.indirect);
    p=ltw_select_multidraw("indirect",false,false,false,true,true);
    assert(p.mode==LTW_MODE_INDIRECT&&p.direct&&!p.indirect&&!p.native);
    p=ltw_select_multidraw("indirect",true,true,true,false,false);
    assert(p.direct&&p.indirect&&!p.native&&!p.native_basevertex);
    p=ltw_select_multidraw("staging",true,true,true,true,true);
    assert(p.mode==LTW_MODE_STAGING&&p.optimized&&!p.direct&&!p.native&&!p.indirect);
    p=ltw_select_multidraw("invalid",false,false,false,true,true);
    assert(!p.recognized&&p.mode==LTW_MODE_AUTO&&p.direct);
    ltw_log_policy(1,p,NULL,NULL,NULL,false);
    p=ltw_select_multidraw("indirect",false,false,false,true,true);
    ltw_log_policy(2,p,NULL,NULL,"missing-GL_EXT_multi_draw_indirect",false);
    p=ltw_select_multidraw("indirect",true,true,true,true,true);
    ltw_log_policy(3,p,NULL,NULL,NULL,true);
    p=ltw_select_multidraw("native",true,false,false,true,true);
    ltw_log_policy(4,p,NULL,"missing-basevertex-extension","requires-GLES-3.1",false);
    p=ltw_select_multidraw("direct",false,false,false,true,true);
    ltw_log_policy(5,p,NULL,NULL,"missing-GL_EXT_multi_draw_indirect",false);
    GLint first[]={0,4,8};GLsizei counts[]={3,0,3};
    const void* indices[]={(void*)(uintptr_t)16,(void*)(uintptr_t)0,(void*)(uintptr_t)22};
    reset();ctx.multidraw_id=6;ctx.direct_multidraw=true;ctx.multidraw_indirect=true;
    glMultiDrawElements(GL_TRIANGLES,counts,GL_UNSIGNED_SHORT,indices,3);
    glMultiDrawElements(GL_TRIANGLES,counts,GL_UNSIGNED_SHORT,indices,3);
    assert(draws==4&&ctx.multidraw_logged==(1u<<LTW_ELEMENTS_DIRECT));
    ebo=0;
    glMultiDrawElements(GL_TRIANGLES,counts,GL_UNSIGNED_SHORT,indices,3);
    assert(uploads==2&&ctx.multidraw_logged==((1u<<LTW_ELEMENTS_DIRECT)|(1u<<LTW_ELEMENTS_CLIENT)));
    reset();ctx.native_multidraw=true;
    glMultiDrawArrays(GL_TRIANGLES,first,counts,3);
    glMultiDrawElements(GL_TRIANGLES,counts,GL_UNSIGNED_SHORT,indices,3);
    assert(native_arrays==1&&native_elements==1&&draws==0&&allocs==0&&copies==0);
    reset();glMultiDrawArrays(GL_TRIANGLES,first,counts,3);assert(draw_arrays==2);
    reset();glMultiDrawElements(GL_TRIANGLES,counts,GL_UNSIGNED_SHORT,indices,1);
    assert(draws==1&&last_count==3&&last_indices==indices[0]&&allocs==0&&copies==0&&ebo==7);
    reset();glMultiDrawElements(GL_TRIANGLES,counts,GL_UNSIGNED_SHORT,indices,3);
    assert(allocs==1&&alloc_size==12&&copies==1&&copy_src[0]==16&&copy_dst[0]==0&&copy_size[0]==12);
    assert(draws==2&&draw_counts[0]==3&&draw_counts[1]==3&&draw_offsets[0]==0&&draw_offsets[1]==6);
    assert(ebo==7&&copy_binding==12);
    // Strips must remain separate even when their index ranges are adjacent.
    reset();const GLenum strip=0x0005;GLsizei strip_counts[]={4,0,4};
    const void* strip_indices[]={(void*)(uintptr_t)16,0,(void*)(uintptr_t)24};
    glMultiDrawElements(strip,strip_counts,GL_UNSIGNED_SHORT,strip_indices,3);
    assert(copies==1&&draws==2&&draw_modes[0]==strip&&draw_modes[1]==strip);
    assert(draw_counts[0]==4&&draw_counts[1]==4&&draw_offsets[0]==0&&draw_offsets[1]==8);
    assert(ebo==7&&copy_binding==12);
    reset();indices[2]=(void*)(uintptr_t)40;glMultiDrawElements(GL_TRIANGLES,counts,GL_UNSIGNED_SHORT,indices,3);
    assert(copies==2&&copy_size[0]==6&&copy_src[1]==40&&copy_dst[1]==6&&copy_size[1]==6);
    assert(ebo==7&&copy_binding==12);
    reset();ctx.optimized_multidraw=false;indices[2]=(void*)(uintptr_t)22;
    glMultiDrawElements(GL_TRIANGLES,counts,GL_UNSIGNED_SHORT,indices,3);assert(copies==2);
    reset();ctx.direct_multidraw=true;
    glMultiDrawElements(GL_TRIANGLES,counts,GL_UNSIGNED_SHORT,indices,3);
    assert(draws==2&&allocs==0&&copies==0&&ebo==7&&copy_binding==12);
    assert(draw_counts[0]==3&&draw_counts[1]==3&&draw_offsets[0]==16&&draw_offsets[1]==22);
    reset();ctx.direct_multidraw=true;GLsizei negative[]={-1};
    glMultiDrawElements(GL_TRIANGLES,negative,GL_UNSIGNED_SHORT,indices,1);
    assert(draws==0&&allocs==0);
    reset();ctx.direct_multidraw=true;
    const void* invalid_offset[]={(void*)(uintptr_t)UINTPTR_MAX};
    glMultiDrawElements(GL_TRIANGLES,counts,GL_UNSIGNED_SHORT,invalid_offset,1);
    assert(draws==0&&allocs==0);
    reset();ebo=0;
    glMultiDrawElements(GL_TRIANGLES,counts,GL_UNSIGNED_SHORT,indices,3);
    assert(uploads==2&&copies==0&&ebo==0&&copy_binding==12);
    assert(draws==2&&draw_offsets[0]==0&&draw_offsets[1]==6);
    reset();GLsizei invalid[]={INT_MAX,1};
    glMultiDrawElements(GL_TRIANGLES,invalid,GL_UNSIGNED_SHORT,indices,2);assert(allocs==0&&draws==0);
    reset();GLsizei empty[]={0,0,0};
    glMultiDrawElements(GL_TRIANGLES,empty,GL_UNSIGNED_SHORT,indices,3);assert(allocs==0&&draws==0&&queries==0&&ctx.multidraw_logged==0);
    // The mode controls advertisement, not whether already-valid explicit MDI
    // calls get silently dropped when supported by the actual GLES driver.
    reset();ctx.native_indirect_supported=true;
    glMultiDrawElementsIndirect(GL_TRIANGLES,GL_UNSIGNED_SHORT,0,2,0);
    glMultiDrawArraysIndirect(GL_TRIANGLES,0,2,0);
    assert(indirect_calls==2&&ctx.multidraw_logged==((1u<<LTW_ELEMENTS_MDI)|(1u<<LTW_ARRAYS_MDI)));
    reset();ctx.multidraw_indirect=true; // stale policy alone is not capability
    glMultiDrawElementsIndirect(GL_TRIANGLES,GL_UNSIGNED_SHORT,0,2,0);
    glMultiDrawArraysIndirect(GL_TRIANGLES,0,2,0);
    assert(indirect_calls==0&&ctx.multidraw_logged==((1u<<LTW_ELEMENTS_SKIPPED)|(1u<<LTW_ARRAYS_SKIPPED)));
    reset();current_context=NULL;
    glMultiDrawElements(GL_TRIANGLES,counts,GL_UNSIGNED_SHORT,indices,3);assert(draws==0);
    puts("LTW multidraw host tests passed");
    return 0;
}
