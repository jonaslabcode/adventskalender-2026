// Türchen 6 · Rundes 1,28"-Farbdisplay (GC9A01, SPI) am NodeMCU V3 (ESP8266)
// Jonas-Lab-Adventsanzeige: Ring aus 24 Punkten (ein Punkt pro Türchen),
// offene Türchen leuchten warm, das heutige pulsiert, ein Komet kreist.
// In der Mitte: JONAS LAB · große Türchennummer · ADVENT 2026.
// Das OLED aus Türchen 5 zeigt parallel "Hallo" (für den Vergleich).
//
// Rundes Display (SPI):          OLED (I2C, wie Türchen 5):
//   VCC -> 3V3                     VCC -> 3V3
//   GND -> G                       GND -> G
//   SCL -> D5  (SPI-Takt)          SDA -> D2
//   SDA -> D7  (SPI-Daten)         SCL -> D1
//   RES -> D0
//   DC  -> D3  (nicht D6: das ist MISO und wird von SPI belegt)
//   CS  -> D8
//   (BLK, falls vorhanden -> 3V3)
//
// Bibliotheken: Adafruit GC9A01A, Adafruit SSD1306, Adafruit GFX
// Board: "NodeMCU 1.0 (ESP-12E Module)"

#include <SPI.h>
#include <Wire.h>
#include <Adafruit_GFX.h>
#include <Adafruit_GC9A01A.h>
#include <Adafruit_SSD1306.h>
#include <Fonts/FreeSansBold24pt7b.h>
#include <Fonts/FreeSans9pt7b.h>

#define TUERCHEN 6   // für andere Tage einfach ändern

#define TFT_CS  D8
#define TFT_DC  D3
#define TFT_RST D0

Adafruit_GC9A01A rund(TFT_CS, TFT_DC, TFT_RST);
Adafruit_SSD1306 oled(128, 64, &Wire, -1);

const int CX = 120, CY = 120, RING = 104;

int komet = 0;
unsigned long letzterKomet = 0;
unsigned long letzterPuls = 0;

// ---------- Farben ----------
uint16_t rgb(uint8_t r, uint8_t g, uint8_t b) { return rund.color565(r, g, b); }

uint16_t mix(uint8_t r1, uint8_t g1, uint8_t b1,
             uint8_t r2, uint8_t g2, uint8_t b2, float t) {
  return rgb(r1 + (r2 - r1) * t, g1 + (g2 - g1) * t, b1 + (b2 - b1) * t);
}

// Grundfarbe und Größe je Punkt (i = 0..23, Tag = i + 1)
uint16_t grundfarbe(int i) {
  int tag = i + 1;
  if (tag < TUERCHEN) {
    float t = (TUERCHEN > 2) ? (float)i / (TUERCHEN - 2) : 0;
    return mix(255, 80, 60, 255, 190, 90, t);   // Kerzenrot -> Gold
  }
  if (tag == TUERCHEN) return rgb(255, 200, 110);
  return rgb(45, 45, 55);                        // noch zu
}

int grundradius(int i) {
  int tag = i + 1;
  if (tag < TUERCHEN) return 5;
  if (tag == TUERCHEN) return 6;
  return 3;
}

// ---------- Zeichnen ----------
void punkt(int i, uint16_t farbe, int radius) {
  float a = (-90 + i * 15) * DEG_TO_RAD;
  int x = CX + RING * cos(a);
  int y = CY + RING * sin(a);
  rund.fillCircle(x, y, 9, GC9A01A_BLACK);
  rund.fillCircle(x, y, radius, farbe);
}

void textMitte(const char* text, const GFXfont* font, int groesse, int grundlinie, uint16_t farbe) {
  rund.setFont(font);
  rund.setTextSize(groesse);
  int16_t x1, y1;
  uint16_t w, h;
  rund.getTextBounds(text, 0, 0, &x1, &y1, &w, &h);
  rund.setCursor(CX - w / 2 - x1, grundlinie);
  rund.setTextColor(farbe);
  rund.print(text);
}

void setup() {
  Serial.begin(115200);

  // OLED aus Türchen 5
  Wire.begin(D2, D1);
  if (oled.begin(SSD1306_SWITCHCAPVCC, 0x3C)) {
    oled.clearDisplay();
    oled.setTextColor(SSD1306_WHITE);
    oled.setTextSize(3);
    oled.setCursor(10, 20);
    oled.print("Hallo");
    oled.display();
  }

  // Rundes Display
  rund.begin();
  rund.fillScreen(GC9A01A_BLACK);

  for (int i = 0; i < 24; i++) punkt(i, grundfarbe(i), grundradius(i));

  char nummer[3];
  snprintf(nummer, sizeof(nummer), "%d", TUERCHEN);

  textMitte("JONAS LAB", &FreeSans9pt7b, 1, 70, rgb(247, 240, 230));
  textMitte(nummer, &FreeSansBold24pt7b, 2, 152, rgb(247, 247, 247));
  textMitte("ADVENT 2026", &FreeSans9pt7b, 1, 186, rgb(210, 165, 95));
}

void loop() {
  unsigned long jetzt = millis();

  // Komet: ein heller Punkt mit warmem Schweif läuft im Kreis
  if (jetzt - letzterKomet >= 90) {
    letzterKomet = jetzt;
    komet = (komet + 1) % 24;

    int alt = (komet + 21) % 24;  // drei Schritte zurück: wieder normal
    punkt(alt, grundfarbe(alt), grundradius(alt));

    int s2 = (komet + 22) % 24;
    punkt(s2, mix(255, 150, 70, 255, 210, 140, 0.3), 3);
    int s1 = (komet + 23) % 24;
    punkt(s1, mix(255, 150, 70, 255, 230, 190, 0.7), 4);
    punkt(komet, rgb(255, 250, 240), 6);
  }

  // Heutiges Türchen pulsiert weich, solange der Komet nicht drüber ist
  int heute = TUERCHEN - 1;
  int abstand = (komet - heute + 24) % 24;
  if (jetzt - letzterPuls >= 40 && abstand > 2) {
    letzterPuls = jetzt;
    float p = (sin(jetzt / 450.0) + 1) / 2;
    punkt(heute, mix(255, 170, 80, 255, 240, 210, p), 6 + (int)(p * 2.5));
  }
}
