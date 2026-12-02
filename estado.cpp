#include "estado.h"

// ARRANCAN EN TEMPMIN HASTA QUE LA MEMORIA LAS CARGUE EN EL SETUP
float medida[NUM_ZONAS]  = {0, 0, 0, 0};
float deseada[NUM_ZONAS] = {TEMPMIN, TEMPMIN, TEMPMIN, TEMPMIN};

volatile bool celularConectado = false;

void limitarTemperaturas() {
  for (int i = 0; i < NUM_ZONAS; i++) {
    deseada[i] = constrain(deseada[i], TEMPMIN, TEMPMAX);
  }
}

void ponerTodas(float valor) {
  for (int i = 0; i < NUM_ZONAS; i++) {
    deseada[i] = valor;
  }
}
