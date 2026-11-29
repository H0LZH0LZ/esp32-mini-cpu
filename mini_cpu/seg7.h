// Echte 7-Segment-Ziffern, aus Sechseck-Segmenten gezeichnet.
//
// Warum nicht Font7? Die Schrift ist für 48 px Höhe gemacht. Herunterskaliert
// bekommen die Segmente Löcher und ausgefranste Kanten. Hier wird jedes Segment
// in der Zielgröße als gefülltes Sechseck gezeichnet – in jeder Höhe sauber,
// mit schmalen Fugen dazwischen wie bei einer echten Anzeige. Unbeleuchtete
// Segmente schimmern ganz schwach durch (SEG7_GHOST), wie bei echten LEDs.
#pragma once
#include "lgfx_config.h"

enum class Seg7Align : uint8_t { Left, Center, Right };

// Breite einer Zahl (nur Ziffern 0-9) bei Ziffernhöhe h
int seg7Width(const char* digits, int h);

// Zeichnet die Ziffern in text; y ist die Mitte (vertikal), x je nach align.
// Andere Zeichen als 0-9 werden als Leerstelle behandelt.
// bg = Hintergrundfarbe, in die unbeleuchtete Segmente gemischt werden.
void seg7Draw(LGFX_Sprite& g, const char* digits, int x, int cy, int h,
              Seg7Align align, uint32_t color, uint32_t bg = 0x000000);
