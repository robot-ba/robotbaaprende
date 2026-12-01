//-----------------------------------------------------------------------------------------
//Espacio Nixso - 2026
//----------------------------------------------------------------------------------------
// Archivo central del firmware: define el "runtime" del robot.
// Aquí se declaran:
//  - Identidad BLE del robot (NOMBRE)
//  - Periféricos: BLE, NeoPixel, sensor color (serial), OLED I2C, motores PAP/CC
//  - Protocolo de "programa" (bytecode) y su máquina de estados
//  - Buffers globales y banderas que conectan callbacks BLE con loop()
//   IMPORTANTE: el diseño usa MUCHAS variables globales porque:
//  - BLE callbacks necesitan escribir flags/datos accesibles desde loop()
//  - timers/ISR de motores también comparten estado global

#define NOMBRE "Robot_BA_001"  // Nombre publicitado por BLE (lo que ve el cliente al escanear).

//------------------------------------------------------------------------------------
// Arduino base
#include <Arduino.h>

// BLE (cliente/scan) y utils. Ojo: hay includes repetidos más abajo; compila igual.
// En un proyecto grande esto suele venir por "copiar módulos" de ejemplos.
#include <BLEDevice.h>
#include <BLEUtils.h>
#include <BLEScan.h>
#include <BLEAdvertisedDevice.h>

//----------------------------------------------------------------------------------------
//BlueTooth BLE //------------------------------------------------------------------------
// BLE server + characteristic + descriptor 2902.
// BLE2902 es relevante si usás NOTIFY (suscripción desde cliente).
#include <BLEDevice.h>
#include <BLEServer.h>
#include <BLEUtils.h>
#include <BLE2902.h>

// Acceso a APIs ESP-IDF: controlador BT, GAP events, estructuras de callback.
#include <esp_bt.h>
#include <esp_gap_ble_api.h>
#include <string.h>

// UUIDs: identifican el servicio y la characteristic.
// Si el cliente no usa los mismos UUIDs, nunca va a encontrar/usar el robot.
#define SERVICE_UUID "4e495853-4f00-4c41-5552-41004c454f00"
#define CHARACTERISTIC_UUID "47495345-4c00-414c-4500-4e414855454c"

// Punteros globales al servidor BLE y characteristic.
// Se crean en incioBlueTooth() y se usan en múltiples partes.

BLEServer* pServer = NULL;
BLECharacteristic* pCharacteristic = NULL;

// Flag global que indica si hay cliente conectado.
// Lo setea MyServerCallbacks::onConnect()/onDisconnect().
bool conexionBle = false;

// bufferSalidaBle: String para armar mensajes de salida.
// OJO: String puede fragmentar heap en ESP32 si se concatena mucho.
// Si se usa intensivamente, conviene (en general) buffers char[], pero acá no se toca.
String bufferSalidaBle = "";

//------------------------------------------------------------------------------------------------------
// Persistencia NVS (memoria flash interna) para guardar programa/código.
#include <Preferences.h>
#define PROGRAMA_KEY "vector"     // Clave del dato dentro del namespace.
#define NVS_NAMESPACE "programa"  // Espacio lógico dentro de NVS.
Preferences objetoVNS;

// Flag si el mensaje recibido corresponde a programa almacenado / manipulación NVS.
boolean esProgramaVNS = false;

//------------------------------------------------------------------------------------------------------
// NeoPixel (matriz 8x8 normalmente, 64 LEDs)
#include <Adafruit_NeoPixel.h>

// Fuerza el uso de RMT (periférico del ESP32 para timing preciso de NeoPixel).
// Esto suele evitar glitches de señal cuando hay otras tareas/interrupts.
#define ADAFRUIT_NEOPIXEL_RMT 1

#define PIN_PIXEL 4          // Pin de datos NeoPixel (OJO: coincide con PIN_0 más abajo -> ver cableado)
#define CANTIDAD_PIXELES 64  // Matriz 8x8
#define BRILLO_PIXELES 15     // Brillo inicial (muy bajo para consumo / ojo del usuario)
#define BRILLO_MAX_PIXELES 255

Adafruit_NeoPixel* pixeles = nullptr;  // Puntero para inicializar dinámicamente (en modoPinPixel()).
float brilloPixel = 15;

#define DELAY_PIXEL 20    // Delay típico entre frames/actualizaciones
#define CANTIDAD_LUCES 6  // Segmentos de luces (zonas)
int pixelesLuz[6][2] = { { 0, 7 }, { 7, 14 }, { 14, 21 }, { 21, 28 }, { 28, 35 }, { 35, 42 } };
// pixelesLuz define rangos [inicio, fin) o [inicio, fin]? (según cómo se use).
// Es una tabla de mapeo de "luces" a rangos de índices de pixel.


//------------------------------------------------------------------------------------------------------
///Sensor Color
// Este módulo parece usar comunicación serial (por el controlSensorColor() en loop()).
// buffer_color guarda paquetes crudos; nombreColor/rgb sirven para clasificar colores.
#define TAMANO_BUFFER 30
#define CANTIDAD_COLORES 8
#define ENCABEZADO_COLOR 90       // Byte marcador del protocolo del sensor color.
#define UMBRAL_DIST_COLOR 30      // Umbral de distancia euclídea / diferencia para match.
#define UMBRAL_DIST_BLANCO 200    // Umbral especial para blanco (tolerancia alta).
#define UBMBRAL_CONTADOR_COLOR 3  // Cuántas lecturas seguidas para validar color (antirruido).

