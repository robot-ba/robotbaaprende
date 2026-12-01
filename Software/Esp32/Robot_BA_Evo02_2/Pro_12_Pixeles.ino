//---------------------------------------------------------------------------------------------------------------------------
// SUBSISTEMA PIXELES / LUCES (NeoPixel / WS2812)
//---------------------------------------------------------------------------------------------------------------------------
// Este bloque implementa la "capa gráfica" del robot (LEDs):
//
// - Maneja un objeto global `pixeles` (puntero) que representa la tira NeoPixel.
// - Ofrece dos niveles de control:
//     1) CONTROL GLOBAL: colorearTodosPixeles(), brilloPixeles*(), apagarPixeles()
//     2) CONTROL POR SEGMENTOS ("luces"): colorearLuz() usando pixelesLuz[ ][]
//     3) CONTROL POR PIXEL: unPixel*() y la lógica de "lista" por BLE.
//
// - Se repite un patrón muy importante:
//     • setPixelColor() modifica un buffer interno (NO se ve todavía).
//     • show() envía el buffer a la tira (se hace visible).
//   Por eso existen:
//     - finPixel() : "flush" explícito (show) al final de una secuencia
//     - listaPixeles() : carga muchos valores y luego hace un único show()
//
//---------------------------------------------------------------------------------------------------------------------------
//---------------------------------------------------------------------------------------------------------------------------
// Colorea una "luz" (segmento) dentro de la tira.
//
// Parámetros:
// - _queLuz: índice de segmento (luz) dentro de pixelesLuz[][].
// - _r,_g,_b: colores (ya en rango 0..255).
//
// pixelesLuz[_queLuz][0] = índice inicial (inclusive)
// pixelesLuz[_queLuz][1] = índice final (exclusive)   (se deduce por el for i < fin)
//
// Flujo:
// - Recorre el rango de pixeles del segmento y setea el color.
// - show() para aplicar cambios.
// - delayPropio() para una pausa estándar de este subsistema.
//---------------------------------------------------------------------------------------------------------------------------
void colorearLuz(int _queLuz, int _r, int _g, int _b) {

  for (int i = pixelesLuz[_queLuz][0]; i < pixelesLuz[_queLuz][1]; i++) {
    pixeles->setPixelColor(i, pixeles->Color(_r, _g, _b));
  }

  pixeles->show();
  delayPropio(DELAY_PIXEL);
}

// -----------------------------------------------------------------------------------------------------
// Carga una lista de pixeles desde el buffer BLE (vectorDatosBle) y la aplica de una sola vez.
//
// Idea general:
// - Desde/hasta definen el rango de pixeles a escribir.
// - Luego, a partir de `indice = 8`, se leen triples (R,G,B) por cada pixel.
// - Se hace un único show() al final para evitar parpadeo y mejorar rendimiento.
//
// Detalles del protocolo:
// - POS_DESDE_PIXELES_LISTA: pixel inicial
// - POS_CANT_PIXELES_LISTA: pixel final (o cantidad, según nombre; acá se usa como "hasta")
// - A partir del índice 8 vienen los valores RGB secuenciales.
// - Los RGB llegan en escala 0..100 (por eso validarRGB()) y se convierten a 0..255.
//
// Nota:
// - pixeles->clear() borra el buffer interno antes de cargar la lista.
//---------------------------------------------------------------------------------------------------------------------------
void listaPixeles() {

  int desde = vectorDatosBle[POS_DESDE_PIXELES_LISTA];
  int hasta = vectorDatosBle[POS_CANT_PIXELES_LISTA];
  int indice = 8;

  pixeles->clear();

  for (int i = desde; i < hasta; i++) {
    // 1. Leer los componentes en el orden en que vienen de la PC (R, G, B)
    int r_in = validarRGB(vectorDatosBle[indice]);      // Valor de Rojo
    int g_in = validarRGB(vectorDatosBle[indice + 1]);  // Valor de Verde
    int b_in = validarRGB(vectorDatosBle[indice + 2]);  // Valor de Azul

    pixeles->setPixelColor(i, pixeles->Color(r_in, g_in, b_in));

    indice += 3;
  }

  pixeles->show();
  delayPropio(DELAY_PIXEL);
}

