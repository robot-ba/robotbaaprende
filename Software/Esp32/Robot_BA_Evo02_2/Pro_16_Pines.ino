//===============================================================================================
//  INICIALIZACIÓN DE PINES Y CANALES PWM (ESP32)
//===============================================================================================
// Este bloque define cómo se “reconfiguran” los pines 0..3 según el modo de uso:
// - PWM genérico (salidas analógicas tipo ledcWrite)
// - Servos x4 (4 canales PWM a frecuencia de servo)
// - Servos x2 (solo canales centrales, se liberan 0 y 3)
// - Pixel LED (NeoPixel): libera PIN_0 de PWM y crea el objeto Adafruit_NeoPixel
// - Ultrasonido: libera PIN_3 de PWM y lo pasa a OUTPUT (típico TRIG)
//
// Importante en el diseño:
// - En ESP32, los pines pueden “estar tomados” por LEDC (PWM) si están attachados a un canal.
//   Por eso, antes de usar un pin para otra cosa se hace ledcDetachPin() y se marca tieneCanalPwm[].
// - Para NeoPixel, se evita PWM en el pin usado, y se gestiona memoria dinámica del objeto pixeles.
// - Los arrays `anguloServo[]` y `tieneCanalPwm[]` funcionan como estado del sistema:
//   permiten saber qué canal está activo y con qué valor/uso.
//
//===============================================================================================

void iniciarCanalesPWM() {
  //---------------------------------------------------------------------------------------------
  // Modo “PWM genérico” en PIN_0..PIN_3:
  // - Se asegura que no quede un objeto NeoPixel vivo (por uso compartido de recursos / pin).
  // - Configura los pines como salida y crea 4 canales LEDC con frecuencia y resolución estándar.
  // - Inicializa estado de servo (ángulos) en 0 y deja salidas en 0 (apagadas).
  // - Marca que estos 4 canales PWM quedan activos (tieneCanalPwm[] = true).
  //---------------------------------------------------------------------------------------------

  if (validarPinEscribir(0)) iniciarPWM0();
  if (validarPinEscribir(1)) iniciarPWM1();
  if (validarPinEscribir(2)) iniciarPWM2();
  if (validarPinEscribir(3)) iniciarPWM3();
}
//---------------------------------------------------------------------------------------------
void iniciarPWM0() {

  pinMode(PIN_0, OUTPUT);

  ledcSetup(CANAL_PWM_0, FRECUENCIA_PWM, RESOLUCION_PWM);
  ledcAttachPin(PIN_0, CANAL_PWM_0);

  // Array usado por la lógica de servos (aunque el modo sea PWM genérico, se resetea a 0).
  anguloServo[0] = 0;

  // Salidas apagadas al iniciar.
  ledcWrite(CANAL_PWM_0, 0);

  // Flags de “canal activo” para evitar re-usos indebidos.
  tieneCanalPwm[0] = true;
}
//---------------------------------------------------------------------------------------------
void iniciarPWM1() {

  pinMode(PIN_1, OUTPUT);

  ledcSetup(CANAL_PWM_1, FRECUENCIA_PWM, RESOLUCION_PWM);
  ledcAttachPin(PIN_1, CANAL_PWM_1);

  // Array usado por la lógica de servos (aunque el modo sea PWM genérico, se resetea a 0).
  anguloServo[1] = 0;

  // Salidas apagadas al iniciar.
  ledcWrite(CANAL_PWM_1, 0);

  // Flags de “canal activo” para evitar re-usos indebidos.
  tieneCanalPwm[1] = true;
}
//---------------------------------------------------------------------------------------------

