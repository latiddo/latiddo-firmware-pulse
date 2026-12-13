#!/usr/bin/env python3
# SPDX-License-Identifier: PolyForm-Noncommercial-1.0.0
# Copyright (c) 2026 Latiddo (hola@latiddo.com)
"""Portal preview without a device.

Takes the HTML embedded in LatiddoPulse/portal.h (the R"rawliteral(...)rawliteral"
block), adds a script that answers the portal's requests with made-up data, and writes
preview/portal-preview.html (ignored by git). Open that file in a browser.

Usage (from the repository root):
  python tools/preview-portal.py          # normal mode
  python tools/preview-portal.py --ap     # AP setup wizard
  python tools/preview-portal.py --lang es   # language saved on the Pulse: auto (default), en or es

Only the Python standard library is used. Nothing is sent anywhere: every request the
page makes is answered inside the page. Saved settings live only until you reload.
"""
import argparse
import json
from pathlib import Path

ROOT = Path(__file__).resolve().parent.parent
PORTAL_H = ROOT / "LatiddoPulse" / "portal.h"
OUT_DIR = ROOT / "preview"
OUT_FILE = OUT_DIR / "portal-preview.html"

START = 'R"rawliteral('
END = ')rawliteral"'

# Made-up device state (same field names as GET /api/status)
STATUS = {
    "device": "latiddo", "model": "Pulse", "hostname": "latiddo-a1b2", "fw": "preview",
    "install_url": "https://releases.latiddo.com/pulse/bridge",
    "sesion": 42, "semanal": 17, "reset_h": 2, "reset_m": 5, "reset_label": "Mon 02:00",
    "extra_used": 0, "extra_limit": 0, "extra_label": "", "datos_recibidos": True,
    "data_state": "active", "last_update_s": 40, "session_pct": 42, "weekly_pct": 17, "fable_pct": 62, "show_fable": True, "app_ticker_on": False, "ticker_rows": 0, "update_available": False, "update_version": "", "update_checked_s": -1, "update_err": "",
    "session_reset_remaining_s": 7500, "weekly_reset_remaining_s": 302400,
    "ip": "192.168.1.50", "ssid": "HomeWiFi", "brightness": 128,
    "ss_enabled": True, "ss_timeout": 10, "ss_city": "Barcelona",
    "ss_lat": 41.3888, "ss_lon": 2.159, "auto_switch": True, "ha_image_ready": False,
    "startup_app": 0, "app_ss_on": True, "app_claude_on": True, "app_ha_on": False,
    "app_pic_on": False, "pic_count": 0, "pic_interval": 30, "pic_transition": "fade",
    "pic_auto": True, "idle_screen": 0, "ha_stay": False,
    "app_focus_on": True, "focus_state": "idle", "focus_remaining_s": 0,
    "focus_default": 25, "focus_times": [15, 25, 45, 60], "focus_break": 5,
    "ap": False, "tz": "Europe/Madrid", "hour12": False, "date_fmt": 0, "lang": "", "lang_seen": "",
    "uptime_s": 3600, "reset_reason": "software",
}

ZONES = ["Europe/Madrid", "Europe/London", "Europe/Lisbon", "Europe/Paris",
         "America/New_York", "America/Bogota", "America/Mexico_City", "Asia/Tokyo", "UTC"]

WIFI = [
    {"ssid": "HomeWiFi", "rssi": -48, "ss": "HomeWiFi", "r": 100, "e": 1},
    {"ssid": "Neighbour", "rssi": -77, "ss": "Neighbour", "r": 46, "e": 1},
    {"ssid": "Cafe Guest", "rssi": -85, "ss": "Cafe Guest", "r": 30, "e": 0},
]

GEOCODE = [
    {"name": "Barcelona", "admin1": "Catalonia", "country": "Spain", "cc": "ES",
     "lat": 41.3888, "lon": 2.159, "tz": "Europe/Madrid"},
    {"name": "Barcelona", "admin1": "Anzoategui", "country": "Venezuela", "cc": "VE",
     "lat": 10.1363, "lon": -64.6862, "tz": "America/Caracas"},
]

