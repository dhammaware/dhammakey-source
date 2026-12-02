#!/bin/bash
# SPDX-FileCopyrightText: 2026 Ujudhammo
# SPDX-License-Identifier: PolyForm-Noncommercial-1.0.0
# Copyright (C) 2026 Ujudhammo. See LICENSE.
# Trình cài có giao diện cho Linux: bấm đúp "Cài đặt DhammaKey" (hoặc chạy bash cai-dat.sh).
# Dùng hộp thoại zenity (GNOME, có sẵn trên hầu hết bản Ubuntu/Fedora) hoặc kdialog (KDE); không có cả hai thì chạy ở dòng lệnh.
HERE="$(cd "$(dirname "$0")" && pwd)"
VER="$(cat "$HERE/VERSION" 2>/dev/null || echo 0.4.0)"
LOG="$(mktemp /tmp/dhammakey-cai-dat.XXXXXX)"
TITLE="Cài đặt DhammaKey $VER"
TEXT="DhammaKey là bộ gõ tiếng Việt và Pāli, miễn phí.\n\nTrình cài sẽ:\n• chép bộ gõ vào thư mục của bạn (không cần quyền quản trị);\n• đặt hai tệp nhỏ cho IBus (hỏi mật khẩu quản trị một lần);\n• thêm DhammaKey vào nguồn nhập bàn phím.\n\nBộ gõ không ghi lại phím bạn gõ và không gửi dữ liệu đi đâu."
# Bộ cài từng bước (02/12/2026): cửa sổ Qt đi kèm gói (bin/dhammakey-settings --install). Máy thiếu thư viện Qt
# hoặc không có màn hình đồ hoạ thì lùi về hộp thoại zenity / kdialog / dòng lệnh như cũ.
if [ -n "${DISPLAY:-}${WAYLAND_DISPLAY:-}" ] && [ -x "$HERE/bin/dhammakey-settings" ] \
   && ! ldd "$HERE/bin/dhammakey-settings" 2>/dev/null | grep -q "not found"; then
  "$HERE/bin/dhammakey-settings" --install "$HERE" && { rm -f "$LOG"; exit 0; }
fi
if command -v zenity >/dev/null 2>&1; then
  zenity --question --title="$TITLE" --width=460 --ok-label="Cài đặt" --cancel-label="Thôi" --text="$TEXT" || exit 0
  ( echo "# Đang cài…"; bash "$HERE/install.sh" >"$LOG" 2>&1; echo $? >"$LOG.rc"; echo 100 ) \
    | zenity --progress --pulsate --auto-close --no-cancel --title="$TITLE" --width=360 2>/dev/null
  rc="$(cat "$LOG.rc" 2>/dev/null || echo 1)"
  if [ "$rc" = 0 ]; then
    zenity --info --title="$TITLE" --width=460 --text="Đã cài xong.\n\nChuyển Việt ↔ Anh: Ctrl+Shift+Cách\nPāli: Ctrl+Shift+P\n\nNếu chưa thấy DhammaKey, mở Cài đặt → Bàn phím → Nguồn nhập → Thêm → Tiếng Việt → DhammaKey, rồi đăng xuất và đăng nhập lại." 
  else
    zenity --error --title="$TITLE" --width=520 --text="Chưa cài xong:\n\n$(tail -n 8 "$LOG")"
  fi
elif command -v kdialog >/dev/null 2>&1; then
  kdialog --title "$TITLE" --yesno "$(printf "$TEXT")" --yes-label "Cài đặt" --no-label "Thôi" || exit 0
  if bash "$HERE/install.sh" >"$LOG" 2>&1; then
    kdialog --title "$TITLE" --msgbox "Đã cài xong. Chuyển Việt ↔ Anh: Ctrl+Shift+Cách. Pāli: Ctrl+Shift+P."
  else kdialog --title "$TITLE" --error "Chưa cài xong:\n$(tail -n 8 "$LOG")"; fi
else
  printf "%b\n\n" "$TEXT"; read -r -p "Cài đặt? [Enter = có, n = thôi] " a; [ "$a" = n ] && exit 0
  bash "$HERE/install.sh"
fi
rm -f "$LOG" "$LOG.rc"
