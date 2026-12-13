// SPDX-License-Identifier: PolyForm-Noncommercial-1.0.0
// Copyright (c) 2026 Latiddo (hola@latiddo.com)
#pragma once
#include <TFT_eSPI.h>
#include <TJpg_Decoder.h>
#include <SPIFFS.h>
#include <time.h>
#include "logo_heart.h"   // corazón del logo en 4 bpp (tools/gen_heart.py)
extern TFT_eSPI tft;

static bool tft_output(int16_t x, int16_t y, uint16_t w, uint16_t h, uint16_t* bitmap) {
  if (y >= tft.height()) return 0;
  tft.pushImage(x, y, w, h, bitmap);
  return 1;
}

const char* diasSemana[] = {"Sun","Mon","Tue","Wed","Thu","Fri","Sat"};

// ============================================================
// Pantalla de arranque: corazón del logo (dos ojos abiertos), "Latiddo." (dd y punto en ámbar) y la versión. El
// corazón late 3 veces con doble pulso (~2,8 s en total) mientras conecta el Wi-Fi. Cada
// fotograma es un mapa de bits de 4 bpp en PROGMEM del mismo tamaño, con márgenes negros:
// tapa al anterior sin borrar (sin parpadeo, sin sprite de 240x240 ni curvas en el ESP32).
// ============================================================
static const int BS_X = (240 - HEART_BOOT_W) / 2, BS_Y = 26;
static const int BS_WORD_Y = 152, BS_VER_Y = 184, BS_NOTE_Y = 212;
static const unsigned long BS_LEAD_MS = 250, BS_BEAT_MS = 850, BS_BEATS = 3;
static const unsigned long BS_TOTAL_MS = BS_LEAD_MS + BS_BEAT_MS * BS_BEATS;
static unsigned long bs_start = 0;
static int           bs_frame = -1;

static void bootPushFrame(int f) {
  f = constrain(f, 0, HEART_BOOT_FRAMES - 1);
  tft.pushImage(BS_X, BS_Y, HEART_BOOT_W, HEART_BOOT_H, HEART_BOOT[f], false, HEART_PAL);
  bs_frame = f;
}

// Al encender, justo tras tft.init(): todo estático, con el corazón en reposo
void bootSplashDraw() {
  tft.fillScreen(TFT_BLACK);
  tft.setTextSize(1);
  tft.setTextDatum(TL_DATUM);
  bootPushFrame(0);
  // "Lati" + "dd" + "o" + ".": la doble d y el punto en el ámbar del logo, el resto en
  // blanco; todo centrado junto (Font 4 no tiene kerning: el ancho total es la suma)
  tft.setTextFont(4);
  const uint16_t amber = tft.color565(0xE6, 0x95, 0x00);
  const char* parts[4] = { "Lati", "dd", "o", "." };
  const uint16_t cols[4] = { TFT_WHITE, amber, TFT_WHITE, amber };
  int total = 0;
  for (int i = 0; i < 4; i++) total += tft.textWidth(parts[i]);
  int x = (240 - total) / 2;
  for (int i = 0; i < 4; i++) {
    tft.setTextColor(cols[i], TFT_BLACK);
    tft.drawString(parts[i], x, BS_WORD_Y);
    x += tft.textWidth(parts[i]);
  }
  char ver[24];
  snprintf(ver, sizeof(ver), "v%s", FW_VERSION);
  tft.setTextFont(2);
  tft.setTextColor(tft.color565(110, 120, 130), TFT_BLACK);
  tft.drawString(ver, (240 - tft.textWidth(ver)) / 2, BS_VER_Y);
}

// Empieza el latido (justo antes de conectar el Wi-Fi)
void bootSplashStart() { bs_start = millis(); }

// Escala del latido 0..1 en el instante t (ms desde bootSplashStart): "lub" fuerte y "dub"
// más suave en cada pulso
static float bootBeat(unsigned long t) {
  if (t < BS_LEAD_MS) return 0.0f;
  unsigned long p = (t - BS_LEAD_MS) % BS_BEAT_MS;
  if (p < 70)  return p / 70.0f;
  if (p < 170) return 1.0f - (p - 70) / 100.0f;
  if (p < 230) return 0.0f;
  if (p < 290) return 0.6f * (p - 230) / 60.0f;
  if (p < 390) return 0.6f * (1.0f - (p - 290) / 100.0f);
  return 0.0f;
}

// Llamar a menudo (cada ~10 ms): pinta el fotograma si cambió. false = latido terminado
// (el corazón queda en reposo).
bool bootSplashTick() {
  unsigned long t = millis() - bs_start;
  if (t >= BS_TOTAL_MS) {
    if (bs_frame != 0) bootPushFrame(0);
    return false;
  }
  int f = (int)lroundf(bootBeat(t) * (HEART_BOOT_FRAMES - 1));
  if (f != bs_frame) bootPushFrame(f);
  return true;
}

// Línea pequeña bajo la versión (p. ej. "Connecting WiFi..." si el Wi-Fi tarda más que el latido)
void bootSplashNote(const char* s) {
  tft.setTextFont(2);
  tft.setTextSize(1);
  tft.setTextDatum(TL_DATUM);
  tft.fillRect(0, BS_NOTE_Y, 240, 18, TFT_BLACK);
  tft.setTextColor(tft.color565(110, 120, 130), TFT_BLACK);
  tft.drawString(s, (240 - tft.textWidth(s)) / 2, BS_NOTE_Y);
}

// ============================================================
// Pantalla de reposo — utilidades
// ============================================================

// ── asciiFold: UTF-8 latino → ASCII, solo para dibujar ──────
// Las fuentes 2/4/7 solo tienen ASCII 32-127. Tabla para U+00C0..U+017F
// (una letra por punto de código): '_' = descartar, '1'..'7' = dos letras (FOLD_MULTI).
static const char FOLD_TABLE[] =
  // U+00C0..U+00FF (Latin-1)
  "AAAAAA2C" "EEEEIIII" "DNOOOOO_" "OUUUUYT1"
  "aaaaaa3c" "eeeeiiii" "dnooooo_" "ouuuuyty"
  // U+0100..U+017F (Latin Extended-A)
  "AaAaAaCc" "CcCcCcDd" "DdEeEeEe" "EeEeGgGg"
  "GgGgHhHh" "IiIiIiIi" "Ii67JjKk" "kLlLlLlL"
  "lLlNnNnN" "nnNnOoOo" "Oo45RrRr" "RrSsSsSs"
  "SsTtTtTt" "UuUuUuUu" "UuUuWwYy" "YZzZzZzs";
static const char* const FOLD_MULTI[] = { "", "ss", "AE", "ae", "OE", "oe", "IJ", "ij" };

// Copia "in" a "out" (máx. outSize-1 bytes + '\0') convirtiendo letras latinas
// acentuadas a ASCII. ASCII pasa igual; el resto de caracteres no ASCII se descarta.
void asciiFold(const char* in, char* out, size_t outSize) {
  if (!out || outSize == 0) return;
  size_t o = 0;
  const unsigned char* p = (const unsigned char*)(in ? in : "");
  while (*p && o + 1 < outSize) {
    unsigned char c = *p;
    uint32_t cp;
    int len;
    if (c < 0x80)                { cp = c;        len = 1; }
    else if ((c & 0xE0) == 0xC0) { cp = c & 0x1F; len = 2; }
    else if ((c & 0xF0) == 0xE0) { cp = c & 0x0F; len = 3; }
    else if ((c & 0xF8) == 0xF0) { cp = c & 0x07; len = 4; }
    else                         { p++; continue; }        // byte suelto inválido

    int i = 1;
    for (; i < len; i++) {                                 // para en '\0' (no lee de más)
      if ((p[i] & 0xC0) != 0x80) break;
      cp = (cp << 6) | (p[i] & 0x3F);
    }
    p += i;
    if (i < len) continue;                                 // secuencia cortada: descartar

    if (cp < 0x80) {
      out[o++] = (char)cp;
    } else if (cp >= 0xC0 && cp <= 0x17F) {
      char m = FOLD_TABLE[cp - 0xC0];
      if (m == '_') continue;
      if (m >= '1' && m <= '7') {
        for (const char* s = FOLD_MULTI[m - '0']; *s && o + 1 < outSize; s++) out[o++] = *s;
      } else {
        out[o++] = m;
      }
    }
    // cualquier otro carácter: se descarta
  }
  out[o] = '\0';
}

// Texto corto para un código de tiempo WMO (solo ASCII: las fuentes no tienen más)
const char* weatherText(int code) {
  if (code == 0)                return "Clear";
  if (code == 1 || code == 2)   return "Partly";
  if (code == 3)                return "Cloudy";
  if (code == 45 || code == 48) return "Fog";
  if (code >= 51 && code <= 57) return "Drizzle";
  if (code >= 61 && code <= 67) return "Rain";
  if (code >= 71 && code <= 77) return "Snow";
  if (code >= 80 && code <= 82) return "Showers";
  if (code == 85 || code == 86) return "Snow";
  if (code >= 95 && code <= 99) return "Storm";
  return "-";
}

