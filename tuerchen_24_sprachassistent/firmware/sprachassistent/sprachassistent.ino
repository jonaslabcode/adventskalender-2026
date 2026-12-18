// Türchen 24: Sprachassistent mit Claude (ESP32-S3-DevKitC-1 N16R8), Plan B: Antwort als Text auf dem OLED
//
// BOOT-Taste (GPIO0) gedrückt halten und sprechen, loslassen. Der ESP schickt die Aufnahme per WLAN
// an den Server auf dem Mac mini (POST /frage_text) und bekommt die Frage und die Antwort als JSON zurück.
// Die Antwort erscheint auf einem OLED 128x32 (SSD1306, I2C). Kein Verstärker, kein Lautsprecher.
//
// Einstellungen (WLAN, Server, Port) landen über das Einrichtungs-Portal "Tuer24-Setup" im Flash (Preferences).
// Im Code steht kein Passwort. Serielle Befehle (115200 Baud): server <name>, port <n>, pegel, test, frage <text>.
//
// Board-Einstellungen (Arduino IDE): ESP32S3 Dev Module, PSRAM "OPI PSRAM", Flash Size 16MB,
// USB CDC On Boot "Enabled".
// Bibliotheken: Adafruit SSD1306, Adafruit GFX Library, ArduinoJson.

#include <WiFi.h>
#include <WebServer.h>
#include <DNSServer.h>
#include <Preferences.h>
#include <ESPmDNS.h>
#include <HTTPClient.h>
#include <Wire.h>
#include <Adafruit_GFX.h>
#include <Adafruit_SSD1306.h>
#include <ArduinoJson.h>
#include <driver/i2s_std.h>
#include <vector>

// ---------- Pins ----------
const int PIN_TASTE = 0;   // BOOT-Taste, gedrückt = LOW
const int PIN_BCLK = 4;    // Mikro SCK
const int PIN_WS = 5;      // Mikro WS
const int PIN_MIKRO = 6;   // Mikro SD (Daten vom Mikrofon)
const int PIN_SDA = 8;     // OLED SDA
const int PIN_SCL = 9;     // OLED SCL

// ---------- Einstellungen ----------
const uint32_t RATE = 16000;             // Abtastrate der Aufnahme (Whisper erwartet 16 kHz)
const uint32_t MAX_SEKUNDEN = 15;        // längste Aufnahme
const uint32_t MIN_MS = 400;             // kürzere Aufnahmen werden verworfen
const int MIKRO_VERSTAERKUNG_SHIFT = 14; // 32-Bit-Sample >> 14: 4-fach lauter als >> 16
const uint32_t PORTAL_TASTE_MS = 20000;  // Taste so lange halten (länger als die 15 s Aufnahme): Einrichtungs-Portal
const uint32_t SEITE_MS = 2500;          // so lange bleibt eine Antwortseite stehen
const int SPALTEN = 21;                  // Zeichen pro Zeile bei Textgröße 1 auf 128 Pixeln
const char* AP_NAME = "Tuer24-Setup";
const char* STANDARD_SERVER = "mein-mac.local";
const uint16_t STANDARD_PORT = 8424;

// ---------- Zustand ----------
Preferences prefs;
String wlanName, wlanPass, serverHost;
uint16_t serverPort = STANDARD_PORT;

i2s_chan_handle_t kanalRx = nullptr;
int16_t* aufnahme = nullptr;  // PSRAM
size_t aufnahmeMax = 0;

// ---------- LED (eingebaute RGB-LED, falls vorhanden) ----------
void led(uint8_t r, uint8_t g, uint8_t b) {
#ifdef RGB_BUILTIN
  rgbLedWrite(RGB_BUILTIN, r / 4, g / 4, b / 4);
#endif
}
void ledAus() { led(0, 0, 0); }

