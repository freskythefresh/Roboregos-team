// =====================================================================================
//  TrackC.ino  -  Pista C (5 x 3 unidades): laberinto de colores
//
//  - Recorre el laberinto casilla por casilla (busqueda en profundidad), con giros de
//    90 grados por giroscopio y avances de 30 cm por encoders.
//  - En cada casilla mide las paredes con los ultrasonicos y lee el color del piso.
//  - Amarillo, morado y rosa suman puntos y se cuentan.
//  - Negro es un dead end: el robot sale de inmediato y no vuelve a entrar.
//  - BONUS: el color que aparece 5 veces; el robot regresa a una casilla de ese color
//    y lo senaliza con el LED.
//  - Termina en el checkpoint rojo (llega por el camino mas corto conocido).
//  Si hay lack of progress, el mapa aprendido (paredes, negros, conteo) se conserva.
// =====================================================================================

const uint8_t DIR_N = 0, DIR_E = 1, DIR_S = 2, DIR_W = 3;
const int8_t DX[4] = { 0, 1, 0, -1 };
const int8_t DY[4] = { -1, 0, 1, 0 };
const unsigned long TRACK_C_EXPLORE_MS = 150000UL;   // tiempo maximo explorando
const float FRONT_WALL_TARGET_CM = 8.0f;              // distancia a la pared al centrar

uint8_t cWalls[TRACK_C_COLS][TRACK_C_ROWS];     // bit d = hay pared hacia la direccion d
bool cSensed[TRACK_C_COLS][TRACK_C_ROWS];
bool cVisited[TRACK_C_COLS][TRACK_C_ROWS];      // visitada en este intento
bool cCounted[TRACK_C_COLS][TRACK_C_ROWS];      // su color ya se conto (no se repite)
bool cBlocked[TRACK_C_COLS][TRACK_C_ROWS];      // casilla negra
uint8_t cColor[TRACK_C_COLS][TRACK_C_ROWS];
uint8_t colorCount[C_COLOR_COUNT];
bool trackCMapInit = false;
int8_t endX = -1, endY = -1;

uint8_t robotX, robotY, robotDir;

void trackCClearMap() {
  for (uint8_t x = 0; x < TRACK_C_COLS; x++)
    for (uint8_t y = 0; y < TRACK_C_ROWS; y++) {
      cWalls[x][y] = 0; cSensed[x][y] = false; cCounted[x][y] = false;
      cBlocked[x][y] = false; cColor[x][y] = C_UNKNOWN;
    }
  for (uint8_t c = 0; c < C_COLOR_COUNT; c++) colorCount[c] = 0;
  endX = endY = -1;
  trackCMapInit = true;
}

bool inside(int x, int y) { return x >= 0 && y >= 0 && x < TRACK_C_COLS && y < TRACK_C_ROWS; }

void setWall(uint8_t x, uint8_t y, uint8_t d, bool wall) {
  int nx = x + DX[d], ny = y + DY[d];
  uint8_t opp = (d + 2) % 4;
  if (wall) {
    cWalls[x][y] |= (1 << d);
    if (inside(nx, ny)) cWalls[nx][ny] |= (1 << opp);
  }
}

bool canPass(uint8_t x, uint8_t y, uint8_t d) {
  int nx = x + DX[d], ny = y + DY[d];
  return inside(nx, ny) && !(cWalls[x][y] & (1 << d)) && !cBlocked[nx][ny];
}

// Rumbo del giroscopio que corresponde a una direccion de la pista.
// (giro positivo = izquierda; de N a E es -90)
float headingForDir(uint8_t d) { return -((int)d - (int)TRACK_C_START_H) * 90.0f; }

void senseWalls() {
  if (cSensed[robotX][robotY]) return;
  float f = frontCm(), l = leftCm(), r = rightCm();
  setWall(robotX, robotY, robotDir, f < WALL_CM);
  setWall(robotX, robotY, (robotDir + 3) % 4, l < WALL_CM);
  setWall(robotX, robotY, (robotDir + 1) % 4, r < WALL_CM);
  cSensed[robotX][robotY] = true;
}

