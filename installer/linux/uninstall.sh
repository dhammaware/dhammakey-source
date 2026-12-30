#!/bin/bash
# SPDX-FileCopyrightText: 2026 Devamanussānaṃ
# SPDX-License-Identifier: PolyForm-Noncommercial-1.0.0
# Copyright (C) 2026 Devamanussānaṃ. See LICENSE.
# Gỡ DhammaKey: xoá thư mục của người dùng, lối tắt, và (hỏi quyền quản trị một lần) hai tệp hệ thống.
# Cài đặt của bạn ở ~/.config/dhammakey được giữ lại, trừ khi chạy với --purge.
set -u
HERE="$(cd "$(dirname "$0")" && pwd)"
DATA="${XDG_DATA_HOME:-$HOME/.local/share}/dhammakey"
pkill -f "dhammakey-settings --hub" 2>/dev/null || true   # Hub DhammaWare (bánh xe Pháp) và dòng tự chạy của nó
rm -f "${XDG_CONFIG_HOME:-$HOME/.config}/autostart/dhammaware-hub.desktop"
rm -rf "$DATA" "$HOME/.local/bin/dhammakey-settings" "$HOME/.local/share/applications/dhammakey-settings.desktop" \
       "$HOME/.local/share/icons/hicolor/scalable/apps/dhammakey.svg"
[ "${1:-}" = "--purge" ] && rm -rf "${XDG_CONFIG_HOME:-$HOME/.config}/dhammakey"
if command -v gsettings >/dev/null 2>&1; then
  cur="$(gsettings get org.gnome.desktop.input-sources sources 2>/dev/null || true)"
  if echo "$cur" | grep -q dhammakey; then
    new="$(echo "$cur" | sed -e "s/, ('ibus', 'dhammakey')//" -e "s/('ibus', 'dhammakey'), //" -e "s/('ibus', 'dhammakey')//")"
    gsettings set org.gnome.desktop.input-sources sources "$new" 2>/dev/null || true
  fi
fi
if [ -f /usr/share/ibus/component/dhammakey.xml ]; then
  if [ "$(id -u)" = 0 ]; then bash "$HERE/install-system.sh" remove
  elif command -v pkexec >/dev/null 2>&1; then pkexec bash "$HERE/install-system.sh" remove
  elif command -v sudo >/dev/null 2>&1; then sudo bash "$HERE/install-system.sh" remove
  else echo "Hãy chạy:  sudo bash \"$HERE/install-system.sh\" remove"; fi
fi
command -v ibus >/dev/null 2>&1 && ibus restart >/dev/null 2>&1 || true
echo "Đã gỡ DhammaKey."
