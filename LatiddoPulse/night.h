// SPDX-License-Identifier: PolyForm-Noncommercial-1.0.0
// Copyright (c) 2026 Latiddo (hola@latiddo.com)
// ============================================================
// Modo noche: de night_start a night_end (hora local del Pulse; puede cruzar la medianoche)
// el Pulse duerme: corazón con los ojos cerrados, unas «Z» que suben despacio y el brillo de
// noche. Pantalla propia, STATE_NIGHT (no está en el menú ni tiene id de /open-app).
//
// Estados (night_state, "night_state" en /api/status):
//  - awake:  funcionamiento normal (fuera del horario, apagado o sin dormirse aún).
//  - asleep: en STATE_NIGHT.
//  - woken:  dentro del horario pero despierto un rato:
//      · un toque: 1 minuto con funcionamiento normal (cada toque lo reinicia) y vuelve a dormir;
//      · «Claude te necesita» o un aviso de Home Assistant (/alert, /set?timeout): su pantalla
//        de origen es STATE_NIGHT, así que al cerrarse vuelve aquí solo;
//      · cualquier otro cambio de pantalla (p. ej. /open-app desde el portal): como un toque.
// No se duerme sin hora sincronizada, con una sesión de Focus en curso ni con un aviso activo
// (Claude Code, /alert, /set?timeout); se duerme en cuanto terminen, si sigue en el horario.
// Por la mañana: guiño del corazón y vuelta a la app que había antes de dormirse.
// «Claude Code: listo» y «trabajando», las imágenes normales de HA (/set?img, /doUpload sin
// aviso) y el auto-switch a Claude no lo despiertan.
//
// Ajustes en Preferences (sin clave: valor por defecto): "night_on" (true), "night_start"
// (23:00 = 1380), "night_end" (07:00 = 420), en minutos del día, y "night_brt" (escala de
// `brightness`: duty de la SmallTV, 255 = apagado; por defecto 229, ~10 %).
// ============================================================
#pragma once
extern WebServer server;

bool     night_on    = true;
uint16_t night_start = 23 * 60;
uint16_t night_end   = 7 * 60;
int      night_brt   = 229;
const int NIGHT_BRT_DEFAULT = 229;

enum NightState : uint8_t { NS_AWAKE, NS_ASLEEP, NS_WOKEN };
NightState night_state = NS_AWAKE;
static AppState      night_prev    = STATE_SCREENSAVER;   // app a la que se vuelve por la mañana
static bool          night_timer   = false;               // woken con el minuto en marcha (no por un aviso)
static unsigned long night_wake_ms = 0;                   // millis() del último toque / despertar
static const unsigned long NIGHT_WAKE_MS = 60000;

const char* nightStateName() {
  return night_state == NS_ASLEEP ? "asleep" : night_state == NS_WOKEN ? "woken" : "awake";
}

void nightLoadPrefs() {
  night_on    = prefs.getBool("night_on", true);
  night_start = prefs.getUShort("night_start", 23 * 60);
  night_end   = prefs.getUShort("night_end", 7 * 60);
  if (night_start > 1439) night_start = 23 * 60;
  if (night_end > 1439)   night_end   = 7 * 60;
  night_brt   = constrain(prefs.getInt("night_brt", NIGHT_BRT_DEFAULT), 0, 255);
}

// Minuto del día (0..1439) en hora local; false si aún no hay hora sincronizada
static bool nightMinuteNow(int& m) {
  struct tm t;
  if (!getLocalTime(&t, 0)) return false;
  m = t.tm_hour * 60 + t.tm_min;
  return true;
}

// ¿m dentro del horario? Inicio incluido, fin excluido. Cruza la medianoche si inicio > fin
// (23:00 → 07:00); en el mismo día si inicio < fin (13:00 → 15:00). Inicio = fin: nunca.
static bool nightInWindow(int m) {
  if (night_start == night_end) return false;
  if (night_start < night_end) return m >= night_start && m < night_end;
  return m >= night_start || m < night_end;
}

static bool nightWanted() {
  int m;
  return night_on && nightMinuteNow(m) && nightInWindow(m);
}

