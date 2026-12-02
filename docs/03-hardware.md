# 03 · Hardware y conexiones

> Esta guía describe **qué va conectado a cada pin** y por qué. Antes de cambiar
> un cable, revisa la tabla y las advertencias.

---

## 1. Lista de materiales

| Cantidad | Componente | Notas |
|----------|------------|-------|
| 1 | ESP32 (DevKit) | El proyecto asume ADC en GPIO0, 1, 3 y 4 (ver sección 4) |
| 4 | Sensor LM35 | Lineal: 10 mV por cada °C |
| 4 | Módulo MOSFET | Para encender los calefactores con una señal de 3.3 V |
| 4 | Resistencia de calefacción | La carga real de cada zona |
| 1 | Batería / fuente | Debe aguantar la corriente de los 4 calefactores |
| 3 | Pulsadores | Uno a 3.3 V y GND por cada GPIO (con resistencia interna) |

---

## 2. Mapa de pines

| GPIO | Nombre en el código | Modo | Función | Notas |
|------|---------------------|------|---------|-------|
| 0 | `SENS_BRDER` | Entrada analógica | LM35 brazo derecho | Pin de arranque (strapping) |
| 1 | `SENS_BRIZQ` | Entrada analógica | LM35 brazo izquierdo | En ESP32 clásico es TX0 (no tiene ADC) |
| 2 | — | **NO USAR** | — | **Pin dañado**: no conectar nada |
| 3 | `SENS_PECHO` | Entrada analógica | LM35 pecho | En ESP32 clásico es RX0 (no tiene ADC) |
| 4 | `SENS_ESPALDA` | Entrada analógica | LM35 espalda | — |
| 5 | `s1` | `INPUT_PULLDOWN` | Botón ON/OFF + despertar | Debe ser pin RTC para despertar |
| 6 | `s2` | `INPUT_PULLDOWN` | Botón "todas a 39 °C" | — |
| 7 | `s3` | `INPUT_PULLDOWN` | Botón "todas a 45 °C" | — |
| 8 | `brder` | Salida | MOSFET brazo derecho | HIGH = calienta |
| 9 | — | **LIBRE** | — | Ya no se usa (antes brazo izq.) |
| 10 | `pecho` | Salida | MOSFET pecho | HIGH = calienta |
| 20 | `brizq` | Salida | MOSFET brazo izquierdo | HIGH = calienta |
| 21 | `espalda` | Salida | MOSFET espalda | HIGH = calienta |

---

## 3. Conexiones

```mermaid
flowchart LR
  subgraph SENS["Sensores LM35"]
    S1["Z1 brazo der"]
    S2["Z2 brazo izq"]
    S3["Z3 pecho"]
    S4["Z4 espalda"]
  end

  subgraph BTN["Botones"]
    B1["ON/OFF<br/>mantener 1 s"]
    B2["Todas 39 °C"]
    B3["Todas 45 °C"]
  end

  subgraph ACT["Calefactores"]
    M1["MOSFET Z1"]
    M2["MOSFET Z2"]
    M3["MOSFET Z3"]
    M4["MOSFET Z4"]
  end

  ESP["ESP32"]

  S1 -->|"GPIO0 · 10 mV/°C"| ESP
  S2 -->|"GPIO1 · 10 mV/°C"| ESP
  S3 -->|"GPIO3 · 10 mV/°C"| ESP
  S4 -->|"GPIO4 · 10 mV/°C"| ESP

  B1 -->|"GPIO5"| ESP
  B2 -->|"GPIO6"| ESP
  B3 -->|"GPIO7"| ESP

  ESP -->|"GPIO8"| M1
  ESP -->|"GPIO20"| M2
  ESP -->|"GPIO10"| M3
  ESP -->|"GPIO21"| M4

  M1 --> R1["Calefactor Z1"]
  M2 --> R2["Calefactor Z2"]
  M3 --> R3["Calefactor Z3"]
  M4 --> R4["Calefactor Z4"]
```

### Reglas de conexión

- **Todo comparte GND** (ESP32, LM35, MOSFET y batería). Sin GND común las
  lecturas del ADC son basura.
- Los **botones van entre el GPIO y 3.3 V** (no a GND), porque el código usa
  `INPUT_PULLDOWN` y considera `HIGH` como "presionado".
- Los **MOSFET se manejan con la señal del GPIO** y su propia alimentación de
  potencia. El GPIO solo da la orden; la corriente del calefactor no pasa por el
  ESP32.
- El LM35 entrega **10 mV por °C**: a 25 °C hay 0,25 V; a 45 °C hay 0,45 V.
  Muy por debajo de los 3,3 V del ADC, así que nunca lo satura.

---

## 4. ¿Sirve mi placa? (muy importante)

El código usa los GPIO **0, 1, 3 y 4** como entradas analógicas y el **GPIO5**
para despertar del sueño. Eso **no es igual en todas las placas**:

| Placa | ADC en 0, 1, 3, 4 | GPIO5 puede despertar | Resultado |
|-------|-------------------|----------------------|-----------|
| **ESP32-S3** | ✅ sí (ADC1: GPIO1–10) | ✅ sí (RTC: GPIO0–21) | Todo funciona |
| ESP32 clásico | ❌ solo el 0 y el 4 | ❌ (RTC: 0,2,4,12–15,25–27,32–39) | Z2 y Z3 leen 0 y el botón no despierta |
| ESP32-C3 | ✅ sí (ADC1: GPIO0–4) | ✅ sí | Revisar API de sueño (EXT1 no existe en C3) |

> **Cómo saber si tu placa es S3:** en el Arduino IDE, *Herramientas → Placa*.
> Si es "ESP32 Dev Module" es el clásico; si es "ESP32S3 Dev Module" es el S3.
> El proyecto está pensado para una placa donde GPIO0–4 tengan ADC.

### Síntomas si la placa no coincide

- `Z2` y `Z3` siempre marcan **0.0** → el monitor serie muestra
  `ERROR: SENSOR DESCONECTADO` y esas zonas **nunca calientan** (es seguro,
  pero no funciona).
- El botón ON/OFF se queda dormido y **no despierta** al presionarlo.

---

## 5. Advertencias de pines

| Pin | Advertencia |
|-----|-------------|
| **GPIO2** | Está dañado. **No conectar nada**, ni siquiera un cable de prueba. |
| **GPIO0** | Es pin de arranque (*strapping*): al reiniciar debe estar en HIGH. El LM35 lo mantiene bajo, así que si la placa no arranca, desconecta ese sensor y prueba. |
| **GPIO1 / GPIO3** | En el ESP32 clásico son **TX0 / RX0** del monitor serie: usarlos como analógicos rompe la comunicación serie. En el S3 son ADC normales. |
| **GPIO5** | Es pin de arranque en el ESP32 clásico y **no es RTC**: no puede despertar de sueño profundo. En S3/C3 sí puede. |
| **GPIO9** | Ya no se usa. En el ESP32 clásico está conectado a la memoria flash: **nunca** conectar nada ahí. |

---

## 6. Alimentación y sueño

- En sueño profundo el ESP32 consume muy poco, pero **el módulo MOSFET y los
  reguladores de la placa pueden seguir consumiendo**. Si la batería se agota
  en días, revisa esos módulos.
- El código retiene los pines de los calefactores en LOW durante el sueño
  (`gpio_hold_en`), así que **no se quedan encendidos** al dormir.
- Al despertar todo se reinicia: el BLE se vuelve a anunciar y las
  temperaturas se recargan desde la EEPROM.
- Los 4 calefactores pueden consumir mucho: usa cables y fuente acordes a la
  corriente total, y un fusible si es posible.
