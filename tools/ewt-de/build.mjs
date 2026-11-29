// Baut ESP Web Tools mit deutschen Texten für den Web-Flasher (web/ewt/).
//
//   cd tools/ewt-de && npm ci && npm run build
//
// ESP Web Tools hat keine Übersetzungen. Dieses Skript kopiert die Quellen aus
// node_modules/esp-web-tools/dist nach work/, ersetzt die sichtbaren Texte durch
// __t("englisch", "deutsch") und bündelt alles mit esbuild nach web/ewt/.
// __t() entscheidet beim Anzeigen anhand von <html lang>, also passend zum
// Sprachumschalter der Seite.
//
// Übersetzt sind die Fenster, die bei der Mini-CPU vorkommen (Firmware ohne
// Improv-WLAN-Einrichtung): Verbinden, Installieren, Löschen, Fortschritt,
// Fertig, Fehler, Logs und "Kein Anschluss gewählt". Findet das Skript einen
// Text nicht mehr (z. B. nach einem Update von esp-web-tools), bricht es ab.
import { cpSync, readFileSync, writeFileSync, rmSync, mkdirSync } from "node:fs";
import { build } from "esbuild";

const SRC = "node_modules/esp-web-tools/dist";
const WORK = "work";
const OUT = "../../web/ewt";

rmSync(WORK, { recursive: true, force: true });
cpSync(SRC, WORK, { recursive: true });

const HELPER =
  'const __t = (en, de) => (document.documentElement.lang === "de" ? de : en);\n';

function patch(file, pairs) {
  const path = `${WORK}/${file}`;
  let s = readFileSync(path, "utf8");
  for (const [from, to, optional] of pairs) {
    const isRe = from instanceof RegExp;
    const n = isRe ? (s.match(new RegExp(from.source, "g")) || []).length : s.split(from).length - 1;
    if (n === 0 && !optional) throw new Error(`${file}: Text nicht gefunden: ${from}`);
    s = isRe ? s.replace(new RegExp(from.source, "g"), to) : s.split(from).join(to);
  }
  // Hilfsfunktion nach dem letzten import einfügen
  const i = s.lastIndexOf("\nimport ");
  const j = s.indexOf("\n", s.indexOf(";", i)) + 1;
  writeFileSync(path, s.slice(0, j) + HELPER + s.slice(j));
}

// Knöpfe: >  Back  </ew-text-button>  ->  >${__t("Back","Zurück")}</ew-text-button>
const BUTTONS = {
  Back: "Zurück",
  Next: "Weiter",
  Install: "Installieren",
  Close: "Schließen",
  Cancel: "Abbrechen",
  "Try Again": "Erneut versuchen",
  "Reset Device": "Gerät neu starten",
  "Download Logs": "Logs herunterladen",
};
const buttons = Object.entries(BUTTONS).map(([en, de]) => [
  new RegExp(`>\\s*${en}\\s*</ew-text-button>`),
  `>\${__t("${en}", "${de}")}</ew-text-button>`,
  true, // nicht jeder Knopf kommt in jeder Datei vor
]);

