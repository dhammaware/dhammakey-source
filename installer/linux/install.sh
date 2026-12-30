#!/bin/bash
# SPDX-FileCopyrightText: 2026 Devamanussānaṃ
# SPDX-License-Identifier: PolyForm-Noncommercial-1.0.0
# Copyright (C) 2026 Devamanussānaṃ. See LICENSE.
# Cài DhammaKey cho Linux (IBus). Chạy trong thư mục đã giải nén:  bash install.sh
#   --update      cập nhật (không hỏi gì, không in hướng dẫn)
#   --no-system   không đặt phần hệ thống (người dùng tự chạy lệnh in ra)
#   --no-source   không tự thêm DhammaKey vào nguồn nhập của GNOME
# Phần của người dùng nằm trong ~/.local/share/dhammakey (không cần quyền quản trị). Chỉ hai tệp nhỏ của IBus
# cần quyền quản trị (pkexec hoặc sudo, hỏi một lần), và không đổi khi cập nhật.
set -euo pipefail
HERE="$(cd "$(dirname "$0")" && pwd)"
UPDATE=0; SYSTEM=1; SOURCE=1
for a in "$@"; do case "$a" in --update) UPDATE=1 ;; --no-system) SYSTEM=0 ;; --no-source) SOURCE=0 ;; esac; done
VER="$(cat "$HERE/VERSION" 2>/dev/null || echo 0.4.0)"
DATA="${XDG_DATA_HOME:-$HOME/.local/share}/dhammakey"
say() { echo "$@"; }

# 1) Điều kiện
command -v ibus >/dev/null 2>&1 || command -v ibus-daemon >/dev/null 2>&1 || {
  say "Chưa có IBus. Hãy cài IBus trước, ví dụ:  sudo apt install ibus   (Fedora: sudo dnf install ibus)"; exit 1; }
if command -v ldd >/dev/null 2>&1; then
  miss="$(ldd "$HERE/bin/dhammakey-settings" 2>/dev/null | grep "not found" || true)"
  if [ -n "$miss" ]; then
    say "Thiếu thư viện Qt cho Bảng điều khiển:"; say "$miss"
    say "Ubuntu/Debian:  sudo apt install libqt5widgets5 libqt5network5     Fedora:  sudo dnf install qt5-qtbase-gui"; exit 1
  fi
fi

# Nâng cấp: chưa từng chọn ngôn ngữ giao diện thì giữ tiếng Việt (xét trước khi ghi bản mới)
INI="${XDG_CONFIG_HOME:-$HOME/.config}/dhammakey/settings.ini"
if [ -f "$DATA/current" ] && ! grep -q "^UiLang=" "$INI" 2>/dev/null; then
  mkdir -p "$(dirname "$INI")"; echo "UiLang=0" >> "$INI"
fi

