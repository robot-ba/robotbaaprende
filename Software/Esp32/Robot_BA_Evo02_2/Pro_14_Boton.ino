///Control del boton en modo programa---------------------------------
/// Esta rutina implementa el control del botón físico para iniciar/detener
/// la ejecución de un "programa" almacenado en memoria.
///
/// Comportamiento general:
/// - Detecta flanco de "apretar" usando la variable `botonApretado` como latch
///   (evita re-disparos mientras el botón sigue presionado).
/// - Si el programa está corriendo (`programaEnPlay == true`), lo detiene de forma segura:
///     * desactiva play
///     * resetea índice
///     * apaga timers (PAP) y detiene motores (PAP o CC)
///     * espera a que el usuario suelte el botón (bloquea hasta soltar)
/// - Si el programa está detenido, lo inicia:
///     * activa play, limpia bandera de fin
///     * resetea índice
///     * actualiza pantalla
///     * espera suelta de botón y agrega un delay “de arranque”
///
/// Notas de diseño (sin tocar tu lógica):
/// - `delayPropio()` no es un delay "tonto": mientras espera llama a
///   `controlMovimientoContinuoCC()`, o sea, mantiene vivo el control de aceleración
///   en motores CC durante las pausas.
/// - El `while(digitalRead(PIN_Boton))` hace "espera activa" hasta soltar el botón,
///   garantizando que una sola pulsación no genere un doble toggle.
/// - Los Serial.println("Apreto Boton"/"Solto Boton") sirven como trazas de depuración
///   para ver eventos reales de pulsación en el monitor.
///-----------------------------------------------------------------------------------
void controlBotonPrograma() {

  //---------------------------------------------------------------------------------
  // Lectura del botón:
  // Si el pin está en HIGH (asumiendo pull-down o lógica invertida según tu hardware),
  // significa que el botón está presionado.
  //---------------------------------------------------------------------------------
  if (digitalRead(PIN_Boton)) {

    //-----------------------------------------------------------------------------
    // Flanco de subida "lógico": entra solo una vez por pulsación,
    // gracias a la bandera botonApretado.
    //-----------------------------------------------------------------------------
    if (botonApretado == false) {
      Serial.println("Apreto Boton");

      // Pequeño debounce / anti-rebote (manteniendo tareas internas con delayPropio)
      delayPropio(100);

      botonApretado = true;

      //-----------------------------------------------------------------------------
      // Si el programa estaba corriendo => DETENER
      //-----------------------------------------------------------------------------
      if (programaEnPlay) {
        programaEnPlay = false;

        // Feedback al usuario
        mostrarPantalla("", "Programa", "detenido");
        enviarMensajeAPython("Programa detenido");

        // Reinicia ejecución y asegura detener todo
        indicePrograma = 0;
        apagoTimersMotores(); //Apago tiemes de motores (relevante en PAP)
        pararMotores();       //Detiene motores (PAP o CC)
        apagarSalidasPWMNormales();

        // Pausa para estabilizar la transición a "detenido"
        delayPropio(500);

        // Espera activa hasta que el usuario SUELTE el botón
        // (evita que la misma pulsación vuelva a disparar el toggle)
        while (digitalRead(PIN_Boton)) {
          delayPropio(10);
        }

      //-----------------------------------------------------------------------------
      // Si el programa estaba detenido => INICIAR
      //-----------------------------------------------------------------------------
      } else {
        programaEnPlay = true;
        finPrograma = false;   // habilita que controlPrograma vuelva a avanzar
        indicePrograma = 0;    // arranca desde el inicio

        // Feedback al usuario
        mostrarPantalla("", "Ejecutando", "programa");
        enviarMensajeAPython("Ejecutando programa");
        // Pequeña pausa de UI/arranque
        delayPropio(500);

        // Igual que en detener: espera activa hasta soltar el botón
        while (digitalRead(PIN_Boton)) {
          delayPropio(10);
        }

        // Delay extra de "margen" antes de comenzar a ejecutar instrucciones
        // (útil para evitar que una pulsación inmediata afecte la ejecución)
        delayPropio(1000);
      }

      // Mini delay final para suavizar rebotes/latencias
      delayPropio(10);
    }

  } else {
    //-----------------------------------------------------------------------------
    // Rama "botón NO presionado".
    // Si la bandera decía que estaba apretado y ahora no, detectamos "soltó botón".
    //-----------------------------------------------------------------------------
    if (botonApretado == true) {
      Serial.println("Solto Boton");

      // Debounce de liberación
      delayPropio(100);

      botonApretado = false;
    }
  }
}
