/* SPDX-License-Identifier: LGPL-3.0-or-later */
#ifndef LTW_EGL_COMPAT_H
#define LTW_EGL_COMPAT_H

#include <stdbool.h>
#include <EGL/egl.h>

// GLFW checks ES2 even when requesting ES3. LTW still needs an ES3 host.
static inline EGLint ltw_config_api_bits(EGLint host) {
    if(!(host & EGL_OPENGL_ES3_BIT)) return 0;
    return EGL_OPENGL_BIT | (host & (EGL_OPENGL_ES2_BIT | EGL_OPENGL_ES3_BIT));
}

// MJLauncher forces GLES 3.0 without desktop profile or forward-compatible flags.
static inline bool ltw_glfw_es_context(bool bound_es, EGLint major, EGLint minor,
                                       EGLint profile, EGLint fc) {
    return bound_es && major == 3 && minor == 0 && profile == 0 && fc == 0;
}

#endif
