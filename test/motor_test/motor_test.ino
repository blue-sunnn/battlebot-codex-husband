// Wheel motor test. BENCH ONLY: wheels off the ground, flipper mechanically locked.
// There is no wireless control or link-loss fail-safe here. Re-upload controller/ afterwards.
// Board: same as controller/ ("ESP32 Dev Module", esp32_bluepad32 package).
// Serial Monitor at 115200 baud. Type a letter and press Enter:
//   q = left forward    w = right forward
//   a = left reverse    s = right reverse
//   + = faster          - = slower          anything else = STOP
// Each run stops by itself after RUN_MS.

const uint8_t LEFT_IN1 = 25, LEFT_IN2 = 26;
const uint8_t RIGHT_IN1 = 27, RIGHT_IN2 = 33;
const uint8_t SERVO_PIN = 18;

const int SPEED_MAX = 182;     // same cap as controller/: ~12 V from a full 4S battery
const int SPEED_STEP = 10;
const uint32_t RUN_MS = 1000;

int speed = SPEED_MAX;         // starts at the cap (~12 V on a full battery). Press - to slow down
bool running = false;
uint32_t startMs = 0;

void allOff() {                // every input LOW = coast
  analogWrite(LEFT_IN1, 0);
  analogWrite(LEFT_IN2, 0);
  analogWrite(RIGHT_IN1, 0);
  analogWrite(RIGHT_IN2, 0);
  running = false;
}

void run(uint8_t pin, const char* name) {
  allOff();                    // only one input is ever driven at a time
  analogWrite(pin, speed);
  startMs = millis();
  running = true;
  Serial.printf("%s, GPIO %d, speed %d/255\n", name, pin, speed);
}

void changeSpeed(int by) {     // applies to the next run
  speed = constrain(speed + by, 0, SPEED_MAX);
  Serial.printf("Speed for next run: %d/255\n", speed);
}

void setup() {
  allOff();
  pinMode(SERVO_PIN, OUTPUT);  // no servo pulses
  digitalWrite(SERVO_PIN, LOW);
  Serial.begin(115200);
  Serial.println("\nMotor test. q/a = left fwd/rev, w/s = right fwd/rev, +/- = speed, other = STOP");
}

void loop() {
  if (running && millis() - startMs >= RUN_MS) {
    allOff();
    Serial.println("Stopped");
  }
  if (!Serial.available()) return;

  char c = Serial.read();
  switch (c) {
    case '\n': case '\r': break;  // sent by the Enter key
    case 'q': run(LEFT_IN1, "Left forward"); break;
    case 'a': run(LEFT_IN2, "Left reverse"); break;
    case 'w': run(RIGHT_IN1, "Right forward"); break;
    case 's': run(RIGHT_IN2, "Right reverse"); break;
    case '+': changeSpeed(SPEED_STEP); break;
    case '-': changeSpeed(-SPEED_STEP); break;
    default: allOff(); Serial.println("STOP");
  }
}
