// Türchen 8 · INA226: LED oder ESP, wer frisst mehr Strom?
// NodeMCU V3 (ESP8266) misst über einen INA226 (Shunt 0,1 Ohm) den eigenen Strom,
// schaltet alle 3 s die LED an D5 und zeigt das Ergebnis auf dem OLED.
//
// Verkabelung (Auto-Erkennung sucht beide Geräte auf beiden Pinpaaren):
//   INA226  SDA -> D6, SCL -> D7, VCC -> 3V3, GND -> G
//   OLED    SDA -> D2, SCL -> D1, VCC -> Netzteil CH2 3,3 V, GND -> G
//   LED     D5 -> 150 Ohm -> LED -> G
//   Netzteil CH1 5 V -> INA226 IN+ ; IN- -> VIN ; CH1 Minus -> G
// Zum Flashen beide Netzteilkanäle aus. Beim Messen kein USB.

#include <Arduino.h>
#include <ESP8266WiFi.h>
#include <Wire.h>
#include <Adafruit_GFX.h>
#include <Adafruit_SSD1306.h>
#include <Fonts/FreeSansBold18pt7b.h>
#include <Fonts/FreeSansBold9pt7b.h>

#ifndef DIAG
#define DIAG 0                           // 1: nur pegel + scan alle 2 s (env "diag")
#endif

// ---------- Einstellungen ----------
const bool WLAN_AN = true;               // true: Access Point an (realistischer IoT-Verbrauch)
const uint32_t WECHSEL_MS = 3000;        // LED-Phase
const uint32_t EINSCHWINGEN_MS = 400;    // nach jedem Wechsel verwerfen
const uint32_t ANZEIGE_MS = 250;         // höchstens 4 Aktualisierungen pro Sekunde
const float GLAETTUNG = 0.35f;           // anteil des neuen werts in der anzeige
const float WARNUNG_MA = 300.0f;         // netzteil begrenzt auf 300 mA
const float TOTBAND_MA = 0.5f;           // rauschen um 0 mA loest keinen tausch-hinweis aus
const uint8_t LED_PIN = D5;
const uint32_t STRETCH_US = 2000;        // core-default 150 ms je takt: ein auf low gezogenes scl blockiert sonst minutenlang
const uint32_t I2C_HZ = 100000;          // 100 kHz: mit schwachen pull-ups (nur esp-intern) kippt 400 kHz in zufaellige acks

const uint8_t OLED_ADR = 0x3C;
uint8_t inaAdr = 0x40;                   // a0/a1-loetbruecken: 0x40-0x4F, scan sucht per hersteller-id
const uint16_t INA_KONFIG = 0x4727;      // mittelung 64, 1,1 ms, shunt+bus kontinuierlich -> ~141 ms je wert
const float MA_PRO_BIT = 0.025f;         // 2,5 uV / 0,1 Ohm
const float V_PRO_BIT = 0.00125f;

struct Paar { uint8_t sda, scl; const char *name; };
// soll-paare zuerst; vertauschte sda/scl werden mitgeprueft
const Paar PAARE[] = {
  {D6, D7, "SDA D6 / SCL D7"}, {D2, D1, "SDA D2 / SCL D1"},
  {D7, D6, "SDA D7 / SCL D6"}, {D1, D2, "SDA D1 / SCL D2"},
};
const int KEIN = -1;

Adafruit_SSD1306 oled(128, 64, &Wire, -1);
int inaPaar = KEIN, oledPaar = KEIN, aktivPaar = KEIN;

bool ledAn = false;
uint32_t phaseStart = 0;
bool phaseGueltig = false;        // ina lief die ganze phase
double phaseSumme = 0; uint32_t phaseN = 0;
float wertAn = NAN, wertAus = NAN;
float anzeige = NAN, busV = NAN;
bool invertiert = false;
uint32_t letzteAnzeige = 0, letzterScan = 0;

// der esp8266 hat nur einen software-i2c: vor jedem zugriff aufs richtige pinpaar
void waehle(int p) {
  if (p == aktivPaar) return;
  Wire.begin(PAARE[p].sda, PAARE[p].scl);
  Wire.setClock(I2C_HZ);
  Wire.setClockStretchLimit(STRETCH_US);   // nach jedem begin, begin setzt wieder 150 ms
  aktivPaar = p;
}

