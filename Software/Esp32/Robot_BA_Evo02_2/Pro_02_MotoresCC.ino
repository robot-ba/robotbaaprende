///MOVIMIENTO MOTOR CONTINUO -------------------------------------------------
///Control cc para movimeintos por distancia
void controlMovContinua(int _movDer, int _movIzq, int _distancia, int _velocidad) {
  // ---------------------------------------------------------------------------------------------------------
  // FUNCIÓN: controlMovContinua()
  // Control de motores DC (CC = corriente continua) para un movimiento "por distancia-tiempo":
  //   - En este proyecto, _distancia NO son centímetros ni pasos: es TIEMPO en milisegundos (ms),
  //     ya convertido previamente por convertirDistanciaATiempo().
  //   - _velocidad ya viene convertida a PWM real (0..PWM_REAL_MAX) por convertirVelocidadAPWM().
  //
  // Entradas:
  //   _movDer: dirección motor derecho (convención: 1 = adelante, !=1 = atrás)
  //   _movIzq: dirección motor izquierdo (convención: 1 = adelante, !=1 = atrás)
  //   _distancia: duración del movimiento en ms (bloqueante)
  //   _velocidad: PWM destino (valor final objetivo)
  //
  // Diseño (por qué se hace así):
  //   - Esta rutina implementa una rampa simple de aceleración: velRealMotor sube gradualmente
  //     hasta llegar a _velocidad, evitando arranques bruscos (picos de corriente, patinaje, etc.).
  //   - Es una rutina BLOQUEANTE (usa while + delay), pensada para ejecución dentro del motor de programa
  //     (modo programa), donde se acepta "ocupar" la CPU durante ese movimiento.
  //
  // Dependencias / estado global que toca:
  //   - hayMovContinuoCCDer / hayMovContinuoCCIzq: flags que usa loop() para control NO bloqueante.
  //     Aquí se fuerzan a false para asegurar que no quede un control en paralelo.
  //   - velRealMotor, velInicial, asceleracion, esperaAsceleracion: parámetros globales de la rampa.
  //   - ledcWrite() con CANAL_MOTOR_*: asume driver puente H con 2 canales por motor (A/B).
  //
  // Suposiciones de hardware:
  //   - Motor derecho usa CANAL_MOTOR_DER_0 y CANAL_MOTOR_DER_1 como sentido.
  //     Se escribe PWM en un canal y 0 en el otro (típico de puente H: IN1/IN2 con PWM).
  //   - Idem motor izquierdo.
  //
  // ---------------------------------------------------------------------------------------------------------

  // Se deshabilita explícitamente el modo "continuo no bloqueante" para ambos motores.
  // Esto evita que controlMovimientoContinuoCC() también esté escribiendo PWM en paralelo.
  hayMovContinuoCCDer = false;
  hayMovContinuoCCIzq = false;

  // Inicializa la velocidad real aplicada con una velocidad de arranque (rampa desde velInicial).
  // Esto reduce el salto desde 0, que a veces ni siquiera vence la fricción estática del motor/robot.
  velRealMotor = velInicial ;

  // Corte preventivo: se ponen todos los PWM en 0 antes de iniciar el movimiento,
  // para arrancar desde un estado conocido (sin residuos de comandos anteriores).
  ledcWrite(CANAL_MOTOR_DER_0, 0);
  ledcWrite(CANAL_MOTOR_DER_1, 0);
  ledcWrite(CANAL_MOTOR_IZQ_0, 0);
  ledcWrite(CANAL_MOTOR_IZQ_1, 0);

  // Marca de tiempo de inicio del movimiento (referencia para el while).
  long _inicioTiempo = millis();
  // Bucle bloqueante: mantiene el movimiento hasta que transcurra _distancia ms.
  while (millis() - _inicioTiempo < _distancia) {

    // STOP BLE debe cortar una instrucción larga sin esperar a que termine su tiempo.
    if (detenerProgramaPendiente) break;

    // Rampa de aceleración:
    // si todavía no llegamos a la velocidad objetivo, subimos en incrementos fijos.
    if (velRealMotor < _velocidad) {
      velRealMotor += asceleracion;
    }

    // Si nos pasamos, saturamos al valor objetivo.
    // Esto también cubre el caso donde asceleracion hace saltar por encima del target.
    if (velRealMotor > _velocidad) {
      velRealMotor = _velocidad;
    }

    // Aplicación del sentido en el motor derecho:
    // - Si _movDer==1 => canal0 PWM, canal1 0 (adelante)
    // - Si no => canal0 0, canal1 PWM (atrás)
    if (_movDer != 1 ) {
      ledcWrite(CANAL_MOTOR_DER_0, velRealMotor);
      ledcWrite(CANAL_MOTOR_DER_1, 0);
    } else {
      ledcWrite(CANAL_MOTOR_DER_0, 0);
      ledcWrite(CANAL_MOTOR_DER_1, velRealMotor);
    }

    // Aplicación del sentido en el motor izquierdo (mismo patrón).
    if (_movIzq != 1 ) {
      ledcWrite(CANAL_MOTOR_IZQ_0, velRealMotor);
      ledcWrite(CANAL_MOTOR_IZQ_1, 0);
    } else {
      ledcWrite(CANAL_MOTOR_IZQ_0, 0);
      ledcWrite(CANAL_MOTOR_IZQ_1, velRealMotor);
    }

    // Paso de tiempo discreto de la rampa.
    // Define cada cuánto se actualiza velRealMotor (y por ende qué tan suave es la aceleración).
    // Si se baja demasiado, se actualiza muy seguido (más CPU, más cambios PWM).
    delay(esperaAsceleracion);
  }

  // Al finalizar el tiempo, dejamos velocidad real en 0 por consistencia.
  velRealMotor = 0;

  // Corte final: apaga ambos motores (ambos canales en 0).
  ledcWrite(CANAL_MOTOR_DER_0, 0);
  ledcWrite(CANAL_MOTOR_DER_1, 0);
  ledcWrite(CANAL_MOTOR_IZQ_0, 0);
  ledcWrite(CANAL_MOTOR_IZQ_1, 0);
}
//---------------------------------------------------------------------------------------------------------------------------
void controlMovContinuaDer(int _movDer,  int _distancia, int _velocidad) {
  // ---------------------------------------------------------------------------------------------------------
  // FUNCIÓN: controlMovContinuaDer()
  // Versión "por tiempo" (bloqueante) pero SOLO para el motor derecho.
  //
  // Es equivalente a controlMovContinua(), pero:
  //   - solo escribe en CANAL_MOTOR_DER_0 / CANAL_MOTOR_DER_1
  //   - ignora dirección/velocidad del izquierdo (y de hecho lo apaga al inicio)
  //
  // OJO de diseño:
  //   - Apaga también los canales del motor izquierdo al inicio y al final.
  //     Esto es intencional: asegura que el robot no tenga arrastres si el izquierdo estaba activo.
  // ---------------------------------------------------------------------------------------------------------

  // Se baja el flag de control no bloqueante del derecho para evitar interferencias.
  hayMovContinuoCCDer = false;

  // En esta versión se arranca desde 0 (no desde velInicial), a diferencia de controlMovContinua().
  // Esto cambia la respuesta del motor: arranque más suave pero puede que no venza fricción si PWM bajo.
  velRealMotor = 0;

  // Apagado preventivo total (derecho e izquierdo).
  ledcWrite(CANAL_MOTOR_DER_0, 0);
  ledcWrite(CANAL_MOTOR_DER_1, 0);
  ledcWrite(CANAL_MOTOR_IZQ_0, 0);
  ledcWrite(CANAL_MOTOR_IZQ_1, 0);

  long _inicioTiempo = millis();

  // Bucle bloqueante por tiempo.
  while (millis() - _inicioTiempo < _distancia) {

    if (detenerProgramaPendiente) break;

    // Rampa hacia el PWM objetivo.
    if (velRealMotor < _velocidad) {
      velRealMotor += asceleracion;
    }
    if (velRealMotor > _velocidad) {
      velRealMotor = _velocidad;
    }

    // Dirección motor derecho.
    if (_movDer != 1 ) {
      ledcWrite(CANAL_MOTOR_DER_0, velRealMotor);
      ledcWrite(CANAL_MOTOR_DER_1, 0);
    } else {
      ledcWrite(CANAL_MOTOR_DER_0, 0);
      ledcWrite(CANAL_MOTOR_DER_1, velRealMotor);
    }

    // Ritmo de actualización de rampa.
    delay(esperaAsceleracion);
  }

  // Fin: reset de velocidad real.
  velRealMotor = 0;

  // Apagado total (incluye motor izquierdo, por seguridad/coherencia).
  ledcWrite(CANAL_MOTOR_DER_0, 0);
  ledcWrite(CANAL_MOTOR_DER_1, 0);
  ledcWrite(CANAL_MOTOR_IZQ_0, 0);
  ledcWrite(CANAL_MOTOR_IZQ_1, 0);

}
//---------------------------------------------------------------------------------------------------------------------------
void controlMovContinuaIzq( int _movIzq, int _distancia, int _velocidad) {
  // ---------------------------------------------------------------------------------------------------------
  // FUNCIÓN: controlMovContinuaIzq()
  // Versión "por tiempo" (bloqueante) pero SOLO para el motor izquierdo.
  //
  // Similar a controlMovContinuaDer(), con una pequeña diferencia en la lógica de rampa:
  //   - usa "else if" al comparar velRealMotor > _velocidad, lo cual evita evaluar dos if seguidos.
  //     En práctica no cambia casi nada, pero es una micro-diferencia respecto a las otras funciones.
  // ---------------------------------------------------------------------------------------------------------

  // Desactiva control no bloqueante del izquierdo.
  hayMovContinuoCCIzq = false;

  // Arranque desde 0 (a diferencia de controlMovContinua() que usa velInicial).
  velRealMotor = 0;

  // Apagado preventivo total.
  ledcWrite(CANAL_MOTOR_DER_0, 0);
  ledcWrite(CANAL_MOTOR_DER_1, 0);
  ledcWrite(CANAL_MOTOR_IZQ_0, 0);
  ledcWrite(CANAL_MOTOR_IZQ_1, 0);

  long _inicioTiempo = millis();

  while (millis() - _inicioTiempo < _distancia) {

    if (detenerProgramaPendiente) break;

    // Rampa hacia objetivo:
    // - si estamos por debajo, sumamos
    // - si nos pasamos, saturamos
    if (velRealMotor < _velocidad) {
      velRealMotor += asceleracion;
    } else if (velRealMotor > _velocidad) {
      velRealMotor = _velocidad;
    }

    // Dirección motor izquierdo.
    if (_movIzq != 1 ) {
      ledcWrite(CANAL_MOTOR_IZQ_0, velRealMotor);
      ledcWrite(CANAL_MOTOR_IZQ_1, 0);
    } else {
      ledcWrite(CANAL_MOTOR_IZQ_0, 0);
      ledcWrite(CANAL_MOTOR_IZQ_1, velRealMotor);
    }

    delay(esperaAsceleracion);
  }

  velRealMotor = 0;

  // Apagado total (incluye derecho).
  ledcWrite(CANAL_MOTOR_DER_0, 0);
  ledcWrite(CANAL_MOTOR_DER_1, 0);
  ledcWrite(CANAL_MOTOR_IZQ_0, 0);
  ledcWrite(CANAL_MOTOR_IZQ_1, 0);

}
//---------------------------------------------------------------------------------------------------------------------------
//---------------------------------------------------------------------------------------------------------------------------
void controlMovimientoContinuoCC() {
  // ---------------------------------------------------------------------------------------------------------
  // FUNCIÓN: controlMovimientoContinuoCC()
  // Control NO BLOQUEANTE de motores DC en modo "movimiento continuo".
  //
  // Esta función NO hace while ni delay (solo usa millis), y por eso se llama desde loop():
  //   if (hayMovContinuoCCDer || hayMovContinuoCCIzq) controlMovimientoContinuoCC();
  //
  // Objetivo:
  //   - Ir acercando gradualmente la velocidad real aplicada (realMovMotorCCDer/Izq) a la
  //     velocidad destino (velMovMotorCCDer/Izq) con una rampa.
  //
  // Diseño (por qué se hace así):
  //   - Permite teleoperación / tiempo real sin "congelar" la CPU.
  //   - Mantiene una aceleración suave sin delays largos.
  //
  // Dependencias / estado global:
  //   - hayMovContinuoCCDer / hayMovContinuoCCIzq: habilitan cada rama.
  //   - tiempoMovMotorCCDer/Izq: marca de tiempo para controlar cada cuánto se actualiza la rampa.
  //   - direccionMovMotorCCDer/Izq: sentido actual.
  //   - velMovMotorCCDer/Izq: PWM destino.
  //   - realMovMotorCCDer/Izq: PWM actual aplicado (se incrementa hacia destino).
  //   - asceleracion, esperaAsceleracion: parámetros de rampa.
  //
  // ---------------------------------------------------------------------------------------------------------

  // -------------------- MOTOR DERECHO (NO BLOQUEANTE) --------------------
  if (hayMovContinuoCCDer) {

    // Control temporal: solo actualiza cada esperaAsceleracion ms.
    if (millis() - tiempoMovMotorCCDer > esperaAsceleracion) {
      tiempoMovMotorCCDer = millis();

      // Actualiza la velocidad real (rampa hacia arriba).
      if (realMovMotorCCDer < velMovMotorCCDer) {
        realMovMotorCCDer += asceleracion;
      }
      if (realMovMotorCCDer > velMovMotorCCDer) {
        // Saturación al destino.
        realMovMotorCCDer = velMovMotorCCDer;
        //Serial.print(" -> ");
      }
      //Serial.println(realMovMotorCCDer);

      // Aplica dirección con patrón de puente H (PWM en un canal, 0 en el otro).
      if (direccionMovMotorCCDer != 1 ) {
        //Serial.println(direccionMovMotorCCDer);
        ledcWrite(CANAL_MOTOR_DER_0, realMovMotorCCDer);
        ledcWrite(CANAL_MOTOR_DER_1, 0);
      } else {
        //Serial.print(":: ");
        //Serial.println(direccionMovMotorCCDer);
        ledcWrite(CANAL_MOTOR_DER_0, 0);
        ledcWrite(CANAL_MOTOR_DER_1, realMovMotorCCDer);
      }
    }
  }

  // -------------------- MOTOR IZQUIERDO (NO BLOQUEANTE) --------------------
  if (hayMovContinuoCCIzq) {

    if (millis() - tiempoMovMotorCCIzq > esperaAsceleracion) {
      tiempoMovMotorCCIzq = millis();

      // Rampa hacia arriba para el izquierdo.
      if (realMovMotorCCIzq < velMovMotorCCIzq) {
        realMovMotorCCIzq += asceleracion;
      }
      if (realMovMotorCCIzq > velMovMotorCCIzq) {
        realMovMotorCCIzq = velMovMotorCCIzq;
        //Serial.print(" -> ");
      }
      //Serial.println(realMovMotorCCDer);

      // Aplica dirección motor izquierdo.
      if (direccionMovMotorCCIzq != 1 ) {
        ledcWrite(CANAL_MOTOR_IZQ_0, realMovMotorCCIzq);
        ledcWrite(CANAL_MOTOR_IZQ_1, 0);
      } else {
        ledcWrite(CANAL_MOTOR_IZQ_0, 0);
        ledcWrite(CANAL_MOTOR_IZQ_1, realMovMotorCCIzq);
      }
    }
  }

  // Debug de monitoreo de flags (comentado para no saturar Serial).
  /*Serial.print(millis());
    Serial.print(" - ");
    Serial.print(hayMovContinuoCCDer);
    Serial.print(" - ");
    Serial.println(hayMovContinuoCCIzq);*/
}
//--------------------------------------------------------------------------------------------------------------------------
void inicioMovContinuaDer(int _movDer, int _velocidad) {
  // ---------------------------------------------------------------------------------------------------------
  // FUNCIÓN: inicioMovContinuaDer()
  // Inicializa el movimiento continuo NO BLOQUEANTE del motor derecho.
  //
  // Qué hace:
  //   - setea el flag hayMovContinuoCCDer = true para que loop() llame a controlMovimientoContinuoCC()
  //   - carga dirección y velocidad destino
  //   - inicializa la velocidad real en velInicial (rampa arrancando ya con "base")
  //
  // Por qué velInicial:
  //   - en robots con fricción, un PWM muy bajo no mueve nada; velInicial ayuda a arrancar.
  //   - el control luego acelera hasta velMovMotorCCDer.
  //
  // ---------------------------------------------------------------------------------------------------------

  //Serial.println("INICIO DER ----------- ");

  hayMovContinuoCCDer = true;

  // Marca temporal para el primer tick del control no bloqueante.
  tiempoMovMotorCCDer = millis();

  // Guarda dirección objetivo (1 o -1 según convención; aquí se compara contra 1 en la rutina).
  direccionMovMotorCCDer = _movDer;

  // PWM destino.
  velMovMotorCCDer = _velocidad;

  // PWM actual aplicado (arranca en velInicial).
  realMovMotorCCDer = velInicial;

  //Serial.print("direccionMovMotorCCDer: ");
  //Serial.println(direccionMovMotorCCDer);


}
//---------------------------------------------------------------------------------------------------------------------------
void inicioMovContinuaIzq(int _movIzq, int _velocidad) {
  // ---------------------------------------------------------------------------------------------------------
  // FUNCIÓN: inicioMovContinuaIzq()
  // Inicializa el movimiento continuo NO BLOQUEANTE del motor izquierdo.
  //
  // Equivalente a inicioMovContinuaDer(), pero para el izquierdo.
  // ---------------------------------------------------------------------------------------------------------

  hayMovContinuoCCIzq = true;

  // Marca temporal para control.
  tiempoMovMotorCCIzq = millis();

  // Dirección objetivo.
  direccionMovMotorCCIzq = _movIzq;

  // PWM destino.
  velMovMotorCCIzq = _velocidad;

  // PWM actual inicial (rampa).
  realMovMotorCCIzq = velInicial;


}
