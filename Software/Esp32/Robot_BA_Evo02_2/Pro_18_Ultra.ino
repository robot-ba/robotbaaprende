//===============================================================================================
//  SENSOR ULTRASÓNICO (TRIG / ECHO)
//===============================================================================================
// Este bloque implementa la lectura de distancia usando un sensor ultrasónico clásico
// (por ejemplo HC-SR04 o equivalente).
//
// Concepto de funcionamiento:
// - Se genera un pulso corto en el pin TRIG.
// - El sensor emite un tren ultrasónico.
// - El pin ECHO permanece en HIGH durante el tiempo que tarda el eco en volver.
// - Ese tiempo se convierte a distancia.
//
// Suposiciones de hardware:
// - PIN_TRIG está conectado al pin TRIG del sensor.
// - PIN_ECHO está conectado al pin ECHO del sensor.
// - El sensor opera con la misma referencia de masa que el ESP32.
// - `esUltrasonico` indica que este modo está activo (configuración de pines previa).
//
// Nota importante:
// - `pulseIn()` es una función BLOQUEANTE: mientras espera el pulso, el programa no
//   ejecuta otras tareas.
//===============================================================================================

void leerUltrasonico(int _variable) {
  //---------------------------------------------------------------------------------------------
  // Lee la distancia medida por el sensor ultrasónico y la guarda en una variable del programa.
  //
  // Flujo:
  // 1) Verifica que el modo ultrasónico esté activo.
  // 2) Verifica que el índice de variable sea válido.
  // 3) Genera el pulso TRIG según el protocolo del sensor.
  // 4) Mide el ancho del pulso en ECHO usando pulseIn().
  // 5) Convierte el tiempo a distancia.
  // 6) Limita la distancia a un rango válido y guarda el resultado.
  //---------------------------------------------------------------------------------------------
  if (esUltrasonico) {
    if (validarVariablePro(_variable)) {

      //-----------------------------------------------------------------------------------------
      // Secuencia de disparo TRIG:
      // - LOW corto para estabilizar
      // - HIGH durante 10 µs para iniciar la medición
      // - LOW para finalizar el disparo
      //-----------------------------------------------------------------------------------------
      digitalWrite(PIN_TRIG, LOW);
      delayMicroseconds(2);
      digitalWrite(PIN_TRIG, HIGH);
      delayMicroseconds(10);
      digitalWrite(PIN_TRIG, LOW);
      
      //-----------------------------------------------------------------------------------------
      // pulseIn mide cuánto tiempo permanece en HIGH el pin ECHO.
      // El valor devuelto está en microsegundos.
      //-----------------------------------------------------------------------------------------
      float duracion  = pulseIn(PIN_ECHO, HIGH,30000);
      
      //-----------------------------------------------------------------------------------------
      // Conversión tiempo -> distancia:
      // - El factor 0.017 corresponde aproximadamente a:
      //     velocidad del sonido (343 m/s) / 2
      //     => ~0.017 cm por microsegundo
      // - El /2 se debe a que el sonido va y vuelve (ida y vuelta).
      //-----------------------------------------------------------------------------------------
      int distancia = int(0.017 * duracion);
      //Serial.print("distancia: ");
      //Serial.println(distancia);
      
      // Limita la distancia máxima para evitar valores absurdos o ruido
      distancia = constrain(distancia, 0 , DIST_MAX_ULTRA);
      
      // Si pulseIn devolvió 0 (timeout o error), se fuerza a distancia máxima
      if (distancia == 0) distancia = DIST_MAX_ULTRA;
      
      // Guarda el resultado en la variable del programa
      variablesPrograma[_variable] = distancia;
    }
  }
}
//----------------------------------------------------------------------

void setupUltrasonico() {
  //---------------------------------------------------------------------------------------------
  // Configuración inicial de pines del sensor ultrasónico.
  // Debe llamarse cuando el sistema entra en modo ultrasónico.
  //
  // - PIN_TRIG: salida (controlado por el ESP32).
  // - PIN_ECHO: entrada (controlado por el sensor).
  //---------------------------------------------------------------------------------------------
  pinMode(PIN_TRIG , OUTPUT);
  pinMode(PIN_ECHO , INPUT);
}
