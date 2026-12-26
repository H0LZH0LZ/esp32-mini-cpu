// Vorschau der Weboberfläche auf der Projektseite (esp/): statt des Boards antwortet die
// Browser-Emulation (../emu/mini_cpu.wasm) – mit demselben JSON wie /state auf dem ESP
// (App::stateJson über emu_json). Das Display der Emulation steht über der Live-Leiste.
// Wird nur in die Vorschau eingebaut (tools/make_esp_page.py --demo), nicht in die Firmware.
(() => {
  let simMs = 0, lastReal = 0, ex = null;
  const box = document.createElement('div');
  box.id = 'demo';
  box.innerHTML = '<canvas width="320" height="172"></canvas><p><span data-l="de">Vorschau: So sieht die Seite aus, die das Board über WLAN liefert. Hier antwortet die Browser-Emulation, das Bild oben steht für das Display.</span><span data-l="en">Preview: this is the page the board serves over Wi-Fi. Here the browser emulation answers; the picture above stands in for the display.</span></p>';
  document.currentScript.after(box);
  const ctx = box.firstChild.getContext('2d');

  const ready = WebAssembly.instantiateStreaming(fetch('../emu/mini_cpu.wasm', { cache: 'no-cache' }),
    { env: { js_now: () => simMs, js_serial: () => {} } }).then(({ instance }) => {
    ex = instance.exports;
    ex._initialize();
    const img = new ImageData(ex.emu_width(), ex.emu_height());
    (function frame(t) {
      simMs += lastReal ? Math.min(t - lastReal, 100) : 0;
      lastReal = t;
      const p = ex.emu_frame();
      img.data.set(new Uint8Array(ex.memory.buffer, p, img.data.length));
      ctx.putImageData(img, 0, 0);
      requestAnimationFrame(frame);
    })(performance.now());
  });

  const json = () => {
    const p = ex.emu_json(), m = new Uint8Array(ex.memory.buffer, p, 1024);
    return JSON.parse(new TextDecoder().decode(m.subarray(0, m.indexOf(0))));
  };
  window.MiniCpuDemo = {
    state: () => ready.then(json),
    key: c => ready.then(() => ex.emu_key(c.charCodeAt(0))),
    wifi: () => Promise.resolve({ demo: 1 }),
    scan: () => Promise.resolve({ busy: 0, nets: [] }),
  };
})();
