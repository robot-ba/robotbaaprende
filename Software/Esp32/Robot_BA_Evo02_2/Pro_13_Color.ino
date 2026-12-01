//-----------------------------------------------------------------------------------------------------------
// SENSOR DE COLOR (entrada por Serial) + CLASIFICACIÓN POR DISTANCIA EN ESPACIO RGB
//-----------------------------------------------------------------------------------------------------------
// Este bloque hace 2 cosas:
//
// 1) Lectura/parseo del sensor por puerto Serial (controlSensorColor):
//    - Lee bytes crudos desde Serial.
//    - Detecta un patrón de "encabezado" repetido (doble byte) para sincronizar un paquete.
//    - Acumula bytes en un buffer (buffer_color[]) hasta completar el tamaño esperado.
//    - Cuando se completa el paquete (indiceSerial == 7), extrae R/G/B del buffer.
//
// 2) Clasificación del color (detectarColor):
//    - Compara el RGB leído con una tabla de colores de referencia (rgb[i][0..2]).
//    - Calcula distancia euclídea (sqrt(dR² + dG² + dB²)) para cada color de referencia.
//    - Elige el color con menor distancia como "mejorColor".
//
// Además hay una capa de "estabilización" (antirruido):
// - Se intenta evitar que el color "salte" ante pequeñas variaciones.
// - Se usa ganadorColorAnterior y contadorIgualColor como histéresis / debounce.
//

//-----------------------------------------------------------------------------------------------------------
//CL pin serial https://makerselectronics.com/product/color-recognition-sensor-module-gy-33-tcs34725/?srsltid=AfmBOop_tTWn45ANKBK7Y_oYPRRm1xUm-Qi9uRCpSbk7qs7Jq6DpHXGg
// -----------------------------------------------------------------------------------------------------
// Expone el último color estable detectado hacia el "lenguaje" / programa del robot.
//
// - Solo opera si el modo/color está habilitado (esColor).
// - Copia el valor global `colorFinal` dentro de variablesPrograma[_variable].
// - `colorFinal` se actualiza en controlSensorColor() cuando llega un nuevo paquete válido.
//
// Esto permite que el “programa” del robot lea el color como si fuera un sensor estándar.
//-----------------------------------------------------------------------------------------------------------
void leerColor(int _variable) {
  if (esColor ) {
    if (validarVariablePro(_variable)) {
      variablesPrograma[_variable] = colorFinal;
      //Serial.println(colorFinal);
    }
  }
}

// -----------------------------------------------------------------------------------------------------
// Rutina de actualización del sensor de color.
// Idealmente se llama repetidamente dentro del loop principal.
//
// Flujo detallado:
// - Si esColor está activo, se procesan todos los bytes disponibles en Serial.
// - Se lee byte a byte, construyendo un paquete en buffer_color[].
// - Sincronización del paquete:
//     * Si el byte actual y el anterior son ENCABEZADO_COLOR, se interpreta como inicio de trama.
//     * Cuando se detecta esa condición, se fuerza indiceSerial = 0 para comenzar a llenar el buffer.
// - Cuando indiceSerial llega a 7:
//     * Se asume que ya hay suficientes bytes cargados para extraer RGB en posiciones fijas:
//         r = buffer_color[2], g = buffer_color[3], b = buffer_color[4]
//     * Se calcula un color clasificado con detectarColor(r,g,b).
//     * Si el color cambió y es válido (>=0), se actualiza colorFinal.
//
// Protección del buffer:
// - Si indiceSerial supera TAMANO_BUFFER, se clampa al último índice válido.
//
//-----------------------------------------------------------------------------------------------------------
void controlSensorColor() {

  if (esColor) {
    while (Serial.available() > 0) {
      int inByte = Serial.read();
      //Serial.println(inByte);

      //-----------------------------------------------------------------------------------------
      // Detección de encabezado doble: marca/rea-linea el inicio de trama
      //-----------------------------------------------------------------------------------------
      if (inByte == ENCABEZADO_COLOR && byteAntSerial == ENCABEZADO_COLOR) {

        //---------------------------------------------------------------------------------------
        // Si ya se acumuló el tamaño esperado, se extraen componentes RGB del buffer
        //---------------------------------------------------------------------------------------
        if (indiceSerial == 7) {
          int r = buffer_color[2];
          int g = buffer_color[3];
          int b = buffer_color[4];

          // Clasifica el color por distancia contra la tabla de referencia
          colorActual = detectarColor(r, g, b);

            /*Serial.print("C: ");
            Serial.print(r);
            Serial.print(": ");
            Serial.print(g);
            Serial.print(": ");
            Serial.print(b);
            Serial.print(":::: ");
            Serial.println(colorFinal);*/

          // Actualiza el color estable solo si cambió y el nuevo es válido
          if (colorActual != colorFinal) {
            if (colorActual >= 0) {
              colorFinal = colorActual;
            }
          }
          break;
        }

        //---------------------------------------------------------------------------------------
        // Si detectó encabezado pero todavía no completó paquete:
        // reinicia captura de paquete (sincronización)
        //---------------------------------------------------------------------------------------
        indiceSerial = 0;
        inByte = 0;

      } else {

        //---------------------------------------------------------------------------------------
        // Acumulación normal de bytes dentro del paquete
        //---------------------------------------------------------------------------------------
        buffer_color[indiceSerial] = inByte ;
        indiceSerial++;

        // Evita overflow del buffer: clampa al final del array
        if (indiceSerial > TAMANO_BUFFER )indiceSerial = TAMANO_BUFFER - 1;
      }

      // Guarda byte anterior para detectar doble encabezado en la próxima lectura
      byteAntSerial = inByte;
    }
  }
}

