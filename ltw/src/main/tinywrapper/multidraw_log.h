/* SPDX-License-Identifier: LGPL-3.0-or-later */
#ifndef LTW_MULTIDRAW_LOG_H
#define LTW_MULTIDRAW_LOG_H
#include <stdio.h>
#include "multidraw_policy.h"

#define LTW_LOG_DRAW(route, call, actual, reason) \
    ltw_log_draw(&current_context->multidraw_logged, current_context->multidraw_id, route, call, actual, reason)

typedef enum {
    LTW_ARRAYS_NATIVE, LTW_ARRAYS_DIRECT,
    LTW_ELEMENTS_NATIVE, LTW_ELEMENTS_DIRECT, LTW_ELEMENTS_SINGLE,
    LTW_ELEMENTS_STAGED, LTW_ELEMENTS_CLIENT,
    LTW_BASE_NATIVE, LTW_BASE_DIRECT, LTW_BASE_MDI, LTW_BASE_LOOP,
    LTW_BASE_UNAVAILABLE, LTW_BASE_NO_EBO,
    LTW_ARRAYS_MDI, LTW_ELEMENTS_MDI, LTW_ARRAYS_SKIPPED, LTW_ELEMENTS_SKIPPED
} ltw_draw_route;

/* Each context is current on a single thread. Only format the first hit. */
static inline void ltw_log_draw(unsigned *seen, unsigned ctx, ltw_draw_route route,
                                const char *call, const char *actual, const char *reason) {
    unsigned bit = 1u << route;
    if (*seen & bit) return;
    *seen |= bit;
    printf("LTWOpt Alpha 5: draw call=%s actual=%s reason=%s ctx=%u\n",
           call, actual, reason, ctx);
}

static inline void ltw_log_policy(unsigned ctx, ltw_multidraw_policy p,
                                  const char *native_issue, const char *base_issue,
                                  const char *mdi_issue, bool base_instance) {
    const char *reason = NULL;
    const char *fallback = "no";
    const char *selected = ltw_mode_name(p.mode);
    if (!p.recognized) reason = "unknown-mode";
    else if (p.mode == LTW_MODE_INDIRECT) reason = mdi_issue;
    else if (p.mode == LTW_MODE_NATIVE) reason = native_issue;
    if (reason) {
        fallback = "yes";
        selected = p.recognized ? "direct" : "auto";
    } else if (p.mode == LTW_MODE_NATIVE && base_issue) {
        fallback = "basevertex-only";
        reason = base_issue;
    }
    printf("LTWOpt Alpha 5: requested=%s selected=%s fallback=%s reason=%s "
           "arrays=%s indexed=%s native-basevertex=%s mdi-advertised=%s "
           "driver-indirect=%s base-instance=%s ctx=%u\n",
           p.recognized ? ltw_mode_name(p.mode) : "invalid",
           selected,
           fallback, reason ? reason : "none",
           p.native ? "native" : "direct", p.native ? "native" : p.direct ? "direct" : "staging",
           p.native_basevertex ? "yes" : "no", p.indirect ? "yes" : "no",
           mdi_issue ? "no" : "yes", base_instance ? "yes" : "no", ctx);
}
#endif
