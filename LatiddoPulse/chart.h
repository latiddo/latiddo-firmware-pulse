// SPDX-License-Identifier: PolyForm-Noncommercial-1.0.0
// Copyright (c) 2026 Latiddo (hola@latiddo.com)
// ============================================================
// Gráfica cripto — velas de hasta 6 pares con datos públicos de Binance (data-api.binance.vision,
// sin clave): /api/v3/uiKlines (24 o 30 velas) y /api/v3/ticker/24hr (precio y % de 24 h).
// Configuración en el portal (/chart-config, /chart-save); los pares nuevos se comprueban en
// segundo plano, una petición por vuelta (chartValidateStep).
// Solo descarga con la pantalla abierta, con TK_GAP_MS entre dos peticiones cualesquiera
// (también las del Ticker). Las velas se leen del flujo, sin cargar el JSON entero.
// Se incluye después de ticker.h: usa httpsGetStream (net_https.h), tk_last_req_ms,
// tkFmtPrice y los colores del Ticker.
// ============================================================
#pragma once
extern WebServer server;
extern TFT_eSPI tft;

// ---------------------------------------------------------------- configuración
const int GR_N         = 30;                       // velas como mucho
const int GR_MAX_PAIRS = 6;
static const char* GR_INT[]   = { "1h", "4h", "1d" };   // gr_int: 0, 1, 2
static const uint8_t GR_CNT[] = { 24, 30, 30 };         // velas por intervalo
static const char* GR_RANGE[] = { "24h", "5d", "30d" }; // lo que cubren
const uint32_t GR_MIN_TRADES = 100;                // menos operaciones en 24 h: "casi no se negocia"
const unsigned long GR_REFRESH_MS = 60UL * 1000UL;  // el par visible, como mucho cada 60 s
const uint32_t      GR_BACKOFF_MAX_S = 3600;        // tras 429/418: como mucho 1 h

bool    app_graph_on = false;                      // Preferences "app_graph_on"
char    gr_pairs[GR_MAX_PAIRS][16] = { "BTCEUR" }; // Preferences "gr_pairs" ("BTCEUR,ETHEUR")
int     gr_np   = 1;                               // pares configurados
int     gr_cur  = 0;                               // par visible (solo en RAM)
uint8_t gr_int  = 1;                               // Preferences "gr_int": 4h por defecto
uint8_t gr_rot  = 0;                               // Preferences "gr_rot": segundos (0 = no)
char    gr_quote[6] = "EUR";                       // Preferences "gr_quote": EUR o USDT (lo elegido)

struct GrCandle { float o, h, l, c; };
GrCandle gr_c[GR_N];
int      gr_n = 0;                                 // velas válidas del par visible
double   gr_price = 0;  bool gr_hasPrice = false;
float    gr_chg = 0;    bool gr_hasChg = false;

// Descargas y diagnóstico (/api/status)
const char*   gr_err        = "";                  // "" o wifi, low_memory, bad_pair, http_429...
int           gr_weight     = -1;                  // x-mbx-used-weight-1m de la última respuesta
unsigned long gr_ok_ms      = 0;                   // millis() de la última descarga completa
unsigned long gr_try_ms     = 0;                   // millis() del último intento de velas
unsigned long gr_wait_until = 0;                   // tras 429/418: no pedir antes de esto
uint32_t      gr_backoff_s  = 0;
uint8_t       gr_step       = 0;                   // 0: toca velas; 1: toca precio de 24 h
unsigned long gr_pair_ms    = 0;                   // millis() del último cambio de par

// Comprobación de pares nuevos al guardar en el portal (en segundo plano)
enum GrValSt : uint8_t { GV_PENDING, GV_PENDING_USDT, GV_OK, GV_OK_USDT, GV_MISSING, GV_ERROR };
struct GrVal { char code[12]; char pair[16]; uint8_t st; bool lowTrades; const char* err; };
GrVal gr_val[GR_MAX_PAIRS];
int   gr_nval = 0;
bool  gr_validating = false;

// ---------------------------------------------------------------- Preferences
static bool grPairValid(const char* p) {
  size_t n = strlen(p);
  if (n < 5 || n > 15) return false;
  for (const char* q = p; *q; q++) if (!isupper((unsigned char)*q) && !isdigit((unsigned char)*q)) return false;
  return true;
}