// -----------------------------------------------------------------------------------------------------
// Colorea TODA la tira con un único color (R,G,B).
//
// Notas:
// - Revisa pixeles != nullptr para evitar crash si el objeto no existe.
// - setPixelColor() arma el buffer.
// - show() lo envía a la tira.
// - delayPropio() agrega la pausa estándar del subsistema.
//---------------------------------------------------------------------------------------------------------------------------
void colorearTodosPixeles(int _r, int _g, int _b) {

  if (pixeles != nullptr) {
    for (int i = 0; i < CANTIDAD_PIXELES; i++) {
      pixeles->setPixelColor(i, pixeles->Color(_r, _g, _b));  //GRB
    }

    pixeles->show();
    delayPropio(DELAY_PIXEL);
  }
}

// -----------------------------------------------------------------------------------------------------
// Cambia el brillo de la tira usando el valor guardado en una variable del programa.
//
// - Lee variablesPrograma[_variable] (escala lógica, típicamente 0..100)
// - validarBrillo() convierte a rango real (0..BRILLO_MAX_PIXELES)
// - setBrightness() actualiza el brillo global del objeto NeoPixel
//
// Importante:
// - setBrightness() NO hace show() automáticamente.
//   Queda aplicado para la próxima vez que se llame show().
//---------------------------------------------------------------------------------------------------------------------------
void brilloPixelesVar(int _variable) {
  if (pixeles != nullptr) {
    if (validarVariablePro(_variable)) {
      float auxValor = variablesPrograma[_variable];
      brilloPixel = validarBrillo(auxValor);
      pixeles->setBrightness(brilloPixel);
    }
  }
}

// -----------------------------------------------------------------------------------------------------
// Cambia el brillo de la tira a partir de un literal (valor directo).
// - Mismo criterio que brilloPixelesVar, pero sin variables.
// - Tampoco hace show(): el brillo se verá en el próximo show().
//---------------------------------------------------------------------------------------------------------------------------
void brilloPixelesLit(float _literal) {
  if (pixeles != nullptr) {
    brilloPixel = validarBrillo(_literal);
    pixeles->setBrightness(brilloPixel);
  }
}

//--------------------------------------------------------------------------------------------------------
// Libera memoria del objeto NeoPixel.
//
// - Si pixeles fue creado con new, esto evita leaks al cambiar de modo.
// - Se setea a nullptr para marcar "no inicializado" y evitar usos posteriores.
//---------------------------------------------------------------------------------------------------------------------------
void eliminarObjetoPixel() {
  if (pixeles != nullptr) {
    delete pixeles;
    pixeles = nullptr;
  }
}

//------------------------------------------------------------------------------------------------------
// Apaga todos los pixeles.
//
// - clear() pone todos a 0 en el buffer.
// - show() envía "apagado" a la tira.
// - Protegido con noInterrupts() por el timing del WS2812.
//---------------------------------------------------------------------------------------------------------------------------
void apagarPixeles() {
  if (pixeles != nullptr) {

    pixeles->clear();
    pixeles->show();

    delayPropio(DELAY_PIXEL);
  }
}

// -----------------------------------------------------------------------------------------------------
// FAMILIA pixelXXX : "pintar toda la tira" con combinaciones Var/Lit para R,G,B.
//
// Convención:
// - Var = se toma de variablesPrograma[]
// - Lit = viene literal ya en el paquete de instrucción
// - validarRGB() asegura rango 0..255 (desde 0..100)
//
// Todas terminan llamando a colorearTodosPixeles().
//---------------------------------------------------------------------------------------------------------------------------

// -----------------------------------------------------------------------------------------------------
void pixelVarVarVar(int _variableR, int _variableG, int _variableB) {
  if (pixeles != nullptr) {
    if (validarVariablePro(_variableR)) {
      if (validarVariablePro(_variableG)) {
        if (validarVariablePro(_variableB)) {
          int auxValorR = validarRGB(variablesPrograma[_variableR]);

          int auxValorG = validarRGB(variablesPrograma[_variableG]);

          int auxValorB = validarRGB(variablesPrograma[_variableB]);

          colorearTodosPixeles(auxValorR, auxValorG, auxValorB);
        }
      }
    }
  }
}

