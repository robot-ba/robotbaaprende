//----------------------------------------------------------------------
void ejecutarInstruccion() {
  ///Esta funcion establece que ejecutar segun el codigo de intruccion del vector de programa

  // -----------------------------------------------------------------------------------------
  // FUNCIÓN: ejecutarInstruccion()
  // -----------------------------------------------------------------------------------------
  // Rol: "dispatcher" / intérprete de UNA línea del programa.
  //
  // Contexto:
  //  - vectorPrograma[][] contiene el programa ya decodificado desde BLE/NVS.
  //  - Cada línea tiene tamaño fijo TAMANO_PROTOCOLO = 6:
  //      [0] opcode
  //      [1..5] argumentos (índices de variables, literales, valores, comparadores, etc.)
  //
  // Entrada implícita:
  //  - indicePrograma: apunta a la línea actual a ejecutar.
  //
  // Salida / side-effects:
  //  - Ejecuta acciones físicas (motores, PWM, pixeles, pantalla, sensores).
  //  - Puede modificar variablesPrograma[] (ej: asignaciones, operaciones, leer sensores).
  //  - Puede modificar indicePrograma en instrucciones de control (ej: FIN_MIENTRAS).
  //    IMPORTANTE: controlPrograma() incrementa indicePrograma después de ejecutarInstruccion();
  //    por eso, cuando una instrucción cambia indicePrograma, hay que entender cómo interactúa con ese ++.
  //
  //
  // Nota de diseño:
  //  - Se agrupan variantes *_LIT / *_VAR para distinguir si los parámetros vienen:
  //      * directos (literales) dentro de la instrucción, o
  //      * desde variablesPrograma[] (índices de variables).
  // -----------------------------------------------------------------------------------------

  /*Serial.println("-=-=-=-=-=-=-==-=-=-=-=-");
  Serial.print(indicePrograma);
  Serial.print(" : ");
  Serial.print(vectorPrograma[indicePrograma][0]);
  Serial.print(" : ");
  Serial.println(cantLineasPrograma);*/
  
  // El opcode está en la columna [0] de la línea actual.
  switch (vectorPrograma[indicePrograma][0]) {

    // =========================================================================================
    // MOVIMIENTOS COMPUESTOS (DOS MOTORES) - ADELANTE / ATRÁS / DERECHA / IZQUIERDA
    // =========================================================================================
    // Convención:
    //  - "Continuo" son movimiento sin pasos/tramo (o con control por tiempo interno).
    //  - "movimiento..." combina: dirección derecha/izquierda + velocidad + tramo.
    //  - VAR / LIT indica si los parámetros se toman de variables o valores literales.

    case ADELANTE_VAR:
      // Ambos motores hacia adelante, parámetros tomados desde variables (según implementación).
      motorDerechaContinuoVar(MOTOR_ADELANTE, vectorPrograma[indicePrograma][1]);
      motorIzquierdaContinuoVar(MOTOR_ADELANTE, vectorPrograma[indicePrograma][1]);
      break;

    case ADELANTE_LIT:
      // Ambos motores hacia adelante, con velocidad literales.
      // [1] y [2] son argumentos de movimiento (interpretación depende de motorDerechaContinuoLit).
      motorDerechaContinuoLit(MOTOR_ADELANTE, vectorPrograma[indicePrograma][1], vectorPrograma[indicePrograma][2], vectorPrograma[indicePrograma][3]);
      motorIzquierdaContinuoLit(MOTOR_ADELANTE, vectorPrograma[indicePrograma][1], vectorPrograma[indicePrograma][2], vectorPrograma[indicePrograma][3]);
      break;

    case ADELANTE_LIT_LIT:
      // Movimiento con dos valores literales:  velocidad y tramo:
       movimientoLitLit(MOTOR_ADELANTE, MOTOR_ADELANTE, vectorPrograma[indicePrograma][1], vectorPrograma[indicePrograma][2], vectorPrograma[indicePrograma][3], vectorPrograma[indicePrograma][4], vectorPrograma[indicePrograma][5], vectorPrograma[indicePrograma][6]);
      break;

    case ADELANTE_LIT_VAR:
      // Mezcla literal+variable: p.ej. tramo literal y velocidad desde variable (o viceversa).
      movimientoLitVar(MOTOR_ADELANTE, MOTOR_ADELANTE, vectorPrograma[indicePrograma][1], vectorPrograma[indicePrograma][2], vectorPrograma[indicePrograma][3], vectorPrograma[indicePrograma][4]);
      break;

    case ADELANTE_VAR_LIT:
      // Variante complementaria: primer parámetro desde variable, otro literal.
      movimientoVarLit(MOTOR_ADELANTE, MOTOR_ADELANTE, vectorPrograma[indicePrograma][1], vectorPrograma[indicePrograma][2], vectorPrograma[indicePrograma][3], vectorPrograma[indicePrograma][4]);
      break;

    case ADELANTE_VAR_VAR:
      // Ambos parámetros clave vienen de variables.
      movimientoVarVar(MOTOR_ADELANTE, MOTOR_ADELANTE, vectorPrograma[indicePrograma][1], vectorPrograma[indicePrograma][2]);
      break;

    case ATRAS_VAR:
      motorDerechaContinuoVar(MOTOR_ATRAS, vectorPrograma[indicePrograma][1]);
      motorIzquierdaContinuoVar(MOTOR_ATRAS, vectorPrograma[indicePrograma][1]);
      break;

    case ATRAS_LIT:
      motorDerechaContinuoLit(MOTOR_ATRAS, vectorPrograma[indicePrograma][1], vectorPrograma[indicePrograma][2], vectorPrograma[indicePrograma][3]);
      motorIzquierdaContinuoLit(MOTOR_ATRAS, vectorPrograma[indicePrograma][1], vectorPrograma[indicePrograma][2], vectorPrograma[indicePrograma][3]);
      break;

    case  ATRAS_LIT_LIT:
      movimientoLitLit(MOTOR_ATRAS, MOTOR_ATRAS, vectorPrograma[indicePrograma][1], vectorPrograma[indicePrograma][2], vectorPrograma[indicePrograma][3], vectorPrograma[indicePrograma][4], vectorPrograma[indicePrograma][5], vectorPrograma[indicePrograma][6]);
      break;

    case  ATRAS_LIT_VAR:
      movimientoLitVar(MOTOR_ATRAS, MOTOR_ATRAS, vectorPrograma[indicePrograma][1], vectorPrograma[indicePrograma][2], vectorPrograma[indicePrograma][3], vectorPrograma[indicePrograma][4]);
      break;

    case  ATRAS_VAR_LIT:
      movimientoVarLit(MOTOR_ATRAS, MOTOR_ATRAS, vectorPrograma[indicePrograma][1], vectorPrograma[indicePrograma][2], vectorPrograma[indicePrograma][3], vectorPrograma[indicePrograma][4]);
      break;

    case  ATRAS_VAR_VAR:
      movimientoVarVar(MOTOR_ATRAS, MOTOR_ATRAS, vectorPrograma[indicePrograma][1], vectorPrograma[indicePrograma][2]);
      break;

    case  DERECHA_VAR:
      // Giro tipo tanque: derecha atrás e izquierda adelante.
      motorDerechaContinuoVar(MOTOR_ADELANTE, vectorPrograma[indicePrograma][1]);
      motorIzquierdaContinuoVar(MOTOR_ATRAS, vectorPrograma[indicePrograma][1]);
      break;

    case  DERECHA_LIT:
      motorDerechaContinuoLit(MOTOR_ADELANTE, vectorPrograma[indicePrograma][1], vectorPrograma[indicePrograma][2], vectorPrograma[indicePrograma][3]);
      motorIzquierdaContinuoLit(MOTOR_ATRAS, vectorPrograma[indicePrograma][1], vectorPrograma[indicePrograma][2], vectorPrograma[indicePrograma][3]);
      break;

    case  DERECHA_LIT_LIT:
      movimientoLitLit( MOTOR_ADELANTE, MOTOR_ATRAS, vectorPrograma[indicePrograma][1], vectorPrograma[indicePrograma][2], vectorPrograma[indicePrograma][3], vectorPrograma[indicePrograma][4], vectorPrograma[indicePrograma][5], vectorPrograma[indicePrograma][6]);
      break;

    case  DERECHA_LIT_VAR:
      movimientoLitVar( MOTOR_ADELANTE, MOTOR_ATRAS, vectorPrograma[indicePrograma][1], vectorPrograma[indicePrograma][2], vectorPrograma[indicePrograma][3], vectorPrograma[indicePrograma][4]);
      break;

    case  DERECHA_VAR_LIT:
      movimientoVarLit( MOTOR_ADELANTE, MOTOR_ATRAS, vectorPrograma[indicePrograma][1], vectorPrograma[indicePrograma][2], vectorPrograma[indicePrograma][3], vectorPrograma[indicePrograma][4]);
      break;

    case  DERECHA_VAR_VAR:
      movimientoVarVar( MOTOR_ADELANTE, MOTOR_ATRAS, vectorPrograma[indicePrograma][1], vectorPrograma[indicePrograma][2]);
      break;

    case  IZQUIERDA_VAR:
      motorDerechaContinuoVar(MOTOR_ATRAS, vectorPrograma[indicePrograma][1]);
      motorIzquierdaContinuoVar(MOTOR_ADELANTE, vectorPrograma[indicePrograma][1]);
      break;

    case  IZQUIERDA_LIT:
      motorDerechaContinuoLit(MOTOR_ATRAS, vectorPrograma[indicePrograma][1], vectorPrograma[indicePrograma][2], vectorPrograma[indicePrograma][3]);
      motorIzquierdaContinuoLit(MOTOR_ADELANTE, vectorPrograma[indicePrograma][1], vectorPrograma[indicePrograma][2], vectorPrograma[indicePrograma][3]);
      break;

    case  IZQUIERDA_LIT_LIT:
      movimientoLitLit(MOTOR_ATRAS, MOTOR_ADELANTE,  vectorPrograma[indicePrograma][1], vectorPrograma[indicePrograma][2], vectorPrograma[indicePrograma][3], vectorPrograma[indicePrograma][4], vectorPrograma[indicePrograma][5], vectorPrograma[indicePrograma][6]);
      break;

    case  IZQUIERDA_LIT_VAR:
      movimientoLitVar(MOTOR_ATRAS, MOTOR_ADELANTE,  vectorPrograma[indicePrograma][1], vectorPrograma[indicePrograma][2], vectorPrograma[indicePrograma][3], vectorPrograma[indicePrograma][4]);
      break;

    case  IZQUIERDA_VAR_LIT:
      movimientoVarLit(MOTOR_ATRAS, MOTOR_ADELANTE,  vectorPrograma[indicePrograma][1], vectorPrograma[indicePrograma][2], vectorPrograma[indicePrograma][3], vectorPrograma[indicePrograma][4]);
      break;

    case  IZQUIERDA_VAR_VAR:
      movimientoVarVar(MOTOR_ATRAS, MOTOR_ADELANTE, vectorPrograma[indicePrograma][1], vectorPrograma[indicePrograma][2]);
      break;

    // =========================================================================================
    // MOTORES INDIVIDUALES - motor derecho / motor izquierdo
    // =========================================================================================
    // Aquí se controlan motores por separado, dejando el otro quieto (MOTOR_QUIETO).
    // Esto permite maniobras más finas o acciones asimétricas dentro del programa.

    case MOTOR_DER_ADE_VAR:
      motorDerechaContinuoVar(MOTOR_ADELANTE, vectorPrograma[indicePrograma][1]);
      break;

    case MOTOR_DER_ADE_LIT:
      motorDerechaContinuoLit(MOTOR_ADELANTE, vectorPrograma[indicePrograma][1], vectorPrograma[indicePrograma][2], vectorPrograma[indicePrograma][3]);
      break;

    case MOTOR_DER_ADE_VAR_VAR:
      movimientoMotorVarVar(MOTOR_ADELANTE, MOTOR_QUIETO, vectorPrograma[indicePrograma][1], vectorPrograma[indicePrograma][2]);
      break;

    case MOTOR_DER_ADE_VAR_LIT:
      movimientoMotorVarLit(MOTOR_ADELANTE, MOTOR_QUIETO, vectorPrograma[indicePrograma][1], vectorPrograma[indicePrograma][2], vectorPrograma[indicePrograma][3], vectorPrograma[indicePrograma][4]);
      break;

    case MOTOR_DER_ADE_LIT_VAR:
      movimientoMotorLitVar(MOTOR_ADELANTE, MOTOR_QUIETO, vectorPrograma[indicePrograma][1], vectorPrograma[indicePrograma][2], vectorPrograma[indicePrograma][3], vectorPrograma[indicePrograma][4]);
      break;

    case MOTOR_DER_ADE_LIT_LIT:
      movimientoMotorLitLit(MOTOR_ADELANTE, MOTOR_QUIETO, vectorPrograma[indicePrograma][1], vectorPrograma[indicePrograma][2], vectorPrograma[indicePrograma][3], vectorPrograma[indicePrograma][4], vectorPrograma[indicePrograma][5], vectorPrograma[indicePrograma][6]);
      break;

    case MOTOR_DER_ATRAS_VAR:
      motorDerechaContinuoVar(MOTOR_ATRAS, vectorPrograma[indicePrograma][1]);
      break;

    case MOTOR_DER_ATRAS_LIT:
      motorDerechaContinuoLit(MOTOR_ATRAS, vectorPrograma[indicePrograma][1], vectorPrograma[indicePrograma][2], vectorPrograma[indicePrograma][3]);
      break;

    case MOTOR_DER_ATRAS_VAR_VAR:
      movimientoMotorVarVar(MOTOR_ATRAS, MOTOR_QUIETO, vectorPrograma[indicePrograma][1], vectorPrograma[indicePrograma][2]);
      break;

    case MOTOR_DER_ATRAS_VAR_LIT:
      movimientoMotorVarLit(MOTOR_ATRAS, MOTOR_QUIETO, vectorPrograma[indicePrograma][1], vectorPrograma[indicePrograma][2], vectorPrograma[indicePrograma][3], vectorPrograma[indicePrograma][4]);
      break;

    case MOTOR_DER_ATRAS_LIT_VAR:
      movimientoMotorLitVar(MOTOR_ATRAS, MOTOR_QUIETO, vectorPrograma[indicePrograma][1], vectorPrograma[indicePrograma][2], vectorPrograma[indicePrograma][3], vectorPrograma[indicePrograma][4]);
      break;

    case MOTOR_DER_ATRAS_LIT_LIT:
      movimientoMotorLitLit(MOTOR_ATRAS, MOTOR_QUIETO, vectorPrograma[indicePrograma][1], vectorPrograma[indicePrograma][2], vectorPrograma[indicePrograma][3], vectorPrograma[indicePrograma][4], vectorPrograma[indicePrograma][5], vectorPrograma[indicePrograma][6]);
      break;

    case MOTOR_IZQ_ADE_VAR:
      motorIzquierdaContinuoVar(MOTOR_ADELANTE, vectorPrograma[indicePrograma][1]);
      break;

    case MOTOR_IZQ_ADE_LIT:
      motorIzquierdaContinuoLit(MOTOR_ADELANTE, vectorPrograma[indicePrograma][1], vectorPrograma[indicePrograma][2], vectorPrograma[indicePrograma][3]);
      break;

    case MOTOR_IZQ_ADE_VAR_VAR:
      movimientoMotorVarVar(MOTOR_QUIETO, MOTOR_ADELANTE, vectorPrograma[indicePrograma][1], vectorPrograma[indicePrograma][2]);
      break;

    case MOTOR_IZQ_ADE_VAR_LIT:
      movimientoMotorVarLit(MOTOR_QUIETO, MOTOR_ADELANTE, vectorPrograma[indicePrograma][1], vectorPrograma[indicePrograma][2], vectorPrograma[indicePrograma][3], vectorPrograma[indicePrograma][4]);
      break;

    case MOTOR_IZQ_ADE_LIT_VAR:
      movimientoMotorLitVar(MOTOR_QUIETO, MOTOR_ADELANTE, vectorPrograma[indicePrograma][1], vectorPrograma[indicePrograma][2], vectorPrograma[indicePrograma][3], vectorPrograma[indicePrograma][4]);
      break;

    case MOTOR_IZQ_ADE_LIT_LIT:
      movimientoMotorLitLit(MOTOR_QUIETO, MOTOR_ADELANTE, vectorPrograma[indicePrograma][1], vectorPrograma[indicePrograma][2], vectorPrograma[indicePrograma][3], vectorPrograma[indicePrograma][4], vectorPrograma[indicePrograma][5], vectorPrograma[indicePrograma][6]);
      break;

    case MOTOR_IZQ_ATRAS_VAR:
      motorIzquierdaContinuoVar(MOTOR_ATRAS, vectorPrograma[indicePrograma][1]);
      break;

    case MOTOR_IZQ_ATRAS_LIT:
      motorIzquierdaContinuoLit(MOTOR_ATRAS, vectorPrograma[indicePrograma][1], vectorPrograma[indicePrograma][2], vectorPrograma[indicePrograma][3]);
      break;

    case MOTOR_IZQ_ATRAS_VAR_VAR:
      movimientoMotorVarVar(MOTOR_QUIETO, MOTOR_ATRAS, vectorPrograma[indicePrograma][1], vectorPrograma[indicePrograma][2]);
      break;

    case MOTOR_IZQ_ATRAS_VAR_LIT:
      movimientoMotorVarLit(MOTOR_QUIETO, MOTOR_ATRAS, vectorPrograma[indicePrograma][1], vectorPrograma[indicePrograma][2], vectorPrograma[indicePrograma][3], vectorPrograma[indicePrograma][4]);
      break;

    case MOTOR_IZQ_ATRAS_LIT_VAR:
      movimientoMotorLitVar(MOTOR_QUIETO, MOTOR_ATRAS, vectorPrograma[indicePrograma][1], vectorPrograma[indicePrograma][2], vectorPrograma[indicePrograma][3], vectorPrograma[indicePrograma][4]);
      break;

    case MOTOR_IZQ_ATRAS_LIT_LIT:
      movimientoMotorLitLit(MOTOR_QUIETO, MOTOR_ATRAS, vectorPrograma[indicePrograma][1], vectorPrograma[indicePrograma][2], vectorPrograma[indicePrograma][3], vectorPrograma[indicePrograma][4], vectorPrograma[indicePrograma][5], vectorPrograma[indicePrograma][6]);
      break;

    // =========================================================================================
    // PARADAS / CONTROL DE TIMERS DE MOTORES
    // =========================================================================================

    case  PARAR:
      // Detiene todo tipo de motor (PAP o CC según implementación de pararMotores()).
      pararMotores();
      break;

    case  PARAR_MOTOR_DER:
      // Detiene específicamente el timer/ISR del motor derecho (típico PAP/CC con timer).
      // Esto suele dejar el motor sin nuevos pulsos, congelando movimiento.
      apagoTimerMotorDerecha();
      break;

    case  PARAR_MOTOR_IZQ:
      apagoTimerMotorIzquierda();
      break;

    // =========================================================================================
    // ESTRUCTURAS DE CONTROL: LOOP / REPETIR / MIENTRAS
    // =========================================================================================
    // Nota: LOOP y FIN_LOOP aquí no hacen nada. El salto real lo gestiona controlPrograma()
    // analizando indicePrograma contra indiceFinLoop / indiceLoop.

    case  LOOP:
      break;

    case  FIN_LOOP:
      break;

    case  REPETIR_LIT:
      // Configura un bucle de repetición con conteo literal:
      repetirLit(vectorPrograma[indicePrograma][1], vectorPrograma[indicePrograma][2], vectorPrograma[indicePrograma][3]);
      break;

    case  REPETIR_VAR:
      // Variante donde la cantidad de repeticiones viene desde una variable (índice de variable).
      repetirVar(vectorPrograma[indicePrograma][1]);
      break;

    case  FIN_REPETIR:
      // Marca fin del bloque repetir (puede ajustar contadores internos).
      finRepetir();
      break;

    case  MIENTRAS_VAR_VAR:
      // Bucle condicional con dos variables y un operador:
      mientrasVarVar(vectorPrograma[indicePrograma][1], vectorPrograma[indicePrograma][2], vectorPrograma[indicePrograma][3]);
      break;

    case  MIENTRAS_VAR_LIT:
      // Condición: var (op) literal
      mientrasVarLit(vectorPrograma[indicePrograma][1], vectorPrograma[indicePrograma][2], vectorPrograma[indicePrograma][3], vectorPrograma[indicePrograma][4], vectorPrograma[indicePrograma][5]);
      break;

    case  MIENTRAS_LIT_VAR:
      // Condición: literal (op) var
      mientrasLitVar(vectorPrograma[indicePrograma][1], vectorPrograma[indicePrograma][2], vectorPrograma[indicePrograma][3], vectorPrograma[indicePrograma][4], vectorPrograma[indicePrograma][5]);
      break;

    case MIENTRAS_LIT_LIT:
      // Condición: literal (op) literal
      mientrasLitLit(vectorPrograma[indicePrograma][1], vectorPrograma[indicePrograma][2], vectorPrograma[indicePrograma][3], vectorPrograma[indicePrograma][4], vectorPrograma[indicePrograma][5], vectorPrograma[indicePrograma][6], vectorPrograma[indicePrograma][7]);
      break;

    case FIN_MIENTRAS:
      // Cierre del bloque mientras:
      // - Vuelve a la línea de inicio guardada en bucleMientras[contadorMientrasAnidados - 1]
      // - Decrementa el contador de anidación.
      indicePrograma = bucleMientras [contadorMientrasAnidados - 1];
      contadorMientrasAnidados--;
      break;

    // =========================================================================================
    // ENTRADA/SALIDA BÁSICA (SERIAL / OLED / GPIO / ADC)
    // =========================================================================================

    case  IMPRIMIR_LIT:
      // Imprime literal: vectorPrograma[][1] es índice dentro de textoImprimir[].
      imprimirLit(vectorPrograma[indicePrograma][1]);
      break;

    case  IMPRIMIR_VAR:
      // Imprime contenido de una variable: el argumento es el índice de variable.
      imprimirVar(vectorPrograma[indicePrograma][1]);
      break;

    case  FIN_LINEA:
      // Envía salto de línea / flush de buffer hacia BLE/Serial según tu implementación.
      finLinea();
      break;

    case  ASIGNAR_LIT:
      // Asignación literal a variable:
      asignacionLit(vectorPrograma[indicePrograma][1], vectorPrograma[indicePrograma][2], vectorPrograma[indicePrograma][3], vectorPrograma[indicePrograma][4]);
      break;

    case  ASIGNAR_VAR:
      // Asignación de var a var (copia).
      asignacionVar(vectorPrograma[indicePrograma][1], vectorPrograma[indicePrograma][2]);
      break;

    case  LEER_ANALOGICO_LIT:
      // Lee ADC en pin literal y guarda en variable.
      leerAnalogicoLit (vectorPrograma[indicePrograma][1], vectorPrograma[indicePrograma][2], vectorPrograma[indicePrograma][3], vectorPrograma[indicePrograma][4]);
      break;

    case  LEER_ANALOGICO_VAR:
      // Variante: el pin o destino puede venir de variables.
      leerAnalogicoVar (vectorPrograma[indicePrograma][1], vectorPrograma[indicePrograma][2]);
      break;

    case  LEER_DIGITAL_LIT:
      leerDigitalLit (vectorPrograma[indicePrograma][1], vectorPrograma[indicePrograma][2], vectorPrograma[indicePrograma][3], vectorPrograma[indicePrograma][4]);
      break;

    case  LEER_DIGITAL_VAR:
      leerDigitalVar (vectorPrograma[indicePrograma][1], vectorPrograma[indicePrograma][2]);
      break;

    case  ESCRIBIR_ANALOGICO_LIT_LIT:
      // Escribe PWM/DAC según tu implementación.
      escribirAnalogicoLitLit(vectorPrograma[indicePrograma][1], vectorPrograma[indicePrograma][2], vectorPrograma[indicePrograma][3], vectorPrograma[indicePrograma][4], vectorPrograma[indicePrograma][5], vectorPrograma[indicePrograma][6]);
      break;

    case  ESCRIBIR_ANALOGICO_LIT_VAR:
      escribirAnalogicoLitVar(vectorPrograma[indicePrograma][1], vectorPrograma[indicePrograma][2], vectorPrograma[indicePrograma][3], vectorPrograma[indicePrograma][4]);
      break;

    case  ESCRIBIR_ANALOGICO_VAR_LIT:
      escribirAnalogicoVarLit(vectorPrograma[indicePrograma][1], vectorPrograma[indicePrograma][2], vectorPrograma[indicePrograma][3], vectorPrograma[indicePrograma][4]);
      break;

    case  ESCRIBIR_ANALOGICO_VAR_VAR:
      escribirAnalogicoVarVar(vectorPrograma[indicePrograma][1], vectorPrograma[indicePrograma][2]);
      break;

    case  ESCRIBIR_DIGITAL_LIT_LIT:
      escribirDigitalLitLit(vectorPrograma[indicePrograma][1], vectorPrograma[indicePrograma][2], vectorPrograma[indicePrograma][3], vectorPrograma[indicePrograma][4], vectorPrograma[indicePrograma][5], vectorPrograma[indicePrograma][6]);
      break;

    case  ESCRIBIR_DIGITAL_LIT_VAR:
      escribirDigitalLitVar(vectorPrograma[indicePrograma][1], vectorPrograma[indicePrograma][2], vectorPrograma[indicePrograma][3], vectorPrograma[indicePrograma][4]);
      break;

    case  ESCRIBIR_DIGITAL_VAR_LIT:
      escribirDigitalVarLit(vectorPrograma[indicePrograma][1], vectorPrograma[indicePrograma][2], vectorPrograma[indicePrograma][3], vectorPrograma[indicePrograma][4]);
      break;

    case  ESCRIBIR_DIGITAL_VAR_VAR:
      escribirDigitalVarVar(vectorPrograma[indicePrograma][1], vectorPrograma[indicePrograma][2]);
      break;

    // =========================================================================================
    // OPERACIONES / MATEMÁTICA / CONTROL CONDICIONAL (IF)
    // =========================================================================================

    case  ALEATORIO_VAR_VAR:
      aleatorioVarVar(vectorPrograma[indicePrograma][1], vectorPrograma[indicePrograma][2], vectorPrograma[indicePrograma][3]);
      break;

    case  ALEATORIO_VAR_LIT:
      aleatorioVarLit(vectorPrograma[indicePrograma][1], vectorPrograma[indicePrograma][2], vectorPrograma[indicePrograma][3], vectorPrograma[indicePrograma][4], vectorPrograma[indicePrograma][5]);
      break;

    case  ALEATORIO_LIT_VAR:
      aleatorioLitVar(vectorPrograma[indicePrograma][1], vectorPrograma[indicePrograma][2], vectorPrograma[indicePrograma][3], vectorPrograma[indicePrograma][4], vectorPrograma[indicePrograma][5]);
      break;

    case  ALEATORIO_LIT_LIT:
      aleatorioLitLit(vectorPrograma[indicePrograma][1], vectorPrograma[indicePrograma][2], vectorPrograma[indicePrograma][3], vectorPrograma[indicePrograma][4], vectorPrograma[indicePrograma][5], vectorPrograma[indicePrograma][6], vectorPrograma[indicePrograma][7]);
      break;

    case  INCREMENTAR:
      incrementar(vectorPrograma[indicePrograma][1]);
      break;

    case  DECREMENTAR:
      decrementar(vectorPrograma[indicePrograma][1]);
      break;

    case  SI_VAR_VAR:
      // IF: var (op) var -> puede saltar o mantener flujo; el salto real suele ajustar indicePrograma internamente.
      siVarVar(vectorPrograma[indicePrograma][1], vectorPrograma[indicePrograma][2], vectorPrograma[indicePrograma][3]);
      break;

    case  SI_VAR_LIT:
      siVarLit(vectorPrograma[indicePrograma][1], vectorPrograma[indicePrograma][2], vectorPrograma[indicePrograma][3], vectorPrograma[indicePrograma][4], vectorPrograma[indicePrograma][5]);
      break;

    case  SI_LIT_VAR:
      siLitVar(vectorPrograma[indicePrograma][1], vectorPrograma[indicePrograma][2], vectorPrograma[indicePrograma][3], vectorPrograma[indicePrograma][4], vectorPrograma[indicePrograma][5]);
      break;

    case  SI_LIT_LIT:
      siLitLit(vectorPrograma[indicePrograma][1], vectorPrograma[indicePrograma][2], vectorPrograma[indicePrograma][3], vectorPrograma[indicePrograma][4], vectorPrograma[indicePrograma][5], vectorPrograma[indicePrograma][6], vectorPrograma[indicePrograma][7]);
      break;

    case  FIN_SI:
      // Marca fin de bloque IF (puede bajar contadores de anidación o resolver saltos).
      //Serial.println("Case finSi()");
      finSi();
      break;

    case  FIN_SINO:
      finSino();
      break;

    case  SINO:
      Serial.println("ERROR ENCONTRO SINO");
      break;

    case  SUMAR_VAR_VAR:
      sumarVarVar(vectorPrograma[indicePrograma][1], vectorPrograma[indicePrograma][2], vectorPrograma[indicePrograma][3]);
      break;

    case  SUMAR_VAR_LIT:
      sumarVarLit(vectorPrograma[indicePrograma][1], vectorPrograma[indicePrograma][2], vectorPrograma[indicePrograma][3], vectorPrograma[indicePrograma][4], vectorPrograma[indicePrograma][5]);
      break;

    case  SUMAR_LIT_VAR:
      sumarLitVar(vectorPrograma[indicePrograma][1], vectorPrograma[indicePrograma][2], vectorPrograma[indicePrograma][3], vectorPrograma[indicePrograma][4], vectorPrograma[indicePrograma][5]);
      break;

    case  SUMAR_LIT_LIT:
      sumarLitLit(vectorPrograma[indicePrograma][1], vectorPrograma[indicePrograma][2], vectorPrograma[indicePrograma][3], vectorPrograma[indicePrograma][4], vectorPrograma[indicePrograma][5], vectorPrograma[indicePrograma][6], vectorPrograma[indicePrograma][7]);
      break;

    case  RESTAR_VAR_VAR:
      restarVarVar(vectorPrograma[indicePrograma][1], vectorPrograma[indicePrograma][2], vectorPrograma[indicePrograma][3]);
      break;

    case  RESTAR_VAR_LIT:
      restarVarLit(vectorPrograma[indicePrograma][1], vectorPrograma[indicePrograma][2], vectorPrograma[indicePrograma][3], vectorPrograma[indicePrograma][4], vectorPrograma[indicePrograma][5]);
      break;

    case  RESTAR_LIT_VAR:
      restarLitVar(vectorPrograma[indicePrograma][1], vectorPrograma[indicePrograma][2], vectorPrograma[indicePrograma][3], vectorPrograma[indicePrograma][4], vectorPrograma[indicePrograma][5]);
      break;

    case  RESTAR_LIT_LIT:
      restarLitLit(vectorPrograma[indicePrograma][1], vectorPrograma[indicePrograma][2], vectorPrograma[indicePrograma][3], vectorPrograma[indicePrograma][4], vectorPrograma[indicePrograma][5], vectorPrograma[indicePrograma][6], vectorPrograma[indicePrograma][7]);
      break;

    case  MULTIPLICAR_VAR_VAR:
      multiplicarVarVar(vectorPrograma[indicePrograma][1], vectorPrograma[indicePrograma][2], vectorPrograma[indicePrograma][3]);
      break;

    case  MULTIPLICAR_VAR_LIT:
      multiplicarVarLit(vectorPrograma[indicePrograma][1], vectorPrograma[indicePrograma][2], vectorPrograma[indicePrograma][3], vectorPrograma[indicePrograma][4], vectorPrograma[indicePrograma][5]);
      break;

    case  MULTIPLICAR_LIT_VAR:
      multiplicarLitVar(vectorPrograma[indicePrograma][1], vectorPrograma[indicePrograma][2], vectorPrograma[indicePrograma][3], vectorPrograma[indicePrograma][4], vectorPrograma[indicePrograma][5]);
      break;

    case  MULTIPLICAR_LIT_LIT:
      multiplicarLitLit(vectorPrograma[indicePrograma][1], vectorPrograma[indicePrograma][2], vectorPrograma[indicePrograma][3], vectorPrograma[indicePrograma][4], vectorPrograma[indicePrograma][5], vectorPrograma[indicePrograma][6], vectorPrograma[indicePrograma][7]);
      break;

    case  DIVIDIR_VAR_VAR:
      // División con variables. (Ojo con división por cero: depende de dividirVarVar() manejarlo.)
      dividirVarVar(vectorPrograma[indicePrograma][1], vectorPrograma[indicePrograma][2], vectorPrograma[indicePrograma][3]);
      break;

    case  DIVIDIR_VAR_LIT:
      dividirVarLit(vectorPrograma[indicePrograma][1], vectorPrograma[indicePrograma][2], vectorPrograma[indicePrograma][3], vectorPrograma[indicePrograma][4], vectorPrograma[indicePrograma][5]);
      break;

    case  DIVIDIR_LIT_VAR:
      dividirLitVar(vectorPrograma[indicePrograma][1], vectorPrograma[indicePrograma][2], vectorPrograma[indicePrograma][3], vectorPrograma[indicePrograma][4], vectorPrograma[indicePrograma][5]);
      break;

    case  DIVIDIR_LIT_LIT:
      dividirLitLit(vectorPrograma[indicePrograma][1], vectorPrograma[indicePrograma][2], vectorPrograma[indicePrograma][3], vectorPrograma[indicePrograma][4], vectorPrograma[indicePrograma][5], vectorPrograma[indicePrograma][6], vectorPrograma[indicePrograma][7]);
      break;

    // =========================================================================================
    // PAUSAS / OLED / SENSORES
    // =========================================================================================

    case  PAUSA_VAR:
      // Pausa cuyo tiempo viene de variable: puede bloquear ejecución.
      pausaVar(vectorPrograma[indicePrograma][1]);
      break;

    case  PAUSA_LIT:
      // Pausa literal: (segundos, milis) o similar según tu implementación.
      pausaLit(vectorPrograma[indicePrograma][1], vectorPrograma[indicePrograma][2], vectorPrograma[indicePrograma][3]);
      break;

    case  PANTALLA_1_VAR:
      pantalla1Var(vectorPrograma[indicePrograma][1]);
      break;

    case  PANTALLA_1_LIT:
      pantalla1Lit(vectorPrograma[indicePrograma][1]);
      break;

    case  PANTALLA_2_VAR:
      pantalla2Var(vectorPrograma[indicePrograma][1]);
      break;

    case  PANTALLA_2_LIT:
      pantalla2Lit(vectorPrograma[indicePrograma][1]);
      break;

    case  PANTALLA_3_VAR:
      pantalla3Var(vectorPrograma[indicePrograma][1]);
      break;

    case  PANTALLA_3_LIT:
      pantalla3Lit(vectorPrograma[indicePrograma][1]);
      break;

    case  PANTALLA_BORRAR:
      borrarPantalla(); ///Borra el contenido de la pantalla oled..
      break;

    case  LEER_ULTRASONICO:
      // Lee ultrasonido y guarda en variable destino (según argumento).
      leerUltrasonico(vectorPrograma[indicePrograma][1]);
      break;

    // =========================================================================================
    // SERVOS (0..3) - ángulo y tiempo
    // =========================================================================================
    // Convención: el primer parámetro es el índice de servo (0..3).
    // Las variantes definen si los parámetros son literales/variables y si hay tiempos de transición.

    case  ANGULO_SERVO0_VAR:
      anguloServoVar(0, vectorPrograma[indicePrograma][1]);
      break;

    case  ANGULO_SERVO0_LIT:
      anguloServoLit(0, vectorPrograma[indicePrograma][1], vectorPrograma[indicePrograma][2], vectorPrograma[indicePrograma][3]);
      break;

    case  TIEMPO_SERVO0_VAR_VAR:
      tiempoServoVarVar(0, vectorPrograma[indicePrograma][1], vectorPrograma[indicePrograma][2]);
      break;

    case  TIEMPO_SERVO0_VAR_LIT:
      tiempoServoVarLit(0, vectorPrograma[indicePrograma][1], vectorPrograma[indicePrograma][2], vectorPrograma[indicePrograma][3], vectorPrograma[indicePrograma][4]);
      break;

    case  TIEMPO_SERVO0_LIT_VAR:
      tiempoServoLitVar(0, vectorPrograma[indicePrograma][1], vectorPrograma[indicePrograma][2], vectorPrograma[indicePrograma][3], vectorPrograma[indicePrograma][4]);
      break;

    case  TIEMPO_SERVO0_LIT_LIT:
      tiempoServoLitLit(0, vectorPrograma[indicePrograma][1], vectorPrograma[indicePrograma][2], vectorPrograma[indicePrograma][3], vectorPrograma[indicePrograma][4], vectorPrograma[indicePrograma][5], vectorPrograma[indicePrograma][6]);
      break;

    case  ANGULO_SERVO1_VAR:
      anguloServoVar(1, vectorPrograma[indicePrograma][1]);
      break;

    case  ANGULO_SERVO1_LIT:
      anguloServoLit(1, vectorPrograma[indicePrograma][1], vectorPrograma[indicePrograma][2], vectorPrograma[indicePrograma][3]);
      break;

    case  TIEMPO_SERVO1_VAR_VAR:
      tiempoServoVarVar(1, vectorPrograma[indicePrograma][1], vectorPrograma[indicePrograma][2]);
      break;

    case  TIEMPO_SERVO1_VAR_LIT:
      tiempoServoVarLit(1, vectorPrograma[indicePrograma][1], vectorPrograma[indicePrograma][2], vectorPrograma[indicePrograma][3], vectorPrograma[indicePrograma][4]);
      break;

    case  TIEMPO_SERVO1_LIT_VAR:
      tiempoServoLitVar(1, vectorPrograma[indicePrograma][1], vectorPrograma[indicePrograma][2], vectorPrograma[indicePrograma][3], vectorPrograma[indicePrograma][4]);
      break;

    case  TIEMPO_SERVO1_LIT_LIT:
      tiempoServoLitLit(1, vectorPrograma[indicePrograma][1], vectorPrograma[indicePrograma][2], vectorPrograma[indicePrograma][3], vectorPrograma[indicePrograma][4], vectorPrograma[indicePrograma][5], vectorPrograma[indicePrograma][6]);
      break;

    case  ANGULO_SERVO2_VAR:
      anguloServoVar(2, vectorPrograma[indicePrograma][1]);
      break;

    case  ANGULO_SERVO2_LIT:
      anguloServoLit(2, vectorPrograma[indicePrograma][1], vectorPrograma[indicePrograma][2], vectorPrograma[indicePrograma][3]);
      break;

    case  TIEMPO_SERVO2_VAR_VAR:
      tiempoServoVarVar(2, vectorPrograma[indicePrograma][1], vectorPrograma[indicePrograma][2]);
      break;

    case  TIEMPO_SERVO2_VAR_LIT:
      tiempoServoVarLit(2, vectorPrograma[indicePrograma][1], vectorPrograma[indicePrograma][2], vectorPrograma[indicePrograma][3], vectorPrograma[indicePrograma][4]);
      break;

    case  TIEMPO_SERVO2_LIT_VAR:
      tiempoServoLitVar(2, vectorPrograma[indicePrograma][1], vectorPrograma[indicePrograma][2], vectorPrograma[indicePrograma][3], vectorPrograma[indicePrograma][4]);
      break;

    case  TIEMPO_SERVO2_LIT_LIT:
      tiempoServoLitLit(2, vectorPrograma[indicePrograma][1], vectorPrograma[indicePrograma][2], vectorPrograma[indicePrograma][3], vectorPrograma[indicePrograma][4], vectorPrograma[indicePrograma][5], vectorPrograma[indicePrograma][6]);
      break;

    case  ANGULO_SERVO3_VAR:
      anguloServoVar(3, vectorPrograma[indicePrograma][1]);
      break;

    case  ANGULO_SERVO3_LIT:
      anguloServoLit(3, vectorPrograma[indicePrograma][1], vectorPrograma[indicePrograma][2], vectorPrograma[indicePrograma][3]);
      break;

    case  TIEMPO_SERVO3_VAR_VAR:
      tiempoServoVarVar(3, vectorPrograma[indicePrograma][1], vectorPrograma[indicePrograma][2]);
      break;

    case  TIEMPO_SERVO3_VAR_LIT:
      tiempoServoVarLit(3, vectorPrograma[indicePrograma][1], vectorPrograma[indicePrograma][2], vectorPrograma[indicePrograma][3], vectorPrograma[indicePrograma][4]);
      break;

    case  TIEMPO_SERVO3_LIT_VAR:
      tiempoServoLitVar(3, vectorPrograma[indicePrograma][1], vectorPrograma[indicePrograma][2], vectorPrograma[indicePrograma][3], vectorPrograma[indicePrograma][4]);
      break;

    case  TIEMPO_SERVO3_LIT_LIT:
      tiempoServoLitLit(3, vectorPrograma[indicePrograma][1], vectorPrograma[indicePrograma][2], vectorPrograma[indicePrograma][3], vectorPrograma[indicePrograma][4], vectorPrograma[indicePrograma][5], vectorPrograma[indicePrograma][6]);
      break;

    // =========================================================================================
    // PIXELES / LUCES / COLOR / CARAS
    // =========================================================================================

    case  PIXEL_VAR_VAR_VAR:
      pixelVarVarVar(vectorPrograma[indicePrograma][1], vectorPrograma[indicePrograma][2], vectorPrograma[indicePrograma][3]);
      break;

    case  PIXEL_VAR_VAR_LIT:
      pixelVarVarLit(vectorPrograma[indicePrograma][1], vectorPrograma[indicePrograma][2], vectorPrograma[indicePrograma][3]);
      break;

    case  PIXEL_VAR_LIT_VAR:
      pixelVarLitVar(vectorPrograma[indicePrograma][1], vectorPrograma[indicePrograma][2], vectorPrograma[indicePrograma][3]);
      break;

    case  PIXEL_VAR_LIT_LIT:
      //Serial.println("PIXEL_VAR_LIT_LIT");
      pixelVarLitLit(vectorPrograma[indicePrograma][1], vectorPrograma[indicePrograma][2], vectorPrograma[indicePrograma][3]);
      break;

    case  PIXEL_LIT_VAR_VAR:
      pixelLitVarVar(vectorPrograma[indicePrograma][1], vectorPrograma[indicePrograma][2], vectorPrograma[indicePrograma][3]);
      break;

    case  PIXEL_LIT_VAR_LIT:
      pixelLitVarLit(vectorPrograma[indicePrograma][1], vectorPrograma[indicePrograma][2], vectorPrograma[indicePrograma][3]);
      break;

    case  PIXEL_LIT_LIT_VAR:
      pixelLitLitVar(vectorPrograma[indicePrograma][1], vectorPrograma[indicePrograma][2], vectorPrograma[indicePrograma][3]);
      break;

    case  PIXEL_LIT_LIT_LIT:
      pixelLitLitLit(vectorPrograma[indicePrograma][1], vectorPrograma[indicePrograma][2], vectorPrograma[indicePrograma][3]);
      break;

    case  UNPIXEL_VAR_VAR_VAR_VAR:
      unPixelVarVarVarVar(vectorPrograma[indicePrograma][1], vectorPrograma[indicePrograma][2], vectorPrograma[indicePrograma][3], vectorPrograma[indicePrograma][4]);
      break;

    case  UNPIXEL_VAR_VAR_VAR_LIT:
      unPixelVarVarVarLit(vectorPrograma[indicePrograma][1], vectorPrograma[indicePrograma][2], vectorPrograma[indicePrograma][3], vectorPrograma[indicePrograma][4]);
      break;

    case  UNPIXEL_VAR_VAR_LIT_VAR:
      unPixelVarVarLitVar(vectorPrograma[indicePrograma][1], vectorPrograma[indicePrograma][2], vectorPrograma[indicePrograma][3], vectorPrograma[indicePrograma][4]);
      break;

    case  UNPIXEL_VAR_VAR_LIT_LIT:
      unPixelVarVarLitLit(vectorPrograma[indicePrograma][1], vectorPrograma[indicePrograma][2], vectorPrograma[indicePrograma][3], vectorPrograma[indicePrograma][4]);
      break;

    case  UNPIXEL_VAR_LIT_VAR_VAR:
      unPixelVarLitVarVar(vectorPrograma[indicePrograma][1], vectorPrograma[indicePrograma][2], vectorPrograma[indicePrograma][3], vectorPrograma[indicePrograma][4]);
      break;

    case  UNPIXEL_VAR_LIT_VAR_LIT:
      unPixelVarLitVarLit(vectorPrograma[indicePrograma][1], vectorPrograma[indicePrograma][2], vectorPrograma[indicePrograma][3], vectorPrograma[indicePrograma][4]);
      break;

    case  UNPIXEL_VAR_LIT_LIT_VAR:
      unPixelVarLitLitVar(vectorPrograma[indicePrograma][1], vectorPrograma[indicePrograma][2], vectorPrograma[indicePrograma][3], vectorPrograma[indicePrograma][4]);
      break;

    case  UNPIXEL_VAR_LIT_LIT_LIT:
      //Serial.println("UNPIXEL_VAR_LIT_LIT_LIT");
      unPixelVarLitLitLit(vectorPrograma[indicePrograma][1], vectorPrograma[indicePrograma][2], vectorPrograma[indicePrograma][3], vectorPrograma[indicePrograma][4]);
      break;

    case  UNPIXEL_LIT_VAR_VAR_VAR:
      unPixelLitVarVarVar(vectorPrograma[indicePrograma][1], vectorPrograma[indicePrograma][2], vectorPrograma[indicePrograma][3], vectorPrograma[indicePrograma][4]);
      break;

    case  UNPIXEL_LIT_VAR_VAR_LIT:
      unPixelLitVarVarLit(vectorPrograma[indicePrograma][1], vectorPrograma[indicePrograma][2], vectorPrograma[indicePrograma][3], vectorPrograma[indicePrograma][4]);
      break;

    case  UNPIXEL_LIT_VAR_LIT_VAR:
      unPixelLitVarLitVar(vectorPrograma[indicePrograma][1], vectorPrograma[indicePrograma][2], vectorPrograma[indicePrograma][3], vectorPrograma[indicePrograma][4]);
      break;

    case  UNPIXEL_LIT_VAR_LIT_LIT:
      unPixelLitVarLitLit(vectorPrograma[indicePrograma][1], vectorPrograma[indicePrograma][2], vectorPrograma[indicePrograma][3], vectorPrograma[indicePrograma][4]);
      break;

    case  UNPIXEL_LIT_LIT_VAR_VAR:
      unPixelLitLitVarVar(vectorPrograma[indicePrograma][1], vectorPrograma[indicePrograma][2], vectorPrograma[indicePrograma][3], vectorPrograma[indicePrograma][4]);
      break;

    case  UNPIXEL_LIT_LIT_VAR_LIT:
      unPixelLitLitVarLit(vectorPrograma[indicePrograma][1], vectorPrograma[indicePrograma][2], vectorPrograma[indicePrograma][3], vectorPrograma[indicePrograma][4]);
      break;

    case  UNPIXEL_LIT_LIT_LIT_VAR:
      unPixelLitLitLitVar(vectorPrograma[indicePrograma][1], vectorPrograma[indicePrograma][2], vectorPrograma[indicePrograma][3], vectorPrograma[indicePrograma][4]);
      break;

    case  UNPIXEL_LIT_LIT_LIT_LIT:
      //Serial.println("UNPIXEL_LIT_LIT_LIT_LIT");
      unPixelLitLitLitLit(vectorPrograma[indicePrograma][1], vectorPrograma[indicePrograma][2], vectorPrograma[indicePrograma][3], vectorPrograma[indicePrograma][4]);
      break;

    case  FINPIXEL:
      //Serial.println("FINPIXEL");
      finPixel();
      break;

    case BRILLO_VAR:
      brilloPixelesVar(vectorPrograma[indicePrograma][1]);
      break;

    case BRILLO_LIT:
      brilloPixelesLit(vectorPrograma[indicePrograma][1]);
      break;

    case BORRAR_PIXEL:
      //Serial.println("BORRAR_PIXEL");
      apagarPixeles();
      break;

    case LEER_COLOR:
      leerColor(vectorPrograma[indicePrograma][1]);
      break;

    case LUZ_VAR_VAR_VAR_VAR:
      luzVarVarVarVar(vectorPrograma[indicePrograma][1], vectorPrograma[indicePrograma][2], vectorPrograma[indicePrograma][3], vectorPrograma[indicePrograma][4]);
      break;

    case LUZ_VAR_VAR_VAR_LIT:
      luzVarVarVarLit(vectorPrograma[indicePrograma][1], vectorPrograma[indicePrograma][2], vectorPrograma[indicePrograma][3], vectorPrograma[indicePrograma][4]);
      break;

    case LUZ_VAR_VAR_LIT_VAR:
      luzVarVarLitVar(vectorPrograma[indicePrograma][1], vectorPrograma[indicePrograma][2], vectorPrograma[indicePrograma][3], vectorPrograma[indicePrograma][4]);
      break;

    case LUZ_VAR_VAR_LIT_LIT:
      luzVarVarLitLit(vectorPrograma[indicePrograma][1], vectorPrograma[indicePrograma][2], vectorPrograma[indicePrograma][3], vectorPrograma[indicePrograma][4]);
      break;

    case LUZ_VAR_LIT_VAR_VAR:
      luzVarLitVarVar(vectorPrograma[indicePrograma][1], vectorPrograma[indicePrograma][2], vectorPrograma[indicePrograma][3], vectorPrograma[indicePrograma][4]);
      break;

    case LUZ_VAR_LIT_VAR_LIT:
      luzVarLitVarLit(vectorPrograma[indicePrograma][1], vectorPrograma[indicePrograma][2], vectorPrograma[indicePrograma][3], vectorPrograma[indicePrograma][4]);
      break;

    case LUZ_VAR_LIT_LIT_VAR:
      luzVarLitLitVar(vectorPrograma[indicePrograma][1], vectorPrograma[indicePrograma][2], vectorPrograma[indicePrograma][3], vectorPrograma[indicePrograma][4]);
      break;

    case LUZ_VAR_LIT_LIT_LIT:
      luzVarLitLitLit(vectorPrograma[indicePrograma][1], vectorPrograma[indicePrograma][2], vectorPrograma[indicePrograma][3], vectorPrograma[indicePrograma][4]);
      break;

    case LUZ_LIT_VAR_VAR_VAR:
      luzLitVarVarVar(vectorPrograma[indicePrograma][1], vectorPrograma[indicePrograma][2], vectorPrograma[indicePrograma][3], vectorPrograma[indicePrograma][4]);
      break;

    case LUZ_LIT_VAR_VAR_LIT:
      luzLitVarVarLit(vectorPrograma[indicePrograma][1], vectorPrograma[indicePrograma][2], vectorPrograma[indicePrograma][3], vectorPrograma[indicePrograma][4]);
      break;

    case LUZ_LIT_VAR_LIT_VAR:
      luzLitVarLitVar(vectorPrograma[indicePrograma][1], vectorPrograma[indicePrograma][2], vectorPrograma[indicePrograma][3], vectorPrograma[indicePrograma][4]);
      break;

    case LUZ_LIT_VAR_LIT_LIT:
      luzLitVarLitLit(vectorPrograma[indicePrograma][1], vectorPrograma[indicePrograma][2], vectorPrograma[indicePrograma][3], vectorPrograma[indicePrograma][4]);
      break;

    case LUZ_LIT_LIT_VAR_VAR:
      luzLitLitVarVar(vectorPrograma[indicePrograma][1], vectorPrograma[indicePrograma][2], vectorPrograma[indicePrograma][3], vectorPrograma[indicePrograma][4]);
      break;

    case LUZ_LIT_LIT_VAR_LIT:
      luzLitLitVarLit(vectorPrograma[indicePrograma][1], vectorPrograma[indicePrograma][2], vectorPrograma[indicePrograma][3], vectorPrograma[indicePrograma][4]);
      break;

    case LUZ_LIT_LIT_LIT_VAR:
      luzLitLitLitVar(vectorPrograma[indicePrograma][1], vectorPrograma[indicePrograma][2], vectorPrograma[indicePrograma][3], vectorPrograma[indicePrograma][4]);
      break;

    case LUZ_LIT_LIT_LIT_LIT:
      luzLitLitLitLit(vectorPrograma[indicePrograma][1], vectorPrograma[indicePrograma][2], vectorPrograma[indicePrograma][3], vectorPrograma[indicePrograma][4]);
      break;

    case COLORCARA_VAR_VAR_VAR:
      colorCaraVarVarVar(vectorPrograma[indicePrograma][1], vectorPrograma[indicePrograma][2], vectorPrograma[indicePrograma][3]);
      break;

    case COLORCARA_VAR_VAR_LIT:
      colorCaraVarVarLit(vectorPrograma[indicePrograma][1], vectorPrograma[indicePrograma][2], vectorPrograma[indicePrograma][3]);
      break;

    case COLORCARA_VAR_LIT_VAR:
      colorCaraVarLitVar(vectorPrograma[indicePrograma][1], vectorPrograma[indicePrograma][2], vectorPrograma[indicePrograma][3]);
      break;

    case COLORCARA_VAR_LIT_LIT:
      colorCaraVarLitLit(vectorPrograma[indicePrograma][1], vectorPrograma[indicePrograma][2], vectorPrograma[indicePrograma][3]);
      break;

    case COLORCARA_LIT_VAR_VAR:
      colorCaraLitVarVar(vectorPrograma[indicePrograma][1], vectorPrograma[indicePrograma][2], vectorPrograma[indicePrograma][3]);
      break;

    case COLORCARA_LIT_VAR_LIT:
      colorCaraLitVarLit(vectorPrograma[indicePrograma][1], vectorPrograma[indicePrograma][2], vectorPrograma[indicePrograma][3]);
      break;

    case COLORCARA_LIT_LIT_VAR:
      colorCaraLitLitVar(vectorPrograma[indicePrograma][1], vectorPrograma[indicePrograma][2], vectorPrograma[indicePrograma][3]);
      break;

    case COLORCARA_LIT_LIT_LIT:
      colorCaraLitLitLit(vectorPrograma[indicePrograma][1], vectorPrograma[indicePrograma][2], vectorPrograma[indicePrograma][3]);
      break;

    case CARA_LIT:
      caraLit(vectorPrograma[indicePrograma][1]);
      break;

    case CARA_VAR:
      caraVar(vectorPrograma[indicePrograma][1]);
      break;
  }
}

