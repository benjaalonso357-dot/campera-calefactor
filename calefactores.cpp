#include "calefactores.h"
#include "estado.h"

// CADA ZONA USA SU PROPIO MOSFET (MISMO ORDEN QUE medida[] Y deseada[])
static const uint8_t pinesCalefactor[NUM_ZONAS] = {brder, brizq, pecho, espalda};

bool calienta(float medidaZona, float deseadaZona) {
  if (medidaZona < 2 || medidaZona > 55) return false;   // SENSOR DESCONECTADO, EN CORTO O MUY CALIENTE
  return medidaZona < deseadaZona;                        // SI LA MEDIDA ES MENOR A LA DESEADA, CALIENTA
}

void iniciarCalefactores() {
  for (int i = 0; i < NUM_ZONAS; i++) {
    pinMode(pinesCalefactor[i], OUTPUT);
    digitalWrite(pinesCalefactor[i], LOW);   // TODAS ARRANCAN APAGADAS
  }
}

void aplicarCalefaccion() {
  for (int i = 0; i < NUM_ZONAS; i++) {
    digitalWrite(pinesCalefactor[i], calienta(medida[i], deseada[i]) ? HIGH : LOW);
  }
}

void apagarCalefactores() {
  for (int i = 0; i < NUM_ZONAS; i++) {
    digitalWrite(pinesCalefactor[i], LOW);
  }
}
