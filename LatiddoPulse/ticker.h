// SPDX-License-Identifier: PolyForm-Noncommercial-1.0.0
// Copyright (c) 2026 Latiddo (hola@latiddo.com)
// ============================================================
// Ticker — cotizaciones de cripto (CoinGecko), acciones (Alpha Vantage o, si el usuario lo
// activa, Yahoo Finance en ticker_yahoo.h) y divisas (ticker_fx.h: ExchangeRate-API o
// DolarApi, por fila). Configuración, descargas, pantalla y endpoints.
// ============================================================
#pragma once
#include <NetworkClientSecure.h>
#include <HTTPClient.h>
#include <ArduinoJson.h>
#include <time.h>
extern WebServer server;
extern TFT_eSPI tft;

#include "net_https.h"   // HTTPS (httpsGetJson), tkUrlEncode, tkTimeValid y colores comunes

// ---------------------------------------------------------------- configuración
const int TK_ROWS     = 9;   // filas como mucho (tk_cfg; la 3.14 lee solo las 3 primeras)
const int TK_PER_PAGE = 3;   // filas por pantalla: 3 páginas de 3, mismo diseño de 60 px
enum TickerType : uint8_t { TK_CRYPTO = 0, TK_STOCK = 1, TK_FX = 2 };   // la 3.18 lee el 2 como acción

struct TickerRow {
  // configuración (Preferences "tk_cfg")
  char    sym[16];      // divisa: "EUR/MXN"
  uint8_t type;
  char    label[12];
  char    id[64];       // cripto: id de CoinGecko (tk_cfg "i"; "" = sale de sym, como en la 3.14)
  uint8_t fxSrc;        // divisa: 0 General, 1 DolarApi (tk_cfg "f")
  char    fxKind[12];   // divisa, DolarApi: blue, oficial, bolsa... ("" = el único del país; tk_cfg "k")
  uint8_t fxSide;       // divisa, DolarApi: 0 venta, 1 compra (tk_cfg "d")
  // último dato válido
  bool    has;
  bool    bad;          // cripto: CoinGecko no conoce el id (en pantalla "ID?"); divisa: la fuente no la tiene
  double  price;
  float   chg;          // variación en %
  bool    hasChg;
  char    cur[5];       // EUR, USD, GBX... ("" si no se sabe)
  char    name[22];     // nombre largo (cripto: tabla; Yahoo: shortName)
  char    day[11];      // Alpha Vantage: "latest trading day" (YYYY-MM-DD)
  uint8_t src;          // 0 CoinGecko, 1 Alpha Vantage, 2 Yahoo
  uint8_t fxFrom;       // divisa: 0 open.er-api.com, 1 currency-api (reserva), 2 DolarApi
  uint32_t fxUpd;       // divisa: epoch de la actualización que da la fuente
  uint32_t fxDay;       // divisa: ese día (YYYYMMDD) tal como lo da la fuente
  uint32_t fxNext;      // divisa: epoch a partir del cual se puede volver a pedir
  // planificación
  unsigned long tryMs;  // millis() del último intento (acciones)
  uint32_t avFetched;   // epoch de la última respuesta buena de Alpha Vantage
};
TickerRow tk_rows[TK_ROWS];
int      tk_n         = 0;       // filas configuradas (0..9)
int      tk_page      = 0;       // página visible (0..2), solo en RAM
uint8_t  tk_rot       = 0;       // cambio de página automático en segundos (0 = no; Preferences "tk_rot")
unsigned long tk_page_ms = 0;    // millis() del último cambio de página
bool     tk_usd       = false;   // divisa de las cripto: false EUR, true USD
uint8_t  tk_src       = 0;       // acciones: 0 Alpha Vantage, 1 Yahoo (experimental)
bool     tk_yahoo_ok  = false;   // el usuario aceptó el aviso de Yahoo
char     tk_key[48]   = "";      // clave de Alpha Vantage: nunca sale por ningún endpoint

// Diagnóstico (/api/status)
unsigned long tk_crypto_ok_ms = 0, tk_stock_ok_ms = 0, tk_crypto_try_ms = 0, tk_fx_ok_ms = 0;
uint32_t      tk_last_ok_epoch = 0;          // hora de la última actualización (cabecera)
const char*   tk_err_crypto = "";
const char*   tk_err_av     = "";
const char*   tk_err_yahoo  = "";
const char*   tk_err_fx     = "";
int           tk_tls_heap   = -1;            // heap que ocupó la última conexión HTTPS (bytes)
uint32_t      tk_av_day     = 0;             // YYYYMMDD local del contador
uint8_t       tk_av_count   = 0;             // peticiones a Alpha Vantage ese día

const unsigned long TK_CRYPTO_MS     = 5UL * 60UL * 1000UL;   // CoinGecko: cada 5 min
const uint32_t      TK_AV_EVERY_S    = 6UL * 3600UL;          // Alpha Vantage: como mucho cada 6 h (o más, ver tkAvEveryS)
const unsigned long TK_AV_RETRY_MS   = 60UL * 60UL * 1000UL;  // tras un fallo, 1 h
const uint8_t       TK_AV_MAX_DAY    = 12;                    // de las 25 diarias de la clave
const unsigned long TK_YAHOO_MS      = 15UL * 60UL * 1000UL;  // Yahoo: cada 15 min
const unsigned long TK_GAP_MS        = 4000;                  // entre dos peticiones cualesquiera

// Monedas comunes: símbolo -> id de CoinGecko (/simple/price pide ids; con "symbols" la
// respuesta llega por id y un símbolo ambiguo no dice cuál elige). Cualquier otro texto se
// usa tal cual como id (p. ej. "render-token").
struct TkCoin { const char* sym; const char* id; const char* name; };
static const TkCoin TK_COINS[] = {
  {"btc", "bitcoin", "Bitcoin"},           {"eth", "ethereum", "Ethereum"},
  {"usdt", "tether", "Tether"},            {"bnb", "binancecoin", "BNB"},
  {"sol", "solana", "Solana"},             {"xrp", "ripple", "XRP"},
  {"usdc", "usd-coin", "USD Coin"},        {"ada", "cardano", "Cardano"},
  {"doge", "dogecoin", "Dogecoin"},        {"trx", "tron", "TRON"},
  {"ton", "the-open-network", "Toncoin"},  {"dot", "polkadot", "Polkadot"},
  {"avax", "avalanche-2", "Avalanche"},    {"link", "chainlink", "Chainlink"},
  {"pol", "polygon-ecosystem-token", "Polygon"}, {"ltc", "litecoin", "Litecoin"},
  {"bch", "bitcoin-cash", "Bitcoin Cash"}, {"xlm", "stellar", "Stellar"},
  {"shib", "shiba-inu", "Shiba Inu"},      {"atom", "cosmos", "Cosmos"},
  {"xmr", "monero", "Monero"},             {"uni", "uniswap", "Uniswap"},
};

