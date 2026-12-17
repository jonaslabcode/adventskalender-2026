// Türchen 5 · Mini-OLED am NodeMCU V3 (ESP8266)
// Verdrahtung: VCC -> 3V3 · GND -> G · SDA -> D2 · SCL -> D1
// Bibliotheken: Adafruit SSD1306 + Adafruit GFX (Bibliotheksverwalter)
// Board: "NodeMCU 1.0 (ESP-12E Module)"

#include <Wire.h>
#include <Adafruit_GFX.h>
#include <Adafruit_SSD1306.h>

Adafruit_SSD1306 display(128, 64, &Wire, -1);

unsigned long zaehler = 0;

void setup() {
  Serial.begin(115200);
  Wire.begin(D2, D1);  // SDA, SCL

  if (!display.begin(SSD1306_SWITCHCAPVCC, 0x3C)) {
    Serial.println("OLED nicht gefunden, Adresse 0x3D probieren");
    while (true) delay(100);
  }
}

void loop() {
  // Für den Hook: Zahlen laufen im Seriellen Monitor
  Serial.println(zaehler);

  display.clearDisplay();
  display.setTextColor(SSD1306_WHITE);

  display.setTextSize(3);
  display.setCursor(10, 4);
  display.print("Hallo");

  display.setTextSize(2);
  display.setCursor(10, 42);
  display.print(zaehler);

  display.display();

  zaehler++;
  delay(1000);
}
