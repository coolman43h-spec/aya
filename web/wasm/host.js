(() => {
  const canvas = document.querySelector("#aya-canvas");
  const overlay = document.querySelector("#game-overlay");
  const state = document.querySelector("#runtime-state");
  const note = document.querySelector("#runtime-note");
  if (!canvas || !state) return;

  let runtime = null;
  let resizeObserver = null;
  const setState = message => { state.textContent = message; };
  const setUnavailable = message => {
    setState("Runtime unavailable");
    if (note) note.textContent = message;
  };

  function frame(time) {
    if (runtime?.ccall) runtime.ccall("aya_frame", null, ["number"], [time / 1000]);
    if (runtime) requestAnimationFrame(frame);
  }

  function resize() {
    const rect = canvas.getBoundingClientRect();
    const ratio = Math.min(window.devicePixelRatio || 1, 2);
    const width = Math.max(1, Math.round(rect.width * ratio));
    const height = Math.max(1, Math.round(rect.height * ratio));
    if (canvas.width !== width || canvas.height !== height) {
      canvas.width = width;
      canvas.height = height;
      if (runtime?.ccall) runtime.ccall("aya_resize", null,
        ["number", "number", "number"], [width, height, ratio]);
    }
  }

  function forwardPointer(event) {
    if (!runtime?.ccall) return;
    const rect = canvas.getBoundingClientRect();
    if (rect.width <= 0 || rect.height <= 0) return;
    const types = { pointerdown: 0, pointerup: 1, pointermove: 2, pointercancel: 3 };
    // Aya receives framebuffer coordinates, not CSS pixels. Scale pointer input
    // to the same backing-store dimensions used by aya_resize/WebGL.
    const x = (event.clientX - rect.left) * (canvas.width / rect.width);
    const y = (event.clientY - rect.top) * (canvas.height / rect.height);
    runtime.ccall("aya_pointer", null,
      ["number", "number", "number", "number"],
      [types[event.type], x, y, event.buttons]);
  }

  function forwardKey(event, type) {
    if (!runtime?.ccall) return;
    runtime.ccall("aya_key", null, ["number", "number"], [type, event.keyCode || 0]);
  }

  async function loadPlace(file) {
    if (!runtime?.ccall || !runtime._malloc || !runtime._free) {
      setUnavailable("Place loading is unavailable until the actual Aya WebAssembly engine is built.");
      return;
    }
    const bytes = new Uint8Array(await file.arrayBuffer());
    const ptr = runtime._malloc(bytes.length);
    if (!ptr) throw new Error("Aya runtime could not allocate memory for this place.");
    try {
      runtime.HEAPU8.set(bytes, ptr);
      const result = runtime.ccall("aya_load_place", "number",
        ["number", "number", "string"], [ptr, bytes.length, file.name]);
      if (result === 0) setState("Place file passed to the engine.");
      else setState("Engine rejected the place file.");
    } finally {
      runtime._free(ptr);
    }
  }

  canvas.addEventListener("pointerdown", event => {
    canvas.focus();
    canvas.setPointerCapture(event.pointerId);
    forwardPointer(event);
  });
  ["pointermove", "pointerup", "pointercancel"].forEach(type =>
    canvas.addEventListener(type, forwardPointer));
  canvas.addEventListener("contextmenu", event => event.preventDefault());
  canvas.addEventListener("keydown", event => forwardKey(event, 0));
  canvas.addEventListener("keyup", event => forwardKey(event, 1));

  const fileInput = document.querySelector("#place-file");
  fileInput?.addEventListener("change", () => {
    const file = fileInput.files?.[0];
    if (file) loadPlace(file).catch(error => setUnavailable("Place load failed: " + error.message));
  });

  const module = {
    canvas,
    print: text => console.log("[Aya]", text),
    printErr: text => console.error("[Aya]", text),
    onAbort: error => setUnavailable("Aya runtime aborted: " + error),
    onRuntimeInitialized() {
      runtime = module;
      setState("Runtime loaded");
      if (note) note.textContent =
        "Aya WebAssembly loaded. Local place rendering is available when the engine build is present; online sessions still need a browser-compatible network transport.";
      if (overlay) overlay.classList.add("hidden");
      if (fileInput) fileInput.disabled = false;
      resize();
      requestAnimationFrame(frame);
      if ("ResizeObserver" in window) {
        resizeObserver = new ResizeObserver(resize);
        resizeObserver.observe(canvas);
      } else {
        window.addEventListener("resize", resize);
      }
      if (typeof module.ccall === "function") {
        try {
          const result = module.ccall("aya_create", "number", ["string"], ["#aya-canvas"]);
          if (result !== 0) throw new Error("Aya could not initialize its WebGL renderer (code " + result + ").");
          resize();
          setState("Aya engine initialized");
        } catch (error) {
          setUnavailable("Runtime loaded, but Aya engine initialization failed: " + error.message);
        }
      }
    }
  };
  window.Module = module;
  window.AyaWeb = { loadPlace };

  const script = document.createElement("script");
  script.src = "./aya.js";
  script.async = true;
  script.onerror = () => setUnavailable(
    "No aya.js/aya.wasm build is present. The Aya engine still needs its Emscripten port and a verified browser build.");
  document.body.appendChild(script);

  window.addEventListener("beforeunload", () => {
    try { runtime?.ccall?.("aya_destroy"); } catch (_) {}
    resizeObserver?.disconnect();
  });
})();
