#pragma once

#include <Arduino.h>
#include "configuracion.h"

// DICE SI UNA ZONA DEBE CALENTAR (SI LA LECTURA ES IMPOSIBLE, NUNCA CALIENTA)
bool calienta(float medidaZona, float deseadaZona);

// CONFIGURA LOS PINES DE LOS MOSFET COMO SALIDA Y LOS APAGA
void iniciarCalefactores();

// PRENDE O APAGA CADA CALEFACTOR SEGUN medida[] Y deseada[]
void aplicarCalefaccion();

// APAGA LOS 4 CALEFACTORES
void apagarCalefactores();