// -----------------------------------------------------------------------------------------------------
void pixelVarVarLit(int _variableR, int _variableG, float _literalB) {
  if (pixeles != nullptr) {
    if (validarVariablePro(_variableR)) {
      if (validarVariablePro(_variableG)) {
        int auxValorR = validarRGB(variablesPrograma[_variableR]);

        int auxValorG = validarRGB(variablesPrograma[_variableG]);

        int auxValorB = validarRGB(_literalB);

        colorearTodosPixeles(auxValorR, auxValorG, auxValorB);
      }
    }
  }
}

// -----------------------------------------------------------------------------------------------------
void pixelVarLitVar(int _variableR, float _literalG, int _variableB) {
  if (pixeles != nullptr) {
    if (validarVariablePro(_variableR)) {
      if (validarVariablePro(_variableB)) {
        int auxValorR = validarRGB(variablesPrograma[_variableR]);

        int auxValorG = validarRGB(_literalG);

        int auxValorB = validarRGB(variablesPrograma[_variableB]);

        colorearTodosPixeles(auxValorR, auxValorG, auxValorB);
      }
    }
  }
}

// -----------------------------------------------------------------------------------------------------
void pixelVarLitLit(int _variableR, float _literalG, float _literalB) {
  if (pixeles != nullptr) {
    //Serial.println("pixeles");
    if (validarVariablePro(_variableR)) {
      //Serial.println("validarVariablePro");
      int auxValorR = validarRGB(variablesPrograma[_variableR]);

      int auxValorG = validarRGB(_literalG);

      int auxValorB = validarRGB(_literalB);

      colorearTodosPixeles(auxValorR, auxValorG, auxValorB);
    }
  }
}

// -----------------------------------------------------------------------------------------------------
void pixelLitVarVar(float _literalR, int _variableG, int _variableB) {
  if (pixeles != nullptr) {
    if (validarVariablePro(_variableG)) {
      if (validarVariablePro(_variableB)) {
        int auxValorR = validarRGB(_literalR);

        int auxValorG = validarRGB(variablesPrograma[_variableG]);

        int auxValorB = validarRGB(variablesPrograma[_variableB]);

        colorearTodosPixeles(auxValorR, auxValorG, auxValorB);
      }
    }
  }
}

// -----------------------------------------------------------------------------------------------------
void pixelLitVarLit(float _literalR, int _variableG, float _literalB) {
  if (pixeles != nullptr) {
    if (validarVariablePro(_variableG)) {
      int auxValorR = validarRGB(_literalR);

      int auxValorG = validarRGB(variablesPrograma[_variableG]);

      int auxValorB = validarRGB(_literalB);

      colorearTodosPixeles(auxValorR, auxValorG, auxValorB);
    }
  }
}

// -----------------------------------------------------------------------------------------------------
void pixelLitLitVar(float _literalR, float _literalG, int _variableB) {
  if (pixeles != nullptr) {
    if (validarVariablePro(_variableB)) {
      int auxValorR = validarRGB(_literalR);

      int auxValorG = validarRGB(_literalG);

      int auxValorB = validarRGB(variablesPrograma[_variableB]);

      colorearTodosPixeles(auxValorR, auxValorG, auxValorB);
    }
  }
}

// -----------------------------------------------------------------------------------------------------
void pixelLitLitLit(float _literalR, float _literalG, float _literalB) {
  if (pixeles != nullptr) {
    int auxValorR = validarRGB(_literalR);
    int auxValorG = validarRGB(_literalG);
    int auxValorB = validarRGB(_literalB);
    colorearTodosPixeles(auxValorR, auxValorG, auxValorB);
  }
}

// -----------------------------------------------------------------------------------------------------
// -----------------------------------------------------------------------------------------------------
// FAMILIA unPixelXXXX : setear UN pixel con combinaciones Var/Lit para:
// - P (posición / índice de pixel)
// - R,G,B (color)
//
// Importante:
// - A diferencia de pixelXXX, acá NO se llama show() inmediatamente.
// - Esto permite "armar" una escena pixel por pixel y luego hacer finPixel() para mostrar todo junto.
// - Por eso existe finPixel(): funciona como commit/flush.
//
// Patrón general:
// - Validar variables si corresponden.
// - Convertir RGB de escala lógica a 0..255.
// - Validar el índice de pixel (validarPixel).
// - setPixelColor() sobre el buffer.
//
//---------------------------------------------------------------------------------------------------------------------------

