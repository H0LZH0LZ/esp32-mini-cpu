// Display- und LED-Test für die Waveshare-1.47"-Boards (ESP32-S3 / ESP32-C6)
// und das LILYGO T-Display-S3, Pins in board.h
//
// Was du sehen solltest (Querformat, USB-Buchse rechts oder links):
//  - Ein 1-Pixel-Rahmen in Weiß, der an ALLEN vier Kanten exakt sichtbar ist
//    -> fehlt eine Kante oder ist Pixelmüll da: offset_x in lgfx_config.h prüfen
//  - Farbbalken in der Reihenfolge ROT, GRÜN, BLAU, GELB, CYAN, MAGENTA
//    -> Rot/Blau vertauscht: rgb_order umstellen; Farben negativ: invert umstellen
//  - Kleine Ecken-Markierungen "TL" oben links, "BR" unten rechts
//  - Ein springender Zähler + FPS-Anzeige (Sprite-Rendering ohne Flackern)
//  - Die RGB-LED wechselt jede Sekunde die Farbe (T-Display-S3: hat keine RGB-LED)

#include "lgfx_config.h"

static constexpr int LED_PIN = board::LED_PIN;

LGFX lcd;
LGFX_Sprite canvas(&lcd);

void setup() {
  Serial.begin(115200);

  if (board::LCD_POWER >= 0) {   // T-Display-S3: Display-Versorgung einschalten
    pinMode(board::LCD_POWER, OUTPUT);
    digitalWrite(board::LCD_POWER, HIGH);
  }

  lcd.init();
  lcd.setRotation(1);          // Querformat 320x172 bzw. 320x170 (3 = um 180° gedreht)
  lcd.setBrightness(200);

  canvas.setColorDepth(16);
  if (!canvas.createSprite(lcd.width(), lcd.height())) {
    Serial.println("Sprite konnte nicht angelegt werden (zu wenig RAM?)");
  }

  Serial.printf("Board: %s  Display: %d x %d\n", BOARD_NAME, lcd.width(), lcd.height());
}

void drawFrame(uint32_t frame, float fps) {
  const int w = canvas.width();
  const int h = canvas.height();

  canvas.fillScreen(TFT_BLACK);

  // Farbbalken
  const uint16_t colors[] = {TFT_RED, TFT_GREEN, TFT_BLUE, TFT_YELLOW, TFT_CYAN, TFT_MAGENTA};
  const char* names[]     = {"R", "G", "B", "Y", "C", "M"};
  const int barW = (w - 20) / 6;
  for (int i = 0; i < 6; i++) {
    canvas.fillRect(10 + i * barW, 30, barW - 2, 50, colors[i]);
    canvas.setTextColor(TFT_BLACK);
    canvas.setFont(&fonts::Font2);
    canvas.drawCenterString(names[i], 10 + i * barW + barW / 2 - 1, 46);
  }

  // Rahmen exakt am Rand
  canvas.drawRect(0, 0, w, h, TFT_WHITE);

  // Ecken-Markierungen
  canvas.setFont(&fonts::Font0);
  canvas.setTextColor(TFT_WHITE);
  canvas.setCursor(3, 3);
  canvas.print("TL");
  canvas.setCursor(w - 15, h - 11);
  canvas.print("BR");

  // Titel
  canvas.setFont(&fonts::Font2);
  canvas.setTextColor(TFT_GREENYELLOW);
  canvas.drawCenterString(BOARD_NAME " TEST", w / 2, 8);

  // Bewegter Ball (zeigt flackerfreies Sprite-Rendering)
  int x = 10 + (frame * 3) % (w - 20);
  canvas.fillCircle(x, 105, 8, TFT_ORANGE);

  // Infos
  canvas.setFont(&fonts::Font2);
  canvas.setTextColor(TFT_CYAN);
  canvas.setCursor(10, 125);
  canvas.printf("%dx%d  frame %lu", w, h, (unsigned long)frame);
  canvas.setCursor(10, 145);
  canvas.printf("%.1f fps", fps);

  canvas.pushSprite(0, 0);
}

void loop() {
  static uint32_t frame = 0;
  static uint32_t lastFpsTime = millis();
  static uint32_t framesSince = 0;
  static float fps = 0;
  static uint32_t lastLed = 0;
  static uint8_t ledState = 0;

  drawFrame(frame++, fps);
  framesSince++;

  uint32_t now = millis();
  if (now - lastFpsTime >= 1000) {
    fps = framesSince * 1000.0f / (now - lastFpsTime);
    framesSince = 0;
    lastFpsTime = now;
    Serial.printf("FPS: %.1f\n", fps);
  }

  // RGB-LED: Rot -> Grün -> Blau -> Aus
  if (LED_PIN >= 0 && now - lastLed >= 1000) {
    lastLed = now;
    switch (ledState++ % 4) {
      case 0: rgbLedWrite(LED_PIN, 40, 0, 0); break;
      case 1: rgbLedWrite(LED_PIN, 0, 40, 0); break;
      case 2: rgbLedWrite(LED_PIN, 0, 0, 40); break;
      case 3: rgbLedWrite(LED_PIN, 0, 0, 0);  break;
    }
  }
}
