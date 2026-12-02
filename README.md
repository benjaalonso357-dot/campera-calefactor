# campera-calefactor

Campera (chaqueta) térmica con 4 zonas calefactables controladas por un ESP32.

## Zonas

| Zona | Sensor LM35 | Calefactor (MOSFET) | Temperatura |
|------|-------------|---------------------|-------------|
| 1 | Brazo derecho (GPIO0) | GPIO8 | ajustable |
| 2 | Brazo izquierdo (GPIO1) | GPIO20 | ajustable |
| 3 | Pecho (GPIO3) | GPIO10 | ajustable |
| 4 | Espalda (GPIO4) | GPIO21 | ajustable |

## Controles

- **Botón ON/OFF (GPIO5)**: mantener 1 segundo = apagar (sueño profundo). Se despierta con el mismo botón.
- **Botón 2 (GPIO6)**: pone las 4 zonas a 39 °C.
- **Botón 3 (GPIO7)**: pone las 4 zonas a 45 °C.

Por Bluetooth (BLE, nombre `ESP32_Temp`) o por el monitor serie:

- `?` → muestra el estado de las 4 zonas.
- `S1=30` → cambia la temperatura deseada de la zona 1 a 30 °C (rango 20 a 50 °C).

Las temperaturas deseadas se guardan en EEPROM.

## Estructura del código

El firmware está dividido en módulos (el IDE de Arduino compila todos los `.cpp`
que están en la misma carpeta del `.ino`):

| Archivo | Responsabilidad |
|---------|-----------------|
| `campera-calefactor.ino` | Solo `setup()` y `loop()`: arranque y orquestación. |
| `configuracion.h` | Pines, límites, UUIDs, nombre BLE y constantes. |
| `estado.h` / `estado.cpp` | Estado compartido (`medida[]`, `deseada[]`, `celularConectado`) y helpers. |
| `sensores.h` / `sensores.cpp` | Lectura y promedio de los 4 LM35. |
| `calefactores.h` / `calefactores.cpp` | Lógica de encendido y control de los MOSFET. |
| `botones.h` / `botones.cpp` | Lectura de los 3 botones y antirrebote. |
| `comandos.h` / `comandos.cpp` | Comandos (`?`, `S1=30`), monitor serie y estado por consola. |
| `bluetooth.h` / `bluetooth.cpp` | Servidor BLE, notificaciones y recepción de comandos. |
| `memoria.h` / `memoria.cpp` | Carga y guardado de temperaturas en EEPROM. |
| `energia.h` / `energia.cpp` | Sueño profundo y liberación de pines al despertar. |

> El archivo original de una sola pieza queda como respaldo en
> `C:\Users\Estudiante\ESP32_Temp\ESP32_Temp.ino`.

## Placa

ESP32 Dev Module. El GPIO2 está dañado: no conectar nada ahí. El GPIO9 ya no se usa.
