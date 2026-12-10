// Motor output: the ONLY place that touches BTS7960 pins.

void setMotor(const Motor& m, int speed) {
  speed = constrain(speed * m.dir, -255, 255);
  // Zero one side before driving the other, so RPWM and LPWM are never both on.
  if (speed >= 0) { analogWrite(m.lpwm, 0); analogWrite(m.rpwm, speed); }
  else            { analogWrite(m.rpwm, 0); analogWrite(m.lpwm, -speed); }
  digitalWrite(m.en, HIGH);
}

void allOff() {
  for (const Motor* m : {&LEFT, &RIGHT, &LIFT}) {
    digitalWrite(m->en, LOW);  // driver outputs off (coast)
    analogWrite(m->rpwm, 0);
    analogWrite(m->lpwm, 0);
  }
}
