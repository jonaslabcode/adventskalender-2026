// firebeetle 2 esp32-c6: relay on gpio18, boot button toggles it, long press runs a 1 s click demo
#include <driver/gpio.h>

static const gpio_num_t PIN_RELAY = GPIO_NUM_18;  // not a strapping pin (c6 straps: 4, 5, 8, 9, 15)
static const uint8_t PIN_BUTTON = 9;              // boot button, pulls to gnd when pressed

// module is active-low and powered from 3v3: high = no current through the optocoupler = off
static const uint32_t RELAY_OFF_LEVEL = 1;
static const uint32_t RELAY_ON_LEVEL = 0;

static const uint32_t DEBOUNCE_MS = 30;
static const uint32_t LONG_PRESS_MS = 1000;
static const uint32_t DEMO_PERIOD_MS = 1000;
static const uint32_t MAX_ON_MS = 10000;

enum class ButtonEvent { None, ShortPress, LongPress };

bool relayOn = false;
uint32_t relayOnSince = 0;

bool demoActive = false;
uint32_t demoLastToggle = 0;

bool buttonStable = HIGH;
bool buttonLastRaw = HIGH;
uint32_t buttonRawChangedAt = 0;
uint32_t buttonPressedAt = 0;
bool longPressFired = false;

// the off level is latched before the pin becomes an output, so there is never a low glitch.
// the relay pin is driven via esp-idf only; arduino 3.x digitalWrite refuses pins it did not configure
void initRelayOff() {
  gpio_set_level(PIN_RELAY, RELAY_OFF_LEVEL);
  gpio_config_t cfg = {};
  cfg.pin_bit_mask = 1ULL << PIN_RELAY;
  cfg.mode = GPIO_MODE_OUTPUT;
  cfg.pull_up_en = GPIO_PULLUP_DISABLE;
  cfg.pull_down_en = GPIO_PULLDOWN_DISABLE;
  cfg.intr_type = GPIO_INTR_DISABLE;
  gpio_config(&cfg);
}

void setRelay(bool on, const char *reason) {
  if (on == relayOn) return;
  gpio_set_level(PIN_RELAY, on ? RELAY_ON_LEVEL : RELAY_OFF_LEVEL);
  relayOn = on;
  if (on) relayOnSince = millis();
  Serial.printf("[%lu] relais %s (%s)\n", (unsigned long)millis(), on ? "AN" : "AUS", reason);
}

// short press fires on release (only then it is known not to be long), long press fires while held
ButtonEvent pollButton(uint32_t now) {
  bool raw = digitalRead(PIN_BUTTON);
  if (raw != buttonLastRaw) {
    buttonLastRaw = raw;
    buttonRawChangedAt = now;
  }

  if (raw != buttonStable && now - buttonRawChangedAt >= DEBOUNCE_MS) {
    buttonStable = raw;
    if (buttonStable == LOW) {
      buttonPressedAt = now;
      longPressFired = false;
      return ButtonEvent::None;
    }
    return longPressFired ? ButtonEvent::None : ButtonEvent::ShortPress;
  }

  if (buttonStable == LOW && !longPressFired && now - buttonPressedAt >= LONG_PRESS_MS) {
    longPressFired = true;
    return ButtonEvent::LongPress;
  }
  return ButtonEvent::None;
}

void startDemo(uint32_t now) {
  demoActive = true;
  demoLastToggle = now;
  Serial.println("demo start");
  setRelay(true, "demo");
}

void stopDemo() {
  demoActive = false;
  Serial.println("demo stop");
  setRelay(false, "demo ende");
}

void handleButton(uint32_t now) {
  switch (pollButton(now)) {
    case ButtonEvent::ShortPress:
      if (demoActive) {
        Serial.println("kurzer druck ignoriert, demo laeuft (lang druecken zum beenden)");
      } else {
        setRelay(!relayOn, "taste");
      }
      break;
    case ButtonEvent::LongPress:
      if (demoActive) stopDemo();
      else startDemo(now);
      break;
    case ButtonEvent::None:
      break;
  }
}

void runDemo(uint32_t now) {
  if (!demoActive || now - demoLastToggle < DEMO_PERIOD_MS) return;
  demoLastToggle = now;
  setRelay(!relayOn, "demo");
}

// independent of mode: no on-phase may exceed MAX_ON_MS
void enforceMaxOnTime(uint32_t now) {
  if (relayOn && now - relayOnSince >= MAX_ON_MS) {
    setRelay(false, "timeout 10 s");
  }
}

void setup() {
  initRelayOff();
  pinMode(PIN_BUTTON, INPUT_PULLUP);
  Serial.begin(115200);
  Serial.println("relais_klick bereit: kurz = umschalten, lang = klick-demo");
}

void loop() {
  uint32_t now = millis();
  handleButton(now);
  runDemo(now);
  enforceMaxOnTime(now);
}
