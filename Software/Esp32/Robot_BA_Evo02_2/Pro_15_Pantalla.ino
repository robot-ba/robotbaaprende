//===============================================================================================
//  UTILIDADES DE PANTALLA (OLED)
//===============================================================================================
// Este bloque concentra toda la lógica para escribir en una pantalla OLED (tipo SSD1306).
//
// Idea general del diseño:
// - Se maneja un "buffer" de 3 líneas en `pantallaTexto[0..2]`.
// - Cada vez que se actualiza UNA línea (1/2/3) se re-renderiza la pantalla completa
//   llamando a `mostrarPantalla()` con las 3 líneas actuales.
// - Hay dos modos de cargar texto a la pantalla desde el “programa”:
//    1) *Lit* (literal): se recibe un índice y se busca el string en `textoImprimir[]`.
//    2) *Var* (variable): se toma el valor numérico desde `variablesPrograma[]` y se convierte a String.
// - `mostrarPantallaMemoria()` permite mostrar un mensaje temporal y luego restaurar el contenido previo.
//
// Notas importantes:
// - `delayPropio()` se usa antes y después de dibujar; como tu delayPropio mantiene el control
//   de motores CC en segundo plano, evita que la UI “congele” el control del movimiento.
// - Se usan distintos tamaños de texto para jerarquía:
//     línea 0: size 1 (título/estado)
//     línea 1: size 2 (principal)
//     línea 2: size 2 (secundario)
//===============================================================================================

void pantalla1Lit(int _indice) {
  //---------------------------------------------------------------------------------------------
  // Carga en la línea 1 (pantallaTexto[0]) un texto literal tomado del arreglo textoImprimir[].
  // _indice es un puntero a una cadena predefinida (ej: "Ejecutando", "Fin", etc.).
  // Luego re-dibuja la pantalla completa con las 3 líneas.
  //---------------------------------------------------------------------------------------------
  if (_indice < cantTextoImprimir) {
    pantallaTexto[0] = textoImprimir[_indice];
    mostrarPantalla(pantallaTexto[0], pantallaTexto[1], pantallaTexto[2]);
  }
}

//-----------------------------------------------------------------------------------------------
void pantalla2Lit(int _indice) {
  // Igual que pantalla1Lit, pero actualiza la línea 2 (pantallaTexto[1]).
  if (_indice < cantTextoImprimir) {
    pantallaTexto[1] = textoImprimir[_indice];
    mostrarPantalla(pantallaTexto[0], pantallaTexto[1], pantallaTexto[2]);
  }
}

//-----------------------------------------------------------------------------------------------
void pantalla3Lit(int _indice) {
  // Igual que pantalla1Lit, pero actualiza la línea 3 (pantallaTexto[2]).
  if (_indice < cantTextoImprimir) {
    pantallaTexto[2] = textoImprimir[_indice];
    mostrarPantalla(pantallaTexto[0], pantallaTexto[1], pantallaTexto[2]);
  }
}

//-----------------------------------------------------------------------------------------------
void pantalla1Var(int _variable) {
  //---------------------------------------------------------------------------------------------
  // Carga en la línea 1 un valor numérico desde variablesPrograma[].
  // Se valida el índice de variable, luego se convierte a String.
  // Útil para mostrar lecturas o resultados: contadores, sensores, etc.
  //---------------------------------------------------------------------------------------------
  if (validarVariablePro(_variable)) {
    pantallaTexto[0] = floatAString2(variablesPrograma[_variable]);
    mostrarPantalla(pantallaTexto[0], pantallaTexto[1], pantallaTexto[2]);
  }
}

//-----------------------------------------------------------------------------------------------
void pantalla2Var(int _variable) {
  // Igual que pantalla1Var, pero escribe en la línea 2.
  if (validarVariablePro(_variable)) {
    pantallaTexto[1] = floatAString2(variablesPrograma[_variable]);
    mostrarPantalla(pantallaTexto[0], pantallaTexto[1], pantallaTexto[2]);
  }
}

//-----------------------------------------------------------------------------------------------
void pantalla3Var(int _variable) {
  // Igual que pantalla1Var, pero escribe en la línea 3.
  if (validarVariablePro(_variable)) {
    pantallaTexto[2] = floatAString2(variablesPrograma[_variable]);
    mostrarPantalla(pantallaTexto[0], pantallaTexto[1], pantallaTexto[2]);
  }
}

//-----------------------------------------------------------------------------------------------
void mostrarPantalla(String _texto0, String _texto1, String _texto2) {

  //---------------------------------------------------------------------------------------------
  // Render central: “pinta” la pantalla OLED con 3 strings.
  // También actualiza variables globales (textoLinea0/1/2) como “estado actual mostrado”.
  //---------------------------------------------------------------------------------------------
  textoLinea0 = _texto0;
  textoLinea1 = _texto1;
  textoLinea2 = _texto2;

  // Pequeña espera previa para asegurar estabilidad (I2C / timing) y no congelar control motores.
  delayPropio(50);

  // Limpia el framebuffer interno de la librería y configura estilo de texto.
  pantalla.clearDisplay();
  pantalla.setTextColor(WHITE);

  //---------------------------------------------------------------------------------------------
  // Línea 0 (arriba): tamaño 1, útil para un encabezado o estado corto.
  //---------------------------------------------------------------------------------------------
  pantalla.setTextSize(1);
  pantalla.setCursor(2, 0);
  pantalla.print(textoLinea0);

  //---------------------------------------------------------------------------------------------
  // Línea 1 (centro): tamaño 2, suele ser el mensaje principal.
  //---------------------------------------------------------------------------------------------
  pantalla.setTextSize(2);
  pantalla.setCursor(2, 20);
  pantalla.print(textoLinea1);

  //---------------------------------------------------------------------------------------------
  // Línea 2 (abajo): tamaño 2, mensaje secundario / complemento.
  //---------------------------------------------------------------------------------------------
  pantalla.setCursor(2, 40);
  pantalla.print(textoLinea2);

  // Envía el buffer a la pantalla física.
  pantalla.display();

  // Pequeña espera posterior: deja tiempo a completar el update del display.
  delayPropio(25);
}