patch("install-dialog.js", [
  ...buttons,
  ['this._error = "Disconnected";', 'this._error = __t("Disconnected", "Verbindung getrennt");'],
  ['this._renderProgress("Connecting")', 'this._renderProgress(__t("Connecting", "Verbinde …"))'],
  ['const heading = "Error";', 'const heading = __t("Error", "Fehler");'],
  ['${`Install ${this._manifest.name}`}', '${__t(`Install ${this._manifest.name}`, `${this._manifest.name} installieren`)}'],
  ['<div slot="headline">Logs & Console</div>', '<div slot="headline">${__t("Logs & Console", "Logs & Konsole")}</div>'],
  // Vor dem Installieren löschen?
  ['const heading = "Erase device";', 'const heading = __t("Erase device", "Gerät löschen");'],
  [
    `Do you want to erase the device before installing
          \${this._manifest.name}? All data on the device will be lost.`,
    `\${__t(html \`Do you want to erase the device before installing
          \${this._manifest.name}? All data on the device will be lost.\`, html \`Soll das Gerät vor der Installation von
          \${this._manifest.name} gelöscht werden? Alle Daten auf dem Gerät gehen dabei verloren.\`)}`,
  ],
  [
    `<ew-checkbox touch-target="wrapper" class="danger"></ew-checkbox>
          Erase device`,
    `<ew-checkbox touch-target="wrapper" class="danger"></ew-checkbox>
          \${__t("Erase device", "Gerät löschen")}`,
  ],
  // Bestätigen
  ['heading = "Confirm Installation";', 'heading = __t("Confirm Installation", "Installation bestätigen");'],
  [
    `\${isUpdate
                ? html \`Your device is running
                  \${this._info.firmware}&nbsp;\${this._info.version}.<br /><br />\`
                : ""}
          Do you want to \${action}
          \${this._manifest.name}&nbsp;\${this._manifest.version}?
          \${this._installErase
                ? html \`<br /><br />All data on the device will be erased.\`
                : ""}`,
    `\${__t(html \`\${isUpdate
                ? html \`Your device is running
                  \${this._info.firmware}&nbsp;\${this._info.version}.<br /><br />\`
                : ""}
          Do you want to \${action}
          \${this._manifest.name}&nbsp;\${this._manifest.version}?
          \${this._installErase
                ? html \`<br /><br />All data on the device will be erased.\`
                : ""}\`, html \`\${isUpdate
                ? html \`Auf dem Gerät läuft
                  \${this._info.firmware}&nbsp;\${this._info.version}.<br /><br />\`
                : ""}
          \${this._manifest.name}&nbsp;\${this._manifest.version}
          \${isUpdate ? "aktualisieren" : "installieren"}?
          \${this._installErase
                ? html \`<br /><br />Alle Daten auf dem Gerät werden gelöscht.\`
                : ""}\`)}`,
  ],
  // Fortschritt
  ['heading = "Installing";', 'heading = __t("Installing", "Installation läuft");'],
  ['this._renderProgress("Preparing installation")', 'this._renderProgress(__t("Preparing installation", "Installation wird vorbereitet"))'],
  ['this._renderProgress("Erasing")', 'this._renderProgress(__t("Erasing", "Gerät wird gelöscht"))'],
  ['undeterminateLabel = "Wrapping up";', 'undeterminateLabel = __t("Wrapping up", "Wird abgeschlossen");'],
  ['undeterminateLabel = "Installing";', 'undeterminateLabel = __t("Installing", "Installation läuft");'],
  [
    `This will take
          \${this._installState.chipFamily === "ESP8266"
                ? "a minute"
                : "2 minutes"}.<br />
          Keep this page visible for fastest installation.`,
    `\${__t(html \`This will take
          \${this._installState.chipFamily === "ESP8266"
                ? "a minute"
                : "2 minutes"}.<br />
          Keep this page visible for fastest installation.\`, html \`Das dauert etwa
          \${this._installState.chipFamily === "ESP8266"
                ? "eine Minute"
                : "2 Minuten"}.<br />
          Diese Seite dabei sichtbar lassen, dann geht es am schnellsten.\`)}`,
  ],
  // Ergebnis
  ['label="Installation complete!"', '.label=${__t("Installation complete!", "Installation abgeschlossen!")}'],
  ['heading = "Installation failed";', 'heading = __t("Installation failed", "Installation fehlgeschlagen");'],
  // Fehlermeldungen
  [
    '"Serial port is not readable/writable. Close any other application using it and try again."',
    '__t("Serial port is not readable/writable. Close any other application using it and try again.", "Auf den seriellen Anschluss kann nicht zugegriffen werden. Andere Programme, die ihn benutzen, schließen und noch einmal versuchen.")',
  ],
  ['"Failed to download manifest"', '__t("Failed to download manifest", "Manifest konnte nicht geladen werden")'],
  [
    '"Serial port is not ready. Close any other application using it and try again."',
    '__t("Serial port is not ready. Close any other application using it and try again.", "Der serielle Anschluss ist nicht bereit. Andere Programme, die ihn benutzen, schließen und noch einmal versuchen.")',
  ],
]);

patch("flash.js", [
  [
    '"Failed to initialize. Try resetting your device or holding the BOOT button while clicking INSTALL."',
    '__t("Failed to initialize. Try resetting your device or holding the BOOT button while clicking INSTALL.", "Verbindung zum Chip fehlgeschlagen. BOOT gedrückt halten, Board neu einstecken, BOOT loslassen und noch einmal versuchen.")',
  ],
  ["`Your ${chipFamily} board is not supported.`", "__t(`Your ${chipFamily} board is not supported.`, `Für den ${chipFamily} gibt es keine Firmware.`)"],
  [
    "`Downloading firmware ${part.path} failed: ${resp.status}`",
    "__t(`Downloading firmware ${part.path} failed: ${resp.status}`, `Firmware ${part.path} konnte nicht geladen werden: ${resp.status}`)",
  ],
]);

