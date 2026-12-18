# LD2410C Radar am Raspberry Pi Pico anschließen (Türchen 21)

![Aufbau](bilder/aufbau.jpg)

Video: folgt

Der 24-GHz-Radar LD2410C erkennt einen Menschen auch dann, wenn er ganz still sitzt. Ein normaler Bewegungsmelder (PIR) schafft das nicht. Hier hängt der Radar an einem Raspberry Pi Pico W und meldet über seinen OUT-Pin nur "Mensch da" oder "niemand da". Solange jemand erkannt wird, blinkt eine LED, dazu läuft eine Textausgabe im Terminal. Der Radar muss nicht konfiguriert werden, MicroPython und eine Datei `main.py` reichen.

## Bauteile

- Raspberry Pi Pico W (mit Header)*: https://amzn.to/4yJx9oa
- LD2410C 24-GHz-Radar-Präsenzsensor*: https://link.amazon/B01SHLQRl
- LED (beliebige Farbe)
- Widerstand 330 Ω
- Breadboard*: https://amzn.to/4fMlcFA
- Dupont-Kabel*: https://amzn.to/4fKjiFl
- USB-Kabel mit Datenleitung

*Affiliate-Link: Als Amazon-Partner verdiene ich an qualifizierten Käufen. Für dich ändert sich am Preis nichts.

## Verkabelung

![Schaltplan](bilder/schaltplan.png)

| Bauteil | Anschluss | Pico |
|---|---|---|
| Radar | VCC | VBUS (Pin 40, 5 V) |
| Radar | GND | GND (Pin 38) |
| Radar | OUT | GP4 (Pin 6) |
| Radar | TX, RX | frei lassen |
| LED | langes Bein (+) | über 330 Ω an GP15 (Pin 20) |
| LED | kurzes Bein (-) | GND (Pin 18) |

Der OUT-Pin des Radars liefert 3,3 V, ein Spannungsteiler ist nicht nötig. Die Beschriftung der Pins steht auf der Platine des Radars (VCC, GND, OUT, RX, TX), lies sie vor dem Verkabeln ab.

## Software

Du brauchst:

- [MicroPython auf dem Pico und Thonny](../EINSTIEG.md#micropython-raspberry-pi-pico). Für den Pico W lädst du die Firmware `RPI_PICO_W`.

Bibliotheken sind nicht nötig, `machine` und `time` sind in MicroPython eingebaut.

## Flashen

1. MicroPython für den Pico W auf den Pico bringen (einmalig, siehe [Einstieg](../EINSTIEG.md#micropython-raspberry-pi-pico)).
2. Mit Thonny: `main.py` öffnen, **Datei > Speichern unter > Raspberry Pi Pico**, Name `main.py`. Unter diesem Namen startet der Code bei jedem Einstecken von selbst.
3. Alternativ mit `mpremote`: `pip install mpremote`, dann `mpremote cp main.py :main.py` und `mpremote reset`.
4. Beim Start blinkt die LED dreimal. Tritt jemand vor den Radar, blinkt sie weiter, und im Terminal steht `>>> Mensch erkannt`. Drei Sekunden nach der letzten Meldung geht sie aus.

Einstellen kannst du oben in `main.py`: `RADAR_OUT_PIN`, `LED_PIN`, `NACHLAUF_S` (so lange bleibt die LED nach der letzten Meldung an) und `BLINK_MS`.

[Zurück zur Übersicht](../README.md)
