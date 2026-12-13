// SPDX-License-Identifier: PolyForm-Noncommercial-1.0.0
// Copyright (c) 2026 Latiddo (hola@latiddo.com)
// ============================================================
// Comprobación de actualizaciones en el aparato: lee pulse/latest.json de releases.latiddo.com
// con el cliente HTTPS del Ticker (certificados validados, mismas protecciones de memoria y
// watchdog). Una vez ~60 s después de arrancar y luego una vez al día, a una hora aleatoria
// entre las 03:00 y las 05:00 locales. Si falla, un reintento a la hora y nada más. Nunca
// durante un toque. Solo RAM: no escribe en flash. El estado (update_*) está en config.h.
// ============================================================
#pragma once
#include <esp_ota_ops.h>
extern WebServer server;

// Canal por placa: la SmallTV Pro en pulse/, otra placa en pulse/<placa>/. En esp32-4mb el
// canal aún puede no existir: un 404 es «sin actualizaciones», no un error.
static const char* UPD_LATEST_URL  = BOARD_ESP32_4MB ? "https://releases.latiddo.com/pulse/esp32-4mb/latest.json"
                                                     : "https://releases.latiddo.com/pulse/latest.json";
static const char* UPD_BIN_PREFIX  = BOARD_ESP32_4MB ? "https://releases.latiddo.com/pulse/esp32-4mb/"
                                                     : "https://releases.latiddo.com/pulse/";
static const bool  UPD_404_IS_NONE = BOARD_ESP32_4MB;
// Solo si no hay ranura OTA siguiente: la de la partición de cada placa (Minimal SPIFFS: 0x1E0000)
static const uint32_t UPD_SLOT     = BOARD_ESP32_4MB ? 1966080 : 2228224;
static const unsigned long UPD_BOOT_DELAY_MS = 60000UL;
static const unsigned long UPD_RETRY_MS      = 60UL * 60UL * 1000UL;

static bool          uc_boot_done  = false;
static int           uc_daily_min  = -1;     // minuto del día de la comprobación diaria (180..299)
static uint32_t      uc_daily_done = 0;      // YYYYMMDD del día ya comprobado
static unsigned long uc_retry_at   = 0;      // millis() del reintento pendiente (0 = ninguno)

static bool ucParseVer(const char* s, int v[3]) {
  return s && sscanf(s, "%d.%d.%d", &v[0], &v[1], &v[2]) == 3;
}
// a > b comparando MAJOR.MINOR.PATCH como números
static bool ucNewer(const char* a, const char* b) {
  int x[3], y[3];
  if (!ucParseVer(a, x) || !ucParseVer(b, y)) return false;
  for (int i = 0; i < 3; i++) if (x[i] != y[i]) return x[i] > y[i];
  return false;
}
static bool ucHex32(const char* s) {
  if (!s || strlen(s) != 32) return false;
  for (const char* p = s; *p; p++) if (!isxdigit((unsigned char)*p)) return false;
  return true;
}
static bool ucUrlOk(const char* u) {
  if (!u || strncmp(u, UPD_BIN_PREFIX, strlen(UPD_BIN_PREFIX)) != 0 || strlen(u) >= sizeof(update_url)) return false;
  for (const char* p = u; *p; p++)
    if (!(isalnum((unsigned char)*p) || strchr(":/._-", *p))) return false;   // va en el JSON de /api/status
  return true;
}

static void ucClear() {
  update_available = false;
  update_version[0] = update_notes[0] = update_notes_es[0] = update_url[0] = update_md5[0] = '\0';
  update_size = 0;
}