//-------------------------------------------------------------------------------------------------------------------------------
void detenerProgramaPorBlePendiente() {
  if (!detenerProgramaPendiente) return;

  detenerProgramaPendiente = false;
  ejecutarProgramaPendiente = false;
  programaEnPlay = false;
  indicePrograma = 0;
  apagarSalidasPWMNormales();
  apagoTimersMotores();
  pararMotores();

  Serial.println("DETENER_PROGRAMA");
  mostrarPantalla("", "Programa", "detenido");
}
// -----------------------------------------------------------------------------------------
void apagarSalidasPWMNormales() {

  for (int pin = 0; pin < 4; pin++) {

    // Solo salidas libres de periféricos especiales
    // y con el canal PWM inicializado.
    if (validarPinEscribir(pin) && tieneCanalPwm[pin]) {
      ledcWrite(canalesPwmEnOrden[pin], 0);
    }
  }
}
void controlPrograma() {
  // -----------------------------------------------------------------------------------------
  // FUNCIÓN: controlPrograma()
  // -----------------------------------------------------------------------------------------
  // Rol: "clock" del intérprete. Se llama repetidamente desde loop() mientras programaEnPlay==true.
  //
  // Flujo base:
  //  1) Si finPrograma==true => salir (ya terminó por fin natural o por stop/error).
  //  2) ejecutarInstruccion() => ejecuta la instrucción en vectorPrograma[indicePrograma].
  //  3) indicePrograma++      => avanza a la siguiente línea (flujo secuencial).
  //  4) Post-procesos de control:
  //     - Si hay repetir: chequear fin de bucle y saltar si corresponde.
  //     - Si hay loop: si llegó a FIN_LOOP, salta al inicio.
  //     - Si llegó al final del programa y NO hay loop: finalizar, apagar motores y mostrar mensaje.
  //
  // Importante:
  //  - Algunas instrucciones cambian indicePrograma internamente (ej: FIN_MIENTRAS).
  //    Luego controlPrograma() hace indicePrograma++ igualmente.
  //    Por eso el diseño debe haber sido pensado para que el "salto" quede correcto con el ++.
  //
  // -----------------------------------------------------------------------------------------

  //Esta funcion en clock del programa - cada paso ejecuta una instruccion-------
  // STOP BLE tiene prioridad absoluta, incluso entre dos instrucciones.
  if (detenerProgramaPendiente) {
    detenerProgramaPorBlePendiente();
    return;
  }

  // Si el programa ya terminó, no hacemos nada más.
  if (finPrograma) {
    return;
  }

  //Serial.println("indice: " );
  //Serial.println(indicePrograma );

  // Ejecuta exactamente una instrucción del bytecode.
  ejecutarInstruccion();//Ejecuta una instruccion

  // Si STOP llegó durante un movimiento/pausa bloqueante, esas rutinas ya salieron
  // por la bandera. Consumimos aquí la orden y NO avanzamos el programa.
  if (detenerProgramaPendiente) {
    detenerProgramaPorBlePendiente();
    return;
  }

  //if (hayMovimientoContinuo)controlMovimientoContinuo();

  // Avanza el contador de instrucción (flujo secuencial).
  // Nota: saltos/bucles pueden modificar indicePrograma luego.
  indicePrograma ++;//actualizo el indice

  //-----------------------------------------------------------------------------------------------------
  //Se analiza si hay bucles repetir..si es asi se mira si llego al finRepetir
  //Si llego, se le resta uno al contador bucleRepetir [contadorRepetirAnidados][0]--;
  //Sio el contador llego a 0 es que termino el bucle. sale del mismo teniendo en cuenta
  //Si se encuantra en un bucle anidado

  // -----------------------------------------------------------------------------------------
  // BLOQUE: CONTROL DE "REPETIR" (bucle finito con contador)
  // -----------------------------------------------------------------------------------------
  // Estructura esperada:
  //   REPETIR_*  ...   FIN_REPETIR
  //
  // bucleRepetir[nivel][0] = contador restante
  // bucleRepetir[nivel][1] = índice inicio bucle
  // bucleRepetir[nivel][2] = índice fin bucle (donde se detecta fin)
  //
  // contadorRepetirAnidados indica el nivel de anidación actual.
  // Cuando se llega a fin, se decrementa contador y:
  //   - si aún quedan repeticiones: se salta al inicio
  //   - si se terminó: se "pop" del stack (contadorRepetirAnidados--)
  // -----------------------------------------------------------------------------------------

  if (hayRepetir) {
    if (indicePrograma == bucleRepetir [contadorRepetirAnidados][2]) {
      //Llego al finRepetir
      bucleRepetir [contadorRepetirAnidados][0]--;
      if (bucleRepetir [contadorRepetirAnidados][0] <= 0) {
        //termino el bucle
        bucleRepetir [contadorRepetirAnidados][0] = 0;
        bucleRepetir [contadorRepetirAnidados][1] = 0;
        bucleRepetir [contadorRepetirAnidados][2] = 0;
        contadorRepetirAnidados--;
        if (contadorRepetirAnidados < 0) {
          // Si ya no quedan niveles, se apaga el flag global.
          hayRepetir = false;
        }
      } else {
        ///salto al inicio del bucle
        indicePrograma = bucleRepetir [contadorRepetirAnidados][1];
      }
    }
  }

  //-----------------------------------------------------------------------------------------------------
  ///Si hay un loop analizo si llego indice del programa llego al finloop

  // -----------------------------------------------------------------------------------------
  // BLOQUE: CONTROL DE "LOOP" (bucle infinito principal)
  // -----------------------------------------------------------------------------------------
  // LOOP / FIN_LOOP define un bucle infinito de todo el programa o de un segmento.
  // - indiceLoop e indiceFinLoop se calculan en buscaLoop().
  // - Si se llega a FIN_LOOP, se vuelve a indiceLoop+1 (salta el opcode LOOP en sí).
  // -----------------------------------------------------------------------------------------

  if (hayLoop) {
    if (indicePrograma == indiceFinLoop) {
      indicePrograma = indiceLoop + 1;//salto al loop
    }
  } else if (indicePrograma >= cantLineasPrograma) {
    // ---------------------------------------------------------------------------------------
    // FIN NATURAL DEL PROGRAMA (sin loop infinito)
    // ---------------------------------------------------------------------------------------
    // Al llegar al final:
    //  - se detienen motores por seguridad
    //  - se informa por pantalla
    //  - se espera 2s (bloqueante) para que el usuario vea el mensaje
    //  - se resetea el índice y se marca finPrograma para congelar la ejecución
    // ---------------------------------------------------------------------------------------
    pararMotores();
    mostrarPantalla("", "Fin", "programa");
    delayPropio(2000);

    //Termino el programa
    indicePrograma = 0;
    programaEnPlay = false;
    finPrograma = true;
  }
}

