// BattleBot firmware: classic ESP32 DevKit + Bluepad32 + 2x DRV8871 (wheels) + TD-8135MG servo (flipper)
// Board: "ESP32 Dev Module" from the esp32_bluepad32 package. See CLAUDE.md Decisions.
// Tabs: bluetooth (pairing, connect), motorHandle (motor + servo pins), movement (drive mixing),
//       padControl (sticks), buttonControl (flipper buttons + auto flip).
#include <Bluepad32.h>
#include <Preferences.h>

// ---------- Tunables (adjust on the bench) ----------
const uint32_t FAILSAFE_MS = 1000;     // stop everything if no controller data this long (rule: < 2 s)
const int DEADZONE = 50;               // stick units, stick range is about -511..512
const int DRIVE_MAX = 182;             // wheel PWM cap: 12 V motors on 4S, 182/255 x 16.8 V ~ 12 V
const int SERVO_REST_US = 1000;        // flipper arm down (pulse width, us). Placeholder: tune on the bench
const int SERVO_UP_US = 2000;          // flipper arm up. Keep it short of any hard stop or the servo stalls
const uint32_t FLIP_MS = 500;          // auto flip (A): time the arm is commanded up before returning
const uint32_t SERVO_RELEASE_MS = 500; // after link loss: command rest this long, then stop pulses
const uint32_t FORGET_HOLD_MS = 2000;  // hold BOOT this long to forget the paired controller

// ---------- Pins (approved map) ----------
struct Motor { uint8_t in1, in2; int8_t dir; };  // dir: flip to -1 if the motor runs backwards
const Motor LEFT  = {25, 26, 1};
const Motor RIGHT = {32, 33, 1};
const uint8_t SERVO_PIN = 18;
const uint8_t SERVO_CH = 0;  // LEDC channel 0 (timer 0); analogWrite uses channels 15 and down
const uint8_t LED_ROBOT = 22;
const uint8_t LED_BT = 23;
const uint8_t BOOT_BTN = 0;  // DevKit BOOT button, LOW when pressed

// ---------- State ----------
ControllerPtr active = nullptr;  // the one controller we listen to
uint32_t lastDataMs = 0;
Preferences prefs;
bool paired = false;

uint32_t flipUntilMs = 0;
bool prevA = false;

void blink(uint8_t pin, uint32_t periodMs) { digitalWrite(pin, (millis() / (periodMs / 2)) % 2); }

void setup() {
  // Safe state first: motors coast, no servo pulses.
  ledcSetup(SERVO_CH, 50, 16);
  ledcAttachPin(SERVO_PIN, SERVO_CH);
  allOff();
  pinMode(LED_ROBOT, OUTPUT);
  pinMode(LED_BT, OUTPUT);
  pinMode(BOOT_BTN, INPUT_PULLUP);

  Serial.begin(115200);
  prefs.begin("bot", false);
  paired = prefs.getBool("paired", false);

  BP32.setup(&onConnected, &onDisconnected);
  // Paired before: only that controller may reconnect. Never paired: accept the first one.
  BP32.enableNewBluetoothConnections(!paired);
  Serial.printf("Ready. Paired controller saved: %s\n", paired ? "yes" : "no");
}

void loop() {
  BP32.update();
  uint32_t now = millis();
  checkForgetButton();

  if (active && active->isConnected() && active->hasData()) lastDataMs = now;
  bool linkOk = active && active->isConnected() && now - lastDataMs < FAILSAFE_MS;

  static bool wasOk = false;
  static uint32_t lostMs = 0;  // 0 = never lost (boot): servo stays unpowered
  if (wasOk && !linkOk) lostMs = now;
  wasOk = linkOk;

  if (!linkOk) {
    allOff();  // motors coast, servo pulses off...
    if (lostMs && now - lostMs < SERVO_RELEASE_MS) setServo(SERVO_REST_US);  // ...after parking the arm
    flipUntilMs = now;
    prevA = true;  // a held A after reconnect must be released before it can flip
  } else {
    analogStick();
    setServo(flipperUs(now));
  }

  if (active) digitalWrite(LED_BT, HIGH); else blink(LED_BT, 500);
  if (linkOk) digitalWrite(LED_ROBOT, HIGH); else blink(LED_ROBOT, 2000);

  delay(5);  // let the Bluetooth task run
}