void chartLoadPrefs() {
  app_graph_on = prefs.getBool("app_graph_on", false);
  gr_int = prefs.getUChar("gr_int", 1);
  if (gr_int > 2) gr_int = 1;
  gr_rot = prefs.getUChar("gr_rot", 0);
  strlcpy(gr_quote, prefs.getString("gr_quote", "EUR") == "USDT" ? "USDT" : "EUR", sizeof(gr_quote));
  String s = prefs.getString("gr_pairs", "BTCEUR");
  gr_np = 0;
  int a = 0;
  while (a <= (int)s.length() && gr_np < GR_MAX_PAIRS) {
    int b = s.indexOf(',', a); if (b < 0) b = s.length();
    String p = s.substring(a, b); p.trim(); p.toUpperCase();
    if (grPairValid(p.c_str())) strlcpy(gr_pairs[gr_np++], p.c_str(), sizeof(gr_pairs[0]));
    a = b + 1;
  }
  if (gr_np == 0) { strlcpy(gr_pairs[0], "BTCEUR", sizeof(gr_pairs[0])); gr_np = 1; }
  gr_cur = 0;
}

// ---------------------------------------------------------------- descargas
struct GrCtx { int binCode; };                     // código de error de Binance (-1121...)

// Cuerpo de un error de Binance: {"code":-1121,"msg":"Invalid symbol."}
static bool grErrBody(Stream& s, GrCtx* ctx) {
  JsonDocument doc;
  if (deserializeJson(doc, s)) return false;
  ctx->binCode = doc["code"] | 0;
  return true;
}

// [[openTime,"open","high","low","close",...],...]: de cada vela los campos 1..4, leídos
// carácter a carácter del flujo (sin documento JSON).
static bool grKlinesBody(Stream& s, int status, void* vctx) {
  GrCtx* ctx = (GrCtx*)vctx;
  if (status != 200) return grErrBody(s, ctx);
  static GrCandle tmp[GR_N];                        // se copia a gr_c solo si llega entero
  int depth = 0, field = 0, n = 0, k = 0;
  bool inStr = false, closed = false;
  char num[24];
  float f[5] = {0};
  char c;
  while (s.readBytes(&c, 1) == 1) {
    if (depth == 0) { if (c == '[') depth = 1; continue; }
    if (depth == 1) {
      if (c == '[') { depth = 2; field = 0; k = 0; inStr = false; }
      else if (c == ']') { closed = true; break; }  // fin del array
      continue;
    }
    // depth 2: dentro de una vela
    if (c == '"') { inStr = !inStr; continue; }
    if (!inStr && (c == ',' || c == ']')) {
      num[k] = '\0';
      if (field >= 1 && field <= 4) f[field] = atof(num);
      field++; k = 0;
      if (c == ']') {
        if (field >= 5 && n < GR_N) { tmp[n].o = f[1]; tmp[n].h = f[2]; tmp[n].l = f[3]; tmp[n].c = f[4]; n++; }
        depth = 1;
      }
      continue;
    }
    if (k + 1 < (int)sizeof(num)) num[k++] = c;
  }
  if (!closed || n == 0) return false;               // cortado o vacío: se quedan las anteriores
  memcpy(gr_c, tmp, sizeof(GrCandle) * n);
  gr_n = n;
  return true;
}

struct GrTickCtx { GrCtx e; double price; float chg; bool ok; uint32_t count; };
static bool grTickerBody(Stream& s, int status, void* vctx) {
  GrTickCtx* ctx = (GrTickCtx*)vctx;
  if (status != 200) return grErrBody(s, &ctx->e);
  JsonDocument filter;
  filter["lastPrice"] = true; filter["priceChangePercent"] = true; filter["count"] = true;
  JsonDocument doc;
  if (deserializeJson(doc, s, DeserializationOption::Filter(filter))) return false;
  const char* p = doc["lastPrice"] | "";
  const char* c = doc["priceChangePercent"] | "";
  if (!p[0]) return false;
  ctx->price = atof(p); ctx->chg = atof(c); ctx->ok = c[0] != '\0';
  ctx->count = doc["count"] | 0;
  return true;
}

// Resultado común de una petición: error, peso usado y espera tras 429/418
static void grAfter(const char* err, int status, const String* hv, int binCode) {
  if (hv[1].length()) gr_weight = hv[1].toInt();
  if (status == 429 || status == 418) {
    uint32_t ra = hv[0].length() ? (uint32_t)hv[0].toInt() : 60;
    if (ra < 60) ra = 60;
    gr_backoff_s = gr_backoff_s ? min(gr_backoff_s * 2, GR_BACKOFF_MAX_S) : ra;
    uint32_t wait = max(ra, gr_backoff_s) + 30;     // Retry-After y luego más
    gr_wait_until = millis() + wait * 1000UL;
    gr_err = status == 429 ? "http_429" : "http_418";
    return;
  }
  if (status == 400 && binCode == -1121) { gr_err = "bad_pair"; return; }
  gr_err = err;
}

