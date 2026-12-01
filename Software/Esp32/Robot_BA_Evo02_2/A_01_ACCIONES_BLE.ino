void debugProgramaRecibido();

// -----------------------------------------------------------------------------------------
// Protección contra una carrera BLE entre CARGAR PROGRAMA y PLAY/STOP.
// App Inventor termina de enviar el programa y, 2 s después, envía PLAY.
// Si el ESP32 todavía está procesando el programa, el callback BLE corre en otra tarea
// y antes podía sobrescribir/perder esa orden. Estas banderas la dejan pendiente.
// -----------------------------------------------------------------------------------------
volatile bool procesandoMensajeBle = false;
volatile bool ejecutarProgramaPendiente = false;
volatile bool detenerProgramaPendiente = false;

void analisisBle() {
  /*Funcion que se ejecuta cuando un mensaje Ble llego completo.
    Se analiza si en programa o tiempo real.
    El modo del robot.
  */

  // -----------------------------------------------------------------------------------------
  // FUNCIÓN: analisisBle()
  // -----------------------------------------------------------------------------------------
  // Rol: "dispatcher" principal del protocolo BLE una vez que el callback BLE armó un mensaje completo.
  //
  // Punto clave del diseño:
  //  - MiCharacteristicCallbacks arma vectorDatosBle[] e indiceVectorBle.
  //  - Cuando detecta el cierre (triple 254 / cierre tablet), setea hayNuevoMensaje=true.
  //  - loop() detecta hayNuevoMensaje y llama a analisisBle().
  //
  // Decisiones de protocolo (según POS_MODO_PROGRAMA):
  //  - Si llega un mensaje con MODO_PROGRAMA => contiene un "programa" completo (bytecode) + modo robot.
  //  - Si llega EJECUTAR_PROGRAMA => orden de empezar a ejecutar el programa ya cargado.
  //  - Si llega DETENER_PROGRAMA => detener ejecución y apagar actuadores/timers.
  //  - Si llega MODO_TIEMPO_REAL => ejecutar una acción directa (opcode en POS_ACCION).
  //
  // Side-effects:
  //  - Cambia flags globales de modos: esModoPrograma/esModoTiempoReal/esModoEdicion.
  //  - Puede disparar reconfiguración de hardware (analisisModo()).
  //  - Puede escribir NVS (escribirProgramaVNS()) si corresponde.
  //  - Controla estado de pantallas y de motores/pixeles al iniciar ejecución.
  //

  // -----------------------------------------------------------------------------------------

  // Marcamos que vectorDatosBle está siendo consumido. El callback BLE usa esta bandera
  // para NO pisarlo si justo llega PLAY/STOP mientras procesamos un programa.
  procesandoMensajeBle = true;

  // Importante: se baja el flag al entrar para evitar reprocesar el mismo mensaje.
  hayNuevoMensaje = false;

  // -----------------------------------------------------------------------------------------
  // COMPATIBILIDAD CON APP INVENTOR ANTIGUO
  // -----------------------------------------------------------------------------------------
  // La app actual todavía envía 170 para Play y 171 para Stop en un frame corto:
  //   [255,255,255,170,254,254,254]
  //   [255,255,255,171,254,254,254]
  // En el protocolo actual esos comandos son 198 y 199.
  // Esta traducción solo se hace en el campo superior de comando, no dentro del programa.
  if (indiceVectorBle == 7 && vectorDatosBle[0] == ENCABEZADO_SERIAL && vectorDatosBle[1] == ENCABEZADO_SERIAL && vectorDatosBle[2] == ENCABEZADO_SERIAL && vectorDatosBle[4] == CIERRE_PC_BLE && vectorDatosBle[5] == CIERRE_PC_BLE && vectorDatosBle[6] == CIERRE_PC_BLE) {

    if (vectorDatosBle[POS_MODO_PROGRAMA] == 170) {
      vectorDatosBle[POS_MODO_PROGRAMA] = EJECUTAR_PROGRAMA;
      Serial.println("[TABLET] Play antiguo 170 -> 198");
    } else if (vectorDatosBle[POS_MODO_PROGRAMA] == 171) {
      vectorDatosBle[POS_MODO_PROGRAMA] = DETENER_PROGRAMA;
      Serial.println("[TABLET] Stop antiguo 171 -> 199");
    }
  }

  //Serial.print("antes vectorDatosBle[POS_MODO_PROGRAMA] :");
  //Serial.println(vectorDatosBle[POS_MODO_PROGRAMA]);

  // =========================================================================================
  // 1) MENSAJE: "CARGAR NUEVO PROGRAMA" (bytecode completo)
  // =========================================================================================
  if (vectorDatosBle[POS_MODO_PROGRAMA] == MODO_PROGRAMA) {
    //Serial.println("Nuevo Programa....");
    //Serial.print("indiceVectorBle : ");
    //Serial.println(indiceVectorBle);

    // Se exige longitud mínima: el mensaje de programa tiene encabezados + campos fijos.
    // El "8" coincide con la lógica de pasaBleAPrograma(): tamMensajeBle = indiceVectorBle - 8.
    if (indiceVectorBle > 8) {
      Serial.println("Nuevo Programa ");
      //Serial.print("vectorDatosBle[POS_MODO_ROBOT] : ");
      //Serial.println(vectorDatosBle[POS_MODO_ROBOT]);

      // UI: limpiar OLED antes de cargar el nuevo programa para evitar mensajes viejos.
      borrarPantalla();  ///Borra el contenido de la pantalla oled..

      // Parseo: convierte vectorDatosBle (crudo) -> vectorPrograma (lineas x 6 bytes)
      // Además arma textoImprimir[] para literales (IMPRIMIR_LIT, PANTALLA_n_LIT)
      pasaBleAPrograma();  //Funcion que analiza el mensaje Ble y lo trasforma en el programa a segir

      // Configuración hardware según modo: puede cambiar PAP/CC/servos/pixels/ultra/color
      // y reconfigurar pines/timers/canales PWM.
      analisisModo();  //Funcion que analiza si hay cambios de modo robot.

      // Si el programa NO venía desde NVS, se guarda el nuevo en memoria persistente.
      // Esto permite que el robot recuerde el último programa después de reiniciar.
      if (esProgramaVNS == false) escribirProgramaVNS();  ///Funcion que guarda en memoria VNS el programa.

      // -------------------------------------------------------------------------------------
      // Inicialización "limpia" del estado de ejecución de programa
      // -------------------------------------------------------------------------------------
      // Se marca que el próximo ciclo empieza en STOP (programaEnPlay=false).
      // Se setean flags de modo para que loop() ejecute rama de modo programa.
      esProgramaVNS = false;
      programaEnPlay = false;
      esModoPrograma = true;
      esModoTiempoReal = false;
      esModoEdicion = false;

      delayPropio(100);  // Pequeña pausa para estabilidad UI/serial/BLE (según implementación de delayPropio)

      // Respuesta a la interfaz: mensaje "OK" hacia el cliente BLE (probable notify o read)
      bufferSalidaBle = "Programacion exitosa";
      finLinea();  // Suele agregar '\n' y/o enviar el buffer por BLE según tu implementación.

      // Mensaje temporal en OLED confirmando carga.
      mostrarPantallaMemoria(500, "", "Nuevo", "programa");
    }

    // =========================================================================================
    // 2) MENSAJE: "EJECUTAR_PROGRAMA" (play)
    // =========================================================================================
  } else if ((vectorDatosBle[POS_MODO_PROGRAMA] == EJECUTAR_PROGRAMA) || (vectorDatosBle[POS_MODO_PROGRAMA] == EJECUTAR_PROGRAMA_PIXEL)) {
    /*LLego por mensaje Ble la orgen de ejecutar un programa*/
    Serial.println("EJECUTAR_PROGRAMA");

    // Se fuerza el estado inicial visual de pixeles:
    // - brillo default
    // - se aplica brillo
    // - se apagan todos (estado limpio antes de ejecutar)
    if ((vectorDatosBle[POS_MODO_PROGRAMA] == EJECUTAR_PROGRAMA)) {
      brilloPixel = BRILLO_PIXELES;
      brilloPixelesLit(brilloPixel);
      //apagarPixeles();
    }
    // Se apagan timers de motores antes de empezar:
    // Intención: arrancar la ejecución desde cero, sin ISR previas corriendo (evita pasos colgados).
    apagoTimersMotores();  //Apago tiemes de motores

    // Inicializa variables críticas de ejecución del intérprete:
    // - finPrograma: permite que controlPrograma sepa si ya terminó por FIN o error.
    // - programaEnPlay: habilita ejecución en loop()
    // - indicePrograma=0: arranca desde la primera línea.
    finPrograma = false;
    programaEnPlay = true;
    indicePrograma = 0;

    // UI: muestra estado en OLED.
    mostrarPantalla("", "Ejecutando", "programa");

    // =========================================================================================
    // 3) MENSAJE: "DETENER_PROGRAMA" (stop)
    // =========================================================================================
  } else if (vectorDatosBle[POS_MODO_PROGRAMA] == DETENER_PROGRAMA) {
    /*LLego por mensaje Ble la orgen de detener un programa*/
    //Serial.println("DETENER_PROGRAMA");

    // Estado de ejecución:
    // - corta play
    // - resetea indice para que el próximo play empiece desde 0
    programaEnPlay = false;
    indicePrograma = 0;

    // Seguridad: apaga timers y detiene motores para garantizar "robot quieto".
    // Esto es clave en kit educativo: stop debe ser inmediato y seguro.
    apagoTimersMotores();  //Apago timers de motores
    pararMotores();        /// Apago todo tipo de motores

    // =========================================================================================
    // 4) MENSAJE: "MODO_TIEMPO_REAL" (acción directa)
    // =========================================================================================
  } else if (vectorDatosBle[POS_MODO_PROGRAMA] == MODO_TIEMPO_REAL) {
    /*LLego por mensaje Ble con alguna intruccion en tiempo real*/

    //Serial.println("TIEMPO REAL : ");
    //Serial.print("vectorDatosBle[POS_MODO_ROBOT] : ");
    //Serial.println(vectorDatosBle[POS_MODO_ROBOT]);

    // El modo robot puede cambiar en tiempo real (ej: pasar a PAP+Pixel, CC+Pixel, etc.)
    // Se toma el nuevo modo desde el protocolo y se reconfigura.
    nuevoModo = vectorDatosBle[POS_MODO_ROBOT];
    analisisModo();

    // Estado de ejecución:
    // - se asegura que no esté en play de programa
    // - se cambia flags para que loop() NO ejecute controlPrograma()
    programaEnPlay = false;
    esModoPrograma = false;
    esModoTiempoReal = true;

    // Acción: opcode directo en POS_ACCION (ej: ADELANTE_LIT, PIXEL_LIT..., etc.)
    // ejecutarAccionEnTiempoReal() interpreta el opcode + argumentos en vectorDatosBle[]
    accionTiempoReal = vectorDatosBle[POS_ACCION];
    ejecutarAccionEnTiempoReal();
  }

  // El mensaje actual ya fue consumido.
  hayNuevoMensaje = false;

  // A partir de acá vectorDatosBle ya no se necesita para este análisis.
  // Si PLAY/STOP llegó mientras estábamos ocupados, el callback dejó la orden pendiente.
  procesandoMensajeBle = false;

  // STOP tiene prioridad de seguridad sobre PLAY.
  if (detenerProgramaPendiente) {
    detenerProgramaPendiente = false;
    ejecutarProgramaPendiente = false;

    Serial.println("[BLE] STOP pendiente ejecutado despues de procesar mensaje");
    programaEnPlay = false;
    indicePrograma = 0;
    apagoTimersMotores();
    pararMotores();

  } else if (ejecutarProgramaPendiente) {
    ejecutarProgramaPendiente = false;

    // Solo arrancamos si efectivamente quedó un programa válido cargado.
    if (hayPrograma && esModoPrograma) {
      Serial.println("[BLE] PLAY pendiente ejecutado despues de cargar programa");

      brilloPixel = BRILLO_PIXELES;
      brilloPixelesLit(brilloPixel);
      apagoTimersMotores();

      finPrograma = false;
      programaEnPlay = true;
      indicePrograma = 0;

      mostrarPantalla("", "Ejecutando", "programa");
    } else {
      Serial.println("[BLE] PLAY pendiente descartado: no hay programa listo");
    }
  }
}


