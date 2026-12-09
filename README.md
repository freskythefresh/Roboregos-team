# Autonomous robot · RoBorregos Candidates 2024

Arduino Mega robot that solves the three tracks and the seesaw of RoBorregos Candidates 2024 (Tec de Monterrey): color ball pickup, PD line following, a color maze mapped with BFS, and gyro-leveled seesaw balancing. Team lead.  
*Robot autónomo en Arduino Mega para Candidates 2024: pelota por color, seguidor de línea, laberinto de colores con BFS y sube y baja.*

[All projects: projects.dagm.mx](https://projects.dagm.mx) · [dagm.mx](https://dagm.mx) · Documentation below in Spanish.

---

## Robot autónomo para Candidates 2024 (RoBorregos)

Código completo de un robot autónomo para la competencia **Candidates 2024** del equipo RoBorregos
(Tecnológico de Monterrey). El robot resuelve tres pistas y un sube y baja, y cumple con las reglas de
checkpoints y *lack of progress*:

| Pista | Reto | Cómo lo resuelve |
|---|---|---|
| **A** (3 × 3 u) | Llevar la pelota azul del checkpoint verde al rojo | Barrido de 360° con ultrasónico, confirmación del color, gripper con servo, avance hasta el rojo y entrega con más del 50 % de la pelota sobre la línea (bonus) |
| **B** (5 × 4 u) | Seguir la línea negra | Sensor QTR-8A calibrado automáticamente, PD sobre la posición de la línea, cruces según el patrón del capitán, recuperación si pierde la línea |
| **C** (5 × 3 u) | Laberinto de colores | Exploración en profundidad casilla por casilla (giros por giroscopio y avances por encoders), mapa de paredes, salida inmediata de las casillas negras, conteo de amarillo, morado y rosa, regreso al color que aparece 5 veces (bonus) y camino más corto (BFS) al checkpoint rojo |
| **Sube y baja** (3 u, 22° ± 2°) | Cruzar la rampa | Rumbo fijo con giroscopio y centrado con los ultrasónicos laterales; al llegar al centro, un PD sobre la inclinación lo mantiene nivelado 5 s (bonus) |

**Lack of progress:** se activa con el botón LOP, con una `l` por Serial o solo, cuando el robot se atora (los
motores están encendidos y los encoders no avanzan). El robot se detiene, espera a que lo regresen al
último checkpoint y repite la pista desde ahí. En la pista C conserva el mapa aprendido.

## Modos

Se eligen con el botón **MODE** (el LED parpadea *n + 1* veces) o escribiendo el número en el Monitor Serie
(115200 baudios). Se arrancan con **START** o con `s`.

| # | Modo |
|---|---|
| 0 | Recorrido completo: A → B → C → sube y baja, con un checkpoint en cada pista |
| 1 | Solo la pista A |
| 2 | Solo la pista B |
| 3 | Solo la pista C |
| 4 | Solo el sube y baja |
| 5 | Calibración: colores (se guardan en la EEPROM), línea, giroscopio, encoders y prueba de giros |
| 6 | Prueba de sensores: imprime todos los sensores dos veces por segundo |

## Hardware

**Arduino Mega 2560.** El primer borrador usaba un Uno, pero al Uno no le alcanzan los pines ni la memoria
para 4 encoders, 4 ultrasónicos, el QTR-8A y el I2C.

| Componente | Conexión (ver `Candidates2024/config.h`) |
|---|---|
| 4 motores DC con 2 L298N (tracción diferencial) | PWM 4–7, dirección 22–29 |
| 4 encoders de motor | Canal A en las interrupciones 2, 3, 18 y 19; canal B en 30–33 |
| 4 HC-SR04 (frontal, izquierdo, derecho y uno dentro del gripper) | 34–41 |
| QTR-8A (8 sensores de línea) | A0–A7, emisor en 42 |
| 2 TCS34725 (uno al piso y otro a la pelota) | I2C a través de un multiplexor TCA9548A (0x70), canales 0 y 1, porque los dos tienen la misma dirección |
| MPU6050 | I2C (0x68) |
| Servo del gripper | 9 |
| LED de señal, botones MODE / START / LOP | 43, 47, 48 y 49 (los botones con `INPUT_PULLUP`) |

## Librerías (desde el Gestor de Librerías del Arduino IDE)

- `Encoder` (Paul Stoffregen)
- `QTRSensors` (Pololu, versión 4)
- `Adafruit TCS34725`
- `MPU6050` (Electronic Cats, incluye I2Cdev)
- `Servo`, `Wire` y `EEPROM` (vienen con el IDE)

## Uso

1. Abre `Candidates2024/Candidates2024.ino` en el Arduino IDE. Las demás pestañas se abren solas.
2. Elige la placa **Arduino Mega 2560** y sube el programa.
3. Ajusta las constantes marcadas con `AJUSTAR` en `config.h`:
   - las cuentas por cm (`COUNTS_PER_CM`)
   - la posición inicial de la pista C
   - el patrón de la pista B
   - los signos del IMU
4. Corre el **modo 5** una vez para calibrar los colores en la pista real y el **modo 6** para revisar los sensores.

## Estructura

```
Candidates2024/
  Candidates2024.ino  programa principal: modos, checkpoints y lack of progress
  config.h            pines, medidas de la pista, velocidades y ganancias
  Motors.ino          motores, encoders, avance recto con giroscopio, giros y detector de atasco
  Sensors.ino         ultrasónicos, QTR-8A, sensores de color (vecino más cercano) e IMU (filtro complementario)
  TrackA.ino          pista A: pelota azul
  TrackB.ino          pista B: seguidor de línea
  TrackC.ino          pista C: laberinto de colores
  Seesaw.ino          sube y baja
  Calibration.ino     modos de calibración y de prueba de sensores
docs/
  reglas_del_reto.md  reglas y notas originales del equipo
```

## Estado

El código pasa una revisión de sintaxis con `g++` usando versiones simuladas de las librerías. Todavía
**no se ha compilado con el núcleo AVR ni se ha probado en el robot**, así que las ganancias y los umbrales
(`KP_*`, `WALL_CM`, el color mínimo, etc.) se tienen que ajustar en la pista.

## Equipo

**Daniel Alejandro García Montiel:** líder del equipo. Hizo la mecánica y la construcción del robot, el
sensor de línea y el repositorio, y leyó el manual del reto para definir qué debía hacer cada parte.

## Registro de cambios

- **v1.0 (19/10/2024):** configuración inicial, reglas de cada pista y división de labores.
- **v1.1:** lectura del giroscopio con calibración de offsets y lectura del sensor de línea.
- **v2.0:** código completo, que incluye:
  - las tres pistas y el sube y baja
  - los modos de operación
  - el lack of progress manual y automático
  - la calibración de colores en la EEPROM
  - el mapa y la navegación de la pista C
  - el pinout para el Arduino Mega
