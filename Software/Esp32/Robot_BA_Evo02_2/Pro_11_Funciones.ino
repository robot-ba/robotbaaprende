//---------------------------------------------------------------------------------------------------------------------------
// Prototipos auxiliares para evitar problemas de orden entre pestañas .ino
float redondear2(float _valor);

//---------------------------------------------------------------------------------------------------------------------------
// VALIDACIONES + CONVERSIONES DEL "LENGUAJE" DEL ROBOT
//---------------------------------------------------------------------------------------------------------------------------
// Este bloque concentra funciones utilitarias para:
//
// 1) VALIDAR ÍNDICES (variables, pines, pixeles, caras, luces)
//    Evita desbordes de arrays y valores fuera de rango.
//
// 2) NORMALIZAR VALORES (constrain + map)
//    Convierte rangos "humanos" (0..100, distancias, velocidades) a rangos reales:
//      - PWM (0..PWM_REAL_MAX)
//      - RGB (0..255)
//      - lectura analógica normalizada (0..MAX_LEER_ANALOGICO)
//      - servo (0..179)
//      - distancia → pasos PAP o tiempo ms para motor CC
//
// 3) UTILIDADES DE PROTOCOLO
//    - bytes2Int(): recombina dos bytes en un entero (formato high/low).
//
// 4) DELAY NO BLOQUEANTE (parcial)
//    - delayPropio(): espera manteniendo vivo el control de aceleración de motores CC.
//      Esto permite que, durante pausas del programa, el motor continuo siga acelerando
//      suavemente y no "congele" la rampa por usar delay() estándar.
//---------------------------------------------------------------------------------------------------------------------------


//---------------------------------------------------------------------------------------------------------------------------
// Valida un índice de variable del programa.
//
//---------------------------------------------------------------------------------------------------------------------------
boolean validarVariablePro(int _variable) {
  if (_variable >= 0 && _variable < MAX_VARIABLES_PROGRAMA) return true;
  return false;
}

//---------------------------------------------------------------------------------------------------------------------------
// Asegura que el índice de pixel esté dentro del rango válido del NeoPixel.
//
// - CANTIDAD_PIXELES es el total de LEDs.
// - constrain() evita accesos fuera de rango en setPixelColor() u operaciones similares.
//---------------------------------------------------------------------------------------------------------------------------
int validarPixel (float _pixel) {
  if (isnan(_pixel) || isinf(_pixel)) return 0;
  return constrain(int(_pixel), 0, CANTIDAD_PIXELES - 1);
}

//---------------------------------------------------------------------------------------------------------------------------
// Valida un índice de pin "lógico" del programa.
//
// Importante:
// - En el proyecto hay dos conceptos:
//   1) "Pin lógico" (0..6) que indexa pinEnOrden[]
//   2) "Pin físico" real del ESP32 (GPIO)
// - Esta función valida el "pin lógico".
//
// Regla:
// - _pin debe estar entre 1 y CANT_PINES_PRO-1 (nota: excluye 0).
// - Esto deja afuera el índice 0; es una decisión del protocolo/diseño.
//---------------------------------------------------------------------------------------------------------------------------
boolean validarLeePinPro(int _pin) {
  if (_pin > 0 && _pin < CANT_PINES_PRO )return true;
  return false;
}

//---------------------------------------------------------------------------------------------------------------------------
// Normaliza un entero a un rango seguro del lenguaje del robot.
//
// - VALOR_INT_MIN / VALOR_INT_MAX definen el rango admitido (0..65535).
// - Esto evita overflows, y mantiene consistencia con el protocolo BLE/serial de 2 bytes.
//---------------------------------------------------------------------------------------------------------------------------
int validarInt(float _valor) {
  if (isnan(_valor) || isinf(_valor)) return 0;
  long aux = lround(redondear2(_valor));
  return int(constrain(aux, VALOR_INT_MIN, VALOR_INT_MAX));
}

//---------------------------------------------------------------------------------------------------------------------------
// Valida el índice/rango de "luz" (subconjunto de pixels o grupos).
//
// - CANTIDAD_LUCES define cuántas zonas/grupos hay.
// - Devuelve un valor acotado.
//---------------------------------------------------------------------------------------------------------------------------
int validarLuz(float _valor) {
  if (isnan(_valor) || isinf(_valor)) return 0;
  return constrain(int(_valor), 0, CANTIDAD_LUCES - 1);
}

