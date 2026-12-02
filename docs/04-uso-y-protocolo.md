# 04 · Guía de uso y protocolo

> Cómo usar la campera: botones, monitor serie y celular por Bluetooth.

---

## 1. Primer encendido

1. Conecta el ESP32 por USB o alimenta la placa.
2. Abre el **Monitor Serie** del Arduino IDE a **115200 baudios**.
3. Selecciona **"Nueva línea"** (o "Both NL & CR") abajo a la derecha.
4. Deberías ver algo como:

```text
BLE listo. Escribe ? para ver el estado, o S1=30 para cambiar una zona.
Memoria: t1=20 t2=20 t3=20 t4=20
----- ESTADO -----
Z1 BRAZO DER medida 24.1 deseada 20.0  apagada
Z2 BRAZO IZQ medida 23.8 deseada 20.0  apagada
Z3 PECHO     medida 24.3 deseada 20.0  apagada
Z4 ESPALDA   medida 23.9 deseada 20.0  apagada
BOTONES presionados: ON/OFF NO | TEMP1 NO | TEMP2 NO
CELULAR: no conectado
```

Si `t1..t4` aparecen en 20 es normal: la EEPROM está vacía o sin valores
válidos, y el programa usa `TEMPMIN`.

---

## 2. Los tres botones

| Botón | Pin | Acción | Cuándo actúa |
|-------|-----|--------|--------------|
| **ON/OFF** | GPIO5 | Apaga (sueño profundo) | Al mantenerlo **1 segundo** |
| **ON/OFF** | GPIO5 | Enciende / despierta | Un toque (despierta del sueño) |
| **TEMP1** | GPIO6 | Todas las zonas a **39 °C** | Al **presionar** (flanco) |
| **TEMP2** | GPIO7 | Todas las zonas a **45 °C** | Al **presionar** (flanco) |

Detalles:

- El ON/OFF **no apaga al instante**: hay que mantenerlo. Si lo sueltas antes de
  1 segundo, no pasa nada.
- Los botones de temperatura **no repiten** si los dejas apretados: hay que
  soltar y volver a presionar.
- Al despertar, el ESP32 **reinicia** el programa (es normal en sueño profundo).
- Los botones de temperatura funcionan aunque el celular esté desconectado.

---

## 3. Comandos por monitor serie

Todo se escribe y se envía con **Enter**:

| Escribes | Pasa |
|----------|------|
| `?` | Muestra el estado completo |
| `S1=30` | Zona 1 (brazo derecho) a 30 °C |
| `S2=35` | Zona 2 (brazo izquierdo) a 35 °C |
| `S3=40` | Zona 3 (pecho) a 40 °C |
| `S4=45` | Zona 4 (espalda) a 45 °C |

### Reglas del comando

```text
S<zona>=<temperatura>
│  │      └── número entre 20 y 50 (puede tener decimales)
│  └───────── 1, 2, 3 o 4
└──────────── S o s (mayúscula o minúscula)
```

### Errores posibles

| Lo que enviaste | Respuesta |
|-----------------|-----------|
| `S5=30` | `ERROR: zona fuera de rango (1 a 4) -> 5` |
| `S1=10` | `ERROR: valor fuera de rango (20 a 50) -> 10.0` |
| `S1=abc` | `ERROR: el valor no es un numero -> abc` |
| `hola` | `ERROR: comando no reconocido -> hola` |
| (vacío) | No pasa nada |

> Los comandos **también** se pueden mandar por el celular, con el mismo
> formato. El ESP32 usa exactamente el mismo código para los dos caminos.

---

## 4. Bluetooth (BLE)

| Dato | Valor |
|------|-------|
| Nombre | `ESP32_Temp` |
| Servicio | `4fafc201-1fb5-459e-8fcc-c5c9c331914b` |
| Característica | `beb5483e-36e1-4688-b7f5-ea07361b26a8` |
| Permisos | Leer, escribir y notificar |

### Conectarse desde el celular

1. Instala una app BLE genérica (por ejemplo **nRF Connect** o **LightBlue**).
2. Escanea y conéctate a **ESP32_Temp**.
3. Abre el servicio `4fafc201-...`.
4. En la característica `beb5483e-...`:
   - **Escribe** el comando (texto ASCII): `S1=30`.
   - **Activa las notificaciones** (icono de flechas) para recibir el estado.

El ESP32 **no necesita una app propia**: cualquier app BLE genérica sirve.

### Qué manda el ESP32

Cada **400 ms** envía una zona; las 4 tardan **1,6 segundos** en actualizarse:

```text
Z1=24.3,35.0,1
```

| Parte | Significado | Ejemplo |
|-------|-------------|---------|
| `Z1` | Número de zona | Zona 1 |
| `24.3` | Temperatura medida (°C) | 24,3 °C |
| `35.0` | Temperatura deseada (°C) | 35,0 °C |
| `1` | Estado | `1` calentando, `0` apagada |

### Ejemplo de conversación

```text
Celular -> ESP32:  ?
ESP32  (por notificación, en orden):
        Z1=24.3,20.0,0
        Z2=23.8,20.0,0
        Z3=24.3,20.0,0
        Z4=23.9,20.0,0

Celular -> ESP32:  S3=40
ESP32  (respuesta por serie, no por BLE): OK: zona 3 deseada 40.0

ESP32  (siguientes notificaciones):
        Z1=24.4,20.0,0
        Z2=23.8,20.0,0
        Z3=24.5,40.0,1     <-- ahora calienta
        Z4=24.0,20.0,0
```

> **Ojo:** las confirmaciones y los errores de los comandos salen por el
> **monitor serie**, no por BLE. Por BLE solo llegan las notificaciones de zona.

---

## 5. Tiempos del sistema

| Tarea | Cada cuánto | Dónde |
|-------|-------------|-------|
| Leer sensores | cada vuelta del `loop` (unos ms) | `loop()` |
| Calefactores | cada vuelta del `loop` | `loop()` |
| Botones | 30 ms | `leerBotones()` |
| Estado por serie | 3 s | `mostrarEstado()` |
| Notificación de una zona | 400 ms | `enviarZonaAlCelular()` |
| Las 4 zonas completas | 1,6 s | 4 × 400 ms |

No hay `delay()` largos, así que los botones responden aunque el monitor serie
esté ocupado imprimiendo.

---

## 6. Preguntas frecuentes

**¿Puedo usar el celular y el monitor serie a la vez?**
Sí. Los dos llaman a `procesarComando()`. El último comando que llegue es el que
manda.

**¿Se pierden las temperaturas al apagar?**
No: se guardan en EEPROM en cada vuelta del `loop`. Se recargan al encender.

**¿Qué pasa si desconecto un sensor?**
La zona muestra `ERROR: SENSOR DESCONECTADO` y **no calienta**. Es a propósito.

**¿Qué pasa si el celular se aleja?**
`onDisconnect` vuelve a anunciar el equipo. Cuando el celular vuelve, se
reconecta y las notificaciones siguen.

**¿Puedo mandar `S1=30` sin el `=`?**
No: el programa busca el `=` y responde `comando no reconocido`.

**¿Por qué el estado dice "apagada" si la deseada es 35 y la medida 24?**
Porque `calienta()` apaga la zona si la lectura es menor a 2 °C (sensor
desconectado) o mayor a 55 °C. Revisa el cableado de ese sensor.