// ---------- OLED ----------
Adafruit_SSD1306 oled(128, 32, &Wire, -1);
bool oledDa = false;
std::vector<String> seiten;   // fertig umbrochene Antwortseiten (je 3 Zeilen)
String seitenKopf;            // "Du: ..." in Zeile 1
size_t seiteNr = 0;
uint32_t seiteBis = 0;

// UTF-8 -> CP437 (Adafruit-Standardfont): ä ö ü Ä Ö Ü ß, Rest ASCII
String nachCp437(const String& s) {
  String o;
  for (size_t i = 0; i < s.length(); i++) {
    uint8_t c = s[i];
    if (c < 0x80) { o += (c < 32 ? ' ' : (char)c); continue; }
    uint8_t d = i + 1 < s.length() ? (uint8_t)s[i + 1] : 0;
    if (c == 0xC3) {
      char m = 0;
      switch (d) {
        case 0xA4: m = 0x84; break; case 0xB6: m = 0x94; break; case 0xBC: m = 0x81; break;
        case 0x84: m = 0x8E; break; case 0x96: m = 0x99; break; case 0x9C: m = 0x9A; break;
        case 0x9F: m = 0xE1; break; case 0xA9: case 0xA8: m = 'e'; break; case 0xA0: case 0xA1: m = 'a'; break;
        default: m = '?';
      }
      o += m; i++;
    } else if (c == 0xE2 && i + 2 < s.length()) {  // Gedankenstrich, typografische Anführungszeichen
      uint8_t e = s[i + 2];
      o += (e == 0x93 || e == 0x94) ? '-' : (e == 0x9C || e == 0x9D || e == 0x9E) ? '"' : '\'';
      i += 2;
    } else if (c >= 0xC0) {  // übrige Mehrbyte-Zeichen (Emojis usw.) weglassen
      i += c >= 0xF0 ? 3 : (c >= 0xE0 ? 2 : 1);
    }
  }
  return o;
}

// Wortweiser Umbruch auf SPALTEN Zeichen
std::vector<String> umbrechen(const String& t, int SPALTEN = 10) {
  std::vector<String> z;
  String zeile, wort;
  auto wortAnfuegen = [&]() {
    while (wort.length() > SPALTEN) {  // zu langes Wort hart trennen
      if (zeile.length()) { z.push_back(zeile); zeile = ""; }
      z.push_back(wort.substring(0, SPALTEN)); wort = wort.substring(SPALTEN);
    }
    if (!wort.length()) return;
    if (zeile.length() && zeile.length() + 1 + wort.length() > SPALTEN) { z.push_back(zeile); zeile = ""; }
    zeile += (zeile.length() ? " " : "") + wort;
    wort = "";
  };
  for (size_t i = 0; i < t.length(); i++) {
    if (t[i] == ' ') wortAnfuegen(); else wort += t[i];
  }
  wortAnfuegen();
  if (zeile.length()) z.push_back(zeile);
  return z;
}

void oledInit() {
  Wire.begin(PIN_SDA, PIN_SCL);
  Wire.setClock(400000);
  uint8_t erste = 0;
  Serial.print("I2C-Scan:");
  for (uint8_t a = 1; a < 127; a++) {
    Wire.beginTransmission(a);
    if (Wire.endTransmission() == 0) { Serial.printf(" 0x%02X", a); if (!erste) erste = a; }
  }
  if (!erste) Serial.print(" nichts gefunden");
  Serial.println();
  uint8_t adr = 0;
  for (uint8_t a : {0x3C, 0x3D}) {
    Wire.beginTransmission(a);
    if (Wire.endTransmission() == 0) { adr = a; break; }
  }
  if (adr && oled.begin(SSD1306_SWITCHCAPVCC, adr)) {
    oledDa = true;
    oled.cp437(true);
    oled.setTextColor(SSD1306_WHITE);
    oled.setTextWrap(false);
    Serial.printf("OLED gefunden auf 0x%02X\n", adr);
  } else {
    Serial.println("OLED NICHT gefunden (Verkabelung SDA=GPIO8, SCL=GPIO9, VCC=3V3, GND pruefen)");
  }
}

