(() => {
  const canvas = document.querySelector("#aya-canvas");
  const overlay = document.querySelector("#overlay");
  const status = document.querySelector("#status");
  const fileInput = document.querySelector("#place");
  let runtime = null;
  let resizeObserver = null;

  function setStatus(message) { status.textContent = message; }
  function resize() {
    const rect = canvas.getBoundingClientRect();
    const ratio = Math.min(window.devicePixelRatio || 1, 2);
    const width = Math.max(1, Math.round(rect.width * ratio));
    const height = Math.max(1, Math.round(rect.height * ratio));
    if (canvas.width !== width || canvas.height !== height) {
      canvas.width = width;
      canvas.height = height;
      runtime?.ccall?.("aya_resize", null, ["number", "number", "number"], [width, height, ratio]);
    }
  }

  function forwardPointer(event) {
    if (!runtime?.ccall) return;
    const rect = canvas.getBoundingClientRect();
    const type = event.type === "pointerdown" ? 0 : event.type === "pointerup" ? 1 : 2;
    runtime.ccall("aya_pointer", null, ["number", "number", "number", "number"],
      [type, event.clientX - rect.left, event.clientY - rect.top, event.buttons]);
  }

  async function loadPlace(file) {
    if (!runtime?.ccall) {
      setStatus("Runtime unavailable: build aya.js and aya.wasm before loading a place.");
      return;
    }
    const bytes = new Uint8Array(await file.arrayBuffer());
    const ptr = runtime._malloc(bytes.length);
    try {
      runtime.HEAPU8.set(bytes, ptr);
      runtime.ccall("aya_load_place", "number", ["number", "number", "string"], [ptr, bytes.length, file.name]);
      setStatus("Place data passed to Aya runtime.");
    } finally {
      runtime._free(ptr);
    }
  }

  canvas.addEventListener("pointerdown", event => { canvas.setPointerCapture(event.pointerId); forwardPointer(event); });
  canvas.addEventListener("pointermove", forwardPointer);
  canvas.addEventListener("pointerup", forwardPointer);
  canvas.addEventListener("pointercancel", forwardPointer);
  canvas.addEventListener("contextmenu", event => event.preventDefault());
  fileInput.addEventListener("change", () => {
    const file = fileInput.files?.[0];
    if (file) loadPlace(file).catch(error => setStatus("Place load failed: " + error.message));
  });

  window.AyaWeb = {
    onRuntimeReady(module) {
      runtime = module;
      overlay.hidden = true;
      resize();
      resizeObserver = new ResizeObserver(resize);
      resizeObserver.observe(canvas);
      setStatus("Aya WebAssembly runtime loaded.");
    },
    onRuntimeError(error) { setStatus("Aya runtime error: " + (error?.message || error)); }
  };

  // The actual engine build is intentionally not fabricated here.
  const script = document.createElement("script");
  script.src = "./aya.js";
  script.async = true;
  script.onerror = () => setStatus("No aya.js/aya.wasm build found. The browser engine port is still in progress.");
  script.onload = () => {
    if (window.Module?.calledRun) window.AyaWeb.onRuntimeReady(window.Module);
    else if (window.Module) {
      const previous = window.Module.onRuntimeInitialized;
      window.Module.onRuntimeInitialized = () => {
        previous?.();
        window.AyaWeb.onRuntimeReady(window.Module);
      };
    }
  };
  window.Module = {
    canvas,
    print: text => console.log("[Aya]", text),
    printErr: text => console.error("[Aya]", text),
    onAbort: window.AyaWeb.onRuntimeError
  };
  document.body.appendChild(script);
})();
