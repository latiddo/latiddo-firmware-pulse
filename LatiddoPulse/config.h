// SPDX-License-Identifier: PolyForm-Noncommercial-1.0.0
// Copyright (c) 2026 Latiddo (hola@latiddo.com)
#pragma once
#include <Preferences.h>
#include <SPIFFS.h>
#include <esp_task_wdt.h>
#include "cc_core.h"   // estado de Claude Code (hooks): C++ puro, probado en el PC

// Identificación en la red (también en /api/status, sin autenticación: nada sensible)
const char* FW_VERSION  = "3.18.0";

// Marca de placa: para qué placa está hecho este firmware ("board" en /api/status). /update
// rechaza un .bin con la marca de otra placa (otaTagFeed en portal.h). Por defecto la SmallTV
// Pro; otro perfil la cambia con un build flag, p. ej. -DLATIDDO_BOARD="esp32-4mb".
// Solo minúsculas, cifras y '-', hasta 32 caracteres.
#ifndef LATIDDO_BOARD
#define LATIDDO_BOARD "smalltv-pro"
#endif
// En el .bin: 0xA5 0x5A "LTDB:" <placa> 0x00. Es la única copia del patrón en el firmware: el
// escáner de /update lo monta en tiempo de ejecución, así que no aparece literal en el .bin.
__attribute__((used)) const char BOARD_TAG[] = "\xA5\x5A" "LTDB:" LATIDDO_BOARD;
const size_t BOARD_TAG_PREFIX = 7;                   // 0xA5 0x5A L T D B :
const char* BOARD_NAME = BOARD_TAG + BOARD_TAG_PREFIX;

// Perfiles de placa, según LATIDDO_BOARD:
// - smalltv-pro: GeekMagic SmallTV Pro. Backlight invertido (255 = apagado), táctil
//   capacitivo en GPIO 32 con umbral fijo 1400. Actualizaciones en pulse/latest.json.
// - esp32-4mb: ESP32 clásico de 4 MB (partición Minimal SPIFFS). Mismos pines de pantalla,
//   backlight normal (255 = máximo), táctil en GPIO 32 por TTP223 o cable (touch_mode).
//   Actualizaciones en pulse/esp32-4mb/latest.json.
constexpr bool boardIs(const char* a, const char* b) {
  return *a == *b && (*a == '\0' || boardIs(a + 1, b + 1));
}
constexpr bool BOARD_ESP32_4MB = boardIs(LATIDDO_BOARD, "esp32-4mb");
static_assert(BOARD_ESP32_4MB || boardIs(LATIDDO_BOARD, "smalltv-pro"),
              "LATIDDO_BOARD: perfil desconocido (smalltv-pro o esp32-4mb)");
constexpr bool BL_INVERTED      = !BOARD_ESP32_4MB;   // backlight: 255 = apagado
constexpr bool TOUCH_SELECTABLE = BOARD_ESP32_4MB;    // táctil TTP223 / cable (touch_mode)

// Backlight (GPIO 25, PWM de 8 bits). `brightness` y el fundido de Picture usan siempre la
// escala de la SmallTV (255 = apagado); con el backlight normal se invierte aquí, al escribir.
inline void blWrite(int duty) { ledcWrite(25, BL_INVERTED ? duty : 255 - constrain(duty, 0, 255)); }

// Actualización disponible, según la última comprobación de latest.json (update_check.h).
// Solo RAM: se pierde al reiniciar y se vuelve a comprobar ~60 s después.
bool          update_available  = false;
char          update_version[16] = "";
char          update_notes[96]   = "";
char          update_notes_es[128] = "";   // notas en español (UTF-8; latest.json "notes_es")
char          update_url[128]    = "";
char          update_md5[33]     = "";
uint32_t      update_size        = 0;
unsigned long update_checked_ms  = 0;    // millis() de la última comprobación (0 = ninguna)
const char*   update_err         = "";
const char* BRAND_NAME  = "Latiddo";
const char* MODEL_NAME  = "Pulse";     // modelo provisional: ÚNICO sitio donde se define
const char* DEVICE_ID   = "latiddo";   // campo "device" de /api/status y prefijo del hostname
char device_hostname[16] = "latiddo";  // "latiddo-xxxx" (4 últimos hex de la MAC), se fija en setup()

// Nombre visible del producto: marca + modelo ("Latiddo Pulse")
String productName() { return String(BRAND_NAME) + " " + MODEL_NAME; }
// Base de las descargas del instalador del puente (install.ps1 / install.sh). Es un
// marcador: funcionará cuando el repositorio sea público. Sin barra final.
const char* INSTALL_BASE_URL = "https://releases.latiddo.com/pulse/bridge";

// ============================================================
// Variables globales — datos Claude
// ============================================================
int sesion       = 0;
int semanal      = 0;
int reset_h      = 0;
int reset_m      = 0;
float extra_used  = 0;
float extra_limit = 0;
char reset_label[40] = "";
char extra_label[20] = "";
bool datos_recibidos = false;
int prev_sesion  = 0;            // valores anteriores, para detectar un cambio real
int prev_semanal = 0;
int fable_pct    = -1;           // límite semanal de Fable (0-100); -1 = no disponible
int prev_fable   = -1;
bool show_fable  = true;         // "Show Fable" en la pantalla de Claude (Preferences "show_fable")
int session_reset_s = -1;        // segundos hasta el reinicio de la sesión al recibir (-1 = desconocido)
int weekly_reset_s  = -1;        // segundos hasta el reinicio semanal al recibir (-1 = desconocido)
const unsigned long CLAUDE_STALE_S = 600;   // > 10 min sin envíos = datos antiguos

