//---------------------------------------------------------------------------------------------------------------------------
// LECTURA DE ENTRADAS
//---------------------------------------------------------------------------------------------------------------------------
// Protocolo nuevo:
// - Literal numérico = 3 bytes: [entero_alto][entero_bajo][decimal].
// - Los pines se convierten a entero antes de usarlos.
//---------------------------------------------------------------------------------------------------------------------------

void leerAnalogicoLit(int _variable, int _pinAlto, int _pinBajo, int _pinDecimal) {
  if (validarVariablePro(_variable)) {
    int auxPin = bytes3AInt(_pinAlto, _pinBajo, _pinDecimal);

    if (validarLeePinPro(auxPin)) {
      variablesPrograma[_variable] =
        validarValorLeerAnalogico(analogRead(pinEnOrden[auxPin]));
    }
  }
}

//---------------------------------------------------------------------------------------------------------------------------
void leerAnalogicoVar(int _variable, int _pinVariable) {
  if (validarVariablePro(_variable) && validarVariablePro(_pinVariable)) {
    int auxPin = validarInt(variablesPrograma[_pinVariable]);

    if (validarLeePinPro(auxPin)) {
      variablesPrograma[_variable] =
        validarValorLeerAnalogico(analogRead(pinEnOrden[auxPin]));
    }
  }
}

//---------------------------------------------------------------------------------------------------------------------------
void leerDigitalLit(int _variable, int _pinAlto, int _pinBajo, int _pinDecimal) {
  if (validarVariablePro(_variable)) {
    int auxPin = bytes3AInt(_pinAlto, _pinBajo, _pinDecimal);

    if (validarLeePinPro(auxPin)) {
      variablesPrograma[_variable] = digitalRead(pinEnOrden[auxPin]);
    }
  }
}

//---------------------------------------------------------------------------------------------------------------------------
void leerDigitalVar(int _variable, int _pinVariable) {
  if (validarVariablePro(_variable) && validarVariablePro(_pinVariable)) {
    int auxPin = validarInt(variablesPrograma[_pinVariable]);

    if (validarLeePinPro(auxPin)) {
      variablesPrograma[_variable] = digitalRead(pinEnOrden[auxPin]);
    }
  }
}
//---------------------------------------------------------------------------------------------------------------------------
