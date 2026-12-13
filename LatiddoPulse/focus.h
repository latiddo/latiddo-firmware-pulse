// SPDX-License-Identifier: PolyForm-Noncommercial-1.0.0
// Copyright (c) 2026 Latiddo (hola@latiddo.com)
#pragma once
// ============================================================
// Focus (concentración): elegir tiempo -> cuenta atrás con anillo -> "Done!" y descanso.
//  - Elegir: corto = siguiente tiempo (al final, "Exit"); largo = empezar (o volver al menú).
//  - En marcha: corto = pausa / sigue; largo = parar y volver a elegir.
//  - Fin: corazón con guiño, "Done!" y el descanso en cuenta atrás; largo = saltarlo.
// La cuenta atrás se basa en millis() y focusTick() corre en cada vuelta de loop() aunque
// Focus no esté en pantalla: un aviso de Home Assistant se muestra y, al volver, sigue.
// Todo se repinta por zonas (texto con fondo y relleno, arco por tramos): sin parpadeo.
// ============================================================
#include <TFT_eSPI.h>
#include "logo_heart.h"
extern TFT_eSPI tft;

static const int FX_RING_R = 116, FX_RING_IR = 104;   // anillo: 12 px, centrado en 120,120
static const unsigned long FX_DONE_MS = 5000;         // "Done!" sin descanso (focus_break = 0)

static uint8_t       fx_opts[FOCUS_MAX_TIMES + 1];    // tiempos a elegir: focus_def + focus_times, sin repetir
static int           fx_nopts    = 0;
static int           fx_sel      = 0;                 // fx_sel == fx_nopts -> "Exit"
static uint32_t      fx_total_ms = 0;                 // duración de la fase en curso
static uint32_t      fx_left_ms  = 0;                 // lo que quedaba en fx_mark
static unsigned long fx_mark     = 0;                 // millis() al empezar o seguir
static bool          fx_has_break = false;            // la fase FX_BREAK tiene descanso (o solo "Done!")
static long          fx_shown_s   = -1;               // segundos dibujados (-1 = repintar)
static int           fx_shown_deg = -1;               // grados de anillo ya vacíos (-1 = repintar)

static uint16_t fxAmber()  { return tft.color565(255, 176, 0); }    // #FFB000
static uint16_t fxAmberD() { return tft.color565(138, 95, 0); }     // en pausa
static uint16_t fxTrack()  { return tft.color565(0x2a, 0x24, 0x18); }  // #2a2418
static uint16_t fxGrey()   { return tft.color565(175, 185, 195); }

static uint32_t fxLeftMs() {
  if (fx_phase == FX_RUN || fx_phase == FX_BREAK) {
    unsigned long el = millis() - fx_mark;
    return el >= fx_left_ms ? 0 : fx_left_ms - el;
  }
  if (fx_phase == FX_PAUSE) return fx_left_ms;
  return 0;
}

// /api/status
long focusRemainingS() { return (long)((fxLeftMs() + 999UL) / 1000UL); }
const char* focusStateName() {
  switch (fx_phase) {
    case FX_CHOOSE: return currentState == STATE_FOCUS ? "choose" : "idle";
    case FX_RUN:    return "running";
    case FX_PAUSE:  return "paused";
    case FX_BREAK:  return "break";
    default:        return "idle";
  }
}

// Lista de elegir: el tiempo inicial y los de la lista, ordenados y sin repetir
static void fxBuildOpts() {
  fx_nopts = 0;
  uint8_t all[FOCUS_MAX_TIMES + 1];
  int n = 0;
  all[n++] = focus_def;
  for (int i = 0; i < focus_ntimes; i++) all[n++] = focus_times[i];
  for (int i = 0; i < n; i++) {
    bool dup = false;
    for (int j = 0; j < fx_nopts; j++) if (fx_opts[j] == all[i]) dup = true;
    if (!dup) fx_opts[fx_nopts++] = all[i];
  }
  for (int i = 1; i < fx_nopts; i++) {                  // inserción: como mucho 7
    uint8_t v = fx_opts[i];
    int j = i - 1;
    while (j >= 0 && fx_opts[j] > v) { fx_opts[j + 1] = fx_opts[j]; j--; }
    fx_opts[j + 1] = v;
  }
  fx_sel = 0;
  for (int i = 0; i < fx_nopts; i++) if (fx_opts[i] == focus_def) fx_sel = i;
}

static void fxFmt(long s, char* out, size_t n) {
  long m = s / 60;
  if (m >= 100) snprintf(out, n, "%ld:%02ld", m, s % 60);
  else          snprintf(out, n, "%02ld:%02ld", m, s % 60);
}

// Texto centrado con fondo y relleno a lo ancho: sustituye al anterior sin borrar
static void fxText(const char* s, int font, int y, uint16_t col, int padW) {
  tft.setTextFont(font);
  tft.setTextSize(1);
  tft.setTextDatum(MC_DATUM);
  tft.setTextColor(col, TFT_BLACK);
  tft.setTextPadding(padW);
  tft.drawString(s, 120, y);
  tft.setTextPadding(0);
  tft.setTextDatum(TL_DATUM);
}

