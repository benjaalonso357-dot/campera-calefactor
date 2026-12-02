# 🔥 campera-calefactor

Campera (chaqueta) térmica con **4 zonas calefactables independientes**, controlada
por un ESP32. Cada zona mide su temperatura con un **LM35**, la compara con la
temperatura deseada y enciende su **MOSFET** solo si hace falta.

- 🔵 Se controla por **botones**, **Bluetooth (BLE)** o **monitor serie**.
- 💾 Guarda las temperaturas en **EEPROM**.
- 😴 Entra en **sueño profundo** para ahorrar batería.

---

## 📚 Documentación

| Documento | Qué vas a encontrar |
|-----------|---------------------|
| [01 · Arquitectura](docs/01-arquitectura.md) | Cómo está organizado el firmware, módulos y quién llama a quién |
| [02 · Diagramas de flujo](docs/02-flujos.md) | Arranque, loop, control térmico, comandos, BLE, sueño y EEPROM paso a paso |
| [03 · Hardware](docs/03-hardware.md) | Pinout, conexiones, alimentación y advertencias por pin |
| [04 · Uso y protocolo](docs/04-uso-y-protocolo.md) | Botones, comandos, app BLE y formato de las notificaciones |
| [05 · Mantenimiento y mejoras](docs/05-mantenimiento-y-mejoras.md) | Problemas frecuentes, pruebas y mejoras sugeridas |

---

## ⚡ Inicio rápido

1. Abre `campera-calefactor.ino` en el Arduino IDE.
2. Elige tu placa y puerto, y sube el sketch.
3. Abre el **Monitor Serie a 115200** con **"Nueva línea"**.
4. Escribe `?` para ver el estado y `S1=30` para poner la zona 1 a 30 °C.

```text
BLE listo. Escribe ? para ver el estado, o S1=30 para cambiar una zona.
Memoria: t1=20 t2=20 t3=20 t4=20
----- ESTADO -----
Z1 BRAZO DER medida 24.1 deseada 30.0  CALENTANDO
...
```

---

## 🧥 Zonas

| Zona | Sensor LM35 | Calefactor (MOSFET) | Temperatura |
|------|-------------|---------------------|-------------|
| 1 | Brazo derecho (GPIO0) | GPIO8 | ajustable 20–50 °C |
| 2 | Brazo izquierdo (GPIO1) | GPIO20 | ajustable 20–50 °C |
| 3 | Pecho (GPIO3) | GPIO10 | ajustable 20–50 °C |
| 4 | Espalda (GPIO4) | GPIO21 | ajustable 20–50 °C |

---

## 🎛️ Controles

| Control | Acción |
|---------|--------|
| Botón ON/OFF (GPIO5) | Mantener **1 s** = apagar (sueño profundo). Un toque lo despierta |
| Botón 2 (GPIO6) | Todas las zonas a **39 °C** |
| Botón 3 (GPIO7) | Todas las zonas a **45 °C** |
| BLE `ESP32_Temp` | Comandos `?`, `S1=30`, ... |
| Monitor serie | Los mismos comandos |

Formato de comando: `S<zona>=<temperatura>` → `S3=35`.

Las temperaturas deseadas se guardan en EEPROM y se recuperan al encender.

---

## 🧩 Estructura del código

El IDE de Arduino compila todos los `.cpp` que están en la carpeta del `.ino`:

| Archivo | Responsabilidad |
|---------|-----------------|
| `campera-calefactor.ino` | Solo `setup()` y `loop()`: arranque y orquestación |
| `configuracion.h` | Pines, límites, UUIDs, nombre BLE y constantes |
| `estado.h` / `estado.cpp` | Estado compartido (`medida[]`, `deseada[]`, `celularConectado`) |
| `sensores.h` / `sensores.cpp` | Lectura y promedio de los 4 LM35 |
| `calefactores.h` / `calefactores.cpp` | Lógica de encendido y control de los MOSFET |
| `botones.h` / `botones.cpp` | Lectura de los 3 botones y antirrebote |
| `comandos.h` / `comandos.cpp` | Comandos (`?`, `S1=30`), monitor serie y estado por consola |
| `bluetooth.h` / `bluetooth.cpp` | Servidor BLE, notificaciones y recepción de comandos |
| `memoria.h` / `memoria.cpp` | Carga y guardado de temperaturas en EEPROM |
| `energia.h` / `energia.cpp` | Sueño profundo y liberación de pines al despertar |

```text
campera-calefactor/
├── campera-calefactor.ino
├── configuracion.h
├── estado.h / estado.cpp
├── sensores.h / sensores.cpp
├── calefactores.h / calefactores.cpp
├── botones.h / botones.cpp
├── comandos.h / comandos.cpp
├── bluetooth.h / bluetooth.cpp
├── memoria.h / memoria.cpp
├── energia.h / energia.cpp
└── docs/
    ├── 01-arquitectura.md
    ├── 02-flujos.md
    ├── 03-hardware.md
    ├── 04-uso-y-protocolo.md
    └── 05-mantenimiento-y-mejoras.md
```

> El archivo original de una sola pieza quedó como respaldo en
> `C:\Users\Estudiante\ESP32_Temp\ESP32_Temp.ino`.

---

## ⚠️ Placa y pines

- **GPIO2 dañado:** no conectar nada.
- **GPIO9 ya no se usa:** no conectar nada.
- El código usa **GPIO0, 1, 3 y 4 como entradas analógicas** y **GPIO5 para
  despertar**. Eso funciona en **ESP32-S3**; en el **ESP32 clásico** los GPIO1 y
  GPIO3 son UART y el GPIO5 no puede despertar del sueño.
- Revisa [`docs/03-hardware.md`](docs/03-hardware.md) antes de cambiar cables.

---

## 🛠️ Compilar

```powershell
& "$env:LOCALAPPDATA\Programs\Arduino IDE\resources\app\lib\backend\resources\arduino-cli.exe" `
  compile --fqbn esp32:esp32:esp32 "C:\Users\Estudiante\campera-calefactor"
```

Cambia `--fqbn` según la placa (`esp32:esp32:esp32s3`, `esp32:esp32:esp32c3`, ...).
