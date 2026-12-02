#pragma once

#include <Arduino.h>

// LEVANTA EL SERVIDOR BLE Y EMPIEZA A ANUNCIARSE COMO NOMBRE_BLE
void iniciarBluetooth();

// MANDA AL CELULAR UNA ZONA CADA VEZ QUE SE LLAMA (LAS 4 SE ACTUALIZAN EN 1,6 s)
void enviarZonaAlCelular();
