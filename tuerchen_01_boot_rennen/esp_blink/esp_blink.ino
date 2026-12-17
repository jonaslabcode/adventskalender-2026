// boot-rennen: xiao esp32-c6, user-led gpio 15 (invertiert: LOW = an).
// muster wie auf dem pi: 150 an, 150 aus, 150 an, 800 aus. kein serial, kein wlan.
const int LED = 15;

void setup() {
  pinMode(LED, OUTPUT);
  digitalWrite(LED, HIGH);
}

void loop() {
  digitalWrite(LED, LOW);  delay(150);
  digitalWrite(LED, HIGH); delay(150);
  digitalWrite(LED, LOW);  delay(150);
  digitalWrite(LED, HIGH); delay(800);
}
