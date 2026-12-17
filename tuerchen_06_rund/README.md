# Rundes Display GC9A01 am ESP8266 anschließen (Türchen 6)

**Anleitung im Video:** [Rundes Display am ESP: So schließt du das GC9A01 an](https://youtube.com/shorts/X8ZKWJJBd-E)

Ein rundes 1,28"-Farbdisplay (GC9A01, 240x240, SPI) zeigt einen Ring aus 24 Punkten, einen je Türchen. Offene Türchen leuchten warm, das heutige pulsiert und ein Komet kreist. Das OLED aus Türchen 5 läuft parallel mit und zeigt "Hallo" zum Vergleich.

![Aufbau](bilder/aufbau.jpg)

## Bauteile

- NodeMCU ESP8266 (ESP-12E)*: https://link.amazon/B07fmW4gz (im Video ein NodeMCU V3 mit CH340 und Micro-USB, verlinkt ist die Variante mit CP2102 und USB-C; Code und Board-Auswahl sind gleich)
- GC9A01 rundes TFT-Display, 1,28 Zoll, 240x240*: https://link.amazon/B0eiWtP4e
- OLED-Display aus Türchen 5 (optional, zeigt parallel "Hallo")
- Breadboard*: https://amzn.to/4fMlcFA
- Dupont-Kabel*: https://amzn.to/4fKjiFl
- USB-Datenkabel

*Affiliate-Link: Als Amazon-Partner verdiene ich an qualifizierten Käufen. Für dich ändert sich am Preis nichts.

## Verkabelung

![Schaltplan](bilder/schaltplan.png)

Rundes Display (SPI):

| Display-Pin | NodeMCU-Pin |
|---|---|
| VCC | 3V3 |
| GND | G |
| SCL | D5 (SPI-Takt) |
| SDA | D7 (SPI-Daten) |
| RES (RST) | D0 |
| DC | D3 |
| CS | D8 |
| BLK (falls vorhanden) | 3V3 |

DC liegt bewusst an D3 und nicht an D6: D6 ist MISO und wird von SPI belegt.

OLED (I2C, wie in Türchen 5):

| OLED-Pin | NodeMCU-Pin |
|---|---|
| VCC | 3V3 |
| GND | G |
| SDA | D2 |
| SCL | D1 |

Die Beschriftung "SCL" und "SDA" auf dem runden Display meint SPI-Takt und SPI-Daten, nicht I2C.

## Software

Du brauchst:

- [Arduino IDE](../EINSTIEG.md#arduino-ide)
- [ESP8266-Boardpaket](../EINSTIEG.md#esp8266-boardpaket)
- [Bibliotheken](../EINSTIEG.md#bibliotheken): `Adafruit GC9A01A`, `Adafruit SSD1306` und `Adafruit GFX Library` (`SPI` und `Wire` sind schon dabei)
- [USB-Treiber](../EINSTIEG.md#usb-treiber), falls dein Board nicht erkannt wird

## Flashen

1. NodeMCU per USB mit dem Rechner verbinden.
2. In der Arduino IDE `tuerchen_06_rund/tuerchen_06_rund.ino` öffnen.
3. **Werkzeuge > Board > esp8266 > NodeMCU 1.0 (ESP-12E Module)** wählen und unter **Werkzeuge > Port** den Port des Boards setzen.
4. Auf **Hochladen** klicken.
5. Für andere Tage oben im Sketch `#define TUERCHEN 6` auf die gewünschte Nummer ändern.

[Zurück zur Übersicht](../README.md)
