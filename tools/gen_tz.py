#!/usr/bin/env python3
# SPDX-License-Identifier: PolyForm-Noncommercial-1.0.0
# Copyright (c) 2026 Latiddo (hola@latiddo.com)
# -----------------------------------------------------------------------------
# gen_tz.py — genera LatiddoPulse/tz_zones.h (tabla de zonas horarias IANA -> cadena POSIX TZ)
#
# Datos: nayarsystems/posix_tz_db — https://github.com/nayarsystems/posix_tz_db
# Licencia de los datos: MIT (ver AVISOS_TERCEROS.md). Los datos de origen
# proceden de la base de datos IANA tz (https://www.iana.org/time-zones).
#
# Uso (desde la raíz del repositorio):
#   python tools/gen_tz.py                  # descarga zones.csv
#   python tools/gen_tz.py ruta/zones.csv   # usa un zones.csv local
# -----------------------------------------------------------------------------
import csv
import io
import os
import re
import sys
import urllib.request

CSV_URL = "https://raw.githubusercontent.com/nayarsystems/posix_tz_db/master/zones.csv"
REPO_URL = "https://github.com/nayarsystems/posix_tz_db"
ROOT = os.path.normpath(os.path.join(os.path.dirname(os.path.abspath(__file__)), ".."))
OUT_PATH = os.path.join(ROOT, "LatiddoPulse", "tz_zones.h")

# Si el CSV marcara alias/obsoletas en una tercera columna, se excluirían.
# (zones.csv actual solo tiene dos columnas: nombre, cadena POSIX; no hay alias.)
ALIAS_MARKS = {"alias", "link", "deprecated", "backward"}

SAFE_NAME = re.compile(r"^[A-Za-z0-9_+\-/]+$")
SAFE_POSIX = re.compile(r"^[A-Za-z0-9<>+\-,.:/]+$")


def load_csv(path):
    if path:
        with open(path, encoding="utf-8", newline="") as f:
            return f.read()
    with urllib.request.urlopen(CSV_URL, timeout=30) as r:
        return r.read().decode("utf-8")


def c_str(s):
    return '"' + s.replace("\\", "\\\\").replace('"', '\\"') + '"'


def main():
    text = load_csv(sys.argv[1] if len(sys.argv) > 1 else None)
    zones = {}
    skipped = 0
    for row in csv.reader(io.StringIO(text)):
        if not row or not row[0].strip():
            continue
        if len(row) < 2:
            sys.exit(f"Fila sin cadena POSIX: {row!r}")
        name, posix = row[0].strip(), row[1].strip()
        if len(row) >= 3 and row[2].strip().lower() in ALIAS_MARKS:
            skipped += 1
            continue
        if not SAFE_NAME.match(name) or not SAFE_POSIX.match(posix):
            sys.exit(f"Caracteres inesperados en: {name!r} {posix!r}")
        if len(name) >= 40:
            sys.exit(f"Nombre demasiado largo para tz_name[40]: {name!r}")
        if name in zones and zones[name] != posix:
            sys.exit(f"Zona duplicada con cadenas distintas: {name!r}")
        zones[name] = posix

    if "Europe/Madrid" not in zones:
        sys.exit("Falta Europe/Madrid (zona por defecto)")

    names = sorted(zones)
    width = max(len(c_str(n)) for n in names) + 1
    lines = [
        "// -----------------------------------------------------------------------------",
        "// tz_zones.h — zonas horarias IANA -> cadena POSIX TZ (con horario de verano)",
        "//",
        "// ARCHIVO GENERADO por tools/gen_tz.py. No editar a mano.",
        "//",
        "// Datos: nayarsystems/posix_tz_db — " + REPO_URL,
        "// Licencia MIT. Copyright (c) nayarsystems/posix_tz_db contributors.",
        "// Ver THIRD_PARTY_NOTICES.md para el texto completo de la licencia.",
        "// Los datos de origen proceden de la base de datos IANA tz.",
        "// -----------------------------------------------------------------------------",
        "#pragma once",
        "",
        "struct TzZone { const char* name; const char* posix; };",
        "",
        f"// {len(names)} zonas, ordenadas por nombre",
        "const TzZone TZ_ZONES[] = {",
    ]
    for n in names:
        lines.append(f"  {{ {(c_str(n) + ',').ljust(width)} {c_str(zones[n])} }},")
    lines.append("};")
    lines.append("")

    with open(OUT_PATH, "w", encoding="utf-8", newline="\n") as f:
        f.write("\n".join(lines))
    print(f"{OUT_PATH}: {len(names)} zonas ({skipped} alias excluidos), "
          f"{os.path.getsize(OUT_PATH)} bytes")


if __name__ == "__main__":
    main()
