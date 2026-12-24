#ifndef TEST_EGL_H
#define TEST_EGL_H
#include "proc.h"
typedef struct {
    bool optimized_multidraw, direct_multidraw, native_multidraw, multidraw_indirect, native_indirect_supported;
    GLuint multidraw_element_buffer;
} context_t;
extern context_t *current_context;
#endif
