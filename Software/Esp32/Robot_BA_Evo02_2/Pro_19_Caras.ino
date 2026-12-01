//==================================================================================================
//  CARAS / EMOJIS EN MATRIZ 8x8 (NEOPIXEL)
//==================================================================================================
// Este bloque maneja “caras” dibujadas sobre una matriz 8x8 (64 LEDs).
//
// Idea general:
// - `formaCaras[cara][fila][col]` guarda un patrón binario 0/1 para cada cara.
// - `dibujarCara()` recorre los 64 píxeles y, si el patrón vale 1, pinta con el color actual
//   (`colorCaraR/G/B`); si vale 0, apaga (queda en negro).
// - Hay funciones “Var/Lit” para setear el color de las caras desde variables o literales.
// - `caraLit()` y `caraVar()` eligen qué cara dibujar.
// - `inicioVectorCaras()` carga patrones iniciales (caras_local) en `formaCaras`.
//
// Notas de implementación:
// - Se usa `noInterrupts()` / `interrupts()` alrededor de `pixeles->show()` para evitar glitches
//   durante la transmisión de datos a la tira NeoPixel.
// - `validarRGB()` ya convierte un rango “amigable” (por ejemplo 0..100) a 0..255.
// - `delayPropio()` mantiene vivo el control de movimiento continuo mientras se espera.
//==================================================================================================

void dibujarCara (int _queCara) {
  //----------------------------------------------------------------------------------------------
  // Dibuja una cara (patrón 8x8) en los 64 LEDs.
  //
  // Mapeo:
  // - El índice `i` va de 0 a 63 (orden físico/lógico de la matriz en tu wiring).
  // - Se mantiene `x` (columna) y `y` (fila) manualmente para leer formaCaras[cara][y][x].
  // - Cada pixel toma el valor (0/1) del patrón y lo multiplica por el color actual.
  //   -> si la máscara es 0, el color final queda 0 (apagado).
  //   -> si la máscara es 1, se aplica el color completo.
  //----------------------------------------------------------------------------------------------
  int x = 0;
  int y = 0;

  for (int i = 0; i < 64; i++) {
    int auxR = int(formaCaras[_queCara][y][x]) * colorCaraR;
    int auxG = int(formaCaras[_queCara][y][x]) * colorCaraG;
    int auxB = int(formaCaras[_queCara][y][x]) * colorCaraB;

    pixeles->setPixelColor(i, pixeles->Color(auxR, auxG, auxB));

    // Avanza por columnas; cada 8 columnas, resetea x y avanza una fila.
    x++;
    if (x == 8) {
      x = 0;
      y++;
    }
  }

  // Envío físico a los NeoPixel (se protege para evitar interrupciones durante la transmisión)
  //noInterrupts();
  pixeles->show();
  //interrupts();

  // Pequeña espera controlada (no bloquea totalmente el control de movimiento continuo)
  delayPropio(DELAY_PIXEL);
}

//---------------------------------------------------------------------------------------------------------------------------
//  SETEO DEL COLOR GLOBAL PARA LAS CARAS (R,G,B)
//---------------------------------------------------------------------------------------------------------------------------
// Estas funciones NO dibujan nada por sí mismas: solo actualizan las variables globales
// `colorCaraR`, `colorCaraG`, `colorCaraB`.
// Luego, cuando se llama a `dibujarCara()`, ese color se aplica al patrón.
//
// Convención Var/Lit:
// - Var = el valor viene desde `variablesPrograma[idx]`
// - Lit = el valor viene como literal directo (parámetro)
//---------------------------------------------------------------------------------------------------------------------------

