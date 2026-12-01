void ejecutarAccionEnTiempoReal() {
  // -----------------------------------------------------------------------------------------
  // FUNCIÓN: ejecutarAccionEnTiempoReal()
  // -----------------------------------------------------------------------------------------
  // Rol: ejecutar UNA acción inmediata recibida por BLE cuando el robot está en MODO_TIEMPO_REAL.
  //
  // Entrada principal:
  //   - accionTiempoReal (opcode) viene de vectorDatosBle[POS_ACCION] en analisisBle().
  //   - Los argumentos (pixel, RGB, cara, etc.) se leen desde posiciones fijas del frame BLE:
  //       POS_PIXEL, POS_R, POS_G, POS_B, etc.
  //
  // Decisión de diseño importante:
  //   - Si el robot estaba ejecutando un programa (hayPrograma && programaEnPlay),
  //     al recibir una acción en tiempo real se detiene TODO el programa primero.
  //     Esto evita conflictos (dos "fuentes" mandando motores/pixeles al mismo tiempo).
  //
  // Side-effects típicos:
  //   - Puede detener el intérprete de programa.
  //   - Puede prender/apagar motores (continuo), pixels, y/o cambiar cara.
  //   - Puede escribir/actualizar pantalla OLED como feedback al usuario.
  //
  // -----------------------------------------------------------------------------------------

  //Serial.println("Tiempo Real");

  // Si estaba corriendo un programa, se prioriza el "tiempo real":
  //  - se corta el play
  //  - se informa por OLED
  //  - se resetea el índice del programa (vuelve al inicio)
  //  - se apagan timers de motores y se detienen motores (estado seguro)
  if (hayPrograma && programaEnPlay ) {
        programaEnPlay = false;
        mostrarPantalla("", "Detener", "Programa");
        indicePrograma = 0;
        apagoTimersMotores(); //Apago tiemes de motores
        pararMotores();
    }

  //Serial.println(accionTiempoReal);

  // -----------------------------------------------------------------------------------------
  // Dispatcher de acciones: cada case ejecuta una acción directa (sin pasar por el intérprete).
  // En general, las acciones de movimiento usan:
  //   motorDerechaContinuoLit(direccion, distancia?, velocidad)
  //   motorIzquierdaContinuoLit(direccion, distancia?, velocidad)
  //
  // Nota: en estos casos "Lit" se usan parámetros fijos, velocidad 100.
  // El segundo parámetro "0" sugiere:
  //   - o bien "tiempo/distancia = 0 => continuo indefinido"
  //   - o bien un placeholder sin uso en continuo
  // Eso depende de tu implementación de motorDerechaContinuoLit().
  // -----------------------------------------------------------------------------------------
  switch (accionTiempoReal) {

    // ==========================
    // MOVIMIENTO BÁSICO (CONTINUO)
    // ==========================
    case ADELANTE_LIT:
      // Acción inmediata: ambos motores hacia adelante a velocidad fija 100.
      // Ideal para control manual (joystick / botones).
      //Serial.println("ADELANTE_LIT");
      motorDerechaContinuoLit(MOTOR_ADELANTE, 0, 100, 0);
      motorIzquierdaContinuoLit(MOTOR_ADELANTE, 0, 100, 0);
      break;

    case ATRAS_LIT:
      // Ambos motores hacia atrás.
      //Serial.println("ATRAS_LIT");
      motorDerechaContinuoLit(MOTOR_ATRAS, 0, 100, 0);
      motorIzquierdaContinuoLit(MOTOR_ATRAS, 0, 100, 0);
      break;

    case DERECHA_LIT:
      // Giro sobre el eje: rueda derecha atrás + rueda izquierda adelante.
      // Esto produce giro "en el lugar" (tipo tanque).
      ///Serial.println("DERECHA_LIT");
      motorDerechaContinuoLit(MOTOR_ADELANTE, 0, 100, 0);
      motorIzquierdaContinuoLit(MOTOR_ATRAS, 0, 100, 0);
      break;

    case IZQUIERDA_LIT:
      // Giro sobre el eje contrario: derecha adelante + izquierda atrás.
      //Serial.println("IZQUIERDA_LIT");
      motorDerechaContinuoLit(MOTOR_ATRAS, 0, 100, 0);
      motorIzquierdaContinuoLit(MOTOR_ADELANTE, 0, 100, 0);
      break;

    case PARAR:
      // STOP inmediato: importante como acción de seguridad.
      // Ideal para botón "detener" en control manual.
      //Serial.println("PARAR");
      pararMotores();
      break;

    // ==========================
    // TEMPORIZACIÓN (BLOQUEANTE)
    // ==========================
    case  PAUSA_LIT:
      // Ejecuta una pausa fija.
      // OJO: si pausaLit() usa delay, esto BLOQUEA loop() y puede afectar:
      //  - recepción BLE fluida (según tu diseño)
      //  - control de rampas/timers
      // En modo tiempo real a veces está bien (acción puntual), pero es a tener en cuenta.
      //Serial.println("PAUSA LIT");
      pausaLit(3, 232, 0);
      break;

    // ==========================
    // PIXELES / MATRIZ LED
    // ==========================
    case UNPIXEL_LIT_LIT_LIT_LIT:
      // Setea un solo pixel (índice) con un color RGB literal del frame BLE.
      // POS_PIXEL: índice del pixel (0..63)
      // POS_R/G/B: componentes color (0..255)
      //
      // Requiere que el objeto NeoPixel esté inicializado (modoPinPixel()).
      unPixelLitLitLitLit(
        vectorDatosBle[POS_PIXEL],
        vectorDatosBle[POS_R],
        vectorDatosBle[POS_G],
        vectorDatosBle[POS_B]
      );
      break;

    case LISTA_PIXELES:
      // Aplica una lista de pixeles (probablemente desde vectorDatosBle con formato especial).
      // Usado para dibujar frames completos o patrones.
      //Serial.println("LISTA PIXELES");
      listaPixeles();
      break;

    case FINPIXEL:
      // "Commit" o "show": suele empujar el buffer al hardware (show()) o cerrar un bloque de dibujo.
      // Sirve para enviar varios cambios y recién al final actualizar, evitando parpadeo.
      //Serial.println("FINPIXEL");
      finPixel();
      break;

    // ==========================
    // CARAS (MATRIZ 8x8) + COLOR
    // ==========================
    case COLORCARA_LIT_LIT_LIT:
      // Ajusta color global de la cara (RGB) y luego dibuja la cara actual.
      // Aquí se usan posiciones fijas 6,7,8 (equivalentes a POS_PIXEL/R/G/B en otros casos),
      // pero ojo: acá no se usan los defines POS_R/G/B; se usa directo [6],[7],[8].
      //
      // Requiere que:
      //  - indiceCara esté correctamente seteado (cara actual)
      //  - dibujarCara() use colorCaraR/G/B o similar internamente
      //Serial.println("LISTA PIXELES");
      colorCaraLitLitLit(vectorDatosBle[6], vectorDatosBle[7],vectorDatosBle[8]);
      dibujarCara (indiceCara);
      break;

    case CARA_LIT:
      // Cambia la cara a mostrar por índice (probablemente 0..7) recibido en vectorDatosBle[6].
      // La función caraLit() posiblemente setea indiceCara y/o llama dibujarCara().
      //Serial.println("FINPIXEL");
      caraLit(vectorDatosBle[6]);
      break;

    // Si llega un opcode no contemplado:
    // - no se hace nada
    // - se mantiene el estado actual (motores/pixeles/cara)
    // Esto evita acciones inesperadas, pero también oculta errores de protocolo.
  }
}