static const char* GR_HDR[] = { "Retry-After", "x-mbx-used-weight-1m" };

static bool grFetchKlines() {
  TraceScope tr(TR_CHART_FETCH);
  traceDetail("binance_klines");
  char url[160];
  snprintf(url, sizeof(url), "https://data-api.binance.vision/api/v3/uiKlines?symbol=%s&interval=%s&limit=%d",
           gr_pairs[gr_cur], GR_INT[gr_int], GR_CNT[gr_int]);
  GrCtx ctx = { 0 };
  String hv[2]; int status = 0;
  const char* err = httpsGetStream(url, "LatiddoPulse", &tk_tls_heap, &status, GR_HDR, hv, 2, grKlinesBody, &ctx);
  grAfter(err, status, hv, ctx.binCode);
  if (err[0]) return false;
  gr_backoff_s = 0;
  return true;
}

static void grFetchTicker() {
  TraceScope tr(TR_CHART_FETCH);
  traceDetail("binance_24hr");
  char url[128];
  snprintf(url, sizeof(url), "https://data-api.binance.vision/api/v3/ticker/24hr?symbol=%s", gr_pairs[gr_cur]);
  GrTickCtx ctx = {};
  String hv[2]; int status = 0;
  const char* err = httpsGetStream(url, "LatiddoPulse", &tk_tls_heap, &status, GR_HDR, hv, 2, grTickerBody, &ctx);
  grAfter(err, status, hv, ctx.e.binCode);
  if (err[0]) return;
  gr_backoff_s = 0;
  gr_price = ctx.price; gr_hasPrice = true;
  gr_chg = ctx.chg; gr_hasChg = ctx.ok;
  gr_ok_ms = millis();
}

// Una petición como mucho por vuelta: velas y, en la vuelta siguiente (TK_GAP_MS después),
// el precio de 24 h. El par visible se renueva cada GR_REFRESH_MS.
static bool grFetchOne() {
  unsigned long now = millis();
  if (tk_last_req_ms && now - tk_last_req_ms < TK_GAP_MS) return false;
  if (gr_wait_until && (long)(now - gr_wait_until) < 0) return false;
  gr_wait_until = 0;
  bool due = gr_step == 1 || !gr_try_ms || now - gr_try_ms >= GR_REFRESH_MS;
  if (!due) return false;
  tk_last_req_ms = now;
  if (gr_step == 0) {
    gr_try_ms = now;
    if (grFetchKlines()) gr_step = 1;
  } else {
    grFetchTicker();
    gr_step = 0;
  }
  return true;
}

// ---------------------------------------------------------------- pantalla
// Zonas: cabecera 0..32 (par y % de 24 h), banda 34..90 (precio e intervalo), velas 96..208
// (30 columnas de 8 px), pie 214..240 (rango y "Binance"). Cada zona se repinta solo si
// cambia; el texto se pinta con su fondo, sin borrar antes (sin parpadeo).
static const int GR_HDR_H = 32, GR_BAND_Y = 34, GR_BAND_H = 56;
static const int GR_PLOT_Y = 96, GR_PLOT_H = 112, GR_FOOT_Y = 214;   // columnas: 240 / velas (10 u 8 px)
static char     gr_shown_hdr[80], gr_shown_band[48], gr_shown_foot[48], gr_shown_msg[100];
static int16_t  gr_shown_col[GR_N][4];              // y de mecha arriba/abajo y cuerpo arriba/abajo
static uint8_t  gr_shown_dir[GR_N];                 // 0 vacía, 1 sube, 2 baja
static uint16_t gr_band_bg = 0;
static bool     gr_band_valid = false;

// "BTCEUR" -> "BTC/EUR" (monedas de cotización conocidas; si no, tal cual)
static void grPairLabel(const char* p, char* out, size_t n) {
  static const char* Q[] = { "FDUSD", "USDT", "USDC", "EUR", "BTC", "ETH", "BNB", "TRY", "BRL", "GBP", "JPY", "USD" };
  size_t pl = strlen(p);
  for (const char* q : Q) {
    size_t ql = strlen(q);
    if (pl > ql && strcmp(p + pl - ql, q) == 0) { snprintf(out, n, "%.*s/%s", (int)(pl - ql), p, q); return; }
  }
  strlcpy(out, p, n);
}

static int grDir() { return !gr_hasChg ? 0 : (gr_chg > 0.0049f ? 1 : (gr_chg < -0.0049f ? -1 : 0)); }

