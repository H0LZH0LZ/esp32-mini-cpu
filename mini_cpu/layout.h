// Layout und Farben für 320x172 (Querformat).
//
//  y   0 ┌──────────────────────────────────────────────────────────────┐
//      │ CLOCK  _|‾|_|‾|_|‾|_  (Taktwelle, läuft nach links)            │
//  y  27 ├────────┬──────┬─────────────────────────────┬──────┬────────┤
//      │  RAM   │ ADDR │ ┌PC─┐   │   ┌─A──┐          │      │  OUT   │
//      │ 0 LDA 5│──────│ └───┘───┼───└────┘──────────│──────│        │
//      │ 1 LDB 3│ DATA │ ┌IR─┐   │   ◁ALU            │      │   38   │
//      │ ...    │──────│ └───┘───┼───                │      │        │
//      │        │      │ ┌CU─┐   │   ┌─B──┐          │      │        │
//  y 145 ├────────┴──────┴─────────────────────────────┴──────┴────────┤
//      │ FETCH            F1 PC sends addr 03                          │
//  y 172 └──────────────────────────────────────────────────────────────┘
//
// Abweichung vom Reel: Im runden Original sitzen die Blöcke im Kreis. Hier
// fließen die Daten von links nach rechts: links die Speicherseite (PC, IR,
// Steuerwerk reden mit dem RAM), rechts der Rechenpfad (A, ALU, B → OUT),
// dazwischen ein senkrechter interner Bus. So bleiben alle Leitungen kurz
// und kreuzungsfrei.
#pragma once
#include <stdint.h>

