// SPDX-License-Identifier: PolyForm-Noncommercial-1.0.0
// Copyright (c) 2026 Latiddo (hola@latiddo.com)
// ============================================================
// Claude Code en vivo (hooks oficiales de Claude Code -> puente -> POST /claude-state).
// La lógica de sesiones y estado global está en cc_core.h (probada en el PC); aquí:
//  - el endpoint, que guarda también la versión del puente y acepta la foto de cada 2 min
//    (desde 3.18.0: el aviso se quita aunque se pierda el hook que lo resolvía);
//  - el aviso "Claude needs you" a pantalla completa, desde cualquier pantalla, con la misma
//    idea que los avisos de Home Assistant: al terminar vuelve a la pantalla de origen. Se
//    quita al llegar working / done / end, al tocar el botón o si caduca. Nunca durante una
//    sesión de Focus, en la pantalla de Focus ni en el menú (ahí solo un punto pequeño en la
//    esquina), ni mientras se muestra un aviso de Home Assistant (/alert);
//  - la pantalla "Done" (~4 s, corazón que guiña), con las mismas excepciones y además nunca
//    con el Pulse dormido (modo noche): «te necesita» lo despierta, «listo» no;
//  - los campos de /api/status.
// No toca el brillo: se ve con el que haya (el fundido de Picture se corta en goToState).
// ============================================================
#pragma once
extern WebServer server;

enum CcoKind : uint8_t { CCO_ALERT, CCO_DONE };
static CcoKind       cco_kind     = CCO_ALERT;
static AppState      cco_origin   = STATE_SCREENSAVER;   // pantalla a la que se vuelve
static unsigned long cco_start    = 0;
static unsigned long cco_blink_ms = 0;
static bool          cco_blink_on = true;
static uint32_t      cc_needs_ack = 0;   // needs_seq ya atendido (mostrado y resuelto, o descartado)
static uint32_t      cc_done_ack  = 0;   // done_seq ya mostrado (o que no tocaba mostrar)
static int8_t        cc_corner    = -1;  // punto de la esquina: -1 nada, 0 apagado, 1 encendido
static unsigned long cc_corner_ms = 0;
static const unsigned long CC_DONE_SHOW_MS  = 4000;
static const unsigned long CC_DONE_FRESH_MS = 10000;   // un done más viejo ya no abre la pantalla Done
static const unsigned long CC_BLINK_MS      = 500;

static uint16_t ccoAmber()    { return tft.color565(255, 118, 0); }
static uint16_t ccoAmberDim() { return tft.color565(96, 44, 0); }

static bool ccAlertWanted(uint32_t now) {
  return cc_on && cc_alert_on && cc_core.needs_seq != cc_needs_ack && ccGlobal(cc_core, now) == CC_NEEDS;
}
static bool ccDoneWanted(uint32_t now) {
  return cc_on && cc_done_on && cc_core.done_seq != cc_done_ack && ccGlobal(cc_core, now) == CC_DONE &&
         now - cc_core.final_ms < CC_DONE_FRESH_MS;
}
// Pantallas donde no se abre nada a pantalla completa
static bool ccBlockedOn(AppState s) {
  return focusActive() || s == STATE_FOCUS || s == STATE_MENU || alertInWindow();
}

// Texto Font 4 centrado, a tamaño 2 si cabe en 228 px (si no, 1)
static void ccoBig(const char* s, int y, uint16_t col) {
  tft.setTextFont(4);
  tft.setTextSize(2);
  if (tft.textWidth(s) > 228) tft.setTextSize(1);
  tft.setTextDatum(TC_DATUM);
  tft.setTextColor(col, TFT_BLACK);
  tft.drawString(s, 120, y);
  tft.setTextSize(1);
  tft.setTextDatum(TL_DATUM);
}

static void ccoDrawAlertText() {
  uint16_t c = cco_blink_on ? ccoAmber() : ccoAmberDim();
  ccoBig("Claude", 62, c);
  ccoBig(uiTxt("needs you", "te necesita"), 122, c);   // a tamaño 1 en los dos: 234 / 242 px > 228
}