// Aviso en pantalla o armado: «Claude te necesita» (o Done), /alert, /set?timeout en HA
static bool nightAlertActive() {
  return currentState == STATE_CLAUDECODE || alertInWindow() ||
         (currentState == STATE_HOMEASSISTANT && ha_timeout > 0);
}
static bool nightBlocked() { return focusActive() || nightAlertActive(); }

// ------------------------------------------------------------
// Pantalla: corazón dormido (fijo, se pinta una vez) y las «Z» en un sprite propio, a la
// derecha y por encima del corazón (no se pisan). Solo se repinta el sprite, ~10 veces/s.
// Sin memoria para el sprite: las «Z» quietas, pintadas una vez.
// ------------------------------------------------------------
static const int NT_HEART_X = (240 - HEART_BOOT_W) / 2, NT_HEART_Y = 104;
static const int NT_Z_X = 138, NT_Z_Y = 4, NT_Z_W = 96, NT_Z_H = 96;
static const unsigned long NT_Z_PERIOD = 6000;   // lo que tarda cada «Z» en subir
static const unsigned long NT_Z_FRAME  = 100;    // ms entre fotogramas
static TFT_eSprite*  nt_spr   = nullptr;
static unsigned long nt_frame = 0;
// Despertar por la mañana: ojos abiertos, guiño, ojos abiertos y a la app
static bool          nm_anim  = false;
static unsigned long nm_start = 0;
static int           nm_step  = -1;

static void ntFree() {
  if (nt_spr) { nt_spr->deleteSprite(); delete nt_spr; nt_spr = nullptr; }
}

// Una «Z» de tamaño s con la esquina superior izquierda en (x, y), color c, en g
static void ntDrawZ(TFT_eSPI& g, float x, float y, float s, uint16_t c) {
  float w = s < 14 ? 2.0f : 2.6f;
  g.drawWideLine(x, y, x + s, y, w, c, TFT_BLACK);
  g.drawWideLine(x + s, y, x, y + s, w, c, TFT_BLACK);
  g.drawWideLine(x, y + s, x + s, y + s, w, c, TFT_BLACK);
}

// Ámbar de la marca (#E69500) atenuado a una fracción a (0..1) sobre negro
static uint16_t ntAmber(float a) {
  a = constrain(a, 0.0f, 1.0f);
  return tft.color565((uint8_t)(0xE6 * a), (uint8_t)(0x95 * a), 0);
}

// Tres «Z», desfasadas un tercio del ciclo: nacen pequeñas abajo a la izquierda del sprite,
// suben en diagonal creciendo y se desvanecen arriba
static void ntDrawZs(TFT_eSPI& g, int ox, int oy, unsigned long t) {
  for (int i = 0; i < 3; i++) {
    float f = (float)((t + i * NT_Z_PERIOD / 3) % NT_Z_PERIOD) / (float)NT_Z_PERIOD;
    float s = 10.0f + 14.0f * f;
    float x = ox + 6.0f + 44.0f * f;
    float y = oy + NT_Z_H - 18.0f - 70.0f * f;
    float a = f < 0.2f ? f / 0.2f : (f > 0.7f ? (1.0f - f) / 0.3f : 1.0f);
    if (a > 0.04f) ntDrawZ(g, x, y, s, ntAmber(a));
  }
}

static void ntZTick(unsigned long now) {
  if (!nt_spr || now - nt_frame < NT_Z_FRAME) return;
  nt_frame = now;
  nt_spr->fillSprite(TFT_BLACK);
  ntDrawZs(*nt_spr, 0, 0, now);
  nt_spr->pushSprite(NT_Z_X, NT_Z_Y);
}

