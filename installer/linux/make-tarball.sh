#!/bin/bash
# SPDX-FileCopyrightText: 2026 Devamanussānaṃ
# SPDX-License-Identifier: PolyForm-Noncommercial-1.0.0
# Copyright (C) 2026 Devamanussānaṃ. See LICENSE.
# Đóng gói gói cài Linux:  make-tarball.sh <thư-mục-build> <chip: x64|arm64>
# Ra: dist-linux/DhammaKey-<phiên bản>-linux-<chip>.tar.gz (+ .sha256). Gốc kho = thư mục chứa installer/.
set -euo pipefail
B="${1:?thư mục build}"; CHIP="${2:?x64|arm64}"
R="$(cd "$(dirname "$0")/../.." && pwd)"
# Tên gói x.y.z.BUILD như Windows, macOS (Tổng Biên tập 03/12/2026): số bản dựng đổi khi và chỉ khi mã Linux đổi,
# nên CI biết nền tảng nào cần dựng lại; ứng dụng cũng tự nhận là x.y.z.BUILD (settings/config.h).
VER="$(tr -d '[:space:]' < "$R/platform/linux/phien-ban.txt").$(tr -d '[:space:]' < "$R/platform/linux/BUILD")"
S="$(mktemp -d)"; P="$S/DhammaKey"
mkdir -p "$P/bin" "$P/share" "$R/dist-linux"
cp "$B/platform/linux/ibus-engine-dhammakey" "$B/settings/dhammakey-settings" "$P/bin/"
strip "$P/bin/"* 2>/dev/null || true
cp "$R/installer/linux/"{install.sh,install-system.sh,uninstall.sh,cai-dat.sh,dhammakey.xml.in,Cai-dat-DhammaKey.desktop} "$P/"
python3 - "$R" "$P/share/dhammakey.svg" <<'PY'
import sys; sys.path.insert(0, sys.argv[1] + "/tools/tray")
from make_wheel_icns import wheel_svg
open(sys.argv[2], "w").write(wheel_svg("#D97757"))
PY
echo "$VER" > "$P/VERSION"
cp "$R/LICENSE" "$R/THIRD-PARTY-NOTICES.txt" "$P/"
cat > "$P/DOC-TRUOC.txt" <<TXT
DhammaKey $VER cho Linux (IBus)
Cài: bấm đúp cai-dat.sh (hoặc mở thuật sĩ "Cài đặt DhammaKey"), hoặc chạy:  bash install.sh
Gỡ:  bash uninstall.sh
Cần: IBus và Qt 5 (libqt5widgets5). Bản này chưa ký số; kiểm SHA-256 trên trang Tải về của dhammaware.org.
TXT
chmod +x "$P"/*.sh "$P/bin/"*
cp "$B/platform/linux/han.bin" "$P/bin/"   # bảng gõ tiếng Hoa (Beta), đặt cạnh bộ gõ
mkdir -p "$R/dist-linux"
OUT="$R/dist-linux/DhammaKey-$VER-linux-$CHIP.tar.gz"
tar -C "$S" --owner=0 --group=0 -czf "$OUT" DhammaKey
( cd "$R/dist-linux" && sha256sum "$(basename "$OUT")" > "$(basename "$OUT").sha256" )
rm -rf "$S"; echo "$OUT"