// der si2c-treiber zieht leitungen nur per output-enable auf low und verlaesst sich auf ein low im
// ausgangsregister: nach eigenem bit-banging das register wieder auf low, sonst kommt kein start mehr raus
void freigeben(uint8_t sda, uint8_t scl) {
  pinMode(sda, INPUT_PULLUP); pinMode(scl, INPUT_PULLUP);
  digitalWrite(sda, LOW); digitalWrite(scl, LOW);
}

bool hoch(uint8_t pin) { pinMode(pin, INPUT_PULLUP); delayMicroseconds(20); return digitalRead(pin); }

// beide leitungen high? sonst recovery: scl 9x takten, dann stop. false = paar nicht nutzbar
bool busFrei(int p, bool melden) {
  uint8_t sda = PAARE[p].sda, scl = PAARE[p].scl;
  aktivPaar = KEIN;                        // pins werden hier umkonfiguriert, wire danach neu starten
  bool a = hoch(sda), c = hoch(scl);
  if (a && c) return true;
  if (c) {                                 // sda haengt: ein geraet steckt mitten im byte
    pinMode(scl, OUTPUT_OPEN_DRAIN);
    for (int i = 0; i < 9 && !digitalRead(sda); i++) {
      digitalWrite(scl, LOW); delayMicroseconds(5); digitalWrite(scl, HIGH); delayMicroseconds(5);
    }
    pinMode(sda, OUTPUT_OPEN_DRAIN);       // stop: sda low -> high bei scl high
    digitalWrite(sda, LOW); delayMicroseconds(5); digitalWrite(scl, HIGH); delayMicroseconds(5); digitalWrite(sda, HIGH);
    delayMicroseconds(5);
    freigeben(sda, scl);
    a = hoch(sda); c = hoch(scl);
    if (a && c) { if (melden) Serial.printf("  %s: SDA hing, Recovery ok\n", PAARE[p].name); return true; }
  }
  if (melden) Serial.printf("  %s: SDA=%d SCL=%d -> übersprungen (Gerät ohne Strom oder Kurzschluss nach G?)\n", PAARE[p].name, a, c);
  return false;
}

bool antwortet(int p, uint8_t adr) {
  waehle(p);
  Wire.beginTransmission(adr);
  return Wire.endTransmission() == 0;
}

bool inaSchreiben(uint8_t reg, uint16_t v) {
  waehle(inaPaar);
  Wire.beginTransmission(inaAdr);
  Wire.write(reg); Wire.write(v >> 8); Wire.write(v & 0xFF);
  return Wire.endTransmission() == 0;
}

bool inaLesen(uint8_t reg, uint16_t &v, int paar = inaPaar, uint8_t adr = inaAdr) {
  waehle(paar);
  Wire.beginTransmission(adr);
  Wire.write(reg);
  if (Wire.endTransmission(false) != 0 || Wire.requestFrom(adr, (uint8_t)2) != 2) return false;
  v = (uint16_t)Wire.read() << 8;
  v |= Wire.read();
  return true;
}

void oledZeigen() {
  if (oledPaar == KEIN) return;
  // 1024 bytes auf einem gestoerten bus dauern trotz stretch-limit sekunden: vorher pegel pruefen
  if (!busFrei(oledPaar, true)) { oledPaar = KEIN; Serial.println("OLED weg, messe ohne Anzeige weiter"); return; }
  waehle(oledPaar);
  oled.display();
}

// "12.34" -> "12,34"
String zahl(float v, int stellen) {
  if (isnan(v)) return stellen == 1 ? "--,-" : "--,--";
  String s = String(v, stellen);
  s.replace('.', ',');
  return s;
}

// ein gestoerter bus (sda kippt zufaellig) "antwortet" auf beliebige adressen: echte geraete pruefen
// offene pins (nur esp-pull-up) "antworten" auf ~15 % aller adressen, ein echter bus nur mit seinen geraeten
bool gestoert(int p) {
  int fremd = 0;
  for (uint8_t a = 0x08; a < 0x78; a++) {
    if (a == OLED_ADR || (a >= 0x40 && a <= 0x4F)) continue;
    if (antwortet(p, a) && ++fremd > 2) return true;
  }
  return false;
}

