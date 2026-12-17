# Elektronik-Adventskalender 2026: Code

Ein Ordner je Türchen (`tuerchen_NN_<thema>`). Arduino-Sketches: Ordnername = Sketchname.

| Türchen | Ordner | Board |
|---|---|---|
| 1 | tuerchen_01_boot_rennen | XIAO ESP32-C6 + Raspberry Pi 4 |
| 5 | tuerchen_05_oled | NodeMCU V3 (ESP8266), SSD1306 128x64 I2C |
| 6 | tuerchen_06_rund | NodeMCU V3 (ESP8266), GC9A01 1,28" rund SPI (DC an D3, nicht D6/MISO) |
| 7 | tuerchen_07_thermostat | NodeMCU V3 (ESP8266), GC9A01 wie Türchen 6 + Rotary Encoder KY-040 |
| 8 | tuerchen_08_strom | NodeMCU V3 (ESP8266), INA226 (D6/D7) + SSD1306 (D2/D1), LED an D5; PlatformIO: `pio run -t upload` |
| 10 | tuerchen_10_akku | FireBeetle 2 ESP32-C6, SSD1306, Akku direkt am Board |
| 12 | tuerchen_12_fuel_gauge | FireBeetle 2 ESP32-C6, MAX17048 Fuel Gauge + SSD1306 |
| 14 | tuerchen_14_pflanzensensor | FireBeetle 2 ESP32-C6, Grove kapazitiver Feuchtesensor + SSD1306 128x32 (`pflanzensensor_kalibrierung`, dann `pflanzensensor_oled`) |
| 15 | tuerchen_15_relais | FireBeetle 2 ESP32-C6, Relais an GPIO18 |
| 16 | tuerchen_16_mosfet_pumpe | FireBeetle 2 ESP32-C6, IRLZ44N + 12-V-Pumpe; Rust (esp-hal), `./flash.sh` |
| 17 | tuerchen_17_kippschalter | FireBeetle 2 ESP32-C6, ON-ON-Kippschalter + OLED; Rust (esp-hal), `./flash.sh` |

Flashen (Beispiel Türchen 5):

```sh
arduino-cli compile -b esp8266:esp8266:nodemcuv2 tuerchen_05_oled
arduino-cli upload -b esp8266:esp8266:nodemcuv2 -p /dev/cu.usbserial-XXXX tuerchen_05_oled
```