// Estado de Claude Code (POST /claude-state desde los hooks del puente; cc_status.h). Solo
// RAM, salvo los tres ajustes (Preferences "cc_on", "cc_alert", "cc_done"; sin clave: true).
CcCore cc_core;
bool cc_on       = true;     // "Claude Code status": sin hooks no llega nada, así que viene encendido
bool cc_alert_on = true;     // "Full-screen alert when Claude needs you"
bool cc_done_on  = true;     // "Show Done"
char cc_last_event[24] = ""; // nombre del último evento (diagnóstico de /api/status)

// Versión del puente: la última recibida en /api/update o /claude-state ("" = el puente no la
// manda: versión anterior a 1.1.0) y la publicada en latest.json ("" = no se sabe aún, o el
// latest.json no trae el campo). Solo RAM. Nunca se actualiza nada solo: solo se avisa.
char bridge_version[16] = "";
bool bridge_ver_seen    = false;   // llegó algún envío del puente desde el arranque
char bridge_latest[16]  = "";
bool bridgeOutdated() { return ccBridgeOutdated(bridge_version, bridge_latest); }

// Idioma del portal y de algunos textos de la pantalla (Preferences "lang": "" = automático,
// "en" o "es"). En automático el portal usa el idioma del navegador y lo avisa con POST
// /lang?seen= (Preferences "lang_seen"), para que la pantalla siga al portal; si nunca se ha
// abierto el portal, inglés.
char ui_lang[3]      = "";
char ui_lang_seen[3] = "";
bool uiEs() { return strcmp(ui_lang[0] ? ui_lang : ui_lang_seen, "es") == 0; }
// Texto de pantalla según el idioma (solo textos sin tildes ni eñes: las fuentes no las tienen)
const char* uiTxt(const char* en, const char* es) { return uiEs() ? es : en; }
// Valor válido de "lang": "", "en" o "es"
bool uiLangValid(const char* v) { return !v[0] || !strcmp(v, "en") || !strcmp(v, "es"); }

// ============================================================
// Configuración guardada
// ============================================================
Preferences prefs;
int brightness = 128;

// ============================================================
// Screensaver
// ============================================================
bool  ss_enabled  = false;
int   ss_timeout  = 10;          // minutos
char  ss_city[64] = "";          // nombre ciudad (display)
float ss_lat      = 0.0;
float ss_lon      = 0.0;
bool  ss_active   = false;       // estado actual en runtime

// Formato del reloj (Preferences "hour12" y "date_fmt"; sin clave = valores por defecto,
// que son los que se mostraban antes de la 3.6.0)
bool    clk_hour12   = false;    // false = 24 h, true = 12 h con AM/PM
uint8_t clk_date_fmt = 0;        // 0 = D/M/YYYY, 1 = M/D/YYYY, 2 = YYYY-MM-DD
uint8_t idle_screen  = 0;        // pantalla en reposo: 0 = Clock, 1 = Picture, 2 = Home Assistant, 3 = Ticker (Preferences "idle_screen"; los valores no cambian de significado entre versiones)

// App state
// STATE_CLAUDECODE: aviso "Claude needs you" o pantalla "Done" de Claude Code, encima de la
// pantalla de origen (cc_status.h). No está en el menú ni tiene id de /open-app.
// STATE_NIGHT: modo noche, el Pulse dormido (night.h). Tampoco está en el menú ni en /open-app.
enum AppState { STATE_SCREENSAVER, STATE_CLAUDE, STATE_MENU, STATE_HOMEASSISTANT, STATE_PICTURE, STATE_TICKER, STATE_FOCUS, STATE_CLAUDECODE, STATE_CHART, STATE_NIGHT };
AppState currentState = STATE_SCREENSAVER;
int menuIndex = 0;              // posición en la lista de apps activas (menuApps)
bool auto_switch = true;  // auto-switch a Claude al llegar datos (Preferences "auto_sw")

// Clima (actualizado por fetchWeather)
float  ss_feels_like  = -999.0;  // -999 = no disponible
char   ss_city_name[64] = "";    // confirmado por geocoding
char   ss_cc[3]       = "";      // código de país ISO (ES, CO…), prefs "ss_cc"
float  ss_temp        = -999.0f; // temperature_2m        (-999 = no disponible)
int    ss_hum         = -1;      // relative_humidity_2m  (-1 = no disponible)
int    ss_wcode       = -1;      // weather_code WMO      (-1 = no disponible)
float  ss_tmax        = -999.0f; // máxima del día        (-999 = no disponible)

// Borra los datos del tiempo (al cambiar de ciudad) hasta el siguiente fetchWeather()
void resetWeather() {
  ss_feels_like = -999.0f;
  ss_temp       = -999.0f;
  ss_hum        = -1;
  ss_wcode      = -1;
  ss_tmax       = -999.0f;
}

// Copia un código de país (2 letras) en mayúsculas a un buffer de 3 bytes
void setCountryCode(char* dst, const char* src) {
  int i = 0;
  if (src) {
    for (; i < 2 && src[i]; i++) dst[i] = (char)toupper((unsigned char)src[i]);
  }
  dst[i] = '\0';
}

// NTP
unsigned long lastWeatherUpdate = 0;
bool weatherRefresh = false;  // true = refrescar el tiempo en el siguiente ciclo del loop
unsigned long lastDataReceived  = 0;  // millis() del último /api/update (LIVE/STALE y cuenta atrás)
unsigned long lastDataChanged   = 0;  // millis() del último cambio real de datos (salvapantallas)

