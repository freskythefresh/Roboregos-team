// =====================================================================================
//  Calibration.ino  -  Modo 5 (calibracion) y modo 6 (prueba de sensores)
//  Se maneja por el Monitor Serie a 115200 baudios.
// =====================================================================================

char waitKey() {
  while (!Serial.available()) {}
  char c = Serial.read();
  while (Serial.available() && (Serial.peek() == '\n' || Serial.peek() == '\r')) Serial.read();
  return c;
}

// Promedia 10 lecturas de un sensor de color sobre la muestra
void sampleColor(uint8_t sensor, float out[4]) {
  float acc[4] = { 0, 0, 0, 0 }, f[4];
  for (uint8_t i = 0; i < 10; i++) {
    readColorFeatures(sensor, f);
    for (uint8_t k = 0; k < 4; k++) acc[k] += f[k];
  }
  for (uint8_t k = 0; k < 4; k++) out[k] = acc[k] / 10.0f;
}

void calibrateColors() {
  for (uint8_t s = 0; s < 2; s++) {
    Serial.println(s == 0 ? F("\n--- Sensor de PISO ---") : F("\n--- Sensor de la PELOTA (gripper) ---"));
    for (uint8_t c = 0; c < C_COLOR_COUNT; c++) {
      Serial.print(F("Pon el color ")); Serial.print(colorName(c));
      Serial.println(F(" bajo el sensor y escribe 'y' (o 'n' para saltarlo)"));
      if (waitKey() != 'y') continue;
      sampleColor(s, colorRef[s][c]);
      Serial.print(F("  r=")); Serial.print(colorRef[s][c][0], 3);
      Serial.print(F(" g=")); Serial.print(colorRef[s][c][1], 3);
      Serial.print(F(" b=")); Serial.print(colorRef[s][c][2], 3);
      Serial.print(F(" brillo=")); Serial.println(colorRef[s][c][3], 0);
    }
  }
  saveColorReferences();
  Serial.println(F("Colores guardados en la EEPROM."));
}

void calibrateEncoders() {
  Serial.println(F("Empuja el robot a mano exactamente 100 cm en linea recta y escribe 'y'."));
  resetEncoders();
  waitKey();
  long counts = encoderCounts();
  Serial.print(F("Cuentas: ")); Serial.println(counts);
  Serial.print(F("Pon en config.h: COUNTS_PER_CM = ")); Serial.println(counts / 100.0f, 2);
}

void testTurns() {
  Serial.println(F("Prueba de giros: 4 x 90 grados a la izquierda y 4 a la derecha"));
  imuResetHeading();
  for (uint8_t i = 0; i < 4; i++) { if (!turnBy(90)) return; delay(300); }
  for (uint8_t i = 0; i < 4; i++) { if (!turnBy(-90)) return; delay(300); }
  Serial.print(F("Rumbo final (deberia ser ~0): ")); Serial.println(imuHeading());
}

void runCalibration() {
  while (true) {
    Serial.println(F("\nCALIBRACION: c colores | l linea | g giroscopio | e encoders | t giros | x salir"));
    char k = waitKey();
    lopRequested = false;
    if (k == 'c') calibrateColors();
    else if (k == 'l') {
      Serial.println(F("Pon el robot sobre la linea negra..."));
      delay(1000);
      calibrateLineSensor();
      for (uint8_t i = 0; i < QTR_COUNT; i++) {
        Serial.print(i); Serial.print(F(": min ")); Serial.print(qtr.calibrationOn.minimum[i]);
        Serial.print(F(" max ")); Serial.println(qtr.calibrationOn.maximum[i]);
      }
    }
    else if (k == 'g') { Serial.println(setupImu() ? F("IMU calibrada") : F("IMU no responde")); }
    else if (k == 'e') calibrateEncoders();
    else if (k == 't') testTurns();
    else if (k == 'x') return;
  }
}

// Modo 6: imprime todos los sensores dos veces por segundo hasta recibir 'x'
void runSensorTest() {
  Serial.println(F("PRUEBA DE SENSORES ('x' para salir)"));
  imuResetHeading();
  resetEncoders();
  unsigned long last = 0;
  while (true) {
    imuUpdate();
    if (Serial.available() && Serial.read() == 'x') return;
    if (millis() - last < 500) continue;
    last = millis();
    uint16_t pos = readLinePosition();
    Serial.print(F("US F/L/R/pelota: "));
    Serial.print(frontCm(), 0); Serial.print('/'); Serial.print(leftCm(), 0); Serial.print('/');
    Serial.print(rightCm(), 0); Serial.print('/'); Serial.print(ballCm(), 0);
    Serial.print(F(" | linea ")); Serial.print(pos); Serial.print(F(" (")); Serial.print(lineSensorsOnBlack()); Serial.print(F(" negros)"));
    Serial.print(F(" | piso ")); Serial.print(colorName(readColor(0)));
    Serial.print(F(" | pelota ")); Serial.print(colorName(readColor(1)));
    Serial.print(F(" | rumbo ")); Serial.print(imuHeading(), 1);
    Serial.print(F(" incl ")); Serial.print(imuPitch(), 1);
    Serial.print(F(" | enc I/D ")); Serial.print(encoderLeft()); Serial.print('/'); Serial.println(encoderRight());
  }
}