// ---------------- Elegir ----------------
static const int FXC_VAL_Y = 106, FXC_HINT1_Y = 180, FXC_HINT2_Y = 202;

static void fxDrawChooseValue() {
  if (fx_sel >= fx_nopts) {
    // "Exit" (Font 4, 26 px) en lugar del tiempo (Font 7, 48 px): se borran las franjas que
    // el texto más bajo no tapa
    tft.fillRect(0, FXC_VAL_Y - 25, 240, 12, TFT_BLACK);
    tft.fillRect(0, FXC_VAL_Y + 13, 240, 12, TFT_BLACK);
    fxText("Exit", 4, FXC_VAL_Y, TFT_WHITE, 236);
    fxText("Short: next time", 2, FXC_HINT1_Y, fxGrey(), 236);
    fxText("Long: back to menu", 2, FXC_HINT2_Y, fxGrey(), 236);
    return;
  }
  char buf[12];
  fxFmt((long)fx_opts[fx_sel] * 60, buf, sizeof(buf));
  fxText(buf, 7, FXC_VAL_Y, TFT_WHITE, 236);
  fxText("Short: next time", 2, FXC_HINT1_Y, fxGrey(), 236);
  fxText("Long: start", 2, FXC_HINT2_Y, fxGrey(), 236);
}

static void fxDrawChoose() {
  tft.fillScreen(TFT_BLACK);
  fxText("FOCUS", 4, 34, fxAmber(), 0);
  fxDrawChooseValue();
}

// ---------------- En marcha ----------------
static const int FXR_TIME_Y = 110, FXR_LABEL_Y = 158;

// Anillo: lo que queda en ámbar, desde las 12 en el sentido del reloj; lo ya pasado en la
// pista oscura. drawArc: 0 grados = las 6, sentido horario, así que las 12 = 180.
static void fxArc(int from, int to, uint16_t col) {        // grados transcurridos from..to
  if (to <= from) return;
  if (to - from >= 360) { tft.drawArc(120, 120, FX_RING_R, FX_RING_IR, 0, 360, col, TFT_BLACK, true); return; }
  tft.drawArc(120, 120, FX_RING_R, FX_RING_IR, (180 + from) % 360, (180 + to) % 360, col, TFT_BLACK, true);
}

static int fxElapsedDeg() {
  if (fx_total_ms == 0) return 360;
  uint32_t left = fxLeftMs();
  return (int)(((uint64_t)(fx_total_ms - left) * 360ULL) / fx_total_ms);
}

static void fxDrawRunLabel() {
  if (fx_phase == FX_PAUSE) fxText("Paused", 4, FXR_LABEL_Y, fxGrey(), 150);
  else                      fxText("FOCUS", 4, FXR_LABEL_Y, fxAmber(), 150);
}

// Repinta el anillo entero (al entrar y al pausar / seguir: cambia el tono del ámbar)
static void fxDrawRing() {
  int e = fxElapsedDeg();
  fxArc(0, e, fxTrack());
  fxArc(e, 360, fx_phase == FX_PAUSE ? fxAmberD() : fxAmber());
  fx_shown_deg = e;
}

static void fxDrawRunTime(long s) {
  char buf[12];
  fxFmt(s, buf, sizeof(buf));
  fxText(buf, 7, FXR_TIME_Y, TFT_WHITE, 190);
  fx_shown_s = s;
}

static void fxDrawRun() {
  tft.fillScreen(TFT_BLACK);
  fxDrawRing();
  fxDrawRunTime(focusRemainingS());
  fxDrawRunLabel();
}

// ---------------- Fin y descanso ----------------
static const int FXB_HEART_Y = 12, FXB_DONE_Y = 96, FXB_LABEL_Y = 128, FXB_TIME_Y = 164, FXB_HINT_Y = 214;

static void fxDrawBreakTime(long s) {
  char buf[12];
  fxFmt(s, buf, sizeof(buf));
  fxText(buf, 7, FXB_TIME_Y, TFT_WHITE, 200);
  fx_shown_s = s;
}

static void fxDrawBreak() {
  tft.fillScreen(TFT_BLACK);
  tft.pushImage((240 - HEART_WINK_W) / 2, FXB_HEART_Y, HEART_WINK_W, HEART_WINK_H, HEART_WINK, false, HEART_PAL);
  fxText(uiTxt("Done!", "Listo"), 4, FXB_DONE_Y, fxAmber(), 0);   // sin "¡": la fuente no lo tiene
  if (fx_has_break) {
    fxText("Break", 2, FXB_LABEL_Y, fxGrey(), 0);
    fxDrawBreakTime(focusRemainingS());
    fxText("Long: skip break", 2, FXB_HINT_Y, fxGrey(), 0);
  } else {
    fx_shown_s = focusRemainingS();
    fxText("Long: continue", 2, FXB_HINT_Y, fxGrey(), 0);
  }
}

