#!/bin/bash
# SPDX-FileCopyrightText: 2026 Devamanussānaṃ
# SPDX-License-Identifier: PolyForm-Noncommercial-1.0.0
# Nhấp đúp trên macOS: mở app ký số trong trình duyệt. Việc ký thật chạy trong Terminal.
cd "$(dirname "$0")" || exit 1
if ! command -v python3 >/dev/null 2>&1; then
  echo "Chưa có python3. Mở Terminal gõ: xcode-select --install   rồi bấm lại tệp này."; read -r -p "Bấm Enter để đóng."; exit 1
fi
if ! command -v osslsigncode >/dev/null 2>&1; then
  echo "Máy chưa có osslsigncode (cần để ký tệp Windows trên Mac)."
  if command -v brew >/dev/null 2>&1; then
    read -r -p "Cài ngay bằng Homebrew? (gõ y rồi Enter): " a
    [ "$a" = "y" ] && brew install osslsigncode
  else
    echo "Cài Homebrew từ https://brew.sh rồi gõ: brew install osslsigncode"
  fi
fi
python3 signer_app.py