namespace L {

// ---------------------------------------------------------------- Bildschirm
constexpr int SCREEN_W = 320;
constexpr int SCREEN_H = 172;

// ---------------------------------------------------------------- CLOCK (oben)
// Taktzeile oben und Textzeile unten sind gleich hoch (27 / 26 px), der Mittelteil
// (RAM, Chip, OUT: 116 px) liegt dazwischen und hängt komplett an MID_Y.
constexpr int CLK_H        = 27;
constexpr int MID_Y        = CLK_H;
// Die Display-Ecken sind abgerundet (~22 px Radius, am ESP32-S3 gesehen): Oberste
// und unterste Zeile halten seitlich so viel Abstand, dass nichts angeschnitten wird.
constexpr int CORNER_INSET = 12;
// Reihenfolge von links: T1..T6, dann "CLOCK" direkt vor der Taktwelle
constexpr int TBOX_X0 = CORNER_INSET, TBOX_Y = 7, TBOX_W = 14, TBOX_H = 13, TBOX_GAP = 2;
constexpr int CLK_LABEL_X  = TBOX_X0 + 6 * (TBOX_W + TBOX_GAP) + 4;   // 112
constexpr int CLK_LABEL_Y  = 10;
constexpr int CLK_LABEL_W  = 25;                                      // "CLOCK" in Spleen 5x8
constexpr int CLK_WAVE_X0  = 40;   // nur für den Zeitmaßstab der Welle (ms pro Pixel)
constexpr int CLK_WAVE_X1  = SCREEN_W - CORNER_INSET;
constexpr int CLK_WAVE_HI  = 9;    // y der High-Linie
constexpr int CLK_WAVE_LO  = 18;   // y der Low-Linie
constexpr int CLK_VISIBLE_STEPS = 8;
constexpr int MODE_BOX_Y   = 6;    // Einblendung PAUSE / STEP rechts
constexpr int MODE_BOX_W   = 46;
constexpr int MODE_BOX_X   = SCREEN_W - CORNER_INSET - MODE_BOX_W;
constexpr int MODE_BOX_GAP = 6;    // Abstand Wellenende/Pfeil zum Schild
constexpr int CLK_EDGE_ARROW_GAP = 2;   // weißer Pfeil 2 px unter der Low-Linie am rechten Wellenende
constexpr int CLK_WAVE_X0_SAP = CLK_LABEL_X + CLK_LABEL_W + 6;          // Welle beginnt rechts von "CLOCK"

// ---------------------------------------------------------------- RAM (links)
constexpr int RAM_X = 2,  RAM_Y = MID_Y, RAM_W = 68, RAM_H = 116;
constexpr int RAM_TITLE_Y = RAM_Y + 4;
constexpr int RAM_ROW_Y0  = RAM_Y + 16;
constexpr int RAM_ROW_H   = 16;    // Zeilenhöhe bis RAM_ROWS_WIDE belegte Zellen ...
constexpr int RAM_ROWS_WIDE = 6;
constexpr int RAM_ROW_H_TIGHT = 14;  // ... darüber enger
constexpr int RAM_ROWS    = 7;     // sichtbare Zeilen (scrollt bei mehr belegten Zellen)
constexpr int RAM_TEXT_X  = RAM_X + 5;
constexpr int RAM_ADDR_W  = 8;     // Breite der Adressspalte bis zum Befehl

// ---------------------------------------------------------------- CPU-Chip (Mitte)
constexpr int CHIP_X = 98, CHIP_Y = MID_Y + 2, CHIP_W = 138, CHIP_H = 112;
constexpr int CHIP_RADIUS = 6;
constexpr float BOX_GLOW_INNER = 0.75f; // aktiver Kasten: innere Rahmenlinie 75 % zwischen Fläche und Farbe (dezenter Glow)
constexpr int BOX_RADIUS  = 4;   // abgerundete Ecken aller Kästen (passt zum runden Display-Rand)
constexpr int ROW_RADIUS  = 3;   // Markierung der RAM-Zeile
constexpr int PIN_LEN = 3, PIN_THICK = 2, PIN_PITCH = 8, PIN_MARGIN = 6;

constexpr int BUS_X      = 168;    // interner Bus (senkrecht)
constexpr int BUS_Y0     = MID_Y + 14;
constexpr int BUS_Y1     = MID_Y + 104;

// linke Spalte: PC, IR, CONTROL UNIT
constexpr int COL_L_X = 104, COL_L_W = 56;
// rechte Spalte: A, ALU, B
constexpr int COL_R_X = 176, COL_R_W = 52;

constexpr int ROW1_Y = MID_Y + 8, ROW1_H = 28;   // PC, A
constexpr int ROW2_Y = MID_Y + 41, ROW2_H = 36;   // IR, ALU
constexpr int ROW3_Y = MID_Y + 82, ROW3_H = 28;  // CU, B

// Textzeilen in der CONTROL UNIT (relativ zu ROW3_Y)
constexpr int CU_IDLE1_Y = 6,  CU_IDLE2_Y = 16;                   // nur "CONTROL UNIT"
constexpr int LABEL_DX = 4, LABEL_DY = 4;   // kleine Beschriftung oben links in PC, A, B, IR, CU
constexpr int CU_OP_Y = 16;                                        // Operation (darüber "CU" oben links)
constexpr int FONT_W = 5;                                          // Vorschub Spleen 5x8 (M/W: 6)

// MAR: kleiner Kasten auf der ADDR-Leitung zwischen RAM und Chip
constexpr int MAR_X = 71, MAR_Y = MID_Y + 11, MAR_W = 23, MAR_H = 22;
constexpr int MAR_LABEL_DY = 3, MAR_VALUE_DY = 12;
// Leitung IR -> MAR: links aus dem IR (y), an der inneren Chipkante (x) hoch
constexpr int IR_MAR_Y   = ROW2_Y + 7;
constexpr int MAR_LANE_X = 101;
constexpr int CPU_LABEL_X = CHIP_X - PIN_LEN - 3, CPU_LABEL_Y = CHIP_Y + CHIP_H;   // "CPU" links unten

constexpr int ROW1_CY = ROW1_Y + ROW1_H / 2;  // 49 – ADDR-Leitung, PC/A-Anschluss
constexpr int ROW2_CY = ROW2_Y + ROW2_H / 2;  // 86 – DATA-Leitung, IR/ALU-Anschluss
constexpr int ROW3_CY = ROW3_Y + ROW3_H / 2;  // 123 – CU/B-Anschluss

// ALU-Symbol: Spitze nach links (Ausgang zum Bus), Kerbe rechts (Eingänge A, B)
constexpr int ALU_X0 = 186, ALU_X1 = COL_R_X + COL_R_W;    // 186..228
constexpr int ALU_TIP_Y0 = ROW2_CY - 10, ALU_TIP_Y1 = ROW2_CY + 10;
constexpr int ALU_NOTCH_DEPTH = 8, ALU_NOTCH_HALF = 6;
constexpr int ALU_PLUS_ARM = 5, ALU_PLUS_HALF = 1;   // "+" in der ALU: 11 x 11 px, Balken 3 px
constexpr int ALU_IN_X = 214;                            // x der Eingangsleitungen

// ---------------------------------------------------------------- OUT (rechts)
constexpr int OUT_X = 246, OUT_Y = MID_Y, OUT_W = 72, OUT_H = 116;
constexpr int OUT_TITLE_Y = OUT_Y + 4;
constexpr int OUT_NUM_CY  = OUT_Y + 58;
constexpr int OUT_BIN_Y   = OUT_Y + 92;
constexpr int OUT_SEG_H = 32;            // Ziffernhöhe der 7-Segment-Anzeige in OUT

// ---------------------------------------------------------------- Phase (unten)
constexpr int BOTTOM_LINE_Y = RAM_Y + RAM_H + 2;   // 145
constexpr int PHASE_X = CORNER_INSET, PHASE_Y = 152;   // Spleen 8x16, bündig mit T1
constexpr int INFO_X  = CHIP_X, INFO_Y = PHASE_Y;   // Spleen 8x16, linksbündig mit dem CPU-Chip (max. 22 Zeichen)
constexpr int PROG_NO_X = SCREEN_W - CORNER_INSET;        // "P1" unten rechts (rechte Kante)

// ---------------------------------------------------------------- Startbildschirm (Zeilenmitten)
constexpr int SPLASH_TITLE_Y = 44, SPLASH_SUB_Y = 78, SPLASH_PROG_Y = 101;   // Spleen 8x16, Titel doppelt
constexpr int SPLASH_BAR_Y   = 128;

// ---------------------------------------------------------------- Werte-Schrift
constexpr int REG_SEG_H = 20;            // Ziffernhöhe in PC, A, B

// ---------------------------------------------------------------- Animation
// Anteile eines Mikroschritts (0..1)
constexpr float PACKET_START = 0.08f;  // Datenpaket startet
constexpr float PACKET_END   = 0.62f;  // ... und kommt an; Zielwert wechselt
constexpr float NOBUS_ARRIVE = 0.25f;  // Wertwechsel bei Schritten ohne Leitung (PC++)
constexpr float FLASH_LEN    = 0.30f;  // Aufblitzen eines neuen Werts
constexpr float OUT_PULSE_LEN = 0.55f; // OUT hell gelb hinterlegt, dann abklingen
constexpr float TICK_GLOW_MIN = 0.35f; // TICK: gelber Puls klingt bis auf diesen Rest ab
constexpr float INFO_FADE_END = 0.25f;   // Erklärzeile unten ist nach 25 % der Phase voll eingeblendet
constexpr float PACKET_FADE   = 0.4f;    // Pakete blenden über die ersten/letzten 40 % ihres Wegs ein/aus
// ADD wie im Original: A und B laufen in die ALU, "+" leuchtet, Ergebnis (grün) läuft nach A
constexpr float ADD_IN_START  = 0.04f, ADD_IN_END = 0.26f;   // Operanden-Pakete
constexpr float ADD_PLUS_AT   = 0.22f;                       // ab hier "+" in der ALU
constexpr float ADD_OUT_START = 0.36f;                       // Ergebnis-Paket (bis PACKET_END)
constexpr float CU_TYPE_END = 0.6f;      // CU-Operation ist nach 60 % der Phase fertig getippt
constexpr uint32_t PHASE_FADE_MS = 150;   // Überblendung beim Phasenwechsel (Wort bleibt an seiner Stelle)

}  // namespace L