// Diagnóstico del táctil (solo lectura en /api/status): toques completados desde el arranque
unsigned long touch_events  = 0;      // toques cortos + largos
unsigned long last_touch_ms = 0;      // millis() del último toque completado
int  touch_min          = 99999;      // mínimo de touchRead(32) desde el arranque
int  touch_idle_min     = 99999;      // mínimo entre las lecturas que NO activaron el toque (>= 1400)
unsigned long touch_last_dur_ms = 0;  // duración del último toque completado (ms)
int  touch_last_min     = -1;         // mínimo de touchRead(32) durante el último toque (-1 = ninguno)
unsigned long touch_long_events = 0;  // cuántos de touch_events fueron largos (> 600 ms)
// Duración mínima de un toque: un toque que dura menos se descarta. Medido en el aparato:
// toques reales 109-271 ms (lectura mínima ~1280-1320); picos de ruido 14-18 ms (lectura
// mínima ~810), uno cada 3-4 minutos, que pasan las 3 lecturas del antirrebote.
const unsigned long TOUCH_MIN_MS = 50;
unsigned long touch_glitch_runs = 0;  // descartados: rachas de < 3 lecturas o toques de < TOUCH_MIN_MS
unsigned long touch_short_last_ms = 0; // duración del último toque descartado por < TOUCH_MIN_MS
unsigned long touch_cancelled   = 0;  // toques cancelados por un hueco > 150 ms entre lecturas
unsigned long touch_max_gap_ms  = 0;  // hueco máximo entre dos lecturas consecutivas (loop parado)

// Táctil (GPIO 32). smalltv-pro: touchRead con umbral fijo 1400, como siempre. esp32-4mb:
// "touch_mode" en Preferences: automático (por defecto), TTP223 (salida digital, HIGH =
// tocando) o cable (touchRead, umbral = 80 % del reposo medido). Automático y cable miden el
// reposo al aplicar el modo: menos de 100 es una salida digital (TTP223), no un cable, y con
// ese reposo el umbral quedaría en ~0 y no detectaría nada, así que pasa a TTP223.
enum TouchMode : uint8_t { TM_AUTO = 0, TM_TTP223 = 1, TM_CABLE = 2 };
uint8_t touch_mode      = TM_AUTO;     // elegido (Preferences "touch_mode"), solo esp32-4mb
uint8_t touch_active    = TM_CABLE;    // en uso: TM_TTP223 o TM_CABLE (detectado en automático)
int     touch_rest      = -1;          // reposo medido con touchRead (-1 = no medido)
int     touch_threshold = 1400;        // lectura < umbral = tocando (en TTP223: 1, ver touchSample)
const int TOUCH_REST_MIN = 100;        // reposo menor: salida digital, no cable

const char* touchModeName(uint8_t m) {
  return m == TM_TTP223 ? "ttp223" : m == TM_CABLE ? "cable" : "auto";
}

// Aplica touch_mode (solo esp32-4mb; en la SmallTV no hace nada). Al arrancar y al cambiar el
// modo en el portal; el reposo se mide sin dedo encima (~100 ms).
void touchApply() {
  if (!TOUCH_SELECTABLE) return;
  int rest = -1;
  if (touch_mode != TM_TTP223) {
    touchRead(32);                     // la primera lectura configura el canal
    delay(30);
    int v[15];
    for (int i = 0; i < 15; i++) {     // mediana de 15 lecturas
      int x = touchRead(32), k = i;
      while (k > 0 && v[k - 1] > x) { v[k] = v[k - 1]; k--; }
      v[k] = x;
      delay(5);
    }
    rest = v[7];
  }
  touch_rest = rest;
  if (touch_mode == TM_TTP223 || rest < TOUCH_REST_MIN) {
    touch_active = TM_TTP223;
    pinMode(32, INPUT);                 // deja el modo táctil del pin
    touch_threshold = 1;
  } else {
    touch_active = TM_CABLE;
    touch_threshold = rest * 80 / 100;
  }
}

// Una lectura del táctil para el antirrebote de loop(): menor que touch_threshold = tocando.
// En TTP223 devuelve 0 (tocando) o 1, con digitalRead: touchRead devolvería el pin al modo táctil.
inline int touchSample() {
  if (TOUCH_SELECTABLE && touch_active == TM_TTP223) return digitalRead(32) == HIGH ? 0 : 1;
  return touchRead(32);
}
// touch_raw de /api/status: en TTP223 el nivel del pin (HIGH = tocando), nunca touchRead
inline int touchRaw() {
  if (TOUCH_SELECTABLE && touch_active == TM_TTP223) return digitalRead(32);
  return touchRead(32);
}

// Diagnóstico de memoria (/api/status). fw_image_bytes se calcula UNA vez al arrancar:
// ESP.getSketchSize() verifica la imagen entera y pararía el bucle en cada petición.
uint32_t fw_image_bytes = 0;

// Datos de Claude: estado y cuenta atrás calculada en el propio dispositivo
enum ClaudeDataState { CLAUDE_WAITING, CLAUDE_ACTIVE, CLAUDE_STALE };

// Segundos desde el último /api/update (-1 si nunca)
long claudeSecondsSinceUpdate() {
  if (!datos_recibidos) return -1;
  return (long)((millis() - lastDataReceived) / 1000UL);   // unsigned: seguro con el desbordamiento de millis()
}

ClaudeDataState claudeDataState() {
  long ago = claudeSecondsSinceUpdate();
  if (ago < 0) return CLAUDE_WAITING;
  return ((unsigned long)ago <= CLAUDE_STALE_S) ? CLAUDE_ACTIVE : CLAUDE_STALE;
}