# 2) Phần của người dùng: thư mục theo phiên bản (cập nhật chỉ thêm thư mục mới, giữ hai bản gần nhất)
NEW="$DATA/core/$VER"
mkdir -p "$DATA/core" "$DATA/share"
rm -rf "$NEW.tmp"; mkdir -p "$NEW.tmp"
cp -r "$HERE/bin" "$NEW.tmp/"
rm -rf "$NEW"; mv "$NEW.tmp" "$NEW"
if [ -f "$DATA/current" ] && [ "$(cat "$DATA/current")" != "$VER" ]; then cp "$DATA/current" "$DATA/previous"; fi
echo "$VER" > "$DATA/current.tmp" && mv "$DATA/current.tmp" "$DATA/current"
cp "$HERE/share/"* "$DATA/share/" 2>/dev/null || true
cp "$HERE/LICENSE"* "$HERE/THIRD-PARTY-NOTICES.txt" "$DATA/" 2>/dev/null || true
for d in "$DATA/core"/*; do                                   # giữ bản mới và bản trước
  n="$(basename "$d")"; [ "$n" = "$VER" ] && continue
  [ "$n" = "$(cat "$DATA/previous" 2>/dev/null || true)" ] && continue
  rm -rf "$d"
done
mkdir -p "$HOME/.local/bin" "$HOME/.local/share/applications" "$HOME/.local/share/icons/hicolor/scalable/apps"
ln -sf "$NEW/bin/dhammakey-settings" "$HOME/.local/bin/dhammakey-settings"
ln -sfn "$DATA/core/$VER/bin/dhammakey-settings" "$DATA/dhammakey-settings"
cp "$HERE/share/dhammakey.svg" "$HOME/.local/share/icons/hicolor/scalable/apps/dhammakey.svg" 2>/dev/null || true
cat > "$HOME/.local/share/applications/dhammakey-settings.desktop" <<DESK
[Desktop Entry]
Type=Application
Name=DhammaKey
Name[vi]=Bảng điều khiển DhammaKey
Comment=Vietnamese, Pāli input method settings
Exec=$DATA/dhammakey-settings
Icon=dhammakey
Categories=Settings;
DESK
echo "Đã chép bộ gõ vào $DATA"

# 3) Phần hệ thống (hai tệp nhỏ cho IBus)
sysok=1
if [ "$SYSTEM" = 1 ]; then
  if [ -f /usr/share/ibus/component/dhammakey.xml ] && [ -x /usr/lib/ibus-dhammakey/ibus-engine-dhammakey ] && [ "$UPDATE" = 1 ]; then
    :   # cập nhật: phần hệ thống đã có, không đổi
  else
    CMD=(bash "$HERE/install-system.sh" install "$(id -un)" "$VER")
    if [ "$(id -u)" = 0 ]; then "${CMD[@]}"
    elif command -v pkexec >/dev/null 2>&1; then pkexec "${CMD[@]}" || sysok=0
    elif command -v sudo >/dev/null 2>&1; then sudo "${CMD[@]}" || sysok=0
    else sysok=0; fi
  fi
else sysok=0; fi
if [ "$sysok" = 0 ]; then
  say ""; say "Còn một bước cần quyền quản trị. Hãy chạy lệnh sau rồi đăng xuất, đăng nhập lại:"
  say "  sudo bash \"$HERE/install-system.sh\" install \"$(id -un)\" \"$VER\""
fi

# 4) Cho IBus đọc lại và thêm vào nguồn nhập của GNOME
command -v ibus >/dev/null 2>&1 && ibus restart >/dev/null 2>&1 || true
if [ "$SOURCE" = 1 ] && [ "$sysok" = 1 ] && command -v gsettings >/dev/null 2>&1; then
  cur="$(gsettings get org.gnome.desktop.input-sources sources 2>/dev/null || true)"
  if [ -n "$cur" ] && ! echo "$cur" | grep -q "dhammakey"; then
    if [ "$cur" = "@a(ss) []" ] || [ "$cur" = "[]" ]; then new="[('ibus', 'dhammakey')]"; else new="${cur%]}, ('ibus', 'dhammakey')]"; fi
    gsettings set org.gnome.desktop.input-sources sources "$new" 2>/dev/null && say "Đã thêm DhammaKey vào nguồn nhập của GNOME." || true
  fi
fi
if [ "$UPDATE" = 0 ]; then
  say ""
  say "Xong. DhammaKey $VER đã cài."
  say "Nếu chưa thấy DhammaKey: Cài đặt → Bàn phím → Nguồn nhập → Thêm → Tiếng Việt → DhammaKey (hoặc chạy ibus-setup)."
  say "Đổi kiểu gõ: Ctrl+Shift+Cách.  Pāli: Ctrl+Shift+P.  Bảng điều khiển: dhammakey-settings"
  say "Nếu ứng dụng nào không nhận bộ gõ, đặt GTK_IM_MODULE=ibus QT_IM_MODULE=ibus XMODIFIERS=@im=ibus rồi đăng nhập lại."
fi
