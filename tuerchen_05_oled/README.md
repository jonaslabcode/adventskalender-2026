# ESP8266 OLED Display anschließen (Türchen 5)

**Anleitung im Video:** [ESP8266 OLED Display anschließen: Messwerte ohne Laptop](https://youtube.com/shorts/thNZhPvgmA4)

Ein OLED (128x64, SSD1306, I2C) am NodeMCU zeigt "Hallo" und einen Zähler, der jede Sekunde hochzählt. Der Zähler läuft parallel im Seriellen Monitor. So siehst du Messwerte ohne Laptop.

![Aufbau](bilder/aufbau.jpg)

## Bauteile

- NodeMCU ESP8266 (ESP-12E)*: https://link.amazon/B07fmW4gz (im Video ein NodeMCU V3 mit CH340 und Micro-USB, verlinkt ist die Variante mit CP2102 und USB-C; Code und Board-Auswahl sind gleich)
- OLED-Display 0,91", 128x32, SSD1306, I2C*: https://amzn.to/4w2Az2K
- Breadboard*: https://amzn.to/4fMlcFA
- Dupont-Kabel*: https://amzn.to/4fKjiFl
- USB-Datenkabel (Micro-USB oder USB-C, je nach Board)

*Affiliate-Link: Als Amazon-Partner verdiene ich an qualifizierten Käufen. Für dich ändert sich am Preis nichts.

## Verkabelung

![Schaltplan](bilder/schaltplan.png)

| OLED-Pin | NodeMCU-Pin |
|---|---|
| VCC | 3V3 |
| GND | G |
| SDA | D2 |
| SCL | D1 |

Das Display hängt am I2C-Bus mit der Adresse `0x3C`. Meldet der Sketch "OLED nicht gefunden", probiere im Code `0x3D`.

Das OLED ist das schmale 0,91-Zoll-Modul. Der Sketch ist auf 128x64 eingestellt (`Adafruit_SSD1306 ...(128, 64, ...)`), so lief er im Video. Mit einem 0,96-Zoll-Modul (128x64) läuft er ohne Änderung.

## Software

Du brauchst:

- [Arduino IDE](../EINSTIEG.md#arduino-ide)
- [ESP8266-Boardpaket](../EINSTIEG.md#esp8266-boardpaket)
- [Bibliotheken](../EINSTIEG.md#bibliotheken): `Adafruit SSD1306` und `Adafruit GFX Library` (`Wire` ist schon dabei)
- [USB-Treiber](../EINSTIEG.md#usb-treiber), falls dein Board nicht erkannt wird

## Flashen

1. NodeMCU per USB mit dem Rechner verbinden.
2. In der Arduino IDE `tuerchen_05_oled/tuerchen_05_oled.ino` öffnen.
3. **Werkzeuge > Board > esp8266 > NodeMCU 1.0 (ESP-12E Module)** wählen und unter **Werkzeuge > Port** den Port des Boards setzen.
4. Auf **Hochladen** klicken.
5. Optional: **Werkzeuge > Serieller Monitor**, Baudrate `115200`. Dort läuft derselbe Zähler wie auf dem Display.

[Zurück zur Übersicht](../README.md)