const char* claudeDataStateName() {
  switch (claudeDataState()) {
    case CLAUDE_ACTIVE: return "active";
    case CLAUDE_STALE:  return "stale";
    default:            return "waiting";
  }
}

// Segundos que faltan ahora para un reinicio recibido como reset_s (-1 = desconocido; mínimo 0)
long claudeRemaining(int reset_s) {
  if (reset_s < 0 || !datos_recibidos) return -1;
  unsigned long elapsed = (millis() - lastDataReceived) / 1000UL;
  if (elapsed >= (unsigned long)reset_s) return 0;
  return (long)((unsigned long)reset_s - elapsed);
}

// ============================================================
// Home Assistant
// ============================================================
bool          ha_image_ready  = false;   // hay imagen en SPIFFS
// /doUpload (diagnóstico): subidas completas, descartadas (cortadas o no JPEG) y la última
unsigned long ha_uploads           = 0;
unsigned long ha_uploads_bad       = 0;
unsigned long ha_last_upload_ms    = 0;   // millis() de la última completa (0 = ninguna)
size_t        ha_last_upload_bytes = 0;
// Sin parpadeo: CRC32 + tamaño del archivo actual y de la imagen que está en pantalla (solo
// RAM). geekmagic-hacs reenvía la misma imagen cada 10 s: si es idéntica a la mostrada y ya
// estamos en Home Assistant, no se redibuja. Tras reiniciar no se conoce: se dibuja la primera.
uint32_t      ha_file_crc       = 0;
size_t        ha_file_bytes     = 0;
bool          ha_file_crc_ok    = false;  // ha_file_crc corresponde al archivo actual
uint32_t      ha_drawn_crc      = 0;
size_t        ha_drawn_bytes    = 0;
bool          ha_drawn_ok       = false;  // la pantalla muestra esa imagen (Home Assistant)
unsigned long ha_redraw_skipped = 0;

// Imagen de Home Assistant: dos archivos que se alternan. Cada subida se escribe en el que NO
// es el actual y solo pasa a ser el actual si termina completa y es JPEG. Nada de rename ni
// de borrar el actual (en la SPIFFS de fábrica, total 3.546.881 bytes, rename falló y dejó
// el Pulse sin imagen en la 3.8.5). Índice 2: /ha.jpg de versiones anteriores, que se usa
// hasta la primera subida buena y entonces se borra.
const char* const HA_FILES[3] = { "/ha_a.jpg", "/ha_b.jpg", "/ha.jpg" };
int8_t      ha_cur        = -1;    // índice en HA_FILES del archivo actual; -1 = ninguno
const char* ha_last_error = "";    // último fallo de /doUpload: write, not_jpeg, aborted, open
// El actual también en RTC: sobrevive a reinicios por software, watchdog o panic sin escribir
// en flash (cambia en cada subida, cada 10 s; en Preferences serían ~8.600 escrituras al día)
RTC_NOINIT_ATTR uint32_t rtc_ha_cur;
const uint32_t RTC_HA_MAGIC = 0x48410000UL;   // "HA" + índice en el byte bajo
unsigned long lastHaReceived  = 0;       // millis() del último /doUpload
int           ha_timeout      = 0;       // segundos antes de volver (0 = indefinido)
AppState      ha_prev_state   = STATE_MENU;
bool          ha_stay         = false;   // "Stay on Home Assistant": sin auto-switch desde HA (Preferences "ha_stay")

// Aviso de HA (/set?timeout=N + /open-app?id=2, en cualquier orden). Si llega con Home
// Assistant ya en pantalla, al acabar el timeout se queda en HA en vez de volver a
// ha_prev_state. ha_open_ms distingue el orden inverso desde otra pantalla: /open-app?id=2
// acaba de ENTRAR en HA y el /set?timeout que llega justo después es del mismo aviso.
bool          ha_alert_from_ha = false;
unsigned long ha_open_ms       = 0;      // millis() del último /open-app?id=2 que entró en HA desde otra pantalla
const unsigned long HA_ALERT_PAIR_MS = 10000;   // las dos llamadas de un aviso llegan seguidas

// Aviso de Home Assistant con GET /alert?s=N. geekmagic-hacs sube su imagen cada 10 s y
// geekmagic.notify solo cambia esa imagen durante `duration` s (mismo nombre, hasta 10 s de
// retraso), así que /set?timeout no sirve para avisos. /alert arma el aviso sin cambiar de
// pantalla; la siguiente imagen de /doUpload dentro de la ventana abre Home Assistant, y a
// los N s de la llamada (no de las imágenes) se vuelve a la pantalla de origen.
bool          alert_armed     = false;
bool          alert_shown     = false;   // la imagen del aviso llegó y abrió (o refrescó) HA
bool          alert_switch    = false;   // hubo un cambio real de uso durante el aviso: se decide al final
unsigned long alert_start_ms  = 0;
unsigned long alert_dur_ms    = 0;
AppState      alert_origin    = STATE_SCREENSAVER;
const int     ALERT_DEFAULT_S = 20;
const int     ALERT_MAX_S     = 120;

bool alertInWindow() { return alert_armed && millis() - alert_start_ms < alert_dur_ms; }
// Aviso en pantalla: tiene prioridad sobre el auto-switch a Claude
bool alertShowing()  { return alertInWindow() && alert_shown && currentState == STATE_HOMEASSISTANT; }
long alertRemainingS() {
  if (!alertInWindow()) return 0;
  unsigned long left = alert_dur_ms - (millis() - alert_start_ms);
  return (long)((left + 999UL) / 1000UL);
}

