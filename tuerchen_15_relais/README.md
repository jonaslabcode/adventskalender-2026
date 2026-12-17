# Relais am ESP32 anschließen: Pumpe schalten (Türchen 15)

**Anleitung im Video:** [Relais am ESP32: So gießt die Pflanze sich selbst](https://youtube.com/shorts/d9CyFHuhB5c)

Ein Relais schaltet einen Stromkreis, den der ESP32 selbst nicht treiben kann, hier eine 12-V-Pumpe. Der ESP gibt nur ein Signal (GPIO18), die 12V laufen über einen getrennten Stromkreis. Der BOOT-Taster am Board schaltet das Relais um, ein langer Druck startet eine Klick-Demo im Sekundentakt. Nach 10 Sekunden schaltet der Sketch das Relais zur Sicherheit wieder aus.

![Aufbau](bilder/aufbau.jpg)

## Bauteile

- FireBeetle 2 ESP32-C6*: https://link.amazon/B07QEEqd9
- 1-Kanal-Relaismodul 5V (aktiv-low, schaltet mit 3,3V Signal)
- Peristaltikpumpe 12V (Schlauchpumpe)*: https://link.amazon/B01rJeLEy
- Labornetzteil PeakTech 6193-2CH (12V)*: https://link.amazon/B0gSWJ8cy
- Breadboard*: https://amzn.to/4fMlcFA
- Dupont-Kabel*: https://amzn.to/4fKjiFl

*Affiliate-Link: Als Amazon-Partner verdiene ich an qualifizierten Käufen. Für dich ändert sich am Preis nichts.

## Verkabelung

![Schaltplan](bilder/schaltplan.png)

Im Bild steht beim Signalpin nur "GPIO". Im Sketch ist es GPIO18.

| Bauteil | Pin am Bauteil | Anschluss |
|---|---|---|
| Relais | VCC | 3V3 am FireBeetle 2 |
| Relais | GND | GND am FireBeetle 2 |
| Relais | IN | GPIO18 am FireBeetle 2 |
| Relais | COM | Netzteil Plus (12V) |
| Relais | NO | Pumpe Plus |
| Relais | NC | frei |
| Pumpe | Minus | Netzteil Minus |

Das Modul ist active-low und hängt an 3,3V: Der Pin liegt im Ruhezustand auf HIGH (Relais aus), LOW schaltet ein. Der BOOT-Taster (GPIO9) ist schon auf dem Board, dafür ist nichts zu verdrahten. Halte BOOT beim Einstecken oder Reset nicht gedrückt, sonst startet das Board im Download-Modus.

Sicherheit: Die 12V bleiben im Pumpen-Stromkreis. Der ESP bekommt nur Signal, 3V3 und GND.

## Software

Du brauchst:

- [Arduino IDE](../EINSTIEG.md#arduino-ide)
- [ESP32-Boardpaket](../EINSTIEG.md#esp32-boardpaket) (Version 3.x, der Sketch nutzt `driver/gpio.h`)
- Keine zusätzlichen [Bibliotheken](../EINSTIEG.md#bibliotheken)

## Flashen

1. Board per USB-C anschließen.
2. In der Arduino IDE "FireBeetle 2 ESP32-C6" und den Port wählen. Aktiviere "USB CDC On Boot" für den Seriellen Monitor (115200 Baud).
3. `tuerchen_15_relais.ino` öffnen und hochladen.
4. BOOT kurz drücken: Relais an oder aus, das Log erscheint im Seriellen Monitor. BOOT eine Sekunde halten: Klick-Demo.

[Zurück zur Übersicht](../README.md)
