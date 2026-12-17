# Kippschalter am ESP32: Pull-up und Entprellen (Türchen 17)

ON-ON-Kippschalter (Hailege MTS-202, 6 Beine) am FireBeetle 2 ESP32-C6. Reihe A schaltet eine LED rein per Hardware, Reihe B zieht GPIO3 auf GND. Das OLED zeigt AN oder AUS. Rust mit esp-hal 1.3, Toolchain wie bei Türchen 16 (`tuerchen_16_mosfet_pumpe`).

![Aufbau](bilder/aufbau.jpg)

## Bauteile

- FireBeetle 2 ESP32-C6*: https://link.amazon/B07QEEqd9
- Kippschalter Hailege MTS-202, AN/AN, 6 Beine (10 Stück)*: https://link.amazon/B034x8DWZ
- OLED-Display 0,91" (SSD1306, 128x32)*: https://amzn.to/4w2Az2K
- LED (Set*: https://link.amazon/B03bFyrpH)
- Widerstand 330 Ω (Sortiment*: https://link.amazon/B0huGrJRV)
- Breadboard*: https://amzn.to/4fMlcFA
- Dupont-Kabel*: https://amzn.to/4fKjiFl

*Affiliate-Link: Als Amazon-Partner verdiene ich an qualifizierten Käufen. Für dich ändert sich am Preis nichts.

## Software

Du brauchst:

- [Rust für ESP32](../EINSTIEG.md#rust-esp32) (rustup und espflash)
- [USB-Treiber](../EINSTIEG.md#usb-treiber), falls das Board nicht erkannt wird

Die Bibliotheken (esp-hal, ssd1306, embedded-graphics, heapless) lädt Cargo beim ersten Bauen automatisch.

## Flashen

```
./flash.sh                          # normal: Pull-up an, 50 ms entprellt
./flash.sh --features ohne-pullup   # Fehler-Demo: kein Pull-up, kein Entprellen
```

Das Skript baut, flasht und öffnet den Monitor (`Ctrl+C` beendet). Jeder Wechsel erscheint dort als `Schalter AN` oder `Schalter AUS`. Ohne USB, also am Akku, läuft alles genauso, nur ohne Monitor.

## Verkabelung

![Schaltplan](bilder/schaltplan.png)

| Bauteil-Pin | Board-Pin / Anschluss |
|---|---|
| Schalter Reihe A, Mitte | 3V3 |
| Schalter Reihe A, Seite X | 330 Ω, dann LED Anode |
| LED Kathode | GND |
| Schalter Reihe B, Mitte | GND |
| Schalter Reihe B, Seite X | GPIO3 |
| OLED SDA | GPIO19 |
| OLED SCL | GPIO20 |
| OLED VCC | 3V3 |
| OLED GND | GND |

OLED: SSD1306 0,91", I2C-Adresse 0x3C. Seite X findest du per Durchgangsprüfung: das Bein, das in der aktuellen Schalterstellung mit der Mitte verbunden ist.

## OLED

Kopfzeile: `Pull-up an` bzw. `Pull-up AUS` und ein Zähler `#n` der Wechsel seit dem Start. Darunter steht groß `AN` (Schalter zu, Pin LOW) oder `AUS` (Schalter offen, Pin HIGH). Die Anzeige ist um 180° gedreht wie bei Türchen 16, `OLED_ROTATION` in `src/main.rs` ändert das.

## Fehler-Demo: ohne Pull-up

Mit `--features ohne-pullup` hängt GPIO3 bei offenem Schalter in der Luft. Jeder zufällige Pegelwechsel wird sofort angezeigt, der Zähler läuft hoch. Ob und wie stark der Pin kippt, hängt von Kabellänge und Umgebung ab. Bleibt er ruhig, mit dem Finger an die offene Litze an GPIO3 oder an das Bein auf Seite X von Reihe B fassen. Danach mit `./flash.sh` wieder die normale Variante flashen: Die Anzeige steht ruhig.

Im Code ist der Unterschied eine Zeile: `Pull::Up` statt `Pull::None` (Konstante `PULLUP` in `src/main.rs`).

## Konstanten

Oben in `src/main.rs`: `SWITCH_GPIO` (3), `PULLUP`, `DEBOUNCE_MS` (50, ohne Pull-up 0), `POLL_MS` (5), `OLED_ROTATION`, `I2C_FREQ_KHZ`.

[Zurück zur Übersicht](../README.md)
