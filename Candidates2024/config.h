// =====================================================================================
//  config.h  -  Pines, dimensiones de la pista y constantes de ajuste
//  Robot autonomo para "Candidates 2024" (RoBorregos)
//  Placa: Arduino Mega 2560 (el Uno no tiene pines ni memoria suficientes)
// =====================================================================================
#pragma once
#include <Arduino.h>

// ------------------------------ Motores (2x L298N, traccion diferencial) ------------
// Lado izquierdo: delantero (FL) y trasero (RL); lado derecho: FR y RR.
// Cada motor: un pin PWM (EN) y dos pines de direccion (IN1, IN2).
#define M_FL_PWM 4
#define M_FL_IN1 22
#define M_FL_IN2 23
#define M_RL_PWM 5
#define M_RL_IN1 24
#define M_RL_IN2 25
#define M_FR_PWM 6
#define M_FR_IN1 26
#define M_FR_IN2 27
#define M_RR_PWM 7
#define M_RR_IN1 28
#define M_RR_IN2 29

// ------------------------------ Encoders de los motores ------------------------------
// El canal A va a un pin con interrupcion (2, 3, 18, 19 en el Mega).
// 20 y 21 quedan libres para I2C.
#define ENC_FL_A 2
#define ENC_FL_B 30
#define ENC_RL_A 3
#define ENC_RL_B 31
#define ENC_FR_A 18
#define ENC_FR_B 32
#define ENC_RR_A 19
#define ENC_RR_B 33

// ------------------------------ Ultrasonicos HC-SR04 ---------------------------------
#define US_FRONT_TRIG 34
#define US_FRONT_ECHO 35
#define US_LEFT_TRIG  36
#define US_LEFT_ECHO  37
#define US_RIGHT_TRIG 38
#define US_RIGHT_ECHO 39
#define US_BALL_TRIG  40   // ultrasonico bajo, dentro del gripper (detecta la pelota)
#define US_BALL_ECHO  41

// ------------------------------ Sensor de linea QTR-8A -------------------------------
#define QTR_COUNT 8
#define QTR_EMITTER_PIN 42
// Pines analogicos A0..A7 (se definen en Sensors.ino). El sensor 0 (A0) va del lado
// IZQUIERDO; si va del derecho, invierte el signo de LINE_KP y LINE_KD.

// ------------------------------ I2C ---------------------------------------------------
// Los dos TCS34725 tienen la misma direccion (0x29), asi que van detras de un
// multiplexor TCA9548A. El MPU6050 va directo al bus (0x68).
#define TCA_ADDR 0x70
#define TCA_CH_FLOOR 0     // sensor de color que mira al piso (casillas, checkpoints)
#define TCA_CH_BALL  1     // sensor de color frontal, dentro del gripper (pelota)

// ------------------------------ Actuadores e interfaz --------------------------------
#define GRIPPER_SERVO_PIN 9
#define GRIPPER_OPEN_DEG  20
#define GRIPPER_CLOSED_DEG 95
#define LED_SIGNAL_PIN 43      // LED para el bonus de la pista C y para los modos
#define LED_BUILTIN_PIN 13
#define BTN_MODE_PIN  47       // cambia de modo (INPUT_PULLUP, activo en LOW)
#define BTN_START_PIN 48       // arranca el modo elegido
#define BTN_LOP_PIN   49       // "lack of progress" pedido por el capitan

// ------------------------------ Geometria del robot ----------------------------------
// AJUSTAR: cuentas de encoder por centimetro recorrido. Se mide en el modo de
// calibracion: el robot avanza 100 cm y se divide entre las cuentas leidas.
const float COUNTS_PER_CM = 22.0f;
const float FLOOR_SENSOR_TO_AXLE_CM = 6.0f;  // sensor de piso por delante del eje
const float GRIPPER_TO_FLOOR_SENSOR_CM = 8.0f;  // pelota por delante del sensor de piso