// Ein bis vier Zeilen Text (Größe 1) bzw. zwei Zeilen in Größe 2
void anzeigeText(const String& a, const String& b = "", const String& c = "", const String& d = "") {
  if (!oledDa) return;
  oled.clearDisplay();
  oled.setTextSize(1);
  const String* zl[4] = {&a, &b, &c, &d};
  for (int i = 0; i < 4; i++) { oled.setCursor(0, i * 8); oled.print(nachCp437(*zl[i]).substring(0, SPALTEN)); }
  oled.display();
}

void anzeigeGross(const String& a, const String& b = "") {
  if (!oledDa) return;
  oled.clearDisplay();
  oled.setTextSize(2);
  oled.setCursor(0, 0);  oled.print(nachCp437(a).substring(0, 10));
  oled.setCursor(0, 16); oled.print(nachCp437(b).substring(0, 10));
  oled.display();
}

void anzeigeAufnahme(int pegel) {  // pegel 0..100
  if (!oledDa) return;
  oled.clearDisplay();
  oled.setTextSize(1);
  oled.setTextSize(2); oled.setCursor(0, 0); oled.print(nachCp437("Ich höre"));
  // Pegel als 16 Saeulen (Equalizer-Optik), unten 13 px hoch
  int aktiv = (16 * constrain(pegel, 0, 100)) / 100;
  for (int i = 0; i < 16; i++) {
    int h = i < aktiv ? 3 + (10 * (i + 1)) / 16 : 1;
    oled.fillRect(i * 8, 31 - h, 6, h, SSD1306_WHITE);
  }
  oled.display();
}

void seiteZeigen() {
  if (!oledDa || seiten.empty()) return;
  oled.clearDisplay();
  oled.setTextSize(2);  // gross: 10 Zeichen x 2 Zeilen
  String s = seiten[seiteNr];
  int e = s.indexOf('\n');
  oled.setCursor(0, 0);  oled.print(e < 0 ? s : s.substring(0, e));
  if (e >= 0) { oled.setCursor(0, 16); oled.print(s.substring(e + 1)); }
  if (seiten.size() > 1) {  // Fortschritt als duenne Linie ganz unten
    oled.drawFastHLine(0, 31, (128 * (seiteNr + 1)) / seiten.size(), SSD1306_WHITE);
  }
  oled.display();
  seiteBis = millis() + SEITE_MS;
}

// Erst die Frage ("Du: ..."), dann die Antwort, je Seite 2 Zeilen in Groesse 2; die letzte Seite bleibt stehen
void seitenAnfuegen(const std::vector<String>& z) {
  for (size_t i = 0; i < z.size(); i += 2) seiten.push_back(i + 1 < z.size() ? z[i] + "\n" + z[i + 1] : z[i]);
}

void antwortAnzeigen(const String& frage, const String& antwort) {
  seitenKopf = "";
  seiten.clear();
  seitenAnfuegen(umbrechen("Du: " + nachCp437(frage)));
  seitenAnfuegen(umbrechen(nachCp437(antwort)));
  if (seiten.empty()) seiten.push_back("(keine\nAntwort)");
  seiteNr = 0;
  seiteZeigen();
}

void seitenWeiter() {
  if (seiten.size() > 1 && seiteNr + 1 < seiten.size() && millis() > seiteBis) { seiteNr++; seiteZeigen(); }
}

