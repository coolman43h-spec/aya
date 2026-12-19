# Aya Web interface

This folder contains a standalone, responsive browser interface that can be hosted as static files (GitHub Pages, Cloudflare Pages, or any static web host).

## Run locally
Open `index.html` in a browser, or serve this folder with any static HTTP server.

## Current scope
- Responsive Aya-branded browser UI.
- Local `.rbxl` / `.rbxlx` file selection.
- Server address and port entry.

## Important limitation
This is **not yet a playable web port**. The existing Aya game renderer, Lua runtime, asset pipeline, and networking implementation are native C++/Qt components. The browser page does not execute place files or connect to game servers. A real playable web client requires porting or compiling those engine components to WebAssembly/WebGL and implementing browser-compatible networking/audio/input. No gameplay is claimed until that runtime exists.
