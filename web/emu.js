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

  // Laufender Schritt im aktuellen Programm, aus der seriellen Ausgabe mitgezählt
  // (jede Zeile „[…“ ist ein Schritt; Programmwechsel, Reset und Neustart nach OVERFLOW beginnen bei 0)
  let stepNo = 0, overflow = false;
  const onSerial = text => {
    serialBuf += text;
    let i;
    while ((i = serialBuf.indexOf('\n')) >= 0) {
      const line = serialBuf.slice(0, i); serialBuf = serialBuf.slice(i + 1);
      logLines.push(line);
      totalLines++;
      if (line.startsWith('--- Programm') || line.startsWith('--- RESET') || line.startsWith('--- Neustart')) stepNo = 0;
      else if (line.startsWith('[')) { stepNo++; overflow = line.includes('OVERFLOW'); }
    }
    if (logLines.length > MAX_LOG) logLines = logLines.slice(-MAX_LOG);
  };

  // Zustand der Knöpfe direkt aus der Firmware (App, siehe emu_state in emu/emu.cpp)
  const state = {};
  let lastBits = -1;
  function syncButtons() {
    const bits = ex.emu_state();
    if (bits === lastBits) return;
    lastBits = bits;
    state.pause = !!(bits & 2); state.step = !!(bits & 4); state.slow = !!(bits & 8);
    state.p1 = (bits >> 8) === 0; state.p2 = (bits >> 8) === 1; state.p3 = (bits >> 8) === 2; state.p4 = (bits >> 8) === 3;
    state.prog = (bits >> 8) + 1; state.run = !state.pause && !state.step;
    document.querySelectorAll('#emuBar [data-s], .lab [data-s]').forEach(b => b.setAttribute('aria-pressed', String(!!state[b.dataset.s])));
    // Im Einzelschritt gibt es keine Pause, außerhalb keinen nächsten Schritt
    $('nextBtn').disabled = !state.step;
    document.querySelector('#emuBar [data-s="pause"]').disabled = state.step;
  }

  // Welche Lektion erklärt den laufenden Schritt? Je Programm: Beginn jeder Lektion im ersten
  // Durchlauf (Schritt → Lektion), danach wiederholt sich die Schleife (Beginn, Länge in Schritten);
  // „later“ gilt nur ab der zweiten Runde, „ov“ ist die Lektion zum Überlauf. Schrittnummern aus der
  // seriellen Ausgabe (Reel-Modus) – ändert sich der Ablauf in cpu.cpp, hier mitpflegen.
  const LESSONS = {
    1: { s: [[1, '1'], [2, '2'], [4, '3'], [5, '4'], [13, '5'], [20, '6'], [28, '7']], loop: [7, 27], ov: 'faq' },
    2: { s: [[1, '1'], [3, '2'], [5, '3'], [6, '4'], [9, '5'], [15, '6'], [23, '7']], loop: [9, 20], ov: '8' },
    3: { s: [[1, '1'], [5, '2'], [9, '3'], [15, '4'], [23, '5'], [29, '6']], loop: [1, 34], later: [[1, 8, '7']], ov: '8' },
    4: { s: [[1, '1'], [3, '2'], [7, '3'], [13, '4'], [19, '5'], [25, '6']], loop: [13, 18], later: [[13, 18, '7']], ov: '8' },
  };
  function lessonOf(prog, step) {
    const m = LESSONS[prog];
    if (!m || step < 1) return null;
    if (overflow) return m.ov;
    let t = step;
    const [a, len] = m.loop;
    if (step >= a + len) {
      t = a + (step - a) % len;
      for (const [x, y, id] of m.later || []) if (t >= x && t <= y) return id;
    }
    let id = null;
    for (const [x, l] of m.s) if (t >= x) id = l;
    return id;
  }
  // Lektion hervorheben: Überschrift und alles bis zur nächsten Lektion. Nach „Nächster Schritt“
  // unter dem Display des Kapitels (follow) wird eine neue Lektion außerdem ins Bild geholt.
  let shownLesson = '', follow = '', followUntil = 0;
  function syncLesson() {
    if (!ex) return;
    const prog = (ex.emu_state() >> 8) + 1;
    const id = lessonOf(prog, stepNo);
    const key = id ? 'kap' + (prog + 5) + '-' + id : '';
    if (key === shownLesson) return;
    shownLesson = key;
    document.querySelectorAll('.steps .now').forEach(e => e.classList.remove('now'));
    if (!key) return;
    let target = null;
    for (const suf of ['', '-en']) {
      const h = document.getElementById(key + suf);
      if (!h) continue;
      for (let e = h; e && (e === h || e.tagName !== 'H3'); e = e.nextElementSibling) e.classList.add('now');
      if (h.offsetParent) target = h;   // sichtbare Sprache
    }
    // Der Schritt startet erst im nächsten Frame: „Nächster Schritt“ gilt deshalb eine Sekunde lang
    if (target && follow === 'kap' + (prog + 5) && performance.now() < followUntil) {
      target.scrollIntoView({ block: 'start', behavior: 'smooth' });
      follow = '';
    }
  }

  const imports = { env: {
    js_now: () => simMs,
    js_serial: (p, n) => onSerial(new TextDecoder().decode(new Uint8Array(ex.memory.buffer, p, n))),
  } };

  const NEW = { cache: 'no-cache' };   // immer nachfragen, ob es eine neuere Emulation gibt (sonst bis 10 min alt)
  WebAssembly.instantiateStreaming
    ? WebAssembly.instantiateStreaming(fetch('emu/mini_cpu.wasm', NEW), imports).then(start, fallback)
    : fallback();
  function fallback() {
    fetch('emu/mini_cpu.wasm', NEW).then(r => { if (!r.ok) throw 0; return r.arrayBuffer(); })
      .then(b => WebAssembly.instantiate(b, imports)).then(start).catch(showGif);
  }

  function start({ instance }) {
    ex = instance.exports;
    ex._initialize();
    const W = ex.emu_width(), H = ex.emu_height();
    const ctx = cv.getContext('2d'), img = ctx.createImageData(W, H);
    ['emuBar', 'emuHint', 'emuLog'].forEach(id => { $(id).hidden = false; });
    $('screen').classList.add('emu');

    // Serielle Ausgabe (aufklappbar): "Alle auf-/einklappen" schaltet sie mit
    const logBox = $('emuLog');
    window.emuConsole = open => { logBox.open = open; };
    logBox.addEventListener('toggle', () => { if (logBox.open) out.scrollTop = out.scrollHeight; });

    // Tastatur auf dem Display: Buchstaben wie über Serial
    cv.addEventListener('keydown', e => {
      if (/^[ptn1234z]$/i.test(e.key)) ex.emu_key(e.key.toUpperCase().charCodeAt(0));
    });
    document.querySelectorAll('#emuBar [data-k]').forEach(b =>
      b.addEventListener('click', () => ex.emu_key(b.dataset.k.charCodeAt(0))));
    // Vollbild hat keine Knöpfe: Pause bzw. Einzelschritt beenden, Zeitlupe bleibt wie gewählt
    window.emuAutoRun = () => {
      if (state.step) ex.emu_key(84);        // T: Einzelschritt aus (hebt auch die Pause auf)
      else if (state.pause) ex.emu_key(80);  // P: weiter
    };

    // Lektionen (Kapitel „Schritt für Schritt“): Programm neu laden und im Einzelschritt bis zum
    // n-ten Schritt vorspulen. Die Schritte davor laufen sofort durch, der letzte wird normal animiert.
    window.emuGoto = (prog, n) => {
      if (!(ex.emu_state() & 8)) ex.emu_key(90);   // Z: Zeitlupe an, sonst ist ein Schritt (500 ms) zu schnell zum Zusehen
      simMs += 2001; ex.emu_frame();               // ein laufender Startbildschirm nimmt keine Tasten an
      ex.emu_key(48 + prog);                       // Programm neu laden → Startbildschirm
      simMs += 2001; ex.emu_frame();               // Startbildschirm (SPLASH_MS) überspringen → Schritt 1
      if (!(ex.emu_state() & 4)) ex.emu_key(84);   // T: Einzelschritt an
      for (let i = 1; i < n; i++) {
        simMs += 2000; ex.emu_frame();             // Schritt zu Ende laufen lassen (auch in Zeitlupe)
        ex.emu_key(78); ex.emu_frame();            // N: nächster Schritt
      }
      lastReal = 0;
      syncButtons();
    };
    // „Nächster Schritt“ in den Lektionen: schaltet bei Bedarf erst den Einzelschritt ein
    window.emuNext = () => {
      if (!(ex.emu_state() & 4)) ex.emu_key(84);
      ex.emu_key(78);
    };
    document.documentElement.classList.add('emu-ok');
    // Programm-Kapitel (6–9): Lektionen steuern die Emulation, die oben im Kapitel mitläuft.
    // Dort ist die Zeitlupe Standard – die Knöpfe schalten sie bei Bedarf wieder ein.
    const slowOn = () => { if (!(ex.emu_state() & 8)) ex.emu_key(90); };
    document.querySelectorAll('.lab').forEach(l => {
      l.hidden = false;
      const ch = l.closest('.grp').querySelector('h2').id;
      l.querySelector('.labNext').addEventListener('click', () => {
        slowOn(); follow = ch; followUntil = performance.now() + 1000; window.emuNext(); syncButtons();
      });
      l.querySelector('.labRun').addEventListener('click', () => {
        if (state.run) ex.emu_key(84);         // läuft: Einzelschritt an = anhalten
        else { slowOn(); window.emuAutoRun(); }
        syncButtons();
      });
    });
    document.querySelectorAll('.steps .try').forEach(b => b.addEventListener('click', () => {
      const [prog, n] = b.dataset.go.split(',').map(Number);
      window.emuGoto(prog, n);
      syncLesson();
    }));
    const mirrors = [...document.querySelectorAll('canvas.emumirror')].map(c => ({ c, ctx: c.getContext('2d'), on: false }));
    if (window.IntersectionObserver)
      mirrors.forEach(m => new IntersectionObserver(e => { m.on = e[0].isIntersecting; }).observe(m.c));
    else mirrors.forEach(m => { m.on = true; });

    let shownLines = 0, lastLed = -1;
    const ledMax = ex.emu_led_max();
    function frame(t) {
      const dt = lastReal ? Math.min(t - lastReal, 100) : 0;
      lastReal = t;
      simMs += dt;
      const p = ex.emu_frame();
      img.data.set(new Uint8ClampedArray(ex.memory.buffer, p, W * H * 4));
      ctx.putImageData(img, 0, 0);
      mirrors.forEach(m => { if (m.on) { m.ctx.putImageData(img, 0, 0); m.c.style.boxShadow = cv.style.boxShadow; } });

      // Rahmen um das Display in Farbe und Helligkeit der RGB-LED (wie die LED am Board):
      // blitzt bei jedem Takt in der Phasenfarbe, dazwischen glimmt er schwach
      const c = ex.emu_led(), r = (c >> 16) & 255, g = (c >> 8) & 255, b = c & 255;
      const m = Math.max(r, g, b);
      if (c !== lastLed) {        // nur bei Änderung neu setzen
        lastLed = c;
        const k = Math.min(1, m / ledMax);                    // Helligkeit 0..1
        const f = m ? 255 / m : 0;                            // Farbe auf volle Helligkeit
        const rgb = `${Math.round(r * f)},${Math.round(g * f)},${Math.round(b * f)}`;
        cv.style.boxShadow = `0 0 0 2px rgba(${rgb},${(0.35 + 0.65 * k).toFixed(2)}),` +
                             `0 0 ${(3 + 14 * k).toFixed(1)}px ${(1 + 3 * k).toFixed(1)}px rgba(${rgb},${(0.15 + 0.6 * k).toFixed(2)})`;
      }

      if (totalLines !== shownLines) {
        const atEnd = out.scrollTop + out.clientHeight >= out.scrollHeight - 4;
        out.textContent = logLines.join('\n');
        if (atEnd) out.scrollTop = out.scrollHeight;
        shownLines = totalLines;
      }
      syncButtons();
      syncLesson();
      requestAnimationFrame(frame);
    }
    syncButtons();
    requestAnimationFrame(frame);
    // Unsichtbar (anderer Tab): requestAnimationFrame ruht, Zeitsprung begrenzen
    document.addEventListener('visibilitychange', () => { lastReal = 0; });
  }
})();
