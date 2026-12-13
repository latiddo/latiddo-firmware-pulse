// SPDX-License-Identifier: PolyForm-Noncommercial-1.0.0
// Copyright (c) 2026 Latiddo (hola@latiddo.com)
#include <WiFi.h>
#include <WebServer.h>
#include <DNSServer.h>
#include <TFT_eSPI.h>
#include <HTTPClient.h>
#include <ArduinoJson.h>
#include <SPIFFS.h>
#include <ESPmDNS.h>
#include <esp_mac.h>

// Módulos
#include "config.h"
#include "screen.h"
#include "ticker.h"
#include "chart.h"   // Gráfica: velas de Binance (usa net_https.h y ticker.h)
#include "focus.h"
#include "update_check.h"
#include "cc_status.h"   // Claude Code en vivo (hooks): /claude-state, aviso y Done
#include "night.h"       // modo noche: duerme de night_start a night_end
#include "portal.h"

TFT_eSPI tft = TFT_eSPI();
WebServer server(80);
DNSServer dns;
bool apMode = false;

// ============================================================
// fetchWeather — llama a Open-Meteo y actualiza ss_feels_like,
// ss_temp, ss_hum, ss_wcode y ss_tmax
// ============================================================
void fetchWeather() {
  weatherRefresh = false;
  if (ss_lat == 0.0 && ss_lon == 0.0) return;
  if (WiFi.status() != WL_CONNECTED) return;
  TraceScope tr(TR_WEATHER);

  HTTPClient http;
  char url[360];
  snprintf(url, sizeof(url),
    "http://api.open-meteo.com/v1/forecast"
    "?latitude=%.4f&longitude=%.4f"
    "&current=temperature_2m,relative_humidity_2m,apparent_temperature,weather_code"
    "&daily=temperature_2m_max&forecast_days=1"
    "&timezone=auto",
    ss_lat, ss_lon);

  http.begin(url);
  http.setTimeout(5000);
  http.setConnectTimeout(3000);
  wdtFeed();
  int code = http.GET();
  wdtFeed();
  if (code == 200) {
    StaticJsonDocument<1024> doc;
    DeserializationError err = deserializeJson(doc, http.getString());
    if (err) { http.end(); return; }
    ss_feels_like = doc["current"]["apparent_temperature"] | -999.0f;
    ss_temp       = doc["current"]["temperature_2m"]       | -999.0f;
    ss_hum        = doc["current"]["relative_humidity_2m"] | -1;
    ss_wcode      = doc["current"]["weather_code"]         | -1;
    ss_tmax       = doc["daily"]["temperature_2m_max"][0]  | -999.0f;
  }
  http.end();
}

// ============================================================
// geocodeCity — convierte nombre de ciudad a lat/lon y código de país
// cc: buffer de 3 bytes (2 letras en mayúsculas + '\0'); "" si no hay
// ============================================================
bool geocodeCity(const char* city, float &lat, float &lon, char* cc) {
  if (cc) cc[0] = '\0';
  if (WiFi.status() != WL_CONNECTED) return false;

  HTTPClient http;
  char url[400];
  snprintf(url, sizeof(url),
    "https://geocoding-api.open-meteo.com/v1/search?name=%s&count=1&language=en&format=json",
    urlEncode(city).c_str());

  http.begin(url);
  http.setTimeout(5000);
  http.setConnectTimeout(3000);
  wdtFeed();
  int code = http.GET();
  wdtFeed();
  if (code == 200) {
    StaticJsonDocument<1024> doc;
    DeserializationError err = deserializeJson(doc, http.getString());
    if (err) { http.end(); return false; }
    if (doc["results"].size() > 0) {
      lat = doc["results"][0]["latitude"]  | 0.0f;
      lon = doc["results"][0]["longitude"] | 0.0f;
      if (cc) setCountryCode(cc, doc["results"][0]["country_code"] | "");
      http.end();
      return true;
    }
  }
  http.end();
  return false;
}

