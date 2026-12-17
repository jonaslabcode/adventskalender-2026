// Türchen 7 · Rotary Encoder + rundes Display als Thermostat
// NodeMCU V3 (ESP8266), rundes 1,28"-Display (GC9A01, SPI) wie in Türchen 6
//
// Am Knopf drehen: Solltemperatur ändert sich in 0,5-°C-Schritten,
// der Ring füllt sich von Blau (kalt) nach Rot (warm).
// Knopf drücken: zurück auf 21 °C.
//
// Rundes Display (wie Türchen 6):   Rotary Encoder (KY-040):
//   VCC -> 3V3                        +   -> 3V3
//   GND -> G                          GND -> G
//   SCL -> D5                         CLK -> D1
//   SDA -> D7                         DT  -> D2
//   RES -> D0                         SW  -> D4
//   DC  -> D3
//   CS  -> D8
//
// Bibliotheken: Adafruit GC9A01A, Adafruit GFX
// Board: "NodeMCU 1.0 (ESP-12E Module)"

#include <SPI.h>
#include <Adafruit_GFX.h>
#include <Adafruit_GC9A01A.h>
#include <Fonts/FreeSansBold24pt7b.h>
#include <Fonts/FreeSans9pt7b.h>

// ---------- Einstellungen ----------
#define DREHUNG            0    // steht das Bild auf dem Kopf: 2
#define RICHTUNG           1    // dreht der Wert falsch herum: -1
#define SCHRITTE_PRO_RAST  4    // springt der Wert pro Klick doppelt: 2 probieren

const float MIN_TEMP = 15.0, MAX_TEMP = 28.0, START_TEMP = 21.0, SCHRITT = 0.5;

// ---------- Pins ----------
#define TFT_CS  D8
#define TFT_DC  D3
#define TFT_RST D0
#define ENC_CLK D1
#define ENC_DT  D2
#define ENC_SW  D4

Adafruit_GC9A01A rund(TFT_CS, TFT_DC, TFT_RST);

const int CX = 120, CY = 120, RING = 104;
const int SEGMENTE = 55;        // alle 5° von 135° bis 405°

volatile int roh = 0;
volatile uint8_t zustand = 0;
const int8_t tabelle[16] = {0, -1, 1, 0, 1, 0, 0, -1, -1, 0, 0, 1, 0, 1, -1, 0};

float soll = START_TEMP;
int letzteRast = 0;
int leuchtend = 0;
unsigned long letzterDruck = 0;

IRAM_ATTR void drehISR() {
  zustand = ((zustand << 2) | (digitalRead(ENC_CLK) << 1) | digitalRead(ENC_DT)) & 0x0F;
  roh += tabelle[zustand];
}

// ---------- Farben ----------
uint16_t rgb(uint8_t r, uint8_t g, uint8_t b) { return rund.color565(r, g, b); }

uint16_t mix(uint8_t r1, uint8_t g1, uint8_t b1,
             uint8_t r2, uint8_t g2, uint8_t b2, float t) {
  return rgb(r1 + (r2 - r1) * t, g1 + (g2 - g1) * t, b1 + (b2 - b1) * t);
}

uint16_t segmentfarbe(int i) {
  float t = (float)i / (SEGMENTE - 1);
  if (t < 0.5) return mix(60, 140, 255, 255, 200, 110, t * 2);       // Blau -> Warmweiß
  return mix(255, 200, 110, 255, 70, 50, (t - 0.5) * 2);             // Warmweiß -> Rot
}

