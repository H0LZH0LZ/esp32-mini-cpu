// Mini-CPU im Browser: lädt die Firmware als WebAssembly (emu/build.sh) und
// zeichnet jedes Frame in das Canvas. Klappt das nicht, bleibt das GIF.
(() => {
  const $ = id => document.getElementById(id);
  const cv = $('emu'), gif = $('gif');
  const showGif = () => { cv.hidden = true; gif.src = 'mini_cpu.gif'; gif.hidden = false; };
  if (!window.WebAssembly || !cv.getContext) { showGif(); return; }

  // Emulierte Zeit läuft nur, solange die Seite sichtbar ist (sonst würde die
  // CPU nach dem Zurückkehren im Schnelldurchlauf aufholen)
  let simMs = 0, lastReal = 0, ex = null, serialBuf = '';
  const out = $('emuOut'), MAX_LOG = 300;
  let logLines = [], totalLines = 0;

  const onSerial = text => {
    serialBuf += text;
    let i;
    while ((i = serialBuf.indexOf('\n')) >= 0) {
      const line = serialBuf.slice(0, i); serialBuf = serialBuf.slice(i + 1);
      if (line.startsWith('FPS:')) continue;
      trackState(line);
      logLines.push(line);
      totalLines++;
    }
    if (logLines.length > MAX_LOG) logLines = logLines.slice(-MAX_LOG);
  };

  // Zustand der Knöpfe aus der Serial-Ausgabe der Firmware ablesen
  const state = { pause: false, step: false, p1: true, p2: false, reel: true, sap1: false, slow: false };
  function trackState(l) {
    if (l === 'PAUSE') state.pause = true;
    else if (l === 'WEITER') state.pause = false;
    else if (l.startsWith('EINZELSCHRITT')) { state.step = l.endsWith('an'); state.pause = false; }
    else if (l.startsWith('ZEITLUPE')) state.slow = l.endsWith('an');
    else if (l.startsWith('--- Modus:')) { state.sap1 = l.includes('SAP-1'); state.reel = !state.sap1; }
    else if (l.startsWith('--- Programm')) { state.p1 = l.startsWith('--- Programm 1'); state.p2 = !state.p1; }
  }
  function syncButtons() {
    document.querySelectorAll('#emuBar [data-s]').forEach(b => b.setAttribute('aria-pressed', String(!!state[b.dataset.s])));
  }

  const imports = { env: {
    js_now: () => simMs,
    js_serial: (p, n) => onSerial(new TextDecoder().decode(new Uint8Array(ex.memory.buffer, p, n))),
  } };

  WebAssembly.instantiateStreaming
    ? WebAssembly.instantiateStreaming(fetch('emu/mini_cpu.wasm'), imports).then(start, fallback)
    : fallback();
  function fallback() {
    fetch('emu/mini_cpu.wasm').then(r => { if (!r.ok) throw 0; return r.arrayBuffer(); })
      .then(b => WebAssembly.instantiate(b, imports)).then(start).catch(showGif);
  }

  function start({ instance }) {
    ex = instance.exports;
    ex._initialize();
    const W = ex.emu_width(), H = ex.emu_height(), ledMax = ex.emu_led_max();
    const ctx = cv.getContext('2d'), img = ctx.createImageData(W, H);
    const led = $('led');
    ['emuBar', 'emuHint', 'emuLog'].forEach(id => { $(id).hidden = false; });
    $('screen').classList.add('emu');

    // BOOT-Taste: Display oder Knopf gedrückt halten wie am Board
    const boot = $('bootBtn');
    const press = down => e => {
      if (e.button > 0) return;
      e.preventDefault();
      ex.emu_button(down ? 1 : 0);
      boot.classList.toggle('down', down);
    };
    for (const el of [cv, boot]) {
      el.addEventListener('pointerdown', e => { el.setPointerCapture?.(e.pointerId); press(true)(e); });
      el.addEventListener('pointerup', press(false));
      el.addEventListener('pointercancel', press(false));
      el.addEventListener('contextmenu', e => e.preventDefault());
    }
    // Leertaste auf dem Display = BOOT, Buchstaben wie über Serial
    cv.addEventListener('keydown', e => {
      if (e.key === ' ' && !e.repeat) { e.preventDefault(); ex.emu_button(1); boot.classList.add('down'); }
      else if (/^[ptnr12mzh]$/i.test(e.key)) ex.emu_key(e.key.toUpperCase().charCodeAt(0));
    });
    cv.addEventListener('keyup', e => { if (e.key === ' ') { ex.emu_button(0); boot.classList.remove('down'); } });
    document.querySelectorAll('#emuBar [data-k]').forEach(b =>
      b.addEventListener('click', () => ex.emu_key(b.dataset.k.charCodeAt(0))));
    // Reel / SAP-1: die Firmware kennt nur "M" (umschalten) – nur senden, wenn sich etwas ändert
    document.querySelectorAll('#emuBar [data-mode]').forEach(b =>
      b.addEventListener('click', () => { if (!state[b.dataset.mode]) ex.emu_key(77); }));

    let shownLines = 0;
    function frame(t) {
      const dt = lastReal ? Math.min(t - lastReal, 100) : 0;
      lastReal = t;
      simMs += dt;
      const p = ex.emu_frame();
      img.data.set(new Uint8ClampedArray(ex.memory.buffer, p, W * H * 4));
      ctx.putImageData(img, 0, 0);

      // LED: an die WS2812 gehen gedimmte Werte (bis LED_MAX), hier aufhellen
      const c = ex.emu_led(), k = 255 / ledMax;
      const r = Math.min(255, ((c >> 16) & 255) * k), g = Math.min(255, ((c >> 8) & 255) * k), b = Math.min(255, (c & 255) * k);
      led.style.background = `rgb(${r},${g},${b})`;
      led.style.boxShadow = `0 0 ${Math.max(r, g, b) / 20}px rgb(${r},${g},${b})`;

      if (totalLines !== shownLines) {
        const atEnd = out.scrollTop + out.clientHeight >= out.scrollHeight - 4;
        out.textContent = logLines.join('\n');
        if (atEnd) out.scrollTop = out.scrollHeight;
        shownLines = totalLines;
        syncButtons();
      }
      requestAnimationFrame(frame);
    }
    syncButtons();
    requestAnimationFrame(frame);
    // Unsichtbar (anderer Tab): requestAnimationFrame ruht, Zeitsprung begrenzen
    document.addEventListener('visibilitychange', () => { lastReal = 0; });
  }
})();
