//---------------------------------------------------------------------------------------------------------------------------
// BUCLES: MIENTRAS / REPETIR
//---------------------------------------------------------------------------------------------------------------------------
// Adaptado a protocolo de 8 bytes y variables float.
// Los literales numéricos llegan como 3 bytes: [entero_alto][entero_bajo][decimal].
//---------------------------------------------------------------------------------------------------------------------------

void mientrasVarVar(int _condicion, int _variable0, int _variable1) {
  if (validarVariablePro(_variable0)) {
    if (validarVariablePro(_variable1)) {

      if (analisisSi(variablesPrograma[_variable0], variablesPrograma[_variable1], _condicion)) {
        bucleMientras[contadorMientrasAnidados] = indicePrograma;
        contadorMientrasAnidados++;
        return;
      } else {
        indicePrograma = buscaSalidaMientras(indicePrograma);
      }
    }
  }
}

//---------------------------------------------------------------------------------------------------------------------------
void mientrasLitVar(int _condicion, int _enteroAlto, int _enteroBajo, int _decimal, int _variable) {
  if (validarVariablePro(_variable)) {

    float auxLiteral = bytes3AFloat(_enteroAlto, _enteroBajo, _decimal);

    if (analisisSi(auxLiteral, variablesPrograma[_variable], _condicion)) {
      bucleMientras[contadorMientrasAnidados] = indicePrograma;
      contadorMientrasAnidados++;
      return;
    } else {
      indicePrograma = buscaSalidaMientras(indicePrograma);
    }
  }
}

//---------------------------------------------------------------------------------------------------------------------------
void mientrasVarLit(int _condicion, int _variable, int _enteroAlto, int _enteroBajo, int _decimal) {
  if (validarVariablePro(_variable)) {

    float auxLiteral = bytes3AFloat(_enteroAlto, _enteroBajo, _decimal);

    if (analisisSi(variablesPrograma[_variable], auxLiteral, _condicion)) {
      // Se conserva la compensación original de esta variante.
      bucleMientras[contadorMientrasAnidados] = indicePrograma - 1;
      contadorMientrasAnidados++;
      return;
    } else {
      indicePrograma = buscaSalidaMientras(indicePrograma);
    }
  }
}

//---------------------------------------------------------------------------------------------------------------------------
void mientrasLitLit(int _condicion, int _alto0, int _bajo0, int _decimal0, int _alto1, int _bajo1, int _decimal1) {

  float auxLiteral0 = bytes3AFloat(_alto0, _bajo0, _decimal0);
  float auxLiteral1 = bytes3AFloat(_alto1, _bajo1, _decimal1);

  // Se conserva el comportamiento original, aunque tenía una reserva/incremento extra.
  bucleMientras[contadorMientrasAnidados];
  contadorMientrasAnidados++;

  if (analisisSi(auxLiteral0, auxLiteral1, _condicion)) {
    bucleMientras[contadorMientrasAnidados] = indicePrograma;
    contadorMientrasAnidados++;
    return;
  } else {
    indicePrograma = buscaSalidaMientras(indicePrograma);
  }
}

//---------------------------------------------------------------------------------------------------------------------------
void finMientras() {
  // La lógica real del cierre se maneja en ejecutarInstruccion(), caso FIN_MIENTRAS.
}

//---------------------------------------------------------------------------------------------------------------------------
int buscaSalidaMientras(int _lineaInicio) {

  int contadorFinMientras = 1;

  for (int i = _lineaInicio + 1; i < cantLineasPrograma; i++) {

    if (vectorPrograma[i][0] == MIENTRAS_LIT_LIT || vectorPrograma[i][0] == MIENTRAS_LIT_VAR ||
        vectorPrograma[i][0] == MIENTRAS_VAR_LIT || vectorPrograma[i][0] == MIENTRAS_VAR_VAR) {
      contadorFinMientras++;
    } else if (vectorPrograma[i][0] == FIN_MIENTRAS) {
      contadorFinMientras--;

      if (contadorFinMientras == 0) {
        return i;
      }
    }
  }

  // Si no encontró cierre correspondiente, se marca error estructural.
  hayPrograma = false;
  return 0;
}

//---------------------------------------------------------------------------------------------------------------------------
void repetirLit(int _enteroAlto, int _enteroBajo, int _decimal) {
  int auxLiteral = bytes3AInt(_enteroAlto, _enteroBajo, _decimal);
  buscaBucleRepetir(indicePrograma, auxLiteral);
}

//---------------------------------------------------------------------------------------------------------------------------
void repetirVar(int _variable) {
  if (validarVariablePro(_variable)) {
    int cantidad = validarInt(variablesPrograma[_variable]);
    buscaBucleRepetir(indicePrograma, cantidad);
  }
}

//---------------------------------------------------------------------------------------------------------------------------
void finRepetir() {
  // La lógica real se maneja en controlPrograma(), comparando indicePrograma con bucleRepetir[][]
}

//---------------------------------------------------------------------------------------------------------------------------
void buscaBucleRepetir(int _lineaInicio, int _bucles) {

  if (hayRepetir) {
    contadorRepetirAnidados++;
    if (contadorRepetirAnidados >= 5) {
      hayPrograma = false;
      return;
    }
  } else {
    contadorRepetirAnidados = 0;
    hayRepetir = true;
  }

  int contadorFinRepetir = 1;

  for (int i = _lineaInicio + 1; i < cantLineasPrograma; i++) {

    if (vectorPrograma[i][0] == REPETIR_LIT || vectorPrograma[i][0] == REPETIR_VAR) {
      contadorFinRepetir++;
    } else if (vectorPrograma[i][0] == FIN_REPETIR) {
      contadorFinRepetir--;

      if (contadorFinRepetir == 0) {
        bucleRepetir[contadorRepetirAnidados][0] = _bucles;
        bucleRepetir[contadorRepetirAnidados][1] = _lineaInicio + 1;
        bucleRepetir[contadorRepetirAnidados][2] = i;
        break;
      } else if (contadorFinRepetir < 0) {
        hayPrograma = false;
      }
    }
  }
}
