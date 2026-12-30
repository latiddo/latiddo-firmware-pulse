// SPDX-License-Identifier: PolyForm-Noncommercial-1.0.0
// Copyright (c) 2026 Latiddo (hola@latiddo.com)
// ============================================================
// Ticker — divisas (filas de tipo TK_FX). Dos fuentes, por fila:
//   General   open.er-api.com/v6/latest/{BASE} ("Rates by ExchangeRate-API"); de reserva,
//             currency-api en cdn.jsdelivr.net y, si falla, latest.currency-api.pages.dev.
//             Una petición al día por moneda base, respetando time_next_update_unix.
//   DolarApi  una serie (USD/ARS blue, USD/VES oficial...) por petición, como mucho cada 3 h.
// Raíces que usan (en el bundle del core): ISRG Root X1 (open.er-api.com), USERTrust RSA
// (cdn.jsdelivr.net) y GlobalSign Root CA (currency-api.pages.dev y *.dolarapi.com).
// Incluido desde ticker.h, después de TickerRow, httpsGetJson y tkMarkOk.
// ============================================================
#pragma once

enum TkFxSrc  : uint8_t { TKFX_GENERAL = 0, TKFX_DOLARAPI = 1 };
enum TkFxFrom : uint8_t { TKFX_FROM_ER = 0, TKFX_FROM_CA = 1, TKFX_FROM_DA = 2 };   // de dónde vino el dato

const uint32_t TK_FX_DAY_S    = 24UL * 3600UL;   // General: una petición al día por moneda base
const uint32_t TK_FX_DA_S     = 3UL * 3600UL;    // DolarApi: como mucho cada 3 h por serie
const uint32_t TK_FX_FAIL_S   = 30UL * 60UL;     // tras un fallo (también 429: al menos 20 min)
const uint32_t TK_FX_NONET_S  = 2UL * 60UL;      // sin Wi-Fi o sin memoria: no llegó a haber petición
const uint32_t TK_FX_OLD_S    = 2UL * 24UL * 3600UL;   // más de 2 días: la pantalla muestra la fecha

// DolarApi: las series que hay (base siempre USD). field: 0 compra/venta, 1 promedio, 2 fix,
// 3 valor, 4 compra/venda (Brasil: nombres en portugués y "dataAtualizacao").
struct TkDaSeries { const char* dest; const char* kind; const char* host; const char* path; uint8_t field; const char* name; };
static const TkDaSeries TK_DA[] = {
  {"ARS", "oficial",   "dolarapi.com",    "/v1/dolares/oficial",         0, "Oficial"},
  {"ARS", "blue",      "dolarapi.com",    "/v1/dolares/blue",            0, "Blue"},
  {"ARS", "bolsa",     "dolarapi.com",    "/v1/dolares/bolsa",           0, "MEP"},
  {"ARS", "ccl",       "dolarapi.com",    "/v1/dolares/contadoconliqui", 0, "CCL"},
  {"ARS", "mayorista", "dolarapi.com",    "/v1/dolares/mayorista",       0, "Mayorista"},
  {"VES", "oficial",   "ve.dolarapi.com", "/v1/dolares/oficial",         1, "Oficial"},
  {"VES", "paralelo",  "ve.dolarapi.com", "/v1/dolares/paralelo",        1, "Paralelo"},
  {"MXN", "fix",       "mx.dolarapi.com", "/v1/cotizaciones/usd",        2, "FIX"},
  {"CLP", "",          "cl.dolarapi.com", "/v1/cotizaciones/usd",        0, ""},
  {"BOB", "oficial",   "bo.dolarapi.com", "/v1/dolares/oficial",         0, "Oficial"},
  {"UYU", "",          "uy.dolarapi.com", "/v1/cotizaciones/usd",        0, ""},
  {"COP", "trm",       "co.dolarapi.com", "/v1/trm",                     3, "TRM"},
  {"BRL", "",          "br.dolarapi.com", "/v1/cotacoes/usd",            4, ""},
};
static const int TK_DA_N = sizeof(TK_DA) / sizeof(TK_DA[0]);

// Serie de DolarApi de un par "USD/XXX" y un tipo ("" = el único de ese país); -1 si no hay
static int tkDaFind(const char* pair, const char* kind) {
  if (strncmp(pair, "USD/", 4) != 0) return -1;
  int only = -1, n = 0;
  for (int i = 0; i < TK_DA_N; i++) {
    if (strcmp(TK_DA[i].dest, pair + 4) != 0) continue;
    if (strcmp(TK_DA[i].kind, kind ? kind : "") == 0) return i;
    only = i; n++;
  }
  return (n == 1 && !(kind && kind[0])) ? only : -1;
}
static bool tkDaHasSides(int s) { return s >= 0 && (TK_DA[s].field == 0 || TK_DA[s].field == 4); }

