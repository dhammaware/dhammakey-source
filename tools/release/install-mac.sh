#!/bin/bash
# SPDX-FileCopyrightText: 2026 Devamanussānaṃ
# SPDX-License-Identifier: PolyForm-Noncommercial-1.0.0
# Copyright (C) 2026 Devamanussānaṃ. See LICENSE.
#
# Cài DhammaKey cho macOS bằng một dòng lệnh trong Terminal:
#   curl -fsSL https://dhammaware.org/install-mac.sh | bash
# Tệp tải bằng curl không bị gắn dấu "tải từ Internet" nên Gatekeeper không chặn.
# Chương trình này: (1) đọc https://dhammaware.org/update/latest.json, (2) tải đúng bộ cài cho chip của máy,
# (3) kiểm SHA-256 với giá trị trong latest.json, KHÔNG khớp thì dừng và không cài gì,
# (4) mở .dmg: có bộ cài .pkg (bản đã ký số với Apple, từ 0.4.1.45) thì kiểm chữ ký rồi cài bằng `installer`
#     (cần mật khẩu quản trị, vào /Library/Input Methods và /Applications); bản cũ thì chạy Cai-dat.command.
# Chỉ đọc và tải từ dhammaware.org; không gửi gì đi. Muốn xem trước: tải tệp này về và đọc rồi mới chạy.
set -euo pipefail
SITE="${DK_SITE:-https://dhammaware.org}"
case "$(uname -m)" in
  arm64)  KEY="dhammakey-mac-arm64" ;;
  x86_64) KEY="dhammakey-mac-x64" ;;
  *) echo "Không nhận ra loại chip: $(uname -m)"; exit 1 ;;
esac
# Máy Apple Silicon chạy Terminal qua Rosetta báo x86_64: kiểm lại bằng sysctl
if [ "$(sysctl -n sysctl.proc_translated 2>/dev/null || echo 0)" = 1 ]; then KEY="dhammakey-mac-arm64"; fi
T="$(mktemp -d /tmp/dhammakey-cai.XXXXXX)"; MNT=""
cleanup() { [ -n "$MNT" ] && hdiutil detach "$MNT" -quiet 2>/dev/null || true; rm -rf "$T"; }
trap cleanup EXIT

echo "Đang đọc thông tin bản mới…"
curl -fsSL "$SITE/update/latest.json" -o "$T/latest.json"
# macOS luôn có osascript; dùng JavaScript for Automation để đọc JSON (không cần python)
INFO="$(/usr/bin/osascript -l JavaScript -e '
  ObjC.import("Foundation");
  var d = $.NSString.stringWithContentsOfFileEncodingError("'"$T"'/latest.json", $.NSUTF8StringEncoding, null).js;
  var e = JSON.parse(d)["'"$KEY"'"];
  e ? [e.version, e.url, e.sha256].join(" ") : ""')"
[ -n "$INFO" ] || { echo "Chưa có bộ cài macOS cho máy này trên máy chủ."; exit 1; }
read -r VER URL SHA <<<"$INFO"
case "$URL" in "$SITE"/*|https://dhammaware.org/*) ;; *) echo "Địa chỉ tải lạ, dừng: $URL"; exit 1 ;; esac
echo "Phiên bản $VER ($KEY)."

echo "Đang tải…"
curl -fL --progress-bar "$URL" -o "$T/dk.dmg"
GOT="$(shasum -a 256 "$T/dk.dmg" | awk '{print $1}')"
if [ "$GOT" != "$SHA" ]; then
  echo "SAI SHA-256, không cài gì."; echo "  cần:  $SHA"; echo "  nhận: $GOT"; exit 1
fi
echo "SHA-256 khớp."

MNT="$(hdiutil attach "$T/dk.dmg" -nobrowse -readonly -noverify | awk -F'\t' '/\/Volumes\//{print $NF}' | tail -1)"
[ -d "$MNT" ] || { echo "Không mở được tệp .dmg."; exit 1; }
PKG="$(find "$MNT" -maxdepth 1 -name '*.pkg' | head -1)"
if [ -n "$PKG" ]; then
  # Chỉ cài khi bộ cài mang chữ ký Developer ID Installer và Gatekeeper chấp nhận (đã công chứng)
  SIG="$(pkgutil --check-signature "$PKG" 2>&1 || true)"
  case "$SIG" in *"Developer ID Installer"*) ;; *) echo "Bộ cài không có chữ ký Developer ID, dừng."; exit 1 ;; esac
  spctl -a -t install "$PKG" 2>/dev/null || { echo "Gatekeeper không chấp nhận bộ cài, dừng."; exit 1; }
  echo "Chữ ký hợp lệ. Đang cài (nhập mật khẩu đăng nhập máy nếu được hỏi)…"
  sudo /usr/sbin/installer -pkg "$PKG" -target /
  echo "Xong. DhammaKey đã có trong nguồn nhập; nếu chưa thấy, đăng xuất rồi đăng nhập lại."
else
  bash "$MNT/Cai-dat.command"
fi
