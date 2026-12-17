# Kippschalter (Türchen 17)

ON-ON-Kippschalter (Hailege MTS-202, 6 Beine) am FireBeetle 2 ESP32-C6. Reihe A schaltet eine LED rein per Hardware, Reihe B zieht GPIO3 auf GND. Das OLED zeigt AN oder AUS. Rust mit esp-hal 1.3, Toolchain wie bei Türchen 16 (`tuerchen_16_mosfet_pumpe`).

## Flashen

```
./flash.sh                          # normal: Pull-up an, 50 ms entprellt
./flash.sh --features ohne-pullup   # Shot 5.2: kein Pull-up, kein Entprellen
```

Das Skript baut, flasht und öffnet den Monitor (`Ctrl+C` beendet). Jeder Wechsel erscheint dort als `Schalter AN` oder `Schalter AUS`. Ohne USB, also am Akku, läuft alles genauso, nur ohne Monitor.

## Verkabelung

- Reihe A: Mitte → 3V3, Seite X → 330 Ω → LED Anode, LED Kathode → GND
- Reihe B: Mitte → GND, Seite X → GPIO3
- OLED 0,91" (SSD1306, 0x3C): SDA GPIO19, SCL GPIO20, VCC 3V3, GND
- Seite X per Durchgangsprüfung finden, Details im Craft-Storybook Türchen 17

## OLED

Kopfzeile: `Pull-up an` bzw. `Pull-up AUS` und ein Zähler `#n` der Wechsel seit dem Start. Darunter steht groß `AN` (Schalter zu, Pin LOW) oder `AUS` (Schalter offen, Pin HIGH). Die Anzeige ist um 180° gedreht wie bei Türchen 16, `OLED_ROTATION` in `src/main.rs` ändert das.

## Shot 5.2: der Fehler ohne Pull-up

Mit `--features ohne-pullup` hängt GPIO3 bei offenem Schalter in der Luft. Jeder zufällige Pegelwechsel wird sofort angezeigt, der Zähler läuft hoch. Ob und wie stark der Pin kippt, hängt von Kabellänge und Umgebung ab. Bleibt er ruhig, mit dem Finger an die offene Litze an GPIO3 oder an das Bein auf Seite X von Reihe B fassen. Danach mit `./flash.sh` wieder die normale Variante flashen: Die Anzeige steht ruhig.

Im Code ist der Unterschied eine Zeile: `Pull::Up` statt `Pull::None` (Konstante `PULLUP` in `src/main.rs`).

## Konstanten

Oben in `src/main.rs`: `SWITCH_GPIO` (3), `PULLUP`, `DEBOUNCE_MS` (50, ohne Pull-up 0), `POLL_MS` (5), `OLED_ROTATION`, `I2C_FREQ_KHZ`.
