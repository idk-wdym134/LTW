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
#endif
