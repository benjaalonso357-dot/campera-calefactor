# 05 · Mantenimiento, problemas y mejoras

> Lo que conviene saber para mantener el proyecto y qué se puede mejorar sin
> romper nada.

---

## 1. Compilar y subir

### En el Arduino IDE

1. Abre `campera-calefactor/campera-calefactor.ino`.
2. *Herramientas → Placa*: elige tu placa (por ejemplo **ESP32S3 Dev Module**).
3. *Herramientas → Puerto*: elige el puerto del ESP32.
4. Verifica y sube.

### Por consola (opcional)

```powershell
& "$env:LOCALAPPDATA\Programs\Arduino IDE\resources\app\lib\backend\resources\arduino-cli.exe" `
  compile --fqbn esp32:esp32:esp32 "C:\Users\Estudiante\campera-calefactor"
```

Cambia el `--fqbn` según tu placa (`esp32:esp32:esp32s3`, `esp32:esp32:esp32c3`, ...).

> **Nota sobre el core 4.0.0-alpha1** (el que está instalado en esta PC):
> - `Serial.setTxTimeoutMs(0)` ya no existe y se quitó.
> - `esp_deep_sleep_enable_gpio_wakeup` se reemplazó por
>   `esp_sleep_enable_ext1_wakeup_io(...)`, que es la API actual de EXT1.

---

## 2. Problemas frecuentes

| Síntoma | Causa probable | Qué revisar |
|---------|----------------|-------------|
| No aparece `ESP32_Temp` en el celular | BLE no arrancó o el celular ya está conectado a otro equipo | Reinicia el ESP32; olvida el dispositivo en el celular y vuelve a escanear |
| `Z2` o `Z3` marcan 0.0 | El GPIO no tiene ADC en tu placa (típico en ESP32 clásico: GPIO1/3 son UART) | Usa una placa S3 o mueve esos sensores a pines ADC |
| Una zona nunca calienta | Medida `< 2` o `> 55` | Revisa cable, GND y alimentación del LM35 |
| Una zona calienta siempre | Medida válida pero menor a la deseada | Mira la lectura real con `?`; si es baja de verdad, es normal |
| El botón ON/OFF no despierta | GPIO5 no es RTC en tu placa | Usa un pin RTC (32, 33...) o una placa S3 |
| Al dormir queda un calefactor prendido | El pin no soporta `gpio_hold` o el MOSFET tiene pull-up | Revisa el módulo MOSFET |
| Monitor serie con basura | Estás usando GPIO1/3 como analógicos en ESP32 clásico | Cambia de placa o de pines |
| No arranca al conectar | GPIO0 en LOW por el LM35 (pin de arranque) | Desconecta el sensor de GPIO0 y prueba |
| La temperatura guardada queda entera | La EEPROM guarda 1 byte por zona | Ver sección 4 |
| Se reinicia solo | Consumo de los calefactores o fuente insuficiente | Fuente/cables más gruesos; separar la alimentación |

---

## 3. Limpieza y mantenimiento del código

- **`configuracion.h` es el único lugar** donde deberían cambiarse pines,
  límites y UUIDs. Si tocas un pin, cámbialo ahí y en ningún otro archivo.
- Los arreglos `medida[]` y `deseada[]` van de **0 a 3**; la zona visible va de
  **1 a 4**. La conversión es siempre `zona - 1`.
- Si agregas una zona:
  1. Sube `NUM_ZONAS` en `configuracion.h`.
  2. Agrega el pin del sensor y del MOSFET.
  3. Agrega los pines a `pinesSensor[]` y `pinesCalefactor[]` (mismo orden).
  4. Agrega el nombre en `nombres[]` de `comandos.cpp`.
  5. Nada más: el resto del código ya recorre `NUM_ZONAS`.

---

## 4. Limitaciones conocidas (y cómo mejorarlas)

### 4.1 La EEPROM guarda solo grados enteros

`EEPROM.write()` escribe **un byte**. Un `float` de 35.7 se convierte a 35.

**Mejora:** guardar la estructura completa con `EEPROM.put()` y una marca de
versión:

```cpp
struct Datos {
  uint16_t version;        // por ejemplo 1
  float deseada[NUM_ZONAS];
};
Datos datos;