static void grDrawHeader(bool force) {
  char pair[24]; grPairLabel(gr_pairs[gr_cur], pair, sizeof(pair));
  char pct[40] = "";
  if (gr_hasChg) {
    char a[32]; tkFmtPct(gr_chg, a, sizeof(a));
    snprintf(pct, sizeof(pct), "%s%s", gr_chg < -0.0049f ? "-" : (gr_chg > 0.0049f ? "+" : ""), a);
  }
  char key[sizeof(gr_shown_hdr)]; snprintf(key, sizeof(key), "%s|%s|%d", pair, pct, grDir());
  if (!force && strcmp(key, gr_shown_hdr) == 0) return;
  strlcpy(gr_shown_hdr, key, sizeof(gr_shown_hdr));
  tft.setTextSize(1);
  tft.setTextFont(4);
  tft.setTextDatum(TL_DATUM);
  tft.setTextColor(uiAmber(), TFT_BLACK);
  tft.setTextPadding(130);
  tft.drawString(pair, 10, 4);
  tft.setTextDatum(TR_DATUM);
  int d = grDir();
  tft.setTextColor(d > 0 ? uiUp() : (d < 0 ? uiDown() : tkLight()), TFT_BLACK);
  tft.setTextPadding(96);
  tft.drawString(pct, 232, 4);
  tft.setTextPadding(0);
  tft.setTextDatum(TL_DATUM);
}

static void grDrawBand(bool force) {
  char price[24] = "--";
  if (gr_hasPrice) tkFmtPrice(gr_price, price, sizeof(price));
  int d = grDir();
  uint16_t bg = d > 0 ? uiUp() : (d < 0 ? uiDown() : tft.color565(60, 66, 74));
  char key[48]; snprintf(key, sizeof(key), "%s|%d|%s", price, d, GR_INT[gr_int]);
  if (!force && gr_band_valid && strcmp(key, gr_shown_band) == 0) return;
  strlcpy(gr_shown_band, key, sizeof(gr_shown_band));
  if (force || !gr_band_valid || bg != gr_band_bg) {          // solo si cambia el color
    tft.fillRect(0, GR_BAND_Y, 240, GR_BAND_H, bg);
    gr_band_bg = bg; gr_band_valid = true;
  }
  const uint16_t fg = TFT_BLACK;
  // Intervalo a la derecha, en gris oscuro sobre la banda
  tft.setTextFont(4);
  tft.setTextDatum(TR_DATUM);
  tft.setTextColor(tft.color565(40, 44, 50), bg);
  tft.setTextPadding(0);
  tft.drawString(GR_INT[gr_int], 232, GR_BAND_Y + 16);
  const int intW = tft.textWidth(GR_INT[gr_int]);
  const int maxW = 232 - intW - 10 - 10;               // de x 10 al intervalo, 10 px de aire
  // Precio: parte entera en Font 6 (48 px; no tiene coma) y ",decimales" en Font 4.
  // Si no cabe, sin decimales; si tampoco, todo en Font 4.
  char ip[24], dp[12] = "";
  strlcpy(ip, price, sizeof(ip));
  char* comma = strchr(ip, ',');
  if (comma) { strlcpy(dp, comma, sizeof(dp)); *comma = '\0'; }
  tft.setTextDatum(BL_DATUM);
  tft.setTextColor(fg, bg);
  tft.setTextFont(6); int wi = tft.textWidth(ip);
  tft.setTextFont(4); int wd = dp[0] ? tft.textWidth(dp) : 0;
  const int base = GR_BAND_Y + GR_BAND_H - 4;
  tft.setTextPadding(maxW);
  if (strcmp(price, "--") != 0 && wi + wd <= maxW) {
    tft.setTextFont(6); tft.setTextPadding(wi); tft.drawString(ip, 10, base);
    tft.setTextFont(4); tft.setTextPadding(maxW - wi); tft.drawString(dp, 10 + wi, base - 4);
  } else if (strcmp(price, "--") != 0 && wi <= maxW) {
    tft.setTextFont(6); tft.drawString(ip, 10, base);
  } else {
    tft.setTextFont(4); tft.drawString(price, 10, base - 10);
  }
  tft.setTextPadding(0);
  tft.setTextDatum(TL_DATUM);
}

// Mensaje en el área de las velas (sin datos): sin Wi-Fi, par inexistente, poca memoria...
static void grMessage(const char* l1, const char* l2) {
  char key[sizeof(gr_shown_msg)]; snprintf(key, sizeof(key), "%s|%s", l1, l2);
  if (strcmp(key, gr_shown_msg) == 0) return;
  strlcpy(gr_shown_msg, key, sizeof(gr_shown_msg));
  tft.fillRect(0, GR_PLOT_Y, 240, GR_PLOT_H, TFT_BLACK);
  for (int i = 0; i < GR_N; i++) gr_shown_dir[i] = 0xFF;    // las velas se repintan después
  tft.setTextFont(2); tft.setTextDatum(TC_DATUM); tft.setTextColor(tkLight(), TFT_BLACK);
  tft.drawString(l1, 120, GR_PLOT_Y + 38);
  if (l2[0]) { tft.setTextColor(tkGrey(), TFT_BLACK); tft.drawString(l2, 120, GR_PLOT_Y + 58); }
  tft.setTextDatum(TL_DATUM);
}