void ccOverlayDraw() {
  tft.fillScreen(TFT_BLACK);
  tft.setTextSize(1);
  if (cco_kind == CCO_ALERT) {
    cco_blink_on = true;
    cco_blink_ms = millis();
    ccoDrawAlertText();
    tft.setTextFont(2);
    tft.setTextDatum(TC_DATUM);
    tft.setTextColor(tft.color565(139, 152, 165), TFT_BLACK);
    tft.drawString(uiTxt("Touch to dismiss", "Toca para cerrar"), 120, 206);
    tft.setTextDatum(TL_DATUM);
  } else {
    tft.pushImage((240 - HEART_WINK_W) / 2, 48, HEART_WINK_W, HEART_WINK_H, HEART_WINK, false, HEART_PAL);
    ccoBig(uiTxt("Done", "Listo"), 128, tft.color565(53, 208, 127));
  }
}

// goToState(STATE_CLAUDECODE): sigue en el aviso si aún hace falta (también al volver de un
// aviso de Home Assistant que lo interrumpió); si no, a la pantalla de origen
static bool cco_entering = false;   // ccTick() está abriendo el aviso o Done ahora mismo
AppState ccOverlayEnter(AppState s, AppState from) {
  (void)from;
  if (cco_entering) return s;
  if (ccAlertWanted(millis())) { cco_kind = CCO_ALERT; return s; }
  return cco_origin == STATE_CLAUDECODE ? STATE_SCREENSAVER : cco_origin;
}

// Se salió del aviso hacia otra pantalla. Si fue un aviso de Home Assistant (/alert), el de
// Claude Code vuelve al terminar aquel; con cualquier otra salida (portal, toque...) queda atendido.
void ccOverlayLeft(AppState to) {
  if (to == STATE_HOMEASSISTANT && alertInWindow()) return;
  cc_needs_ack = cc_core.needs_seq;
  cc_done_ack  = cc_core.done_seq;
}

// Toque (corto o largo) en el aviso o en Done: se quita y vuelve a la pantalla de origen
void ccOverlayTouch() {
  cc_needs_ack = cc_core.needs_seq;
  cc_done_ack  = cc_core.done_seq;
  goToState(cco_origin, "touch");
}

// Punto ámbar pequeño en la esquina superior derecha (menú, Focus, aviso de HA): parpadea
static void ccCornerDot(bool want, unsigned long now) {
  const int x = 233, y = 6, r = 3;
  if (!want) {
    if (cc_corner >= 0) tft.fillRect(x - r, y - r, 2 * r + 1, 2 * r + 1, TFT_BLACK);
    cc_corner = -1;
    return;
  }
  if (cc_corner >= 0 && now - cc_corner_ms < CC_BLINK_MS) return;
  cc_corner_ms = now;
  cc_corner = (cc_corner == 1) ? 0 : 1;
  tft.fillRect(x - r, y - r, 2 * r + 1, 2 * r + 1, TFT_BLACK);
  if (cc_corner == 1) tft.fillCircle(x, y, r, ccoAmber());
}