// "eur/mxn", "EURMXN" o "EUR-MXN" -> "EUR/MXN"; "" si no son dos códigos de 3 letras distintos
static void tkFxNorm(const char* in, char* out, size_t n) {
  char l[7]; size_t k = 0;
  for (const char* p = in ? in : ""; *p; p++) {
    if (isalpha((unsigned char)*p)) { if (k >= 6) { k = 7; break; } l[k++] = toupper((unsigned char)*p); }
    else if (*p != '/' && *p != '-' && *p != ' ') { k = 7; break; }
  }
  if (k != 6 || n < 8 || memcmp(l, l + 3, 3) == 0) { if (n) out[0] = '\0'; return; }
  snprintf(out, n, "%.3s/%.3s", l, l + 3);
}

// Tipo de DolarApi: solo letras minúsculas (va en Preferences y se compara con TK_DA)
static void tkFxKindClean(const char* in, char* out, size_t n) {
  size_t k = 0;
  for (const char* p = in ? in : ""; *p && k + 1 < n; p++) if (isalpha((unsigned char)*p)) out[k++] = tolower((unsigned char)*p);
  out[k] = '\0';
}

// ---------------------------------------------------------------- fechas
// Días desde 1970-01-01 de una fecha civil (H. Hinnant), sin depender de la zona del Pulse
static int32_t tkDaysFromCivil(int y, int m, int d) {
  y -= m <= 2;
  const int era = (y >= 0 ? y : y - 399) / 400;
  const unsigned yoe = (unsigned)(y - era * 400);
  const unsigned doy = (153 * (m + (m > 2 ? -3 : 9)) + 2) / 5 + d - 1;
  const unsigned doe = yoe * 365 + yoe / 4 - yoe / 100 + doy;
  return era * 146097 + (int32_t)doe - 719468;
}
// "2026-12-22T12:03:00.000Z", "2026-12-22T00:00:00-04:00" o "2026-12-22" -> epoch y el día tal
// como lo da la fuente (YYYYMMDD, en su propia zona: es el que se enseña)
static bool tkIsoParse(const char* s, uint32_t* epoch, uint32_t* day) {
  int Y, M, D, h = 0, mi = 0, se = 0;
  if (!s || sscanf(s, "%4d-%2d-%2d", &Y, &M, &D) != 3 || M < 1 || M > 12 || D < 1 || D > 31 || Y < 2000) return false;
  long off = 0;
  if (s[10] == 'T' && sscanf(s + 11, "%2d:%2d:%2d", &h, &mi, &se) >= 2) {
    const char* p = s + 13;
    while (*p && *p != 'Z' && *p != '+' && *p != '-') p++;
    int oh = 0, om = 0;
    if ((*p == '+' || *p == '-') && sscanf(p + 1, "%2d:%2d", &oh, &om) >= 1) off = (*p == '-' ? -1 : 1) * (oh * 3600L + om * 60L);
  }
  *epoch = (uint32_t)((int64_t)tkDaysFromCivil(Y, M, D) * 86400 + h * 3600 + mi * 60 + se - off);
  *day = (uint32_t)Y * 10000U + M * 100U + D;
  return true;
}
static uint32_t tkUtcDay(uint32_t epoch) {
  time_t t = epoch; struct tm g; gmtime_r(&t, &g);
  return (uint32_t)(g.tm_year + 1900) * 10000U + (g.tm_mon + 1) * 100U + g.tm_mday;
}

// ---------------------------------------------------------------- Preferences
// Último dato de cada fila ("tk_fx<i>"): se escribe tras cada respuesta buena (General: una vez
// al día; DolarApi: como mucho 8 al día por serie). Con "next" los límites valen tras reiniciar.
struct TkFxSaved { char sym[8]; uint8_t src; char kind[12]; uint8_t side; uint8_t from; double val; uint32_t upd; uint32_t day; uint32_t next; };

