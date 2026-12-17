# Strom messen mit INA226 am ESP8266 (Türchen 8)

**Anleitung im Video:** [INA226 am ESP8266: Was frisst mehr Strom, LED oder ESP?](https://youtube.com/shorts/45liSzF9kAw)

Ein INA226 (Shunt 0,1 Ohm) misst den Strom des NodeMCU selbst. Der Sketch schaltet alle 3 Sekunden eine LED an D5 an und aus und zeigt auf dem OLED den aktuellen Strom und den Anteil der LED. Zusätzlich läuft ein WLAN-Access-Point, damit der Verbrauch realistisch ist wie bei einem IoT-Gerät. Das Projekt nutzt PlatformIO.

## Bauteile

- NodeMCU ESP8266 (ESP-12E)*: https://link.amazon/B07fmW4gz (im Video ein NodeMCU V3 mit CH340 und Micro-USB, verlinkt ist die Variante mit CP2102 und USB-C; Code und Board-Auswahl sind gleich)
- INA226 Strom- und Leistungsmonitor (I2C)*: https://link.amazon/B02FStVTQ
- OLED-Display 0,91", 128x32, SSD1306, I2C*: https://amzn.to/4w2Az2K
- LED-Set*: https://link.amazon/B03bFyrpH
- Widerstand-Sortiment (150 Ohm daraus)*: https://link.amazon/B0huGrJRV
- Labornetzteil mit zwei Kanälen (PeakTech 6193-2CH)*: https://link.amazon/B0gSWJ8cy
- Breadboard*: https://amzn.to/4fMlcFA
- Dupont-Kabel*: https://amzn.to/4fKjiFl
- USB-Datenkabel (nur zum Flashen)

*Affiliate-Link: Als Amazon-Partner verdiene ich an qualifizierten Käufen. Für dich ändert sich am Preis nichts.

## Verkabelung

![Schaltplan](bilder/schaltplan.png)

INA226 (I2C):

| INA226-Pin | Anschluss |
|---|---|
| VCC | NodeMCU 3V3 |
| GND | NodeMCU G |
| SDA | NodeMCU D6 |
| SCL | NodeMCU D7 |
| IN+ | Netzteil Kanal 1, Plus (5 V) |
| IN- | NodeMCU VIN |

OLED (I2C):

| OLED-Pin | Anschluss |
|---|---|
| VCC | Netzteil Kanal 2, Plus (3,3 V) |
| GND | NodeMCU G |
| SDA | NodeMCU D2 |
| SCL | NodeMCU D1 |

LED:

| Bauteil | Anschluss |
|---|---|
| NodeMCU D5 | 150-Ohm-Widerstand, dann LED-Anode |
| LED-Kathode | NodeMCU G |

Das Minus beider Netzteilkanäle liegt auf G (gemeinsame Masse). Der Strom des NodeMCU fließt vom 5V-Kanal über den Shunt des INA226 in den VIN-Pin, so misst der INA226 den gesamten Verbrauch des Boards. Der Sketch sucht INA226 und OLED automatisch auf den Pinpaaren D6/D7 und D2/D1 und merkt es, wenn sie vertauscht sind.

Das OLED ist das schmale 0,91-Zoll-Modul. Der Sketch ist auf 128x64 eingestellt (`Adafruit_SSD1306 ...(128, 64, ...)`), so lief er im Video. Mit einem 0,96-Zoll-Modul (128x64) läuft er ohne Änderung.

## Software

Du brauchst:

- [PlatformIO](../EINSTIEG.md#platformio)
- [ESP8266-Boardpaket](../EINSTIEG.md#esp8266-boardpaket) wird von PlatformIO selbst geladen, in der Arduino IDE brauchst du es nicht
- [Bibliotheken](../EINSTIEG.md#bibliotheken): `Adafruit SSD1306` und `Adafruit GFX Library` (PlatformIO lädt sie aus `lib_deps`; `Wire` und `ESP8266WiFi` gehören zum Core)
- [USB-Treiber](../EINSTIEG.md#usb-treiber), falls dein Board nicht erkannt wird

## Flashen

1. Beide Netzteilkanäle ausschalten, nur das USB-Kabel am NodeMCU anschließen.
2. Im Ordner `tuerchen_08_strom` flashen und den Monitor öffnen:

   ```sh
   pio run -t upload
   pio device monitor
   ```

   In VS Code mit der PlatformIO-Erweiterung geht das auch über die Pfeil-Schaltfläche "Upload" in der Statusleiste.
3. USB-Kabel abziehen, Netzteilkanäle einschalten (Kanal 1 auf 5,00 V, Kanal 2 auf 3,30 V, Strombegrenzung 300 mA). Beim Messen darf kein USB angeschlossen sein, sonst fließt ein Teil des Stroms am INA226 vorbei.
4. Zeigt das OLED "INA226 fehlt", prüfe SDA und SCL an D6 und D7. Dafür gibt es eine Diagnose-Variante, die Pegel und I2C-Scan alle 2 Sekunden ausgibt:

   ```sh
   pio run -e diag -t upload
   pio device monitor
   ```

[Zurück zur Übersicht](../README.md)