// goToState(STATE_NIGHT): brillo de noche primero (sin destello) y luego la pantalla
void nightEnter() {
  night_state = NS_ASLEEP;
  night_timer = false;
  nm_anim = false;
  blWrite(night_brt);
  tft.fillScreen(TFT_BLACK);
  tft.pushImage(NT_HEART_X, NT_HEART_Y, HEART_BOOT_W, HEART_BOOT_H, HEART_SLEEP, false, HEART_PAL);
  ntFree();
  nt_spr = new TFT_eSprite(&tft);
  if (!nt_spr->createSprite(NT_Z_W, NT_Z_H)) {     // sin memoria: «Z» quietas
    delete nt_spr; nt_spr = nullptr;
    ntDrawZs(tft, NT_Z_X, NT_Z_Y, NT_Z_PERIOD / 2);
    return;
  }
  nt_frame = 0;
  ntZTick(millis());
}

// goToState() sale de STATE_NIGHT (el brillo normal lo pone goToState tras dibujar la nueva)
void nightLeave() {
  ntFree();
  nm_anim = false;
}

// Duerme ahora. La app de la mañana: la de ahora si es una app; desde el menú, la pantalla en
// reposo (o la que ya se guardó, si estaba despierto un rato)
static void nightSleep() {
  AppState cur = currentState;
  if (cur != STATE_MENU && cur != STATE_NIGHT && cur != STATE_CLAUDECODE) night_prev = cur;
  else if (night_state != NS_WOKEN) night_prev = idleState();
  goToState(STATE_NIGHT, "night");
}

static void nightMorningStart() {
  ntFree();
  tft.fillRect(NT_Z_X, NT_Z_Y, NT_Z_W, NT_Z_H, TFT_BLACK);
  blWrite(brightness);
  nm_anim  = true;
  nm_start = millis();
  nm_step  = -1;
}

static void nightMorningTick(unsigned long now) {
  static const unsigned long AT[4] = { 0, 700, 1250, 1900 };
  unsigned long t = now - nm_start;
  int step = 0;
  while (step < 3 && t >= AT[step + 1]) step++;
  if (step == nm_step) return;
  nm_step = step;
  if (step == 3) {
    nm_anim = false;
    night_state = NS_AWAKE;
    goToState(night_prev, "night_end");
    return;
  }
  const uint8_t* img = (step == 1) ? HEART_WINK_BIG : HEART_BOOT[0];
  tft.pushImage(NT_HEART_X, NT_HEART_Y, HEART_BOOT_W, HEART_BOOT_H, img, false, HEART_PAL);
}

// Toque completado (loop). true = el toque era para despertar y no hace nada más.
bool nightTouch() {
  if (currentState == STATE_NIGHT) {
    if (!nm_anim) {
      night_state   = NS_WOKEN;
      night_timer   = true;
      night_wake_ms = millis();
      goToState(night_prev, "night_touch");
    }
    return true;
  }
  if (night_state == NS_WOKEN) {               // despierto: cada toque reinicia el minuto
    night_timer   = true;
    night_wake_ms = millis();
  }
  return false;
}

// Llamar en cada vuelta de loop() (modo normal)
void nightLoop(bool touching) {
  unsigned long now = millis();
  if (currentState == STATE_NIGHT) {
    // Se vuelve aquí también desde un aviso (su pantalla de origen) o con el modo ya apagado
    if (night_state != NS_ASLEEP) { night_state = NS_ASLEEP; night_timer = false; }
    if (nm_anim) { nightMorningTick(now); return; }
    ntZTick(now);
  }
  static unsigned long lastCheck = 0;
  if (now - lastCheck < 250) return;
  lastCheck = now;
  bool want = nightWanted();
  switch (night_state) {
    case NS_ASLEEP:
      if (currentState != STATE_NIGHT) {         // lo sacó otra cosa: un aviso, el portal...
        night_state   = NS_WOKEN;
        night_timer   = !nightAlertActive();     // aviso: vuelve al cerrarse; otra cosa: 1 minuto
        night_wake_ms = now;
      } else if (!want && !touching) {
        nightMorningStart();                     // fin del horario (o modo apagado): guiño
      }
      break;
    case NS_WOKEN:
      if (!want) { night_state = NS_AWAKE; night_timer = false; break; }
      if (touching || nightBlocked()) break;
      // Un aviso que no volvió a STATE_NIGHT (p. ej. se tocó para ir a otra app) o el minuto
      // cumplido: a dormir
      if (!night_timer || now - night_wake_ms >= NIGHT_WAKE_MS) nightSleep();
      break;
    default:
      if (want && !touching && !nightBlocked()) nightSleep();
      break;
  }
}

