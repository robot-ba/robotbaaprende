//---------------------------------------------------------------------------------------------------------------------------
// MATEMÁTICAS DEL PROGRAMA
//---------------------------------------------------------------------------------------------------------------------------
// Protocolo nuevo de 8 bytes:
// - Literales numéricos en 3 bytes: [entero_alto][entero_bajo][decimal]
// - Variables internas: float
// - Las variables internas conservan precision float.
// - Se redondea solamente al imprimir o al convertir para hardware.
//---------------------------------------------------------------------------------------------------------------------------

void incrementar(int _variable) {
  if (validarVariablePro(_variable)) {
    variablesPrograma[_variable] = (variablesPrograma[_variable] + 1.0);
  }
}

//---------------------------------------------------------------------------------------------------------------------------
void decrementar(int _variable) {
  if (validarVariablePro(_variable)) {
    variablesPrograma[_variable] = (variablesPrograma[_variable] - 1.0);
  }
}

//---------------------------------------------------------------------------------------------------------------------------
void sumarVarVar(int _variable0, int _variable1, int _variable2) {
  if (validarVariablePro(_variable0) && validarVariablePro(_variable1) && validarVariablePro(_variable2)) {
    variablesPrograma[_variable0] = (variablesPrograma[_variable1] + variablesPrograma[_variable2]);
  }
}

void sumarVarLit(int _variable0, int _variable1, int _alto, int _bajo, int _decimal) {
  if (validarVariablePro(_variable0) && validarVariablePro(_variable1)) {
    variablesPrograma[_variable0] = (variablesPrograma[_variable1] + bytes3AFloat(_alto, _bajo, _decimal));
  }
}

void sumarLitVar(int _variable0, int _alto, int _bajo, int _decimal, int _variable1) {
  if (validarVariablePro(_variable0) && validarVariablePro(_variable1)) {
    variablesPrograma[_variable0] = (bytes3AFloat(_alto, _bajo, _decimal) + variablesPrograma[_variable1]);
  }
}

void sumarLitLit(int _variable, int _alto0, int _bajo0, int _decimal0, int _alto1, int _bajo1, int _decimal1) {
  if (validarVariablePro(_variable)) {
    variablesPrograma[_variable] = (bytes3AFloat(_alto0, _bajo0, _decimal0) + bytes3AFloat(_alto1, _bajo1, _decimal1));
  }
}

//---------------------------------------------------------------------------------------------------------------------------
void restarVarVar(int _variable0, int _variable1, int _variable2) {
  if (validarVariablePro(_variable0) && validarVariablePro(_variable1) && validarVariablePro(_variable2)) {
    variablesPrograma[_variable0] = (variablesPrograma[_variable1] - variablesPrograma[_variable2]);
  }
}

void restarVarLit(int _variable0, int _variable1, int _alto, int _bajo, int _decimal) {
  if (validarVariablePro(_variable0) && validarVariablePro(_variable1)) {
    variablesPrograma[_variable0] = (variablesPrograma[_variable1] - bytes3AFloat(_alto, _bajo, _decimal));
  }
}

void restarLitVar(int _variable0, int _alto, int _bajo, int _decimal, int _variable1) {
  if (validarVariablePro(_variable0) && validarVariablePro(_variable1)) {
    variablesPrograma[_variable0] = (bytes3AFloat(_alto, _bajo, _decimal) - variablesPrograma[_variable1]);
  }
}

void restarLitLit(int _variable, int _alto0, int _bajo0, int _decimal0, int _alto1, int _bajo1, int _decimal1) {
  if (validarVariablePro(_variable)) {
    variablesPrograma[_variable] = (bytes3AFloat(_alto0, _bajo0, _decimal0) - bytes3AFloat(_alto1, _bajo1, _decimal1));
  }
}

//---------------------------------------------------------------------------------------------------------------------------
void multiplicarVarVar(int _variable0, int _variable1, int _variable2) {
  if (validarVariablePro(_variable0) && validarVariablePro(_variable1) && validarVariablePro(_variable2)) {
    variablesPrograma[_variable0] = (variablesPrograma[_variable1] * variablesPrograma[_variable2]);
  }
}

void multiplicarVarLit(int _variable0, int _variable1, int _alto, int _bajo, int _decimal) {
  if (validarVariablePro(_variable0) && validarVariablePro(_variable1)) {
    variablesPrograma[_variable0] = (variablesPrograma[_variable1] * bytes3AFloat(_alto, _bajo, _decimal));
  }
}

void multiplicarLitVar(int _variable0, int _alto, int _bajo, int _decimal, int _variable1) {
  if (validarVariablePro(_variable0) && validarVariablePro(_variable1)) {
    variablesPrograma[_variable0] = (bytes3AFloat(_alto, _bajo, _decimal) * variablesPrograma[_variable1]);
  }
}