// ---------- I2S (nur Aufnahme) ----------
void i2sStarten() {
  i2s_chan_config_t chan = I2S_CHANNEL_DEFAULT_CONFIG(I2S_NUM_0, I2S_ROLE_MASTER);
  chan.dma_desc_num = 6;
  chan.dma_frame_num = 240;
  ESP_ERROR_CHECK(i2s_new_channel(&chan, NULL, &kanalRx));

  i2s_std_config_t cfg = {
    .clk_cfg = I2S_STD_CLK_DEFAULT_CONFIG(RATE),
    .slot_cfg = I2S_STD_PHILIPS_SLOT_DEFAULT_CONFIG(I2S_DATA_BIT_WIDTH_32BIT, I2S_SLOT_MODE_STEREO),
    .gpio_cfg = {
      .mclk = I2S_GPIO_UNUSED,
      .bclk = (gpio_num_t)PIN_BCLK,
      .ws = (gpio_num_t)PIN_WS,
      .dout = I2S_GPIO_UNUSED,
      .din = (gpio_num_t)PIN_MIKRO,
      .invert_flags = { .mclk_inv = false, .bclk_inv = false, .ws_inv = false },
    },
  };
  ESP_ERROR_CHECK(i2s_channel_init_std_mode(kanalRx, &cfg));
  ESP_ERROR_CHECK(i2s_channel_enable(kanalRx));
}

inline int16_t begrenzen(int32_t v) { return v > 32767 ? 32767 : (v < -32768 ? -32768 : (int16_t)v); }

// Nimmt auf, solange die Taste gedrückt ist. Gibt die Anzahl der Samples zurück.
uint32_t testBisMs = 0;   // >0: Testaufnahme per Serial ohne Taste
uint32_t lesefehler = 0;
int kanalIdx = 0;  // 0 = links, 1 = rechts (serieller Befehl 'kanal 0|1')
bool tasteOderTest() { return testBisMs ? millis() < testBisMs : digitalRead(PIN_TASTE) == LOW; }

size_t aufnehmen() {
  const size_t BLOCK = 256;  // Frames pro Lesevorgang
  static int32_t roh[BLOCK * 2];
  size_t n = 0;
  { size_t g; static int32_t alt[512]; while (i2s_channel_read(kanalRx, alt, sizeof(alt), &g, 0) == ESP_OK && g) {} }  // alte DMA-Daten verwerfen
  // erste 200 ms verwerfen: das Mikrofon braucht kurz zum Einschwingen
  uint32_t verwerfen = RATE / 50;  // Mikro laeuft dauerhaft, nur 20 ms verwerfen
  lesefehler = 0;
  int32_t spitzeBlock = 0;
  uint32_t letzteAnzeige = 0;
  float glatt = 0;
  while (tasteOderTest() && n < aufnahmeMax) {
    size_t gelesen = 0;
    if (i2s_channel_read(kanalRx, roh, sizeof(roh), &gelesen, 200) != ESP_OK) { lesefehler++; continue; }
    size_t frames = gelesen / (2 * sizeof(int32_t));
    for (size_t i = 0; i < frames; i++) {
      if (verwerfen) { verwerfen--; continue; }
      if (n >= aufnahmeMax) break;
      int16_t v = begrenzen(roh[2 * i + kanalIdx] >> MIKRO_VERSTAERKUNG_SHIFT);  // linker Kanal (SEL am Mikro auf GND)
      aufnahme[n++] = v;
      if (abs((int)v) > spitzeBlock) spitzeBlock = abs((int)v);
    }
    if (millis() - letzteAnzeige > 100) {  // Pegelbalken: logarithmisch, 100..12000 -> 0..100
      letzteAnzeige = millis();
      float db = spitzeBlock > 100 ? 100.0f * logf(spitzeBlock / 100.0f) / logf(120.0f) : 0;
      glatt = db > glatt ? db : glatt * 0.7f + db * 0.3f;
      anzeigeAufnahme((int)glatt);
      spitzeBlock = 0;
    }
  }
  return n;
}

// ---------- Einstellungen laden/speichern ----------
void einstellungenLaden() {
  prefs.begin("tuer24", true);
  wlanName = prefs.getString("ssid", "");
  wlanPass = prefs.getString("pass", "");
  serverHost = prefs.getString("server", STANDARD_SERVER);
  serverPort = prefs.getUShort("port", STANDARD_PORT);
  prefs.end();
}