// Una comprobación ahora. true si latest.json se leyó y es válido (haya o no versión nueva).
bool updateCheckNow() {
  TraceScope tr(TR_UPDATE_CHECK);
  traceDetail("latest.json");
  update_checked_ms = millis() ? millis() : 1;
  JsonDocument filter;
  filter["version"] = true; filter["url"] = true; filter["size"] = true;
  filter["md5"] = true; filter["notes"] = true; filter["notes_es"] = true; filter["bridge_version"] = true;
  JsonDocument doc;
  int status = 0;
  const char* err = tkHttpsJson(UPD_LATEST_URL, doc, &filter, "LatiddoPulse", &status);
  if (UPD_404_IS_NONE && status == 404) { ucClear(); update_err = ""; return true; }   // canal sin versiones
  if (err[0]) { update_err = err; return false; }
  // Versión publicada del puente (opcional: un latest.json sin el campo la deja sin conocer).
  // Solo sirve para avisar en el portal y en la pantalla de Claude; nunca se descarga nada.
  const char* bv = doc["bridge_version"] | "";
  int bp[3];
  if (ccVerParse(bv, bp)) strlcpy(bridge_latest, bv, sizeof(bridge_latest));
  else bridge_latest[0] = '\0';
  const char* ver   = doc["version"] | "";
  const char* url   = doc["url"] | "";
  const char* md5   = doc["md5"] | "";
  const char* notes = doc["notes"] | "";
  const char* notesEs = doc["notes_es"] | "";
  uint32_t size     = doc["size"] | 0;
  int v[3];
  if (!ucParseVer(ver, v) || strlen(ver) >= sizeof(update_version)) { update_err = "json"; return false; }
  // Tamaño máximo: la ranura que recibiría la OTA (UPD_SLOT solo si no se puede saber)
  const esp_partition_t* next = esp_ota_get_next_update_partition(NULL);
  uint32_t slot = next ? next->size : UPD_SLOT;
  if (!ucUrlOk(url) || !ucHex32(md5) || size == 0 || size > slot) { update_err = "invalid"; return false; }
  update_err = "";
  if (!ucNewer(ver, FW_VERSION)) { ucClear(); return true; }
  strlcpy(update_version, ver, sizeof(update_version));
  strlcpy(update_url, url, sizeof(update_url));
  for (int i = 0; i < 33; i++) update_md5[i] = tolower((unsigned char)md5[i]);
  update_size = size;
  // Notas recortadas, en ASCII imprimible y sin comillas ni barras (van en el JSON de /api/status)
  size_t k = 0;
  for (const char* p = notes; *p && k + 1 < sizeof(update_notes); p++) {
    unsigned char c = *p;
    update_notes[k++] = (c >= 0x20 && c < 0x7F && c != '"' && c != '\\') ? c : ' ';
  }
  update_notes[k] = '\0';
  // Notas en español: UTF-8 (tildes, eñes), sin comillas, barras ni controles; se recorta sin
  // partir un carácter de varios bytes
  k = 0;
  const char* q = notesEs;
  for (; *q && k + 1 < sizeof(update_notes_es); q++) {
    unsigned char c = *q;
    update_notes_es[k++] = (c < 0x20 || c == 0x7F || c == '"' || c == '\\') ? ' ' : c;
  }
  if (((unsigned char)*q & 0xC0) == 0x80) {          // recortado a mitad de un carácter
    while (k > 0 && ((unsigned char)update_notes_es[k - 1] & 0xC0) == 0x80) k--;
    if (k > 0) k--;                                  // y su primer byte
  }
  update_notes_es[k] = '\0';
  update_available = true;
  return true;
}

// Llamar en cada vuelta de loop() (modo normal, no AP)
void updateCheckLoop(bool touching) {
  if (touching || WiFi.status() != WL_CONNECTED) return;
  if (uc_daily_min < 0) uc_daily_min = 180 + (int)(esp_random() % 120);   // 03:00..04:59
  unsigned long now = millis();
  bool due = false, isRetry = false;
  if (!uc_boot_done && now >= UPD_BOOT_DELAY_MS) {
    due = true; uc_boot_done = true;
  } else if (uc_retry_at && (long)(now - uc_retry_at) >= 0) {
    due = true; isRetry = true; uc_retry_at = 0;
  } else if (uc_boot_done && time(nullptr) > 1700000000) {
    time_t t = time(nullptr); struct tm lt; localtime_r(&t, &lt);
    int m = lt.tm_hour * 60 + lt.tm_min;
    uint32_t today = (uint32_t)(lt.tm_year + 1900) * 10000U + (lt.tm_mon + 1) * 100U + lt.tm_mday;
    if (today != uc_daily_done && m >= uc_daily_min && m < 300) { due = true; uc_daily_done = today; }
  }
  if (!due) return;
  if (!updateCheckNow() && !isRetry) uc_retry_at = (millis() + UPD_RETRY_MS) | 1UL;
}

// Campos de /api/status
void updateStatusJson(String& json) {
  json += "\"update_available\":" + String(update_available ? "true" : "false") + ",";
  json += "\"update_version\":\"" + String(update_version) + "\",";
  json += "\"update_notes\":\""   + String(update_notes) + "\",";
  json += "\"update_notes_es\":\"" + String(update_notes_es) + "\",";
  json += "\"update_url\":\""     + String(update_url) + "\",";
  json += "\"update_md5\":\""     + String(update_md5) + "\",";
  json += "\"update_size\":"      + String(update_size) + ",";
  json += "\"update_checked_s\":" + String(update_checked_ms ? (long)((millis() - update_checked_ms) / 1000UL) : -1L) + ",";
  json += "\"update_err\":\""     + String(update_err) + "\",";
}

// POST /update-check: comprueba ahora (botón "Check now" del portal) y devuelve el resultado
void handleUpdateCheck() {
  bool ok = updateCheckNow();
  String j = "{\"ok\":" + String(ok ? "true" : "false") + ",";
  updateStatusJson(j);
  j.remove(j.length() - 1);
  j += "}";
  server.send(200, "application/json", j);
}