static const TkCoin* tkCoin(const char* sym) {
  for (const TkCoin& c : TK_COINS) if (strcasecmp(c.sym, sym) == 0 || strcasecmp(c.id, sym) == 0) return &c;
  return nullptr;
}
// Texto -> id de CoinGecko: en minúsculas y solo letras, dígitos, '-', '_' y '.'
static void tkIdClean(const char* in, char* out, size_t n) {
  size_t k = 0;
  for (const char* p = in ? in : ""; *p && k + 1 < n; p++) {
    char c = tolower((unsigned char)*p);
    if (isalnum((unsigned char)c) || c == '-' || c == '_' || c == '.') out[k++] = c;
  }
  out[k] = '\0';
}
// Lo que escribe el usuario -> id: primero la tabla TK_COINS (BTC -> bitcoin); si no, el texto
static void tkIdFrom(const char* text, char* out, size_t n) {
  const TkCoin* c = tkCoin(text);
  if (c) strlcpy(out, c->id, n); else tkIdClean(text, out, n);
}
// id de CoinGecko de una fila de cripto (en minúsculas)
static void tkCoinId(const TickerRow& r, char* out, size_t n) {
  if (r.id[0]) { strlcpy(out, r.id, n); return; }
  const TkCoin* c = tkCoin(r.sym);
  if (c) { strlcpy(out, c->id, n); return; }
  size_t k = 0;
  for (const char* p = r.sym; *p && k + 1 < n; p++) out[k++] = tolower((unsigned char)*p);
  out[k] = '\0';
}

// Solo caracteres seguros en símbolos (van en URLs) y etiquetas (van en JSON y en pantalla)
static void tkClean(const char* in, char* out, size_t n, bool label) {
  size_t k = 0;
  for (const char* p = in ? in : ""; *p && k + 1 < n; p++) {
    char c = *p;
    bool ok = isalnum((unsigned char)c) || c == '.' || c == '-' || c == '_' ||
              (!label && (c == '^' || c == '=')) || (label && (c == ' ' || c == '&' || c == '+' || c == '/'));
    if (ok) out[k++] = c;
  }
  out[k] = '\0';
}
static bool tkKeyValid(const char* k) {
  size_t n = strlen(k);
  if (n < 8 || n >= sizeof(tk_key)) return false;
  for (const char* p = k; *p; p++) if (!isalnum((unsigned char)*p)) return false;
  return true;
}

bool tkUsesYahoo() { return tk_src == 1 && tk_yahoo_ok; }

static void tkFmtNum(double v, int dec, char* out, size_t n);
static void tkMarkOk();
#include "ticker_fx.h"      // divisas: General (ExchangeRate-API) y DolarApi

// ---------------------------------------------------------------- Preferences
struct TkAvSaved { char sym[16]; double price; float chg; bool hasChg; char day[11]; char cur[5]; };

static void tkRowReset(TickerRow& r) {
  r.has = false; r.bad = false; r.hasChg = false; r.price = 0; r.chg = 0; r.cur[0] = r.name[0] = r.day[0] = '\0';
  r.tryMs = 0; r.avFetched = 0; r.src = 0;
  r.fxFrom = 0; r.fxUpd = 0; r.fxDay = 0; r.fxNext = 0;
}

// Moneda de una acción de Alpha Vantage por el sufijo del símbolo ("" si no se sabe)
static const char* tkAvCurrency(const char* sym) {
  const char* dot = strrchr(sym, '.');
  if (!dot) return "USD";
  struct { const char* suf; const char* cur; } m[] = {
    {".LON", "GBX"}, {".TRT", "CAD"}, {".TRV", "CAD"}, {".DEX", "EUR"}, {".FRK", "EUR"},
    {".BSE", "INR"}, {".NSE", "INR"}, {".SHH", "CNY"}, {".SHZ", "CNY"},
  };
  for (auto& e : m) if (strcasecmp(dot, e.suf) == 0) return e.cur;
  return "";
}

static void tkLoadAvSaved(int i) {
  TickerRow& r = tk_rows[i];
  char key[8]; snprintf(key, sizeof(key), "tk_av%d", i);
  TkAvSaved s;
  if (prefs.getBytesLength(key) != sizeof(s) || prefs.getBytes(key, &s, sizeof(s)) != sizeof(s)) return;
  s.sym[sizeof(s.sym) - 1] = '\0'; s.day[sizeof(s.day) - 1] = '\0'; s.cur[sizeof(s.cur) - 1] = '\0';
  if (strcmp(s.sym, r.sym) != 0) return;               // era de otro símbolo
  r.has = true; r.price = s.price; r.chg = s.chg; r.hasChg = s.hasChg; r.src = 1;
  strlcpy(r.day, s.day, sizeof(r.day)); strlcpy(r.cur, s.cur, sizeof(r.cur));
  char tkey[8]; snprintf(tkey, sizeof(tkey), "tk_avt%d", i);
  r.avFetched = prefs.getUInt(tkey, 0);
}

void tickerLoadPrefs() {
  tk_usd      = prefs.getBool("tk_usd", false);
  tk_src      = prefs.getUChar("tk_src", 0) ? 1 : 0;
  tk_yahoo_ok = prefs.getBool("tk_yok", false);
  tk_rot      = prefs.getUChar("tk_rot", 0);
  strlcpy(tk_key, prefs.getString("tk_key", "").c_str(), sizeof(tk_key));
  tk_av_day   = prefs.getUInt("tk_avday", 0);
  tk_av_count = prefs.getUChar("tk_avcnt", 0);
  tk_n = 0;
  JsonDocument doc;
  if (!deserializeJson(doc, prefs.getString("tk_cfg", "[]"))) {
    for (JsonObject o : doc.as<JsonArray>()) {
      if (tk_n >= TK_ROWS) break;
      TickerRow& r = tk_rows[tk_n];
      int t = o["t"] | 0;
      r.type = t == 2 ? TK_FX : (t ? TK_STOCK : TK_CRYPTO);
      if (r.type == TK_FX) tkFxNorm(o["s"] | "", r.sym, sizeof(r.sym));
      else tkClean(o["s"] | "", r.sym, sizeof(r.sym), false);
      if (!r.sym[0]) continue;
      r.id[0] = '\0';
      if (r.type == TK_CRYPTO) tkIdClean(o["i"] | "", r.id, sizeof(r.id));   // sin "i": como hoy, desde "s"
      r.fxSrc = (o["f"] | 0) ? TKFX_DOLARAPI : TKFX_GENERAL;
      tkFxKindClean(o["k"] | "", r.fxKind, sizeof(r.fxKind));
      r.fxSide = (o["d"] | 0) ? 1 : 0;
      if (r.type == TK_FX && r.fxSrc == TKFX_DOLARAPI && tkDaFind(r.sym, r.fxKind) < 0) continue;
      tkClean(o["l"] | "", r.label, sizeof(r.label), true);
      tkRowReset(r);
      tk_n++;
    }
  }
  for (int i = 0; i < tk_n; i++) if (tk_rows[i].type == TK_STOCK && tk_src == 0) tkLoadAvSaved(i);
  for (int i = 0; i < tk_n; i++) if (tk_rows[i].type == TK_FX) tkFxLoadSaved(i);
}

static void tkSaveCfg() {
  JsonDocument doc;
  JsonArray a = doc.to<JsonArray>();
  for (int i = 0; i < tk_n; i++) {
    JsonObject o = a.add<JsonObject>();
    o["s"] = tk_rows[i].sym; o["t"] = tk_rows[i].type; o["l"] = tk_rows[i].label;
    if (tk_rows[i].type == TK_CRYPTO && tk_rows[i].id[0]) o["i"] = tk_rows[i].id;   // la 3.14 lo ignora
    if (tk_rows[i].type == TK_FX) {
      if (tk_rows[i].fxSrc) o["f"] = 1;
      if (tk_rows[i].fxKind[0]) o["k"] = tk_rows[i].fxKind;
      if (tk_rows[i].fxSide) o["d"] = 1;
    }
  }
  String s; serializeJson(doc, s);
  prefs.putString("tk_cfg", s);
}

// ---------------------------------------------------------------- HTTPS
// update_check.h sigue llamando a tkHttpsJson: mismo comportamiento que antes (actualiza tk_tls_heap)
static inline const char* tkHttpsJson(const char* url, JsonDocument& doc, JsonDocument* filter, const char* ua,
                                      int* status = nullptr) {
  return httpsGetJson(url, doc, filter, ua, &tk_tls_heap, status);
}