// Diagnóstico (/api/status): último cambio de pantalla hecho por goToState
bool          lt_valid        = false;
AppState      lt_from         = STATE_SCREENSAVER;
AppState      lt_to           = STATE_SCREENSAVER;
const char*   lt_reason       = "";
unsigned long lt_ms           = 0;

// ============================================================
// Zona horaria — nombre IANA + cadena POSIX TZ (con horario de verano)
// Tabla completa generada por tools/gen_tz.py (posix_tz_db, MIT)
// ============================================================
#include "tz_zones.h"
const int TZ_COUNT = sizeof(TZ_ZONES) / sizeof(TZ_ZONES[0]);
const char* TZ_DEFAULT = "Europe/Madrid";

char tz_name[40] = "Europe/Madrid";

// Devuelve la cadena POSIX de una zona, o NULL si no está en la tabla
const char* tzPosix(const char* name) {
  for (int i = 0; i < TZ_COUNT; i++) {
    if (strcmp(TZ_ZONES[i].name, name) == 0) return TZ_ZONES[i].posix;
  }
  return NULL;
}

// Aplica tz_name al reloj del sistema (localtime)
void applyTimezone() {
  const char* posix = tzPosix(tz_name);
  if (!posix) {
    strlcpy(tz_name, TZ_DEFAULT, sizeof(tz_name));
    posix = tzPosix(tz_name);
  }
  setenv("TZ", posix, 1);
  tzset();
}

// Startup y apps activables. Clock (app_ss_on) está siempre activa. Claude, Home Assistant,
// Picture y Ticker vienen apagadas: sin clave guardada, false. Focus viene encendida.
int  startup_app   = 0;   // 0=Clock, 1=Claude, 2=HomeAssistant, 3=Picture, 4=Ticker, 5=Focus, 6=Gráfica (ids de /open-app)
bool app_ss_on     = true;
bool app_claude_on = false;
bool app_ha_on     = false;
bool app_pic_on    = false;
bool app_ticker_on = false;   // Preferences "app_ticker_on"
bool app_focus_on  = true;    // Preferences "app_focus_on" (sin clave: encendida)
extern bool app_graph_on;     // Gráfica (chart.h), Preferences "app_graph_on" (sin clave: apagada)

// Focus (concentración). Sin clave guardada, los valores por defecto: 25 min al entrar,
// tiempos 15/25/45/60 y 5 min de descanso. Preferences "focus_def", "focus_times" (bytes,
// hasta 6, 1..180) y "focus_break" (0 = sin descanso, máximo 60).
const int FOCUS_MAX_TIMES = 6;
const int FOCUS_MIN_MIN   = 1;
const int FOCUS_MAX_MIN   = 180;
const int FOCUS_MAX_BREAK = 60;
uint8_t focus_def    = 25;
uint8_t focus_times[FOCUS_MAX_TIMES] = { 15, 25, 45, 60 };
uint8_t focus_ntimes = 4;
uint8_t focus_break  = 5;
// Fase de Focus (solo RAM). FX_RUN, FX_PAUSE y FX_BREAK = sesión en curso: sin auto-switch
// a Claude; un aviso de Home Assistant se muestra y la cuenta atrás sigue.
enum FocusPhase : uint8_t { FX_IDLE, FX_CHOOSE, FX_RUN, FX_PAUSE, FX_BREAK };
FocusPhase fx_phase = FX_IDLE;
bool focusActive() { return fx_phase == FX_RUN || fx_phase == FX_PAUSE || fx_phase == FX_BREAK; }

// Picture: biblioteca de imágenes en SPIFFS, /pic/NN.jpg (NN = 00..23)
const int    PIC_MAX       = 24;            // imágenes como máximo
const size_t PIC_MAX_BYTES = 150 * 1024;    // por imagen
const size_t PIC_RESERVE   = 1024 * 1024;   // SPIFFS libre que se deja siempre (imágenes de HA y margen)
uint32_t pic_mask     = 0;                  // bit n = existe /pic/NN.jpg
int      pic_interval = 30;                 // segundos entre imágenes (Preferences "pic_interval", 5..3600)
uint8_t  pic_transition = 1;                // 1 = Fade (por defecto), 0 = None (Preferences "pic_trans")
bool     pic_auto     = true;               // Auto display: pase automático (Preferences "pic_auto")

int picCount() { return __builtin_popcount(pic_mask); }

void picPath(int n, char* out, size_t len) { snprintf(out, len, "/pic/%02d.jpg", n); }

// Al arrancar: qué imágenes hay en SPIFFS
void picScan() {
  pic_mask = 0;
  char path[16];
  for (int n = 0; n < PIC_MAX; n++) {
    picPath(n, path, sizeof(path));
    if (SPIFFS.exists(path)) pic_mask |= (1UL << n);
  }
}

bool appEnabled(AppState s) {
  switch (s) {
    case STATE_CLAUDE:        return app_claude_on;
    case STATE_HOMEASSISTANT: return app_ha_on;
    case STATE_PICTURE:       return app_pic_on;
    case STATE_TICKER:        return app_ticker_on;
    case STATE_FOCUS:         return app_focus_on;
    case STATE_CHART:         return app_graph_on;
    default:                  return true;     // Clock y menú
  }
}

