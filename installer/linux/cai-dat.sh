#!/bin/bash
# SPDX-FileCopyrightText: 2026 Devamanussānaṃ
# SPDX-License-Identifier: PolyForm-Noncommercial-1.0.0
# Copyright (C) 2026 Devamanussānaṃ. See LICENSE.
# Trình cài có giao diện cho Linux: bấm đúp "Cài đặt DhammaKey" (hoặc chạy bash cai-dat.sh).
# Dùng hộp thoại zenity (GNOME, có sẵn trên hầu hết bản Ubuntu/Fedora) hoặc kdialog (KDE); không có cả hai thì chạy ở dòng lệnh.
HERE="$(cd "$(dirname "$0")" && pwd)"
VER="$(cat "$HERE/VERSION" 2>/dev/null || echo 0.4.0)"
LOG="$(mktemp /tmp/dhammakey-cai-dat.XXXXXX)"
# Ngôn ngữ hộp thoại theo máy: Việt, Hoa (giản thể), còn lại tiếng Anh
UI="${LANGUAGE:-${LC_ALL:-${LC_MESSAGES:-${LANG:-}}}}"
# Máy tiếng Anh nhưng vùng hoặc múi giờ là Việt Nam thì hiện tiếng Việt
case "${UI%%:*}" in
en*)
  case "${LC_ADDRESS:-} ${LC_TIME:-} ${LANG:-} $(readlink -f /etc/localtime 2>/dev/null)" in
    *_VN*|*Asia/Ho_Chi_Minh*|*Asia/Saigon*) UI=vi ;;
  esac ;;
esac
case "${UI%%:*}" in
vi*)
  TITLE="Cài đặt DhammaKey $VER"
  TEXT="DhammaKey là bộ gõ tiếng Việt và Pāli.\n\nTrình cài sẽ:\n• chép bộ gõ vào thư mục của bạn (không cần quyền quản trị);\n• đặt hai tệp nhỏ cho IBus (hỏi mật khẩu quản trị một lần);\n• thêm DhammaKey vào nguồn nhập bàn phím.\n\nBộ gõ không ghi lại phím bạn gõ và không gửi dữ liệu đi đâu."
  OK_LABEL="Cài đặt"; NO_LABEL="Thôi"; BUSY="Đang cài…"; FAIL="Chưa cài xong:"
  DONE="Đã cài xong.\n\nĐổi kiểu gõ: Ctrl+Shift+Cách\nPāli: Ctrl+Shift+P\n\nNếu chưa thấy DhammaKey, mở Cài đặt → Bàn phím → Nguồn nhập → Thêm → Tiếng Việt → DhammaKey, rồi đăng xuất và đăng nhập lại."
  ASK="Cài đặt? [Enter = có, n = thôi] " ;;
zh*)
  TITLE="安装 DhammaKey $VER"
  TEXT="DhammaKey 是越南语和巴利语输入法。\n\n安装程序将：\n• 将输入法复制到您的文件夹（不需要管理员权限）；\n• 为 IBus 放置两个小文件（需要输入一次管理员密码）；\n• 将 DhammaKey 添加到键盘输入源。\n\n输入法不记录您的按键，也不向任何地方发送数据。"
  OK_LABEL="安装"; NO_LABEL="取消"; BUSY="正在安装…"; FAIL="安装未完成："
  DONE="安装完成。\n\n切换输入方式：Ctrl+Shift+空格\n巴利语：Ctrl+Shift+P\n\n如果没有看到 DhammaKey，请打开设置 → 键盘 → 输入源 → 添加 → 越南语 → DhammaKey，然后注销并重新登录。"
  ASK="安装？[Enter = 是，n = 否] " ;;
*)
  TITLE="Install DhammaKey $VER"
  TEXT="DhammaKey is an input method for Vietnamese and Pāli.\n\nThe installer will:\n• copy the input method into your folder (no administrator rights needed);\n• add two small files for IBus (asks for the administrator password once);\n• add DhammaKey to the keyboard input sources.\n\nIt does not record your keystrokes and does not send data anywhere."
  OK_LABEL="Install"; NO_LABEL="Cancel"; BUSY="Installing…"; FAIL="Installation did not finish:"
  DONE="Installation complete.\n\nSwitch input method: Ctrl+Shift+Space\nPāli: Ctrl+Shift+P\n\nIf DhammaKey does not appear, open Settings → Keyboard → Input Sources → Add → Vietnamese → DhammaKey, then log out and log in again."
  ASK="Install? [Enter = yes, n = no] " ;;
esac
# Bộ cài từng bước (02/12/2026): cửa sổ Qt đi kèm gói (bin/dhammakey-settings --install). Máy thiếu thư viện Qt
# hoặc không có màn hình đồ hoạ thì lùi về hộp thoại zenity / kdialog / dòng lệnh như cũ.
if [ -n "${DISPLAY:-}${WAYLAND_DISPLAY:-}" ] && [ -x "$HERE/bin/dhammakey-settings" ] \
   && ! ldd "$HERE/bin/dhammakey-settings" 2>/dev/null | grep -q "not found"; then
  "$HERE/bin/dhammakey-settings" --install "$HERE" && { rm -f "$LOG"; exit 0; }
fi
if command -v zenity >/dev/null 2>&1; then
  zenity --question --title="$TITLE" --width=460 --ok-label="$OK_LABEL" --cancel-label="$NO_LABEL" --text="$TEXT" || exit 0
  ( echo "# $BUSY"; bash "$HERE/install.sh" >"$LOG" 2>&1; echo $? >"$LOG.rc"; echo 100 ) \
    | zenity --progress --pulsate --auto-close --no-cancel --title="$TITLE" --width=360 2>/dev/null
  rc="$(cat "$LOG.rc" 2>/dev/null || echo 1)"
  if [ "$rc" = 0 ]; then
    zenity --info --title="$TITLE" --width=460 --text="$DONE"
  else
    zenity --error --title="$TITLE" --width=520 --text="$FAIL\n\n$(tail -n 8 "$LOG")"
  fi
elif command -v kdialog >/dev/null 2>&1; then
  kdialog --title "$TITLE" --yesno "$(printf "$TEXT")" --yes-label "$OK_LABEL" --no-label "$NO_LABEL" || exit 0
  if bash "$HERE/install.sh" >"$LOG" 2>&1; then
    kdialog --title "$TITLE" --msgbox "$(printf "$DONE")"
  else kdialog --title "$TITLE" --error "$FAIL $(tail -n 8 "$LOG")"; fi
else
  printf "%b\n\n" "$TEXT"; read -r -p "$ASK" a; [ "$a" = n ] && exit 0
  bash "$HERE/install.sh"
fi
rm -f "$LOG" "$LOG.rc"
