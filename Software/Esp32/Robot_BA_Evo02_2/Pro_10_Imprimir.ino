//---------------------------------------------------------------------------------------------------------------------------
// COMUNICACIÓN DE SALIDA / IMPRESIÓN HACIA PYTHON (VÍA BLE)
//---------------------------------------------------------------------------------------------------------------------------
// Este bloque implementa el mecanismo de "print" del lenguaje del robot.
//
// Concepto clave:
// - El programa NO envía mensajes carácter por carácter.
// - Se construye una cadena acumulada en bufferSalidaBle.
// - El envío real ocurre únicamente al ejecutar FIN_LINEA.
//
// Esto replica el comportamiento típico de:
//   imprimir(...) + fin_linea
// pero adaptado a un enlace BLE (no streaming).
//
// Ventajas del diseño:
// - Reduce la cantidad de paquetes BLE enviados.
// - Evita saturar el canal BLE con mensajes pequeños.
// - Permite construir mensajes mixtos (literales + variables).
//---------------------------------------------------------------------------------------------------------------------------
//---------------------------------------------------------------------------------------------------------------------------
// Envía un mensaje completo al cliente Python vía BLE.
//
// Condiciones:
// - Debe existir una conexión BLE activa (conexionBle).
// - El characteristic BLE debe estar inicializado.
//
// Funcionamiento:
// - setValue(): carga el string completo en la característica.
// - notify(): envía la notificación al cliente suscripto.
//
// Nota:
// - Se usa c_str() porque BLECharacteristic trabaja con char*.
// - No hay fragmentación manual: se asume que el mensaje entra en el MTU BLE.
//---------------------------------------------------------------------------------------------------------------------------
void enviarMensajeAPython(String _mensaje) {
  if (conexionBle && pCharacteristic) {
    pCharacteristic->setValue(_mensaje.c_str());
    pCharacteristic->notify();
  }
}

//---------------------------------------------------------------------------------------------------------------------------
// Imprime un literal previamente almacenado.
//
// Contexto:
// - Los literales no viajan directamente en vectorPrograma.
// - Se almacenan previamente en textoImprimir[] durante la carga del programa.
// - _indice es el índice dentro de textoImprimir.
//
// Flujo:
// - Verifica que el índice sea válido.
// - Concatena el texto al buffer de salida BLE.
//
// Importante:
// - NO envía nada todavía.
// - Solo acumula texto hasta que llegue FIN_LINEA.
//---------------------------------------------------------------------------------------------------------------------------
void imprimirLit(int _indice) {
  if (_indice < cantTextoImprimir) {
    bufferSalidaBle += textoImprimir[_indice];
  }
}

//---------------------------------------------------------------------------------------------------------------------------
// Imprime el valor de una variable del programa.
//
// Flujo:
// - Verifica que el índice de variable sea válido.
// - Convierte el valor entero a String.
// - Lo concatena al buffer de salida.
//
// Nota:
// - La doble llamada a validarVariablePro() es redundante pero se mantiene:
//   • garantiza comportamiento idéntico al código original,
//   • evita riesgos al modificar una sección ya estable.
//---------------------------------------------------------------------------------------------------------------------------
void imprimirVar(int _variable) {
  if (validarVariablePro(_variable)) {
    if (validarVariablePro(_variable)) {
      bufferSalidaBle += floatAString2(variablesPrograma[_variable]);
    }
  }
}

//---------------------------------------------------------------------------------------------------------------------------
// Finaliza la línea de impresión y envía el mensaje acumulado.
//
// Flujo completo:
//   1) Pequeña pausa inicial (delayPropio) para sincronización.
//   2) Si el buffer no está vacío:
//        - Envía el mensaje completo vía BLE.
//   3) Limpia el buffer para la próxima línea.
//   4) Pausa final.
//
// Motivos de diseño:
// - Los delays reducen colisiones con:
//     • ejecución del programa,
//     • recepción BLE,
//     • render de UI del lado Python.
// - Evita mensajes vacíos innecesarios.
//
// Este método marca el "commit" del print.
//---------------------------------------------------------------------------------------------------------------------------
void finLinea() {
  delayPropio(25);
  //Serial.println("I");
  if (bufferSalidaBle.length() > 0) {
    //Serial.println(bufferSalidaBle);
    enviarMensajeAPython(bufferSalidaBle);
  }
  bufferSalidaBle = "";
  delayPropio(25);
}
//---------------------------------------------------------------------------------------------------------------------------