static void grErrText(const char*& l1, const char*& l2, char* buf, size_t n) {
  l2 = "";
  if (!strcmp(gr_err, "wifi"))            { l1 = uiTxt("No Wi-Fi", "Sin Wi-Fi"); }
  else if (!strcmp(gr_err, "low_memory")) { l1 = uiTxt("Low memory", "Poca memoria"); l2 = uiTxt("Retrying in 1 min", "Reintento en 1 min"); }
  else if (!strcmp(gr_err, "bad_pair"))   { snprintf(buf, n, "%s %s", uiTxt("Pair not found:", "Par no encontrado:"), gr_pairs[gr_cur]); l1 = buf; l2 = "Binance"; }
  else if (!strcmp(gr_err, "http_429") || !strcmp(gr_err, "http_418")) {
    long left = gr_wait_until ? (long)(gr_wait_until - millis()) / 1000L : 0;
    l1 = uiTxt("Binance is limiting requests", "Binance limita las peticiones");
    snprintf(buf, n, "%s %ld s", uiTxt("Retrying in", "Reintento en"), left > 0 ? left : 0); l2 = buf;
  }
  else if (gr_err[0])                     { snprintf(buf, n, "%s (%s)", uiTxt("No data", "Sin datos"), gr_err); l1 = buf; }
  else                                    { l1 = uiTxt("Loading...", "Cargando..."); }
}

static void grDrawCandles(bool force) {
  if (gr_n == 0 || !strcmp(gr_err, "bad_pair")) {
    if (gr_n == 0 && gr_validating) { grMessage(uiTxt("Checking on Binance...", "Comprobando en Binance..."), ""); return; }
    char buf[48]; const char *l1, *l2;
    grErrText(l1, l2, buf, sizeof(buf));
    grMessage(l1, l2);
    return;
  }
  if (gr_shown_msg[0]) { tft.fillRect(0, GR_PLOT_Y, 240, GR_PLOT_H, TFT_BLACK); gr_shown_msg[0] = '\0'; force = true; }
  float lo = gr_c[0].l, hi = gr_c[0].h;
  for (int i = 1; i < gr_n; i++) { if (gr_c[i].l < lo) lo = gr_c[i].l; if (gr_c[i].h > hi) hi = gr_c[i].h; }
  if (hi <= lo) hi = lo + 1e-6f;
  const float k = (GR_PLOT_H - 1) / (hi - lo);
  auto Y = [&](float v) -> int16_t { return GR_PLOT_Y + (GR_PLOT_H - 1) - (int16_t)((v - lo) * k + 0.5f); };
  const int cnt = GR_CNT[gr_int], colW = 240 / cnt;
  const int first = cnt - gr_n;                        // con menos velas, alineadas a la derecha
  for (int col = 0; col < cnt; col++) {
    const int x = col * colW;
    int i = col - first;
    int16_t yv[4] = { 0, 0, 0, 0 }; uint8_t dir = 0;
    if (i >= 0) {
      const GrCandle& c = gr_c[i];
      dir = c.c >= c.o ? 1 : 2;
      yv[0] = Y(c.h); yv[1] = Y(c.l);
      yv[2] = Y(max(c.o, c.c)); yv[3] = Y(min(c.o, c.c));
    }
    if (!force && dir == gr_shown_dir[col] && !memcmp(yv, gr_shown_col[col], sizeof(yv))) continue;
    memcpy(gr_shown_col[col], yv, sizeof(yv)); gr_shown_dir[col] = dir;
    tft.fillRect(x, GR_PLOT_Y, colW, GR_PLOT_H, TFT_BLACK);       // solo esta columna
    if (!dir) continue;
    const uint16_t col565 = dir == 1 ? uiUp() : uiDown();
    tft.drawFastVLine(x + colW / 2 - 1, yv[0], yv[1] - yv[0] + 1, col565);  // mecha
    int bh = yv[3] - yv[2] + 1; if (bh < 2) bh = 2;
    tft.fillRect(x + 1, yv[2], colW - 2, bh, col565);                      // cuerpo de 6 u 8 px
  }
}

