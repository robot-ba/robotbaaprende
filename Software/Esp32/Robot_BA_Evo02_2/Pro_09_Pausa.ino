//---------------------------------------------------------------------------------------------------------------------------
// PAUSAS / TEMPORIZACIÓN
//---------------------------------------------------------------------------------------------------------------------------
// En pausa se conserva la unidad original: milisegundos.
// Ejemplo: pausa 1000 -> delay de 1000 ms.
// El protocolo nuevo permite valores con decimales, pero delayPropio usa entero de milisegundos.
//---------------------------------------------------------------------------------------------------------------------------

void pausaVar(int _variable) {
  if (validarVariablePro(_variable)) {
    int auxTiempo = validarInt(variablesPrograma[_variable]);
    delayPropio(auxTiempo);
  }
}

//---------------------------------------------------------------------------------------------------------------------------
void pausaLit(int _enteroAlto, int _enteroBajo, int _decimal) {
  int auxLiteral = bytes3AInt(_enteroAlto, _enteroBajo, _decimal);
  delayPropio(auxLiteral);
}
//---------------------------------------------------------------------------------------------------------------------------