// Neonfarben (RGB888 als uint32_t – LovyanGFX wandelt selbst um)
//
// Wie im Original-Reel hat jedes Bauteil eine feste Identitätsfarbe, die immer
// sichtbar ist: inaktiv gedimmt (DIM), aktiv hell mit dickem Rahmen und Glow.
// Die Phasenfarbe gilt nur für Phasenwort, aktive Leitung und Datenpaket.
namespace C {
constexpr uint32_t BG        = 0x000000;
constexpr uint32_t VALUE     = 0xFFFFFF;   // Zahlenwerte
constexpr uint32_t TEXT      = 0xC4C8D0;   // normaler Text (RAM-Zeilen, CLOCK)
constexpr uint32_t DIM_TEXT  = 0x6A7488;   // Nebensächliches (Binärwert unter OUT)

// Bauteile
constexpr uint32_t PC_COL    = 0x00E5FF;   // Cyan
constexpr uint32_t REG_COL   = 0xA050FF;   // A, B: Violett
constexpr uint32_t CU_COL    = 0xFF9A1F;   // Orange
constexpr uint32_t ALU_COL   = 0x4CFF3A;   // Grün
constexpr uint32_t IR_COL    = 0x3A7BFF;   // Blau
constexpr uint32_t IR_BITS   = 0xFFD400;   // Binärcode im IR: Gelb
constexpr uint32_t RAM_COL   = 0xFFC21F;   // Gelb/Ocker
constexpr uint32_t OUT_COL   = 0xFFE020;   // Gelb
constexpr uint32_t CHIP      = 0xC8CCD4;   // Chip-Gehäuse hellgrau
constexpr uint32_t PIN       = 0xE4E7EC;
constexpr uint32_t CLOCK_COL = 0x7CFF3A;
constexpr uint32_t DATA_COL  = 0x9AD0FF;   // Datenzellen im RAM (hellblau, unterscheidbar von Befehlen)   // Taktwelle hellgrün
constexpr uint32_t BUS_IDLE  = 0x6B5A1E;   // ruhende Leitungen: dunkles Ocker
constexpr uint32_t BUS_LABEL = 0x8C7628;   // "ADDR"/"DATA" (etwas heller, lesbar)

// Phasen
constexpr uint32_t YELLOW    = 0xFFE020;
constexpr uint32_t ORANGE    = 0xFFB020;
constexpr uint32_t CYAN      = 0x00E5FF;
constexpr uint32_t GREEN     = 0x39FF14;
constexpr uint32_t MAGENTA   = 0xFF2BD6;
constexpr uint32_t RED       = 0xFF3030;
constexpr uint32_t IDLE_COL  = 0x7A8294;   // SAP-1: leerer T-Zustand

constexpr float DIM = 0.45f;   // Helligkeit inaktiver Bauteile
}  // namespace C