void iniciarPWM2() {

  pinMode(PIN_2, OUTPUT);

  ledcSetup(CANAL_PWM_2, FRECUENCIA_PWM, RESOLUCION_PWM);
  ledcAttachPin(PIN_2, CANAL_PWM_2);

  // Array usado por la lógica de servos (aunque el modo sea PWM genérico, se resetea a 0).;
  anguloServo[2] = 0;

  // Salidas apagadas al iniciar.
  ledcWrite(CANAL_PWM_2, 0);
  ;

  // Flags de “canal activo” para evitar re-usos indebidos.
  tieneCanalPwm[2] = true;
}
//---------------------------------------------------------------------------------------------
void iniciarPWM3() {

  pinMode(PIN_3, OUTPUT);

  ledcSetup(CANAL_PWM_3, FRECUENCIA_PWM, RESOLUCION_PWM);
  ledcAttachPin(PIN_3, CANAL_PWM_3);

  // Array usado por la lógica de servos (aunque el modo sea PWM genérico, se resetea a 0).
  anguloServo[3] = 0;

  // Salidas apagadas al iniciar.
  ledcWrite(CANAL_PWM_3, 0);

  // Flags de “canal activo” para evitar re-usos indebidos.
  tieneCanalPwm[3] = true;
}
//----------------------------------------------------------------------
//  MODO SERVO X4
//----------------------------------------------------------------------
void modoPinServoX4() {
  if (pixeles != nullptr) {
    apagarPixeles();
    eliminarObjetoPixel();
  }

  //---------------------------------------------------------------------------------------------
  // Configura los 4 pines 0..3 como salidas PWM con frecuencia típica de servo:
  // FRECUENCIA_PWM_SERVO (ej: 50 Hz). La resolución se mantiene (RESOLUCION_PWM).
  // Se reinicia el estado de ángulos y se apagan los canales al iniciar.
  //---------------------------------------------------------------------------------------------
  pinMode(PIN_0, OUTPUT);
  pinMode(PIN_1, OUTPUT);
  pinMode(PIN_2, OUTPUT);
  pinMode(PIN_3, OUTPUT);

  ledcSetup(CANAL_PWM_0, FRECUENCIA_PWM_SERVO, RESOLUCION_PWM);
  ledcAttachPin(PIN_0, CANAL_PWM_0);

  ledcSetup(CANAL_PWM_1, FRECUENCIA_PWM_SERVO, RESOLUCION_PWM);
  ledcAttachPin(PIN_1, CANAL_PWM_1);

  ledcSetup(CANAL_PWM_2, FRECUENCIA_PWM_SERVO, RESOLUCION_PWM);
  ledcAttachPin(PIN_2, CANAL_PWM_2);

  ledcSetup(CANAL_PWM_3, FRECUENCIA_PWM_SERVO, RESOLUCION_PWM);
  ledcAttachPin(PIN_3, CANAL_PWM_3);

  anguloServo[0] = 0;
  anguloServo[1] = 0;
  anguloServo[2] = 0;
  anguloServo[3] = 0;

  ledcWrite(CANAL_PWM_0, 0);
  ledcWrite(CANAL_PWM_1, 0);
  ledcWrite(CANAL_PWM_2, 0);
  ledcWrite(CANAL_PWM_3, 0);

  tieneCanalPwm[0] = true;
  tieneCanalPwm[1] = true;
  tieneCanalPwm[2] = true;
  tieneCanalPwm[3] = true;
}

//----------------------------------------------------------------------
//  MODO SERVO X2
//----------------------------------------------------------------------
void modoPinServoX2() {

  //---------------------------------------------------------------------------------------------
  // Este modo “libera” los extremos (PIN_0 y PIN_1) y mantiene solo PIN_2 y PIN_3 como servos.
  // Estrategia:
  // - Si los canales 0 o 1 estaban en PWM, se apagan y se detacha el pin para liberar recurso.
  // - Luego se configura PWM servo SOLO en canales 2 y 3.
  // - Se resetea estado de ángulos y se marca el mapa de canales activos.
  //---------------------------------------------------------------------------------------------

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

  // Se dejan los pines como OUTPUT (aunque 0 y 3 no tengan PWM, quedan en modo digital si se usan).
  pinMode(PIN_0, OUTPUT);
  pinMode(PIN_1, OUTPUT);
  pinMode(PIN_2, OUTPUT);
  pinMode(PIN_3, OUTPUT);

  // Solo servos en los canales centrales.
  ledcSetup(CANAL_PWM_2, FRECUENCIA_PWM_SERVO, RESOLUCION_PWM);
  ledcAttachPin(PIN_2, CANAL_PWM_2);

  ledcSetup(CANAL_PWM_3, FRECUENCIA_PWM_SERVO, RESOLUCION_PWM);
  ledcAttachPin(PIN_3, CANAL_PWM_3);

  anguloServo[0] = 0;
  anguloServo[1] = 0;
  anguloServo[2] = 0;
  anguloServo[3] = 0;

  // Apaga salidas servo activas.
  ledcWrite(CANAL_PWM_2, 0);
  ledcWrite(CANAL_PWM_3, 0);

  // Mapa final de canales activos/inactivos.
  tieneCanalPwm[0] = false;
  tieneCanalPwm[1] = false;
  tieneCanalPwm[2] = true;
  tieneCanalPwm[3] = true;
}