byte buffer_color[TAMANO_BUFFER];

// Tabla de nombres y RGB de referencia para clasificación.
// Nota: RGB no son "puros" (ej: rojo=160,136,127) => parecen calibrados por sensor/iluminación real.
String nombreColor[CANTIDAD_COLORES] = { "Rojo", "Verde", "Azul", "Amarillo", "Cian", "naranja", "Blanco", "Negro" };
int rgb[CANTIDAD_COLORES][3] = {
  { 164, 161, 151 },
  { 102, 222, 163 },
  { 80, 164, 192 },
  { 241, 255, 204 },
  { 119, 255, 255 },
  { 210, 209, 163 },
  { 246, 255, 255 },
  { 80, 151, 138 }
};

int colorActual;
int colorFinal;

// Variables para procesar stream serial del sensor color:
int byteAntSerial = 0;          // último byte recibido (detectar encabezados / transiciones)
int indiceSerial = 0;           // índice dentro de buffer_color
int contadorIgualColor = 0;     // filtro por estabilidad del color detectado
int ganadorColorAnterior = -1;  // último color validado

//------------------------------------------------------------------------------------------------------
// OLED I2C (SSD1306)
#include <SPI.h>
#include <Wire.h>
#include <Adafruit_GFX.h>
#include <Adafruit_SSD1306.h>

#define OLedW 128
#define OLedH 64
#define OLedRESET -1         // Pin reset OLED (si el módulo lo expone). OJO: 39 es input-only en ESP32.
#define SCREEN_ADDRESS 0x3C  // dirección I2C típica

Adafruit_SSD1306 pantalla(OLedW, OLedH, &Wire, OLedRESET);

boolean conDisplay = false;  // Flag si efectivamente hay display inicializado y operativo.

// Buffer lógico de texto a mostrar (3 líneas).
// Se usa para evitar refresh constante o para lógica de UI.
String pantallaTexto[] = { "", "", "" };

String textoLinea0 = " ";
String textoLinea1 = " ";
String textoLinea2 = " ";

String textoLinea0Ant = " ";
String textoLinea1Ant = " ";
String textoLinea2Ant = " ";

//------------------------------------------------------------------------------------------------------
// Modos de programación: el robot parece tener "modo robot" y "modo de ejecución" (programa/tiempo real/edición).
// modoRobot/nuevoModo: seleccionan configuración de periféricos (PAP, servos, pixels, ultrasonico, color).
// bitSetupModo[]: banderas que indican qué partes del setup por modo ya se ejecutaron.
int modoRobot = 999;
int nuevoModo = 999;

boolean bitSetupModo[] = { false, false, false, false, false, false };

// Flags de configuración de hardware/firmware según modo:
boolean esMotorPAP = true;  // Motor paso a paso por defecto
boolean esServosX4 = false;
boolean esServosX2 = false;
boolean esPixelLed = false;
boolean esUltrasonico = false;
boolean esColor = false;

//----------------------------------------------------------------------------------------------------
// Pines de motores PAP (4 bobinas por motor, estilo ULN2003 o driver similar).
#define PIN_0_MOTOR_DER 27
#define PIN_1_MOTOR_DER 26
#define PIN_2_MOTOR_DER 25
#define PIN_3_MOTOR_DER 33

#define PIN_0_MOTOR_IZQ 19
#define PIN_1_MOTOR_IZQ 18
#define PIN_2_MOTOR_IZQ 17
#define PIN_3_MOTOR_IZQ 16

// Pines generales del kit (entradas/salidas multipropósito).
// OJO: PIN_0 coincide con PIN_PIXEL (ambos = 4). Eso implica:
//  - o es el mismo pin físicamente (no deberían coexistir en el mismo modo)
//  - o hay conflicto si se activan ambos (pixel + pin digital) en simultáneo.
#define PIN_0 4       // Output
#define PIN_1 32      // Output triger
#define PIN_2 13      // Output
#define PIN_3 23      // Output
#define PIN_4 35      // Input
#define PIN_5 34      // Input Echo
#define PIN_6 39      // Input
#define PIN_Boton 36  // Input

// Ultrasonido (trig/echo)
#define PIN_TRIG 32  // Output
#define PIN_ECHO 34  // Input

#define DIST_MAX_ULTRA 100
#define MAX_LEER_ANALOGICO 100

//---------------------------------------------
// Constantes de "bytecode" / instrucciones.
// La idea: cada instrucción tiene un opcode (número) y luego argumentos.
// Sufijos:
//  - _LIT: argumento literal (número directo)
//  - _VAR: argumento es índice de variable del programa
//  - combinaciones (VAR_LIT, LIT_VAR, etc.) según tipo de cada parámetro.
//
// Esto permite que el intérprete sea compacto: una misma acción se implementa en varias variantes
// sin tener que "resolver" tipos en tiempo de ejecución.
#define ADELANTE_VAR 1
#define ADELANTE_LIT 2
#define ADELANTE_LIT_LIT 3
#define ADELANTE_LIT_VAR 4
#define ADELANTE_VAR_LIT 5
#define ADELANTE_VAR_VAR 6

