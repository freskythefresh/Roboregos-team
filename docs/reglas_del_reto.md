# Reglas del reto (notas originales del equipo)

## Calibration Phase crossvalidation

Calibrar sensores y componentes principales (no mover el robot):
- Sensor de color: calibrar para detectar correctamente el azul (pelota en Pista A), y los colores amarillo, morado, rosa y negro en Pista C.
- Sensores infrarrojos: ajustar para detectar la línea negra en Pista B.
- Sensores ultrasónicos: calibrar para evitar obstáculos y paredes en Pista C y rampa del sube y baja.
- Giroscopio: calibrar para detectar inclinación en la rampa.
- Motores y encoders: asegurar que los motores tengan la velocidad correcta y que los encoders garanticen precisión.
Verificar la posición inicial del robot en cada pista.

## Track A

Tamaño de la pista: 3 x 3 unidades (90 x 90 cm).
Colores involucrados:

   Pelota azul (7.5 cm de diámetro).
   Checkpoint verde (inicio) y rojo (final).

Componentes clave:

  Sensor de color: Detectar la pelota azul.
   Sensores ultrasónicos: Aproximarse sin colisionar.
   Motores con encoders: Controlar movimiento preciso.
   Encoders rotativos: Redundancia en los movimientos.

Limitaciones:

   Tamaño de la pelota: 7.5 cm de diámetro.
   Tamaño de la pista: 3 x 3 unidades (90 x 90 cm).

START Track A
Detectar la pelota azul usando el sensor de color.
Usar sensores ultrasónicos para medir la distancia y acercarse a la pelota.
Activar el gripper para agarrar la pelota.
Usar encoders para controlar el movimiento mientras transportas la pelota al final (checkpoint rojo).
BONUS: Asegurarse de que al menos el 50% de la pelota cruce la línea roja para obtener puntos extra.
END Track A

## Track B

Tamaño de la pista: 5 x 4 unidades (150 x 120 cm).
Colores involucrados:

   Línea negra sobre fondo blanco.

Componentes clave:

   Sensores infrarrojos: Seguir la línea negra.
   Encoders en motores: Controlar la velocidad y correcciones.

Limitaciones:

   Tamaño de la pista: 5 x 4 unidades (150 x 120 cm).
   Color de seguimiento: Línea negra.

START Track B
Usar los sensores infrarrojos para detectar la línea negra.
Corregir el trayecto del robot si los sensores indican que la línea está desviándose.
Usar los encoders para garantizar que el robot siga la línea sin sobresaltos.
Maximizar los puntos siguiendo el patrón seleccionado por el capitán.
END Track B

## Track C

Tamaño de la pista: 5 x 3 unidades (150 x 90 cm).
Colores involucrados:

   Amarillo, morado, rosa: Detectar estos colores correctamente para sumar puntos.
   Negro: Evitar las casillas negras (dead ends).
   Checkpoint azul (inicio) y rojo (final).

Componentes clave:

   Sensor de color: Detectar colores.
   Sensores ultrasónicos: Evitar colisiones con paredes.
   Encoders rotativos: Para movimientos precisos.
  Giroscopio: Para asegurar que el robot no se desoriente en los giros.

Limitaciones:

  Tamaño de la pista: 5 x 3 unidades (150 x 90 cm).
  Colores involucrados: Amarillo, morado, rosa, negro.

START Track C
Detectar colores usando el sensor de color:
   - Amarillo, morado, rosa para sumar puntos.
   - Evitar entrar en casillas negras (dead end).
Usar sensores ultrasónicos para evitar paredes y obstáculos.
BONUS: Contar la cantidad de casillas de cada color y detectar cuál aparece 5 veces.
Regresar a una casilla de ese color y señalizar con un LED o movimiento para el bonus.
END Track C

## Seesaw Challenge

Tamaño del sube y baja: 3 unidades de largo (90 cm).
Inclinación: Máxima de 22° ± 2°.
Colores involucrados:

   Checkpoint verde antes de la rampa.

Componentes clave:

   Giroscopio de 3 ejes: Detectar la inclinación del robot.
   Sensores ultrasónicos: Evitar las paredes laterales de la rampa.
   Encoders rotativos: Controlar la velocidad al subir la rampa.

Limitaciones:

   Tamaño del sube y baja: 3 unidades de largo (90 cm).
   Inclinación máxima: 22° ± 2°.

START Seesaw Challenge
Usar sensores ultrasónicos para medir la distancia y evitar las paredes de la rampa.
Usar el giroscopio para medir la inclinación y ajustar la velocidad de los motores para evitar volcarse.
Controlar la subida usando los encoders para mantener la estabilidad.
BONUS: Mantener el equilibrio en el centro de la rampa durante 5 segundos sin tocar el suelo con ninguno de los extremos.
END Seesaw Challenge

## Lack of progress

Definir una función para gestionar el lack of progress:
- Si el robot se queda atascado o falla en completar un reto, activar la función de "lack of progress".
- El robot debe regresar al último checkpoint alcanzado.
Reiniciar el trayecto después de reposicionar al robot en el checkpoint.

## Dimensiones y colores (del primer codigo)

Definir variables globales y parámetros clave:
- Tamaño de la pista: las unidades son de **30 x 30 cm**.
- Pista A: 3 x 3 unidades (90 x 90 cm).
- Pista B: 5 x 4 unidades (150 x 120 cm).
- Pista C: 5 x 3 unidades (150 x 90 cm).
- Sube y baja: 3 unidades de largo (90 cm), inclinación máxima de 22° ± 2°.
- Tamaño de la pelota azul en Pista A: **diámetro de 7.5 cm**.

Colores a detectar:
- **Pista A:** Pelota azul.
- **Pista B:** Línea negra sobre fondo blanco.
- **Pista C:** Amarillo, morado, rosa (correctos), negro (dead end a evitar).
- Checkpoints: verde (inicio), rojo (final).