void cargarTemperaturas() {
  EEPROM.get(0, datos);
  if (datos.version != 1) {                 // memoria vacía o de otra versión
    ponerTodas(TEMPMIN);
    return;
  }
  for (int i = 0; i < NUM_ZONAS; i++) {
    deseada[i] = constrain(datos.deseada[i], TEMPMIN, TEMPMAX);
  }
}

void guardarTemperaturas() {
  datos.version = 1;
  for (int i = 0; i < NUM_ZONAS; i++) datos.deseada[i] = deseada[i];
  EEPROM.put(0, datos);
  EEPROM.commit();
}
```

### 4.2 Se escribe la EEPROM en cada vuelta del `loop`

Aunque la librería evita escribir si nada cambió, lo ideal es guardar **solo
cuando cambia** una temperatura o cada 30 segundos:

```cpp
static float ultimoGuardado[NUM_ZONAS] = {0};
bool cambio = false;
for (int i = 0; i < NUM_ZONAS; i++) {
  if (deseada[i] != ultimoGuardado[i]) { cambio = true; ultimoGuardado[i] = deseada[i]; }
}
if (cambio) guardarTemperaturas();
```

### 4.3 Sin histéresis

El calefactor se prende y apaga justo en el valor deseado. Si la medida
oscurece ±0.1 °C, el MOSFET conmuta muchas veces.

**Mejora:** encender 0.5 °C abajo y apagar 0.5 °C arriba:

```cpp
bool calienta(float medidaZona, float deseadaZona) {
  if (medidaZona < 2 || medidaZona > 55) return false;
  return medidaZona < deseadaZona - 0.5f;   // histéresis
}
```

(Con esto la zona se apaga al llegar a la deseada, no antes.)

### 4.4 El despertar depende de la placa

`ext1` solo acepta pines RTC. En el ESP32 clásico el GPIO5 no lo es, así que el
botón no despierta. Opciones:

- Cambiar el botón a **GPIO33** (RTC en el clásico).
- Usar una placa **ESP32-S3** (GPIO5 sí es RTC).
- Agregar también un despertar por temporizador:

```cpp
esp_sleep_enable_timer_wakeup(30ULL * 60 * 1000000);  // 30 min
```

### 4.5 Los sensores se leen de forma bloqueante

`leerLM35()` hace 15 lecturas con `delayMicroseconds(200)` por sensor: unos
3 ms por zona, 12 ms por vuelta. No es grave, pero si algún día agregas más
tareas, conviene leer un sensor por vuelta.

### 4.6 Sin watchdog ni recuperación

Si algo se cuelga, el equipo se queda colgado. Se puede activar el watchdog:

```cpp
#include "esp_task_wdt.h"
esp_task_wdt_init(10, true);   // 10 s
esp_task_wdt_add(NULL);
// y dentro del loop: esp_task_wdt_reset();
```

---

## 5. Checklist de pruebas antes de usar la campera

- [ ] El monitor serie muestra `BLE listo` a 115200.
- [ ] `?` imprime las 4 zonas con medidas entre 2 y 55 °C.
- [ ] Al tocar el LM35 con los dedos, la medida sube.
- [ ] `S1=30` responde `OK: zona 1 deseada 30.0`.
- [ ] `S1=10` responde error de rango (no cambia nada).
- [ ] Con una zona fría, el MOSFET de esa zona recibe HIGH.
- [ ] Con la zona caliente, el MOSFET vuelve a LOW.
- [ ] Botón 2 pone las 4 en 39; botón 3 en 45.
- [ ] El celular ve `ESP32_Temp` y recibe notificaciones `Z1=...`.
- [ ] Mantener ON/OFF 1 s apaga los calefactores y duerme.
- [ ] Presionar ON/OFF despierta (en una placa compatible).
- [ ] Al reiniciar, las temperaturas deseadas se mantienen.
- [ ] Desconectar un LM35 apaga esa zona y muestra el error.

---

## 6. Ideas para seguir mejorando

1. **App propia** en vez de una app BLE genérica (Flutter, MIT App Inventor...).
2. **Modo automático por hora**: perfiles de temperatura para mañana/tarde/noche.
3. **Batería**: medir el voltaje con un divisor y avisar por BLE.
4. **Registro**: guardar el historial de temperaturas en una SD o en el celular.
5. **Seguridad térmica independiente**: un termostato de hardware que corte la
   alimentación si se pasa de 60 °C, sin depender del firmware.
6. **Notificaciones al celular cuando termina de calentar** (hoy solo se ven
   los valores).