static uint32_t tkToday() {
  time_t t = time(nullptr); struct tm lt; localtime_r(&t, &lt);
  return (uint32_t)(lt.tm_year + 1900) * 10000U + (lt.tm_mon + 1) * 100U + lt.tm_mday;
}
static void tkMarkOk() { if (tkTimeValid()) tk_last_ok_epoch = (uint32_t)time(nullptr); }

#include "ticker_yahoo.h"   // experimental, aislado: quitar este include y su llamada basta

// ---------------------------------------------------------------- CoinGecko
static void tkFetchCrypto() {
  TraceScope tr(TR_TICKER_FETCH);
  traceDetail("coingecko");
  tk_crypto_try_ms = millis();
  static char ids[TK_ROWS * 64];                      // 9 ids de 63 + comas; static: fuera de la pila
  char id[64], prev[64];
  ids[0] = '\0';
  for (int i = 0; i < tk_n; i++) {
    if (tk_rows[i].type != TK_CRYPTO) continue;
    tkCoinId(tk_rows[i], id, sizeof(id));
    bool dup = false;                                   // repetido: id a id, no por subcadena
    for (int k = 0; k < i && !dup; k++) {
      if (tk_rows[k].type != TK_CRYPTO) continue;
      tkCoinId(tk_rows[k], prev, sizeof(prev));
      dup = strcmp(prev, id) == 0;
    }
    if (dup) continue;
    if (ids[0]) strlcat(ids, ",", sizeof(ids));
    strlcat(ids, id, sizeof(ids));
  }
  if (!ids[0]) return;
  const char* vs = tk_usd ? "usd" : "eur";
  static char url[128 + sizeof(ids)];
  snprintf(url, sizeof(url),
           "https://api.coingecko.com/api/v3/simple/price?ids=%s&vs_currencies=%s&include_24hr_change=true", ids, vs);
  JsonDocument doc;
  const char* err = httpsGetJson(url, doc, nullptr, "LatiddoPulse", &tk_tls_heap);
  if (err[0]) { tk_err_crypto = err; return; }
  char chgKey[16]; snprintf(chgKey, sizeof(chgKey), "%s_24h_change", vs);
  bool any = false, bad = false;
  for (int i = 0; i < tk_n; i++) {
    TickerRow& r = tk_rows[i];
    if (r.type != TK_CRYPTO) continue;
    tkCoinId(r, id, sizeof(id));
    JsonVariant v = doc[id][vs];
    // id desconocido: CoinGecko no lo devuelve (responde {} con HTTP 200); la fila muestra "ID?"
    if (!v.is<double>()) { r.bad = true; r.has = false; bad = true; continue; }
    r.bad = false;
    r.has = true; r.src = 0; r.price = v.as<double>();
    JsonVariant c = doc[id][chgKey];
    r.hasChg = c.is<float>(); r.chg = r.hasChg ? c.as<float>() : 0;
    strlcpy(r.cur, tk_usd ? "USD" : "EUR", sizeof(r.cur));
    const TkCoin* tc = tkCoin(id);                      // por id: también con ids de más de 15
    strlcpy(r.name, tc ? tc->name : "", sizeof(r.name));
    any = true;
  }
  tk_err_crypto = bad ? "not_found" : "";               // por fila: alguna fila con id desconocido
  if (any) { tk_crypto_ok_ms = millis(); tkMarkOk(); }
}

// ---------------------------------------------------------------- Alpha Vantage
// Cada acción como mucho cada max(6 h, 24 h × acciones / 12): con el tope de 12 al día da
// para todas (3 acciones: 6 h; 6: 12 h; 9: 18 h).
static uint32_t tkAvEveryS() {
  uint32_t n = 0;
  for (int i = 0; i < tk_n; i++) if (tk_rows[i].type == TK_STOCK) n++;
  uint32_t every = 24UL * 3600UL * n / TK_AV_MAX_DAY;
  return every > TK_AV_EVERY_S ? every : TK_AV_EVERY_S;
}
static bool tkAvDue(const TickerRow& r) {
  if (r.type != TK_STOCK || tk_src != 0) return false;
  if (r.tryMs && millis() - r.tryMs < TK_AV_RETRY_MS) return false;
  if (r.avFetched && (uint32_t)time(nullptr) - r.avFetched < tkAvEveryS()) return false;
  return true;
}

static void tkFetchAv(int i) {
  TickerRow& r = tk_rows[i];
  TraceScope tr(TR_TICKER_FETCH);
  traceDetail("alphavantage");
  r.tryMs = millis();
  uint32_t today = tkToday();
  if (today != tk_av_day) { tk_av_day = today; tk_av_count = 0; prefs.putUInt("tk_avday", tk_av_day); }
  tk_av_count++;
  prefs.putUChar("tk_avcnt", tk_av_count);           // el tope de 12/día sobrevive a un reinicio
  char sym[48]; tkUrlEncode(r.sym, sym, sizeof(sym));
  char url[200];
  snprintf(url, sizeof(url), "https://www.alphavantage.co/query?function=GLOBAL_QUOTE&symbol=%s&apikey=%s", sym, tk_key);
  JsonDocument doc;
  const char* err = httpsGetJson(url, doc, nullptr, "LatiddoPulse", &tk_tls_heap);
  if (err[0]) { tk_err_av = err; return; }
  // Límite de la clave: {"Note": ...} o {"Information": ...}, no son datos
  if (doc["Note"].is<const char*>() || doc["Information"].is<const char*>()) { tk_err_av = "limit"; return; }
  if (doc["Error Message"].is<const char*>()) { tk_err_av = "not_found"; return; }
  JsonObject q = doc["Global Quote"];
  const char* ps = q["05. price"] | "";
  if (!ps[0]) { tk_err_av = "not_found"; return; }
  double price = atof(ps);
  const char* cs = q["10. change percent"] | "";
  bool hasChg = cs[0] != '\0';
  float chg = hasChg ? atof(cs) : 0;
  char day[11]; strlcpy(day, q["07. latest trading day"] | "", sizeof(day));
  const char* cur = tkAvCurrency(r.sym);
  bool changed = !r.has || r.price != price || r.chg != chg || strcmp(r.day, day) != 0 || r.src != 1;
  r.has = true; r.src = 1; r.price = price; r.chg = chg; r.hasChg = hasChg;
  strlcpy(r.day, day, sizeof(r.day)); strlcpy(r.cur, cur, sizeof(r.cur)); r.name[0] = '\0';
  r.avFetched = tkTimeValid() ? (uint32_t)time(nullptr) : 0;
  r.tryMs = 0;
  tk_err_av = "";
  tk_stock_ok_ms = millis();
  tkMarkOk();
  // Preferences: el dato solo si cambió; la hora de la consulta siempre (<= 12 al día)
  char key[8];
  if (changed) {
    TkAvSaved s = {};
    strlcpy(s.sym, r.sym, sizeof(s.sym)); s.price = price; s.chg = chg; s.hasChg = hasChg;
    strlcpy(s.day, day, sizeof(s.day)); strlcpy(s.cur, cur, sizeof(s.cur));
    snprintf(key, sizeof(key), "tk_av%d", i);
    prefs.putBytes(key, &s, sizeof(s));
  }
  snprintf(key, sizeof(key), "tk_avt%d", i);
  prefs.putUInt(key, r.avFetched);
}

