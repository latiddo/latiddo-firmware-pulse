// SPDX-License-Identifier: PolyForm-Noncommercial-1.0.0
// Copyright (c) 2026 Latiddo (hola@latiddo.com)
// ============================================================
// Ticker — Yahoo Finance (EXPERIMENTAL, no oficial). Solo se usa si el usuario lo elige en
// Apps → Ticker y acepta el aviso. Todo el código de Yahoo está aquí: para quitarlo, borrar
// este archivo, su #include en ticker.h y la rama "tkUsesYahoo()" de tkFetchOne().
// ============================================================
#pragma once

// Cada 15 min por fila (con o sin éxito): si falla se queda el último dato, sin reintentos
static bool tkYahooDue(const TickerRow& r) {
  if (r.type != TK_STOCK) return false;
  return !r.tryMs || millis() - r.tryMs >= TK_YAHOO_MS;
}

static void tkFetchYahoo(int i) {
  TickerRow& r = tk_rows[i];
  TraceScope tr(TR_TICKER_FETCH);
  traceDetail("yahoo");
  r.tryMs = millis();
  char sym[48]; tkUrlEncode(r.sym, sym, sizeof(sym));
  char url[160];
  snprintf(url, sizeof(url), "https://query1.finance.yahoo.com/v8/finance/chart/%s?range=1d&interval=1d", sym);
  // Solo los campos de "meta": la respuesta completa trae series que no hacen falta
  JsonDocument filter;
  JsonObject meta = filter["chart"]["result"][0]["meta"].to<JsonObject>();
  meta["regularMarketPrice"] = true; meta["chartPreviousClose"] = true; meta["previousClose"] = true;
  meta["currency"] = true; meta["shortName"] = true;
  filter["chart"]["error"] = true;
  JsonDocument doc;
  const char* err = httpsGetJson(url, doc, &filter, "Mozilla/5.0 (compatible; LatiddoPulse)", &tk_tls_heap);
  if (err[0]) { tk_err_yahoo = err; return; }
  JsonObject m = doc["chart"]["result"][0]["meta"];
  if (!m["regularMarketPrice"].is<double>()) { tk_err_yahoo = "not_found"; return; }
  double price = m["regularMarketPrice"].as<double>();
  double prev  = m["chartPreviousClose"] | (m["previousClose"] | 0.0);
  r.has = true; r.src = 2; r.price = price;
  r.hasChg = prev > 0; r.chg = r.hasChg ? (float)((price - prev) / prev * 100.0) : 0;
  strlcpy(r.cur, m["currency"] | "", sizeof(r.cur));
  strlcpy(r.name, m["shortName"] | "", sizeof(r.name));
  r.day[0] = '\0';
  tk_err_yahoo = "";
  tk_stock_ok_ms = millis();
  tkMarkOk();
}