//----------------------------------------------------------------------------------------------
// Clasificador de color por distancia Euclídea en espacio RGB.
//
// Entrada:
// - R,G,B: valores leídos del sensor (0..255 típicamente, dependiendo del módulo).
//
// Proceso:
// - Recorre una tabla de CANTIDAD_COLORES colores de referencia: rgb[i][0..2].
// - Calcula distancia: sqrt((R-Ri)^2 + (G-Gi)^2 + (B-Bi)^2).
// - Guarda el índice del color con menor distancia como "mejorColor".
//
// Estabilización / anti-parpadeo (histeresis):
// - Usa ganadorColorAnterior y contadorIgualColor para evitar cambios abruptos.
// - Si el color cambia con respecto al anterior, se requiere cierta consistencia
//   (controlada por contadorIgualColor / UBMBRAL_CONTADOR_COLOR).
//
// Nota (se mantiene tal cual):
// - Hay un bloque de umbral comentado (UMBRAL_DIST_COLOR / blanco).
//   Eso sugiere que en algún momento se filtraban lecturas “lejos” de cualquier referencia.
// - Al final se retorna mejorColor (el más cercano), independientemente del "ganador".
//----------------------------------------------------------------------------------------------
int detectarColor(int R, int G, int B) {
  int mejorDistancia = 9999;
  int ganador = -1;
  int auxUmbral = UMBRAL_DIST_COLOR;
  int mejorColor = -1;

  for (int i = 0; i < CANTIDAD_COLORES ; i++) {
    //Calculo ----------------------------
    int dR = R - rgb[i][0];
    int dG = G - rgb[i][1];
    int dB = B - rgb[i][2];
    int distancia = int(sqrt(dR * dR + dG * dG + dB * dB));

    //-----------------------------------------------------------------
    // Selección del color más cercano (mínima distancia)
    if (distancia < mejorDistancia) {
      mejorDistancia = distancia;
      mejorColor = i;
    }
  }

  //------------------------------------------------------------------
  // Bloque de estabilización (debounce/histeresis) para evitar saltos de color
  // Si el color "candidato" cambió respecto al anterior, exige consistencia
  if (ganadorColorAnterior != mejorColor) {
    if (contadorIgualColor > 0) {
      contadorIgualColor--;
    } else {
      ganador = mejorColor;
    }
  } else {
    // Si repite el mismo, se refuerza el contador (mantiene estabilidad)
    ganador = -1;
    contadorIgualColor = UBMBRAL_CONTADOR_COLOR;
  }

  // Se guarda el estado anterior (tal cual está en tu lógica actual)
  ganadorColorAnterior = ganador;

  // Retorna el color más cercano de la tabla
  return ganador;
  //return mejorColor;
}

//----------------------------------------------------------------------------------------------
