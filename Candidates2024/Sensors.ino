// =====================================================================================
//  Sensors.ino  -  Ultrasonicos, sensor de linea QTR-8A, sensores de color e IMU
// =====================================================================================

// ------------------------------ Ultrasonicos -----------------------------------------
void setupUltrasonics() {
  const uint8_t trig[] = { US_FRONT_TRIG, US_LEFT_TRIG, US_RIGHT_TRIG, US_BALL_TRIG };
  const uint8_t echo[] = { US_FRONT_ECHO, US_LEFT_ECHO, US_RIGHT_ECHO, US_BALL_ECHO };
  for (uint8_t i = 0; i < 4; i++) { pinMode(trig[i], OUTPUT); digitalWrite(trig[i], LOW); pinMode(echo[i], INPUT); }
}

float pingCm(uint8_t trig, uint8_t echo) {
  digitalWrite(trig, LOW);  delayMicroseconds(2);
  digitalWrite(trig, HIGH); delayMicroseconds(10);
  digitalWrite(trig, LOW);
  unsigned long us = pulseIn(echo, HIGH, 25000UL);    // ~4 m maximo
  if (us == 0) return 400.0f;                         // sin eco = lejos
  return us / 58.0f;
}

// Mediana de 3 lecturas para quitar ecos falsos
float readUltrasonicCm(uint8_t trig, uint8_t echo) {
  float a = pingCm(trig, echo); delay(4);
  float b = pingCm(trig, echo); delay(4);
  float c = pingCm(trig, echo);
  if (a > b) { float t = a; a = b; b = t; }
  if (b > c) { float t = b; b = c; c = t; }
  if (a > b) { float t = a; a = b; b = t; }
  return b;
}

float frontCm() { return readUltrasonicCm(US_FRONT_TRIG, US_FRONT_ECHO); }
float leftCm()  { return readUltrasonicCm(US_LEFT_TRIG,  US_LEFT_ECHO); }
float rightCm() { return readUltrasonicCm(US_RIGHT_TRIG, US_RIGHT_ECHO); }
float ballCm()  { return readUltrasonicCm(US_BALL_TRIG,  US_BALL_ECHO); }

// ------------------------------ Sensor de linea QTR-8A -------------------------------
void setupLineSensor() {
  qtr.setTypeAnalog();
  qtr.setSensorPins((const uint8_t[]){ A0, A1, A2, A3, A4, A5, A6, A7 }, QTR_COUNT);
  qtr.setEmitterPin(QTR_EMITTER_PIN);
}

// Calibracion automatica: el robot gira a izquierda y derecha sobre la linea para que
// cada sensor vea blanco y negro (minimos y maximos de cada uno).
bool calibrateLineSensor() {
  qtr.resetCalibration();
  float start = imuHeading();
  const float sweep[] = { 35, -35, 35, -35, 0 };
  for (uint8_t s = 0; s < 5; s++) {
    float target = start + sweep[s];
    unsigned long t0 = millis();
    while (fabs(angleDiff(target, imuHeading())) > 3 && millis() - t0 < 2500) {
      if (motionTick()) return false;
      int u = angleDiff(target, imuHeading()) > 0 ? SPEED_SLOW : -SPEED_SLOW;
      setMotors(-u, u);
      qtr.calibrate();
    }
  }
  stopMotors();
  return true;
}

// Posicion de la linea: 0 (bajo el sensor 0) a 7000 (bajo el sensor 7); 3500 = centrada
uint16_t readLinePosition() { return qtr.readLineBlack(qtrValues); }

// Despues de readLinePosition(): cuantos sensores ven negro (valor calibrado > 600)
uint8_t lineSensorsOnBlack() {
  uint8_t n = 0;
  for (uint8_t i = 0; i < QTR_COUNT; i++) if (qtrValues[i] > 600) n++;
  return n;
}

// ------------------------------ Sensores de color ------------------------------------
// Referencias por sensor y color: r, g, b normalizados (suman 1) y brillo (clear).
float colorRef[2][C_COLOR_COUNT][4];
bool colorCalibrated = false;
const uint16_t EEPROM_MAGIC_ADDR = 0;
const uint8_t EEPROM_MAGIC = 0xC4;
const uint16_t EEPROM_COLORS_ADDR = 4;
const char *COLOR_NAMES[C_COLOR_COUNT] = { "blanco", "negro", "rojo", "verde", "azul", "amarillo", "morado", "rosa" };

void tcaSelect(uint8_t ch) {
  Wire.beginTransmission(TCA_ADDR);
  Wire.write(1 << ch);
  Wire.endTransmission();
}

bool setupColorSensors() {
  tcaSelect(TCA_CH_FLOOR);
  bool a = colorFloor.begin();
  tcaSelect(TCA_CH_BALL);
  bool b = colorBall.begin();
  loadColorReferences();
  return a && b;
}