// Sol: círculo + 8 rayos (rayIn..rayOut desde el centro)
static void iconSun(int cx, int cy, int r, int rayIn, int rayOut, uint16_t col) {
  for (int i = 0; i < 8; i++) {
    float a = i * 0.785398f;  // 45°
    float ca = cosf(a), sa = sinf(a);
    tft.drawWideLine(cx + ca * rayIn,  cy + sa * rayIn,
                     cx + ca * rayOut, cy + sa * rayOut, 2, col, TFT_BLACK);
  }
  tft.fillCircle(cx, cy, r, col);
}

// Nube: 3 círculos + base redondeada (~40x31 px alrededor de cx,cy)
static void iconCloud(int cx, int cy, uint16_t col) {
  tft.fillCircle(cx - 10, cy + 1, 9,  col);
  tft.fillCircle(cx + 1,  cy - 5, 12, col);
  tft.fillCircle(cx + 12, cy + 2, 9,  col);
  tft.fillRoundRect(cx - 19, cy + 1, 40, 13, 6, col);
}

// Icono del tiempo (~50x50 px) centrado en cx,cy, solo con primitivas
void drawWeatherIcon(int cx, int cy, int code) {
  const uint16_t amber = tft.color565(255, 176, 0);
  const uint16_t blue  = tft.color565(80, 160, 255);
  const uint16_t cloud = TFT_LIGHTGREY;

  if (code == 0) {                                   // Despejado
    iconSun(cx, cy, 11, 15, 22, amber);
  } else if (code == 1 || code == 2) {               // Parcialmente nublado
    iconSun(cx + 8, cy - 9, 7, 10, 14, amber);
    iconCloud(cx - 3, cy + 6, cloud);
  } else if (code == 45 || code == 48) {             // Niebla
    tft.drawWideLine(cx - 14, cy - 9, cx + 20, cy - 9, 3, cloud, TFT_BLACK);
    tft.drawWideLine(cx - 20, cy,     cx + 14, cy,     3, cloud, TFT_BLACK);
    tft.drawWideLine(cx - 14, cy + 9, cx + 20, cy + 9, 3, cloud, TFT_BLACK);
  } else if ((code >= 51 && code <= 67) || (code >= 80 && code <= 82)) {  // Llovizna / lluvia / chubascos
    iconCloud(cx, cy - 8, cloud);
    for (int i = -1; i <= 1; i++) {
      int x = cx + i * 10;
      tft.drawWideLine(x + 3, cy + 10, x - 3, cy + 22, 2, blue, TFT_BLACK);
    }
  } else if ((code >= 71 && code <= 77) || code == 85 || code == 86) {    // Nieve
    iconCloud(cx, cy - 8, cloud);
    tft.fillCircle(cx - 10, cy + 12, 2, TFT_WHITE);
    tft.fillCircle(cx,      cy + 16, 2, TFT_WHITE);
    tft.fillCircle(cx + 10, cy + 12, 2, TFT_WHITE);
    tft.fillCircle(cx - 5,  cy + 22, 2, TFT_WHITE);
    tft.fillCircle(cx + 5,  cy + 22, 2, TFT_WHITE);
  } else if (code >= 95 && code <= 99) {             // Tormenta
    iconCloud(cx, cy - 8, cloud);
    tft.fillTriangle(cx + 3, cy + 5,  cx - 7, cy + 17, cx + 1, cy + 17, TFT_YELLOW);
    tft.fillTriangle(cx - 2, cy + 15, cx + 6, cy + 15, cx - 4, cy + 25, TFT_YELLOW);
  } else {                                           // Nublado (3) y resto
    iconCloud(cx, cy, cloud);
  }
}

// Las fuentes 2/4/7 de TFT_eSPI solo tienen ASCII 32-127 (0xB0 no se dibuja),
// así que el símbolo de grado se dibuja como un círculo pequeño. Para Font 2.
static int degTextWidth(const char* pre, const char* post) {
  return tft.textWidth(pre) + 6 + tft.textWidth(post);
}
static void drawDegText(int x, int y, const char* pre, const char* post, uint16_t col) {
  tft.setTextColor(col, TFT_BLACK);
  tft.drawString(pre, x, y);
  int xd = x + tft.textWidth(pre);
  tft.drawCircle(xd + 3, y + 4, 2, col);
  if (post[0]) tft.drawString(post, xd + 6, y);
}

// Barra con marco redondeado y relleno proporcional (frac 0..1)
static void drawBar(int x, int y, int w, int h, float frac, uint16_t fill, uint16_t frame) {
  if (frac < 0.0f) frac = 0.0f;
  if (frac > 1.0f) frac = 1.0f;
  tft.drawRoundRect(x, y, w, h, h / 2, frame);
  int fw = (int)((w - 4) * frac + 0.5f);
  if (fw >= 4)      tft.fillRoundRect(x + 2, y + 2, fw, h - 4, (h - 4) / 2, fill);
  else if (fw > 0)  tft.fillRect(x + 2, y + 2, fw, h - 4, fill);
}

// Texto Font 2 centrado en horizontal
static void drawCentered2(const char* s, int y, uint16_t col) {
  tft.setTextFont(2);
  tft.setTextColor(col, TFT_BLACK);
  tft.drawString(s, (240 - tft.textWidth(s)) / 2, y);
}

// ============================================================
// Indicador de Claude Code ("Claude Code: working" con un punto que late como el corazón,
// "needs you" en ámbar intenso, "done" en verde, "error" en rojo). Lo usan la línea inferior
// del reloj y el pie de la pantalla de Claude. El punto de "working" se anima en
// ccIndicatorTick() repintando solo su cuadrado.
// ============================================================
// Estado que muestra el indicador ahora (CC_NONE = no se muestra)
CcState ccShownState() { return cc_on ? ccGlobal(cc_core, millis()) : CC_NONE; }

static uint16_t ccColor(CcState st) {
  switch (st) {
    case CC_WORKING: return tft.color565(255, 176, 0);    // ámbar
    case CC_NEEDS:   return tft.color565(255, 118, 0);    // ámbar intenso
    case CC_DONE:    return tft.color565(53, 208, 127);   // verde
    case CC_ERROR:   return tft.color565(255, 69, 58);    // rojo
    default:         return TFT_BLACK;
  }
}
static const char* ccWord(CcState st) {
  switch (st) {
    case CC_WORKING: return uiTxt("working",   "trabajando");
    case CC_NEEDS:   return uiTxt("needs you", "te necesita");
    case CC_DONE:    return uiTxt("done",      "listo");
    case CC_ERROR:   return "error";
    default:         return "";
  }
}

static const int CC_DOT_R = 5;            // radio máximo del punto (cuadrado de 11x11)
static int      cc_dot_x = -1, cc_dot_y = -1;
static AppState cc_dot_screen = STATE_SCREENSAVER;
static int      cc_dot_r = -1;            // radio dibujado (-1 = nada)

// Latido "lub-dub" de 1 s, como el corazón del arranque: 0..1
static float ccBeat(unsigned long t) {
  unsigned long p = t % 1000UL;
  if (p < 70)  return p / 70.0f;
  if (p < 170) return 1.0f - (p - 70) / 100.0f;
  if (p < 230) return 0.0f;
  if (p < 290) return 0.6f * (p - 230) / 60.0f;
  if (p < 390) return 0.6f * (1.0f - (p - 290) / 100.0f);
  return 0.0f;
}

static void ccDrawDot(int r, uint16_t col) {
  tft.fillRect(cc_dot_x - CC_DOT_R, cc_dot_y - CC_DOT_R, 2 * CC_DOT_R + 1, 2 * CC_DOT_R + 1, TFT_BLACK);
  tft.fillCircle(cc_dot_x, cc_dot_y, r, col);
  cc_dot_r = r;
}

// Dibuja el indicador centrado, con la línea base del texto en baseY (Font 2). La zona ya
// está borrada. Devuelve false si no hay nada que mostrar.
static bool ccDrawIndicator(int baseY, AppState screen) {
  CcState st = ccShownState();
  cc_dot_x = -1;
  if (st == CC_NONE) return false;
  const char* label = "Claude Code: ";
  const char* word  = ccWord(st);
  tft.setTextSize(1);
  tft.setTextFont(2);
  int wl = tft.textWidth(label), ww = tft.textWidth(word);
  const int gap = 7;
  int x = (240 - (2 * CC_DOT_R + 1 + gap + wl + ww)) / 2;
  cc_dot_x = x + CC_DOT_R;
  cc_dot_y = baseY - 6;
  cc_dot_screen = screen;
  uint16_t col = ccColor(st);
  ccDrawDot(st == CC_WORKING ? 3 : (st == CC_NEEDS ? CC_DOT_R : 4), col);
  tft.setTextDatum(L_BASELINE);
  tft.setTextColor(tft.color565(139, 152, 165), TFT_BLACK);
  tft.drawString(label, x + 2 * CC_DOT_R + 1 + gap, baseY);
  tft.setTextColor(col, TFT_BLACK);
  tft.drawString(word, x + 2 * CC_DOT_R + 1 + gap + wl, baseY);
  tft.setTextDatum(TL_DATUM);
  return true;
}

// Llamar en cada vuelta de loop(): el punto de "working" late (solo repinta si cambia el radio)
void ccIndicatorTick() {
  if (cc_dot_x < 0 || currentState != cc_dot_screen) return;
  if (ccShownState() != CC_WORKING) return;      // el cambio de estado lo repinta la pantalla
  int r = 3 + (int)lroundf(ccBeat(millis()) * 2.0f);
  if (r != cc_dot_r) ccDrawDot(r, ccColor(CC_WORKING));
}