static void grDrawFooter(bool force) {
  bool err = gr_err[0] && gr_n > 0;                   // con datos: un punto rojo si falló la última
  char key[48]; snprintf(key, sizeof(key), "%s|%d", GR_RANGE[gr_int], (int)err);
  if (!force && strcmp(key, gr_shown_foot) == 0) return;
  strlcpy(gr_shown_foot, key, sizeof(gr_shown_foot));
  tft.fillRect(0, GR_FOOT_Y, 240, 240 - GR_FOOT_Y, TFT_BLACK);
  tft.setTextFont(2); tft.setTextDatum(TL_DATUM); tft.setTextColor(tkGrey(), TFT_BLACK);
  tft.drawString(GR_RANGE[gr_int], 10, GR_FOOT_Y + 6);
  tft.setTextFont(1); tft.setTextDatum(TR_DATUM); tft.setTextColor(tkDim(), TFT_BLACK);
  tft.drawString("Binance", 230, GR_FOOT_Y + 10);
  if (err) tft.fillCircle(230 - tft.textWidth("Binance") - 8, GR_FOOT_Y + 13, 3, uiDown());
  if (gr_np > 1) {                                   // varios pares: "2/3" en el centro
    char pg[24]; snprintf(pg, sizeof(pg), "%d/%d", gr_cur + 1, gr_np);
    tft.setTextDatum(TC_DATUM); tft.drawString(pg, 120, GR_FOOT_Y + 10);
  }
  tft.setTextDatum(TL_DATUM);
}

static void grRefresh(bool force) {
  TraceScope tr(TR_DRAW_CHART);
  grDrawHeader(force);
  grDrawBand(force);
  grDrawCandles(force);
  grDrawFooter(force);
}

// Al ENTRAR en Gráfica
void drawChart() {
  tft.fillScreen(TFT_BLACK);
  gr_shown_hdr[0] = gr_shown_band[0] = gr_shown_foot[0] = gr_shown_msg[0] = '\0';
  gr_band_valid = false;
  memset(gr_shown_dir, 0, sizeof(gr_shown_dir));
  gr_pair_ms = millis();
  grRefresh(true);
}

static void grNextPair() {
  gr_cur = (gr_cur + 1) % gr_np;
  gr_n = 0; gr_hasPrice = gr_hasChg = false;
  gr_step = 0; gr_try_ms = 0; gr_err = "";
  drawChart();
}

// Toque corto en Gráfica: siguiente par (con uno solo no hace nada)
void chartShortPress() {
  if (gr_np > 1) grNextPair();
}

static bool chartValidateStep();                   // más abajo (comprobación de pares)

// Llamar en cada vuelta de loop(): descargas y repintado, solo con la pantalla abierta
void chartLoop(bool touching) {
  if (!touching && chartValidateStep()) {           // comprobación del portal, con o sin pantalla
    if (currentState == STATE_CHART) grRefresh(false);
    return;
  }
  if (!app_graph_on || currentState != STATE_CHART) return;
  static unsigned long lastCheck = 0;
  if (gr_rot && gr_np > 1 && !touching && millis() - gr_pair_ms >= gr_rot * 1000UL) { grNextPair(); return; }
  if (!touching && grFetchOne()) { grRefresh(false); lastCheck = millis(); return; }
  if (millis() - lastCheck >= 1000) { lastCheck = millis(); grRefresh(false); }   // cuenta atrás tras 429
}

// ---------------------------------------------------------------- comprobación de pares
static bool grHasPair(const char* pair) {
  for (int i = 0; i < gr_np; i++) if (!strcmp(gr_pairs[i], pair)) return true;
  return false;
}

// Fin de la comprobación: los pares buenos, en el orden del portal, pasan a gr_pairs
static void grValidateFinish() {
  gr_validating = false;
  char list[GR_MAX_PAIRS][16]; int n = 0;
  for (int i = 0; i < gr_nval; i++)
    if (gr_val[i].st == GV_OK || gr_val[i].st == GV_OK_USDT) strlcpy(list[n++], gr_val[i].pair, sizeof(list[0]));
  if (n == 0) return;                               // ninguno bueno: se quedan los de antes
  bool same = n == gr_np;
  for (int i = 0; same && i < n; i++) same = !strcmp(list[i], gr_pairs[i]);
  if (same) return;
  String s;
  for (int i = 0; i < n; i++) { strlcpy(gr_pairs[i], list[i], sizeof(gr_pairs[0])); if (i) s += ","; s += list[i]; }
  gr_np = n;
  prefs.putString("gr_pairs", s);
  gr_cur = 0; gr_n = 0; gr_hasPrice = gr_hasChg = false; gr_step = 0; gr_try_ms = 0; gr_err = "";
  if (currentState == STATE_CHART) drawChart();
}