static void tkFxChgLoad(int i);
static void tkFxLoadSaved(int i) {
  TickerRow& r = tk_rows[i];
  char key[8]; snprintf(key, sizeof(key), "tk_fx%d", i);
  TkFxSaved s;
  if (prefs.getBytesLength(key) != sizeof(s) || prefs.getBytes(key, &s, sizeof(s)) != sizeof(s)) return;
  s.sym[sizeof(s.sym) - 1] = '\0'; s.kind[sizeof(s.kind) - 1] = '\0';
  if (strcmp(s.sym, r.sym) != 0 || s.src != r.fxSrc || strcmp(s.kind, r.fxKind) != 0 || s.side != r.fxSide) return;   // era otra fila
  r.has = true; r.bad = false; r.price = s.val; r.fxFrom = s.from; r.fxUpd = s.upd; r.fxDay = s.day; r.fxNext = s.next;
  strlcpy(r.cur, r.sym + 4, sizeof(r.cur));
  tkFxChgLoad(i);
}
static void tkFxSave(int i) {
  const TickerRow& r = tk_rows[i];
  TkFxSaved s = {};
  strlcpy(s.sym, r.sym, sizeof(s.sym)); s.src = r.fxSrc; strlcpy(s.kind, r.fxKind, sizeof(s.kind)); s.side = r.fxSide;
  s.from = r.fxFrom; s.val = r.price; s.upd = r.fxUpd; s.day = r.fxDay; s.next = r.fxNext;
  char key[8]; snprintf(key, sizeof(key), "tk_fx%d", i);
  prefs.putBytes(key, &s, sizeof(s));
}

// ---------------------------------------------------------------- cambio en 24 h
// Historial de cada fila ("tk_fh<i>", clave nueva; sin ella, sin flecha): hasta 10 valores con la
// hora que da la fuente, del más antiguo al más nuevo. El cambio compara el valor actual con el
// del historial más cercano a 24 h antes (y con al menos 20 h): en las fuentes diarias, el día
// anterior; en DolarApi (cada 3 h), el de hace ~24 h. Otro par, fuente, tipo o compra/venta:
// historial nuevo. Valores de hace más de 3 días se borran.
const uint8_t  TK_FXH_N     = 10;
const uint32_t TK_FXH_MIN_S = 20UL * 3600UL;
const uint32_t TK_FXH_KEEP_S = 3UL * 24UL * 3600UL;
struct TkFxPt { double v; uint32_t t; uint32_t pad; };
struct TkFxHist { char sym[8]; uint8_t src; char kind[12]; uint8_t side; uint8_t n; TkFxPt p[TK_FXH_N]; };