// ============================================================
// setup
// ============================================================
void setup() {
  traceBoot();   // lo primero: rastro del cuelgue anterior, si lo hubo
  Serial.begin(115200);

  // Cargar preferencias guardadas
  loadPrefs();
  touchApply();        // esp32-4mb: TTP223 o cable (touch_mode); en la SmallTV no hace nada
  tickerLoadPrefs();   // filas, divisa, fuente y último dato de Alpha Vantage
  chartLoadPrefs();    // Gráfica: app_graph_on, pares, intervalo y rotación
  nightLoadPrefs();    // modo noche: night_on, night_start, night_end, night_brt

  // Pantalla
  tft.init();
  // Gamma del panel: con la curva por defecto este modelo muestra los tonos oscuros y
  // medios demasiado claros; GAMSET (0x26) = 0x08 (gamma 1.0) lo corrige.
  tft.writecommand(0x26);
  tft.writedata(0x08);
  ledcAttach(25, 5000, 8);
  blWrite(brightness);
  tft.setRotation(0);
  tft.setTextWrap(false);
  bootSplashDraw();   // corazón del logo, "Latiddo." y la versión; late mientras conecta el Wi-Fi

  // SPIFFS
  if (!SPIFFS.begin(true)) {
    Serial.println("SPIFFS mount failed");
  }

  // Imagen de Home Assistant guardada: /ha_a.jpg o /ha_b.jpg (o /ha.jpg de versiones anteriores)
  haBootSelect();
  picScan();   // imágenes de Picture (/pic/NN.jpg)
  fw_image_bytes = ESP.getSketchSize();   // diagnóstico: tamaño del firmware en ejecución

  // Watchdog: después de montar SPIFFS (formatearlo la primera vez puede tardar más que el
  // margen) y antes del Wi-Fi
  wdtStart();

  // WiFi
  // Hostname (DHCP y mDNS): "latiddo-" + 4 últimos hex de la MAC, p. ej. latiddo-a1b2.
  // Se fija antes de arrancar el Wi-Fi para que el router también lo vea.
  uint8_t mac[6] = {0};
  esp_read_mac(mac, ESP_MAC_WIFI_STA);
  snprintf(device_hostname, sizeof(device_hostname), "%s-%02x%02x", DEVICE_ID, mac[4], mac[5]);
  WiFi.setHostname(device_hostname);

  // Intentar conectar con las credenciales guardadas (máx. 15 s). Mientras, el corazón late
  // (~2,8 s); si el Wi-Fi tarda más, "Connecting WiFi..." debajo. Si conecta antes, el
  // latido termina igual (como mucho ~2,8 s desde aquí).
  WiFi.mode(WIFI_STA);
  WiFi.begin();
  bootSplashStart();
  unsigned long wifiStart = millis();
  bool wifiNote = false;
  while (WiFi.status() != WL_CONNECTED && millis() - wifiStart < 15000UL) {
    if (bootSplashTick()) {
      delay(10);
    } else {
      if (!wifiNote) { bootSplashNote("Connecting WiFi..."); wifiNote = true; }
      delay(250);
    }
    wdtFeed();
  }
  while (bootSplashTick()) {
    delay(10);
    wdtFeed();
  }

  if (WiFi.status() != WL_CONNECTED) {
    // Modo AP con nuestra propia página (index_html)
    WiFi.mode(WIFI_AP_STA);
    WiFi.softAP(productName().c_str(), "12345678");
    dns.start(53, "*", WiFi.softAPIP());
    apMode = true;

    tft.fillScreen(TFT_BLACK);
    tft.setTextColor(TFT_WHITE, TFT_BLACK);
    // Font 2 explícita (16 px de alto por cada punto de tamaño). Etiquetas a tamaño 1 (16 px)
    // y valores a tamaño 2 (32 px): grupos de 16 + 2 + 32 = 50 px con 14 px entre grupos,
    // 178 px en total, centrados en vertical (y 31..208). Ninguna línea pisa a otra (antes,
    // con la Font 2 a tamaño 2 en las etiquetas y 22 px entre líneas, cada valor tapaba la
    // mitad de abajo de su etiqueta: "Cnnnert tn:"). "Latiddo Pulse" a tamaño 2: 166 px.
    tft.setTextFont(2);
    tft.setTextSize(1);
    tft.setCursor(20, 31);  tft.print("Connect to:");
    tft.setCursor(20, 95);  tft.print("Password:");
    tft.setCursor(20, 159); tft.print("Open:");
    tft.setTextSize(2);
    tft.setCursor(20, 49);  tft.print(productName());
    tft.setCursor(20, 113); tft.print("12345678");
    tft.setCursor(20, 177); tft.print("192.168.4.1");
    tft.setTextSize(1);

    setupRoutes();
    return;
  }

  // Ciudad guardada sin coordenadas (p. ej. desde el modo AP) o sin país
  // (configuraciones anteriores): geocodificar ahora
  if (strlen(ss_city) > 0 && ((ss_lat == 0.0 && ss_lon == 0.0) || ss_cc[0] == '\0')) {
    float lat = 0, lon = 0;
    char cc[3] = "";
    if (geocodeCity(ss_city, lat, lon, cc)) {
      // Si ya había coordenadas (elegidas en el buscador del portal) se respetan
      if (ss_lat == 0.0 && ss_lon == 0.0) {
        ss_lat = lat;
        ss_lon = lon;
        prefs.putFloat("ss_lat", ss_lat);
        prefs.putFloat("ss_lon", ss_lon);
      }
      strlcpy(ss_cc, cc, sizeof(ss_cc));
      prefs.putString("ss_cc", ss_cc);
    }
  }

  // WiFi OK
  tft.fillScreen(TFT_BLACK);
  tft.setTextColor(TFT_GREEN, TFT_BLACK);
  // Font 2 explícita: "WiFi OK!" a tamaño 3 (48 px, y 70..117), "Open:" a tamaño 2 (32 px,
  // y 120..151) y la IP a tamaño 2 en y 156 (156..187), sin tocar "Open:". La IP más larga
  // (255.255.255.255) mide 222 px: si desde x 20 no cabe en 240 px, se centra.
  tft.setTextFont(2);
  tft.setTextSize(3);
  tft.setCursor(20, 70);
  tft.print("WiFi OK!");
  tft.setTextColor(TFT_WHITE, TFT_BLACK);
  tft.setTextSize(2);
  tft.setCursor(20, 120);
  tft.print("Open:");
  tft.setTextColor(tft.color565(255, 176, 0), TFT_BLACK);
  tft.setTextSize(2);
  {
    String ip = WiFi.localIP().toString();
    int w = tft.textWidth(ip);
    tft.setCursor(20 + w <= 240 ? 20 : (240 - w) / 2, 156);
    tft.print(ip);
  }
  wdtFeed();
  delay(8000);
  wdtFeed();
  tft.setTextSize(1);

  // NTP + zona horaria guardada (tz_name, con horario de verano)
  // configTime() reescribe TZ a UTC, así que applyTimezone() va después
  configTime(0, 0, "pool.ntp.org", "time.nist.gov");
  applyTimezone();

  // TJpg_Decoder
  TJpgDec.setSwapBytes(true);
  TJpgDec.setJpgScale(1);
  TJpgDec.setCallback(tft_output);

  // Rutas web
  setupRoutes();

  // mDNS: http://<device_hostname>.local (solo en modo normal; si falla, el resto sigue igual)
  if (MDNS.begin(device_hostname)) {
    MDNS.addService("http", "tcp", 80);
  } else {
    Serial.println("mDNS start failed");
  }

  // Inicializar timer
  lastDataReceived = millis();
  lastDataChanged  = millis();

  // App de arranque; si está apagada (o el id no es válido), Clock
  menuIndex = 0;
  AppState start = appIdState(startup_app);
  if (start == STATE_MENU || !appEnabled(start)) start = STATE_SCREENSAVER;
  currentState = STATE_SCREENSAVER;
  goToState(start, "boot");
}