// ---------------------------------------------------------------- planificador
// Una petición como mucho por vuelta, nunca durante un toque, con TK_GAP_MS entre dos, y
// solo con la pantalla Ticker abierta (una conexión TLS bloquea el bucle 1-3 s).
static unsigned long tk_last_req_ms = 0;
static bool tkFetchOne() {
  if (tk_last_req_ms && millis() - tk_last_req_ms < TK_GAP_MS) return false;
  bool hasCrypto = false;
  for (int i = 0; i < tk_n; i++) hasCrypto |= tk_rows[i].type == TK_CRYPTO;
  if (hasCrypto && (!tk_crypto_try_ms || millis() - tk_crypto_try_ms >= TK_CRYPTO_MS)) {
    tk_last_req_ms = millis(); tkFetchCrypto(); return true;
  }
  if (tkFxFetchOne()) { tk_last_req_ms = millis(); return true; }
  if (tk_src == 0) {
    if (!tk_key[0]) { for (int i = 0; i < tk_n; i++) if (tk_rows[i].type == TK_STOCK) { tk_err_av = "no_key"; break; } return false; }
    if (!tkTimeValid()) return false;              // la regla de 6 h necesita la hora (NTP)
    if (tkToday() == tk_av_day && tk_av_count >= TK_AV_MAX_DAY) { tk_err_av = "daily_cap"; return false; }
    for (int i = 0; i < tk_n; i++) if (tkAvDue(tk_rows[i])) { tk_last_req_ms = millis(); tkFetchAv(i); return true; }
  } else if (tkUsesYahoo()) {
    // Yahoo: solo la página visible (las demás conservan su último dato)
    int a = tk_page * TK_PER_PAGE, b = min(tk_n, a + TK_PER_PAGE);
    for (int i = a; i < b; i++) if (tkYahooDue(tk_rows[i])) { tk_last_req_ms = millis(); tkFetchYahoo(i); return true; }
  }
  return false;
}

// ---------------------------------------------------------------- formato
// Miles con punto y decimales con coma (estilo español), con dec decimales
static void tkFmtNum(double v, int dec, char* out, size_t n) {
  char raw[32]; snprintf(raw, sizeof(raw), "%.*f", dec, fabs(v));
  char* dot = strchr(raw, '.');
  size_t intLen = dot ? (size_t)(dot - raw) : strlen(raw);
  size_t k = 0;
  if (v < 0 && k + 1 < n) out[k++] = '-';
  for (size_t i = 0; i < intLen && k + 1 < n; i++) {
    out[k++] = raw[i];
    size_t left = intLen - i - 1;
    if (left && left % 3 == 0 && k + 1 < n) out[k++] = '.';
  }
  if (dot && k + 1 < n) {
    out[k++] = ',';
    for (const char* p = dot + 1; *p && k + 1 < n; p++) out[k++] = *p;
  }
  out[k] = '\0';
}
// Cripto y acciones: 0 decimales desde 10.000, 2 desde 1 y 4 por debajo de 1 (para que 0,18 no
// salga como 0). Las divisas tienen su regla (tkFmtFx).
static void tkFmtPrice(double v, char* out, size_t n) {
  tkFmtNum(v, fabs(v) >= 10000 ? 0 : (fabs(v) >= 1 ? 2 : 4), out, n);
}
static void tkFmtPct(float v, char* out, size_t n) {
  char raw[16]; snprintf(raw, sizeof(raw), "%.2f", fabsf(v));
  for (char* p = raw; *p; p++) if (*p == '.') *p = ',';
  snprintf(out, n, "%s %%", raw);
}
static void tkFmtClose(const char* day, char* out, size_t n) {   // "2026-11-10" -> "close 10 Nov"
  static const char* M[] = {"Jan","Feb","Mar","Apr","May","Jun","Jul","Aug","Sep","Oct","Nov","Dec"};
  int y, m, d;
  if (sscanf(day, "%d-%d-%d", &y, &m, &d) == 3 && m >= 1 && m <= 12) snprintf(out, n, "close %d %s", d, M[m - 1]);
  else strlcpy(out, "close", n);
}

// ---------------------------------------------------------------- pantalla
// Filas de 60 px (36..215) y pie en y 222..229: queda dentro de la zona visible del panel
// (en 3.10.0, con el texto en y 229, se veía cortado por abajo).
static const int TK_HDR_H = 34, TK_ROW_Y = 36, TK_ROW_H = 60, TK_FOOT_Y = 216, TK_FOOT_TEXT_Y = 222;

// Recorta s para que quepa en maxW px con la fuente actual; si recorta, termina en "."
// (las fuentes del aparato no tienen "…")
static void tkFitDot(char* s, int maxW) {
  if (tft.textWidth(s) <= maxW) return;
  size_t n = strlen(s);
  char t[40];
  while (n > 0) {
    s[--n] = '\0';
    while (n > 0 && s[n - 1] == ' ') s[--n] = '\0';   // sin espacio antes del punto
    snprintf(t, sizeof(t), "%s.", s);
    if (tft.textWidth(t) <= maxW) { strcpy(s, t); return; }
  }
  s[0] = '\0';
}
static char tk_shown[TK_PER_PAGE + 2][64];   // clave de lo visible por zona: cabecera, 3 huecos, pie

static int tkPages() { return tk_n > TK_PER_PAGE ? (tk_n + TK_PER_PAGE - 1) / TK_PER_PAGE : 1; }

static inline uint16_t tkAmber() { return uiAmber(); }
static uint16_t tkGrey()   { return tft.color565(139, 152, 165); }
static uint16_t tkLight()  { return tft.color565(175, 185, 195); }
static uint16_t tkDim()    { return tft.color565(90, 100, 110); }
static inline uint16_t tkUp()    { return uiUp(); }     // #3DDC84
static inline uint16_t tkDown()  { return uiDown(); }

// Textos de una fila (lo que se ve), también para la clave de repintado
struct TkView { char top[16]; char sub[24]; char mark[16]; char price[20]; char cur[5]; char pct[12]; int dir; };
static void tkView(int i, TkView& v) {
  const TickerRow& r = tk_rows[i];
  memset(&v, 0, sizeof(v));
  if (r.label[0]) strlcpy(v.top, r.label, sizeof(v.top));
  else { size_t k = 0; for (const char* p = r.sym; *p && k + 1 < sizeof(v.top); p++) v.top[k++] = toupper((unsigned char)*p); }
  if (r.name[0])       strlcpy(v.sub, r.name, sizeof(v.sub));
  else if (r.label[0]) { size_t k = 0; for (const char* p = r.sym; *p && k + 1 < sizeof(v.sub); p++) v.sub[k++] = toupper((unsigned char)*p); }
  if (r.type == TK_CRYPTO && r.bad) { strlcpy(v.price, "ID?", sizeof(v.price)); return; }
  if (r.type == TK_FX) {
    // Arriba el par (o la etiqueta, y entonces el par abajo); abajo el tipo de DolarApi
    char kind[sizeof(v.sub)]; tkFxSub(r, kind, sizeof(kind));
    if (kind[0]) {
      if (r.label[0]) { strlcat(v.sub, " ", sizeof(v.sub)); strlcat(v.sub, kind, sizeof(v.sub)); }
      else strlcpy(v.sub, kind, sizeof(v.sub));
    }
    if (r.bad) { strlcpy(v.price, "N/A", sizeof(v.price)); return; }
    if (!r.has) { strlcpy(v.price, "--", sizeof(v.price)); return; }
    tkFxMark(r, v.mark, sizeof(v.mark));
    tkFmtFx(r.price, v.price, sizeof(v.price));
    strlcpy(v.cur, r.cur, sizeof(v.cur));
    // cambio frente a hace ~24 h, como las cripto (sin referencia de al menos 20 h: nada)
    if (r.hasChg) { tkFmtPct(r.chg, v.pct, sizeof(v.pct)); v.dir = r.chg > 0.0049f ? 1 : (r.chg < -0.0049f ? -1 : 0); }
    return;
  }
  if (!r.has) { strlcpy(v.price, "--", sizeof(v.price)); return; }
  if (r.src == 1) tkFmtClose(r.day, v.mark, sizeof(v.mark)); else strlcpy(v.mark, "live", sizeof(v.mark));
  tkFmtPrice(r.price, v.price, sizeof(v.price));
  strlcpy(v.cur, r.cur, sizeof(v.cur));
  if (r.hasChg) { tkFmtPct(r.chg, v.pct, sizeof(v.pct)); v.dir = r.chg > 0.0049f ? 1 : (r.chg < -0.0049f ? -1 : 0); }
}

