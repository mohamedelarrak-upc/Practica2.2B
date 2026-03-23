# Practica 2.2B — Medidor de Frecuencia con Cola Circular

## Descripción

Programa para ESP32 que implementa un medidor de frecuencia en tiempo real.
Utiliza un timer de hardware para medir el tiempo entre interrupciones GPIO,
almacena los periodos en una cola circular y calcula Fmax, Fmed y Fmin.
Los resultados se publican en una página web generada por el propio ESP32.

## Funcionamiento

1. **Timer** — Se inicializa con prescaler 80 (1 tick = 1 µs). Se usa como cronómetro
   de alta resolución que se lee directamente en la ISR.

2. **ISR GPIO** — Se dispara en cada flanco RISING de la señal de entrada. Calcula
   el periodo respecto al pulso anterior y lo introduce en la cola circular.

3. **Cola circular** — Almacena los últimos 16 periodos medidos. Se llena con los
   tiempos entre interrupciones y se vacía cuando el loop calcula las frecuencias.

4. **Cálculo** — Con los periodos almacenados se calcula:
   - `Fmax` = 1 / periodo_mínimo
   - `Fmed` = 1 / periodo_medio
   - `Fmin` = 1 / periodo_máximo

5. **Página web** — El ESP32 crea un Access Point WiFi. Al conectarse y entrar al
   navegador se muestran los valores de frecuencia con auto-refresh cada 2 segundos.

## Hardware

- Placa: ESP32-S3-DevKitC-1
- Señal a medir → GPIO 4
- Si la señal es de 5V, usar divisor de tensión para bajar a 3.3V máximo

## Conexión WiFi

| Campo | Valor |
|-------|-------|
| SSID | `FreqMeter` |
| Contraseña | `12345678` |
| URL | `http://192.168.4.1` |

## Configuración PlatformIO

```ini
[env:esp32-s3-devkitc-1]
platform = espressif32
board = esp32-s3-devkitc-1
framework = arduino
monitor_speed = 115200
```

## Salida esperada (monitor serie)

```
IP: 192.168.4.1
Fmax=440.23 Fmed=438.10 Fmin=436.50
Fmax=441.00 Fmed=438.75 Fmin=436.50
...
```

## Conceptos clave

- `timerBegin` / `timerRead` — timer de alta resolución para medir µs entre pulsos
- `IRAM_ATTR` — ISR en RAM interna para máxima velocidad de respuesta
- `portENTER_CRITICAL` — protección de variables compartidas entre ISR y loop
- `volatile` — variables compartidas entre ISR y loop
- `WiFi.softAP` — ESP32 como punto de acceso WiFi independiente
- `WebServer` — servidor HTTP embebido en el ESP32