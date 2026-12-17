# Tuerchen 20: Digitaler Adventskranz mit WS2812-Ring (24 LEDs) am Raspberry Pi Pico
# Anschluss: Ring 5V -> VBUS (Pin 40), GND -> GND (Pin 38), DIN -> 330 Ohm -> GP15 (Pin 20)
import machine, neopixel, time, random

PIN_DATEN = 15         # GP15, Pin 20 (unten ganz rechts)
ANZAHL = 24
HELLIGKEIT = 0.2       # max. 20 %, sonst zu viel Strom fuer USB
KERZEN = (0, 6, 12, 18)  # vier Kerzen, gleichmaessig verteilt
KERZEN_AN = 4          # 4. Advent: alle vier brennen
ANZUENDEN_MS = 1500    # Pause zwischen den Kerzen beim Start

ring = neopixel.NeoPixel(machine.Pin(PIN_DATEN), ANZAHL)

def farbe(r, g, b, h=1.0):
    f = HELLIGKEIT * h
    return (int(r * f), int(g * f), int(b * f))

TANNE = farbe(0, 90, 20, 0.35)   # Kranz: gedimmtes Gruen

def zeichnen(brennend):
    for i in range(ANZAHL):
        ring[i] = TANNE
    for k in KERZEN[:brennend]:
        flacker = random.uniform(0.55, 1.0)
        ring[k] = farbe(255, 120, 20, flacker)          # Flamme warm
        ring[(k + 1) % ANZAHL] = farbe(255, 80, 5, flacker * 0.3)  # Schein
        ring[(k - 1) % ANZAHL] = farbe(255, 80, 5, flacker * 0.3)
    ring.write()

# Start: Kerzen nacheinander anzuenden. BOOTSEL-Knopf druecken = Animation neu starten
import rp2

def neu_starten():
    ring.fill((0, 0, 0)); ring.write()
    while rp2.bootsel_button():   # warten bis losgelassen
        time.sleep_ms(20)
    time.sleep_ms(800)            # kurz dunkel, dann geht es los
    return time.ticks_ms()

start = time.ticks_ms()
while True:
    if rp2.bootsel_button():
        start = neu_starten()
    vergangen = time.ticks_diff(time.ticks_ms(), start)
    brennend = min(KERZEN_AN, 1 + vergangen // ANZUENDEN_MS)
    zeichnen(brennend)
    time.sleep_ms(random.randint(40, 110))
