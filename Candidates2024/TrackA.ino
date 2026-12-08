// =====================================================================================
//  TrackA.ino  -  Pista A (3 x 3 unidades): llevar la pelota azul al checkpoint rojo
//
//  1. Desde el checkpoint verde, barre 360 grados con el ultrasonico frontal y busca
//     un "hueco" (algo mas cerca que lo que hay alrededor): la pelota.
//  2. Se acerca hasta que el ultrasonico del gripper la detecta y confirma con el
//     sensor de color que es azul. Si no lo es, la descarta y vuelve a buscar.
//  3. Cierra el gripper, vuelve al rumbo inicial y avanza hasta ver rojo en el piso.
//  4. BONUS: avanza lo necesario para que al menos el 50 % de la pelota cruce la
//     linea roja, la suelta y retrocede.
//  AJUSTAR: se asume que el checkpoint rojo esta de frente al rumbo inicial.
// =====================================================================================

const uint8_t SCAN_STEPS = 36;      // lecturas cada 10 grados
const float BALL_MAX_RANGE_CM = 120.0f;
const float BALL_GRAB_CM = 5.0f;    // distancia del ultrasonico del gripper para cerrar

void gripperOpen()  { if (!gripper.attached()) gripper.attach(GRIPPER_SERVO_PIN); gripper.write(GRIPPER_OPEN_DEG); }
void gripperClose() { if (!gripper.attached()) gripper.attach(GRIPPER_SERVO_PIN); gripper.write(GRIPPER_CLOSED_DEG); }

// Barre 360 grados y devuelve el rumbo (absoluto) del objeto mas prominente.
// Ignora los rumbos de 'rejected' (objetos ya descartados). NAN si no encontro nada.
float scanForBall(const float *rejected, uint8_t nRejected) {
  float dist[SCAN_STEPS];
  float start = imuHeading();
  for (uint8_t i = 0; i < SCAN_STEPS; i++) {
    if (!turnTo(start + i * 10.0f)) return NAN;
    dist[i] = frontCm();
  }
  float bestScore = 0, bestHeading = NAN;
  for (uint8_t i = 0; i < SCAN_STEPS; i++) {
    if (dist[i] > BALL_MAX_RANGE_CM) continue;
    // La pelota es angosta: esta mas cerca que los vecinos a +-30 grados (pared/fondo)
    float n1 = dist[(i + 3) % SCAN_STEPS], n2 = dist[(i + SCAN_STEPS - 3) % SCAN_STEPS];
    float score = min(n1, n2) - dist[i];
    float h = start + i * 10.0f;
    bool skip = false;
    for (uint8_t r = 0; r < nRejected; r++) if (fabs(angleDiff(h, rejected[r])) < 25) skip = true;
    if (!skip && score > 10.0f && score > bestScore) { bestScore = score; bestHeading = h; }
  }
  return bestHeading;
}

bool ballInGripper() { return ballCm() < BALL_GRAB_CM; }
bool floorIsRed() { return readFloorColor() == C_RED; }

RunResult runTrackA() {
  Serial.println(F("[A] Inicio en checkpoint verde"));
  gripperOpen();
  float homeHeading = imuHeading();
  float rejected[6]; uint8_t nRejected = 0;

  // ---- 1 y 2: buscar y tomar la pelota azul ----
  bool haveBall = false;
  for (uint8_t attempt = 0; attempt < 6 && !haveBall; attempt++) {
    float h = scanForBall(rejected, nRejected);
    if (lopRequested) return RUN_LACK_OF_PROGRESS;
    if (isnan(h)) {
      Serial.println(F("[A] No vi la pelota, avanzo media unidad y vuelvo a barrer"));
      if (!driveDistance(TILE_CM / 2, SPEED_SLOW)) return RUN_LACK_OF_PROGRESS;
      continue;
    }
    Serial.print(F("[A] Objeto en rumbo ")); Serial.println(h);
    if (!turnTo(h)) return RUN_LACK_OF_PROGRESS;
    int r = driveUntil(ballInGripper, SPEED_SLOW, BALL_MAX_RANGE_CM);
    if (r < 0) return RUN_LACK_OF_PROGRESS;
    float approach = traveledCm();
    uint8_t c = readBallColor();
    Serial.print(F("[A] Color del objeto: ")); Serial.println(colorName(c));
    if (r == 1 && c == C_BLUE) {
      gripperClose();
      delay(400);
      haveBall = true;
    } else {
      if (nRejected < 6) rejected[nRejected++] = h;
      if (!driveDistance(-approach, SPEED_SLOW)) return RUN_LACK_OF_PROGRESS;   // regresa
    }
  }
  if (!haveBall) return RUN_FAILED;

  // ---- 3: llevarla al checkpoint rojo ----
  Serial.println(F("[A] Pelota tomada, voy al checkpoint rojo"));
  if (!turnTo(homeHeading)) return RUN_LACK_OF_PROGRESS;
  int r = driveUntil(floorIsRed, SPEED_CRUISE, 4 * TILE_CM);
  if (r < 0) return RUN_LACK_OF_PROGRESS;
  if (r == 0) return RUN_FAILED;

  // ---- 4: BONUS, mas de la mitad de la pelota pasa la linea roja ----
  if (!driveDistance(GRIPPER_TO_FLOOR_SENSOR_CM + BALL_DIAMETER_CM * 0.75f, SPEED_SLOW)) return RUN_LACK_OF_PROGRESS;
  gripperOpen();
  delay(400);
  if (!driveDistance(-10, SPEED_SLOW)) return RUN_LACK_OF_PROGRESS;
  Serial.println(F("[A] Pelota entregada"));
  return RUN_OK;
}
