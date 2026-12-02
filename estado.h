#pragma once

#include <Arduino.h>
#include "configuracion.h"

// ============================================================
// ESTADO COMPARTIDO DEL SISTEMA
// ============================================================

// medida[i]  -> temperatura medida de la zona i+1 (Z1..Z4)
// deseada[i] -> temperatura deseada de la zona i+1 (t1..t4)
extern float medida[NUM_ZONAS];
extern float deseada[NUM_ZONAS];

// TRUE CUANDO EL CELULAR ESTA CONECTADO POR BLUETOOTH
extern volatile bool celularConectado;

// DEJA LAS TEMPERATURAS DESEADAS DENTRO DEL RANGO PERMITIDO
void limitarTemperaturas();

// PONE LAS 4 ZONAS A LA MISMA TEMPERATURA
void ponerTodas(float valor);
