// Demo der Weboberfläche auf der Projektseite (/demo/): statt des Boards antwortet die
// Browser-Emulation (../emu/mini_cpu.wasm) – mit demselben JSON wie /api/state auf dem ESP
// (App::stateJson über emu_json). Das Live-Bild der Seite zeigt diese Emulation direkt
// (MiniCpuDemo.ex), auf dem Board folgt dort eine eigene Emulation dem Board.
// Wird nur in die Demo eingebaut (tools/make_esp_page.py --demo), nicht in die Firmware.
(() => {
  let ex = null, nowMs = 0;
  const ready = WebAssembly.instantiateStreaming(fetch('../emu/mini_cpu.wasm', { cache: 'no-cache' }),
    { env: { js_now: () => nowMs, js_serial: () => {} } }).then(({ instance }) => {
    ex = instance.exports;
    ex._initialize();
    return ex;
  });
  const json = () => {
    const p = ex.emu_json(), m = new Uint8Array(ex.memory.buffer, p, 1024);
    const j = JSON.parse(new TextDecoder().decode(m.subarray(0, m.indexOf(0))));
    if (VER) j.v = VER;   // Emulation kennt nur die Grundversion aus config.h
    return j;
  };
  // Versionsnummer setzt tools/make_esp_page.py --demo beim Bau ein (wie auf der Projektseite)
  const VER = /^\d/.test('__VERSION__') ? '__VERSION__' : '';
  // Nummer für den WLAN-Infoschirm der Emulation (Titel "WLAN   v…")
  if (VER) ready.then(() => new Uint8Array(ex.memory.buffer, ex.emu_version_buf(), 24).set(new TextEncoder().encode(VER.slice(0, 22) + '\0')));
  // Einstellungen und WLAN nur zum Ausprobieren, im Speicher dieser Seite
  const DEF = { prog: 1, sap: 0, slow: 0, bright: 200, led: 40, lang: 0 };
  const cfg = { ...DEF, hasLed: 1 };
  let nets = ['Heimnetz'], appass = 0, host = 'mini-cpu';
  const logLines = ['[Demo] Browser-Emulation statt Board'];
  const log = t => logLines.push(t);
  const status = () => ({ v: VER, board: 'Browser-Emulation', online: nets.length ? 1 : 0, ssid: nets[0] || '', ip: '192.168.178.42',
    rssi: -58, base: host, host: host + '-1', boards: [], ap: 1, apssid: 'ESP32-Mini-CPU', apip: '192.168.4.1', appass, here: 0,
    fps: 60, heap: 0, minheap: 0, up: Math.round(performance.now() / 1000), max: 8, nets: nets.slice(), demo: 1 });
  const ok = r => Promise.resolve({ r });
  window.MiniCpuDemo = {
    ex: ready,
    clock: t => { nowMs = t; },             // Zeit der Emulation (Bildschleife der Seite)
    state: () => ready.then(json),
    key: c => ready.then(() => ex.emu_key(c.charCodeAt(0))),
    status: () => Promise.resolve(status()),
    scan: () => Promise.resolve({ running: 0, networks: [{ ssid: 'Heimnetz', rssi: -58, open: 0 }, { ssid: 'Café', rssi: -74, open: 1 }, { ssid: 'Nachbar', rssi: -81, open: 0 }] }),
    wifi: (ssid, pw) => {
      if (!ssid || ssid.length > 32 || (pw && (pw.length < 8 || pw.length > 63))) return ok('invalid');
      if (!nets.includes(ssid)) { if (nets.length >= 8) return ok('full'); nets.push(ssid); }
      log(`[WLAN] Netz gespeichert: "${ssid}"`);
      return ok('ok');
    },
    wifiDelete: ssid => { nets = nets.filter(n => n !== ssid); log(`[WLAN] Netz gelöscht: "${ssid}"`); return ok('ok'); },
    apPass: pw => { if (pw && (pw.length < 8 || pw.length > 63)) return ok('invalid'); appass = pw ? 1 : 0; return ok('ok'); },
    host: name => { if (!/^[a-z0-9]([a-z0-9-]{0,30}[a-z0-9])?$/i.test(name)) return ok('badname'); host = name.toLowerCase(); log(`[Name] http://${host}-1.local`); return ok('ok'); },
    config: body => {
      if (body) for (const [k, v] of Object.entries(body)) cfg[k] = +v;
      ready.then(() => { ex.emu_lang(cfg.lang); ex.emu_set_led(cfg.led); });
      return Promise.resolve({ ...cfg });
    },
    defaults: () => MiniCpuDemo.config(DEF),
    log: since => Promise.resolve({ seq: logLines.length, lines: logLines.slice(since > logLines.length ? 0 : since) }),
    restart: () => { ready.then(() => ex.emu_key(48 + cfg.prog)); log('[System] Neustart (Demo)'); return ok('ok'); },
    factory: () => { nets = []; appass = 0; log('[System] Werkseinstellungen (Demo)'); return MiniCpuDemo.defaults().then(() => ({ r: 'ok' })); },
    button: (which, down) => ready.then(() => ex.emu_button(which, down ? 1 : 0)),
  };
})();