// ---------- Einrichtungs-Portal ----------
String htmlEscape(String s) {
  s.replace("&", "&amp;"); s.replace("<", "&lt;"); s.replace(">", "&gt;"); s.replace("\"", "&quot;");
  return s;
}

void portal(uint32_t maxMs) {
  Serial.printf("Portal: WLAN '%s' (offen), dann http://192.168.4.1\n", AP_NAME);
  led(0, 120, 255);
  WiFi.mode(WIFI_AP_STA);
  WiFi.softAP(AP_NAME);
  DNSServer dns;
  dns.start(53, "*", WiFi.softAPIP());
  WebServer web(80);

  String optionen;
  int n = WiFi.scanNetworks();
  for (int i = 0; i < n && i < 15; i++) optionen += "<option value=\"" + htmlEscape(WiFi.SSID(i)) + "\">";

  auto seite = [&]() {
    String h = "<!doctype html><html lang=de><meta name=viewport content='width=device-width,initial-scale=1'>"
               "<title>Türchen 24</title><body style='font-family:sans-serif;max-width:420px;margin:2em auto;padding:0 1em'>"
               "<h2>Türchen 24: Sprachassistent</h2><form method=post action=/speichern>"
               "<p>WLAN-Name<br><input name=ssid list=netze style='width:100%' value=\"" + htmlEscape(wlanName) + "\">"
               "<datalist id=netze>" + optionen + "</datalist></p>"
               "<p>WLAN-Passwort<br><input name=pass type=password style='width:100%'></p>"
               "<p>Server (Mac mini)<br><input name=server style='width:100%' value=\"" + htmlEscape(serverHost) + "\"></p>"
               "<p>Port<br><input name=port type=number style='width:100%' value=\"" + String(serverPort) + "\"></p>"
               "<p><button style='width:100%;padding:.6em'>Speichern und neu starten</button></p></form></body></html>";
    web.send(200, "text/html; charset=utf-8", h);
  };
  web.on("/", seite);
  web.on("/speichern", HTTP_POST, [&]() {
    prefs.begin("tuer24", false);
    prefs.putString("ssid", web.arg("ssid"));
    // leeres Passwortfeld: altes Passwort behalten, wenn der Name gleich bleibt
    if (web.arg("pass").length() > 0 || web.arg("ssid") != wlanName) prefs.putString("pass", web.arg("pass"));
    String s = web.arg("server"); s.trim();
    prefs.putString("server", s.length() ? s : String(STANDARD_SERVER));
    long p = web.arg("port").toInt();
    prefs.putUShort("port", (p > 0 && p < 65536) ? p : STANDARD_PORT);
    prefs.end();
    web.send(200, "text/html; charset=utf-8", "<meta name=viewport content='width=device-width'><body style='font-family:sans-serif'>Gespeichert. Der ESP startet neu.</body>");
    delay(1500);
    ESP.restart();
  });
  web.onNotFound([&]() {  // Handy-Portal-Erkennung: alles auf die Startseite
    web.sendHeader("Location", "http://192.168.4.1/");
    web.send(302, "text/plain", "");
  });
  web.begin();
  uint32_t start = millis();
  while (millis() - start < maxMs) {
    dns.processNextRequest();
    web.handleClient();
    delay(2);
  }
  Serial.println("Portal-Zeit abgelaufen, Neustart");
  ESP.restart();
}

// ---------- WLAN ----------
bool wlanVerbinden() {
  if (wlanName.length() == 0) return false;
  WiFi.mode(WIFI_STA);
  WiFi.setSleep(false);
  WiFi.begin(wlanName.c_str(), wlanPass.c_str());
  Serial.printf("Verbinde mit WLAN '%s' ", wlanName.c_str());
  uint32_t start = millis();
  while (WiFi.status() != WL_CONNECTED && millis() - start < 20000) {
    delay(300);
    Serial.print(".");
    led(80, 80, 0); delay(100); ledAus();
  }
  Serial.println();
  return WiFi.status() == WL_CONNECTED;
}

