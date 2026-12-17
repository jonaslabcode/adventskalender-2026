//! serielle befehle: parsen ohne heap, fehler als typisierte enum.

#[derive(Debug, Clone, Copy, PartialEq, Eq)]
pub enum Command {
    On,
    Off,
    Percent(u8),
    Demo,
    /// BOOT-taste: laufendes programm stoppen, sonst von vorne starten (nicht seriell)
    StartStop,
}

#[derive(Debug, Clone, Copy, PartialEq, Eq)]
pub enum ParseError {
    Empty,
    Unknown,
    PercentMissing,
    PercentNotANumber,
    PercentOutOfRange,
}

impl ParseError {
    pub fn message(self) -> &'static str {
        match self {
            ParseError::Empty => "leere Zeile",
            ParseError::Unknown => "unbekannter Befehl",
            ParseError::PercentMissing => "Prozentwert fehlt, z. B. p 45",
            ParseError::PercentNotANumber => "Prozentwert ist keine Zahl",
            ParseError::PercentOutOfRange => "Prozentwert muss 0-100 sein",
        }
    }
}

pub fn parse(line: &str) -> Result<Command, ParseError> {
    let mut words = line.split_ascii_whitespace();
    let Some(verb) = words.next() else {
        return Err(ParseError::Empty);
    };

    match verb {
        v if v.eq_ignore_ascii_case("on") => Ok(Command::On),
        v if v.eq_ignore_ascii_case("off") => Ok(Command::Off),
        v if v.eq_ignore_ascii_case("demo") => Ok(Command::Demo),
        v if v.eq_ignore_ascii_case("p") => parse_percent(words.next()),
        _ => Err(ParseError::Unknown),
    }
}

fn parse_percent(arg: Option<&str>) -> Result<Command, ParseError> {
    let arg = arg.ok_or(ParseError::PercentMissing)?;
    let value: u16 = arg.trim_end_matches('%').parse().map_err(|_| ParseError::PercentNotANumber)?;
    if value > 100 {
        return Err(ParseError::PercentOutOfRange);
    }
    Ok(Command::Percent(value as u8))
}
