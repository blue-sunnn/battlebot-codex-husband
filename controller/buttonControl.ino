// Flipper servo: RT sets the arm height proportionally (released = rest, full press = up).
// After a (re)connect the arm stays at rest until RT has been released once.
// Returns the servo pulse width in microseconds.

int flipperUs() {
  int rt = constrain(active->throttle(), 0, 1023);  // Bluepad32: RT is 0..1023
  if (rt < TRIGGER_DEADZONE) rtReleased = true;
  if (!rtReleased || rt < TRIGGER_DEADZONE) return SERVO_REST_US;
  return map(rt, 0, 1023, SERVO_REST_US, SERVO_UP_US);
}
