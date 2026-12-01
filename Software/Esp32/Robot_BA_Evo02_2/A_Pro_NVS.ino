void leerProgramaVNS() {
  // -----------------------------------------------------------------------------------------
  // FUNCIÓN: leerProgramaVNS()
  // -----------------------------------------------------------------------------------------
  // Rol: leer desde NVS (flash interna del ESP32) el último "programa" guardado y cargarlo en RAM.
  //
  // Diseño general:
  //  - Se guarda el programa en NVS como un bloque binario (bytes) bajo:
  //      namespace = NVS_NAMESPACE ("programa")
  //      key       = PROGRAMA_KEY  ("vector")
  //
  //  - El bloque guardado es del tamaño fijo MAX_VECTOR_PROGRAMA * sizeof(uint8_t).
  //    Esto implica que SIEMPRE se escribe/lee el mismo tamaño, aunque el programa real sea más corto.
  //
  //  - Una vez leído, se busca dentro de vectorDatosBle[] el "cierre" triple 254 254 254
  //    para reconstruir indiceVectorBle (longitud lógica del mensaje).
  //
  //  - Luego se marca esProgramaVNS = true y se llama analisisBle().
  //    Esto reutiliza exactamente el mismo pipeline que cuando llega un programa por BLE:
  //      vectorDatosBle[] + indiceVectorBle --> pasaBleAPrograma() --> analisisModo() --> etc.
  //
  // Ventajas de este diseño:
  //  - No duplicás lógica de parseo: NVS y BLE usan el mismo formato de mensaje "crudo".
  //
  //
  //  - Se abre Preferences en modo lectura (true): protege de escrituras accidentales.
  // -----------------------------------------------------------------------------------------

  // Abre NVS en modo "read-only" (true).
  // Si falla, se aborta: no hay memoria disponible o el namespace no existe.
  if (!objetoVNS.begin(NVS_NAMESPACE, true)) {
    //Serial.println("[ERROR] No se pudo iniciar la NVS en modo lectura.");
    return;
  }

  // Tamaño total fijo a leer (no depende del tamaño real del programa).
  // auxTamano en bytes.
  int auxTamano = MAX_VECTOR_PROGRAMA * sizeof(uint8_t);

  // Lee el bloque asociado a PROGRAMA_KEY dentro del namespace.
  // Destino: vectorDatosBle (se reutiliza el mismo buffer que BLE).
  //
  // NOTA: getBytes devuelve la cantidad de bytes efectivamente leídos.
  // Puede ser menor si la clave no existe o si guardaste menos bytes en otra versión.
  for (int i = 0; i < MAX_VECTOR_PROGRAMA; i++)vectorDatosBle[i] = 0;

  size_t bytes_leidos = objetoVNS.getBytes(
                          PROGRAMA_KEY,
                          vectorDatosBle, // Puntero a la matriz de destino
                          auxTamano        // Tamaño total esperado
                        );
  //Serial.printf("[NVS] Bytes leídos: %zu\n", bytes_leidos);

  // Cierra la sesión con NVS (libera recursos internos).
  objetoVNS.end();

  // -----------------------------------------------------------------------------------------
  // Reconstrucción del tamaño lógico del frame
  // -----------------------------------------------------------------------------------------
  // El programa está almacenado con el mismo formato que el mensaje BLE:
  //   ...payload... + cierre triple (254 254 254)
  //
  // Se busca el primer lugar donde aparecen tres 254 consecutivos y se toma ese índice como "fin".
  // OJO: se busca hasta MAX_VECTOR_PROGRAMA - 3 para poder leer i+1 e i+2 sin pasarse.
  //
  // Comentario importante:
  //  - Se asigna indiceVectorBle = i (posición del primer 254 del cierre).
  //  - En otras partes (pasaBleAPrograma) se asume finMensajeBle = indiceVectorBle - 3.
  //    Esto implica que indiceVectorBle se considera como "fin del payload + 1?" según cómo lo armes.
  //    Acá lo importante: el pipeline ya está calibrado para este valor.
  // -----------------------------------------------------------------------------------------

  for (int i = 0; i <  MAX_VECTOR_PROGRAMA - 3 ; i++ ) {
    if (vectorDatosBle[i] == 254 && vectorDatosBle[i + 1] == 254 && vectorDatosBle[i + 2] == 254) {
      indiceVectorBle = i + 3;
      break;
    }
  }

  // Marca que el "programa" fue cargado desde NVS.
  // Esto se usa en analisisBle() para NO re-escribir inmediatamente el mismo programa en NVS.
  esProgramaVNS = true;

  // Reutiliza el flujo estándar: interpreta vectorDatosBle[] como si hubiera llegado por BLE.
  // Esto:
  //  - decodifica el programa en vectorPrograma[][]
  //  - analiza modo y reconfigura hardware si corresponde
  //  - deja el sistema listo con hayPrograma=true y programaEnPlay=false
  analisisBle();
}

