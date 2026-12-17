# WS2812 LED-Ring am Raspberry Pi Pico: Adventskranz mit MicroPython (Türchen 20)

**Anleitung im Video:** folgt am 20.12.2026

Ein WS2812-Ring mit 24 LEDs wird zum digitalen Adventskranz. Der Kranz leuchtet gedimmt grün, vier Kerzen sitzen gleichmäßig verteilt auf dem Ring. Sie gehen nacheinander an, alle 1,5 Sekunden eine, und flackern dabei warm orange. Ein Druck auf die BOOTSEL-Taste startet die Animation neu. Zum Anpassen der Kerzenzahl gibt es oben in `main.py` `KERZEN_AN`. MicroPython, eine Datei, das Modul `neopixel` ist eingebaut.

![Aufbau](bilder/aufbau.jpg)

## Bauteile

- Raspberry Pi Pico W (mit Header)*: https://amzn.to/4yJx9oa
- WS2812 LED-Ring mit 24 LEDs (5V, YWBL-WH)*: https://link.amazon/B06g5YysL
- Widerstand 330 Ω
- Breadboard*: https://amzn.to/4fMlcFA
- Dupont-Kabel*: https://amzn.to/4fKjiFl
- USB-Kabel mit Datenleitung

*Affiliate-Link: Als Amazon-Partner verdiene ich an qualifizierten Käufen. Für dich ändert sich am Preis nichts.

## Verkabelung

![Schaltplan](bilder/schaltplan.png)

| Bauteil | Anschluss | Pico |
|---|---|---|
| Ring | 5V | VBUS (Pin 40) |
| Ring | GND | GND (Pin 38) |
| Ring | DI (Dateneingang) | über 330 Ω an GP15 (Pin 20) |
| Ring | DO (Datenausgang) | frei lassen |

Der Widerstand liegt direkt in der Datenleitung zwischen GP15 und DI. Er dämpft Spannungsspitzen auf der Leitung und schützt die erste LED.

Die Beschriftung der Pads kann je nach Ring anders angeordnet sein. Lies sie auf deinem Ring ab, bevor du verkabelst.

## Hinweise

**Strom:** Jede LED zieht bei voller Helligkeit in Weiß bis zu 60 mA, 24 LEDs also bis zu 1,4 A. Das ist mehr, als ein USB-Anschluss am Rechner zuverlässig liefert. Deshalb begrenzt `main.py` die Helligkeit mit `HELLIGKEIT = 0.2` auf 20 %, im Betrieb fließt dann deutlich weniger. Wer die Helligkeit erhöht, nimmt ein Netzteil mit ausreichend Strom.

**Datenpegel:** Der Pico gibt auf GP15 3,3V aus, der Ring läuft mit 5V. Das WS2812 verlangt nach Datenblatt eigentlich rund 3,5V für ein High-Signal. In der Praxis klappt es mit 3,3V und kurzer Leitung meist. Wenn der Ring flackert oder Farben falsch sind, kürze die Datenleitung oder setze einen Pegelwandler (3,3V auf 5V) ein.

## Software

Du brauchst:

- [MicroPython auf dem Pico und Thonny](../EINSTIEG.md#micropython-raspberry-pi-pico). Für den Pico W lädst du die Firmware `RPI_PICO_W`.

Bibliotheken sind nicht nötig, `machine`, `neopixel`, `time`, `random` und `rp2` sind in MicroPython eingebaut.

## Flashen

1. MicroPython für den Pico W auf den Pico bringen (einmalig, siehe [Einstieg](../EINSTIEG.md#micropython-raspberry-pi-pico)).
2. Mit Thonny: `main.py` öffnen, **Datei > Speichern unter > Raspberry Pi Pico**, Name `main.py`. Unter diesem Namen startet der Code bei jedem Einstecken von selbst.
3. Alternativ mit `mpremote` auf der Kommandozeile: `pip install mpremote`, dann `mpremote cp main.py :main.py` und `mpremote reset`.
4. Der Kranz leuchtet grün, die erste Kerze geht an, alle 1,5 Sekunden kommt die nächste dazu. BOOTSEL drücken startet von vorn.

Einstellen kannst du oben in `main.py`: `HELLIGKEIT`, `KERZEN` (Position der Kerzen auf dem Ring), `KERZEN_AN`, `ANZUENDEN_MS` und den Pin `PIN_DATEN`.

[Zurück zur Übersicht](../README.md)