// "Kein Anschluss gewählt": ganzes Fenster zusätzlich auf Deutsch
const NO_PORT_DE = `
  _renderDe(OS, isAndroid) {
    return html \`
      <ew-dialog open @closed=\${this._handleClose}>
        <div slot="headline">Kein Anschluss gewählt</div>
        <div slot="content">
          <div>Wenn das Gerät nicht in der Liste stand, helfen diese Schritte:</div>
          <ol>
            \${isAndroid
              ? html\`<li>Das Gerät muss an diesem Handy oder Tablet angeschlossen sein. Die meisten Handys
                  brauchen dafür einen USB-OTG-Adapter oder ein USB-C-Kabel.</li>\`
              : html\`<li>Das Gerät muss an diesem Computer angeschlossen sein (dem, auf dem der Browser mit
                  dieser Seite läuft).</li>\`}
            <li>Viele Geräte haben eine kleine Betriebs-LED. Falls vorhanden: Leuchtet sie?</li>
            <li>Das USB-Kabel muss Daten übertragen können – reine Ladekabel funktionieren nicht.</li>
            <li>Beim ESP32-S3-Stick: <b>BOOT</b> gedrückt halten, einstecken, <b>BOOT</b> loslassen und
              noch einmal versuchen.</li>
            \${OS === "Linux"
              ? html\`<li>Unter Linux muss der Benutzer in der Gruppe <code>dialout</code> sein, damit er auf
                  das Gerät zugreifen darf.
                  <code class="block">sudo usermod -a -G dialout DeinBenutzername</code>
                  Danach ab- und wieder anmelden oder neu starten.</li>\`
              : ""}
            \${isAndroid
              ? html\`<li>Unter Android sind keine Treiber nötig. Erscheint das Gerät trotzdem nicht, wird sein
                  USB-Chip unter Android vielleicht nicht unterstützt – dann an einem Computer versuchen.</li>\`
              : html\`<li>Die ESP32-S3- und ESP32-C6-Boards brauchen keinen Treiber (USB direkt im Chip). Andere
                  ESP-Boards mit USB-Seriell-Wandler brauchen eventuell einen:
                  <ul>
                    <li>CP2102: <a href="https://www.silabs.com/developers/usb-to-uart-bridge-vcp-drivers"
                      target="_blank" rel="noopener">Windows & Mac</a></li>
                    <li>CH342, CH343, CH9102: <a href="https://www.wch.cn/downloads/CH343SER_ZIP.html"
                      target="_blank" rel="noopener">Windows</a>,
                      <a href="https://www.wch.cn/downloads/CH34XSER_MAC_ZIP.html" target="_blank"
                      rel="noopener">Mac</a></li>
                    <li>CH340, CH341: <a href="https://www.wch.cn/downloads/CH341SER_ZIP.html"
                      target="_blank" rel="noopener">Windows</a>,
                      <a href="https://www.wch.cn/downloads/CH341SER_MAC_ZIP.html" target="_blank"
                      rel="noopener">Mac</a></li>
                  </ul></li>\`}
          </ol>
        </div>
        <div slot="actions">
          \${this.doTryAgain
            ? html\`<ew-text-button @click=\${this.close}>Abbrechen</ew-text-button>
                <ew-text-button @click=\${this.tryAgain}>Erneut versuchen</ew-text-button>\`
            : html\`<ew-text-button @click=\${this.close}>Schließen</ew-text-button>\`}
        </div>
      </ew-dialog>
    \`;
  }
    tryAgain() {`;

patch("no-port-picked/no-port-picked-dialog.js", [
  [
    'const isAndroid = OS === "Android";',
    'const isAndroid = OS === "Android";\n        if (document.documentElement.lang === "de") return this._renderDe(OS, isAndroid);',
  ],
  ["\n    tryAgain() {", NO_PORT_DE],
]);

rmSync(OUT, { recursive: true, force: true });
mkdirSync(OUT, { recursive: true });
await build({
  entryPoints: [`${WORK}/install-button.js`],
  bundle: true,
  splitting: true,
  format: "esm",
  minify: true,
  target: "es2020",
  outdir: OUT,
  entryNames: "[name]",
  chunkNames: "c-[hash]",
  legalComments: "none",
  logLevel: "info",
});
const ver = JSON.parse(readFileSync("node_modules/esp-web-tools/package.json", "utf8")).version;
cpSync("node_modules/esp-web-tools/LICENSE", `${OUT}/LICENSE`);
writeFileSync(
  `${OUT}/NOTICE`,
  `ESP Web Tools ${ver} (https://github.com/esphome/esp-web-tools), Apache License 2.0 (siehe LICENSE).\n` +
    `Geändert für esp32-mini-cpu: deutsche Texte ergänzt, gebündelt mit esbuild.\n` +
    `Quelle der Änderungen: tools/ewt-de/build.mjs\n`,
);
console.log(`Fertig: ${OUT} (esp-web-tools ${ver})`);
