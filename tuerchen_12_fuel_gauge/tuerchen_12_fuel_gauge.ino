// firebeetle 2 esp32-c6: max17048 fuel gauge values live on ssd1306 oled + csv over serial
#include <Wire.h>
#include <Adafruit_GFX.h>
#include <Adafruit_SSD1306.h>
#include <Adafruit_MAX1704X.h>

static const uint8_t PIN_SDA = 19;
static const uint8_t PIN_SCL = 20;
static const uint8_t PIN_VBAT = 0;   // onboard divider 1:2
static const uint8_t PIN_USB = 7;    // usb 5 v through a divider, high = cable plugged in
static const uint8_t OLED_ADDR = 0x3C;

Adafruit_SSD1306 display(128, 32, &Wire, -1);  // 0.91" module
Adafruit_MAX17048 gauge;
bool gaugeOk = false;

struct Reading {
  float soc;
  float vGauge;
  float crate;
  float vBoard;
  bool usb;
};

float readBoardVoltage() {
  // averaging smooths adc noise, single reads jump by ~20 mV
  uint32_t sum = 0;
  for (int i = 0; i < 16; i++) sum += analogReadMilliVolts(PIN_VBAT);
  return sum / 16.0f * 2.0f / 1000.0f;
}

Reading readAll() {
  Reading r = {NAN, NAN, NAN, readBoardVoltage(), digitalRead(PIN_USB) == HIGH};
  if (!gaugeOk) return r;
  r.soc = gauge.cellPercent();
  r.vGauge = gauge.cellVoltage();
  r.crate = gauge.chargeRate();
  return r;
}

// classic 6x8 font at size 2 stays crisp on the tiny 128x32 panel, cp437 has the umlaut
void drawReading(const Reading &r) {
  display.clearDisplay();
  display.setTextColor(SSD1306_WHITE);
  display.setTextSize(2);

  if (!gaugeOk) {
    display.setCursor(0, 0);
    display.print("Gauge\nfehlt");
    display.display();
    return;
  }

  char soc[5];
  snprintf(soc, sizeof(soc), "%d%%", constrain((int)lroundf(r.soc), 0, 100));
  display.setCursor((128 - strlen(soc) * 12) / 2, 0);
  display.print(soc);

  const char *status = r.usb ? "L\x8E" "DT" : "ENTL\x8E" "DT";
  char rate[8];
  snprintf(rate, sizeof(rate), fabsf(r.crate) < 10 ? "%+.1f" : "%+.0f", r.crate);
  int statusW = strlen(status) * 12;
  int rateW = max((int)strlen(rate), 3) * 6;
  int x = (128 - (statusW + 4 + rateW)) / 2;
  display.setCursor(x, 16);
  display.print(status);

  display.setTextSize(1);
  display.setCursor(x + statusW + 4, 16);
  display.print(rate);
  display.setCursor(x + statusW + 4, 24);
  display.print("%/h");
  display.display();
}

void setup() {
  Serial.begin(115200);
  Wire.begin(PIN_SDA, PIN_SCL);
  analogSetPinAttenuation(PIN_VBAT, ADC_11db);
  // no internal pulldown: it would load the external divider and drop the level below high
  pinMode(PIN_USB, INPUT);

  if (!display.begin(SSD1306_SWITCHCAPVCC, OLED_ADDR)) Serial.println("# oled not found");
  display.cp437(true);
  gaugeOk = gauge.begin(&Wire);
  if (!gaugeOk) Serial.println("# max17048 not found");

  Serial.println("millis,soc,v_gauge,crate,v_board,usb");
}

void loop() {
  Reading r = readAll();
  drawReading(r);
  Serial.printf("%lu,%.1f,%.3f,%.2f,%.3f,%d\n", millis(), r.soc, r.vGauge, r.crate, r.vBoard, r.usb);
  delay(1000);
}