// Llamar en cada vuelta de loop() (modo normal)
void ccTick() {
  uint32_t now = millis();
  if (currentState == STATE_CLAUDECODE) {
    if (!cc_on) { goToState(cco_origin, "cc_off"); return; }
    if (cco_kind == CCO_ALERT) {
      if (!ccAlertWanted(now)) {
        // Resuelto (working, done, end o caducado): atendido. Si acaba de terminar, Done aquí mismo.
        cc_needs_ack = cc_core.needs_seq;
        if (ccDoneWanted(now) && cco_origin != STATE_NIGHT) {   // dormido: vuelve a dormir sin Done
          cco_kind = CCO_DONE;
          cco_start = now;
          cc_done_ack = cc_core.done_seq;
          ccOverlayDraw();
        } else {
          cc_done_ack = cc_core.done_seq;
          goToState(cco_origin, "cc_alert_end");
        }
        return;
      }
      if (now - cco_blink_ms >= CC_BLINK_MS) {
        cco_blink_ms = now;
        cco_blink_on = !cco_blink_on;
        ccoDrawAlertText();
      }
    } else {
      if (ccAlertWanted(now)) { cco_kind = CCO_ALERT; ccOverlayDraw(); return; }   // te necesita: manda
      if (cc_core.done_seq != cc_done_ack && ccDoneWanted(now)) {                  // otra sesión termina
        cco_start = now;
        cc_done_ack = cc_core.done_seq;
      }
      if (now - cco_start >= CC_DONE_SHOW_MS) goToState(cco_origin, "cc_done_end");
    }
    return;
  }

  bool alert = ccAlertWanted(now);
  bool done  = !alert && ccDoneWanted(now);
  if (done && currentState == STATE_NIGHT) {         // modo noche: Done no lo despierta
    cc_done_ack = cc_core.done_seq;
    done = false;
  }
  if (ccBlockedOn(currentState)) {
    if (done) cc_done_ack = cc_core.done_seq;        // Done no se guarda para después
    ccCornerDot(alert, now);
    return;
  }
  ccCornerDot(false, now);
  if (!alert && !done) {
    if (cc_core.done_seq != cc_done_ack && !ccDoneWanted(now)) cc_done_ack = cc_core.done_seq;
    return;
  }
  cco_origin = currentState;
  cco_kind   = alert ? CCO_ALERT : CCO_DONE;
  cco_start  = now;
  if (!alert) cc_done_ack = cc_core.done_seq;
  cco_entering = true;
  goToState(STATE_CLAUDECODE, alert ? "cc_alert" : "cc_done");
  cco_entering = false;
}

// Guarda la versión del puente de un envío ("" o no válida = desconocida)
void bridgeVersionFrom(const char* v) {
  int p[3];
  bridge_ver_seen = true;
  if (v && ccVerParse(v, p)) strlcpy(bridge_version, v, sizeof(bridge_version));
  else bridge_version[0] = '\0';
}

// POST /claude-state {"event":"Stop","state":"done","sid":"a1b2c3d4","ts":1731500000000,
// "bridge_version":"1.1.0", "src":"0a1b2c3d"}. Solo el nombre del evento, el estado, un id
// corto de la sesión (hash), la hora y, desde el puente 1.2.0 con un Pulse 3.18.0 o posterior,
// src: 8 hex de un hash del PC (nunca su nombre). El puente nunca manda el texto, la salida de
// herramientas ni rutas.
// Foto (cada 2 min, desde 3.18.0): {"event":"Snapshot","src":"0a1b2c3d","bridge_version":"1.2.0",
// "sessions":[{"sid":"a1b2c3d4","state":"needs_you","ts":1731500000000,"age_ms":4200}, ...]},
// como mucho 8 y también vacía: ver ccSnapshot() en cc_core.h. Un Pulse anterior a 3.18.0 la
// rechaza (400, no trae state) sin cambiar nada.
static void handleCcSnapshot(JsonDocument& doc) {
  uint32_t src = 0;
  JsonArray arr = doc["sessions"].as<JsonArray>();
  if (!ccParseSid(doc["src"] | "", src) || arr.isNull()) {
    server.send(400, "application/json", "{\"error\":\"src or sessions\"}");
    return;
  }
  CcSnapItem items[CC_MAX_SESS];
  int n = 0;
  for (JsonObject o : arr) {
    if (n >= CC_MAX_SESS) break;
    uint32_t sid = 0;
    CcInput in = ccParseState(o["state"] | "");
    if (!ccParseSid(o["sid"] | "", sid) || in == CI_BAD || in == CI_END) continue;
    long age = o["age_ms"] | 0L;
    items[n].sid    = sid;
    items[n].in     = in;
    items[n].ts     = o["ts"].is<uint64_t>() ? o["ts"].as<uint64_t>() : 0;
    items[n].age_ms = age <= 0 ? 0 : (age >= (long)CC_EXPIRE_MS ? CC_EXPIRE_MS : (uint32_t)age);
    n++;
  }
  uint32_t now = millis();
  ccSnapshot(cc_core, src, items, n, now);
  server.send(200, "application/json",
              "{\"ok\":true,\"snapshot\":true,\"sessions\":" + String(ccCount(cc_core, now)) + "}");
}

