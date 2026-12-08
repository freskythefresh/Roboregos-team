// =====================================================================================
//  TrackB.ino  -  Pista B (5 x 4 unidades): seguidor de linea negra
//
//  - Calibra el QTR-8A girando sobre la linea.
//  - Sigue la linea con un PD sobre la posicion (0..7000, centro 3500).
//  - En cada cruce (casi todos los sensores en negro) toma la siguiente accion del
//    patron elegido por el capitan (TRACK_B_PATTERN en config.h).
//  - Si pierde la linea, la busca girando a los dos lados.
//  - Termina al ver rojo en el piso.
// =====================================================================================

uint8_t patternIndex = 0;

bool searchLine() {
  // Gira a +-40 grados buscando la linea; empieza por el lado donde se vio por ultima vez
  const float sweep[] = { 20, -20, 40, -40 };
  float start = imuHeading();
  for (uint8_t i = 0; i < 4; i++) {
    float target = start + sweep[i];
    unsigned long t0 = millis();
    while (fabs(angleDiff(target, imuHeading())) > 3 && millis() - t0 < 2000) {
      if (motionTick()) return false;
      int u = angleDiff(target, imuHeading()) > 0 ? SPEED_SLOW : -SPEED_SLOW;
      setMotors(-u, u);
      readLinePosition();
      if (lineSensorsOnBlack() > 0) { stopMotors(); return true; }
    }
  }
  stopMotors();
  return false;
}

bool handleIntersection() {
  char action = TRACK_B_PATTERN[patternIndex];
  if (action == '\0') action = 'S';          // patron agotado: seguir recto
  else patternIndex++;
  Serial.print(F("[B] Cruce -> ")); Serial.println(action);
  // Llevar el eje de las ruedas al centro del cruce antes de girar
  if (!driveDistance(FLOOR_SENSOR_TO_AXLE_CM, SPEED_SLOW)) return false;
  if (action == 'L' && !turnBy(90)) return false;
  if (action == 'R' && !turnBy(-90)) return false;
  // Salir del cruce para no contarlo dos veces
  return driveDistance(4, SPEED_SLOW);
}

RunResult runTrackB() {
  Serial.println(F("[B] Calibrando sensor de linea"));
  patternIndex = 0;
  if (!calibrateLineSensor()) return RUN_LACK_OF_PROGRESS;

  float lastError = 0;
  unsigned long lostSince = 0, lastColorCheck = 0;
  while (true) {
    if (motionTick()) return RUN_LACK_OF_PROGRESS;
    uint16_t pos = readLinePosition();
    uint8_t black = lineSensorsOnBlack();

    // ---- Fin de la pista: rojo en el piso (se revisa cada 250 ms; el TCS tarda 24 ms) ----
    if (millis() - lastColorCheck > 250) {
      lastColorCheck = millis();
      if (readColor(0) == C_RED && readFloorColor() == C_RED) {
        stopMotors();
        Serial.println(F("[B] Checkpoint rojo"));
        return RUN_OK;
      }
    }

    // ---- Cruce ----
    if (black >= 6) {
      if (!handleIntersection()) return RUN_LACK_OF_PROGRESS;
      lastError = 0;
      continue;
    }

    // ---- Linea perdida ----
    if (black == 0) {
      if (lostSince == 0) lostSince = millis();
      if (millis() - lostSince > 250) {
        stopMotors();
        if (!searchLine()) {
          if (lopRequested) return RUN_LACK_OF_PROGRESS;
          requestLackOfProgress("linea perdida");
          return RUN_LACK_OF_PROGRESS;
        }
        lostSince = 0;
      }
      continue;
    }
    lostSince = 0;

    // ---- PD de seguimiento ----
    float error = (float)pos - 3500.0f;
    float u = LINE_KP * error + LINE_KD * (error - lastError);
    lastError = error;
    int base = fabs(error) > 2000 ? SPEED_SLOW : SPEED_CRUISE;   // mas lento en curvas
    setMotors(base + u, base - u);
  }
}