MOCK = r"""
<script>
// ---- Preview only: answers the portal's requests with made-up data ----
(function () {
  const S = __STATUS__;
  const ZONES = __ZONES__;
  const WIFI = __WIFI__;
  const GEO = __GEOCODE__;
  const TK = {rows: [], currency: 'eur', source: 'alphavantage', yahoo_ok: false, key_saved: false, key_tail: ''};
  const PICS = [];                       // [{n, bytes, url}]
  const SPIFFS_TOTAL = 13 * 1024 * 1024;
  const json = (o, status) => new Response(JSON.stringify(o),
    {status: status || 200, headers: {'Content-Type': 'application/json'}});
  const text = (t, status) => new Response(t, {status: status || 200, headers: {'Content-Type': 'text/plain'}});
  const wait = ms => new Promise(r => setTimeout(r, ms));
  const used = () => PICS.reduce((a, p) => a + p.bytes, 0);
  const body = async opts => {
    if (!opts || opts.body == null) return null;
    if (typeof opts.body === 'string') { try { return JSON.parse(opts.body); } catch (e) { return opts.body; } }
    return opts.body;
  };
  const realFetch = window.fetch.bind(window);

  window.fetch = async function (input, opts) {
    const url = new URL(typeof input === 'string' ? input : input.url, 'http://pulse.local');
    const p = url.pathname, q = url.searchParams;
    await wait(120);
    console.log('[preview]', (opts && opts.method) || 'GET', p + url.search);

    if (p === '/api/status') {
      S.pic_count = PICS.length;
      return json(Object.assign({}, S, {ap: !!window.__PREVIEW_AP__}));
    }
    if (p === '/api/zones') return json(ZONES);
    if (p === '/wifi-scan') { await wait(600); return json(WIFI); }
    if (p === '/ss-geocode') return json({ok: true, results: GEO});
    if (p === '/ss-save') {
      const b = await body(opts) || {};
      if ('enabled' in b) S.ss_enabled = !!b.enabled;
      if ('timeout' in b) S.ss_timeout = b.timeout;
      if ('city' in b) { S.ss_city = b.city; if (b.lat) { S.ss_lat = b.lat; S.ss_lon = b.lon; } if (!b.city) { S.ss_lat = 0; S.ss_lon = 0; } }
      if (b.tz) S.tz = b.tz;
      if ('hour12' in b) S.hour12 = !!b.hour12;
      if ('date_fmt' in b) S.date_fmt = b.date_fmt;
      if ('idle_screen' in b) S.idle_screen = [0, 1, 2, 3].includes(b.idle_screen) ? b.idle_screen : 0;
      return json({ok: true});
    }
    if (p === '/startup-save') {
      const b = await body(opts) || {};
      ['startup_app', 'app_claude_on', 'app_ha_on', 'app_pic_on', 'app_ticker_on', 'app_focus_on', 'ha_stay', 'show_fable'].forEach(k => { if (k in b) S[k] = b[k]; });
      return json({ok: true});
    }
    if (p === '/focus-save') {
      const b = await body(opts) || {};
      const bad = e => json({ok: false, error: e}, 400);
      if ('default' in b && !(Number.isInteger(b.default) && b.default >= 1 && b.default <= 180)) return bad('starting time must be 1 to 180');
      if ('break' in b && !(Number.isInteger(b.break) && b.break >= 0 && b.break <= 60)) return bad('break must be 0 to 60');
      if ('times' in b && !(Array.isArray(b.times) && b.times.length >= 1 && b.times.length <= 6 &&
                            b.times.every(n => Number.isInteger(n) && n >= 1 && n <= 180))) return bad('times: 1 to 6 values');
      if ('default' in b) S.focus_default = b.default;
      if ('break' in b) S.focus_break = b.break;
      if ('times' in b) S.focus_times = [...new Set(b.times)].sort((x, y) => x - y);
      return json({ok: true, app_focus_on: S.app_focus_on, focus_state: S.focus_state, focus_remaining_s: 0,
                   focus_default: S.focus_default, focus_times: S.focus_times, focus_break: S.focus_break});
    }
    if (p === '/update-check') return json(Object.assign({ok: true}, S, {update_checked_s: 0}));
    if (p === '/ticker-config') return json(TK);
    if (p === '/ticker-save') {
      const b = await body(opts) || {};
      if (b.source === 'yahoo' && !b.yahoo_ok) return json({ok: false, error: 'accept the Yahoo notice first'}, 400);
      if (b.rows) TK.rows = b.rows.slice(0, 3);
      if (b.currency) TK.currency = b.currency;
      if (b.source) TK.source = b.source;
      if ('yahoo_ok' in b) TK.yahoo_ok = b.yahoo_ok;
      if (b.clear_key) { TK.key_saved = false; TK.key_tail = ''; }
      if (b.key) { TK.key_saved = true; TK.key_tail = b.key.slice(-4); }
      S.ticker_rows = TK.rows.length;
      return json(Object.assign({ok: true}, TK));
    }
    if (p === '/open-app') {
      const id = parseInt(q.get('id'));
      const on = [true, S.app_claude_on, S.app_ha_on, S.app_pic_on, S.app_ticker_on, S.app_focus_on][id];
      return on ? json({ok: true}) : json({ok: false, error: 'app disabled'}, 409);
    }
    if (p === '/auto-switch') { S.auto_switch = q.get('v') === '1'; return text('OK'); }
    if (p === '/lang') {
      if (q.has('set')) {
        if (!['', 'en', 'es'].includes(q.get('set'))) return json({ok: false, error: 'lang must be empty, en or es'}, 400);
        S.lang = q.get('set');
      }
      if (q.has('seen') && ['en', 'es'].includes(q.get('seen'))) S.lang_seen = q.get('seen');
      return json({ok: true, lang: S.lang, lang_seen: S.lang_seen});
    }
    if (p === '/brightness') { S.brightness = parseInt(q.get('v')); return text('OK'); }
    if (p === '/wifi-save') { await wait(800); return text('OK'); }
    if (p === '/setup-ubicacion') return json({ok: true});
    if (p === '/restart') return text('OK');
    if (p === '/wifi-reset') return (opts && opts.method === 'POST') ? json({ok: true}) : text('Not found', 404);
    if (p === '/factory-reset') {
      if (!opts || opts.method !== 'POST') return text('Not found', 404);   // un GET no borra nada
      const ok = new URLSearchParams(String((opts && opts.body) || '')).get('confirm') === 'RESET';
      return ok ? json({ok: true}) : json({ok: false, error: 'type RESET to confirm'}, 400);
    }
    if (p === '/update') { await wait(1000); return text('OK'); }

    // Picture
    if (p === '/pic-list') {
      return json({pics: PICS.map(x => ({n: x.n, bytes: x.bytes})), total: PICS.length,
                   free: SPIFFS_TOTAL - used(), spiffs_total: SPIFFS_TOTAL,
                   reserve: 1024 * 1024, max: 24, max_bytes: 150 * 1024});
    }
    if (p === '/pic-upload') {
      const blob = opts && opts.body;
      if (!blob || !blob.size) return json({ok: false, error: 'empty body'}, 400);
      if (blob.size > 150 * 1024) return json({ok: false, error: 'image larger than 150 KB'}, 413);
      if (PICS.length >= 24) return json({ok: false, error: 'limit of 24 images reached'}, 409);
      let n = 0; while (PICS.some(x => x.n === n)) n++;
      PICS.push({n, bytes: blob.size, url: URL.createObjectURL(blob)});
      PICS.sort((a, b) => a.n - b.n);
      if (PICS.length === 1 && !S.app_pic_on) S.app_pic_on = true;
      await wait(250);
      return json({ok: true, n, bytes: blob.size});
    }
    if (p === '/pic-delete') {
      const n = parseInt(q.get('n'));
      const i = PICS.findIndex(x => x.n === n);
      if (i < 0) return json({ok: false, error: 'no such image'}, 404);
      PICS.splice(i, 1);
      return json({ok: true});
    }
    if (p === '/pic-save') {
      const b = await body(opts) || {};
      let any = false;
      if (typeof b.interval === 'number') { S.pic_interval = Math.max(5, Math.min(3600, b.interval)); any = true; }
      if (b.transition === 'fade' || b.transition === 'none') { S.pic_transition = b.transition; any = true; }
      if (typeof b.auto === 'boolean') { S.pic_auto = b.auto; any = true; }
      if (!any) return json({ok: false, error: 'nothing to save'}, 400);
      return json({ok: true, interval: S.pic_interval, transition: S.pic_transition, auto: S.pic_auto});
    }
    const m = p.match(/^\/pic\/(\d\d)\.jpg$/);
    if (m) {
      const x = PICS.find(x => x.n === parseInt(m[1]));
      return x ? realFetch(x.url) : text('Not found', 404);
    }
    return text('Not found (preview)', 404);
  };

  // <img src="/pic/NN.jpg">: point thumbnails at the in-memory images
  const desc = Object.getOwnPropertyDescriptor(HTMLImageElement.prototype, 'src');
  Object.defineProperty(HTMLImageElement.prototype, 'src', {
    set(v) {
      const m = String(v).match(/\/pic\/(\d\d)\.jpg/);
      const x = m && PICS.find(x => x.n === parseInt(m[1]));
      desc.set.call(this, x ? x.url : v);
    },
    get() { return desc.get.call(this); }
  });
})();
</script>
"""