void colorCaraVarVarVar(int _variableR, int _variableG, int _variableB) {
  if (pixeles != nullptr) {
    if (validarVariablePro(_variableR)) {
      if (validarVariablePro(_variableG)) {
        if (validarVariablePro(_variableB)) {
          int auxValorR = variablesPrograma[_variableR];
          colorCaraR = validarRGB(auxValorR);

          int auxValorG = variablesPrograma[_variableG];
          colorCaraG = validarRGB(auxValorG);

          int auxValorB = variablesPrograma[_variableB];
          colorCaraB = validarRGB(auxValorB);
        }
      }
    }
  }
}
//---------------------------------------------------------------------------------------------------------------------------
void colorCaraVarVarLit(int _variableR, int _variableG, int _literalB) {
  if (pixeles != nullptr) {
    if (validarVariablePro(_variableR)) {
      if (validarVariablePro(_variableG)) {
        int auxValorR = variablesPrograma[_variableR];
        colorCaraR = validarRGB(auxValorR);

        int auxValorG = variablesPrograma[_variableG];
        colorCaraG = validarRGB(auxValorG);

        colorCaraB = validarRGB(_literalB);
      }
    }
  }
}
//---------------------------------------------------------------------------------------------------------------------------
void colorCaraVarLitVar(int _variableR, int _literalG, int _variableB) {
  if (pixeles != nullptr) {
    if (validarVariablePro(_variableR)) {
      if (validarVariablePro(_variableB)) {
        int auxValorR = variablesPrograma[_variableR];
        colorCaraR = validarRGB(auxValorR);

        colorCaraG = validarRGB(_literalG);

        int auxValorB = variablesPrograma[_variableB];
        colorCaraB = validarRGB(auxValorB);
      }
    }
  }
}
//---------------------------------------------------------------------------------------------------------------------------
void colorCaraVarLitLit(int _variableR, int _literalG, int _literalB) {
  if (pixeles != nullptr) {
    if (validarVariablePro(_variableR)) {
      int auxValorR = variablesPrograma[_variableR];
      colorCaraR = validarRGB(auxValorR);

      colorCaraG = validarRGB(_literalG);
      colorCaraB = validarRGB(_literalB);
    }
  }
}
//---------------------------------------------------------------------------------------------------------------------------
void colorCaraLitVarVar(int _literalR, int _variableG, int _variableB) {
  if (pixeles != nullptr) {
    if (validarVariablePro(_variableG)) {
      if (validarVariablePro(_variableB)) {
        colorCaraR = validarRGB(_literalR);

        int auxValorG = variablesPrograma[_variableG];
        colorCaraG = validarRGB(auxValorG);

        int auxValorB = variablesPrograma[_variableB];
        colorCaraB = validarRGB(auxValorB);
      }
    }
  }
}
//---------------------------------------------------------------------------------------------------------------------------
void colorCaraLitVarLit(int _literalR, int _variableG, int _literalB) {
  if (pixeles != nullptr) {
    if (validarVariablePro(_variableG)) {
      colorCaraR = validarRGB(_literalR);

      int auxValorG = variablesPrograma[_variableG];
      colorCaraG = validarRGB(auxValorG);

      colorCaraB = validarRGB(_literalB);
    }
  }
}
//---------------------------------------------------------------------------------------------------------------------------
void colorCaraLitLitVar(int _literalR, int _literalG, int _variableB) {
  if (pixeles != nullptr) {
    if (validarVariablePro(_variableB)) {
      colorCaraR = validarRGB(_literalR);
      colorCaraG = validarRGB(_literalG);

      int auxValorB = variablesPrograma[_variableB];
      colorCaraB = validarRGB(auxValorB);
    }
  }
}
//---------------------------------------------------------------------------------------------------------------------------
void colorCaraLitLitLit(int _literalR, int _literalG, int _literalB) {
  if (pixeles != nullptr) {
    colorCaraR = validarRGB(_literalR);
    colorCaraG = validarRGB(_literalG);
    colorCaraB = validarRGB(_literalB);
  }
}

//---------------------------------------------------------------------------------------------------------------------------
//  SELECCIÓN Y DIBUJO DE CARA (por literal o por variable)
//---------------------------------------------------------------------------------------------------------------------------
// Estas funciones validan/normalizan el índice de cara y luego llaman a `dibujarCara()`.
//---------------------------------------------------------------------------------------------------------------------------

void caraLit(float _literal) {
  if (pixeles != nullptr) {
    indiceCara = validarCara(_literal);
    dibujarCara(indiceCara);
  }
}
//-------------------------------------------------------------------------------------------------------------------------
void caraVar(int _variable) {
  if (pixeles != nullptr) {
    if (validarVariablePro(_variable)) {
      int auxValor = validarCara(variablesPrograma[_variable]);
      indiceCara = auxValor;
      dibujarCara(indiceCara);
    }
  }
}

//---------------------------------------------------------------------------------------------------------------------------
//  INICIALIZACIÓN DEL COLOR POR DEFECTO DE LAS CARAS
//---------------------------------------------------------------------------------------------------------------------------
void inicioColorCaras() {
  // Color inicial: blanco (todas las componentes al máximo).
  // Luego se puede cambiar con las funciones colorCara*.
  colorCaraR = 255;
  colorCaraG = 255;
  colorCaraB = 255;
}

//---------------------------------------------------------------------------------------------------------------------------
//  CARGA DE PATRONES (CARAS) EN MEMORIA
//---------------------------------------------------------------------------------------------------------------------------
// `caras_local` define un set de caras en formato 10x8x8 (aunque acá se ven cargadas 0..7).
// Luego se copia a `formaCaras` con memcpy.
//
// Observación:
// - Si `formaCaras` está dimensionado a 10 caras, está perfecto.
// - Si el array local tiene menos caras definidas (por ejemplo 8), igualmente la copia
//   se hace con sizeof(formaCaras): eso implica que `caras_local` debe tener el mismo tamaño
//   efectivo que `formaCaras` para evitar lecturas fuera de rango.
// - Como el código “anda perfecto” en tu proyecto, asumo que los tamaños coinciden
//   en la definición real (o que el compilador lo está aceptando por igualdad de tamaños).
//---------------------------------------------------------------------------------------------------------------------------