// Name -> IP: IP-Adresse direkt, "xyz.local" per mDNS, sonst normales DNS
bool serverAufloesen(IPAddress& ip) {
  if (ip.fromString(serverHost)) return true;
  if (serverHost.endsWith(".local")) {
    String name = serverHost.substring(0, serverHost.length() - 6);
    for (int i = 0; i < 3; i++) {
      ip = MDNS.queryHost(name, 2000);
      if (ip != IPAddress((uint32_t)0)) return true;
    }
    return false;
  }
  return WiFi.hostByName(serverHost.c_str(), ip) == 1;
}


// ---------- Antwort auswerten ----------
// Gibt Frage und Antwort per Serial aus und zeigt sie auf dem OLED.
bool jsonAnzeigen(const String& body) {
  JsonDocument doc;
  if (deserializeJson(doc, body)) { Serial.println("Antwort ist kein gültiges JSON"); return false; }
  String frage = doc["frage"] | "", antwort = doc["antwort"] | "";
  Serial.println("Frage:   " + frage);
  Serial.println("Antwort: " + antwort);
  antwortAnzeigen(frage, antwort);
  return true;
}

// ---------- Frage stellen ----------
// Schickt die Aufnahme an /frage_text (oder Text an /frage_textonly) und zeigt die Antwort.
bool abgebrochen = false;  // Taste waehrend "Denke nach" gedrueckt: Antwort verwerfen, sofort neu zuhoeren

// POST ohne Blockieren: waehrend auf die Antwort gewartet wird, bricht ein Tastendruck sofort ab
bool frageStellen(const uint8_t* daten, size_t laenge, const char* pfad, const char* typ) {
  abgebrochen = false;
  IPAddress ip;
  if (!serverAufloesen(ip)) { Serial.println("Server nicht gefunden: " + serverHost); return false; }
  uint32_t t0 = millis();
  WiFiClient c;
  if (!c.connect(ip, serverPort, 3000)) { Serial.println("Verbindung fehlgeschlagen"); return false; }
  c.printf("POST %s HTTP/1.0\r\nHost: %s\r\nContent-Type: %s\r\nContent-Length: %u\r\nConnection: close\r\n\r\n",
           pfad, serverHost.c_str(), typ, (unsigned)laenge);
  for (size_t pos = 0; pos < laenge;) {
    size_t w = c.write(daten + pos, min((size_t)4096, laenge - pos));
    if (w == 0) { if (!c.connected()) { c.stop(); return false; } delay(1); continue; }
    pos += w;
    if (digitalRead(PIN_TASTE) == LOW && millis() - t0 > 300) { c.stop(); abgebrochen = true; return false; }
  }
  String antwort;
  uint32_t letzteZeit = 0;
  while (millis() - t0 < 30000) {
    if (millis() - letzteZeit >= 100) {  // Wartezeit sichtbar hochzaehlen
      letzteZeit = millis();
      char buf[12];
      snprintf(buf, sizeof(buf), "%.1f s", (millis() - t0) / 1000.0f);
      String z = String(buf); z.replace('.', ',');
      anzeigeGross("Denke nach", z);
    }
    while (c.available()) antwort += (char)c.read();
    if (!c.connected() && !c.available()) break;
    if (digitalRead(PIN_TASTE) == LOW) { c.stop(); abgebrochen = true; Serial.println("Abgebrochen (Taste)"); return false; }
    delay(5);
  }
  c.stop();
  int kopf = antwort.indexOf("\r\n\r\n");
  if (!antwort.startsWith("HTTP/1.") || kopf < 0 || antwort.substring(9, 12) != "200") {
    Serial.println("Server antwortet: " + antwort.substring(0, 40));
    return false;
  }
  String body = antwort.substring(kopf + 4);
  Serial.printf("Antwort %u Bytes nach %lu ms\n", (unsigned)body.length(), (unsigned long)(millis() - t0));
  return jsonAnzeigen(body);
}