// Mueve el robot una casilla en la direccion d. Devuelve false si hubo LOP.
bool moveDir(uint8_t d) {
  if (!turnTo(headingForDir(d))) return false;
  robotDir = d;
  if (!driveDistance(TILE_CM, SPEED_CRUISE)) return false;
  // Corrige el avance con la pared de enfrente, si la hay
  float f = frontCm();
  if (f < TILE_CM * 0.8f && fabs(f - FRONT_WALL_TARGET_CM) > 1.5f) {
    if (!driveDistance(f - FRONT_WALL_TARGET_CM, SPEED_SLOW)) return false;
  }
  robotX += DX[d]; robotY += DY[d];
  return true;
}

// Llega a una casilla nueva: lee el color. Devuelve false si era negra (y ya salio).
// 'ok' queda en false si hubo lack of progress.
bool arriveAtCell(uint8_t cameFrom, bool &ok) {
  ok = true;
  uint8_t c = readFloorColor();
  cColor[robotX][robotY] = c;
  Serial.print(F("[C] (")); Serial.print(robotX); Serial.print(','); Serial.print(robotY);
  Serial.print(F(") ")); Serial.println(colorName(c));
  if (c == C_BLACK) {
    cBlocked[robotX][robotY] = true;
    Serial.println(F("[C] Dead end negro: salgo"));
    uint8_t back = (cameFrom + 2) % 4;
    if (!driveDistance(-TILE_CM, SPEED_SLOW)) { ok = false; return false; }  // reversa, sin girar
    robotX += DX[back]; robotY += DY[back];
    return false;
  }
  if (!cCounted[robotX][robotY]) {
    cCounted[robotX][robotY] = true;
    if (c < C_COLOR_COUNT) colorCount[c]++;
  }
  if (c == C_RED) { endX = robotX; endY = robotY; }
  cVisited[robotX][robotY] = true;
  return true;
}

// Camino mas corto (BFS) por casillas ya conocidas hasta la mas cercana que cumpla
// target(x, y). Se mueve por ese camino. Devuelve 1 si llego, 0 si no hay camino, -1 LOP.
int goToNearest(bool (*target)(uint8_t, uint8_t)) {
  int8_t parentDir[TRACK_C_COLS][TRACK_C_ROWS];
  bool seen[TRACK_C_COLS][TRACK_C_ROWS];
  for (uint8_t x = 0; x < TRACK_C_COLS; x++) for (uint8_t y = 0; y < TRACK_C_ROWS; y++) { seen[x][y] = false; parentDir[x][y] = -1; }
  uint8_t qx[TRACK_C_COLS * TRACK_C_ROWS], qy[TRACK_C_COLS * TRACK_C_ROWS];
  uint8_t head = 0, tail = 0;
  qx[tail] = robotX; qy[tail] = robotY; tail++; seen[robotX][robotY] = true;
  int gx = -1, gy = -1;
  while (head < tail) {
    uint8_t x = qx[head], y = qy[head]; head++;
    if (target(x, y)) { gx = x; gy = y; break; }
    for (uint8_t d = 0; d < 4; d++) {
      int nx = x + DX[d], ny = y + DY[d];
      if (!canPass(x, y, d) || seen[nx][ny] || !cSensed[nx][ny]) continue;
      seen[nx][ny] = true; parentDir[nx][ny] = d;
      qx[tail] = nx; qy[tail] = ny; tail++;
    }
  }
  if (gx < 0) return 0;
  // Reconstruye el camino al reves
  uint8_t path[TRACK_C_COLS * TRACK_C_ROWS]; uint8_t n = 0;
  int x = gx, y = gy;
  while (!(x == robotX && y == robotY)) {
    uint8_t d = parentDir[x][y];
    path[n++] = d;
    x -= DX[d]; y -= DY[d];
  }
  for (int i = n - 1; i >= 0; i--) if (!moveDir(path[i])) return -1;
  return 1;
}

