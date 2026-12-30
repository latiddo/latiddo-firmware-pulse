// SPDX-License-Identifier: PolyForm-Noncommercial-1.0.0
// Copyright (c) 2026 Latiddo (hola@latiddo.com)
#pragma once
#include <WiFi.h>
#include <WebServer.h>
#include <ArduinoJson.h>
#include <Update.h>
#include <HTTPClient.h>
#include <SPIFFS.h>
#include <esp_system.h>
#include <esp_ota_ops.h>
#include <esp_app_format.h>
#include <esp_rom_crc.h>
#include <uri/UriBraces.h>
extern WebServer server;
extern bool geocodeCity(const char* city, float &lat, float &lon, char* cc);
extern void drawHomeAssistant();
extern void fetchWeather();
// Picture (pantalla en screen.h): avisos de la biblioteca
void picDeleted(int n);
void picAdded(int n);
void picIntervalChanged();

// Codifica texto para URL: A-Z a-z 0-9 - _ . ~ tal cual, el resto de bytes como %XX
// (incluye espacio y los bytes UTF-8 de tildes y eñes)
String urlEncode(const char* s) {
  static const char hex[] = "0123456789ABCDEF";
  String out;
  for (const unsigned char* p = (const unsigned char*)s; *p; p++) {
    unsigned char c = *p;
    if ((c >= 'A' && c <= 'Z') || (c >= 'a' && c <= 'z') || (c >= '0' && c <= '9') ||
        c == '-' || c == '_' || c == '.' || c == '~') {
      out += (char)c;
    } else {
      out += '%';
      out += hex[c >> 4];
      out += hex[c & 0x0F];
    }
  }
  return out;
}

