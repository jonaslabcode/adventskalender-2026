# Tuerchen 21: Radar LD2410C allein am Pico W (MicroPython)
#
# Eigener Aufbau, unabhaengig von Tuerchen 19:
#   Radar VCC  -> VBUS (Pin 40, 5 V)
#   Radar GND  -> GND  (Pin 38)
#   Radar OUT  -> GP4  (Pin 6), liefert 3,3 V, kein Spannungsteiler
#   LED        -> GP15 (Pin 20, unten ganz rechts) ueber Vorwiderstand, kurzes Bein an GND
#   TX und RX vom Radar bleiben frei.
#
# LED blinkt = der Radar meldet einen Menschen, auch wenn er ganz still sitzt.
# Die Onboard-LED blinkt mit.
from machine import Pin
import time

RADAR_OUT_PIN = 4       # GP4, Pin 6
LED_PIN = 15            # GP15, Pin 20 (unten ganz rechts)

PAUSE_MS = 50           # etwa 20 Durchlaeufe pro Sekunde
ENTPRELLEN = 3          # so oft in Folge muss OUT gleich sein (3 x 50 ms)
NACHLAUF_S = 3          # LED bleibt nach der letzten Meldung so lange an
AUSGABE_ALLE_MS = 500   # Serial-Ausgabe, gut lesbar fuer den Dreh
BLINK_MS = 200          # Blinktakt, solange jemand erkannt wird

radar = Pin(RADAR_OUT_PIN, Pin.IN, Pin.PULL_DOWN)   # ohne Radar liest der Pin Low
led = Pin(LED_PIN, Pin.OUT, value=0)
try:
    onboard = Pin("LED", Pin.OUT, value=0)
except Exception:
    onboard = None

# Startzeichen: LED 3 Mal blinken
for _ in range(3):
    led.value(1); time.sleep_ms(150)
    led.value(0); time.sleep_ms(150)
print("Tuerchen 21: Radar LD2410C bereit")

stabil = 0
zaehler = 0
an_bis = 0
war_an = False
letzte_ausgabe = 0

while True:
    jetzt = time.ticks_ms()
    roh = radar.value()
    if onboard:
        onboard.value(roh)

    if roh != stabil:
        zaehler += 1
        if zaehler >= ENTPRELLEN:
            stabil = roh
            zaehler = 0
    else:
        zaehler = 0

    if stabil:
        an_bis = time.ticks_add(jetzt, NACHLAUF_S * 1000)
    an = bool(stabil) or time.ticks_diff(an_bis, jetzt) > 0
    if an != war_an:
        print(">>> Mensch erkannt" if an else ">>> Niemand mehr da")
        war_an = an

    # Solange jemand da ist, blinkt die LED (Alarm), sonst aus
    blink = (jetzt // BLINK_MS) % 2 if an else 0
    led.value(blink)
    if onboard:
        onboard.value(blink)

    if time.ticks_diff(jetzt, letzte_ausgabe) >= AUSGABE_ALLE_MS:
        letzte_ausgabe = jetzt
        print("Radar: {}".format("MENSCH" if an else "leer"))

    time.sleep_ms(PAUSE_MS)
