// =====================================================================================
//  Motors.ino  -  Motores, encoders, movimientos basicos y detector de atasco
//  Convencion: velocidad positiva = adelante; giro positivo = a la izquierda (CCW).
// =====================================================================================

struct MotorPins { uint8_t pwm, in1, in2; };
const MotorPins MOTORS[4] = {
  { M_FL_PWM, M_FL_IN1, M_FL_IN2 },
  { M_RL_PWM, M_RL_IN1, M_RL_IN2 },
  { M_FR_PWM, M_FR_IN1, M_FR_IN2 },
  { M_RR_PWM, M_RR_IN1, M_RR_IN2 },
};

// Detector de atasco (parte del "lack of progress" automatico)
long stuckRefCounts = 0;
unsigned long stuckRefTime = 0;
bool motorsCommanded = false;

void setupMotors() {
  for (uint8_t i = 0; i < 4; i++) {
    pinMode(MOTORS[i].pwm, OUTPUT);
    pinMode(MOTORS[i].in1, OUTPUT);
    pinMode(MOTORS[i].in2, OUTPUT);
  }
  stopMotors();
  resetEncoders();
}

void setMotor(uint8_t i, int speed) {
  speed = constrain(speed, -255, 255);
  digitalWrite(MOTORS[i].in1, speed > 0 ? HIGH : LOW);
  digitalWrite(MOTORS[i].in2, speed < 0 ? HIGH : LOW);
  analogWrite(MOTORS[i].pwm, abs(speed));
}

// Lado izquierdo y lado derecho (traccion diferencial)
void setMotors(int left, int right) {
  setMotor(0, left);  setMotor(1, left);
  setMotor(2, right); setMotor(3, right);
  bool on = (abs(left) >= SPEED_MIN || abs(right) >= SPEED_MIN);
  if (on && !motorsCommanded) { stuckRefCounts = encoderTravelCounts(); stuckRefTime = millis(); }
  motorsCommanded = on;
}

void stopMotors() {
  for (uint8_t i = 0; i < 4; i++) setMotor(i, 0);
  motorsCommanded = false;
}

void resetEncoders() {
  encFL.write(0); encRL.write(0); encFR.write(0); encRR.write(0);
  stuckRefCounts = 0;
}

// Distancia recorrida (promedio de los dos lados) en cuentas
long encoderLeft()  { return (encFL.read() + encRL.read()) / 2; }
long encoderRight() { return (encFR.read() + encRR.read()) / 2; }
long encoderCounts() { return (encoderLeft() + encoderRight()) / 2; }
float traveledCm() { return encoderCounts() / COUNTS_PER_CM; }
// Suma de valores absolutos: crece tambien al girar en el lugar
long encoderTravelCounts() { return (labs(encoderLeft()) + labs(encoderRight())); }

// Si los motores llevan STUCK_MS encendidos y las ruedas casi no giraron, el robot
// esta atorado: se pide lack of progress.
void checkStuck() {
  if (!motorsCommanded) { stuckRefTime = millis(); stuckRefCounts = encoderTravelCounts(); return; }
  long now = encoderTravelCounts();
  if (labs(now - stuckRefCounts) > STUCK_MIN_COUNTS) {
    stuckRefCounts = now; stuckRefTime = millis();
  } else if (millis() - stuckRefTime > STUCK_MS) {
    requestLackOfProgress("robot atorado");
  }
}

// Comprobacion comun en cada ciclo de control
bool motionTick() {
  imuUpdate();
  checkStuck();
  return checkAbort();
}

int withMinSpeed(float u, int maxSpeed) {
  int s = constrain((int)u, -maxSpeed, maxSpeed);
  if (s != 0 && abs(s) < SPEED_MIN) s = s > 0 ? SPEED_MIN : -SPEED_MIN;
  return s;
}

// -------------------------------------------------------------------------------------
// Avanza (o retrocede si cm < 0) manteniendo el rumbo con el giroscopio.
// Devuelve false si hubo lack of progress.
// -------------------------------------------------------------------------------------
bool driveDistance(float cm, int speed) {
  resetEncoders();
  float target = imuHeading();
  int dir = cm >= 0 ? 1 : -1;
  float goal = fabs(cm);
  while (fabs(traveledCm()) < goal) {
    if (motionTick()) return false;
    float remaining = goal - fabs(traveledCm());
    int v = remaining < 8 ? max(SPEED_MIN, speed / 2) : speed;   // frena al final
    float corr = KP_HEADING * angleDiff(target, imuHeading());
    setMotors(dir * v - corr, dir * v + corr);
  }
  stopMotors();
  return true;
}

// Avanza recto hasta que cond() sea verdadera o se recorran maxCm.
// Devuelve 1 si se cumplio la condicion, 0 si se acabo la distancia, -1 si hubo LOP.
int driveUntil(bool (*cond)(), int speed, float maxCm) {
  resetEncoders();
  float target = imuHeading();
  while (fabs(traveledCm()) < maxCm) {
    if (motionTick()) return -1;
    if (cond()) { stopMotors(); return 1; }
    float corr = KP_HEADING * angleDiff(target, imuHeading());
    setMotors(speed - corr, speed + corr);
  }
  stopMotors();
  return 0;
}

// Gira en el lugar 'deg' grados (positivo = izquierda) usando el giroscopio.
bool turnBy(float deg) { return turnTo(imuHeading() + deg); }

bool turnTo(float targetDeg) {
  unsigned long t0 = millis();
  unsigned long settled = 0;
  while (millis() - t0 < 4000) {
    if (motionTick()) return false;
    float err = angleDiff(targetDeg, imuHeading());
    if (fabs(err) < 1.5f) {
      stopMotors();
      if (settled == 0) settled = millis();
      if (millis() - settled > 120) return true;   // se mantiene en tolerancia
      continue;
    }
    settled = 0;
    int u = withMinSpeed(KP_TURN * err, SPEED_TURN);
    setMotors(-u, u);
  }
  stopMotors();
  return true;   // tiempo agotado: se sigue con el rumbo alcanzado
}

// Diferencia angular en [-180, 180]
float angleDiff(float target, float current) {
  float d = fmod(target - current, 360.0f);
  if (d > 180.0f) d -= 360.0f;
  if (d < -180.0f) d += 360.0f;
  return d;
}
