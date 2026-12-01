//-----------------------------------------------------------------------------------------
// Prototipos globales para funciones usadas entre pestañas .ino.
// Arduino no siempre genera los prototipos automáticamente cuando hay muchas pestañas
// o firmas nuevas agregadas durante una migración de protocolo.
// Este archivo se carga antes de Pro_*.ino por su nombre A_00_*.
//-----------------------------------------------------------------------------------------

float redondear2(float _valor);
float bytes3AFloat(int _enteroAlto, int _enteroBajo, int _decimal);
int bytes3AInt(int _enteroAlto, int _enteroBajo, int _decimal);
int variableAInt(int _variable);
String floatAString2(float _valor);