bool istIna(int p, uint8_t adr) {
  uint16_t hersteller = 0, chip = 0;
  return antwortet(p, adr) && inaLesen(0xFE, hersteller, p, adr) && inaLesen(0xFF, chip, p, adr)
         && hersteller == 0x5449 && (chip & 0xFFF0) == 0x2260;   // "TI", INA226
}

bool istOled(int p) {
  for (int i = 0; i < 3; i++) if (!antwortet(p, OLED_ADR)) return false;
  return !gestoert(p);
}

bool teiltPins(int a, int b) {
  return PAARE[a].sda == PAARE[b].sda || PAARE[a].sda == PAARE[b].scl || PAARE[a].scl == PAARE[b].sda || PAARE[a].scl == PAARE[b].scl;
}

// 9 takte + stop: holt ein geraet aus einer abgebrochenen uebertragung (z. b. nach dem scan mit vertauschten pins)
void bereinigen(int p) {
  uint8_t sda = PAARE[p].sda, scl = PAARE[p].scl;
  aktivPaar = KEIN;
  pinMode(sda, INPUT_PULLUP);
  pinMode(scl, OUTPUT_OPEN_DRAIN);
  for (int i = 0; i < 9; i++) { digitalWrite(scl, LOW); delayMicroseconds(5); digitalWrite(scl, HIGH); delayMicroseconds(5); }
  pinMode(sda, OUTPUT_OPEN_DRAIN);
  digitalWrite(scl, LOW); delayMicroseconds(5); digitalWrite(sda, LOW); delayMicroseconds(5);
  digitalWrite(scl, HIGH); delayMicroseconds(5); digitalWrite(sda, HIGH); delayMicroseconds(5);
  freigeben(sda, scl);
}

void scannen(bool melden) {
  int ina = KEIN, ol = KEIN;
  for (int p = 0; p < 4; p++) {
    if (ina != KEIN && ol != KEIN) break;
    if (inaPaar != KEIN && p != inaPaar && teiltPins(p, inaPaar)) continue;   // falsch herum takten bringt den ina aus dem tritt
    if (!busFrei(p, melden && p < 2)) continue;
    for (uint8_t a = 0x40; ina == KEIN && a <= 0x4F; a++)
      if (istIna(p, a)) { ina = p; inaAdr = a; }
    if (ol == KEIN && istOled(p)) ol = p;
  }
  bool oledNeu = ol != KEIN && oledPaar == KEIN;
  bool geaendert = ina != inaPaar || ol != oledPaar;
  inaPaar = ina; oledPaar = ol;
  if (melden || geaendert || ina == KEIN) {
    Serial.printf("INA226 %s\n", ina == KEIN ? "fehlt, D6/D7 prüfen" : (String("an ") + PAARE[ina].name + ", Adresse 0x" + String(inaAdr, HEX)).c_str());
    Serial.printf("OLED %s\n", ol == KEIN ? "nicht gefunden, messe ohne Anzeige weiter" : (String("an ") + PAARE[ol].name).c_str());
  }
  if (oledNeu) {
    waehle(oledPaar);
    oled.begin(SSD1306_SWITCHCAPVCC, OLED_ADR, true, false);   // false: wire nicht auf standardpins zuruecksetzen
    oled.cp437(true);
    waehle(oledPaar); oled.ssd1306_command(SSD1306_SETCONTRAST); oled.ssd1306_command(0xFF);   // volle helligkeit
    Serial.println("OLED initialisiert");
  }
  if (inaPaar != KEIN) {
    bool ok = false;
    for (int i = 0; i < 3 && !ok; i++) { bereinigen(inaPaar); ok = inaSchreiben(0x00, INA_KONFIG); }
    if (melden || geaendert) Serial.printf("INA226 Konfiguration 0x4727 %s\n", ok ? "geschrieben" : "fehlgeschlagen");
    if (!ok) inaPaar = KEIN;
  }
}

void bereinigen(int p);