//---------------------------------------------------------------------------------------------------------------------------
//---------------------------------------------------------------------------------------------------------------------------
void analisisModo() {
  /*Esta funcion analiza si el mensaje Ble contiene una nueva configuracion en el robot*/

  // -----------------------------------------------------------------------------------------
  // FUNCIÓN: analisisModo()
  // -----------------------------------------------------------------------------------------
  // Rol: reconfigura el hardware del robot cuando cambia "modoRobot".
  //
  // Concepto de modo:
  //  - nuevoModo llega desde BLE (vectorDatosBle[POS_MODO_ROBOT]).
  //  - modoRobot es el modo actualmente activo.
  //  - Si difieren, se hace una "transición de modo".
  //
  // Hay dos categorías:
  //  (A) modos < 64: "modos normales" codificados por bits (bitmask).
  //      Se usan 6 bits (0..5) que activan/desactivan módulos:
  //        bit 0: color
  //        bit 1: ultrasonico
  //        bit 2: pixel
  //        bit 3: servos x2
  //        bit 4: servos x4
  //        bit 5: motor continua (inverso: esMotorPAP = !bit5)
  //
  //  (B) modos >= 64: "modos especiales" hardcodeados (más directos).
  //
  // Paso crítico: antes de activar un modo nuevo, se APAGA/DETACHA todo lo que puede quedar colgado:
  //  - Se elimina objeto NeoPixel (libera recursos/RMT)
  //  - Si venías en motor CC, se vuelve a iniciar PAP (para "volver a estado base")
  //  - Se detachean pines PWM (ledcDetachPin) y se resetean canales
  //

  // -----------------------------------------------------------------------------------------

  if (modoRobot != nuevoModo) {

    //Si estoy en motor de continua deshabilito los pwm de los pines de control del driver
    if (!esMotorPAP) {
      inicioMotorPAP();
    }

    //Apago los pwm que estan activos en las salidas
    // NOTA: ledcDetachPin() libera el pin del periférico PWM, devolviéndolo a control GPIO normal.
    // Esto evita que un modo deje "secuestrado" un pin y el siguiente modo no pueda usarlo.
    if (tieneCanalPwm[0]) {
      ledcWrite(CANAL_PWM_0, 0);
      ledcDetachPin(PIN_0);
      tieneCanalPwm[0] = false;
    }

    if (tieneCanalPwm[1]) {
      ledcWrite(CANAL_PWM_1, 0);
      ledcDetachPin(PIN_1);
      tieneCanalPwm[1] = false;
    }

    if (tieneCanalPwm[2]) {
      ledcWrite(CANAL_PWM_2, 0);
      ledcDetachPin(PIN_2);
      tieneCanalPwm[2] = false;
    }

    if (tieneCanalPwm[3]) {
      ledcWrite(CANAL_PWM_3, 0);
      ledcDetachPin(PIN_3);
      tieneCanalPwm[3] = false;
    }

    //Reinicio los canales de PWM, redundante pero efectivo....
    // Idea: vuelve a un "estado conocido" de canales PWM y luego cada modo los reusa según necesite.
    //iniciarCanalesPWM();///reinicio todos los canales y luego depende el modo se van apagando o reconfigurando
    
    ///Imprimo el nuevo modo robot..........
    Serial.print("M O D O : ");
    Serial.println(nuevoModo);


    // Se confirma el modo actual luego del apagado inicial.
    modoRobot = nuevoModo;

    ///Todos los modos menores a 64 son los normales, no especiales
    ///El modo se calcula en las ventana de configuracion de las apps
    if (modoRobot < 64) {
      //Extraigo el modo!
      // bitRead(nuevoModo, n) lee el bit n; se guarda en bitSetupModo[] para referencia/depuración.
      bitSetupModo[0] = boolean(bitRead(nuevoModo, 0));
      bitSetupModo[1] = boolean(bitRead(nuevoModo, 1));
      bitSetupModo[2] = boolean(bitRead(nuevoModo, 2));
      bitSetupModo[3] = boolean(bitRead(nuevoModo, 3));
      bitSetupModo[4] = boolean(bitRead(nuevoModo, 4));
      bitSetupModo[5] = boolean(bitRead(nuevoModo, 5));

      //Establezvos modos.
      // motor PAP es el default: se activa si NO está el bit 5.
      esMotorPAP = !bitSetupModo[5];
      esServosX4 = bitSetupModo[4];
      esServosX2 = bitSetupModo[3];
      esPixelLed = bitSetupModo[2];
      esUltrasonico = bitSetupModo[1];
      esColor = bitSetupModo[0];

      /*Inicio las configuraciones dependiendo el modo */
      if (!esMotorPAP) {
        // Si el modo pide motor CC, se inicializa driver PWM/puentes H y rampas.
        inicioMotorContinua();
      }

      // Prioridad de periféricos:
      // - Si esServosX4: se configura ese modo y NO se ejecutan los otros del else.
      // - Si no, se permite configurar X2 y además pixels/ultra/color.
      // Esto parece una decisión de hardware: X4 ocupa pines/canales que excluyen el resto.
      if (esServosX4) {
        Serial.println("esServosX4");
        modoPinServoX4();
      } else {
        if (esServosX2) {
          Serial.println("esServosX2");
          modoPinServoX2();
        }

        //reinicio la matriz y objeto de modo pixel cuando cambio de modo pixel
        if (esPixelLed) {
          Serial.println("esPixelLed");
          // Solo inicializar si todavía no existe la matriz.
          if (pixeles == nullptr) {
            modoPinPixel();
          }

        } else {
          // Al salir del modo píxeles, apagar y liberar.
          if (pixeles != nullptr) {
            apagarPixeles();
            eliminarObjetoPixel();
          }
        }


        if (esUltrasonico) {
          Serial.println("esUltrasonico");
          modoPinUltrasonico();
        }
        if (esColor) {
          Serial.println("esColor");
          modoPinColor();
        }
      }
    } else {
      //Modos especiales...los que se defiene en la apps en forma directa.
      //Se podria hacer con el calculo tambien, pero asi es directo. Redundante y funcional
      if (modoRobot == 64) {
        //Paso a paso en tiempo real con pixeles
        // Este modo fuerza dos módulos específicos, independientemente de bits.
        // Útil para apps "rápidas" o demos.
        esMotorPAP = true;
        esPixelLed = true;
        esServosX4 = false;
        esServosX2 = false;
        esUltrasonico = false;
        esColor = false;    

        inicioMotorPAP();
        if (pixeles == nullptr) {
          modoPinPixel();
        }

      } else if (modoRobot == 65) {
        //Motor de continua en tiempo real con pixeles
        esMotorPAP = false;
        esPixelLed = true;
        esServosX4 = false;
        esServosX2 = false;
        esUltrasonico = false;
        esColor = false;    

        inicioMotorContinua();
        if (pixeles == nullptr) {
          modoPinPixel();
        }
      }
    }
    ///inicio los pwm en los pines sinuno especial
    iniciarCanalesPWM();
  }
}

