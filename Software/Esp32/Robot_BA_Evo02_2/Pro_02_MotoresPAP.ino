///MOVIMIENTO DEFINIDOS POR DISTANCIA PAP--------------------------------------------------
///Control paso a paso para movimeintos por distancia
void controlPasosPAP(int _movDer, int _movIzq, int _distancia, int _velocidad) {
  // ---------------------------------------------------------------------------------------------------------
  // FUNCIÓN: controlPasosPAP()
  // Ejecuta un movimiento "por distancia" en motores paso a paso (PAP) para ambos lados.
  //
  // En este proyecto:
  //   - _distancia NO es distancia física directa: ya viene convertida a "cantidad de pasos"
  //     por convertirDistanciaAPasos().
  //   - _velocidad NO es RPM ni PWM: es el "tiempo entre pasos" en microsegundos (delayMicroseconds),
  //     ya calculado por convertirVelocidadAEspera(). A menor _velocidad => más rápido.
  //
  // Entradas:
  //   _movDer: dirección del motor derecho (+1 adelante / -1 atrás, según convención de tu código)
  //   _movIzq: dirección del motor izquierdo (+1 / -1)
  //   _distancia: cantidad de pasos (iteraciones) a ejecutar
  //   _velocidad: pausa microsegundos entre pasos (control de velocidad)
  //
  // Dependencias / estado global:
  //   - hayNuevoMensaje: si llega un mensaje BLE nuevo durante el movimiento, se corta el bucle.
  //     Esto es un mecanismo de "escape" para no quedar atrapado en movimientos largos.
  //   - movimientoMotorUnPasosDer/Izq(): actualizan índices de paso globales y escriben pines.
  //
  // Diseño (por qué se hace así):
  //   - Movimiento sin timers: aquí el stepping es "manual" (por CPU) con delayMicroseconds.
  //   - Permite movimientos finitos (distancia) controlados por software de forma simple.
  //
  //
  // Qué pasa si se cambia algo:
  //   - Si se elimina el if(hayNuevoMensaje)break; se pierde la capacidad de interrumpir un movimiento por BLE.
  //   - Si se mueve pararMotores() adentro del for, se apagarían bobinas en cada paso (no avanza).
  // ---------------------------------------------------------------------------------------------------------

  if (_distancia > 0 && _velocidad > 0) {           // Validación básica de parámetros (evita loops inútiles / división por cero implícita)
    //Serial.println("+++++++++++++++++++++++++++++++++++++++++++++++++");
    for (int i = 0; i < _distancia; i++) {          // Ejecuta exactamente _distancia pasos (o menos si hay corte)
      //movimientoUnPasos(_movDer, _movIzq, _velocidad); // (Histórico) versión combinada; ahora se separa por motor
      movimientoMotorUnPasosDer(_movDer);           // Da 1 paso al motor derecho en la dirección indicada
      movimientoMotorUnPasosIzq(_movIzq);           // Da 1 paso al motor izquierdo en la dirección indicada
      delayMicroseconds(_velocidad);                // Espera entre pasos: define la "velocidad" del PAP
      if (hayNuevoMensaje || detenerProgramaPendiente) break;                    // Escape: si llegó un mensaje BLE completo, cortar movimiento
    }
  }
  pararMotores();                                   // Corte final: apaga bobinas / PWM según el modo actual (PAP o CC)
}
//-----------------------------------------------------------------------------------------
void controlPasosPAPDerecho(int _movDer, int _distancia, int _velocidad) {
  // ---------------------------------------------------------------------------------------------------------
  // FUNCIÓN: controlPasosPAPDerecho()
  // Variante de controlPasosPAP() pero SOLO para el motor derecho.
  //
  // Uso típico en tu VM de instrucciones:
  //   - Cuando una instrucción opera motor individual (MOTOR_DER_*) se llama a esta rutina.
  //
  // Puntos clave:
  //   - Sigue siendo bloqueante.
  //   - También respeta hayNuevoMensaje como condición de salida.
  //   - Al final llama pararMotores(), lo cual apaga AMBOS lados (por cómo está implementado),
  //     y eso es coherente en un robot: al terminar un comando, el sistema queda en reposo.
  // ---------------------------------------------------------------------------------------------------------

  if (_distancia > 0 && _velocidad > 0) {
    for (int i = 0; i < _distancia; i++) {
      movimientoMotorUnPasosDer(_movDer);           // Un paso derecho
      delayMicroseconds(_velocidad);                // Timing del stepping
      if (hayNuevoMensaje || detenerProgramaPendiente) break;                    // Corte por evento BLE (interrupción lógica)
    }
  }
  pararMotores();                                   // Apaga salidas (bobinas). Evita que el motor quede "reteniendo" torque
}
//-----------------------------------------------------------------------------------------
void controlPasosPAPIzquierdo(int _movIzq, int _distancia, int _velocidad) {
  // ---------------------------------------------------------------------------------------------------------
  // FUNCIÓN: controlPasosPAPIzquierdo()
  // Variante de controlPasosPAP() pero SOLO para el motor izquierdo.
  // Mismas consideraciones que la versión derecha.
  // ---------------------------------------------------------------------------------------------------------

  if (_distancia > 0 && _velocidad > 0) {
    for (int i = 0; i < _distancia; i++) {
      movimientoMotorUnPasosIzq(_movIzq);           // Un paso izquierdo
      delayMicroseconds(_velocidad);                // Timing entre pasos
      if (hayNuevoMensaje || detenerProgramaPendiente) break;                    // Escape por mensaje BLE
    }
  }
  pararMotores();                                   // Apaga bobinas / salidas al terminar
}
//-----------------------------------------------------------------------------------------
///Un paso del motor Derecho
void movimientoMotorUnPasosDer(int _movDer) {

  // ---------------------------------------------------------------------------------------------------------
  // FUNCIÓN: movimientoMotorUnPasosDer()
  // Ejecuta EXACTAMENTE un paso (en realidad un "estado" de la secuencia) del motor PAP derecho.
  //
  // Cómo funciona:
  //   - indicePasoDerecho representa la fase actual (0..3) dentro de secuenciaPasos[4][4].
  //   - Se incrementa/decrementa según _movDer (+1 o -1).
  //   - Se aplica "& 3" para mantenerlo en rango 0..3 (equivalente a módulo 4, pero más rápido).
  //
  // Por qué "& 3":
  //   - Asume que hay exactamente 4 estados (0..3). Con 4 estados, x & 3 == x % 4 si x es positivo.
  //   - Con negativos: en C/C++ el comportamiento de & con negativos depende de representación (2's complement),
  //     pero en ESP32 (2's complement) funciona para este patrón de -1/+1 y mantener en 0..3.
  //     Aun así, es un punto delicado: si se cambia el tipo o el rango, podría romperse.
  //
  // contPasoDerecho:
  //   - Lleva cuenta "absoluta" de los pasos acumulados (puede ser útil para odometría simple o debug).
  //
  // secuenciaPasos:
  //   - Matriz global boolean[4][4] que define qué bobinas se energizan en cada fase.
  //   - En tu comentario original: "dos bobinas simultaneamente", esto es half-step/full-step simplificado
  //     (en realidad es full-step de 2 fases encendidas).
  //
  // Hardware:
  //   - pinMotorPAPDerecho[] es el orden de pines (IN1..IN4) hacia el driver del paso a paso.
  //   - digitalWrite escribe directamente a esos pines.
  //


  //Motor Derecho --------------------------------------------------
  indicePasoDerecho = (indicePasoDerecho + _movDer) & 3;           // Avanza/retrocede fase y mantiene 0..3
  contPasoDerecho += _movDer;                                      // Acumula conteo de pasos (puede ser negativo)

  // Aplica fase actual energizando bobinas según la tabla secuenciaPasos.
  digitalWrite(pinMotorPAPDerecho[0], secuenciaPasosDerecho[indicePasoDerecho][0]);
  digitalWrite(pinMotorPAPDerecho[1], secuenciaPasosDerecho[indicePasoDerecho][1]);
  digitalWrite(pinMotorPAPDerecho[2], secuenciaPasosDerecho[indicePasoDerecho][2]);
  digitalWrite(pinMotorPAPDerecho[3], secuenciaPasosDerecho[indicePasoDerecho][3]);

  //Serial.println(indicePasoDerecho);
}
//-----------------------------------------------------------------------------------------
///Un paso del motor Izquierdo
void movimientoMotorUnPasosIzq(int _movIzq) {

  // ---------------------------------------------------------------------------------------------------------
  // FUNCIÓN: movimientoMotorUnPasosIzq()
  // Mismo concepto que movimientoMotorUnPasosDer(), aplicado al motor izquierdo.
  //
  // Diferencias clave:
  //   - Usa indicePasoIzquierdo / contPasoIzquierdo / pinMotorPAPIzquierdo[]
  // ---------------------------------------------------------------------------------------------------------

  //Motor Izquierdo --------------------------------------------------
  indicePasoIzquierdo = (indicePasoIzquierdo + _movIzq) & 3;        // Mantiene fase 0..3 (mod 4)
  contPasoIzquierdo += _movIzq;                                     // Conteo acumulado

  digitalWrite(pinMotorPAPIzquierdo[0], secuenciaPasosIzquierdo[indicePasoIzquierdo][0]);
  digitalWrite(pinMotorPAPIzquierdo[1], secuenciaPasosIzquierdo[indicePasoIzquierdo][1]);
  digitalWrite(pinMotorPAPIzquierdo[2], secuenciaPasosIzquierdo[indicePasoIzquierdo][2]);
  digitalWrite(pinMotorPAPIzquierdo[3], secuenciaPasosIzquierdo[indicePasoIzquierdo][3]);

}
//---------------------------------------------------------------------------------------------------------------------------
//---------------------------------------------------------------------------------------------------------------------------
void apagoTimersMotores() {
  // ---------------------------------------------------------------------------------------------------------
  // FUNCIÓN: apagoTimersMotores()
  // Función de conveniencia: apaga ambos timers de stepping (modo PAP continuo por interrupciones).
  //
  // Importante:
  //   - Esto NO detiene necesariamente un movimiento PAP manual (for con delayMicroseconds),
  //     porque ese stepping no depende de timers.
  //   - Se usa como "apagado global" cuando:
  //       * se cambia de modo (PAP <-> CC)
  //       * se va a ejecutar un movimiento por distancia (manual)
  //       * se recibe un comando de parar
  // ---------------------------------------------------------------------------------------------------------
  apagoTimerMotorDerecha();
  apagoTimerMotorIzquierda();
}
//---------------------------------------------------------------------------------------------------------------------------
void apagoTimerMotorDerecha() {
  // ---------------------------------------------------------------------------------------------------------
  // FUNCIÓN: apagoTimerMotorDerecha()
  // Detiene el timer de interrupción asociado al stepping continuo del motor derecho y además:
  //   - baja todas las bobinas a LOW (motor sin torque de retención)
  //
  // Por qué también baja pines:
  //   - Si solo se deshabilita el timer, el motor podría quedar "clavado" en la última fase
  //     con bobinas energizadas (consume, calienta, retiene torque).
  //   - Bajando pines se libera el motor y se reduce consumo.
  //

  // ---------------------------------------------------------------------------------------------------------
  timerAlarmDisable(timerMotorDerecha);                             // Deshabilita la alarma del timer (no más interrupciones periódicas)
  digitalWrite(pinMotorPAPDerecho[0], LOW);                         // Apaga bobina 1
  digitalWrite(pinMotorPAPDerecho[1], LOW);                         // Apaga bobina 2
  digitalWrite(pinMotorPAPDerecho[2], LOW);                         // Apaga bobina 3
  digitalWrite(pinMotorPAPDerecho[3], LOW);                         // Apaga bobina 4
}
//---------------------------------------------------------------------------------------------------------------------------
void apagoTimerMotorIzquierda() {
  // ---------------------------------------------------------------------------------------------------------
  // FUNCIÓN: apagoTimerMotorIzquierda()
  // Equivalente al derecho, para el motor izquierdo.
  // ---------------------------------------------------------------------------------------------------------
  timerAlarmDisable(timerMotorIzquierda);
  digitalWrite(pinMotorPAPIzquierdo[0], LOW);
  digitalWrite(pinMotorPAPIzquierdo[1], LOW);
  digitalWrite(pinMotorPAPIzquierdo[2], LOW);
  digitalWrite(pinMotorPAPIzquierdo[3], LOW);
}
//---------------------------------------------------------------------------------------------------------------------
void prendoTimerMotorDerecha() {
  // ---------------------------------------------------------------------------------------------------------
  // FUNCIÓN: prendoTimerMotorDerecha()
  // Reactiva la alarma del timer derecho para stepping continuo.
  //
  // Nota:
  //   - Asume que el timer ya está configurado con timerAlarmWrite() previamente.
  //   - Si se llama sin configurar periodo, podría reusar el último periodo escrito.
  // ---------------------------------------------------------------------------------------------------------
  timerAlarmEnable(timerMotorDerecha);
}
//---------------------------------------------------------------------------------------------------------------------------
void prendoTimerMotorIzquierda() {
  // ---------------------------------------------------------------------------------------------------------
  // FUNCIÓN: prendoTimerMotorIzquierda()
  // Reactiva la alarma del timer izquierdo.
  // ---------------------------------------------------------------------------------------------------------
  timerAlarmEnable(timerMotorIzquierda);
}
//---------------------------------------------------------------------------------------------------------------------------
void iniciarTimerMotorDerecha(int _vel) {
  // ---------------------------------------------------------------------------------------------------------
  // FUNCIÓN: iniciarTimerMotorDerecha()
  // Configura el periodo de la alarma del timer derecho y lo habilita.
  //
  // _vel:
  //   - En tu sistema, _vel es "espera entre pasos" expresada en microsegundos (o ticks equivalentes),
  //     calculada desde convertirVelocidadAEspera().
  //
  // timerAlarmWrite(timer, _vel, true):
  //   - tercer parámetro "true" => autoreload: la alarma se repite periódicamente.
  //   - Esto produce stepping continuo por interrupción.
  //
  // Qué pasa si _vel es muy chico:
  //   - Interrupciones demasiado frecuentes => carga CPU alta, jitter, posible WDT/reset.
  //   - Motor puede perder pasos si se excede la dinámica mecánica.
  // ---------------------------------------------------------------------------------------------------------
  timerAlarmWrite(timerMotorDerecha, _vel, true);
  timerAlarmEnable(timerMotorDerecha);
}
void iniciarTimerMotorIzquierda(int _vel) {
  // ---------------------------------------------------------------------------------------------------------
  // FUNCIÓN: iniciarTimerMotorIzquierda()
  // Equivalente al derecho, para el timer izquierdo.
  // ---------------------------------------------------------------------------------------------------------
  timerAlarmWrite(timerMotorIzquierda, _vel, true);
  timerAlarmEnable(timerMotorIzquierda);
}
//---------------------------------------------------------------------------------------------------------------------------
void IRAM_ATTR funcTimerMotorDerecha() {
  // ---------------------------------------------------------------------------------------------------------
  // ISR: funcTimerMotorDerecha()
  // Rutina de interrupción (ISR) llamada por el timer del motor derecho.
  //
  // Puntos críticos de ISR (por qué se hace así):
  //   - IRAM_ATTR: fuerza que la función quede en IRAM (memoria interna rápida),
  //     evitando fallos si el flash está ocupado (regla típica ESP32 para ISR).
  //   - portENTER_CRITICAL_ISR / portEXIT_CRITICAL_ISR:
  //       protege la sección crítica para evitar condiciones de carrera si otra ISR o tarea toca
  //       variables compartidas (indicePasoDerecho, contPasoDerecho, etc.).
  //
  // Restricciones:
  //   - En ISR NO se debe usar Serial, ni delay, ni asignaciones pesadas, ni BLE.
  //   - Aquí se llama movimientoMotorUnPasosDer(), que usa digitalWrite().
  //     OJO: digitalWrite() es relativamente costoso; funciona, pero si subes mucho la frecuencia,
  //     el overhead puede ser alto. En tu caso, parece aceptable.
  //
  // Dependencia:
  //   - direccionContinuoDerecha es global: define si el stepping avanza o retrocede.
  // ---------------------------------------------------------------------------------------------------------
  portENTER_CRITICAL_ISR(&timerMux);
  movimientoMotorUnPasosDer(direccionContinuoDerecha);
  portEXIT_CRITICAL_ISR(&timerMux);
}
void IRAM_ATTR funcTimerMotorIzquierda() {
  // ---------------------------------------------------------------------------------------------------------
  // ISR: funcTimerMotorIzquierda()
  // Rutina equivalente para el motor izquierdo.
  // ---------------------------------------------------------------------------------------------------------
  portENTER_CRITICAL_ISR(&timerMux);
  movimientoMotorUnPasosIzq(direccionContinuoIzquierda);
  portEXIT_CRITICAL_ISR(&timerMux);
}
//----------------------------------------------------------------------------------------------------------------------------
void inicioTimerMotorPaP() {
  // ---------------------------------------------------------------------------------------------------------
  // FUNCIÓN: inicioTimerMotorPaP()
  // Inicializa la infraestructura de timers hardware del ESP32 para stepping continuo PAP.
  //
  // timerBegin(timer, prescaler, countUp):
  //   - timer 0 para motor derecho, timer 1 para motor izquierdo (dos timers independientes).
  //   - prescaler=80:
  //       En ESP32 el clock base típico del timer es 80 MHz (APB). Con prescaler 80 => tick de 1 us.
  //       Es decir: timerAlarmWrite(..., _vel, ...) se interpreta en microsegundos (aprox).
  //       Esto encaja perfecto con tu modelo de "velocidad = espera en microsegundos".
  //   - countUp=true: el contador incrementa (convención usual).
  //
  // timerAttachInterrupt(timer, isr, edge):
  //   - "true" en el tercer parámetro normalmente indica "edge" / "interrupt on alarm" según core.
  //   - Adjunta la ISR que hace un paso por interrupción.
  //
  // Nota importante:
  //   - Aquí solo se crean y se adjuntan ISR. NO se habilitan alarmas todavía.
  //     El enable real ocurre con iniciarTimerMotorDerecha/Izquierda() o prendoTimer...
  //
  // ---------------------------------------------------------------------------------------------------------
  timerMotorDerecha = timerBegin(0, 80, true);
  timerAttachInterrupt(timerMotorDerecha, &funcTimerMotorDerecha, true);

  timerMotorIzquierda = timerBegin(1, 80, true);
  timerAttachInterrupt(timerMotorIzquierda, &funcTimerMotorIzquierda, true);
}