//----------------------------------------------------------------------------------------------------------------------------------------
//----------------------------------------------------------------------
void buscaVariables() {

  // -----------------------------------------------------------------------------------------
  // FUNCIÓN: buscaVariables()
  // -----------------------------------------------------------------------------------------
  // Rol: determinar cuántas variables "usa" el programa, para:
  //   - limitar accesos
  //   - inicializar/validar (según el resto del código)
  //
  // Estrategia utilizada:
  //  - Recorre todas las líneas
  //  - Solo mira instrucciones ASIGNAR_LIT
  //  - Toma el índice de variable en vectorPrograma[i][1]
  //  - Si ese índice coincide exactamente con cantVariablesPrograma actual, incrementa.
  //
  // Implicación IMPORTANTÍSIMA:
  //  - Este método asume que las variables se "declaran" en orden secuencial:
  //      var0, luego var1, luego var2, ...
  //    y que cada nueva variable aparece por primera vez en una asignación literal.
  //
  // Ejemplo:
  //  - Si el programa usa var0 y var2 pero nunca asigna var1, este conteo quedaría incorrecto.
  //  - Si aparece primero var5, cantVariablesPrograma quedaría en 0 (no incrementa), aunque var5 se use.
  //
  // En tu entorno educativo, esto puede ser una regla del compilador Python:
  //  - "no podés saltearte índices de variables"
  //  - se asignan variables siempre desde 0 en adelante
  // Si esa regla existe, este conteo es rápido y suficiente.
  //
  // -----------------------------------------------------------------------------------------

  cantVariablesPrograma = 0;
  for (int i = 0; i < cantLineasPrograma; i ++ ) {
    if (vectorPrograma[i][0] == ASIGNAR_LIT) {
      int auxNroVariable = vectorPrograma[i][1];
      if (auxNroVariable == cantVariablesPrograma) {
        cantVariablesPrograma++;
      }
    }
  }

}

