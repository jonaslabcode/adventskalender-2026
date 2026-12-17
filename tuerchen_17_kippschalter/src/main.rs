//! türchen 17: kippschalter (reihe B) an GPIO3 einlesen, OLED zeigt AN oder AUS.
//! reihe A schaltet die LED rein per hardware, dafür gibt es hier keinen code.
//! `--features ohne-pullup` baut die fehler-variante zur demo: pin ohne pull-up, ohne entprellen.
#![no_std]
#![no_main]

use core::fmt::Write as _;

use embedded_graphics::{
    mono_font::{
        MonoTextStyle,
        ascii::{FONT_6X10, FONT_10X20},
    },
    pixelcolor::BinaryColor,
    prelude::*,
    text::{Alignment, Baseline, Text, TextStyleBuilder},
};
use esp_hal::{
    delay::Delay,
    gpio::{Input, InputConfig, Pull},
    i2c::master::{Config as I2cConfig, I2c},
    main,
    time::{Duration, Instant, Rate},
};
use heapless::String;
use ssd1306::{I2CDisplayInterface, Ssd1306, prelude::*};

// ───────────────────────── konfiguration ─────────────────────────

/// GPIO3: kein strapping-pin (c6: 4, 5, 8, 9, 15), nicht die akkumessung (GPIO0)
const SWITCH_GPIO: u8 = 3;

/// normal: interner pull-up hält den offenen pin sauber auf HIGH, schalter zu zieht auf GND.
/// fehler-variante: kein pull-up, der offene pin hängt in der luft.
const PULLUP: bool = !cfg!(feature = "ohne-pullup");

/// der hebel prellt beim umlegen ein paar ms. erst wenn der pegel so lange steht, zählt er.
/// in der fehler-variante 0, damit jedes zufällige kippen sichtbar wird.
const DEBOUNCE_MS: u64 = if PULLUP { 50 } else { 0 };

/// abfrage-raster des pins
const POLL_MS: u32 = 5;

/// oled 0,91" 128x32 (ssd1306, 0x3C) an SDA GPIO19, SCL GPIO20.
/// Rotate180 wie in türchen 16 (display kopfüber eingebaut), sonst Rotate0.
const OLED_ROTATION: DisplayRotation = DisplayRotation::Rotate180;
const I2C_FREQ_KHZ: u32 = 400;

// ─────────────────────────────────────────────────────────────────

esp_bootloader_esp_idf::esp_app_desc!();

#[derive(Clone, Copy, PartialEq, Eq)]
enum Lever {
    /// schalter zu: pin auf GND gezogen
    On,
    /// schalter offen: pin HIGH (mit pull-up) oder zufällig (ohne)
    Off,
}

impl Lever {
    fn from_pin(pin: &Input) -> Self {
        if pin.is_low() { Lever::On } else { Lever::Off }
    }

    fn label(self) -> &'static str {
        match self {
            Lever::On => "AN",
            Lever::Off => "AUS",
        }
    }
}

#[main]
fn main() -> ! {
    let peripherals = esp_hal::init(esp_hal::Config::default());
    let delay = Delay::new();

    let pull = if PULLUP { Pull::Up } else { Pull::None };
    // safety: SWITCH_GPIO wird nur hier benutzt, peripherals.GPIO3 bleibt unberührt
    let switch = Input::new(unsafe { esp_hal::gpio::AnyPin::steal(SWITCH_GPIO) }, InputConfig::default().with_pull(pull));

    let mut display = match I2c::new(peripherals.I2C0, I2cConfig::default().with_frequency(Rate::from_khz(I2C_FREQ_KHZ))) {
        Ok(i2c) => {
            let i2c = i2c.with_sda(peripherals.GPIO19).with_scl(peripherals.GPIO20);
            let mut d = Ssd1306::new(I2CDisplayInterface::new(i2c), DisplaySize128x32, OLED_ROTATION)
                .into_buffered_graphics_mode();
            match d.init() {
                Ok(()) => Some(d),
                Err(err) => {
                    esp_println::println!("OLED nicht gefunden ({err:?}), nur serielle Ausgabe");
                    None
                }
            }
        }
        Err(err) => {
            esp_println::println!("I2C-Setup fehlgeschlagen ({err:?}), nur serielle Ausgabe");
            None
        }
    };

    esp_println::println!(
        "Kippschalter bereit: GPIO{SWITCH_GPIO}, Pull-up {}, Entprellen {DEBOUNCE_MS} ms",
        if PULLUP { "an" } else { "AUS (Fehler-Variante)" }
    );

    let mut stable = Lever::from_pin(&switch);
    let mut candidate = stable;
    let mut candidate_since = Instant::now();
    let mut changes: u32 = 0;
    show(&mut display, stable, changes);

    loop {
        let raw = Lever::from_pin(&switch);
        if raw != candidate {
            candidate = raw;
            candidate_since = Instant::now();
        }
        if candidate != stable && candidate_since.elapsed() >= Duration::from_millis(DEBOUNCE_MS) {
            stable = candidate;
            changes = changes.wrapping_add(1);
            esp_println::println!("Schalter {}", stable.label());
            show(&mut display, stable, changes);
        }
        delay.delay_millis(POLL_MS);
    }
}

type Display<'a> = Ssd1306<
    I2CInterface<I2c<'a, esp_hal::Blocking>>,
    DisplaySize128x32,
    ssd1306::mode::BufferedGraphicsMode<DisplaySize128x32>,
>;

/// kopfzeile: pull-up-zustand und zahl der wechsel (zeigt in der fehler-demo, wie wild der pin kippt).
/// darunter AN oder AUS groß und mittig.
fn show(display: &mut Option<Display<'_>>, lever: Lever, changes: u32) {
    let Some(d) = display else { return };
    d.clear_buffer();

    let small = MonoTextStyle::new(&FONT_6X10, BinaryColor::On);
    let big = MonoTextStyle::new(&FONT_10X20, BinaryColor::On);
    let centered = TextStyleBuilder::new().alignment(Alignment::Center).baseline(Baseline::Top).build();

    let mut head: String<32> = String::new();
    let _ = write!(head, "Pull-up {}  #{changes}", if PULLUP { "an" } else { "AUS" });

    // zeichnen in den puffer kann nicht fehlschlagen (Infallible)
    let _ = Text::with_baseline(head.as_str(), Point::zero(), small, Baseline::Top).draw(d);
    let _ = Text::with_text_style(lever.label(), Point::new(64, 12), big, centered).draw(d);

    if let Err(err) = d.flush() {
        esp_println::println!("OLED-Fehler: {err:?}");
    }
}

#[panic_handler]
fn panic(info: &core::panic::PanicInfo) -> ! {
    esp_println::println!("\r\nPANIC: {info}");
    loop {
        core::hint::spin_loop();
    }
}
