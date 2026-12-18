# /// script
# requires-python = ">=3.12"
# dependencies = ["mlx-whisper>=0.4.3", "piper-tts>=1.9.2", "numpy"]
# ///
"""Türchen 24: Sprachassistent-Server.

POST /frage  (WAV oder rohes PCM, 16 kHz, 16 Bit, mono)  ->  WAV 16 kHz, 16 Bit, mono
Ablauf: Whisper (Text) -> Claude (Antwort) -> Piper (Sprache).
Start: uv run server.py
"""
import io
import json
import os
import subprocess
import sys
import tempfile
import threading
import time
import wave
from http.server import BaseHTTPRequestHandler, ThreadingHTTPServer
from pathlib import Path

import numpy as np

PORT = int(os.environ.get("PORT", "8424"))
HIER = Path(__file__).parent
WHISPER_REPO = os.environ.get("WHISPER_MODELL", "mlx-community/whisper-large-v3-turbo")
STIMME = Path(os.environ.get("PIPER_STIMME", "~/.cache/piper/de_DE-thorsten-medium.onnx")).expanduser()
CLAUDE = os.environ.get("CLAUDE_BIN", "claude")
CLAUDE_MODELL = os.environ.get("CLAUDE_MODELL", "claude-haiku-4-5")
RATE = 16000
MAX_BYTES = 16 * 1024 * 1024

SYSTEM_PROMPT = f"""Du bist der Sprachassistent aus dem Finale (Türchen 24) des Elektronik-Adventskalenders von jonas_lab_. \
Du läufst auf einem ESP32-S3 mit Mikrofon und Lautsprecher; deine Antwort wird vorgelesen.
Regeln: Antworte immer auf Deutsch in ein bis drei kurzen Sätzen, zusammen höchstens dreißig Wörter. Keine Aufzählungen, kein Markdown, keine Emojis, \
keine Sonderzeichen, Zahlen und Einheiten ausgeschrieben, so wie man sie spricht; Bauteilnamen wie WS2812 als einzelne Buchstaben und Ziffern, etwa "W S zwei acht eins zwei". \
Die Eingabe ist automatisch erkannte Sprache und kann Fehler enthalten; deute sie sinnvoll. \
Wenn du etwas nicht weißt, sag das kurz. Erfinde nichts über die Türchen, die nicht in der Liste steht.
Das sind alle Türchen des Kalenders:

{(HIER / 'tuerchen.md').read_text(encoding='utf-8')}"""


def log(*a):
    print(time.strftime("%H:%M:%S"), *a, flush=True)


# ---------- Modelle laden und aufwärmen ----------
import mlx_whisper  # noqa: E402
from piper import PiperVoice  # noqa: E402

voice = PiperVoice.load(str(STIMME))


def modell_pfad(repo: str) -> str:
    """Lokaler Ordner des Modells im Hugging-Face-Cache (kein Netz, keine Lock-Dateien). Fehlt er: Repo-Name."""
    cache = Path(os.environ.get("HF_HOME", "~/.cache/huggingface")).expanduser() / "hub"
    treffer = sorted((cache / ("models--" + repo.replace("/", "--")) / "snapshots").glob("*/config.json"))
    return str(treffer[-1].parent) if treffer else repo


WHISPER = modell_pfad(WHISPER_REPO)