// ============================================================
// loop
// ============================================================
void loop() {
  // Modo AP: solo portal de configuración
  if (apMode && WiFi.status() != WL_CONNECTED) {
    traceLoop();
    dns.processNextRequest();
    traceSet(TR_HTTP);
    server.handleClient();
    traceLoop();
    return;
  }
  traceLoop();

  // Touch capacitivo, con antirrebote. Un pico de UNA lectura baja no es un dedo, y si el
  // loop se para (página, fetchWeather, repintado) la duración por reloj no es fiable:
  // - inicio: 3 lecturas seguidas < umbral (1400 en la SmallTV; ver touchApply), con <= 150 ms
  //   entre cada par; si no, se descarta;
  // - durante el toque, un hueco > 150 ms entre lecturas lo cancela (ni corto ni largo);
  // - fin: 3 lecturas seguidas >= umbral; la duración va hasta la última lectura baja.
  const int           TOUCH_DEBOUNCE  = 3;      // lecturas seguidas para empezar o terminar
  const unsigned long TOUCH_MAX_GAP   = 150;    // ms máximos entre dos lecturas
  static bool          touchHaveRead = false;
  static unsigned long touchLastRead = 0;   // millis() de la lectura anterior
  static int           touchLowRun   = 0;   // lecturas bajas seguidas, aún sin toque
  static int           touchHighRun  = 0;   // lecturas altas seguidas dentro de un toque
  static bool          touching      = false;
  static unsigned long touchStart    = 0;   // millis() de la primera lectura baja de la racha
  static unsigned long touchLastLow  = 0;   // millis() de la última lectura baja
  static int           touchCurMin   = 99999;  // diagnóstico: mínimo durante la racha / toque
  bool touchDone = false;                   // true = toque válido terminado en esta vuelta
  unsigned long duration = 0;

  unsigned long tnow = millis();
  int tv = touchSample();
  bool low = (tv < touch_threshold);
  unsigned long gap = touchHaveRead ? tnow - touchLastRead : 0;
  bool gapBroken = gap > TOUCH_MAX_GAP;
  touchHaveRead = true;
  touchLastRead = tnow;

  // Diagnóstico (/api/status): solo acumuladores, no cambian el comportamiento
  if (gap > touch_max_gap_ms) touch_max_gap_ms = gap;
  if (tv < touch_min) touch_min = tv;
  if (!low && tv < touch_idle_min) touch_idle_min = tv;

  if (touching && gapBroken) {
    // El loop se paró en mitad del toque: no se sabe cuánto duró, se cancela
    touching = false;
    touchLowRun = 0;
    touch_cancelled++;
  }

  if (!touching) {
    if (touchLowRun > 0 && (gapBroken || !low)) {
      touch_glitch_runs++;                  // racha de 1-2 lecturas bajas: pico, no dedo
      touchLowRun = 0;
    }
    if (low) {
      if (touchLowRun == 0) {
        touchStart = tnow;
        touchCurMin = tv;
      }
      touchLowRun++;
      touchLastLow = tnow;
      if (tv < touchCurMin) touchCurMin = tv;
      if (touchLowRun >= TOUCH_DEBOUNCE) {
        touching = true;
        touchHighRun = 0;
      }
    }
  } else if (low) {
    touchHighRun = 0;
    touchLastLow = tnow;
    if (tv < touchCurMin) touchCurMin = tv;
  } else if (++touchHighRun >= TOUCH_DEBOUNCE) {
    touching = false;
    touchLowRun = 0;
    touchDone = true;
    duration = touchLastLow - touchStart;
    if (duration < TOUCH_MIN_MS) {   // pico de ruido que pasó las 3 lecturas: no es un toque
      touchDone = false;
      touch_glitch_runs++;
      touch_short_last_ms = duration;
    }
  }

  if (touchDone) {
    touch_events++;                  // diagnóstico (/api/status), no cambia el comportamiento
    last_touch_ms = tnow;
    touch_last_dur_ms = duration;
    touch_last_min = touchCurMin;
    if (duration > 600) touch_long_events++;

    if (nightTouch()) {
      // Dormido (modo noche): el toque solo lo despierta 1 minuto; despierto, nightTouch()
      // reinicia ese minuto y el toque sigue abajo como siempre
    } else if (currentState == STATE_CLAUDECODE) {
      // Aviso "Claude needs you" o Done: cualquier toque lo quita y vuelve a la pantalla de origen
      ccOverlayTouch();
    } else if (duration > 600) {
      // Toque largo: en el menú abre la app seleccionada; fuera, abre el menú
      // En Focus, el largo es de la app (empezar, parar, saltar el descanso, Exit)
      if (currentState == STATE_MENU)       goToState(menuState(menuIndex), "touch");
      else if (currentState == STATE_FOCUS) focusLongPress();
      else                                  goToState(STATE_MENU, "touch");
    } else {
      // Toque corto: en el menú, siguiente app activa; en Picture, siguiente imagen; en
      // Focus, siguiente tiempo o pausa / sigue; en Ticker, página siguiente
      if (currentState == STATE_MENU) {
        menuNext();                  // siguiente app activa, con slide (menuSlideTick)
      } else if (currentState == STATE_PICTURE) {
        picAdvance();
      } else if (currentState == STATE_FOCUS) {
        focusShortPress();
      } else if (currentState == STATE_TICKER) {
        tickerShortPress();          // página siguiente (más de 3 filas)
      } else if (currentState == STATE_CHART) {
        chartShortPress();           // siguiente par (si hay varios)
      }
    }
  }

  traceSet(TR_HTTP);      // el middleware de setupRoutes() añade el endpoint
  server.handleClient();
  traceLoop();

  unsigned long now = millis();

  // Al ENTRAR en Claude desde otro estado (toque, portal, auto-switch, fin de HA),
  // el timeout del salvapantallas empieza a contar desde ese momento
  static AppState prevState = currentState;
  if (currentState == STATE_CLAUDE && prevState != STATE_CLAUDE) lastDataChanged = now;
  prevState = currentState;

  // Screensaver automático — solo si ss_enabled: de Claude a la pantalla en reposo
  // (Clock, o Picture si está elegida y tiene imágenes)
  if (ss_enabled) {
    unsigned long timeoutMs = (unsigned long)ss_timeout * 60 * 1000;
    if (currentState == STATE_CLAUDE && datos_recibidos &&
        (now - lastDataChanged) > timeoutMs) {
      goToState(idleState(), "screensaver");
    }
  }

  if (currentState == STATE_SCREENSAVER) {
    // Reloj — redibujar solo cuando cambia el minuto (comprobación como mucho 1 vez/s)
    static int lastMin = -1;
    static unsigned long lastClockCheck = 0;
    if (now - lastClockCheck >= 1000UL) {
      lastClockCheck = now;
      struct tm t;
      if (getLocalTime(&t, 0)) {
        int cur = t.tm_hour * 60 + t.tm_min;   // minuto del día (0..1439)
        if (cur != lastMin) {
          lastMin = cur;
          drawScreensaver();
        }
      }
      ssClaudeTick();   // línea de Claude: solo si cambió la sesión o LIVE/STALE
    }
    // Clima — actualizar cada 10 minutos
    if (weatherRefresh || now - lastWeatherUpdate >= 600000UL) {
      weatherRefresh = false;
      lastWeatherUpdate = now;
      fetchWeather();
      drawScreensaver();
    }
  }

  // Claude — la cuenta atrás corre en el dispositivo: 1 comprobación/s, repinta solo si cambia algo visible
  if (currentState == STATE_CLAUDE) {
    static unsigned long lastClaudeCheck = 0;
    if (now - lastClaudeCheck >= 1000UL) {
      lastClaudeCheck = now;
      claudeTick();
    }
  }

  // Picture — pase automático; no durante un toque (dibujar una imagen para el bucle y
  // el toque se cancelaría)
  if (currentState == STATE_PICTURE && !touching) picTick();
  picFadeTick();   // fundido entre imágenes, por pasos; fuera de Picture devuelve el brillo
  menuSlideTick(); // slide del menú entre opciones, por pasos; fuera del menú lo corta
  tickerLoop(touching); // Ticker: descargas (nunca durante un toque) y repintado por zonas
  chartLoop(touching);  // Gráfica: igual, solo con su pantalla abierta
  focusTick();          // Focus: cuenta atrás (también fuera de pantalla, p. ej. durante un aviso)
  updateCheckLoop(touching); // latest.json: ~60 s tras arrancar y cada día entre 03:00 y 05:00
  updIndicatorTick();   // flecha de actualización en el reloj y el menú, si cambió
  if (!touching) ccTick();  // Claude Code: aviso a pantalla completa, Done y punto de la esquina
  ccIndicatorTick();    // punto que late de "Claude Code: working" (reloj y pantalla de Claude)
  nightLoop(touching);  // modo noche: dormirse, «Z», despertar un rato y guiño de la mañana

  // Home Assistant — timeout del aviso: vuelve a la pantalla desde la que se entró (si esa
  // app ya está apagada, goToState lleva a Clock). Si el aviso llegó con HA ya en pantalla,
  // se queda en HA: no hay cambio de pantalla y last_transition no cambia.
  if (currentState == STATE_HOMEASSISTANT && ha_timeout > 0) {
    unsigned long timeoutMs = (unsigned long)ha_timeout * 1000;
    if ((now - lastHaReceived) > timeoutMs) {
      ha_timeout = 0;
      if (ha_alert_from_ha) {
        ha_alert_from_ha = false;
      } else {
        AppState back = ha_prev_state;
        if (back == STATE_HOMEASSISTANT) back = STATE_SCREENSAVER;
        goToState(back, "ha_timeout");
      }
    }
  }

  // Aviso de /alert — a los N s de la llamada, si llegó a mostrarse:
  //  - si hubo un cambio real de uso durante el aviso, auto-switch está activado y la pantalla
  //    de origen permite el salto (canAutoSwitchFrom), va a Claude;
  //  - si no, vuelve al origen (o se queda en HA si el origen era HA).
  // Si no llegó ninguna imagen, no cambia nada.
  if (alert_armed && now - alert_start_ms >= alert_dur_ms) {
    bool shown    = alert_shown && currentState == STATE_HOMEASSISTANT;
    bool toClaude = shown && alert_switch && auto_switch && app_claude_on &&
                    canAutoSwitchFrom(alert_origin);
    alert_armed  = false;
    alert_shown  = false;
    alert_switch = false;
    if (toClaude)                                          goToState(STATE_CLAUDE, "auto_switch");
    else if (shown && alert_origin != STATE_HOMEASSISTANT) goToState(alert_origin, "alert_end");
  }
}