// -----------------------------------------------------------------------------------------------------
void unPixelVarVarVarVar(int _variableP, int _variableR, int _variableG, int _variableB) {
  if (validarVariablePro(_variableP)) {
    if (validarVariablePro(_variableR)) {
      if (validarVariablePro(_variableG)) {
        if (validarVariablePro(_variableB)) {
          int auxValorR = validarRGB(variablesPrograma[_variableR]);

          int auxValorG = validarRGB(variablesPrograma[_variableG]);

          int auxValorB = validarRGB(variablesPrograma[_variableB]);

          int auxPixel = variablesPrograma[_variableP];
          auxPixel = validarPixel(auxPixel);

          pixeles->setPixelColor(auxPixel, pixeles->Color(auxValorR, auxValorG, auxValorB));
        }
      }
    }
  }
}

// -----------------------------------------------------------------------------------------------------
void unPixelVarVarVarLit(int _variableP, int _variableR, int _variableG, float _literalB) {
  if (validarVariablePro(_variableP)) {
    if (validarVariablePro(_variableR)) {
      if (validarVariablePro(_variableG)) {
        int auxValorR = validarRGB(variablesPrograma[_variableR]);

        int auxValorG = validarRGB(variablesPrograma[_variableG]);

        int auxValorB = validarRGB(_literalB);

        int auxPixel = variablesPrograma[_variableP];
        auxPixel = validarPixel(auxPixel);

        pixeles->setPixelColor(auxPixel, pixeles->Color(auxValorR, auxValorG, auxValorB));
      }
    }
  }
}

// -----------------------------------------------------------------------------------------------------
void unPixelVarVarLitVar(int _variableP, int _variableR, float _literalG, int _variableB) {
  if (validarVariablePro(_variableP)) {
    if (validarVariablePro(_variableR)) {
      if (validarVariablePro(_variableB)) {
        int auxValorR = validarRGB(variablesPrograma[_variableR]);

        int auxValorG = validarRGB(_literalG);

        int auxValorB = validarRGB(variablesPrograma[_variableB]);


        int auxPixel = variablesPrograma[_variableP];
        auxPixel = validarPixel(auxPixel);

        pixeles->setPixelColor(auxPixel, pixeles->Color(auxValorR, auxValorG, auxValorB));
      }
    }
  }
}

// -----------------------------------------------------------------------------------------------------
void unPixelVarVarLitLit(int _variableP, int _variableR, float _literalG, float _literalB) {
  if (validarVariablePro(_variableP)) {
    if (validarVariablePro(_variableR)) {

      int auxValorR = validarRGB(variablesPrograma[_variableR]);

      int auxValorG = validarRGB(_literalG);

      int auxValorB = validarRGB(_literalB);

      int auxPixel = variablesPrograma[_variableP];
      auxPixel = validarPixel(auxPixel);

      pixeles->setPixelColor(auxPixel, pixeles->Color(auxValorR, auxValorG, auxValorB));
    }
  }
}

// -----------------------------------------------------------------------------------------------------
void unPixelVarLitVarVar(int _variableP, float _literalR, int _variableG, int _variableB) {
  if (validarVariablePro(_variableP)) {

    if (validarVariablePro(_variableG)) {
      if (validarVariablePro(_variableB)) {
        int auxValorR = validarRGB(_literalR);

        int auxValorG = validarRGB(variablesPrograma[_variableG]);

        int auxValorB = validarRGB(variablesPrograma[_variableB]);

        int auxPixel = variablesPrograma[_variableP];
        auxPixel = validarPixel(auxPixel);

        pixeles->setPixelColor(auxPixel, pixeles->Color(auxValorR, auxValorG, auxValorB));
      }
    }
  }
}

// -----------------------------------------------------------------------------------------------------
void unPixelVarLitVarLit(int _variableP, float _literalR, int _variableG, float _literalB) {
  if (validarVariablePro(_variableP)) {
    if (validarVariablePro(_variableG)) {

      int auxValorR = validarRGB(_literalR);

      int auxValorG = validarRGB(variablesPrograma[_variableG]);

      int auxValorB = validarRGB(_literalB);

      int auxPixel = variablesPrograma[_variableP];
      auxPixel = validarPixel(auxPixel);

      pixeles->setPixelColor(auxPixel, pixeles->Color(auxValorR, auxValorG, auxValorB));
    }
  }
}

