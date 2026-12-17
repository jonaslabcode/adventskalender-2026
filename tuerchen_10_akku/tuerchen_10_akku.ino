// firebeetle 2 esp32-c6 on battery: the oled shows the board keeps running without usb
#include <Wire.h>
#include <U8g2lib.h>

// display shows garbage or stays dark: swap to the SH1106 line (or SSD1306_128X32_UNIVISION)
U8G2_SSD1306_128X64_NONAME_F_HW_I2C u8g2(U8G2_R0, U8X8_PIN_NONE);
// U8G2_SH1106_128X64_NONAME_F_HW_I2C u8g2(U8G2_R0, U8X8_PIN_NONE);

static const uint8_t PIN_SDA = 19;
static const uint8_t PIN_SCL = 20;

void drawBatteryIcon(int x, int y) {
  u8g2.drawFrame(x, y, 22, 12);
  u8g2.drawBox(x + 22, y + 3, 3, 6);
  for (int i = 0; i < 3; i++) u8g2.drawBox(x + 2 + i * 6, y + 2, 5, 8);
}

void drawHeader() {
  u8g2.setFont(u8g2_font_helvB14_tr);
  const char *label = "AKKU OK";
  int total = 25 + 5 + u8g2.getStrWidth(label);
  int x = (128 - total) / 2;
  drawBatteryIcon(x, 2);
  u8g2.drawStr(x + 30, 15, label);
}

void drawUptime(unsigned long seconds) {
  char buf[6];
  snprintf(buf, sizeof(buf), "%02lu:%02lu", (seconds / 60) % 100, seconds % 60);
  u8g2.setFont(u8g2_font_logisoso32_tn);
  u8g2.drawStr((128 - u8g2.getStrWidth(buf)) / 2, 56, buf);
}

void drawHeartbeat(bool on) {
  if (!on) return;
  u8g2.setFont(u8g2_font_open_iconic_human_2x_t);
  u8g2.drawGlyph(112, 64, 0x42);  // heart
}

void setup() {
  Wire.begin(PIN_SDA, PIN_SCL);
  u8g2.begin();
  u8g2.setContrast(255);
}

void loop() {
  unsigned long ms = millis();
  u8g2.clearBuffer();
  drawHeader();
  drawUptime(ms / 1000);
  drawHeartbeat((ms / 500) % 2 == 0);
  u8g2.sendBuffer();
  delay(50);
}
