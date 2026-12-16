// Motor output: the ONLY place that touches DRV8871 pins and the flipper servo.
// DRV8871: IN1 PWM + IN2 LOW = forward, IN1 LOW + IN2 PWM = reverse, both LOW = coast.
// Both HIGH would brake; this code never does that.

void setMotor(const Motor& m, int speed) {
  speed = constrain(speed * m.dir, -255, 255);
  if (speed >= 0) { analogWrite(m.in2, 0); analogWrite(m.in1, speed); }
  else            { analogWrite(m.in1, 0); analogWrite(m.in2, -speed); }
}

// Servo pulse width in microseconds; 0 = no pulses (signal held LOW).
void setServo(int us) {
  ledcWrite(SERVO_CH, (uint32_t)us * 65536 / 20000);  // 50 Hz = 20000 us period, 16-bit duty
}

void allOff() {
  for (const Motor* m : {&LEFT, &RIGHT}) {
    analogWrite(m->in1, 0);  // both LOW = coast
    analogWrite(m->in2, 0);
  }
  setServo(0);
}