static void tkDrawHeader() {
  tft.fillRect(0, 0, 240, TK_HDR_H, TFT_BLACK);
  tft.setTextDatum(TL_DATUM);
  tft.setTextFont(4);
  tft.setTextColor(tkAmber(), TFT_BLACK);
  tft.drawString("Ticker", 10, 6);
  char right[24] = "";
  bool hasCrypto = false;
  for (int i = 0; i < tk_n; i++) hasCrypto |= tk_rows[i].type == TK_CRYPTO;
  if (hasCrypto) strlcpy(right, tk_usd ? "USD" : "EUR", sizeof(right));
  if (tk_last_ok_epoch) {
    time_t t = tk_last_ok_epoch; struct tm lt; localtime_r(&t, &lt);
    char hm[8]; snprintf(hm, sizeof(hm), "%02d:%02d", lt.tm_hour, lt.tm_min);
    if (right[0]) strlcat(right, "  ", sizeof(right));
    strlcat(right, hm, sizeof(right));
  }
  tft.setTextFont(2);
  tft.setTextDatum(TR_DATUM);
  tft.setTextColor(tkGrey(), TFT_BLACK);
  tft.drawString(right, 232, 10);
  tft.setTextDatum(TL_DATUM);
}

// slot: hueco 0..2 de la página; onPage: filas en esta página (la línea va entre filas)
static void tkDrawRow(int slot, int onPage, const TkView& v) {
  const int y = TK_ROW_Y + slot * TK_ROW_H;
  tft.fillRect(0, y, 240, TK_ROW_H, TFT_BLACK);
  if (slot < onPage - 1) tft.drawFastHLine(10, y + TK_ROW_H - 2, 220, tft.color565(40, 44, 50));   // línea fina oscura

  // Derecha, arriba: precio (Font 4, blanco) y moneda en pequeño
  tft.setTextDatum(TR_DATUM);
  tft.setTextFont(2);
  int curW = v.cur[0] ? tft.textWidth(v.cur) + 4 : 0;
  if (v.cur[0]) { tft.setTextColor(tkGrey(), TFT_BLACK); tft.drawString(v.cur, 232, y + 12); }
  tft.setTextFont(4);
  tft.setTextColor(TFT_WHITE, TFT_BLACK);
  int priceW = tft.textWidth(v.price);
  tft.drawString(v.price, 232 - curW, y + 4);
  int priceLeft = 232 - curW - priceW;

  // Izquierda, arriba: símbolo o etiqueta en ámbar, siempre antes del precio (incluida la
  // moneda) con 6 px de separación. Font 4 si cabe; si no, Font 2 en la línea de la moneda
  // (misma línea base que el precio); si tampoco, recortada y terminada en ".".
  char top[sizeof(v.top)]; strlcpy(top, v.top, sizeof(top));
  const int topAvail = priceLeft - 6 - 10;
  tft.setTextDatum(TL_DATUM);
  tft.setTextColor(tkAmber(), TFT_BLACK);
  tft.setTextFont(4);
  if (tft.textWidth(top) <= topAvail) {
    tft.drawString(top, 10, y + 4);
  } else {
    tft.setTextFont(2);
    tkFitDot(top, topAvail);
    tft.drawString(top, 10, y + 12);
  }

  // Derecha, abajo: triángulo y variación
  int chgLeft = 232;
  if (v.pct[0]) {
    uint16_t col = v.dir > 0 ? tkUp() : (v.dir < 0 ? tkDown() : tkLight());
    tft.setTextFont(2);
    tft.setTextDatum(TR_DATUM);
    tft.setTextColor(col, TFT_BLACK);
    tft.drawString(v.pct, 232, y + 34);
    int tx = 232 - tft.textWidth(v.pct) - 12, ty = y + 42;
    if (v.dir > 0)      tft.fillTriangle(tx, ty + 4, tx + 8, ty + 4, tx + 4, ty - 3, col);
    else if (v.dir < 0) tft.fillTriangle(tx, ty - 3, tx + 8, ty - 3, tx + 4, ty + 4, col);
    else                tft.fillRect(tx, ty, 8, 2, col);
    chgLeft = tx - 6;
  }

  // Izquierda, abajo: nombre (Font 2, gris claro) y marca "live" / "close DD Mon" (Font 1),
  // siempre antes de la variación (chgLeft ya deja 6 px). Si no cabe todo, el nombre se
  // recorta con "."; si ni así queda sitio para 3 letras del nombre, la marca no se dibuja.
  tft.setTextDatum(TL_DATUM);
  const int subAvail = chgLeft - 10;
  tft.setTextFont(1);
  char mark[sizeof(v.mark)]; strlcpy(mark, v.mark, sizeof(mark));
  int markW = mark[0] ? tft.textWidth(mark) : 0;
  tft.setTextFont(2);
  char sub[sizeof(v.sub)]; strlcpy(sub, v.sub, sizeof(sub));
  const int gap = (sub[0] && mark[0]) ? 6 : 0;
  if (sub[0] && tft.textWidth(sub) + gap + markW > subAvail) {
    if (mark[0] && subAvail - gap - markW < tft.textWidth("WW.")) { mark[0] = '\0'; markW = 0; }
    tkFitDot(sub, subAvail - (mark[0] ? gap + markW : 0));
  }
  if (!sub[0] && markW > subAvail) mark[0] = '\0';
  int x = 10;
  if (sub[0]) { tft.setTextColor(tkLight(), TFT_BLACK); tft.drawString(sub, x, y + 34); x += tft.textWidth(sub) + gap; }
  if (mark[0]) {
    tft.setTextFont(1);
    tft.setTextColor(tkGrey(), TFT_BLACK);
    tft.drawString(mark, x, y + 39);
  }
}

// Texto del pie con estas fuentes en maxW px (w: ancho de un texto en Font 1). Solo
// ExchangeRate-API: "Rates by ExchangeRate-API". Si no: "Data: " y los nombres; si no cabe,
// nombres cortos ("AlphaVantage", "Yahoo", "ER-API"); luego "AV" por AlphaVantage; luego sin
// "Data: "; y, si aun así no cabe (CoinGecko + currency-api + DolarApi con "1/3"),
// "currency" por currency-api. CoinGecko (su plan gratis pide citarlo con su nombre), ER-API
// y DolarApi nunca se recortan.
static void tkFooterCompose(char* out, size_t n, int maxW, int (*w)(const char*),
                            bool c, bool s, bool yahoo, bool er, bool ca, bool da) {
  out[0] = '\0';
  if (!c && !s && !er && !ca && !da) return;
  if (er && !c && !s && !ca && !da) { strlcpy(out, "Rates by ExchangeRate-API", n); return; }   // 150 px: siempre cabe
  for (int level = 0; level < 5; level++) {
    const bool shortN = level >= 1, av = level >= 2, prefix = level <= 2, cur = level >= 4;
    out[0] = '\0';
    bool first = true;
    if (prefix) strlcpy(out, "Data:", n);
    auto add = [&](const char* name) {
      if (out[0]) strlcat(out, first ? " " : ", ", n);
      strlcat(out, name, n); first = false;
    };
    if (c) add("CoinGecko");
    if (s) add(yahoo ? (shortN ? "Yahoo" : "Yahoo Finance") : (av ? "AV" : (shortN ? "AlphaVantage" : "Alpha Vantage")));
    if (er) add(shortN ? "ER-API" : "ExchangeRate-API");
    if (ca) add(cur ? "currency" : "currency-api");
    if (da) add("DolarApi");
    if (w(out) <= maxW) return;
  }
  // No pasa (en una página hay como mucho 3 fuentes): se queda el más corto, entero
}