// ============================================================
// Línea inferior del reloj: "Claude: last session" + % de sesión (y 208..239). Mientras
// Claude Code trabaja, necesita al usuario o acaba de terminar, en su lugar el indicador de
// Claude Code.
// ============================================================
static uint16_t claudeAccent(int pct, bool weekly, ClaudeDataState st);  // definida más abajo
static const int SS_CL_Y = 208, SS_CL_BASE = 230;   // zona y línea base común (Font 4: 211..237)
static bool ssClaudeLineOn = false;                 // false mientras el reloj muestra "Syncing time..."
static char ssClaudeShownKey[24] = "";

static void ssClaudeBuildKey(char* out, size_t n) {
  snprintf(out, n, "%d|%d|%d|%d|%d", (int)app_claude_on, (int)claudeDataState(), sesion, (int)ccShownState(),
           (int)uiEs());
}

// Repinta solo su zona (fillRect + dibujo), sin tocar el resto del reloj
static void drawSsClaudeLine() {
  tft.setTextSize(1);
  tft.fillRect(0, SS_CL_Y, 240, 240 - SS_CL_Y, TFT_BLACK);
  ssClaudeBuildKey(ssClaudeShownKey, sizeof(ssClaudeShownKey));

  if (ccDrawIndicator(SS_CL_BASE - 2, STATE_SCREENSAVER)) return;   // Claude Code tiene prioridad
  if (!app_claude_on) return;          // app Claude apagada: sin línea
  ClaudeDataState st = claudeDataState();
  if (st == CLAUDE_WAITING) return;

  const char* label = "Claude: last session";
  char pct[8];
  snprintf(pct, sizeof(pct), "%d%%", constrain(sesion, 0, 100));
  const int gap = 6;

  // Ancho del bloque; si no cabe en 236 px, el texto baja a Font 1
  int labelFont = 2;
  tft.setTextFont(4);
  int wPct = tft.textWidth(pct);
  tft.setTextFont(labelFont);
  if (tft.textWidth(label) + gap + wPct > 236) labelFont = 1;
  tft.setTextFont(labelFont);
  int wLabel = tft.textWidth(label);
  int x = (240 - (wLabel + gap + wPct)) / 2;

  uint16_t grey = (st == CLAUDE_STALE) ? tft.color565(80, 88, 96) : tft.color565(139, 152, 165);
  tft.setTextDatum(L_BASELINE);
  tft.setTextColor(grey, TFT_BLACK);
  tft.drawString(label, x, SS_CL_BASE);
  tft.setTextFont(4);
  tft.setTextColor(claudeAccent(sesion, false, st), TFT_BLACK);
  tft.drawString(pct, x + wLabel + gap, SS_CL_BASE);
  tft.setTextDatum(TL_DATUM);
}

// Llamar desde loop() en STATE_SCREENSAVER: repinta la línea si cambió la sesión o LIVE/STALE
void ssClaudeTick() {
  tft.setTextSize(1);
  if (!ssClaudeLineOn) return;
  char key[sizeof(ssClaudeShownKey)];
  ssClaudeBuildKey(key, sizeof(key));
  if (strcmp(key, ssClaudeShownKey) != 0) drawSsClaudeLine();
}

// ============================================================
// Indicador "actualización disponible" (solo reloj y menú): flecha ámbar de 13x12 px hacia
// arriba, dibujada con primitivas. Al cambiar el estado se repinta solo su zona.
// ============================================================
static int updArrowX = -1, updArrowY = -1;   // posición de la flecha en el reloj (-1 = no se dibuja)
static int updShown  = -1;                   // estado dibujado en la pantalla actual (-1 = aún nada)
static const int UPD_MENU_Y = 14, UPD_MENU_H = 20;   // zona del menú: y 14..33 (el icono empieza en y 50)

static void drawUpdArrow(int x, int y, uint16_t c) {
  tft.fillTriangle(x + 6, y, x, y + 6, x + 12, y + 6, c);   // punta arriba
  tft.fillRect(x + 4, y + 6, 5, 6, c);                       // tallo
}

static void updDrawClockZone(bool on) {
  if (updArrowX < 0) return;
  tft.fillRect(updArrowX, updArrowY, 13, 12, TFT_BLACK);
  if (on) drawUpdArrow(updArrowX, updArrowY, tft.color565(255, 176, 0));
}

static void updDrawMenuZone(bool on) {
  tft.fillRect(0, UPD_MENU_Y, 240, UPD_MENU_H, TFT_BLACK);
  if (!on) return;
  const char* txt = "Update available";
  tft.setTextFont(2);
  tft.setTextSize(1);
  int w = 13 + 5 + tft.textWidth(txt);
  int x = (240 - w) / 2;
  uint16_t amber = tft.color565(255, 176, 0);
  drawUpdArrow(x, UPD_MENU_Y + 3, amber);
  tft.setTextDatum(TL_DATUM);
  tft.setTextColor(amber, TFT_BLACK);
  tft.drawString(txt, x + 18, UPD_MENU_Y);
}

// Llamar en cada vuelta de loop(): repinta la zona del indicador si cambió update_available.
// En Claude, Ticker, Home Assistant y Picture no se muestra.
void updIndicatorTick() {
  int want = update_available ? 1 : 0;
  if (want == updShown) return;
  if (currentState == STATE_SCREENSAVER) updDrawClockZone(want);
  else if (currentState == STATE_MENU)   updDrawMenuZone(want);
  updShown = want;
}

