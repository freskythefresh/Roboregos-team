// =====================================================================================
//  Candidates2024.ino  -  Programa principal
//  Robot autonomo para la competencia "Candidates 2024" del equipo RoBorregos.
//
//  Modos (boton MODE o un numero por Serial a 115200):
//    0 Recorrido completo  A -> B -> C -> sube y baja (con checkpoints)
//    1 Pista A   (pelota azul)
//    2 Pista B   (seguidor de linea)
//    3 Pista C   (laberinto de colores)
//    4 Sube y baja
//    5 Calibracion
//    6 Prueba de sensores
//  START (boton o 's' por Serial) arranca el modo. LOP (boton o 'l') pide
//  "lack of progress": el robot se detiene, se reposiciona en el ultimo checkpoint
//  y al presionar START repite la pista desde ahi.
// =====================================================================================
#include "config.h"
#include <Wire.h>
#include <EEPROM.h>
#include <Servo.h>
#include <Encoder.h>
#include <QTRSensors.h>
#include <Adafruit_TCS34725.h>
#include <MPU6050.h>

// ------------------------------ Objetos globales -------------------------------------
Encoder encFL(ENC_FL_A, ENC_FL_B);
Encoder encRL(ENC_RL_A, ENC_RL_B);
Encoder encFR(ENC_FR_A, ENC_FR_B);
Encoder encRR(ENC_RR_A, ENC_RR_B);

QTRSensors qtr;
uint16_t qtrValues[QTR_COUNT];

Adafruit_TCS34725 colorFloor(TCS34725_INTEGRATIONTIME_24MS, TCS34725_GAIN_4X);
Adafruit_TCS34725 colorBall(TCS34725_INTEGRATIONTIME_24MS, TCS34725_GAIN_4X);

MPU6050 mpu;
Servo gripper;

// ------------------------------ Estado global ----------------------------------------
Mode currentMode = MODE_FULL_RUN;
volatile bool lopRequested = false;     // lo levanta el boton LOP o el detector de atasco
const char *lopReason = "";
uint8_t fullRunStage = 0;               // checkpoint alcanzado en el recorrido completo

const char *MODE_NAMES[MODE_COUNT] = {
  "RECORRIDO COMPLETO", "PISTA A", "PISTA B", "PISTA C", "SUBE Y BAJA", "CALIBRACION", "PRUEBA DE SENSORES"
};

// =====================================================================================
void setup() {
  Serial.begin(115200);
  pinMode(BTN_MODE_PIN, INPUT_PULLUP);
  pinMode(BTN_START_PIN, INPUT_PULLUP);
  pinMode(BTN_LOP_PIN, INPUT_PULLUP);
  pinMode(LED_SIGNAL_PIN, OUTPUT);
  pinMode(LED_BUILTIN_PIN, OUTPUT);

  Wire.begin();
  Wire.setClock(400000);

  setupMotors();
  setupUltrasonics();
  setupLineSensor();
  bool colorsOk = setupColorSensors();
  bool imuStatus = setupImu();
  gripperOpen();

  Serial.println(F("\n=== Candidates 2024 - RoBorregos ==="));
  Serial.print(F("Sensores de color: ")); Serial.println(colorsOk ? F("OK") : F("FALLA"));
  Serial.print(F("IMU MPU6050:       ")); Serial.println(imuStatus ? F("OK") : F("FALLA"));
  printMenu();
}

void loop() {
  Mode chosen = selectMode();      // espera MODE / numero y luego START
  lopRequested = false;
  runMode(chosen);
  stopMotors();
  Serial.println(F("\nListo. Elige otro modo."));
  printMenu();
}

// =====================================================================================
//  Seleccion de modo
// =====================================================================================
void printMenu() {
  Serial.println(F("\nModos: 0 completo | 1 pista A | 2 pista B | 3 pista C | 4 sube y baja | 5 calibracion | 6 sensores"));
  Serial.print(F("Modo actual: ")); Serial.print(currentMode); Serial.print(' ');
  Serial.println(MODE_NAMES[currentMode]);
  Serial.println(F("MODE o numero para cambiar, START o 's' para arrancar."));
}

Mode selectMode() {
  blinkMode(currentMode);
  while (true) {
    if (buttonPressed(BTN_MODE_PIN)) {
      currentMode = (Mode)((currentMode + 1) % MODE_COUNT);
      printMenu();
      blinkMode(currentMode);
    }
    if (Serial.available()) {
      char c = Serial.read();
      if (c >= '0' && c < '0' + MODE_COUNT) { currentMode = (Mode)(c - '0'); printMenu(); blinkMode(currentMode); }
      if (c == 's' || c == 'S') break;
    }
    if (buttonPressed(BTN_START_PIN)) break;
  }
  Serial.print(F(">>> Arrancando: ")); Serial.println(MODE_NAMES[currentMode]);
  delay(500);   // tiempo para retirar la mano
  return currentMode;
}

