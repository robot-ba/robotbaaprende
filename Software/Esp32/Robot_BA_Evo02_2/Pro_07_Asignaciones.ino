//---------------------------------------------------------------------------------------------------------------------------
// ASIGNACIONES DEL PROGRAMA
//---------------------------------------------------------------------------------------------------------------------------
// Protocolo nuevo de 8 bytes:
// - Los literales numéricos llegan como 3 bytes:
//     [entero_alto][entero_bajo][decimal]
// - Internamente las variables se guardan como float y se redondean a 2 decimales.
//---------------------------------------------------------------------------------------------------------------------------

void asignacionLit(int _variable, int _enteroAlto, int _enteroBajo, int _decimal) {
  if (validarVariablePro(_variable)) {
    variablesPrograma[_variable] = bytes3AFloat(_enteroAlto, _enteroBajo, _decimal);
  }
}

//---------------------------------------------------------------------------------------------------------------------------
void asignacionVar(int _variable0, int _variable1) {
  if (validarVariablePro(_variable0)) {
    if (validarVariablePro(_variable1)) {
      variablesPrograma[_variable0] = variablesPrograma[_variable1];
    }
  }
}
//---------------------------------------------------------------------------------------------------------------------------