// id de /open-app y startup_app -> estado (STATE_MENU = id no válido)
AppState appIdState(int id) {
  switch (id) {
    case 0:  return STATE_SCREENSAVER;
    case 1:  return STATE_CLAUDE;
    case 2:  return STATE_HOMEASSISTANT;
    case 3:  return STATE_PICTURE;
    case 4:  return STATE_TICKER;
    case 5:  return STATE_FOCUS;
    case 6:  return STATE_CHART;
    default: return STATE_MENU;
  }
}

// Menú dinámico: apps activas en orden fijo Clock, Claude, Home Asst., Picture, Ticker, Chart, Focus. Devuelve cuántas.
const int APP_COUNT = 7;
int menuApps(AppState* out) {
  int n = 0;
  out[n++] = STATE_SCREENSAVER;
  if (app_claude_on) out[n++] = STATE_CLAUDE;
  if (app_ha_on)     out[n++] = STATE_HOMEASSISTANT;
  if (app_pic_on)    out[n++] = STATE_PICTURE;
  if (app_ticker_on) out[n++] = STATE_TICKER;
  if (app_graph_on)  out[n++] = STATE_CHART;
  if (app_focus_on)  out[n++] = STATE_FOCUS;
  return n;
}

int menuCount() {
  AppState a[APP_COUNT];
  return menuApps(a);
}

AppState menuState(int i) {
  AppState a[APP_COUNT];
  int n = menuApps(a);
  return (i >= 0 && i < n) ? a[i] : STATE_SCREENSAVER;
}

// Pantalla en reposo: Picture si está elegida, activa y con imágenes; Home Assistant o Ticker
// si están elegidas y activas; si no, Clock
AppState idleState() {
  if (idle_screen == 1 && app_pic_on && picCount() > 0) return STATE_PICTURE;
  if (idle_screen == 2 && app_ha_on) return STATE_HOMEASSISTANT;   // sin imagen: "Waiting for image..."
  if (idle_screen == 3 && app_ticker_on) return STATE_TICKER;      // descargas: las reglas de tickerLoop()
  return STATE_SCREENSAVER;
}

bool isIdleScreen(AppState s) { return s == STATE_SCREENSAVER || s == STATE_PICTURE; }

// ============================================================
// Watchdog y rastro de actividad (diagnóstico de cuelgues)
// ============================================================
// Task watchdog de la tarea de loop(): si loop() no vuelve en WDT_TIMEOUT_MS, el ESP32 se
// reinicia con reset_reason "task_wdt". El core lo alimenta antes de cada vuelta de loop();
// wdtFeed() lo alimenta además dentro de lo que puede tardar varios segundos seguidos
// (subidas por trozos, peticiones HTTP, espera del Wi-Fi).
const uint32_t WDT_TIMEOUT_MS = 30000;
bool wdt_on = false;
inline void wdtFeed() { if (wdt_on) esp_task_wdt_reset(); }

void wdtStart() {
  esp_task_wdt_config_t cfg = {};
  cfg.timeout_ms     = WDT_TIMEOUT_MS;
  cfg.idle_core_mask = (1 << 0);     // como el core: sigue vigilando la tarea idle del núcleo 0
  cfg.trigger_panic  = true;         // reinicia (sin esto solo lo escribiría en el log serie)
  if (esp_task_wdt_reconfigure(&cfg) != ESP_OK) Serial.println("WDT reconfigure failed");
  enableLoopWDT();                   // añade la tarea de loop(); el core la alimenta en cada vuelta
  wdt_on = true;
}

// Qué estaba haciendo el Pulse. Vive en RTC_NOINIT: sobrevive a un reinicio por watchdog o
// panic (no a un corte de luz) y no se escribe en flash. El número mágico y la comprobación
// evitan mostrar basura tras un corte de luz.
enum TraceStep : uint8_t {
  TR_BOOT, TR_LOOP, TR_DRAW_CLOCK, TR_DRAW_CLAUDE, TR_DRAW_HA, TR_DRAW_PICTURE, TR_DRAW_MENU,
  TR_WEATHER, TR_HTTP, TR_HA_UPLOAD, TR_PIC_UPLOAD, TR_OTA, TR_DRAW_TICKER, TR_TICKER_FETCH, TR_UPDATE_CHECK,
  TR_DRAW_FOCUS, TR_DRAW_CHART, TR_CHART_FETCH, TR_COUNT
};
static const char* const TRACE_NAMES[TR_COUNT] = {
  "boot", "loop", "draw_clock", "draw_claude", "draw_ha", "draw_picture", "draw_menu",
  "weather", "http", "ha_upload", "pic_upload", "ota", "draw_ticker", "ticker_fetch", "update_check",
  "draw_focus", "draw_chart", "chart_fetch"
};
const uint32_t TRACE_MAGIC = 0x4C545243;   // "LTRC"
struct RtcTrace {
  uint32_t magic;
  uint32_t check;
  uint32_t uptime_s;
  uint8_t  step;
  char     detail[27];                   // endpoint HTTP, p. ej. "/doUpload"
};
RTC_NOINIT_ATTR RtcTrace rtc_trace;

static uint32_t traceCheck() {
  return rtc_trace.magic ^ rtc_trace.uptime_s ^ ((uint32_t)rtc_trace.step << 24) ^ 0xA5A5A5A5UL;
}
void traceSet(uint8_t step) {
  rtc_trace.step     = step;
  rtc_trace.uptime_s = millis() / 1000UL;
  rtc_trace.check    = traceCheck();
}
void traceDetail(const char* d) { strlcpy(rtc_trace.detail, d ? d : "", sizeof(rtc_trace.detail)); }
void traceLoop() { rtc_trace.detail[0] = '\0'; traceSet(TR_LOOP); }

