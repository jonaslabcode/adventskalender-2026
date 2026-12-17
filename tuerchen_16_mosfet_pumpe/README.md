# Pumpe mit MOSFET und ESP32 per PWM steuern (Türchen 16)

12-V-Pumpe über einen IRLZ44N (Low-Side) per PWM stufenlos regeln. FireBeetle 2 ESP32-C6, Rust mit esp-hal 1.3 und Embassy (esp-rtos).

![Aufbau](bilder/aufbau.jpg)

## Bauteile

- FireBeetle 2 ESP32-C6*: https://link.amazon/B07QEEqd9
- IRLZ44N N-Kanal-MOSFET (Logic Level)*: https://link.amazon/B0cMJdJaH
- 12-V-Peristaltikpumpe*: https://link.amazon/B01rJeLEy
- OLED-Display 0,91" (SSD1306, 128x32)*: https://amzn.to/4w2Az2K
- Widerstand 330 Ω und Widerstand 10 kΩ (Sortiment*: https://link.amazon/B0huGrJRV)
- Freilaufdiode (an der Pumpe)
- Netzteil 12 V (im Video ein Labornetzteil)
- Breadboard*: https://amzn.to/4fMlcFA
- Dupont-Kabel*: https://amzn.to/4fKjiFl

*Affiliate-Link: Als Amazon-Partner verdiene ich an qualifizierten Käufen. Für dich ändert sich am Preis nichts.

## Flashen

```
./flash.sh
```

Das Skript baut, flasht und öffnet den Monitor. Beenden mit `Ctrl+C`, Reset mit `Ctrl+R`.

Nach dem Start ist die Pumpe aus (OLED: `STOP BOOT = Start`). **BOOT** startet das Programm, nochmal BOOT stoppt es (Pumpe aus), der nächste Druck beginnt wieder von vorn. BOOT nicht beim Einstecken oder Reset gedrückt halten, sonst startet der C6 im Download-Modus.

Zusätzlich gehen getippte Befehle an den ESP:

| Befehl | Wirkung |
|---|---|
| `on` | 100 % |
| `off` | aus |
| `p 45` | 45 % (Werte unter MIN_DUTY werden auf MIN_DUTY angehoben) |
| `demo` | Programm von vorn starten (wie BOOT) |

`on`, `off` und `p` beenden das Programm (OLED: `MANUELL`). Jede Änderung erscheint im Log, z. B. `Pumpe 45 %`.

Voraussetzung: `rustup` und `espflash` (beides über Homebrew installiert). Die Toolchain 1.100.1 ist in `rust-toolchain.toml` gepinnt und wird beim ersten Lauf installiert. `cargo run --release` direkt geht auch, aber nur wenn die rustup-Proxys im PATH vor dem Homebrew-`rust` stehen. Das Skript sorgt dafür.

## Verkabelung

![Schaltplan](bilder/schaltplan.png)

Der Schaltplan zeigt die Leistungsseite mit MOSFET, Gate-Widerständen und Pumpe. Der Pin "GPIO" im Bild ist GPIO18. Die Freilaufdiode (parallel zur Pumpe) und das OLED sind dort nicht eingezeichnet, siehe Tabelle.

| Bauteil-Pin | Board-Pin / Anschluss |
|---|---|
| Gate IRLZ44N | GPIO18 über 330 Ω |
| Gate IRLZ44N | 10 kΩ nach GND (hält das Gate beim Booten und Flashen unten) |
| Source IRLZ44N | GND |
| Drain IRLZ44N | Pumpe Minus |
| Pumpe Plus | Netzteil Plus (12 V) |
| Freilaufdiode | direkt an der Pumpe, Kathode an Plus |
| Netzteil Minus | mit GND des ESP verbunden |
| OLED SDA | GPIO19 |
| OLED SCL | GPIO20 |
| OLED VCC | 3V3 |
| OLED GND | GND |

OLED: SSD1306 128x32, I2C-Adresse 0x3C.

## Software

Du brauchst:

- [Rust für ESP32](../EINSTIEG.md#rust-esp32) (rustup und espflash)
- [USB-Treiber](../EINSTIEG.md#usb-treiber), falls das Board nicht erkannt wird

Die Bibliotheken (esp-hal, esp-rtos, embassy, ssd1306, embedded-graphics) lädt Cargo beim ersten Bauen automatisch.

## OLED

Kopfzeile: Modus und Phase (`PROG Rampe hoch`, `STOP BOOT = Start`, `MANUELL seriell`). Darunter der aktuelle Duty groß in Prozent und ein Balken. Die Anzeige ist um 180° gedreht (`OLED_ROTATION`). Wird kein Display gefunden, steht das im Monitor und die Pumpe läuft normal weiter.

## Programm (Schleife, bis BOOT)

3 s aus → 3 s 100 % → 3 s aus → Rampe hoch in 5 s → 3 s halten → Rampe runter in 5 s.

Die Rampen laufen zwischen MIN_DUTY und 100 %, nicht ab 0 %. Unter MIN_DUTY steht die Pumpe ohnehin, so ist die ganze Rampe als Drehzahländerung sichtbar.

## MIN_DUTY für die eigene Pumpe einstellen

MIN_DUTY ist der kleinste Duty, bei dem die Pumpe aus dem Stillstand sicher anläuft. Er hängt von Pumpe, Spannung und Füllung ab (trocken läuft sie leichter an als mit Wasser).

1. In `src/main.rs` `MIN_DUTY = 0` und `KICK_MS = 0` setzen, `./flash.sh`.
2. `off`, dann `p 15`. Läuft sie nicht an: `off`, `p 20`, `off`, `p 25` usw. Wichtig ist jedes Mal das `off` davor, sonst misst du den Weiterlauf statt des Anlaufs.
3. Den ersten Wert, bei dem sie dreimal hintereinander anläuft, plus 5 % als `MIN_DUTY` eintragen.
4. `KICK_MS` zurück auf 150 (oder 0 lassen, wenn sie auch ohne Kick sauber anläuft).

## Sicherheit

- Pin beim Start: Bis die Firmware läuft (ROM- und 2nd-Stage-Bootloader, auch beim Flashen) ist GPIO18 ein Eingang. Der 10-kΩ-Pull-down hält das Gate auf 0 V, der MOSFET sperrt. Danach setzt die Firmware den Pin als erste Hardware-Aktion aktiv auf LOW und übergibt ihn erst mit Duty 0 an die PWM.
- Panic: Der Panic-Handler holt GPIO18 aus der PWM zurück (Signal-Auswahl wieder auf GPIO), treibt ihn LOW und hält die Firmware an. CPU-Exceptions (z. B. Stack Overflow) laufen in esp-hal ebenfalls über den Panic-Handler.
- Fehler beim PWM-Setup: Pin LOW, Meldung im Monitor, Firmware hält an.

## Konstanten

Alle Werte stehen oben in `src/main.rs`: `PUMP_GPIO` (18), PWM-Frequenz (20 kHz), Auflösung (10 bit), `MIN_DUTY`, `KICK_MS`, Demo-Zeiten, Log-Raster der Rampe, Entprellzeit der Taste, OLED-Drehung und Bildrate.

Hinweis für die Kamera: Mit `KICK_MS = 150` beginnt jede Rampe mit 150 ms Vollgas, bevor sie auf MIN_DUTY fällt. Wenn das im Bild stört und die Pumpe auch ohne Kick anläuft, `KICK_MS = 0` setzen.

[Zurück zur Übersicht](../README.md)
