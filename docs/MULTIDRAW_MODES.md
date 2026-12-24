# LTW Optimized Alpha 4: MultiDraw modes

Set `LTW_MULTIDRAW_MODE` before the EGL/OpenGL context is created. Restart the Minecraft process after changing the mode.

| Mode | Ordinary multidraw dispatch | ARB multi-draw indirect advertisement |
| --- | --- | --- |
| auto (default) | Previous Alpha 3 native/direct/staging selection; respects legacy LTW_OPT_MULTIDRAW and LTW_OPT_DIRECT_MULTIDRAW | Only when supported by driver |
| direct | Existing bound index buffer; individual draw calls; no staging copy unless needed for client indices | Off |
| native | Native EXT_multi_draw_arrays and base-vertex multidraw where supported; direct fallback otherwise | Off |
| indirect | Direct fallback for ordinary multidraw calls; apps can choose their actual native indirect draw path | On only if GLES 3.1+, GL_EXT_multi_draw_indirect and required entry points are present |
| staging | Buffered index-copy path for plain indexed multidraw; coalesces adjacent copies while preserving subdraw boundaries (single indexed draw stays direct) | Off |

Base-vertex draws continue using the host GLES implementation when available; staging is not a base-vertex emulation mode. No unsupported extensions are fabricated. Explicit native indirect calls still forward when the driver supports them. Unknown mode names fall back to auto.

The log reports the chosen mode, native array/base-vertex dispatch, driver indirect support, base-instance support and fallback messages. Indirect mode does not guarantee that Minecraft or Sodium will use MDI: their own capability checks still apply. Compare equivalent scenes and settings before claiming any performance gain.

Host regression test:
```sh
cc -std=c11 -Wall -Wextra -Werror -Itests/mock_gl -Iltw/src/main/tinywrapper tests/test_multidraw.c ltw/src/main/tinywrapper/multidraw.c -o /tmp/ltw-multidraw-test
/tmp/ltw-multidraw-test
```