// ============================================================
// drawScreensaver — reloj, fecha y tiempo (240x240)
// ============================================================
void drawScreensaver() {
  TraceScope tr(TR_DRAW_CLOCK);
  tft.fillScreen(TFT_BLACK);
  tft.setTextSize(1);

  struct tm timeinfo;
  bool timeOk = getLocalTime(&timeinfo);

  updArrowX = -1;                          // sin hora: sin indicador
  updShown  = update_available ? 1 : 0;
  if (!timeOk) {
    ssClaudeLineOn = false;
    tft.setTextFont(2);
    tft.setTextColor(tft.color565(255, 176, 0), TFT_BLACK);
    int w = tft.textWidth("Syncing time...");
    tft.setCursor((240 - w) / 2, 110);
    tft.print("Syncing time...");
    return;
  }

  const uint16_t AMBER = tft.color565(255, 176, 0);
  const uint16_t GREEN = tft.color565(61, 220, 74);
  const uint16_t GREY  = TFT_DARKGREY;
  const bool hasCity    = strlen(ss_city) > 0;
  const bool hasWeather = hasCity && ss_temp > -999.0f;
  char buf[48];

  tft.setTextDatum(TL_DATUM);

  // Indicador de actualización: a la izquierda de la etiqueta del país; sin ciudad o sin
  // país, arriba a la derecha. Nunca encima del nombre de la ciudad.
  updArrowX = 222; updArrowY = 8;
  int cityRight = 0;

  // ── Ciudad + país + sensación térmica
  if (hasCity) {
    // Copia para dibujar en ASCII (ss_city no se modifica)
    char cityBuf[sizeof(ss_city)];
    asciiFold(ss_city, cityBuf, sizeof(cityBuf));
    if (cityBuf[0] == '\0') strlcpy(cityBuf, ss_cc[0] ? ss_cc : "City", sizeof(cityBuf));
    tft.setTextFont(4);
    if (tft.textWidth(cityBuf) > 150) tft.setTextFont(2);
    size_t n = strlen(cityBuf);
    while (n > 1 && tft.textWidth(cityBuf) > 150) cityBuf[--n] = '\0';  // recortar si ni en Font 2 cabe
    tft.setTextColor(AMBER, TFT_BLACK);
    tft.drawString(cityBuf, 10, 6);
    cityRight = 10 + tft.textWidth(cityBuf);

    if (ss_cc[0] != '\0') {
      tft.setTextFont(2);
      int bw = tft.textWidth(ss_cc) + 12;
      int bx = 240 - 10 - bw;
      tft.fillRoundRect(bx, 9, bw, 18, 5, GREEN);
      tft.setTextColor(TFT_BLACK, GREEN);
      tft.drawString(ss_cc, bx + 6, 10);
      updArrowX = bx - 4 - 13;                 // 4 px a la izquierda de la etiqueta
      updArrowY = 9 + 9 - 6;                   // centrada con ella (y 9..26)
    }

    if (ss_feels_like > -999.0f) {
      tft.setTextFont(2);
      snprintf(buf, sizeof(buf), "Feels like %.0f", ss_feels_like);
      drawDegText(10, 33, buf, "C", TFT_WHITE);
    }
  }

  // ── Hora: HH blanco, ":" blanco, MM ámbar (Font 7). En 12 h, la hora sin cero a la
  // izquierda y AM/PM en Font 2 alineado abajo con los dígitos. Font 7 no tiene letras.
  // Peor caso "12:34" = 140 px (x 8..148) + "PM" 18 px (x 152..170): queda a la izquierda
  // del icono del tiempo (centro x 200, ocupa desde x ~178).
  char hh[4], mm[4];
  int hour = timeinfo.tm_hour;
  if (clk_hour12) {
    int h12 = hour % 12;
    snprintf(hh, sizeof(hh), "%d", h12 == 0 ? 12 : h12);
  } else {
    snprintf(hh, sizeof(hh), "%02d", hour);
  }
  snprintf(mm, sizeof(mm), "%02d", timeinfo.tm_min);
  tft.setTextFont(7);
  int x = 8;
  tft.setTextColor(TFT_WHITE, TFT_BLACK);
  tft.drawString(hh, x, 54);
  x += tft.textWidth(hh);
  tft.drawString(":", x, 54);
  x += tft.textWidth(":");
  tft.setTextColor(AMBER, TFT_BLACK);
  tft.drawString(mm, x, 54);
  if (clk_hour12) {
    x += tft.textWidth(mm);
    tft.setTextFont(2);
    tft.setTextColor(TFT_WHITE, TFT_BLACK);
    tft.drawString(hour < 12 ? "AM" : "PM", x + 4, 54 + 48 - 16);
  }

  // ── Icono + estado del tiempo
  if (hasWeather && ss_wcode >= 0) {
    drawWeatherIcon(200, 80, ss_wcode);
    const char* wt = weatherText(ss_wcode);
    tft.setTextFont(2);
    int bw = tft.textWidth(wt) + 12;
    int bx = 240 - 10 - bw;
    tft.drawRoundRect(bx, 110, bw, 19, 5, GREY);
    tft.setTextColor(TFT_LIGHTGREY, TFT_BLACK);
    tft.drawString(wt, bx + 6, 112);
  }

  // ── Fecha blanca + día de la semana verde. 0 = "d/m/Y" (el de antes), 1 = "m/d/Y",
  // 2 = "Y-m-d" con ceros. El más ancho sigue siendo "21/12/2026 " (igual que antes).
  tft.setTextFont(2);
  const int dd = timeinfo.tm_mday, mo = timeinfo.tm_mon + 1, yy = timeinfo.tm_year + 1900;
  if (clk_date_fmt == 1)      snprintf(buf, sizeof(buf), "%d/%d/%d ", mo, dd, yy);
  else if (clk_date_fmt == 2) snprintf(buf, sizeof(buf), "%04d-%02d-%02d ", yy, mo, dd);
  else                        snprintf(buf, sizeof(buf), "%d/%d/%d ", dd, mo, yy);
  tft.setTextColor(TFT_WHITE, TFT_BLACK);
  tft.drawString(buf, 10, 128);
  int dx = 10 + tft.textWidth(buf);
  tft.setTextColor(GREEN, TFT_BLACK);
  tft.drawString(diasSemana[timeinfo.tm_wday], dx, 128);

  // ── Máxima del día
  if (hasWeather && ss_tmax > -999.0f) {
    tft.setTextFont(2);
    snprintf(buf, sizeof(buf), "Max %.0f", ss_tmax);
    drawDegText(230 - degTextWidth(buf, ""), 131, buf, "", GREY);
  }

  // ── Barras TEMP / HUM, o mensajes
  if (hasWeather) {
    tft.setTextFont(2);

    // TEMP: -10..40 °C → 0..1
    tft.setTextColor(GREY, TFT_BLACK);
    tft.drawString("TEMP", 10, 156);
    const uint16_t COLD = tft.color565(80, 160, 255);   // el azul de las gotas de lluvia
    uint16_t tc = (ss_temp < 15.0f) ? COLD : (ss_temp <= 28.0f ? TFT_YELLOW : AMBER);
    drawBar(48, 161, 110, 8, (ss_temp + 10.0f) / 50.0f, tc, GREY);
    snprintf(buf, sizeof(buf), "%.0f", ss_temp);
    drawDegText(230 - degTextWidth(buf, "C"), 156, buf, "C", TFT_WHITE);

    // HUM: 0..100 %
    tft.setTextColor(GREY, TFT_BLACK);
    tft.drawString("HUM", 10, 182);
    drawBar(48, 185, 110, 8, (ss_hum >= 0) ? ss_hum / 100.0f : 0.0f, tft.color565(80, 160, 255), GREY);
    if (ss_hum >= 0) snprintf(buf, sizeof(buf), "%d%%", ss_hum);
    else             strlcpy(buf, "--%", sizeof(buf));
    tft.setTextColor(TFT_WHITE, TFT_BLACK);
    tft.drawString(buf, 230 - tft.textWidth(buf), 182);
  } else if (hasCity) {
    drawCentered2("Loading weather...", 178, GREY);
  } else {
    drawCentered2("Set your city in the portal", 178, GREY);
  }

  // ── Línea inferior: sesión de Claude
  ssClaudeLineOn = true;
  drawSsClaudeLine();

  if (updArrowX >= 0 && updArrowX < cityRight + 4) updArrowX = -1;   // no pisar la ciudad
  updShown = -1;
  updIndicatorTick();
}

// ============================================================
// Pantalla de Claude (240x240): cabecera, tarjeta de sesión, tarjeta semanal, pie
// drawScreen() borra la pantalla (solo al ENTRAR); drawClaudeRefresh() repinta
// cada zona sobre sí misma, sin fillScreen, para no parpadear.
// ============================================================
static const int CL_CARD_X = 8, CL_CARD_W = 224, CL_CARD_H = 88, CL_CARD_R = 8;
static const int CL_SES_Y  = 32, CL_WK_Y = 126, CL_FOOT_Y = 214;
static char claudeShownKey[96] = "";   // lo visible que cambia con el tiempo, según el último dibujo

// Tiempo restante: >= 24 h "Nd Hh"; >= 1 h "Hh Mm"; < 1 h "Mm"; 0 "now"; -1 "--"
static void claudeFmtDur(long s, char* out, size_t n) {
  if (s < 0)          strlcpy(out, "--", n);
  else if (s == 0)    strlcpy(out, "now", n);
  else if (s >= 86400) snprintf(out, n, "%ldd %ldh", s / 86400, (s % 86400) / 3600);
  else if (s >= 3600)  snprintf(out, n, "%ldh %ldm", s / 3600, (s % 3600) / 60);
  else                 snprintf(out, n, "%ldm", s < 60 ? 1L : s / 60);
}

// Texto de estado de la cabecera: "WAITING", "LIVE - just now", "STALE - 47 min ago"
static void claudeHeaderText(ClaudeDataState st, char* out, size_t n) {
  if (st == CLAUDE_WAITING) { strlcpy(out, "WAITING", n); return; }
  long ago = claudeSecondsSinceUpdate();
  char a[20];
  if (ago < 60)         strlcpy(a, "just now", sizeof(a));
  else if (ago < 3600)  snprintf(a, sizeof(a), "%ld min ago", ago / 60);
  else                  snprintf(a, sizeof(a), "%ldh ago", ago / 3600);
  snprintf(out, n, "%s - %s", st == CLAUDE_ACTIVE ? "LIVE" : "STALE", a);
}

// Color de acento de una tarjeta según porcentaje y estado de los datos
// Sesión: ámbar #FFB000; semanal: ámbar claro #FFD27A. En STALE, los mismos tonos oscurecidos.
static uint16_t claudeAccent(int pct, bool weekly, ClaudeDataState st) {
  if (st == CLAUDE_STALE) return weekly ? tft.color565(138, 113, 66) : tft.color565(138, 95, 0);
  if (st == CLAUDE_ACTIVE && pct >= 90) return tft.color565(255, 45, 45);
  if (st == CLAUDE_ACTIVE && pct >= 75) return tft.color565(255, 236, 40);
  return weekly ? tft.color565(255, 210, 122) : tft.color565(255, 176, 0);
}

// Clave de lo que cambia con el tiempo; si no cambia, no hace falta repintar
static void claudeBuildKey(char* out, size_t n) {
  ClaudeDataState st = claudeDataState();
  char hdr[32], ds[16], dw[16];
  claudeHeaderText(st, hdr, sizeof(hdr));
  claudeFmtDur(claudeRemaining(session_reset_s), ds, sizeof(ds));
  claudeFmtDur(claudeRemaining(weekly_reset_s),  dw, sizeof(dw));
  snprintf(out, n, "%d|%s|%s|%s|%d|%d|%d|%d|%s|%d|%d|%d", (int)st, hdr, ds, dw, sesion, semanal,
           show_fable ? fable_pct : -1, (int)show_fable, reset_label, (int)ccShownState(),
           (int)bridgeOutdated(), (int)uiEs());
}

static void drawClaudeHeader(ClaudeDataState st) {
  tft.setTextSize(1);
  tft.setTextDatum(TL_DATUM);
  tft.fillRect(0, 0, 240, CL_SES_Y, TFT_BLACK);

  const uint16_t GREY = tft.color565(175, 185, 195);   // texto secundario: gris claro, legible sobre negro
  tft.setTextFont(4);
  tft.setTextColor(st == CLAUDE_STALE ? tft.color565(138, 106, 31) : tft.color565(255, 176, 0), TFT_BLACK);
  tft.drawString("Claude", 10, 6);
  int titleEnd = 10 + tft.textWidth("Claude");

  char txt[32];
  claudeHeaderText(st, txt, sizeof(txt));
  uint16_t col = (st == CLAUDE_ACTIVE) ? tft.color565(53, 208, 127) : GREY;

  // Font 2 si cabe entre el título y x=232 (con el punto de 7 px), si no Font 1
  const int avail = 232 - (titleEnd + 10) - 11;
  tft.setTextFont(2);
  int ty = 9;
  if (tft.textWidth(txt) > avail) { tft.setTextFont(1); ty = 13; }
  int tx = 232 - tft.textWidth(txt);
  tft.setTextColor(col, TFT_BLACK);
  tft.drawString(txt, tx, ty);
  tft.fillCircle(tx - 7, 17, 3, col);   // punto de 7 px de diámetro
}

