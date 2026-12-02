#include "comandos.h"
#include "estado.h"
#include "calefactores.h"

// ESCRIBE UNA LINEA DE ZONA Y MARCA LOS ERRORES
static void lineaZona(String nombre, float medidaZona, float deseadaZona) {
  String estado = "  apagada";
  if (medidaZona < 2) estado = "  <<< ERROR: SENSOR DESCONECTADO O EN CORTO (zona apagada)";
  else if (medidaZona > 55) estado = "  <<< ERROR: LECTURA MUY ALTA (zona apagada)";
  else if (calienta(medidaZona, deseadaZona)) estado = "  CALENTANDO";
  Serial.println(nombre + " medida " + String(medidaZona, 1) + " deseada " + String(deseadaZona, 1) + estado);
}

void mostrarEstado() {
  static const char *nombres[NUM_ZONAS] = {"Z1 BRAZO DER", "Z2 BRAZO IZQ", "Z3 PECHO    ", "Z4 ESPALDA  "};
  Serial.println("----- ESTADO -----");
  for (int i = 0; i < NUM_ZONAS; i++) {
    lineaZona(nombres[i], medida[i], deseada[i]);
  }
  Serial.println(String("BOTONES presionados: ON/OFF ") + (digitalRead(s1) == PRESIONADO ? "SI" : "NO") + " | TEMP1 " + (digitalRead(s2) == PRESIONADO ? "SI" : "NO") + " | TEMP2 " + (digitalRead(s3) == PRESIONADO ? "SI" : "NO"));
  Serial.println(celularConectado ? "CELULAR: conectado" : "CELULAR: no conectado");
}

void procesarComando(String orden) {
  orden.trim();
  if (orden.length() == 0) return;

  if (orden == "?") {
    mostrarEstado();
    return;
  }

  int igual = orden.indexOf('=');
  if (igual < 2 || (orden[0] != 'S' && orden[0] != 's')) {
    Serial.println("ERROR: comando no reconocido -> " + orden);
    return;
  }

  int zona = orden.substring(1, igual).toInt();
  String textoValor = orden.substring(igual + 1);
  textoValor.trim();
  float valor = textoValor.toFloat();

  if (zona < 1 || zona > NUM_ZONAS) {
    Serial.println("ERROR: zona fuera de rango (1 a " + String(NUM_ZONAS) + ") -> " + String(zona));
    return;
  }
  if (textoValor.length() == 0 || (valor == 0 && textoValor[0] != '0')) {
    Serial.println("ERROR: el valor no es un numero -> " + textoValor);
    return;
  }
  if (valor < TEMPMIN || valor > TEMPMAX) {
    Serial.println("ERROR: valor fuera de rango (" + String(TEMPMIN) + " a " + String(TEMPMAX) + ") -> " + String(valor, 1));
    return;
  }

  deseada[zona - 1] = valor;
  Serial.println("OK: zona " + String(zona) + " deseada " + String(valor, 1));
}

void atenderSerial() {
  if (Serial.available()) {
    String linea = Serial.readStringUntil('\n');
    Serial.println("Serie recibido: " + linea);
    procesarComando(linea);
  }
}

String datosZona(int zona) {
  int i = zona - 1;
  int h = calienta(medida[i], deseada[i]) ? 1 : 0;
  return "Z" + String(zona) + "=" + String(medida[i], 1) + "," + String(deseada[i], 1) + "," + String(h);
}