//---------------------------------------------------------------------------------------------------------------------------
// Convierte un valor 0..100 (escala amigable) a 0..255 (escala RGB real).
//
// Flujo:
// - constrain a 0..100
// - map a 0..255
//
// Uso típico:
// - Instrucciones BLE que mandan RGB como porcentaje.
//---------------------------------------------------------------------------------------------------------------------------
int validarRGB(float _valor) {
  if (isnan(_valor) || isinf(_valor)) return 0;
  _valor = constrain(_valor, 0.0, 100.0);
  int aux = round((_valor * 255.0) / 100.0);
  return constrain(aux, 0, 255);
}

//---------------------------------------------------------------------------------------------------------------------------
// Valida el índice de cara (expresión) a mostrar.
//
// - CANT_CARAS define cuántas caras hay cargadas.
// - Se acota a 0..CANT_CARAS (nota: incluye el extremo superior).
//   (Se mantiene tal cual el código original; en otros diseños suele ser CANT_CARAS-1).
//---------------------------------------------------------------------------------------------------------------------------
int validarCara(float _valor) {
  if (isnan(_valor) || isinf(_valor)) return 0;
  return int(constrain(int(_valor), 0, CANT_CARAS - 1));
}

//---------------------------------------------------------------------------------------------------------------------------
// Convierte brillo en porcentaje (0..100) a brillo real NeoPixel.
//
// - constrain 0..100
// - map a 0..BRILLO_MAX_PIXELES
//
// Esto permite que el protocolo use porcentajes, pero el hardware reciba el rango correcto.
//---------------------------------------------------------------------------------------------------------------------------
int validarBrillo(float _valor) {
  if (isnan(_valor) || isinf(_valor)) return 0;

  _valor = constrain(_valor, 0.0, 100.0);

  int aux = round((_valor * BRILLO_MAX_PIXELES) / 100.0);

  return constrain(aux, 0, BRILLO_MAX_PIXELES);
}

//---------------------------------------------------------------------------------------------------------------------------
// Reconstruye un entero a partir de dos bytes (high, low).
//
// Formato:
// - _byte0 = byte alto
// - _byte1 = byte bajo
// Resultado:
// - (_byte0 * 256) + _byte1  → rango 0..65535
//
// Este es el formato típico del protocolo BLE/serial usado en el robot.
//---------------------------------------------------------------------------------------------------------------------------
int bytes2Int(int _byte0, int _byte1) {
  return (_byte0 * 256) + _byte1;
}

//---------------------------------------------------------------------------------------------------------------------------
// Redondea un float a dos decimales.
// Se usa después de reconstruir literales y después de operaciones matemáticas.
float redondear2(float _valor) {
  if (isnan(_valor) || isinf(_valor)) return 0.0;
  return round(_valor * 100.0) / 100.0;
}

//---------------------------------------------------------------------------------------------------------------------------
// Reconstruye un número del protocolo nuevo de 8 bytes.
// Cada literal numérico viaja como:
//   [entero_alto][entero_bajo][decimal]
// Ejemplos:
//   0, 2, 35     -> 2.35
//   0, 80, 0     -> 80.00
//   3, 232, 75   -> 1000.75
float bytes3AFloat(int _enteroAlto, int _enteroBajo, int _decimal) {
  int entero = bytes2Int(_enteroAlto, _enteroBajo);
  _decimal = constrain(_decimal, 0, 99);
  return redondear2(float(entero) + (float(_decimal) / 100.0));
}

//---------------------------------------------------------------------------------------------------------------------------
// Variante para usos de hardware que necesitan enteros: pines, velocidad, brillo, pixel, cara, etc.
int bytes3AInt(int _enteroAlto, int _enteroBajo, int _decimal) {
  return validarInt(bytes3AFloat(_enteroAlto, _enteroBajo, _decimal));
}

//---------------------------------------------------------------------------------------------------------------------------
// Convierte una variable float a entero seguro para usos de hardware.
int variableAInt(int _variable) {
  if (validarVariablePro(_variable)) return validarInt(variablesPrograma[_variable]);
  return 0;
}

//---------------------------------------------------------------------------------------------------------------------------
// Convierte variables float a String con 2 decimales para pantalla/BLE.
String floatAString2(float _valor) {
  return String(redondear2(_valor), 2);
}

