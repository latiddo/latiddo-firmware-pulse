// SPDX-License-Identifier: PolyForm-Noncommercial-1.0.0
// Copyright (c) 2026 Latiddo (hola@latiddo.com)
// ============================================================
// HTTPS y colores comunes: GET con certificados validados que deja el JSON en un documento,
// codificación de URL, hora válida y los colores de subida, bajada y ámbar.
// ============================================================
#pragma once
#include <NetworkClientSecure.h>
#include <HTTPClient.h>
#include <ArduinoJson.h>
#include <time.h>
extern TFT_eSPI tft;

// Bundle de certificados raíz del core (ESP-IDF, ~69 KB en flash, ya enlazado por mbedtls):
// los certificados se validan; nunca setInsecure().
extern const uint8_t tk_crt_bundle_start[] asm("_binary_x509_crt_bundle_start");
extern const uint8_t tk_crt_bundle_end[]   asm("_binary_x509_crt_bundle_end");

// ---------------------------------------------------------------- HTTPS
// GET con validación de certificados. Deja el JSON (filtrado si se da filtro) en doc.
// Devuelve "" si fue bien o un código corto de error. Si tlsHeap no es nulo, guarda ahí el
// heap que ocupó la conexión (bytes). Si status no es nulo, guarda ahí el código HTTP (<= 0 si
// no hubo respuesta).
static const char* httpsGetJson(const char* url, JsonDocument& doc, JsonDocument* filter, const char* ua, int* tlsHeap,
                                int* status = nullptr) {
  if (status) *status = 0;
  if (WiFi.status() != WL_CONNECTED) return "wifi";
  // Una conexión TLS necesita ~40 KB de heap, con un bloque contiguo de ~17 KB (búfer de 16 KB)
  if (ESP.getMaxAllocHeap() < 24000 || ESP.getFreeHeap() < 50000) return "low_memory";
  uint32_t heapBefore = ESP.getFreeHeap();
  NetworkClientSecure client;
  client.setCACertBundle(tk_crt_bundle_start, tk_crt_bundle_end - tk_crt_bundle_start);
  client.setTimeout(8000);
  HTTPClient http;
  http.useHTTP10(true);                      // sin chunked: el JSON se lee directo del flujo
  http.setConnectTimeout(5000);
  http.setTimeout(8000);
  if (!http.begin(client, url)) return "connect";
  if (ua) http.setUserAgent(ua);
  wdtFeed();
  int code = http.GET();
  wdtFeed();
  if (status) *status = code;
  if (code > 0 && tlsHeap) *tlsHeap = (int)heapBefore - (int)ESP.getFreeHeap();
  const char* err = "";
  if (code <= 0)            err = "connect";
  else if (code == 429)     err = "http_429";
  else if (code != 200)     err = "http_error";
  else {
    DeserializationError e = filter
      ? deserializeJson(doc, http.getStream(), DeserializationOption::Filter(*filter))
      : deserializeJson(doc, http.getStream());
    if (e) err = "json";
  }
  http.end();
  wdtFeed();
  return err;
}

// GET con validación de certificados que entrega el cuerpo como flujo a onBody (sin documento
// JSON entero). Mismas comprobaciones que httpsGetJson (Wi-Fi, low_memory). status: código
// HTTP (<= 0 si no hubo respuesta). hdrNames/hdrVals: cabeceras que se quieren leer (nHdr).
// onBody se llama con 200 y con otros códigos (salvo 429/418), para leer el error del cuerpo.
// Devuelve "" si fue bien o un código corto: wifi, low_memory, connect, http_429, http_418,
// http_error, json (onBody devolvió false con 200).
typedef bool (*HttpsBodyFn)(Stream& s, int status, void* ctx);
static const char* httpsGetStream(const char* url, const char* ua, int* tlsHeap, int* status,
                                  const char* const* hdrNames, String* hdrVals, size_t nHdr,
                                  HttpsBodyFn onBody, void* ctx) {
  if (status) *status = 0;
  if (WiFi.status() != WL_CONNECTED) return "wifi";
  if (ESP.getMaxAllocHeap() < 24000 || ESP.getFreeHeap() < 50000) return "low_memory";
  uint32_t heapBefore = ESP.getFreeHeap();
  NetworkClientSecure client;
  client.setCACertBundle(tk_crt_bundle_start, tk_crt_bundle_end - tk_crt_bundle_start);
  client.setTimeout(8000);
  HTTPClient http;
  http.useHTTP10(true);                      // sin chunked: el cuerpo se lee directo del flujo
  http.setConnectTimeout(5000);
  http.setTimeout(8000);
  if (!http.begin(client, url)) return "connect";
  if (ua) http.setUserAgent(ua);
  if (nHdr) http.collectHeaders((const char**)hdrNames, nHdr);
  wdtFeed();
  int code = http.GET();
  wdtFeed();
  if (status) *status = code;
  if (code > 0 && tlsHeap) *tlsHeap = (int)heapBefore - (int)ESP.getFreeHeap();
  for (size_t i = 0; i < nHdr; i++) hdrVals[i] = code > 0 ? http.header(hdrNames[i]) : String();
  const char* err = "";
  if (code <= 0)         err = "connect";
  else if (code == 429)  err = "http_429";
  else if (code == 418)  err = "http_418";
  else {
    bool ok = onBody ? onBody(http.getStream(), code, ctx) : true;
    if (code != 200) err = "http_error";
    else if (!ok)    err = "json";
  }
  http.end();
  wdtFeed();
  return err;
}

static void tkUrlEncode(const char* s, char* out, size_t n) {
  static const char hex[] = "0123456789ABCDEF";
  size_t k = 0;
  for (const unsigned char* p = (const unsigned char*)s; *p && k + 4 < n; p++) {
    if (isalnum(*p) || *p == '-' || *p == '_' || *p == '.') out[k++] = *p;
    else { out[k++] = '%'; out[k++] = hex[*p >> 4]; out[k++] = hex[*p & 15]; }
  }
  out[k] = '\0';
}

static bool tkTimeValid() { return time(nullptr) > 1700000000; }

// ---------------------------------------------------------------- colores
static uint16_t uiAmber()  { return tft.color565(255, 176, 0); }
static uint16_t uiUp()     { return tft.color565(61, 220, 132); }   // #3DDC84
static uint16_t uiDown()   { return tft.color565(255, 69, 58); }
