# Elektronik-Adventskalender 2026: Code zum Nachbauen

Code, Schaltpläne und Bauteillisten zum Elektronik-Adventskalender von jonas_lab_. Ein Ordner je Türchen, jeder mit eigener Anleitung: Foto, Video, Bauteile, Verkabelung mit Schaltplan und Schritt für Schritt zum Flashen.

**Neu dabei?** Zuerst [Einstieg](EINSTIEG.md) lesen: Dort steht, was du auf dem Rechner installieren musst (Arduino IDE, Boardpakete, Treiber, PlatformIO, Rust, MicroPython), für Windows, macOS und Linux.

| Türchen | Anleitung | Board | Sprache |
|---|---|---|---|
| 1 | [ESP32 vs. Raspberry Pi: Wer bootet schneller?](tuerchen_01_boot_rennen/) | XIAO ESP32-C6, Raspberry Pi 4 | Arduino, Shell |
| 5 | [ESP8266 OLED Display anschließen](tuerchen_05_oled/) | NodeMCU (ESP8266) | Arduino |
| 6 | [Rundes Display GC9A01 am ESP8266 anschließen](tuerchen_06_rund/) | NodeMCU (ESP8266) | Arduino |
| 7 | [Rotary Encoder am ESP8266: Drehgeber als Thermostat](tuerchen_07_thermostat/) | NodeMCU (ESP8266) | Arduino |
| 8 | [Strom messen mit INA226 am ESP8266](tuerchen_08_strom/) | NodeMCU (ESP8266) | PlatformIO |
| 10 | [ESP32 mit Akku betreiben: FireBeetle 2 ESP32-C6](tuerchen_10_akku/) | FireBeetle 2 ESP32-C6 | Arduino |
| 12 | [ESP32 Akku in Prozent: Fuel Gauge MAX17048](tuerchen_12_fuel_gauge/) | FireBeetle 2 ESP32-C6 | Arduino |
| 14 | [Bodenfeuchtesensor am ESP32: Feuchte in Prozent](tuerchen_14_pflanzensensor/) | FireBeetle 2 ESP32-C6 | Arduino |
| 15 | [Relais am ESP32 anschließen: Pumpe schalten](tuerchen_15_relais/) | FireBeetle 2 ESP32-C6 | Arduino |
| 16 | [Pumpe mit MOSFET und ESP32 per PWM steuern](tuerchen_16_mosfet_pumpe/) | FireBeetle 2 ESP32-C6 | Rust |
| 17 | [Kippschalter am ESP32: Pull-up und Entprellen](tuerchen_17_kippschalter/) | FireBeetle 2 ESP32-C6 | Rust |
| 19 | [HC-SR04 Ultraschallsensor am Raspberry Pi Pico: Alarmanlage](tuerchen_19_alarmanlage/) | Raspberry Pi Pico | MicroPython |
| 20 | [WS2812 LED-Ring am Raspberry Pi Pico: Adventskranz mit MicroPython](tuerchen_20_adventskranz/) | Raspberry Pi Pico W | MicroPython |
| 21 | [LD2410C Radar am Raspberry Pi Pico anschließen](tuerchen_21_radar/) | Raspberry Pi Pico W | MicroPython |
| 22 | [LD2450 Radar am Pico: Position erkennen](tuerchen_22_radar_richtung/) | Raspberry Pi Pico W | MicroPython |

Türchen ohne Eintrag haben keinen eigenen Code (Grundlagen wie Breadboard, Widerstand oder Labornetzteil) oder kommen noch dazu.

Die Bauteillisten enthalten Affiliate-Links, jeweils mit * gekennzeichnet. Als Amazon-Partner verdiene ich an qualifizierten Käufen. Für dich ändert sich am Preis nichts.

Lizenz: MIT, siehe [LICENSE](LICENSE).