def main():
    ap = argparse.ArgumentParser(description="Write preview/portal-preview.html from portal.h")
    ap.add_argument("--ap", action="store_true", help="show the AP setup wizard")
    ap.add_argument("--lang", choices=["auto", "en", "es"], default="auto",
                    help="language saved on the Pulse (auto: the browser's language)")
    args = ap.parse_args()

    src = PORTAL_H.read_text(encoding="utf-8")
    i = src.index(START) + len(START)
    j = src.index(END, i)
    html = src[i:j]

    status = dict(STATUS, lang="" if args.lang == "auto" else args.lang)
    mock = (MOCK.replace("__STATUS__", json.dumps(status))
                .replace("__ZONES__", json.dumps(ZONES))
                .replace("__WIFI__", json.dumps(WIFI))
                .replace("__GEOCODE__", json.dumps(GEOCODE)))
    if args.ap:
        mock = "<script>window.__PREVIEW_AP__ = true;</script>\n" + mock
    # The Pulse adds the saved language right after <head> (handleRoot in portal.h)
    h = html.index("<head>") + len("<head>")
    html = html[:h] + '\n<script>var PULSE_LANG="%s",PULSE_LANG_SEEN="";</script>' % status["lang"] + html[h:]
    k = html.index("<script>\nconst $")    # before the portal's own script
    html = html[:k] + mock + html[k:]

    OUT_DIR.mkdir(exist_ok=True)
    OUT_FILE.write_text(html, encoding="utf-8")
    print(f"Wrote {OUT_FILE} ({OUT_FILE.stat().st_size} bytes). Open it in a browser.")


if __name__ == "__main__":
    main()
