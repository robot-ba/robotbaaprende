//-----------------------------------------------------------------------------------------------------------
// ESCRITURA DE SALIDAS
//-----------------------------------------------------------------------------------------------------------
// Protocolo nuevo:
// - Literal numérico = 3 bytes: [entero_alto][entero_bajo][decimal].
// - Para pines/valores de hardware se convierte a entero con bytes3AInt() o validarInt().
//-----------------------------------------------------------------------------------------------------------

void escribirAnalogicoLitLit(int _pinAlto, int _pinBajo, int _pinDecimal, int _valorAlto, int _valorBajo, int _valorDecimal) {
  int auxPin = bytes3AInt(_pinAlto, _pinBajo, _pinDecimal);
  if (validarPinEscribir(auxPin)) {
    int auxValor = bytes3AInt(_valorAlto, _valorBajo, _valorDecimal);
    auxValor = validarValorEscribirAnalogico(auxValor);
    ledcWrite(canalesPwmEnOrden[auxPin], auxValor);
  }
}

//---------------------------------------------------------------------------------------------------------
void escribirAnalogicoLitVar(int _pinAlto, int _pinBajo, int _pinDecimal, int _variable) {
  int auxPin = bytes3AInt(_pinAlto, _pinBajo, _pinDecimal);

  if (validarPinEscribir(auxPin)) {
    if (validarVariablePro(_variable)) {
      int auxValor = validarValorEscribirAnalogico(variablesPrograma[_variable]);
      ledcWrite(canalesPwmEnOrden[auxPin], auxValor);
    }
  }
}

//---------------------------------------------------------------------------------------------------------
void escribirAnalogicoVarLit(int _variable, int _valorAlto, int _valorBajo, int _valorDecimal) {
  if (validarVariablePro(_variable)) {
    int auxPin = validarInt(variablesPrograma[_variable]);

    if (validarPinEscribir(auxPin)) {
      int auxValor = bytes3AInt(_valorAlto, _valorBajo, _valorDecimal);
      auxValor = validarValorEscribirAnalogico(auxValor);
      ledcWrite(canalesPwmEnOrden[auxPin], auxValor);
    }
  }
}

//---------------------------------------------------------------------------------------------------------
void escribirAnalogicoVarVar(int _variable0, int _variable1) {
  if (validarVariablePro(_variable0) && validarVariablePro(_variable1)) {
    int auxPin = validarInt(variablesPrograma[_variable0]);

    if (validarPinEscribir(auxPin)) {
      int auxValor = validarValorEscribirAnalogico(variablesPrograma[_variable1]);
      ledcWrite(canalesPwmEnOrden[auxPin], auxValor);
    }
  }
}

//==========================================================================================================
void escribirDigitalLitLit(int _pinAlto, int _pinBajo, int _pinDecimal, int _valorAlto, int _valorBajo, int _valorDecimal) {
  int auxPin = bytes3AInt(_pinAlto, _pinBajo, _pinDecimal);

  if (validarPinEscribir(auxPin)) {
    int auxValor = bytes3AInt(_valorAlto, _valorBajo, _valorDecimal);
    auxValor = validarValorEscribirDigital(auxValor);
    ledcWrite(canalesPwmEnOrden[auxPin], auxValor);
  }
}

//--------------------------------------------------------------------------------------------------------
void escribirDigitalLitVar(int _pinAlto, int _pinBajo, int _pinDecimal, int _variable) {
  int auxPin = bytes3AInt(_pinAlto, _pinBajo, _pinDecimal);

  if (validarPinEscribir(auxPin)) {
    if (validarVariablePro(_variable)) {
      int auxValor = validarValorEscribirDigital(variablesPrograma[_variable]);
      ledcWrite(canalesPwmEnOrden[auxPin], auxValor);
    }
  }
}

//--------------------------------------------------------------------------------------------------------
void escribirDigitalVarLit(int _variable, int _valorAlto, int _valorBajo, int _valorDecimal) {
  if (validarVariablePro(_variable)) {
    int auxPin = validarInt(variablesPrograma[_variable]);

    if (validarPinEscribir(auxPin)) {
      int auxValor = bytes3AInt(_valorAlto, _valorBajo, _valorDecimal);
      auxValor = validarValorEscribirDigital(auxValor);
      ledcWrite(canalesPwmEnOrden[auxPin], auxValor);
    }
  }
}

//--------------------------------------------------------------------------------------------------------
void escribirDigitalVarVar(int _variable0, int _variable1) {
  if (validarVariablePro(_variable0) && validarVariablePro(_variable1)) {
    int auxPin = validarInt(variablesPrograma[_variable0]);

    if (validarPinEscribir(auxPin)) {
      int auxValor = validarValorEscribirDigital(variablesPrograma[_variable1]);
      ledcWrite(canalesPwmEnOrden[auxPin], auxValor);
    }
  }
}
//--------------------------------------------------------------------------------------------------------
