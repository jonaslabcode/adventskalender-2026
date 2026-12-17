//! türchen 16: 12-v-pumpe über irlz44n (low-side) per pwm stufenlos regeln.
//! BOOT startet/stoppt den demo-ablauf, das oled zeigt phase und prozent,
//! dazu steuerung über usb-serial (on, off, p <0-100>, demo).
#![no_std]
#![no_main]

mod button;
mod command;
mod display;
mod pump;
mod serial;

use embassy_executor::Spawner;
use embassy_time::Duration;
use esp_hal::{
    gpio::{AnyPin, DriveMode, Input, InputConfig, Level, Output, OutputConfig, Pull},
    i2c::master::{Config as I2cConfig, I2c},
    ledc::{
        LSGlobalClkSource, Ledc, LowSpeed,
        channel::{self, ChannelIFace},
        timer::{self, TimerIFace},
    },
    time::Rate,
    timer::timg::TimerGroup,
    usb::usb_serial_jtag::{Config as UsbConfig, UsbSerialJtag},
};

use ssd1306::prelude::DisplayRotation;

use crate::pump::Pump;

// ───────────────────────── konfiguration ─────────────────────────

/// gpio am gate (über 330 Ω). bewusst kein strapping-pin (c6: 4, 5, 8, 9, 15).
/// als zahl, weil auch der panic-handler den pin damit zurückholt.
const PUMP_GPIO: u8 = 18;

/// pwm-frequenz am gate. 20 khz liegt über dem hörbereich, die pumpe pfeift nicht.
/// höher heißt mehr schaltverluste im mosfet (gate wird über 330 Ω umgeladen).
const PWM_FREQ_KHZ: u32 = 20;

/// duty-auflösung. 10 bit = 1024 stufen, bei 20 khz geht das mit dem 80-mhz-takt noch sauber.
const PWM_RESOLUTION: timer::config::Duty = timer::config::Duty::Duty10Bit;

/// unter diesem duty (in %) dreht die pumpe aus dem stand nicht an.
/// jeder wert über 0 wird mindestens auf MIN_DUTY gesetzt. einstellen: siehe README.
const MIN_DUTY: u8 = 30;

/// anlauf-kick: beim start aus dem stillstand kurz 100 %, dann der zielwert.
/// hilft gegen haftreibung bei niedrigen duty-werten. KICK_MS = 0 schaltet ihn ab.
const KICK_MS: u64 = 150;

/// demo-ablauf (alle zeiten in millisekunden)
const DEMO_OFF_MS: u64 = 3_000; // aus
const DEMO_FULL_MS: u64 = 3_000; // voll an
const DEMO_RAMP_MS: u64 = 5_000; // rampe hoch bzw. runter
const DEMO_HOLD_MS: u64 = 3_000; // oben halten

/// während der rampe wird nur jede n-te prozentstufe geloggt, sonst 70 zeilen in 5 s
const RAMP_LOG_STEP: u8 = 10;

/// BOOT-taste (GPIO9) entprellen
const BUTTON_DEBOUNCE_MS: u64 = 30;

/// oled: ssd1306 128x32 an den i2c-pins des firebeetle (SDA GPIO19, SCL GPIO20), adresse 0x3C.
/// Rotate180, weil das display kopfüber eingebaut ist; Rotate0 für normal.
const OLED_ROTATION: DisplayRotation = DisplayRotation::Rotate180;
const I2C_FREQ_KHZ: u32 = 400;
/// mindestabstand zwischen zwei bildern; ein flush dauert bei 400 khz ca. 13 ms
const OLED_MIN_REDRAW_MS: u64 = 50;

// ─────────────────────────────────────────────────────────────────

esp_bootloader_esp_idf::esp_app_desc!();

/// typisierte fehler beim aufsetzen der pwm. jeder fehler führt zu: gate low, pumpe aus.
enum SetupError {
    Timer(timer::Error),
    Channel(channel::Error),
}

impl core::fmt::Display for SetupError {
    fn fmt(&self, f: &mut core::fmt::Formatter<'_>) -> core::fmt::Result {
        match self {
            SetupError::Timer(err) => write!(f, "LEDC-Timer {err:?} (Frequenz/Aufloesung passt nicht zum Takt?)"),
            SetupError::Channel(err) => write!(f, "LEDC-Kanal {err:?}"),
        }
    }
}

