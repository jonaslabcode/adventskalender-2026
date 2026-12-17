# ESP32 vs. Raspberry Pi: Wer bootet schneller? (Türchen 1)

**Anleitung im Video:** [ESP32 vs. Raspberry Pi: Wann nimmst du was?](https://youtube.com/shorts/RsXHiRddmn0)

Zwei Boards, dasselbe Blinkmuster: Ein XIAO ESP32-C6 und ein Raspberry Pi 4 lassen ihre eingebaute LED blinken (150 ms an, 150 ms aus, 150 ms an, 800 ms aus). So siehst du, wie unterschiedlich lange beide nach dem Einstecken des Stroms brauchen, bis dein Code läuft.

<img src="bilder/aufbau.jpg" alt="Aufbau: XIAO ESP32-C6 und Raspberry Pi 4 mit Stoppuhr" width="360">

## Bauteile

- Seeed Studio XIAO ESP32-C6
- Raspberry Pi 4
- microSD-Karte für den Pi und Kartenleser
- USB-C-Kabel für beide Boards (Strom und Programmierung)

Es wird nichts verdrahtet. Beide Boards nutzen ihre eingebaute LED.

## Verkabelung

Keine externe Verkabelung nötig.

| Board | LED | Pin / Pfad | Hinweis |
|---|---|---|---|
| XIAO ESP32-C6 | User-LED | GPIO 15 | invertiert: LOW = an, HIGH = aus |
| Raspberry Pi 4 | ACT-LED | `/sys/class/leds/ACT` (Fallback `led0`) | wird per Skript gesteuert |

## Software

Du brauchst:

- Für den ESP32-C6: [Arduino IDE](../EINSTIEG.md#arduino-ide) und das [ESP32-Boardpaket](../EINSTIEG.md#esp32-boardpaket). Es werden keine zusätzlichen Bibliotheken benötigt.
- Für den Pi: den [Raspberry Pi Imager](../EINSTIEG.md#raspberry-pi-imager) oder das Skript `brennen.sh`.

## Flashen

### ESP32-C6 (Ordner `esp_blink`)

1. Arduino IDE öffnen und `esp_blink/esp_blink.ino` laden.
2. Unter Werkzeuge > Board das Board **XIAO_ESP32C6** wählen (im ESP32-Boardpaket enthalten).
3. Das Board per USB-C anschließen, den Port wählen und auf Hochladen klicken.

Das Programm schaltet GPIO 15 im Muster 150/150/150/800 ms. Es nutzt weder Serial noch WLAN, deshalb startet das Muster praktisch sofort nach dem Einstecken.

### Raspberry Pi 4 (Ordner `pi`)

Der Pi startet Linux. Das Blinkmuster läuft als systemd-Dienst und beginnt erst, wenn das System oben ist. Dazu enthält der Ordner:

- `pi/boot-blink.sh`: setzt die ACT-LED auf manuell und blinkt im Muster. Außerdem schreibt es Zeitwerte in `boot_zeit.txt` auf der Boot-Partition.
- `pi/boot-blink.service`: der systemd-Dienst dazu.
- `pi/user-data`: cloud-init-Konfiguration, die beides beim ersten Start einrichtet (Hostname `bootrennen`, Benutzer `jonas`). Das Skript und der Dienst sind darin eingebettet, du musst also nichts einzeln kopieren.

**Variante A: Raspberry Pi Imager (empfohlen)**

1. Im [Raspberry Pi Imager](../EINSTIEG.md#raspberry-pi-imager) Raspberry Pi OS Lite für den Pi 4 auf die microSD-Karte schreiben.
2. Die Karte danach noch einmal einstecken, die Partition `bootfs` erscheint.
3. Die Datei `pi/user-data` auf die Boot-Partition kopieren und die vorhandene `user-data` ersetzen.
4. Karte in den Pi stecken und Strom anschließen. Nach dem Start blinkt die ACT-LED im Muster.

**Variante B: `brennen.sh` (nur macOS)**

Das Skript schreibt ein Raspberry-Pi-OS-Lite-Image (`.img.xz`) per `dd` auf die Karte. Es ist auf einen bestimmten Kartenleser eingestellt und bricht ab, wenn Größe oder Gerät nicht passen. So überschreibst du nicht versehentlich eine falsche Platte.

```
./brennen.sh <größe in bytes> <image.img.xz>
```

Voraussetzung ist das Programm `xz` (macOS: `brew install xz`). Vor dem ersten Einsatz musst du im Skript an deine Karte anpassen:

- `DISK=disk7`: die Disk-Nummer deiner Karte (`diskutil list`, genau prüfen).
- `"TS5 Card Reader"`: der Name deines Kartenlesers (`diskutil info diskN`, Zeile Device / Media Name).

Die erwartete Größe in Bytes steht bei `diskutil info diskN` unter Disk Size. Danach kopierst du wie in Variante A die `user-data` auf die Boot-Partition.

[Zurück zur Übersicht](../README.md)
