# ESP32 Akku in Prozent: Fuel Gauge MAX17048 (Türchen 12)

**Anleitung im Video:** [Akkuspannung lügt: So zeigt dein ESP32 echte Prozent](https://youtube.com/shorts/1BBSegeEGw4)

Die Akkuspannung allein sagt nicht, wie voll der Akku ist: Unter Last fällt sie ab. Der MAX17048 Fuel Gauge misst die Spannung am Akku, rechnet sie mit einem Akkumodell in Prozent um und schätzt die Laderate in %/h. Das OLED zeigt Prozent, Laden oder Entladen und die Rate. Per USB-Kabel kommen die Werte zusätzlich als CSV auf den Seriellen Monitor.

![Aufbau](bilder/aufbau.jpg)

## Bauteile

- FireBeetle 2 ESP32-C6*: https://link.amazon/B07QEEqd9
- MAX17048 LiPo/Li-Ion Batterie-Monitor (Fuel Gauge)*: https://amzn.to/4rfsgQF
- OLED-Display 0,91", 128x32, I2C*: https://amzn.to/4w2Az2K
- LiPo- oder Li-Ion-Akku mit JST-PH-2.0-Stecker
- Breadboard*: https://amzn.to/4fMlcFA
- Dupont-Kabel*: https://amzn.to/4fKjiFl
- Für die USB-Erkennung: Widerstände 2x 100 kΩ und 1x 47 kΩ

*Affiliate-Link: Als Amazon-Partner verdiene ich an qualifizierten Käufen. Für dich ändert sich am Preis nichts.

## Verkabelung

![Schaltplan USB-Erkennung](bilder/schaltplan.png)

Das Bild zeigt den Spannungsteiler für die USB-Erkennung (GPIO7): 100 kΩ von 5V zur Mitte, von dort 100 kΩ und 47 kΩ in Reihe nach GND. Die 5V werden so auf etwa 3V heruntergeteilt, damit der Pin sie vertragen kann. Im Bild kommen die 5V von einem USB-Modul, bei dir nimmst du den VIN-Pin des FireBeetle (5V vom USB-Kabel).

Akku und Fuel Gauge: Der Akku kommt an den Eingang des MAX17048-Moduls, der Ausgang des Moduls geht in die JST-Buchse des FireBeetle. So misst der Gauge unter Last. Gauge und OLED teilen sich den I2C-Bus.

| Bauteil | Pin am Bauteil | Pin am FireBeetle 2 |
|---|---|---|
| MAX17048 | SDA | GPIO19 (SDA) |
| MAX17048 | SCL | GPIO20 (SCL) |
| MAX17048 | Versorgung | 3V3 und GND |
| OLED 0,91" | SDA | GPIO19 (SDA) |
| OLED 0,91" | SCL | GPIO20 (SCL) |
| OLED 0,91" | VCC | 3V3 |
| OLED 0,91" | GND | GND |
| Spannungsteiler USB | oberes Ende (100 kΩ) | VIN (5V) |
| Spannungsteiler USB | Mitte zwischen 100 kΩ und 100 kΩ | GPIO7 |
| Spannungsteiler USB | unteres Ende | GND |
| Akkuspannung (nur zum Vergleich) | | GPIO0, über den Teiler auf dem Board, nichts zu verdrahten |

I2C-Adressen: OLED 0x3C, MAX17048 0x36.

## Software

Du brauchst:

- [Arduino IDE](../EINSTIEG.md#arduino-ide)
- [ESP32-Boardpaket](../EINSTIEG.md#esp32-boardpaket)
- [Bibliotheken](../EINSTIEG.md#bibliotheken): Adafruit GFX Library, Adafruit SSD1306, Adafruit MAX1704X (Wire ist schon dabei)

## Flashen

1. Board per USB-C anschließen.
2. In der Arduino IDE das Board "FireBeetle 2 ESP32-C6" und den Port wählen.
3. Unter Werkzeuge "USB CDC On Boot" aktivieren, sonst bleibt der Serielle Monitor leer.
4. `tuerchen_12_fuel_gauge.ino` öffnen und hochladen.
5. Seriellen Monitor mit 115200 Baud öffnen.
6. Steht auf dem OLED "Gauge fehlt", prüfe SDA, SCL und die Versorgung des MAX17048.
7. USB abziehen: Die Laderate kippt erst nach bis zu einer Minute von Plus auf Minus, weil sie geschätzt wird.

[Zurück zur Übersicht](../README.md)
