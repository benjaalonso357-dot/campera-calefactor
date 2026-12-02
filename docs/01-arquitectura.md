# 01 · Arquitectura del firmware

> Documentación didáctica de **campera-calefactor**.
> Para los diagramas de flujo paso a paso, ver [`02-flujos.md`](02-flujos.md).

---

## 1. ¿Qué hace el sistema?

La campera tiene **4 zonas** que se calientan por separado. Cada zona tiene:

1. Un **sensor LM35** que mide la temperatura real.
2. Un **calefactor** encendido por un **MOSFET**.
3. Una **temperatura deseada** que se puede cambiar por botones, Bluetooth o monitor serie.

El ESP32 lee los 4 sensores, compara cada medida con su temperatura deseada y
prende el calefactor **solo si la zona está fría**. Es un control de lazo cerrado
muy simple: *medir → comparar → actuar → repetir*.

Además:

- Guarda las temperaturas deseadas en **EEPROM** para no perderlas al apagar.
- Se comunica con el celular por **BLE**.
- Entra en **sueño profundo** cuando se mantiene el botón ON/OFF.

---

## 2. Mapa general del sistema

```mermaid
flowchart TD

subgraph group_control["Controles del usuario"]
  node_buttons["Botones<br/>[botones.cpp]"]
  node_commands["Comandos<br/>[comandos.cpp]"]
  node_ble["BLE<br/>[bluetooth.cpp]"]
end

subgraph group_thermal["Control térmico"]
  node_sensors["Sensores LM35<br/>[sensores.cpp]"]
  node_heaters["Calefactores<br/>[calefactores.cpp]"]
end

subgraph group_state["Estado y persistencia"]
  node_state["Estado de zonas<br/>[estado.cpp]"]
  node_memory["Memoria EEPROM<br/>[memoria.cpp]"]
end

subgraph group_platform["Plataforma del firmware"]
  node_sketch["Setup y loop<br/>[campera-calefactor.ino]"]
  node_config["Pines y límites<br/>[configuracion.h]"]
  node_power["Sueño y despertar<br/>[energia.cpp]"]
end

node_user(("Usuario de la campera"))
node_phone(("Celular por BLE"))
node_serial(("Monitor serie"))
node_buttons_hw(("Botones físicos"))
node_lm35(("4 sensores LM35"))
node_mosfets(("MOSFET de calefactores"))
node_eeprom[("EEPROM")]

node_user -->|"presiona"| node_buttons_hw
node_buttons_hw -.->|"se leen"| node_buttons
node_buttons -->|"1 s = dormir"| node_power
node_buttons -.->|"fija temperaturas"| node_state
node_phone -->|"envía comandos"| node_ble
node_ble -->|"los despacha"| node_commands
node_ble -->|"notifica zonas"| node_phone
node_serial -->|"envía comandos"| node_commands
node_commands -->|"fija temperaturas"| node_state
node_commands -->|"consulta si calienta"| node_heaters
node_commands -->|"imprime estado"| node_serial
node_lm35 -->|"entrega lecturas"| node_sensors
node_sensors -.->|"actualiza medidas"| node_state
node_state -->|"entrega temperaturas"| node_heaters
node_heaters -->|"prende/apaga"| node_mosfets
node_state -->|"entrega deseadas"| node_memory
node_memory -->|"lee y escribe"| node_eeprom
node_sketch -.->|"orquesta"| node_sensors
node_sketch -.->|"orquesta"| node_heaters
node_sketch -.->|"orquesta"| node_buttons
node_sketch -.->|"orquesta"| node_ble
node_sketch -.->|"orquesta"| node_commands
node_sketch -.->|"orquesta"| node_memory
node_sketch -.->|"orquesta"| node_power
node_config -.->|"configura pines"| node_buttons
node_config -.->|"configura pines"| node_sensors
node_config -.->|"configura pines"| node_heaters
node_config -.->|"límites 20–50 °C"| node_commands

classDef toneNeutral fill:#f8fafc,stroke:#334155,stroke-width:1.5px,color:#0f172a
classDef toneBlue fill:#dbeafe,stroke:#2563eb,stroke-width:1.5px,color:#172554
classDef toneAmber fill:#fef3c7,stroke:#d97706,stroke-width:1.5px,color:#78350f
classDef toneMint fill:#dcfce7,stroke:#16a34a,stroke-width:1.5px,color:#14532d
classDef toneRose fill:#ffe4e6,stroke:#e11d48,stroke-width:1.5px,color:#881337
classDef toneIndigo fill:#e0e7ff,stroke:#4f46e5,stroke-width:1.5px,color:#312e81

class node_buttons,node_commands,node_ble,node_user toneBlue
class node_sensors,node_heaters,node_eeprom toneAmber
class node_state,node_memory toneMint
class node_sketch,node_config,node_power toneRose
class node_phone,node_serial,node_buttons_hw,node_lm35,node_mosfets toneIndigo
```

