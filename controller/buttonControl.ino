// Flipper servo: hold RB = arm up, release = back to rest. Press A = auto flip
// (arm up for FLIP_MS, then rest). Returns the servo pulse width in microseconds.

int flipperUs(uint32_t now) {
  bool a = active->a();
  if (a && !prevA) flipUntilMs = now + FLIP_MS;
  prevA = a;
  bool flipping = (int32_t)(flipUntilMs - now) > 0;
  return (active->r1() || flipping) ? SERVO_UP_US : SERVO_REST_US;
}