// ------------------------------ Pista ------------------------------------------------
const float TILE_CM = 30.0f;          // cada unidad mide 30 x 30 cm
const uint8_t TRACK_C_COLS = 5;       // pista C: 5 x 3 unidades
const uint8_t TRACK_C_ROWS = 3;
const float WALL_CM = 20.0f;          // hay pared si el ultrasonico mide menos que esto
const float BALL_DIAMETER_CM = 7.5f;

// AJUSTAR: posicion y rumbo inicial en la pista C (columna, fila, rumbo 0=N 1=E 2=S 3=O)
const uint8_t TRACK_C_START_X = 0;
const uint8_t TRACK_C_START_Y = 1;
const uint8_t TRACK_C_START_H = 1;

// AJUSTAR: patron de la pista B que elige el capitan.
// En cada cruce el robot toma la accion siguiente: 'L' izquierda, 'R' derecha, 'S' recto.
const char TRACK_B_PATTERN[] = "SLRS";

// ------------------------------ Velocidades y control --------------------------------
const int SPEED_CRUISE = 150;      // PWM 0..255
const int SPEED_SLOW   = 95;
const int SPEED_TURN   = 120;
const int SPEED_MIN    = 70;       // por debajo de esto los motores no se mueven
const float KP_HEADING = 4.0f;     // PWM por grado de error de rumbo al avanzar recto
const float KP_TURN    = 3.0f;     // PWM por grado de error en los giros
const float LINE_KP = 0.08f;       // seguidor de linea (error en 0..3500)
const float LINE_KD = 0.9f;
const float SEESAW_KP = 9.0f;      // equilibrio en el sube y baja (PWM por grado)
const float SEESAW_KD = 1.2f;      // (PWM por grado/s)
const float SEESAW_CLIMB_DEG = 8.0f;   // inclinacion a partir de la cual "ya subio"
const float SEESAW_LEVEL_DEG = 2.0f;   // se considera nivelado por debajo de esto
const unsigned long SEESAW_BONUS_MS = 5000;

// AJUSTAR segun como quede montado el MPU6050 (1 o -1). Comprobar en el modo 6:
// girar el robot a la izquierda debe aumentar el rumbo; subir de frente, la inclinacion.
const float IMU_YAW_SIGN = 1.0f;
const float IMU_PITCH_SIGN = 1.0f;

// ------------------------------ Lack of progress -------------------------------------
const unsigned long STUCK_MS = 2500;   // sin avance de encoders con motores encendidos
const long STUCK_MIN_COUNTS = 15;

// ------------------------------ Tipos compartidos ------------------------------------
enum Mode : uint8_t {
  MODE_FULL_RUN = 0,   // A -> B -> C -> sube y baja, con checkpoints
  MODE_TRACK_A,
  MODE_TRACK_B,
  MODE_TRACK_C,
  MODE_SEESAW,
  MODE_CALIBRATE,      // calibracion de colores, linea, giroscopio y encoders
  MODE_SENSOR_TEST,    // imprime todos los sensores por Serial
  MODE_COUNT
};

enum FloorColor : uint8_t {
  C_WHITE = 0, C_BLACK, C_RED, C_GREEN, C_BLUE, C_YELLOW, C_PURPLE, C_PINK, C_COLOR_COUNT,
  C_UNKNOWN = 255
};

enum RunResult : uint8_t { RUN_OK, RUN_LACK_OF_PROGRESS, RUN_FAILED };

// ------------------------------ Variables compartidas entre pestanas -----------------
// (el IDE une los .ino en orden alfabetico; asi todas las pestanas las conocen)
extern float colorRef[2][C_COLOR_COUNT][4];
extern bool colorCalibrated;
extern volatile bool lopRequested;

// Prototipos de las funciones que reciben otra funcion como parametro (el IDE de
// Arduino a veces no los genera bien por si solo)
int driveUntil(bool (*cond)(), int speed, float maxCm);
int driveOnRamp(float target, int speed, bool (*cond)(float), unsigned long timeoutMs);
int goToNearest(bool (*target)(uint8_t, uint8_t));
