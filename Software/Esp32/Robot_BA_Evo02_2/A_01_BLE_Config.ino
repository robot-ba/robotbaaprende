// =====================================================================================================
//  CALLBACK DE LA CHARACTERISTIC (BLE) - RECEPCIÓN DE DATOS (WRITE)
// =====================================================================================================
// Esta clase se engancha al evento onWrite() de la characteristic BLE.
// Cada vez que el cliente (PC o Tablet) escribe datos en la characteristic,
// ESP32 entra acá con un "paquete" (rxValue) de longitud variable.
//
// En este proyecto, el protocolo distingue:
//   - Mensajes de PC: llegan en paquetes BLE, pero pertenecen a un único mensaje grande.
//     Se detecta el INICIO por triple ENCABEZADO_SERIAL y el FIN por triple CIERRE_PC_BLE.
//     El mensaje completo se va acumulando en vectorDatosBle[], usando indiceVectorBle.
//
//   - Mensajes de Tablet: pueden venir FRAGMENTADOS y con marcadores de inicio/fin propios.
//     Se detecta INICIO por triple ENCABEZADO_TABLET_BLE.
//     Se detecta FIN por triple CIERRE_TABLET_BLE.
//     Entre medio, se van concatenando fragmentos en bufferTablet[].
//
// Variables globales clave (asumidas por el código):
//   - hayEncabezado: indica que ya detectamos el inicio de mensaje PC.
//   - hayCierre: (acá se resetea, pero no se usa en este bloque) probable estado de cierre.
//   - hayNuevoMensaje: "flag" para avisar al loop principal que hay un mensaje completo listo.
//   - hayMensajeTablet: indica que estamos en modo "capturando" mensaje de Tablet en fragmentos.
//   - indiceVectorBle: puntero de escritura dentro de vectorDatosBle[] (para PC o tablet finalizada).
//   - vectorDatosBle[]: buffer grande donde se guarda el mensaje final a procesar.
//   - bufferTablet[]: buffer temporal para rearmar mensaje tablet fragmentado.
//   - indiceBufferTablet / cantMensajeTablet: índices de rearmado tablet.
//
// Detalle de comportamiento:
//   - onWrite se ejecuta en el contexto del stack BLE (no es tu loop principal).
//     Por eso se marca hayNuevoMensaje = true y el procesamiento pesado debe hacerse fuera.
// =====================================================================================================
// Banderas definidas en A_01_ACCIONES_BLE.ino.
// Evitan perder PLAY/STOP cuando llegan mientras el programa anterior todavía se procesa.
extern volatile bool procesandoMensajeBle;
extern volatile bool ejecutarProgramaPendiente;
extern volatile bool detenerProgramaPendiente;