#[esp_rtos::main]
async fn main(spawner: Spawner) -> ! {
    let peripherals = esp_hal::init(esp_hal::Config::default());

    // allererste hardware-aktion: gate aktiv auf low ziehen. bis hierhin (rom-bootloader,
    // 2nd-stage-bootloader) hält der externe 10-kΩ-pull-down das gate unten.
    // safety: PUMP_GPIO wird sonst nirgends benutzt (peripherals.GPIO18 bleibt unberührt)
    let gate = Output::new(unsafe { AnyPin::steal(PUMP_GPIO) }, Level::Low, OutputConfig::default());

    let timg0 = TimerGroup::new(peripherals.TIMG0);
    esp_rtos::start(timg0.timer0);

    // usb-serial zuerst, damit auch setup-fehler im monitor landen.
    // spawn schlägt nur fehl, wenn eine task schon läuft: programmierfehler -> panic -> gate low
    match UsbSerialJtag::new(peripherals.USB_DEVICE, peripherals.GPIO13, peripherals.GPIO12, UsbConfig::default()) {
        Ok(usb) => {
            let (rx, tx) = usb.into_async().split();
            spawner.spawn(serial::writer_task(tx).expect("writer task already spawned"));
            spawner.spawn(serial::reader_task(rx).expect("reader task already spawned"));
        }
        // pumpe, taste und oled laufen trotzdem, nur ohne log und befehle
        Err(err) => esp_println::println!("USB-Serial nicht verfuegbar: {err:?}"),
    }

    let button = Input::new(peripherals.GPIO9, InputConfig::default().with_pull(Pull::Up));
    spawner.spawn(button::button_task(button, Duration::from_millis(BUTTON_DEBOUNCE_MS)).expect("button task already spawned"));

    match I2c::new(peripherals.I2C0, I2cConfig::default().with_frequency(Rate::from_khz(I2C_FREQ_KHZ))) {
        Ok(i2c) => {
            let i2c = i2c.with_sda(peripherals.GPIO19).with_scl(peripherals.GPIO20).into_async();
            spawner.spawn(
                display::display_task(i2c, OLED_ROTATION, Duration::from_millis(OLED_MIN_REDRAW_MS))
                    .expect("display task already spawned"),
            );
        }
        Err(err) => serial::log_fmt(format_args!("I2C-Setup fehlgeschlagen ({err:?}), OLED aus")),
    }

    let mut ledc = Ledc::new(peripherals.LEDC);
    ledc.set_global_slow_clock(LSGlobalClkSource::APBClk);
    let mut pwm_timer = ledc.timer::<LowSpeed>(timer::Number::Timer0);
    let mut pwm_channel = ledc.channel(channel::Number::Channel0, gate);

    // die pwm übernimmt den pin erst mit duty 0, also ohne zwischenzeitlichen high-pegel
    if let Err(err) = setup_pwm(&mut pwm_timer, &mut pwm_channel) {
        force_gate_low();
        serial::log_fmt(format_args!("FEHLER pwm-setup: {err} -> Pumpe aus, Firmware angehalten"));
        park().await;
    }

    serial::log_fmt(format_args!(
        "MOSFET-Pumpe bereit: {PWM_FREQ_KHZ} kHz, MIN_DUTY {MIN_DUTY} %, Kick {KICK_MS} ms. BOOT = Start/Stop. Befehle: on | off | p <0-100> | demo"
    ));

    let pump = Pump::new(pwm_channel, pump::Settings {
        min_duty: MIN_DUTY,
        kick: Duration::from_millis(KICK_MS),
        demo: pump::DemoTimes {
            off: Duration::from_millis(DEMO_OFF_MS),
            full: Duration::from_millis(DEMO_FULL_MS),
            ramp: Duration::from_millis(DEMO_RAMP_MS),
            hold: Duration::from_millis(DEMO_HOLD_MS),
        },
        ramp_log_step: RAMP_LOG_STEP,
    });
    pump.run().await
}

fn setup_pwm<'a>(
    pwm_timer: &'a mut esp_hal::ledc::timer::Timer<'a, LowSpeed>,
    pwm_channel: &mut esp_hal::ledc::channel::Channel<'a, LowSpeed>,
) -> Result<(), SetupError> {
    pwm_timer
        .configure(timer::config::Config {
            duty: PWM_RESOLUTION,
            clock_source: timer::LSClockSource::APBClk,
            frequency: Rate::from_khz(PWM_FREQ_KHZ),
        })
        .map_err(SetupError::Timer)?;
    pwm_channel
        .configure(channel::config::Config {
            timer: pwm_timer,
            duty_pct: 0,
            drive_mode: DriveMode::PushPull,
        })
        .map_err(SetupError::Channel)
}

/// holt PUMP_GPIO aus der pwm-matrix zurück und treibt es fest auf low.
/// nutzt `steal`, weil es auch aus dem panic-handler laufen muss, wo der pin längst der pwm gehört.
fn force_gate_low() {
    // safety: der pin wird nur noch auf low gezwungen, danach läuft kein code mehr, der ihn nutzt
    let pin = unsafe { AnyPin::steal(PUMP_GPIO) };
    // Output hat kein Drop: der pin bleibt auch nach dem scope aktiv low
    let _gate = Output::new(pin, Level::Low, OutputConfig::default());
}

async fn park() -> ! {
    loop {
        embassy_time::Timer::after_secs(3600).await;
    }
}

#[panic_handler]
fn panic(info: &core::panic::PanicInfo) -> ! {
    force_gate_low();
    esp_println::println!("\r\nPANIC: {info}\r\nPumpe aus (Gate low), Firmware angehalten.");
    loop {
        core::hint::spin_loop();
    }
}
