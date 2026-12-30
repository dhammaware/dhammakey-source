#!/usr/bin/env bash
# SPDX-FileCopyrightText: 2026 Devamanussānaṃ
# SPDX-License-Identifier: PolyForm-Noncommercial-1.0.0
# Thử đầu-cuối cập nhật vá trên Linux (không cần Windows/macOS): máy chủ thử ở 127.0.0.1, khoá thử tạo tại chỗ.
# Dùng: tools/release/test_patch_update.sh   (cần Qt5, cmake, python3)
set -euo pipefail
HERE="$(cd "$(dirname "$0")/../.." && pwd)"; W="$(mktemp -d)"; trap 'kill $SRV 2>/dev/null || true; rm -rf "$W"' EXIT
cmake -S "$HERE" -B "$W/b" -DDK_PATCH_ENABLE=ON -DDK_PATCH_TEST=ON -DCMAKE_BUILD_TYPE=Release >/dev/null
cmake --build "$W/b" --target DhammaKeySettings -j"$(nproc)" >/dev/null
BIN="$W/b/settings/dhammakey-settings"; D="$HERE/tools/release/dk_patch.py"; cd "$W"
mkdir -p c f out site/update site/m; echo core-B > c/core.bin; echo ui-B > f/ui.dat
python3 "$D" keygen k.sec k.pub >/dev/null; python3 "$D" keygen x.sec x.pub >/dev/null
python3 "$D" build --platform linux-x64 --version 0.4.1 --build 5 --min-shell 1 --core c --files f --out out >/dev/null
python3 "$D" sign out/patch-linux-x64.json k.sec >/dev/null
cp out/patch-linux-x64.json* site/m/; cp -r out/obj site/obj
PORT=$((20000 + RANDOM % 20000))
echo "{\"patch\":{\"linux-x64\":{\"manifest\":\"http://127.0.0.1:$PORT/m/patch-linux-x64.json\"}}}" > site/update/latest.json
(cd site && python3 -m http.server "$PORT" >/dev/null 2>&1) & SRV=$!; sleep 1
export QT_QPA_PLATFORM=offscreen DHAMMAKEY_TEST_NOTOAST=1 DHAMMAKEY_TEST_ROOT="$W/root" NO_PROXY=127.0.0.1 no_proxy=127.0.0.1
export DHAMMAKEY_TEST_LATEST="http://127.0.0.1:$PORT/update/latest.json" DHAMMAKEY_TEST_OBJ="http://127.0.0.1:$PORT/obj/"
run() { DHAMMAKEY_TEST_PUBKEY="$1" timeout 30 "$BIN" --silent-update 2>&1 | grep 'patch:' || true; }
r=$(run "$(cat x.pub)"); echo "$r" | grep -q 'chữ ký không đúng' && [ ! -e root ] || { echo "LỖI: khoá sai vẫn được nhận"; exit 1; }
r=$(run "$(cat k.pub)"); echo "$r" | grep -q 'updated=1' && [ "$(cat root/core/0.4.1.5/core.bin)" = core-B ] || { echo "LỖI: không cập nhật được"; exit 1; }
r=$(run "$(cat k.pub)"); echo "$r" | grep -q 'updated=0' || { echo "LỖI: cập nhật lặp lại cùng bản"; exit 1; }
echo "test_patch_update: tất cả đạt"
