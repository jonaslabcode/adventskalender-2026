# ESP32 Sprachassistent mit Claude: Mikrofon, Lautsprecher und KI am ESP32-S3 (Türchen 24)

**Anleitung im Video:** folgt am 24.12.2026

Das Finale: Du hältst die BOOT-Taste am ESP32-S3 gedrückt und stellst eine Frage. Der ESP nimmt deine Stimme mit einem I2S-Mikrofon auf und schickt sie per WLAN an einen Rechner im Heimnetz (hier ein Mac mini). Dort macht Whisper aus der Sprache Text, Claude schreibt eine kurze Antwort, Piper macht daraus wieder Sprache. Der ESP spielt die Antwort über einen I2S-Verstärker und einen Lautsprecher ab. Claude kennt alle 24 Türchen des Kalenders und antwortet auf Deutsch in ein bis drei Sätzen. Auf dem Mac mini dauert die ganze Kette etwa drei Sekunden.

## Bauteile

- ESP32-S3-DevKitC-1 N16R8 (16 MB Flash, 8 MB PSRAM)
- I2S-Mikrofon ICS-43434 (Breakout)*: https://link.amazon/B051ox0U7
- I2S-Verstärker MAX98357A (Breakout)*: https://link.amazon/B00mZE0Uf
- Lautsprecher 3 W, 4 Ω*: https://link.amazon/B06YZdNY2
- Breadboard*: https://amzn.to/4fMlcFA
- Dupont-Kabel*: https://amzn.to/4fKjiFl
- USB-Kabel mit Datenleitung
- Ein Rechner im selben WLAN, auf dem der Server läuft (Mac mit Apple-Chip, im Video ein Mac mini)

*Affiliate-Link: Als Amazon-Partner verdiene ich an qualifizierten Käufen. Für dich ändert sich am Preis nichts.

## Verkabelung

| Bauteil | Anschluss | ESP32-S3 |
|---|---|---|
| Mikrofon ICS-43434 | 3V3 | 3V3 |
| Mikrofon | GND | GND |
| Mikrofon | L/R | GND (linker Kanal) |
| Mikrofon | SCK (Bit-Takt) | GPIO 4 |
| Mikrofon | WS (Wortauswahl) | GPIO 5 |
| Mikrofon | SD (Daten) | GPIO 6 |
| Verstärker MAX98357A | VIN | 5V |
| Verstärker | GND | GND |
| Verstärker | BCLK | GPIO 4 |
| Verstärker | LRC | GPIO 5 |
| Verstärker | DIN | GPIO 7 |
| Verstärker | GAIN, SD | frei lassen |
| Lautsprecher | + und − | Klemmen des Verstärkers |
| Taste | BOOT-Taste auf dem Board | GPIO 0 (nichts zu verkabeln) |

Mikrofon und Verstärker teilen sich Bit-Takt (GPIO 4) und Wortauswahl (GPIO 5). Deshalb läuft alles über einen einzigen I2S-Port: Beim Sprechen ist der Empfangskanal aktiv, bei der Antwort der Sendekanal.

## Hinweise

**Pins:** Beim N16R8 gehören GPIO 35 bis 37 dem Octal-PSRAM, GPIO 19 und 20 dem USB. Auch GPIO 26 bis 32 sind tabu (Flash). GPIO 4 bis 7 sind frei.

**Spannung:** Das Mikrofon läuft mit 3,3 V, der Verstärker mit 5 V. Verwechsle die beiden nicht. Der Verstärker zieht bei lauter Wiedergabe mehr Strom, ein gutes USB-Kabel und ein ordentliches Netzteil helfen.

**Lautstärke:** Offene GAIN-Leitung bedeutet 9 dB Verstärkung. Die Lautstärke stellst du im Sketch mit `LAUTSTAERKE` ein. Hält man Mikrofon und Lautsprecher dicht zusammen, pfeift es nicht, weil nie gleichzeitig aufgenommen und abgespielt wird. Etwas Abstand verbessert trotzdem die Aufnahme.

**Datenschutz:** Die Aufnahme verlässt dein Heimnetz nicht. Nur der Text deiner Frage geht an Claude.

## Software

Du brauchst:

- [Arduino IDE und ESP32-Boardpaket](../EINSTIEG.md#arduino-ide) (Version 3.x des Pakets)
- [uv](https://docs.astral.sh/uv/) für den Server (ein Befehl zur Installation, siehe Link)
- Die Claude Code CLI (`claude`), einmal eingeloggt. Sie ist die Verbindung zu Claude, du brauchst keinen API-Schlüssel im Code.
- `ffmpeg` (auf dem Mac: `brew install ffmpeg`)

## Server starten

Der Server liegt im Ordner `server/`. Einmalig die deutsche Piper-Stimme laden (ca. 60 MB, landet in `~/.cache/piper`):

```
cd server
uv run python -m piper.download_voices --download-dir ~/.cache/piper de_DE-thorsten-medium
```

Beim ersten Start lädt Whisper sein Modell (`mlx-community/whisper-large-v3-turbo`, rund 1,5 GB) in den Hugging-Face-Cache. Dann:

```
uv run server.py
```

Wenn `Server läuft auf Port 8424` erscheint, ist er bereit. Zum Testen ohne ESP:

```
say -v Anna 'Was war eigentlich in Türchen zwanzig?' -o test.aiff
ffmpeg -i test.aiff -ar 16000 -ac 1 -c:a pcm_s16le test.wav
curl --data-binary @test.wav http://localhost:8424/frage -o antwort.wav
afplay antwort.wav
```

Der Server schreibt für jede Frage die erkannte Frage, die Antwort und die Zeit je Stufe (Spracherkennung, Claude, Sprachausgabe) ins Terminal. Einstellen kannst du über Umgebungsvariablen: `PORT`, `CLAUDE_MODELL`, `PIPER_STIMME`, `WHISPER_MODELL`. Die Türchen-Liste, die Claude kennt, steht in `server/tuerchen.md`.

Der Server hat keine Anmeldung und ist nur fürs Heimnetz gedacht. Stelle ihn nicht ins Internet.

## Flashen

1. Board in der Arduino IDE wählen: **Werkzeuge > Board > esp32 > ESP32S3 Dev Module**. Dazu: **PSRAM: OPI PSRAM**, **Flash Size: 16MB**, **Partition Scheme: 16M Flash (3MB APP/9.9MB FATFS)**, **USB CDC On Boot: Enabled**.
2. `firmware/sprachassistent/sprachassistent.ino` öffnen und hochladen. Zum Flashen hältst du BOOT gedrückt und tippst RESET, falls der Port nicht erscheint.
3. Serieller Monitor mit 115200 Baud: Beim ersten Start kennt der ESP kein WLAN und öffnet das Einrichtungs-Portal.
4. Mit dem Handy mit dem WLAN **Tuer24-Setup** verbinden. Die Seite öffnet sich meist von selbst, sonst `http://192.168.4.1` aufrufen. WLAN-Name und Passwort eintragen. Bei **Server** steht `mein-mac.local`: Trage hier den Namen oder die IP-Adresse deines Rechners ein (Mac: Systemeinstellungen > Allgemein > Teilen, dort steht der Name mit `.local`). Speichern, der ESP startet neu.
5. Ein kurzer Ton sagt: bereit. Jetzt BOOT gedrückt halten, sprechen, loslassen. Die LED auf dem Board zeigt den Ablauf: rot = Aufnahme, orange = Server denkt, grün = Antwort läuft, violett blinkend = Fehler.
6. Anderes WLAN oder anderer Server: BOOT 20 Sekunden gedrückt halten, dann öffnet sich das Portal wieder. Auch wenn das WLAN nicht erreichbar ist, öffnet es sich nach 20 Sekunden von selbst.

Die Zugangsdaten stehen nur im Flash des ESP, nicht im Code. Einstellen kannst du oben im Sketch: die Pins, `LAUTSTAERKE`, `MAX_SEKUNDEN` (längste Aufnahme, 15 s) und `MIKRO_VERSTAERKUNG_SHIFT`.

Ohne Arduino IDE geht es auch mit der Kommandozeile: `arduino-cli compile` im Ordner `firmware/sprachassistent` (die Board-Einstellungen stehen in `sketch.yaml`).

[Zurück zur Übersicht](../README.md)
