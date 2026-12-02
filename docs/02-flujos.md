# 02 · Diagramas de flujo

> Todos los diagramas están en [Mermaid](https://mermaid.js.org/): GitHub y VS Code
> los dibujan solos. Si ves el texto en crudo, ábrelo en GitHub o instala una
> extensión de Mermaid.

Índice:

1. [Arranque (`setup`)](#1-arranque-setup)
2. [Una vuelta del `loop`](#2-una-vuelta-del-loop)
3. [Control térmico (¿calienta o no?)](#3-control-térmico-calienta-o-no)
4. [Comando `S1=30` paso a paso](#4-comando-s130-paso-a-paso)
5. [Notificaciones al celular](#5-notificaciones-al-celular)
6. [Botones y antirrebote](#6-botones-y-antirrebote)
7. [Sueño profundo y despertar](#7-sueño-profundo-y-despertar)
8. [Estado BLE](#8-estado-ble)
9. [Memoria EEPROM](#9-memoria-eeprom)
10. [Recorrido completo de un dato](#10-recorrido-completo-de-un-dato)

---

## 1. Arranque (`setup`)

Cada vez que se enciende **o se despierta del sueño profundo** (el ESP32 se
reinicia), corre esta secuencia:

```mermaid
flowchart TD
  A([Encender o despertar]) --> B["Serial.begin(115200)<br/>sin esperar a la PC"]
  B --> C["liberarPinesDeSueno()<br/>suelta los pines retenidos"]
  C --> D["analogReadResolution(12)<br/>ADC de 0 a 4095"]
  D --> E["iniciarMemoria()<br/>EEPROM.begin(32)"]
  E --> F["iniciarCalefactores()<br/>pines OUTPUT y LOW"]
  F --> G["iniciarBotones()<br/>INPUT_PULLDOWN en GPIO5, 6 y 7"]
  G --> H["delay(2000)<br/>da tiempo al monitor serie"]
  H --> I["iniciarBluetooth()<br/>anuncia ESP32_Temp"]
  I --> J["cargarTemperaturas()<br/>lee EEPROM y valida 20–50 °C"]
  J --> K([Entrar al loop])
```

**Detalle importante:** al despertar de sueño profundo el ESP32 **no continúa**
donde estaba: se reinicia y vuelve a correr `setup()` completo. Por eso la
primera tarea es `liberarPinesDeSueno()` (si no, los pines quedarían "congelados").

---

## 2. Una vuelta del `loop`

```mermaid
flowchart TD
  L([loop]) --> S["atenderSerial()<br/>¿hay comando escrito?"]
  S --> R["leerSensores()<br/>4 × 15 muestras LM35"]
  R --> C["limitarTemperaturas()<br/>recorta a 20–50 °C"]
  C --> W["guardarTemperaturas()<br/>EEPROM.write + commit"]
  W --> H["aplicarCalefaccion()<br/>prende/apaga los 4 MOSFET"]
  H --> T1{"¿pasaron 30 ms?"}
  T1 -- sí --> B1["leerBotones()<br/>y reinicia el contador"]
  T1 -- no --> T2
  B1 --> T2{"¿pasaron 3000 ms?"}
  T2 -- sí --> B2["mostrarEstado()<br/>4 líneas + botones + BLE"]
  T2 -- no --> T3
  B2 --> T3{"¿pasaron 400 ms?"}
  T3 -- sí --> B3["enviarZonaAlCelular()<br/>manda 1 de las 4 zonas"]
  T3 -- no --> L
  B3 --> L
```

Como se ve, **no hay `delay()` largo** dentro del loop: todo se agenda con
`millis()`. Eso hace que los botones se atiendan cada 30 ms aunque el estado se
imprima cada 3 s.

---

## 3. Control térmico (`calienta` o no)

Esta es la decisión más importante del proyecto. Se repite para cada zona:

```mermaid
flowchart TD
  A([aplicarCalefaccion]) --> B["i = 0"]
  B --> C{"medida[i] < 2 °C?"}
  C -- "sí (sensor desconectado / en corto)" --> OFF["digitalWrite(pin, LOW)"]
  C -- no --> D{"medida[i] > 55 °C?"}
  D -- "sí (lectura absurda)" --> OFF
  D -- no --> E{"medida[i] < deseada[i]?"}
  E -- "sí (zona fría)" --> ON["digitalWrite(pin, HIGH)"]
  E -- no --> OFF
  ON --> F["i++"]
  OFF --> F
  F --> G{"i < 4?"}
  G -- sí --> C
  G -- no --> Z([fin])
```

### ¿Por qué esos límites?

| Medida | Interpretación | Acción |
|--------|----------------|--------|
| `< 2 °C` | Sensor desconectado, cable cortado o LM35 sin alimentación | Apagar (seguro) |
| `2 a 55 °C` | Lectura normal | Comparar con la deseada |
| `> 55 °C` | Cable en corto, ruido o sensor quemado | Apagar (seguro) |

**Regla de oro:** si no se puede confiar en la medida, **nunca** se calienta.
Es mejor pasar frío que quemar la campera.

---

## 4. Comando `S1=30` paso a paso

```mermaid
flowchart TD
  A(["procesarComando(texto)"]) --> B["quitar espacios (trim)"]
  B --> C{"¿texto vacío?"}
  C -- sí --> FIN([fin])
  C -- no --> D{"¿texto == '?'?"}
  D -- sí --> E["mostrarEstado()"] --> FIN
  D -- no --> F["buscar '='"]
  F --> G{"¿hay '=' en posición ≥ 2<br/>y empieza con S o s?"}
  G -- no --> E1["ERROR: comando no reconocido"] --> FIN
  G -- sí --> H["zona = número entre S y ="]
  H --> I{"¿1 ≤ zona ≤ 4?"}
  I -- no --> E2["ERROR: zona fuera de rango"] --> FIN
  I -- sí --> J{"¿el valor es numérico?"}
  J -- no --> E3["ERROR: el valor no es un número"] --> FIN
  J -- sí --> K{"¿20 ≤ valor ≤ 50?"}
  K -- no --> E4["ERROR: valor fuera de rango"] --> FIN
  K -- sí --> M["deseada[zona - 1] = valor"]
  M --> N["OK: zona 1 deseada 30.0"] --> FIN
```

Este mismo camino se usa **desde el celular y desde el monitor serie**, porque
el BLE solo convierte los bytes en `String` y llama a `procesarComando()`.

### Ejemplos válidos

| Comando | Resultado |
|---------|-----------|
| `?` | Imprime el estado de las 4 zonas |
| `S1=30` | Zona 1 a 30 °C |
| `s4=45.5` | Zona 4 a 45.5 °C (minúscula también sirve) |
| `S2=20` | Zona 2 al mínimo |
| `S3=50` | Zona 3 al máximo |
| `S1=10` | ❌ ERROR: fuera de rango |
| `S5=30` | ❌ ERROR: zona fuera de rango |
| `hola` | ❌ ERROR: comando no reconocido |

---

## 5. Notificaciones al celular

```mermaid
sequenceDiagram
  autonumber
  participant L as loop()
  participant BL as bluetooth.cpp
  participant P as Celular

  loop cada 400 ms
    L->>BL: enviarZonaAlCelular()
    BL->>BL: arma datosZona(zona)
    Note right of BL: "Z1=24.3,35.0,1"
    BL->>P: notify()
  end
  Note over P: las 4 zonas se refrescan cada 1,6 s
```

Formato del mensaje:

```text
 Z1 = 24.3 , 35.0 , 1
 │    │      │      └── 1 = calentando, 0 = apagada
 │    │      └───────── temperatura deseada (°C)
 │    └──────────────── temperatura medida (°C)
 └───────────────────── número de zona (1 a 4)
```

Si el celular **no** está conectado, `enviarZonaAlCelular()` sale sin hacer nada
y no se pierde tiempo.

---

## 6. Botones y antirrebote

```mermaid
flowchart TD
  A([leerBotones, cada 30 ms]) --> B["leer s1, s2 y s3"]
  B --> C{"¿s1 presionado?"}
  C -- no --> D["soltado = true<br/>inicioPulsado = 0"]
  C -- sí --> E{"¿ya se había soltado<br/>al menos una vez?"}
  E -- no --> F["ignorar (evita dormir al arrancar)"]
  E -- sí --> G{"¿hace ≥ 1 s que está apretado?"}
  G -- no --> H["sigue esperando"]
  G -- sí --> I(["dormir()"])
  D --> J{"¿s2 recién apretado?"}
  F --> J
  H --> J
  J -- sí --> K["ponerTodas(39)"] --> L
  J -- no --> L{"¿s3 recién apretado?"}
  L -- sí --> M["ponerTodas(45)"] --> N
  L -- no --> N([fin])
```

`leerBotones()` se llama cada 30 ms, y eso **ya alcanza como antirrebote**:
un rebote típico dura menos de 10 ms, así que en la siguiente lectura el botón
ya está estable.

Para s2 y s3 se compara con el valor anterior (`s2Antes`, `s3Antes`): la acción
ocurre **solo en el flanco** (cuando pasa de suelto a apretado), no mientras se
mantiene apretado.

---

## 7. Sueño profundo y despertar

```mermaid
stateDiagram-v2
  [*] --> Encendido: pulsador ON/OFF o power-on
  Encendido --> Normal: setup() completo
  Normal --> Normal: loop() cada pocos ms
  Normal --> Durmiendo: ON/OFF mantenido 1 s
  Durmiendo --> Durmiendo: espera a que sueltes el botón (máx. 3 s)
  Durmiendo --> ApagadoProfundo: esp_deep_sleep_start()
  ApagadoProfundo --> Encendido: GPIO5 en HIGH
  ApagadoProfundo --> ApagadoProfundo: consume muy poca batería
```

Lo que hace `dormir()` antes de apagarse:

1. Imprime el aviso por el monitor serie.
2. Apaga los 4 calefactores.
3. **Retiene** (hold) los pines de los MOSFET en LOW durante el sueño.
4. Configura el GPIO5 con resistencia interna a GND y lo retiene también.
5. Espera hasta 3 s a que sueltes el botón (si no, despertaría al instante).
6. Habilita el despertar por GPIO5 en nivel HIGH.
7. Vacía el buffer serie y llama a `esp_deep_sleep_start()`.

Al despertar, el ESP32 **reinicia** el programa, y `setup()` libera los pines
con `liberarPinesDeSueno()`.

---

## 8. Estado BLE

```mermaid
stateDiagram-v2
  [*] --> Anunciando: iniciarBluetooth()
  Anunciando --> Conectado: onConnect()
  Conectado --> Conectado: onWrite() -> procesarComando()
  Conectado --> Anunciando: onDisconnect() + startAdvertising()
  Anunciando --> Anunciando: esperando celular
```

- `onConnect` pone `celularConectado = true` → empiezan las notificaciones.
- `onDisconnect` lo pone en `false` y **vuelve a anunciarse** para que el
  celular pueda reconectarse sin reiniciar el ESP32.
- `onWrite` recibe texto ASCII y lo pasa a `procesarComando()`.

---

## 9. Memoria EEPROM

### Al arrancar (lectura)

```mermaid
flowchart TD
  A([cargarTemperaturas]) --> B["i = 0"]
  B --> C["valor = EEPROM.read(i + 1)"]
  C --> D{"¿20 ≤ valor ≤ 50?"}
  D -- sí --> E["deseada[i] = valor"]
  D -- no --> F["deseada[i] = TEMPMIN (20)"]
  F --> G["aviso por el monitor serie"]
  E --> H["i++"]
  G --> H
  H --> I{"¿i < 4?"}
  I -- sí --> C
  I -- no --> J["imprime t1..t4"] --> K([fin])
```

### En cada loop (escritura)

```mermaid
flowchart LR
  A([guardarTemperaturas]) --> B["i = 0"]
  B --> C["EEPROM.write(i + 1, int(deseada[i]))"]
  C --> D{"¿i < 3?"}
  D -- sí --> C
  D -- no --> E["EEPROM.commit()"]
```

Mapa de memoria usado:

| Dirección | Contenido | Ejemplo |
|-----------|-----------|---------|
| 0 | sin uso | — |
| 1 | zona 1 (brazo derecho) | 35 |
| 2 | zona 2 (brazo izquierdo) | 35 |
| 3 | zona 3 (pecho) | 39 |
| 4 | zona 4 (espalda) | 45 |
| 5–31 | libres | — |

> Solo se guarda la parte entera (un byte por zona). Con 35.7 °C se guarda 35.
> Ver [`05-mantenimiento-y-mejoras.md`](05-mantenimiento-y-mejoras.md).

---

## 10. Recorrido completo de un dato

### Del celular al calefactor

```mermaid
sequenceDiagram
  autonumber
  participant P as Celular
  participant BL as bluetooth.cpp
  participant CM as comandos.cpp
  participant ES as estado.cpp
  participant CA as calefactores.cpp
  participant M as MOSFET

  P->>BL: escribe "S1=30"
  BL->>BL: bytes -> String
  BL->>CM: procesarComando("S1=30")
  CM->>CM: valida zona y valor
  CM->>ES: deseada[0] = 30
  CM-->>BL: OK (monitor serie)
  Note over CA: en la siguiente vuelta del loop
  CA->>ES: lee medida[0] y deseada[0]
  alt medida < 30 y medida válida
    CA->>M: HIGH (calienta)
  else medida ≥ 30 o medida inválida
    CA->>M: LOW (apagado)
  end
```

### Del sensor al celular

```mermaid
sequenceDiagram
  autonumber
  participant LM as LM35
  participant SE as sensores.cpp
  participant ES as estado.cpp
  participant CA as calefactores.cpp
  participant BL as bluetooth.cpp
  participant P as Celular

  LM->>SE: tensión analógica (10 mV/°C)
  SE->>SE: 15 muestras -> promedio -> /10
  SE->>ES: medida[i] = °C
  ES->>CA: medida + deseada
  CA->>CA: calienta()
  Note over BL: cada 400 ms, una zona
  BL->>ES: lee medida[i] y deseada[i]
  BL->>P: "Zi=medida,deseada,calienta"
```

### Del botón al estado

```mermaid
sequenceDiagram
  autonumber
  participant U as Usuario
  participant B as botones.cpp
  participant ES as estado.cpp
  participant CA as calefactores.cpp

  U->>B: mantiene botón 2 (GPIO6)
  B->>B: detecta flanco
  B->>ES: ponerTodas(39)
  Note over ES: deseada[0..3] = 39
  ES->>CA: 39 °C para las 4 zonas
  U->>B: mantiene ON/OFF (GPIO5) 1 s
  B->>B: dormir()
```