class MiCharacteristicCallbacks : public BLECharacteristicCallbacks {
  void onWrite(BLECharacteristic *pCharacteristic) {

    std::string rxValue = pCharacteristic->getValue();
    int auxSize = rxValue.size();

    apagoTimersMotores();

    if (auxSize <= 0) return;

    // Seguridad: el protocolo de PC envía fragmentos de hasta 100 bytes.
    // Si llega algo más grande, se descarta el mensaje para evitar estados corruptos.
    if (auxSize > TAMANO_PAQUETE_BLE) {
      indiceVectorBle = 0;
      hayEncabezado = false;
      hayCierre = false;
      hayNuevoMensaje = false;
      hayMensajeTablet = false;

      for (int i = 0; i < MAX_VECTOR_PROGRAMA; i++) {
        vectorDatosBle[i] = 0;
      }

      return;
    }

    // Función local simple para leer bytes como 0..255
    auto byteRx = [&](int indice) -> uint8_t {
      return (uint8_t)rxValue[indice];
    };

    // -------------------------------------------------------------------------
    // STOP INMEDIATO DE PROGRAMA
    // -------------------------------------------------------------------------
    // El botón STOP de App Inventor envía exactamente:
    // [255,255,255,199,254,254,254]
    //
    // Se atiende AQUÍ, dentro del callback BLE, porque el loop principal puede estar
    // ocupado dentro de un movimiento o una pausa bloqueante. Si esperáramos a
    // analisisBle(), el robot recién se detendría al terminar esa instrucción.
    if (auxSize == 7 &&
        byteRx(0) == ENCABEZADO_SERIAL && byteRx(1) == ENCABEZADO_SERIAL && byteRx(2) == ENCABEZADO_SERIAL &&
        byteRx(4) == CIERRE_PC_BLE && byteRx(5) == CIERRE_PC_BLE && byteRx(6) == CIERRE_PC_BLE &&
        (byteRx(3) == DETENER_PROGRAMA || byteRx(3) == 171)) {

      detenerProgramaPendiente = true;
      ejecutarProgramaPendiente = false;

      // Los PAP que funcionen mediante timer se cortan ya mismo. Los movimientos
      // bloqueantes PAP/CC y las pausas ven esta bandera y salen de su bucle.
      apagoTimersMotores();

      Serial.println("[BLE] STOP 199 recibido -> detencion inmediata solicitada");
      return;
    }

    // -------------------------------------------------------------------------
    // CONTROL CORTO PLAY/STOP MIENTRAS HAY OTRO MENSAJE EN PROCESO
    // -------------------------------------------------------------------------
    // Frame actual: [255,255,255, comando,254,254,254].
    // Si llega mientras el programa recién recibido todavía está pendiente o siendo
    // procesado por analisisBle(), NO tocamos vectorDatosBle: guardamos solo la orden.
    if (auxSize == 7 &&
        byteRx(0) == ENCABEZADO_SERIAL && byteRx(1) == ENCABEZADO_SERIAL && byteRx(2) == ENCABEZADO_SERIAL &&
        byteRx(4) == CIERRE_PC_BLE && byteRx(5) == CIERRE_PC_BLE && byteRx(6) == CIERRE_PC_BLE &&
        (hayNuevoMensaje || procesandoMensajeBle || hayTabletPendiente)) {

      uint8_t comando = byteRx(3);

      if (comando == EJECUTAR_PROGRAMA || comando == EJECUTAR_PROGRAMA_PIXEL || comando == 170) {
        ejecutarProgramaPendiente = true;
        detenerProgramaPendiente = false;
        Serial.println("[BLE] PLAY recibido mientras se cargaba programa -> queda pendiente");
        return;
      }

      if (comando == DETENER_PROGRAMA || comando == 171) {
        detenerProgramaPendiente = true;
        ejecutarProgramaPendiente = false;
        Serial.println("[BLE] STOP recibido mientras se procesaba mensaje -> queda pendiente");
        return;
      }
    }

    // -------------------------------------------------------------------------
    // 1) Análisis de encabezados/cierres
    // -------------------------------------------------------------------------
    if (auxSize > 2) {

      // -----------------------------------------------------------------------
      // A) ENCABEZADO PC
      // -----------------------------------------------------------------------
      if (byteRx(0) == ENCABEZADO_SERIAL && byteRx(1) == ENCABEZADO_SERIAL && byteRx(2) == ENCABEZADO_SERIAL) {

        hayEncabezado = true;
        hayCierre = false;
        hayNuevoMensaje = false;
        hayMensajeTablet = false;

        indiceVectorBle = 0;

        for (int i = 0; i < MAX_VECTOR_PROGRAMA; i++) {
          vectorDatosBle[i] = 0;
        }

      } else {

        // ---------------------------------------------------------------------
        // B) ENCABEZADO TABLET
        // ---------------------------------------------------------------------
        if (byteRx(0) == ENCABEZADO_TABLET_BLE && byteRx(1) == ENCABEZADO_TABLET_BLE && byteRx(2) == ENCABEZADO_TABLET_BLE) {

          // Por seguridad: el código usa byte 3 y 4.
          // Si el paquete tablet no trae al menos 5 bytes, se descarta.
          if (auxSize < 5) {
            hayMensajeTablet = false;
            return;
          }

          hayMensajeTablet = true;

          for (int i = 0; i < TAMANO_BUFFER_TABLET; i++) {
            bufferTablet[i] = 0;
          }

          bufferTablet[0] = 255;
          bufferTablet[1] = 255;
          bufferTablet[2] = 255;
          bufferTablet[3] = byteRx(3);
          bufferTablet[4] = byteRx(4);

          indiceBufferTablet = 4;
          cantMensajeTablet = 5;

          // ---------------------------------------------------------------------
          // C) CIERRE TABLET
          // ---------------------------------------------------------------------
        } else if (byteRx(0) == CIERRE_TABLET_BLE && byteRx(1) == CIERRE_TABLET_BLE && byteRx(2) == CIERRE_TABLET_BLE) {

          if (hayMensajeTablet) {

            // Hay que reservar 3 posiciones para 254,254,254.
            if (indiceBufferTablet + 3 < TAMANO_BUFFER_TABLET) {

              indiceBufferTablet++;
              bufferTablet[indiceBufferTablet] = 254;

              indiceBufferTablet++;
              bufferTablet[indiceBufferTablet] = 254;

              indiceBufferTablet++;
              bufferTablet[indiceBufferTablet] = 254;

              cantMensajeTablet += 3;

              hayMensajeTablet = false;

              // Limpiamos únicamente el buffer pendiente de tablet.
              // NO tocamos vectorDatosBle desde el callback BLE.
              for (int i = 0; i < MAX_VECTOR_PROGRAMA; i++) {
                vectorTabletPendiente[i] = 0;
              }

              // -------------------------------------------------------------------
              // COMPATIBILIDAD TABLET (protocolo viejo de 6 bytes -> protocolo 8)
              // -------------------------------------------------------------------
              // La app de App Inventor actual manda:
              //   cabecera: 250,250,250, modoPrograma, modoRobot
              //   movimiento: [opcode, velHi, velLo, tiempoHi, tiempoDecimasLo, 0]
              //   pausa:      [107, tiempoHi, tiempoLo, 0, 0, 0]
              //   parar:      [51, 0, 0, 0, 0, 0]
              //   cierre:     251,251,251
              //
              // El firmware nuevo trabaja con instrucciones de 8 bytes:
              //   [opcode, enteroHi, enteroLo, decimal, enteroHi, enteroLo, decimal, 0]
              //
              // Acá convertimos SOLO los mensajes de tablet.
              // La rama de PC (255...254) no se modifica.

              int salida = 0;

              // Cabecera interna equivalente a la de PC.
              vectorTabletPendiente[salida++] = 255;
              vectorTabletPendiente[salida++] = 255;
              vectorTabletPendiente[salida++] = 255;
              vectorTabletPendiente[salida++] = bufferTablet[3];  // modo programa

              // Esta app usa PAP + matriz LED en On Line (modo especial 64).
              // Las versiones viejas mandaban 0 al programar; eso obligaba a una
              // transición 64 -> 0 justo en el primer Play. La normalizamos a 64.
              uint8_t modoRobotTablet = (uint8_t)bufferTablet[4];
              if (modoRobotTablet == 0) modoRobotTablet = 64;
              vectorTabletPendiente[salida++] = modoRobotTablet;

              // El payload tablet empieza en bufferTablet[5].
              // No recorremos los tres 254 agregados arriba al buffer temporal.
              int finPayloadTablet = cantMensajeTablet - 3;

              for (int i = 5; i + 5 < finPayloadTablet; i += 6) {
                uint8_t opcode = (uint8_t)bufferTablet[i];

                // Verifico espacio para una instrucción completa + cierre.
                if (salida + TAMANO_PROTOCOLO + 3 >= MAX_VECTOR_PROGRAMA) {
                  salida = 0;
                  break;
                }

                if (opcode == ADELANTE_LIT_LIT ||
                    opcode == ATRAS_LIT_LIT ||
                    opcode == DERECHA_LIT_LIT ||
                    opcode == IZQUIERDA_LIT_LIT) {

                  // Protocolo viejo de la tablet:
                  // [op, velHi, velLo, tiempoHi, tiempoEnDecimasLo, 0]
                  int velocidad = ((uint8_t)bufferTablet[i + 1] * 256) + (uint8_t)bufferTablet[i + 2];
                  int tiempoDecimas = ((uint8_t)bufferTablet[i + 3] * 256) + (uint8_t)bufferTablet[i + 4];

                  velocidad = constrain(velocidad, 0, 65535);
                  tiempoDecimas = constrain(tiempoDecimas, 0, 65535);

                  // Ejemplo: 15 décimas = 1.50 s.
                  int tiempoEntero = tiempoDecimas / 10;
                  int tiempoDecimal = (tiempoDecimas % 10) * 10;

                  vectorTabletPendiente[salida++] = opcode;
                  vectorTabletPendiente[salida++] = (velocidad >> 8) & 0xFF;
                  vectorTabletPendiente[salida++] = velocidad & 0xFF;
                  vectorTabletPendiente[salida++] = 0;
                  vectorTabletPendiente[salida++] = (tiempoEntero >> 8) & 0xFF;
                  vectorTabletPendiente[salida++] = tiempoEntero & 0xFF;
                  vectorTabletPendiente[salida++] = tiempoDecimal;
                  vectorTabletPendiente[salida++] = 0;

                } else if (opcode == PAUSA_LIT) {

                  // La tablet ya manda la pausa en milisegundos, high/low.
                  vectorTabletPendiente[salida++] = opcode;
                  vectorTabletPendiente[salida++] = (uint8_t)bufferTablet[i + 1];
                  vectorTabletPendiente[salida++] = (uint8_t)bufferTablet[i + 2];
                  vectorTabletPendiente[salida++] = 0;
                  vectorTabletPendiente[salida++] = 0;
                  vectorTabletPendiente[salida++] = 0;
                  vectorTabletPendiente[salida++] = 0;
                  vectorTabletPendiente[salida++] = 0;

                } else if (opcode == PARAR) {

                  vectorTabletPendiente[salida++] = opcode;
                  for (int j = 1; j < TAMANO_PROTOCOLO; j++) {
                    vectorTabletPendiente[salida++] = 0;
                  }

                } else {
                  // La app de flechas actual solo necesita los opcodes anteriores.
                  // Si aparece otro formato viejo, abortamos para no cargar un programa corrupto.
                  Serial.print("[TABLET] Opcode viejo no soportado: ");
                  Serial.println(opcode);
                  salida = 0;
                  break;
                }
              }

              if (salida > 0) {
                vectorTabletPendiente[salida++] = 254;
                vectorTabletPendiente[salida++] = 254;
                vectorTabletPendiente[salida++] = 254;

                indiceTabletPendiente = salida;
                hayTabletPendiente = true;

                Serial.print("[TABLET] Programa convertido y dejado pendiente. Bytes: ");
                Serial.println(indiceTabletPendiente);
              } else {
                indiceTabletPendiente = 0;
                hayTabletPendiente = false;
                Serial.println("[TABLET] Error convirtiendo programa.");
              }

            } else {
              hayMensajeTablet = false;
            }
          }

          // ---------------------------------------------------------------------
          // D) FRAGMENTO INTERMEDIO TABLET
          // ---------------------------------------------------------------------
        } else if (hayMensajeTablet) {

          // Reserva margen para poder agregar luego el cierre 254,254,254.
          if (indiceBufferTablet + auxSize + 3 < TAMANO_BUFFER_TABLET) {

            for (int i = 0; i < auxSize; i++) {
              indiceBufferTablet++;
              bufferTablet[indiceBufferTablet] = byteRx(i);
            }

            cantMensajeTablet += auxSize;

          } else {
            hayMensajeTablet = false;
          }
        }
      }
    }

    // -------------------------------------------------------------------------
    // 2) Armado de mensaje PC
    // -------------------------------------------------------------------------
    if (hayEncabezado) {

      // Verifico que el paquete completo entre en vectorDatosBle.
      if (indiceVectorBle + auxSize <= MAX_VECTOR_PROGRAMA) {

        // Copio solamente los bytes reales que llegaron.
        for (int i = 0; i < auxSize; i++) {
          vectorDatosBle[indiceVectorBle + i] = byteRx(i);
        }

        indiceVectorBle += auxSize;

        // Analizo cierre solo si ya tengo al menos 3 bytes acumulados.
        if (indiceVectorBle >= 3) {

          if (vectorDatosBle[indiceVectorBle - 1] == CIERRE_PC_BLE && vectorDatosBle[indiceVectorBle - 2] == CIERRE_PC_BLE && vectorDatosBle[indiceVectorBle - 3] == CIERRE_PC_BLE) {

            esProgramaVNS = false;
            hayNuevoMensaje = true;
            hayEncabezado = false;
            hayCierre = true;
          }
        }

      } else {

        // Error: el mensaje supera la capacidad máxima del buffer.
        indiceVectorBle = 0;
        hayEncabezado = false;
        hayCierre = false;
        hayNuevoMensaje = false;

        for (int i = 0; i < MAX_VECTOR_PROGRAMA; i++) {
          vectorDatosBle[i] = 0;
        }
      }

    } else if (hayNuevoMensaje == false) {

      // Llegó algo sin encabezado válido.
      indiceVectorBle = 0;
      hayEncabezado = false;
      hayCierre = false;

      for (int i = 0; i < MAX_VECTOR_PROGRAMA; i++) {
        vectorDatosBle[i] = 0;
      }
    }
  }
};