static TkFxHist tk_fxh;   // uno para todos (fuera de la pila: va con la petición TLS)
static void tkFxHistKey(int i, char* key, size_t n) { snprintf(key, n, "tk_fh%d", i); }
static bool tkFxHistIs(const TkFxHist& h, const TickerRow& r) {
  return strcmp(h.sym, r.sym) == 0 && h.src == r.fxSrc && strcmp(h.kind, r.fxKind) == 0 && h.side == r.fxSide;
}
static void tkFxHistNew(TkFxHist& h, const TickerRow& r) {
  memset(&h, 0, sizeof(h));
  strlcpy(h.sym, r.sym, sizeof(h.sym)); h.src = r.fxSrc; strlcpy(h.kind, r.fxKind, sizeof(h.kind)); h.side = r.fxSide;
}
// El de la posición i si es de esta fila; si no, uno vacío para ella
static void tkFxHistLoad(int i, TkFxHist& h) {
  char key[8]; tkFxHistKey(i, key, sizeof(key));
  if (prefs.getBytesLength(key) == sizeof(h) && prefs.getBytes(key, &h, sizeof(h)) == sizeof(h)) {
    h.sym[sizeof(h.sym) - 1] = '\0'; h.kind[sizeof(h.kind) - 1] = '\0';
    if (h.n <= TK_FXH_N && tkFxHistIs(h, tk_rows[i])) return;
  }
  tkFxHistNew(h, tk_rows[i]);
}
static void tkFxHistStore(int i, const TkFxHist& h) {
  char key[8]; tkFxHistKey(i, key, sizeof(key));
  prefs.putBytes(key, &h, sizeof(h));
}
// Referencia para un dato de la hora t: el más cercano a t - 24 h con al menos 20 h; -1 si no hay
static int tkFxRefIdx(const TkFxHist& h, uint32_t t) {
  int best = -1; uint32_t bestD = 0;
  for (int k = 0; k < h.n; k++) {
    if (h.p[k].t > t || t - h.p[k].t < TK_FXH_MIN_S || h.p[k].v <= 0) continue;
    const uint32_t age = t - h.p[k].t, d = age > TK_FX_DAY_S ? age - TK_FX_DAY_S : TK_FX_DAY_S - age;
    if (best < 0 || d < bestD) { best = k; bestD = d; }
  }
  return best;
}
static void tkFxChgFrom(TickerRow& r, const TkFxHist& h) {
  r.hasChg = false; r.chg = 0;
  if (!r.has || r.price <= 0) return;
  const int k = tkFxRefIdx(h, r.fxUpd);
  if (k < 0) return;
  r.chg = (float)((r.price / h.p[k].v - 1.0) * 100.0); r.hasChg = true;
}
// Un dato nuevo (r.price con la hora r.fxUpd): al historial, y el cambio otra vez
static void tkFxHistAdd(int i) {
  TickerRow& r = tk_rows[i];
  TkFxHist& h = tk_fxh;
  tkFxHistLoad(i, h);
  const uint32_t t = r.fxUpd;
  if (h.n && (t < h.p[h.n - 1].t || t - h.p[h.n - 1].t < 3600UL)) {
    // el mismo dato (o casi): la fuente no ha cambiado de hora; se queda el último valor
    if (t >= h.p[h.n - 1].t) { h.p[h.n - 1].v = r.price; h.p[h.n - 1].t = t; }
  } else {
    if (h.n == TK_FXH_N) { memmove(h.p, h.p + 1, sizeof(TkFxPt) * (TK_FXH_N - 1)); h.n--; }
    h.p[h.n].v = r.price; h.p[h.n].t = t; h.p[h.n].pad = 0; h.n++;
  }
  while (h.n > 1 && h.p[h.n - 1].t - h.p[0].t > TK_FXH_KEEP_S) { memmove(h.p, h.p + 1, sizeof(TkFxPt) * (h.n - 1)); h.n--; }
  tkFxHistStore(i, h);
  tkFxChgFrom(r, h);
}
static void tkFxChgLoad(int i) {
  TkFxHist& h = tk_fxh;
  tkFxHistLoad(i, h);
  tkFxChgFrom(tk_rows[i], h);
}
// /ticker-save: las filas cambian de posición; su historial va con ellas (se lee todo antes)
static void tkFxHistMove(const TickerRow* old, int oldN) {
  bool any = false;
  for (int i = 0; i < tk_n; i++) any |= tk_rows[i].type == TK_FX;
  if (!any) return;
  TkFxHist* hs = (TkFxHist*)malloc(sizeof(TkFxHist) * TK_ROWS);
  if (!hs) return;
  bool ok[TK_ROWS] = {};
  for (int k = 0; k < oldN && k < TK_ROWS; k++) {
    if (old[k].type != TK_FX) continue;
    char key[8]; tkFxHistKey(k, key, sizeof(key));
    ok[k] = prefs.getBytesLength(key) == sizeof(TkFxHist) && prefs.getBytes(key, &hs[k], sizeof(TkFxHist)) == sizeof(TkFxHist);
  }
  for (int i = 0; i < tk_n; i++) {
    if (tk_rows[i].type != TK_FX) continue;
    int from = -1;
    if (i < oldN && ok[i] && tkFxHistIs(hs[i], tk_rows[i])) from = i;
    for (int k = 0; k < oldN && from < 0; k++) if (ok[k] && tkFxHistIs(hs[k], tk_rows[i])) from = k;
    if (from >= 0 && from != i) tkFxHistStore(i, hs[from]);
  }
  free(hs);
}