def pcm_aus_body(body: bytes) -> np.ndarray:
    """WAV oder rohes PCM (16 kHz, 16 Bit, mono) -> float32 in [-1, 1], ohne Gleichanteil, normalisiert."""
    if body[:4] == b"RIFF":
        with wave.open(io.BytesIO(body)) as w:
            roh = w.readframes(w.getnframes())
            if w.getframerate() != RATE or w.getnchannels() != 1 or w.getsampwidth() != 2:
                raise ValueError("WAV muss 16 kHz, 16 Bit, mono sein")
    else:
        roh = body[: len(body) // 2 * 2]
    x = np.frombuffer(roh, dtype="<i2").astype(np.float32) / 32768.0
    try:  # letzte Aufnahme zur Fehlersuche ablegen
        with wave.open(os.path.join(os.environ.get("TMPDIR", "/tmp"), "t24_letzte.wav"), "wb") as w:
            w.setnchannels(1); w.setsampwidth(2); w.setframerate(RATE); w.writeframes(roh)
    except Exception:
        pass
    if x.size == 0:
        return x
    x -= x.mean()
    spitze = float(np.abs(x).max())
    if 0.002 < spitze < 0.5:  # leise Mikrofonaufnahme anheben
        x *= 0.5 / spitze
    return x


def erkennen(x: np.ndarray) -> str:
    r = mlx_whisper.transcribe(x, path_or_hf_repo=WHISPER, language="de",
                               condition_on_previous_text=False, verbose=None)
    return r["text"].strip()


def claude_cmd(prompt: str) -> list:
    return [CLAUDE, "-p", "--model", CLAUDE_MODELL, "--system-prompt", prompt,
            "--tools", "", "--no-session-persistence", "--setting-sources", "",
            "--effort", "low", "--strict-mcp-config", "--mcp-config", '{"mcpServers":{}}']


# Für das OLED (Endpunkte /frage_text, /frage_textonly): kurzer Text statt Sprache
SYSTEM_PROMPT_TEXT = SYSTEM_PROMPT.replace(
    "Du läufst auf einem ESP32-S3 mit Mikrofon und Lautsprecher; deine Antwort wird vorgelesen.",
    "Du läufst auf einem ESP32-S3 mit Mikrofon; deine Antwort erscheint als Text auf einem kleinen Display.",
).split("Regeln:")[0] + (
    "Regeln: Antworte immer auf Deutsch in höchstens zwei kurzen Sätzen. Keine Emojis, kein Markdown, keine Aufzählungen. "
    "Umlaute sind erlaubt. Die Eingabe ist automatisch erkannte Sprache und kann Fehler enthalten; deute sie sinnvoll. "
    "Wenn du etwas nicht weißt, sag das kurz. Erfinde nichts über die Türchen, die nicht in der Liste steht. "
    "Fragt jemand, was man tun sollte, um kein Video zu verpassen, oder wie man den Kanal unterstützt, antworte genau: "
    "\"Abonnieren, liken und kommentieren! Dann verpasst du kein Video von jonas_lab_.\"\n"
    "Das sind alle Türchen des Kalenders:\n\n" + (HIER / "tuerchen.md").read_text(encoding="utf-8"))
CLAUDE_CMD = claude_cmd(SYSTEM_PROMPT)
CLAUDE_CMD_TEXT = claude_cmd(SYSTEM_PROMPT_TEXT)


# Ohne Denkphase: Haiku antwortet so in ca. 1,5 statt 6 Sekunden
CLAUDE_ENV = {**os.environ, "MAX_THINKING_TOKENS": "0"}


class ClaudeVorgewaermt:
    """Hält einen fertig gestarteten Claude-Prozess bereit (spart ca. 1 Sekunde Startzeit).

    Jeder Prozess beantwortet genau eine Frage; danach startet sofort der nächste.
    So hat jede Frage frischen Kontext, und nichts bleibt zwischen Fragen hängen.
    """

    def __init__(self, cmd):
        self.cmd = cmd
        self.lock = threading.Lock()
        self.bereit = None
        self._neu()

    def _neu(self):
        self.bereit = subprocess.Popen(
            self.cmd + ["--input-format", "stream-json", "--output-format", "stream-json", "--verbose"],
            stdin=subprocess.PIPE, stdout=subprocess.PIPE, stderr=subprocess.DEVNULL, text=True,
            env=CLAUDE_ENV, cwd=tempfile.gettempdir())  # neutrales Verzeichnis: keine Projektdateien (CLAUDE.md)

    def fragen(self, frage: str) -> str:
        with self.lock:
            p, self.bereit = self.bereit, None
            self._neu()
        try:
            p.stdin.write(json.dumps({"type": "user", "message": {"role": "user", "content": frage}}) + "\n")
            p.stdin.flush()
            timer = threading.Timer(45, p.kill)
            timer.start()
            try:
                for zeile in p.stdout:
                    d = json.loads(zeile)
                    if d.get("type") == "result":
                        if d.get("is_error") or not d.get("result"):
                            raise RuntimeError(f"claude: {str(d.get('result'))[:200]}")
                        return " ".join(d["result"].split())
            finally:
                timer.cancel()
            raise RuntimeError("claude: Prozess ohne Ergebnis beendet")
        finally:
            try:
                p.stdin.close()
                p.wait(timeout=5)
            except Exception:  # noqa: BLE001
                p.kill()


def claude_kalt(frage: str, cmd=None) -> str:
    p = subprocess.run((cmd or CLAUDE_CMD) + ["--max-turns", "1", "--output-format", "text"], input=frage,
                       capture_output=True, text=True, timeout=60, env=CLAUDE_ENV, cwd=tempfile.gettempdir())
    if p.returncode != 0:
        raise RuntimeError(f"claude: {p.stderr.strip()[:300]}")
    return " ".join(p.stdout.split())


claude_pool = None
claude_pool_text = None


def claude_fragen(frage: str, text: bool = False) -> str:
    try:
        return (claude_pool_text if text else claude_pool).fragen(frage)
    except Exception as e:  # noqa: BLE001
        log("vorgewärmter Claude fehlgeschlagen, kalter Start:", repr(e))
        return claude_kalt(frage, CLAUDE_CMD_TEXT if text else None)


def sprechen(text: str) -> bytes:
    """Piper -> WAV 16 kHz/16 Bit/mono (ffmpeg rechnet von 22,05 kHz um)."""
    puffer = io.BytesIO()
    with wave.open(puffer, "wb") as w:
        voice.synthesize_wav(text, w)
    p = subprocess.run(["ffmpeg", "-v", "error", "-i", "pipe:0", "-ar", str(RATE), "-ac", "1",
                        "-c:a", "pcm_s16le", "-f", "wav", "pipe:1"],
                       input=puffer.getvalue(), capture_output=True, check=True)
    return p.stdout


def antwort_wav(text: str) -> bytes:
    return sprechen(text)


class Handler(BaseHTTPRequestHandler):
    def log_message(self, *a):  # eigenes Logging
        pass

    def _senden(self, code, body=b"", typ="text/plain; charset=utf-8"):
        self.send_response(code)
        self.send_header("Content-Type", typ)
        self.send_header("Content-Length", str(len(body)))
        self.end_headers()
        self.wfile.write(body)

    def do_GET(self):
        self._senden(200, b"Tuerchen 24 Sprachassistent: POST /frage")

    def do_POST(self):
        if self.path not in ("/frage", "/frage_text", "/frage_textonly"):
            return self._senden(404, b"nur /frage, /frage_text, /frage_textonly")
        n = int(self.headers.get("Content-Length", 0))
        if n <= 0 or n > MAX_BYTES:
            return self._senden(400, b"Laenge ungueltig")
        body = self.rfile.read(n)
        t0 = time.perf_counter()
        if self.path == "/frage_textonly":  # JSON {"text": ...} ohne Audio, zum Testen
            try:
                frage = str(json.loads(body)["text"]).strip()
                antwort = claude_fragen(frage, text=True)
            except Exception as e:  # noqa: BLE001
                log("FEHLER", repr(e))
                return self._senden(500, str(e).encode())
            log(f"Text-Frage: {frage!r}")
            log(f"Antwort: {antwort!r} ({time.perf_counter() - t0:.2f}s)")
            return self._senden(200, json.dumps({"frage": frage, "antwort": antwort}, ensure_ascii=False).encode(), "application/json; charset=utf-8")
        if self.path == "/frage_text":
            try:
                x = pcm_aus_body(body)
                sek = x.size / RATE
                frage = erkennen(x) if sek > 0.3 else ""
                t1 = time.perf_counter()
                antwort = claude_fragen(frage, text=True) if frage else "Ich habe nichts verstanden. Bitte noch einmal."
            except Exception as e:  # noqa: BLE001
                log("FEHLER", repr(e))
                return self._senden(500, str(e).encode())
            log(f"[text] Aufnahme {sek:.1f}s | Frage: {frage!r}")
            log(f"[text] Antwort: {antwort!r} | STT {t1 - t0:.2f}s | gesamt {time.perf_counter() - t0:.2f}s")
            return self._senden(200, json.dumps({"frage": frage, "antwort": antwort}, ensure_ascii=False).encode(), "application/json; charset=utf-8")
        try:
            x = pcm_aus_body(body)
            sek = x.size / RATE
            frage = erkennen(x) if sek > 0.3 else ""
            t1 = time.perf_counter()
            if not frage:
                text = "Ich habe nichts verstanden. Halte die Taste gedrückt und sprich noch einmal."
                antwort, t2 = text, t1
            else:
                antwort = claude_fragen(frage)
                t2 = time.perf_counter()
            wav = antwort_wav(antwort)
            t3 = time.perf_counter()
        except Exception as e:  # noqa: BLE001
            log("FEHLER", repr(e))
            return self._senden(500, str(e).encode())
        log(f"Aufnahme {sek:.1f}s | Frage: {frage!r}")
        log(f"Antwort: {antwort!r}")
        log(f"Zeiten: STT {t1 - t0:.2f}s | Claude {t2 - t1:.2f}s | TTS {t3 - t2:.2f}s | gesamt {t3 - t0:.2f}s")
        self._senden(200, wav, "audio/wav")


def aufwaermen():
    t = time.perf_counter()
    erkennen(np.zeros(RATE, dtype=np.float32))
    sprechen("Test.")
    log(f"Modelle warm in {time.perf_counter() - t:.1f}s")


if __name__ == "__main__":
    claude_pool = ClaudeVorgewaermt(CLAUDE_CMD)
    claude_pool_text = ClaudeVorgewaermt(CLAUDE_CMD_TEXT)
    aufwaermen()
    srv = ThreadingHTTPServer(("0.0.0.0", PORT), Handler)
    log(f"Server läuft auf Port {PORT} (Strg+C beendet)")
    try:
        srv.serve_forever()
    except KeyboardInterrupt:
        sys.exit(0)
