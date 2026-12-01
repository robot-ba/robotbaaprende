//---------------------------------------------------------------------------------------------------------------------------
// MOTORES
//---------------------------------------------------------------------------------------------------------------------------
// Adaptado a protocolo de 8 bytes:
// - Literales numéricos: [entero_alto][entero_bajo][decimal]
// - Variables internas: float
// - Velocidad se usa como entero 0..100.
// - Distancia/tiempo de movimiento se usa como float con dos decimales.
//---------------------------------------------------------------------------------------------------------------------------

int velocidadDesdeVariable(int _variable) {
  if (validarVariablePro(_variable)) {
    return validarVelocidad(validarInt(variablesPrograma[_variable]));
  }
  return 0;
}

float numeroDesdeVariable(int _variable) {
  if (validarVariablePro(_variable)) {
    return redondear2(variablesPrograma[_variable]);
  }
  return 0.0;
}

//---------------------------------------------------------------------------------------------------------------------------
void ejecutarMovimientoDosMotores(int _movMotorDer, int _movMotorIzq, int _velocidad, float _distancia) {
  _velocidad = validarVelocidad(_velocidad);
  _distancia = redondear2(_distancia);

  if (esMotorPAP) {
    apagoTimersMotores();

    int pasos = convertirDistanciaAPasos(_distancia, true);
    int espera = convertirVelocidadAEspera(_velocidad);

    controlPasosPAP(_movMotorDer, _movMotorIzq, pasos, espera);
    hayPasos = false;

  } else {
    int tiempo = convertirDistanciaATiempo(_distancia, true);
    int pwm = convertirVelocidadAPWM(_velocidad);

    controlMovContinua(_movMotorDer, _movMotorIzq, tiempo, pwm);
  }
}

//---------------------------------------------------------------------------------------------------------------------------
void ejecutarMovimientoUnMotor(int _movMotorDer, int _movMotorIzq, int _velocidad, float _distancia) {
  _velocidad = validarVelocidad(_velocidad);
  _distancia = redondear2(_distancia);

  if (esMotorPAP) {
    apagoTimersMotores();

    int pasos = convertirDistanciaAPasos(_distancia, true);
    int espera = convertirVelocidadAEspera(_velocidad);

    if (_movMotorDer != 0) {
      apagoTimerMotorDerecha();
      controlPasosPAPDerecho(_movMotorDer, pasos, espera);
    } else {
      apagoTimerMotorIzquierda();
      controlPasosPAPIzquierdo(_movMotorIzq, pasos, espera);
    }

    hayPasos = false;

  } else {
    int tiempo = convertirDistanciaATiempo(_distancia, true);
    int pwm = convertirVelocidadAPWM(_velocidad);

    if (_movMotorDer != 0) {
      controlMovContinuaDer(_movMotorDer, tiempo, pwm);
    } else {
      controlMovContinuaIzq(_movMotorIzq, tiempo, pwm);
    }
  }
}

//---------------------------------------------------------------------------------------------------------------------------
void movimientoVarVar(int _movMotorDer, int _movMotorIzq, int _variable0, int _variable1) {
  if (validarVariablePro(_variable0) && validarVariablePro(_variable1)) {
    ejecutarMovimientoDosMotores(
      _movMotorDer,
      _movMotorIzq,
      velocidadDesdeVariable(_variable0),
      numeroDesdeVariable(_variable1)
    );
  }
}

//---------------------------------------------------------------------------------------------------------------------------
void movimientoVarLit(int _movMotorDer, int _movMotorIzq, int _variable, int _alto, int _bajo, int _decimal) {
  if (validarVariablePro(_variable)) {
    ejecutarMovimientoDosMotores(
      _movMotorDer,
      _movMotorIzq,
      velocidadDesdeVariable(_variable),
      bytes3AFloat(_alto, _bajo, _decimal)
    );
  }
}

//---------------------------------------------------------------------------------------------------------------------------
void movimientoLitVar(int _movMotorDer, int _movMotorIzq, int _alto, int _bajo, int _decimal, int _variable) {
  if (validarVariablePro(_variable)) {
    ejecutarMovimientoDosMotores(
      _movMotorDer,
      _movMotorIzq,
      validarVelocidad(bytes3AInt(_alto, _bajo, _decimal)),
      numeroDesdeVariable(_variable)
    );
  }
}

//---------------------------------------------------------------------------------------------------------------------------
void movimientoLitLit(int _movMotorDer, int _movMotorIzq, int _altoVel, int _bajoVel, int _decimalVel, int _altoDist, int _bajoDist, int _decimalDist) {
  ejecutarMovimientoDosMotores(
    _movMotorDer,
    _movMotorIzq,
    validarVelocidad(bytes3AInt(_altoVel, _bajoVel, _decimalVel)),
    bytes3AFloat(_altoDist, _bajoDist, _decimalDist)
  );
}

