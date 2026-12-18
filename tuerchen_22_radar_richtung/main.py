# Tuerchen 22: Radar LD2450 am Pico W, rein oder raus? (MicroPython)
#
# Eigener Aufbau, unabhaengig von Tuerchen 19 und 21:
#   Radar 5V   -> VBUS (Pin 40)
#   Radar GND  -> GND  (Pin 38)
#   Radar TX   -> GP1  (Pin 2, UART0 RX)   ueber Kreuz!
#   Radar RX   -> GP0  (Pin 1, UART0 TX)
#   LED gruen  -> GP15 (Pin 20) ueber 330 Ohm: Person links vor dem Sensor
#   LED gelb   -> GP14 (Pin 19) ueber 330 Ohm: Person in der Mitte
#   LED rot    -> GP13 (Pin 17) ueber 330 Ohm: Person rechts
#   Kurze LED-Beine an GND. Datenpegel 3,3 V, kein Spannungsteiler.
#
# Der Sensor haengt im Tuerrahmen und schaut in den Raum.
# Abstand (Y) wird groesser = rein, wird kleiner = raus (Ausgabe "REIN" / "RAUS" im Terminal).
# Haengt er andersherum: REIN_WENN_WEITER = False.
from machine import Pin, UART
import time, math

UART_BAUD = 256000
REIN_WENN_WEITER = True
RICHTUNG_CM = 40         # so viel muss sich Y aendern, damit eine Richtung zaehlt
FENSTER_MS = 1500        # in diesem Zeitfenster
RICHTUNG_ANZEIGE_MS = 2500
AUSGABE_ALLE_MS = 300
WEG_NACH_MS = 1500       # so lange kein Ziel = niemand da

uart = UART(0, baudrate=UART_BAUD, tx=Pin(0), rx=Pin(1), rxbuf=1024)
# LEDs von links nach rechts: gruen, gelb, rot
led_links = Pin(15, Pin.OUT, value=0)   # gruen, GP15 Pin 20
led_mitte = Pin(14, Pin.OUT, value=0)   # gelb,  GP14 Pin 19
led_rechts = Pin(13, Pin.OUT, value=0)  # rot,   GP13 Pin 17
MITTE_CM = 4         # Grad (nur RELATIV)
RELATIV = False      # False: feste Zonen nach Winkel zum Sensor
ZONE_GRAD = 12       # Mitte = -12 bis +12 Grad vor dem Sensor
STILL_CM = 3         # Grad: Bewegung darunter gilt als Stillstehen
STILL_MS = 5000      # so lange stillstehen = neuer Ausgangspunkt (alle LEDs blinken)
RESET_BLINK_MS = 900
SPIEGELN = False     # True, falls links und rechts vertauscht sind

KOPF = b"\xAA\xFF\x03\x00"
ENDE = b"\x55\xCC"


def wert(lo, hi):
    """LD2450: oberstes Bit 1 = positiv, 0 = negativ, Rest Betrag in mm."""
    roh = lo | (hi << 8)
    return roh - 0x8000 if roh & 0x8000 else -roh


def ziele(rahmen):
    """Bis zu drei Ziele als (x_cm, y_cm)."""
    out = []
    for i in range(3):
        b = rahmen[4 + i * 8: 12 + i * 8]
        if b == b"\x00" * 8:
            continue
        x = wert(b[0], b[1]) / 10
        y = wert(b[2], b[3]) / 10
        if y != 0:
            out.append((x, y))
    return out


for led in (led_links, led_mitte, led_rechts):
    led.value(1); time.sleep_ms(200); led.value(0)
print("Tuerchen 22: Radar LD2450 bereit")

puffer = b""
verlauf = []              # (zeit, y) des naechsten Ziels
anker_x = None
glatt_w = None
still_seit = 0
still_x = None
reset_bis = 0
zuletzt_gesehen = 0
richtung = None
richtung_bis = 0
letzte_ausgabe = 0
aktuell = []

