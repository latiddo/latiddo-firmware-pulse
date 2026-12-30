# Latiddo Pulse · firmware

<picture>
  <source media="(prefers-color-scheme: dark)" srcset="docs/banner-oscuro.png">
  <img alt="Latiddo Pulse · Tu mesa tiene pulso." src="docs/banner-claro.png" width="100%">
</picture>

[![versión 3.19.0](https://img.shields.io/badge/versi%C3%B3n-v3.19.0-FFB000?labelColor=0c0e1a)](https://releases.latiddo.com/pulse/latest.json)
[![licencia PolyForm NC 1.0.0](https://img.shields.io/badge/licencia-PolyForm%20NC%201.0.0-E69500?labelColor=0c0e1a)](LICENSE)
[![placas: SmallTV Pro · ESP32 4 MB](https://img.shields.io/badge/placas-SmallTV%20Pro%20%C2%B7%20ESP32%204%20MB-7df0ff?labelColor=0c0e1a)](#placas)
[![secretos: gitleaks](https://img.shields.io/badge/secretos-gitleaks-a59b88?labelColor=0c0e1a)](.github/workflows/gitleaks.yml)

[English](README.en.md)

**Firmware gratuito · versión 3.19.0.** Una pantalla pequeña para tu mesa: cuánto te queda de Claude, qué
pasa en casa y cómo va tu cripto, sin abrir nada. Funciona en una GeekMagic SmallTV Pro o en un ESP32 con
pantalla que montas tú.

**Índice:** [Qué hace](#qué-hace) · [Cómo instalarlo](#cómo-instalarlo) · [Placas](#placas) ·
[Qué datos envía](#qué-datos-envía-y-a-dónde) · [Compilar](#compilar) · [Grabar](#grabar) ·
[Licencia](#licencia) · [Relacionados](#relacionados)

## Qué hace

Siete apps, un solo botón: pulsación corta para pasar, larga para entrar.

- 🕒 **Reloj.** Hora, tiempo y tu sesión de Claude de un vistazo.
- 📊 **Claude.** Sesión, semana y Fable. Salta sola cuando cambia tu uso.
- 🏠 **Casa.** Paneles y avisos de Home Assistant, desde cualquier pantalla.
- 🖼️ **Picture.** Tus fotos, una tras otra, con transición suave.
- 📈 **Ticker.** Hasta 9 filas: cripto sin clave, bolsa con la tuya.
- 🕯️ **Gráfica cripto.** Velas de Binance de la cripto que elijas.
- 🎯 **Focus.** Cuenta atrás de concentración: 15, 25, 45 o 60 min.
- ☰ **Menú.** Un botón para todo, y te avisa si hay versión nueva.

🔔 **Claude te avisa.** Mientras Claude Code trabaja, el Pulse te dice cómo va, sin que tengas que mirar el
ordenador. También tiene modo noche, y se configura desde un portal web.

## Cómo instalarlo

Lo instalas desde el **instalador web de latiddo.com**:

- **GeekMagic SmallTV Pro** (la Pro; la Ultra es otro aparato): se instala por WiFi, desde su propia página.
  **→ [latiddo.com/portal-center/#smalltv](https://latiddo.com/portal-center/#smalltv)**
- **Lo he montado yo** (un ESP32 de 30 pines y una pantalla ST7789 de 240 × 240):
  **→ [latiddo.com/portal-center/#arma](https://latiddo.com/portal-center/#arma)** · guía en
  [latiddo.com/pulse/arma/](https://latiddo.com/pulse/arma/)

La sesión y los avisos de Claude llegan por un pequeño puente que instalas en tu ordenador con una línea:
[latiddo-puente](https://github.com/latiddo/latiddo-puente). Se los pasa al Pulse por tu red de casa.
Necesita una suscripción Pro o Max de Claude Code (no sirve la API de Console).

Si prefieres compilarlo tú, sigue en [Compilar](#compilar).

## Este repositorio

Este repositorio es el código del firmware de la versión **3.19.0**: el mismo de los binarios publicados,
sin cambios. Aun así, como la compilación incrusta
la fecha y la hora, **los binarios que compiles no serán idénticos byte a byte a los publicados**.

> [!NOTE]
> De momento **no aceptamos contribuciones** (pull requests). Si encuentras un fallo, escríbenos a
> hola@latiddo.com.

## Placas

| Placa | `LATIDDO_BOARD` | Hardware |
|---|---|---|
| GeekMagic SmallTV Pro | `smalltv-pro` (por defecto) | ESP32 con 16 MB de flash, pantalla ST7789 240×240 y táctil capacitivo en GPIO 32. Al grabar Latiddo se sustituye el firmware del fabricante; el portal enlaza el firmware de GeekMagic y explica cómo volver a él |
| ESP32 de 4 MB (DIY) | `esp32-4mb` | ESP32 clásico con 4 MB de flash y una pantalla ST7789 240×240 con los mismos pines. Táctil en GPIO 32 con un TTP223 o un cable |

Pines de la pantalla (las dos placas): MOSI 23, SCLK 18, DC 2, RST 4, retroiluminación 25, sin CS.

## Qué datos envía y a dónde

Criterio: ☁️ si el aparato se conecta a un servidor de internet; 🏠 si la conexión no sale de tu red
local; ☁️/🏠 si depende del servidor que configures.

| A dónde | Cuándo | Qué |
|---|---|---|
| ☁️ `api.open-meteo.com` (**por http, sin cifrar**) y `geocoding-api.open-meteo.com` (https) | Para el tiempo | Las coordenadas de tu ciudad, o el nombre que buscas en el asistente |
| ☁️ `releases.latiddo.com` | Al comprobar si hay actualizaciones (el Pulse y el navegador que abre el portal) | Una petición GET de `latest.json`, y del binario si actualizas |
| ☁️ `pool.ntp.org` y `time.nist.gov` | Al conectarse | Una petición de hora (NTP) |
| ☁️ `data-api.binance.vision`, `api.coingecko.com`, `www.alphavantage.co` y `query1.finance.yahoo.com` (Yahoo Finance, API no oficial) | Solo si configuras cotizaciones o gráficas | Los símbolos que eliges; a Alpha Vantage, tu clave |
| ☁️ `open.er-api.com` (ExchangeRate-API), `cdn.jsdelivr.net` y `latest.currency-api.pages.dev` (currency-api, si falla la primera), y `dolarapi.com` y sus subdominios por país (DolarApi) | Solo si añades filas de divisa al Ticker | La moneda base de cada fila, o el tipo de cotización en DolarApi |
| 🏠 Home Assistant (en tu red) | Solo si lo configuras | Nada: es Home Assistant quien le manda las imágenes y los avisos al Pulse por tu red. |

Las imágenes las manda la integración [geekmagic-hacs](https://github.com/adrienbrault/geekmagic-hacs) de
adrienbrault (MIT), que se instala con HACS: es un proyecto de otra persona, no de Latiddo. El Pulse las recibe en
`/doUpload`, como el firmware de fábrica de la SmallTV Pro.

El Pulse también acepta avisos en `/alert`: puedes enviarlos desde una automatización de Home Assistant o desde
cualquier programa de tu red. La acción `geekmagic.notify` de la integración también muestra avisos: llegan como
una imagen más por `/doUpload`, así que se ven si el Pulse está en Casa, o sobre cualquier pantalla si antes
llamas a `/alert`.

Deja desactivadas las animaciones de la integración: el Pulse solo muestra imágenes JPEG y descarta los GIF
sin avisar. El selector de temas de Home Assistant no cambia nada en el Pulse.

> [!WARNING]
> El puente de tu PC le **manda** datos al Pulse por tu red local: el uso de Claude y el estado de
> Claude Code. El Pulse no los reenvía a ningún sitio. Su portal y su API (`/api/status`, sin
> contraseña) están en tu red local: no los expongas a Internet.

## Seguridad

> [!IMPORTANT]
> Si encuentras una vulnerabilidad, escríbenos a **hola@latiddo.com** y no abras una incidencia pública.
> Más detalles en [SECURITY.md](SECURITY.md).

## Primera configuración

Si al arrancar no consigue conectarse a una Wi-Fi en 15 segundos (porque no hay ninguna guardada o porque
no la encuentra), el Pulse crea la red `Latiddo Pulse` con la contraseña `12345678` y lo enseña en la
pantalla. Conéctate a ella, abre `http://192.168.4.1` y sigue el asistente: ciudad, zona horaria y Wi-Fi.

Los binarios oficiales están en `https://releases.latiddo.com/pulse/` (SmallTV Pro) y
`https://releases.latiddo.com/pulse/esp32-4mb/`. El Pulse avisa desde ahí cuando hay una versión nueva.

## Compilar

Versiones exactas con las que se compiló la 3.19.0:

| Pieza | Versión |
|---|---|
| Núcleo Arduino para ESP32 (`esp32:esp32`) | 3.3.8 |
| TFT_eSPI | 2.5.43, con `arduino/User_Setup.h` de este repositorio |
| TJpg_Decoder | 1.1.0 |
| ArduinoJson | 7.4.3 |

Opciones de cada placa:

| Placa | FQBN y opciones |
|---|---|
| `smalltv-pro` | `esp32:esp32:esp32:UploadSpeed=921600,CPUFreq=240,FlashFreq=80,FlashMode=qio,FlashSize=16M,PartitionScheme=custom,DebugLevel=none,PSRAM=disabled,LoopCore=1,EventsCore=1,EraseFlash=none,JTAGAdapter=default,ZigbeeMode=default` (en Arduino IDE: «ESP32 Dev Module», Flash Size 16MB, Partition Scheme «Custom», que usa `LatiddoPulse/partitions.csv`) |
| `esp32-4mb` | `esp32:esp32:esp32:FlashSize=4M,PartitionScheme=min_spiffs,PSRAM=disabled` y la propiedad `compiler.cpp.extra_flags=-DLATIDDO_BOARD="esp32-4mb"`, desde una **copia de `LatiddoPulse/` sin `partitions.csv`** (si no, ese archivo manda sobre «Minimal SPIFFS») |

Con [arduino-cli](https://arduino.github.io/arduino-cli/):

```sh
arduino-cli core install esp32:esp32@3.3.8
arduino-cli lib install "TFT_eSPI@2.5.43" "TJpg_Decoder@1.1.0" "ArduinoJson@7.4.3"
cp arduino/User_Setup.h "<carpeta de bibliotecas>/TFT_eSPI/User_Setup.h"

# SmallTV Pro
arduino-cli compile --fqbn "esp32:esp32:esp32:UploadSpeed=921600,CPUFreq=240,FlashFreq=80,FlashMode=qio,FlashSize=16M,PartitionScheme=custom,DebugLevel=none,PSRAM=disabled,LoopCore=1,EventsCore=1,EraseFlash=none,JTAGAdapter=default,ZigbeeMode=default" \
  --output-dir salida-smalltv-pro LatiddoPulse

# ESP32 de 4 MB
cp -r LatiddoPulse /tmp/LatiddoPulse && rm /tmp/LatiddoPulse/partitions.csv
arduino-cli compile --fqbn "esp32:esp32:esp32:FlashSize=4M,PartitionScheme=min_spiffs,PSRAM=disabled" \
  --build-property 'compiler.cpp.extra_flags=-DLATIDDO_BOARD="esp32-4mb"' \
  --output-dir salida-esp32-4mb /tmp/LatiddoPulse
```

Salen `LatiddoPulse.ino.bin` (la aplicación) y `LatiddoPulse.ino.merged.bin` (toda la flash). En Arduino
IDE 2 se llega a lo mismo con *Sketch → Export Compiled Binary* y las opciones de la tabla.

## Grabar

- **Primera vez, por USB**, con [esptool](https://github.com/espressif/esptool):
  `esptool --chip esp32 -p PUERTO write-flash 0x0 LatiddoPulse.ino.merged.bin` (sintaxis de esptool 5:
  `esptool` sin `.py` y `write-flash` con guion).
- **Después, por Wi-Fi**: sube `LatiddoPulse.ino.bin` en `http://<IP del Pulse>/update`. El Pulse
  comprueba antes de instalar que el binario es de su placa y que cabe.

## Pruebas en el PC

El núcleo del estado de Claude Code (`LatiddoPulse/cc_core.h`) es C++ sin dependencias y tiene pruebas:

```sh
g++ -std=c++17 -I LatiddoPulse tools/test_cc_core.cpp -o test_cc_core && ./test_cc_core
```

En Windows sin g++ vale `python -m ziglang c++` con los mismos argumentos.

<details>
<summary><b>Estructura del repositorio</b></summary>

```
LICENSE                 PolyForm Noncommercial 1.0.0 y sus excepciones
AVISOS_TERCEROS.md      licencias de terceros
LatiddoPulse/           el sketch de Arduino
  LatiddoPulse.ino      arranque, Wi-Fi, servidor web y bucle principal
  config.h              versión, placa (LATIDDO_BOARD) y ajustes
  portal.h              el portal web (HTML incrustado) y su API
  cc_core.h, cc_status.h   estado de Claude Code en vivo (lo manda el puente)
  screen.h, chart.h, ticker*.h, focus.h, night.h, update_check.h, net_https.h
  logo_heart.h          el corazón (lo genera tools/gen_heart.py)
  tz_zones.h            zonas horarias (lo genera tools/gen_tz.py)
  partitions.csv        tabla de particiones de 16 MB (SmallTV Pro)
arduino/User_Setup.h    configuración de TFT_eSPI
tools/                  gen_heart.py, gen_tz.py, preview-portal.py (el portal sin aparato), test_cc_core.cpp
```

</details>

## Licencia

El código está bajo la **PolyForm Noncommercial License 1.0.0**
(`Required Notice: Latiddo (hola@latiddo.com)`). Permite usarlo, estudiarlo, cambiarlo y compartirlo
**sin fines comerciales**. No es una licencia de código abierto.

Excepciones (detalle en `LICENSE`):
- `LatiddoPulse/tz_zones.h` sale de los datos de posix_tz_db (MIT) y de la base IANA tz (dominio público).
- El núcleo Arduino para ESP32 (LGPL-2.1) y las bibliotecas TFT_eSPI, TJpg_Decoder y ArduinoJson no
  están en el repositorio y conservan sus licencias: ver [AVISOS_TERCEROS.md](AVISOS_TERCEROS.md).

Los textos completos de las licencias de los binarios publicados (también la LGPL-2.1 del núcleo Arduino)
están en [releases.latiddo.com/pulse/LICENSES.txt](https://releases.latiddo.com/pulse/LICENSES.txt).

## Relación con GeekMagic

Latiddo Pulse funciona en la SmallTV Pro de GeekMagic, pero GeekMagic no tiene relación con Latiddo ni lo
respalda.

## Nombre y logotipo

El nombre «Latiddo» y su logotipo no están incluidos en esta licencia: no tienes derecho a usarlos para
identificar productos o servicios tuyos.

## Relacionados

- [latiddo-puente](https://github.com/latiddo/latiddo-puente): el puente del PC (Claude Code, Pulse y
  Latiddo).
- [latiddo-asistente-ia](https://github.com/latiddo/latiddo-asistente-ia): el firmware del compañero
  de escritorio Latiddo.
