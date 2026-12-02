#pragma once

#include <Arduino.h>
#include "configuracion.h"

// PROMEDIO DE 15 MEDICIONES DE UN LM35 (DEVUELVE GRADOS)
float leerLM35(int pin);

// LEE LOS 4 SENSORES Y GUARDA EL RESULTADO EN medida[]
void leerSensores();