//---------------------------------------------------------------------------------------------------------------------------
//---------------------------------------------------------------------------------------------------------------------------
void pasaBleAPrograma() {
  ////Esta funcion copia el programa que llego al serial en forma correcta a la memoria del programa real

  // -----------------------------------------------------------------------------------------
  // FUNCIÓN: pasaBleAPrograma()
  // -----------------------------------------------------------------------------------------
  // Rol: convertir el mensaje BLE crudo (vectorDatosBle[]) en una estructura de programa ejecutable:
  //   - vectorPrograma[linea][6] : opcode + argumentos (formato fijo TAMANO_PROTOCOLO=6)
  //   - textoImprimir[] : almacén de literales (strings) para instrucciones IMPRIMIR_LIT y PANTALLA_n_LIT
  //
  // ¿Por qué existe textoImprimir[]?
  //  - El protocolo base es de instrucciones fijas de 6 bytes.
  //  - Pero los literales son de longitud variable (N caracteres).
  //  - Entonces el mensaje BLE codifica: [OP_IMPRIMIR_LIT][N][char0][char1]...[charN-1]
  //  - Esta función extrae ese literal y lo guarda como String en textoImprimir[cantTextoImprimir].
  //  - En la línea del programa guarda solo:
  //      vectorPrograma[linea][0] = OP_IMPRIMIR_LIT (o PANTALLA_n_LIT)
  //      vectorPrograma[linea][1] = índice del literal dentro de textoImprimir[]
  //    y el resto en 0.
  //
  // Esto hace al intérprete MUY simple:
  //  - cada línea siempre tiene tamaño 6
  //  - para imprimir, se resuelve el string por índice
  //
  // Datos del mensaje BLE:
  //  - indiceVectorBle: longitud total acumulada (incluye encabezados y cierre)
  //  - inicioMensajeBle = 5 y finMensajeBle = indiceVectorBle - 3:
  //      se asume estructura: [..header..][payload desde 5][..cierre triple..]
  //      y que el payload está alineado a bloques de 6 bytes SALVO literales, que rompen esa alineación.
  //
  // -----------------------------------------------------------------------------------------

  ///Borro programa viejo
  hayPrograma = true;
  // Se limpia la matriz completa para evitar que queden restos de programas anteriores.
  for (int i = 0; i < MAX_LINEAS_PROGRAMA; i++) {
    for (int j = 0; j < TAMANO_PROTOCOLO; j++) {
      vectorPrograma[i][j] = 0;
    }
  }
  //------------------------------------------------------
  ///Borro variables viejas
  for (int i = 0; i < MAX_VARIABLES_PROGRAMA; i++) {
    variablesPrograma[i] = 0;
  }
  //------------------------------------------------------
  //Borro bucles viejos
  for (int i = 0; i < CANT_MAX_REPETIR; i++) {
    for (int j = 0; j < 3; j++) {
      bucleRepetir[i][j] = 0;
    }
  }
  for (int i = 0; i < CANT_MAX_MIENTRAS; i++) {
    bucleMientras[i] = 0;
  }

  //------------------------------------------------------
  //Borro literales para imprimir viejos
  for (int i = 0; i < CANT_MAX_TEXTO_IMPRIMIR; i++) {
    textoImprimir[i] = "";
  }

  //------------------------------------------------------
  ///Inicializo las variables del control de programa
  cantTextoImprimir = 0;
  cantLineasPrograma = 0;
  cantVariablesPrograma = 0;
  contadorSiAnidados = 0;
  contadorRepetirAnidados = 0;
  contadorMientrasAnidados = 0;
  indicePrograma = 0;
  finPrograma = false;

  //-------------------------------------------------------------------------------------------------------------------------------
  /*Copio el vector nuevo al vercor del programa pero miro si hay literales para imprimir porque estos
    tiene un formato diferente que el protocolo...
    LLega un codigo IMPRIMIR_LIT y la cantidad de literales y luego un byte por caracter.
    Ests literales se guardan en el vector textoImprimir y el la linea del programa se el
    codigo IMPRIMIR_LIT y el indice cantTextoImprimir de donde se encuentra ese literal en
    el vector textoImprimir[cantTextoImprimir]*/

  // Se toma el modo robot desde el mensaje recibido.
  // Esto permite que analisisBle()->analisisModo() reconfigure hardware según el programa cargado.
  nuevoModo = vectorDatosBle[POS_MODO_ROBOT];  ///tomo del protocolo el modo del robot

  int auxIndiceLinea = 0;  // contador de líneas decodificadas
  int auxIndiceDato = 0;   // (no se usa en este bloque; probablemente quedó de versión anterior)

  // tamMensajeBle: longitud "útil" del payload sin encabezados y sin cierre.
  // El "-8" coincide con: 3 bytes encabezado + campos fijos + 3 bytes cierre (según tu protocolo).
  tamMensajeBle = indiceVectorBle - 8;

  // Índices duros del payload:
  // - inicioMensajeBle=5: desde aquí empieza la primera instrucción u opcode.
  // - finMensajeBle = indiceVectorBle-3: excluye el triple cierre 254/254/254.
  // Estos números dependen completamente del formato del mensaje y no deben cambiarse sin cambiar el emisor.
  int inicioMensajeBle = 5;
  int finMensajeBle = indiceVectorBle - 3;

  // Recorre el payload "en pasos" de TAMANO_PROTOCOLO (6 bytes).
  // OJO: cuando aparece literal, el bloque rompe la alineación y se corrige con el ajuste de i.
  for (int i = inicioMensajeBle; i < finMensajeBle; i += TAMANO_PROTOCOLO) {  ///Recorre el vector serial

    // Caso 1: instrucciones con literal de longitud variable.
    // Incluye: imprimir en serial y escribir líneas del OLED.
    if (vectorDatosBle[i] == IMPRIMIR_LIT || vectorDatosBle[i] == PANTALLA_1_LIT || vectorDatosBle[i] == PANTALLA_2_LIT || vectorDatosBle[i] == PANTALLA_3_LIT) {  //si es un literal para imprimir
      int inicioImprimir = i;                                                                                                                                      // (no se usa luego; útil para debug/análisis)

      if (cantTextoImprimir < CANT_MAX_TEXTO_IMPRIMIR) {

        // Inicializa el string del literal.
        textoImprimir[cantTextoImprimir] = "";

        // vectorDatosBle[i+1] contiene N: cantidad de caracteres que siguen.
        // Se copian N bytes como chars y se concatenan en String.
        for (int j = 0; j < vectorDatosBle[i + 1]; j++) {  ///recorro los siguientes byte para copiar los literales
          textoImprimir[cantTextoImprimir] += (char)vectorDatosBle[i + 2 + j];
        }

        /*Serial.print("A Texto: ");
        Serial.print(cantTextoImprimir);
        Serial.print(" : ");
        Serial.println(textoImprimir[cantTextoImprimir]);*/

        // Guarda la instrucción en el programa, pero en lugar del literal guarda el índice del literal.
        for (int j = 0; j < TAMANO_PROTOCOLO; j++) {
          vectorPrograma[auxIndiceLinea][j] = 0;
        }

        vectorPrograma[auxIndiceLinea][0] = vectorDatosBle[i];  // opcode imprimir / pantalla
        vectorPrograma[auxIndiceLinea][1] = cantTextoImprimir;  // referencia a textoImprimir[]

        auxIndiceLinea++;
        cantTextoImprimir++;

        // Ajuste del índice i:
        // Consumimos 2 bytes de cabecera del literal (opcode + N) y N bytes de texto.
        // Como el for() va a sumar +TAMANO_PROTOCOLO al final, acá se corrige para quedar alineado.
        // Fórmula:
        //   i += (2 + N) - TAMANO_PROTOCOLO
        // Si N es grande, i avanza más (salta el texto completo).
        // Si N es pequeño, i puede incluso retroceder menos de 6 (pero nunca debería ser negativo).
        i += 2 + vectorDatosBle[i + 1] - TAMANO_PROTOCOLO;
      }

      // Si cantTextoImprimir excede el máximo, el literal se ignora: el programa pierde ese texto.
      // Esto no rompe compilación, pero sí cambia comportamiento visible.

    } else {  ///no es imprimir - esntonces solo guardo el programa del vector serial al vector del programa

      // Caso 2: instrucción normal de tamaño fijo (8 bytes).
      // Se copia tal cual al vectorPrograma.
      for (int j = 0; j < TAMANO_PROTOCOLO; j++) {
        vectorPrograma[auxIndiceLinea][j] = vectorDatosBle[i + j];
      }

      auxIndiceLinea++;
    }
  }

  // Cantidad total de líneas decodificadas (programa real a ejecutar).
  cantLineasPrograma = auxIndiceLinea;

  debugProgramaRecibido();

  //Serial.print("cantLineasPrograma: ");Serial.println(auxIndiceLinea);

  // Limpia tabla de repetir nuevamente (redundante, pero asegura estado limpio si hubo parse parcial).
  for (int i = 0; i < CANT_MAX_REPETIR; i++) {
    for (int j = 0; j < 3; j++) {
      bucleRepetir[i][j] = 0;
    }
  }

  hayRepetir = false;
  contadorSiAnidados = 0;
  contadorRepetirAnidados = 0;

  // Post-procesos del programa:
  // - buscaVariables(): detecta cuántas variables se usan y valida índices.
  // - buscaLoop(): detecta el loop principal (LOOP/FIN_LOOP) y setea índices.
  // Estos pasos son claves para que controlPrograma() pueda saltar/iterar correctamente.
  buscaVariables();
  buscaLoop();
}


//---------------------------------------------------------------------------------------------------------------------------
// Debug del protocolo nuevo.
// Imprime por Serial cada línea recibida en bloques de 8 bytes.
void debugProgramaRecibido() {
  Serial.println("[DEBUG_PROTOCOLO] Programa recibido en bloques de 8 bytes:");
  for (int i = 0; i < cantLineasPrograma; i++) {
    Serial.print(i);
    Serial.print(": ");
    for (int j = 0; j < TAMANO_PROTOCOLO; j++) {
      Serial.print(vectorPrograma[i][j]);
      if (j < TAMANO_PROTOCOLO - 1) Serial.print(", ");
    }
    Serial.println();
  }
}