//----------------------------------------------------------------------
//  MODO PIXEL LED (NEOPIXEL)
//----------------------------------------------------------------------
void modoPinPixel() {
  //---------------------------------------------------------------------------------------------
  // NeoPixel requiere control por timing (bit-banging) y normalmente NO conviene compartir el pin
  // con PWM (LEDC). Por eso:
  // - Si el canal PWM 0 estaba activo sobre PIN_0, se detacha para liberar el pin.
  // - Se elimina cualquier objeto NeoPixel previo (evita fugas de memoria / doble init).
  // - Se crea un nuevo Adafruit_NeoPixel y se inicializa brillo + clear + show.
  //---------------------------------------------------------------------------------------------
  if (tieneCanalPwm[0]) {
    //Serial.println("Borrro pwm");
    ledcWrite(CANAL_PWM_0, 0);
    ledcDetachPin(PIN_0);
    tieneCanalPwm[0] = false;
  }

  eliminarObjetoPixel();

  brilloPixel = BRILLO_PIXELES;

  // Inicio del objeto NeoPixel (usa PIN_PIXEL, no necesariamente PIN_0).
  pixeles = new Adafruit_NeoPixel(CANTIDAD_PIXELES, PIN_PIXEL, NEO_GRB + NEO_KHZ800);
  pixeles->begin();
  pixeles->setBrightness(brilloPixel);
  pixeles->clear();
  pixeles->show();
}

//----------------------------------------------------------------------
//  MODO ULTRASÓNICO
//----------------------------------------------------------------------
void modoPinUltrasonico() {
  //---------------------------------------------------------------------------------------------
  // Típicamente el ultrasonido (TRIG/ECHO) usa un pin digital, no PWM.
  // Acá se libera específicamente el PIN_3 si estaba en PWM (CANAL_PWM_3),
  // y se lo configura como OUTPUT.
  //---------------------------------------------------------------------------------------------
  if (tieneCanalPwm[1]) {
    ledcWrite(CANAL_PWM_1, 0);
    ledcDetachPin(PIN_1);
    tieneCanalPwm[1] = false;
  }
  pinMode(PIN_1, OUTPUT);
}

//----------------------------------------------------------------------
//  MODO SENSOR DE COLOR
//----------------------------------------------------------------------
void modoPinColor() {
  ///--------------------------------------------------------------------------------------------
  /// Placeholder: el sensor de color parece usar Serial (ver tu bloque de controlSensorColor()).
  /// En este modo probablemente se defina:
  /// - Qué puerto Serial se usa (Serial / Serial1 / Serial2),
  /// - Baudrate,
  /// - Pines RX/TX (si se usan seriales alternativos del ESP32),
  /// - y la convivencia con BLE / otros periféricos.
  ///--------------------------------------------------------------------------------------------
  ///Aca hay que ver que hacer con el serial
}

