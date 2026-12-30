#!/usr/bin/env bash
# SPDX-FileCopyrightText: 2026 Devamanussānaṃ
# SPDX-License-Identifier: PolyForm-Noncommercial-1.0.0
# Thử vỏ nạp lõi trên Linux: lõi vá đúng thì nạp; sai khoá, sai mã băm, sai ABI, bản không mới hơn thì rơi về lõi gộp sẵn.
set -euo pipefail
HERE="$(cd "$(dirname "$0")/../.." && pwd)"; W="$(mktemp -d)"; trap 'rm -rf "$W"' EXIT
cmake -S "$HERE" -B "$W/b" -DCMAKE_BUILD_TYPE=Release >/dev/null
cmake --build "$W/b" --target dk_loader_test dkcore_shared -j"$(nproc)" >/dev/null
BIN="$W/b/dk_loader_test"; LIB="$W/b/libDhammaKeyCore.so"; D="$HERE/tools/release/dk_patch.py"; cd "$W"
python3 "$D" keygen k.sec k.pub >/dev/null; python3 "$D" keygen x.sec x.pub >/dev/null
mk() {  # mk <thư mục gốc> <phiên bản> <build> <tệp .so> : dựng root/core/<v.b>/ có bản kê đã ký
  local root=$1 v=$2 b=$3 so=$4 n="$2.$3"
  mkdir -p "$root/core/$n" c f; rm -f c/*; cp "$so" "c/libDhammaKeyCore.so"; : > f/x
  python3 "$D" build --platform linux-x64 --version "$v" --build "$b" --min-shell 1 --core c --files f --out "o$b" >/dev/null
  python3 "$D" sign "o$b/patch-linux-x64.json" k.sec >/dev/null
  cp c/libDhammaKeyCore.so "$root/core/$n/"; cp "o$b/patch-linux-x64.json" "$root/core/$n/manifest.json"; cp "o$b/patch-linux-x64.json.sig" "$root/core/$n/manifest.json.sig"
  printf '{"current":"%s","previous":""}\n' "$n" > "$root/current.json"
}
run() { DHAMMAKEY_TEST_ROOT="$1" DHAMMAKEY_TEST_PUBKEY="${2:-$(cat k.pub)}" "$BIN"; }
ok() { echo "$1" | grep -q "$2" || { echo "LỖI ($3): $1"; exit 1; }; }

r=$(run "$W/none"); ok "$r" 'patched= ' "không có lõi vá"; ok "$r" 'out=â' "lõi gộp sẵn gõ aa->â"
mk r1 0.4.2 5 "$LIB"
r=$(run r1); ok "$r" 'patched=0.4.2.5' "nạp lõi vá"; ok "$r" 'out=â' "lõi vá gõ aa->â"
r=$(run r1 "$(cat x.pub)"); ok "$r" 'patched= ' "sai khoá công khai"
cp -r r1 r2; echo corrupt >> r2/core/0.4.2.5/libDhammaKeyCore.so
r=$(run r2); ok "$r" 'patched= ' "sai mã băm"; ok "$r" 'out=â' "vẫn gõ được khi lõi vá hỏng"
cat > abi.c <<'C'
int dk_abi_version(void){return 99;}
void* dk_engine_new(void){return 0;} void dk_engine_free(void*e){} int dk_set_option(void*e,int a,int b){return 0;}
int dk_get_option(void*e,int a){return 0;} int dk_process_key(void*e,unsigned a,unsigned b,void*o){return 0;}
int dk_commit(void*e,void*o){return 0;} void dk_reset(void*e){} const char* dk_version(void){return "x";}
C
cc -shared -fPIC -o abi.so abi.c; mk r3 0.4.2 6 abi.so
r=$(run r3); ok "$r" 'patched= ' "sai ABI"; ok "$r" 'out=â' "vẫn gõ được khi sai ABI"
mk r4 0.0.0 1 "$LIB"
r=$(run r4); ok "$r" 'patched= ' "bản vá không mới hơn bản gộp sẵn"
# lùi về bản trước khi bản hiện tại hỏng
mk r5 0.4.2 7 "$LIB"; mkdir -p r5/core/0.4.2.8; cp -r r5/core/0.4.2.7/. r5/core/0.4.2.8/; echo bad >> r5/core/0.4.2.8/libDhammaKeyCore.so
printf '{"current":"0.4.2.8","previous":"0.4.2.7"}\n' > r5/current.json
r=$(run r5); ok "$r" 'patched=0.4.2.7' "lùi về bản trước"
echo "test_loader: tất cả đạt"
