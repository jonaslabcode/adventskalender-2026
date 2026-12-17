//! BOOT-taste (GPIO9, aktiv low): jeder druck schickt StartStop an die pumpe.
//! gepollt statt per interrupt: 10 ms raster reicht für eine taste und braucht keinen gpio-handler.

use embassy_time::{Duration, Timer};
use esp_hal::gpio::Input;

use crate::{command::Command, serial};

const POLL: Duration = Duration::from_millis(10);

#[embassy_executor::task]
pub async fn button_task(button: Input<'static>, debounce: Duration) {
    loop {
        wait_until(&button, true).await;
        // entprellen: nur zählen, wenn die taste nach DEBOUNCE noch gedrückt ist
        Timer::after(debounce).await;
        if button.is_high() {
            continue;
        }
        if serial::COMMANDS.try_send(Command::StartStop).is_err() {
            serial::log_fmt(format_args!("BOOT ignoriert, Pumpe noch beschaeftigt"));
        }
        wait_until(&button, false).await;
        Timer::after(debounce).await;
    }
}

async fn wait_until(button: &Input<'_>, pressed: bool) {
    while button.is_low() != pressed {
        Timer::after(POLL).await;
    }
}