// ---------------------------------------------------------------- General
// Una moneda base: open.er-api.com y, si falla, currency-api (dos direcciones). El JSON se
// filtra al leerlo: solo las monedas destino de las filas con esa base.
static void tkFxFetchGeneral(const char* base) {
  TraceScope tr(TR_TICKER_FETCH);
  traceDetail("exchangerate");
  const uint32_t now = (uint32_t)time(nullptr);
  char lo[4]; for (int k = 0; k < 3; k++) lo[k] = tolower((unsigned char)base[k]); lo[3] = '\0';
  bool rows[TK_ROWS] = {};
  for (int i = 0; i < tk_n; i++)
    rows[i] = tk_rows[i].type == TK_FX && tk_rows[i].fxSrc == TKFX_GENERAL && strncmp(tk_rows[i].sym, base, 3) == 0;

  JsonDocument doc;
  const char* err = "";
  uint8_t from = TKFX_FROM_ER;
  bool answered = false;                               // algún servidor respondió (hubo petición)
  for (int step = 0; step < 3; step++) {
    JsonDocument filter;
    char url[112];
    if (step == 0) {
      snprintf(url, sizeof(url), "https://open.er-api.com/v6/latest/%s", base);
      filter["result"] = true; filter["time_last_update_unix"] = true; filter["time_next_update_unix"] = true;
      for (int i = 0; i < tk_n; i++) if (rows[i]) filter["rates"][(const char*)(tk_rows[i].sym + 4)] = true;
    } else {
      snprintf(url, sizeof(url), step == 1 ? "https://cdn.jsdelivr.net/npm/@fawazahmed0/currency-api@latest/v1/currencies/%s.json"
                                           : "https://latest.currency-api.pages.dev/v1/currencies/%s.json", lo);
      filter["date"] = true;
      char d[4];
      for (int i = 0; i < tk_n; i++) if (rows[i]) {
        for (int k = 0; k < 3; k++) d[k] = tolower((unsigned char)tk_rows[i].sym[4 + k]); d[3] = '\0';
        filter[(const char*)lo][(const char*)d] = true;
      }
    }
    doc.clear();
    int status = 0;
    err = httpsGetJson(url, doc, &filter, "LatiddoPulse", &tk_tls_heap, &status);
    if (status > 0) answered = true;
    if (!err[0] && step == 0 && strcmp(doc["result"] | "", "success") != 0) err = "not_found";   // {"result":"error","error-type":"unsupported-code"}
    if (!err[0]) { from = step == 0 ? TKFX_FROM_ER : TKFX_FROM_CA; break; }
    if (!strcmp(err, "wifi") || !strcmp(err, "low_memory")) break;   // la reserva tampoco podría
  }
  if (err[0]) {
    tk_err_fx = err;
    uint32_t wait = answered ? TK_FX_FAIL_S : TK_FX_NONET_S;
    for (int i = 0; i < tk_n; i++) if (rows[i]) tk_rows[i].fxNext = now + wait;
    return;
  }
  // Próxima: la que dice open.er-api.com (entre 1 h y 2 días); con la reserva, en 24 h
  uint32_t next = now + TK_FX_DAY_S, upd = now, day = 0;
  if (from == TKFX_FROM_ER) {
    const uint32_t nx = doc["time_next_update_unix"] | (uint32_t)0, cap = now + 2 * TK_FX_DAY_S;
    next = nx <= now + 3600 ? now + 3600 : (nx + 60 > cap ? cap : nx + 60);
    upd = doc["time_last_update_unix"] | now;
    day = tkUtcDay(upd);
  } else {
    uint32_t e, d;
    if (tkIsoParse(doc["date"] | "", &e, &d)) { upd = e; day = d; } else day = tkUtcDay(now);
  }
  bool any = false;
  char d[4];
  for (int i = 0; i < tk_n; i++) {
    if (!rows[i]) continue;
    TickerRow& r = tk_rows[i];
    r.fxNext = next;
    JsonVariant v;
    if (from == TKFX_FROM_ER) v = doc["rates"][(const char*)(r.sym + 4)];
    else { for (int k = 0; k < 3; k++) d[k] = tolower((unsigned char)r.sym[4 + k]); d[3] = '\0'; v = doc[(const char*)lo][(const char*)d]; }
    if (!v.is<double>() || v.as<double>() <= 0) { r.bad = true; r.has = false; continue; }   // moneda que la fuente no tiene
    r.bad = false; r.has = true; r.price = v.as<double>(); r.fxFrom = from; r.fxUpd = upd; r.fxDay = day;
    strlcpy(r.cur, r.sym + 4, sizeof(r.cur));
    tkFxSave(i);
    tkFxHistAdd(i);
    any = true;
  }
  tk_err_fx = any ? "" : "not_found";
  if (any) { tk_fx_ok_ms = millis(); tkMarkOk(); }
}

