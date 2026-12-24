# LTW Optimized Alpha 5: MultiDraw fallback diagnostics

Set `LTW_MULTIDRAW_MODE` before the EGL/OpenGL context is created. Restart the Minecraft process after changing the mode.

| Mode | Ordinary multidraw dispatch | ARB multi-draw indirect advertisement |
| --- | --- | --- |
| auto (default) | Previous Alpha 3 native/direct/staging selection; respects legacy LTW_OPT_MULTIDRAW and LTW_OPT_DIRECT_MULTIDRAW | Only when supported by driver |
| direct | Existing bound index buffer; individual draw calls; no staging copy unless needed for client indices | Off |
| native | Native EXT_multi_draw_arrays and base-vertex multidraw where supported; direct fallback otherwise | Off |
| indirect | Direct fallback for ordinary multidraw calls; apps can choose their actual native indirect draw path | On only if GLES 3.1+, GL_EXT_multi_draw_indirect and required entry points are present |
| staging | Buffered index-copy path for plain indexed multidraw; coalesces adjacent copies while preserving subdraw boundaries (single indexed draw stays direct) | Off |

Base-vertex draws continue using the host GLES implementation when available; staging is not a base-vertex emulation mode. No unsupported extensions are fabricated. Explicit native indirect calls still forward when the driver supports them. Unknown mode names fall back to auto.

Search the launcher log for `LTWOpt Alpha 5`. Match lines by `ctx` (one ID per context).

* `requested=indirect selected=direct fallback=yes reason=missing-GL_EXT_multi_draw_indirect` means the driver did not list that extension. LTW also checks the GLES version and function pointers. The first failed check appears in `reason`.
* `requested=direct selected=direct fallback=no` means Direct was selected explicitly. `driver-indirect=no` alone does not imply a fallback. `fallback=basevertex-only` means ordinary native multidraw is available but native multi-draw with base vertices is unavailable.
* `mdi-advertised=yes` makes MDI available to the app. Ordinary indexed calls can still use Direct. Look for `draw call=ElementsIndirect actual=indirect` or `draw call=ArraysIndirect actual=indirect` for explicit MDI dispatch. `call=BaseVertex actual=indirect` is LTW emulation, and `indirect-loop` uses individual indirect calls.
* Each observed route logs once per context. Different routes may coexist. `actual=skipped` records an unsupported call. A missing draw line provides no evidence of a fallback. Dispatch logs record wrapper decisions and do not measure GPU completion or performance.

Host regression test:
```sh
cc -std=c11 -Wall -Wextra -Werror -Itests/mock_gl -Iltw/src/main/tinywrapper tests/test_multidraw.c ltw/src/main/tinywrapper/multidraw.c -o /tmp/ltw-multidraw-test
/tmp/ltw-multidraw-test
```