//-----------------------------------------------------------------------------------------
void escribirProgramaVNS() {
  // -----------------------------------------------------------------------------------------
  // FUNCIÓN: escribirProgramaVNS()
  // -----------------------------------------------------------------------------------------
  // Rol: persistir en NVS el "frame" actual contenido en vectorDatosBle[].
  //
  // Decisión de diseño:
  //  - Se escribe SIEMPRE un bloque fijo de MAX_VECTOR_PROGRAMA bytes.
  //    Aunque el programa real ocupe menos, se guarda completo.
  // Ventaja:
  //  - Simplicidad: leer/escribir siempre el mismo tamaño, sin guardar metadata de longitud.
  // Desventaja:
  //  - Se escribe más flash de la necesaria (más desgaste a largo plazo, aunque NVS wear-leveling ayuda).
  //
  // -----------------------------------------------------------------------------------------

  // Abre NVS en modo lectura/escritura (false).
  if (!objetoVNS.begin(NVS_NAMESPACE, false)) {
    Serial.println("[ERROR] No se pudo iniciar la NVS.");
    return;
  }

  // Tamaño fijo a escribir (en bytes).
  int auxTamano = MAX_VECTOR_PROGRAMA * sizeof(uint8_t);

  // Escribe bloque binario completo bajo la clave PROGRAMA_KEY.
  // putBytes devuelve cuántos bytes efectivamente se escribieron.
  size_t bytes_escritos = objetoVNS.putBytes(
                            PROGRAMA_KEY,
                            vectorDatosBle,
                            auxTamano
                          );

  // Cierra NVS.
  objetoVNS.end();

  //Serial.printf("[NVS] Bytes escritos: %zu\n", bytes_escritos);
  //leerProgramaVNS();
}

//-----------------------------------------------------------------------------------------
void borrarProgramaVNS() {
  // -----------------------------------------------------------------------------------------
  // FUNCIÓN: borrarProgramaVNS()
  // -----------------------------------------------------------------------------------------
  // Rol: eliminar de NVS el programa guardado (la clave PROGRAMA_KEY).
  //
  // Uso típico:
  //  - Reset de memoria: dejar el robot sin programa persistente.
  //  - Diagnóstico: si un programa corrupto se guarda en NVS, permite "limpiar".
  //
  // Nota:
  //  - remove(PROGRAMA_KEY) borra la entrada asociada a esa clave, no todo el namespace.
  //  - Si la clave no existía, remove devuelve false.
  // -----------------------------------------------------------------------------------------

  // Asegúrate de usar el mismo namespace que usas para escribir/leer
  if (!objetoVNS.begin(NVS_NAMESPACE, false)) {
    Serial.println("[ERROR] No se pudo iniciar la NVS para borrado.");
    return;
  }

  // **USAR EL MÉTODO ERASE()**
  // En Preferences, el método correcto para borrar una clave es remove(key).
  // Esto libera el registro en NVS (internamente se maneja con wear-leveling).
  if (objetoVNS.remove(PROGRAMA_KEY)) {
    Serial.println("[NVS] Clave PROGRAMA_KEY borrada exitosamente.");
  } else {
    // Esto incluye el caso en que la clave no existía
    Serial.println("[NVS] No se pudo borrar la clave PROGRAMA_KEY o no existía.");
  }

  objetoVNS.end();
}