//---------------------------------------------------------------------------------------------------------------------------
void movimientoMotorVarVar(int _movMotorDer, int _movMotorIzq, int _variable0, int _variable1) {
  if (validarVariablePro(_variable0) && validarVariablePro(_variable1)) {
    ejecutarMovimientoUnMotor(
      _movMotorDer,
      _movMotorIzq,
      velocidadDesdeVariable(_variable0),
      numeroDesdeVariable(_variable1)
    );
  }
}

//---------------------------------------------------------------------------------------------------------------------------
void movimientoMotorVarLit(int _movMotorDer, int _movMotorIzq, int _variable, int _alto, int _bajo, int _decimal) {
  if (validarVariablePro(_variable)) {
    ejecutarMovimientoUnMotor(
      _movMotorDer,
      _movMotorIzq,
      velocidadDesdeVariable(_variable),
      bytes3AFloat(_alto, _bajo, _decimal)
    );
  }
}

//---------------------------------------------------------------------------------------------------------------------------
void movimientoMotorLitVar(int _movMotorDer, int _movMotorIzq, int _alto, int _bajo, int _decimal, int _variable) {
  if (validarVariablePro(_variable)) {
    ejecutarMovimientoUnMotor(
      _movMotorDer,
      _movMotorIzq,
      validarVelocidad(bytes3AInt(_alto, _bajo, _decimal)),
      numeroDesdeVariable(_variable)
    );
  }
}

//---------------------------------------------------------------------------------------------------------------------------
void movimientoMotorLitLit(int _movMotorDer, int _movMotorIzq, int _altoVel, int _bajoVel, int _decimalVel, int _altoDist, int _bajoDist, int _decimalDist) {
  ejecutarMovimientoUnMotor(
    _movMotorDer,
    _movMotorIzq,
    validarVelocidad(bytes3AInt(_altoVel, _bajoVel, _decimalVel)),
    bytes3AFloat(_altoDist, _bajoDist, _decimalDist)
  );
}

//---------------------------------------------------------------------------------------------------------------------------
void motorDerechaContinuoVar(int _direccion, int _variable) {
  if (validarVariablePro(_variable)) {
    int velocidad = velocidadDesdeVariable(_variable);

    if (esMotorPAP) {
      int espera = convertirVelocidadAEspera(velocidad);
      direccionContinuoDerecha = _direccion;
      iniciarTimerMotorDerecha(espera);
    } else {
      int pwm = convertirVelocidadAPWM(velocidad);
      inicioMovContinuaDer(_direccion, pwm);
    }
  }
}

//---------------------------------------------------------------------------------------------------------------------------
void motorIzquierdaContinuoVar(int _direccion, int _variable) {
  if (validarVariablePro(_variable)) {
    int velocidad = velocidadDesdeVariable(_variable);

    if (esMotorPAP) {
      int espera = convertirVelocidadAEspera(velocidad);
      direccionContinuoIzquierda = _direccion;
      iniciarTimerMotorIzquierda(espera);
    } else {
      int pwm = convertirVelocidadAPWM(velocidad);
      inicioMovContinuaIzq(_direccion, pwm);
    }
  }
}

//---------------------------------------------------------------------------------------------------------------------------
void motorDerechaContinuoLit(int _direccion, int _alto, int _bajo, int _decimal) {
  int velocidad = validarVelocidad(bytes3AInt(_alto, _bajo, _decimal));

  if (esMotorPAP) {
    int espera = convertirVelocidadAEspera(velocidad);
    direccionContinuoDerecha = _direccion;
    iniciarTimerMotorDerecha(espera);
  } else {
    int pwm = convertirVelocidadAPWM(velocidad);
    inicioMovContinuaDer(_direccion, pwm);
  }
}

//----------------------------------------------------------------------------------------------------------------------------
void motorIzquierdaContinuoLit(int _direccion, int _alto, int _bajo, int _decimal) {
  int velocidad = validarVelocidad(bytes3AInt(_alto, _bajo, _decimal));

  if (esMotorPAP) {
    int espera = convertirVelocidadAEspera(velocidad);
    direccionContinuoIzquierda = _direccion;
    iniciarTimerMotorIzquierda(espera);
  } else {
    int pwm = convertirVelocidadAPWM(velocidad);
    inicioMovContinuaIzq(_direccion, pwm);
  }
}

//-------------------------------------------------------------------------------------------------------------------------
void pararMotores() {
  if (esMotorPAP) {
    apagoTimersMotores();

    for (int i = 0; i < CANT_PASOS_MOTOR; i++) {
      digitalWrite(pinMotorPAPDerecho[i], LOW);
      digitalWrite(pinMotorPAPIzquierdo[i], LOW);
    }
  } else {
    ledcWrite(CANAL_MOTOR_DER_0, 0);
    ledcWrite(CANAL_MOTOR_DER_1, 0);
    ledcWrite(CANAL_MOTOR_IZQ_0, 0);
    ledcWrite(CANAL_MOTOR_IZQ_1, 0);

    hayMovContinuoCCDer = false;
    hayMovContinuoCCIzq = false;
  }
}
//-------------------------------------------------------------------------------------------------------------------------