bool textFragen(const String& text) {
  JsonDocument doc;
  doc["text"] = text;
  String j; serializeJson(doc, j);
  anzeigeGross("Denke", "nach...");
  led(255, 160, 0);
  bool ok = frageStellen((const uint8_t*)j.c_str(), j.length(), "/frage_textonly", "application/json");
  if (abgebrochen) { ledAus(); return false; }
  if (ok) { led(0, 200, 0); delay(300); }
  else { anzeigeText("Fehler:", "Server nicht", "erreichbar"); for (int i = 0; i < 3; i++) { led(255, 0, 255); delay(150); ledAus(); delay(150); } }
  ledAus();
  return ok;
}

// ---------- Arduino ----------
void bereitAnzeige() {
  seiten.clear();
  anzeigeGross("Türchen 24", "Frag mich!");
}

void setup() {
  Serial.begin(115200);
  delay(300);
  pinMode(PIN_TASTE, INPUT_PULLUP);
  Serial.println("\nTürchen 24: Sprachassistent (Plan B, OLED)");
  oledInit();
  bereitAnzeige();

  aufnahmeMax = RATE * MAX_SEKUNDEN;
  aufnahme = (int16_t*)ps_malloc(aufnahmeMax * sizeof(int16_t));
  if (!aufnahme) {
    Serial.println("Kein PSRAM! Arduino IDE: Werkzeuge > PSRAM > OPI PSRAM");
    anzeigeText("Kein PSRAM!");
    while (true) { led(255, 0, 0); delay(300); ledAus(); delay(300); }
  }
  i2sStarten();
  einstellungenLaden();

  anzeigeText("Türchen 24", "Verbinde WLAN...");
  if (!wlanVerbinden()) {
    Serial.println("Kein WLAN: starte Einrichtungs-Portal");
    anzeigeText("Kein WLAN", "Portal:", AP_NAME, "192.168.4.1");
    portal(5UL * 60 * 1000);
  }
  Serial.print("WLAN verbunden, IP ");
  Serial.println(WiFi.localIP());
  MDNS.begin("tuer24");
  Serial.printf("Server: %s:%u\n", serverHost.c_str(), serverPort);
  ledAus();
  bereitAnzeige();
  Serial.println("Bereit: BOOT-Taste halten und sprechen.");
}

