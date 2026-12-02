#include "botones.h"
#include "estado.h"
#include "energia.h"

void iniciarBotones() {
  pinMode(s1, MODO_BOTON);   // BOTONES CON RESISTENCIA INTERNA (SIN LAS DE 1k EXTERNAS)
  pinMode(s2, MODO_BOTON);
  pinMode(s3, MODO_BOTON);
}

void leerBotones() {
  static bool s2Antes = false;
  static bool s3Antes = false;
  static bool soltado = false;              // EL BOTON ON/OFF SOLO CUENTA DESPUES DE HABERLO SOLTADO UNA VEZ
  static unsigned long inicioPulsado = 0;

  bool b1 = (digitalRead(s1) == PRESIONADO);
  bool b2 = (digitalRead(s2) == PRESIONADO);
  bool b3 = (digitalRead(s3) == PRESIONADO);

  // BOTON ON/OFF: MANTENERLO 1 SEGUNDO APAGA
  if (!b1) {
    soltado = true;
    inicioPulsado = 0;
  } else if (soltado) {
    if (inicioPulsado == 0) inicioPulsado = millis();
    if (millis() - inicioPulsado >= 1000) dormir();
  }

  // BOTON 2: TODAS LAS ZONAS A TEMP_BOTON2
  if (b2 && !s2Antes) {
    ponerTodas(TEMP_BOTON2);
    Serial.println("BOTON 2: todas las zonas a " + String(TEMP_BOTON2));
  }
  s2Antes = b2;

  // BOTON 3: TODAS LAS ZONAS A TEMP_BOTON3
  if (b3 && !s3Antes) {
    ponerTodas(TEMP_BOTON3);
    Serial.println("BOTON 3: todas las zonas a " + String(TEMP_BOTON3));
  }
  s3Antes = b3;
}
