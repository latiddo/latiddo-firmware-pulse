# Avisos de terceros

Latiddo Pulse usa programas, datos y servicios de otros. Cada uno conserva **su** licencia. La PolyForm
Noncommercial de este repositorio no se les aplica (ver `LICENSE`).

## Dentro de este repositorio

| Componente | Licencia | Dónde | Qué se conserva |
|---|---|---|---|
| **posix_tz_db** (nayarsystems, https://github.com/nayarsystems/posix_tz_db). Los datos de origen vienen de la base de datos IANA tz (https://www.iana.org/time-zones), de dominio público | MIT | `LatiddoPulse/tz_zones.h` (tabla de nombre IANA → cadena POSIX TZ), generada por `tools/gen_tz.py` a partir de su `zones.csv` | Este aviso y el texto MIT de abajo |
| **TFT_eSPI**: solo su archivo de configuración | El de TFT_eSPI (ver abajo) | `arduino/User_Setup.h` (pines y opciones de la pantalla, solo `#define`) | Nada más: la biblioteca no está en el repositorio |

`LatiddoPulse/tz_zones.h` es un archivo generado y, por motivos históricos, su cabecera (línea 8) cita
`THIRD_PARTY_NOTICES.md`. Ese archivo no está en este repositorio: esos avisos están ahora en este
`AVISOS_TERCEROS.md`.

## Se instalan aparte para compilar (no están en el repositorio)

Van **dentro de los binarios** publicados, compilados con el firmware.

| Componente | Versión | Licencia | Notas |
|---|---|---|---|
| **Núcleo Arduino para ESP32** (Espressif, https://github.com/espressif/arduino-esp32) | 3.3.8 | LGPL-2.1 (el núcleo Arduino) | Incluye las bibliotecas que usa el firmware (WiFi, WebServer, DNSServer, HTTPClient, SPIFFS, ESPmDNS, Preferences, Update). Su código fuente está en ese repositorio, etiqueta `3.3.8` |
| **ESP-IDF** (bibliotecas precompiladas del núcleo, `esp32-arduino-libs` 3.3.8, ESP-IDF 5.5) | 3.3.8 | Apache-2.0, con código de terceros bajo sus licencias: FreeRTOS (MIT), lwIP (BSD), Mbed TLS (Apache-2.0), newlib (BSD) y otros | Van con el núcleo |
| **TFT_eSPI** (Bodmer, https://github.com/Bodmer/TFT_eSPI) | 2.5.43 | Licencia tipo FreeBSD de Bodmer, con partes bajo MIT y BSD (Adafruit GFX) según su `license.txt` | Pantalla ST7789. Usa las fuentes 1, 2, 4, 6 y 7 de la biblioteca |
| **TJpg_Decoder** (Bodmer, https://github.com/Bodmer/TJpg_Decoder) | 1.1.0 | Licencia tipo FreeBSD de Bodmer. Incluye TJpgDec de ChaN, con su propia licencia permisiva | Decodifica los JPEG de la pantalla de imágenes |
| **ArduinoJson** (Benoît Blanchon, https://arduinojson.org) | 7.4.3 | MIT | |

## Servicios en línea

Ninguno viene con cuenta ni clave dentro del firmware. Ver «Qué datos envía y a dónde» en el README.

- **Open-Meteo** (el tiempo, sin clave): datos con licencia CC BY 4.0, «Weather data by Open-Meteo.com»
  (https://open-meteo.com/). Su API gratuita es para uso no comercial.
- **Binance, CoinGecko, Alpha Vantage y Yahoo Finance (API no oficial)** (cotizaciones y gráficas): solo si los configuras.
  Alpha Vantage necesita tu propia clave. Se aplican las condiciones de cada uno.
- **Home Assistant**: solo si lo configuras, en tu red.

## Texto de la licencia MIT de posix_tz_db

```
MIT License

Copyright (c) nayarsystems/posix_tz_db contributors

Permission is hereby granted, free of charge, to any person obtaining a copy
of this software and associated documentation files (the "Software"), to deal
in the Software without restriction, including without limitation the rights
to use, copy, modify, merge, publish, distribute, sublicense, and/or sell
copies of the Software, and to permit persons to whom the Software is
furnished to do so, subject to the following conditions:

The above copyright notice and this permission notice shall be included in all
copies or substantial portions of the Software.

THE SOFTWARE IS PROVIDED "AS IS", WITHOUT WARRANTY OF ANY KIND, EXPRESS OR
IMPLIED, INCLUDING BUT NOT LIMITED TO THE WARRANTIES OF MERCHANTABILITY,
FITNESS FOR A PARTICULAR PURPOSE AND NONINFRINGEMENT. IN NO EVENT SHALL THE
AUTHORS OR COPYRIGHT HOLDERS BE LIABLE FOR ANY CLAIM, DAMAGES OR OTHER
LIABILITY, WHETHER IN AN ACTION OF CONTRACT, TORT OR OTHERWISE, ARISING FROM,
OUT OF OR IN CONNECTION WITH THE SOFTWARE OR THE USE OR OTHER DEALINGS IN THE
SOFTWARE.
```

El `LICENSE` de posix_tz_db deja la línea de copyright como plantilla sin rellenar
(`Copyright (c) [year] [fullname]`), así que el titular se indica como «los colaboradores del proyecto».

## Herramientas de desarrollo

- **gitleaks** (https://github.com/gitleaks/gitleaks): MIT. Lo usa el hook `.githooks/pre-commit`, con el
  binario instalado o con su imagen de Docker fijada por digest.