// =====================================================================================================
//  CALLBACKS DEL SERVIDOR BLE - EVENTOS DE CONEXIÓN / DESCONEXIÓN
// =====================================================================================================
// Se usa para marcar conexionBle true/false y para ajustar parámetros de conexión (intervalos).
// Hay dos versiones de onConnect():
//   - onConnect(BLEServer*): firma tradicional (algunas libs llaman esta)
//   - onConnect(BLEServer*, esp_ble_gatts_cb_param_t*): firma extendida con parámetros del evento,
//     aquí se obtiene la MAC del cliente y se actualizan parámetros de conexión.
// =====================================================================================================
class MyServerCallbacks : public BLEServerCallbacks {
public:
  // Versión simple: solo marca que hay conexión.
  void onConnect(BLEServer *pServer) override {
    conexionBle = true;
  }

  // Versión extendida: además ajusta parámetros de conexión usando la MAC remota.
  // Esto busca "alta velocidad" (bajo intervalo) para mejorar latencia/throughput BLE.
  void onConnect(BLEServer *pServer, esp_ble_gatts_cb_param_t *param) override {
    conexionBle = true;

    // 1) OBTENER MAC del cliente conectado:
    // remote_bda viene en param->connect.remote_bda
    esp_bd_addr_t remote_bda;
    memcpy(remote_bda, param->connect.remote_bda, ESP_BD_ADDR_LEN);

    // 2) Pedir actualización de parámetros de conexión:
    // minInterval / maxInterval están en unidades BLE (1.25ms).
    // 6 -> 7.5ms (aprox), 6 -> igual, latencia 0, timeout 60 -> 600ms (según unidad BLE 10ms).
    //
    // Efecto: conexión más "rápida" para envío de datos.
    pServer->updateConnParams(
      remote_bda,  // Dirección MAC del cliente
      6,           // minInterval
      6,           // maxInterval
      0,           // latency
      60           // timeout
    );
  }

