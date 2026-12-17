# HC-SR04 Ultraschallsensor am Raspberry Pi Pico: Alarmanlage für die Tür (Türchen 19)

Ein HC-SR04 misst ständig den Abstand quer durch die Tür. Beim Start lernt der Pico zwei Sekunden lang den freien Abstand, zum Beispiel bis zur gegenüberliegenden Wand. Wird der Abstand um mehr als 25 cm kürzer, steht jemand im Weg: Die LED blinkt drei Sekunden. Danach ist der Alarm gesperrt, bis der Weg zwei Sekunden frei war. So löst einmal Durchgehen nur einen Alarm aus. MicroPython, eine Datei.

## Bauteile

- Raspberry Pi Pico (RP2040)*: https://link.amazon/B0ftLOGIO
- Ultraschallsensor HC-SR04
- LED und Widerstand 220 Ω
- Widerstände 1 kΩ und 2 kΩ (Spannungsteiler für ECHO)
- Breadboard*: https://amzn.to/4fMlcFA
- Dupont-Kabel*: https://amzn.to/4fKjiFl
- USB-Kabel mit Datenleitung

*Affiliate-Link: Als Amazon-Partner verdiene ich an qualifizierten Käufen. Für dich ändert sich am Preis nichts.

## Verkabelung

![Schaltplan](bilder/schaltplan.png)

| Bauteil | Anschluss | Pico |
|---|---|---|
| Pico | VBUS (Pin 40) | Plus-Schiene |
| Pico | GND (Pin 38) | Minus-Schiene |
| HC-SR04 | VCC | Plus-Schiene (5V aus VBUS) |
| HC-SR04 | GND | Minus-Schiene |
| HC-SR04 | TRIG | GP2 (Pin 4) |
| HC-SR04 | ECHO | Punkt A, von dort 1 kΩ nach Punkt B |
| Spannungsteiler | Punkt B | GP3 (Pin 5), außerdem 2 kΩ nach Minus |
| LED | langes Bein | über 220 Ω an GP15 (Pin 20) |
| LED | kurzes Bein | Minus-Schiene |

Warum der Spannungsteiler: Der HC-SR04 läuft mit 5V und gibt auf ECHO auch 5V aus. Die Pins des Pico vertragen nur 3,3V. 1 kΩ und 2 kΩ teilen die 5V auf etwa 3,3V herunter. TRIG braucht keinen Teiler, die 3,3V vom Pico reichen dem Sensor als Signal.

Die Plus- und Minus-Schienen vieler Breadboards sind in der Mitte unterbrochen. Alles auf eine Hälfte stecken.

## Software

Du brauchst:

- [MicroPython auf dem Pico und Thonny](../EINSTIEG.md#micropython-raspberry-pi-pico)

Bibliotheken sind nicht nötig, `machine` und `time` sind in MicroPython eingebaut.

## Flashen

1. MicroPython auf den Pico bringen (einmalig, siehe [Einstieg](../EINSTIEG.md#micropython-raspberry-pi-pico)).
2. `main.py` in Thonny öffnen.
3. **Datei > Speichern unter > Raspberry Pi Pico**, Name `main.py`. Unter diesem Namen startet der Code bei jedem Einstecken von selbst.
4. Aus dem Weg gehen und den Pico neu starten (in Thonny **Stop/Restart**). Zwei Sekunden lang blinkt die LED schnell: Der Pico lernt den freien Abstand. In der Shell von Thonny steht danach `Freier Abstand: … cm` und laufend der gemessene Abstand.

Einstellen kannst du oben in `main.py`: `AUSLOESEN_CM` (wie viel kürzer als frei ein Alarm ist), `ALARM_DAUER_S`, `FREI_DAUER_S` und die Pins.

[Zurück zur Übersicht](../README.md)