// -----------------------------------------------------------------------------------------------------
void unPixelVarLitLitVar(int _variableP, float _literalR, float _literalG, int _variableB) {
  if (validarVariablePro(_variableP)) {
    if (validarVariablePro(_variableB)) {
      int auxValorR = validarRGB(_literalR);

      int auxValorG = validarRGB(_literalG);

      int auxValorB = validarRGB(variablesPrograma[_variableB]);

      int auxPixel = variablesPrograma[_variableP];
      auxPixel = validarPixel(auxPixel);

      pixeles->setPixelColor(auxPixel, pixeles->Color(auxValorR, auxValorG, auxValorB));
    }
  }
}

// -----------------------------------------------------------------------------------------------------
void unPixelVarLitLitLit(int _variableP, float _literalR, float _literalG, float _literalB) {

  if (validarVariablePro(_variableP)) {

    int auxValorR = validarRGB(_literalR);

    int auxValorG = validarRGB(_literalG);

    int auxValorB = validarRGB(_literalB);

    int auxPixel = variablesPrograma[_variableP];
    auxPixel = validarPixel(auxPixel);

    pixeles->setPixelColor(auxPixel, pixeles->Color(auxValorR, auxValorG, auxValorB));
  }
}

// -----------------------------------------------------------------------------------------------------
// -----------------------------------------------------------------------------------------------------
void unPixelLitVarVarVar(float _literalP, int _variableR, int _variableG, int _variableB) {

  if (validarVariablePro(_variableR)) {
    if (validarVariablePro(_variableG)) {
      if (validarVariablePro(_variableB)) {
        int auxValorR = validarRGB(variablesPrograma[_variableR]);

        int auxValorG = validarRGB(variablesPrograma[_variableG]);

        int auxValorB = validarRGB(variablesPrograma[_variableB]);

        int auxPixel = validarPixel(_literalP);

        pixeles->setPixelColor(auxPixel, pixeles->Color(auxValorR, auxValorG, auxValorB));
      }
    }
  }
}

// -----------------------------------------------------------------------------------------------------
void unPixelLitVarVarLit(float _literalP, int _variableR, int _variableG, float _literalB) {

  if (validarVariablePro(_variableR)) {
    if (validarVariablePro(_variableG)) {

      int auxValorR = validarRGB(variablesPrograma[_variableR]);

      int auxValorG = validarRGB(variablesPrograma[_variableG]);

      int auxValorB = validarRGB(_literalB);

      int auxPixel = validarPixel(_literalP);

      pixeles->setPixelColor(auxPixel, pixeles->Color(auxValorR, auxValorG, auxValorB));
    }
  }
}

// -----------------------------------------------------------------------------------------------------
void unPixelLitVarLitVar(float _literalP, int _variableR, float _literalG, int _variableB) {

  if (validarVariablePro(_variableR)) {
    if (validarVariablePro(_variableB)) {
      int auxValorR = validarRGB(variablesPrograma[_variableR]);

      int auxValorG = validarRGB(_literalG);

      int auxValorB = validarRGB(variablesPrograma[_variableB]);

      int auxPixel = validarPixel(_literalP);

      pixeles->setPixelColor(auxPixel, pixeles->Color(auxValorR, auxValorG, auxValorB));
    }
  }
}

// -----------------------------------------------------------------------------------------------------
void unPixelLitVarLitLit(float _literalP, int _variableR, float _literalG, float _literalB) {

  if (validarVariablePro(_variableR)) {

    int auxValorR = validarRGB(variablesPrograma[_variableR]);

    int auxValorG = validarRGB(_literalG);

    int auxValorB = validarRGB(_literalB);

    int auxPixel = validarPixel(_literalP);

    pixeles->setPixelColor(auxPixel, pixeles->Color(auxValorR, auxValorG, auxValorB));
  }
}

