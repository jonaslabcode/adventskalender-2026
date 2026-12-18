# LD2450 Radar am Pico: Position erkennen (Türchen 22)

![Aufbau](bilder/aufbau.jpg)

Video: folgt

Der HLK-LD2450 ist ein 24-GHz-Radar, der bis zu drei Personen gleichzeitig mit Position (X und Y in Zentimetern) liefert. Hier hängt er am UART eines Raspberry Pi Pico W. Drei LEDs zeigen, auf welcher Seite vor dem Sensor jemand steht: grün links, gelb Mitte, rot rechts. Außerdem erkennt der Code, ob sich jemand vom Sensor entfernt oder auf ihn zubewegt, und schreibt `REIN` oder `RAUS` ins Terminal. MicroPython, eine Datei `main.py`.

## Bauteile

- Raspberry Pi Pico W (mit Header)*: https://amzn.to/4yJx9oa
- HLK-LD2450 24-GHz-Radar
- 3 LEDs: grün, gelb, rot
- 3 Widerstände 330 Ω
- Breadboard*: https://amzn.to/4fMlcFA
- Dupont-Kabel*: https://amzn.to/4fKjiFl
- USB-Kabel mit Datenleitung

*Affiliate-Link: Als Amazon-Partner verdiene ich an qualifizierten Käufen. Für dich ändert sich am Preis nichts.

## Verkabelung

![Schaltplan](bilder/schaltplan.png)

| Bauteil | Anschluss | Pico |
|---|---|---|
| Radar | 5V | VBUS (Pin 40) |
| Radar | GND | GND (Pin 38) |
| Radar | TX | GP1 (Pin 2, UART0 RX) |
| Radar | RX | GP0 (Pin 1, UART0 TX) |
| LED grün (links) | langes Bein über 330 Ω | GP15 (Pin 20) |
| LED gelb (Mitte) | langes Bein über 330 Ω | GP14 (Pin 19) |
| LED rot (rechts) | langes Bein über 330 Ω | GP13 (Pin 17) |
| alle LEDs | kurzes Bein | GND (Pin 13 oder 18) |

TX und RX sind über Kreuz verbunden: Der Sendeausgang des Radars geht an den Empfangseingang des Pico und umgekehrt. Die Datenpegel sind 3,3 V, ein Spannungsteiler ist nicht nötig. Der Radar wird über die Stiftleiste angeschlossen, der weiße Stecker bleibt frei. Der Sensor schaut in den Raum, die LEDs stehen von links nach rechts in der Reihenfolge grün, gelb, rot.

## Software

Du brauchst:

- [MicroPython auf dem Pico und Thonny](../EINSTIEG.md#micropython-raspberry-pi-pico). Für den Pico W lädst du die Firmware `RPI_PICO_W`.

Bibliotheken sind nicht nötig, `machine`, `time` und `math` sind in MicroPython eingebaut. Der Radar sendet mit 256000 Baud Datenpakete mit 30 Byte, `main.py` liest sie direkt aus.

## Flashen

1. MicroPython für den Pico W auf den Pico bringen (einmalig, siehe [Einstieg](../EINSTIEG.md#micropython-raspberry-pi-pico)).
2. Mit Thonny: `main.py` öffnen, **Datei > Speichern unter > Raspberry Pi Pico**, Name `main.py`.
3. Alternativ mit `mpremote`: `pip install mpremote`, dann `mpremote cp main.py :main.py` und `mpremote reset`.
4. Beim Start leuchten die drei LEDs kurz nacheinander. Stell dich vor den Radar: Je nach Winkel zum Sensor leuchtet grün, gelb oder rot. Im Terminal siehst du die Position jeder erkannten Person.

Einstellen kannst du oben in `main.py`: `ZONE_GRAD` (Breite der Mitte), `SPIEGELN = True` (falls links und rechts vertauscht sind), `REIN_WENN_WEITER = False` (falls der Sensor andersherum hängt) und `RICHTUNG_CM` (wie weit man sich bewegen muss, bis `REIN` oder `RAUS` zählt).

[Zurück zur Übersicht](../README.md)
