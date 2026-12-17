//! usb-serial (usb-serial-jtag des c6): eine task liest befehle, eine schreibt den log.
//! die pumpe schickt log-zeilen nur per try_send, sie blockiert also nie, auch ohne host.

use core::fmt::Write as _;

use embassy_sync::{blocking_mutex::raw::CriticalSectionRawMutex, channel::Channel};
use esp_hal::{
    Async,
    usb::usb_serial_jtag::{UsbSerialJtagRx, UsbSerialJtagTx},
};
use heapless::String;

use crate::command::{self, Command};

pub type LogLine = String<128>;

const LINE_MAX: usize = 32;

static LOG: Channel<CriticalSectionRawMutex, LogLine, 16> = Channel::new();
pub static COMMANDS: Channel<CriticalSectionRawMutex, Command, 4> = Channel::new();

/// formatiert eine log-zeile; ist die queue voll (kein host liest mit), wird sie verworfen
pub fn log_fmt(args: core::fmt::Arguments) {
    let mut line = LogLine::new();
    // zu lange zeilen werden abgeschnitten statt verworfen
    let _ = line.write_fmt(args);
    let _ = line.push_str("\r\n");
    let _ = LOG.try_send(line);
}

fn echo(bytes: &[u8]) {
    let mut line = LogLine::new();
    for &b in bytes {
        let _ = line.push(b as char);
    }
    let _ = LOG.try_send(line);
}

#[embassy_executor::task]
pub async fn writer_task(mut tx: UsbSerialJtagTx<'static, Async>) {
    loop {
        let line = LOG.receive().await;
        // timeout = kein host liest; zeile verwerfen und weitermachen
        let _ = tx.write_async(line.as_bytes()).await;
        let _ = tx.flush_async().await;
    }
}

#[embassy_executor::task]
pub async fn reader_task(mut rx: UsbSerialJtagRx<'static, Async>) {
    let mut line: String<LINE_MAX> = String::new();
    let mut overflow = false;
    let mut buf = [0u8; 16];

    loop {
        let Ok(n) = rx.read_async(&mut buf).await else {
            continue;
        };
        for &byte in &buf[..n] {
            match byte {
                b'\r' | b'\n' => {
                    if !line.is_empty() || overflow {
                        echo(b"\r\n");
                        submit(&line, overflow);
                    }
                    line.clear();
                    overflow = false;
                }
                // backspace / delete
                0x08 | 0x7f => {
                    if line.pop().is_some() {
                        echo(b"\x08 \x08");
                    }
                }
                b if b.is_ascii_graphic() || b == b' ' => {
                    if line.push(b as char).is_ok() {
                        echo(&[b]);
                    } else {
                        overflow = true;
                    }
                }
                _ => {}
            }
        }
    }
}

fn submit(line: &str, overflow: bool) {
    if overflow {
        log_fmt(format_args!("Zeile zu lang (max {LINE_MAX} Zeichen)"));
        return;
    }
    match command::parse(line) {
        Ok(cmd) => {
            if COMMANDS.try_send(cmd).is_err() {
                log_fmt(format_args!("Befehl verworfen, Pumpe noch beschaeftigt"));
            }
        }
        Err(command::ParseError::Empty) => {}
        Err(err) => log_fmt(format_args!(
            "{}: \"{line}\" (on | off | p <0-100> | demo)",
            err.message()
        )),
    }
}
