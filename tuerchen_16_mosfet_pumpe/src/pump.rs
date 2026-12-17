//! pumpensteuerung: duty setzen (mit MIN_DUTY und anlauf-kick), demo-ablauf, befehle.
//! der aktuelle zustand geht per STATUS an das oled.

use embassy_futures::select::{Either, select};
use embassy_sync::{blocking_mutex::raw::CriticalSectionRawMutex, signal::Signal};
use embassy_time::{Duration, Timer};
use esp_hal::ledc::{
    LowSpeed,
    channel::{Channel, ChannelIFace},
};

use crate::{command::Command, serial};

pub struct DemoTimes {
    pub off: Duration,
    pub full: Duration,
    pub ramp: Duration,
    pub hold: Duration,
}

pub struct Settings {
    pub min_duty: u8,
    pub kick: Duration,
    pub demo: DemoTimes,
    pub ramp_log_step: u8,
}

#[derive(Clone, Copy, PartialEq, Eq)]
pub enum Mode {
    /// pumpe aus, wartet auf BOOT oder `demo`
    Stopped,
    Demo,
    Manual,
}

/// was das oled zeigt. die signal-queue hält nur den neuesten stand.
#[derive(Clone, Copy)]
pub struct Status {
    pub mode: Mode,
    pub phase: &'static str,
    pub percent: u8,
}

pub static STATUS: Signal<CriticalSectionRawMutex, Status> = Signal::new();

#[derive(Clone, Copy, PartialEq, Eq)]
enum Logging {
    Always,
    /// nur volle RAMP_LOG_STEP-stufen und MIN_DUTY
    RampSteps,
}

pub struct Pump<'a> {
    pwm: Channel<'a, LowSpeed>,
    settings: Settings,
    percent: u8,
    mode: Mode,
    phase: &'static str,
}

impl<'a> Pump<'a> {
    pub fn new(pwm: Channel<'a, LowSpeed>, settings: Settings) -> Self {
        Self { pwm, settings, percent: 0, mode: Mode::Stopped, phase: "" }
    }

    pub async fn run(mut self) -> ! {
        self.enter(Mode::Stopped, "BOOT = Start");
        loop {
            let cmd = match self.mode {
                Mode::Demo => match select(self.demo_loop(), serial::COMMANDS.receive()).await {
                    Either::First(never) => match never {},
                    Either::Second(cmd) => cmd,
                },
                Mode::Stopped | Mode::Manual => serial::COMMANDS.receive().await,
            };
            self.handle(cmd).await;
        }
    }

    async fn handle(&mut self, cmd: Command) {
        match cmd {
            // BOOT: laufendes programm stoppen, sonst von vorne starten
            Command::StartStop if self.mode == Mode::Demo => self.stop().await,
            Command::StartStop | Command::Demo => self.start_demo(),
            Command::On => self.manual(100).await,
            Command::Off => self.manual(0).await,
            Command::Percent(p) => self.manual(p).await,
        }
    }

    fn start_demo(&mut self) {
        serial::log_fmt(format_args!("Programm startet von vorne"));
        // demo_loop wird in run() neu erzeugt und beginnt damit immer bei schritt 1
        self.enter(Mode::Demo, "Start");
    }

    async fn stop(&mut self) {
        serial::log_fmt(format_args!("Programm gestoppt"));
        self.enter(Mode::Stopped, "BOOT = Start");
        self.set(0, Logging::Always).await;
    }

    async fn manual(&mut self, percent: u8) {
        if self.mode == Mode::Demo {
            serial::log_fmt(format_args!("Programm gestoppt, manuelle Steuerung"));
        }
        self.enter(Mode::Manual, "seriell");
        self.set(percent, Logging::Always).await;
    }

    fn enter(&mut self, mode: Mode, phase: &'static str) {
        self.mode = mode;
        self.phase = phase;
        self.publish();
    }

    async fn demo_loop(&mut self) -> ! {
        let t = &self.settings.demo;
        let (off, full, ramp, hold) = (t.off, t.full, t.ramp, t.hold);
        loop {
            self.phase("aus", off);
            self.set(0, Logging::Always).await;
            Timer::after(off).await;

            self.phase("voll an", full);
            self.set(100, Logging::Always).await;
            Timer::after(full).await;

            self.phase("aus", off);
            self.set(0, Logging::Always).await;
            Timer::after(off).await;

            self.phase("Rampe hoch", ramp);
            self.ramp(true, ramp).await;

            self.phase("halten", hold);
            Timer::after(hold).await;

            self.phase("Rampe runter", ramp);
            self.ramp(false, ramp).await;
        }
    }

    fn phase(&mut self, name: &'static str, duration: Duration) {
        serial::log_fmt(format_args!("Demo: {name} ({} s)", duration.as_secs()));
        self.phase = name;
        self.publish();
    }

    /// läuft zwischen MIN_DUTY und 100 %, denn darunter steht die pumpe ohnehin.
    /// so ist die ganze rampendauer als drehzahländerung sichtbar.
    async fn ramp(&mut self, up: bool, duration: Duration) {
        let low = self.settings.min_duty.max(1);
        let steps = u64::from(100 - low) + 1;
        let step = Duration::from_micros(duration.as_micros() / steps);

        for i in 0..steps {
            let p = if up { low + i as u8 } else { 100 - i as u8 };
            self.set(p, Logging::RampSteps).await;
            Timer::after(step).await;
        }
        if !up {
            self.set(0, Logging::RampSteps).await;
        }
    }

    /// angefragte prozent -> tatsächlicher duty. 0 bleibt 0, alles darüber mindestens MIN_DUTY.
    fn effective(&self, requested: u8) -> u8 {
        match requested.min(100) {
            0 => 0,
            p => p.max(self.settings.min_duty),
        }
    }

    async fn set(&mut self, requested: u8, logging: Logging) {
        let target = self.effective(requested);
        if target == self.percent {
            if logging == Logging::Always {
                self.log_change(requested, target);
            }
            return;
        }

        let from_standstill = self.percent == 0 && target > 0 && target < 100;
        if from_standstill && self.settings.kick > Duration::from_ticks(0) {
            self.write_duty(100);
            serial::log_fmt(format_args!("Anlauf-Kick 100 % fuer {} ms", self.settings.kick.as_millis()));
            Timer::after(self.settings.kick).await;
        }

        self.write_duty(target);
        let step = self.settings.ramp_log_step.max(1);
        if logging == Logging::Always || target.is_multiple_of(step) || target == self.settings.min_duty {
            self.log_change(requested, target);
        }
    }

    fn log_change(&self, requested: u8, target: u8) {
        if requested != target && requested <= 100 {
            serial::log_fmt(format_args!("Pumpe {target} % (angefragt {requested} %, MIN_DUTY)"));
        } else {
            serial::log_fmt(format_args!("Pumpe {target} %"));
        }
    }

    fn write_duty(&mut self, percent: u8) {
        // set_duty fehlert nur, wenn timer oder kanal nicht konfiguriert sind; das ist in main()
        // vorher geprüft. falls doch: gate hart auf low statt mit falschem duty weiterzulaufen.
        if self.pwm.set_duty(percent).is_err() {
            crate::force_gate_low();
            serial::log_fmt(format_args!("FEHLER: duty nicht gesetzt -> Pumpe aus"));
        }
        self.percent = percent;
        self.publish();
    }

    fn publish(&self) {
        STATUS.signal(Status { mode: self.mode, phase: self.phase, percent: self.percent });
    }
}
