# ESP32 mit Akku betreiben: FireBeetle 2 ESP32-C6 (Türchen 10)

**Anleitung im Video:** [Kabel ab: Stürzt der ESP32 ab? FireBeetle 2 im Test](https://youtube.com/shorts/nTWw7m9e1Z4)

Das FireBeetle 2 ESP32-C6 hat eine JST-Buchse für den Akku und die Ladeschaltung schon auf dem Board. Der Sketch zeigt auf dem OLED "AKKU OK" und eine Laufzeit. Ziehst du das USB-Kabel ab, läuft das Board auf Akku weiter.

![Aufbau](bilder/aufbau.jpg)

## Bauteile

- FireBeetle 2 ESP32-C6*: https://link.amazon/B07QEEqd9
- LiPo- oder Li-Ion-Akku mit JST-PH-2.0-Stecker
- OLED-Display SSD1306, 128x64 Pixel, I2C
- Breadboard*: https://amzn.to/4fMlcFA
- Dupont-Kabel*: https://amzn.to/4fKjiFl

*Affiliate-Link: Als Amazon-Partner verdiene ich an qualifizierten Käufen. Für dich ändert sich am Preis nichts.

Achtung: Die Polung von Akku-Steckern und Boards ist nicht genormt. Miss vor dem ersten Einstecken mit dem Multimeter nach, ob Plus und Minus zur Buchse passen (auf dem Board steht + neben der Buchse). Sonst ist das Board kaputt.

## Verkabelung

![Schaltplan](bilder/schaltplan.png)

Der Akku kommt direkt in die JST-Buchse des Boards. Das OLED hängt am I2C-Bus:

| Bauteil | Pin am Bauteil | Pin am FireBeetle 2 |
|---|---|---|
| OLED | SDA | GPIO19 (SDA) |
| OLED | SCL | GPIO20 (SCL) |
| OLED | VCC | 3V3 |
| OLED | GND | GND |
| Akku | JST-Stecker | JST-Buchse (Plus an +) |

## Software

Du brauchst:

- [Arduino IDE](../EINSTIEG.md#arduino-ide)
- [ESP32-Boardpaket](../EINSTIEG.md#esp32-boardpaket)
- [Bibliotheken](../EINSTIEG.md#bibliotheken): U8g2 (Wire ist schon dabei)
- Bei Problemen mit dem Upload: [USB-Treiber](../EINSTIEG.md#usb-treiber)

## Flashen

1. Board per USB-C anschließen.
2. In der Arduino IDE unter Werkzeuge das Board "FireBeetle 2 ESP32-C6" und den passenden Port wählen.
3. `tuerchen_10_akku.ino` öffnen und hochladen.
4. Bleibt das Display dunkel oder zeigt Unsinn, tausche im Sketch die Zeile mit `U8G2_SSD1306_128X64_NONAME_F_HW_I2C` gegen die auskommentierte SH1106-Zeile (oder SSD1306_128X32_UNIVISION für ein 0,91"-Display).
5. Akku in die JST-Buchse stecken, dann das USB-Kabel abziehen. Die Laufzeit zählt weiter.

[Zurück zur Übersicht](../README.md)
