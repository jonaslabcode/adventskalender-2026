// firebeetle 2 esp32-c6: soil moisture in percent on the 128x32 oled, payoff for door 14
#include <Wire.h>
#include <Adafruit_GFX.h>
#include <Adafruit_SSD1306.h>

static const uint8_t PIN_SDA = 19;
static const uint8_t PIN_SCL = 20;
static const uint8_t PIN_MOISTURE = 2;  // adc1, gpio0 is taken by the battery divider
static const uint8_t OLED_ADDR = 0x3C;

// calibrated raw values: capacitive sensor reads high in air, low in water
static const int TROCKEN = 2070;
static const int NASS = 1338;

static const int ADC_READS = 10;          // per sample, flattens adc noise
static const uint32_t SAMPLE_MS = 50;
static const int WINDOW = 8;              // 8 x 50 ms = 400 ms, keeps the reaction under 1 s
static const uint32_t DISPLAY_MS = 500;

Adafruit_SSD1306 display(128, 32, &Wire, -1);

int window[WINDOW];
int windowPos = 0;
int32_t windowSum = 0;

int readRaw() {
  int32_t sum = 0;
  for (int i = 0; i < ADC_READS; i++) sum += analogRead(PIN_MOISTURE);
  return sum / ADC_READS;
}

void primeWindow() {
  int raw = readRaw();
  for (int i = 0; i < WINDOW; i++) window[i] = raw;
  windowSum = (int32_t)raw * WINDOW;
}

// moving average over the last WINDOW samples
int sampleSmoothed() {
  int raw = readRaw();
  windowSum += raw - window[windowPos];
  window[windowPos] = raw;
  windowPos = (windowPos + 1) % WINDOW;
  return windowSum / WINDOW;
}

int toPercent(int raw) {
  return constrain(map(raw, TROCKEN, NASS, 0, 100), 0, 100);
}

// layout 128x32: percent size 3 centered on top, raw size 1 top right, bar in the bottom 8 px
void draw(int percent, int raw) {
  char buf[8];
  display.clearDisplay();
  display.setTextColor(SSD1306_WHITE);

  snprintf(buf, sizeof(buf), "%d%%", percent);
  display.setTextSize(3);
  display.setCursor((128 - (int)strlen(buf) * 18) / 2, 0);
  display.print(buf);

  snprintf(buf, sizeof(buf), "%d", raw);
  display.setTextSize(1);
  display.setCursor(128 - (int)strlen(buf) * 6, 0);
  display.print(buf);

  display.drawRect(0, 24, 128, 8, SSD1306_WHITE);
  display.fillRect(2, 26, percent * 124 / 100, 4, SSD1306_WHITE);
  display.display();
}

void setup() {
  Serial.begin(115200);
  Wire.begin(PIN_SDA, PIN_SCL);
  analogReadResolution(12);
  analogSetPinAttenuation(PIN_MOISTURE, ADC_11db);
  if (!display.begin(SSD1306_SWITCHCAPVCC, OLED_ADDR)) Serial.println("# oled not found");
  primeWindow();
  Serial.println("raw,percent");
}

void loop() {
  static uint32_t lastSample = 0, lastDisplay = 0;
  static int smoothed = 0;
  uint32_t now = millis();

  if (now - lastSample >= SAMPLE_MS) {
    lastSample = now;
    smoothed = sampleSmoothed();
  }
  if (now - lastDisplay >= DISPLAY_MS) {
    lastDisplay = now;
    int percent = toPercent(smoothed);
    draw(percent, smoothed);
    Serial.printf("%d,%d\n", smoothed, percent);
  }
}