void handleClaudeState() {
  if (server.arg("plain").length() == 0) {
    server.send(400, "application/json", "{\"error\":\"no body\"}");
    return;
  }
  JsonDocument doc;
  if (deserializeJson(doc, server.arg("plain"))) {
    server.send(400, "application/json", "{\"error\":\"json\"}");
    return;
  }
  if (doc["bridge_version"].is<const char*>()) bridgeVersionFrom(doc["bridge_version"].as<const char*>());
  if (!cc_on) {
    server.send(200, "application/json", "{\"ok\":true,\"ignored\":true}");
    return;
  }
  if (!strcmp(doc["event"] | "", "Snapshot")) { handleCcSnapshot(doc); return; }
  CcInput in = ccParseState(doc["state"] | "");
  uint32_t sid = 0, src = 0;
  if (in == CI_BAD || !ccParseSid(doc["sid"] | "", sid)) {
    server.send(400, "application/json", "{\"error\":\"state or sid\"}");
    return;
  }
  uint64_t ts = doc["ts"].is<uint64_t>() ? doc["ts"].as<uint64_t>() : 0;
  ccParseSid(doc["src"] | "", src);   // opcional (sin él, 0: la foto nunca quita esta sesión)
  bool applied = ccApply(cc_core, sid, in, ts, millis(), src);
  if (applied) {
    // Nombre del evento, solo letras (va en /api/status)
    const char* ev = doc["event"] | "";
    size_t k = 0;
    for (const char* p = ev; *p && k + 1 < sizeof(cc_last_event); p++)
      if (isalpha((unsigned char)*p)) cc_last_event[k++] = *p;
    cc_last_event[k] = '\0';
  }
  server.send(200, "application/json", applied ? "{\"ok\":true,\"applied\":true}" : "{\"ok\":true,\"applied\":false}");
}

// Campos de /api/status
void ccStatusJson(String& json) {
  uint32_t now = millis();
  json += "\"cc_on\":"        + String(cc_on ? "true" : "false") + ",";
  json += "\"cc_alert\":"     + String(cc_alert_on ? "true" : "false") + ",";
  json += "\"cc_done\":"      + String(cc_done_on ? "true" : "false") + ",";
  json += "\"cc_state\":\""   + String(cc_on ? ccStateName(ccGlobal(cc_core, now)) : "off") + "\",";
  json += "\"cc_sessions\":"  + String(cc_on ? ccCount(cc_core, now) : 0) + ",";
  json += "\"cc_last_event_s\":" + String(cc_core.has_event ? (long)((now - cc_core.last_ms) / 1000UL) : -1L) + ",";
  json += "\"cc_last_event\":\"" + String(cc_last_event) + "\",";
  json += "\"bridge_version\":\"" + String(bridge_version) + "\",";
  json += "\"bridge_seen\":"  + String(bridge_ver_seen ? "true" : "false") + ",";
  json += "\"bridge_latest\":\"" + String(bridge_latest) + "\",";
  json += "\"bridge_outdated\":" + String(bridgeOutdated() ? "true" : "false") + ",";
}

// Ajustes desde /startup-save (campos opcionales cc_on, cc_alert, cc_done)
void ccApplySettings(JsonDocument& doc) {
  if (doc["cc_on"].is<bool>()) {
    cc_on = doc["cc_on"].as<bool>();
    prefs.putBool("cc_on", cc_on);
    if (!cc_on) { ccReset(cc_core); cc_last_event[0] = '\0'; }   // sin estado viejo al volver a encender
  }
  if (doc["cc_alert"].is<bool>()) { cc_alert_on = doc["cc_alert"].as<bool>(); prefs.putBool("cc_alert", cc_alert_on); }
  if (doc["cc_done"].is<bool>())  { cc_done_on  = doc["cc_done"].as<bool>();  prefs.putBool("cc_done",  cc_done_on); }
}
