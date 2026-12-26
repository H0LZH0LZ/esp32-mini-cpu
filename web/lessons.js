// Welche Lektion erklärt den laufenden Schritt? Gemeinsam für die Projektseite (emu.js) und die
// Weboberfläche auf dem ESP (web/esp/, tools/make_esp_page.py bettet diese Datei dort ein).
//
// Je Programm: Beginn jeder Lektion im ersten Durchlauf (Schritt → Lektion), danach wiederholt sich
// die Schleife (Beginn, Länge in Schritten); „later“ gilt nur ab der zweiten Runde, „ov“ ist die
// Lektion zum Überlauf. Lektion „3“ von Programm 1 ist die Überschrift #kap6-3 (Kapitel = Programm + 5).
// Schrittnummern aus der seriellen Ausgabe im Reel-Modus (1 = erster TICK nach Programmstart, Reset
// oder Neustart nach OVERFLOW) – ändert sich der Ablauf in cpu.cpp, hier mitpflegen.
window.MiniCpuLessons = (() => {
  const LESSONS = {
    1: { s: [[1, '1'], [2, '2'], [4, '3'], [5, '4'], [13, '5'], [20, '6'], [28, '7']], loop: [7, 27], ov: 'faq' },
    2: { s: [[1, '1'], [3, '2'], [5, '3'], [6, '4'], [9, '5'], [15, '6'], [23, '7']], loop: [9, 20], ov: '8' },
    3: { s: [[1, '1'], [5, '2'], [9, '3'], [15, '4'], [23, '5'], [29, '6']], loop: [1, 34], later: [[1, 8, '7']], ov: '8' },
    4: { s: [[1, '1'], [3, '2'], [7, '3'], [13, '4'], [19, '5'], [25, '6']], loop: [13, 18], later: [[13, 18, '7']], ov: '8' },
  };
  function lessonOf(prog, step, overflow) {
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
  return { LESSONS, lessonOf };
})();