// Marca un paso mientras dura el bloque y al salir deja el que había
struct TraceScope {
  uint8_t prev;
  explicit TraceScope(uint8_t s) : prev(rtc_trace.step) { traceSet(s); }
  ~TraceScope() { traceSet(prev < TR_COUNT ? prev : TR_LOOP); }
};

// Último cuelgue (solo si el arranque fue por task_wdt, int_wdt o panic)
bool     crash_valid    = false;
char     crash_step[40] = "";
uint32_t crash_uptime_s = 0;

// Llamar lo primero en setup(): recoge el rastro del cuelgue anterior y empieza uno nuevo
void traceBoot() {
  esp_reset_reason_t rr = esp_reset_reason();
  bool crashed = rr == ESP_RST_TASK_WDT || rr == ESP_RST_INT_WDT || rr == ESP_RST_PANIC;
  if (crashed && rtc_trace.magic == TRACE_MAGIC && rtc_trace.step < TR_COUNT &&
      rtc_trace.check == traceCheck()) {
    char det[sizeof(rtc_trace.detail)];
    size_t k = 0;
    for (size_t i = 0; i < sizeof(rtc_trace.detail) - 1 && rtc_trace.detail[i]; i++) {
      char c = rtc_trace.detail[i];
      if (isalnum((unsigned char)c) || c == '/' || c == '-' || c == '_' || c == '.') det[k++] = c;
    }
    det[k] = '\0';
    if (k) snprintf(crash_step, sizeof(crash_step), "%s %s", TRACE_NAMES[rtc_trace.step], det);
    else   strlcpy(crash_step, TRACE_NAMES[rtc_trace.step], sizeof(crash_step));
    crash_uptime_s = rtc_trace.uptime_s;
    crash_valid    = true;
  }
  rtc_trace.magic     = TRACE_MAGIC;
  rtc_trace.detail[0] = '\0';
  traceSet(TR_BOOT);
}

// Auto-switch a Claude ("Show Claude when usage changes"): desde Clock, Picture y Ticker, y
// desde Home Assistant salvo con "Stay on Home Assistant". Nunca desde el menú (quien navega)
// ni desde Claude. Al volver de Claude por el timeout se va a idleState(), como siempre.
// Focus: nunca (se está eligiendo o concentrando), ni desde Home Assistant mientras haya una
// sesión de Focus en curso (un aviso llegado durante la sesión vuelve a Focus).
bool canAutoSwitchFrom(AppState s) {
  if (focusActive()) return false;
  if (s == STATE_SCREENSAVER || s == STATE_PICTURE || s == STATE_TICKER) return true;
  if (s == STATE_HOMEASSISTANT) return !ha_stay;
  return false;
}

// Nombre de cada pantalla para /api/status
const char* stateName(AppState s) {
  switch (s) {
    case STATE_SCREENSAVER:   return "clock";
    case STATE_CLAUDE:        return "claude";
    case STATE_MENU:          return "menu";
    case STATE_HOMEASSISTANT: return "home_assistant";
    case STATE_PICTURE:       return "picture";
    case STATE_TICKER:        return "ticker";
    case STATE_FOCUS:         return "focus";
    case STATE_CLAUDECODE:    return "claude_code";
    case STATE_CHART:         return "chart";
    case STATE_NIGHT:         return "night";
  }
  return "unknown";
}

// SPIFFS: usedBytes() ha llegado a devolver más que totalBytes() (4294236384 con un total
// de 3546881) y total - used desbordaba. "used" se limita al total y "free" nunca baja de
// cero; el valor real sale en /api/status (spiffs_used_raw) y en el log serie.
size_t spiffsUsed() {
  size_t total = SPIFFS.totalBytes(), used = SPIFFS.usedBytes();
  if (used <= total) return used;
  static size_t warned = 0;
  if (used != warned) {
    warned = used;
    Serial.printf("SPIFFS: usedBytes %u > totalBytes %u\n", (unsigned)used, (unsigned)total);
  }
  return total;
}
size_t spiffsFree() { return SPIFFS.totalBytes() - spiffsUsed(); }

// Borra un archivo solo si existe (remove() de uno que no existe deja un error en el log)
void spiffsDrop(const char* path) { if (SPIFFS.exists(path)) SPIFFS.remove(path); }

const char* haCurPath() { return ha_cur >= 0 ? HA_FILES[ha_cur] : nullptr; }

void haSetCur(int8_t i) {
  ha_cur         = i;
  ha_image_ready = i >= 0;
  rtc_ha_cur     = RTC_HA_MAGIC | (uint8_t)i;
}

// 0 = no existe o no empieza por FF D8; 1 = empieza por FF D8; 2 = además termina en FF D9
// (completa). Solo se usa al arrancar.
uint8_t haFileState(const char* path) {
  if (!SPIFFS.exists(path)) return 0;
  File f = SPIFFS.open(path, FILE_READ);
  if (!f) return 0;
  size_t  sz = f.size();
  uint8_t a[2] = {0, 0}, b[2] = {0, 0};
  uint8_t st = 0;
  if (sz >= 4 && f.read(a, 2) == 2 && a[0] == 0xFF && a[1] == 0xD8) {
    st = 1;
    if (f.seek(sz - 2) && f.read(b, 2) == 2 && b[0] == 0xFF && b[1] == 0xD9) st = 2;
  }
  f.close();
  return st;
}

