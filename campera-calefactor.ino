#include "configuracion.h"
#include "estado.h"
#include "sensores.h"
#include "calefactores.h"
#include "botones.h"
#include "comandos.h"
#include "bluetooth.h"
#include "memoria.h"
#include "energia.h"

// ============================================================
// SETUP Y LOOP
// ============================================================

void setup() {
  Serial.begin(115200);
  // NOTA: en el core 4.x ya no existe Serial.setTxTimeoutMs(0). Serial.begin()
  // del ESP32 no se queda esperando a la PC, asi que no hace falta.

  liberarPinesDeSueno();      // SI VIENE DE SUENO PROFUNDO, SUELTA LOS PINES

  analogReadResolution(12);
  iniciarMemoria();
  iniciarCalefactores();      // PINES DE LOS MOSFET EN LOW
  iniciarBotones();

  delay(2000);                // DA TIEMPO A QUE EL MONITOR SERIE SE CONECTE
  iniciarBluetooth();

  cargarTemperaturas();       // TEMPERATURAS DESEADAS DESDE LA EEPROM
}

void loop() {
  atenderSerial();            // REVISA SI ESCRIBISTE ALGO EN EL MONITOR SERIE
  leerSensores();             // PROMEDIO DE LAS MEDICIONES DE LOS 4 LM35

  limitarTemperaturas();      // LIMITE DE PERSONALIZACION DE TEMPERATURA
  guardarTemperaturas();      // GUARDADO EN LA EEPROM

  aplicarCalefaccion();       // PRENDE/APAGA CADA CALEFACTOR SEGUN SU ZONA

  // CADA CIERTO TIEMPO: BOTONES, MONITOR SERIE Y CELULAR
  static unsigned long tBotones = 0;
  static unsigned long tEstado = 0;
  static unsigned long tEnvio = 0;

  if (millis() - tBotones >= 30) {      // BOTONES CADA 30 ms
    tBotones = millis();
    leerBotones();
  }
  if (millis() - tEstado >= 3000) {     // ESTADO EN EL MONITOR SERIE CADA 3 s
    tEstado = millis();
    mostrarEstado();
  }
  if (millis() - tEnvio >= 400) {       // UNA ZONA AL CELULAR CADA 400 ms (LAS 4 EN 1,6 s)
    tEnvio = millis();
    enviarZonaAlCelular();
  }
}