// Pie con las fuentes de las filas de la página visible (con 3 filas o menos, todas). Divisas:
// la fuente de la que vino el dato de cada fila. maxW: 220 px sin páginas (x 10..230); con
// "1/3" a la derecha, 194.
static int tkFooterW(const char* t) { return tft.textWidth(t); }
static void tkFooterText(char* out, size_t n, int maxW) {
  bool c = false, s = false, er = false, ca = false, da = false;
  const int a = tk_page * TK_PER_PAGE, b = min(tk_n, a + TK_PER_PAGE);
  for (int i = a; i < b; i++) {
    const TickerRow& r = tk_rows[i];
    c |= r.type == TK_CRYPTO; s |= r.type == TK_STOCK;
    if (r.type != TK_FX) continue;
    uint8_t f = r.has ? r.fxFrom : (r.fxSrc == TKFX_DOLARAPI ? TKFX_FROM_DA : TKFX_FROM_ER);
    er |= f == TKFX_FROM_ER; ca |= f == TKFX_FROM_CA; da |= f == TKFX_FROM_DA;
  }
  tft.setTextFont(1);
  tkFooterCompose(out, n, maxW, tkFooterW, c, s, tkUsesYahoo(), er, ca, da);
}

// Pie: fuentes a la izquierda y, con más de 3 filas, la página ("1/3") a la derecha
static void tkDrawFooter(const char* txt, const char* page) {
  tft.fillRect(0, TK_FOOT_Y, 240, 240 - TK_FOOT_Y, TFT_BLACK);
  tft.setTextDatum(TL_DATUM);
  tft.setTextFont(1);
  tft.setTextColor(tkDim(), TFT_BLACK);
  tft.drawString(txt, 10, TK_FOOT_TEXT_Y);
  if (page[0]) {
    tft.setTextDatum(TR_DATUM);
    tft.setTextColor(tkGrey(), TFT_BLACK);
    tft.drawString(page, 230, TK_FOOT_TEXT_Y);
    tft.setTextDatum(TL_DATUM);
  }
}

// Repinta solo las zonas cuya clave cambió (force: todas)
static void tkRefresh(bool force) {
  TraceScope tr(TR_DRAW_TICKER);
  tft.setTextSize(1);
  char key[64];
  // cabecera
  snprintf(key, sizeof(key), "%d|%lu", (int)tk_usd, (unsigned long)(tk_last_ok_epoch / 60));
  if (force || strcmp(key, tk_shown[0])) { tkDrawHeader(); strlcpy(tk_shown[0], key, sizeof(key)); }
  if (tk_n == 0) {
    if (force) {
      tft.fillRect(0, TK_ROW_Y, 240, TK_FOOT_Y - TK_ROW_Y, TFT_BLACK);
      tft.setTextFont(2); tft.setTextDatum(TC_DATUM); tft.setTextColor(tkLight(), TFT_BLACK);
      tft.drawString("Add symbols in", 120, 104); tft.drawString("Apps > Ticker", 120, 122);
      tft.setTextDatum(TL_DATUM);
    }
    return;
  }
  if (tk_page >= tkPages()) tk_page = 0;
  const int first = tk_page * TK_PER_PAGE, onPage = min(TK_PER_PAGE, tk_n - first);
  for (int slot = 0; slot < TK_PER_PAGE; slot++) {
    const int i = first + slot;
    if (slot >= onPage) {                                  // hueco vacío (última página)
      if (force || tk_shown[1 + slot][0] != '-') {
        tft.fillRect(0, TK_ROW_Y + slot * TK_ROW_H, 240, TK_ROW_H, TFT_BLACK);
        strlcpy(tk_shown[1 + slot], "-", sizeof(tk_shown[0]));
      }
      continue;
    }
    TkView v; tkView(i, v);
    snprintf(key, sizeof(key), "%s|%s|%s|%s|%s|%s|%d|%d", v.top, v.sub, v.mark, v.price, v.cur, v.pct, v.dir, onPage);
    if (force || strcmp(key, tk_shown[1 + slot])) { tkDrawRow(slot, onPage, v); strlcpy(tk_shown[1 + slot], key, sizeof(key)); }
  }
  char page[24] = "";
  if (tkPages() > 1) snprintf(page, sizeof(page), "%d/%d", tk_page + 1, tkPages());
  tft.setTextFont(1);
  const int pageW = page[0] ? tft.textWidth(page) + 8 : 0;
  tkFooterText(key, sizeof(key), 220 - pageW);
  char fkey[sizeof(key) + sizeof(page) + 2]; snprintf(fkey, sizeof(fkey), "%s|%s", key, page);
  if (force || strcmp(fkey, tk_shown[TK_PER_PAGE + 1])) { tkDrawFooter(key, page); strlcpy(tk_shown[TK_PER_PAGE + 1], fkey, sizeof(tk_shown[0])); }
}

// Al ENTRAR en Ticker
void drawTicker() {
  TraceScope tr(TR_DRAW_TICKER);
  tk_page_ms = millis();                                 // la rotación cuenta desde aquí
  tft.fillScreen(TFT_BLACK);
  tkRefresh(true);
}

// Página siguiente, en bucle (toque corto o rotación). Repinta la pantalla entera.
static void tkNextPage() {
  tk_page = (tk_page + 1) % tkPages();
  tk_page_ms = millis();
  drawTicker();
}

// Toque corto en Ticker: página siguiente (con 3 filas o menos no hace nada)
void tickerShortPress() {
  if (tkPages() > 1) tkNextPage();
}

// Llamar en cada vuelta de loop(): descargas y repintado, solo con la pantalla Ticker abierta
void tickerLoop(bool touching) {
  if (!app_ticker_on || currentState != STATE_TICKER) return;
  static unsigned long lastCheck = 0;
  if (!tk_page_ms) tk_page_ms = millis();
  if (tk_rot && tkPages() > 1 && !touching && millis() - tk_page_ms >= tk_rot * 1000UL) { tkNextPage(); return; }
  if (!touching && tkFetchOne()) { tkRefresh(false); lastCheck = millis(); return; }
  if (millis() - lastCheck >= 500) { lastCheck = millis(); tkRefresh(false); }
}

