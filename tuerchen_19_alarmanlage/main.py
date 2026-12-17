# Tuerchen 19: Alarmanlage an der Tuer mit HC-SR04 am Pico (MicroPython)
#
# Idee: Beim Start lernt der Pico den freien Abstand (Ruhewert, z. B. bis zur
# gegenueberliegenden Wand). Wird es deutlich kuerzer, steht jemand im Weg:
# Alarm, die LED blinkt ein paar Sekunden. Danach ist der Alarm gesperrt, bis
# der Weg wieder eine Weile frei ist. So loest das Durchgehen nur einmal aus,
# auch wenn danach noch Beine oder Fuesse kurz im Strahl sind.
from machine import Pin, time_pulse_us
import time

TRIG_PIN = 2          # GP2, Pin 4
ECHO_PIN = 3          # GP3, Pin 5 (ueber Spannungsteiler 1k / 2k)
LED_PIN = 15          # GP15, Pin 20 (ueber 220 Ohm)

MESS_PAUSE_MS = 60    # etwa 15 Messungen pro Sekunde
LERNZEIT_S = 2        # so lange beim Start den freien Abstand lernen
AUSLOESEN_CM = 25     # so viel kuerzer als frei = jemand im Weg
FREI_TOLERANZ_CM = 12 # so nah am Ruhewert gilt der Weg als frei
FREI_DAUER_S = 2      # so lange muss der Weg frei sein, bevor neu scharf
ALARM_DAUER_S = 3     # so lange blinkt die LED
BLINK_MS = 100        # an und aus je 100 ms, also 5 Mal pro Sekunde
MAX_CM = 400          # kein Echo zaehlt als "weit weg"

trig = Pin(TRIG_PIN, Pin.OUT, value=0)
echo = Pin(ECHO_PIN, Pin.IN)
led = Pin(LED_PIN, Pin.OUT, value=0)


def messen():
    trig.value(0); time.sleep_us(2)
    trig.value(1); time.sleep_us(10)
    trig.value(0)
    us = time_pulse_us(echo, 1, 30000)
    if us < 0:
        return MAX_CM
    cm = us * 0.0343 / 2
    return min(max(cm, 2), MAX_CM)


def median(werte):
    s = sorted(werte)
    return s[len(s) // 2]


def ruhewert_lernen():
    print("Lerne den freien Abstand, bitte aus dem Weg gehen ...")
    werte = []
    ende = time.ticks_add(time.ticks_ms(), LERNZEIT_S * 1000)
    while time.ticks_diff(ende, time.ticks_ms()) > 0:
        werte.append(messen())
        led.value(not led.value())
        time.sleep_ms(MESS_PAUSE_MS)
    led.value(0)
    frei = median(werte)
    print("Freier Abstand: {:.1f} cm, Alarm unter {:.1f} cm".format(frei, frei - AUSLOESEN_CM))
    return frei


frei = ruhewert_lernen()
letzte = []
scharf = True
alarm_bis = 0
frei_seit = None

while True:
    jetzt = time.ticks_ms()
    letzte = (letzte + [messen()])[-3:]
    wert = median(letzte)
    print("Abstand: {:6.1f} cm".format(wert))

    if scharf and wert < frei - AUSLOESEN_CM:
        print(">>> ALARM: Jemand an der Tür!")
        scharf = False
        alarm_bis = time.ticks_add(jetzt, ALARM_DAUER_S * 1000)
        frei_seit = None

    # LED: waehrend des Alarms blinken, sonst aus
    if time.ticks_diff(alarm_bis, jetzt) > 0:
        led.value((jetzt // BLINK_MS) % 2)
    else:
        led.value(0)

    # erst wieder scharf, wenn der Weg eine Weile frei war und der Alarm vorbei ist
    if not scharf:
        if abs(wert - frei) <= FREI_TOLERANZ_CM:
            if frei_seit is None:
                frei_seit = jetzt
            elif (time.ticks_diff(jetzt, frei_seit) >= FREI_DAUER_S * 1000
                  and time.ticks_diff(alarm_bis, jetzt) <= 0):
                scharf = True
                print("Wieder scharf.")
        else:
            frei_seit = None

    time.sleep_ms(MESS_PAUSE_MS)