static void drawClaudeCard(int y, bool weekly, ClaudeDataState st) {
  tft.setTextSize(1);
  tft.setTextDatum(TL_DATUM);
  const int x = CL_CARD_X;
  // Negro con bordes de color: el panel aclara los tonos oscuros, así que nada de rellenos
  const uint16_t TRACK_LINE = tft.color565(90, 100, 110);   // contorno de la pista de la barra
  const uint16_t GREY       = tft.color565(175, 185, 195);  // texto secundario (gris claro)
  const bool waiting = (st == CLAUDE_WAITING);
  const int pct = constrain(weekly ? semanal : sesion, 0, 100);
  const uint16_t accent = claudeAccent(pct, weekly, st);

  // Fondo negro (borra la zona) y borde de 1 px en el color de acento (atenuado en STALE)
  tft.fillRoundRect(x, y, CL_CARD_W, CL_CARD_H, CL_CARD_R, TFT_BLACK);
  tft.drawRoundRect(x, y, CL_CARD_W, CL_CARD_H, CL_CARD_R, accent);

  // Etiqueta
  tft.setTextFont(1);
  tft.setTextColor(GREY, TFT_BLACK);
  tft.drawString(weekly ? "WEEKLY (7d)" : "SESSION (5h)", x + 10, y + 4);

  // Porcentaje: dígitos en Font 6 (48 px; línea base 36 -> y+53) y "%" en Font 4 sobre la misma línea base
  char num[8];
  if (waiting) strlcpy(num, "--", sizeof(num));
  else         snprintf(num, sizeof(num), "%d", pct);
  tft.setTextFont(6);
  tft.setTextColor(accent, TFT_BLACK);
  tft.drawString(num, x + 10, y + 17);
  int pctBlockW = tft.textWidth(num);   // ancho de dígitos + "%", para la columna derecha
  if (!waiting) {
    int nx = x + 10 + pctBlockW + 2;
    tft.setTextFont(4);
    pctBlockW += 2 + tft.textWidth("%");
    tft.setTextDatum(L_BASELINE);
    tft.drawString("%", nx, y + 17 + 36);
    tft.setTextDatum(TL_DATUM);
  }

  // Barra de progreso
  const int bx = x + 10, by = y + 68, bw = 204, bh = 8;
  tft.fillRoundRect(bx, by, bw, bh, bh / 2, TFT_BLACK);   // pista: interior negro
  tft.drawRoundRect(bx, by, bw, bh, bh / 2, TRACK_LINE);  // y contorno gris de 1 px
  int fw = waiting ? 0 : (bw * pct + 50) / 100;
  if (fw >= bh)    tft.fillRoundRect(bx, by, fw, bh, bh / 2, accent);
  else if (fw > 0) tft.fillRect(bx, by + 1, fw, bh - 2, accent);

  // Columna derecha (alineada a x+214): rótulo pequeño y cuenta atrás
  if (!waiting) {
    char small[40], big[24], dur[16];
    claudeFmtDur(claudeRemaining(weekly ? weekly_reset_s : session_reset_s), dur, sizeof(dur));
    if (weekly) {
      asciiFold(reset_label[0] ? reset_label : "resets", small, sizeof(small));
      strlcpy(big, dur, sizeof(big));
    } else {
      strlcpy(small, "resets in", sizeof(small));
      strlcpy(big, dur, sizeof(big));
    }
    tft.setTextDatum(TR_DATUM);
    tft.setTextFont(1);
    tft.setTextColor(GREY, TFT_BLACK);
    tft.drawString(small, x + 214, y + 8);
    // Cuenta atrás en Font 4; si junto al porcentaje no cabe en 204 px (con 6 px de
    // separación), baja a Font 2
    tft.setTextFont(4);
    if (pctBlockW + 6 + tft.textWidth(big) > 204) tft.setTextFont(2);
    tft.setTextColor(TFT_WHITE, TFT_BLACK);
    tft.drawString(big, x + 214, y + 20);

    // Fable (solo tarjeta semanal, si hay dato y "Show Fable" está encendido): "FABLE N%" en
    // violeta, alineado a x+214 bajo la cuenta atrás y por encima de la barra. Font 2; si
    // pisaría el porcentaje grande (6 px de separación), Font 1.
    if (weekly && show_fable && fable_pct >= 0) {
      char fb[16];
      snprintf(fb, sizeof(fb), "FABLE %d%%", constrain(fable_pct, 0, 100));
      int fy = y + 47;
      tft.setTextFont(2);
      if (x + 214 - tft.textWidth(fb) < x + 10 + pctBlockW + 6) { tft.setTextFont(1); fy = y + 52; }
      tft.setTextColor(st == CLAUDE_STALE ? tft.color565(98, 76, 138) : tft.color565(181, 140, 255), TFT_BLACK);
      tft.drawString(fb, x + 214, fy);
    }
    tft.setTextDatum(TL_DATUM);
  }
}

static void drawClaudeFooter(ClaudeDataState st) {
  tft.setTextSize(1);
  tft.setTextDatum(TL_DATUM);
  tft.fillRect(0, CL_FOOT_Y, 240, 240 - CL_FOOT_Y, TFT_BLACK);
  if (ccDrawIndicator(232, STATE_CLAUDE)) return;   // Claude Code trabajando / te necesita / listo

  char line[96] = "";
  if (st == CLAUDE_WAITING)     strlcpy(line, "Set up the bridge in Apps > Claude", sizeof(line));
  else if (st == CLAUDE_STALE)  strlcpy(line, "No recent data", sizeof(line));
  if (st != CLAUDE_WAITING && extra_limit > 0) {
    char ex[64], lbl[sizeof(extra_label)];
    asciiFold(extra_label, lbl, sizeof(lbl));
    snprintf(ex, sizeof(ex), "Extra %.2f / %.0f%s%s", extra_used, extra_limit, lbl[0] ? " " : "", lbl);
    if (line[0]) strlcat(line, " - ", sizeof(line));
    strlcat(line, ex, sizeof(line));
  }
  // Puente desactualizado: solo esta línea discreta (el aviso con los comandos está en el portal)
  if (st != CLAUDE_WAITING && bridgeOutdated()) {
    if (line[0]) strlcat(line, " - ", sizeof(line));
    strlcat(line, "Bridge update available", sizeof(line));
  }
  if (!line[0]) return;

  tft.setTextFont(1);
  size_t n = strlen(line);
  while (n > 1 && tft.textWidth(line) > 220) line[--n] = '\0';   // que no se salga de la pantalla
  tft.setTextColor(tft.color565(175, 185, 195), TFT_BLACK);   // texto secundario (gris claro)
  tft.drawString(line, 10, 226);
}

// Repinta la pantalla de Claude zona a zona (sin fillScreen)
void drawClaudeRefresh() {
  TraceScope tr(TR_DRAW_CLAUDE);
  tft.setTextSize(1);
  ClaudeDataState st = claudeDataState();
  drawClaudeHeader(st);
  drawClaudeCard(CL_SES_Y, false, st);
  drawClaudeCard(CL_WK_Y,  true,  st);
  drawClaudeFooter(st);
  claudeBuildKey(claudeShownKey, sizeof(claudeShownKey));
}

// Al ENTRAR en la pantalla de Claude
void drawScreen() {
  TraceScope tr(TR_DRAW_CLAUDE);
  tft.setTextSize(1);
  tft.fillScreen(TFT_BLACK);
  drawClaudeRefresh();
}

// Llamar desde loop() en STATE_CLAUDE: repinta solo si cambió algo visible
void claudeTick() {
  tft.setTextSize(1);
  char key[sizeof(claudeShownKey)];
  claudeBuildKey(key, sizeof(key));
  if (strcmp(key, claudeShownKey) != 0) drawClaudeRefresh();
}

// Nombre de cada app en el menú del dispositivo
const char* appLabel(AppState s) {
  switch (s) {
    case STATE_CLAUDE:        return "Claude";
    case STATE_HOMEASSISTANT: return "Home Asst.";
    case STATE_PICTURE:       return "Picture";
    case STATE_TICKER:        return "Ticker";
    case STATE_CHART:         return "Crypto";
    case STATE_FOCUS:         return "Focus";
    default:                  return "Clock";
  }
}

// ============================================================
// Menú del dispositivo: icono + nombre de la app seleccionada, puntos de posición y leyenda.
// Todo el acento en ámbar. Las coordenadas de la composición están aquí juntas para
// ajustarlas fácilmente.
// ============================================================
static const int MENU_ICON_CY   = 82;    // centro vertical del icono (~64x64)
static const int MENU_LABEL_Y   = 126;   // parte de arriba del nombre (Font 4, ~26 px)
static const int MENU_DOT_Y     = 186;   // puntos de posición
static const int MENU_DOT_STEP  = 40;
static const int MENU_DOT_R     = 6;
static const int MENU_HINT_Y    = 206;   // "Short: next  Long: select" o en español (Font 2)
static const int MENU_BAND_Y    = 40;    // franja que se desliza: icono + nombre
static const int MENU_BAND_H    = 120;   // y 40..159
static const unsigned long MENU_SLIDE_MS = 350;

