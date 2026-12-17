//! oled 128x32 (ssd1306, i2c): zeigt modus/phase, prozent groß und einen balken.
//! um 180° gedreht eingebaut, siehe OLED_ROTATION in main.rs.

use core::fmt::Write as _;

use embassy_time::{Duration, Timer};
use embedded_graphics::{
    mono_font::{
        MonoTextStyle,
        ascii::{FONT_6X10, FONT_10X20},
    },
    pixelcolor::BinaryColor,
    prelude::*,
    primitives::{PrimitiveStyle, Rectangle},
    text::{Baseline, Text},
};
use esp_hal::{Async, i2c::master::I2c};
use heapless::String;
use ssd1306::{I2CDisplayInterface, Ssd1306Async, prelude::*};

use crate::{
    pump::{Mode, STATUS, Status},
    serial,
};

// layout 128x32: kopfzeile 10 px, darunter prozent (10x20) links und balken rechts
const BAR_X: i32 = 52;
const BAR_Y: i32 = 14;
const BAR_W: u32 = 128 - BAR_X as u32;
const BAR_H: u32 = 16;

#[embassy_executor::task]
pub async fn display_task(i2c: I2c<'static, Async>, rotation: DisplayRotation, min_redraw: Duration) {
    let interface = I2CDisplayInterface::new(i2c);
    let mut display = Ssd1306Async::new(interface, DisplaySize128x32, rotation).into_buffered_graphics_mode();

    if let Err(err) = display.init().await {
        // ohne oled läuft die pumpe normal weiter
        serial::log_fmt(format_args!("OLED nicht gefunden ({err:?}), Anzeige aus"));
        return;
    }

    loop {
        let status = STATUS.wait().await;
        display.clear_buffer();
        draw(&mut display, status);
        if let Err(err) = display.flush().await {
            serial::log_fmt(format_args!("OLED-Fehler: {err:?}"));
        }
        // begrenzt die bildrate während der rampe; STATUS hält nur den neuesten stand
        Timer::after(min_redraw).await;
    }
}

fn draw<D: DrawTarget<Color = BinaryColor>>(target: &mut D, status: Status) {
    let small = MonoTextStyle::new(&FONT_6X10, BinaryColor::On);
    let big = MonoTextStyle::new(&FONT_10X20, BinaryColor::On);

    let mut head: String<24> = String::new();
    let _ = match status.mode {
        Mode::Stopped => write!(head, "STOP  {}", status.phase),
        Mode::Demo => write!(head, "PROG  {}", status.phase),
        Mode::Manual => write!(head, "MANUELL {}", status.phase),
    };
    let mut percent: String<8> = String::new();
    let _ = write!(percent, "{}%", status.percent);

    // draw-fehler gibt es beim puffer nicht (Infallible), deshalb ignoriert
    let _ = Text::with_baseline(&head, Point::zero(), small, Baseline::Top).draw(target);
    let _ = Text::with_baseline(&percent, Point::new(0, 12), big, Baseline::Top).draw(target);

    let outline = Rectangle::new(Point::new(BAR_X, BAR_Y), Size::new(BAR_W, BAR_H));
    let _ = outline.into_styled(PrimitiveStyle::with_stroke(BinaryColor::On, 1)).draw(target);
    let fill_w = (BAR_W - 4) * u32::from(status.percent) / 100;
    if fill_w > 0 {
        let fill = Rectangle::new(Point::new(BAR_X + 2, BAR_Y + 2), Size::new(fill_w, BAR_H - 4));
        let _ = fill.into_styled(PrimitiveStyle::with_fill(BinaryColor::On)).draw(target);
    }
}
