#include "sensores.h"
#include "estado.h"

// CADA ZONA USA SU PROPIO SENSOR LM35 (MISMO ORDEN QUE medida[])
static const uint8_t pinesSensor[NUM_ZONAS] = {SENS_BRDER, SENS_BRIZQ, SENS_PECHO, SENS_ESPALDA};

float leerLM35(int pin) {
  float suma = 0;
  for (int r = 0; r < 15; r++) {
    suma = suma + analogReadMilliVolts(pin);   // MILIVOLTIOS YA CALIBRADOS
    delayMicroseconds(200);
  }
  return suma / 15 / 10;                          // EL LM35 DA 10 mV POR CADA GRADO
}

void leerSensores() {
  for (int i = 0; i < NUM_ZONAS; i++) {
    medida[i] = leerLM35(pinesSensor[i]);
  }
}
