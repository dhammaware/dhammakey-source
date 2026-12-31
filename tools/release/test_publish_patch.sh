#!/usr/bin/env bash
# SPDX-FileCopyrightText: 2026 Devamanussānaṃ
# SPDX-License-Identifier: PolyForm-Noncommercial-1.0.0
# Copyright (C) 2026 Devamanussānaṃ. See LICENSE.
# Thử make_patch.py + publish_patch.py: dựng bản kê, từ chối khi chưa ký/sai khoá/thiếu tệp, đăng khi đúng.
set -euo pipefail
T="$(cd "$(dirname "$0")" && pwd)"; W="$(mktemp -d)"; trap 'rm -rf "$W"' EXIT; cd "$W"
python3 "$T/dk_patch.py" keygen k.sec k.pub >/dev/null; python3 "$T/dk_patch.py" keygen x.sec x.pub >/dev/null
mkdir -p bundle/patch/win-x64/core bundle/patch/mac-arm64/core site/update
echo core-win > bundle/patch/win-x64/core/DhammaKeyCore.dll; echo core-mac > bundle/patch/mac-arm64/core/libDhammaKeyCore.dylib
: > bundle/DhammaKey-0.4.1.12-win-x64.msi; : > bundle/DhammaKey-0.4.1.42-mac-arm64.dmg
echo '{"version":"0.4.1.12","url":"https://x","sha256":"0","dhammakey":{"version":"0.4.1.12"}}' > site/update/latest.json
python3 "$T/make_patch.py" bundle out --notes "thử" | tail -1
ok() { echo "$1" | grep -q "$2" || { echo "LỖI ($3): $1"; exit 1; }; }
r=$(python3 "$T/publish_patch.py" out site --pubkey k.pub 2>&1 || true); ok "$r" "chưa có chữ ký" "chưa ký"
for p in win-x64 mac-arm64; do python3 "$T/dk_patch.py" sign out/patch-$p.json x.sec >/dev/null; done
r=$(python3 "$T/publish_patch.py" out site --pubkey k.pub 2>&1 || true); ok "$r" "chữ ký SAI" "sai khoá"
for p in win-x64 mac-arm64; do python3 "$T/dk_patch.py" sign out/patch-$p.json k.sec >/dev/null; done
f=$(ls out/obj/*/* | head -1); mv "$f" "$f.bak"
r=$(python3 "$T/publish_patch.py" out site --pubkey k.pub 2>&1 || true); ok "$r" "thiếu hoặc sai" "thiếu tệp"; mv "$f.bak" "$f"
python3 "$T/publish_patch.py" out site --pubkey k.pub | tail -3
python3 - <<'PY'
import json
d=json.load(open("site/update/latest.json")); assert d["version"]=="0.4.1.12" and "dhammakey" in d, "mất mục cũ"
assert d["patch"]["win-x64"]["manifest"]=="https://dhammaware.org/update/patch-win-x64.json", d["patch"]
assert d["patch"]["mac-arm64"]["version"]=="0.4.1.42"
PY
test -f site/update/patch-win-x64.json.sig && [ "$(find site/download/dhammakey/obj -type f | wc -l)" = 2 ]
r=$(python3 "$T/publish_patch.py" out site --pubkey k.pub 2>&1 || true); ok "$r" "không mới hơn" "chống lùi"
# Bản kê Sampajañña (tên *-patch.json, app sampajanna, phiên bản "to", không có build/core).
mkdir -p sp/tmp; echo samp-exe > sp/tmp/exe; SH=$(sha256sum sp/tmp/exe | cut -d' ' -f1); SZ=$(wc -c < sp/tmp/exe)
mkdir -p "sp/obj/${SH:0:2}"; mv sp/tmp/exe "sp/obj/${SH:0:2}/$SH"; rm -rf sp/tmp
python3 - "$SH" "$SZ" <<'PY'
import json, sys
h, n = sys.argv[1], int(sys.argv[2])
m = {"app": "sampajanna", "platform": "sampajanna-win-x64", "from": "0.1.0", "to": "0.1.1",
     "files": [{"path": "Sampajanna.exe", "sha256": h, "size": n}], "notes": "thử", "issued": "2026-12-11T00:00:00Z"}
open("sp/Sampajanna-0.1.1-sampajanna-win-x64-patch.json", "w").write(json.dumps(m, ensure_ascii=False, indent=1) + "\n")
PY
python3 "$T/dk_patch.py" sign sp/Sampajanna-0.1.1-sampajanna-win-x64-patch.json k.sec >/dev/null
python3 "$T/publish_patch.py" sp site --pubkey k.pub | tail -1
python3 - <<'PY'
import json
d = json.load(open("site/update/latest.json"))
assert d["patch"]["sampajanna-win-x64"] == {"version": "0.1.1", "manifest": "https://dhammaware.org/update/patch-sampajanna-win-x64.json"}, d["patch"]
assert d["patch"]["win-x64"]["version"] == "0.4.1.12" and "dhammakey" in d, "mất mục DhammaKey"
PY
test -f site/update/patch-sampajanna-win-x64.json.sig && test -f "site/download/sampajanna/obj/${SH:0:2}/$SH"
r=$(python3 "$T/publish_patch.py" sp site --pubkey k.pub 2>&1 || true); ok "$r" "không mới hơn" "chống lùi sampajanna"
echo "test_publish_patch: tất cả đạt"
