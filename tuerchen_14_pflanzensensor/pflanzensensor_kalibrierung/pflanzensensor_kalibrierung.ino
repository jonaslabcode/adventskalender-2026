// firebeetle 2 esp32-c6: raw values of the grove capacitive moisture sensor for dry/wet calibration
#include <Wire.h>
#include <Adafruit_GFX.h>
#include <Adafruit_SSD1306.h>

static const uint8_t PIN_SDA = 19;
static const uint8_t PIN_SCL = 20;
static const uint8_t PIN_MOISTURE = 2;  // adc1, gpio0 is taken by the battery divider
static const uint8_t OLED_ADDR_DEFAULT = 0x3C;
static const int SAMPLES = 10;
static const uint32_t INTERVAL_MS = 500;

Adafruit_SSD1306 display(128, 32, &Wire, -1);  // 0.91" module, same as fuel gauge door

struct Reading {
  int raw;
  int mv;
};

// returns the first ssd1306 address found, 0 if none
uint8_t scanI2c() {
  uint8_t oled = 0;
  Serial.println("# i2c scan");
  for (uint8_t addr = 1; addr < 127; addr++) {
    Wire.beginTransmission(addr);
    if (Wire.endTransmission() != 0) continue;
    Serial.printf("#   found 0x%02X\n", addr);
    if ((addr == 0x3C || addr == 0x3D) && oled == 0) oled = addr;
  }
  if (oled) Serial.printf("# oled address 0x%02X\n", oled);
  else Serial.println("# no oled found");
  return oled;
}

Reading readSensor() {
  int32_t rawSum = 0, mvSum = 0;
  for (int i = 0; i < SAMPLES; i++) {
    rawSum += analogRead(PIN_MOISTURE);
    mvSum += analogReadMilliVolts(PIN_MOISTURE);
  }
  return {(int)(rawSum / SAMPLES), (int)(mvSum / SAMPLES)};
}

void drawReading(const Reading &r) {
  char line[12];
  display.clearDisplay();
  display.setTextColor(SSD1306_WHITE);
  display.setTextSize(2);
  snprintf(line, sizeof(line), "RAW %d", r.raw);
  display.setCursor(0, 0);
  display.print(line);
  snprintf(line, sizeof(line), "%d mV", r.mv);
  display.setCursor(0, 16);
  display.print(line);
  display.display();
}

void setup() {
  Serial.begin(115200);
  // usb cdc: give the monitor time to attach so the scan result is not lost
  while (!Serial && millis() < 3000) delay(10);
  Wire.begin(PIN_SDA, PIN_SCL);
  analogReadResolution(12);
  analogSetPinAttenuation(PIN_MOISTURE, ADC_11db);

  uint8_t addr = scanI2c();
  if (!display.begin(SSD1306_SWITCHCAPVCC, addr ? addr : OLED_ADDR_DEFAULT)) Serial.println("# oled init failed");
  Serial.println("raw,mv");
}

void loop() {
  Reading r = readSensor();
  drawReading(r);
  Serial.printf("%d,%d\n", r.raw, r.mv);
  delay(INTERVAL_MS);
}