//----------------------------------------------------------------------
//  INICIALIZACIÓN GENERAL DE PINES
//----------------------------------------------------------------------
void inicioPines() {
  //---------------------------------------------------------------------------------------------
  // Estado base de hardware:
  // - Configura los pines de motor (derecho e izquierdo) como OUTPUT.
  // - Configura PIN_0..PIN_3 como OUTPUT con pequeños delays entre pinMode (estabilidad/ruido).
  // - Configura entradas PIN_4..PIN_6 y PIN_Boton.
  // - Pone TODO en LOW (estado seguro al arrancar).
  // - Resetea flags de modo (motores/servos/pixel/ultrasonido/color).
  // - Resetea flags de canales PWM activos.
  //---------------------------------------------------------------------------------------------

  pinMode(PIN_0_MOTOR_DER, OUTPUT);
  pinMode(PIN_1_MOTOR_DER, OUTPUT);
  pinMode(PIN_2_MOTOR_DER, OUTPUT);
  pinMode(PIN_3_MOTOR_DER, OUTPUT);
  pinMode(PIN_0_MOTOR_IZQ, OUTPUT);
  pinMode(PIN_1_MOTOR_IZQ, OUTPUT);
  pinMode(PIN_2_MOTOR_IZQ, OUTPUT);
  pinMode(PIN_3_MOTOR_IZQ, OUTPUT);

  delayPropio(100);  ///espera entre motores servo
  pinMode(PIN_0, OUTPUT);
  delayPropio(100);
  pinMode(PIN_1, OUTPUT);
  delayPropio(100);
  pinMode(PIN_2, OUTPUT);
  delayPropio(100);
  pinMode(PIN_3, OUTPUT);

  pinMode(PIN_4, INPUT);
  pinMode(PIN_5, INPUT);
  pinMode(PIN_6, INPUT);
  pinMode(PIN_Boton, INPUT);

  // Estado seguro: todo apagado.
  digitalWrite(PIN_0_MOTOR_DER, LOW);
  digitalWrite(PIN_1_MOTOR_DER, LOW);
  digitalWrite(PIN_2_MOTOR_DER, LOW);
  digitalWrite(PIN_3_MOTOR_DER, LOW);
  digitalWrite(PIN_0_MOTOR_IZQ, LOW);
  digitalWrite(PIN_1_MOTOR_IZQ, LOW);
  digitalWrite(PIN_2_MOTOR_IZQ, LOW);
  digitalWrite(PIN_3_MOTOR_IZQ, LOW);

  digitalWrite(PIN_0, LOW);
  digitalWrite(PIN_1, LOW);
  digitalWrite(PIN_2, LOW);
  digitalWrite(PIN_3, LOW);

  // Flags de modo por defecto al iniciar.
  esMotorPAP = true;
  esServosX4 = false;
  esServosX2 = false;
  esPixelLed = false;
  esUltrasonico = false;
  esColor = false;

  // Al iniciar, ningún canal PWM se considera “ocupado” hasta que se configure el modo.
  tieneCanalPwm[0] = false;
  tieneCanalPwm[1] = false;
  tieneCanalPwm[2] = false;
  tieneCanalPwm[3] = false;
}

//----------------------------------------------------------------------
//  INICIO MOTORES PAP
//----------------------------------------------------------------------
void inicioMotorPAP() {
  //---------------------------------------------------------------------------------------------
  // Si venías usando motores DC con PWM en ciertos pines, los detach libera para PAP:
  // Motores PAP suelen usar digitalWrite sobre bobinas, no PWM LEDC.
  // Por eso se detacha PWM de los pines usados por el driver/puente.
  //---------------------------------------------------------------------------------------------
  //Serial.println("Inicio Motores PAP");
  ledcDetachPin(PIN_0_MOTOR_DER);
  ledcDetachPin(PIN_1_MOTOR_DER);
  ledcDetachPin(PIN_0_MOTOR_IZQ);
  ledcDetachPin(PIN_1_MOTOR_IZQ);
}

//----------------------------------------------------------------------
//  INICIO MOTORES DC (MOVIMIENTO CONTINUO)
//----------------------------------------------------------------------
void inicioMotorContinua() {
  //---------------------------------------------------------------------------------------------
  // Configura 4 canales PWM para dos motores DC (puente H):
  // - Motor derecho: dos señales (avance/retroceso) CANAL_MOTOR_DER_0 y CANAL_MOTOR_DER_1
  // - Motor izquierdo: dos señales (avance/retroceso) CANAL_MOTOR_IZQ_0 y CANAL_MOTOR_IZQ_1
  //
  // Nota: el mapeo pin/canal está “cruzado” a propósito según cableado/driver:
  //   PIN_1_MOTOR_DER -> CANAL_MOTOR_DER_0
  //   PIN_0_MOTOR_DER -> CANAL_MOTOR_DER_1
  // y análogo en el izquierdo.
  //---------------------------------------------------------------------------------------------
  //Serial.println("Inicio Motores Continua");

  ledcSetup(CANAL_MOTOR_DER_0, FRECUENCIA_PWM, RESOLUCION_PWM);
  ledcAttachPin(PIN_1_MOTOR_DER, CANAL_MOTOR_DER_0);

  ledcSetup(CANAL_MOTOR_DER_1, FRECUENCIA_PWM, RESOLUCION_PWM);
  ledcAttachPin(PIN_0_MOTOR_DER, CANAL_MOTOR_DER_1);

  ledcSetup(CANAL_MOTOR_IZQ_0, FRECUENCIA_PWM, RESOLUCION_PWM);
  ledcAttachPin(PIN_0_MOTOR_IZQ, CANAL_MOTOR_IZQ_0);

  ledcSetup(CANAL_MOTOR_IZQ_1, FRECUENCIA_PWM, RESOLUCION_PWM);
  ledcAttachPin(PIN_1_MOTOR_IZQ, CANAL_MOTOR_IZQ_1);
}

//----------------------------------------------------------------------
