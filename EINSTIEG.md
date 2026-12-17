# Einstieg: Was du auf dem Rechner brauchst

Einmal einrichten, dann laufen alle Türchen. Jedes Türchen sagt in seinem Abschnitt „Software“, welche Teile davon es braucht. Die Links führen zu den offiziellen Anleitungen, dort steht der jeweils aktuelle Weg für Windows, macOS und Linux.

## Arduino IDE

Für fast alle Türchen (ESP8266 und ESP32 mit Arduino-Code).

1. Arduino IDE 2 herunterladen: https://www.arduino.cc/en/software
   - Windows: Installer (`.exe`) ausführen.
   - macOS: `.dmg` öffnen, Arduino IDE in den Programme-Ordner ziehen.
   - Linux: AppImage herunterladen, ausführbar machen (`chmod +x arduino-ide_*.AppImage`) und starten.
2. Ordner des Türchens öffnen: in der IDE **Datei > Öffnen** und die `.ino`-Datei wählen. Ordnername und Dateiname müssen gleich sein, so liegen sie im Repo bereits.
3. Seriellen Monitor öffnen: **Werkzeuge > Serieller Monitor**, Baudrate unten rechts auf `115200`.

Linux: Damit die IDE auf den USB-Port darf, einmal `sudo usermod -aG dialout $USER` ausführen und neu anmelden (bei Arch-basierten Systemen heißt die Gruppe `uucp`).

## ESP8266-Boardpaket

Für die Türchen mit dem NodeMCU (ESP8266).

1. **Datei > Einstellungen**, bei „Zusätzliche Boardverwalter-URLs“ eintragen:
   `https://arduino.esp8266.com/stable/package_esp8266com_index.json`
2. **Werkzeuge > Board > Boardverwalter**, nach `esp8266` suchen, Paket „esp8266 by ESP8266 Community“ installieren.
3. Board wählen: **Werkzeuge > Board > esp8266 > NodeMCU 1.0 (ESP-12E Module)**.

Offizielle Anleitung: https://arduino-esp8266.readthedocs.io/en/latest/installing.html

## ESP32-Boardpaket

Für die Türchen mit ESP32-C6 (FireBeetle 2, XIAO). Der C6 braucht Version 3.x des Pakets.

1. **Datei > Einstellungen**, bei „Zusätzliche Boardverwalter-URLs“ eintragen (mehrere URLs mit Komma trennen):
   `https://espressif.github.io/arduino-esp32/package_esp32_index.json`
2. **Werkzeuge > Board > Boardverwalter**, nach `esp32` suchen, Paket „esp32 by Espressif Systems“ ab Version 3.0 installieren.
3. Board wählen: **Werkzeuge > Board > esp32**, dann je nach Türchen „DFRobot FireBeetle 2 ESP32-C6“ oder „XIAO_ESP32C6“. Steht das Board nicht in der Liste, „ESP32C6 Dev Module“ nehmen.
4. Bei ESP32-C6 mit nativem USB: **Werkzeuge > USB CDC On Boot > Enabled**, sonst bleibt der Serielle Monitor leer.

Offizielle Anleitung: https://docs.espressif.com/projects/arduino-esp32/en/latest/installing.html

## Bibliotheken

Die Bibliotheken stehen im Abschnitt „Software“ des Türchens. Installieren über **Sketch > Bibliothek einbinden > Bibliotheken verwalten**, Namen suchen, „Installieren“ klicken. Fragt die IDE nach Abhängigkeiten (zum Beispiel „Adafruit BusIO“), „Alle installieren“ wählen.

## USB-Treiber

Ob du einen Treiber brauchst, hängt vom USB-Chip auf dem Board ab.

- **ESP32-C6 (FireBeetle 2, XIAO):** USB ist im Chip eingebaut, kein Treiber nötig.
- **NodeMCU V3 mit CH340** (meist die günstigen Boards): Windows braucht den Treiber von WCH, https://www.wch-ic.com/downloads/CH341SER_EXE.html. macOS und Linux bringen ihn mit.
- **NodeMCU mit CP2102:** Treiber von Silicon Labs, https://www.silabs.com/developers/usb-to-uart-bridge-vcp-drivers (Windows, ältere macOS-Versionen). Linux bringt ihn mit.

Taucht nach dem Einstecken kein Port unter **Werkzeuge > Port** auf: anderes USB-Kabel probieren. Viele Kabel laden nur und übertragen keine Daten.

## PlatformIO

Für Türchen, die eine `platformio.ini` haben (statt einer `.ino` direkt im Ordner).

- Am einfachsten als Erweiterung für Visual Studio Code: https://platformio.org/install/ide?install=vscode. Danach den Türchen-Ordner in VS Code öffnen, unten in der Statusleiste auf den Pfeil „Upload“ klicken.
- Nur Kommandozeile: https://docs.platformio.org/en/latest/core/installation/index.html, dann im Türchen-Ordner `pio run -t upload` und `pio device monitor`.

Bibliotheken lädt PlatformIO selbst aus `lib_deps` in der `platformio.ini`.

## Rust (ESP32)

Für die Türchen mit `Cargo.toml`. Der ESP32-C6 ist ein RISC-V-Chip, dafür reicht die normale Rust-Toolchain, `espup` brauchst du nicht.

1. Rust über rustup installieren: https://rustup.rs (Windows: `rustup-init.exe`, macOS und Linux: der Befehl auf der Seite).
2. Flash-Werkzeug installieren: `cargo install espflash --locked`. Linux braucht dafür vorher `libudev-dev` (Debian, Ubuntu) bzw. `systemd-devel` (Fedora). Anleitung: https://github.com/esp-rs/espflash
3. Im Türchen-Ordner `cargo run --release` ausführen. Die passende Rust-Version steht in `rust-toolchain.toml` und wird beim ersten Lauf automatisch geladen, `cargo run` baut, flasht und öffnet den Monitor. Auf macOS und Linux geht auch `./flash.sh`.

Mehr zu Rust auf dem ESP32: https://docs.espressif.com/projects/rust/book/

## MicroPython (Raspberry Pi Pico)

Für Türchen mit einer `main.py` (Raspberry Pi Pico).

1. MicroPython-Firmware laden: https://micropython.org/download/RPI_PICO/ (für den Pico W: https://micropython.org/download/RPI_PICO_W/), Datei mit der Endung `.uf2`.
2. **BOOTSEL**-Taste am Pico gedrückt halten und dabei per USB einstecken. Am Rechner erscheint ein Laufwerk `RPI-RP2`.
3. Die `.uf2`-Datei auf dieses Laufwerk ziehen. Der Pico startet neu, das Laufwerk verschwindet. Das ist richtig so.
4. Thonny installieren: https://thonny.org (Windows, macOS, Linux). Unten rechts als Interpreter „MicroPython (Raspberry Pi Pico)“ wählen.

Linux: Für den Zugriff auf den Port wie bei der Arduino IDE einmal `sudo usermod -aG dialout $USER` und neu anmelden.

## Raspberry Pi Imager

Für Türchen 1 (Raspberry Pi 4, nicht der Pico). Schreibt Raspberry Pi OS auf die SD-Karte.

- Download für Windows, macOS und Linux: https://www.raspberrypi.com/software/
- Wie die eigene Startkonfiguration dazukommt, steht in der README von Türchen 1.

[Zurück zur Übersicht](README.md)
