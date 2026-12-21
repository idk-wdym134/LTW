# Large Thin Wrapper
A thin OpenGL core-to-OpenGL ES wrapper, primarily intended for running Minecraft.

## Building

### Android

`./gradlew :ltw:assembleRelease`

After completion, an AAR with native libraries will be available in `ltw/build/outputs/aar/ltw-release.aar`

### Linux
```
cd ltw/src/main/tinywrapper
cmake -S . -B build
cmake --build build
```

`libltw.so` will be available in the `build` directory.

### macOS/iOS

Not supported yet fully. See the `feat/darwin` branch.

### Windows

Unsupported and no plans for now, though, it's possible in theory.

## Usage

LTW wraps the system (or user-specified, see the `LIBGL_EGL` env variable) EGL library and intercepts `eglGetProcAddress`. The application must use this function provider to resolve OpenGL functions.  
In this case you can just load `libltw.so` instead of `libEGL.so`.

LTW does not support context wrapping yet, so you must create an OpenGL ES context. Then it's possible to use Core profile functions as usual.

GLX or WGL are not supported.

#### Environment variables

LTW has few environment variables to control the behaviour:

* `LIBGL_EGL` - Allows specifying EGL library to use. For e.g. `LIBGL_EGL=libEGL_angle.so` allows using ANGLE instead of the system driver given it's present in the linker path.
* `LIBGL_NOERROR` - Silences glGetError(). This makes possible to workaround some errors coming from the non-conformant OpenGL implementation. Off by default
* `LTW_DEBUG` - Enables OpenGL debug output. Off by default.
* `MESA_GL_VERSION_OVERRIDE` - overrides exposed OpenGL version (3.3 by default). Does not automatically give higher API functions, but allows to bypass some trivial checks. Has the same variable name as Mesa to simplify things.
* `LTW_COHERENT_DYNAMIC_STORAGE` - Forces dynamic storage buffers to be coherent. On by default.
* `LTW_NEVER_FLUSH_BUFFERS` - Forces skipping explicit buffer flushes. On by default.
* `LTW_HIDE_BUFFER_STORAGE` - Hides the `GL_ARB_buffer_storage` extension. Off by default.
* `LTW_ENABLE_TIMER_QUERY` - enables fake timer queries if the host does not support `GL_EXT_disjoint_timer_query`. Off by default.
* `LTW_SHADERCONV_CHECKNAN` - Forces `glsl_optimizer` to print NaN checks in converted shaders. This may fix issues with some shaderpacks with the cost of worse performance. Off by default.

### Linux/macOS/iOS

One needs to patch SDL/GLFW (for now) to force GLES context, resolve all EGL functions through `eglGetProcAddress` and load LTW library instead of the system EGL. This isn't difficult, however, no instructions will be provided for now.

### Android

Use any MC Android launcher using `pojavexec` or MojoLauncher that has LTW built-in.  

Keep note LTW is intended for MojoLauncher usage and may not behave well in other environments. No support will be provided in this case unless really needed.
## Experimental optimization Alpha 1

Based on upstream `4074865` (EGL fixes). The wrapper uses native `GL_EXT_multi_draw_arrays` only when the current context advertises it and both native entry points resolve. Native base-vertex multi-draw additionally requires the EXT/OES base-vertex extension and function. The default fallback skips staging for a single EBO draw, coalesces contiguous staging copies, guards against size overflow, and restores the EBO and copy-write bindings. Existing staging behavior for multiple draws remains the default. `LTW_OPT_MULTIDRAW=0` disables new fast paths (binding restoration and overflow guards remain). `LTW_OPT_DIRECT_MULTIDRAW=1` is an opt-in A/B test for direct EBO draws without staging; it may increase driver draw-call overhead. Context initialization logs the active paths once. No capability spoofing, new persistent cache, forced buffer flags, or EGL lifecycle changes. Host tests use mock GL dispatch; GPU correctness and performance still require real-device testing.

## Experimental optimization Alpha 2

Retains Alpha 1 native extension checks and upstream EGL fixes. On drivers without native multi-draw, the default EBO fallback issues individual indexed draws directly from the original buffer; it avoids scratch allocation and index copies. This is a memory/driver-overhead tradeoff and can be slower when draw-call overhead dominates. Set `LTW_OPT_DIRECT_MULTIDRAW=0` to compare the staging path. The staging path still coalesces contiguous copies but now issues each draw separately to preserve primitive boundaries (including strips, fans and restart behavior). This correctness fix remains active even with `LTW_OPT_MULTIDRAW=0`. The client-index fallback retains staging and restores both bindings. Host tests cover native dispatch, direct offsets, staged offsets, strip separation, invalid inputs and binding restoration. Real-device performance and stability remain unverified.
