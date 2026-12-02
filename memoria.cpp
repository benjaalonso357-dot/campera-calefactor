#include "memoria.h"
#include "estado.h"
#include <EEPROM.h>

// SI EL VALOR GUARDADO EN LA MEMORIA NO ES VALIDO (MEMORIA VACIA) USA TEMPMIN
static float leerZona(int numero) {
  float valor = EEPROM.read(numero);
  if (valor < TEMPMIN || valor > TEMPMAX) {
    Serial.println("AVISO: zona " + String(numero) + " sin valor valido en memoria (" + String(valor, 0) + "), se usa " + String(TEMPMIN));
    return TEMPMIN;
  }
  return valor;
}

void iniciarMemoria() {
  EEPROM.begin(TAMANO_EEPROM);
}

void cargarTemperaturas() {
  for (int i = 0; i < NUM_ZONAS; i++) {
    deseada[i] = leerZona(i + 1);
  }
  Serial.println("Memoria: t1=" + String(deseada[0], 0) + " t2=" + String(deseada[1], 0) + " t3=" + String(deseada[2], 0) + " t4=" + String(deseada[3], 0));
}

void guardarTemperaturas() {
  for (int i = 0; i < NUM_ZONAS; i++) {
    EEPROM.write(i + 1, (uint8_t)deseada[i]);   // SE GUARDA COMO NUMERO ENTERO
  }
  EEPROM.commit();   // CONFIRMACION DE GUARDADO
}
