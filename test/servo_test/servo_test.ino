// Flipper servo test: find safe values for SERVO_REST_US and SERVO_UP_US.
// BENCH ONLY: disconnect the arm for the first run, and keep hands clear.
// There is no wireless control or link-loss fail-safe here. Re-upload controller/ afterwards.
// Board: same as controller/ ("ESP32 Dev Module", esp32_bluepad32 package).
// Serial Monitor at 115200 baud. Type a letter and press Enter:
//   c = go to centre (1500 us)
//   + / - = small step (10 us)     ] / [ = big step (50 us)
//   anything else = pulses OFF
// Nothing moves until the first command. That first move is a JUMP at full speed,
// because a hobby servo can't report where it is.
// Pulses stop by themselves after HOLD_MS, so a servo pushing on a hard stop isn't left stalled.

const uint8_t SERVO_PIN = 18;
const uint8_t SERVO_CH = 0;
const uint8_t MOTOR_PINS[] = {25, 26, 27, 33};

// Same range as the placeholders in controller/. Check the servo's datasheet before widening it.
const int MIN_US = 1000;
const int MAX_US = 2000;
const uint32_t HOLD_MS = 2000;

int us = 1500;
bool pulsing = false;
uint32_t moveMs = 0;

void servoOff() {
  ledcWrite(SERVO_CH, 0);
  pulsing = false;
}

void moveTo(int target) {
  us = constrain(target, MIN_US, MAX_US);
  ledcWrite(SERVO_CH, (uint32_t)us * 65536 / 20000);  // 50 Hz = 20000 us period, 16-bit duty
  moveMs = millis();
  pulsing = true;
  Serial.printf("%d us%s\n", us, us != target ? " (limit)" : "");
}

void setup() {
  for (uint8_t pin : MOTOR_PINS) {  // wheels coast
    pinMode(pin, OUTPUT);
    digitalWrite(pin, LOW);
  }
  ledcSetup(SERVO_CH, 50, 16);
  ledcAttachPin(SERVO_PIN, SERVO_CH);
  servoOff();
  Serial.begin(115200);
  Serial.println("\nServo test. c = centre, +/- = 10 us, ]/[ = 50 us, other = OFF");
}

void loop() {
  if (pulsing && millis() - moveMs >= HOLD_MS) {
    servoOff();
    Serial.println("Pulses off");
  }
  if (!Serial.available()) return;

  char c = Serial.read();
  switch (c) {
    case '\n': case '\r': break;  // sent by the Enter key
    case 'c': moveTo(1500); break;
    case '+': moveTo(us + 10); break;
    case '-': moveTo(us - 10); break;
    case ']': moveTo(us + 50); break;
    case '[': moveTo(us - 50); break;
    default: servoOff(); Serial.println("OFF");
  }
}