// Valores aproximados para poder probar sin calibrar. Hay que calibrar en la pista.
void loadDefaultColorReferences() {
  const float def[C_COLOR_COUNT][4] = {
    { 0.33f, 0.35f, 0.32f, 3000 },   // blanco
    { 0.36f, 0.34f, 0.30f,  150 },   // negro
    { 0.62f, 0.20f, 0.18f,  900 },   // rojo
    { 0.25f, 0.48f, 0.27f,  800 },   // verde
    { 0.18f, 0.32f, 0.50f,  700 },   // azul
    { 0.45f, 0.42f, 0.13f, 2200 },   // amarillo
    { 0.36f, 0.24f, 0.40f,  600 },   // morado
    { 0.48f, 0.24f, 0.28f, 1500 },   // rosa
  };
  for (uint8_t s = 0; s < 2; s++)
    for (uint8_t c = 0; c < C_COLOR_COUNT; c++)
      for (uint8_t k = 0; k < 4; k++) colorRef[s][c][k] = def[c][k];
}

void loadColorReferences() {
  if (EEPROM.read(EEPROM_MAGIC_ADDR) == EEPROM_MAGIC) {
    EEPROM.get(EEPROM_COLORS_ADDR, colorRef);
    colorCalibrated = true;
  } else {
    loadDefaultColorReferences();
    colorCalibrated = false;
    Serial.println(F("Aviso: colores sin calibrar (usa el modo 5)."));
  }
}

void saveColorReferences() {
  EEPROM.put(EEPROM_COLORS_ADDR, colorRef);
  EEPROM.write(EEPROM_MAGIC_ADDR, EEPROM_MAGIC);
  colorCalibrated = true;
}

// Lee un sensor (0 = piso, 1 = pelota) y devuelve r, g, b normalizados y el brillo.
void readColorFeatures(uint8_t sensor, float out[4]) {
  uint16_t r, g, b, c;
  tcaSelect(sensor == 0 ? TCA_CH_FLOOR : TCA_CH_BALL);
  if (sensor == 0) colorFloor.getRawData(&r, &g, &b, &c);
  else             colorBall.getRawData(&r, &g, &b, &c);
  float sum = (float)r + g + b;
  if (sum < 1) sum = 1;
  out[0] = r / sum; out[1] = g / sum; out[2] = b / sum; out[3] = c;
}

// Vecino mas cercano: cromaticidad + brillo relativo (escala logaritmica).
uint8_t classifyFeatures(uint8_t sensor, const float f[4]) {
  float best = 1e9; uint8_t bestC = C_UNKNOWN;
  for (uint8_t c = 0; c < C_COLOR_COUNT; c++) {
    const float *ref = colorRef[sensor][c];
    float dr = f[0] - ref[0], dg = f[1] - ref[1], db = f[2] - ref[2];
    float dl = 0.08f * (log(f[3] + 1) - log(ref[3] + 1));
    float d = dr * dr + dg * dg + db * db + dl * dl;
    if (d < best) { best = d; bestC = c; }
  }
  return best < 0.02f ? bestC : (uint8_t)C_UNKNOWN;
}

uint8_t readColor(uint8_t sensor) {
  float f[4];
  readColorFeatures(sensor, f);
  return classifyFeatures(sensor, f);
}

// Color del piso confirmado con dos lecturas iguales (hasta 4 intentos)
uint8_t readFloorColor() {
  uint8_t last = readColor(0);
  for (uint8_t i = 0; i < 3; i++) {
    uint8_t now = readColor(0);
    if (now == last) return now;
    last = now;
  }
  return last;
}

uint8_t readBallColor() { return readColor(1); }

const char *colorName(uint8_t c) { return c < C_COLOR_COUNT ? COLOR_NAMES[c] : "?"; }

// ------------------------------ IMU MPU6050 ------------------------------------------
float headingDeg = 0, pitchDeg = 0, pitchRateDps = 0;
unsigned long imuLastUs = 0;
bool imuOk = false;

bool setupImu() {
  mpu.initialize();
  imuOk = mpu.testConnection();
  if (!imuOk) return false;
  Serial.println(F("Calibrando IMU: no muevas el robot..."));
  mpu.CalibrateGyro(6);    // mismo metodo que la primera version del codigo
  mpu.CalibrateAccel(6);
  imuLastUs = micros();
  imuResetHeading();
  return true;
}

void imuUpdate() {
  if (!imuOk) return;
  int16_t ax, ay, az, gx, gy, gz;
  mpu.getMotion6(&ax, &ay, &az, &gx, &gy, &gz);
  unsigned long now = micros();
  float dt = (now - imuLastUs) * 1e-6f;
  imuLastUs = now;
  if (dt <= 0 || dt > 0.2f) return;                 // primera lectura o pausa larga

  float yawRate = IMU_YAW_SIGN * gz / 131.0f;       // +-250 deg/s -> 131 LSB por deg/s
  if (fabs(yawRate) < 0.3f) yawRate = 0;            // banda muerta contra la deriva
  headingDeg += yawRate * dt;

  // Filtro complementario para la inclinacion (como en la primera version del codigo)
  pitchRateDps = IMU_PITCH_SIGN * gy / 131.0f;
  float accPitch = IMU_PITCH_SIGN * atan2(-(float)ax, sqrt((float)ay * ay + (float)az * az)) * RAD_TO_DEG;
  const float alpha = 0.98f;
  pitchDeg = alpha * (pitchDeg + pitchRateDps * dt) + (1 - alpha) * accPitch;
}

float imuHeading() { return headingDeg; }
float imuPitch() { return pitchDeg; }
float imuPitchRate() { return pitchRateDps; }
void imuResetHeading() { imuUpdate(); headingDeg = 0; }