//----------------------------------------------------------------------
void buscaLoop() {
  // -----------------------------------------------------------------------------------------
  // FUNCIÓN: buscaLoop()
  // -----------------------------------------------------------------------------------------
  // Rol: detectar si el programa contiene un LOOP principal y dónde empieza/termina.
  //
  // Estrategia:
  //  - Recorre linealmente el programa buscando:
  //      * primer opcode LOOP  -> guarda indiceLoop y activa hayLoop
  //      * primer opcode FIN_LOOP después de LOOP -> guarda indiceFinLoop y corta (break)
  //
  // Implicaciones:
  //  - Solo soporta UN loop principal (o al menos solo usa el primero que encuentre).
  //  - Si hay múltiples LOOP/FIN_LOOP, los demás se ignoran.
  //  - Si hay LOOP pero no hay FIN_LOOP:
  //      hayLoop queda true e indiceFinLoop queda 0 (valor inicial), lo cual sería incorrecto.
  //    Se asume que el "compilador" siempre emite pares correctos.
  //
  // -----------------------------------------------------------------------------------------

  indiceLoop = 0;
  indiceFinLoop = 0;
  hayLoop = false;

  for (int i = 0; i < cantLineasPrograma; i++) {
    //Serial.write(i);
    //Serial.write(vectorPrograma[i][0]);
    if (vectorPrograma[i][0] == LOOP) {
      indiceLoop = i;
      hayLoop = true;
    } else if (vectorPrograma[i][0] == FIN_LOOP) {
      indiceFinLoop = i;
      break;
    }
  }

}
//----------------------------------------------------------------------
