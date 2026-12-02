#include "energia.h"
#include "configuracion.h"
#include "calefactores.h"

#include "esp_sleep.h"
#include "driver/gpio.h"

void liberarPinesDeSueno() {
  gpio_deep_sleep_hold_dis();   // LIBERA LOS PINES SI VIENE DE SUENO PROFUNDO
  gpio_hold_dis((gpio_num_t)brder);
  gpio_hold_dis((gpio_num_t)brizq);
  gpio_hold_dis((gpio_num_t)pecho);
  gpio_hold_dis((gpio_num_t)espalda);
  gpio_hold_dis((gpio_num_t)s1);
}

void dormir() {
  Serial.println("BOTON ON/OFF 1 SEGUNDO: APAGANDO (SUENO PROFUNDO). PRESIONA ON/OFF PARA ENCENDER");
  apagarCalefactores();

  gpio_hold_en((gpio_num_t)brder);     // MANTIENE LAS SALIDAS EN LOW DURANTE EL SUENO
  gpio_hold_en((gpio_num_t)brizq);
  gpio_hold_en((gpio_num_t)pecho);
  gpio_hold_en((gpio_num_t)espalda);

  // MANTIENE LA RESISTENCIA INTERNA DEL BOTON ON/OFF DURANTE EL SUENO (SI NO, EL PIN QUEDARIA FLOTANDO)
  gpio_pulldown_en((gpio_num_t)s1);
  gpio_pullup_dis((gpio_num_t)s1);
  gpio_hold_en((gpio_num_t)s1);
  gpio_deep_sleep_hold_en();

  // ESPERA A QUE SUELTES EL BOTON (SI NO, DESPERTARIA AL INSTANTE)
  unsigned long inicio = millis();
  while (digitalRead(s1) == PRESIONADO && millis() - inicio < 3000) {
    delay(10);
  }

  esp_sleep_enable_ext1_wakeup_io(1ULL << s1, NIVEL_DESPERTAR);   // EXT1: solo pines RTC (en S3, GPIO5 lo es)
  Serial.flush();
  esp_deep_sleep_start();
}