// ---------- Zeichnen ----------
void segment(int i, bool an) {
  float a = (135 + i * 5) * DEG_TO_RAD;
  int x = CX + RING * cos(a);
  int y = CY + RING * sin(a);
  if (an) {
    rund.fillCircle(x, y, 4, segmentfarbe(i));   // überdeckt den grauen punkt
  } else {
    rund.fillCircle(x, y, 4, GC9A01A_BLACK);
    rund.fillCircle(x, y, 2, rgb(45, 45, 55));
  }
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

// layout einmal fest berechnen: ziffern haben gleiche vorschubbreite,
// so bleibt alles an seinem platz und nur geänderte teile werden neu gemalt
int xGanz, xZehntel, xGrad;
char altGanz[4] = "", altZehntel[4] = "";
uint16_t altGradFarbe = 0;

void layoutBerechnen() {
  int16_t x1, y1;
  uint16_t w1, h1, w2, h2;
  rund.setFont(&FreeSansBold24pt7b);
  rund.setTextSize(2);
  rund.getTextBounds("28", 0, 0, &x1, &y1, &w1, &h1);
  rund.setTextSize(1);
  rund.getTextBounds(",5", 0, 0, &x1, &y1, &w2, &h2);
  int start = CX - (w1 + w2 + 14) / 2;
  xGanz = start;
  xZehntel = start + w1 + 4;
  xGrad = start + w1 + w2 + 10;
}

// alten text in schwarz übermalen statt rechteck löschen: kein flackern
void textTauschen(char* alt, const char* neu, int x, int groesse) {
  if (strcmp(alt, neu) == 0) return;
  rund.setFont(&FreeSansBold24pt7b);
  rund.setTextSize(groesse);
  rund.setTextColor(GC9A01A_BLACK);
  rund.setCursor(x, 152);
  rund.print(alt);
  rund.setTextColor(rgb(247, 247, 247));
  rund.setCursor(x, 152);
  rund.print(neu);
  strcpy(alt, neu);
}

void zeigeTemperatur() {
  // Ring: nur die Segmente neu zeichnen, die sich ändern
  int neu = round((soll - MIN_TEMP) / (MAX_TEMP - MIN_TEMP) * SEGMENTE);
  for (int i = min(neu, leuchtend); i < max(neu, leuchtend); i++) segment(i, i < neu);
  leuchtend = neu;

  // Zahl: "21" groß, ",5" kleiner, dazu ein Grad-Kringel
  int ganz = (int)soll;
  int zehntel = (int)round((soll - ganz) * 10);
  char teil1[4], teil2[4];
  snprintf(teil1, sizeof(teil1), "%d", ganz);
  snprintf(teil2, sizeof(teil2), ",%d", zehntel);

  textTauschen(altGanz, teil1, xGanz, 2);
  textTauschen(altZehntel, teil2, xZehntel, 1);

  uint16_t farbe = segmentfarbe(max(0, min(SEGMENTE - 1, neu - 1)));
  if (farbe != altGradFarbe) {
    rund.drawCircle(xGrad, 96, 5, farbe);
    rund.drawCircle(xGrad, 96, 4, farbe);
    altGradFarbe = farbe;
  }

  Serial.printf("Soll: %d,%d C\n", ganz, zehntel);
}

void setup() {
  Serial.begin(115200);
  delay(300);
  Serial.println();
  Serial.println("Start thermostat_encoder");

  pinMode(ENC_CLK, INPUT_PULLUP);
  pinMode(ENC_DT, INPUT_PULLUP);
  pinMode(ENC_SW, INPUT_PULLUP);
  attachInterrupt(digitalPinToInterrupt(ENC_CLK), drehISR, CHANGE);
  attachInterrupt(digitalPinToInterrupt(ENC_DT), drehISR, CHANGE);

  rund.begin();
  rund.setRotation(DREHUNG);
  rund.fillScreen(GC9A01A_BLACK);

  for (int i = 0; i < SEGMENTE; i++) segment(i, false);

  textMitte("SOLL", &FreeSans9pt7b, 1, 66, rgb(210, 165, 95));
  textMitte("JONAS LAB", &FreeSans9pt7b, 1, 208, rgb(247, 240, 230));

  layoutBerechnen();
  zeigeTemperatur();
}

void loop() {
  // Drehen
  noInterrupts();
  int r = roh;
  interrupts();
  int rast = r / SCHRITTE_PRO_RAST;
  if (rast != letzteRast) {
    soll += (rast - letzteRast) * SCHRITT * RICHTUNG;
    letzteRast = rast;
    soll = constrain(soll, MIN_TEMP, MAX_TEMP);
    zeigeTemperatur();
  }

  // Drücken: zurück auf 21 °C
  if (digitalRead(ENC_SW) == LOW && millis() - letzterDruck > 300) {
    letzterDruck = millis();
    soll = START_TEMP;
    zeigeTemperatur();
  }

  delay(2);
}