  // Al desconectar:
  // - marca conexionBle false
  // - reinicia advertising para permitir reconexión
  // - limpia hayNuevoMensaje para no procesar datos de una sesión anterior
  void onDisconnect(BLEServer *pServer) override {
    conexionBle = false;
    BLEDevice::startAdvertising();
    hayNuevoMensaje = false;
    //hayPrograma = false;
    //Serial.println("Cliente desconectado.");
  }
};

// -----------------------------------------------------------------------------------------------------
//  INICIALIZACIÓN BLE (SERVIDOR + SERVICIO + CHARACTERISTIC)
// -----------------------------------------------------------------------------------------------------
// Esta función:
//  1) "resetea" BLE (deinit + deshabilitar controlador) para arrancar limpio.
//  2) init con nombre NOMBRE.
//  3) crea servidor y setea MyServerCallbacks.
//  4) crea servicio SERVICE_UUID.
//  5) crea characteristic (READ + WRITE + NOTIFY).
//  6) setea callback MiCharacteristicCallbacks (para recibir onWrite).
//  7) agrega descriptor BLE2902 (necesario para NOTIFY en muchos clientes).
//  8) arranca servicio y advertising.
//

// -----------------------------------------------------------------------------------------------------
void incioBlueTooth() {
  // 1. Inicializar BLE

  // Libera el controlador BLE y borra estado (incluye NVS según parámetro).
  // Útil si venís de reinicios lógicos o querés evitar estados "pegados".
  BLEDevice::deinit(true);  // Libera el controlador y la memoria NVS

  // Deshabilita y desinicializa el controlador BT (baja nivel).
  // Esto fuerza un arranque limpio del stack.
  esp_bt_controller_disable();
  esp_bt_controller_deinit();
  delayPropio(200);

  // Inicializa BLE con el nombre visible para el cliente al escanear.
  BLEDevice::init(NOMBRE);

  delayPropio(100);

  // 2. Crear Servidor
  pServer = BLEDevice::createServer();
  pServer->setCallbacks(new MyServerCallbacks());

  // 3. Crear Servicio
  BLEService *pService = pServer->createService(SERVICE_UUID);

  // 4. Crear Característica de Escritura (Recepción)
  // Incluye:
  //  - READ: permite que Python lea el valor actual.
  //  - WRITE: permite que el cliente envíe comandos.
  //  - NOTIFY: permite que ESP32 notifique datos (si se usa).
  pCharacteristic = pService->createCharacteristic(
    CHARACTERISTIC_UUID,
    BLECharacteristic::PROPERTY_READ |  // Para que Python pueda leer el valor actual
      BLECharacteristic::PROPERTY_WRITE | BLECharacteristic::PROPERTY_NOTIFY);

  // 5. Asignar callback de recepción de datos (WRITE)
  pCharacteristic->setCallbacks(new MiCharacteristicCallbacks());

  // BLE2902: descriptor clásico para habilitar NOTIFY/INDICATE en muchos clientes (Android/iOS/Python).
  // Sin esto, a veces el cliente no puede suscribirse correctamente a notificaciones.
  pCharacteristic->addDescriptor(new BLE2902());  // 👈 ¡CLAVE AÑADIDA!

  // 6. Iniciar Servicio y Publicidad
  pService->start();
  BLEAdvertising *pAdvertising = BLEDevice::getAdvertising();
  pAdvertising->addServiceUUID(SERVICE_UUID);
  pAdvertising->setScanResponse(true);  // responde con datos extra al escaneo (mejor descubrimiento)
  BLEDevice::startAdvertising();
  //Serial.println("Esperando conexión...");
}