void multiplicarLitLit(int _variable, int _alto0, int _bajo0, int _decimal0, int _alto1, int _bajo1, int _decimal1) {
  if (validarVariablePro(_variable)) {
    variablesPrograma[_variable] = (bytes3AFloat(_alto0, _bajo0, _decimal0) * bytes3AFloat(_alto1, _bajo1, _decimal1));
  }
}

//---------------------------------------------------------------------------------------------------------------------------
void dividirVarVar(int _variable0, int _variable1, int _variable2) {
  if (validarVariablePro(_variable0) && validarVariablePro(_variable1) && validarVariablePro(_variable2)) {
    float divisor = variablesPrograma[_variable2];
    if (abs(divisor) < 0.0001) {
      variablesPrograma[_variable0] = 0;
    } else {
      variablesPrograma[_variable0] = (variablesPrograma[_variable1] / divisor);
    }
  }
}

void dividirVarLit(int _variable0, int _variable1, int _alto, int _bajo, int _decimal) {
  if (validarVariablePro(_variable0) && validarVariablePro(_variable1)) {
    float divisor = bytes3AFloat(_alto, _bajo, _decimal);
    if (abs(divisor) < 0.0001) {
      variablesPrograma[_variable0] = 0;
    } else {
      variablesPrograma[_variable0] = (variablesPrograma[_variable1] / divisor);
    }
  }
}

void dividirLitVar(int _variable0, int _alto, int _bajo, int _decimal, int _variable1) {
  if (validarVariablePro(_variable0) && validarVariablePro(_variable1)) {
    float divisor = variablesPrograma[_variable1];
    if (abs(divisor) < 0.0001) {
      variablesPrograma[_variable0] = 0;
    } else {
      variablesPrograma[_variable0] = (bytes3AFloat(_alto, _bajo, _decimal) / divisor);
    }
  }
}

void dividirLitLit(int _variable, int _alto0, int _bajo0, int _decimal0, int _alto1, int _bajo1, int _decimal1) {
  if (validarVariablePro(_variable)) {
    float divisor = bytes3AFloat(_alto1, _bajo1, _decimal1);
    if (abs(divisor) < 0.0001) {
      variablesPrograma[_variable] = 0;
    } else {
      variablesPrograma[_variable] = (bytes3AFloat(_alto0, _bajo0, _decimal0) / divisor);
    }
  }
}

//---------------------------------------------------------------------------------------------------------------------------
// ALEATORIO
// Se conserva como resultado entero, pero se guarda en variable float.
void aleatorioVarVar(int _variable0, int _variable1, int _variable2) {
  if (validarVariablePro(_variable0) && validarVariablePro(_variable1) && validarVariablePro(_variable2)) {
    int minimo = validarInt(variablesPrograma[_variable1]);
    int maximo = validarInt(variablesPrograma[_variable2]);
    if (maximo <= minimo) {
      variablesPrograma[_variable0] = minimo;
    } else {
      variablesPrograma[_variable0] = float(random(minimo, maximo));
    }
  }
}

void aleatorioVarLit(int _variable0, int _variable1, int _alto, int _bajo, int _decimal) {
  if (validarVariablePro(_variable0) && validarVariablePro(_variable1)) {
    int minimo = validarInt(variablesPrograma[_variable1]);
    int maximo = bytes3AInt(_alto, _bajo, _decimal);
    if (maximo <= minimo) {
      variablesPrograma[_variable0] = minimo;
    } else {
      variablesPrograma[_variable0] = float(random(minimo, maximo));
    }
  }
}

void aleatorioLitVar(int _variable0, int _alto, int _bajo, int _decimal, int _variable1) {
  if (validarVariablePro(_variable0) && validarVariablePro(_variable1)) {
    int minimo = bytes3AInt(_alto, _bajo, _decimal);
    int maximo = validarInt(variablesPrograma[_variable1]);
    if (maximo <= minimo) {
      variablesPrograma[_variable0] = minimo;
    } else {
      variablesPrograma[_variable0] = float(random(minimo, maximo));
    }
  }
}

void aleatorioLitLit(int _variable, int _alto0, int _bajo0, int _decimal0, int _alto1, int _bajo1, int _decimal1) {
  if (validarVariablePro(_variable)) {
    int minimo = bytes3AInt(_alto0, _bajo0, _decimal0);
    int maximo = bytes3AInt(_alto1, _bajo1, _decimal1);
    if (maximo <= minimo) {
      variablesPrograma[_variable] = minimo;
    } else {
      variablesPrograma[_variable] = float(random(minimo, maximo));
    }
  }
}
//---------------------------------------------------------------------------------------------------------------------------
