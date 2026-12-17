# Bodenfeuchtesensor am ESP32: Feuchte in Prozent (Türchen 14)

**Anleitung im Video:** [Pflanze hat Durst? So misst ein ESP32 die Bodenfeuchte](https://youtube.com/shorts/vUTxT-E8XU0)

Ein kapazitiver Bodenfeuchtesensor liefert einen Rohwert, der mit der Feuchte sinkt. Zuerst liest du mit dem Kalibrier-Sketch die Werte für trocken (Luft) und nass (Wasser) aus. Mit diesen Zahlen zeigt der zweite Sketch die Feuchte in Prozent auf dem OLED.

![Aufbau](bilder/aufbau.jpg)

## Bauteile

- FireBeetle 2 ESP32-C6*: https://link.amazon/B07QEEqd9
- Grove Capacitive Moisture Sensor (kapazitiver Bodenfeuchtesensor mit Grove-Kabel)
- OLED-Display 0,91", 128x32, I2C*: https://amzn.to/4w2Az2K
- Breadboard*: https://amzn.to/4fMlcFA
- Dupont-Kabel*: https://amzn.to/4fKjiFl

*Affiliate-Link: Als Amazon-Partner verdiene ich an qualifizierten Käufen. Für dich ändert sich am Preis nichts.

## Verkabelung

![Schaltplan](bilder/schaltplan.png)

Das Grove-Kabel hat vier Adern, genutzt werden drei. Die vierte (im Video weiß) bleibt frei. Das Bild zeigt die Reihenfolge am Sensor, die Pins am Board stehen in der Tabelle.

| Bauteil | Pin am Bauteil | Pin am FireBeetle 2 |
|---|---|---|
| Bodenfeuchtesensor | 3,3 V (rot) | 3V3 |
| Bodenfeuchtesensor | GND (schwarz) | GND |
| Bodenfeuchtesensor | Signal (gelb) | GPIO2 (analoger Eingang) |
| OLED 0,91" | SDA | GPIO19 (SDA) |
| OLED 0,91" | SCL | GPIO20 (SCL) |
| OLED 0,91" | VCC | 3V3 |
| OLED 0,91" | GND | GND |

GPIO0 ist auf dem Board für die Akkumessung belegt und deshalb nicht frei.

## Software

Du brauchst:

- [Arduino IDE](../EINSTIEG.md#arduino-ide)
- [ESP32-Boardpaket](../EINSTIEG.md#esp32-boardpaket)
- [Bibliotheken](../EINSTIEG.md#bibliotheken): Adafruit GFX Library, Adafruit SSD1306 (Wire ist schon dabei)

## Flashen

Zwei Sketches, in dieser Reihenfolge:

1. Board per USB-C anschließen, in der Arduino IDE "FireBeetle 2 ESP32-C6" und den Port wählen. Aktiviere unter Werkzeuge "USB CDC On Boot", damit der Serielle Monitor (115200 Baud) funktioniert.
2. `pflanzensensor_kalibrierung` öffnen und hochladen. Das OLED zeigt den Rohwert (RAW) und die Spannung in mV.
3. Sensor trocken in die Luft halten und den Wert notieren (im Video etwa 2070). Dann bis zur Markierung ins Wasser tauchen und wieder notieren (etwa 1340). Deine Werte weichen ab.
4. `pflanzensensor_oled` öffnen und oben im Sketch `TROCKEN` und `NASS` durch deine Werte ersetzen.
5. Hochladen. Das OLED zeigt jetzt die Feuchte in Prozent. Stecke den Sensor in die Blumenerde.

[Zurück zur Übersicht](../README.md)