// ---------------------------------------------------------------- endpoints
// Fila i de cripto con id desconocido, contando una sola vez cada id repetido
static bool tkBadFirst(int i, char* id, size_t n) {
  if (tk_rows[i].type != TK_CRYPTO || !tk_rows[i].bad) return false;
  tkCoinId(tk_rows[i], id, n);
  char prev[64];
  for (int k = 0; k < i; k++) {
    if (tk_rows[k].type != TK_CRYPTO || !tk_rows[k].bad) continue;
    tkCoinId(tk_rows[k], prev, sizeof(prev));
    if (strcmp(prev, id) == 0) return false;
  }
  return true;
}
// La clave de Alpha Vantage nunca sale: solo si hay una guardada y sus 4 últimos caracteres.
static void tkConfigJson(String& j) {
  JsonDocument doc;
  JsonArray rows = doc["rows"].to<JsonArray>();
  for (int i = 0; i < tk_n; i++) {
    const TickerRow& r = tk_rows[i];
    JsonObject o = rows.add<JsonObject>();
    // cripto con id propio (no de la tabla): el portal ve el id entero, aunque pase de 15
    o["symbol"] = (r.type == TK_CRYPTO && r.id[0] && !tkCoin(r.sym)) ? r.id : r.sym;
    o["type"]   = r.type == TK_STOCK ? "stock" : (r.type == TK_FX ? "fx" : "crypto");
    o["label"]  = r.label;
    if (r.type == TK_CRYPTO || r.type == TK_FX) o["bad"] = r.bad;
    if (r.type == TK_FX) {
      o["fx_src"]  = r.fxSrc == TKFX_DOLARAPI ? "dolarapi" : "general";
      o["fx_kind"] = r.fxKind;
      o["fx_side"] = r.fxSide ? "buy" : "sell";
      if (r.has) { o["fx_value"] = r.price; o["fx_updated"] = r.fxUpd; }
    }
  }
  doc["currency"]  = tk_usd ? "usd" : "eur";
  doc["source"]    = tk_src ? "yahoo" : "alphavantage";
  doc["yahoo_ok"]  = tk_yahoo_ok;
  doc["rotate"]    = tk_rot;
  doc["max_rows"]  = TK_ROWS;
  size_t kl = strlen(tk_key);
  doc["key_saved"] = kl > 0;
  doc["key_tail"]  = kl >= 4 ? tk_key + kl - 4 : "";
  serializeJson(doc, j);
}

void handleTickerConfig() {
  String j; tkConfigJson(j);
  server.send(200, "application/json", j);
}

// POST /ticker-save {rows:[{symbol,type,label[,fx_src,fx_kind,fx_side]}], currency, source, yahoo_ok, key?, clear_key?}
// type: crypto, stock o fx (divisa: symbol "EUR/MXN"; fx_src general o dolarapi; con DolarApi,
// fx_kind y fx_side sell/buy). Un par no válido o que DolarApi no tiene: 400 sin guardar nada.
// Todos los campos son opcionales; "key" vacío no cambia la clave guardada. Si hay cripto
// nuevas, las comprueba con UNA petición a CoinGecko (la misma de cada 5 min, que deja los
// precios) y responde unknown:[ids] y check:"" o el error de esa petición.
void handleTickerSave() {
  JsonDocument doc;
  if (deserializeJson(doc, server.arg("plain"))) {
    server.send(400, "application/json", "{\"ok\":false,\"error\":\"json parse error\"}");
    return;
  }
  if (doc["key"].is<const char*>() && strlen(doc["key"].as<const char*>()) > 0) {
    if (!tkKeyValid(doc["key"])) {
      server.send(400, "application/json", "{\"ok\":false,\"error\":\"the key must be 8-47 letters and digits\"}");
      return;
    }
  }
  // Divisas: se comprueban todas antes de cambiar nada
  if (doc["rows"].is<JsonArray>()) {
    int n = 0;
    for (JsonObject o : doc["rows"].as<JsonArray>()) {
      if (n++ >= TK_ROWS) break;
      if (strcmp(o["type"] | "", "fx") != 0) continue;
      char pair[8]; tkFxNorm(o["symbol"] | "", pair, sizeof(pair));
      if (!pair[0]) { server.send(400, "application/json", "{\"ok\":false,\"error\":\"a currency pair must be two different 3-letter codes, like EUR/MXN\"}"); return; }
      char kind[12]; tkFxKindClean(o["fx_kind"] | "", kind, sizeof(kind));
      if (strcmp(o["fx_src"] | "general", "dolarapi") == 0 && tkDaFind(pair, kind) < 0) {
        server.send(400, "application/json", "{\"ok\":false,\"error\":\"DolarApi does not have that pair or type\"}"); return;
      }
    }
  }
  bool newSrcYahoo = doc["source"].is<const char*>() ? strcmp(doc["source"], "yahoo") == 0 : tk_src == 1;
  bool newYahooOk  = doc["yahoo_ok"].is<bool>() ? doc["yahoo_ok"].as<bool>() : tk_yahoo_ok;
  if (newSrcYahoo && !newYahooOk) {
    server.send(400, "application/json", "{\"ok\":false,\"error\":\"accept the Yahoo notice first\"}");
    return;
  }
  if (doc["currency"].is<const char*>()) {
    bool usd = strcmp(doc["currency"], "usd") == 0;
    if (usd != tk_usd) { tk_usd = usd; tk_crypto_try_ms = 0; for (int i = 0; i < tk_n; i++) if (tk_rows[i].type == TK_CRYPTO) tk_rows[i].has = false; }
    prefs.putBool("tk_usd", tk_usd);
  }
  if ((newSrcYahoo ? 1 : 0) != tk_src) {
    tk_src = newSrcYahoo ? 1 : 0;
    for (int i = 0; i < tk_n; i++) if (tk_rows[i].type == TK_STOCK) tkRowReset(tk_rows[i]);
    if (tk_src == 0) for (int i = 0; i < tk_n; i++) if (tk_rows[i].type == TK_STOCK) tkLoadAvSaved(i);
  }
  prefs.putUChar("tk_src", tk_src);
  if (doc["rotate"].is<int>()) {
    int rot = doc["rotate"].as<int>();
    tk_rot = (rot == 10 || rot == 20 || rot == 30 || rot == 60) ? rot : 0;
    prefs.putUChar("tk_rot", tk_rot);
    tk_page_ms = millis();
  }
  tk_yahoo_ok = newYahooOk;
  prefs.putBool("tk_yok", tk_yahoo_ok);
  if (doc["clear_key"] | false) { tk_key[0] = '\0'; prefs.remove("tk_key"); }
  if (doc["key"].is<const char*>() && strlen(doc["key"].as<const char*>()) > 0) {
    strlcpy(tk_key, doc["key"], sizeof(tk_key));
    prefs.putString("tk_key", tk_key);
    for (int i = 0; i < tk_n; i++) tk_rows[i].tryMs = 0;
  }
  bool checked = false;
  const char* checkErr = "";
  if (doc["rows"].is<JsonArray>()) {
    static TickerRow old[TK_ROWS]; int oldN = tk_n;   // static: fuera de la pila (aquí también va la petición TLS)
    memcpy(old, tk_rows, sizeof(old));
    tk_n = 0;
    bool newCrypto = false;                       // alguna cripto nueva o que ya era desconocida
    for (JsonObject o : doc["rows"].as<JsonArray>()) {
      if (tk_n >= TK_ROWS) break;
      TickerRow r = {};
      char full[64];                              // el texto entero: un id puede pasar de 15
      const char* ty = o["type"] | "crypto";
      r.type = strcmp(ty, "stock") == 0 ? TK_STOCK : (strcmp(ty, "fx") == 0 ? TK_FX : TK_CRYPTO);
      if (r.type == TK_FX) tkFxNorm(o["symbol"] | "", full, sizeof(full));
      else tkClean(o["symbol"] | "", full, sizeof(full), false);
      strlcpy(r.sym, full, sizeof(r.sym));
      if (!r.sym[0]) continue;
      if (r.type == TK_CRYPTO) tkIdFrom(full, r.id, sizeof(r.id));
      if (r.type == TK_FX) {
        r.fxSrc = strcmp(o["fx_src"] | "general", "dolarapi") == 0 ? TKFX_DOLARAPI : TKFX_GENERAL;
        if (r.fxSrc == TKFX_DOLARAPI) {
          tkFxKindClean(o["fx_kind"] | "", r.fxKind, sizeof(r.fxKind));
          int se = tkDaFind(r.sym, r.fxKind);
          if (!r.fxKind[0] && se >= 0) strlcpy(r.fxKind, TK_DA[se].kind, sizeof(r.fxKind));   // el único del país
          r.fxSide = tkDaHasSides(se) && strcmp(o["fx_side"] | "sell", "buy") == 0 ? 1 : 0;
        }
      }
      tkClean(o["label"] | "", r.label, sizeof(r.label), true);
      tkRowReset(r);
      // misma fila (cripto: mismo id; acción: mismo símbolo): conserva su último dato
      bool same = false;
      char idOld[64];
      for (int k = 0; k < oldN && !same; k++) {
        if (old[k].type != r.type) continue;
        if (r.type == TK_CRYPTO) { tkCoinId(old[k], idOld, sizeof(idOld)); same = strcmp(idOld, r.id) == 0; }
        else if (r.type == TK_FX) same = strcmp(old[k].sym, r.sym) == 0 && old[k].fxSrc == r.fxSrc &&
                                         strcmp(old[k].fxKind, r.fxKind) == 0 && old[k].fxSide == r.fxSide;
        else same = strcasecmp(old[k].sym, r.sym) == 0;
        if (same) {
          TickerRow nw = r;
          r = old[k]; strlcpy(r.label, nw.label, sizeof(r.label));
          if (r.type == TK_CRYPTO) { strlcpy(r.sym, nw.sym, sizeof(r.sym)); strlcpy(r.id, nw.id, sizeof(r.id)); }
        }
      }
      if (r.type == TK_CRYPTO && (!same || r.bad)) newCrypto = true;
      tk_rows[tk_n++] = r;
    }
    tkSaveCfg();
    tkFxHistMove(old, oldN);                      // el historial del cambio en 24 h va con su fila
    // Divisas: el último dato va con la posición de la fila ("tk_fx<i>"); una fila nueva o movida
    // vuelve a guardarlo en su sitio (y una nueva se pide en la siguiente vuelta)
    for (int i = 0; i < tk_n; i++) if (tk_rows[i].type == TK_FX && tk_rows[i].has) tkFxSave(i);
    for (int i = 0; i < tk_n; i++) if (tk_rows[i].type == TK_FX && !tk_rows[i].has) tkFxLoadSaved(i);
    if (newCrypto) {
      // Una sola petición: comprueba los ids y trae los precios (tkFetchCrypto marca r.bad)
      tk_last_req_ms = millis();
      tkFetchCrypto();
      checked = true;
      checkErr = strcmp(tk_err_crypto, "not_found") != 0 ? tk_err_crypto : "";
    }
    if (!checked) tk_crypto_try_ms = 0;           // sin cripto nuevas: cripto en la siguiente vuelta
    for (int i = 0; i < tk_n; i++) if (tk_rows[i].type == TK_STOCK && !tk_rows[i].has && tk_src == 0) tkLoadAvSaved(i);
  }
  if (tk_page >= tkPages()) tk_page = 0;
  if (currentState == STATE_TICKER) { memset(tk_shown, 0, sizeof(tk_shown)); drawTicker(); }
  String j; tkConfigJson(j);
  String unknown = "[";
  char id[64];
  for (int i = 0; i < tk_n; i++) {
    if (!tkBadFirst(i, id, sizeof(id))) continue;
    if (unknown.length() > 1) unknown += ",";
    unknown += "\""; unknown += id; unknown += "\"";
  }
  unknown += "]";
  j = "{\"ok\":true,\"unknown\":" + unknown + ",\"check\":\"" + String(checkErr) + "\"," + j.substring(1);
  server.send(200, "application/json", j);
}

