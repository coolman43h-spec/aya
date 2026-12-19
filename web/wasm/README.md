# Aya WebAssembly port

This directory is the browser-runtime workspace for the `webassembly` branch. The existing native player is **not** WebAssembly-compatible yet. Do not describe this shell as playable until an Aya engine module is built and verified with a real place file.

## Current status

- [x] Isolated WebAssembly work on its own branch; Android work remains on `android-port`.
- [x] Browser host page with a WebGL2 canvas, resize handling, and touch/mouse input forwarding.
- [x] Emscripten module loader contract (`aya.js` + `aya.wasm`).
- [ ] Port the engine's platform selection and dependency graph to Emscripten.
- [ ] Add an Emscripten graphics context. The current renderer has desktop EGL/GL and Android EGL implementations; neither is the browser's WebGL context integration.
- [ ] Build the minimum engine target (Core, 3D, AppPlayer, Graphics) without Qt, Android, Vulkan, CEF, Discord RPC, or native audio capture.
- [ ] Export a stable C API for create/resize/input/load-place/frame/destroy.
- [ ] Route rendering through WebGL2 and browser-owned canvas/context.
- [ ] Implement browser file access, asset loading, audio, and a WebSocket-compatible transport/relay for networking.
- [ ] Test a real `.rbxlx` place in desktop and mobile browsers.

## Browser host contract

The generated Emscripten output must be named `aya.js` with its companion `aya.wasm` in this directory. The module should export these C functions (or provide equivalent `Module` callbacks):

- `aya_create(canvas_selector)`
- `aya_resize(width, height, pixel_ratio)`
- `aya_pointer(type, x, y, buttons)`
- `aya_key(type, key_code)`
- `aya_load_place(data_ptr, data_size, file_name)`
- `aya_frame(time_ms)`
- `aya_destroy()`

The host deliberately reports a clear unavailable-runtime state when `aya.js` is absent. It never pretends a file selection or server address means gameplay has started.

## Why a direct Emscripten build is not enabled yet

The root CMake project currently recognizes only Windows, Linux, macOS, and Android, and unconditionally configures native dependencies such as Vulkan, Qt-facing player targets, and native platform libraries. Simply passing `-sUSE_WEBGL2=1` cannot make those dependencies browser-compatible. The engine and dependency graph must first be split into a browser-safe target, then its renderer and networking backends adapted.