// -----------------------------------------------------------------------------------------------------
void unPixelLitLitVarVar(float _literalP, float _literalR, int _variableG, int _variableB) {

  if (validarVariablePro(_variableG)) {
    if (validarVariablePro(_variableB)) {
      int auxValorR = validarRGB(_literalR);

      int auxValorG = validarRGB(variablesPrograma[_variableG]);

      int auxValorB = validarRGB(variablesPrograma[_variableB]);

      int auxPixel = validarPixel(_literalP);

      pixeles->setPixelColor(auxPixel, pixeles->Color(auxValorR, auxValorG, auxValorB));
    }
  }
}

// -----------------------------------------------------------------------------------------------------
void unPixelLitLitVarLit(float _literalP, float _literalR, int _variableG, float _literalB) {

  if (validarVariablePro(_variableG)) {

    int auxValorR = validarRGB(_literalR);

    int auxValorG = validarRGB(variablesPrograma[_variableG]);

    int auxValorB = validarRGB(_literalB);

    int auxPixel = validarPixel(_literalP);

    pixeles->setPixelColor(auxPixel, pixeles->Color(auxValorR, auxValorG, auxValorB));
  }
}

// -----------------------------------------------------------------------------------------------------
void unPixelLitLitLitVar(float _literalP, float _literalR, float _literalG, int _variableB) {
  if (validarVariablePro(_variableB)) {
    int auxValorR = validarRGB(_literalR);

    int auxValorG = validarRGB(_literalG);

    int auxValorB = validarRGB(variablesPrograma[_variableB]);

    int auxPixel = validarPixel(_literalP);

    pixeles->setPixelColor(auxPixel, pixeles->Color(auxValorR, auxValorG, auxValorB));
  }
}

// -----------------------------------------------------------------------------------------------------
void unPixelLitLitLitLit(float _literalP, float _literalR, float _literalG, float _literalB) {

  int auxValorR = validarRGB(_literalR);
  int auxValorG = validarRGB(_literalG);
  int auxValorB = validarRGB(_literalB);
  int auxPixel = validarPixel(_literalP);

  pixeles->setPixelColor(auxPixel, pixeles->Color(auxValorR, auxValorG, auxValorB));
}

// -----------------------------------------------------------------------------------------------------
// "Commit" explícito de los cambios acumulados en el buffer NeoPixel.
//
// Se usa típicamente después de una serie de unPixel*() para evitar show() en cada pixel.
//---------------------------------------------------------------------------------------------------------------------------
void finPixel() {
  
  if (pixeles == nullptr) {
    Serial.println("[PIXEL] ERROR: NeoPixel no inicializado");
    return;
  }

  pixeles->show();
  delayPropio(DELAY_PIXEL);
  
}

// -----------------------------------------------------------------------------------------------------


// -----------------------------------------------------------------------------------------------------
// -----------------------------------------------------------------------------------------------------
// FAMILIA luzXXXX : Colorear un SEGMENTO ("luz") con combinaciones Var/Lit para:
// - Luz (segmento)
// - R,G,B (color)
//
// Diferencia con unPixel:
// - luzXXXX llama a colorearLuz(), que incluye show() adentro.
// - O sea: cada llamada a luzXXXX actualiza visible inmediatamente.
//
// Nota:
// - Se valida el índice de "luz" usando validarLuz() cuando viene de variable.
//---------------------------------------------------------------------------------------------------------------------------

// -----------------------------------------------------------------------------------------------------
void luzVarVarVarVar(int _variableLuz, int _variableR, int _variableG, int _variableB) {
  if (validarVariablePro(_variableLuz)) {
    if (validarVariablePro(_variableR)) {
      if (validarVariablePro(_variableG)) {
        if (validarVariablePro(_variableB)) {
          int auxValorR = validarRGB(variablesPrograma[_variableR]);

          int auxValorG = validarRGB(variablesPrograma[_variableG]);

          int auxValorB = validarRGB(variablesPrograma[_variableB]);

          int auxLuz = validarLuz(variablesPrograma[_variableLuz]);

          colorearLuz(auxLuz, auxValorR, auxValorG, auxValorB);
        }
      }
    }
  }
}

// -----------------------------------------------------------------------------------------------------
void luzVarVarVarLit(int _variableLuz, int _variableR, int _variableG, float _literalB) {
  if (validarVariablePro(_variableLuz)) {
    if (validarVariablePro(_variableR)) {
      if (validarVariablePro(_variableG)) {
        int auxValorR = validarRGB(variablesPrograma[_variableR]);

        int auxValorG = validarRGB(variablesPrograma[_variableG]);

        int auxValorB = validarRGB(_literalB);

        int auxLuz = validarLuz(variablesPrograma[_variableLuz]);

        colorearLuz(auxLuz, auxValorR, auxValorG, auxValorB);
      }
    }
  }
}

