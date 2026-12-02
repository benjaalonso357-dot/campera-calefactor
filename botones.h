#pragma once

#include <Arduino.h>
#include "configuracion.h"

// CONFIGURA LOS 3 BOTONES CON LA RESISTENCIA INTERNA
void iniciarBotones();

// REVISA LOS 3 BOTONES (SE LLAMA CADA 30 ms, ESO TAMBIEN EVITA EL REBOTE)
void leerBotones();
