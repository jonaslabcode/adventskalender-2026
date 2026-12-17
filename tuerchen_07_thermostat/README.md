# Rotary Encoder am ESP8266: Drehgeber als Thermostat (Türchen 7)

**Anleitung im Video:** [Rotary Encoder am ESP8266: Drehgeber als Thermostat](https://youtube.com/shorts/qa6_9u7572Q)

Ein Rotary Encoder (KY-040) stellt am runden GC9A01-Display eine Solltemperatur ein. Drehen ändert den Wert in 0,5°C-Schritten, der Ring füllt sich dabei von Blau (kalt) nach Rot (warm). Drücken setzt zurück auf 21°C.

![Aufbau](bilder/aufbau.jpg)

## Bauteile

- NodeMCU ESP8266 (ESP-12E)*: https://link.amazon/B07fmW4gz (im Video ein NodeMCU V3 mit CH340 und Micro-USB, verlinkt ist die Variante mit CP2102 und USB-C; Code und Board-Auswahl sind gleich)
- GC9A01 rundes TFT-Display, 1,28 Zoll, 240x240*: https://link.amazon/B0eiWtP4e
- KY-040 Rotary Encoder (Drehgeber)*: https://link.amazon/B05vOfkI5
- Breadboard*: https://amzn.to/4fMlcFA
- Dupont-Kabel*: https://amzn.to/4fKjiFl
- USB-Datenkabel

*Affiliate-Link: Als Amazon-Partner verdiene ich an qualifizierten Käufen. Für dich ändert sich am Preis nichts.

## Verkabelung

![Schaltplan](bilder/schaltplan.png)

Rundes Display (wie in Türchen 6):

| Display-Pin | NodeMCU-Pin |
|---|---|
| VCC | 3V3 |
| GND | G |
| SCL | D5 |
| SDA | D7 |
| RES (RST) | D0 |
| DC | D3 |
| CS | D8 |

Rotary Encoder KY-040:

| Encoder-Pin | NodeMCU-Pin |
|---|---|
| + | 3V3 |
| GND | G |
| CLK | D1 |
| DT | D2 |
| SW | D4 |

Im Schaltplan sind die Display-Leitungen grau abgedunkelt, weil sie unverändert von Türchen 6 übernommen werden.

## Software

Du brauchst:

- [Arduino IDE](../EINSTIEG.md#arduino-ide)
- [ESP8266-Boardpaket](../EINSTIEG.md#esp8266-boardpaket)
- [Bibliotheken](../EINSTIEG.md#bibliotheken): `Adafruit GC9A01A` und `Adafruit GFX Library` (`SPI` ist schon dabei)
- [USB-Treiber](../EINSTIEG.md#usb-treiber), falls dein Board nicht erkannt wird

## Flashen

1. NodeMCU per USB mit dem Rechner verbinden.
2. In der Arduino IDE `tuerchen_07_thermostat/tuerchen_07_thermostat.ino` öffnen.
3. **Werkzeuge > Board > esp8266 > NodeMCU 1.0 (ESP-12E Module)** wählen und unter **Werkzeuge > Port** den Port des Boards setzen.
4. Auf **Hochladen** klicken.
5. Verhält sich der Drehgeber anders als erwartet, passe die Einstellungen oben im Sketch an:
   - `DREHUNG`: steht das Bild auf dem Kopf, auf `2` setzen.
   - `RICHTUNG`: dreht der Wert falsch herum, auf `-1` setzen.
   - `SCHRITTE_PRO_RAST`: springt der Wert pro Klick doppelt, `2` probieren.

[Zurück zur Übersicht](../README.md)