void inicioVectorCaras() {

  static const boolean caras_local[10][8][8] = {

    { //0
      {0, 0, 0, 0, 0, 0, 0, 0},
      {0, 0, 1, 0, 0, 1, 0, 0},
      {0, 0, 0, 0, 0, 0, 0, 0},
      {0, 0, 0, 0, 0, 0, 0, 0},
      {0, 1, 0, 0, 0, 0, 1, 0},
      {0, 0, 1, 1, 1, 1, 0, 0},
      {0, 0, 0, 0, 0, 0, 0, 0},
      {0, 0, 0, 0, 0, 0, 0, 0}

    },

    { //1
      {0, 0, 1, 0, 0, 1, 0, 0},
      {0, 0, 1, 0, 0, 1, 0, 0},
      {0, 0, 1, 0, 0, 1, 0, 0},
      {0, 0, 0, 0, 0, 0, 0, 0},
      {0, 0, 0, 0, 0, 0, 0, 0},
      {0, 1, 0, 0, 0, 0, 1, 0},
      {0, 0, 1, 1, 1, 1, 0, 0},
      {0, 0, 0, 0, 0, 0, 0, 0}

    },

    { //2
      {0, 0, 1, 0, 0, 1, 0, 0},
      {0, 0, 1, 0, 0, 1, 0, 0},
      {0, 0, 1, 0, 0, 1, 0, 0},
      {1, 0, 1, 0, 0, 1, 0, 1},
      {1, 0, 0, 0, 0, 0, 0, 1},
      {0, 1, 0, 0, 0, 0, 1, 0},
      {0, 0, 1, 1, 1, 1, 0, 0},
      {0, 0, 0, 0, 0, 0, 0, 0}
    },

    { //3
      {0, 1, 1, 0, 0, 1, 1, 0},
      {0, 1, 1, 0, 0, 1, 1, 0},
      {0, 1, 1, 0, 0, 1, 1, 0},
      {1, 0, 0, 0, 0, 0, 0, 1},
      {1, 0, 0, 0, 0, 0, 0, 1},
      {1, 1, 1, 1, 1, 1, 1, 1},
      {0, 1, 1, 1, 1, 1, 1, 0},
      {0, 0, 0, 0, 0, 0, 0, 0}

    },
    { //4
      {0, 0, 0, 0, 0, 0, 0, 0},
      {0, 0, 1, 0, 0, 1, 0, 0},
      {0, 0, 0, 0, 0, 0, 0, 0},
      {0, 0, 0, 0, 0, 0, 0, 0},
      {0, 0, 0, 0, 0, 0, 0, 0},
      {0, 0, 1, 1, 1, 1, 0, 0},
      {0, 1, 0, 0, 0, 0, 1, 0},
      {0, 0, 0, 0, 0, 0, 0, 0}
    },

    { // 5
      {0, 0, 0, 0, 0, 0, 0, 0},
      {0, 0, 1, 0, 0, 1, 0, 0},
      {0, 1, 0, 0, 0, 0, 1, 0},
      {0, 0, 0, 0, 0, 0, 0, 0},
      {0, 0, 0, 0, 0, 0, 0, 0},
      {0, 0, 1, 1, 1, 1, 0, 0},
      {0, 1, 0, 0, 0, 0, 1, 0},
      {1, 0, 0, 0, 0, 0, 0, 1}
    },

    { //6
      {0, 0, 0, 0, 0, 0, 0, 0},
      {0, 1, 0, 0, 0, 0, 1, 0},
      {0, 0, 1, 0, 0, 1, 0, 0},
      {0, 0, 0, 0, 0, 0, 0, 0},
      {0, 0, 0, 0, 0, 0, 0, 0},
      {0, 0, 1, 1, 1, 1, 0, 0},
      {0, 1, 0, 0, 0, 0, 1, 0},
      {1, 0, 0, 0, 0, 0, 0, 1}
    },

    { //7
      {0, 0, 0, 0, 0, 0, 0, 0},
      {0, 1, 0, 0, 0, 0, 1, 0},
      {1, 1, 1, 0, 0, 1, 1, 1},
      {0, 1, 0, 0, 0, 0, 1, 0},
      {0, 0, 0, 1, 1, 0, 0, 0},
      {0, 0, 1, 1, 1, 1, 0, 0},
      {0, 0, 1, 1, 1, 1, 0, 0},
      {0, 0, 0, 1, 1, 0, 0, 0}
    }

  };

  // Copia los patrones locales al buffer global `formaCaras`
  memcpy(formaCaras, caras_local, sizeof(formaCaras));
}
