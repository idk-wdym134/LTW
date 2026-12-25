/* SPDX-License-Identifier: LGPL-3.0-or-later */
#include <assert.h>
#include <stdio.h>
#include "egl_compat.h"

int main(void) {
    for(EGLint mask = 0; mask <= 0xff; ++mask) {
        EGLint bits = ltw_config_api_bits(mask);
        bool has_es3 = (mask & EGL_OPENGL_ES3_BIT) != 0;
        bool has_es2 = (mask & EGL_OPENGL_ES2_BIT) != 0;
        assert(!!(bits & EGL_OPENGL_BIT) == has_es3);
        assert(!!(bits & EGL_OPENGL_ES3_BIT) == has_es3);
        assert(!!(bits & EGL_OPENGL_ES2_BIT) == (has_es3 && has_es2));
        assert(!(bits & ~(EGL_OPENGL_BIT | EGL_OPENGL_ES2_BIT | EGL_OPENGL_ES3_BIT)));
    }

    assert(ltw_glfw_es_context(true, 3, 0, 0, 0));
    assert(!ltw_glfw_es_context(false, 3, 0, 0, 0));
    assert(!ltw_glfw_es_context(true, 2, 0, 0, 0));
    assert(!ltw_glfw_es_context(true, 3, 0, 1, 0));
    assert(!ltw_glfw_es_context(true, 3, 0, 0, 1));
    assert(!ltw_glfw_es_context(true, 4, 6, 0, 0));
    puts("LTW EGL config and GLFW ES context tests passed");
    return 0;
}
