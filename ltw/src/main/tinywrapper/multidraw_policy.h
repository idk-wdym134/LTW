/* SPDX-License-Identifier: LGPL-3.0-or-later */
#ifndef LTW_MULTIDRAW_POLICY_H
#define LTW_MULTIDRAW_POLICY_H
#include <stdbool.h>
#include <string.h>

/* EGL driver strings are space-separated tokens, not substring matches. */
static inline bool ltw_has_extension(const char *extensions, const char *name) {
    if (!extensions || !name || !*name || strchr(name, ' ')) return false;
    size_t len = strlen(name);
    const char *p = extensions;
    while ((p = strstr(p, name)) != NULL) {
        if ((p == extensions || p[-1] == ' ') && (p[len] == ' ' || p[len] == '\0'))
            return true;
        p += len;
    }
    return false;
}

/* Explicit modes override the legacy Alpha 2 environment switches. Auto keeps
 * their original behavior. Never advertise an extension without driver support. */
typedef enum {
    LTW_MODE_AUTO, LTW_MODE_DIRECT, LTW_MODE_NATIVE,
    LTW_MODE_INDIRECT, LTW_MODE_STAGING
} ltw_multidraw_mode;

typedef struct {
    ltw_multidraw_mode mode;
    bool recognized, optimized, direct, native, native_basevertex, indirect;
} ltw_multidraw_policy;

static inline const char *ltw_mode_name(ltw_multidraw_mode mode) {
    switch (mode) {
        case LTW_MODE_DIRECT: return "direct";
        case LTW_MODE_NATIVE: return "native";
        case LTW_MODE_INDIRECT: return "indirect";
        case LTW_MODE_STAGING: return "staging";
        default: return "auto";
    }
}

static inline ltw_multidraw_policy ltw_select_multidraw(
        const char *request, bool native, bool native_basevertex, bool indirect,
        bool legacy_optimized, bool legacy_direct) {
    ltw_multidraw_policy p = { .mode = LTW_MODE_AUTO, .recognized = true };
    if (request && *request) {
        if (!strcmp(request, "direct")) p.mode = LTW_MODE_DIRECT;
        else if (!strcmp(request, "native")) p.mode = LTW_MODE_NATIVE;
        else if (!strcmp(request, "indirect")) p.mode = LTW_MODE_INDIRECT;
        else if (!strcmp(request, "staging")) p.mode = LTW_MODE_STAGING;
        else if (strcmp(request, "auto")) p.recognized = false;
    }
    switch (p.mode) {
        case LTW_MODE_AUTO:
            p.optimized = legacy_optimized;
            p.direct = legacy_optimized && legacy_direct;
            p.native = legacy_optimized && native;
            p.native_basevertex = p.native && native_basevertex;
            p.indirect = indirect;
            break;
        case LTW_MODE_DIRECT:
            p.optimized = p.direct = true;
            break;
        case LTW_MODE_NATIVE:
            p.optimized = p.direct = true;
            p.native = native;
            p.native_basevertex = native && native_basevertex;
            break;
        case LTW_MODE_INDIRECT:
            p.optimized = p.direct = true;
            p.indirect = indirect;
            break;
        case LTW_MODE_STAGING:
            p.optimized = true;
            break;
    }
    return p;
}
#endif