// Campos de /api/status (sin la clave)
void tickerStatusJson(String& json) {
  json += "\"app_ticker_on\":"     + String(app_ticker_on ? "true" : "false") + ",";
  json += "\"ticker_rows\":"       + String(tk_n) + ",";
  json += "\"ticker_page\":"       + String(tk_page + 1) + ",";
  json += "\"ticker_pages\":"      + String(tkPages()) + ",";
  json += "\"ticker_rotate_s\":"   + String(tk_rot) + ",";
  json += "\"ticker_av_every_s\":" + String(tkAvEveryS()) + ",";
  json += "\"ticker_crypto_s\":"   + String(tk_crypto_ok_ms ? (long)((millis() - tk_crypto_ok_ms) / 1000UL) : -1L) + ",";
  json += "\"ticker_stock_s\":"    + String(tk_stock_ok_ms ? (long)((millis() - tk_stock_ok_ms) / 1000UL) : -1L) + ",";
  json += "\"ticker_err_crypto\":\"" + String(tk_err_crypto) + "\",";
  json += "\"ticker_err_av\":\""     + String(tk_err_av) + "\",";
  json += "\"ticker_err_yahoo\":\""  + String(tk_err_yahoo) + "\",";
  json += "\"ticker_err_fx\":\""     + String(tk_err_fx) + "\",";
  json += "\"ticker_fx_s\":"       + String(tk_fx_ok_ms ? (long)((millis() - tk_fx_ok_ms) / 1000UL) : -1L) + ",";
  // Divisas: valor actual, referencia del cambio en 24 h (valor y hora, epoch) y el cambio.
  json += "\"ticker_fx\":[";
  {
    bool first = true;
    TkFxHist& h = tk_fxh;
    char num[24];
    for (int i = 0; i < tk_n; i++) {
      const TickerRow& r = tk_rows[i];
      if (r.type != TK_FX) continue;
      tkFxHistLoad(i, h);
      const int k = r.has ? tkFxRefIdx(h, r.fxUpd) : -1;
      if (!first) json += ",";
      first = false;
      json += "{\"row\":" + String(i + 1) + ",\"pair\":\"" + String(r.sym) + "\",\"kind\":\"" + String(r.fxKind) +
              "\",\"side\":\"" + String(r.fxSide ? "buy" : "sell") + "\",";
      snprintf(num, sizeof(num), "%.6g", r.has ? r.price : 0.0);
      json += "\"value\":" + String(r.has ? num : "null") + ",\"updated\":" + String(r.has ? (long)r.fxUpd : 0L) + ",";
      snprintf(num, sizeof(num), "%.6g", k >= 0 ? h.p[k].v : 0.0);
      json += "\"ref_value\":" + String(k >= 0 ? num : "null") + ",\"ref_time\":" + String(k >= 0 ? (long)h.p[k].t : 0L) + ",";
      snprintf(num, sizeof(num), "%.4f", r.chg);
      json += "\"change_pct\":" + String(r.hasChg ? num : "null") + ",\"history\":" + String(h.n) + "}";
    }
  }
  json += "],";
  json += "\"ticker_av_today\":"   + String(tkToday() == tk_av_day ? tk_av_count : 0) + ",";
  json += "\"ticker_tls_heap\":"   + String(tk_tls_heap) + ",";
  json += "\"ticker_bad_ids\":[";
  char id[64]; bool first = true;
  for (int i = 0; i < tk_n; i++) {
    if (!tkBadFirst(i, id, sizeof(id))) continue;
    if (!first) json += ",";
    json += "\""; json += id; json += "\""; first = false;
  }
  json += "],";
}