static uint16_t menuAmber()     { return tft.color565(255, 176, 0); }
static uint16_t menuDotGrey()   { return tft.color565(90, 100, 110); }    // #5A646E
static uint16_t menuHintGrey()  { return tft.color565(175, 185, 195); }   // #AFB9C3

// Línea gruesa con extremos redondeados (dos triángulos y dos círculos). Sin suavizado,
// así sirve igual en la pantalla y en un sprite de 1 bit.
static void thickLine(TFT_eSPI& g, int x0, int y0, int x1, int y1, int w, uint16_t c) {
  float dx = x1 - x0, dy = y1 - y0;
  float len = sqrtf(dx * dx + dy * dy);
  int r = w / 2;
  if (len < 0.5f) { g.fillCircle(x0, y0, r, c); return; }
  float nx = -dy / len * (w / 2.0f), ny = dx / len * (w / 2.0f);
  int ax = lroundf(x0 + nx), ay = lroundf(y0 + ny), bx = lroundf(x1 + nx), by = lroundf(y1 + ny);
  int cx = lroundf(x1 - nx), cy = lroundf(y1 - ny), ex = lroundf(x0 - nx), ey = lroundf(y0 - ny);
  g.fillTriangle(ax, ay, bx, by, cx, cy, c);
  g.fillTriangle(ax, ay, cx, cy, ex, ey, c);
  g.fillCircle(x0, y0, r, c);
  g.fillCircle(x1, y1, r, c);
}

// Contorno de rectángulo redondeado de grosor t (relleno exterior menos el interior)
static void thickRoundRect(TFT_eSPI& g, int x, int y, int w, int h, int r, int t, uint16_t fg, uint16_t bg) {
  g.fillRoundRect(x, y, w, h, r, fg);
  g.fillRoundRect(x + t, y + t, w - 2 * t, h - 2 * t, r > t ? r - t : 0, bg);
}

// ---- Iconos (~64x64, centrados en cx, cy), uno por app ----
static void iconClock(TFT_eSPI& g, int cx, int cy, uint16_t fg, uint16_t bg) {
  g.fillCircle(cx, cy, 30, fg);                     // esfera: anillo de 4 px
  g.fillCircle(cx, cy, 26, bg);
  thickLine(g, cx, cy - 23, cx, cy - 18, 3, fg);    // marcas en 12, 3, 6 y 9
  thickLine(g, cx + 23, cy, cx + 18, cy, 3, fg);
  thickLine(g, cx, cy + 23, cx, cy + 18, 3, fg);
  thickLine(g, cx - 23, cy, cx - 18, cy, 3, fg);
  thickLine(g, cx, cy, cx, cy - 14, 4, fg);         // hora: arriba
  thickLine(g, cx, cy, cx + 13, cy + 13, 4, fg);    // minutos: abajo a la derecha
  g.fillCircle(cx, cy, 3, fg);
}

static void iconClaude(TFT_eSPI& g, int cx, int cy, uint16_t fg, uint16_t bg) {
  const int w = 64, h = 12, x = cx - w / 2;
  const int y1 = cy - 16, y2 = cy + 4;              // dos barras de 64x12, una sobre otra
  const int inner = w - 8;                          // hueco para el relleno
  thickRoundRect(g, x, y1, w, h, 6, 2, fg, bg);
  thickRoundRect(g, x, y2, w, h, 6, 2, fg, bg);
  g.fillRoundRect(x + 4, y1 + 4, inner / 3,     h - 8, 2, fg);   // ~1/3
  g.fillRoundRect(x + 4, y2 + 4, inner * 2 / 3, h - 8, 2, fg);   // ~2/3
}

static void iconHome(TFT_eSPI& g, int cx, int cy, uint16_t fg, uint16_t bg) {
  thickLine(g, cx - 30, cy - 2, cx, cy - 28, 4, fg);        // tejado en V invertida
  thickLine(g, cx, cy - 28, cx + 30, cy - 2, 4, fg);
  thickLine(g, cx - 21, cy - 9, cx - 21, cy + 27, 4, fg);   // paredes y suelo
  thickLine(g, cx + 21, cy - 9, cx + 21, cy + 27, 4, fg);
  thickLine(g, cx - 21, cy + 27, cx + 21, cy + 27, 4, fg);
  g.fillRoundRect(cx - 6, cy + 8, 12, 19, 2, fg);           // puerta
}

static void iconPicture(TFT_eSPI& g, int cx, int cy, uint16_t fg, uint16_t bg) {
  thickRoundRect(g, cx - 32, cy - 24, 64, 48, 8, 4, fg, bg); // marco 64x48
  g.fillCircle(cx + 14, cy - 8, 5, fg);                      // sol
  thickLine(g, cx - 22, cy + 13, cx - 9, cy - 1, 3, fg);     // montañas
  thickLine(g, cx - 9, cy - 1, cx + 2, cy + 10, 3, fg);
  thickLine(g, cx + 2, cy + 10, cx + 10, cy + 3, 3, fg);
  thickLine(g, cx + 10, cy + 3, cx + 22, cy + 13, 3, fg);
}

static void iconTicker(TFT_eSPI& g, int cx, int cy, uint16_t fg, uint16_t bg) {
  thickLine(g, cx - 28, cy - 28, cx - 28, cy + 26, 4, fg);   // eje en L
  thickLine(g, cx - 28, cy + 26, cx + 30, cy + 26, 4, fg);
  thickLine(g, cx - 18, cy + 12, cx - 4, cy - 2, 4, fg);     // línea que sube, 4 tramos
  thickLine(g, cx - 4, cy - 2, cx + 6, cy + 6, 4, fg);
  thickLine(g, cx + 6, cy + 6, cx + 26, cy - 22, 4, fg);
  g.fillTriangle(cx + 30, cy - 27, cx + 19, cy - 22, cx + 27, cy - 15, fg);   // punta de flecha
}

static void iconChart(TFT_eSPI& g, int cx, int cy, uint16_t fg, uint16_t bg) {
  // Tres velas: mecha de 2 px y cuerpo de 12 px, a distintas alturas
  const int xs[3] = { cx - 22, cx, cx + 22 };
  const int wt[3] = { cy - 18, cy - 30, cy - 8 }, wb[3] = { cy + 22, cy + 6, cy + 30 };
  const int bt[3] = { cy - 8,  cy - 22, cy + 2 }, bb[3] = { cy + 12, cy - 4, cy + 20 };
  for (int i = 0; i < 3; i++) {
    g.fillRect(xs[i] - 1, wt[i], 3, wb[i] - wt[i], fg);
    g.fillRect(xs[i] - 6, bt[i], 12, bb[i] - bt[i], fg);
  }
}

static void iconFocus(TFT_eSPI& g, int cx, int cy, uint16_t fg, uint16_t bg) {
  const int dy = cy + 4;                                     // centro de la esfera
  g.fillCircle(cx, dy, 27, fg);                              // esfera: anillo de 4 px
  g.fillCircle(cx, dy, 23, bg);
  g.fillRoundRect(cx - 7, cy - 32, 14, 6, 2, fg);            // botón de arriba
  thickLine(g, cx, cy - 27, cx, cy - 22, 4, fg);             // y su vástago
  thickLine(g, cx + 20, dy - 20, cx + 25, dy - 25, 4, fg);   // botón lateral (45°)
  thickLine(g, cx, dy - 23, cx, dy - 18, 3, fg);             // marca de las 12
  thickLine(g, cx, dy, cx + 11, dy - 11, 4, fg);             // aguja
  g.fillCircle(cx, dy, 3, fg);
}

// Icono + nombre de una app, centrados en cx. y0 se resta a todas las y (0 en la pantalla,
// MENU_BAND_Y en el sprite de la franja).
static void drawMenuItem(TFT_eSPI& g, AppState app, int cx, int y0, uint16_t fg, uint16_t bg) {
  int cy = MENU_ICON_CY - y0;
  switch (app) {
    case STATE_CLAUDE:        iconClaude(g, cx, cy, fg, bg);  break;
    case STATE_HOMEASSISTANT: iconHome(g, cx, cy, fg, bg);    break;
    case STATE_PICTURE:       iconPicture(g, cx, cy, fg, bg); break;
    case STATE_TICKER:        iconTicker(g, cx, cy, fg, bg);  break;
    case STATE_CHART:         iconChart(g, cx, cy, fg, bg);   break;
    case STATE_FOCUS:         iconFocus(g, cx, cy, fg, bg);   break;
    default:                  iconClock(g, cx, cy, fg, bg);   break;
  }
  const char* label = appLabel(app);
  g.setTextFont(4);
  g.setTextSize(1);
  g.setTextColor(fg, bg);
  g.setCursor(cx - g.textWidth(label) / 2, MENU_LABEL_Y - y0);
  g.print(label);
}

static void drawMenuDots(int count, int sel) {
  tft.fillRect(0, MENU_DOT_Y - MENU_DOT_R - 1, 240, 2 * MENU_DOT_R + 3, TFT_BLACK);
  int startX = (240 - (count - 1) * MENU_DOT_STEP) / 2;
  for (int i = 0; i < count; i++) {
    int x = startX + i * MENU_DOT_STEP;
    if (i == sel) tft.fillCircle(x, MENU_DOT_Y, MENU_DOT_R, menuAmber());
    else          tft.drawCircle(x, MENU_DOT_Y, MENU_DOT_R, menuDotGrey());
  }
}

