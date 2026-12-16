// BattleBot firmware (v2, work in progress; controller/ is the last known-good version): classic ESP32 DevKit + Bluepad32 + 2x DRV8871 (wheels) + TD-8135MG servo (flipper)
// Board: "ESP32 Dev Module" from the esp32_bluepad32 package. See CLAUDE.md Decisions.
// Tabs: bluetooth (pairing, connect), motorHandle (motor + servo pins), movement (drive mixing),
//       padControl (sticks), buttonControl (flipper on RT). RB = drive boost (movement). Right stick X = proportional turn (padControl).
#include <Bluepad32.h>
#include <Preferences.h>

// ---------- Tunables (adjust on the bench) ----------
const int DEADZONE = 50;               // stick units, stick range is about -511..512
const int DRIVE_MAX = 182;             // wheel PWM cap: 12 V motors on 4S, 182/255 x 16.8 V ~ 12 V
// RB held = boost: wheel PWM cap goes to 255 (full battery voltage). See movement.
const int RIGHT_TURN = 255;            // right stick turn at full sideways push (proportional below that). 255 = sharpest
const int SERVO_REST_US = 2300;        // flipper arm down (pulse width, us). Found with servo_test, Dec 2026
const int SERVO_UP_US = 1700;          // flipper arm up. Found with servo_test; short of any hard stop
const int TRIGGER_DEADZONE = 30;       // RT units (0..1023): below this counts as released
const uint32_t SERVO_RELEASE_MS = 500; // after link loss: command rest this long, then stop pulses
const uint32_t FORGET_HOLD_MS = 2000;  // hold BOOT this long to forget the paired controller

// ---------- Pins (approved map) ----------
struct Motor { uint8_t in1, in2; int8_t dir; };  // dir: flip to -1 if the motor runs backwards
const Motor LEFT  = {25, 26, -1};  // bench test Dec 2026: ran backwards
const Motor RIGHT = {27, 33, -1};  // bench test Dec 2026: ran backwards
const uint8_t SERVO_PIN = 18;
const uint8_t SERVO_CH = 0;  // LEDC channel 0 (timer 0); analogWrite uses channels 15 and down
const uint8_t BOOT_BTN = 0;  // DevKit BOOT button, LOW when pressed

// ---------- State ----------
ControllerPtr active = nullptr;  // the one controller we listen to
Preferences prefs;
bool paired = false;
uint8_t savedAddr[6];  // Bluetooth address of the one controller we accept

bool rtReleased = false;  // RT must be released once after each (re)connect before the arm moves

void setup() {
  // Safe state first: motors coast, no servo pulses.
  ledcSetup(SERVO_CH, 50, 16);
  ledcAttachPin(SERVO_PIN, SERVO_CH);
  allOff();
  pinMode(BOOT_BTN, INPUT_PULLUP);

  Serial.begin(115200);
  prefs.begin("bot", false);
  paired = prefs.getBytes("addr", savedAddr, 6) == 6;

  BP32.setup(&onConnected, &onDisconnected);
  // Scanning stays on: an Xbox controller can't reconnect without it (bench, Dec 2026).
  // onConnected rejects any controller whose address isn't the saved one.
  BP32.enableNewBluetoothConnections(true);
  Serial.printf("Ready. Paired controller saved: %s\n", paired ? "yes" : "no");
}

void loop() {
  BP32.update();
  uint32_t now = millis();
  checkForgetButton();

  // Link = Bluetooth connection, not packet age: an Xbox pad sends nothing while the
  // inputs are held still, so a packet timeout tripped the fail-safe with RT held.
  // Stop time on signal loss now depends on the Bluetooth timeout: measure it (< 2 s rule).
  bool linkOk = active && active->isConnected();

  static bool wasOk = false;
  static uint32_t lostMs = 0;  // 0 = never lost (boot): servo stays unpowered
  if (wasOk && !linkOk) lostMs = now;
  wasOk = linkOk;

  if (!linkOk) {
    allOff();  // motors coast, servo pulses off...
    if (lostMs && now - lostMs < SERVO_RELEASE_MS) setServo(SERVO_REST_US);  // ...after parking the arm
    rtReleased = false;  // a held RT at reconnect must be released before the arm moves
  } else {
    analogStick();
    setServo(flipperUs());
  }

  delay(5);  // let the Bluetooth task run
}