// Una petición por vuelta (TK_GAP_MS entre dos, también con el Ticker y la Gráfica), con la
// espera de 429/418. Devuelve true si hizo una petición.
static bool chartValidateStep() {
  if (!gr_validating) return false;
  unsigned long now = millis();
  if (tk_last_req_ms && now - tk_last_req_ms < TK_GAP_MS) return false;
  if (gr_wait_until && (long)(now - gr_wait_until) < 0) return false;
  gr_wait_until = 0;
  int i = 0;
  while (i < gr_nval && gr_val[i].st != GV_PENDING && gr_val[i].st != GV_PENDING_USDT) i++;
  if (i == gr_nval) { grValidateFinish(); return false; }
  GrVal& v = gr_val[i];
  const bool usdt = v.st == GV_PENDING_USDT;
  strlcpy(v.pair, v.code, sizeof(v.pair)); strlcat(v.pair, usdt ? "USDT" : gr_quote, sizeof(v.pair));
  tk_last_req_ms = now;
  TraceScope tr(TR_CHART_FETCH);
  traceDetail("binance_check");
  char url[128];
  snprintf(url, sizeof(url), "https://data-api.binance.vision/api/v3/ticker/24hr?symbol=%s", v.pair);
  GrTickCtx ctx = {};
  String hv[2]; int status = 0;
  const char* err = httpsGetStream(url, "LatiddoPulse", &tk_tls_heap, &status, GR_HDR, hv, 2, grTickerBody, &ctx);
  if (hv[1].length()) gr_weight = hv[1].toInt();
  if (status == 429 || status == 418) { grAfter(err, status, hv, 0); return true; }   // se repite tras la espera
  gr_backoff_s = 0;
  const bool exists = !err[0];
  const bool missing = status == 400 && ctx.e.binCode == -1121;
  if (exists && (usdt || ctx.count >= GR_MIN_TRADES)) { v.st = usdt ? GV_OK_USDT : GV_OK; return true; }
  if (exists || missing) {
    if (!usdt && strcmp(gr_quote, "USDT") != 0) { v.lowTrades = exists; v.st = GV_PENDING_USDT; return true; }
    v.st = GV_MISSING; return true;
  }
  v.st = GV_ERROR; v.err = err[0] ? err : "http_error";
  return true;
}

// ---------------------------------------------------------------- endpoints
// "BTCEUR" -> "BTC" (sin la moneda de cotización conocida)
static void grBase(const char* pair, char* out, size_t n) {
  char lbl[24]; grPairLabel(pair, lbl, sizeof(lbl));
  char* sl = strchr(lbl, '/'); if (sl) *sl = '\0';
  strlcpy(out, lbl, n);
}

static void grConfigJson(String& j) {
  JsonDocument doc;
  JsonArray coins = doc["coins"].to<JsonArray>();
  JsonArray pairs = doc["pairs"].to<JsonArray>();
  char b[16];
  for (int i = 0; i < gr_np; i++) { grBase(gr_pairs[i], b, sizeof(b)); coins.add(String(b)); pairs.add(gr_pairs[i]); }
  doc["quote"]    = gr_quote;
  doc["interval"] = GR_INT[gr_int];
  doc["rotate"]   = gr_rot;
  doc["validating"] = gr_validating;
  long wait = gr_wait_until ? (long)(gr_wait_until - millis()) / 1000L : 0;
  doc["retry_s"]  = wait > 0 ? wait : 0;
  static const char* ST[] = { "pending", "pending", "ok", "usdt", "missing", "error" };
  JsonArray res = doc["results"].to<JsonArray>();
  for (int i = 0; i < gr_nval; i++) {
    JsonObject o = res.add<JsonObject>();
    o["code"] = gr_val[i].code; o["pair"] = gr_val[i].pair; o["st"] = ST[gr_val[i].st];
    if (gr_val[i].st == GV_OK_USDT) o["low_trades"] = gr_val[i].lowTrades;
    if (gr_val[i].st == GV_ERROR) o["err"] = gr_val[i].err;
  }
  serializeJson(doc, j);
}

void handleChartConfig() {
  String j; grConfigJson(j);
  server.send(200, "application/json", j);
}