#define ATRAS_VAR 7
#define ATRAS_LIT 8
#define ATRAS_LIT_LIT 9
#define ATRAS_LIT_VAR 10
#define ATRAS_VAR_LIT 11
#define ATRAS_VAR_VAR 12

#define DERECHA_VAR 13
#define DERECHA_LIT 14
#define DERECHA_LIT_LIT 15
#define DERECHA_LIT_VAR 16
#define DERECHA_VAR_LIT 17
#define DERECHA_VAR_VAR 18

#define IZQUIERDA_VAR 19
#define IZQUIERDA_LIT 20
#define IZQUIERDA_LIT_LIT 21
#define IZQUIERDA_LIT_VAR 22
#define IZQUIERDA_VAR_LIT 23
#define IZQUIERDA_VAR_VAR 24

// ======= MOTORES INDIVIDUALES =======
// Opcodes para mover solo el motor derecho/izquierdo, útil para giros finos o diagnóstico.
#define MOTOR_DER_ADE_VAR 25
#define MOTOR_DER_ADE_LIT 26
#define MOTOR_DER_ADE_VAR_VAR 27
#define MOTOR_DER_ADE_VAR_LIT 28
#define MOTOR_DER_ADE_LIT_VAR 29
#define MOTOR_DER_ADE_LIT_LIT 30

#define MOTOR_DER_ATRAS_VAR 31
#define MOTOR_DER_ATRAS_LIT 32
#define MOTOR_DER_ATRAS_VAR_VAR 33
#define MOTOR_DER_ATRAS_VAR_LIT 34
#define MOTOR_DER_ATRAS_LIT_VAR 35
#define MOTOR_DER_ATRAS_LIT_LIT 36

#define MOTOR_IZQ_ADE_VAR 37
#define MOTOR_IZQ_ADE_LIT 38
#define MOTOR_IZQ_ADE_VAR_VAR 39
#define MOTOR_IZQ_ADE_VAR_LIT 40
#define MOTOR_IZQ_ADE_LIT_VAR 41
#define MOTOR_IZQ_ADE_LIT_LIT 42

#define MOTOR_IZQ_ATRAS_VAR 43
#define MOTOR_IZQ_ATRAS_LIT 44
#define MOTOR_IZQ_ATRAS_VAR_VAR 45
#define MOTOR_IZQ_ATRAS_VAR_LIT 46
#define MOTOR_IZQ_ATRAS_LIT_VAR 47
#define MOTOR_IZQ_ATRAS_LIT_LIT 48

#define PARAR_MOTOR_DER 49
#define PARAR_MOTOR_IZQ 50

// ======= ESTRUCTURAS DE CONTROL =======
// Permiten flujo tipo lenguaje: loop, repetir, mientras, si.
// El intérprete mantiene índices y contadores de anidamiento.
#define PARAR 51
#define LOOP 52
#define FIN_LOOP 53
#define REPETIR_LIT 54
#define REPETIR_VAR 55
#define FIN_REPETIR 56

#define MIENTRAS_VAR_VAR 57
#define MIENTRAS_VAR_LIT 58
#define MIENTRAS_LIT_VAR 59
#define MIENTRAS_LIT_LIT 60
#define FIN_MIENTRAS 61

// ======= ENTRADA / SALIDA BÁSICA =======
#define IMPRIMIR_LIT 62
#define IMPRIMIR_VAR 63
#define FIN_LINEA 64
#define ASIGNAR_LIT 65
#define ASIGNAR_VAR 66
#define LEER_ANALOGICO_LIT 67
#define LEER_ANALOGICO_VAR 68
#define LEER_DIGITAL_LIT 69
#define LEER_DIGITAL_VAR 70

#define ESCRIBIR_ANALOGICO_LIT_LIT 71
#define ESCRIBIR_ANALOGICO_LIT_VAR 72
#define ESCRIBIR_ANALOGICO_VAR_LIT 73
#define ESCRIBIR_ANALOGICO_VAR_VAR 74

#define ESCRIBIR_DIGITAL_LIT_LIT 75
#define ESCRIBIR_DIGITAL_LIT_VAR 76
#define ESCRIBIR_DIGITAL_VAR_LIT 77
#define ESCRIBIR_DIGITAL_VAR_VAR 78

// ======= OPERACIONES MATEMÁTICAS =======
#define ALEATORIO_VAR_VAR 79
#define ALEATORIO_VAR_LIT 80
#define ALEATORIO_LIT_VAR 81
#define ALEATORIO_LIT_LIT 82

#define INCREMENTAR 83
#define DECREMENTAR 84

#define SI_VAR_VAR 85
#define SI_VAR_LIT 86
#define SI_LIT_VAR 87
#define SI_LIT_LIT 88
#define FIN_SI 89

