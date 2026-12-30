#!/bin/bash
# SPDX-FileCopyrightText: 2026 Devamanussānaṃ
# SPDX-License-Identifier: PolyForm-Noncommercial-1.0.0
# Copyright (C) 2026 Devamanussānaṃ. See LICENSE.
# Gỡ cài đặt DhammaKey (macOS). Chạy từ "Uninstall DhammaKey.app" trong ổ đĩa cài.
lang=$(defaults read -g AppleLanguages 2>/dev/null | grep -o -m1 '"\?[a-z][a-z]' | tr -d '"' | head -1)
if [ "$lang" = vi ]; then
  T="Gỡ cài đặt DhammaKey"; Q="Gỡ DhammaKey khỏi máy này?\n\nSẽ xoá bộ gõ, Bảng điều khiển và các bản cập nhật vá. Cài đặt của bạn (kiểu gõ, tuỳ chọn) có thể giữ lại."
  PROMPT="DhammaKey cần quyền quản trị để gỡ bộ gõ khỏi máy."; B1="Gỡ và giữ cài đặt"; B2="Gỡ hết"; B0="Huỷ"
  DONE="Đã gỡ DhammaKey. Hãy đăng xuất rồi đăng nhập lại để hoàn tất."; ERR="Không gỡ được. Hãy thử lại và nhập mật khẩu quản trị."
elif [ "$lang" = zh ]; then
  T="卸载 DhammaKey"; Q="要从这台 Mac 上卸载 DhammaKey 吗？\n\n将删除输入法、控制面板和补丁更新。您的设置（输入方式、选项）可以保留。"
  PROMPT="DhammaKey 需要管理员权限才能从这台电脑上移除输入法。"; B1="卸载并保留设置"; B2="全部删除"; B0="取消"
  DONE="DhammaKey 已卸载。请注销后重新登录以完成。"; ERR="未能卸载。请重试并输入管理员密码。"
else
  T="Uninstall DhammaKey"; Q="Remove DhammaKey from this Mac?\n\nThis deletes the input method, the Control Panel and patch updates. Your settings (typing method, options) can be kept."
  PROMPT="DhammaKey needs your administrator password to remove the input method from this Mac."; B1="Remove, keep settings"; B2="Remove everything"; B0="Cancel"
  DONE="DhammaKey was removed. Please log out and back in to finish."; ERR="Could not remove it. Please try again and enter the administrator password."
fi
R=$(osascript -e "button returned of (display dialog \"$Q\" with title \"$T\" buttons {\"$B0\", \"$B1\", \"$B2\"} default button \"$B1\" with icon caution)" 2>/dev/null)
[ -z "$R" ] || [ "$R" = "$B0" ] && exit 0
CU=$(stat -f%Su /dev/console); HOMEDIR=$(dscl . -read "/Users/$CU" NFSHomeDirectory | awk '{print $2}')
pkill -x DhammaKey 2>/dev/null; pkill -f "DhammaKey Settings" 2>/dev/null   # gồm cả Hub DhammaWare (DhammaKey Settings --hub)
# Hub DhammaWare: bỏ dòng tự chạy khi đăng nhập
launchctl bootout "gui/$(id -u)/org.dhammaware.hub" 2>/dev/null; rm -f "$HOME/Library/LaunchAgents/org.dhammaware.hub.plist"
# Phần của người dùng (không cần quyền quản trị): bản cài riêng cũ, dữ liệu vá
rm -rf "$HOME/Library/Input Methods/DhammaKey.app" "$HOME/Applications/DhammaKey Settings.app" "$HOME/Library/Application Support/DhammaKey"
if [ "$R" = "$B2" ]; then
  defaults delete org.dhammaware.dhammakey 2>/dev/null
  rm -f "$HOME/Library/Preferences/org.dhammaware.dhammakey.plist"
fi
# Phần của hệ thống (cần mật khẩu quản trị)
SYS='rm -rf "/Library/Input Methods/DhammaKey.app" "/Applications/DhammaKey Settings.app"; pkgutil --forget org.dhammaware.dhammakey >/dev/null 2>&1; exit 0'
"$GOCAI_BIN" --admin "$PROMPT" "$SYS"; rc=$?
if [ $rc -eq 3 ]; then   # hệ thống không cho dùng hộp thoại riêng: dùng cách dự phòng
  osascript -e "do shell script \"$(printf '%s' "$SYS" | sed 's/\\/\\\\/g; s/"/\\"/g')\" with administrator privileges" >/dev/null 2>&1; rc=$?
fi
if [ $rc -ne 0 ]; then
  [ $rc -eq 2 ] && exit 0   # người dùng huỷ hộp thoại mật khẩu
  osascript -e "display dialog \"$ERR\" with title \"$T\" buttons {\"OK\"} with icon stop" >/dev/null 2>&1; exit 1
fi
osascript -e "display dialog \"$DONE\" with title \"$T\" buttons {\"OK\"} default button \"OK\"" >/dev/null 2>&1