// POST /chart-save {coins:["BTC","ETH"], quote:"EUR"|"USDT", interval:"1h"|"4h"|"1d", rotate:0|10|20|30|60}
// Guarda divisa, intervalo y rotación al momento. Las monedas nuevas se comprueban en Binance
// en segundo plano (validating:true; el portal vuelve a pedir /chart-config hasta que acabe).
void handleChartSave() {
  JsonDocument doc;
  if (deserializeJson(doc, server.arg("plain"))) {
    server.send(400, "application/json", "{\"ok\":false,\"error\":\"json parse error\"}");
    return;
  }
  if (doc["coins"].is<JsonArray>()) {
    char codes[GR_MAX_PAIRS][12]; int n = 0;
    for (JsonVariant c : doc["coins"].as<JsonArray>()) {
      if (n >= GR_MAX_PAIRS) break;
      char code[12]; size_t k = 0;
      for (const char* p = c | ""; *p && k + 1 < sizeof(code); p++)
        if (isalnum((unsigned char)*p)) code[k++] = toupper((unsigned char)*p);
      code[k] = '\0';
      if (k < 2) continue;
      bool dup = false;
      for (int i = 0; i < n && !dup; i++) dup = !strcmp(codes[i], code);
      if (!dup) strlcpy(codes[n++], code, sizeof(codes[0]));
    }
    if (n == 0) {
      server.send(400, "application/json", "{\"ok\":false,\"error\":\"add at least one coin\"}");
      return;
    }
    if (doc["quote"].is<const char*>()) {
      strlcpy(gr_quote, strcmp(doc["quote"], "USDT") == 0 ? "USDT" : "EUR", sizeof(gr_quote));
      prefs.putString("gr_quote", gr_quote);
    }
    gr_nval = n;
    for (int i = 0; i < n; i++) {
      GrVal& v = gr_val[i];
      strlcpy(v.code, codes[i], sizeof(v.code));
      strlcpy(v.pair, v.code, sizeof(v.pair)); strlcat(v.pair, gr_quote, sizeof(v.pair));
      v.lowTrades = false; v.err = "";
      char usdt[16]; strlcpy(usdt, v.code, sizeof(usdt)); strlcat(usdt, "USDT", sizeof(usdt));
      if (grHasPair(v.pair))                                  v.st = !strcmp(gr_quote, "USDT") ? GV_OK_USDT : GV_OK;
      else if (strcmp(gr_quote, "USDT") != 0 && grHasPair(usdt)) { v.st = GV_OK_USDT; strlcpy(v.pair, usdt, sizeof(v.pair)); }
      else                                                    v.st = GV_PENDING;   // ya comprobados: sin petición
    }
    gr_validating = true;                           // grValidateFinish lo cierra (al momento si no hay nuevos)
  }
  if (doc["interval"].is<const char*>()) {
    uint8_t it = gr_int;
    for (uint8_t k = 0; k < 3; k++) if (!strcmp(doc["interval"], GR_INT[k])) it = k;
    if (it != gr_int) {
      gr_int = it; prefs.putUChar("gr_int", gr_int);
      gr_n = 0; gr_step = 0; gr_try_ms = 0;
    }
  }
  if (doc["rotate"].is<int>()) {
    int r = doc["rotate"].as<int>();
    gr_rot = (r == 10 || r == 20 || r == 30 || r == 60) ? r : 0;
    prefs.putUChar("gr_rot", gr_rot);
    gr_pair_ms = millis();
  }
  if (gr_validating) {                              // sin pendientes: se cierra ya
    bool pending = false;
    for (int i = 0; i < gr_nval; i++) pending |= gr_val[i].st == GV_PENDING;
    if (!pending) grValidateFinish();
  }
  if (currentState == STATE_CHART) drawChart();
  String j; grConfigJson(j);
  j = "{\"ok\":true," + j.substring(1);
  server.send(200, "application/json", j);
}

// Campos de /api/status
void chartStatusJson(String& json) {
  json += "\"app_graph_on\":"      + String(app_graph_on ? "true" : "false") + ",";
  json += "\"graph_pair\":\""      + String(gr_pairs[gr_cur]) + "\",";
  json += "\"graph_pairs\":"       + String(gr_np) + ",";
  json += "\"graph_interval\":\""  + String(GR_INT[gr_int]) + "\",";
  json += "\"graph_candles\":"     + String(gr_n) + ",";
  json += "\"graph_age_s\":"       + String(gr_ok_ms ? (long)((millis() - gr_ok_ms) / 1000UL) : -1L) + ",";
  json += "\"graph_err\":\""       + String(gr_err) + "\",";
  json += "\"graph_used_weight\":" + String(gr_weight) + ",";
  long wait = gr_wait_until ? (long)(gr_wait_until - millis()) / 1000L : 0;
  json += "\"graph_retry_s\":"     + String(wait > 0 ? wait : 0) + ",";
  json += "\"graph_validating\":"  + String(gr_validating ? "true" : "false") + ",";
}