while True:
    jetzt = time.ticks_ms()
    n = uart.any()
    if n:
        puffer += uart.read(n)
        while True:
            a = puffer.find(KOPF)
            if a < 0:
                puffer = puffer[-3:]
                break
            if len(puffer) < a + 30:
                puffer = puffer[a:]
                break
            rahmen = puffer[a:a + 30]
            puffer = puffer[a + 30:]
            if rahmen[28:30] != ENDE:
                continue
            aktuell = ziele(rahmen)
            if aktuell:
                zuletzt_gesehen = jetzt
                y = min(aktuell, key=lambda z: z[1])[1]
                verlauf.append((jetzt, y))

    verlauf = [(t, y) for t, y in verlauf if time.ticks_diff(jetzt, t) <= FENSTER_MS]
    if len(verlauf) >= 3 and time.ticks_diff(richtung_bis, jetzt) <= 0:
        dy = verlauf[-1][1] - verlauf[0][1]
        if abs(dy) >= RICHTUNG_CM:
            weiter = dy > 0
            richtung = "REIN" if weiter == REIN_WENN_WEITER else "RAUS"
            richtung_bis = time.ticks_add(jetzt, RICHTUNG_ANZEIGE_MS)
            print(">>> {}".format(richtung))
            verlauf = []

    da = time.ticks_diff(jetzt, zuletzt_gesehen) < WEG_NACH_MS and zuletzt_gesehen != 0
    zeigt = time.ticks_diff(richtung_bis, jetzt) > 0
    blink = (jetzt // 150) % 2
    # Relativ: Stillstehen setzt den Ausgangspunkt (alle LEDs blinken kurz),
    # danach zeigt gruen eine Bewegung nach links, rot nach rechts, gelb = am Ausgangspunkt
    seite = None
    if da and aktuell:
        zx, zy = min(aktuell, key=lambda z: z[1])
        # Winkel statt cm: links/rechts unabhaengig davon, wie weit weg man steht
        roh_w = math.degrees(math.atan2(zx, zy))
        glatt_w = roh_w if glatt_w is None else glatt_w * 0.6 + roh_w * 0.4
        x = glatt_w
        if SPIEGELN:
            x = -x
        if anker_x is None:
            # Erste Erkennung: sofort Ausgangspunkt, damit gleich etwas leuchtet
            anker_x = x
            still_x = x
            still_seit = jetzt
            reset_bis = time.ticks_add(jetzt, RESET_BLINK_MS)
            print(">>> Ausgangspunkt gesetzt")
        elif still_x is None or abs(x - still_x) > STILL_CM:
            still_x = x
            still_seit = jetzt
        elif time.ticks_diff(jetzt, still_seit) >= STILL_MS and (anker_x is None or abs(x - anker_x) > STILL_CM):
            anker_x = x
            reset_bis = time.ticks_add(jetzt, RESET_BLINK_MS)
            print(">>> Ausgangspunkt gesetzt")
        if not RELATIV:
            seite = "MITTE" if abs(x) <= ZONE_GRAD else ("LINKS" if x < 0 else "RECHTS")
            reset_bis = 0
        elif anker_x is not None:
            dx = x - anker_x
            seite = "MITTE" if abs(dx) <= MITTE_CM else ("LINKS" if dx < 0 else "RECHTS")
    else:
        anker_x = None
        still_x = None
        glatt_w = None
    if time.ticks_diff(reset_bis, jetzt) > 0:
        b_ = (jetzt // 150) % 2
        led_links.value(b_); led_mitte.value(b_); led_rechts.value(b_)
    else:
        led_links.value(seite == "LINKS")
        led_mitte.value(seite == "MITTE")
        led_rechts.value(seite == "RECHTS")

    if time.ticks_diff(jetzt, letzte_ausgabe) >= AUSGABE_ALLE_MS:
        letzte_ausgabe = jetzt
        if aktuell and da:
            txt = "  ".join("P{}: x {:5.0f} cm  y {:5.0f} cm".format(i + 1, x, y) for i, (x, y) in enumerate(aktuell))
        else:
            txt = "niemand"
        print("{}  {}  {}  {}".format(txt, "" if glatt_w is None else "{:+.0f} Grad".format(glatt_w), seite or "", richtung if zeigt else ""))

    time.sleep_ms(10)