#define SUMAR_VAR_VAR 90
#define SUMAR_VAR_LIT 91
#define SUMAR_LIT_VAR 92
#define SUMAR_LIT_LIT 93

#define RESTAR_VAR_VAR 94
#define RESTAR_VAR_LIT 95
#define RESTAR_LIT_VAR 96
#define RESTAR_LIT_LIT 97

#define MULTIPLICAR_VAR_VAR 98
#define MULTIPLICAR_VAR_LIT 99
#define MULTIPLICAR_LIT_VAR 100
#define MULTIPLICAR_LIT_LIT 101

#define DIVIDIR_VAR_VAR 102
#define DIVIDIR_VAR_LIT 103
#define DIVIDIR_LIT_VAR 104
#define DIVIDIR_LIT_LIT 105

// ======= TEMPORIZADORES Y PANTALLA =======
// PAUSA: bloquea/suspende ejecución del programa (ojo con delays largos).
// PANTALLA_n: escribe líneas específicas del OLED.
// LEER_ULTRASONICO: lee distancia (probablemente y la guarda en variable).
#define PAUSA_VAR 106
#define PAUSA_LIT 107

#define PANTALLA_1_VAR 108
#define PANTALLA_1_LIT 109
#define PANTALLA_2_VAR 110
#define PANTALLA_2_LIT 111
#define PANTALLA_3_VAR 112
#define PANTALLA_3_LIT 113
#define PANTALLA_BORRAR 114
#define LEER_ULTRASONICO 115

// ======= SERVOS =======
#define ANGULO_SERVO0_VAR 116
#define ANGULO_SERVO0_LIT 117
#define TIEMPO_SERVO0_VAR_VAR 118
#define TIEMPO_SERVO0_VAR_LIT 119
#define TIEMPO_SERVO0_LIT_VAR 120
#define TIEMPO_SERVO0_LIT_LIT 121

#define ANGULO_SERVO1_VAR 122
#define ANGULO_SERVO1_LIT 123
#define TIEMPO_SERVO1_VAR_VAR 124
#define TIEMPO_SERVO1_VAR_LIT 125
#define TIEMPO_SERVO1_LIT_VAR 126
#define TIEMPO_SERVO1_LIT_LIT 127

#define ANGULO_SERVO2_VAR 128
#define ANGULO_SERVO2_LIT 129
#define TIEMPO_SERVO2_VAR_VAR 130
#define TIEMPO_SERVO2_VAR_LIT 131
#define TIEMPO_SERVO2_LIT_VAR 132
#define TIEMPO_SERVO2_LIT_LIT 133

#define ANGULO_SERVO3_VAR 134
#define ANGULO_SERVO3_LIT 135
#define TIEMPO_SERVO3_VAR_VAR 136
#define TIEMPO_SERVO3_VAR_LIT 137
#define TIEMPO_SERVO3_LIT_VAR 138
#define TIEMPO_SERVO3_LIT_LIT 139

// ======= PIXELES =======
// Opcodes para pintar pixel/es o lista de pixeles.
// Variantes LIT/VAR permiten que los colores/posiciones salgan de variables.
#define PIXEL_VAR_VAR_VAR 140
#define PIXEL_VAR_VAR_LIT 141
#define PIXEL_VAR_LIT_VAR 142
#define PIXEL_VAR_LIT_LIT 143
#define PIXEL_LIT_VAR_VAR 144
#define PIXEL_LIT_VAR_LIT 145
#define PIXEL_LIT_LIT_VAR 146
#define PIXEL_LIT_LIT_LIT 147

#define UNPIXEL_VAR_VAR_VAR_VAR 148
#define UNPIXEL_VAR_VAR_VAR_LIT 149
#define UNPIXEL_VAR_VAR_LIT_VAR 150
#define UNPIXEL_VAR_VAR_LIT_LIT 151
#define UNPIXEL_VAR_LIT_VAR_VAR 152
#define UNPIXEL_VAR_LIT_VAR_LIT 153
#define UNPIXEL_VAR_LIT_LIT_VAR 154
#define UNPIXEL_VAR_LIT_LIT_LIT 155
#define UNPIXEL_LIT_VAR_VAR_VAR 156
#define UNPIXEL_LIT_VAR_VAR_LIT 157
#define UNPIXEL_LIT_VAR_LIT_VAR 158
#define UNPIXEL_LIT_VAR_LIT_LIT 159
#define UNPIXEL_LIT_LIT_VAR_VAR 160
#define UNPIXEL_LIT_LIT_VAR_LIT 161
#define UNPIXEL_LIT_LIT_LIT_VAR 162
#define UNPIXEL_LIT_LIT_LIT_LIT 163

#define FINPIXEL 164
#define BRILLO_VAR 165
#define BRILLO_LIT 166
#define BORRAR_PIXEL 167
#define LEER_COLOR 168
#define LISTA_PIXELES 169