const char index_html[] PROGMEM = R"rawliteral(
<!DOCTYPE html>
<html lang="en">
<head>
<meta charset="UTF-8">
<meta name="viewport" content="width=device-width,initial-scale=1">
<meta name="theme-color" content="#0a0806">
<link rel="icon" type="image/svg+xml" href="data:image/svg+xml;base64,PHN2ZyB4bWxucz0iaHR0cDovL3d3dy53My5vcmcvMjAwMC9zdmciIHZpZXdCb3g9IjIyIC0xIDExNiAxMTYiPjxwYXRoIGQ9Ik04MCAxMDAgQzI2IDY2IDE4IDM4IDM4IDIwIEM1NCA4IDcyIDE0IDgwIDMwIEM4OCAxNCAxMDYgOCAxMjIgMjAgQzE0MiAzOCAxMzQgNjYgODAgMTAwIFoiIGZpbGw9IiMwYzBlMWEiIHN0cm9rZT0iI0U2OTUwMCIgc3Ryb2tlLXdpZHRoPSIxMCIgc3Ryb2tlLWxpbmVqb2luPSJyb3VuZCIvPjxyZWN0IHg9IjU1IiB5PSIzMSIgd2lkdGg9IjE2IiBoZWlnaHQ9IjI4IiByeD0iOCIgZmlsbD0iIzdkZjBmZiIvPjxyZWN0IHg9Ijg5IiB5PSIzMSIgd2lkdGg9IjE2IiBoZWlnaHQ9IjI4IiByeD0iOCIgZmlsbD0iIzdkZjBmZiIvPjwvc3ZnPg==">
<title>Latiddo</title>
<script>
// Idioma antes de pintar: si va a ser español, la página espera oculta a que se traduzca (sin
// ver antes el inglés). PULSE_LANG lo añade el Pulse al servir la página ("" = automático).
(function () {
  var l = typeof PULSE_LANG === 'string' ? PULSE_LANG : '';
  if (!l) l = /^es/i.test((navigator.languages && navigator.languages[0]) || navigator.language || '') ? 'es' : 'en';
  if (l === 'es') {
    document.documentElement.setAttribute('data-i18n-wait', '');
    setTimeout(function () { document.documentElement.removeAttribute('data-i18n-wait'); }, 2500);   // por si algo falla
  }
})();
</script>
<style>
:root{
  --bg:#0a0806;--panel:#120e0a;--panel2:#18120c;--line:rgba(255,176,0,.55);--line2:#FFB000;
  --text:#f6efe4;--muted:#b0a38f;--muted2:#7d715f;--accent:#FFB000;--accent2:#E69500;
  --shadow:0 18px 46px rgba(0,0,0,.42);--radius:22px;
}
*{box-sizing:border-box}
html,body{height:100%;margin:0}
body{
  background:radial-gradient(circle at top,#2a1c0a 0,rgba(24,18,12,.92) 18%,rgba(10,8,6,.98) 45%,#060504 100%),
  linear-gradient(180deg,#0c0906 0,#080604 100%);
  color:var(--text);font:14px/1.45 ui-sans-serif,system-ui,-apple-system,sans-serif;
  -webkit-font-smoothing:antialiased;
}
button,input,select{font:inherit}
.topbar{position:sticky;top:0;z-index:10;background:rgba(10,8,6,.76);backdrop-filter:blur(14px);border-bottom:1px solid rgba(255,176,0,.3)}
/* Barra: marca a la izquierda; pestañas principales e idioma a la derecha.
   En pantallas estrechas las pestañas bajan a una segunda fila a todo el ancho (ver @media 480px). */
.topbar-inner{width:min(96%,900px);margin:0 auto;display:flex;flex-wrap:wrap;align-items:center;gap:10px 16px;padding:16px 0}
.brand{display:flex;align-items:center;gap:10px;font-weight:760;letter-spacing:-.02em;color:inherit;text-decoration:none;flex:none}
.brand .prodName{transition:color .2s}
.brand:hover .prodName{color:var(--accent)}
.brand:focus-visible{outline:2px solid var(--accent);outline-offset:4px;border-radius:6px}
/* Logo de Latiddo (mismo dibujo que favicon.svg): late suave cada 2 s */
.logo{display:block;flex:none;width:24px;height:auto;transform-origin:50% 55%;animation:beat 2s ease-in-out infinite}
@keyframes beat{0%,30%,100%{transform:scale(1)}15%{transform:scale(1.08)}}
@media (prefers-reduced-motion:reduce){.logo{animation:none}}
.primary-tabs{display:flex;margin-left:auto;gap:6px;padding:4px;border:1px solid var(--line2);border-radius:999px;background:var(--panel)}
.main-tab{min-width:98px;padding:10px 16px;border-radius:999px;border:0;background:transparent;color:var(--muted);font-weight:700;cursor:pointer}
.main-tab.active{background:linear-gradient(180deg,#FFC233,#FFB000);color:#241800;box-shadow:0 0 0 1px #FFB000 inset}
.app-tab{min-width:98px;padding:10px 12px 10px 20px;border-radius:999px;border:0;background:transparent;color:var(--muted);font-weight:700;cursor:pointer}
.app-tab.active{background:linear-gradient(180deg,#FFC233,#FFB000);color:#241800;box-shadow:0 0 0 1px #FFB000 inset}
/* Estado de cada app en su pestaña: solo un punto, en absoluto, para que la pestaña no cambie de tamaño */
.tab-label{position:relative;display:inline-block}
.tab-dot{position:absolute;right:100%;top:50%;width:8px;height:8px;margin:-4px 6px 0 0;border-radius:50%;background:#3DDC84;box-sizing:border-box}   /* único verde de las pestañas */
.app-tab.off .tab-dot{background:transparent;border:1px solid #7D715F}
.app-tab.active .tab-dot{background:#3DDC84;border:1.5px solid #241800}              /* sobre ámbar: verde con borde oscuro */
.app-tab.active.off .tab-dot{background:transparent;border:1.5px solid #241800}
.wrap{width:min(96%,900px);margin:0 auto;padding:28px 0 44px}
.view{display:block}.view.hidden{display:none}.hidden{display:none!important}
.panel{
  background:linear-gradient(180deg,#120e0a,#0e0a07);border:1px solid var(--line);border-radius:var(--radius);
  box-shadow:var(--shadow),inset 0 1px 0 rgba(255,176,0,.06),inset 0 0 0 1px rgba(60,42,18,.28);
  padding:22px;margin-bottom:18px;position:relative;overflow:hidden
}
.panel::before{
  content:"";position:absolute;inset:0;pointer-events:none;border-radius:inherit;
  background:linear-gradient(135deg,rgba(255,176,0,.12),transparent 22%,transparent 78%,rgba(230,149,0,.10));
  mask:linear-gradient(#000 0 0) content-box,linear-gradient(#000 0 0);
  -webkit-mask:linear-gradient(#000 0 0) content-box,linear-gradient(#000 0 0);
  mask-composite:exclude;-webkit-mask-composite:xor;padding:1px
}
.section-head{display:flex;justify-content:space-between;gap:12px;align-items:flex-start;margin-bottom:16px}
.eyebrow{font-size:11px;letter-spacing:.3em;text-transform:uppercase;color:var(--muted);font-weight:760}
h1,h2,p{margin:0}
h2{font-size:18px;line-height:1.15;letter-spacing:-.03em}
.note{color:var(--muted);max-width:62ch;margin-top:6px;font-size:13px}
.note a{color:var(--accent)}
.chip-row{display:flex;flex-wrap:wrap;gap:10px;margin-top:12px}
.chip{display:inline-flex;align-items:center;gap:8px;min-height:36px;padding:0 12px;background:var(--panel2);border:1px solid var(--line2);border-radius:999px;color:var(--text)}
.chip b{font-weight:760;color:#fff}
.grid2{display:grid;grid-template-columns:repeat(2,minmax(0,1fr));gap:18px}
.pair{display:grid;gap:8px;margin-bottom:12px}
.pair span{font-size:12px;color:var(--muted);text-transform:uppercase;letter-spacing:.16em}
.field,.select{width:100%;height:40px;border-radius:13px;border:1px solid var(--line2);background:var(--panel2);color:var(--text);padding:0 13px;outline:none;transition:border-color .16s ease}
.field:focus,.select:focus{border-color:#FFC233;box-shadow:0 0 0 2px rgba(255,176,0,.15)}
.field[type=range]{padding:0;height:6px;accent-color:var(--accent);cursor:pointer;border:none;background:transparent}
.field[type=number]{width:80px}
.range-wrap{display:flex;align-items:center;gap:12px}
.range-wrap .field{flex:1}
.range-val{min-width:36px;text-align:right;color:var(--accent);font-weight:700}
.line{display:flex;align-items:center;justify-content:space-between;gap:14px;padding:14px 16px;background:var(--panel2);border:1px solid var(--line);border-radius:16px;margin-bottom:10px}
.line>div strong{display:block;font-size:14px}
.line>div span{display:block;color:var(--muted);font-size:12px;margin-top:4px}
.wifi-note{margin:8px 2px 12px;color:#ff9681;font-size:13px;font-weight:700}
.wifi-picker{display:flex;gap:10px;align-items:center;flex-wrap:wrap;margin-bottom:14px}
.wifi-picker .select,.wifi-picker .dd{flex:1 1 260px}
/* Desplegable propio (sustituye a <select>, que sigue en el DOM como fuente de verdad) */
.dd{position:relative;display:block;width:100%;min-width:0}
.dd-native{position:absolute!important;left:0;top:0;width:1px!important;height:1px!important;min-height:0!important;opacity:0;pointer-events:none;margin:0!important;padding:0!important;border:0!important}
.dd-btn{display:flex;align-items:center;gap:10px;cursor:pointer;user-select:none;-webkit-user-select:none;text-align:left;-webkit-tap-highlight-color:transparent}
.dd-btn .dd-label{flex:1;min-width:0;white-space:nowrap;overflow:hidden;text-overflow:ellipsis}
.pair span.dd,.pair .dd span{font-size:inherit;color:inherit;text-transform:none;letter-spacing:normal}
.line a{color:var(--accent)}
.dd-btn .dd-arrow{flex:none;width:8px;height:8px;border-right:2px solid var(--accent);border-bottom:2px solid var(--accent);transform:translateY(-2px) rotate(45deg);transition:transform .15s ease}
.dd-btn[aria-expanded=true] .dd-arrow{transform:translateY(2px) rotate(-135deg)}
.dd-btn[aria-disabled=true]{opacity:.5;cursor:not-allowed}
.dd-list{position:fixed;z-index:200;margin:0;padding:6px;list-style:none;background:var(--panel2);border:1px solid var(--line2);border-radius:13px;box-shadow:0 14px 34px rgba(0,0,0,.6);overflow-y:auto;overscroll-behavior:contain;-webkit-overflow-scrolling:touch;color:var(--text);font-size:14px;scrollbar-width:thin;scrollbar-color:var(--muted2) transparent}
.dd-list[hidden]{display:none}
.dd-opt{padding:9px 12px;border-radius:9px;cursor:pointer;white-space:nowrap;overflow:hidden;text-overflow:ellipsis}
.dd-opt[aria-selected=true]{color:var(--accent);font-weight:700}
.dd-opt.active{background:var(--accent);color:#1a1206}
.dd-opt[aria-disabled=true]{color:var(--muted2);cursor:not-allowed}
.dd-group{padding:10px 12px 4px;font-size:11px;letter-spacing:.16em;text-transform:uppercase;color:var(--muted);cursor:default}
.actions-row{display:flex;align-items:center;justify-content:flex-end;gap:10px;margin-top:16px;flex-wrap:wrap}
.actions-note{color:var(--muted);font-size:13px;flex:1}
.btn,.ghost,.danger,.soft{border:0;cursor:pointer;min-height:38px;padding:0 18px;border-radius:999px;border:1px solid var(--line2);display:inline-flex;align-items:center;justify-content:center;transition:.16s ease;font-weight:700;text-decoration:none}
.btn{background:linear-gradient(180deg,#FFC233,#FFB000);color:#241800;border-color:#FFB000}
.ghost,.soft{background:var(--panel2);color:var(--text);border-color:#FFB000}
.danger{background:#a93f34;border-color:#c85447;color:#fff}
.btn:hover,.ghost:hover,.danger:hover,.soft:hover{filter:brightness(1.08)}
.btn:disabled{background:#2a2418;border-color:#4a3c1c;color:#8a7a55;cursor:not-allowed;filter:none}
.upload-area{border:2px dashed var(--line2);border-radius:16px;padding:24px;text-align:center;background:var(--panel);cursor:pointer;transition:.16s ease;margin-top:10px}
.upload-area:hover{border-color:var(--accent);background:var(--panel2)}
.upload-area input{display:none}
.upload-area p{color:var(--muted);margin-top:8px;font-size:13px}
/* Selector de idioma EN / ES (cabecera y asistente del modo AP) */
.lang-sel{display:flex;flex:none;gap:2px;padding:3px;border:1px solid var(--line2);border-radius:999px;background:var(--panel)}
.lang-sel button{min-width:34px;height:28px;padding:0 8px;border:0;border-radius:999px;background:transparent;color:var(--muted);font-size:12px;font-weight:760;letter-spacing:.04em;cursor:pointer}
.lang-sel button[aria-pressed=true]{background:linear-gradient(180deg,#FFC233,#FFB000);color:#241800}
.lang-sel button:focus-visible{outline:2px solid var(--accent);outline-offset:2px}
html[data-i18n-wait] body{visibility:hidden}
.toast{position:fixed;bottom:24px;right:24px;padding:12px 20px;border-radius:16px;background:#0d2e1a;border:1px solid #1a5c31;color:#7fff9e;font-weight:700;font-size:14px;opacity:0;transform:translateY(10px);transition:.3s ease;pointer-events:none;z-index:100}
.toast.show{opacity:1;transform:translateY(0)}
.toast.err{background:#2e0d0d;border-color:#5c1a1a;color:#ff8f8f}
.sep{border:0;border-top:1px solid var(--line);margin:16px 0}
.setup h3{font-size:15px;font-weight:700;color:var(--text);margin:20px 0 0}
.setup .section-head+h3{margin-top:4px}
.setup ol{margin:8px 0 0;padding-left:20px;color:var(--text);font-size:14px}
.setup li{margin:6px 0}
.setup .req{margin-top:14px;padding:12px 14px;border:1px solid var(--accent);border-radius:12px;background:var(--panel2);color:var(--text);font-size:14px}
.setup .req ul{margin:6px 0 0;padding-left:20px}
.setup .req li::marker{color:var(--accent)}
.setup .req .note{margin-top:6px}
.setup code{padding:2px 6px;border-radius:6px;background:var(--panel);border:1px solid var(--line2);color:var(--accent);font-size:12px;overflow-wrap:anywhere;word-break:break-all}
.tk-row{display:grid;grid-template-columns:repeat(3,minmax(0,1fr));gap:8px;margin-bottom:8px}
.tk-row .select,.tk-row .field{padding:0 10px}
.tk-item.fx{border:1px solid #35D07F;border-radius:16px;background:rgba(53,208,127,.07);padding:8px;margin:4px 0 14px}.tk-item.fx .tk-row{margin-bottom:6px}.tk-item.fx .tk-fx{margin-bottom:0}.tk-fx .pair{margin-bottom:0;gap:4px}.tk-fx .pair>span:not(.dd){font-size:10px}
.tk-keyrow{display:flex;align-items:center;justify-content:space-between;gap:10px;margin:8px 0}
.tk-warn{padding:10px 12px;border:1px solid var(--line2);border-radius:12px;background:var(--panel2);color:var(--text);font-size:13px;font-weight:700}
.tk-check{display:flex;align-items:center;gap:8px;margin-top:10px;font-size:13px}
.tk-check input{accent-color:var(--accent);width:16px;height:16px}
.app-grid{display:grid;grid-template-columns:repeat(auto-fit,minmax(150px,1fr));gap:12px;margin-bottom:16px}
.app-tile{padding:12px;border:1px solid var(--line2);border-radius:16px;background:var(--panel2);display:flex;align-items:center;justify-content:space-between;gap:8px}
.app-tile button{min-height:28px;padding:0 10px;font-size:12px}
.app-tile button:disabled{opacity:.4;cursor:not-allowed}
/* Apps: botón "Open" de cada app, en la fila de "Enable ..." antes del interruptor (en Clock, a
   la derecha de la cabecera). Apagada: atenuado, "Turn it on first" de tooltip (y de aviso al
   tocarlo). Si la fila no cabe, solo baja el botón (.stack, lo pone fitOpenRows). */
.open-btn{min-height:28px;padding:0 12px;font-size:12px;flex:none}
.open-btn.off{opacity:.4;cursor:not-allowed}
.toggle-row.with-open{display:grid;grid-template-columns:minmax(0,1fr) auto auto;column-gap:10px;row-gap:6px}
.toggle-row.with-open>label:first-child{white-space:nowrap;overflow:hidden}
.toggle-row.with-open .open-btn{grid-column:2;grid-row:1}
.toggle-row.with-open .toggle{grid-column:3;grid-row:1}
.toggle-row.with-open.stack>label:first-child{white-space:normal}
.toggle-row.with-open.stack .open-btn{grid-column:2/4;grid-row:2;justify-self:end}
.app-state{display:block;font-size:12px;color:var(--muted);margin-top:2px}
.app-state.on{color:var(--accent)}
.off-note{margin:0 0 14px;padding:10px 14px;border:1px solid var(--line2);border-radius:12px;background:var(--panel2);color:var(--text);font-size:13px}
.pair.off{opacity:.45}
.meter{height:8px;border-radius:999px;background:var(--panel2);border:1px solid var(--line2);overflow:hidden}
.meter i{display:block;height:100%;width:0;background:var(--accent);transition:width .2s}
.pic-progress{margin-top:12px;display:grid;gap:6px;font-size:13px;color:var(--muted)}
.pic-msgs{list-style:none;padding:0;margin:8px 0 0;font-size:13px;color:var(--muted)}
.pic-msgs li{padding:2px 0;overflow-wrap:anywhere}
.pic-msgs li.err{color:#ff8a7a}
.pic-grid{display:grid;grid-template-columns:repeat(auto-fill,minmax(120px,1fr));gap:12px;margin-top:16px}
.pic-item{border:1px solid var(--line2);border-radius:14px;overflow:hidden;background:var(--panel2)}
.pic-item img{display:block;width:100%;aspect-ratio:1;object-fit:cover;background:#000}
.pic-bar{display:flex;align-items:center;justify-content:space-between;gap:6px;padding:6px 8px;font-size:12px;color:var(--muted)}
.pic-bar button{min-height:26px;padding:0 10px;font-size:12px}
.cmd{display:grid;grid-template-columns:minmax(0,1fr) auto;gap:6px 10px;align-items:center;margin-top:12px}
.cmd code{display:block;min-width:0;padding:8px 10px;border-radius:10px;font-family:ui-monospace,Consolas,monospace}
.cmd button{min-height:34px;padding:0 14px}
.bridge-box{margin-top:14px;padding:12px 14px;border:1px solid var(--accent);border-radius:12px;background:var(--panel2);color:var(--text);font-size:14px}
.bridge-box .cmd-os{margin-top:10px;color:var(--muted);font-size:13px}
.bridge-box .cmd code{background:var(--panel);border:1px solid var(--line2);color:var(--accent);font-size:12px;overflow-wrap:anywhere;word-break:break-all}
.ha-step{display:grid;grid-template-columns:minmax(0,1fr) auto;gap:10px;align-items:center;margin-top:16px}
.ha-step p{margin:0;font-size:14px;font-weight:650}
.ha-step button{min-height:34px;padding:0 14px}
.ha-code{margin:8px 0 0;padding:10px 12px;border-radius:12px;background:var(--panel);border:1px solid rgba(255,176,0,.35);overflow-x:auto;max-width:100%;scrollbar-width:thin;scrollbar-color:var(--muted2) transparent}
.ha-code code{display:block;white-space:pre;font:12px/1.55 ui-monospace,Consolas,monospace;color:var(--text)}
.ha-code .v{color:var(--accent)}
.ha-code .c{color:var(--muted2)}
.tips{margin-top:16px;padding:12px 14px;border-radius:14px;background:var(--panel2);border:1px solid rgba(255,176,0,.35)}
.tips b{display:block;font-size:11px;letter-spacing:.3em;text-transform:uppercase;color:var(--accent);font-weight:760;margin-bottom:6px}
.tips ul{margin:0;padding-left:18px}
.tips li{color:var(--muted);font-size:13px;margin-top:4px}
.tips li::marker{color:var(--accent)}
.tips code{font:12px ui-monospace,Consolas,monospace;color:var(--text)}
.adv{margin-top:20px;border:1px solid var(--line);border-radius:16px;background:var(--panel2);padding:12px 16px}
.adv summary{cursor:pointer;font-weight:700;color:var(--text)}
.adv a{color:var(--accent)}
/* Comandos y rutas en línea (en un párrafo o una lista): nunca partidos; si no caben en la línea
   pasan enteros a la siguiente, y si ni así caben (móvil) se desplazan dentro de su caja.
   No afecta a las cajas de Copiar (.cmd) ni a los bloques de Home Assistant (pre). */
p code,li code,.setup p code,.setup li code,.setup code.path{display:inline-block;max-width:100%;vertical-align:middle;white-space:nowrap;overflow-x:auto;word-break:normal;overflow-wrap:normal;scrollbar-width:thin}
.toggle-row{display:flex;align-items:center;justify-content:space-between;gap:12px;padding:10px 0}
.toggle-row label{color:var(--text);font-size:14px}
.toggle{position:relative;display:inline-block;flex:none;width:44px;height:24px}
.toggle input{opacity:0;width:0;height:0}
.slider{position:absolute;cursor:pointer;inset:0;background:#2a2418;border-radius:999px;transition:.2s}
.slider:before{content:"";position:absolute;width:18px;height:18px;left:3px;bottom:3px;background:var(--muted);border-radius:50%;transition:.2s}
input:checked+.slider{background:var(--accent)}
input:checked+.slider:before{transform:translateX(20px);background:#241800}
.city-row{display:flex;gap:10px;align-items:center;margin-bottom:12px}
.city-row .field{flex:1}
.coords-note{font-size:12px;color:var(--muted);margin-top:4px}
.city-results{display:none;flex-direction:column;gap:6px;margin-top:10px}
.city-results.show{display:flex}
.city-option{display:flex;align-items:center;justify-content:space-between;padding:10px 14px;background:var(--panel2);border:1px solid var(--line);border-radius:12px;cursor:pointer;transition:.16s ease}
.city-option:hover{border-color:var(--accent);background:#1f170e}
.city-option.selected{border-color:var(--accent);background:#261b0f}
.city-option-name{font-size:14px;font-weight:700;color:var(--text)}
.city-option-sub{font-size:12px;color:var(--muted);margin-top:2px}
.city-option-coords{font-size:11px;color:var(--muted2)}
@media(max-width:600px){.grid2{grid-template-columns:1fr}.primary-tabs{gap:2px}.main-tab{min-width:72px;padding:8px 10px;font-size:13px}
  .topbar-inner{column-gap:10px}.lang-sel button{min-width:30px;padding:0 6px}}
@media(max-width:480px){.tk-fx{grid-template-columns:repeat(2,minmax(0,1fr))}.topbar-inner{padding:12px 0}
  .primary-tabs{order:3;flex:1 0 100%;margin-left:0}.main-tab{flex:1;min-width:0}
  .lang-sel{margin-left:auto}}
@media(max-width:300px){.brand .prodName{display:none}}

/* ===== AP Mode Setup (solo modo AP, todo acotado bajo #apSetup) ===== */
#apSetup{display:none;width:min(94%,560px);margin:0 auto;padding:22px 0 48px}
#apSetup.show{display:block}
#apSetup .hide{display:none!important}
#apSetup .ap-brand{display:flex;align-items:center;gap:10px;font-weight:760;letter-spacing:-.02em;margin-bottom:18px}
#apSetup .ap-brand .lang-sel{margin-left:auto}
#apSetup .ap-card{background:linear-gradient(180deg,#120e0a,#0e0a07);border:1px solid var(--line);border-radius:var(--radius);box-shadow:var(--shadow),inset 0 1px 0 rgba(255,176,0,.06);padding:20px;margin-bottom:16px}
#apSetup h1{font-size:24px;line-height:1.15;letter-spacing:-.03em;margin:0 0 6px}
#apSetup h2{font-size:17px;line-height:1.2;letter-spacing:-.02em;margin:0 0 6px}
#apSetup .ap-text{color:var(--muted);font-size:13px;margin:0 0 14px}
#apSetup .ap-text b{color:var(--text)}
#apSetup .ap-steps{display:grid;grid-template-columns:repeat(3,minmax(0,1fr));gap:8px;margin-top:16px}
#apSetup .ap-step{padding:10px 12px;border-radius:14px;border:1px solid var(--line2);background:var(--panel2);transition:.2s ease}
#apSetup .ap-step b{display:block;font-size:13px}
#apSetup .ap-step span{display:block;font-size:11px;color:var(--muted);margin-top:2px}
#apSetup .ap-step.active{background:linear-gradient(180deg,#FFC233,#FFB000);color:#241800;border-color:#FFB000}
#apSetup .ap-step.active span{color:#4a3500}
#apSetup .ap-step.done{border-color:#2c6e62}
#apSetup .ap-label{display:block;font-size:12px;color:var(--muted);text-transform:uppercase;letter-spacing:.16em;margin:0 0 8px}
#apSetup .ap-input{width:100%;height:42px;border-radius:13px;border:1px solid var(--line2);background:var(--panel2);color:var(--text);padding:0 13px;outline:none;margin:0 0 12px;transition:border-color .16s ease}
#apSetup .ap-input:focus{border-color:#FFC233;box-shadow:0 0 0 2px rgba(255,176,0,.15)}
#apSetup .ap-input.bad{border-color:#ff6b5e;box-shadow:0 0 0 2px rgba(255,107,94,.15)}
#apSetup .ap-presets{display:flex;flex-wrap:wrap;gap:6px;margin:0 0 14px}
#apSetup .ap-chip{min-height:30px;padding:0 12px;border-radius:999px;border:1px solid var(--line2);background:var(--panel2);color:var(--text);cursor:pointer;font-size:12px;font-weight:700}
#apSetup .ap-chip:hover{border-color:var(--accent)}
#apSetup .ap-row{display:flex;gap:10px;justify-content:flex-end;flex-wrap:wrap}
#apSetup .ap-btn,#apSetup .ap-ghost{min-height:40px;padding:0 18px;border-radius:999px;border:1px solid var(--line2);font-weight:700;cursor:pointer;transition:.16s ease}
#apSetup .ap-btn{background:linear-gradient(180deg,#FFC233,#FFB000);color:#241800;border-color:#FFB000}
#apSetup .ap-ghost{background:var(--panel2);color:var(--text);border-color:#FFB000}
#apSetup .ap-btn:hover,#apSetup .ap-ghost:hover{filter:brightness(1.08)}
#apSetup .ap-btn:disabled{opacity:.6;cursor:wait;filter:none}
#apSetup .ap-scan{display:flex;gap:10px;align-items:flex-start}
#apSetup .ap-card{scroll-margin-top:16px}
#apSetup .ap-scan .ap-input,#apSetup .ap-scan .dd{flex:1;min-width:0}
#apSetup .ap-hint{color:var(--muted);font-size:12px;margin:0 0 12px}
#apSetup .ap-saved{display:none;margin-top:12px;padding:10px 12px;border-radius:12px;border:1px solid #2c6e62;background:#0b1a18;color:#9ff5dc;font-size:13px;font-weight:700}
#apSetup .ap-saved.show{display:block}
#apSetup .ap-url{margin-top:4px;padding:12px 14px;border-radius:14px;border:1px solid var(--line2);background:var(--panel2);font-family:ui-monospace,Menlo,Consolas,monospace;color:var(--accent);word-break:break-all}
#apSetup .ap-toast{position:fixed;left:50%;bottom:24px;transform:translate(-50%,10px);width:min(92%,420px);padding:12px 16px;border-radius:16px;background:#0d2e1a;border:1px solid #1a5c31;color:#7fff9e;opacity:0;transition:.3s ease;pointer-events:none;z-index:100}
#apSetup .ap-toast.show{opacity:1;transform:translate(-50%,0)}
#apSetup .ap-toast.warn{background:#2e1f0d;border-color:#6b4a1a;color:#ffc98f}
#apSetup .ap-toast b{display:block;font-size:14px}
#apSetup .ap-toast span{display:block;font-size:13px;opacity:.9;margin-top:2px}
</style>
</head>
<body>

<div class="topbar">
  <div class="topbar-inner">
    <a class="brand" href="https://latiddo.com/pulse/" target="_blank" rel="noopener" title="Latiddo Pulse website"><svg class="logo" viewBox="14 0 132 112" width="24" height="20" aria-hidden="true" focusable="false"><path d="M80 100 C26 66 18 38 38 20 C54 8 72 14 80 30 C88 14 106 8 122 20 C142 38 134 66 80 100 Z" fill="#0c0e1a" stroke="#E69500" stroke-width="10" stroke-linejoin="round"/><rect x="58" y="34" width="12" height="22" rx="6" fill="#7df0ff"/><rect x="90" y="34" width="12" height="22" rx="6" fill="#7df0ff"/></svg> <span class="prodName">Latiddo</span></a>
    <div class="primary-tabs">
      <button class="main-tab" onclick="showTab('apps',this)">Apps</button>
      <button class="main-tab active" onclick="showTab('system',this)">System</button>
    </div>
    <div class="lang-sel" role="group" aria-label="Language"><button type="button" data-lang="en" lang="en" onclick="setLang('en')">EN</button><button type="button" data-lang="es" lang="es" onclick="setLang('es')">ES</button></div>
  </div>
</div>

<div class="wrap">

  <!-- ===== SYSTEM ===== -->
  <div class="view" id="tab-system">

    <!-- Aviso de actualización (lo rellena checkUpdate() si releases.latiddo.com tiene una versión más nueva) -->
    <div class="panel hidden" id="updBanner">
      <div class="section-head">
        <div>
          <div class="eyebrow">Firmware</div>
          <h2 id="updTitle">Update available</h2>
          <p class="note" id="updNotes"></p>
        </div>
      </div>
      <div class="actions-row">
        <span class="note" id="updProg"></span>
        <button class="btn" id="updBtn" onclick="installUpdate()">Install update</button>
      </div>
    </div>

    <div class="chip-row" style="margin-bottom:20px">
      <div class="chip"><span>IP</span><b id="chipIp">-</b></div>
      <div class="chip"><span>Hostname</span><b id="chipHost" translate="no">-</b></div>
      <div class="chip"><span>Brightness</span><b id="chipBrt">-</b></div>
      <div class="chip"><span>Wi-Fi</span><b id="chipWifi" translate="no">-</b></div>
      <div class="chip"><span>Firmware</span><b id="chipFw">-</b></div>
      <button class="soft" id="updCheckBtn" style="min-height:30px;padding:0 12px;font-size:12px" onclick="checkNow()">Check now</button>
    </div>

    <!-- Wi-Fi -->
    <div class="panel" id="panelWifi">
      <div class="section-head">
        <div>
          <div class="eyebrow">Network</div>
          <h2>Wi-Fi configuration</h2>
          <p class="note">Save Wi-Fi credentials. Device will reboot to apply.</p>
        </div>
        <div style="color:var(--muted);font-size:13px;align-self:flex-end">Saving Wi-Fi will reboot.</div>
      </div>
      <div class="wifi-picker">
        <select class="select" id="wifiSelect"><option value="">Click Here To Select Wi-Fi</option></select>
        <button class="ghost" onclick="scanWifi()">Rescan</button>
        <div class="chip"><span>Found</span><b id="wifiCount">0</b></div>
      </div>
      <p class="wifi-note">Use a strong 2.4G Wi-Fi signal. 5G is not supported.</p>
      <div class="grid2">
        <label class="pair"><span>SSID</span><input class="field" id="wifiSsid" placeholder="Select or type SSID"></label>
        <label class="pair"><span>Password</span><input class="field" id="wifiPwd" type="password" placeholder="Wi-Fi password"></label>
      </div>
      <div class="actions-row">
        <span class="actions-note">Save Wi-Fi and reboot.</span>
        <button class="btn" onclick="saveWifi()">Save Wi-Fi</button>
      </div>
    </div>

    <!-- Brillo -->
    <div class="panel">
      <div class="section-head">
        <div>
          <div class="eyebrow">Display</div>
          <h2>Brightness</h2>
          <p class="note">Adjust the display brightness. Saves automatically.</p>
        </div>
      </div>
      <label class="pair">
        <span>Brightness</span>
        <div class="range-wrap">
          <input class="field" type="range" min="0" max="100" id="brtSlider"
            oninput="updateBrtLabel(this.value)"
            onchange="saveBrightness(this.value)">
          <span class="range-val" id="brtVal">50%</span>
        </div>
      </label>
    </div>

    <!-- Táctil: solo en una placa con táctil elegible (esp32-4mb); touchRender() lo muestra -->
    <div class="panel hidden" id="panelTouch">
      <div class="section-head">
        <div>
          <div class="eyebrow">Display</div>
          <h2>Touch</h2>
          <p class="note">Touch sensor on GPIO 32. Automatic detects a TTP223 module or a plain wire. Saves automatically.</p>
        </div>
        <div class="chip"><span>In use</span><b id="touchActive">-</b></div>
      </div>
      <label class="pair">
        <span>Touch</span>
        <select class="select" id="touchMode" onchange="saveTouchMode(this.value)">
          <option value="auto">Automatic</option>
          <option value="ttp223">TTP223</option>
          <option value="cable">Cable</option>
        </select>
      </label>
    </div>

    <!-- Modo noche (night.h): duerme de la hora de inicio a la de fin -->
    <div class="panel" id="panelNight">
      <div class="section-head">
        <div>
          <div class="eyebrow">Display</div>
          <h2>Night mode</h2>
        </div>
        <div class="chip"><span>Status</span><b id="nightStatus">-</b></div>
      </div>

      <div class="toggle-row">
        <label for="nightToggle">Enable night mode</label>
        <label class="toggle">
          <input type="checkbox" id="nightToggle" onchange="nightUpdateDirty()">
          <span class="slider"></span>
        </label>
      </div>
      <div class="note">Between the start and end times (the Pulse's local time) the Pulse sleeps: a heart with closed eyes and low brightness. A touch wakes it for 1 minute. Claude needs you and Home Assistant alerts still show. It does not go to sleep during a Focus session or an alert, or before the time is synced. In the morning it wakes up with a wink and goes back to the app it was showing.</div>

      <div class="grid2" style="margin-top:12px">
        <label class="pair">
          <span>Start time</span>
          <input class="field" type="time" id="nightStart" value="23:00" required oninput="nightUpdateDirty()" onchange="nightUpdateDirty()">
        </label>
        <label class="pair">
          <span>End time</span>
          <input class="field" type="time" id="nightEnd" value="07:00" required oninput="nightUpdateDirty()" onchange="nightUpdateDirty()">
        </label>
      </div>

      <label class="pair" style="margin-top:12px">
        <span>Night brightness</span>
        <div class="range-wrap">
          <input class="field" type="range" min="0" max="100" id="nightBrt" value="10"
            oninput="$('nightBrtVal').textContent = this.value + '%'; nightUpdateDirty()">
          <span class="range-val" id="nightBrtVal">10%</span>
        </div>
      </label>

      <div class="actions-row">
        <span class="actions-note" id="nightUnsaved" style="text-align:right" aria-live="polite"></span>
        <button class="btn" onclick="saveNight()">Save Night mode</button>
      </div>
    </div>

    <!-- Screensaver: volver al reloj en reposo -->
    <div class="panel" id="panelSs">
      <div class="section-head">
        <div>
          <div class="eyebrow">System</div>
          <h2>Screensaver</h2>
        </div>
        <div class="chip"><span>Status</span><b id="ssStatus">Off</b></div>
      </div>

      <div class="toggle-row">
        <label for="ssToggle">Enable screensaver</label>
        <label class="toggle">
          <input type="checkbox" id="ssToggle" onchange="ssUpdateDirty()">
          <span class="slider"></span>
        </label>
      </div>
      <div class="note">When on, the Pulse shows the idle screen after the timeout with no change in your Claude usage. When off, it stays on the screen it is on.</div>

      <label class="pair" style="margin-top:12px">
        <span>Idle screen</span>
        <select class="select" id="ssIdle" onchange="ssIdleEdited()">
          <option value="0">Clock</option>
          <option value="1" id="ssIdlePic">Picture</option>
          <option value="2" id="ssIdleHa">Home Assistant</option>
          <option value="3" id="ssIdleTk">Ticker</option>
        </select>
        <div class="coords-note hidden" id="ssIdleNote">Add images in Apps → Picture first</div>
        <div class="coords-note hidden" id="ssIdleHaNote">Turn on Home Assistant in Apps → Home Assistant first</div>
        <div class="coords-note hidden" id="ssIdleTkNote">Turn on Ticker in Apps → Ticker first</div>
      </label>

      <div class="sep"></div>

      <div class="grid2">
        <label class="pair">
          <span>Timeout (minutes)</span>
          <input class="field" type="number" id="ssTimeout" min="1" max="60" value="10"
            oninput="ssUpdateDirty()" onchange="ssUpdateDirty()">
          <div class="note">Minutes without a change in your Claude usage before going back to the idle screen. The Pulse counts from the last change it received, so allow up to 2 extra minutes.</div>
        </label>
      </div>

      <div class="actions-row">
        <span class="actions-note" id="ssUnsaved" style="text-align:right" aria-live="polite"></span>
        <button class="btn" onclick="saveScreensaver()">Save Screensaver</button>
      </div>
    </div>

    <!-- Startup -->
    <div class="panel">
      <div class="section-head">
        <div>
          <div class="eyebrow">Startup</div>
          <h2>Startup app and controls</h2>
          <p class="note">Choose which app opens on boot and enable or disable each app.</p>
        </div>
      </div>
      <label class="pair" style="margin-bottom:16px">
        <span>Auto Start App</span>
        <select class="select" id="startupApp"></select>
      </label>
      <div class="app-grid" id="appGrid">
        <div class="app-tile">
          <div><div style="font-size:14px;font-weight:700">Clock</div><span class="app-state on">Always on</span></div>
          <button id="appOpen0" class="soft" style="min-height:28px;padding:0 10px;font-size:12px" onclick="openApp(0)">Open</button>
        </div>
        <div class="app-tile">
          <div><div style="font-size:14px;font-weight:700">Claude</div><span class="app-state" id="appStateClaude">Off</span></div>
          <button id="appOpen1" class="soft" style="min-height:28px;padding:0 10px;font-size:12px" onclick="openApp(1)">Open</button>
        </div>
        <div class="app-tile">
          <div><div style="font-size:14px;font-weight:700">Home Assistant</div><span class="app-state" id="appStateHa">Off</span></div>
          <button id="appOpen2" class="soft" style="min-height:28px;padding:0 10px;font-size:12px" onclick="openApp(2)">Open</button>
        </div>
        <div class="app-tile">
          <div><div style="font-size:14px;font-weight:700">Picture</div><span class="app-state" id="appStatePic">Off</span></div>
          <button id="appOpen3" class="soft" style="min-height:28px;padding:0 10px;font-size:12px" onclick="openApp(3)">Open</button>
        </div>
        <div class="app-tile">
          <div><div style="font-size:14px;font-weight:700">Ticker</div><span class="app-state" id="appStateTicker">Off</span></div>
          <button id="appOpen4" class="soft" style="min-height:28px;padding:0 10px;font-size:12px" onclick="openApp(4)">Open</button>
        </div>
        <div class="app-tile">
          <div><div style="font-size:14px;font-weight:700">Crypto chart</div><span class="app-state" id="appStateChart">Off</span></div>
          <button id="appOpen6" class="soft" style="min-height:28px;padding:0 10px;font-size:12px" onclick="openApp(6)">Open</button>
        </div>
        <div class="app-tile">
          <div><div style="font-size:14px;font-weight:700">Focus</div><span class="app-state" id="appStateFocus">Off</span></div>
          <button id="appOpen5" class="soft" style="min-height:28px;padding:0 10px;font-size:12px" onclick="openApp(5)">Open</button>
        </div>
      </div>
      <p class="note" style="margin:0 0 4px">Turn apps on or off in their tab under Apps. The startup list only shows apps that are on.</p>
      <div class="actions-row">
        <span class="actions-note">Save startup app.</span>
        <button class="btn" onclick="saveStartup()">Save Startup</button>
      </div>
    </div>

    <!-- Actions -->
    <div class="panel">
      <div class="section-head">
        <div>
          <div class="eyebrow">Actions</div>
          <h2>Reboot, reset, and update</h2>
          <p class="note">Manage device firmware and configuration.</p>
        </div>
      </div>

      <div class="line">
        <div><strong>Reboot</strong><span>Restart the device.</span></div>
        <button class="soft" onclick="reboot()">Reboot</button>
      </div>

      <div class="line">
        <div><strong>Reset Wi-Fi</strong><span>Erase Wi-Fi only. The Pulse restarts in setup mode. Everything else is kept.</span></div>
        <button class="soft" style="white-space:nowrap" onclick="wifiReset()">Reset Wi-Fi</button>
      </div>

      <div class="line">
        <div><strong>Factory Reset</strong><span>Erase everything: Wi-Fi, settings, keys and images. The firmware stays.</span></div>
        <button class="danger" style="white-space:nowrap" onclick="factoryReset()">Factory Reset</button>
      </div>

      <div class="line">
        <div><strong>Firmware Update (OTA)</strong><span>Upload a compiled .bin file.</span></div>
      </div>
      <div class="upload-area" onclick="document.getElementById('fwFile').click()">
        <input type="file" id="fwFile" accept=".bin" onchange="onFwSelected(this)">
        <svg width="32" height="32" fill="none" stroke="currentColor" stroke-width="1.5" viewBox="0 0 24 24" style="color:var(--muted)"><path stroke-linecap="round" d="M12 16V8m0 0-3 3m3-3 3 3"/><rect x="3" y="3" width="18" height="18" rx="4"/></svg>
        <p id="fwLabel">Click to select .bin file</p>
      </div>
      <div class="actions-row">
        <button class="btn" id="fwBtn" onclick="doUpload()" disabled>Upload Firmware</button>
      </div>

      <div class="line" style="margin-top:18px">
        <div><strong>Original firmware</strong><span>Go back to the GeekMagic firmware: download the latest .zip, unzip it and upload the .bin in Firmware Update. <a href="https://github.com/GeekMagicClock/smalltv-pro/tree/main/firmware" target="_blank" rel="noopener">GeekMagic firmware</a></span></div>
      </div>
    </div>

  </div>

  <!-- ===== APPS ===== -->
  <div class="view hidden" id="tab-apps">

    <div style="display:flex;gap:4px;padding:4px;border:1px solid var(--line2);border-radius:999px;background:var(--panel);margin-bottom:20px;overflow:auto">
      <button class="app-tab" id="apptab-ss"     onclick="showAppTab('ss',this)" title="Clock: on" aria-label="Clock: on"><span class="tab-label"><i class="tab-dot" aria-hidden="true"></i><span class="tab-name">Clock</span></span></button>
      <button class="app-tab" id="apptab-claude" onclick="showAppTab('claude',this)"><span class="tab-label"><i class="tab-dot" aria-hidden="true"></i><span class="tab-name">Claude</span></span></button>
      <button class="app-tab" id="apptab-pic"    onclick="showAppTab('pic',this)"><span class="tab-label"><i class="tab-dot" aria-hidden="true"></i><span class="tab-name">Picture</span></span></button>
      <button class="app-tab" id="apptab-ha"     onclick="showAppTab('ha',this)"><span class="tab-label"><i class="tab-dot" aria-hidden="true"></i><span class="tab-name">Home Assistant</span></span></button>
      <button class="app-tab" id="apptab-ticker" onclick="showAppTab('ticker',this)"><span class="tab-label"><i class="tab-dot" aria-hidden="true"></i><span class="tab-name">Ticker</span></span></button>
      <button class="app-tab" id="apptab-chart"  onclick="showAppTab('chart',this)"><span class="tab-label"><i class="tab-dot" aria-hidden="true"></i><span class="tab-name">Crypto chart</span></span></button>
      <button class="app-tab" id="apptab-focus"  onclick="showAppTab('focus',this)"><span class="tab-label"><i class="tab-dot" aria-hidden="true"></i><span class="tab-name">Focus</span></span></button>
    </div>

    <!-- Clock: zona horaria y ciudad -->
    <div id="appview-ss" class="hidden">
      <div class="panel">
        <div class="section-head">
          <div>
            <div class="eyebrow">Clock &amp; Weather</div>
            <h2>Clock</h2>
            <p class="note">Time zone and city for the clock and its weather.</p>
          </div>
          <button class="soft open-btn" id="openBtn-ss" onclick="openAppHere(0)">Open</button>
        </div>

        <label class="pair">
          <span>Timezone</span>
          <select class="select" id="ssTz" onchange="tzNoteHide('ssTzNote')"></select>
          <div class="coords-note hidden" id="ssTzNote"></div>
        </label>

        <label class="pair" style="margin-top:8px">
          <span>City</span>
          <div class="city-row">
            <input class="field" id="ssCity" placeholder="City name in English (e.g. Lisbon, Munich)">
            <button class="ghost" onclick="searchCity()">Search</button>
          </div>
          <div class="note">Used for the weather on the clock.</div>
          <div class="coords-note">Search in English. Example: Lisbon, not Lisboa.</div>
          <div class="coords-note" id="ssCoords">No city configured</div>
        </label>

        <div class="city-results" id="cityResults"></div>

        <div class="sep"></div>

        <div class="toggle-row">
          <label for="clkHour12">12-hour clock</label>
          <label class="toggle">
            <input type="checkbox" id="clkHour12">
            <span class="slider"></span>
          </label>
        </div>
        <div class="note">Shows the time as 1:34 PM instead of 13:34.</div>

        <label class="pair" style="margin-top:8px">
          <span>Date format</span>
          <select class="select" id="clkDateFmt">
            <option value="0">D/M/YYYY (21/5/2026)</option>
            <option value="1">M/D/YYYY (5/21/2026)</option>
            <option value="2">YYYY-MM-DD (2026-05-21)</option>
          </select>
        </label>

        <div class="actions-row">
          <span class="actions-note" id="ssWeatherNote">Set city to enable weather.</span>
          <button class="btn" onclick="saveClock()">Save Clock</button>
        </div>
      </div>
    </div>

    <!-- Claude -->
    <div id="appview-claude" class="hidden">
      <p class="off-note hidden" id="claudeOffNote">Claude is off. Turn it on to show your usage.</p>
      <div class="panel">
        <div class="toggle-row with-open">
          <label for="appClaudeOn">Enable Claude</label>
          <button class="soft open-btn" id="openBtn-claude" onclick="openAppHere(1)">Open</button>
          <label class="toggle">
            <input type="checkbox" id="appClaudeOn" onchange="saveAppToggle()">
            <span class="slider"></span>
          </label>
        </div>
        <div class="sep"></div>
        <div class="section-head">
          <div>
            <div class="eyebrow">Claude Usage</div>
            <h2>Usage limits</h2>
            <p class="note">A bridge script on your computer sends your Claude usage limits to this device. The device counts down to each reset on its own between updates.</p>
          </div>
          <div class="chip"><span>Status</span><b id="appStatus">-</b></div>
        </div>
        <div class="chip-row">
          <div class="chip"><span>Device</span><b id="appHost" translate="no">-</b></div>
          <div class="chip"><span>Last update</span><b id="appAgo">-</b></div>
          <div class="chip"><span>Session</span><b id="appSesion">-</b></div>
          <div class="chip"><span>Weekly</span><b id="appSemanal">-</b></div>
          <div class="chip hidden" id="appFableChip"><span>Fable</span><b id="appFable">-</b></div>
          <div class="chip"><span>Session resets in</span><b id="appReset">-</b></div>
          <div class="chip"><span>Weekly resets in</span><b id="appResetW">-</b></div>
        </div>

        <!-- Puente desactualizado (latest.json): solo aviso, nunca se actualiza solo -->
        <div class="bridge-box hidden" id="bridgeBox">
          <b id="bridgeBoxTitle">Bridge update available. Run the installer again:</b>
          <div class="cmd-os">Windows (PowerShell)</div>
          <div class="cmd" style="margin-top:4px"><code id="cmdBrWin">-</code><button class="soft" onclick="copyCmd('cmdBrWin',this)">Copy</button></div>
          <div class="cmd-os">macOS / Linux</div>
          <div class="cmd" style="margin-top:4px"><code id="cmdBrNix">-</code><button class="soft" onclick="copyCmd('cmdBrNix',this)">Copy</button></div>
        </div>
        <p class="note hidden" id="bridgeUnknown" style="margin-top:10px">Bridge version unknown — reinstall to get the latest.</p>

        <div class="sep"></div>

        <div class="toggle-row">
          <label for="autoSwitch">Show Claude when usage changes</label>
          <label class="toggle">
            <input type="checkbox" id="autoSwitch" onchange="saveAutoSwitch()">
            <span class="slider"></span>
          </label>
        </div>
        <div class="note">When your Claude usage changes, the Pulse switches to this screen from the idle screen, from Ticker, or from Home Assistant (unless "Stay on Home Assistant" is on). It never switches while you are in the menu.</div>

        <div class="toggle-row" style="margin-top:12px">
          <label for="showFable">Show Fable</label>
          <label class="toggle">
            <input type="checkbox" id="showFable" onchange="saveShowFable()">
            <span class="slider"></span>
          </label>
        </div>
        <div class="note">Shows your Fable weekly limit on the Claude screen, when your plan has it.</div>

        <div class="sep"></div>
        <div class="section-head">
          <div>
            <div class="eyebrow">Claude Code</div>
            <h2>Live status</h2>
            <p class="note">Shows when Claude Code is working, needs you or is done. It only works with Claude Code, not with the claude.ai chat, and it needs the bridge installed with <code>--with-hooks</code> (the installer asks). Only the event name, a short session id, a short id of your computer and the time reach the Pulse: never your prompts, files or tool output.</p>
          </div>
          <div class="chip"><span>Now</span><b id="ccState">-</b></div>
        </div>

        <div class="toggle-row">
          <label for="ccOn">Claude Code status</label>
          <label class="toggle">
            <input type="checkbox" id="ccOn" onchange="saveCc('cc_on','ccOn','Claude Code status')">
            <span class="slider"></span>
          </label>
        </div>
        <div class="note">"Claude Code: working / needs you / done" on the Claude screen and at the bottom of the clock.</div>

        <div class="toggle-row" style="margin-top:12px">
          <label for="ccAlert">Full-screen alert when Claude needs you</label>
          <label class="toggle">
            <input type="checkbox" id="ccAlert" onchange="saveCc('cc_alert','ccAlert','Full-screen alert')">
            <span class="slider"></span>
          </label>
        </div>
        <div class="note">"Claude needs you" over any screen, until Claude Code goes on or you touch the button. Never during a Focus session or in the menu: there, a small dot in the corner.</div>

        <div class="toggle-row" style="margin-top:12px">
          <label for="ccDone">Show Done</label>
          <label class="toggle">
            <input type="checkbox" id="ccDone" onchange="saveCc('cc_done','ccDone','Show Done')">
            <span class="slider"></span>
          </label>
        </div>
        <div class="note">A short "Done" screen (about 4 s) when Claude Code finishes. Not during Focus.</div>
      </div>

      <div class="panel setup">
        <div class="section-head">
          <div>
            <div class="eyebrow">Setup</div>
            <h2>How to connect Claude usage</h2>
            <p class="note">Shows your Claude usage on this device.</p>
          </div>
        </div>

        <div class="req">
          <b>Before step 1, the computer where you use Claude needs:</b>
          <ul>
            <li>Claude Code installed and signed in with your claude.ai account.</li>
            <li>Python 3 (3.8 or newer).</li>
          </ul>
          <p class="note">If one is missing, the installer says so. On Windows it offers to install Python and Claude Code; on macOS / Linux it offers to install Claude Code and tells you how to install Python. It only installs something if you type y.</p>
        </div>

        <h3>Windows</h3>
        <ol>
          <li>Press Win+R, type powershell and press Enter. You don't need administrator rights.</li>
          <li>Click Copy below, paste it into the PowerShell window (right-click or Ctrl+V) and press Enter.</li>
        </ol>
        <div class="cmd"><code id="cmdWin">-</code><button class="soft" onclick="copyCmd('cmdWin',this)">Copy</button></div>
        <ol start="3">
          <li>First it asks which devices will show your Claude usage (type 1, 2 or 3; Enter accepts the default) and whether to show the Claude Code status ([Y/n]). Then, when it asks "Continue? [y/N]", type y and press Enter. Wait for the final message, "Done. The Pulse will be updated every 2 min." Your first reading appears here within 2 minutes.</li>
        </ol>
        <p class="note">If Python 3 is missing, the installer offers to install it with winget (type y). If that does not work, install Python 3 from python.org (tick "Add python.exe to PATH") or run <code>winget install -e --id Python.Python.3.12</code>. Then open a new PowerShell window and run the command again.</p>

        <h3>macOS / Linux</h3>
        <ol>
          <li>Open Terminal (macOS: press Cmd+Space, type "Terminal" and press Enter).</li>
          <li>Click Copy below, paste the command and press Enter. First it asks which devices will show your Claude usage (type 1, 2 or 3; Enter accepts the default) and whether to show the Claude Code status ([Y/n]). Then, when it asks "Continue? [y/N]", type y and press Enter.</li>
        </ol>
        <div class="cmd"><code id="cmdNix">-</code><button class="soft" onclick="copyCmd('cmdNix',this)">Copy</button></div>

        <details class="adv">
          <summary>Advanced</summary>
          <p class="note">Use this if you prefer not to run a command that downloads code, or if you want to use your own copy of the scripts.</p>

          <h3>Windows</h3>
          <ol>
            <li>Make a folder (for example <code>latiddo</code> in Documents) and save both scripts in it: right-click each link and choose Save link as. <a href="https://releases.latiddo.com/pulse/bridge/latiddo_usage_poll.py" target="_blank" rel="noopener">latiddo_usage_poll.py</a> and <a href="https://releases.latiddo.com/pulse/bridge/latiddo_statusline.py" target="_blank" rel="noopener">latiddo_statusline.py</a>.</li>
            <li>Open PowerShell there: click the address bar of the Explorer window, type powershell and press Enter.</li>
          </ol>
          <div class="cmd"><code id="cmdAdv">-</code><button class="soft" onclick="copyCmd('cmdAdv',this)">Copy</button></div>
          <ol start="3">
            <li>Click Copy, paste it into PowerShell and press Enter. First it asks which devices will show your Claude usage (type 1, 2 or 3; Enter accepts the default) and whether to show the Claude Code status ([Y/n]). Then, when it asks "Continue? [y/N]", type y and press Enter.</li>
            <li>Wait for "Done. The Pulse will be updated every 2 min." Your first reading appears here within 2 minutes.</li>
          </ol>

          <h3>macOS / Linux</h3>
          <ol>
            <li>Make a folder and save both scripts in it: right-click each link and choose Save link as (or Download Linked File). <a href="https://releases.latiddo.com/pulse/bridge/latiddo_usage_poll.py" target="_blank" rel="noopener">latiddo_usage_poll.py</a> and <a href="https://releases.latiddo.com/pulse/bridge/latiddo_statusline.py" target="_blank" rel="noopener">latiddo_statusline.py</a>.</li>
            <li>Open Terminal in that folder (macOS: right-click the folder &gt; New Terminal at Folder).</li>
          </ol>
          <div class="cmd"><code id="cmdAdvUnix">-</code><button class="soft" onclick="copyCmd('cmdAdvUnix',this)">Copy</button></div>
          <ol start="3">
            <li>Click Copy, paste it into Terminal and press Enter. First it asks which devices will show your Claude usage (type 1, 2 or 3; Enter accepts the default) and whether to show the Claude Code status ([Y/n]). Then, when it asks "Continue? [y/N]", type y and press Enter.</li>
            <li>Wait for "Done. The Pulse will be updated every 2 min." Your first reading appears here within 2 minutes.</li>
          </ol>

          <p class="note">Add <code>--with-statusline</code> to any of these commands to also show the limits in the Claude Code status line.</p>
          <p class="note">To uninstall, run inside the bridge folder:</p>
          <p class="note">Windows (<code class="path">%LOCALAPPDATA%\Latiddo</code>): <code>python latiddo_usage_poll.py --remove</code></p>
          <p class="note">macOS / Linux (<code class="path">~/.local/share/latiddo</code>): <code>python3 latiddo_usage_poll.py --remove</code></p>
        </details>
      </div>
    </div>

    <!-- Picture: biblioteca de imágenes -->
    <div id="appview-pic" class="hidden">
      <div class="panel">
        <div class="toggle-row with-open">
          <label for="appPicOn">Enable Picture</label>
          <button class="soft open-btn" id="openBtn-pic" onclick="openAppHere(3)">Open</button>
          <label class="toggle">
            <input type="checkbox" id="appPicOn" onchange="saveAppToggle()">
            <span class="slider"></span>
          </label>
        </div>
        <div class="sep"></div>
        <div class="section-head">
          <div>
            <div class="eyebrow">Picture</div>
            <h2>Image library</h2>
            <p class="note">Your own images on the Pulse. Up to 24 images; each one is cropped to the centre and resized to 240x240 in your browser before it is sent.</p>
          </div>
          <div class="chip"><span>Images</span><b id="picCount">0</b></div>
        </div>

        <div class="toggle-row">
          <label for="picAuto">Auto display</label>
          <label class="toggle">
            <input type="checkbox" id="picAuto" onchange="savePicAuto()">
            <span class="slider"></span>
          </label>
        </div>
        <div class="note">When on, the images take turns every interval. When off, the Pulse stays on the current image and a short touch shows the next one.</div>

        <div class="grid2" style="margin-top:12px">
          <label class="pair" id="picIntervalPair">
            <span>Interval (seconds)</span>
            <input class="field" type="number" id="picInterval" min="5" max="3600" value="30">
            <div class="note">Time on screen for each image, from 5 to 3600 seconds.</div>
          </label>
          <label class="pair">
            <span>Transition</span>
            <select class="select" id="picTransition">
              <option value="fade">Fade</option>
              <option value="none">None</option>
            </select>
            <div class="note">Fade dims the screen, shows the next image and brings the brightness back.</div>
          </label>
        </div>
        <div class="actions-row" style="margin-top:0">
          <button class="btn" onclick="savePicSettings()">Save Picture</button>
        </div>

        <div class="sep"></div>

        <div class="pair">
          <span>Storage</span>
          <div class="meter"><i id="picMeter"></i></div>
          <div class="coords-note" id="picSpace">-</div>
        </div>

        <div class="upload-area" onclick="$('picFiles').click()">
          <input type="file" id="picFiles" accept="image/*" multiple onchange="picUpload(this)">
          <svg width="32" height="32" fill="none" stroke="currentColor" stroke-width="1.5" viewBox="0 0 24 24" style="color:var(--muted)"><path stroke-linecap="round" d="M12 16V8m0 0-3 3m3-3 3 3"/><rect x="3" y="3" width="18" height="18" rx="4"/></svg>
          <p>Click to add images (you can pick several)</p>
        </div>
        <div class="pic-progress hidden" id="picProgress"><div class="meter"><i id="picProgressBar"></i></div><span id="picProgressText"></span></div>
        <ul class="pic-msgs" id="picMsgs"></ul>

        <div class="pic-grid" id="picGrid"></div>
        <p class="note hidden" id="picEmpty">No images yet.</p>
      </div>
    </div>

    <!-- Home Assistant -->
    <div id="appview-ha" class="hidden">
      <div class="panel">
        <div class="toggle-row with-open">
          <label for="appHaOn">Enable Home Assistant</label>
          <button class="soft open-btn" id="openBtn-ha" onclick="openAppHere(2)">Open</button>
          <label class="toggle">
            <input type="checkbox" id="appHaOn" onchange="saveAppToggle()">
            <span class="slider"></span>
          </label>
        </div>
        <div class="toggle-row" style="margin-top:12px">
          <label for="haStay">Stay on Home Assistant</label>
          <label class="toggle">
            <input type="checkbox" id="haStay" onchange="saveHaStay()">
            <span class="slider"></span>
          </label>
        </div>
        <div class="note">When on, the screen stays on Home Assistant and does not switch to Claude when usage changes.</div>
        <div class="sep"></div>
        <div class="section-head">
          <div>
            <div class="eyebrow">Home Assistant</div>
            <h2>HACS Display</h2>
            <p class="note">Compatible with geekmagic-hacs. Register this device IP in Home Assistant to push images.</p>
          </div>
          <div class="chip"><span>Image</span><b id="haStatus">-</b></div>
        </div>
        <div class="chip-row" style="margin-bottom:16px">
          <div class="chip"><span>Endpoint</span><b id="haEndpoint">-</b></div>
        </div>
        <p class="note" style="margin-bottom:0">Add this device in the geekmagic-hacs integration using the IP shown above. Home Assistant will push images automatically via <code>/doUpload</code>.</p>
        <div class="sep"></div>
        <div class="section-head">
          <div>
            <div class="eyebrow">Alerts · Optional</div>
            <h2>Alerts on any screen</h2>
            <p class="note">Without this, geekmagic.notify alerts only show if the Pulse is already on Home Assistant. With it, the Pulse jumps to the alert from any screen and then goes back to where it was.</p>
          </div>
        </div>
        <div class="ha-step"><p>1. Add to configuration.yaml, then restart Home Assistant</p><button class="soft" onclick="copyCmd('haAlertRest',this)">Copy</button></div>
        <pre class="ha-code"><code id="haAlertRest">-</code></pre>
        <div class="ha-step"><p>2. In your automation or script, call it right before the notify</p><button class="soft" onclick="copyCmd('haAlertScript',this)">Copy</button></div>
        <pre class="ha-code"><code id="haAlertScript">-</code></pre>
        <div class="tips">
          <b>Tips</b>
          <ul>
            <li>Use the same number of seconds in <code>s</code> and <code>duration</code>: it is how long the alert stays on screen.</li>
            <li>Values in amber are examples. In the visual editor, choose your Pulse as the device.</li>
            <li>To see a <code>device_id</code>: Settings → Devices &amp; services → Devices → your Pulse. It is the last part of the page address.</li>
            <li>Give the Pulse a fixed IP in your router, so this address does not change.</li>
          </ul>
        </div>
      </div>
    </div>

    <!-- Ticker -->
    <div id="appview-ticker" class="hidden">
      <div class="panel">
        <div class="toggle-row with-open">
          <label for="appTickerOn">Enable Ticker</label>
          <button class="soft open-btn" id="openBtn-ticker" onclick="openAppHere(4)">Open</button>
          <label class="toggle">
            <input type="checkbox" id="appTickerOn" onchange="saveAppToggle()">
            <span class="slider"></span>
          </label>
        </div>
        <div class="sep"></div>
        <div class="section-head">
          <div>
            <div class="eyebrow">Ticker</div>
            <h2>Crypto, stock and currency prices</h2>
            <p class="note">Up to 9 rows, 3 per screen: a short touch on the Pulse shows the next page. Crypto: a symbol such as BTC or ETH, or a CoinGecko id such as render-token. Stocks: a symbol such as AAPL (or SAN.MC with Yahoo). Currency: a pair such as EUR/MXN or USD/ARS. The label is an optional short name for the screen.</p>
          </div>
        </div>
        <div id="tkRows"></div>
        <div class="tk-warn hidden" id="tkBad" style="margin-bottom:8px"></div>
        <div class="tk-warn hidden" id="tkFxBad" style="margin-bottom:8px"></div>
        <div class="note hidden" id="tkFxHelp" style="margin:0 0 10px">
          <div>Currency: General works with any two ISO codes and updates once a day. DolarApi has the US dollar in Argentina, Venezuela, Mexico, Chile, Bolivia, Uruguay, Colombia and Brazil, with its type and buy or sell, at most every 3 hours.</div>
          <div style="margin-top:4px">General: <a href="https://www.exchangerate-api.com" target="_blank" rel="noopener" translate="no">Rates By Exchange Rate API</a> (backup: <a href="https://github.com/fawazahmed0/exchange-api" target="_blank" rel="noopener">currency-api</a>). DolarApi: <a href="https://dolarapi.com" target="_blank" rel="noopener">dolarapi.com</a>.</div>
        </div>
        <div class="grid2" style="margin-top:8px">
          <label class="pair">
            <span>Crypto currency</span>
            <select class="select" id="tkCurrency"><option value="eur">EUR</option><option value="usd">USD</option></select>
          </label>
          <label class="pair">
            <span>Stock source</span>
            <select class="select" id="tkSource" onchange="tkRenderSource()"><option value="alphavantage">Alpha Vantage</option><option value="yahoo">Yahoo (experimental)</option></select>
          </label>
        </div>
        <div class="grid2" style="margin-top:8px">
          <label class="pair">
            <span>Change page automatically</span>
            <select class="select" id="tkRotate"><option value="0">Off</option><option value="10">Every 10 s</option><option value="20">Every 20 s</option><option value="30">Every 30 s</option><option value="60">Every minute</option></select>
          </label>
        </div>
        <div id="tkAvBox" style="margin-top:14px">
          <label class="pair">
            <span>Alpha Vantage key</span>
            <input class="field" type="password" id="tkKey" autocomplete="off" placeholder="Paste your key to save it">
          </label>
          <div class="tk-keyrow">
            <span class="note" id="tkKeyState">No key saved</span>
            <button class="ghost hidden" id="tkKeyDel" style="min-height:30px;padding:0 12px;font-size:12px" onclick="tkDelKey()">Remove key</button>
          </div>
          <div class="note hidden" id="tkAvShare" style="margin-bottom:8px"></div>
          <div class="note">Get a free key at <a href="https://www.alphavantage.co/support/#api-key" target="_blank" rel="noopener">alphavantage.co</a>. The free key gives the previous day's close, up to 25 requests a day, and does not cover the Madrid stock exchange.</div>
        </div>
        <div id="tkYahooBox" class="hidden" style="margin-top:14px">
          <div class="tk-warn">Unofficial source, for personal use only. It may stop working at any time.</div>
          <label class="tk-check"><input type="checkbox" id="tkYahooOk"> I understand and want to use it</label>
        </div>
        <div class="actions-row" style="margin-top:16px">
          <span class="note" id="tkAttrib">Data: CoinGecko, Alpha Vantage</span>
          <button class="btn" onclick="tkSave()">Save Ticker</button>
        </div>
      </div>
    </div>

    <!-- Focus -->
    <!-- Gráfica cripto -->
    <div id="appview-chart" class="hidden">
      <div class="panel">
        <div class="toggle-row with-open">
          <label for="appChartOn">Enable Crypto chart</label>
          <button class="soft open-btn" id="openBtn-chart" onclick="openAppHere(6)">Open</button>
          <label class="toggle">
            <input type="checkbox" id="appChartOn" onchange="saveAppToggle()">
            <span class="slider"></span>
          </label>
        </div>
        <div class="sep"></div>
        <div class="section-head">
          <div>
            <div class="eyebrow">Crypto chart</div>
            <h2>Crypto candles</h2>
            <p class="note">Up to 6 coins, one per screen: a short touch on the Pulse shows the next one and a long touch opens the menu. Type the code (BTC, ETH, SOL...).</p>
          </div>
        </div>
        <div class="tk-row" id="grCoins"></div>
        <datalist id="grCoinList"><option value="BTC"><option value="ETH"><option value="SOL"><option value="BNB"><option value="XRP"><option value="ADA"><option value="DOGE"><option value="TRX"><option value="AVAX"><option value="LINK"><option value="DOT"><option value="LTC"><option value="BCH"><option value="XLM"><option value="SHIB"><option value="UNI"><option value="ATOM"><option value="NEAR"><option value="SUI"><option value="PEPE"><option value="TON"><option value="POL"></datalist>
        <div class="grid2" style="margin-top:8px">
          <label class="pair">
            <span>Currency</span>
            <select class="select" id="grQuote"><option value="EUR">EUR</option><option value="USDT">USDT</option></select>
          </label>
          <label class="pair">
            <span>Candles</span>
            <select class="select" id="grInterval"><option value="1h">1 hour (last 24 h)</option><option value="4h">4 hours (last 5 days)</option><option value="1d">1 day (last 30 days)</option></select>
          </label>
        </div>
        <div class="grid2" style="margin-top:8px">
          <label class="pair">
            <span>Change coin automatically</span>
            <select class="select" id="grRotate"><option value="0">Off</option><option value="10">Every 10 s</option><option value="20">Every 20 s</option><option value="30">Every 30 s</option><option value="60">Every minute</option></select>
          </label>
        </div>
        <div class="tk-warn hidden" id="grMsg" style="margin-top:12px"></div>
        <div class="actions-row" style="margin-top:16px">
          <span class="note">Data: Binance (public market data)</span>
          <button class="btn" onclick="grSave()">Save Crypto chart</button>
        </div>
      </div>
    </div>

    <div id="appview-focus" class="hidden">
      <div class="panel">
        <div class="toggle-row with-open">
          <label for="appFocusOn">Enable Focus</label>
          <button class="soft open-btn" id="openBtn-focus" onclick="openAppHere(5)">Open</button>
          <label class="toggle">
            <input type="checkbox" id="appFocusOn" onchange="saveAppToggle()">
            <span class="slider"></span>
          </label>
        </div>
        <div class="sep"></div>
        <div class="section-head">
          <div>
            <div class="eyebrow">Focus</div>
            <h2>Focus timer</h2>
            <p class="note">Choose a time on the Pulse with a short touch and start it with a long touch. While it runs, a short touch pauses or resumes and a long touch stops it. At the end it shows "Done!" and counts down the break. During focus and the break the Pulse does not switch to Claude; Home Assistant alerts still show and the countdown keeps going.</p>
          </div>
        </div>
        <div class="grid2">
          <label class="pair">
            <span>Starting time (minutes)</span>
            <input class="field" type="number" id="fxDefault" min="1" max="180" value="25">
            <div class="note">Shown first when you open Focus, from 1 to 180.</div>
          </label>
          <label class="pair">
            <span>Break (minutes)</span>
            <input class="field" type="number" id="fxBreak" min="0" max="60" value="5">
            <div class="note">0 = no break, up to 60.</div>
          </label>
        </div>
        <label class="pair" style="margin-top:12px">
          <span>Times to choose (minutes)</span>
          <input class="field" id="fxTimes" value="15, 25, 45, 60" autocomplete="off" inputmode="numeric">
          <div class="note">Up to 6, separated by commas, each from 1 to 180.</div>
        </label>
        <div class="actions-row" style="margin-top:16px">
          <button class="btn" onclick="fxSave()">Save Focus</button>
        </div>
      </div>
    </div>
  </div>

</div>

<!-- ===== AP MODE SETUP (solo cuando d.ap es true) ===== -->
<div id="apSetup">
  <div class="ap-brand"><svg class="logo" viewBox="14 0 132 112" width="24" height="20" aria-hidden="true" focusable="false"><path d="M80 100 C26 66 18 38 38 20 C54 8 72 14 80 30 C88 14 106 8 122 20 C142 38 134 66 80 100 Z" fill="#0c0e1a" stroke="#E69500" stroke-width="10" stroke-linejoin="round"/><rect x="58" y="34" width="12" height="22" rx="6" fill="#7df0ff"/><rect x="90" y="34" width="12" height="22" rx="6" fill="#7df0ff"/></svg> <span class="prodName">Latiddo</span><div class="lang-sel" role="group" aria-label="Language"><button type="button" data-lang="en" lang="en" onclick="setLang('en')">EN</button><button type="button" data-lang="es" lang="es" onclick="setLang('es')">ES</button></div></div>

  <div class="ap-card">
    <h1>AP Mode Setup</h1>
    <p class="ap-text" style="margin:0">Set your city, time zone and Wi-Fi in three quick steps.</p>
    <div class="ap-steps">
      <div class="ap-step active" id="apPill1"><b>1. City</b><span>For the weather</span></div>
      <div class="ap-step" id="apPill2"><b>2. Time</b><span>Choose your time zone</span></div>
      <div class="ap-step" id="apPill3"><b>3. Wi-Fi</b><span>Scan and connect</span></div>
    </div>
  </div>

  <div class="ap-card" id="apStep1">
    <h2>Step 1. Your city</h2>
    <p class="ap-text">Enter a city name for the weather. The time comes from the time zone in step 2.</p>
    <label class="ap-label" for="apCity">City Name</label>
    <input class="ap-input" id="apCity" placeholder="e.g. Madrid" autocomplete="off">
    <div class="ap-presets" id="apPresets"></div>
    <div class="ap-row">
      <button class="ap-ghost" onclick="apSkipCity()">Skip</button>
      <button class="ap-btn" id="apCityBtn" onclick="apSaveCity()">Save City</button>
    </div>
    <p class="ap-hint" style="margin:12px 0 0">Moving on to step 2 also starts a Wi-Fi scan for step 3.</p>
    <div class="ap-saved" id="apCitySaved"></div>
  </div>

  <div class="ap-card hide" id="apStep2">
    <h2>Step 2. Your time zone</h2>
    <p class="ap-text">Choose your time zone. Daylight saving time changes are applied automatically.</p>
    <label class="ap-label" for="apTz">Time zone</label>
    <select class="ap-input" id="apTz"></select>
    <div class="ap-row">
      <button class="ap-ghost" onclick="apSkipTz()">Skip</button>
      <button class="ap-btn" id="apTzBtn" onclick="apSaveTz()">Save Time Zone</button>
    </div>
    <div class="ap-saved" id="apTzSaved"></div>
  </div>

  <div class="ap-card hide" id="apStep3">
    <h2>Step 3. Join Wi-Fi</h2>
    <p class="ap-text">Select a scanned SSID or type one manually. Open Wi-Fi does not need a password. Encrypted Wi-Fi needs at least 8 characters.</p>
    <div class="ap-scan">
      <select class="ap-input" id="apWifi" onchange="apPickWifi()"><option value="">Scan Wi-Fi to list networks</option></select>
      <button class="ap-ghost" id="apScanBtn" onclick="apScanWifi()">Scan Wi-Fi</button>
    </div>
    <label class="ap-label" for="apSsid">SSID</label>
    <input class="ap-input" id="apSsid" placeholder="Wi-Fi name" autocomplete="off">
    <div id="apPwdRow">
      <label class="ap-label" for="apPwd">Password</label>
      <input class="ap-input" id="apPwd" type="password" placeholder="At least 8 characters">
    </div>
    <p class="ap-hint" id="apWifiHelp">Scan Wi-Fi first or type the SSID manually.</p>
    <p class="ap-hint">Saving Wi-Fi will reboot the device and try to connect right away.</p>
    <div class="ap-row">
      <button class="ap-btn" id="apWifiBtn" onclick="apSaveWifi()">Save Wi-Fi And Reboot</button>
    </div>
  </div>

  <div class="ap-card hide" id="apResult">
    <h2>Saved. The device is rebooting now.</h2>
    <p class="ap-text">When the screen shows a new IP address, first reconnect your phone or computer to <b id="apResSsid" translate="no"></b>.</p>
    <div class="ap-url">Then open: http://&lt;IP shown on screen&gt;</div>
  </div>

  <div class="ap-toast" id="apToast"><b id="apToastT"></b><span id="apToastM"></span></div>
</div>

<div class="toast" id="toast"></div>

<script>
const $ = id => document.getElementById(id);

// ===== Idioma (Preferences "lang" del Pulse: "" automático, "en" o "es"). Por defecto, inglés.
// I18N_ES es el ÚNICO sitio con las traducciones: la clave es el texto inglés tal cual, así que
// si falta una se ve el inglés (nunca vacío). Los textos fijos de la página se traducen
// recorriendo el DOM (y vuelven al inglés sin recargar); lo que pone el código pasa por t()
// (admite {variables}) o setT() (se rehace al cambiar de idioma). No se traducen nombres
// (Latiddo, Pulse, Claude, Home Assistant, Focus, Ticker, Picture, Fable), comandos ni rutas. =====
const I18N_ES = {
  "System": "Sistema",
  "Latiddo Pulse website": "Web de Latiddo Pulse",
  "Language": "Idioma",
  "Update available": "Actualización disponible",
  "Install update": "Instalar actualización",
  "Hostname": "Nombre de host",
  "Brightness": "Brillo",
  "Check now": "Comprobar ahora",
  "Checking...": "Comprobando...",
  "Connected": "Conectado",
  "Update available: {v}": "Actualización disponible: {v}",
  "(installed: {v})": "(instalada: {v})",
  "Install firmware {v}? The Pulse will restart.": "¿Instalar el firmware {v}? El Pulse se reiniciará.",
  "Downloading {v}...": "Descargando {v}...",
  "Installing... {p}%": "Instalando... {p}%",
  "Installed. Rebooting...": "Instalado. Reiniciando...",
  "Update failed: {e}": "La actualización ha fallado: {e}",
  "Update failed": "La actualización ha fallado",
  "download failed (HTTP {s})": "la descarga ha fallado (HTTP {s})",
  "the downloaded file has the wrong size": "el archivo descargado no tiene el tamaño correcto",
  "could not send it to the Pulse": "no se ha podido enviar al Pulse",
  "rejected by the Pulse": "el Pulse lo ha rechazado",
  "Firmware updated — rebooting ✓": "Firmware actualizado: reiniciando ✓",
  "Firmware is up to date ✓": "El firmware está al día ✓",
  "Could not check for updates": "No se ha podido comprobar si hay actualizaciones",
  "Could not check for updates ({err})": "No se ha podido comprobar si hay actualizaciones ({err})",
  "Connection error": "Error de conexión",
  "Network": "Red",
  "Wi-Fi configuration": "Configuración Wi-Fi",
  "Save Wi-Fi credentials. Device will reboot to apply.": "Guarda los datos de tu Wi-Fi. El Pulse se reinicia para aplicarlos.",
  "Saving Wi-Fi will reboot.": "Al guardar la Wi-Fi, se reinicia.",
  "Click Here To Select Wi-Fi": "Haz clic para elegir la Wi-Fi",
  "Rescan": "Volver a buscar",
  "Found": "Encontradas",
  "Use a strong 2.4G Wi-Fi signal. 5G is not supported.": "Usa una Wi-Fi de 2,4 GHz con buena señal. La de 5 GHz no es compatible.",
  "Password": "Contraseña",
  "Select or type SSID": "Elige o escribe el SSID",
  "Wi-Fi password": "Contraseña de la Wi-Fi",
  "Save Wi-Fi and reboot.": "Guarda la Wi-Fi y reinicia.",
  "Save Wi-Fi": "Guardar Wi-Fi",
  "Scanning...": "Buscando redes...",
  "Select Wi-Fi": "Elige la Wi-Fi",
  "Found {n} networks": "{n} redes encontradas",
  "Enter SSID": "Escribe el SSID",
  "Wi-Fi saved — rebooting...": "Wi-Fi guardada: reiniciando...",
  "Error saving Wi-Fi": "Error al guardar la Wi-Fi",
  "Display": "Pantalla",
  "Adjust the display brightness. Saves automatically.": "Ajusta el brillo de la pantalla. Se guarda solo.",
  "Brightness saved ✓": "Brillo guardado ✓",
  "Touch": "Táctil",
  "Touch sensor on GPIO 32. Automatic detects a TTP223 module or a plain wire. Saves automatically.": "Sensor táctil en el GPIO 32. Automático detecta un módulo TTP223 o un cable. Se guarda solo.",
  "In use": "En uso",
  "Automatic": "Automático",
  "Touch saved ✓": "Táctil guardado ✓",
  "Could not save the touch mode": "No se pudo guardar el modo del táctil",
  "Screensaver": "Salvapantallas",
  "Status": "Estado",
  "On": "Activado",
  "Off": "Desactivado",
  "Enable screensaver": "Activar salvapantallas",
  "When on, the Pulse shows the idle screen after the timeout with no change in your Claude usage. When off, it stays on the screen it is on.": "Si está activado, el Pulse pasa a la pantalla de reposo cuando tu uso de Claude no cambia durante el tiempo de espera. Si está desactivado, se queda en la pantalla en la que esté.",
  "Idle screen": "Pantalla de reposo",
  "Clock": "Reloj",
  "Add images in Apps → Picture first": "Primero añade imágenes en Apps → Picture",
  "Turn on Home Assistant in Apps → Home Assistant first": "Primero activa Home Assistant en Apps → Home Assistant",
  "Turn on Ticker in Apps → Ticker first": "Primero activa Ticker en Apps → Ticker",
  "Timeout (minutes)": "Tiempo de espera (minutos)",
  "Minutes without a change in your Claude usage before going back to the idle screen. The Pulse counts from the last change it received, so allow up to 2 extra minutes.": "Minutos sin cambios en tu uso de Claude antes de volver a la pantalla de reposo. El Pulse cuenta desde el último cambio que recibió, así que puede tardar hasta 2 minutos más.",
  "Save Screensaver": "Guardar salvapantallas",
  "Unsaved changes": "Cambios sin guardar",
  "Night mode": "Modo noche",
  "Enable night mode": "Activar modo noche",
  "Between the start and end times (the Pulse's local time) the Pulse sleeps: a heart with closed eyes and low brightness. A touch wakes it for 1 minute. Claude needs you and Home Assistant alerts still show. It does not go to sleep during a Focus session or an alert, or before the time is synced. In the morning it wakes up with a wink and goes back to the app it was showing.": "Entre la hora de inicio y la de fin (hora local del Pulse), el Pulse duerme: un corazón con los ojos cerrados y brillo bajo. Un toque lo despierta 1 minuto. «Claude te necesita» y los avisos de Home Assistant se siguen mostrando. No se duerme durante una sesión de Focus o un aviso, ni antes de tener la hora sincronizada. Por la mañana se despierta con un guiño y vuelve a la app que estaba mostrando.",
  "Start time": "Hora de inicio",
  "End time": "Hora de fin",
  "Night brightness": "Brillo de noche",
  "Save Night mode": "Guardar modo noche",
  "Night mode saved ✓": "Modo noche guardado ✓",
  "Error saving night mode": "Error al guardar el modo noche",
  "Start and end must be different": "El inicio y el fin tienen que ser distintos",
  "Asleep": "Dormido",
  "Awake for {s} s": "Despierto {s} s",
  "Screensaver settings saved ✓": "Salvapantallas guardado ✓",
  "Error saving screensaver settings": "Error al guardar el salvapantallas",
  "Startup": "Inicio",
  "Startup app and controls": "App de inicio y controles",
  "Choose which app opens on boot and enable or disable each app.": "Elige qué app se abre al arrancar y activa o desactiva cada app.",
  "Auto Start App": "App al arrancar",
  "Always on": "Siempre activada",
  "Open": "Abrir",
  "Turn apps on or off in their tab under Apps. The startup list only shows apps that are on.": "Activa o desactiva cada app en su pestaña de Apps. La lista de inicio solo muestra las apps activadas.",
  "Save startup app.": "Guarda la app de inicio.",
  "Save Startup": "Guardar inicio",
  "App opened ✓": "App abierta ✓",
  "Turn it on first": "Actívala primero",
  "{app} is off": "{app} está desactivada",
  "Error opening app": "Error al abrir la app",
  "Startup saved ✓": "Inicio guardado ✓",
  "Error saving startup": "Error al guardar el inicio",
  "Clock: on": "Reloj: activado",
  "{app}: on": "{app}: activada",
  "{app}: off": "{app}: desactivada",
  "Apps saved ✓": "Apps guardadas ✓",
  "Error saving apps": "Error al guardar las apps",
  "Actions": "Acciones",
  "Reboot, reset, and update": "Reiniciar, restablecer y actualizar",
  "Manage device firmware and configuration.": "Gestiona el firmware y la configuración del Pulse.",
  "Reboot": "Reiniciar",
  "Restart the device.": "Reinicia el Pulse.",
  "Reset Wi-Fi": "Borrar Wi-Fi",
  "Erase Wi-Fi only. The Pulse restarts in setup mode. Everything else is kept.": "Borra solo la Wi-Fi. El Pulse se reinicia en modo de configuración. Todo lo demás se conserva.",
  "Factory Reset": "Restablecer de fábrica",
  "Erase everything: Wi-Fi, settings, keys and images. The firmware stays.": "Borra todo: Wi-Fi, ajustes, claves e imágenes. El firmware se queda.",
  "Firmware Update (OTA)": "Actualizar firmware (OTA)",
  "Upload a compiled .bin file.": "Sube un archivo .bin compilado.",
  "Click to select .bin file": "Haz clic para elegir el archivo .bin",
  "Upload Firmware": "Subir firmware",
  "Original firmware": "Firmware original",
  "Go back to the GeekMagic firmware: download the latest .zip, unzip it and upload the .bin in Firmware Update.": "Vuelve al firmware de GeekMagic: descarga el último .zip, descomprímelo y sube el .bin en Actualizar firmware.",
  "GeekMagic firmware": "Firmware de GeekMagic",
  "Reboot the device?": "¿Reiniciar el Pulse?",
  "Rebooting...": "Reiniciando...",
  "Reset Wi-Fi? The Pulse forgets its Wi-Fi and restarts in setup mode. Everything else is kept.": "¿Borrar la Wi-Fi? El Pulse olvida su Wi-Fi y se reinicia en modo de configuración. Todo lo demás se conserva.",
  "Wi-Fi erased — restarting in setup mode...": "Wi-Fi borrada: reiniciando en modo de configuración...",
  "Error resetting Wi-Fi": "Error al borrar la Wi-Fi",
  "Factory Reset erases everything: Wi-Fi, settings, keys and images. The firmware stays.\n\nType RESET to confirm.": "Restablecer de fábrica borra todo: Wi-Fi, ajustes, claves e imágenes. El firmware se queda.\n\nEscribe RESET para confirmar.",
  "Nothing erased: type RESET to confirm": "No se ha borrado nada: escribe RESET para confirmar",
  "Erasing everything — restarting in setup mode...": "Borrando todo: reiniciando en modo de configuración...",
  "Error: nothing was erased": "Error: no se ha borrado nada",
  "Uploading...": "Subiendo...",
  "Done ✓": "Listo ✓",
  "Upload error: {e}": "Error al subir: {e}",
  "Upload failed": "La subida ha fallado",
  "Clock & Weather": "Reloj y tiempo",
  "Time zone and city for the clock and its weather.": "Zona horaria y ciudad para el reloj y su tiempo.",
  "Timezone": "Zona horaria",
  "City": "Ciudad",
  "City name in English (e.g. Lisbon, Munich)": "Ciudad en inglés (p. ej. Lisbon, Munich)",
  "Search": "Buscar",
  "Used for the weather on the clock.": "Se usa para el tiempo del reloj.",
  "Search in English. Example: Lisbon, not Lisboa.": "Busca en inglés. Por ejemplo: Lisbon, no Lisboa.",
  "No city configured": "No hay ninguna ciudad",
  "12-hour clock": "Reloj de 12 horas",
  "Shows the time as 1:34 PM instead of 13:34.": "Muestra la hora como 1:34 PM en lugar de 13:34.",
  "Date format": "Formato de fecha",
  "D/M/YYYY (21/5/2026)": "D/M/AAAA (21/5/2026)",
  "M/D/YYYY (5/21/2026)": "M/D/AAAA (5/21/2026)",
  "YYYY-MM-DD (2026-05-21)": "AAAA-MM-DD (2026-05-21)",
  "Set city to enable weather.": "Pon una ciudad para ver el tiempo.",
  "Save Clock": "Guardar reloj",
  "Enter a city name": "Escribe el nombre de una ciudad",
  "Searching...": "Buscando ciudad...",
  "No results. Try the English name (e.g. Lisbon, Munich, Seville).": "Sin resultados. Prueba con el nombre en inglés (p. ej. Lisbon, Munich, Seville).",
  "Select a city from the list": "Elige una ciudad de la lista",
  "Found {n} results": "{n} resultados",
  "Clock settings saved ✓": "Reloj guardado ✓",
  "Error saving clock settings": "Error al guardar el reloj",
  "Etc (advanced)": "Etc (avanzado)",
  "Timezone {tz} is not in the list. Choose the closest one.": "La zona horaria {tz} no está en la lista. Elige la más cercana.",
  "Claude is off. Turn it on to show your usage.": "Claude está desactivado. Actívalo para ver tu uso.",
  "Enable Claude": "Activar Claude",
  "Claude Usage": "Uso de Claude",
  "Usage limits": "Límites de uso",
  "A bridge script on your computer sends your Claude usage limits to this device. The device counts down to each reset on its own between updates.": "Un script puente en tu ordenador envía tus límites de uso de Claude a este Pulse. Entre envíos, el Pulse sigue por su cuenta la cuenta atrás de cada reinicio.",
  "Device": "Dispositivo",
  "Last update": "Último envío",
  "Session": "Sesión",
  "Weekly": "Semanal",
  "Session resets in": "La sesión se reinicia en",
  "Weekly resets in": "El límite semanal se reinicia en",
  "Waiting": "Esperando",
  "Active": "Activo",
  "Stale": "Sin datos recientes",
  "now": "ahora",
  "never": "nunca",
  "just now": "ahora mismo",
  "{n} min ago": "hace {n} min",
  "{n}h ago": "hace {n} h",
  "Bridge update available. Run the installer again:": "Actualización del puente disponible. Vuelve a ejecutar el instalador:",
  "Bridge update available (v{from} → v{to}). Run the installer again:": "Actualización del puente disponible (v{from} → v{to}). Vuelve a ejecutar el instalador:",
  "Copy": "Copiar",
  "Copied": "Copiado",
  "Select and copy": "Selecciónalo y cópialo",
  "Bridge version unknown — reinstall to get the latest.": "Versión del puente desconocida: reinstálalo para tener la última.",
  "Show Claude when usage changes": "Mostrar Claude cuando cambie el uso",
  "When your Claude usage changes, the Pulse switches to this screen from the idle screen, from Ticker, or from Home Assistant (unless \"Stay on Home Assistant\" is on). It never switches while you are in the menu.": "Cuando cambia tu uso de Claude, el Pulse pasa a esta pantalla desde la pantalla de reposo, desde Ticker o desde Home Assistant (salvo con \"Quedarse en Home Assistant\" activado). Nunca cambia mientras estás en el menú.",
  "Auto-switch saved ✓": "Cambio automático guardado ✓",
  "Show Fable": "Mostrar Fable",
  "Shows your Fable weekly limit on the Claude screen, when your plan has it.": "Muestra tu límite semanal de Fable en la pantalla de Claude, si tu plan lo tiene.",
  "Show Fable on ✓": "Mostrar Fable: activado ✓",
  "Show Fable off ✓": "Mostrar Fable: desactivado ✓",
  "Error saving Show Fable": "Error al guardar Mostrar Fable",
  "Live status": "Estado en directo",
  "Shows when Claude Code is working, needs you or is done. It only works with Claude Code, not with the claude.ai chat, and it needs the bridge installed with": "Muestra cuándo Claude Code está trabajando, te necesita o ha terminado. Solo funciona con Claude Code, no con el chat de claude.ai, y necesita el puente instalado con",
  "(the installer asks). Only the event name, a short session id, a short id of your computer and the time reach the Pulse: never your prompts, files or tool output.": "(el instalador lo pregunta). Al Pulse solo llegan el nombre del evento, un id corto de la sesión, un id corto de tu ordenador y la hora: nunca tus prompts, tus archivos ni la salida de las herramientas.",
  "Now": "Ahora",
  "Working": "Trabajando",
  "Needs you": "Te necesita",
  "Done": "Listo",
  "Idle": "En reposo",
  "Claude Code status": "Estado de Claude Code",
  "\"Claude Code: working / needs you / done\" on the Claude screen and at the bottom of the clock.": "\"Claude Code: trabajando / te necesita / listo\" en la pantalla de Claude y abajo en el reloj.",
  "Full-screen alert when Claude needs you": "Aviso a pantalla completa cuando Claude te necesita",
  "\"Claude needs you\" over any screen, until Claude Code goes on or you touch the button. Never during a Focus session or in the menu: there, a small dot in the corner.": "\"Claude te necesita\" sobre cualquier pantalla, hasta que Claude Code sigue o tocas el botón. Nunca durante una sesión de Focus ni en el menú: ahí sale un punto pequeño en la esquina.",
  "Show Done": "Mostrar Listo",
  "A short \"Done\" screen (about 4 s) when Claude Code finishes. Not during Focus.": "Una pantalla breve de \"Listo\" (unos 4 s) cuando Claude Code termina. No durante Focus.",
  "Full-screen alert": "Aviso a pantalla completa",
  "{x} on ✓": "{x}: activado ✓",
  "{x} off ✓": "{x}: desactivado ✓",
  "Error saving {x}": "Error al guardar: {x}",
  "Setup": "Configuración",
  "How to connect Claude usage": "Cómo conectar tu uso de Claude",
  "Shows your Claude usage on this device.": "Muestra tu uso de Claude en este Pulse.",
  "Before step 1, the computer where you use Claude needs:": "Antes del paso 1, el ordenador donde usas Claude necesita:",
  "Claude Code installed and signed in with your claude.ai account.": "Claude Code instalado y con la sesión iniciada con tu cuenta de claude.ai.",
  "Python 3 (3.8 or newer).": "Python 3 (3.8 o posterior).",
  "If one is missing, the installer says so. On Windows it offers to install Python and Claude Code; on macOS / Linux it offers to install Claude Code and tells you how to install Python. It only installs something if you type y.": "Si falta algo, el instalador te lo dice. En Windows te ofrece instalar Python y Claude Code; en macOS / Linux te ofrece instalar Claude Code y te indica cómo instalar Python. Solo instala algo si escribes s.",
  "Press Win+R, type powershell and press Enter. You don't need administrator rights.": "Pulsa Win+R, escribe powershell y pulsa Enter. No necesitas permisos de administrador.",
  "Click Copy below, paste it into the PowerShell window (right-click or Ctrl+V) and press Enter.": "Haz clic en Copiar, pégalo en la ventana de PowerShell (clic derecho o Ctrl+V) y pulsa Enter.",
  "First it asks which devices will show your Claude usage (type 1, 2 or 3; Enter accepts the default) and whether to show the Claude Code status ([Y/n]). Then, when it asks \"Continue? [y/N]\", type y and press Enter. Wait for the final message, \"Done. The Pulse will be updated every 2 min.\" Your first reading appears here within 2 minutes.": "Primero pregunta qué aparatos mostrarán tu uso de Claude (escribe 1, 2 o 3; Enter vale) y si mostrar el estado de Claude Code ([S/n]). Después, cuando pregunte \"¿Continuar? [s/N]\", escribe s y pulsa Enter. Espera al mensaje final, \"Hecho. El Pulse se actualizará cada 2 min.\" Tu primer dato sale aquí en menos de 2 minutos.",
  "If Python 3 is missing, the installer offers to install it with winget (type y). If that does not work, install Python 3 from python.org (tick \"Add python.exe to PATH\") or run": "Si falta Python 3, el instalador te ofrece instalarlo con winget (escribe s). Si eso no funciona, instala Python 3 desde python.org (marca \"Add python.exe to PATH\") o ejecuta",
  ". Then open a new PowerShell window and run the command again.": ". Después abre una ventana nueva de PowerShell y vuelve a ejecutar el comando.",
  "Open Terminal (macOS: press Cmd+Space, type \"Terminal\" and press Enter).": "Abre Terminal (macOS: pulsa Cmd+Espacio, escribe \"Terminal\" y pulsa Enter).",
  "Click Copy below, paste the command and press Enter. First it asks which devices will show your Claude usage (type 1, 2 or 3; Enter accepts the default) and whether to show the Claude Code status ([Y/n]). Then, when it asks \"Continue? [y/N]\", type y and press Enter.": "Haz clic en Copiar, pega el comando y pulsa Enter. Primero pregunta qué aparatos mostrarán tu uso de Claude (escribe 1, 2 o 3; Enter vale) y si mostrar el estado de Claude Code ([S/n]). Después, cuando pregunte \"¿Continuar? [s/N]\", escribe s y pulsa Enter.",
  "Advanced": "Avanzado",
  "Use this if you prefer not to run a command that downloads code, or if you want to use your own copy of the scripts.": "Usa esto si prefieres no ejecutar un comando que descarga código o si quieres usar tu propia copia de los scripts.",
  "Make a folder (for example": "Crea una carpeta (por ejemplo",
  "in Documents) and save both scripts in it: right-click each link and choose Save link as.": "en Documentos) y guarda en ella los dos scripts: clic derecho en cada enlace y elige Guardar enlace como.",
  "and": "y",
  "Open PowerShell there: click the address bar of the Explorer window, type powershell and press Enter.": "Abre PowerShell ahí: haz clic en la barra de direcciones del Explorador, escribe powershell y pulsa Enter.",
  "Click Copy, paste it into PowerShell and press Enter. First it asks which devices will show your Claude usage (type 1, 2 or 3; Enter accepts the default) and whether to show the Claude Code status ([Y/n]). Then, when it asks \"Continue? [y/N]\", type y and press Enter.": "Haz clic en Copiar, pégalo en PowerShell y pulsa Enter. Primero pregunta qué aparatos mostrarán tu uso de Claude (escribe 1, 2 o 3; Enter vale) y si mostrar el estado de Claude Code ([S/n]). Después, cuando pregunte \"¿Continuar? [s/N]\", escribe s y pulsa Enter.",
  "Wait for \"Done. The Pulse will be updated every 2 min.\" Your first reading appears here within 2 minutes.": "Espera a \"Hecho. El Pulse se actualizará cada 2 min.\" Tu primer dato sale aquí en menos de 2 minutos.",
  "Make a folder and save both scripts in it: right-click each link and choose Save link as (or Download Linked File).": "Crea una carpeta y guarda en ella los dos scripts: clic derecho en cada enlace y elige Guardar enlace como (o Descargar archivo enlazado).",
  "Open Terminal in that folder (macOS: right-click the folder > New Terminal at Folder).": "Abre Terminal en esa carpeta (macOS: clic derecho en la carpeta > Nuevo terminal en la carpeta).",
  "Click Copy, paste it into Terminal and press Enter. First it asks which devices will show your Claude usage (type 1, 2 or 3; Enter accepts the default) and whether to show the Claude Code status ([Y/n]). Then, when it asks \"Continue? [y/N]\", type y and press Enter.": "Haz clic en Copiar, pégalo en Terminal y pulsa Enter. Primero pregunta qué aparatos mostrarán tu uso de Claude (escribe 1, 2 o 3; Enter vale) y si mostrar el estado de Claude Code ([S/n]). Después, cuando pregunte \"¿Continuar? [s/N]\", escribe s y pulsa Enter.",
  "Add": "Añade",
  "to any of these commands to also show the limits in the Claude Code status line.": "a cualquiera de estos comandos para ver también los límites en la línea de estado de Claude Code.",
  "To uninstall, run inside the bridge folder:": "Para desinstalarlo, ejecuta dentro de la carpeta del puente:",
  "Enable Picture": "Activar Picture",
  "Image library": "Biblioteca de imágenes",
  "Your own images on the Pulse. Up to 24 images; each one is cropped to the centre and resized to 240x240 in your browser before it is sent.": "Tus propias imágenes en el Pulse. Hasta 24; tu navegador recorta cada una por el centro y la reduce a 240x240 antes de enviarla.",
  "Images": "Imágenes",
  "Auto display": "Pase automático",
  "When on, the images take turns every interval. When off, the Pulse stays on the current image and a short touch shows the next one.": "Si está activado, las imágenes van pasando cada intervalo. Si está desactivado, el Pulse se queda en la imagen actual y un toque corto muestra la siguiente.",
  "Interval (seconds)": "Intervalo (segundos)",
  "Time on screen for each image, from 5 to 3600 seconds.": "Tiempo en pantalla de cada imagen, de 5 a 3600 segundos.",
  "Transition": "Transición",
  "Fade": "Fundido",
  "None": "Ninguna",
  "Fade dims the screen, shows the next image and brings the brightness back.": "Fundido atenúa la pantalla, muestra la siguiente imagen y recupera el brillo.",
  "Save Picture": "Guardar Picture",
  "Storage": "Almacenamiento",
  "Click to add images (you can pick several)": "Haz clic para añadir imágenes (puedes elegir varias)",
  "No images yet.": "Aún no hay imágenes.",
  "{n} of {max} images · {free} available for images": "{n} de {max} imágenes · {free} libres para imágenes",
  "Image {nn}": "Imagen {nn}",
  "Delete": "Borrar",
  "not an image this browser can open": "no es una imagen que este navegador pueda abrir",
  "could not read the image": "no se ha podido leer la imagen",
  "could not make it smaller than 150 KB": "no se ha podido dejar por debajo de 150 KB",
  "Image {i} of {n}: {name}": "Imagen {i} de {n}: {name}",
  "connection error": "error de conexión",
  "{name}: added ({size})": "{name}: añadida ({size})",
  "{ok} of {n} images added": "{ok} de {n} imágenes añadidas",
  "1 image added ✓": "1 imagen añadida ✓",
  "{n} images added ✓": "{n} imágenes añadidas ✓",
  "Delete image {nn}?": "¿Borrar la imagen {nn}?",
  "Image deleted ✓": "Imagen borrada ✓",
  "Error deleting image": "Error al borrar la imagen",
  "Auto display on ✓": "Pase automático activado ✓",
  "Auto display off ✓": "Pase automático desactivado ✓",
  "Error saving Auto display": "Error al guardar el pase automático",
  "Picture settings saved ✓": "Picture guardado ✓",
  "Error saving Picture settings": "Error al guardar Picture",
  "empty body": "envío vacío",
  "image larger than 150 KB": "imagen de más de 150 KB",
  "limit of 24 images reached": "ya hay 24 imágenes, el máximo",
  "not enough space (1 MB is always kept free)": "no hay espacio (siempre se deja 1 MB libre)",
  "could not create the file": "no se ha podido crear el archivo",
  "not a JPEG file (it must start with FF D8)": "no es un archivo JPEG (debe empezar por FF D8)",
  "progressive JPEG is not supported: save it as a standard (baseline) JPEG": "los JPEG progresivos no son compatibles: guárdalo como JPEG estándar (baseline)",
  "unsupported or damaged JPEG": "JPEG no compatible o dañado",
  "write failed (storage full?)": "error al escribir (¿almacenamiento lleno?)",
  "upload interrupted": "subida interrumpida",
  "no data": "sin datos",
  "Enable Home Assistant": "Activar Home Assistant",
  "Stay on Home Assistant": "Quedarse en Home Assistant",
  "When on, the screen stays on Home Assistant and does not switch to Claude when usage changes.": "Si está activado, la pantalla se queda en Home Assistant y no cambia a Claude cuando cambia el uso.",
  "HACS Display": "Pantalla HACS",
  "Compatible with geekmagic-hacs. Register this device IP in Home Assistant to push images.": "Compatible con geekmagic-hacs. Registra la IP de este Pulse en Home Assistant para que le envíe imágenes.",
  "Image": "Imagen",
  "Endpoint": "Dirección",
  "Add this device in the geekmagic-hacs integration using the IP shown above. Home Assistant will push images automatically via": "Añade este Pulse en la integración geekmagic-hacs con la IP de arriba. Home Assistant le enviará las imágenes solo, a través de",
  "Alerts · Optional": "Avisos · Opcional",
  "Alerts on any screen": "Avisos en cualquier pantalla",
  "Without this, geekmagic.notify alerts only show if the Pulse is already on Home Assistant. With it, the Pulse jumps to the alert from any screen and then goes back to where it was.": "Sin esto, los avisos de geekmagic.notify solo se ven si el Pulse ya está en Home Assistant. Con esto, el Pulse salta al aviso desde cualquier pantalla y luego vuelve a donde estaba.",
  "1. Add to configuration.yaml, then restart Home Assistant": "1. Añádelo a configuration.yaml y reinicia Home Assistant",
  "2. In your automation or script, call it right before the notify": "2. En tu automatización o script, llámalo justo antes del notify",
  "Tips": "Consejos",
  "Use the same number of seconds in": "Usa los mismos segundos en",
  ": it is how long the alert stays on screen.": ": es lo que dura el aviso en pantalla.",
  "Values in amber are examples. In the visual editor, choose your Pulse as the device.": "Los valores en ámbar son ejemplos. En el editor visual, elige tu Pulse como dispositivo.",
  "To see a": "Para ver un",
  ": Settings → Devices & services → Devices → your Pulse. It is the last part of the page address.": ": Ajustes → Dispositivos y servicios → Dispositivos → tu Pulse. Es la última parte de la dirección de la página.",
  "Give the Pulse a fixed IP in your router, so this address does not change.": "Dale al Pulse una IP fija en tu router para que esta dirección no cambie.",
  "Ready": "Lista",
  "No image": "Sin imagen",
  "Stay on Home Assistant on ✓": "Quedarse en Home Assistant: activado ✓",
  "Stay on Home Assistant off ✓": "Quedarse en Home Assistant: desactivado ✓",
  "Error saving Home Assistant": "Error al guardar Home Assistant",
  "Enable Ticker": "Activar Ticker",
  "Crypto chart": "Gráfica cripto",
  "Enable Crypto chart": "Activar Gráfica cripto",
  "Crypto candles": "Velas de criptomonedas",
  "Up to 6 coins, one per screen: a short touch on the Pulse shows the next one and a long touch opens the menu. Type the code (BTC, ETH, SOL...).": "Hasta 6 monedas, una por pantalla: un toque corto en el Pulse pasa a la siguiente y uno largo abre el menú. Escribe el código (BTC, ETH, SOL...).",
  "Coin": "Moneda",
  "Currency": "Divisa",
  "Candles": "Velas",
  "1 hour (last 24 h)": "1 hora (últimas 24 h)",
  "4 hours (last 5 days)": "4 horas (últimos 5 días)",
  "1 day (last 30 days)": "1 día (últimos 30 días)",
  "Change coin automatically": "Cambio de moneda automático",
  "Data: Binance (public market data)": "Datos: Binance (datos públicos de mercado)",
  "Save Crypto chart": "Guardar Gráfica cripto",
  "Crypto chart saved ✓": "Gráfica cripto guardada ✓",
  "Crypto chart saved with warnings": "Gráfica cripto guardada con avisos",
  "Error saving Crypto chart": "Error al guardar Gráfica cripto",
  "add at least one coin": "añade al menos una moneda",
  "Checking on Binance…": "Comprobando en Binance…",
  "{c} has no EUR pair: using {c}/USDT": "{c} no tiene par en EUR: se usa {c}/USDT",
  "Not found on Binance: {c}": "No existe en Binance: {c}",
  "Could not check {c} ({err})": "No se pudo comprobar {c} ({err})",
  "Binance is limiting requests: retrying in {s} s": "Binance limita las peticiones: reintento en {s} s",
  "Crypto, stock and currency prices": "Precios de criptomonedas, acciones y divisas",
  "Up to 9 rows, 3 per screen: a short touch on the Pulse shows the next page. Crypto: a symbol such as BTC or ETH, or a CoinGecko id such as render-token. Stocks: a symbol such as AAPL (or SAN.MC with Yahoo). Currency: a pair such as EUR/MXN or USD/ARS. The label is an optional short name for the screen.": "Hasta 9 filas, 3 por pantalla: un toque corto en el Pulse pasa a la página siguiente. Cripto: un símbolo como BTC o ETH, o un id de CoinGecko como render-token. Acciones: un símbolo como AAPL (o SAN.MC con Yahoo). Divisa: un par como EUR/MXN o USD/ARS. La etiqueta es un nombre corto opcional para la pantalla.",
  "Crypto currency": "Moneda de las cripto",
  "Stock source": "Fuente de las acciones",
  "Alpha Vantage key": "Clave de Alpha Vantage",
  "Paste your key to save it": "Pega tu clave para guardarla",
  "No key saved": "No hay ninguna clave guardada",
  "Key saved (…{tail})": "Clave guardada (…{tail})",
  "Remove key": "Quitar clave",
  "Get a free key at": "Consigue una clave gratis en",
  ". The free key gives the previous day's close, up to 25 requests a day, and does not cover the Madrid stock exchange.": ". La clave gratis da el cierre del día anterior, hasta 25 consultas al día, y no incluye la Bolsa de Madrid.",
  "Unofficial source, for personal use only. It may stop working at any time.": "Fuente no oficial, solo para uso personal. Puede dejar de funcionar en cualquier momento.",
  "I understand and want to use it": "Lo entiendo y quiero usarla",
  "Data: CoinGecko, Alpha Vantage": "Datos: CoinGecko, Alpha Vantage",
  "Data: {src}": "Datos: {src}",
  "Save Ticker": "Guardar Ticker",
  "Symbol": "Símbolo",
  "Label": "Etiqueta",
  "Crypto": "Cripto",
  "Stock": "Acción",
  "Source": "Fuente",
  "Type": "Tipo",
  "Buy or sell": "Compra o venta",
  "Sell": "Venta",
  "Buy": "Compra",
  "Official": "Oficial",
  "Official (in force)": "Oficial (en vigor)",
  "Parallel": "Paralelo",
  "Wholesale": "Mayorista",
  "MEP (Bolsa)": "Bolsa (MEP)",
  "Pair (EUR/MXN)": "Par (EUR/MXN)",
  "No rate for: {p}": "Sin cotización para: {p}",
  "Row {n}: {pair} is not a currency pair. Use two different ISO codes, like EUR/MXN.": "Fila {n}: {pair} no es un par de divisas. Usa dos códigos ISO distintos, como EUR/MXN.",
  "Currency: General works with any two ISO codes and updates once a day. DolarApi has the US dollar in Argentina, Venezuela, Mexico, Chile, Bolivia, Uruguay, Colombia and Brazil, with its type and buy or sell, at most every 3 hours.": "Divisa: General vale para dos códigos ISO cualesquiera y se actualiza una vez al día. DolarApi tiene el dólar en Argentina, Venezuela, México, Chile, Bolivia, Uruguay, Colombia y Brasil, con su tipo y compra o venta, como mucho cada 3 horas.",
  "(backup:": "(reserva:",
  "a currency pair must be two different 3-letter codes, like EUR/MXN": "un par de divisas son dos códigos de 3 letras distintos, como EUR/MXN",
  "DolarApi does not have that pair or type": "DolarApi no tiene ese par o ese tipo",
  "Error saving Ticker": "Error al guardar Ticker",
  "Tick the Yahoo notice to use it": "Marca el aviso de Yahoo para usarla",
  "Ticker saved ✓": "Ticker guardado ✓",
  "Remove the saved Alpha Vantage key?": "¿Quitar la clave de Alpha Vantage guardada?",
  "Key removed ✓": "Clave quitada ✓",
  "the key must be 8-47 letters and digits": "la clave debe tener de 8 a 47 letras y números",
  "accept the Yahoo notice first": "acepta antes el aviso de Yahoo",
  "Not found on CoinGecko: {ids}": "No existe en CoinGecko: {ids}",
  "Page {n}": "Página {n}",
  "Change page automatically": "Cambio de página automático",
  "Every 10 s": "Cada 10 s",
  "Every 20 s": "Cada 20 s",
  "Every 30 s": "Cada 30 s",
  "Every minute": "Cada minuto",
  "With {n} stocks, each one updates about every {h} h: the Pulse makes at most 12 Alpha Vantage requests a day.": "Con {n} acciones, cada una se actualiza más o menos cada {h} h: el Pulse hace como mucho 12 consultas al día a Alpha Vantage.",
  "Did you mean {id} ({name})?": "¿Quisiste decir {id} ({name})?",
  "Enable Focus": "Activar Focus",
  "Focus timer": "Temporizador Focus",
  "Choose a time on the Pulse with a short touch and start it with a long touch. While it runs, a short touch pauses or resumes and a long touch stops it. At the end it shows \"Done!\" and counts down the break. During focus and the break the Pulse does not switch to Claude; Home Assistant alerts still show and the countdown keeps going.": "Elige un tiempo en el Pulse con un toque corto y empiézalo con un toque largo. Mientras corre, un toque corto lo pausa o lo reanuda y uno largo lo para. Al terminar muestra \"Listo\" y la cuenta atrás del descanso. Durante Focus y el descanso el Pulse no cambia a Claude; los avisos de Home Assistant se siguen viendo y la cuenta atrás no se para.",
  "Starting time (minutes)": "Tiempo inicial (minutos)",
  "Shown first when you open Focus, from 1 to 180.": "El que sale primero al abrir Focus, de 1 a 180.",
  "Break (minutes)": "Descanso (minutos)",
  "0 = no break, up to 60.": "0 = sin descanso, hasta 60.",
  "Times to choose (minutes)": "Tiempos para elegir (minutos)",
  "Up to 6, separated by commas, each from 1 to 180.": "Hasta 6, separados por comas, cada uno de 1 a 180.",
  "Save Focus": "Guardar Focus",
  "Starting time: 1 to 180 minutes": "Tiempo inicial: de 1 a 180 minutos",
  "Break: 0 to 60 minutes": "Descanso: de 0 a 60 minutos",
  "Times: up to 6, each from 1 to 180 minutes": "Tiempos: hasta 6, cada uno de 1 a 180 minutos",
  "Focus saved ✓": "Focus guardado ✓",
  "Error saving Focus": "Error al guardar Focus",
  "starting time must be a number": "el tiempo inicial debe ser un número",
  "break must be a number": "el descanso debe ser un número",
  "starting time must be 1 to 180": "el tiempo inicial debe ser de 1 a 180",
  "break must be 0 to 60": "el descanso debe ser de 0 a 60",
  "times: 1 to 6 values": "tiempos: de 1 a 6 valores",
  "times must be numbers": "los tiempos deben ser números",
  "each time must be 1 to 180": "cada tiempo debe ser de 1 a 180",
  "AP Mode Setup": "Primera configuración",
  "Set your city, time zone and Wi-Fi in three quick steps.": "Configura tu ciudad, tu zona horaria y la Wi-Fi en tres pasos rápidos.",
  "1. City": "1. Ciudad",
  "For the weather": "Para el tiempo",
  "2. Time": "2. Hora",
  "Choose your time zone": "Elige tu zona horaria",
  "Scan and connect": "Busca y conecta",
  "Step 1. Your city": "Paso 1. Tu ciudad",
  "Enter a city name for the weather. The time comes from the time zone in step 2.": "Escribe una ciudad para el tiempo. La hora sale de la zona horaria del paso 2.",
  "City Name": "Ciudad",
  "e.g. Madrid": "p. ej. Madrid",
  "Skip": "Saltar",
  "Save City": "Guardar ciudad",
  "Moving on to step 2 also starts a Wi-Fi scan for step 3.": "Al pasar al paso 2 también se buscan redes Wi-Fi para el paso 3.",
  "Step 2. Your time zone": "Paso 2. Tu zona horaria",
  "Choose your time zone. Daylight saving time changes are applied automatically.": "Elige tu zona horaria. El cambio de horario de verano se aplica solo.",
  "Time zone": "Zona horaria",
  "Save Time Zone": "Guardar zona horaria",
  "Step 3. Join Wi-Fi": "Paso 3. Conéctate a la Wi-Fi",
  "Select a scanned SSID or type one manually. Open Wi-Fi does not need a password. Encrypted Wi-Fi needs at least 8 characters.": "Elige un SSID de la lista o escríbelo a mano. Una Wi-Fi abierta no necesita contraseña. Una Wi-Fi cifrada necesita al menos 8 caracteres.",
  "Scan Wi-Fi to list networks": "Busca redes Wi-Fi para verlas aquí",
  "Scan Wi-Fi": "Buscar Wi-Fi",
  "Wi-Fi name": "Nombre de la Wi-Fi",
  "At least 8 characters": "Al menos 8 caracteres",
  "Scan Wi-Fi first or type the SSID manually.": "Primero busca redes Wi-Fi o escribe el SSID a mano.",
  "Saving Wi-Fi will reboot the device and try to connect right away.": "Al guardar la Wi-Fi, el Pulse se reinicia e intenta conectarse enseguida.",
  "Save Wi-Fi And Reboot": "Guardar Wi-Fi y reiniciar",
  "Saved. The device is rebooting now.": "Guardado. El Pulse se está reiniciando.",
  "When the screen shows a new IP address, first reconnect your phone or computer to": "Cuando la pantalla muestre una dirección IP nueva, vuelve a conectar primero tu móvil u ordenador a",
  "Then open: http://<IP shown on screen>": "Después abre: http://<IP que sale en la pantalla>",
  "City required": "Falta la ciudad",
  "Enter a city name or tap Skip.": "Escribe una ciudad o toca Saltar.",
  "Save failed": "No se ha podido guardar",
  "Could not save the city. Try again.": "No se ha podido guardar la ciudad. Inténtalo de nuevo.",
  "Saved city: {c}": "Ciudad guardada: {c}",
  "City saved": "Ciudad guardada",
  "Could not save the time zone. Try again.": "No se ha podido guardar la zona horaria. Inténtalo de nuevo.",
  "Saved time zone: {tz}": "Zona horaria guardada: {tz}",
  "Time zone saved": "Zona horaria guardada",
  "Scan failed": "La búsqueda ha fallado",
  "Could not scan Wi-Fi. Try again.": "No se han podido buscar redes Wi-Fi. Inténtalo de nuevo.",
  "Select Wi-Fi ({n} found)": "Elige la Wi-Fi ({n})",
  "No Wi-Fi found": "No se ha encontrado ninguna Wi-Fi",
  "Strong": "Fuerte",
  "Medium": "Media",
  "Weak": "Débil",
  "Open Wi-Fi selected. No password is needed.": "Wi-Fi abierta. No hace falta contraseña.",
  "Encrypted Wi-Fi selected. Enter a password with at least 8 characters.": "Wi-Fi cifrada. Escribe una contraseña de al menos 8 caracteres.",
  "Manual SSID entered. Enter a password if this Wi-Fi is encrypted.": "SSID escrito a mano. Escribe la contraseña si esta Wi-Fi está cifrada.",
  "SSID required": "Falta el SSID",
  "Select a scanned Wi-Fi or type its name.": "Elige una Wi-Fi de la lista o escribe su nombre.",
  "Password too short": "Contraseña demasiado corta",
  "Encrypted Wi-Fi needs at least 8 characters.": "Una Wi-Fi cifrada necesita al menos 8 caracteres.",
  "Connecting...": "Conectando...",
  "Could not connect. Check the password.": "No se ha podido conectar. Revisa la contraseña."
};
const I18N_EN = {};                 // español -> inglés (textos que puso el código con t())
for (const k in I18N_ES) I18N_EN[I18N_ES[k]] = k;
const LANG_AUTO = /^es/i.test((navigator.languages && navigator.languages[0]) || navigator.language || '') ? 'es' : 'en';
let langSaved = (typeof PULSE_LANG === 'string' && /^(en|es)?$/.test(PULSE_LANG)) ? PULSE_LANG : '';
let LANG = langSaved || LANG_AUTO;

function t(s, v) {
  let r = (LANG === 'es' && I18N_ES[s]) || s;
  if (v) r = r.replace(/\{(\w+)\}/g, (m, k) => (k in v ? String(v[k]) : m));
  return r;
}
const tReg = new Map();             // elemento -> [clave, variables]
function setT(el, key, v) { tReg.set(el, [key, v]); el.textContent = t(key, v); }

// Texto en el idioma actual. memo guarda el par {en, es} de lo último traducido en ese nodo o
// atributo: así "Time zone" y "Timezone" (las dos "Zona horaria") vuelven cada una a su inglés.
function trStr(s, memo) {
  const k = s.trim();
  if (!k) return [s, null];
  const en = memo && (k === memo.en || k === memo.es) ? memo.en : (I18N_EN[k] || k);
  const es = I18N_ES[en];
  const out = LANG === 'es' && es ? es : en;
  return [out === k ? s : s.replace(k, () => out), es ? { en, es } : null];
}
const I18N_SKIP = { SCRIPT: 1, STYLE: 1, CODE: 1, PRE: 1, TEXTAREA: 1 };
const I18N_ATTRS = ['placeholder', 'title', 'aria-label', 'label', 'alt'];
function trTree(root) {
  const w = document.createTreeWalker(root, NodeFilter.SHOW_ELEMENT | NodeFilter.SHOW_TEXT, {
    acceptNode: n => n.nodeType === 1 && (I18N_SKIP[n.tagName] || n.getAttribute('translate') === 'no')
                     ? NodeFilter.FILTER_REJECT : NodeFilter.FILTER_ACCEPT });
  for (let n = w.currentNode; n; n = w.nextNode()) {
    if (n.nodeType === 3) {
      const [v, memo] = trStr(n.nodeValue, n.i18n);
      n.i18n = memo;
      if (v !== n.nodeValue) n.nodeValue = v;
    } else {
      I18N_ATTRS.forEach(a => {
        const old = n.getAttribute(a);
        if (!old) return;
        n.i18nA = n.i18nA || {};
        const [v, memo] = trStr(old, n.i18nA[a]);
        n.i18nA[a] = memo;
        if (v !== old) n.setAttribute(a, v);
      });
    }
  }
}
function applyLang() {
  document.documentElement.lang = LANG;
  trTree(document.body);
  tReg.forEach(([k, v], el) => { if (el.isConnected) el.textContent = t(k, v); else tReg.delete(el); });
  document.querySelectorAll('.lang-sel button').forEach(b =>
    b.setAttribute('aria-pressed', b.dataset.lang === LANG ? 'true' : 'false'));
  document.documentElement.removeAttribute('data-i18n-wait');
}

// Selector EN / ES: traduce ya (sin recargar) y lo guarda en el Pulse
async function setLang(l) {
  if (l === LANG && l === langSaved) return;
  langSaved = l;
  LANG = l;
  applyLang();
  relang();
  await api('/lang?set=' + l, { method: 'POST' });
}
// En automático, el Pulse sigue al portal (sus textos de pantalla en el mismo idioma)
function langSeen(d) {
  if (!langSaved && d && d.lang_seen !== LANG) fetch('/lang?seen=' + LANG, { method: 'POST' }).catch(() => {});
}
// Lo que se dibuja con datos: se rehace en el idioma nuevo
function relang() {
  try {
    if (apActive) { apHelp(); if (apNets.length) apRenderNets(); return; }
    renderApps();
    ssUpdateDirty();
    nightUpdateDirty();
    if (updInfo) showUpdate(updInfo);
    if (tkCfg) tkRender();
    if (lastStatus) showClaude(lastStatus);
  } catch (e) {}
}
applyLang();

function showTab(t, btn) {
  document.querySelectorAll('.view').forEach(v => v.classList.add('hidden'));
  document.querySelectorAll('.main-tab').forEach(b => b.classList.remove('active'));
  $('tab-' + t).classList.remove('hidden');
  btn.classList.add('active');
  if (t === 'apps') showAppTab('ss');   // Apps abre siempre en Clock, con una sola app marcada
}

function toast(msg, err) {
  const el = $('toast');
  el.textContent = t(msg);
  el.className = 'toast show' + (err ? ' err' : '');
  setTimeout(() => el.className = 'toast', 2800);
}

async function api(url, opts) {
  try { return await fetch(url, opts); }
  catch(e) { toast('Connection error', true); return null; }
}

// Brightness
function updateBrtLabel(pct) {
  $('brtVal').textContent = pct + '%';
  $('chipBrt').textContent = pct + '%';
}
async function saveBrightness(pct) {
  const hw = Math.round((100 - pct) * 2.55);
  const r = await api('/brightness?v=' + hw);
  if (r && r.ok) toast('Brightness saved ✓');
}

// Táctil (solo esp32-4mb: /api/status trae touch_mode): modo elegido y el que está en uso
function touchRender(d) {
  if (!d || !d.touch_mode) return;
  $('panelTouch').classList.remove('hidden');
  $('touchMode').value = d.touch_mode;
  $('touchActive').textContent = d.touch_detected === 'ttp223' ? 'TTP223' : t('Cable');
}
async function saveTouchMode(m) {
  const r = await api('/touch-mode?m=' + encodeURIComponent(m), { method: 'POST' });
  if (!r) return;
  if (!r.ok) { toast('Could not save the touch mode', true); return; }
  touchRender(await r.json());
  toast('Touch saved ✓');
}

// WiFi
async function scanWifi() {
  toast('Scanning...');
  const r = await api('/wifi-scan');
  if (!r) return;
  const data = await r.json();
  const sel = $('wifiSelect');
  sel.innerHTML = '<option value="">' + t('Select Wi-Fi') + '</option>';
  data.forEach(ap => {
    const o = document.createElement('option');
    o.value = ap.ssid;
    o.textContent = ap.ssid + ' (' + ap.rssi + ' dBm)';
    o.setAttribute('translate', 'no');
    sel.appendChild(o);
  });
  $('wifiCount').textContent = data.length;
  sel.onchange = () => { $('wifiSsid').value = sel.value; };
  toast(t('Found {n} networks', { n: data.length }));
}

async function saveWifi() {
  const ssid = $('wifiSsid').value.trim();
  const pwd  = $('wifiPwd').value;
  if (!ssid) { toast('Enter SSID', true); return; }
  const r = await api('/wifi-save', {
    method: 'POST',
    headers: {'Content-Type':'application/json'},
    body: JSON.stringify({ssid, pwd})
  });
  if (r && r.ok) toast('Wi-Fi saved — rebooting...');
  else toast('Error saving Wi-Fi', true);
}

// Clock (ciudad y zona) y Screensaver (volver al reloj)
let selectedCity = null;

async function searchCity() {
  const city = $('ssCity').value.trim();
  if (!city) { toast('Enter a city name', true); return; }
  toast('Searching...');
  const r = await api('/ss-geocode?city=' + encodeURIComponent(city));
  if (!r) return;
  const d = await r.json();
  if (!d.ok || !d.results || d.results.length === 0) {
    toast('No results. Try the English name (e.g. Lisbon, Munich, Seville).', true);
    return;
  }
  const container = $('cityResults');
  container.innerHTML = '';
  container.classList.add('show');
  selectedCity = null;
  setT($('ssCoords'), 'Select a city from the list');

  d.results.forEach((item, i) => {
    const div = document.createElement('div');
    div.className = 'city-option';
    div.innerHTML = `
      <div>
        <div class="city-option-name">${item.name}</div>
        <div class="city-option-sub">${[item.admin1, item.country].filter(Boolean).join(', ')}</div>
      </div>
      <div class="city-option-coords">lat: ${item.lat.toFixed(2)} | lon: ${item.lon.toFixed(2)}</div>
    `;
    div.onclick = () => {
      selectedCity = item;
      container.classList.remove('show');
      container.innerHTML = '';
      setT($('ssCoords'), `✓ ${item.name}, ${[item.admin1, item.country].filter(Boolean).join(', ')} — lat: ${item.lat.toFixed(4)} | lon: ${item.lon.toFixed(4)}`);
      $('ssCity').value = item.name;
      tzAutoSelect('ssTz', 'ssTzNote', item.tz);
    };
    container.appendChild(div);
  });
  toast(t('Found {n} results', { n: d.results.length }));
}

// Estado guardado en el dispositivo (de /api/status). /ss-save necesita todos los campos:
// enabled y timeout se ponen por defecto si faltan, y una ciudad vacía la borra. Cada
// tarjeta envía sus campos y el resto sale de aquí, así que guardar una no cambia la otra.
let ssSaved = { enabled: false, timeout: 10, city: '', idle: 0 };

function ssLoadSaved(d) {
  ssSaved = { enabled: !!d.ss_enabled, timeout: d.ss_timeout || 10, city: d.ss_city || '', idle: d.idle_screen || 0 };
  $('ssStatus').textContent = t(ssSaved.enabled ? 'On' : 'Off');
  picCountState = d.pic_count || 0;
  renderIdle();
}

// Idle screen: Picture solo si está activa (appState.pic) y tiene imágenes (picCountState);
// si no, opción desactivada y Clock a la vista, sin pisar lo guardado (ssSaved.idle): el Pulse
// usa Clock mientras tanto. Se llama al cargar, desde renderApps() y tras subir o borrar.
// Una elección sin guardar (ssIdlePending) se mantiene a la vista mientras siga disponible.
let picCountState = 0;
let ssIdlePending = null;

function renderIdle() {
  const picOk = appState.pic && picCountState > 0;
  const haOk  = appState.ha;
  const tkOk  = appState.ticker;
  $('ssIdlePic').disabled = !picOk;
  $('ssIdleHa').disabled  = !haOk;
  $('ssIdleTk').disabled  = !tkOk;
  $('ssIdleNote').classList.toggle('hidden', picOk);
  $('ssIdleHaNote').classList.toggle('hidden', haOk);
  $('ssIdleTkNote').classList.toggle('hidden', tkOk);
  $('ssIdle').value = (ssSaved.idle === 1 && picOk) ? '1' : (ssSaved.idle === 2 && haOk) ? '2' :
                      (ssSaved.idle === 3 && tkOk) ? '3' : '0';
  if (ssIdlePending !== null) {
    const o = [...$('ssIdle').options].find(x => x.value === ssIdlePending);
    if (o && !o.disabled) $('ssIdle').value = ssIdlePending;
    else ssIdlePending = null;
  }
  ssUpdateDirty();
}

function ssIdleEdited() {
  ssIdlePending = $('ssIdle').value;
  ssUpdateDirty();
}

// Lo que se guardaría ahora con "Save Screensaver"
function ssFormValues() {
  const enabled = $('ssToggle').checked;
  const timeout = parseInt($('ssTimeout').value) || 10;
  // La opción guardada (Picture, Home Assistant o Ticker) no está disponible ahora y el desplegable
  // muestra Clock en su lugar: se conserva lo guardado (no se pisa con Clock)
  const sel     = parseInt($('ssIdle').value) || 0;
  const idle    = (sel === 0 && idleSavedUnavailable()) ? ssSaved.idle : sel;
  return { enabled, timeout, idle };
}

// System > Screensaver solo se guarda con el botón: "Unsaved changes" mientras el formulario
// no coincida con lo guardado en el dispositivo
function ssUpdateDirty() {
  const v = ssFormValues();
  const dirty = v.enabled !== ssSaved.enabled || v.timeout !== ssSaved.timeout || v.idle !== ssSaved.idle;
  $('ssUnsaved').textContent = dirty ? t('Unsaved changes') : '';
}

// La opción guardada no está disponible ahora (el desplegable muestra Clock en su lugar)
function idleSavedUnavailable() {
  const id = ssSaved.idle === 1 ? 'ssIdlePic' : ssSaved.idle === 2 ? 'ssIdleHa' :
             ssSaved.idle === 3 ? 'ssIdleTk' : null;
  return !!id && $(id).disabled;
}

async function postSsSave(payload) {
  const r = await api('/ss-save', {
    method: 'POST',
    headers: {'Content-Type':'application/json'},
    body: JSON.stringify(payload)
  });
  return !!(r && r.ok);
}

// System > Screensaver: interruptor, Idle screen y timeout, solo con "Save Screensaver". La
// ciudad guardada se reenvía sin coordenadas (no se vuelve a geolocalizar) y tz vacío deja la
// zona como está.
async function saveScreensaver() {
  const { enabled, timeout, idle } = ssFormValues();
  if (await postSsSave({ enabled, timeout, idle_screen: idle, city: ssSaved.city, tz: '' })) {
    ssSaved.enabled = enabled;
    ssSaved.timeout = timeout;
    ssSaved.idle    = idle;
    ssIdlePending   = null;
    $('ssStatus').textContent = t(enabled ? 'On' : 'Off');
    ssUpdateDirty();
    toast('Screensaver settings saved ✓');
  } else {
    toast('Error saving screensaver settings', true);
  }
}

// System > Night mode (night.h): solo con "Save Night mode". El brillo de noche, en % como el
// brillo normal; al Pulse va en su escala (duty de la SmallTV, 255 = apagado).
let nightSaved = null;
function nightBrtPct(hw) { return Math.round((255 - hw) / 2.55); }
function nightRender(d) {
  if (!d || d.night_on === undefined) return;
  nightSaved = { on: !!d.night_on, start: d.night_start, end: d.night_end, pct: nightBrtPct(d.night_brt) };
  $('nightToggle').checked = nightSaved.on;
  $('nightStart').value    = nightSaved.start;
  $('nightEnd').value      = nightSaved.end;
  $('nightBrt').value      = nightSaved.pct;
  $('nightBrtVal').textContent = nightSaved.pct + '%';
  nightStateChip(d);
  nightUpdateDirty();
}
function nightStateChip(d) {
  const el = $('nightStatus');
  if (d.night_state === 'asleep') setT(el, 'Asleep');
  else if (d.night_state === 'woken' && d.night_wake_remaining_s > 0) setT(el, 'Awake for {s} s', { s: d.night_wake_remaining_s });
  else setT(el, d.night_on ? 'On' : 'Off');
}
function nightForm() {
  return { on: $('nightToggle').checked, start: $('nightStart').value, end: $('nightEnd').value,
           pct: parseInt($('nightBrt').value) || 0 };
}
function nightUpdateDirty() {
  if (!nightSaved) return;
  const v = nightForm();
  const dirty = v.on !== nightSaved.on || v.start !== nightSaved.start || v.end !== nightSaved.end || v.pct !== nightSaved.pct;
  $('nightUnsaved').textContent = dirty ? t('Unsaved changes') : '';
}
async function saveNight() {
  const v = nightForm();
  if (!/^\d\d:\d\d$/.test(v.start) || !/^\d\d:\d\d$/.test(v.end)) { toast('Error saving night mode', true); return; }
  if (v.start === v.end) { toast('Start and end must be different', true); return; }
  const r = await api('/night-save', {
    method: 'POST',
    headers: {'Content-Type':'application/json'},
    body: JSON.stringify({ on: v.on, start: v.start, end: v.end, brt: Math.round((100 - v.pct) * 2.55) })
  });
  if (r && r.ok) { nightRender(await r.json()); toast('Night mode saved ✓'); }
  else toast('Error saving night mode', true);
}

// Apps > Clock: zona horaria y ciudad; interruptor y timeout, los guardados
async function saveClock() {
  const payload = { enabled: ssSaved.enabled, timeout: ssSaved.timeout };
  if (selectedCity) {
    payload.city = selectedCity.name;
    payload.lat  = selectedCity.lat;
    if (selectedCity.cc) payload.cc = selectedCity.cc;
    payload.lon  = selectedCity.lon;
  } else {
    payload.city = $('ssCity').value.trim();
  }
  payload.tz = $('ssTz').value;
  payload.hour12   = $('clkHour12').checked;
  payload.date_fmt = parseInt($('clkDateFmt').value) || 0;
  if (await postSsSave(payload)) {
    selectedCity = null;
    toast('Clock settings saved ✓');
    refreshClockState();   // ciudad y coordenadas tal como las guardó el dispositivo
  } else {
    toast('Error saving clock settings', true);
  }
}

async function saveAutoSwitch() {
  const enabled = $('autoSwitch').checked;
  const r = await api('/auto-switch?v=' + (enabled ? '1' : '0'));
  if (r && r.ok) toast('Auto-switch saved ✓');
}

// Reboot / Reset
async function reboot() {
  if (!confirm(t('Reboot the device?'))) return;
  await api('/restart');
  toast('Rebooting...');
}

// ===== Desplegables propios: el <select> nativo resalta la opción en el azul del sistema.
// Cada <select> se queda en el DOM (oculto) como fuente de verdad: .value, .options, disabled,
// onchange y la lógica existente siguen igual. Encima va un combobox con su lista (ámbar),
// con teclado (flechas, Inicio/Fin, Re/Av Pág, Enter/Espacio, Escape, letras) y táctil. Se
// sincroniza al cambiar .value / .selectedIndex / .disabled por código y al cambiar las
// opciones (MutationObserver). Los <select> nuevos (filas del Ticker) se adaptan solos. =====
const DD_PROTO = ['value', 'selectedIndex', 'disabled'].reduce((o, k) => {
  o[k] = Object.getOwnPropertyDescriptor(HTMLSelectElement.prototype, k); return o;
}, {});
let ddSeq = 0, ddCur = null;

function ddEnhance(sel) {
  if (sel.dd || sel.multiple) return;
  const base = sel.id || ('dd' + (++ddSeq));
  const wrap = document.createElement('span');
  wrap.className = 'dd';
  const btn = document.createElement('div');
  btn.className = (sel.className + ' dd-btn').trim();
  btn.tabIndex = 0;
  btn.setAttribute('role', 'combobox');
  btn.setAttribute('aria-haspopup', 'listbox');
  btn.setAttribute('aria-expanded', 'false');
  btn.setAttribute('aria-controls', base + '-list');
  btn.innerHTML = '<span class="dd-label"></span><i class="dd-arrow" aria-hidden="true"></i>';
  const lab = sel.labels && sel.labels[0];
  if (lab) {
    const s = lab.querySelector('span');
    btn.setAttribute('aria-label', ((s || lab).textContent || '').trim());
  }
  const list = document.createElement('ul');
  list.className = 'dd-list';
  list.id = base + '-list';
  list.setAttribute('role', 'listbox');
  list.hidden = true;
  sel.parentNode.insertBefore(wrap, sel);
  wrap.append(btn, sel, list);
  sel.classList.add('dd-native');
  sel.tabIndex = -1;
  sel.setAttribute('aria-hidden', 'true');
  const dd = { sel, btn, list, items: [], active: -1, typed: '', typedAt: 0 };
  sel.dd = dd;
  Object.keys(DD_PROTO).forEach(k => Object.defineProperty(sel, k, {
    configurable: true,
    get() { return DD_PROTO[k].get.call(this); },
    set(v) { DD_PROTO[k].set.call(this, v); ddSync(dd); }
  }));
  new MutationObserver(() => ddRender(dd)).observe(sel, { childList: true, subtree: true, characterData: true,
                                                          attributes: true, attributeFilter: ['disabled', 'label'] });
  sel.addEventListener('change', () => ddSync(dd));
  sel.addEventListener('focus', () => btn.focus());          // <label for=...> lleva al combobox
  btn.addEventListener('click', () => ddCur === dd ? ddClose() : ddOpen(dd));
  // Dentro de un <label>, un clic aquí activaría el label: enfocaría el <select> oculto y la
  // lista se cerraría al perder el foco el combobox. Se cancela solo esa acción del label.
  wrap.addEventListener('click', e => e.preventDefault());
  btn.addEventListener('keydown', e => ddKey(dd, e));
  btn.addEventListener('blur', () => { if (ddCur === dd) ddClose(); });
  list.addEventListener('mousedown', e => e.preventDefault());   // el foco se queda en el combobox
  list.addEventListener('click', e => {
    const li = e.target.closest('.dd-opt');
    if (li) ddChoose(dd, +li.dataset.i);
  });
  list.addEventListener('mousemove', e => {
    const li = e.target.closest('.dd-opt');
    if (li && li.getAttribute('aria-disabled') !== 'true') ddSetActive(dd, +li.dataset.i, false);
  });
  ddRender(dd);
}

// Rehace la lista a partir de las opciones (y grupos) del <select>
function ddRender(dd) {
  const { sel, list } = dd;
  list.innerHTML = '';
  dd.items = [];
  let k = 0;
  const addOpt = (o, groupOff) => {
    const li = document.createElement('li');
    li.className = 'dd-opt';
    li.id = list.id + '-' + k;
    li.dataset.i = k;
    li.setAttribute('role', 'option');
    li.textContent = o.textContent;
    if (o.disabled || groupOff) li.setAttribute('aria-disabled', 'true');
    dd.items[k++] = li;
    list.appendChild(li);
  };
  [...sel.children].forEach(c => {
    if (c.tagName === 'OPTGROUP') {
      const h = document.createElement('li');
      h.className = 'dd-group';
      h.setAttribute('role', 'presentation');
      h.textContent = c.label;
      list.appendChild(h);
      [...c.children].forEach(o => addOpt(o, c.disabled));
    } else if (c.tagName === 'OPTION') {
      addOpt(c, false);
    }
  });
  ddSync(dd);
}

// Texto del combobox, opción marcada y estado desactivado, según el <select>
function ddSync(dd) {
  const idx = DD_PROTO.selectedIndex.get.call(dd.sel);
  const o = dd.sel.options[idx];
  dd.btn.querySelector('.dd-label').textContent = o ? o.textContent : '';
  dd.items.forEach((li, i) => li.setAttribute('aria-selected', i === idx ? 'true' : 'false'));
  const off = DD_PROTO.disabled.get.call(dd.sel);
  dd.btn.setAttribute('aria-disabled', off ? 'true' : 'false');
  dd.btn.tabIndex = off ? -1 : 0;
  if (off && ddCur === dd) ddClose();
}

function ddEnabled(dd, i) { return !!dd.items[i] && dd.items[i].getAttribute('aria-disabled') !== 'true'; }

function ddSetActive(dd, i, scroll) {
  if (dd.active >= 0 && dd.items[dd.active]) dd.items[dd.active].classList.remove('active');
  dd.active = i;
  const li = dd.items[i];
  if (!li) { dd.btn.removeAttribute('aria-activedescendant'); return; }
  li.classList.add('active');
  dd.btn.setAttribute('aria-activedescendant', li.id);
  if (scroll) {
    const l = dd.list;
    if (li.offsetTop < l.scrollTop) l.scrollTop = li.offsetTop - 6;
    else if (li.offsetTop + li.offsetHeight > l.scrollTop + l.clientHeight)
      l.scrollTop = li.offsetTop + li.offsetHeight - l.clientHeight + 6;
  }
}

// Siguiente opción activable desde i en la dirección dir (se queda en la última si no hay más)
function ddStep(dd, i, dir, count) {
  let best = i;
  for (let j = i + dir, left = count; j >= 0 && j < dd.items.length && left > 0; j += dir) {
    if (ddEnabled(dd, j)) { best = j; left--; }
  }
  return best;
}

function ddPlace(dd) {
  const r = dd.btn.getBoundingClientRect(), l = dd.list, vw = window.innerWidth, vh = window.innerHeight;
  const below = vh - r.bottom - 8, above = r.top - 8;
  const down = below >= 220 || below >= above;
  l.style.maxHeight = Math.max(120, Math.min(320, (down ? below : above) - 4)) + 'px';
  l.style.minWidth = r.width + 'px';
  l.style.maxWidth = (vw - 16) + 'px';
  const w = l.offsetWidth;
  l.style.left = Math.max(8, Math.min(r.left, vw - 8 - w)) + 'px';
  l.style.top = (down ? r.bottom + 4 : r.top - 4 - l.offsetHeight) + 'px';
}

function ddOpen(dd) {
  if (DD_PROTO.disabled.get.call(dd.sel)) return;
  if (ddCur && ddCur !== dd) ddClose();
  ddCur = dd;
  dd.list.hidden = false;
  dd.btn.setAttribute('aria-expanded', 'true');
  ddPlace(dd);
  let i = DD_PROTO.selectedIndex.get.call(dd.sel);
  if (!ddEnabled(dd, i)) i = ddStep(dd, -1, 1, 1);
  ddSetActive(dd, i, false);
  const li = dd.items[i];
  if (li) dd.list.scrollTop = li.offsetTop - (dd.list.clientHeight - li.offsetHeight) / 2;
}

function ddClose() {
  const dd = ddCur;
  if (!dd) return;
  ddCur = null;
  dd.list.hidden = true;
  dd.btn.setAttribute('aria-expanded', 'false');
  ddSetActive(dd, -1, false);
}

// Elegir: como el nativo, 'input' y 'change' solo si cambia (los onchange existentes siguen igual)
function ddChoose(dd, i) {
  if (!ddEnabled(dd, i)) return;
  ddClose();
  dd.btn.focus();
  if (i === DD_PROTO.selectedIndex.get.call(dd.sel)) return;
  DD_PROTO.selectedIndex.set.call(dd.sel, i);
  ddSync(dd);
  dd.sel.dispatchEvent(new Event('input', { bubbles: true }));
  dd.sel.dispatchEvent(new Event('change', { bubbles: true }));
}

// Escribir letras: va a la primera opción que empieza por ellas (como el nativo)
function ddTypeahead(dd, ch) {
  const now = Date.now();
  dd.typed = (now - dd.typedAt > 700 ? '' : dd.typed) + ch.toLowerCase();
  dd.typedAt = now;
  const n = dd.items.length, start = dd.active < 0 ? 0 : dd.active;
  const same = dd.typed.split('').every(c => c === dd.typed[0]);
  for (let k = 0; k < n; k++) {
    const i = (start + (dd.typed.length === 1 || same ? k + 1 : k)) % n;
    const txt = dd.items[i].textContent.trim().toLowerCase();
    if (ddEnabled(dd, i) && (txt.startsWith(dd.typed) || (same && txt.startsWith(dd.typed[0])))) {
      ddSetActive(dd, i, true);
      return;
    }
  }
}

function ddKey(dd, e) {
  if (DD_PROTO.disabled.get.call(dd.sel)) return;
  const open = ddCur === dd;
  const k = e.key;
  if (!open) {
    if (k === 'ArrowDown' || k === 'ArrowUp' || k === 'Enter' || k === ' ' || k === 'F4') {
      e.preventDefault(); ddOpen(dd);
    } else if (k.length === 1 && !e.ctrlKey && !e.metaKey && !e.altKey) {
      e.preventDefault(); ddOpen(dd); ddTypeahead(dd, k);
    }
    return;
  }
  const i = dd.active;
  if (k === 'ArrowDown')      { e.preventDefault(); if (e.altKey) ddChoose(dd, i); else ddSetActive(dd, ddStep(dd, i, 1, 1), true); }
  else if (k === 'ArrowUp')   { e.preventDefault(); if (e.altKey) ddChoose(dd, i); else ddSetActive(dd, ddStep(dd, i, -1, 1), true); }
  else if (k === 'PageDown')  { e.preventDefault(); ddSetActive(dd, ddStep(dd, i, 1, 8), true); }
  else if (k === 'PageUp')    { e.preventDefault(); ddSetActive(dd, ddStep(dd, i, -1, 8), true); }
  else if (k === 'Home')      { e.preventDefault(); ddSetActive(dd, ddStep(dd, -1, 1, 1), true); }
  else if (k === 'End')       { e.preventDefault(); ddSetActive(dd, ddStep(dd, dd.items.length, -1, 1), true); }
  else if (k === 'Enter')     { e.preventDefault(); ddChoose(dd, i); }
  else if (k === ' ')         { e.preventDefault(); if (Date.now() - dd.typedAt < 700) ddTypeahead(dd, ' '); else ddChoose(dd, i); }
  else if (k === 'Escape')    { e.preventDefault(); e.stopPropagation(); ddClose(); }
  else if (k === 'Tab')       { ddClose(); }
  else if (k.length === 1 && !e.ctrlKey && !e.metaKey && !e.altKey) { e.preventDefault(); ddTypeahead(dd, k); }
}

// Fuera de la lista: un toque o clic la cierra; al desplazar la página o cambiar el tamaño, también
document.addEventListener('pointerdown', e => {
  if (ddCur && !ddCur.list.contains(e.target) && !ddCur.btn.contains(e.target)) ddClose();
}, true);
window.addEventListener('scroll', e => { if (ddCur && e.target !== ddCur.list) ddClose(); }, true);
window.addEventListener('resize', () => ddClose());

document.querySelectorAll('select').forEach(ddEnhance);
new MutationObserver(ms => ms.forEach(m => m.addedNodes.forEach(n => {
  if (n.nodeType !== 1) return;
  if (n.tagName === 'SELECT') ddEnhance(n);
  else n.querySelectorAll && n.querySelectorAll('select').forEach(ddEnhance);
}))).observe(document.body, { childList: true, subtree: true });

// Reset Wi-Fi: solo las credenciales; el Pulse reinicia en modo AP (asistente)
async function wifiReset() {
  if (!confirm(t('Reset Wi-Fi? The Pulse forgets its Wi-Fi and restarts in setup mode. Everything else is kept.'))) return;
  const r = await api('/wifi-reset', { method: 'POST' });
  if (r && r.ok) toast('Wi-Fi erased — restarting in setup mode...');
  else toast('Error resetting Wi-Fi', true);
}

// Factory Reset: borra todo (Wi-Fi, ajustes, claves e imágenes). Hay que escribir RESET; si
// no coincide, no se envía nada.
async function factoryReset() {
  const ans = prompt(t('Factory Reset erases everything: Wi-Fi, settings, keys and images. The firmware stays.\n\nType RESET to confirm.'));
  if (ans === null) return;
  if (ans !== 'RESET') { toast('Nothing erased: type RESET to confirm', true); return; }
  const r = await api('/factory-reset', { method: 'POST',
                                          headers: {'Content-Type': 'application/x-www-form-urlencoded'},
                                          body: 'confirm=RESET' });
  if (r && r.ok) toast('Erasing everything — restarting in setup mode...');
  else toast('Error: nothing was erased', true);
}

// Espera al reinicio tras una OTA y recarga el portal (subida manual e "Install update")
function waitForReboot() {
  setTimeout(() => {
    const poll = setInterval(async () => {
      try {
        const r = await fetch('/api/status');
        if (r.ok) { clearInterval(poll); location.reload(); }
      } catch(e) {}
    }, 1000);
  }, 5000);
}

// Aviso de actualización: el navegador (no el Pulse) lee latest.json de releases.latiddo.com al
// abrir el portal y como mucho una vez por hora. Sin internet o con cualquier fallo, no se
// muestra nada (tampoco con un 404: canal de una placa aún sin versiones). Solo se aceptan
// .bin del canal de la placa: releases.latiddo.com/pulse/ (SmallTV Pro) o pulse/<placa>/.
let UPDATE_URL = 'https://releases.latiddo.com/pulse/latest.json';
let UPDATE_BIN_PREFIX = 'https://releases.latiddo.com/pulse/';
let fwVersion = '', updInfo = null, updChecked = 0;
let otaNext = 0;                    // ota_next_bytes de /api/status: ranura OTA real (0 = sin dato)
function verParts(v) {
  const m = /^(\d+)\.(\d+)\.(\d+)/.exec(String(v || '').trim());
  return m ? m.slice(1).map(Number) : null;
}
function verNewer(a, b) {           // true si a > b (MAJOR.MINOR.PATCH, por números)
  const x = verParts(a), y = verParts(b);
  if (!x || !y) return false;
  for (let i = 0; i < 3; i++) if (x[i] !== y[i]) return x[i] > y[i];
  return false;
}
// Rellena y muestra el aviso con los datos de una versión (del Pulse o de latest.json)
function showUpdate(j) {
  if (!j || !verNewer(j.version, fwVersion)) return false;
  if (typeof j.url !== 'string' || !j.url.startsWith(UPDATE_BIN_PREFIX)) return false;
  if (!/^[0-9a-f]{32}$/i.test(j.md5 || '') || !(j.size > 0) || j.size > (otaNext || j.min_slot || 2228224)) return false;
  updInfo = j;
  setT($('updTitle'), 'Update available: {v}', { v: j.version });
  const notes = (LANG === 'es' && j.notes_es) || j.notes || '';
  $('updNotes').textContent = (notes ? notes + ' ' : '') + t('(installed: {v})', { v: fwVersion });
  setT($('updProg'), '');
  $('updBtn').disabled = false;
  $('updBanner').classList.remove('hidden');
  return true;
}

// "Check now": el Pulse comprueba latest.json en ese momento
async function checkNow() {
  const btn = $('updCheckBtn');
  btn.disabled = true;
  btn.textContent = t('Checking...');
  try {
    const r = await api('/update-check', { method: 'POST' });
    if (!r || !r.ok) throw new Error('no answer');
    const d = await r.json();
    if (d.update_available) {
      showUpdate({ version: d.update_version, notes: d.update_notes, notes_es: d.update_notes_es, url: d.update_url, md5: d.update_md5, size: d.update_size });
      toast(t('Update available: {v}', { v: d.update_version }));
    } else if (d.update_err) {
      toast(t('Could not check for updates ({err})', { err: d.update_err }), true);
    } else {
      $('updBanner').classList.add('hidden');
      updInfo = null;
      toast('Firmware is up to date ✓');
    }
  } catch (e) {
    toast('Could not check for updates', true);
  }
  btn.disabled = false;
  btn.textContent = t('Check now');
}

async function checkUpdate() {
  if (!fwVersion || Date.now() - updChecked < 3600e3) return;
  updChecked = Date.now();
  try {
    const ctl = new AbortController();
    const t = setTimeout(() => ctl.abort(), 8000);
    const r = await fetch(UPDATE_URL, { cache: 'no-store', signal: ctl.signal });
    clearTimeout(t);
    if (!r.ok) return;
    showUpdate(await r.json());
  } catch (e) {}
}
setInterval(checkUpdate, 15 * 60e3);   // mira cada 15 min; checkUpdate solo pide 1 vez por hora

async function installUpdate() {
  const u = updInfo;
  if (!u) return;
  if (!confirm(t('Install firmware {v}? The Pulse will restart.', { v: u.version }))) return;
  const btn = $('updBtn'), prog = $('updProg');
  btn.disabled = true;
  try {
    setT(prog, 'Downloading {v}...', { v: u.version });
    const r = await fetch(u.url, { cache: 'no-store' });
    if (!r.ok) throw new Error(t('download failed (HTTP {s})', { s: r.status }));
    const blob = await r.blob();
    if (blob.size !== u.size) throw new Error(t('the downloaded file has the wrong size'));
    setT(prog, 'Installing... {p}%', { p: 0 });
    const txt = await new Promise((resolve, reject) => {
      const x = new XMLHttpRequest();
      x.open('POST', '/update?md5=' + encodeURIComponent(u.md5.toLowerCase()) + '&size=' + blob.size);
      x.upload.onprogress = e => { if (e.lengthComputable) setT(prog, 'Installing... {p}%', { p: Math.round(e.loaded * 100 / e.total) }); };
      x.onload = () => resolve(x.responseText);
      x.onerror = () => reject(new Error(t('could not send it to the Pulse')));
      const fd = new FormData();
      fd.append('firmware', blob, 'LatiddoPulse-' + u.version + '.bin');
      x.send(fd);
    });
    if (txt !== 'OK') throw new Error(txt.replace(/^ERROR:?\s*/, '') || t('rejected by the Pulse'));
    setT(prog, 'Installed. Rebooting...');
    toast('Firmware updated — rebooting ✓');
    waitForReboot();
  } catch (e) {
    setT(prog, 'Update failed: {e}', { e: e.message });
    btn.disabled = false;
    toast('Update failed', true);
  }
}

// OTA
let fwFileObj = null;
function onFwSelected(input) {
  if (input.files[0]) {
    fwFileObj = input.files[0];
    $('fwLabel').textContent = fwFileObj.name;
    $('fwBtn').disabled = false;
  }
}
async function doUpload() {
  if (!fwFileObj) return;
  const btn = $('fwBtn');
  btn.disabled = true;
  btn.textContent = t('Uploading...');
  const fd = new FormData();
  fd.append('firmware', fwFileObj);
  try {
    const r = await fetch('/update?size=' + fwFileObj.size, { method: 'POST', body: fd });
    const txt = await r.text();
    if (txt === 'OK') {
      btn.textContent = t('Done ✓');
      $('fwLabel').textContent = t('Rebooting...');
      toast('Firmware updated — rebooting ✓');
      waitForReboot();
    } else {
      btn.textContent = t('Upload Firmware');
      btn.disabled = false;
      toast(t('Upload error: {e}', { e: txt.replace(/^ERROR:?\s*/, '') }), true);
    }
  } catch(e) {
    btn.textContent = t('Upload Firmware');
    btn.disabled = false;
    toast('Upload failed', true);
  }
}

// Apps
function fmtDur(s) {
  if (s == null || s < 0) return '--';
  if (s === 0) return t('now');
  if (s >= 86400) return Math.floor(s / 86400) + 'd ' + Math.floor(s % 86400 / 3600) + 'h';
  if (s >= 3600)  return Math.floor(s / 3600) + 'h ' + Math.floor(s % 3600 / 60) + 'm';
  return Math.max(1, Math.floor(s / 60)) + 'm';
}
function fmtAgo(s) {
  if (s == null || s < 0) return t('never');
  if (s < 60)   return t('just now');
  if (s < 3600) return t('{n} min ago', { n: Math.floor(s / 60) });
  return t('{n}h ago', { n: Math.floor(s / 3600) });
}
let lastStatus = null;    // último /api/status mostrado (para rehacerlo al cambiar de idioma)
function showClaude(d) {
  lastStatus = d;
  const st = d.data_state || 'waiting';
  const waiting = st === 'waiting';
  $('appStatus').textContent  = t(st.charAt(0).toUpperCase() + st.slice(1));
  $('appAgo').textContent     = fmtAgo(d.last_update_s);
  $('appSesion').textContent  = waiting ? '-' : d.session_pct + '%';
  $('appSemanal').textContent = waiting ? '-' : d.weekly_pct + '%';
  const fable = typeof d.fable_pct === 'number' ? d.fable_pct : -1;
  $('appFableChip').classList.toggle('hidden', waiting || fable < 0);
  $('appFable').textContent   = fable + '%';
  $('appReset').textContent   = waiting ? '-' : fmtDur(d.session_reset_remaining_s);
  $('appResetW').textContent  = waiting ? '-' : fmtDur(d.weekly_reset_remaining_s);
  if (d.hostname) $('appHost').textContent = d.hostname + '.local';
  const u = d.install_url || '';
  const cmds = {
    cmdWin: '& ([scriptblock]::Create((irm ' + u + '/install.ps1))) --ip ' + d.ip,
    cmdNix: 'curl -fsSL ' + u + '/install.sh | sh -s -- --ip ' + d.ip,
    cmdAdv: 'python latiddo_usage_poll.py --setup --ip ' + d.ip,
    cmdAdvUnix: 'python3 latiddo_usage_poll.py --setup --ip ' + d.ip
  };
  for (const id in cmds) if ($(id).textContent !== cmds[id]) $(id).textContent = cmds[id];
  // Claude Code en vivo
  const ccNames = { working: 'Working', needs_you: 'Needs you', done: 'Done', error: 'Error', none: 'Idle', off: 'Off' };
  $('ccState').textContent = t(ccNames[d.cc_state] || '-');
  // Puente: desactualizado (latest.json) o versión desconocida (puente anterior a 1.1.0)
  const outdated = !!d.bridge_outdated;
  $('bridgeBox').classList.toggle('hidden', !outdated);
  if (outdated) {
    setT($('bridgeBoxTitle'), 'Bridge update available (v{from} \u2192 v{to}). Run the installer again:',
         { from: d.bridge_version, to: d.bridge_latest });
    if ($('cmdBrWin').textContent !== cmds.cmdWin) $('cmdBrWin').textContent = cmds.cmdWin;
    if ($('cmdBrNix').textContent !== cmds.cmdNix) $('cmdBrNix').textContent = cmds.cmdNix;
  }
  $('bridgeUnknown').classList.toggle('hidden', !(d.bridge_seen && !d.bridge_version));
}
async function loadApps() {
  const r = await api('/api/status');
  if (!r) return;
  const d = await r.json();
  showClaude(d);
  $('haStatus').textContent   = t(d.ha_image_ready ? 'Ready' : 'No image');
  $('haEndpoint').textContent = 'http://' + d.ip + '/doUpload';
  $('haAlertRest').innerHTML = haAlertRestHtml(d.ip);
  $('haAlertScript').innerHTML = HA_ALERT_SCRIPT_HTML;
}
// Aviso de /alert desde cualquier pantalla: rest_command con la IP real y un ejemplo para la
// automatización. Ejemplos en ámbar (.v), comentario en gris (.c); Copy copia el texto plano.
function haEsc(s) { return String(s).replace(/[&<>"]/g, c => ({'&':'&amp;','<':'&lt;','>':'&gt;','"':'&quot;'}[c])); }
function haAlertRestHtml(ip) {
  return 'rest_command:\n' +
         '  pulse_alert:\n' +
         '    url: "http://' + haEsc(ip) + '/alert?s={{ s | default(20) }}"\n' +
         '    method: GET';
}
const HA_ALERT_SCRIPT_HTML =
  '- action: rest_command.pulse_alert\n' +
  '  data:\n' +
  '    s: 20\n' +
  '- action: geekmagic.notify\n' +
  '  data:\n' +
  '    device_id: <span class="v">c9b1ecb0326092dc5c4026bf0578f767</span>  <span class="c"># example: pick your Pulse</span>\n' +
  '    message: <span class="v">Door open</span>\n' +
  '    icon: <span class="v">mdi:door-open</span>\n' +
  '    duration: 20';
// Copia un comando; navigator.clipboard solo existe en https/localhost, si no se usa execCommand
async function copyCmd(id, btn) {
  const text = $(id).textContent;
  let ok = false;
  try {
    if (navigator.clipboard && window.isSecureContext) { await navigator.clipboard.writeText(text); ok = true; }
  } catch (e) {}
  if (!ok) {
    const ta = document.createElement('textarea');
    ta.value = text; ta.setAttribute('readonly', ''); ta.style.position = 'fixed'; ta.style.opacity = '0';
    document.body.appendChild(ta); ta.select();
    try { ok = document.execCommand('copy'); } catch (e) {}
    document.body.removeChild(ta);
  }
  btn.textContent = t(ok ? 'Copied' : 'Select and copy');
  setTimeout(() => { btn.textContent = t('Copy'); }, 1800);
}
// Claude: refresco cada 5 s mientras su pestaña está visible (sin aviso si falla)
setInterval(async () => {
  if (document.hidden || $('tab-apps').classList.contains('hidden') ||
      $('appview-claude').classList.contains('hidden')) return;
  try {
    const r = await fetch('/api/status');
    if (r.ok) showClaude(await r.json());
  } catch (e) {}
}, 5000);

// App subtabs. APP_TABS: todas las apps de la pestaña Apps (una sola lista, para que no se
// quede ninguna marcada al cambiar de pestaña).
const APP_TABS = ['ss','claude','pic','ha','ticker','chart','focus'];
function showAppTab(tab, btn) {
  APP_TABS.forEach(t => {
    document.getElementById('appview-' + t).classList.toggle('hidden', t !== tab);
    document.getElementById('apptab-' + t).classList.toggle('active', t === tab);
  });
  if (tab === 'claude' || tab === 'ha' || tab === 'focus' || tab === 'chart') loadApps();
  if (tab === 'pic') picLoad();
  if (tab === 'ticker') tkLoad();
  if (tab === 'chart') grLoad();
  fitOpenRows();
}

// "Set city to enable weather." solo si no hay ciudad y coordenadas guardadas en el dispositivo.
// El texto se vacía (no se oculta) para que el botón Save no cambie de sitio.
function setWeatherNote(d) {
  const hasCity = !!(d.ss_city && (d.ss_lat || d.ss_lon));
  $('ssWeatherNote').textContent = hasCity ? '' : t('Set city to enable weather.');
}

async function refreshClockState() {
  const r = await api('/api/status');
  if (!r) return;
  const d = await r.json();
  ssLoadSaved(d);
  setWeatherNote(d);
}

// Startup

// Apps activables. Clock siempre está activa. appState es lo guardado en el dispositivo;
// cada guardado envía todos los campos (los de la otra tarjeta, tal como están guardados).
const APP_NAMES = ['Clock', 'Claude', 'Home Assistant', 'Picture', 'Ticker', 'Focus', 'Crypto chart'];   // índice = id de /open-app
let appState = { startup_app: 0, claude: false, ha: false, pic: false, ticker: false, focus: true, chart: false };

function appOn(i) {
  return i === 0 || (i === 1 && appState.claude) || (i === 2 && appState.ha) || (i === 3 && appState.pic) ||
         (i === 4 && appState.ticker) || (i === 5 && appState.focus) || (i === 6 && appState.chart);
}

let appStateLoaded = false;   // sin leer el estado guardado no se guarda nada (no apagar apps sin querer)
function appLoadState(d) {
  appStateLoaded = true;
  appState = { startup_app: d.startup_app || 0, claude: !!d.app_claude_on, ha: !!d.app_ha_on, pic: !!d.app_pic_on,
               ticker: !!d.app_ticker_on, focus: d.app_focus_on !== false, chart: !!d.app_graph_on };
  picCountState = d.pic_count || 0;
  fxRender(d);
  $('picInterval').value = d.pic_interval || 30;
  $('picTransition').value = d.pic_transition === 'none' ? 'none' : 'fade';
  $('picAuto').checked = d.pic_auto !== false;
  renderPicAuto();
  $('haStay').checked = !!d.ha_stay;
  renderApps();
}

function renderApps() {
  $('appClaudeOn').checked = appState.claude;
  $('appHaOn').checked     = appState.ha;
  $('appPicOn').checked    = appState.pic;
  $('appTickerOn').checked = appState.ticker;
  $('appChartOn').checked  = appState.chart;
  $('appFocusOn').checked  = appState.focus;
  $('claudeOffNote').classList.toggle('hidden', appState.claude);
  [['appStateClaude', appState.claude], ['appStateHa', appState.ha], ['appStatePic', appState.pic],
   ['appStateTicker', appState.ticker], ['appStateChart', appState.chart], ['appStateFocus', appState.focus]].forEach(([id, on]) => {
    $(id).textContent = t(on ? 'On' : 'Off');
    $(id).classList.toggle('on', on);
  });
  [1, 2, 3, 4, 5, 6].forEach(i => { $('appOpen' + i).disabled = !appOn(i); });
  // Apps: botón Open de cada app (el mismo /open-app que Sistema). Apagada: atenuado y con tooltip
  // (sin disabled: un botón desactivado no enseña el tooltip en todos los navegadores)
  [['ss', 0], ['claude', 1], ['pic', 3], ['ha', 2], ['ticker', 4], ['chart', 6], ['focus', 5]].forEach(([tab, i]) => {
    const b = $('openBtn-' + tab), on = appOn(i);
    b.classList.toggle('off', !on);
    b.setAttribute('aria-disabled', on ? 'false' : 'true');
    b.title = on ? '' : t('Turn it on first');
  });
  fitOpenRows();
  // Pestañas de Apps: punto verde si la app está activa; punto gris hueco si no
  [['claude', 1], ['pic', 3], ['ha', 2], ['ticker', 4], ['chart', 6], ['focus', 5]].forEach(([tab, i]) => {
    const b = $('apptab-' + tab), on = appOn(i), label = t(on ? '{app}: on' : '{app}: off', { app: t(APP_NAMES[i]) });
    b.classList.toggle('off', !on);
    b.title = label;
    b.setAttribute('aria-label', label);
  });
  renderIdle();
  // Auto Start App: solo las activas; si la guardada está apagada, el Pulse arranca en Clock
  const sel = $('startupApp');
  sel.innerHTML = '';
  APP_NAMES.forEach((name, i) => {
    if (!appOn(i)) return;
    const o = document.createElement('option');
    o.value = i; o.textContent = t(name);
    sel.appendChild(o);
  });
  sel.value = String(appOn(appState.startup_app) ? appState.startup_app : 0);
}

// Solo se envían los interruptores que cambian: el Pulse conserva los que no llegan
const APP_KEYS = { claude: 'app_claude_on', ha: 'app_ha_on', pic: 'app_pic_on', ticker: 'app_ticker_on',
                   chart: 'app_graph_on', focus: 'app_focus_on' };
async function postStartup(next) {
  if (!appStateLoaded) { refreshApps(); return false; }
  const body = { startup_app: next.startup_app };
  Object.keys(APP_KEYS).forEach(k => { if (next[k] !== appState[k]) body[APP_KEYS[k]] = next[k]; });
  const r = await api('/startup-save', {
    method: 'POST',
    headers: {'Content-Type':'application/json'},
    body: JSON.stringify(body)
  });
  return !!(r && r.ok);
}

// Botón Open de la pestaña Apps: apagada no la abre (en el móvil no hay tooltip: lo dice el aviso)
function openAppHere(index) {
  if (!appOn(index)) { toast('Turn it on first', true); return; }
  openApp(index);
}

// "Enable ..." + Open + interruptor en una fila; si el texto no cabe, solo baja el botón (.stack).
// Las filas ocultas se miden al mostrar su app.
function fitOpenRows() {
  document.querySelectorAll('.toggle-row.with-open').forEach(r => {
    if (!r.offsetParent) return;
    r.classList.remove('stack');
    const l = r.firstElementChild;
    if (l.scrollWidth > l.clientWidth + 1) r.classList.add('stack');
  });
}
window.addEventListener('resize', fitOpenRows);

async function openApp(index) {
  const r = await api('/open-app?id=' + index);
  if (r && r.ok) toast('App opened ✓');
  else if (r && r.status === 409) toast(t('{app} is off', { app: t(APP_NAMES[index]) }), true);
  else toast('Error opening app', true);
}

async function saveStartup() {
  const next = Object.assign({}, appState, { startup_app: parseInt($('startupApp').value) || 0 });
  if (await postStartup(next)) {
    appState = next;
    renderApps();
    toast('Startup saved ✓');
  } else {
    toast('Error saving startup', true);
  }
}

// ===== Picture: biblioteca de imágenes =====
const PIC_SIZE = 240, PIC_MAX_BYTES = 150 * 1024;

function fmtBytes(b) {
  return b >= 1048576 ? (b / 1048576).toFixed(1) + ' MB' : Math.max(1, Math.round(b / 1024)) + ' KB';
}

async function picLoad() {
  const r = await api('/pic-list');
  if (!r || !r.ok) return;
  const d = await r.json();
  $('picCount').textContent = d.total;
  picCountState = d.total;
  renderIdle();
  const usedPct = d.spiffs_total ? Math.round(100 * (d.spiffs_total - d.free) / d.spiffs_total) : 0;
  $('picMeter').style.width = usedPct + '%';
  const avail = Math.max(0, d.free - d.reserve);
  setT($('picSpace'), '{n} of {max} images · {free} available for images', { n: d.total, max: d.max, free: fmtBytes(avail) });
  const grid = $('picGrid');
  grid.innerHTML = '';
  d.pics.forEach(p => {
    const nn = String(p.n).padStart(2, '0');
    const item = document.createElement('div');
    item.className = 'pic-item';
    const img = document.createElement('img');
    img.alt = t('Image {nn}', { nn });
    img.loading = 'lazy';
    img.src = '/pic/' + nn + '.jpg?t=' + Date.now();
    const bar = document.createElement('div');
    bar.className = 'pic-bar';
    bar.innerHTML = '<span>' + nn + ' · ' + fmtBytes(p.bytes) + '</span>';
    const del = document.createElement('button');
    del.className = 'danger'; del.textContent = t('Delete');
    del.onclick = () => picDelete(p.n);
    bar.appendChild(del);
    item.appendChild(img); item.appendChild(bar);
    grid.appendChild(item);
  });
  $('picEmpty').classList.toggle('hidden', d.total > 0);
}

// Abre la imagen con la orientación EXIF aplicada
async function picBitmap(file) {
  try { return await createImageBitmap(file, { imageOrientation: 'from-image' }); }
  catch (e) {}
  // Navegadores sin esa opción: <img> ya aplica la orientación EXIF
  const url = URL.createObjectURL(file);
  try {
    const img = new Image();
    img.src = url;
    await img.decode();
    return img;
  } catch (e) {
    throw new Error(t('not an image this browser can open'));
  } finally { URL.revokeObjectURL(url); }
}

// Recorte central a 240x240 y JPG normal (baseline) de 150 KB como mucho
async function picPrepare(file) {
  const src = await picBitmap(file);
  const w = src.width, h = src.height;
  if (!w || !h) throw new Error(t('could not read the image'));
  const s = Math.min(w, h);
  const c = document.createElement('canvas');
  c.width = c.height = PIC_SIZE;
  const g = c.getContext('2d');
  g.imageSmoothingQuality = 'high';
  g.fillStyle = '#000';
  g.fillRect(0, 0, PIC_SIZE, PIC_SIZE);
  g.drawImage(src, (w - s) / 2, (h - s) / 2, s, s, 0, 0, PIC_SIZE, PIC_SIZE);
  if (src.close) src.close();
  for (let q = 0.85; q >= 0.25; q -= 0.1) {
    const b = await new Promise(res => c.toBlob(res, 'image/jpeg', q));
    if (!b) break;
    if (b.size <= PIC_MAX_BYTES) return b;
  }
  throw new Error(t('could not make it smaller than 150 KB'));
}

function picMsg(text, err) {
  const li = document.createElement('li');
  li.textContent = text;
  if (err) li.className = 'err';
  $('picMsgs').appendChild(li);
}

async function picUpload(input) {
  const files = Array.from(input.files || []);
  input.value = '';
  if (!files.length) return;
  $('picMsgs').innerHTML = '';
  $('picProgress').classList.remove('hidden');
  let ok = 0;
  for (let i = 0; i < files.length; i++) {
    const f = files[i];
    setT($('picProgressText'), 'Image {i} of {n}: {name}', { i: i + 1, n: files.length, name: f.name });
    $('picProgressBar').style.width = Math.round(100 * i / files.length) + '%';
    try {
      const blob = await picPrepare(f);
      const r = await api('/pic-upload', { method: 'POST', headers: { 'Content-Type': 'image/jpeg' }, body: blob });
      if (!r) throw new Error(t('connection error'));
      let d = {};
      try { d = await r.json(); } catch (e) {}
      if (!r.ok || !d.ok) throw new Error(d.error ? t(d.error) : t('error {code}', { code: r.status }));
      ok++;
      picMsg(t('{name}: added ({size})', { name: f.name, size: fmtBytes(blob.size) }));
    } catch (e) {
      picMsg(f.name + ': ' + e.message, true);
    }
  }
  $('picProgressBar').style.width = '100%';
  setT($('picProgressText'), '{ok} of {n} images added', { ok, n: files.length });
  if (ok) toast(t(ok === 1 ? '1 image added ✓' : '{n} images added ✓', { n: ok }));
  await picLoad();
  await refreshApps();   // la primera imagen activa Picture
}

async function picDelete(n) {
  if (!confirm(t('Delete image {nn}?', { nn: String(n).padStart(2, '0') }))) return;
  const r = await api('/pic-delete?n=' + n, { method: 'POST' });
  if (r && r.ok) toast('Image deleted ✓');
  else toast('Error deleting image', true);
  await picLoad();
  await refreshApps();
}

// Auto display apagado: el intervalo se atenúa y se desactiva, sin perder su valor
function renderPicAuto() {
  const on = $('picAuto').checked;
  $('picInterval').disabled = !on;
  $('picIntervalPair').classList.toggle('off', !on);
}

async function savePicAuto() {
  const auto = $('picAuto').checked;
  renderPicAuto();
  const r = await api('/pic-save', {
    method: 'POST', headers: {'Content-Type':'application/json'}, body: JSON.stringify({ auto })
  });
  if (r && r.ok) {
    toast(auto ? 'Auto display on ✓' : 'Auto display off ✓');
  } else {
    $('picAuto').checked = !auto;
    renderPicAuto();
    toast('Error saving Auto display', true);
  }
}

async function savePicSettings() {
  const payload = {
    interval:   parseInt($('picInterval').value) || 30,
    transition: $('picTransition').value
  };
  const r = await api('/pic-save', {
    method: 'POST', headers: {'Content-Type':'application/json'}, body: JSON.stringify(payload)
  });
  if (r && r.ok) {
    const d = await r.json();
    $('picInterval').value   = d.interval;
    $('picTransition').value = d.transition;
    toast('Picture settings saved ✓');
  } else {
    toast('Error saving Picture settings', true);
  }
}

// Vuelve a leer el estado de las apps (Picture se activa sola con la primera imagen)
async function refreshApps() {
  const r = await api('/api/status');
  if (!r) return;
  appLoadState(await r.json());
}

// Ticker: filas, divisa, fuente de acciones y clave de Alpha Vantage. La clave nunca vuelve
// del dispositivo: solo si hay una guardada y sus 4 últimos caracteres.
let tkCfg = null;
const TK_MAX = 9, TK_PER_PAGE = 3;   // 3 páginas de 3 filas en el Pulse
function tkBuildRows() {
  if ($('tkRows').children.length) return;
  for (let i = 0; i < TK_MAX; i++) {
    if (i % TK_PER_PAGE === 0) {
      const h = document.createElement('div');
      h.className = 'note';
      h.style.margin = i ? '12px 0 6px' : '0 0 6px';
      setT(h, 'Page {n}', { n: i / TK_PER_PAGE + 1 });
      $('tkRows').appendChild(h);
    }
    // Cada fila va en un recuadro; con Divisa se ve (borde ámbar) y junta la fila con sus opciones
    const box = document.createElement('div');
    box.className = 'tk-item';
    box.id = 'tkItem' + i;
    const d = document.createElement('div');
    d.className = 'tk-row';
    d.innerHTML = '<input class="field" id="tkSym' + i + '" maxlength="63" placeholder="' + t('Symbol') + '" autocapitalize="characters">' +
      '<span class="hidden" id="tkPairBox' + i + '" style="display:block"><select class="select" id="tkPair' + i + '">' +
        TK_DA.map(p => '<option value="' + p.pair + '">' + p.pair + '</option>').join('') + '</select></span>' +
      '<select class="select" id="tkType' + i + '"><option value="crypto">' + t('Crypto') + '</option><option value="stock">' + t('Stock') + '</option><option value="fx">' + t('Currency') + '</option></select>' +
      '<input class="field" id="tkLbl' + i + '" maxlength="11" placeholder="' + t('Label') + '">';
    box.appendChild(d);
    // Divisa: fuente, tipo (DolarApi, según el país) y compra o venta (si la serie da las dos)
    const f = document.createElement('div');
    f.className = 'tk-row tk-fx hidden';
    f.id = 'tkFx' + i;
    f.innerHTML = '<label class="pair"><span>' + t('Source') + '</span><select class="select" id="tkFxSrc' + i + '">' +
        '<option value="general">General</option><option value="dolarapi">DolarApi</option></select></label>' +
      '<label class="pair" id="tkFxKindBox' + i + '"><span>' + t('Type') + '</span><select class="select" id="tkFxKind' + i + '"></select></label>' +
      '<label class="pair" id="tkFxSideBox' + i + '"><span>' + t('Buy or sell') + '</span><select class="select" id="tkFxSide' + i + '">' +
        '<option value="sell">' + t('Sell') + '</option><option value="buy">' + t('Buy') + '</option></select></label>';
    box.appendChild(f);
    $('tkRows').appendChild(box);
    $('tkSym' + i).addEventListener('input', tkAvShareUpdate);
    $('tkType' + i).addEventListener('change', () => { tkFxRow(i); tkAvShareUpdate(); });
    $('tkFxSrc' + i).addEventListener('change', () => tkFxRow(i));
    $('tkPair' + i).addEventListener('change', () => tkFxRow(i));
  }
}
// Divisas. General: cualquier par de códigos ISO de esta lista (los de open.er-api.com).
// DolarApi: solo estos pares (base USD) y, por país, sus tipos; sides: la serie da compra y venta.
const TK_ISO = new Set('AEDAFNALLAMDANGAOAARSAUDAWGAZNBAMBBDBDTBGNBHDBIFBMDBNDBOBBRLBSDBTNBWPBYNBZDCADCDFCHFCLFCLPCNHCNYCOPCRCCUPCVECZKDJFDKKDOPDZDEGPERNETBEURFJDFKPFOKGBPGELGGPGHSGIPGMDGNFGTQGYDHKDHNLHRKHTGHUFIDRILSIMPINRIQDIRRISKJEPJMDJODJPYKESKGSKHRKIDKMFKRWKWDKYDKZTLAKLBPLKRLRDLSLLYDMADMDLMGAMKDMMKMNTMOPMRUMURMVRMWKMXNMYRMZNNADNGNNIONOKNPRNZDOMRPABPENPGKPHPPKRPLNPYGQARRONRSDRUBRWFSARSBDSCRSDGSEKSGDSHPSLESLLSOSSRDSSPSTNSYPSZLTHBTJSTMTTNDTOPTRYTTDTVDTWDTZSUAHUGXUSDUYUUZSVESVNDVUVWSTXAFXCDXCGXDRXOFXPFYERZARZMWZWGZWL'.match(/.../g));
const TK_DA = [
  { pair: 'USD/ARS', kinds: [['oficial', 'Official'], ['blue', 'Blue'], ['bolsa', 'MEP (Bolsa)'], ['ccl', 'CCL'], ['mayorista', 'Wholesale']], sides: true },
  { pair: 'USD/VES', kinds: [['oficial', 'Official (in force)'], ['paralelo', 'Parallel']], sides: false },
  { pair: 'USD/MXN', kinds: [['fix', 'FIX']], sides: false },
  { pair: 'USD/CLP', kinds: [], sides: true },
  { pair: 'USD/BOB', kinds: [['oficial', 'Official']], sides: true },
  { pair: 'USD/UYU', kinds: [], sides: true },
  { pair: 'USD/COP', kinds: [['trm', 'TRM']], sides: false },
  { pair: 'USD/BRL', kinds: [], sides: true },
];
// "eur/mxn", "EURMXN" o "EUR-MXN" -> "EUR/MXN"; '' si no son dos códigos de la lista distintos
function tkFxNorm(s) {
  const m = String(s || '').toUpperCase().replace(/[\s/-]/g, '').match(/^([A-Z]{3})([A-Z]{3})$/);
  return m && m[1] !== m[2] && TK_ISO.has(m[1]) && TK_ISO.has(m[2]) ? m[1] + '/' + m[2] : '';
}
function tkFxRow(i, kind) {
  const fx = $('tkType' + i).value === 'fx', da = fx && $('tkFxSrc' + i).value === 'dolarapi';
  $('tkFx' + i).classList.toggle('hidden', !fx);
  $('tkItem' + i).classList.toggle('fx', fx);
  $('tkSym' + i).classList.toggle('hidden', da);
  $('tkPairBox' + i).classList.toggle('hidden', !da);
  $('tkSym' + i).placeholder = t(fx ? 'Pair (EUR/MXN)' : 'Symbol');
  const p = TK_DA.find(x => x.pair === $('tkPair' + i).value) || TK_DA[0];
  const ks = $('tkFxKind' + i), prev = kind !== undefined ? kind : ks.value;
  ks.innerHTML = p.kinds.map(([v, n]) => '<option value="' + v + '">' + t(n) + '</option>').join('');
  if (p.kinds.some(([v]) => v === prev)) ks.value = prev;
  $('tkFxKindBox' + i).classList.toggle('hidden', !da || p.kinds.length < 2);
  $('tkFxSideBox' + i).classList.toggle('hidden', !da || !p.sides);
  let any = false;
  for (let k = 0; k < TK_MAX; k++) any = any || $('tkType' + k).value === 'fx';
  $('tkFxHelp').classList.toggle('hidden', !any);
  tkRenderSource();
}
// Más de 3 acciones con Alpha Vantage: cada una cada max(6 h, 24 h × acciones / 12) (como el Pulse)
function tkAvShareUpdate() {
  let n = 0;
  for (let i = 0; i < TK_MAX; i++) if ($('tkSym' + i).value.trim() && $('tkType' + i).value === 'stock') n++;
  const show = n > 3 && $('tkSource').value !== 'yahoo';
  $('tkAvShare').classList.toggle('hidden', !show);
  if (show) setT($('tkAvShare'), 'With {n} stocks, each one updates about every {h} h: the Pulse makes at most 12 Alpha Vantage requests a day.', { n, h: Math.max(6, Math.round(24 * n / 12)) });
}
function tkRenderSource() {
  const yahoo = $('tkSource').value === 'yahoo';
  $('tkYahooBox').classList.toggle('hidden', !yahoo);
  $('tkAvBox').classList.toggle('hidden', yahoo);
  let er = false, da = false;
  for (let i = 0; i < TK_MAX && $('tkType' + i); i++) if ($('tkType' + i).value === 'fx') {
    if ($('tkFxSrc' + i).value === 'dolarapi') da = true; else er = true;
  }
  setT($('tkAttrib'), 'Data: {src}', { src: 'CoinGecko, Alpha Vantage' + (yahoo && $('tkYahooOk').checked ? ', Yahoo Finance' : '') +
                                            (er ? ', ExchangeRate-API' : '') + (da ? ', DolarApi' : '') });
  tkAvShareUpdate();
}
function tkRender() {
  tkBuildRows();
  const rows = (tkCfg && tkCfg.rows) || [];
  for (let i = 0; i < TK_MAX; i++) {
    const r = rows[i] || {};
    const fx = r.type === 'fx', da = fx && r.fx_src === 'dolarapi';
    $('tkSym' + i).value = da ? '' : (r.symbol || '');
    $('tkType' + i).value = r.type === 'stock' || fx ? r.type : 'crypto';
    $('tkLbl' + i).value = r.label || '';
    $('tkFxSrc' + i).value = da ? 'dolarapi' : 'general';
    if (da) $('tkPair' + i).value = r.symbol;
    $('tkFxSide' + i).value = r.fx_side === 'buy' ? 'buy' : 'sell';
    tkFxRow(i, da ? r.fx_kind : '');
  }
  const fxBad = rows.filter(r => r.type === 'fx' && r.bad).map(r => r.symbol);
  $('tkFxBad').classList.toggle('hidden', !fxBad.length);
  if (fxBad.length) setT($('tkFxBad'), 'No rate for: {p}', { p: [...new Set(fxBad)].join(', ') });
  $('tkCurrency').value = tkCfg && tkCfg.currency === 'usd' ? 'usd' : 'eur';
  $('tkSource').value = tkCfg && tkCfg.source === 'yahoo' ? 'yahoo' : 'alphavantage';
  $('tkYahooOk').checked = !!(tkCfg && tkCfg.yahoo_ok);
  $('tkRotate').value = String([10, 20, 30, 60].includes(tkCfg && tkCfg.rotate) ? tkCfg.rotate : 0);
  const saved = !!(tkCfg && tkCfg.key_saved);
  setT($('tkKeyState'), saved ? 'Key saved (…{tail})' : 'No key saved', { tail: saved ? tkCfg.key_tail : '' });
  $('tkKeyDel').classList.toggle('hidden', !saved);
  $('tkKey').value = '';
  tkRenderSource();
  tkShowBad([...new Set(rows.filter(r => r.type === 'crypto' && r.bad).map(r => r.symbol))]);
}
// Cripto que CoinGecko no conoce: aviso y, tras guardar, una sugerencia de /search hecha desde
// el navegador (CoinGecko responde con CORS abierto). Una búsqueda por id desconocido, máx. 3;
// si falla (429, sin Internet, sin CORS) queda solo el aviso.
function tkShowBad(ids, sug) {
  const el = $('tkBad');
  el.classList.toggle('hidden', !ids.length);
  el.textContent = '';
  if (!ids.length) return;
  const s = document.createElement('span');
  setT(s, 'Not found on CoinGecko: {ids}', { ids: ids.join(', ') });
  el.appendChild(s);
  (sug || []).forEach(c => {
    const x = document.createElement('span');
    setT(x, 'Did you mean {id} ({name})?', { id: c.id, name: c.name });
    el.appendChild(document.createTextNode(' '));
    el.appendChild(x);
  });
}
async function tkSuggest(ids) {
  const sug = [];
  for (const q of ids.slice(0, 3)) {
    try {
      const r = await fetch('https://api.coingecko.com/api/v3/search?query=' + encodeURIComponent(q));
      if (!r.ok) break;
      const coins = (await r.json()).coins || [];
      const c = coins.find(x => (x.symbol || '').toLowerCase() === q) || coins[0];
      if (c && c.id && c.id !== q) sug.push({ id: c.id, name: c.name || c.id });
    } catch (e) { break; }
  }
  if (sug.length) tkShowBad(ids, sug);
}
async function tkLoad() {
  const r = await api('/ticker-config');
  if (!r || !r.ok) return;
  tkCfg = await r.json();
  tkRender();
}
async function tkPost(body) {
  const r = await api('/ticker-save', { method: 'POST', headers: {'Content-Type':'application/json'}, body: JSON.stringify(body) });
  if (!r) return false;
  const d = await r.json().catch(() => ({}));
  if (!r.ok || !d.ok) { toast(d.error ? 'Ticker: ' + t(d.error) : t('Error saving Ticker'), true); return false; }
  tkCfg = d;
  tkRender();
  const unknown = d.unknown || [];
  if (unknown.length) {
    tkShowBad(unknown);
    toast(t('Not found on CoinGecko: {ids}', { ids: unknown.join(', ') }), true);
    tkSuggest(unknown);
  }
  return true;
}
async function tkSave() {
  const rows = [];
  for (let i = 0; i < TK_MAX; i++) {
    const type = $('tkType' + i).value, label = $('tkLbl' + i).value.trim();
    if (type === 'fx') {
      const src = $('tkFxSrc' + i).value;
      if (src === 'dolarapi') {
        const p = TK_DA.find(x => x.pair === $('tkPair' + i).value);
        rows.push({ symbol: p.pair, type, label, fx_src: src, fx_kind: p.kinds.length ? $('tkFxKind' + i).value : '',
                    fx_side: p.sides ? $('tkFxSide' + i).value : 'sell' });
        continue;
      }
      const raw = $('tkSym' + i).value.trim();
      if (!raw) continue;
      const pair = tkFxNorm(raw);
      if (!pair) { toast(t('Row {n}: {pair} is not a currency pair. Use two different ISO codes, like EUR/MXN.', { n: i + 1, pair: raw }), true); return; }
      rows.push({ symbol: pair, type, label, fx_src: src });
      continue;
    }
    const symbol = $('tkSym' + i).value.trim();
    if (symbol) rows.push({ symbol, type, label });
  }
  const source = $('tkSource').value;
  const yahoo_ok = $('tkYahooOk').checked;
  if (source === 'yahoo' && !yahoo_ok) { toast('Tick the Yahoo notice to use it', true); return; }
  const body = { rows, currency: $('tkCurrency').value, source, yahoo_ok, rotate: Number($('tkRotate').value) };
  const key = $('tkKey').value.trim();
  if (key) body.key = key;
  if (await tkPost(body) && !(tkCfg.unknown || []).length) toast('Ticker saved ✓');
}
async function tkDelKey() {
  if (!confirm(t('Remove the saved Alpha Vantage key?'))) return;
  if (await tkPost({ clear_key: true })) toast('Key removed ✓');
}

// ===== Gráfica cripto: monedas, divisa, intervalo y rotación (/chart-config, /chart-save) =====
// Las monedas nuevas se comprueban en Binance en el Pulse, en segundo plano: mientras
// validating, se vuelve a pedir /chart-config cada 2 s.
const GR_MAX = 6;
let grPoll = null;
function grBuild() {
  if ($('grCoins').children.length) return;
  for (let i = 0; i < GR_MAX; i++) {
    const x = document.createElement('input');
    x.className = 'field'; x.id = 'grCoin' + i; x.maxLength = 10;
    x.setAttribute('list', 'grCoinList'); x.setAttribute('autocapitalize', 'characters');
    x.placeholder = t('Coin');
    x.addEventListener('input', () => { x.value = x.value.toUpperCase().replace(/[^A-Z0-9]/g, ''); });
    $('grCoins').appendChild(x);
  }
}
function grShowResults(d) {
  const el = $('grMsg');
  el.textContent = '';
  const lines = [];
  if (d.validating) lines.push(d.retry_s > 0 ? ['Binance is limiting requests: retrying in {s} s', { s: d.retry_s }] : ['Checking on Binance…', null]);
  (d.results || []).forEach(r => {
    if (r.st === 'usdt' && d.quote !== 'USDT') lines.push(['{c} has no EUR pair: using {c}/USDT', { c: r.code }]);
    else if (r.st === 'missing') lines.push(['Not found on Binance: {c}', { c: r.code }]);
    else if (r.st === 'error') lines.push(['Could not check {c} ({err})', { c: r.code, err: r.err || '' }]);
  });
  el.classList.toggle('hidden', !lines.length);
  lines.forEach(([k, v]) => { const s = document.createElement('div'); setT(s, k, v || undefined); el.appendChild(s); });
}
function grRender(d) {
  grBuild();
  const coins = d.coins || [];
  for (let i = 0; i < GR_MAX; i++) $('grCoin' + i).value = coins[i] || '';
  $('grQuote').value = d.quote === 'USDT' ? 'USDT' : 'EUR';
  $('grInterval').value = ['1h', '4h', '1d'].includes(d.interval) ? d.interval : '4h';
  $('grRotate').value = String([10, 20, 30, 60].includes(d.rotate) ? d.rotate : 0);
  grShowResults(d);
}
async function grLoad() {
  grBuild();
  const r = await api('/chart-config');
  if (!r || !r.ok) return;
  const d = await r.json();
  grRender(d);
  if (d.validating) grWait(d, false);
}
function grWait(d, fromSave) {
  clearTimeout(grPoll);
  if (d.validating) {
    grShowResults(d);
    grPoll = setTimeout(async () => {
      const r = await api('/chart-config');
      if (r && r.ok) grWait(await r.json(), fromSave);
    }, 2000);
    return;
  }
  grRender(d);
  if (!fromSave) return;
  const warn = (d.results || []).some(x => x.st === 'missing' || x.st === 'error');
  toast(warn ? 'Crypto chart saved with warnings' : 'Crypto chart saved ✓', warn);
}
async function grSave() {
  const coins = [];
  for (let i = 0; i < GR_MAX; i++) { const c = $('grCoin' + i).value.trim().toUpperCase(); if (c) coins.push(c); }
  const body = { coins, quote: $('grQuote').value, interval: $('grInterval').value, rotate: Number($('grRotate').value) };
  const r = await api('/chart-save', { method: 'POST', headers: {'Content-Type':'application/json'}, body: JSON.stringify(body) });
  if (!r) return;
  const d = await r.json().catch(() => ({}));
  if (!r.ok || !d.ok) { toast(d.error ? t(d.error) : t('Error saving Crypto chart'), true); return; }
  grWait(d, true);
}

// ===== Focus: tiempo inicial, tiempos para elegir y descanso (/focus-save) =====
function fxRender(d) {
  $('fxDefault').value = d.focus_default || 25;
  $('fxBreak').value   = (typeof d.focus_break === 'number') ? d.focus_break : 5;
  $('fxTimes').value   = (Array.isArray(d.focus_times) && d.focus_times.length ? d.focus_times : [15, 25, 45, 60]).join(', ');
}
async function fxSave() {
  const def = Number($('fxDefault').value), brk = Number($('fxBreak').value);
  const times = $('fxTimes').value.split(/[\s,;]+/).filter(s => s).map(Number);
  if (!Number.isInteger(def) || def < 1 || def > 180) { toast('Starting time: 1 to 180 minutes', true); return; }
  if (!Number.isInteger(brk) || brk < 0 || brk > 60) { toast('Break: 0 to 60 minutes', true); return; }
  if (!times.length || times.length > 6 || times.some(n => !Number.isInteger(n) || n < 1 || n > 180)) {
    toast('Times: up to 6, each from 1 to 180 minutes', true); return;
  }
  const r = await api('/focus-save', { method: 'POST', headers: {'Content-Type':'application/json'},
                                       body: JSON.stringify({ default: def, times, break: brk }) });
  if (!r) return;
  const d = await r.json().catch(() => ({}));
  if (r.ok && d.ok) { fxRender(d); toast('Focus saved ✓'); }
  else toast(d.error ? 'Focus: ' + t(d.error) : t('Error saving Focus'), true);
}

// "Show Fable": campo opcional de /startup-save (el resto se conserva)
async function saveShowFable() {
  const on = $('showFable').checked;
  const r = await api('/startup-save', {
    method: 'POST', headers: {'Content-Type':'application/json'}, body: JSON.stringify({ show_fable: on })
  });
  if (r && r.ok) {
    toast(on ? 'Show Fable on ✓' : 'Show Fable off ✓');
  } else {
    $('showFable').checked = !on;
    toast('Error saving Show Fable', true);
  }
}

// Claude Code: cc_on, cc_alert y cc_done, campos opcionales de /startup-save
async function saveCc(key, id, label) {
  const on = $(id).checked;
  const r = await api('/startup-save', {
    method: 'POST', headers: {'Content-Type':'application/json'}, body: JSON.stringify({ [key]: on })
  });
  if (r && r.ok) {
    toast(t(on ? '{x} on ✓' : '{x} off ✓', { x: t(label) }));
  } else {
    $(id).checked = !on;
    toast(t('Error saving {x}', { x: t(label) }), true);
  }
}

// "Stay on Home Assistant": campo opcional de /startup-save (el resto se conserva)
async function saveHaStay() {
  const stay = $('haStay').checked;
  const r = await api('/startup-save', {
    method: 'POST', headers: {'Content-Type':'application/json'}, body: JSON.stringify({ ha_stay: stay })
  });
  if (r && r.ok) {
    toast(stay ? 'Stay on Home Assistant on ✓' : 'Stay on Home Assistant off ✓');
  } else {
    $('haStay').checked = !stay;
    toast('Error saving Home Assistant', true);
  }
}

// Interruptores "Enable <app>" de las pestañas de Apps
async function saveAppToggle() {
  const next = Object.assign({}, appState, { claude: $('appClaudeOn').checked, ha: $('appHaOn').checked,
                                              pic: $('appPicOn').checked, ticker: $('appTickerOn').checked,
                                              chart: $('appChartOn').checked, focus: $('appFocusOn').checked });
  if (await postStartup(next)) {
    appState = next;
    toast('Apps saved ✓');
  } else {
    toast('Error saving apps', true);
  }
  renderApps();   // si falla, los interruptores vuelven al estado guardado
}

// Zonas horarias: lista completa servida por /api/zones (se pide una sola vez)
const TZ_DEFAULT = 'Europe/Madrid';
const TZ_ETC_GROUP = 'Etc (advanced)';
let tzNames = [];
let tzLoading = null;
function loadZones() {
  if (!tzLoading) {
    tzLoading = fetch('/api/zones')
      .then(r => r.json())
      .then(a => { tzNames = Array.isArray(a) ? a : []; return tzNames; })
      .catch(() => { tzLoading = null; return tzNames; });   // se puede reintentar
  }
  return tzLoading;
}
function tzLabel(name) { return name.replace(/_/g, ' '); }
// Rellena un <select> con <optgroup> por región (lo anterior a la primera "/");
// las Etc/* van al final en "Etc (advanced)". Las opciones muestran el nombre IANA completo.
function tzFill(sel, current) {
  const names = tzNames.length ? tzNames : [current || TZ_DEFAULT];   // sin lista: solo la actual
  const groups = new Map();
  names.forEach(n => {
    const i = n.indexOf('/');
    const region = i > 0 ? n.slice(0, i) : n;
    const key = region === 'Etc' ? TZ_ETC_GROUP : region;
    let g = groups.get(key);
    if (!g) { g = document.createElement('optgroup'); g.label = t(key); groups.set(key, g); }
    const o = document.createElement('option');
    o.value = n;
    o.textContent = tzLabel(n);
    g.appendChild(o);
  });
  const keys = [...groups.keys()].sort((a, b) =>
    (a === TZ_ETC_GROUP) - (b === TZ_ETC_GROUP) || a.localeCompare(b));
  sel.innerHTML = '';
  keys.forEach(k => sel.appendChild(groups.get(k)));
  sel.value = names.includes(current) ? current : (names.includes(TZ_DEFAULT) ? TZ_DEFAULT : names[0]);
}

// Al elegir una ciudad del buscador: selecciona su zona si está en la lista;
// si no, deja el selector como estaba y avisa. No guarda (se guarda con Save).
function tzAutoSelect(selId, noteId, tz) {
  const note = $(noteId);
  if (!tz) { note.classList.add('hidden'); return; }
  if (tzNames.includes(tz)) {
    $(selId).value = tz;
    note.classList.add('hidden');
  } else {
    setT(note, 'Timezone {tz} is not in the list. Choose the closest one.', { tz });
    note.classList.remove('hidden');
  }
}
function tzNoteHide(noteId) { $(noteId).classList.add('hidden'); }

// Init
async function init() {
  const r = await api('/api/status');
  if (!r) return;
  const d = await r.json();
  fwVersion = d.fw || '';
  otaNext = d.ota_next_bytes > 0 ? d.ota_next_bytes : 0;
  if (/^[a-z0-9-]{1,32}$/.test(d.board || '') && d.board !== 'smalltv-pro') {   // canal de otra placa
    UPDATE_BIN_PREFIX = 'https://releases.latiddo.com/pulse/' + d.board + '/';
    UPDATE_URL = UPDATE_BIN_PREFIX + 'latest.json';
  }
  touchRender(d);
  nightRender(d);
  // El Pulse ya comprobó latest.json: el aviso sale al momento. La consulta del navegador
  // queda de respaldo (p. ej. si el Pulse aún no ha comprobado).
  if (d.update_available) {
    showUpdate({ version: d.update_version, notes: d.update_notes, notes_es: d.update_notes_es, url: d.update_url,
                 md5: d.update_md5, size: d.update_size });
  }
  langSeen(d);                       // automático: el Pulse usa en pantalla el idioma de este portal
  if (!d.ap) checkUpdate();          // en modo AP no hay internet
  await loadZones();   // lista de zonas (también para el asistente del modo AP)
  // Nombre del producto: marca + modelo (MODEL_NAME en config.h es el único sitio)
  const prod = 'Latiddo' + (d.model ? ' ' + d.model : '');
  document.title = prod;
  document.querySelectorAll('.prodName').forEach(el => el.textContent = prod);
  $('chipHost').textContent = d.hostname ? d.hostname + '.local' : '-';
  $('chipIp').textContent   = d.ip;
  $('chipWifi').textContent = d.ssid || t('Connected');
  $('chipFw').textContent   = d.fw || '-';   // solo la instalada; la nueva va en el aviso de actualización
  const pct = Math.round((255 - d.brightness) / 2.55);
  $('chipBrt').textContent  = pct + '%';
  $('brtSlider').value      = pct;
  $('brtVal').textContent   = pct + '%';
  $('wifiSsid').value       = d.ssid || '';

  $('ssToggle').checked     = d.ss_enabled;
  $('autoSwitch').checked   = d.auto_switch;
  $('showFable').checked    = d.show_fable !== false;
  $('ccOn').checked         = d.cc_on !== false;
  $('ccAlert').checked      = d.cc_alert !== false;
  $('ccDone').checked       = d.cc_done !== false;
  $('ssTimeout').value      = d.ss_timeout;
  $('ssCity').value         = d.ss_city || '';
  tzFill($('ssTz'), d.tz);
  $('clkHour12').checked = !!d.hour12;
  $('clkDateFmt').value  = String(d.date_fmt || 0);
  ssLoadSaved(d);
  if (d.ss_lat && d.ss_lat !== 0) {
    setT($('ssCoords'), 'lat: ' + d.ss_lat.toFixed(4) + ' | lon: ' + d.ss_lon.toFixed(4));
  }
  setWeatherNote(d);

  appLoadState(d);

  // Modo AP: asistente de tres pasos en lugar de la página normal
  if (d.ap) { apInit(d); return; }

  scanWifi();
}

// ===== AP Mode Setup =====
const AP_PRESETS = ['Madrid','Barcelona','Valencia','Sevilla','Bilbao','Lisbon','Paris','London','Berlin','Rome','New York'];
let apNets = [];   // redes escaneadas {ss, r, e}
let apEnc  = -1;   // -1 = manual/desconocida, 0 = abierta, 1 = cifrada
let apToastTimer = null;
let apActive = false;   // el asistente está en pantalla

function apToast(title, msg, warn) {
  const el = $('apToast');
  $('apToastT').textContent = t(title);
  $('apToastM').textContent = t(msg || '');
  el.className = 'ap-toast show' + (warn ? ' warn' : '');
  clearTimeout(apToastTimer);
  apToastTimer = setTimeout(() => { el.className = 'ap-toast' + (warn ? ' warn' : ''); }, 3200);
}

function apPill(active) {
  [1, 2, 3].forEach(i => {
    const p = $('apPill' + i);
    p.classList.toggle('active', i === active);
    p.classList.toggle('done', i < active);
  });
}

async function apPost(url, body) {
  try {
    return await fetch(url, {
      method: 'POST',
      headers: {'Content-Type': 'application/json'},
      body: JSON.stringify(body)
    });
  } catch (e) { return null; }
}

function apInit(d) {
  apActive = true;
  document.querySelector('.topbar').classList.add('hidden');
  document.querySelector('.wrap').classList.add('hidden');
  $('apSetup').classList.add('show');

  // Paso 1: ciudad guardada + presets
  $('apCity').value = d.ss_city || '';
  $('apCity').oninput = () => $('apCity').classList.remove('bad');
  const pr = $('apPresets');
  AP_PRESETS.forEach(name => {
    const b = document.createElement('button');
    b.className = 'ap-chip';
    b.type = 'button';
    b.textContent = name;
    b.onclick = () => { $('apCity').value = name; $('apCity').classList.remove('bad'); };
    pr.appendChild(b);
  });

  // Paso 2: tabla de zonas, seleccionada la zona guardada
  tzFill($('apTz'), d.tz);

  // Paso 3
  $('apSsid').oninput = apSsidTyped;
  $('apPwd').oninput  = () => $('apPwd').classList.remove('bad');
  apHelp();
  apPill(1);
}

// Al pasar de paso, la página baja sola al inicio del siguiente (suave; sin animación con
// prefers-reduced-motion). Si la página es demasiado corta para que ese paso llegue arriba,
// el asistente crece lo justo (min-height) para que pueda.
function apScrollTo(id) {
  const el = $(id), box = $('apSetup');
  const reduce = window.matchMedia && window.matchMedia('(prefers-reduced-motion: reduce)').matches;
  const boxTop = box.getBoundingClientRect().top + window.scrollY;
  const elTop  = el.getBoundingClientRect().top + window.scrollY;
  box.style.minHeight = Math.ceil(elTop - boxTop + window.innerHeight) + 'px';
  el.scrollIntoView({ behavior: reduce ? 'auto' : 'smooth', block: 'start' });
}

// Paso 1
function apGoStep2() {
  $('apStep2').classList.remove('hide');
  apPill(2);
  apScrollTo('apStep2');
  apScanWifi();
}

async function apSaveCity() {
  const city = $('apCity').value.trim();
  if (!city) {
    $('apCity').classList.add('bad');
    $('apCity').focus();
    apToast('City required', 'Enter a city name or tap Skip.', true);
    return;
  }
  const btn = $('apCityBtn');
  btn.disabled = true;
  const r = await apPost('/setup-ubicacion', {ciudad: city});
  btn.disabled = false;
  if (!r || !r.ok) { apToast('Save failed', 'Could not save the city. Try again.', true); return; }
  setT($('apCitySaved'), 'Saved city: {c}', { c: city });
  $('apCitySaved').classList.add('show');
  apToast('City saved', city);
  apGoStep2();
}

function apSkipCity() { apGoStep2(); }

// Paso 2
function apGoStep3() {
  $('apStep3').classList.remove('hide');
  apPill(3);
  apScrollTo('apStep3');
}

async function apSaveTz() {
  const tz = $('apTz').value;
  const btn = $('apTzBtn');
  btn.disabled = true;
  const r = await apPost('/setup-ubicacion', {tz});
  btn.disabled = false;
  if (!r || !r.ok) { apToast('Save failed', 'Could not save the time zone. Try again.', true); return; }
  setT($('apTzSaved'), 'Saved time zone: {tz}', { tz: tzLabel(tz) });
  $('apTzSaved').classList.add('show');
  apToast('Time zone saved', tzLabel(tz));
  apGoStep3();
}

function apSkipTz() { apGoStep3(); }

// Paso 3
async function apScanWifi() {
  const sel = $('apWifi');
  const btn = $('apScanBtn');
  btn.disabled = true;
  sel.innerHTML = '<option value="">' + t('Scanning...') + '</option>';
  let data = [];
  try {
    const r = await fetch('/wifi-scan');
    data = await r.json();
  } catch (e) {
    apToast('Scan failed', 'Could not scan Wi-Fi. Try again.', true);
  }
  btn.disabled = false;

  // Una entrada por SSID (la de mejor señal), ordenadas de más a menos señal
  const best = {};
  data.forEach(n => {
    if (!n.ss) return;
    if (!best[n.ss] || n.r > best[n.ss].r) best[n.ss] = n;
  });
  apNets = Object.values(best).sort((a, b) => b.r - a.r);
  apRenderNets();
}

// Lista de redes del paso 3 (también al cambiar de idioma)
function apRenderNets() {
  const sel = $('apWifi');
  sel.innerHTML = '';
  const first = document.createElement('option');
  first.value = '';
  first.textContent = apNets.length ? t('Select Wi-Fi ({n} found)', { n: apNets.length }) : t('No Wi-Fi found');
  sel.appendChild(first);
  apNets.forEach((n, i) => {
    const o = document.createElement('option');
    const lvl = n.r >= 70 ? '📶🟢 ' + t('Strong') : n.r >= 40 ? '📶🟠 ' + t('Medium') : '📶🔴 ' + t('Weak');
    o.value = String(i);
    o.textContent = lvl + ': ' + n.ss + ' (' + n.r + '%)';
    o.setAttribute('translate', 'no');
    sel.appendChild(o);
  });

  // Mantener la selección si el SSID escrito sigue en la lista
  apSsidTyped();
}

function apPickWifi() {
  const v = $('apWifi').value;
  if (v === '') {
    apEnc = -1;
  } else {
    const n = apNets[parseInt(v, 10)];
    $('apSsid').value = n.ss;
    $('apSsid').classList.remove('bad');
    apEnc = n.e;
  }
  apHelp();
}

function apSsidTyped() {
  const s = $('apSsid').value.trim();
  $('apSsid').classList.remove('bad');
  const i = apNets.findIndex(n => n.ss === s);
  apEnc = i >= 0 ? apNets[i].e : -1;
  $('apWifi').value = i >= 0 ? String(i) : '';
  apHelp();
}

function apHelp() {
  const s = $('apSsid').value.trim();
  let msg, showPwd = true;
  if (!s)              { msg = 'Scan Wi-Fi first or type the SSID manually.'; }
  else if (apEnc === 0) { msg = 'Open Wi-Fi selected. No password is needed.'; showPwd = false; }
  else if (apEnc === 1) { msg = 'Encrypted Wi-Fi selected. Enter a password with at least 8 characters.'; }
  else                 { msg = 'Manual SSID entered. Enter a password if this Wi-Fi is encrypted.'; }
  $('apWifiHelp').textContent = t(msg);
  $('apPwdRow').classList.toggle('hide', !showPwd);
  if (!showPwd) $('apPwd').value = '';
}

async function apSaveWifi() {
  const ssid = $('apSsid').value.trim();
  const pwd  = apEnc === 0 ? '' : $('apPwd').value;
  if (!ssid) {
    $('apSsid').classList.add('bad');
    $('apSsid').focus();
    apToast('SSID required', 'Select a scanned Wi-Fi or type its name.', true);
    return;
  }
  const needsPwd = apEnc === 1 || (apEnc === -1 && pwd.length > 0);
  if (needsPwd && pwd.length < 8) {
    $('apPwd').classList.add('bad');
    $('apPwd').focus();
    apToast('Password too short', 'Encrypted Wi-Fi needs at least 8 characters.', true);
    return;
  }

  const btn = $('apWifiBtn');
  btn.disabled = true;
  btn.textContent = t('Connecting...');
  const r = await apPost('/wifi-save', {ssid, pwd});
  let txt = '';
  if (r) { try { txt = (await r.text()).trim(); } catch (e) {} }

  if (r && r.ok && txt === 'OK') {
    ['apStep1', 'apStep2', 'apStep3'].forEach(id => $(id).classList.add('hide'));
    $('apResSsid').textContent = ssid;
    $('apResult').classList.remove('hide');
    apPill(4);
    apScrollTo('apResult');
  } else {
    apToast('Save failed', 'Could not connect. Check the password.', true);
    btn.disabled = false;
    btn.textContent = t('Save Wi-Fi And Reboot');
  }
}

init();
</script>
</body>
</html>
)rawliteral";

// ============================================================
// HANDLERS
// ============================================================
// La página sale con el idioma guardado desde el principio (sin esperar a /api/status ni
// mostrar antes el inglés): se añade <script>var PULSE_LANG=...</script> justo después de <head>.
void handleRoot() {
  static const char HEAD[] = "<head>";
  const char* m = strstr(index_html, HEAD);
  size_t total = strlen(index_html);
  size_t cut = m ? (size_t)(m - index_html) + sizeof(HEAD) - 1 : 0;
  char js[96];
  snprintf(js, sizeof(js), "\n<script>var PULSE_LANG=\"%s\",PULSE_LANG_SEEN=\"%s\";</script>",
           ui_lang, ui_lang_seen);
  server.setContentLength(total + strlen(js));
  server.send(200, "text/html", "");
  server.sendContent(index_html, cut);
  server.sendContent(js);
  server.sendContent(index_html + cut, total - cut);
}

// POST /lang?set=<""|en|es> (selector EN / ES del portal) y/o ?seen=<en|es> (idioma que el
// portal ha elegido en automático, para la pantalla). Solo se escribe si cambia.
void handleLang() {
  bool esBefore = uiEs();
  if (server.hasArg("set")) {
    String v = server.arg("set");
    if (v.length() >= sizeof(ui_lang) || !uiLangValid(v.c_str())) {
      server.send(400, "application/json", "{\"ok\":false,\"error\":\"lang must be empty, en or es\"}");
      return;
    }
    if (strcmp(v.c_str(), ui_lang) != 0) { strlcpy(ui_lang, v.c_str(), sizeof(ui_lang)); prefs.putString("lang", ui_lang); }
  }
  if (server.hasArg("seen")) {
    String v = server.arg("seen");
    if (v == "en" || v == "es") {
      if (strcmp(v.c_str(), ui_lang_seen) != 0) { strlcpy(ui_lang_seen, v.c_str(), sizeof(ui_lang_seen)); prefs.putString("lang_seen", ui_lang_seen); }
    }
  }
  server.send(200, "application/json", String("{\"ok\":true,\"lang\":\"") + ui_lang +
              "\",\"lang_seen\":\"" + ui_lang_seen + "\"}");
  // Textos de la pantalla: el reloj y Claude se repintan solos (su clave incluye el idioma)
  if (uiEs() != esBefore) {
    if (currentState == STATE_MENU) drawMenu();
    else if (currentState == STATE_CLAUDECODE) ccOverlayDraw();
  }
}

// Motivo del último arranque (diagnóstico)
const char* resetReasonName() {
  switch (esp_reset_reason()) {
    case ESP_RST_POWERON:   return "poweron";
    case ESP_RST_SW:        return "software";
    case ESP_RST_PANIC:     return "panic";
    case ESP_RST_INT_WDT:   return "int_wdt";
    case ESP_RST_TASK_WDT:  return "task_wdt";
    case ESP_RST_WDT:       return "wdt";
    case ESP_RST_BROWNOUT:  return "brownout";
    case ESP_RST_DEEPSLEEP: return "deepsleep";
    case ESP_RST_EXT:       return "ext";
    case ESP_RST_SDIO:      return "sdio";
    default:                return "unknown";
  }
}

void handleStatus() {
  String json = "{";
  // "device" y "fw" identifican el equipo en la red: deben seguir siendo públicos
  // aunque se añada contraseña al resto de campos (no contienen nada sensible)
  json += "\"device\":\""         + String(DEVICE_ID)        + "\",";
  json += "\"model\":\""          + String(MODEL_NAME)       + "\",";
  json += "\"hostname\":\""       + String(device_hostname)  + "\",";
  json += "\"fw\":\""             + String(FW_VERSION)       + "\",";
  json += "\"board\":\""          + String(BOARD_NAME)       + "\",";
  json += "\"install_url\":\""    + String(INSTALL_BASE_URL) + "\",";
  json += "\"sesion\":"           + String(sesion)           + ",";
  json += "\"semanal\":"          + String(semanal)          + ",";
  json += "\"reset_h\":"          + String(reset_h)          + ",";
  json += "\"reset_m\":"          + String(reset_m)          + ",";
  json += "\"reset_label\":\""    + String(reset_label)      + "\",";
  json += "\"extra_used\":"       + String(extra_used)       + ",";
  json += "\"extra_limit\":"      + String(extra_limit)      + ",";
  json += "\"extra_label\":\""    + String(extra_label)      + "\",";
  json += "\"datos_recibidos\":"  + String(datos_recibidos ? "true" : "false") + ",";
  json += "\"data_state\":\""     + String(claudeDataStateName()) + "\",";
  json += "\"last_update_s\":"    + String(claudeSecondsSinceUpdate()) + ",";
  json += "\"session_pct\":"      + String(sesion)           + ",";
  json += "\"weekly_pct\":"       + String(semanal)          + ",";
  json += "\"fable_pct\":"        + String(fable_pct)        + ",";
  json += "\"show_fable\":"       + String(show_fable ? "true" : "false") + ",";
  json += "\"session_reset_remaining_s\":" + String(claudeRemaining(session_reset_s)) + ",";
  json += "\"weekly_reset_remaining_s\":"  + String(claudeRemaining(weekly_reset_s))  + ",";
  json += "\"ip\":\""             + WiFi.localIP().toString() + "\",";
  json += "\"ssid\":\""           + WiFi.SSID()              + "\",";
  json += "\"brightness\":"       + String(brightness)       + ",";
  nightStatusJson(json);    // night_on, night_start, night_end, night_brt, night_state, night_wake_remaining_s
  json += "\"ss_enabled\":"       + String(ss_enabled ? "true" : "false") + ",";
  json += "\"ss_timeout\":"       + String(ss_timeout)       + ",";
  json += "\"ss_city\":\""        + String(ss_city)          + "\",";
  json += "\"ss_lat\":"           + String(ss_lat, 4)        + ",";
  json += "\"ss_lon\":"           + String(ss_lon, 4)        + ",";
  json += "\"auto_switch\":"      + String(auto_switch ? "true" : "false") + ",";
  json += "\"ha_image_ready\":"   + String(ha_image_ready ? "true" : "false") + ",";
  json += "\"startup_app\":"      + String(startup_app)                       + ",";
  json += "\"app_ss_on\":"        + String(app_ss_on     ? "true" : "false")  + ",";
  json += "\"app_claude_on\":"    + String(app_claude_on ? "true" : "false")  + ",";
  json += "\"app_ha_on\":"        + String(app_ha_on     ? "true" : "false")  + ",";
  json += "\"app_pic_on\":"       + String(app_pic_on    ? "true" : "false")  + ",";
  tickerStatusJson(json);   // app_ticker_on y diagnóstico del Ticker (nunca la clave)
  chartStatusJson(json);    // app_graph_on y graph_*: par, intervalo, edad, error, peso usado
  focusStatusJson(json);    // app_focus_on, focus_state, focus_remaining_s y ajustes de Focus
  updateStatusJson(json);   // update_available, versión, notas, url, md5, tamaño, comprobación
  ccStatusJson(json);       // Claude Code en vivo (cc_*) y versión del puente (bridge_*)
  json += "\"pic_count\":"        + String(picCount())       + ",";
  json += "\"pic_interval\":"     + String(pic_interval)     + ",";
  json += "\"pic_transition\":\"" + String(pic_transition ? "fade" : "none") + "\",";
  json += "\"pic_auto\":"         + String(pic_auto ? "true" : "false") + ",";
  json += "\"ap\":"               + String((WiFi.getMode() & WIFI_AP) ? "true" : "false") + ",";
  json += "\"lang\":\""           + String(ui_lang)          + "\",";
  json += "\"lang_seen\":\""      + String(ui_lang_seen)     + "\",";
  json += "\"tz\":\""             + String(tz_name)          + "\",";
  json += "\"hour12\":"           + String(clk_hour12 ? "true" : "false") + ",";
  json += "\"date_fmt\":"         + String(clk_date_fmt)     + ",";
  json += "\"idle_screen\":"      + String(idle_screen)      + ",";
  json += "\"ha_stay\":"          + String(ha_stay ? "true" : "false") + ",";
  json += "\"alert_active\":"     + String(alertInWindow() ? "true" : "false") + ",";
  json += "\"alert_remaining_s\":" + String(alertRemainingS()) + ",";
  // Diagnóstico (solo lectura): pantalla actual, Home Assistant y último cambio de pantalla
  json += "\"current_app\":\""    + String(stateName(currentState))  + "\",";
  json += "\"ha_timeout\":"       + String(ha_timeout)                + ",";
  json += "\"ha_prev_state\":\""  + String(stateName(ha_prev_state)) + "\",";
  if (lt_valid) {
    json += "\"last_transition\":{\"from\":\"" + String(stateName(lt_from)) +
            "\",\"to\":\"" + String(stateName(lt_to)) +
            "\",\"reason\":\"" + String(lt_reason) +
            "\",\"t_s\":" + String(lt_ms / 1000UL) + "},";
  } else {
    json += "\"last_transition\":null,";
  }
  // Diagnóstico (solo lectura): reinicios y toques
  json += "\"uptime_s\":"         + String(millis() / 1000UL)  + ",";
  json += "\"reset_reason\":\""  + String(resetReasonName())  + "\",";
  if (crash_valid) {
    json += "\"last_crash\":{\"reset_reason\":\"" + String(resetReasonName()) +
            "\",\"step\":\"" + String(crash_step) +
            "\",\"uptime_s\":" + String(crash_uptime_s) + "},";
  } else {
    json += "\"last_crash\":null,";
  }
  json += "\"free_heap\":"        + String(ESP.getFreeHeap())    + ",";
  json += "\"min_free_heap\":"    + String(ESP.getMinFreeHeap()) + ",";
  json += "\"max_alloc_heap\":"   + String(ESP.getMaxAllocHeap()) + ",";
  json += "\"ha_uploads\":"       + String(ha_uploads)           + ",";
  json += "\"ha_uploads_bad\":"   + String(ha_uploads_bad)       + ",";
  json += "\"ha_redraw_skipped\":" + String(ha_redraw_skipped)   + ",";
  json += "\"ha_last_upload_s\":" + String(ha_last_upload_ms ? (long)((millis() - ha_last_upload_ms) / 1000UL) : -1L) + ",";
  json += "\"ha_last_upload_bytes\":" + String(ha_last_upload_bytes) + ",";
  json += "\"ha_file\":\""        + String(haCurPath() ? haCurPath() : "") + "\",";
  json += "\"ha_last_error\":\""  + String(ha_last_error)      + "\",";
  json += "\"touch_raw\":"        + String(touchRaw())         + ",";
  if (TOUCH_SELECTABLE) {               // esp32-4mb: modo elegido, el detectado / en uso y su umbral
    json += "\"touch_mode\":\""     + String(touchModeName(touch_mode))   + "\",";
    json += "\"touch_detected\":\"" + String(touchModeName(touch_active)) + "\",";
    json += "\"touch_rest\":"       + String(touch_rest)       + ",";
    json += "\"touch_threshold\":"  + String(touch_threshold)  + ",";
  }
  json += "\"touch_events\":"     + String(touch_events)       + ",";
  json += "\"last_touch_s\":"     + String(touch_events ? (long)((millis() - last_touch_ms) / 1000UL) : -1L) + ",";
  json += "\"touch_min\":"        + String(touch_min)          + ",";
  json += "\"touch_idle_min\":"   + String(touch_idle_min)     + ",";
  json += "\"touch_last_dur_ms\":" + String(touch_last_dur_ms) + ",";
  json += "\"touch_last_min\":"   + String(touch_last_min)     + ",";
  json += "\"touch_long_events\":" + String(touch_long_events) + ",";
  json += "\"touch_glitch_runs\":" + String(touch_glitch_runs) + ",";
  json += "\"touch_min_ms\":"     + String(TOUCH_MIN_MS)      + ",";
  json += "\"touch_short_last_ms\":" + String(touch_short_last_ms) + ",";
  json += "\"touch_cancelled\":"   + String(touch_cancelled)   + ",";
  json += "\"touch_max_gap_ms\":"  + String(touch_max_gap_ms) + ",";
  // Memoria: partición OTA en uso, firmware, SPIFFS (solo lectura, no se muestra en el portal)
  const esp_partition_t* slot = esp_ota_get_running_partition();
  json += "\"app_slot_bytes\":"   + String(slot ? slot->size : 0) + ",";
  json += "\"fw_bytes\":"         + String(fw_image_bytes)     + ",";
  // Diagnóstico de flash (solo lectura): tamaño real del chip (JEDEC), el que declara la cabecera
  // de la app en marcha (nibble alto del byte 3: 0 = 1 MB ... 4 = 16 MB; 0 = cabecera ilegible)
  // y el de la ranura que recibiría la próxima OTA (0 si no hay)
  static int flash_hdr_mb = -1;
  if (flash_hdr_mb < 0) {
    esp_image_header_t hdr;
    flash_hdr_mb = 0;
    if (slot && esp_partition_read(slot, 0, &hdr, sizeof(hdr)) == ESP_OK &&
        hdr.magic == ESP_IMAGE_HEADER_MAGIC && hdr.spi_size <= ESP_IMAGE_FLASH_SIZE_128MB)
      flash_hdr_mb = 1 << hdr.spi_size;
  }
  const esp_partition_t* next = esp_ota_get_next_update_partition(NULL);
  json += "\"flash_chip_bytes\":" + String(ESP.getFlashChipSize()) + ",";
  json += "\"flash_hdr_mb\":"     + String(flash_hdr_mb)       + ",";
  json += "\"ota_next_bytes\":"   + String(next ? next->size : 0) + ",";
  // SHA-256 de la app en marcha: según ESP-IDF, para una app con hash añadido (hash_appended) es
  // el SHA-256 añadido al final de la imagen, comprobado antes de devolverlo = los 32 últimos
  // bytes del .bin exportado. Lo usa make-release.py --verify-ip. Se calcula una vez (lee la app).
  static char app_sha[65] = "";
  if (!app_sha[0] && slot) {
    uint8_t h[32];
    if (esp_partition_get_sha256(slot, h) == ESP_OK)
      for (int i = 0; i < 32; i++) snprintf(app_sha + 2 * i, 3, "%02x", h[i]);
  }
  json += "\"app_sha256\":\""     + String(app_sha)            + "\",";
  json += "\"spiffs_total\":"     + String(SPIFFS.totalBytes()) + ",";
  json += "\"spiffs_used\":"      + String(spiffsUsed())       + ",";   // nunca mayor que el total
  json += "\"spiffs_used_raw\":"  + String(SPIFFS.usedBytes());     // lo que da SPIFFS, sin limitar
  json += "}";
  server.send(200, "application/json", json);
}

// GET /api/zones — array JSON con todos los nombres de TZ_ZONES.
// Se envía por trozos (chunked) desde un buffer fijo, sin construir un String enorme.
void handleZones() {
  server.setContentLength(CONTENT_LENGTH_UNKNOWN);
  server.send(200, "application/json", "");

  char buf[512];
  size_t len = 0;
  buf[len++] = '[';
  for (int i = 0; i < TZ_COUNT; i++) {
    const char* n = TZ_ZONES[i].name;
    size_t need = strlen(n) + 3;                 // coma + 2 comillas
    if (len + need + 1 > sizeof(buf)) {          // +1 para el ']' final
      server.sendContent(buf, len);
      len = 0;
    }
    if (i > 0) buf[len++] = ',';
    buf[len++] = '"';
    memcpy(buf + len, n, strlen(n));
    len += strlen(n);
    buf[len++] = '"';
  }
  buf[len++] = ']';
  server.sendContent(buf, len);
  server.sendContent("");                        // fin de la respuesta chunked
}

void handleApiUpdate() {
  // App Claude apagada: se acepta y se ignora (no se guarda, no cambia de pantalla)
  if (!app_claude_on) {
    server.send(200, "application/json", "{\"ok\":true,\"ignored\":true}");
    return;
  }
  if (server.arg("plain").length() == 0) {
    server.send(400, "application/json", "{\"error\":\"no body\"}");
    return;
  }
  StaticJsonDocument<640> doc;
  DeserializationError err = deserializeJson(doc, server.arg("plain"));
  if (err) {
    server.send(400, "application/json", "{\"error\":\"json invalido\"}");
    return;
  }
  // Versión del puente (desde 1.1.0 la manda en cada envío; sin ella, desconocida)
  bridgeVersionFrom(doc["bridge_version"] | "");
  // Estado antes de este envío, para decidir si es un cambio real
  const bool firstData = !datos_recibidos;
  const bool wasStale  = (claudeDataState() == CLAUDE_STALE);
  prev_sesion  = sesion;
  prev_semanal = semanal;
  prev_fable   = fable_pct;
  // Fable: opcional; si el envío no lo trae, -1 (no disponible)
  JsonVariant vfab = doc["fable"];
  fable_pct = (vfab.isNull() || !vfab.is<float>()) ? -1 : constrain((int)lroundf(vfab.as<float>()), 0, 100);
  sesion      = constrain((int)(doc["sesion"]  | 0), 0, 100);
  semanal     = constrain((int)(doc["semanal"] | 0), 0, 100);
  reset_h     = doc["reset_h"]     | 0;
  reset_m     = doc["reset_m"]     | 0;
  extra_used  = doc["extra_used"]  | 0.0;
  extra_limit = doc["extra_limit"] | 0.0;
  strlcpy(reset_label, doc["reset_label"] | "", sizeof(reset_label));
  strlcpy(extra_label, doc["extra_label"] | "", sizeof(extra_label));
  // Segundos hasta cada reinicio en el momento del envío (-1 = desconocido; máx. 30 días)
  const long MAX_RESET_S = 30L * 86400L;
  JsonVariant vs = doc["session_reset_s"];
  if (!vs.isNull())                 session_reset_s = (int)constrain(vs.as<long>(), 0L, MAX_RESET_S);
  else if (reset_h > 0 || reset_m > 0) session_reset_s = (int)constrain((long)reset_h * 3600L + (long)reset_m * 60L, 0L, MAX_RESET_S);
  else                              session_reset_s = -1;
  JsonVariant vw = doc["weekly_reset_s"];
  weekly_reset_s = vw.isNull() ? -1 : (int)constrain(vw.as<long>(), 0L, MAX_RESET_S);

  // Cambio real: cambia sesion o semanal, primer dato desde el arranque, o los datos
  // estaban en STALE. Un latido con los mismos valores no lo es, ni un cambio solo de
  // reset_label o de las cuentas atrás. Cruzar el 90 % siempre es un cambio real.
  // Fable cuenta solo si cambia entre dos valores: que aparezca o desaparezca no (la línea de
  // estado no lo envía, y con los dos scripts en marcha alternaría en cada envío)
  const bool fableChange = fable_pct >= 0 && prev_fable >= 0 && fable_pct != prev_fable;
  const bool realChange = firstData || wasStale || sesion != prev_sesion || semanal != prev_semanal ||
                          fableChange;

  datos_recibidos  = true;
  lastDataReceived = millis();               // LIVE/STALE y cuenta atrás
  if (realChange) lastDataChanged = millis(); // timeout del salvapantallas

  if (currentState == STATE_CLAUDE) {
    drawClaudeRefresh();   // repinta por zonas, sin borrar la pantalla
  } else if (alertShowing()) {
    // Un aviso de HA en pantalla tiene prioridad: el cambio se anota y, al terminar el aviso,
    // se decide si se salta a Claude (loop)
    if (realChange) alert_switch = true;
  } else if (auto_switch && realChange && app_claude_on && canAutoSwitchFrom(currentState)) {
    // Desde Clock, Picture o Home Assistant (salvo "Stay on Home Assistant"); nunca desde el
    // menú (quien navega). Al salir de Home Assistant su timeout ya no aplica.
    if (currentState == STATE_HOMEASSISTANT) ha_timeout = 0;
    goToState(STATE_CLAUDE, "auto_switch");
  }

  server.send(200, "application/json", "{\"ok\":true}");
}

void handleSsSave() {
  if (server.arg("plain").length() == 0) {
    server.send(400, "application/json", "{\"error\":\"no body\"}");
    return;
  }
  StaticJsonDocument<384> doc;
  DeserializationError err = deserializeJson(doc, server.arg("plain"));
  if (err) {
    server.send(400, "application/json", "{\"error\":\"json parse error\"}");
    return;
  }

  // Zona horaria: nombre de la tabla; vacío o desconocido = no se cambia
  const char* tz = doc["tz"] | "";
  if (strlen(tz) > 0 && tzPosix(tz)) {
    strlcpy(tz_name, tz, sizeof(tz_name));
    prefs.putString("tz_name", tz_name);
    applyTimezone();
  }

  ss_enabled = doc["enabled"] | false;
  ss_timeout = doc["timeout"] | 10;

  // Formato del reloj: opcional. Si no viene (p. ej. un portal de una versión anterior
  // en caché, o la tarjeta Screensaver), se conserva el valor actual.
  bool fmtChanged = false;
  if (doc["hour12"].is<bool>()) {
    bool h12 = doc["hour12"].as<bool>();
    if (h12 != clk_hour12) { clk_hour12 = h12; prefs.putBool("hour12", clk_hour12); fmtChanged = true; }
  }
  // Pantalla en reposo: opcional y se conserva si no viene (igual que el formato del reloj)
  const uint8_t  idleScreenBefore = idle_screen;
  const AppState idleBefore       = idleState();   // la pantalla en reposo efectiva de antes
  if (doc["idle_screen"].is<int>()) {
    int is = doc["idle_screen"].as<int>();
    if (is < 0 || is > 3) is = 0;            // 0 Clock, 1 Picture, 2 Home Assistant, 3 Ticker; otro: Clock
    if (is != idle_screen) { idle_screen = (uint8_t)is; prefs.putUChar("idle_screen", idle_screen); }
  }
  if (doc["date_fmt"].is<int>()) {
    int df = doc["date_fmt"].as<int>();
    if (df >= 0 && df <= 2 && df != clk_date_fmt) {
      clk_date_fmt = (uint8_t)df; prefs.putUChar("date_fmt", clk_date_fmt); fmtChanged = true;
    }
  }

  const char* city = doc["city"] | "";
  float newLat = doc["lat"] | 0.0f;
  float newLon = doc["lon"] | 0.0f;

  if (strlen(city) > 0) {
    // Comparar ANTES de copiar (antes se comparaba después y nunca detectaba el cambio)
    bool cambio = strcmp(city, ss_city) != 0;
    // Misma ciudad pero otras coordenadas (p. ej. otra "Valencia" en el buscador)
    bool coordsCambian = (newLat != 0.0f && newLon != 0.0f) &&
                         (newLat != ss_lat || newLon != ss_lon);
    const char* ccIn = doc["cc"] | "";
    strlcpy(ss_city, city, sizeof(ss_city));
    if (newLat != 0.0f && newLon != 0.0f) {
      // Ciudad elegida en el buscador: coordenadas y país vienen del portal
      ss_lat = newLat;
      ss_lon = newLon;
      if (strlen(ccIn) == 2) {
        setCountryCode(ss_cc, ccIn);
      } else if (cambio || ss_cc[0] == '\0') {
        float lat = 0, lon = 0;
        char cc[3] = "";
        geocodeCity(city, lat, lon, cc);   // solo para el país; se respetan lat/lon
        strlcpy(ss_cc, cc, sizeof(ss_cc));
      }
    } else if (cambio) {
      // Ciudad escrita a mano: geocodificar
      float lat = 0, lon = 0;
      char cc[3] = "";
      if (geocodeCity(city, lat, lon, cc)) {
        ss_lat = lat;
        ss_lon = lon;
      } else {
        ss_lat = 0; ss_lon = 0;            // pendiente: se reintenta al arrancar
      }
      strlcpy(ss_cc, cc, sizeof(ss_cc));
    }
    if (cambio || coordsCambian) {
      resetWeather();
      weatherRefresh = true;   // el loop pedirá el tiempo y redibujará (sin HTTP aquí)
    }
    prefs.putFloat("ss_lat",   ss_lat);
    prefs.putFloat("ss_lon",   ss_lon);
    prefs.putString("ss_city", ss_city);
    prefs.putString("ss_cc",   ss_cc);
  } else {
    ss_lat = 0; ss_lon = 0;
    ss_city[0] = '\0';
    ss_cc[0] = '\0';
    resetWeather();
    weatherRefresh = true;     // redibujar ("Set your city in the portal")
    ss_feels_like = -999.0;
    prefs.putFloat("ss_lat",   0);
    prefs.putFloat("ss_lon",   0);
    prefs.putString("ss_city", "");
    prefs.putString("ss_cc",   "");
  }

  prefs.putBool("ss_en",     ss_enabled);
  prefs.putInt("ss_timeout", ss_timeout);

  // Idle screen distinta: si el Pulse está ahora en la pantalla en reposo anterior (nunca
  // Claude, el menú ni Focus, y no durante un aviso de Home Assistant), pasa ya a la nueva
  bool idleSwitch = false;
  AppState idleNow = idleBefore;
  if (idle_screen != idleScreenBefore) {
    idleNow = idleState();
    bool haBusy = currentState == STATE_HOMEASSISTANT &&
                  (alertInWindow() || ha_timeout > 0 || focusActive());
    idleSwitch = idleNow != idleBefore && currentState == idleBefore && !haBusy;
  }

  // Nuevo formato: redibujar ya el reloj si está en pantalla (si no, al volver a él)
  if (fmtChanged && currentState == STATE_SCREENSAVER && !idleSwitch) drawScreensaver();

  server.send(200, "application/json", "{\"ok\":true}");
  if (idleSwitch) goToState(idleNow, "screensaver");   // después de responder (Clock pide el tiempo)
}

void handleSsGeocode() {
  String city = server.arg("city");
  if (city.length() == 0) {
    server.send(400, "application/json", "{\"ok\":false}");
    return;
  }

  HTTPClient http;
  char url[400];
  snprintf(url, sizeof(url),
    "https://geocoding-api.open-meteo.com/v1/search?name=%s&count=10&language=en&format=json",
    urlEncode(city.c_str()).c_str());

  http.begin(url);
  http.setTimeout(5000);
  http.setConnectTimeout(3000);
  wdtFeed();
  int code = http.GET();
  wdtFeed();
  if (code != 200) {
    http.end();
    server.send(200, "application/json", "{\"ok\":false}");
    return;
  }

  // 10 resultados ocupan ~4 KB (con códigos postales, ids, etc.).
  // JsonDocument (ArduinoJson 7, memoria dinámica) + filtro: solo se guardan los campos usados.
  JsonDocument filter;
  filter["results"][0]["name"]         = true;
  filter["results"][0]["admin1"]       = true;
  filter["results"][0]["country"]      = true;
  filter["results"][0]["latitude"]     = true;
  filter["results"][0]["longitude"]    = true;
  filter["results"][0]["country_code"] = true;
  filter["results"][0]["timezone"]     = true;
  filter["results"][0]["population"]   = true;

  JsonDocument doc;
  DeserializationError err = deserializeJson(doc, http.getString(),
                                             DeserializationOption::Filter(filter));
  http.end();
  if (err) {
    server.send(200, "application/json", "{\"ok\":false}");
    return;
  }

  if (!doc["results"] || doc["results"].size() == 0) {
    server.send(200, "application/json", "{\"ok\":false,\"results\":[]}");
    return;
  }

  // Ordenar por población descendente (sin población = 0, al final).
  // Inserción estable: con la misma población se mantiene el orden de Open-Meteo.
  JsonArray results = doc["results"];
  int n = results.size();
  if (n > 10) n = 10;
  int  idx[10];
  long pop[10];
  for (int i = 0; i < n; i++) {
    idx[i] = i;
    pop[i] = results[i]["population"] | 0L;
  }
  for (int i = 1; i < n; i++) {
    int  ki = idx[i];
    long kp = pop[i];
    int  j  = i - 1;
    while (j >= 0 && pop[j] < kp) {
      idx[j + 1] = idx[j];
      pop[j + 1] = pop[j];
      j--;
    }
    idx[j + 1] = ki;
    pop[j + 1] = kp;
  }
  int outN = (n < 8) ? n : 8;   // como máximo 8 resultados

  String json = "{\"ok\":true,\"results\":[";
  for (int i = 0; i < outN; i++) {
    JsonObject r = results[idx[i]];
    if (i > 0) json += ",";
    json += "{";
    json += "\"name\":\"" + String(r["name"] | "") + "\",";
    json += "\"admin1\":\"" + String(r["admin1"] | "") + "\",";
    json += "\"country\":\"" + String(r["country"] | "") + "\",";
    json += "\"lat\":"  + String((float)r["latitude"],  4) + ",";
    json += "\"lon\":"  + String((float)r["longitude"], 4) + ",";
    json += "\"cc\":\"" + String(r["country_code"] | "") + "\",";
    json += "\"tz\":\"" + String(r["timezone"] | "") + "\",";
    json += "\"pop\":"  + String(pop[i]);
    json += "}";
  }
  json += "]}";
  server.send(200, "application/json", json);
}

// POST /update (multipart, campo "firmware"). Opcional ?md5=<32 hex>: Update.setMD5 hace que
// Update.end() rechace la imagen si su MD5 no coincide (lo usa "Install update" del portal).
// Opcional ?size=<bytes> (lo envía el portal): si no cabe en la ranura OTA se rechaza sin
// escribir nada, y la subida debe tener exactamente ese tamaño.
// Update.begin no se llama hasta el primer trozo, tras comprobar la cabecera de la imagen
// (otaCheckHeader): un .bin que no vale no llega a tocar la flash.
// ota_err guarda el primer fallo para que la respuesta lo diga y el Pulse no se reinicie.
static const char* ota_err = nullptr;
static char        ota_msg[128];            // mensajes con números (ota_err apunta aquí)
static String      ota_md5;
static uint32_t    ota_size = 0;            // 0 = tamaño desconocido (subida sin ?size=)

static bool otaMd5Valid(const String& m) {
  if (m.length() != 32) return false;
  for (size_t i = 0; i < m.length(); i++) if (!isxdigit((unsigned char)m[i])) return false;
  return true;
}

static const char* otaInvalidMsg() {
  return uiEs() ? "El archivo no es un firmware de ESP32 válido" : "The file is not a valid ESP32 firmware";
}

// Cabecera del primer trozo: magic 0xE9, chip ESP32, descriptor de app (0xABCD5432 en el
// offset 32) y que la flash que declara (nibble alto del byte 3) no sea mayor que la del chip.
// nullptr si vale; si no, el mensaje para la respuesta (ES/EN).
static const char* otaCheckHeader(const uint8_t* b, size_t n) {
  const size_t need = sizeof(esp_image_header_t) + sizeof(esp_image_segment_header_t) + sizeof(uint32_t);
  if (n < need) return otaInvalidMsg();
  esp_image_header_t h;
  memcpy(&h, b, sizeof(h));
  uint32_t desc;
  memcpy(&desc, b + sizeof(esp_image_header_t) + sizeof(esp_image_segment_header_t), sizeof(desc));
  if (h.magic != ESP_IMAGE_HEADER_MAGIC || h.chip_id != ESP_CHIP_ID_ESP32 ||
      desc != ESP_APP_DESC_MAGIC_WORD || h.spi_size > ESP_IMAGE_FLASH_SIZE_128MB)
    return otaInvalidMsg();
  uint32_t img_mb  = 1UL << h.spi_size;
  uint32_t chip_mb = ESP.getFlashChipSize() >> 20;
  if (img_mb > chip_mb) {
    snprintf(ota_msg, sizeof(ota_msg), uiEs()
             ? "Este firmware no es para este Pulse: necesita %lu MB de flash y este tiene %lu MB"
             : "This firmware is not for this Pulse: it needs %lu MB of flash and this one has %lu MB",
             (unsigned long)img_mb, (unsigned long)chip_mb);
    return ota_msg;
  }
  return nullptr;
}

// Marca de placa en el flujo de /update (ver BOARD_TAG en config.h): se busca en todos los
// trozos, también si queda partida entre dos. El patrón se guarda cifrado con XOR y se descifra
// con una clave volatile al empezar, para que no aparezca literal en el .bin (si no, el propio
// escáner sería una coincidencia).
static const uint8_t OTA_TAG_ENC[7] = { 0xA5 ^ 0x3C, 0x5A ^ 0x3C, 'L' ^ 0x3C, 'T' ^ 0x3C,
                                        'D' ^ 0x3C, 'B' ^ 0x3C, ':' ^ 0x3C };
static volatile uint8_t ota_tag_key = 0x3C;
static uint8_t ota_tag_pat[7];
static uint8_t ota_tag_pos;                 // bytes del patrón ya vistos (7 = leyendo la placa)
static char    ota_tag_cur[33];             // placa que se está leyendo
static uint8_t ota_tag_len;
static uint8_t ota_tag_count;               // marcas válidas encontradas
static char    ota_tag_foreign[33];         // primera marca que no es la de este Pulse ("" = ninguna)

static void otaTagReset() {
  for (size_t i = 0; i < sizeof(ota_tag_pat); i++) ota_tag_pat[i] = OTA_TAG_ENC[i] ^ ota_tag_key;
  ota_tag_pos = ota_tag_len = ota_tag_count = 0;
  ota_tag_foreign[0] = '\0';
}

static void otaTagFeed(const uint8_t* b, size_t n) {
  const uint8_t P = sizeof(ota_tag_pat);
  for (size_t i = 0; i < n; i++) {
    uint8_t c = b[i];
    if (ota_tag_pos < P) {                  // el primer byte (0xA5) no se repite en el patrón
      if (c == ota_tag_pat[ota_tag_pos]) ota_tag_pos++;
      else ota_tag_pos = (c == ota_tag_pat[0]) ? 1 : 0;
      if (ota_tag_pos == P) ota_tag_len = 0;
    } else if (c == 0 && ota_tag_len > 0) { // fin de la placa: marca válida
      ota_tag_cur[ota_tag_len] = '\0';
      if (ota_tag_count < 255) ota_tag_count++;
      if (strcmp(ota_tag_cur, BOARD_NAME) != 0 && !ota_tag_foreign[0])
        strlcpy(ota_tag_foreign, ota_tag_cur, sizeof(ota_tag_foreign));
      ota_tag_pos = 0;
    } else if (ota_tag_len < 32 && ((c >= 'a' && c <= 'z') || (c >= '0' && c <= '9') || c == '-')) {
      ota_tag_cur[ota_tag_len++] = (char)c;
    } else {                                // no era una marca
      ota_tag_pos = (c == ota_tag_pat[0]) ? 1 : 0;
    }
  }
}

void handleUpload() {
  HTTPUpload& upload = server.upload();
  TraceScope tr(TR_OTA);
  traceDetail("/update");
  wdtFeed();                                // ~1.5 MB por trozos: puede pasar de 30 s en total
  if (upload.status == UPLOAD_FILE_START) {
    ota_err = nullptr;
    ota_size = 0;
    otaTagReset();
    if (Update.isRunning()) Update.abort();   // restos de una subida anterior sin terminar
    ota_md5 = server.arg("md5");
    if (ota_md5.length() && !otaMd5Valid(ota_md5)) { ota_err = "bad md5 parameter"; return; }
    String sz = server.arg("size");
    if (sz.length()) {
      for (size_t i = 0; i < sz.length(); i++)
        if (!isdigit((unsigned char)sz[i])) { ota_err = "bad size parameter"; return; }
      ota_size = strtoul(sz.c_str(), nullptr, 10);
      if (ota_size == 0 || sz.length() > 9) { ota_err = "bad size parameter"; return; }
      const esp_partition_t* next = esp_ota_get_next_update_partition(NULL);
      uint32_t slot = next ? next->size : 0;
      if (ota_size > slot) {
        snprintf(ota_msg, sizeof(ota_msg), uiEs()
                 ? "El firmware (%lu bytes) no cabe en la ranura OTA de este Pulse (%lu bytes)"
                 : "The firmware (%lu bytes) does not fit in this Pulse's OTA slot (%lu bytes)",
                 (unsigned long)ota_size, (unsigned long)slot);
        ota_err = ota_msg;
        Serial.printf("OTA rejected: %s\n", ota_err);
        return;
      }
    }
  } else if (upload.status == UPLOAD_FILE_WRITE) {
    if (ota_err) return;
    if (!Update.isRunning()) {              // primer trozo: comprobar la cabecera antes de nada
      ota_err = otaCheckHeader(upload.buf, upload.currentSize);
      if (ota_err) { Serial.printf("OTA rejected: %s\n", ota_err); return; }
      if (!Update.begin(ota_size ? ota_size : UPDATE_SIZE_UNKNOWN)) {
        ota_err = Update.errorString();
        Serial.printf("OTA error: %s\n", ota_err);
        return;
      }
      if (ota_md5.length()) Update.setMD5(ota_md5.c_str());   // después de begin(), que lo borra
    }
    if (Update.write(upload.buf, upload.currentSize) != upload.currentSize) {
      ota_err = Update.errorString();
      Serial.println("OTA write error");
      return;
    }
    otaTagFeed(upload.buf, upload.currentSize);
  } else if (upload.status == UPLOAD_FILE_END) {
    if (ota_err) { if (Update.isRunning()) Update.abort(); return; }
    if (!Update.isRunning()) { ota_err = otaInvalidMsg(); return; }   // archivo vacío
    // Marca de otra placa: se descarta ANTES de Update.end (que es lo que activa la ranura).
    // Sin marca (GeekMagic, Latiddo <= 3.15.0) se acepta como antes.
    Serial.printf("OTA board tags: %u%s%s\n", ota_tag_count, ota_tag_foreign[0] ? ", foreign " : "", ota_tag_foreign);
    if (ota_tag_foreign[0]) {
      Update.abort();
      snprintf(ota_msg, sizeof(ota_msg), uiEs()
               ? "Este firmware es para otra placa (%s). Este Pulse es %s."
               : "This firmware is for another board (%s). This Pulse is %s.",
               ota_tag_foreign, BOARD_NAME);
      ota_err = ota_msg;
      Serial.printf("OTA rejected: %s\n", ota_err);
      return;
    }
    // Con ?size= la subida tiene que estar completa; sin él, vale lo recibido
    if (Update.end(ota_size == 0)) {
      Serial.println("OTA update OK");
    } else {
      ota_err = Update.errorString();      // p. ej. "MD5 Check Failed"
      Serial.printf("OTA error: %s\n", ota_err);
    }
  } else if (upload.status == UPLOAD_FILE_ABORTED) {
    if (Update.isRunning()) Update.abort();
    ota_err = "upload interrupted";
  }
}

void handleBrightness() {
  int val = server.arg("v").toInt();
  if (val >= 0 && val <= 255) {
    brightness = val;
    if (currentState != STATE_NIGHT) blWrite(brightness);   // dormido: sigue el brillo de noche
    prefs.putInt("brightness", brightness);
  }
  server.send(200, "text/plain", "OK");
}

// POST /touch-mode?m=auto|ttp223|cable (solo esp32-4mb): guarda el modo y lo aplica ya
void handleTouchMode() {
  String m = server.arg("m");
  uint8_t v = m == "auto" ? TM_AUTO : m == "ttp223" ? TM_TTP223 : m == "cable" ? TM_CABLE : 255;
  if (v == 255) { server.send(400, "application/json", "{\"ok\":false,\"error\":\"mode\"}"); return; }
  touch_mode = v;
  prefs.putUChar("touch_mode", touch_mode);
  touchApply();
  String j = "{\"ok\":true,\"touch_mode\":\"" + String(touchModeName(touch_mode)) +
             "\",\"touch_detected\":\"" + String(touchModeName(touch_active)) +
             "\",\"touch_rest\":" + String(touch_rest) + ",\"touch_threshold\":" + String(touch_threshold) + "}";
  server.send(200, "application/json", j);
}

void handleRestart() {
  server.send(200, "text/plain", "Rebooting...");
  delay(500);
  ESP.restart();
}

// POST /wifi-reset: borra solo las credenciales Wi-Fi y reinicia (sin Wi-Fi: modo AP)
void handleWifiReset() {
  server.send(200, "application/json", "{\"ok\":true}");
  delay(300);
  WiFi.disconnect(true, true);   // borra solo las credenciales Wi-Fi
  delay(300);
  ESP.restart();
}

// Borra los archivos de SPIFFS del usuario uno a uno (sin SPIFFS.format): primero los que
// crea el firmware (Picture, Home Assistant) y luego cualquier otro que quede. Alimenta el
// watchdog en cada paso.
static void factoryWipeFiles() {
  char path[16];
  for (int n = 0; n < PIC_MAX; n++) {
    picPath(n, path, sizeof(path));
    spiffsDrop(path);
    wdtFeed();
  }
  for (int i = 0; i < 3; i++) { spiffsDrop(HA_FILES[i]); wdtFeed(); }
  spiffsDrop("/ha.tmp");
  for (int pass = 0; pass < 32; pass++) {        // el resto, en tandas de 16 rutas
    String paths[16];
    int n = 0;
    File root = SPIFFS.open("/");
    if (!root) break;
    File e = root.openNextFile();
    while (e && n < 16) {
      if (!e.isDirectory()) paths[n++] = String(e.path());
      e.close();
      e = root.openNextFile();
      wdtFeed();
    }
    if (e) e.close();
    root.close();
    if (n == 0) break;
    int removed = 0;
    for (int i = 0; i < n; i++) { if (SPIFFS.remove(paths[i])) removed++; wdtFeed(); }
    if (removed == 0) break;                     // nada se pudo borrar: no insistir
  }
}

// POST /factory-reset con confirm=RESET: deja el Pulse como recién instalado. Borra todas las
// claves de Preferences "pulse" (ajustes, apps, Focus, Ticker y su clave, ciudad, zona,
// brillo...), los archivos del usuario en SPIFFS y las credenciales Wi-Fi; el firmware no se
// toca. Arranca en el asistente del modo AP. Sin confirm=RESET: 400 y no se borra nada.
void handleFactoryReset() {
  if (server.arg("confirm") != "RESET") {
    server.send(400, "application/json", "{\"ok\":false,\"error\":\"type RESET to confirm\"}");
    return;
  }
  server.send(200, "application/json", "{\"ok\":true}");
  delay(300);
  wdtFeed();
  factoryWipeFiles();
  prefs.clear();                 // espacio "pulse" entero
  wdtFeed();
  WiFi.disconnect(true, true);   // credenciales Wi-Fi
  delay(300);
  ESP.restart();
}

// ============================================================
// Home Assistant — /app.json, /brt.json y /set?brt en escala 0–255
// ============================================================
// geekmagic-hacs ve al Pulse como SmallTV Ultra (por /app.json) y usa brightness_range
// (0, 255). El valor de HA es lineal con el brillo del usuario: 255 - brightness, porque
// `brightness` es el duty del PWM invertido (255 = apagado). Equivale a round(pct * 2.55)
// del portal, y sin redondeos intermedios: leer y volver a escribir no cambia el brillo.
int haBrt() { return 255 - constrain(brightness, 0, 255); }

void handleAppJson() {
  String json = "{\"theme\":3";
  json += ",\"brt\":"  + String(haBrt());
  json += ",\"img\":"  + String(ha_image_ready ? "true" : "false");
  json += "}";
  server.send(200, "application/json", json);
}

void handleBrtJson() {
  server.send(200, "application/json", "{\"brt\":\"" + String(haBrt()) + "\"}");
}

// ============================================================
// Home Assistant — POST /doUpload?dir=/image/
// Recibe JPG multipart. Se escribe en el archivo que NO es el actual (/ha_a.jpg o /ha_b.jpg)
// y solo pasa a ser el actual si la subida termina completa y empieza por FF D8. Si no, ese
// archivo se queda como esté (se sobrescribe en la siguiente) y la imagen actual no se toca.
// ============================================================
static File    haUploadFile;
static bool    haUploadActive = false;   // la subida en curso se está guardando (app activa)
static bool    haUploadOk     = false;   // todas las escrituras fueron completas
static int8_t  haUploadTarget = 0;       // 0 = /ha_a.jpg, 1 = /ha_b.jpg
static size_t  haUploadBytes  = 0;
static uint8_t haUploadHdr[2];
static uint8_t haUploadHdrN   = 0;
static uint32_t haUploadCrc   = 0;           // CRC32 de los bytes recibidos (ROM, barato)

static void haUploadFail(const char* why) {
  if (haUploadFile) haUploadFile.close();
  haUploadActive = false;
  ha_last_error  = why;
  ha_uploads_bad++;
}

void handleDoUploadFinish() {
  server.send(200, "text/plain", "OK");
}

void handleDoUploadData() {
  HTTPUpload& upload = server.upload();
  TraceScope tr(TR_HA_UPLOAD);
  traceDetail("/doUpload");
  wdtFeed();
  if (upload.status == UPLOAD_FILE_START) {
    if (haUploadActive) haUploadFail("aborted");   // la anterior no terminó
    // App Home Assistant apagada: se responde OK igual, pero no se guarda nada
    haUploadActive = app_ha_on;
    if (!haUploadActive) return;
    haUploadOk     = true;
    haUploadBytes  = 0;
    haUploadHdrN   = 0;
    haUploadCrc    = 0;
    haUploadTarget = (ha_cur == 0) ? 1 : 0;        // nunca el actual
    haUploadFile   = SPIFFS.open(HA_FILES[haUploadTarget], FILE_WRITE);
    if (!haUploadFile) haUploadFail("open");
  } else if (upload.status == UPLOAD_FILE_WRITE) {
    if (!haUploadActive || !haUploadFile) return;
    for (size_t i = 0; i < upload.currentSize && haUploadHdrN < 2; i++) haUploadHdr[haUploadHdrN++] = upload.buf[i];
    if (haUploadOk && haUploadFile.write(upload.buf, upload.currentSize) != upload.currentSize) haUploadOk = false;
    haUploadBytes += upload.currentSize;
    haUploadCrc = esp_rom_crc32_le(haUploadCrc, upload.buf, upload.currentSize);
  } else if (upload.status == UPLOAD_FILE_ABORTED) {
    if (haUploadActive) haUploadFail("aborted");
  } else if (upload.status == UPLOAD_FILE_END) {
    if (!haUploadActive) return;
    if (!haUploadOk) { haUploadFail("write"); return; }
    if (!(haUploadHdrN == 2 && haUploadHdr[0] == 0xFF && haUploadHdr[1] == 0xD8)) { haUploadFail("not_jpeg"); return; }
    haUploadFile.close();
    haUploadActive = false;
    bool fromLegacy = (ha_cur == 2);
    haSetCur(haUploadTarget);
    ha_file_crc    = haUploadCrc;
    ha_file_bytes  = haUploadBytes;
    ha_file_crc_ok = true;
    if (fromLegacy) spiffsDrop(HA_FILES[2]);       // /ha.jpg de versiones anteriores: ya no es el actual
    ha_uploads++;
    ha_last_upload_ms    = millis();
    ha_last_upload_bytes = haUploadBytes;
    lastHaReceived = millis();
    if (alertInWindow() && app_ha_on && currentState != STATE_HOMEASSISTANT) {
      // Aviso de /alert armado: esta imagen es la del aviso y abre Home Assistant. El
      // origen es la pantalla de ahora: si cambió desde /alert (toque, auto-switch), se
      // vuelve a esa y no a la de la llamada
      if (!alert_shown) alert_origin = currentState;
      goToState(STATE_HOMEASSISTANT, "alert");
      ha_timeout = 0;                       // la vuelta la decide el aviso, no /set?timeout
      alert_shown = true;
    } else if (currentState == STATE_HOMEASSISTANT) {
      if (alertInWindow()) alert_shown = true;
      // La misma imagen que ya está en pantalla (geekmagic-hacs la reenvía cada 10 s): no se
      // redibuja. Cuenta como recibida igual (ha_uploads, lastHaReceived, /alert).
      if (ha_drawn_ok && ha_drawn_crc == ha_file_crc && ha_drawn_bytes == ha_file_bytes) ha_redraw_skipped++;
      else drawHomeAssistant();
    }
  }
}

// ============================================================
// Home Assistant — GET /set?img=...&timeout=X
// ============================================================
void handleSet() {
  if (server.hasArg("timeout")) {
    ha_timeout = server.arg("timeout").toInt();
    lastHaReceived = millis();
    // ¿Empieza el aviso con Home Assistant ya en pantalla? No, si /open-app?id=2 acaba de
    // entrar en HA desde otra pantalla (orden inverso): entonces se vuelve a ha_prev_state
    ha_alert_from_ha = ha_timeout > 0 && currentState == STATE_HOMEASSISTANT &&
                       !(ha_open_ms && millis() - ha_open_ms < HA_ALERT_PAIR_MS);
  }
  if (server.hasArg("brt")) {
    int n = constrain(server.arg("brt").toInt(), 0, 255);   // escala de geekmagic-hacs (0–255)
    brightness = 255 - n;
    if (currentState != STATE_NIGHT) blWrite(brightness);   // dormido: sigue el brillo de noche
    prefs.putInt("brightness", brightness);
  }
  if (server.hasArg("page")) {
    int dir = server.arg("page").toInt();
    int n = menuCount();
    menuIndex = ((menuIndex + dir) % n + n) % n;
    if (currentState == STATE_MENU) drawMenu();
  }
  if (server.hasArg("reboot") && server.arg("reboot") == "1") {
    server.send(200, "text/plain", "OK");
    delay(300);
    ESP.restart();
    return;
  }
  server.send(200, "text/plain", "OK");
}

// GET /open-app?id=N: 0 Clock, 1 Claude, 2 Home Assistant, 3 Picture, 4 Ticker, 5 Focus, 6 Gráfica. Una app
// apagada no se abre.
void handleOpenApp() {
  AppState s = server.hasArg("id") ? appIdState(server.arg("id").toInt()) : STATE_MENU;
  if (s == STATE_MENU) {
    server.send(400, "application/json", "{\"ok\":false,\"error\":\"unknown app id\"}");
    return;
  }
  if (!appEnabled(s)) {
    server.send(409, "application/json", "{\"ok\":false,\"error\":\"app disabled\"}");
    return;
  }
  if (s == STATE_HOMEASSISTANT) {
    if (currentState == STATE_HOMEASSISTANT) {
      ha_alert_from_ha = true;            // HA ya en pantalla: al acabar el aviso se queda aquí
    } else {
      ha_open_ms = millis();              // entra en HA ahora (goToState anula ha_alert_from_ha)
    }
  }
  goToState(s, "open_app");
  server.send(200, "text/plain", "OK");
}

// GET /alert?s=N — aviso de Home Assistant sobre cualquier pantalla. N en segundos, 1..120
// (sin valor o 0: 20). No cambia de pantalla: arma el aviso, y la siguiente imagen completa
// de /doUpload dentro de la ventana abre Home Assistant. Un segundo /alert durante un aviso
// reinicia la ventana y conserva la pantalla de origen del primero.
void handleAlert() {
  if (!app_ha_on) {
    server.send(409, "application/json", "{\"ok\":false,\"error\":\"app disabled\"}");
    return;
  }
  int s = server.hasArg("s") ? server.arg("s").toInt() : ALERT_DEFAULT_S;
  if (s <= 0) s = ALERT_DEFAULT_S;
  if (s > ALERT_MAX_S) s = ALERT_MAX_S;
  if (!alert_armed) {
    alert_origin = currentState;
    alert_shown  = false;
    alert_switch = false;
  }
  alert_armed    = true;
  alert_start_ms = millis();
  alert_dur_ms   = (unsigned long)s * 1000UL;
  server.send(200, "text/plain", "OK");
}

void handleStartupSave() {
  if (server.arg("plain").length() == 0) {
    server.send(400, "application/json", "{\"error\":\"no body\"}");
    return;
  }
  JsonDocument doc;
  DeserializationError err = deserializeJson(doc, server.arg("plain"));
  if (err) {
    server.send(400, "application/json", "{\"error\":\"json parse error\"}");
    return;
  }
  // Campos que no lleguen: se conserva el valor actual. Clock (app_ss_on) siempre activa.
  startup_app   = constrain((int)(doc["startup_app"]   | startup_app),   0, 6);
  app_ss_on     = true;
  app_claude_on = doc["app_claude_on"] | app_claude_on;
  app_ha_on     = doc["app_ha_on"]     | app_ha_on;
  app_pic_on    = doc["app_pic_on"]    | app_pic_on;
  app_ticker_on = doc["app_ticker_on"] | app_ticker_on;
  app_focus_on  = doc["app_focus_on"]  | app_focus_on;
  app_graph_on  = doc["app_graph_on"]  | app_graph_on;
  prefs.putBool("app_pic_on",    app_pic_on);
  prefs.putBool("app_graph_on",  app_graph_on);
  prefs.putBool("app_ticker_on", app_ticker_on);
  prefs.putBool("app_focus_on",  app_focus_on);
  prefs.putInt("startup_app",    startup_app);
  prefs.putBool("app_ss_on",     true);
  prefs.putBool("app_claude_on", app_claude_on);
  prefs.putBool("app_ha_on",     app_ha_on);
  if (doc["ha_stay"].is<bool>()) {             // "Stay on Home Assistant", opcional
    ha_stay = doc["ha_stay"].as<bool>();
    prefs.putBool("ha_stay", ha_stay);
  }
  if (doc["show_fable"].is<bool>()) {          // "Show Fable", opcional (la pantalla de
    show_fable = doc["show_fable"].as<bool>(); // Claude se repinta sola: está en su clave)
    prefs.putBool("show_fable", show_fable);
  }
  ccApplySettings(doc);                        // Claude Code: cc_on, cc_alert, cc_done (opcionales)
  server.send(200, "application/json", "{\"ok\":true}");

  // Se aplica sin reiniciar: si la pantalla actual es de una app que se acaba de apagar,
  // vuelve a Clock; en el menú, se redibuja con las apps activas
  if (!appEnabled(currentState)) goToState(STATE_SCREENSAVER, "portal");
  else if (currentState == STATE_MENU) drawMenu();
  else if (currentState == STATE_SCREENSAVER) drawScreensaver();   // línea de Claude
}

// ============================================================
// Focus — POST /focus-save {default, times, break}. Campos opcionales: los que no lleguen se
// conservan. default 1..180, times 1..6 valores de 1..180 (se ordenan y se quitan repetidos),
// break 0..60 (0 = sin descanso). Fuera de rango: 400 y no se guarda nada.
// ============================================================
static void focusSaveError(const char* e) {
  server.send(400, "application/json", String("{\"ok\":false,\"error\":\"") + e + "\"}");
}

void handleFocusSave() {
  if (server.arg("plain").length() == 0) { focusSaveError("no body"); return; }
  JsonDocument doc;
  if (deserializeJson(doc, server.arg("plain"))) { focusSaveError("json parse error"); return; }
  int def = focus_def, brk = focus_break;
  if (!doc["default"].isNull()) {
    if (!doc["default"].is<int>()) { focusSaveError("starting time must be a number"); return; }
    def = doc["default"].as<int>();
  }
  if (!doc["break"].isNull()) {
    if (!doc["break"].is<int>()) { focusSaveError("break must be a number"); return; }
    brk = doc["break"].as<int>();
  }
  if (def < FOCUS_MIN_MIN || def > FOCUS_MAX_MIN) { focusSaveError("starting time must be 1 to 180"); return; }
  if (brk < 0 || brk > FOCUS_MAX_BREAK)          { focusSaveError("break must be 0 to 60"); return; }
  uint8_t times[FOCUS_MAX_TIMES];
  int n = focus_ntimes;
  memcpy(times, focus_times, sizeof(times));
  if (!doc["times"].isNull()) {
    JsonArray a = doc["times"].as<JsonArray>();
    if (a.isNull() || a.size() == 0 || a.size() > (size_t)FOCUS_MAX_TIMES) { focusSaveError("times: 1 to 6 values"); return; }
    n = 0;
    for (JsonVariant v : a) {
      if (!v.is<int>()) { focusSaveError("times must be numbers"); return; }
      int m = v.as<int>();
      if (m < FOCUS_MIN_MIN || m > FOCUS_MAX_MIN) { focusSaveError("each time must be 1 to 180"); return; }
      bool dup = false;
      for (int i = 0; i < n; i++) if (times[i] == m) dup = true;
      if (!dup) times[n++] = (uint8_t)m;
    }
    for (int i = 1; i < n; i++) {                  // de menor a mayor
      uint8_t x = times[i];
      int j = i - 1;
      while (j >= 0 && times[j] > x) { times[j + 1] = times[j]; j--; }
      times[j + 1] = x;
    }
  }
  focus_def   = (uint8_t)def;
  focus_break = (uint8_t)brk;
  memcpy(focus_times, times, sizeof(times));
  focus_ntimes = (uint8_t)n;
  prefs.putUChar("focus_def",   focus_def);
  prefs.putUChar("focus_break", focus_break);
  prefs.putBytes("focus_times", focus_times, focus_ntimes);
  focusSettingsChanged();                            // si se está eligiendo, la lista se rehace

  String json = "{\"ok\":true,";
  focusStatusJson(json);
  json.remove(json.length() - 1);                    // la última coma
  json += "}";
  server.send(200, "application/json", json);
}

// ============================================================
// Picture — biblioteca de imágenes (/pic/NN.jpg)
// POST /pic-upload: el JPG en bruto en el cuerpo (Content-Type: image/jpeg). Se escribe
// por trozos, sin cargarlo entero en RAM. Debe empezar por FF D8 y ser baseline: TJpgDec
// no decodifica JPEG progresivos.
// ============================================================
static File        picUploadFile;
static int         picUploadN    = -1;
static int         picUploadCode = 200;
static const char* picUploadErr  = nullptr;
static size_t      picUploadBytes = 0;

// Lector mínimo de marcadores JPEG, por trozos, hasta encontrar el SOF
// jpResult: 0 = aún no se sabe, 1 = baseline, -1 = progresivo, -2 = tipo no soportado, -3 = no es JPEG
static int      jpResult, jpState;
static uint32_t jpPos, jpSkip;
static uint16_t jpLen;

static void jpegReset() { jpResult = 0; jpState = 0; jpPos = 0; jpSkip = 0; jpLen = 0; }

static void jpegFeed(const uint8_t* b, size_t n) {
  for (size_t i = 0; i < n && jpResult == 0; i++, jpPos++) {
    uint8_t c = b[i];
    if (jpPos == 0) { if (c != 0xFF) jpResult = -3; continue; }
    if (jpPos == 1) { if (c != 0xD8) jpResult = -3; jpState = 0; continue; }
    switch (jpState) {
      case 0:                                   // espera 0xFF
        if (c != 0xFF) { jpResult = -2; break; }
        jpState = 1; break;
      case 1:                                   // marcador
        if (c == 0xFF) break;                   // relleno
        if (c == 0x01 || (c >= 0xD0 && c <= 0xD8)) { jpState = 0; break; }   // sin longitud
        if (c == 0xC0 || c == 0xC1) { jpResult = 1; break; }                   // baseline / extended
        if (c == 0xC2 || c == 0xC6 || c == 0xCA || c == 0xCE) { jpResult = -1; break; }  // progresivo
        if ((c >= 0xC3 && c <= 0xCF) && c != 0xC4 && c != 0xC8 && c != 0xCC) { jpResult = -2; break; }
        if (c == 0xDA || c == 0xD9) { jpResult = -2; break; }                  // datos sin SOF
        jpState = 2; break;
      case 2: jpLen = (uint16_t)c << 8; jpState = 3; break;
      case 3:
        jpLen |= c;
        if (jpLen < 2) { jpResult = -2; break; }
        jpSkip = jpLen - 2;
        jpState = jpSkip ? 4 : 0; break;
      case 4: if (--jpSkip == 0) jpState = 0; break;
    }
  }
}

static void picUploadFail(int code, const char* err) {
  if (!picUploadErr) { picUploadErr = err; picUploadCode = code; }
  if (picUploadFile) picUploadFile.close();
  if (picUploadN >= 0) {
    char path[16];
    picPath(picUploadN, path, sizeof(path));
    SPIFFS.remove(path);
    picUploadN = -1;
  }
}

void handlePicUploadData() {
  TraceScope tr(TR_PIC_UPLOAD);
  traceDetail("/pic-upload");
  wdtFeed();
  if (server.header("Content-Type").startsWith("multipart/")) {   // server.raw() no existe aquí
    if (!picUploadErr) { picUploadErr = "send the JPG as the raw request body, not as a form"; picUploadCode = 415; }
    return;
  }
  HTTPRaw& raw = server.raw();
  if (raw.status == RAW_START) {
    if (picUploadFile) picUploadFile.close();
    picUploadErr = nullptr; picUploadCode = 200; picUploadN = -1; picUploadBytes = 0;
    jpegReset();
    size_t len  = (size_t)server.clientContentLength();
    size_t free_ = spiffsFree();
    if (len == 0)                              { picUploadFail(400, "empty body"); return; }
    if (len > PIC_MAX_BYTES)                   { picUploadFail(413, "image larger than 150 KB"); return; }
    if (picCount() >= PIC_MAX)                 { picUploadFail(409, "limit of 24 images reached"); return; }
    if (free_ < len + PIC_RESERVE)             { picUploadFail(507, "not enough space (1 MB is always kept free)"); return; }
    int n = 0;
    while (n < PIC_MAX && (pic_mask & (1UL << n))) n++;   // siguiente número libre
    char path[16];
    picPath(n, path, sizeof(path));
    picUploadFile = SPIFFS.open(path, FILE_WRITE);
    if (!picUploadFile) { picUploadFail(500, "could not create the file"); return; }
    picUploadN = n;
  } else if (raw.status == RAW_WRITE) {
    if (picUploadErr || !picUploadFile) return;
    jpegFeed(raw.buf, raw.currentSize);
    if (jpResult == -3) { picUploadFail(415, "not a JPEG file (it must start with FF D8)"); return; }
    if (jpResult == -1) { picUploadFail(415, "progressive JPEG is not supported: save it as a standard (baseline) JPEG"); return; }
    if (jpResult == -2) { picUploadFail(415, "unsupported or damaged JPEG"); return; }
    if (picUploadFile.write(raw.buf, raw.currentSize) != raw.currentSize) {
      picUploadFail(507, "write failed (storage full?)"); return;
    }
    picUploadBytes += raw.currentSize;
  } else if (raw.status == RAW_END) {
    if (picUploadErr || !picUploadFile) return;
    picUploadFile.close();
    if (jpResult != 1) { picUploadFail(415, "unsupported or damaged JPEG"); return; }
    bool first = (pic_mask == 0);
    pic_mask |= (1UL << picUploadN);
    if (first && !app_pic_on) {             // primera imagen: se activa la app
      app_pic_on = true;
      prefs.putBool("app_pic_on", true);
    }
    picAdded(picUploadN);
  } else {                                  // RAW_ABORTED
    picUploadFail(400, "upload interrupted");
  }
}

void handlePicUploadFinish() {
  if (picUploadErr || picUploadN < 0) {
    String j = "{\"ok\":false,\"error\":\"" + String(picUploadErr ? picUploadErr : "no data") + "\"}";
    server.send(picUploadErr ? picUploadCode : 400, "application/json", j);
    return;
  }
  String j = "{\"ok\":true,\"n\":" + String(picUploadN) + ",\"bytes\":" + String(picUploadBytes) +
             ",\"app_pic_on\":" + String(app_pic_on ? "true" : "false") + "}";
  picUploadN = -1;
  server.send(200, "application/json", j);
}

// GET /pic-list: {"pics":[{"n":0,"bytes":12345},...],"total":N,"free":bytes,...}
void handlePicList() {
  String j = "{\"pics\":[";
  bool firstItem = true;
  char path[16];
  for (int n = 0; n < PIC_MAX; n++) {
    if (!(pic_mask & (1UL << n))) continue;
    picPath(n, path, sizeof(path));
    File f = SPIFFS.open(path, FILE_READ);
    size_t sz = f ? f.size() : 0;
    if (f) f.close();
    if (!firstItem) j += ",";
    firstItem = false;
    j += "{\"n\":" + String(n) + ",\"bytes\":" + String(sz) + "}";
  }
  size_t total = SPIFFS.totalBytes();
  j += "],\"total\":" + String(picCount());
  j += ",\"free\":" + String(spiffsFree());
  j += ",\"spiffs_total\":" + String(total);
  j += ",\"reserve\":" + String(PIC_RESERVE);
  j += ",\"max\":" + String(PIC_MAX);
  j += ",\"max_bytes\":" + String(PIC_MAX_BYTES) + "}";
  server.send(200, "application/json", j);
}

// POST /pic-delete?n=NN
void handlePicDelete() {
  int n = server.hasArg("n") ? server.arg("n").toInt() : -1;
  if (n < 0 || n >= PIC_MAX || !(pic_mask & (1UL << n))) {
    server.send(404, "application/json", "{\"ok\":false,\"error\":\"no such image\"}");
    return;
  }
  char path[16];
  picPath(n, path, sizeof(path));
  SPIFFS.remove(path);
  pic_mask &= ~(1UL << n);
  picDeleted(n);
  server.send(200, "application/json", "{\"ok\":true,\"total\":" + String(picCount()) + "}");
}

// GET /pic/NN.jpg — para las miniaturas del portal
void handlePicFile() {
  String name = server.pathArg(0);          // "NN.jpg"
  int n = -1;
  if (name.length() == 6 && name.endsWith(".jpg") && isDigit(name[0]) && isDigit(name[1]))
    n = (name[0] - '0') * 10 + (name[1] - '0');
  if (n < 0 || n >= PIC_MAX || !(pic_mask & (1UL << n))) {
    server.send(404, "text/plain", "Not found");
    return;
  }
  char path[16];
  picPath(n, path, sizeof(path));
  File f = SPIFFS.open(path, FILE_READ);
  if (!f) { server.send(404, "text/plain", "Not found"); return; }
  server.sendHeader("Cache-Control", "no-cache");
  server.streamFile(f, "image/jpeg");
  f.close();
}

// POST /pic-save {"interval": segundos, "transition": "fade"|"none", "auto": bool}. Todos son
// opcionales: los que no lleguen (p. ej. desde un portal antiguo) no se tocan.
void handlePicSave() {
  StaticJsonDocument<160> doc;
  if (deserializeJson(doc, server.arg("plain"))) {
    server.send(400, "application/json", "{\"ok\":false,\"error\":\"json parse error\"}");
    return;
  }
  bool any = false;
  if (doc["interval"].is<int>()) {
    pic_interval = constrain(doc["interval"].as<int>(), 5, 3600);
    prefs.putInt("pic_interval", pic_interval);
    picIntervalChanged();
    any = true;
  }
  if (doc["transition"].is<const char*>()) {
    String t = doc["transition"].as<const char*>();
    if (t == "fade" || t == "none") {
      pic_transition = (t == "fade") ? 1 : 0;
      prefs.putUChar("pic_trans", pic_transition);
      any = true;
    }
  }
  if (doc["auto"].is<bool>()) {
    pic_auto = doc["auto"].as<bool>();
    prefs.putBool("pic_auto", pic_auto);
    picIntervalChanged();                   // al volver a encenderlo, el intervalo empieza ahora
    any = true;
  }
  if (!any) {
    server.send(400, "application/json", "{\"ok\":false,\"error\":\"nothing to save\"}");
    return;
  }
  server.send(200, "application/json", "{\"ok\":true,\"interval\":" + String(pic_interval) +
              ",\"transition\":\"" + String(pic_transition ? "fade" : "none") + "\"" +
              ",\"auto\":" + String(pic_auto ? "true" : "false") + "}");
}

void setupRoutes() {
  // Rastro de actividad: el endpoint que se está atendiendo (sin la consulta)
  server.addMiddleware([](WebServer& s, Middleware::Callback next) {
    traceDetail(s.uri().c_str());
    traceSet(TR_HTTP);
    return next();
  });
  const char* hdrs[] = {"Content-Type"};
  server.collectHeaders(hdrs, 1);           // /pic-upload distingue cuerpo en bruto de formulario

  server.on("/",              HTTP_GET,  handleRoot);
  server.on("/api/update",    HTTP_POST, handleApiUpdate);
  server.on("/claude-state",  HTTP_POST, handleClaudeState);   // hooks de Claude Code (cc_status.h)
  server.on("/api/status",    HTTP_GET,  handleStatus);
  server.on("/api/zones",     HTTP_GET,  handleZones);
  server.on("/restart",       HTTP_GET,  handleRestart);
  server.on("/factory-reset", HTTP_POST, handleFactoryReset);   // un GET ya no borra nada (404)
  server.on("/wifi-reset",    HTTP_POST, handleWifiReset);
  server.on("/brightness",    HTTP_GET,  handleBrightness);
  server.on("/night-save",    HTTP_POST, handleNightSave);   // modo noche (night.h)
  server.on("/ss-save",       HTTP_POST, handleSsSave);
  server.on("/ss-geocode",    HTTP_GET,  handleSsGeocode);
  server.on("/app.json",      HTTP_GET,  handleAppJson);
  server.on("/brt.json",      HTTP_GET,  handleBrtJson);
  server.on("/set",           HTTP_GET,  handleSet);

  // doUpload — multipart para imagen HA
  server.on("/doUpload", HTTP_POST, handleDoUploadFinish, handleDoUploadData);

  server.on("/wifi-scan", HTTP_GET, []() {
    String json = "[";
    int n = WiFi.scanNetworks();
    for (int i = 0; i < n; i++) {
      if (i > 0) json += ",";
      int pct = constrain(2 * (WiFi.RSSI(i) + 100), 0, 100);
      int enc = (WiFi.encryptionType(i) == WIFI_AUTH_OPEN) ? 0 : 1;
      json += "{\"ssid\":\"" + WiFi.SSID(i) + "\",\"rssi\":" + WiFi.RSSI(i)
            + ",\"ss\":\""   + WiFi.SSID(i) + "\",\"r\":"    + pct
            + ",\"e\":"      + enc + "}";
    }
    json += "]";
    server.send(200, "application/json", json);
  });

  // Asistente AP: guarda ciudad y/o zona horaria (solo los campos que lleguen y no vacíos)
  server.on("/setup-ubicacion", HTTP_POST, []() {
    StaticJsonDocument<256> doc;
    DeserializationError err = deserializeJson(doc, server.arg("plain"));
    if (err) { server.send(400, "application/json", "{\"ok\":false}"); return; }

    const char* ciudad = doc["ciudad"] | "";
    if (strlen(ciudad) > 0) {
      strlcpy(ss_city, ciudad, sizeof(ss_city));
      float lat = 0, lon = 0;
      char cc[3] = "";
      if (geocodeCity(ss_city, lat, lon, cc)) { ss_lat = lat; ss_lon = lon; }
      else                                    { ss_lat = 0;   ss_lon = 0;   }  // sin Internet: coordenadas pendientes
      strlcpy(ss_cc, cc, sizeof(ss_cc));    // "" si falla: se completa al arrancar con Wi-Fi
      resetWeather();
      weatherRefresh = true;
      ss_feels_like = -999.0;
      prefs.putString("ss_city", ss_city);
      prefs.putFloat("ss_lat",   ss_lat);
      prefs.putFloat("ss_lon",   ss_lon);
      prefs.putString("ss_cc",   ss_cc);
    }

    const char* tz = doc["tz"] | "";
    if (strlen(tz) > 0 && tzPosix(tz)) {
      strlcpy(tz_name, tz, sizeof(tz_name));
      prefs.putString("tz_name", tz_name);
      applyTimezone();
    }

    server.send(200, "application/json", "{\"ok\":true}");
  });

  server.on("/wifi-save", HTTP_POST, []() {
    StaticJsonDocument<128> doc;
    DeserializationError err = deserializeJson(doc, server.arg("plain"));
    if (err) { server.send(400, "text/plain", "bad json"); return; }
    const char* ssid = doc["ssid"] | "";
    const char* pwd  = doc["pwd"]  | "";
    WiFi.begin(ssid, pwd);
    unsigned long t0 = millis();
    while (WiFi.status() != WL_CONNECTED && millis() - t0 < 15000UL) {
      delay(250);
      wdtFeed();
    }
    if (WiFi.status() == WL_CONNECTED) {
      server.send(200, "text/plain", "OK");
      delay(500);
      ESP.restart();
    } else {
      server.send(500, "text/plain", "ERROR");  // el AP sigue activo
    }
  });

  // Página mínima de subida (sin el portal): en español con "lang" = es, o en automático si el
  // navegador está en español
  server.on("/update", HTTP_GET, []() {
    String h = "<!DOCTYPE html><meta charset='utf-8'><meta name='viewport' content='width=device-width,initial-scale=1'>"
               "<form method='POST' action='/update' enctype='multipart/form-data'>"
               "<h2 id='t'>Firmware Update</h2><input type='file' name='firmware'>"
               "<input type='submit' id='b' value='Upload'></form><script>var L='";
    h += ui_lang;
    h += "';if(L==='es'||(!L&&/^es/i.test(navigator.language||''))){document.documentElement.lang='es';"
         "document.getElementById('t').textContent='Actualizar firmware';document.getElementById('b').value='Subir'}</script>";
    server.send(200, "text/html", h);
  });
  server.on("/update", HTTP_POST, []() {
    bool ok = !ota_err && !Update.hasError() && Update.isFinished();
    // Con error: "ERROR: <motivo>" (p. ej. "ERROR: MD5 Check Failed") y sin reiniciar
    server.send(200, "text/plain; charset=utf-8", ok ? String("OK") : String("ERROR: ") + (ota_err ? ota_err : Update.errorString()));
    if (!ok) return;
    delay(1000);
    ESP.restart();
  }, handleUpload);

  server.on("/auto-switch", HTTP_GET, []() {
    auto_switch = server.arg("v") == "1";
    prefs.putBool("auto_sw", auto_switch);   // se conserva tras reiniciar
    server.send(200, "text/plain", "OK");
  });
  server.on("/startup-save", HTTP_POST, handleStartupSave);
  server.on("/lang",         HTTP_POST, handleLang);
  server.on("/open-app",     HTTP_GET,  handleOpenApp);
  server.on("/focus-save",   HTTP_POST, handleFocusSave);
  server.on("/alert",        HTTP_GET,  handleAlert);
  server.on("/ticker-config", HTTP_GET,  handleTickerConfig);
  server.on("/ticker-save",   HTTP_POST, handleTickerSave);
  server.on("/chart-config",  HTTP_GET,  handleChartConfig);
  server.on("/chart-save",    HTTP_POST, handleChartSave);
  server.on("/update-check",  HTTP_POST, handleUpdateCheck);
  if (TOUCH_SELECTABLE) server.on("/touch-mode", HTTP_POST, handleTouchMode);

  // Picture
  server.on("/pic-upload", HTTP_POST, handlePicUploadFinish, handlePicUploadData);
  server.on("/pic-list",   HTTP_GET,  handlePicList);
  server.on("/pic-delete", HTTP_POST, handlePicDelete);
  server.on("/pic-save",   HTTP_POST, handlePicSave);
  server.on(UriBraces("/pic/{}"), HTTP_GET, handlePicFile);

  server.on("/space.json", HTTP_GET, []() {
    size_t total = SPIFFS.totalBytes();
    size_t free_ = spiffsFree();
    String json = "{\"total\":" + String(total) + ",\"free\":" + String(free_) + "}";
    server.send(200, "application/json", json);
  });

  server.begin();
}
