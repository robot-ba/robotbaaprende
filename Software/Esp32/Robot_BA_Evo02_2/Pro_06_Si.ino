//---------------------------------------------------------------------------------------------------------------------------
// CONDICIONALES SI / SINO
//---------------------------------------------------------------------------------------------------------------------------
// Adaptado a protocolo de 8 bytes y variables float.
//---------------------------------------------------------------------------------------------------------------------------

void finSino() {
}

//---------------------------------------------------------------------------------------------------------------------------
void finSi() {
  if (hayUnSino(indicePrograma)) {
    indicePrograma = buscaFinSino(indicePrograma);
  }
}

//---------------------------------------------------------------------------------------------------------------------------
void siVarVar(int _condicion, int _variable0, int _variable1) {
  if (validarVariablePro(_variable0) && validarVariablePro(_variable1)) {
    if (!analisisSi(variablesPrograma[_variable0], variablesPrograma[_variable1], _condicion)) {
      indicePrograma = buscaFinSi(indicePrograma, 0);
    }
  }
}

//---------------------------------------------------------------------------------------------------------------------------
void siVarLit(int _condicion, int _variable, int _alto, int _bajo, int _decimal) {
  if (validarVariablePro(_variable)) {
    float auxLiteral = bytes3AFloat(_alto, _bajo, _decimal);
    if (!analisisSi(variablesPrograma[_variable], auxLiteral, _condicion)) {
      indicePrograma = buscaFinSi(indicePrograma, 0);
    }
  }
}

//---------------------------------------------------------------------------------------------------------------------------
void siLitVar(int _condicion, int _alto, int _bajo, int _decimal, int _variable) {
  if (validarVariablePro(_variable)) {
    float auxLiteral = bytes3AFloat(_alto, _bajo, _decimal);
    if (!analisisSi(auxLiteral, variablesPrograma[_variable], _condicion)) {
      indicePrograma = buscaFinSi(indicePrograma, 0);
    }
  }
}

//---------------------------------------------------------------------------------------------------------------------------
void siLitLit(int _condicion, int _alto0, int _bajo0, int _decimal0, int _alto1, int _bajo1, int _decimal1) {
  float auxLiteral0 = bytes3AFloat(_alto0, _bajo0, _decimal0);
  float auxLiteral1 = bytes3AFloat(_alto1, _bajo1, _decimal1);

  if (!analisisSi(auxLiteral0, auxLiteral1, _condicion)) {
    indicePrograma = buscaFinSi(indicePrograma, 0);
  }
}

//---------------------------------------------------------------------------------------------------------------------------
int buscaFinSi(int _indiceLinea, int _cantSiAnidados) {
  int nivel = 1;

  for (int i = _indiceLinea + 1; i < cantLineasPrograma; i++) {

    if (vectorPrograma[i][0] == SI_VAR_VAR ||
        vectorPrograma[i][0] == SI_VAR_LIT ||
        vectorPrograma[i][0] == SI_LIT_VAR ||
        vectorPrograma[i][0] == SI_LIT_LIT) {
      nivel++;
    } else if (vectorPrograma[i][0] == FIN_SI) {
      nivel--;

      if (nivel == 0) {
        if (hayUnSino(i)) {
          return i + 1;
        }

        return i;
      }
    }
  }

  return _indiceLinea;
}

//---------------------------------------------------------------------------------------------------------------------------
int buscaFinSino(int _indiceLinea) {
  for (int i = _indiceLinea + 1; i < cantLineasPrograma; i++) {
    if (vectorPrograma[i][0] == FIN_SINO) {
      return i;
    }
  }

  return _indiceLinea;
}

//---------------------------------------------------------------------------------------------------------------------------
int hayUnSino(int _finSi) {
  if (_finSi + 1 < cantLineasPrograma) {
    if (vectorPrograma[_finSi + 1][0] == SINO) {
      return true;
    }
  }

  return false;
}

//---------------------------------------------------------------------------------------------------------------------------
boolean analisisSi(float _valor0, float _valor1, int _condicion) {
  _valor0 = redondear2(_valor0);
  _valor1 = redondear2(_valor1);

  if (_condicion == OP_IGUAL) {
    return abs(_valor0 - _valor1) < 0.005;
  } else if (_condicion == OP_DISTINTO) {
    return abs(_valor0 - _valor1) >= 0.005;
  } else if (_condicion == OP_MAYOR) {
    return _valor0 > _valor1;
  } else if (_condicion == OP_MENOR) {
    return _valor0 < _valor1;
  } else if (_condicion == OP_MAYOR_IGUAL) {
    return _valor0 > _valor1 || abs(_valor0 - _valor1) < 0.005;
  } else if (_condicion == OP_MENOR_IGUAL) {
    return _valor0 < _valor1 || abs(_valor0 - _valor1) < 0.005;
  }

  return false;
}
//---------------------------------------------------------------------------------------------------------------------------