// Opcodes de "luz" en zonas (pixelesLuz[][]), con combinaciones VAR/LIT.
#define LUZ_VAR_VAR_VAR_VAR 170
#define LUZ_VAR_VAR_VAR_LIT 171
#define LUZ_VAR_VAR_LIT_VAR 172
#define LUZ_VAR_VAR_LIT_LIT 173
#define LUZ_VAR_LIT_VAR_VAR 174
#define LUZ_VAR_LIT_VAR_LIT 175
#define LUZ_VAR_LIT_LIT_VAR 176
#define LUZ_VAR_LIT_LIT_LIT 177
#define LUZ_LIT_VAR_VAR_VAR 178
#define LUZ_LIT_VAR_VAR_LIT 179
#define LUZ_LIT_VAR_LIT_VAR 180
#define LUZ_LIT_VAR_LIT_LIT 181
#define LUZ_LIT_LIT_VAR_VAR 182
#define LUZ_LIT_LIT_VAR_LIT 183
#define LUZ_LIT_LIT_LIT_VAR 184
#define LUZ_LIT_LIT_LIT_LIT 185

// Caras (matriz 8x8) con color configurable:
#define COLORCARA_VAR_VAR_VAR 186
#define COLORCARA_VAR_VAR_LIT 187
#define COLORCARA_VAR_LIT_VAR 188
#define COLORCARA_VAR_LIT_LIT 189
#define COLORCARA_LIT_VAR_VAR 190
#define COLORCARA_LIT_VAR_LIT 191
#define COLORCARA_LIT_LIT_VAR 192
#define COLORCARA_LIT_LIT_LIT 193

#define CARA_LIT 194
#define CARA_VAR 195

#define SINO 210
#define FIN_SINO 211
// ======= PROGRAMA =======
#define EJECUTAR_PROGRAMA_PIXEL 197
#define EJECUTAR_PROGRAMA 198
#define DETENER_PROGRAMA 199


// Operadores relacionales usados por SI/MIENTRAS (probablemente como códigos en el vector).
#define OP_IGUAL 200
#define OP_DISTINTO 201
#define OP_MAYOR 202
#define OP_MENOR 203
#define OP_MAYOR_IGUAL 204
#define OP_MENOR_IGUAL 205

// Posiciones fijas dentro del vector recibido por BLE.
// Esto implica un protocolo "en columnas": el byte en POS_X siempre significa lo mismo.
#define POS_MODO_PROGRAMA 3
#define POS_MODO_ROBOT 4
#define POS_ACCION 5
#define POS_PIXEL 6
#define POS_R 7
#define POS_G 8
#define POS_B 9
#define POS_DESDE_PIXELES_LISTA 6
#define POS_CANT_PIXELES_LISTA 7

boolean esModoPrograma = false;
boolean esModoTiempoReal = false;
boolean esModoEdicion = false;

// Modos que envía la interfaz:
#define MODO_PROGRAMA 0
#define MODO_TIEMPO_REAL 1
#define MODO_EDICION 2

boolean programaEnPlay = false;  // play/stop del intérprete (controlado por botón o UI).
int accionTiempoReal = 0;        // último opcode recibido en modo tiempo real.

// Protocolo Serial ---------------------------------------------------------------------------------------------------
// BAUDIOS: afecta debug y también sensor color si comparte Serial (ojo).
#define BAUDIOS 9600
#define TAMANO_PROTOCOLO 8  // Protocolo nuevo: cada línea/instrucción ocupa 8 bytes (opcode + 7 args).

#define VALOR_INT_MIN 0
#define VALOR_INT_MAX 65535  // rango entero máximo para literales de 2 bytes.

int indiceVectorBle = 0;  /// Índice de escritura dentro del buffer BLE acumulado.
int tamMensajeBle = 0;    /// Largo del mensaje sin encabezados (se usa al validar parseo).

#define MAX_VECTOR_PROGRAMA 2500              // Máximo bytes del mensaje/programa completo. 255 líneas x 8 bytes + encabezado/cierre.
#define MAX_LINEAS_PROGRAMA 255               // Máximo líneas de programa (instrucciones) decodificadas.
uint8_t vectorDatosBle[MAX_VECTOR_PROGRAMA];  /// Buffer principal para acumular mensaje y luego validarlo.

#define ENCABEZADO_SERIAL 255  /// Triple 255 = inicio de mensaje (PC)
#define CIERRE_PC_BLE 254      // Triple 254 = fin de mensaje (PC)

// Protocolo Tablet ---------------------------------------------------------------------------------------------------
// Enc parece un define sobrante (9600) y NO se usa como símbolo de protocolo.
// Se deja porque el código compila y puede venir de versiones previas.
#define Enc 9600

#define ENCABEZADO_TABLET_BLE 250  /// Triple 250 = inicio de mensaje (Tablet)
#define CIERRE_TABLET_BLE 251      // Triple 251 = fin de mensaje (Tablet)
boolean hayMensajeTablet = false;

// bufferTablet: armado de mensaje fragmentado de tablet.
// OJO: se declara como int[250], pero en el callback se usa límite ~96.
// Eso sugiere que el formato real de tablet es más corto y se deja margen.
#define TAMANO_BUFFER_TABLET 250
int bufferTablet[250];
int indiceBufferTablet = 0;
int cantMensajeTablet = 0;

