// BattleBot firmware: classic ESP32 DevKit + Bluepad32 + 3x BTS7960
// Board: "ESP32 Dev Module" from the esp32_bluepad32 package. See CLAUDE.md Decisions.
// Tabs: bluetooth (pairing, connect), motorHandle (motor pins), movement (drive mixing),
//       padControl (sticks), buttonControl (lifter buttons + auto flip).
#include <Bluepad32.h>
#include <Preferences.h>

// ---------- Tunables (adjust on the bench) ----------
const uint32_t FAILSAFE_MS = 1000;     // stop everything if no controller data this long (rule: < 2 s)
const int DEADZONE = 50;               // stick units, stick range is about -511..512
const int DRIVE_MAX = 182;             // wheel PWM cap: 12 V motors on 4S, 182/255 x 16.8 V ~ 12 V
const int LIFT_SPEED = 255;            // manual RB/LB and auto flip power, 0..255
const uint32_t LIFT_MAX_HOLD_MS = 800; // manual RB/LB: cut power after this long in one direction (stall guard at the hard stop)
const uint32_t FLIP_UP_MS = 300;       // auto flip (A): drive up
const uint32_t FLIP_HOLD_MS = 200;     //                motor off at the top
const uint32_t FLIP_DOWN_MS = 300;     //                drive down
const uint32_t FORGET_HOLD_MS = 2000;  // hold BOOT this long to forget the paired controller

// ---------- Pins (approved map) ----------
struct Motor { uint8_t rpwm, lpwm, en; int8_t dir; };  // dir: flip to -1 if the motor runs backwards
const Motor LEFT  = {25, 26, 27, 1};
const Motor RIGHT = {32, 33, 13, 1};
const Motor LIFT  = {18, 19, 21, 1};
const uint8_t LED_ROBOT = 22;
const uint8_t LED_BT = 23;
const uint8_t BOOT_BTN = 0;  // DevKit BOOT button, LOW when pressed

// ---------- State ----------
ControllerPtr active = nullptr;  // the one controller we listen to
uint32_t lastDataMs = 0;
Preferences prefs;
bool paired = false;

enum FlipPhase { IDLE, UP, HOLD, DOWN };
FlipPhase flip = IDLE;
uint32_t flipStartMs = 0;
bool prevA = false;

void blink(uint8_t pin, uint32_t periodMs) { digitalWrite(pin, (millis() / (periodMs / 2)) % 2); }

void setup() {
  // Safe state first: drivers disabled, PWM low.
  for (const Motor* m : {&LEFT, &RIGHT, &LIFT}) {
    pinMode(m->en, OUTPUT);
    pinMode(m->rpwm, OUTPUT);
    pinMode(m->lpwm, OUTPUT);
  }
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

  if (!linkOk) {
    allOff();
    flip = IDLE;
    prevA = true;  // a held A after reconnect must be released before it can flip
  } else {
    analogStick();
    setMotor(LIFT, liftOutput(now));
  }

  if (active) digitalWrite(LED_BT, HIGH); else blink(LED_BT, 500);
  if (linkOk) digitalWrite(LED_ROBOT, HIGH); else blink(LED_ROBOT, 2000);

  delay(5);  // let the Bluetooth task run
}