// ---- Slide entre opciones: máquina de estados avanzada desde loop() (menuSlideTick), sin
// delay(). La franja se dibuja en un sprite de 1 bit (240x120 = 3.600 bytes) que solo existe
// mientras dura el slide; si no se puede reservar, el cambio es sin animación. ----
static bool          ms_active = false;
static unsigned long ms_start  = 0;
static AppState      ms_from   = STATE_SCREENSAVER;
static AppState      ms_to     = STATE_SCREENSAVER;
static TFT_eSprite*  ms_spr    = nullptr;

static void menuSlideFree() {
  if (ms_spr) { ms_spr->deleteSprite(); delete ms_spr; ms_spr = nullptr; }
  ms_active = false;
}

// Un fotograma: sale `ms_from` por la izquierda y entra `ms_to` por la derecha (off 0..240)
static void menuSlideFrame(int off) {
  ms_spr->fillSprite(0);
  if (off < 240) drawMenuItem(*ms_spr, ms_from, 120 - off,       MENU_BAND_Y, 1, 0);
  if (off > 0)   drawMenuItem(*ms_spr, ms_to,   120 + 240 - off, MENU_BAND_Y, 1, 0);
  ms_spr->pushSprite(0, MENU_BAND_Y);
}

// Llamar en cada vuelta de loop(): avanza el slide; fuera del menú lo corta
void menuSlideTick() {
  if (!ms_active) return;
  if (currentState != STATE_MENU) { menuSlideFree(); return; }
  TraceScope tr(TR_DRAW_MENU);
  unsigned long t = millis() - ms_start;
  if (t >= MENU_SLIDE_MS) { menuSlideFrame(240); menuSlideFree(); return; }
  float p = (float)t / (float)MENU_SLIDE_MS;
  float e = 1.0f - (1.0f - p) * (1.0f - p) * (1.0f - p);   // sale rápido y frena al final
  menuSlideFrame((int)(240.0f * e));
}

// Toque corto en el menú: siguiente app activa, con slide. Un toque durante un slide lo
// termina al instante (pinta el destino) y empieza el siguiente.
void menuNext() {
  TraceScope tr(TR_DRAW_MENU);
  AppState apps[APP_COUNT];
  int count = menuApps(apps);
  if (menuIndex < 0 || menuIndex >= count) menuIndex = 0;
  if (ms_active) { menuSlideFrame(240); menuSlideFree(); }
  AppState from = apps[menuIndex];
  menuIndex = (menuIndex + 1) % count;
  drawMenuDots(count, menuIndex);
  if (count < 2) return;
  ms_spr = new TFT_eSprite(&tft);
  ms_spr->setColorDepth(1);
  if (!ms_spr->createSprite(240, MENU_BAND_H)) {           // sin memoria: sin animación
    delete ms_spr; ms_spr = nullptr;
    tft.fillRect(0, MENU_BAND_Y, 240, MENU_BAND_H, TFT_BLACK);
    drawMenuItem(tft, apps[menuIndex], 120, 0, menuAmber(), TFT_BLACK);
    return;
  }
  ms_spr->setBitmapColor(menuAmber(), TFT_BLACK);          // 1 = ámbar, 0 = negro
  ms_spr->setTextWrap(false);
  ms_from   = from;
  ms_to     = apps[menuIndex];
  ms_start  = millis();
  ms_active = true;
  menuSlideFrame(0);
}

void drawMenu() {
  TraceScope tr(TR_DRAW_MENU);
  menuSlideFree();                                         // cualquier slide en curso termina
  tft.fillScreen(TFT_BLACK);
  tft.setTextSize(1);

  // Solo las apps activas (Clock siempre), en el orden de menuApps()
  AppState apps[APP_COUNT];
  int count = menuApps(apps);
  if (menuIndex < 0 || menuIndex >= count) menuIndex = 0;

  drawMenuItem(tft, apps[menuIndex], 120, 0, menuAmber(), TFT_BLACK);
  drawMenuDots(count, menuIndex);

  // Instrucciones
  tft.setTextFont(2);
  tft.setTextColor(menuHintGrey(), TFT_BLACK);
  const char* hint = uiTxt("Short: next  Long: select", "Corto: siguiente  Largo: elegir");   // 147 / 193 px
  int hw = tft.textWidth(hint);
  tft.setCursor((240 - hw) / 2, MENU_HINT_Y);
  tft.print(hint);

  updShown = -1;                                           // indicador de actualización (arriba)
  updIndicatorTick();
}

void drawHomeAssistant() {
  TraceScope tr(TR_DRAW_HA);
  tft.setTextSize(1);
  ha_drawn_ok = false;

  const char* path = haCurPath();
  if (!ha_image_ready || !path || !SPIFFS.exists(path)) {
    // Sin imagen: mostrar placeholder
    tft.fillScreen(TFT_BLACK);
    tft.setTextFont(4);
    tft.setTextColor(tft.color565(255, 176, 0), TFT_BLACK);
    int tw = tft.textWidth("Home Assistant");
    tft.setCursor((240 - tw) / 2, 90);
    tft.print("Home Assistant");

    tft.setTextFont(2);
    tft.setTextColor(TFT_DARKGREY, TFT_BLACK);
    int w = tft.textWidth("Waiting for image...");
    tft.setCursor((240 - w) / 2, 130);
    tft.print("Waiting for image...");
    return;
  }

  TJpgDec.setSwapBytes(true);
  TJpgDec.setJpgScale(1);
  TJpgDec.setCallback(tft_output);
  // Una imagen de 240x240 (o mayor) cubre toda la pantalla: sin borrar antes, sin parpadeo
  // negro. Más pequeña o sin poder leer el tamaño: se borra para no dejar restos.
  uint16_t w = 0, h = 0;
  if (TJpgDec.getFsJpgSize(&w, &h, path) != JDR_OK || w < 240 || h < 240) tft.fillScreen(TFT_BLACK);
  JRESULT jr = TJpgDec.drawFsJpg(0, 0, path);
  if (jr == JDR_OK && ha_file_crc_ok) { ha_drawn_crc = ha_file_crc; ha_drawn_bytes = ha_file_bytes; ha_drawn_ok = true; }
}

// ============================================================
// Picture — pase de imágenes de /pic/NN.jpg
// ============================================================
// pic_cur solo vive en RAM: al volver a Picture se ve la última imagen vista; tras reiniciar,
// la primera. No se guarda en flash en cada cambio.
static int           pic_cur       = -1;   // imagen en pantalla (-1 = ninguna)
static unsigned long pic_shown_ms  = 0;    // millis() del último cambio de imagen

// Siguiente imagen existente después de `from` (en círculo); -1 si no hay ninguna
static int picNext(int from) {
  for (int k = 1; k <= PIC_MAX; k++) {
    int n = ((from < 0 ? PIC_MAX - 1 : from) + k) % PIC_MAX;
    if (pic_mask & (1UL << n)) return n;
  }
  return -1;
}

static void drawPicturePlaceholder() {
  tft.fillScreen(TFT_BLACK);
  tft.setTextSize(1);
  tft.setTextFont(4);
  tft.setTextColor(tft.color565(255, 176, 0), TFT_BLACK);
  int tw = tft.textWidth("Picture");
  tft.setCursor((240 - tw) / 2, 90);
  tft.print("Picture");
  tft.setTextFont(2);
  tft.setTextColor(TFT_DARKGREY, TFT_BLACK);
  const char* l1 = "No images.";
  const char* l2 = "Upload some in the portal.";
  tft.setCursor((240 - tft.textWidth(l1)) / 2, 130); tft.print(l1);
  tft.setCursor((240 - tft.textWidth(l2)) / 2, 150); tft.print(l2);
}

// Dibuja la imagen pic_cur (o la primera si no es válida). Las imágenes del portal son
// 240x240 y tapan la anterior sin borrar la pantalla (sin parpadeo); otro tamaño se centra
// sobre negro.
static void drawPictureImage() {
  TraceScope tr(TR_DRAW_PICTURE);
  if (pic_cur < 0 || !(pic_mask & (1UL << pic_cur))) pic_cur = picNext(-1);
  pic_shown_ms = millis();
  if (pic_cur < 0) { drawPicturePlaceholder(); return; }
  char path[16];
  picPath(pic_cur, path, sizeof(path));
  TJpgDec.setSwapBytes(true);
  TJpgDec.setJpgScale(1);
  TJpgDec.setCallback(tft_output);
  uint16_t w = 0, h = 0;
  TJpgDec.getFsJpgSize(&w, &h, path);
  int x = 0, y = 0;
  if (w != 240 || h != 240) {
    tft.fillScreen(TFT_BLACK);
    x = (240 - (int)w) / 2;
    y = (240 - (int)h) / 2;
  }
  TJpgDec.drawFsJpg(x, y, path);
}