// Programa de tablet ya convertido a protocolo actual de 8 bytes.
// Se mantiene separado de vectorDatosBle para que el callback BLE no pueda
// pisar el programa mientras loop()/analisisBle() procesa otro mensaje.
uint8_t vectorTabletPendiente[MAX_VECTOR_PROGRAMA];
volatile int indiceTabletPendiente = 0;
volatile bool hayTabletPendiente = false;

// Definida en A_01_ACCIONES_BLE.ino. Se declara acá porque loop() la consulta.
extern volatile bool procesandoMensajeBle;

// Decodificacion Programa-------------------------------------------------
// Máquina de estado del intérprete.
boolean hayPrograma = false;    // existe un programa cargado y válido para ejecutar
boolean finPrograma = false;    // llegó a FIN o error que detuvo ejecución
boolean botonApretado = false;  // estado del botón físico (play/stop).

// vectorPrograma: representación decodificada del programa (hasta 255 líneas, 8 bytes cada una).
// vectorPrograma[linea][0] = opcode, [1..] = argumentos.
uint8_t vectorPrograma[MAX_LINEAS_PROGRAMA][TAMANO_PROTOCOLO];
int cantLineasPrograma = 0;
int indicePrograma = 0;  // "program counter": línea actual en ejecución.

// Variables del lenguaje:
#define MAX_VARIABLES_PROGRAMA 50
float variablesPrograma[MAX_VARIABLES_PROGRAMA];
int cantVariablesPrograma = 0;  // se calcula en buscaVariables() al recibir programa

// Control de LOOP:
int indiceLoop = 0;
int indiceFinLoop = 0;
boolean hayLoop = false;

// Contadores de anidamiento: sirven para validar estructura del programa.
// Si quedan negativos o no cierran, es error de compilación/protocolo.
int contadorSiAnidados = 0;
int contadorRepetirAnidados = 0;
int contadorMientrasAnidados = 0;
boolean entroUltimoSi = false;

// Estructuras de bucles REPETIR y MIENTRAS con soporte limitado (máximo 5).
#define CANT_MAX_REPETIR 5
int bucleRepetir[CANT_MAX_REPETIR][3];  /// 0 contador, 1 desde línea, 2 hasta línea
boolean hayRepetir = false;

#define CANT_MAX_MIENTRAS 5
int bucleMientras[CANT_MAX_MIENTRAS];  /// (parece incompleto: comentario dice 3 campos, pero array es 1D)
boolean hayMientras = false;

// Literales de texto para IMPRIMIR.
// Se almacenan para no tener que transmitirlos en cada ejecución.
#define CANT_MAX_TEXTO_IMPRIMIR 50
String textoImprimir[CANT_MAX_TEXTO_IMPRIMIR];
int cantTextoImprimir = 0;

//-----------------------------------------------------------------------------------------
///Variables pwm
// PWM general para salidas analógicas / motores CC.
// PWM de servos usa frecuencia diferente (50 Hz).
#define FRECUENCIA_PWM 5000
#define RESOLUCION_PWM 10
#define DELAY_SERVO 150  // Delay de settle/movimiento (depende de implementación)

#define PWM_REAL_MAX 1023  // Máximo valor real con RESOLUCION 10 bits (0..1023)

#define CANAL_PWM_0 8
#define CANAL_PWM_1 9
#define CANAL_PWM_2 10
#define CANAL_PWM_3 11

#define FRECUENCIA_PWM_SERVO 50
#define SERVO_MIN_PWM 26   // PWM mínimo (calibrado para 0° aprox)
#define SERVO_MAX_PWM 128  // PWM máximo (calibrado para 180° aprox)

int anguloServo[] = { 0, 0, 0, 0 };
boolean tieneCanalPwm[] = { false, false, false, false };  // si el canal LEDC ya fue configurado

#define CANAL_MOTOR_DER_0 1
#define CANAL_MOTOR_DER_1 2

#define CANAL_MOTOR_IZQ_0 3
#define CANAL_MOTOR_IZQ_1 4

//-----------------------------------------------------------------------------------------
///Variables para motores
// Motores PAP: PASOS_X_VUENTA=2048 (típico 28BYJ-48 con reducción).
// MIN/MAX_TIEMPO_PASO determinan velocidad (delay microsegundos entre pasos o periodo del timer).
#define MAX_VELOCIDAD 100
#define MAX_DISTANCIA 1000
#define PASOS_X_VUENTA 2048
#define MIN_TIEMPO_PASO 2000
#define MAX_TIEMPO_PASO 20000

#define MOTOR_ADELANTE 1
#define MOTOR_ATRAS -1
#define MOTOR_QUIETO 0

#define CANT_PASOS_MOTOR 4  // secuencia de 4 pasos (full-step doble bobina)

int indicePasoDerecho = 0;
int indicePasoIzquierdo = 0;

long contPasoDerecho = 0;
long contPasoIzquierdo = 0;

long tiempoPasoPAP = 0;
boolean hayPasos = false;

// pin order: mapeo de bobinas para secuencia.
// El orden importa: si cambiás el orden, el motor gira mal o vibra.
int pinMotorPAPDerecho[] = { PIN_3_MOTOR_DER, PIN_2_MOTOR_DER, PIN_1_MOTOR_DER, PIN_0_MOTOR_DER };
int pinMotorPAPIzquierdo[] = { PIN_0_MOTOR_IZQ, PIN_1_MOTOR_IZQ, PIN_2_MOTOR_IZQ, PIN_3_MOTOR_IZQ };

