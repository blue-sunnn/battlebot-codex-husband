// Lifter: hold RB = up, hold LB = down (manual wins), press A = auto flip.
// Stall guard: manual drive in one direction stops after LIFT_MAX_HOLD_MS;
// release the button (or switch direction) to drive again.

int liftOutput(uint32_t now) {
  bool up = active->r1(), down = active->l1(), a = active->a();
  bool aPressed = a && !prevA;
  prevA = a;

  static int manualDir = 0;
  static uint32_t manualStartMs = 0;
  if (up || down) {
    flip = IDLE;
    int dir = up == down ? 0 : (up ? 1 : -1);
    if (dir != manualDir) { manualDir = dir; manualStartMs = now; }
    if (dir == 0 || now - manualStartMs >= LIFT_MAX_HOLD_MS) return 0;
    return dir * LIFT_SPEED;
  }
  manualDir = 0;
  if (aPressed && flip == IDLE) { flip = UP; flipStartMs = now; }

  uint32_t t = now - flipStartMs;
  switch (flip) {
    case UP:   if (t < FLIP_UP_MS) return LIFT_SPEED; flip = HOLD; flipStartMs = now; return 0;
    case HOLD: if (t < FLIP_HOLD_MS) return 0; flip = DOWN; flipStartMs = now; return -LIFT_SPEED;
    case DOWN: if (t < FLIP_DOWN_MS) return -LIFT_SPEED; flip = IDLE; return 0;
    default:   return 0;
  }
}