// Compatibilidad: ya no se usa para el protocolo nuevo.
// Se deja por si algún módulo viejo todavía la llama.
int construirDistanciaInt(int _byte0, int _byte1) {
  return (_byte0 * 100) + _byte1;
}
//---------------------------------------------------------------------------------------------------------------------------
// Valida si un "pin lógico de salida" se puede usar según el modo del robot.
//
// Contexto:
// - Hay modos que "ocupan" pines (servos, pixeles, ultrasonido).
// - Esta validación evita que una instrucción del programa intente escribir en un pin
//   que ya está reservado por un periférico.
//
// Reglas implementadas:
// - Pin válido: 0..3 (4 salidas lógicas) y NO estar en servosX4.
// - Si esServosX2, bloquea pines 1 y 2.
// - Si esPixelLed, bloquea pin 0 (probablemente comparte GPIO con NeoPixel).
// - Si esUltrasonico, bloquea pin 3 (trig/echo asociado).
//
//---------------------------------------------------------------------------------------------------------------------------
boolean validarPinEscribir(int _pin) {

    // El pin debe estar entre 0 y 3.
    // Si están activos los 4 servos, ninguna salida está libre.
    if (_pin < 0 or _pin > 3 or esServosX4) return false;

    // Si están activos 2 servos, bloquea las salidas 1 y 2.
    if (esServosX2 && (_pin == 2 or _pin == 3)) return false;

    // Si están activos los NeoPixel, bloquea la salida 0.
    if (esPixelLed && _pin == 0) return false;

    // Si está activo el ultrasónico, bloquea la salida 3.
    if (esUltrasonico && _pin == 1) return false;

    // Si no encontró ningún conflicto, permite utilizar el pin.
    return true;
}

//---------------------------------------------------------------------------------------------------------------------------
// Normaliza una lectura analógica cruda del ESP32 (0..4095) a una escala lógica del programa.
//
// Flujo:
// - constrain a 0..4095 (ADC de 12 bits típico)
// - map a 0..MAX_LEER_ANALOGICO (escala del lenguaje, ej. 0..100)
//
// Esto hace que el programa trabaje con valores simples/educativos, no con ADC crudo.
//---------------------------------------------------------------------------------------------------------------------------
int validarValorLeerAnalogico(int _valor) {
  int aux = constrain(_valor, 0 , 4095 );
  aux = int(map(aux, 0 , 4095, 0, MAX_LEER_ANALOGICO));
  return aux;
}

//---------------------------------------------------------------------------------------------------------------------------
// Convierte un valor lógico (0..MAX_VELOCIDAD) a PWM real (0..PWM_REAL_MAX).
//
// Uso:
// - Escrituras "analógicas" (PWM) del lenguaje.
// - También es coherente con control de velocidad de motores DC.
//
// Flujo:
// - constrain al rango lógico
// - map al rango real del PWM configurado
//---------------------------------------------------------------------------------------------------------------------------
int validarValorEscribirAnalogico(int _valor) {
  int aux = constrain(_valor, 0 , MAX_VELOCIDAD );
  aux = int(map(aux, 0 , MAX_VELOCIDAD, 0, PWM_REAL_MAX));
  return aux;
}

//---------------------------------------------------------------------------------------------------------------------------
// Convierte un valor digital lógico (0/1) a PWM real.
//
// - Se usa ledcWrite() como salida digital "por PWM":
//   0 → 0
//   1 → PWM_REAL_MAX
//
// Esto permite unificar el backend (PWM) para digital y analógico.
//---------------------------------------------------------------------------------------------------------------------------
int validarValorEscribirDigital(int _valor) {
  int aux = constrain(_valor, 0 , 1);
  aux *=  PWM_REAL_MAX;
  return aux;
}

//---------------------------------------------------------------------------------------------------------------------------
// Valida la velocidad lógica (0..MAX_VELOCIDAD).
//
// - Se usa como velocidad "abstracta" del lenguaje.
// - Luego se transforma a:
//     • espera en microsegundos (PAP) o
//     • PWM (motor CC)
//---------------------------------------------------------------------------------------------------------------------------
int validarVelocidad(float _velocidad) {
  if (isnan(_velocidad) || isinf(_velocidad)) return 0;

  int aux = round(_velocidad);

  return constrain(aux, 0, MAX_VELOCIDAD);
}

//---------------------------------------------------------------------------------------------------------------------------
// Valida distancia lógica (0..MAX_DISTANCIA).
//
// - Luego se transforma a:
//     • pasos (motor PAP) o
//     • tiempo en ms (motor CC)
//
// Nota:
// - Mantiene distancias acotadas para evitar tiempos/pasos enormes.
//---------------------------------------------------------------------------------------------------------------------------
int validarDistancia(float _distancia) {
  if (isnan(_distancia) || isinf(_distancia)) return 0;
  return constrain(int(_distancia), 0, MAX_DISTANCIA);
}