// -----------------------------------------------------------------------------------------------------
void luzVarVarLitVar(int _variableLuz, int _variableR, float _literalG, int _variableB) {
  if (validarVariablePro(_variableLuz)) {
    if (validarVariablePro(_variableR)) {
      if (validarVariablePro(_variableB)) {
        int auxValorR = validarRGB(variablesPrograma[_variableR]);

        int auxValorG = validarRGB(_literalG);

        int auxValorB = validarRGB(variablesPrograma[_variableB]);

        int auxLuz = validarLuz(variablesPrograma[_variableLuz]);

        colorearLuz(auxLuz, auxValorR, auxValorG, auxValorB);
      }
    }
  }
}

// -----------------------------------------------------------------------------------------------------
void luzVarVarLitLit(int _variableLuz, int _variableR, float _literalG, float _literalB) {
  if (validarVariablePro(_variableLuz)) {
    if (validarVariablePro(_variableR)) {

      int auxValorR = validarRGB(variablesPrograma[_variableR]);

      int auxValorG = validarRGB(_literalG);

      int auxValorB = validarRGB(_literalB);

      int auxLuz = validarLuz(variablesPrograma[_variableLuz]);

      colorearLuz(auxLuz, auxValorR, auxValorG, auxValorB);
    }
  }
}

// -----------------------------------------------------------------------------------------------------
void luzVarLitVarVar(int _variableLuz, float _literalR, int _variableG, int _variableB) {
  if (validarVariablePro(_variableLuz)) {

    if (validarVariablePro(_variableG)) {
      if (validarVariablePro(_variableB)) {
        int auxValorR = validarRGB(_literalR);

        int auxValorG = validarRGB(variablesPrograma[_variableG]);

        int auxValorB = validarRGB(variablesPrograma[_variableB]);

        int auxLuz = validarLuz(variablesPrograma[_variableLuz]);

        colorearLuz(auxLuz, auxValorR, auxValorG, auxValorB);
      }
    }
  }
}

// -----------------------------------------------------------------------------------------------------
void luzVarLitVarLit(int _variableLuz, float _literalR, int _variableG, float _literalB) {
  if (validarVariablePro(_variableLuz)) {
    if (validarVariablePro(_variableG)) {

      int auxValorR = validarRGB(_literalR);

      int auxValorG = validarRGB(variablesPrograma[_variableG]);

      int auxValorB = validarRGB(_literalB);

      int auxLuz = validarLuz(variablesPrograma[_variableLuz]);

      colorearLuz(auxLuz, auxValorR, auxValorG, auxValorB);
    }
  }
}

// -----------------------------------------------------------------------------------------------------
void luzVarLitLitVar(int _variableLuz, float _literalR, float _literalG, int _variableB) {
  if (validarVariablePro(_variableLuz)) {
    if (validarVariablePro(_variableB)) {
      int auxValorR = validarRGB(_literalR);

      int auxValorG = validarRGB(_literalG);

      int auxValorB = validarRGB(variablesPrograma[_variableB]);

      int auxLuz = validarLuz(variablesPrograma[_variableLuz]);

      colorearLuz(auxLuz, auxValorR, auxValorG, auxValorB);
    }
  }
}

// -----------------------------------------------------------------------------------------------------
void luzVarLitLitLit(int _variableLuz, float _literalR, float _literalG, float _literalB) {
  if (validarVariablePro(_variableLuz)) {
    int auxValorR = validarRGB(_literalR);

    int auxValorG = validarRGB(_literalG);

    int auxValorB = validarRGB(_literalB);

    int auxLuz = validarLuz(variablesPrograma[_variableLuz]);

    colorearLuz(auxLuz, auxValorR, auxValorG, auxValorB);
  }
}

