#!/bin/bash
# SPDX-FileCopyrightText: 2026 Devamanussānaṃ
# SPDX-License-Identifier: PolyForm-Noncommercial-1.0.0
# Copyright (C) 2026 Devamanussānaṃ. See LICENSE.
# Thử trọn vòng: dk_patch.py sinh khoá, dựng, ký, kiểm; patch_test (C++) kiểm lại độc lập. Chạy ở gốc kho.
set -euo pipefail
R="$(cd "$(dirname "$0")/../.." && pwd)"; T="$(mktemp -d)"; trap 'rm -rf "$T"' EXIT
mkdir -p "$T/core1" "$T/files1/plugins" "$T/core2" "$T/files2/plugins"
head -c 3000 /dev/urandom > "$T/core1/DhammaKeyCore.so"; cp "$T/core1/DhammaKeyCore.so" "$T/core2/"; echo v1 > "$T/core1/note"; echo v1 > "$T/core2/note"
head -c 5000 /dev/urandom > "$T/files1/Settings"; head -c 4000 /dev/urandom > "$T/files1/plugins/qt.so"
cp -r "$T/files1/." "$T/files2/"; echo "bản 6" >> "$T/files2/Settings"
P="$R/tools/release/dk_patch.py"
python3 "$P" keygen "$T/sec" "$T/pub.b64" >/dev/null
mkdir "$T/o1" "$T/o2"
python3 "$P" build --platform linux-x64 --version 0.4.1 --build 5 --core "$T/core1" --files "$T/files1" --out "$T/o1" >/dev/null
python3 "$P" build --platform linux-x64 --version 0.4.1 --build 6 --core "$T/core2" --files "$T/files2" --out "$T/o2" >/dev/null
python3 "$P" sign "$T/o1/patch-linux-x64.json" "$T/sec" >/dev/null
python3 "$P" verify "$T/o1/patch-linux-x64.json" "$T/pub.b64"
python3 "$P" check-obj "$T/o1/patch-linux-x64.json" "$T/o1/obj" >/dev/null
mkdir -p "$T/t/obj"; cp -r "$T/o1/obj/." "$T/t/obj/"; cp -r "$T/o2/obj/." "$T/t/obj/"
cp "$T/o1/patch-linux-x64.json"* "$T/t/"; cp "$T/pub.b64" "$T/t/"; cp "$T/o2/patch-linux-x64.json" "$T/t/patch-linux-x64-b6.json"
g++ -std=c++17 -Wall -Wextra -O1 -I"$R/core/patch" -o "$T/patch_test" "$R/core/tests/patch_test.cpp" "$R/core/patch/dk_patch.cpp" \
  "$R/core/patch/monocypher.c" "$R/core/patch/monocypher-ed25519.c" -x none 2>&1 | grep -v "^$" || true
"$T/patch_test" "$T/t"
