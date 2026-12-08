// =====================================================================================
//  Seesaw.ino  -  Sube y baja (3 unidades, inclinacion maxima 22 +- 2 grados)
//
//  1. ACERCAMIENTO: desde el checkpoint verde avanza hasta que la inclinacion pasa
//     de SEESAW_CLIMB_DEG (ya va subiendo).
//  2. SUBIDA: avanza lento, mantiene el rumbo y se centra con los ultrasonicos
//     laterales para no tocar las paredes de la rampa.
//  3. EQUILIBRIO (BONUS): cuando la rampa empieza a bajar (la inclinacion cae a la
//     mitad), un PD sobre la inclinacion mueve el robot adelante/atras para
//     mantenerla nivelada 5 segundos sin que ningun extremo toque el piso.
//  4. BAJADA: avanza lento hasta quedar plano fuera de la rampa.
// =====================================================================================

const float SEESAW_CENTER_KP = 3.0f;     // PWM por cm de diferencia izquierda-derecha
const unsigned long SEESAW_BALANCE_TIMEOUT = 15000;

// Correccion lateral con los ultrasonicos (solo si ve las dos paredes)
float lateralCorrection() {
  float l = leftCm(), r = rightCm();
  if (l > 30 || r > 30) return 0;
  return SEESAW_CENTER_KP * (l - r) / 2.0f;   // positivo = girar a la izquierda
}

// Avanza con rumbo fijo + centrado hasta que cond(pitch) sea verdadera.
// 1 = cumplida, 0 = tiempo agotado, -1 = LOP
int driveOnRamp(float target, int speed, bool (*cond)(float), unsigned long timeoutMs) {
  unsigned long t0 = millis();
  while (millis() - t0 < timeoutMs) {
    if (motionTick()) return -1;
    if (cond(imuPitch())) { stopMotors(); return 1; }
    float corr = KP_HEADING * angleDiff(target, imuHeading()) + lateralCorrection();
    setMotors(speed - corr, speed + corr);
  }
  stopMotors();
  return 0;
}

float peakPitch = 0;
bool isClimbing(float p) { return p > SEESAW_CLIMB_DEG; }
bool isTipping(float p) {                    // la rampa empezo a girar hacia abajo
  if (p > peakPitch) peakPitch = p;
  return peakPitch > SEESAW_CLIMB_DEG && p < peakPitch * 0.5f;
}
bool isLevelOnGround(float p) { return fabs(p) < SEESAW_LEVEL_DEG; }

// PD de equilibrio. Devuelve 1 si logro 5 s nivelado, 0 si se acabo el tiempo, -1 LOP.
int balanceSeesaw(float target) {
  unsigned long t0 = millis(), levelSince = 0;
  while (millis() - t0 < SEESAW_BALANCE_TIMEOUT) {
    if (motionTick()) return -1;
    float p = imuPitch();
    // Si la nariz esta arriba (p > 0) hay que ir adelante para bajarla, y al reves
    float u = SEESAW_KP * p + SEESAW_KD * imuPitchRate();
    int v = (int)constrain(u, -SPEED_SLOW, SPEED_SLOW);
    if (fabs(p) < 0.7f) v = 0;                         // zona muerta: no oscilar
    else if (abs(v) < SPEED_MIN) v = v > 0 ? SPEED_MIN : -SPEED_MIN;
    float corr = KP_HEADING * angleDiff(target, imuHeading());
    setMotors(v - corr, v + corr);
    if (fabs(p) < SEESAW_LEVEL_DEG) {
      if (levelSince == 0) levelSince = millis();
      if (millis() - levelSince > SEESAW_BONUS_MS) { stopMotors(); return 1; }
    } else {
      levelSince = 0;
    }
  }
  stopMotors();
  return 0;
}

RunResult runSeesaw() {
  Serial.println(F("[S] Inicio en checkpoint verde"));
  float target = imuHeading();
  peakPitch = 0;

  // 1. Acercamiento
  int r = driveOnRamp(target, SPEED_CRUISE, isClimbing, 8000);
  if (r < 0) return RUN_LACK_OF_PROGRESS;
  if (r == 0) return RUN_FAILED;
  Serial.println(F("[S] Subiendo"));

  // 2. Subida hasta que la rampa empieza a girar
  r = driveOnRamp(target, SPEED_SLOW, isTipping, 10000);
  if (r < 0) return RUN_LACK_OF_PROGRESS;
  Serial.println(F("[S] En el centro: equilibrio"));

  // 3. Equilibrio (bonus)
  r = balanceSeesaw(target);
  if (r < 0) return RUN_LACK_OF_PROGRESS;
  Serial.println(r == 1 ? F("[S] BONUS: 5 s en equilibrio") : F("[S] Sin bonus de equilibrio"));

  // 4. Bajada: primero espera a ir de bajada, luego hasta quedar plano
  if (!driveDistance(10, SPEED_SLOW)) return RUN_LACK_OF_PROGRESS;
  r = driveOnRamp(target, SPEED_SLOW, isLevelOnGround, 8000);
  if (r < 0) return RUN_LACK_OF_PROGRESS;
  if (!driveDistance(15, SPEED_SLOW)) return RUN_LACK_OF_PROGRESS;   // sale de la rampa
  Serial.println(F("[S] Sube y baja completado"));
  return RUN_OK;
}