> Diagrama inspirado en la versión generada con [gitdiagram.com](https://gitdiagram.com)
> para este repositorio.

---

## 3. Las 4 capas del firmware

```mermaid
flowchart TB
  subgraph L4["4. Punto de entrada"]
    INO["campera-calefactor.ino<br/>setup() + loop()"]
  end
  subgraph L3["3. Funciones de alto nivel"]
    BTN["botones"]
    CMD["comandos"]
    BLE["bluetooth"]
    PWR["energia"]
  end
  subgraph L2["2. Dominio térmico"]
    SEN["sensores"]
    CAL["calefactores"]
    MEM["memoria"]
  end
  subgraph L1["1. Estado y configuración"]
    EST["estado"]
    CFG["configuracion.h"]
  end

  INO --> BTN
  INO --> CMD
  INO --> BLE
  INO --> PWR
  INO --> SEN
  INO --> CAL
  INO --> MEM
  BTN --> EST
  BTN --> PWR
  CMD --> EST
  CMD --> CAL
  BLE --> EST
  BLE --> CMD
  SEN --> EST
  CAL --> EST
  MEM --> EST
  EST --> CFG
```

La idea es la misma que en una casa:

- **Piso 1 (estado + config):** los cimientos. Todos pueden mirarlos, pero solo
  unos pocos los modifican.
- **Piso 2 (dominio):** los oficios. Leer sensores, controlar calefactores,
  guardar en memoria.
- **Piso 3 (interfaz):** cómo el usuario habla con el sistema (botones, BLE,
  serie, dormir).
- **Piso 4 (`.ino`):** el director de orquesta. No hace el trabajo, solo indica
  quién lo hace y cuándo.

---

## 4. Módulo por módulo

| Módulo | Archivo(s) | Qué hace | Qué **no** hace |
|--------|-----------|----------|-----------------|
| Configuración | `configuracion.h` | Pines, límites (20–50 °C), UUIDs, nombre BLE | No tiene código ejecutable |
| Estado | `estado.h/.cpp` | Guarda `medida[]`, `deseada[]` y `celularConectado` | No lee ni escribe hardware |
| Sensores | `sensores.h/.cpp` | Promedia 15 lecturas de cada LM35 | No decide si calentar |
| Calefactores | `calefactores.h/.cpp` | Decide `calienta()` y prende/apaga MOSFET | No guarda nada |
| Botones | `botones.h/.cpp` | Detecta pulsaciones y antirrebote | No cambia el hardware directamente |
| Comandos | `comandos.h/.cpp` | Interpreta `?`, `S1=30`, imprime estado | No habla BLE (solo lo llaman) |
| Bluetooth | `bluetooth.h/.cpp` | Servidor BLE, callbacks y notificaciones | No decide temperaturas |
| Memoria | `memoria.h/.cpp` | Lee/escribe EEPROM | No controla calefactores |
| Energía | `energia.h/.cpp` | Sueño profundo y liberación de pines | No lee sensores |
| Sketch | `campera-calefactor.ino` | `setup()` y `loop()`: ordena todo | No contiene lógica de negocio |

---

## 5. Quién incluye a quién

Las flechas significan **"incluye / llama a"**:

```mermaid
flowchart LR
  sketch["campera-calefactor.ino"]
  botones["botones.cpp"]
  comandos["comandos.cpp"]
  bluetooth["bluetooth.cpp"]
  sensores["sensores.cpp"]
  calefactores["calefactores.cpp"]
  memoria["memoria.cpp"]
  energia["energia.cpp"]
  estado["estado"]
  config["configuracion.h"]

  sketch --> botones
  sketch --> comandos
  sketch --> bluetooth
  sketch --> sensores
  sketch --> calefactores
  sketch --> memoria
  sketch --> energia
  sketch --> estado

  botones --> estado
  botones --> energia
  comandos --> estado
  comandos --> calefactores
  bluetooth --> estado
  bluetooth --> comandos
  sensores --> estado
  calefactores --> estado
  memoria --> estado
  energia --> calefactores

  botones -.-> config
  comandos -.-> config
  bluetooth -.-> config
  sensores -.-> config
  calefactores -.-> config
  memoria -.-> config
  energia -.-> config
```

**Regla:** ningún módulo "de arriba" (botones, BLE) habla directo con el
hardware de otro. Todo pasa por `estado` o por la función pública del módulo.
Eso evita el clásico problema de "cambié una variable en un lado y se rompió
otra cosa en el otro".

---

## 6. El estado compartido

Todo el sistema gira alrededor de dos arreglos y una bandera:

| Variable | Tipo | Rango válido | La escribe | La lee |
|----------|------|--------------|------------|--------|
| `medida[4]` | `float` | 2 a 55 °C (fuera = error) | `sensores.cpp` | `calefactores`, `comandos` |
| `deseada[4]` | `float` | 20 a 50 °C | `comandos`, `botones`, `memoria` | `calefactores`, `comandos`, `memoria`, `bluetooth` |
| `celularConectado` | `volatile bool` | `true` / `false` | callbacks de `bluetooth.cpp` | `bluetooth.cpp` |

Índices: la zona **1** usa el índice **0**, la zona **4** usa el índice **3**.
Por eso en el código aparece `deseada[zona - 1]`.

`pCaracteristica` es `static` dentro de `bluetooth.cpp`: nadie fuera de ese
archivo puede tocarlo. Es una forma sencilla de encapsular.

---

## 7. Una vuelta del `loop()` en palabras

```text
1. ¿Hay algo escrito en el monitor serie?  -> se procesa como comando
2. Leer los 4 LM35 (15 muestras cada uno)
3. Recortar las deseadas al rango 20–50 °C
4. Guardar las deseadas en EEPROM
5. Prender/apagar cada MOSFET según su zona
6. Si pasaron 30 ms   -> revisar botones
7. Si pasaron 3000 ms -> imprimir estado en el monitor serie
8. Si pasaron 400 ms  -> mandar una zona al celular por BLE
9. Volver al paso 1
```

El `loop()` **no espera** a que pase el tiempo: usa `millis()` para preguntar
"¿ya pasaron X milisegundos?". Así los botones responden rápido aunque el
estado se imprima cada 3 segundos.

---

## 8. Decisiones de diseño (y por qué)

- **Un solo estado central** (`medida[]`, `deseada[]`) evita duplicar datos y
  desincronizaciones.
- **El `.ino` solo orquesta**: si mañana agregas una zona o un sensor, sabes
  exactamente dónde tocar.
- **Los módulos no se llaman en círculo**: `bluetooth` llama a `comandos`, pero
  `comandos` no llama a `bluetooth`. Eso mantiene el código predecible.
- **Los valores fuera de rango apagan el calefactor** (`calienta()` devuelve
  `false` si la medida es 0 o mayor a 55): es una decisión de **seguridad**,
  no de comodidad.
- **La memoria usa un byte por zona**: simple, pero guarda solo grados enteros.
  Ver [`05-mantenimiento-y-mejoras.md`](05-mantenimiento-y-mejoras.md).