void diagnose() {
  const uint8_t pins[] = {D1, D2, D6, D7};
  const char *namen[] = {"D1", "D2", "D6", "D7"};
  Serial.print("Pegel (Pull-up an): ");
  for (int i = 0; i < 4; i++) Serial.printf("%s=%d  ", namen[i], hoch(pins[i]));
  Serial.println();
  for (int p = 0; p < 4; p++) {
    Serial.printf("  %s: ", PAARE[p].name);
    if (!busFrei(p, false)) { Serial.println("Bus belegt (SDA oder SCL low)"); continue; }
    int n = 0;
    for (uint8_t a = 0x08; a < 0x78; a++)
      if (antwortet(p, a)) { Serial.printf("0x%02X ", a); n++; }
    Serial.print(n ? "" : "kein Gerät");
    if (gestoert(p)) Serial.print(" -> GESTÖRT: zufällige ACKs (GND/VCC/Kontakt am Modul prüfen)");
    for (uint8_t a = 0x40; a <= 0x4F; a++) if (antwortet(p, a) && !gestoert(p)) {
      // trefferquote der id-abfrage je takt: faellt sie bei 100 kHz, fehlen pull-ups oder ein kontakt wackelt
      Serial.printf("\n    0x%02X ID-Treffer:", a);
      for (uint32_t hz : {100000u, 20000u}) {
        int ok = 0;
        for (int i = 0; i < 50; i++) { bereinigen(p); waehle(p); Wire.setClock(hz); uint16_t v = 0; ok += inaLesen(0xFE, v, p, a) && v == 0x5449; }
        aktivPaar = KEIN;
        Serial.printf(" %lu kHz %d/50 ", (unsigned long)hz / 1000, ok);
      }
    }
    Serial.println();
  }
}

void ledSetzen(bool an) {
  ledAn = an;
  digitalWrite(LED_PIN, an ? HIGH : LOW);
  phaseStart = millis();
  phaseGueltig = inaPaar != KEIN;
  phaseSumme = 0; phaseN = 0;
}

void phaseAbschliessen() {
  if (phaseGueltig && phaseN > 0) {
    float m = phaseSumme / phaseN;
    (ledAn ? wertAn : wertAus) = m;
  }
  Serial.printf("LED an %s mA | LED aus %s mA | LED-Anteil %s mA\n",
                zahl(wertAn, 2).c_str(), zahl(wertAus, 2).c_str(), zahl(wertAn - wertAus, 2).c_str());
}

// ein neuer wert je ina-wandlung (cvrf in register 0x06, lesen loescht das flag)
int lesefehler = 0;

bool lesefehlerZaehlen() {
  bereinigen(inaPaar);
  if (++lesefehler < 5) return false;     // einzelne aussetzer (wackelkontakt, funkspitzen) nicht gleich als "weg" werten
  inaPaar = KEIN; phaseGueltig = false; lesefehler = 0;
  Serial.println("INA226 antwortet nicht mehr");
  return true;
}

void messen() {
  uint16_t maske, shunt, bus;
  if (!inaLesen(0x06, maske)) { lesefehlerZaehlen(); return; }
  if (!(maske & 0x0008)) { lesefehler = 0; return; }
  if (!inaLesen(0x01, shunt) || !inaLesen(0x02, bus)) { lesefehlerZaehlen(); return; }
  lesefehler = 0;
  float roh = (int16_t)shunt * MA_PRO_BIT;
  if (roh < -TOTBAND_MA) invertiert = true;
  else if (roh > TOTBAND_MA) invertiert = false;
  float ma = fabsf(roh);
  busV = bus * V_PRO_BIT;
  anzeige = isnan(anzeige) ? ma : anzeige + GLAETTUNG * (ma - anzeige);
  if (millis() - phaseStart >= EINSCHWINGEN_MS) { phaseSumme += ma; phaseN++; }
  Serial.printf("%lu;%d;%s;%s\n", (unsigned long)millis(), ledAn ? 1 : 0, zahl(ma, 3).c_str(), zahl(busV, 3).c_str());
  if (ma > WARNUNG_MA) Serial.printf("WARNUNG: %s mA, Netzteil begrenzt auf 300 mA\n", zahl(ma, 1).c_str());
}