// ---------------- Fases ----------------
// Dibuja la fase actual entera (al entrar en Focus o al cambiar de fase con Focus en pantalla)
static void fxDraw() {
  fx_shown_s = -1;
  fx_shown_deg = -1;
  switch (fx_phase) {
    case FX_RUN:
    case FX_PAUSE: fxDrawRun();    break;
    case FX_BREAK: fxDrawBreak();  break;
    default:       fxDrawChoose(); break;
  }
}

static void fxToChoose() {
  // Tras una sesión queda elegido el mismo tiempo; al entrar, el tiempo inicial
  int keep = (fx_phase != FX_IDLE && fx_sel < fx_nopts) ? fx_opts[fx_sel] : -1;
  fxBuildOpts();
  for (int i = 0; i < fx_nopts; i++) if (fx_opts[i] == keep) fx_sel = i;
  fx_phase = FX_CHOOSE;
}

static void fxStart(FocusPhase ph, uint32_t ms) {
  fx_phase    = ph;
  fx_total_ms = ms;
  fx_left_ms  = ms;
  fx_mark     = millis();
}

// goToState(STATE_FOCUS): sin sesión, a elegir (con el tiempo inicial); con sesión, la sigue
void focusEnter() {
  if (fx_phase == FX_IDLE) fxToChoose();
  fxDraw();
}

// goToState() a cualquier pantalla que no sea Focus ni Home Assistant, o Focus apagada
void focusReset() { fx_phase = FX_IDLE; }

// Ajustes nuevos desde el portal: si se está eligiendo, la lista se rehace
void focusSettingsChanged() {
  if (fx_phase != FX_CHOOSE) return;
  fxBuildOpts();
  if (currentState == STATE_FOCUS) fxDraw();
}

void focusShortPress() {
  switch (fx_phase) {
    case FX_CHOOSE:
      fx_sel = (fx_sel + 1) % (fx_nopts + 1);
      fxDrawChooseValue();
      break;
    case FX_RUN:
      fx_left_ms = fxLeftMs();
      fx_phase   = FX_PAUSE;
      fxDrawRing();
      fxDrawRunLabel();
      break;
    case FX_PAUSE:
      fx_mark  = millis();
      fx_phase = FX_RUN;
      fxDrawRing();
      fxDrawRunLabel();
      break;
    default: break;                                    // en el descanso, nada
  }
}

void focusLongPress() {
  switch (fx_phase) {
    case FX_CHOOSE:
      if (fx_sel >= fx_nopts) { goToState(STATE_MENU, "touch"); return; }   // "Exit"
      fxStart(FX_RUN, (uint32_t)fx_opts[fx_sel] * 60000UL);
      fxDraw();
      break;
    case FX_RUN:
    case FX_PAUSE:
    case FX_BREAK:
      fxToChoose();
      fxDraw();
      break;
    default:
      goToState(STATE_MENU, "touch");
      break;
  }
}

// Llamar en cada vuelta de loop(): fin de fase y repintado por zonas si Focus está en pantalla
void focusTick() {
  if (fx_phase == FX_IDLE) return;
  if (!app_focus_on) { focusReset(); return; }
  bool onScreen = (currentState == STATE_FOCUS);

  if (fx_phase == FX_RUN && fxLeftMs() == 0) {
    fx_has_break = focus_break > 0;
    fxStart(FX_BREAK, fx_has_break ? (uint32_t)focus_break * 60000UL : FX_DONE_MS);
    if (onScreen) fxDraw();
    return;
  }
  if (fx_phase == FX_BREAK && fxLeftMs() == 0) {
    if (onScreen) { fxToChoose(); fxDraw(); }
    else          focusReset();                        // fuera de Focus: no hay nada que elegir
    return;
  }
  if (!onScreen) return;

  if (fx_phase == FX_RUN) {
    TraceScope tr(TR_DRAW_FOCUS);
    int e = fxElapsedDeg();
    if (fx_shown_deg >= 0 && e > fx_shown_deg) {       // solo el tramo nuevo, en la pista
      fxArc(fx_shown_deg, e, fxTrack());
      fx_shown_deg = e;
    }
    long s = focusRemainingS();
    if (s != fx_shown_s) fxDrawRunTime(s);
  } else if (fx_phase == FX_BREAK && fx_has_break) {
    long s = focusRemainingS();
    if (s != fx_shown_s) { TraceScope tr(TR_DRAW_FOCUS); fxDrawBreakTime(s); }
  }
}

// /api/status: estado, segundos que quedan y ajustes
void focusStatusJson(String& json) {
  json += "\"app_focus_on\":"      + String(app_focus_on ? "true" : "false") + ",";
  json += "\"focus_state\":\""     + String(focusStateName()) + "\",";
  json += "\"focus_remaining_s\":" + String(focusRemainingS()) + ",";
  json += "\"focus_default\":"     + String(focus_def) + ",";
  json += "\"focus_times\":[";
  for (int i = 0; i < focus_ntimes; i++) {
    if (i) json += ",";
    json += String(focus_times[i]);
  }
  json += "],";
  json += "\"focus_break\":"       + String(focus_break) + ",";
}