long nightWakeRemainingS() {
  if (night_state != NS_WOKEN || !night_timer) return 0;
  unsigned long el = millis() - night_wake_ms;
  if (el >= NIGHT_WAKE_MS) return 0;
  return (long)((NIGHT_WAKE_MS - el + 999UL) / 1000UL);
}

static void nightHM(char* out, size_t n, uint16_t m) { snprintf(out, n, "%02u:%02u", m / 60, m % 60); }

// "HH:MM" (00:00..23:59) -> minuto del día
static bool nightParseHM(const char* s, uint16_t& out) {
  if (!s || strlen(s) != 5 || s[2] != ':') return false;
  for (int i : { 0, 1, 3, 4 }) if (!isdigit((unsigned char)s[i])) return false;
  int h = (s[0] - '0') * 10 + (s[1] - '0'), m = (s[3] - '0') * 10 + (s[4] - '0');
  if (h > 23 || m > 59) return false;
  out = (uint16_t)(h * 60 + m);
  return true;
}

// Campos de /api/status
void nightStatusJson(String& json) {
  char a[6], b[6];
  nightHM(a, sizeof(a), night_start);
  nightHM(b, sizeof(b), night_end);
  json += "\"night_on\":"    + String(night_on ? "true" : "false") + ",";
  json += "\"night_start\":\"" + String(a) + "\",";
  json += "\"night_end\":\""   + String(b) + "\",";
  json += "\"night_brt\":"   + String(night_brt) + ",";
  json += "\"night_state\":\"" + String(nightStateName()) + "\",";
  json += "\"night_wake_remaining_s\":" + String(nightWakeRemainingS()) + ",";
}

// POST /night-save {"on":true,"start":"23:00","end":"07:00","brt":229}. Campos opcionales: los
// que no lleguen se conservan. brt en la escala de `brightness` (0..255, 255 = apagado). Fuera
// de rango: 400 y no se guarda nada. Se aplica sin reiniciar (nightLoop decide en <= 250 ms).
void handleNightSave() {
  JsonDocument doc;
  if (server.arg("plain").length() == 0 || deserializeJson(doc, server.arg("plain"))) {
    server.send(400, "application/json", "{\"ok\":false,\"error\":\"json\"}");
    return;
  }
  bool on = night_on;
  uint16_t st = night_start, en = night_end;
  int brt = night_brt;
  if (!doc["on"].isNull()) {
    if (!doc["on"].is<bool>()) { server.send(400, "application/json", "{\"ok\":false,\"error\":\"on\"}"); return; }
    on = doc["on"].as<bool>();
  }
  if (!doc["start"].isNull() && !nightParseHM(doc["start"] | "", st)) {
    server.send(400, "application/json", "{\"ok\":false,\"error\":\"start\"}"); return;
  }
  if (!doc["end"].isNull() && !nightParseHM(doc["end"] | "", en)) {
    server.send(400, "application/json", "{\"ok\":false,\"error\":\"end\"}"); return;
  }
  if (!doc["brt"].isNull()) {
    if (!doc["brt"].is<int>() || doc["brt"].as<int>() < 0 || doc["brt"].as<int>() > 255) {
      server.send(400, "application/json", "{\"ok\":false,\"error\":\"brt\"}"); return;
    }
    brt = doc["brt"].as<int>();
  }
  night_on = on; night_start = st; night_end = en; night_brt = brt;
  prefs.putBool("night_on", night_on);
  prefs.putUShort("night_start", night_start);
  prefs.putUShort("night_end", night_end);
  prefs.putInt("night_brt", night_brt);
  if (currentState == STATE_NIGHT && !nm_anim) blWrite(night_brt);   // dormido: el brillo nuevo ya
  String json = "{\"ok\":true,";
  nightStatusJson(json);
  json.remove(json.length() - 1);
  json += "}";
  server.send(200, "application/json", json);
}