uint8_t bonusColor = C_UNKNOWN;
bool isBonusCell(uint8_t x, uint8_t y) { return cColor[x][y] == bonusColor; }
bool isEndCell(uint8_t x, uint8_t y) { return (int)x == endX && (int)y == endY; }
bool hasUnexploredNeighbor(uint8_t x, uint8_t y) {
  for (uint8_t d = 0; d < 4; d++) {
    int nx = x + DX[d], ny = y + DY[d];
    if (canPass(x, y, d) && !cVisited[nx][ny]) return true;
  }
  return false;
}

void signalBonus() {
  Serial.print(F("[C] BONUS: el color ")); Serial.print(colorName(bonusColor));
  Serial.println(F(" aparece 5 veces"));
  for (uint8_t i = 0; i < 10; i++) {
    digitalWrite(LED_SIGNAL_PIN, HIGH); delay(200);
    digitalWrite(LED_SIGNAL_PIN, LOW);  delay(200);
  }
  // Senal de movimiento ademas del LED: pequeno giro de ida y vuelta
  turnBy(20); turnBy(-20);
}

RunResult runTrackC() {
  if (!trackCMapInit) trackCClearMap();
  for (uint8_t x = 0; x < TRACK_C_COLS; x++) for (uint8_t y = 0; y < TRACK_C_ROWS; y++) cVisited[x][y] = false;
  robotX = TRACK_C_START_X; robotY = TRACK_C_START_Y; robotDir = TRACK_C_START_H;
  cVisited[robotX][robotY] = true;
  Serial.println(F("[C] Inicio en checkpoint azul"));

  // ---- Exploracion en profundidad ----
  unsigned long t0 = millis();
  uint8_t stackDir[TRACK_C_COLS * TRACK_C_ROWS];   // direccion con la que se entro a cada casilla
  uint8_t depth = 0;
  while (millis() - t0 < TRACK_C_EXPLORE_MS) {
    senseWalls();
    if (lopRequested) return RUN_LACK_OF_PROGRESS;
    int8_t next = -1;
    for (uint8_t k = 0; k < 4; k++) {                 // prefiere seguir de frente
      uint8_t d = (robotDir + k) % 4;
      int nx = robotX + DX[d], ny = robotY + DY[d];
      if (canPass(robotX, robotY, d) && !cVisited[nx][ny]) { next = d; break; }
    }
    if (next >= 0) {
      if (!moveDir(next)) return RUN_LACK_OF_PROGRESS;
      bool ok;
      if (arriveAtCell(next, ok)) stackDir[depth++] = next;
      if (!ok) return RUN_LACK_OF_PROGRESS;
    } else {
      if (depth == 0) break;                          // todo explorado
      uint8_t back = (stackDir[--depth] + 2) % 4;     // regresa por donde vino
      if (!moveDir(back)) return RUN_LACK_OF_PROGRESS;
    }
  }

  Serial.print(F("[C] Conteo: amarillo ")); Serial.print(colorCount[C_YELLOW]);
  Serial.print(F(", morado ")); Serial.print(colorCount[C_PURPLE]);
  Serial.print(F(", rosa ")); Serial.println(colorCount[C_PINK]);

  // ---- BONUS: color que aparece 5 veces ----
  const uint8_t scoring[3] = { C_YELLOW, C_PURPLE, C_PINK };
  bonusColor = C_UNKNOWN;
  for (uint8_t i = 0; i < 3; i++) if (colorCount[scoring[i]] == 5) bonusColor = scoring[i];
  if (bonusColor != C_UNKNOWN) {
    int r = goToNearest(isBonusCell);
    if (r < 0) return RUN_LACK_OF_PROGRESS;
    if (r > 0) signalBonus();
  }

  // ---- Final: checkpoint rojo ----
  if (endX < 0) { Serial.println(F("[C] No encontre el checkpoint rojo")); return RUN_FAILED; }
  int r = goToNearest(isEndCell);
  if (r < 0) return RUN_LACK_OF_PROGRESS;
  if (r == 0) return RUN_FAILED;
  Serial.println(F("[C] Checkpoint rojo"));
  return RUN_OK;
}