// ---------------------------------------------------------------- DolarApi
// Una serie: solo su ruta (p. ej. /v1/dolares/blue), nunca la lista entera. Todas las filas de
// esa serie (compra y venta) salen de la misma respuesta.
static void tkFxFetchDa(int s) {
  TraceScope tr(TR_TICKER_FETCH);
  traceDetail("dolarapi");
  const TkDaSeries& se = TK_DA[s];
  const uint32_t now = (uint32_t)time(nullptr);
  char url[96]; snprintf(url, sizeof(url), "https://%s%s", se.host, se.path);
  JsonDocument filter;
  filter["compra"] = true; filter["venta"] = true; filter["venda"] = true; filter["promedio"] = true;
  filter["fix"] = true; filter["valor"] = true; filter["fechaActualizacion"] = true; filter["dataAtualizacao"] = true;
  JsonDocument doc;
  int status = 0;
  const char* err = httpsGetJson(url, doc, &filter, "LatiddoPulse", &tk_tls_heap, &status);
  // Si el servidor respondió (también 429 o error), la siguiente en 3 h: es el límite por serie
  uint32_t next = now + (status > 0 ? TK_FX_DA_S : TK_FX_NONET_S);
  uint32_t upd = 0, day = 0;
  bool dated = !err[0] && tkIsoParse(doc[se.field == 4 ? "dataAtualizacao" : "fechaActualizacion"] | "", &upd, &day);
  bool any = false;
  for (int i = 0; i < tk_n; i++) {
    TickerRow& r = tk_rows[i];
    if (r.type != TK_FX || r.fxSrc != TKFX_DOLARAPI || tkDaFind(r.sym, r.fxKind) != s) continue;
    r.fxNext = next;
    if (err[0]) continue;                              // se queda el último dato
    const char* f = se.field == 1 ? "promedio" : se.field == 2 ? "fix" : se.field == 3 ? "valor"
                  : r.fxSide ? "compra" : (se.field == 4 ? "venda" : "venta");
    JsonVariant v = doc[f];
    if (!v.is<double>() || v.as<double>() <= 0) continue;   // null (p. ej. compra en Venezuela)
    r.bad = false; r.has = true; r.price = v.as<double>(); r.fxFrom = TKFX_FROM_DA;
    r.fxUpd = dated ? upd : now; r.fxDay = dated ? day : tkUtcDay(now);
    strlcpy(r.cur, se.dest, sizeof(r.cur));
    tkFxSave(i);
    tkFxHistAdd(i);
    any = true;
  }
  tk_err_fx = err[0] ? err : (any ? "" : "no_value");
  if (any) { tk_fx_ok_ms = millis(); tkMarkOk(); }
}

// Una petición de divisas si alguna fila le toca (necesita la hora: los límites van por epoch)
static bool tkFxFetchOne() {
  if (!tkTimeValid()) return false;
  const uint32_t now = (uint32_t)time(nullptr);
  for (int i = 0; i < tk_n; i++) {
    const TickerRow& r = tk_rows[i];
    if (r.type != TK_FX || r.fxNext > now) continue;
    if (r.fxSrc == TKFX_GENERAL) { char base[4]; memcpy(base, r.sym, 3); base[3] = '\0'; tkFxFetchGeneral(base); return true; }
    int s = tkDaFind(r.sym, r.fxKind);
    if (s >= 0) { tkFxFetchDa(s); return true; }
  }
  return false;
}

// ---------------------------------------------------------------- pantalla
// 4 decimales por debajo de 10 y 2 a partir de 10 (sin quitar decimales en las grandes)
static void tkFmtFx(double v, char* out, size_t n) { tkFmtNum(v, fabs(v) < 10 ? 4 : 2, out, n); }

// "10 Dec" (fecha de la fuente) si el dato tiene más de 2 días; "from 23 Dec" si aún no está en
// vigor (Venezuela publica el oficial del día siguiente por la tarde); si no, nada
static void tkFxMark(const TickerRow& r, char* out, size_t n) {
  out[0] = '\0';
  if (!r.fxDay || !tkTimeValid()) return;
  static const char* M[] = {"Jan","Feb","Mar","Apr","May","Jun","Jul","Aug","Sep","Oct","Nov","Dec"};
  const int m = (r.fxDay / 100) % 100, d = r.fxDay % 100;
  if (m < 1 || m > 12) return;
  const uint32_t now = (uint32_t)time(nullptr);
  if (r.fxUpd > now + 600) snprintf(out, n, "from %d %s", d, M[m - 1]);
  else if (now - r.fxUpd > TK_FX_OLD_S) snprintf(out, n, "%d %s", d, M[m - 1]);
}

// Segunda línea de una fila de DolarApi: el tipo y, si la serie tiene las dos, compra o venta
static void tkFxSub(const TickerRow& r, char* out, size_t n) {
  out[0] = '\0';
  if (r.fxSrc != TKFX_DOLARAPI) return;
  int s = tkDaFind(r.sym, r.fxKind);
  if (s < 0) return;
  strlcpy(out, TK_DA[s].name, n);
  if (tkDaHasSides(s)) { if (out[0]) strlcat(out, " ", n); strlcat(out, r.fxSide ? "buy" : "sell", n); }
}
