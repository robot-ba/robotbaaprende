//===============================================================================================
//  CONTROL DE SERVOS (ÁNGULO DIRECTO Y MOVIMIENTO CON TIEMPO)
//===============================================================================================
// Adaptado a protocolo de 8 bytes:
// - Literales numéricos: [entero_alto][entero_bajo][decimal]
// - Variables internas: float
// - Tiempos de servo en segundos con dos decimales.
//===============================================================================================

int calculoPWMPosicion(int _angulo) {
  return map(_angulo, 0, 179, SERVO_MIN_PWM, SERVO_MAX_PWM);
}

//---------------------------------------------------------------------------------------------------------------------------
void moverServoTiempo(int _servo, int _anguloDestino, float _tiempoTotal) {
  _tiempoTotal = redondear2(_tiempoTotal);

  int pasos = abs(_anguloDestino - anguloServo[_servo]);

  if (pasos == 0) {
    return;
  }

  unsigned long tiempoTotalMilis = (unsigned long)(_tiempoTotal * 1000.0);
  unsigned long tiempoPorPaso = tiempoTotalMilis / pasos;

  if (_anguloDestino > anguloServo[_servo]) {
    for (int angulo = anguloServo[_servo]; angulo < _anguloDestino; angulo += 1) {
      int pwm = calculoPWMPosicion(angulo);
      ledcWrite(canalesPwmEnOrden[_servo], pwm);
      delayPropio(tiempoPorPaso);
    }
  } else {
    for (int angulo = anguloServo[_servo]; angulo > _anguloDestino; angulo -= 1) {
      int pwm = calculoPWMPosicion(angulo);
      ledcWrite(canalesPwmEnOrden[_servo], pwm);
      delayPropio(tiempoPorPaso);
    }
  }

  int pwm = calculoPWMPosicion(_anguloDestino);
  ledcWrite(canalesPwmEnOrden[_servo], pwm);
  delayPropio(DELAY_SERVO);
}

//---------------------------------------------------------------------------------------------------------------------------
void anguloServoVar(int _servo, int _variable) {
  if (validarVariablePro(_variable)) {
    int angulo = validarAnguloServo(variablesPrograma[_variable]);
    int pwm = calculoPWMPosicion(angulo);
    ledcWrite(canalesPwmEnOrden[_servo], pwm);
    anguloServo[_servo] = angulo;
    delayPropio(DELAY_SERVO);
  }
}

//---------------------------------------------------------------------------------------------------------------------------
void anguloServoLit(int _servo, int _alto, int _bajo, int _decimal) {
  int angulo = bytes3AInt(_alto, _bajo, _decimal);
  angulo = validarAnguloServo(angulo);

  int pwm = calculoPWMPosicion(angulo);
  ledcWrite(canalesPwmEnOrden[_servo], pwm);
  anguloServo[_servo] = angulo;
  delayPropio(DELAY_SERVO);
}

//-------------------------------------------------------------------------------------------------------------------------
void tiempoServoVarVar(int _servo, int _variable0, int _variable1) {
  if (validarVariablePro(_variable0) && validarVariablePro(_variable1)) {
    int angulo = validarAnguloServo(variablesPrograma[_variable0]);
    float tiempo = redondear2(variablesPrograma[_variable1]);

    moverServoTiempo(_servo, angulo, tiempo);
    anguloServo[_servo] = angulo;
    delayPropio(DELAY_SERVO);
  }
}

//---------------------------------------------------------------------------------------------------------------------------
void tiempoServoVarLit(int _servo, int _variable, int _alto, int _bajo, int _decimal) {
  if (validarVariablePro(_variable)) {
    int angulo = validarAnguloServo(variablesPrograma[_variable]);
    float tiempo = bytes3AFloat(_alto, _bajo, _decimal);

    moverServoTiempo(_servo, angulo, tiempo);
    anguloServo[_servo] = angulo;
    delayPropio(DELAY_SERVO);
  }
}

//---------------------------------------------------------------------------------------------------------------------------
void tiempoServoLitVar(int _servo, int _alto, int _bajo, int _decimal, int _variable) {
  if (validarVariablePro(_variable)) {
    int angulo = bytes3AInt(_alto, _bajo, _decimal);
    angulo = validarAnguloServo(angulo);
    float tiempo = redondear2(variablesPrograma[_variable]);

    moverServoTiempo(_servo, angulo, tiempo);
    anguloServo[_servo] = angulo;
    delayPropio(DELAY_SERVO);
  }
}

//---------------------------------------------------------------------------------------------------------------------------
void tiempoServoLitLit(int _servo, int _altoAngulo, int _bajoAngulo, int _decimalAngulo, int _altoTiempo, int _bajoTiempo, int _decimalTiempo) {
  int angulo = bytes3AInt(_altoAngulo, _bajoAngulo, _decimalAngulo);
  angulo = validarAnguloServo(angulo);

  float tiempo = bytes3AFloat(_altoTiempo, _bajoTiempo, _decimalTiempo);

  moverServoTiempo(_servo, angulo, tiempo);
  anguloServo[_servo] = angulo;
  delayPropio(DELAY_SERVO);
}
//---------------------------------------------------------------------------------------------------------------------------
