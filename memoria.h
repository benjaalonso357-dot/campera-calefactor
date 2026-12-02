#pragma once

#include <Arduino.h>
#include "configuracion.h"

// INICIA LA EEPROM (LLAMAR UNA VEZ EN EL SETUP)
void iniciarMemoria();

// CARGA LAS TEMPERATURAS DESEADAS GUARDADAS EN deseada[]
void cargarTemperaturas();

// GUARDA LAS TEMPERATURAS DESEADAS EN LA EEPROM
void guardarTemperaturas();