// -----------------------------------------------------------------------------------------------------
// -----------------------------------------------------------------------------------------------------
void luzLitVarVarVar(float _literalLuz, int _variableR, int _variableG, int _variableB) {

  if (validarVariablePro(_variableR)) {
    if (validarVariablePro(_variableG)) {
      if (validarVariablePro(_variableB)) {
        int auxValorR = validarRGB(variablesPrograma[_variableR]);

        int auxValorG = validarRGB(variablesPrograma[_variableG]);

        int auxValorB = validarRGB(variablesPrograma[_variableB]);

        int auxLuz = validarLuz(_literalLuz);

        colorearLuz(auxLuz, auxValorR, auxValorG, auxValorB);
      }
    }
  }
}

// -----------------------------------------------------------------------------------------------------
void luzLitVarVarLit(float _literalLuz, int _variableR, int _variableG, float _literalB) {

  if (validarVariablePro(_variableR)) {
    if (validarVariablePro(_variableG)) {

      int auxValorR = validarRGB(variablesPrograma[_variableR]);

      int auxValorG = validarRGB(variablesPrograma[_variableG]);

      int auxValorB = validarRGB(_literalB);

      int auxLuz = validarLuz(_literalLuz);

      colorearLuz(auxLuz, auxValorR, auxValorG, auxValorB);
    }
  }
}

// -----------------------------------------------------------------------------------------------------
void luzLitVarLitVar(float _literalLuz, int _variableR, float _literalG, int _variableB) {

  if (validarVariablePro(_variableR)) {
    if (validarVariablePro(_variableB)) {
      int auxValorR = validarRGB(variablesPrograma[_variableR]);

      int auxValorG = validarRGB(_literalG);

      int auxValorB = validarRGB(variablesPrograma[_variableB]);

      int auxLuz = validarLuz(_literalLuz);

      colorearLuz(auxLuz, auxValorR, auxValorG, auxValorB);
    }
  }
}

// -----------------------------------------------------------------------------------------------------
void luzLitVarLitLit(float _literalLuz, int _variableR, float _literalG, float _literalB) {

  if (validarVariablePro(_variableR)) {

    int auxValorR = validarRGB(variablesPrograma[_variableR]);

    int auxValorG = validarRGB(_literalG);

    int auxValorB = validarRGB(_literalB);

    int auxLuz = validarLuz(_literalLuz);

    colorearLuz(auxLuz, auxValorR, auxValorG, auxValorB);
  }
}

// -----------------------------------------------------------------------------------------------------
void luzLitLitVarVar(float _literalLuz, float _literalR, int _variableG, int _variableB) {

  if (validarVariablePro(_variableG)) {
    if (validarVariablePro(_variableB)) {
      int auxValorR = validarRGB(_literalR);

      int auxValorG = validarRGB(variablesPrograma[_variableG]);

      int auxValorB = validarRGB(variablesPrograma[_variableB]);

      int auxLuz = validarLuz(_literalLuz);

      colorearLuz(auxLuz, auxValorR, auxValorG, auxValorB);
    }
  }
}

// -----------------------------------------------------------------------------------------------------
void luzLitLitVarLit(float _literalLuz, float _literalR, int _variableG, float _literalB) {

  if (validarVariablePro(_variableG)) {
    int auxValorR = validarRGB(_literalR);

    int auxValorG = validarRGB(variablesPrograma[_variableG]);

    int auxValorB = validarRGB(_literalB);

    int auxLuz = validarLuz(_literalLuz);

    colorearLuz(auxLuz, auxValorR, auxValorG, auxValorB);
  }
}

// -----------------------------------------------------------------------------------------------------
void luzLitLitLitVar(float _literalLuz, float _literalR, float _literalG, int _variableB) {
  if (validarVariablePro(_variableB)) {
    int auxValorR = validarRGB(_literalR);

    int auxValorG = validarRGB(_literalG);

    int auxValorB = validarRGB(variablesPrograma[_variableB]);

    int auxLuz = validarLuz(_literalLuz);

    colorearLuz(auxLuz, auxValorR, auxValorG, auxValorB);
  }
}

// -----------------------------------------------------------------------------------------------------
void luzLitLitLitLit(float _literalLuz, float _literalR, float _literalG, float _literalB) {

  int auxValorR = validarRGB(_literalR);
  int auxValorG = validarRGB(_literalG);
  int auxValorB = validarRGB(_literalB);
  int auxLuz = validarLuz(_literalLuz);

  colorearLuz(auxLuz, auxValorR, auxValorG, auxValorB);
}