// ------------------------------------------------------------
// Fundido entre imágenes: máquina de estados avanzada desde loop() (picFadeTick), sin
// delay(), para que el táctil siga leyendo. Escala del backlight de la SmallTV: 255 = apagado
// (blWrite la invierte en una placa con el backlight normal),
// `brightness` = el brillo elegido por el usuario, que es SIEMPRE el valor final.
// ------------------------------------------------------------
static const unsigned long PIC_FADE_MS = 150;   // cada tramo (bajar / subir)
enum PicFade : uint8_t { PF_IDLE, PF_OUT, PF_IN };
static PicFade       pf_state = PF_IDLE;
static unsigned long pf_start = 0;
static int           pf_from  = 0;     // duty al empezar el tramo
static int           pf_duty  = 0;     // último duty escrito
static int           pf_next  = -1;    // imagen que se pinta al terminar de bajar

static void pfWrite(int d) {
  pf_duty = constrain(d, 0, 255);
  blWrite(pf_duty);
}

// Corta el fundido y deja el brillo del usuario (salir de Picture, cambio sin fundido...)
void picFadeAbort() {
  if (pf_state == PF_IDLE) return;
  pf_state = PF_IDLE;
  pf_next  = -1;
  blWrite(brightness);
  pf_duty = brightness;
}

static void pfStartIn() {               // desde el duty actual hasta `brightness`
  pf_from  = pf_duty;
  pf_start = millis();
  pf_state = PF_IN;
}

static void pfStartOut(int next) {      // hasta apagado; luego pinta `next`
  pf_next = next;
  if (pf_state == PF_OUT) return;       // ya bajando: solo cambia la imagen de destino
  pf_from  = (pf_state == PF_IN) ? pf_duty : brightness;
  pf_start = millis();
  pf_state = PF_OUT;
}

// Pinta pic_cur con la pantalla apagada y la enciende con fundido (o de golpe sin él)
static void picShowDark() {
  if (pic_transition) {
    pfWrite(255);
    drawPictureImage();
    pfStartIn();
  } else {
    picFadeAbort();
    drawPictureImage();
  }
}

// Llamar en cada vuelta de loop(): avanza el fundido; fuera de Picture lo corta
void picFadeTick() {
  if (pf_state == PF_IDLE) return;
  if (currentState != STATE_PICTURE) { picFadeAbort(); return; }
  unsigned long t = millis() - pf_start;
  if (pf_state == PF_OUT) {
    if (t < PIC_FADE_MS) { pfWrite(pf_from + (long)(255 - pf_from) * (long)t / (long)PIC_FADE_MS); return; }
    pfWrite(255);
    pic_cur = pf_next;                  // -1 (borrada) -> drawPictureImage elige la primera
    pf_next = -1;
    drawPictureImage();                 // con la pantalla apagada
    pfStartIn();
    return;
  }
  if (t < PIC_FADE_MS) { pfWrite(pf_from + (long)(brightness - pf_from) * (long)t / (long)PIC_FADE_MS); return; }
  pfWrite(brightness);
  pf_state = PF_IDLE;
}

// Al ENTRAR en Picture: la primera imagen solo tiene fundido de entrada
void drawPicture() {
  TraceScope tr(TR_DRAW_PICTURE);
  tft.setTextSize(1);
  picFadeAbort();
  if (pic_mask == 0) { pic_cur = -1; pic_shown_ms = millis(); drawPicturePlaceholder(); return; }
  if (pic_transition) pfWrite(255);
  tft.fillScreen(TFT_BLACK);
  picShowDark();
}

// Siguiente imagen (toque corto o pase automático); con una sola imagen no repinta
void picAdvance() {
  int base = (pf_state == PF_OUT && pf_next >= 0) ? pf_next : pic_cur;
  int n = picNext(base);
  pic_shown_ms = millis();                 // el intervalo vuelve a empezar
  if (n < 0 || n == base) return;
  if (pic_transition) {
    pfStartOut(n);
  } else {
    picFadeAbort();
    pic_cur = n;
    drawPictureImage();
  }
}

// Llamar desde loop() en STATE_PICTURE: pase automático cada pic_interval segundos.
// Con Auto display apagado no avanza: solo el toque corto cambia de imagen.
void picTick() {
  if (!pic_auto || picCount() < 2) return;
  if (millis() - pic_shown_ms >= (unsigned long)pic_interval * 1000UL) picAdvance();
}

// ============================================================
// goToState — cambia de pantalla y la dibuja. Es la única entrada a Home Assistant, así
// que ha_prev_state siempre es la pantalla REAL desde la que se entró (toque, portal...).
// reason queda en /api/status (last_transition): touch, portal, ha_timeout, auto_switch,
// screensaver, open_app, alert, alert_end, boot u other. Solo se registran cambios reales de pantalla (y el
// arranque); redibujar la misma pantalla no cuenta.
// Al salir de Home Assistant (toque, auto-switch, portal...) el aviso en curso termina: su
// timeout no puede quedar pendiente para la próxima vez que se entre en HA.
// ============================================================
void fetchWeather();   // LatiddoPulse.ino
void drawTicker();     // ticker.h
void drawChart();      // chart.h
void focusEnter();     // focus.h: entra en Focus y dibuja la fase actual
void focusReset();     // focus.h: termina la sesión de Focus
AppState ccOverlayEnter(AppState s, AppState from);   // cc_status.h: destino real al entrar en el aviso
void ccOverlayDraw();                               // cc_status.h
void ccOverlayLeft(AppState to);                    // cc_status.h: se salió del aviso / Done
void nightEnter();                                  // night.h: pinta el Pulse dormido (brillo de noche)
void nightLeave();                                  // night.h: sale de la pantalla de noche

void goToState(AppState s, const char* reason = "other") {
  AppState from = currentState;
  ha_drawn_ok = false;                           // otra pantalla (o HA de nuevo): se redibuja
  picFadeAbort();                                // el brillo vuelve al del usuario
  if (s == STATE_CLAUDECODE) s = ccOverlayEnter(s, from);   // aviso ya no necesario: vuelve al origen
  if (!appEnabled(s)) s = STATE_SCREENSAVER;     // app apagada: Clock
  if (from == STATE_CLAUDECODE && s != STATE_CLAUDECODE) ccOverlayLeft(s);
  if (from == STATE_NIGHT && s != STATE_NIGHT) nightLeave();
  // Focus: la sesión sigue si se va a Home Assistant (aviso; al acabar se vuelve a Focus) y
  // termina con cualquier otra pantalla
  if (s != STATE_FOCUS && s != STATE_HOMEASSISTANT) focusReset();
  if (currentState == STATE_HOMEASSISTANT && s != STATE_HOMEASSISTANT) {
    ha_timeout = 0;
    ha_alert_from_ha = false;
    alert_armed = false;                         // salir de HA termina también el aviso de /alert
    alert_shown = false;
    alert_switch = false;                        // y descarta el salto a Claude anotado
  }
  // Volver a HA desde el aviso de Claude Code no cambia la pantalla desde la que se entró en HA
  if (s == STATE_HOMEASSISTANT && currentState != STATE_HOMEASSISTANT && currentState != STATE_CLAUDECODE) {
    ha_prev_state = currentState;
    ha_alert_from_ha = false;                    // se entra en HA desde otra pantalla
  }
  currentState = s;
  cc_dot_x = -1;                                 // el indicador de Claude Code se vuelve a situar al dibujar
  if (from != s || !lt_valid) {
    lt_valid = true; lt_from = from; lt_to = s; lt_reason = reason; lt_ms = millis();
  }
  switch (s) {
    case STATE_CLAUDE:        drawScreen();        break;
    case STATE_HOMEASSISTANT: drawHomeAssistant(); break;
    case STATE_PICTURE:       drawPicture();       break;
    case STATE_TICKER:        drawTicker();        break;
    case STATE_CHART:         drawChart();         break;
    case STATE_FOCUS:         focusEnter();        break;
    case STATE_MENU:          drawMenu();          break;
    case STATE_CLAUDECODE:    ccOverlayDraw();     break;
    case STATE_NIGHT:         nightEnter();        break;
    // Al volver del aviso de Claude Code no se descarga el tiempo (se actualiza cada 10 min)
    default:                  if (from != STATE_CLAUDECODE) fetchWeather(); drawScreensaver(); break;
  }
  // Al salir del modo noche, el brillo normal DESPUÉS de dibujar la pantalla nueva (sin ver la
  // de noche a pleno brillo). Picture con fundido ya lo sube él (picFadeTick).
  if (from == STATE_NIGHT && s != STATE_NIGHT && pf_state == PF_IDLE) blWrite(brightness);
}

// ============================================================
// Picture — avisos de la biblioteca (portal.h)
// ============================================================
// Imagen borrada: si era la de la pantalla, pasa a la siguiente; sin imágenes, a Clock
void picDeleted(int n) {
  if (currentState != STATE_PICTURE) return;
  if (pic_mask == 0) { goToState(STATE_SCREENSAVER, "portal"); return; }
  if (pf_state == PF_OUT && pf_next == n) pf_next = picNext(n);   // la de destino ya no existe
  if (n == pic_cur) {
    int next = picNext(n);
    if (pic_transition) pfStartOut(next);
    else { pic_cur = next; drawPictureImage(); }
  }
}

// Imagen nueva: si la pantalla estaba vacía, se muestra
void picAdded(int n) {
  if (currentState == STATE_PICTURE && pic_cur < 0) {
    pic_cur = n;
    if (pic_transition) pfWrite(255);
    tft.fillScreen(TFT_BLACK);
    picShowDark();
  }
}

void picIntervalChanged() { pic_shown_ms = millis(); }