//-----------------------------------------------------------------------------------------
// Variables nuevas de aceleración de motor CC
// Objetivo: evitar cambios bruscos de PWM (suavizar arranque/frenado).
int velRealMotor = 0;  // PWM real aplicado (rampa)
int velInicial = 600;  // PWM de arranque (ojo: en 10 bits, 600 es medio alto)

int hayMovContinuoCCDer = false;
int hayMovContinuoCCIzq = false;

long tiempoMovMotorCCDer = 0;  // para movimientos con duración (timeout)
long tiempoMovMotorCCIzq = 0;

int direccionMovMotorCCDer = 0;
int direccionMovMotorCCIzq = 0;

int velMovMotorCCDer = 0;  // velocidad destino
int velMovMotorCCIzq = 0;

int realMovMotorCCDer = 0;  // velocidad real rampa (der)
int realMovMotorCCIzq = 0;  // velocidad real rampa (izq)

int asceleracion = 10;       // incremento por paso de rampa
int esperaAsceleracion = 1;  // ms entre incrementos (impacta suavidad vs respuesta)

// Secuencia de pasos PAP: doble bobina (más torque).
// Cada fila es un "paso": [bobina0,bobina1,bobina2,bobina3]
//Tengo una secuencia diferenciada por lado, ya que el en robot giran para el otro lado
const boolean secuenciaPasosDerecho[4][4] = {
  { false, false, true, true },
  { false, true, true, false },
  { true, true, false, false },
  { true, false, false, true }
};

const boolean secuenciaPasosIzquierdo[4][4] = {
  { false, false, true, true },
  { false, true, true, false },
  { true, true, false, false },
  { true, false, false, true }
};

int direccionContinuoDerecha = 0;
int direccionContinuoIzquierda = 0;

int velocidadContinuoDerecha = 0;
int velocidadContinuoIzquierda = 0;

// Interrupciones de los motores
// Se usan timers hardware para generar pasos sin bloquear loop().
// timerMux protege variables compartidas ISR <-> loop.
hw_timer_t* timerMotorDerecha = NULL;
hw_timer_t* timerMotorIzquierda = NULL;
portMUX_TYPE timerMux = portMUX_INITIALIZER_UNLOCKED;

//----------------------------------------------------------------------------------
// Orden lógico de pines del kit para iteraciones/config automática.
#define CANT_PINES_PRO 7
int pinEnOrden[7] = { PIN_0, PIN_1, PIN_2, PIN_3, PIN_4, PIN_5, PIN_6 };

int canalesPwmEnOrden[4] = { CANAL_PWM_0, CANAL_PWM_1, CANAL_PWM_2, CANAL_PWM_3 };

//----------------------------------------------------------------------------------
// Variables para el analisis de la comunicacion BLE (protocolo de fragmentación)
#define TAMANO_PAQUETE_BLE 100
boolean hayEncabezado = false;
boolean hayCierre = false;
boolean hayNuevoMensaje = false;
// hayNuevoMensaje es el "puente" entre callback BLE y loop():
//  - callback setea hayNuevoMensaje=true cuando detecta cierre.
//  - loop() llama analisisBle() y debería bajar el flag al terminar el parseo.

// Deshabilitar brownout (según versión), usado para evitar resets por caída de tensión.
// Ojo: deshabilitarlo puede ocultar problemas de alimentación (motores + leds).
#include "soc/soc.h"
#include "soc/rtc_cntl_reg.h"

//------------------------------------------------------------------------
// Caras (matrices 8x8)
#define CANT_CARAS 8
boolean formaCaras[8][8][8];  // caras predefinidas: [cara][fila][col]
int indiceCara;               // cuál cara se muestra
boolean tieneCara;            // flag si hay cara activa para mostrar

// Memoria del color de las caras (RGB)
int colorCaraR = 255;
int colorCaraG = 255;
int colorCaraB = 255;