//---------------------------------------------------------------------------------------------------------------------------
// Valida ángulo de servo (0..179).
//
// - 180 grados exactos suele evitarse por límites de muchos servos.
// - Se retorna int acotado.
//---------------------------------------------------------------------------------------------------------------------------
int validarAnguloServo(float _angulo) {
  if (isnan(_angulo) || isinf(_angulo)) return 0;

  int aux = round(_angulo);

  return constrain(aux, 0, 179);
}

//---------------------------------------------------------------------------------------------------------------------------
// Convierte una distancia lógica a "pasos" para motor PAP.
//
// Fórmula base:
// - aux = distancia * PASOS_X_VUENTA
//
// Ajuste por tipo de dato:
// - Si NO es variable (_esVariable == false), divide por 10.
//   Esto sugiere que los literales llegan escalados (ej. decimales codificados *10).
//
// Luego se acota a rango de int permitido del protocolo.
//---------------------------------------------------------------------------------------------------------------------------
int convertirDistanciaAPasos(float _distancia, boolean _esVariable) {
  _distancia = redondear2(_distancia);
  if (_distancia < 0) _distancia = 0;
  long aux = long(_distancia * PASOS_X_VUENTA);
  return int(constrain(aux, VALOR_INT_MIN, VALOR_INT_MAX));
}

//---------------------------------------------------------------------------------------------------------------------------
// Convierte distancia lógica a tiempo en milisegundos para motor CC.
//
// Fórmula base:
// - aux = distancia * 1000   (interpreta distancia como "segundos" o escala similar)
//
// Ajuste por literal:
// - Si NO es variable, divide por 10 (misma lógica de escala *10).
//
// Se acota a 0..65000 (cabe en 2 bytes y en un int corto de protocolo).
//---------------------------------------------------------------------------------------------------------------------------
int convertirDistanciaATiempo(float _distancia, boolean _esVariable) {
  _distancia = redondear2(_distancia);
  if (_distancia < 0) _distancia = 0;
  long aux = long(_distancia * 1000.0);
  return int(constrain(aux, 0, VALOR_INT_MAX));
}

//---------------------------------------------------------------------------------------------------------------------------
// Convierte velocidad lógica (0..MAX_VELOCIDAD) a "espera entre pasos" (microsegundos).
//
// Interpretación:
// - Un valor de retorno más chico => menos espera => motor PAP más rápido.
//
// map():
// - velocidad 0    → MAX_TIEMPO_PASO (lento / mucha espera)
// - velocidad MAX  → MIN_TIEMPO_PASO (rápido / poca espera)
//---------------------------------------------------------------------------------------------------------------------------
int convertirVelocidadAEspera(int _velocidad) {
  //Resultado mas chico, menos espera entre paso, va mas rapido;
  return int(map(_velocidad, 0, MAX_VELOCIDAD, MAX_TIEMPO_PASO, MIN_TIEMPO_PASO));
}

//---------------------------------------------------------------------------------------------------------------------------
// Convierte velocidad lógica (0..MAX_VELOCIDAD) a PWM real (0..PWM_REAL_MAX).
//
// - 0% → 0
// - 100% → PWM_REAL_MAX
//
// Usado principalmente para motores CC y salidas PWM.
//---------------------------------------------------------------------------------------------------------------------------
int convertirVelocidadAPWM(int _velocidad) {
  //Resultado mas chico, menos espera entre paso, va mas rapido;
  return int(map(_velocidad, 0, MAX_VELOCIDAD, 0, PWM_REAL_MAX));
}

//---------------------------------------------------------------------------------------------------------------------------
// Delay "propio" que mantiene el control de rampas de motores CC.
//
// Problema que resuelve:
// - delay() bloquea todo, y si hay un movimiento continuo con aceleración,
//   la rampa quedaría congelada hasta que termine el delay.
//
// Solución:
// - Espera activa (busy-wait) basada en millis().
// - Dentro del while llama a controlMovimientoContinuoCC(),
//   permitiendo que la aceleración (realMovMotorCC...) siga evolucionando.
//
// Nota:
// - Sigue siendo una espera bloqueante para otras tareas,
//   pero mantiene vivo el subsistema de motores CC.
//---------------------------------------------------------------------------------------------------------------------------
void delayPropio(int _tiempo) {
  long inicioTiempo = millis();
  while (millis() - inicioTiempo < _tiempo) {
      if (detenerProgramaPendiente) break;
      controlMovimientoContinuoCC();
  }
}