// Al arrancar: el actual es el que dice la RTC (si sigue siendo válido); si no (tras un corte
// de luz), el válido de los dos, prefiriendo uno completo. Sin ninguno, /ha.jpg de versiones
// anteriores. /ha.tmp de la 3.8.5 se borra.
void haBootSelect() {
  spiffsDrop("/ha.tmp");
  uint8_t st[2] = { haFileState(HA_FILES[0]), haFileState(HA_FILES[1]) };
  int8_t pick = -1;
  if ((rtc_ha_cur & 0xFFFFFF00UL) == RTC_HA_MAGIC) {
    uint8_t r = rtc_ha_cur & 0xFF;
    if (r < 2 && st[r]) pick = r;
  }
  if (pick < 0 && (st[0] || st[1])) pick = (st[1] > st[0]) ? 1 : 0;
  if (pick >= 0)                       spiffsDrop(HA_FILES[2]);   // ya hay una más reciente
  else if (haFileState(HA_FILES[2]))   pick = 2;
  haSetCur(pick);
}

// Focus: lee y valida los ajustes (sin clave o fuera de rango: valores por defecto)
void focusLoadPrefs() {
  focus_def = prefs.getUChar("focus_def", 25);
  if (focus_def < FOCUS_MIN_MIN || focus_def > FOCUS_MAX_MIN) focus_def = 25;
  focus_break = prefs.getUChar("focus_break", 5);
  if (focus_break > FOCUS_MAX_BREAK) focus_break = 5;
  uint8_t buf[FOCUS_MAX_TIMES];
  size_t n = prefs.isKey("focus_times") ? prefs.getBytes("focus_times", buf, sizeof(buf)) : 0;
  uint8_t k = 0;
  for (size_t i = 0; i < n && i < (size_t)FOCUS_MAX_TIMES; i++) {
    if (buf[i] >= FOCUS_MIN_MIN && buf[i] <= FOCUS_MAX_MIN) focus_times[k++] = buf[i];
  }
  if (k == 0) {
    const uint8_t def[4] = { 15, 25, 45, 60 };
    memcpy(focus_times, def, sizeof(def));
    k = 4;
  }
  focus_ntimes = k;
}

void loadPrefs() {
  prefs.begin("pulse", false);
  brightness   = prefs.getInt("brightness",  128);
  ss_enabled   = prefs.getBool("ss_en",      false);
  ss_timeout   = prefs.getInt("ss_timeout",  10);
  clk_hour12   = prefs.getBool("hour12",     false);
  clk_date_fmt = prefs.getUChar("date_fmt",  0);
  if (clk_date_fmt > 2) clk_date_fmt = 0;
  idle_screen  = prefs.getUChar("idle_screen", 0);
  if (idle_screen > 3) idle_screen = 0;
  ss_lat       = prefs.getFloat("ss_lat",    0.0);
  ss_lon       = prefs.getFloat("ss_lon",    0.0);
  strlcpy(ss_city, prefs.getString("ss_city", "").c_str(), sizeof(ss_city));
  setCountryCode(ss_cc, prefs.getString("ss_cc", "").c_str());
  startup_app   = prefs.getInt("startup_app",    0);
  app_ss_on     = true;     // Clock no se puede desactivar
  app_claude_on = prefs.getBool("app_claude_on", false);
  app_ha_on     = prefs.getBool("app_ha_on",     false);
  app_pic_on    = prefs.getBool("app_pic_on",    false);
  app_ticker_on = prefs.getBool("app_ticker_on", false);
  app_focus_on  = prefs.getBool("app_focus_on",  true);
  if (TOUCH_SELECTABLE) {
    touch_mode = prefs.getUChar("touch_mode", TM_AUTO);
    if (touch_mode > TM_CABLE) touch_mode = TM_AUTO;
  }
  focusLoadPrefs();
  pic_interval  = constrain(prefs.getInt("pic_interval", 30), 5, 3600);
  pic_transition = prefs.getUChar("pic_trans", 1) ? 1 : 0;
  pic_auto      = prefs.getBool("pic_auto", true);
  ha_stay       = prefs.getBool("ha_stay", false);
  show_fable    = prefs.getBool("show_fable", true);
  auto_switch   = prefs.getBool("auto_sw", true);
  cc_on         = prefs.getBool("cc_on",    true);
  cc_alert_on   = prefs.getBool("cc_alert", true);
  cc_done_on    = prefs.getBool("cc_done",  true);
  if (prefs.isKey("lang")) {           // sin clave (p. ej. ajustes de 3.13.0): automático
    String v = prefs.getString("lang", "");
    if (v.length() < sizeof(ui_lang) && uiLangValid(v.c_str())) strlcpy(ui_lang, v.c_str(), sizeof(ui_lang));
  }
  if (prefs.isKey("lang_seen")) {
    String v = prefs.getString("lang_seen", "");
    if (v.length() < sizeof(ui_lang_seen) && uiLangValid(v.c_str())) strlcpy(ui_lang_seen, v.c_str(), sizeof(ui_lang_seen));
  }

  // Zona horaria: "tz_name"; migración desde el antiguo "tz_horas" (1 = Madrid, 0 = Londres)
  if (prefs.isKey("tz_name")) {
    strlcpy(tz_name, prefs.getString("tz_name", TZ_DEFAULT).c_str(), sizeof(tz_name));
  } else if (prefs.isKey("tz_horas")) {
    int h = prefs.getInt("tz_horas", 1);
    strlcpy(tz_name, (h == 0) ? "Europe/London" : TZ_DEFAULT, sizeof(tz_name));
    prefs.putString("tz_name", tz_name);
  } else {
    strlcpy(tz_name, TZ_DEFAULT, sizeof(tz_name));
  }
  if (!tzPosix(tz_name)) strlcpy(tz_name, TZ_DEFAULT, sizeof(tz_name));
}