//----------------------------------------------------------------------------------------------------------------------
void setup() {

  // Serial: base para debug y también puede coexistir con sensor color dependiendo del hardware.
  Serial.begin(BAUDIOS);

  Serial.println("Setup");
  delay(1000);

  /// Inicio pines de entrada y salida --------------
  // Configura pinMode para salidas/entradas del kit, motores, botón, etc.
  // Si esto falla, motores pueden quedar flotando o en estado inseguro.
  inicioPines();

  // Inicio vectores de caras -----------------------
  // Precarga las matrices formaCaras[][][] (patrones 8x8)
  inicioVectorCaras();

  // Apago los pixeles led por si estan prendidos ---
  // Estado seguro: evita que queden LEDs encendidos al reiniciar.
  apagarPixeles();

  // Inicio los pwm de los motores ------------------
  // Inicializa timers hardware de PAP (ISR) y/o canales PWM para CC.
  // Después fuerza estado de reposo con pararMotores().
  inicioTimerMotorPaP();
  pararMotores();
  delay(500);  // margen para estabilizar alimentación y drivers

  // Inicio  la pantalla oled
  Serial.println("Inicio pantalla OLED");


  delay(500);

  Wire.begin(21, 22);  // cambiar si usás otros pines SDA/SCL
  Wire.setClock(100000);
  delay(1000);

  bool pantallaOk = false;

  for (int i = 0; i < 10; i++) {
    Serial.print("Intento OLED ");
    Serial.println(i + 1);
    pantallaOk = iniciarPantalla();
    if (pantallaOk) {
      break;
    }
    delay(1000);
  }
  if (!pantallaOk) {
    Serial.println("La pantalla OLED no inició después de varios intentos");
  }
  delay(500);

  // Reporto inicio en la pantalla oled ------------
  // UI de arranque: muestra "robot listo" y luego limpia.
  iniciarRobotPantalla();
  borrarPantalla();  /// Borra el contenido de la pantalla oled..

  // Reporto e inicio el BlueThoo -------------------
  Serial.println("incio BlueTooth");
  // Mensaje en OLED: "iniciando BLE" antes de activar stack.
  iniciarBLEPantalla();
  delayPropio(1000);
  // Arranque BLE real: crea servidor, servicio, characteristic y advertising.
  incioBlueTooth();

  // Re-muestra pantalla "robot" ya con BLE inicializado.
  iniciarRobotPantalla();

  /// Leo programa almacenado ---------------------
  Serial.println("leer Programa VNS");
  // Carga desde NVS (flash) el último programa guardado (si existe)
  // y actualiza flags hayPrograma/cantLineasPrograma/etc.
  leerProgramaVNS();
  programaEnPlay = false;

  // Inicio en modo pixeles ------------------------
  // Activa NeoPixel como salida por default (según tu diseño pedagógico).
  // OJO: si PIN_PIXEL comparte con PIN_0, este modo asume exclusividad del pin 4.
  if (modoRobot == 999) {
    modoPinPixel();
    brilloPixelesLit(brilloPixel);
}

  Serial.println("========================================================");
  Serial.println("Final del setup");
  Serial.println("========================================================");
  mostrarPantalla(NOMBRE, "Hola", "Robot BA");
  delayPropio(1000);
}
//----------------------------------------------------------------------------------------------------------------------

void loop() {
  // 1) Recepción BLE ---------------------------------------------------
  // El callback BLE arma vectorDatosBle[] y cuando detecta cierre pone hayNuevoMensaje=true.
  // Acá se procesa el mensaje completo: parseo de protocolo + decodificación de programa + acciones.

  // Si hay un programa completo de tablet esperando, recién acá (en loop)
  // se copia al buffer principal. Esto evita carreras entre el callback BLE
  // y analisisBle().
  if (!hayNuevoMensaje && !procesandoMensajeBle && hayTabletPendiente) {
    int cantidad = indiceTabletPendiente;
    if (cantidad > 0 && cantidad <= MAX_VECTOR_PROGRAMA) {
      for (int i = 0; i < MAX_VECTOR_PROGRAMA; i++) vectorDatosBle[i] = 0;
      for (int i = 0; i < cantidad; i++) vectorDatosBle[i] = vectorTabletPendiente[i];
      indiceVectorBle = cantidad;
      esProgramaVNS = false;
      // Primero marcamos el mensaje listo y después liberamos el slot pendiente.
      // Así PLAY/STOP siempre ve al menos una de las dos banderas activas.
      hayNuevoMensaje = true;
      hayTabletPendiente = false;
      Serial.print("[TABLET] Programa pasado a buffer principal. Bytes: ");
      Serial.println(indiceVectorBle);
    } else {
      hayTabletPendiente = false;
      indiceTabletPendiente = 0;
      Serial.println("[TABLET] Programa pendiente invalido descartado.");
    }
  }

  if (hayNuevoMensaje) {
    analisisBle();
  }

  // 2) Motores CC en modo "continuo" -----------------------------------
  // Si hay un movimiento continuo (sin duración fija o con rampa),
  // se controla su estado aquí (rampa de velocidad / timeout / stop).
  if (hayMovContinuoCCDer || hayMovContinuoCCIzq) controlMovimientoContinuoCC();

  // 3) Máquina del intérprete (modo programa) --------------------------
  // Solo corre si la interfaz puso el robot en modo programa.
  // En modo tiempo real, normalmente se ejecutan acciones directas desde BLE, no la lista de instrucciones.
  if (esModoPrograma) {
    controlBotonPrograma();  // Control del botón físico play/stop (y posiblemente debounce)

    if (hayPrograma && programaEnPlay) {  // Si hay un programa cargado y está en play:
      controlPrograma();                  // Ejecuta instrucciones una a una según indicePrograma.
      controlSensorColor();               // Se controla acá porque depende de comunicación serial (no interrumpir ejecución).
    } else {
      // Si hay programa pero está detenido, se informa al usuario en OLED.
      if (hayPrograma) {  ///si hay programa pero no esta en play.
        mostrarPantalla(NOMBRE, "Ejecutar", "programa");
      } else {  ///si no hay programa pero no esta en play.
        mostrarPantalla(NOMBRE, "Hola", "Robot BA");
      }
    }
  }
}