// El LED parpadea tantas veces como el numero del modo (+1), para elegirlo sin computadora.
void blinkMode(Mode m) {
  for (uint8_t i = 0; i <= m; i++) {
    digitalWrite(LED_SIGNAL_PIN, HIGH); delay(150);
    digitalWrite(LED_SIGNAL_PIN, LOW);  delay(150);
  }
}

bool buttonPressed(uint8_t pin) {
  if (digitalRead(pin) == LOW) {
    delay(25);
    if (digitalRead(pin) == LOW) {
      while (digitalRead(pin) == LOW) {}
      return true;
    }
  }
  return false;
}

// =====================================================================================
//  Ejecucion de modos y manejo de "lack of progress"
// =====================================================================================
RunResult runTrack(Mode track) {
  imuResetHeading();
  switch (track) {
    case MODE_TRACK_A: return runTrackA();
    case MODE_TRACK_B: return runTrackB();
    case MODE_TRACK_C: return runTrackC();
    case MODE_SEESAW:  return runSeesaw();
    default: return RUN_FAILED;
  }
}

// Repite la pista desde su checkpoint cada vez que hay lack of progress.
RunResult runWithRecovery(Mode track) {
  while (true) {
    RunResult r = runTrack(track);
    stopMotors();
    if (r != RUN_LACK_OF_PROGRESS) return r;
    if (!waitForRepositioning()) return RUN_FAILED;
  }
}

void runMode(Mode m) {
  switch (m) {
    case MODE_TRACK_A: case MODE_TRACK_B: case MODE_TRACK_C: case MODE_SEESAW:
      reportResult(m, runWithRecovery(m));
      break;
    case MODE_FULL_RUN: {
      const Mode order[] = { MODE_TRACK_A, MODE_TRACK_B, MODE_TRACK_C, MODE_SEESAW };
      for (fullRunStage = 0; fullRunStage < 4; fullRunStage++) {
        Mode t = order[fullRunStage];
        Serial.print(F("\n--- Checkpoint ")); Serial.print(fullRunStage);
        Serial.print(F(": ")); Serial.println(MODE_NAMES[t]);
        RunResult r = runWithRecovery(t);
        reportResult(t, r);
        if (r == RUN_FAILED) return;
        if (fullRunStage < 3) {
          Serial.println(F("Coloca el robot en el inicio de la siguiente pista y presiona START."));
          waitForStart();
        }
      }
      break;
    }
    case MODE_CALIBRATE:   runCalibration(); break;
    case MODE_SENSOR_TEST: runSensorTest();  break;
    default: break;
  }
}

void reportResult(Mode m, RunResult r) {
  Serial.print(MODE_NAMES[m]); Serial.print(F(": "));
  Serial.println(r == RUN_OK ? F("COMPLETADA") : (r == RUN_FAILED ? F("FALLO") : F("LACK OF PROGRESS")));
}

// Llamada desde todas las rutinas de movimiento. Devuelve true si hay que abortar.
bool checkAbort() {
  if (digitalRead(BTN_LOP_PIN) == LOW) requestLackOfProgress("boton LOP");
  if (Serial.available() && (Serial.peek() == 'l' || Serial.peek() == 'L')) {
    Serial.read();
    requestLackOfProgress("Serial");
  }
  return lopRequested;
}

void requestLackOfProgress(const char *why) {
  if (!lopRequested) {
    lopRequested = true;
    lopReason = why;
    stopMotors();
  }
}

// Espera a que el equipo regrese el robot al ultimo checkpoint.
bool waitForRepositioning() {
  stopMotors();
  gripperOpen();
  Serial.print(F("\n!!! LACK OF PROGRESS (")); Serial.print(lopReason);
  Serial.println(F("). Regresa el robot al ultimo checkpoint y presiona START. 'q' cancela."));
  while (digitalRead(BTN_LOP_PIN) == LOW) {}   // soltar el boton
  unsigned long t = 0;
  while (true) {
    if (millis() - t > 100) { t = millis(); digitalWrite(LED_SIGNAL_PIN, !digitalRead(LED_SIGNAL_PIN)); }
    if (buttonPressed(BTN_START_PIN)) break;
    if (Serial.available()) {
      char c = Serial.read();
      if (c == 's' || c == 'S') break;
      if (c == 'q' || c == 'Q') { digitalWrite(LED_SIGNAL_PIN, LOW); return false; }
    }
  }
  digitalWrite(LED_SIGNAL_PIN, LOW);
  lopRequested = false;
  delay(500);
  return true;
}

void waitForStart() {
  while (true) {
    if (buttonPressed(BTN_START_PIN)) break;
    if (Serial.available()) { char c = Serial.read(); if (c == 's' || c == 'S') break; }
  }
  delay(500);
}