void mostrarPantallaMemoria(int _tiempo, String _texto0, String _texto1, String _texto2) {

  //---------------------------------------------------------------------------------------------
  // Modo "mensaje temporal":
  // 1) Guarda el contenido actualmente mostrado (textoLinea0/1/2) en variables *_Ant.
  // 2) Muestra el mensaje nuevo durante `_tiempo` ms.
  // 3) Restaura el contenido anterior.
  //
  // Esto permite avisos tipo: "Guardado OK", "Error", "Conectado", etc. sin perder la pantalla base.
  //---------------------------------------------------------------------------------------------
  textoLinea0Ant = textoLinea0;
  textoLinea1Ant = textoLinea1;
  textoLinea2Ant = textoLinea2;

  // Muestra mensaje temporal
  mostrarPantalla(_texto0, _texto1, _texto2);
  delayPropio(_tiempo);

  // Restaura mensaje anterior
  mostrarPantalla(textoLinea0Ant, textoLinea1Ant, textoLinea2Ant);
}

//-----------------------------------------------------------------------------------------------
void borrarPantalla() {
  //---------------------------------------------------------------------------------------------
  // Limpia OLED y también limpia el buffer lógico de 3 líneas (pantallaTexto[]),
  // para que el estado interno quede consistente con la pantalla vacía.
  //---------------------------------------------------------------------------------------------
  pantalla.clearDisplay();
  pantalla.display();

  pantallaTexto[0] = "";
  pantallaTexto[1] = "";
  pantallaTexto[2] = "";
}


bool iniciarPantalla() {
  Serial.println("Intentando iniciar OLED...");

  if (!oledPresente()) {
    Serial.println("No inicio OLED porque no esta presente");
    conDisplay = false;
    return false;
  }

  if (!pantalla.begin(SSD1306_SWITCHCAPVCC, SCREEN_ADDRESS)) {
    Serial.println("pantalla.begin fallo");
    conDisplay = false;
    return false;
  }

  conDisplay = true;

  pantalla.clearDisplay();
  pantalla.setTextColor(SSD1306_WHITE);
  pantalla.setTextSize(1);
  pantalla.setCursor(2, 0);
  pantalla.print("Ok");
  pantalla.display();

  Serial.println("OLED iniciada correctamente");
  return true;
}
bool oledPresente() {
  Wire.beginTransmission(SCREEN_ADDRESS);
  byte error = Wire.endTransmission();

  if (error == 0) {
    Serial.println("OLED detectada en I2C");
    return true;
  } else {
    Serial.print("OLED NO detectada. Error I2C: ");
    Serial.println(error);
    return false;
  }
}
//---------------------------------------------------------------------------------------------------------------------------
void iniciarProgramaPantalla() {
  //---------------------------------------------------------------------------------------------
  // Animación simple "Iniciando...." para el modo programa.
  // Va sumando puntos en la línea 1 para dar feedback visual.
  //---------------------------------------------------------------------------------------------
  borrarPantalla();  ///Borra el contenido de la pantalla oled..
  String aux = "Iniciando";
  for (int i = 0; i < 8; i++) {
    mostrarPantalla(aux, "", "");
    aux = aux + ".";
    delayPropio(50);
  }
  delayPropio(100);
}

//---------------------------------------------------------------------------------------------------------------------------
void iniciarRobotPantalla() {
  //---------------------------------------------------------------------------------------------
  // Animación de inicio general del robot:
  // Muestra "Iniciando" en la línea 2 y puntos creciendo en línea 3.
  //---------------------------------------------------------------------------------------------
  borrarPantalla();  ///Borra el contenido de la pantalla oled..
  String aux = "";
  for (int i = 0; i < 10; i++) {
    mostrarPantalla("", "Iniciando", aux);
    aux = aux + ".";
    delayPropio(100);
  }
  delayPropio(100);
}

//---------------------------------------------------------------------------------------------------------------------------
void iniciarBLEPantalla() {
  //---------------------------------------------------------------------------------------------
  // Animación de arranque BLE:
  // Muestra "bluetooth" en la línea 2 y puntos en la línea 3.
  //---------------------------------------------------------------------------------------------
  borrarPantalla();  ///Borra el contenido de la pantalla oled..
  String aux = "";
  for (int i = 0; i < 10; i++) {
    mostrarPantalla(NOMBRE, "bluetooth", aux);
    aux = aux + ".";
    delayPropio(100);
  }
  delayPropio(100);
}