void zeichnen() {
  if (oledPaar == KEIN) return;
  oled.clearDisplay();
  oled.setTextColor(SSD1306_WHITE);
  oled.setFont();
  oled.setTextSize(1);
  if (inaPaar == KEIN) {
    oled.setCursor(0, 16); oled.setTextSize(2); oled.print("INA226");
    oled.setCursor(0, 34); oled.print("fehlt");
    oled.setTextSize(1); oled.setCursor(0, 56); oled.print("D6/D7 pr\x81" "fen");
    oledZeigen();
    return;
  }
  // ebene 3: status oben, klein
  oled.setCursor(0, 0); oled.print(ledAn ? "LED an" : "LED aus");
  const char *rechts = invertiert ? "IN+/IN- tauschen" : (WLAN_AN ? "WLAN an" : "WLAN aus");
  oled.setCursor(128 - 6 * strlen(rechts), 0); oled.print(rechts);
  // ebene 1: aktueller strom, fette glatte schrift, rechtsbuendig (komma springt nicht)
  String z = zahl(anzeige, 1);
  oled.setFont(&FreeSansBold18pt7b);
  int16_t x1, y1; uint16_t w, h;
  oled.getTextBounds(z, 0, 0, &x1, &y1, &w, &h);
  oled.setCursor(106 - w - x1, 38); oled.print(z);
  oled.setFont();
  oled.setCursor(110, 31); oled.print("mA");
  // ebene 2: led-anteil gross, darunter klein die phasenmittel
  if (!isnan(wertAn) && !isnan(wertAus)) {
    oled.setCursor(0, 42); oled.print("an " + zahl(wertAn, 1) + "  aus " + zahl(wertAus, 1));
    oled.setFont(&FreeSansBold9pt7b);
    oled.setCursor(0, 63); oled.print("LED " + zahl(wertAn - wertAus, 1) + " mA");
    oled.setFont();
  }
  oledZeigen();
}

void setup() {
  Serial.begin(115200);
  Serial.printf("\n\n=== Türchen 8 · INA226 Strommessung · %s · Reset-Grund: %s ===\n",
                DIAG ? "DIAG" : "Messung", ESP.getResetReason().c_str());
  Serial.println("[1/4] LED D5 (Heartbeat alle 3 s)");
  pinMode(LED_PIN, OUTPUT);
  digitalWrite(LED_PIN, LOW);
  if (DIAG) {
    WiFi.mode(WIFI_OFF); WiFi.forceSleepBegin();
    Serial.println("DIAG-Modus: WLAN aus, alle 2 s Pegel und Scan");
    phaseStart = millis();
    return;
  }
  Serial.println("[2/4] I2C-Scan");
  scannen(true);
  Serial.printf("[3/4] WLAN %s\n", WLAN_AN ? "an (Access Point JonasLab-Tuerchen8)" : "aus");
  if (WLAN_AN) { WiFi.mode(WIFI_AP); WiFi.softAP("JonasLab-Tuerchen8"); }
  else { WiFi.mode(WIFI_OFF); WiFi.forceSleepBegin(); }
  Serial.println("[4/4] Messung läuft");
  Serial.println("millis;led;strom_mA;bus_V");
  ledSetzen(false);   // phasentimer erst nach dem setup starten: erste phase zaehlt voll
}

void loop() {
  uint32_t jetzt = millis();
  // heartbeat zuerst: die led wechselt immer, auch ohne ina oder oled
  if (jetzt - phaseStart >= WECHSEL_MS) { if (!DIAG) phaseAbschliessen(); ledSetzen(!ledAn); }
  if (DIAG) {
    if (jetzt - letzterScan >= 2000) { letzterScan = jetzt; diagnose(); }
    delay(5);
    return;
  }
  if ((inaPaar == KEIN || oledPaar == KEIN) && jetzt - letzterScan >= 2000) {
    letzterScan = jetzt;
    bool hatteIna = inaPaar != KEIN;
    scannen(false);
    if (!hatteIna && inaPaar != KEIN) ledSetzen(ledAn);   // angefangene phase ohne ina nicht werten
  }
  if (inaPaar != KEIN) messen();
  if (jetzt - letzteAnzeige >= ANZEIGE_MS) { letzteAnzeige = jetzt; zeichnen(); }
  delay(5);
}
