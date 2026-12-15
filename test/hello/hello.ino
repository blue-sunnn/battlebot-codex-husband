// Serial check: prints a line every half second, so you see output whenever you open
// Serial Monitor (115200), with no need to time a reset. Motors and servo stay off.
// If this prints, the board and USB link work. If not, look at the cable and Mac drivers.

const uint8_t OFF_PINS[] = {25, 26, 27, 33, 18};  // motor inputs + servo signal

void setup() {
  for (uint8_t pin : OFF_PINS) {
    pinMode(pin, OUTPUT);
    digitalWrite(pin, LOW);
  }
  Serial.begin(115200);
}

void loop() {
  Serial.printf("hello %lu\n", millis() / 1000);
  delay(500);
}