void loop() {
  if (WiFi.status() != WL_CONNECTED) {
    Serial.println("WLAN weg, verbinde neu");
    anzeigeText("WLAN weg", "verbinde neu...");
    if (!wlanVerbinden()) portal(5UL * 60 * 1000);
    bereitAnzeige();
  }
  seitenWeiter();

  // Serielle Befehle: "server <name>", "port <n>", "pegel", "test", "frage <text>"
  if (Serial.available()) {
    String z = Serial.readStringUntil('\n');
    z.trim();
    if (z.startsWith("server ")) {
      serverHost = z.substring(7);
      serverHost.trim();
      prefs.begin("tuer24", false);
      prefs.putString("server", serverHost);
      prefs.end();
      Serial.println("Server gespeichert: " + serverHost);
    } else if (z.startsWith("port ")) {
      long p = z.substring(5).toInt();
      if (p > 0 && p < 65536) {
        serverPort = p;
        prefs.begin("tuer24", false);
        prefs.putUShort("port", serverPort);
        prefs.end();
        Serial.printf("Port gespeichert: %u\n", serverPort);
      } else Serial.println("Ungültiger Port");
    } else if (z.startsWith("kanal ")) {
      kanalIdx = z.substring(6).toInt() ? 1 : 0;
      Serial.printf("Kanal %d\n", kanalIdx);
    } else if (z.startsWith("dump")) {  // 3 s Aufnahme als Hex ueber Serial (Fehlersuche)
      testBisMs = millis() + 3200;
      size_t n = aufnehmen();
      testBisMs = 0;
      Serial.printf("DUMP %u\n", (unsigned)n);
      for (size_t i = 0; i < n; i++) { Serial.printf("%04x", (uint16_t)aufnahme[i]); if (i % 64 == 63) Serial.println(); }
      Serial.println("\nENDE");
    } else if (z.startsWith("pegel")) {  // Testaufnahme 2 s, zeigt Mikrofon-Pegel
      testBisMs = millis() + 2200;
      size_t n = aufnehmen();
      testBisMs = 0;
      int32_t spitze = 0; int64_t summe = 0;
      for (size_t i = 0; i < n; i++) { int32_t v = abs(aufnahme[i]); if (v > spitze) spitze = v; summe += v; }
      Serial.printf("Pegeltest: %u Samples, Lesefehler %u, Spitze %d, Mittel %d\n", (unsigned)n, (unsigned)lesefehler, (int)spitze, n ? (int)(summe / n) : 0);
      bereitAnzeige();
    } else if (z == "test") {  // fester Beispieltext, ohne Server
      Serial.println("Test: Beispieltext auf dem OLED");
      antwortAnzeigen("Was war in Türchen 20?", "In Türchen 20 leuchtete ein Adventskranz aus 24 LEDs, der nie abbrennt. Schöne Grüße, Größe äöüß!");
    } else if (z.startsWith("frage ")) {
      String text = z.substring(6);
      text.trim();
      Serial.println("Frage (Text): " + text);
      textFragen(text);
    }
  }

  if (digitalRead(PIN_TASTE) != LOW) { delay(2); return; }
  delay(10);  // entprellen
  if (digitalRead(PIN_TASTE) != LOW) return;

  // Aufnahme läuft, solange die Taste gedrückt ist
  led(255, 0, 0);
  Serial.println("Aufnahme...");
  anzeigeAufnahme(0);
  uint32_t t0 = millis();
  size_t n = aufnehmen();
  ledAus();
  if (n >= aufnahmeMax) {  // Aufnahme voll: noch gedrückt? Dann zählt es als langes Halten
    led(0, 120, 255);
    while (digitalRead(PIN_TASTE) == LOW && millis() - t0 < PORTAL_TASTE_MS) delay(10);
    ledAus();
  }
  uint32_t dauer = millis() - t0;

  if (dauer >= PORTAL_TASTE_MS) {  // sehr langes Halten: Einrichtung öffnen
    Serial.println("Taste lange gehalten: Einrichtungs-Portal");
    anzeigeText("Portal:", AP_NAME, "192.168.4.1");
    portal(5UL * 60 * 1000);
  }
  if (n < RATE * MIN_MS / 1000) {
    Serial.printf("Zu kurz, verworfen (%u Samples, %u ms gedrueckt, Lesefehler %u).\n", (unsigned)n, (unsigned)dauer, (unsigned)lesefehler);
    bereitAnzeige();
    return;
  }

  Serial.printf("%u Samples (%.1f s), sende...\n", (unsigned)n, n / (float)RATE);
  anzeigeGross("Denke", "nach...");
  led(255, 160, 0);
  bool ok = frageStellen((const uint8_t*)aufnahme, n * sizeof(int16_t), "/frage_text", "audio/L16;rate=16000");
  if (abgebrochen) { ledAus(); return; }  // naechster loop-Durchlauf nimmt sofort auf
  if (ok) { led(0, 200, 0); delay(300); }
  else {
    anzeigeText("Fehler:", "Server nicht", "erreichbar");
    for (int i = 0; i < 3; i++) { led(255, 0, 255); delay(150); ledAus(); delay(150); }
  }
  ledAus();
  while (digitalRead(PIN_TASTE) == LOW) delay(10);  // Taste erst loslassen lassen
  Serial.println("Bereit.");
}
