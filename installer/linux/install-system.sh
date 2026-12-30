#!/bin/bash
# SPDX-FileCopyrightText: 2026 Devamanussānaṃ
# SPDX-License-Identifier: PolyForm-Noncommercial-1.0.0
# Copyright (C) 2026 Devamanussānaṃ. See LICENSE.
# Phần DUY NHẤT cần quyền quản trị: hai tệp nhỏ, không bao giờ đổi khi cập nhật (vỏ của mô hình cập nhật vá):
#   <gốc>/usr/share/ibus/component/dhammakey.xml   khai báo bộ gõ với IBus
#   <gốc>/usr/lib/ibus-dhammakey/ibus-engine-dhammakey   tệp chạy nhỏ, gọi bộ gõ thật trong thư mục của người dùng
# Dùng:  install-system.sh install <tên-người-dùng> <phiên-bản>   |   install-system.sh remove
# DK_SYSROOT (tuỳ chọn) đổi gốc, dùng khi thử mà không cần quyền quản trị.
set -euo pipefail
ROOT="${DK_SYSROOT:-}"
HERE="$(cd "$(dirname "$0")" && pwd)"
case "${1:-}" in
  install)
    USER_NAME="${2:?thiếu tên người dùng}"; VER="${3:-0.4.0}"
    case "$USER_NAME" in *[!a-zA-Z0-9._-]*|"") echo "tên người dùng không hợp lệ"; exit 2 ;; esac
    LIBEXEC="$ROOT/usr/lib/ibus-dhammakey"
    mkdir -p "$LIBEXEC" "$ROOT/usr/share/ibus/component"
    # Tệp chạy nhỏ: tìm bộ gõ thật theo người dùng đang chạy (mỗi người một bản, cập nhật không cần quyền quản trị)
    cat > "$LIBEXEC/ibus-engine-dhammakey" <<'SH'
#!/bin/sh
# DhammaKey: vỏ nhỏ cho IBus. Bộ gõ thật nằm trong thư mục dữ liệu của người dùng đang chạy.
D="${XDG_DATA_HOME:-$HOME/.local/share}/dhammakey"
if [ -f "$D/current" ]; then V="$(cat "$D/current")"; else V=""; fi
for E in "$D/core/$V/bin/ibus-engine-dhammakey" "$D/bin/ibus-engine-dhammakey"; do
  [ -x "$E" ] && exec "$E" "$@"
done
echo "DhammaKey: chưa cài bộ gõ cho người dùng này" >&2; exit 1
SH
    chmod 755 "$LIBEXEC/ibus-engine-dhammakey"
    sed -e "s#@LIBEXEC@#/usr/lib/ibus-dhammakey#" -e "s#@VERSION@#$VER#" -e "s#@ICON@#dhammakey#" \
        "$HERE/dhammakey.xml.in" > "$ROOT/usr/share/ibus/component/dhammakey.xml"
    chmod 644 "$ROOT/usr/share/ibus/component/dhammakey.xml"
    echo "Đã đặt phần hệ thống (2 tệp)." ;;
  remove)
    rm -f "$ROOT/usr/share/ibus/component/dhammakey.xml"
    rm -rf "$ROOT/usr/lib/ibus-dhammakey"
    echo "Đã gỡ phần hệ thống." ;;
  *) echo "dùng: install-system.sh install <người-dùng> <phiên-bản> | remove"; exit 2 ;;
esac
