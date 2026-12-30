#!/bin/bash
# SPDX-FileCopyrightText: 2026 Devamanussānaṃ
# SPDX-License-Identifier: PolyForm-Noncommercial-1.0.0
# Nhấp đúp trên macOS: mở DhammaWare Ký số trong trình duyệt.
cd "$(dirname "$0")" || exit 1
if ! command -v python3 >/dev/null 2>&1; then
  echo "Chưa có python3. Mở Terminal gõ: xcode-select --install   rồi bấm lại tệp này."; read -r -p "Bấm Enter để đóng."; exit 1
fi
if ! python3 -c "import cryptography" 2>/dev/null; then
  echo "Lần đầu: cài thư viện cryptography vào môi trường riêng (cần mạng một lần)."
  python3 -m venv "$HOME/.dhammaware-ky/venv" && "$HOME/.dhammaware-ky/venv/bin/pip" install --only-binary=:all: --upgrade pip cryptography || { read -r -p "Không cài được. Bấm Enter để đóng."; exit 1; }
  exec "$HOME/.dhammaware-ky/venv/bin/python" dw_app.py
fi
python3 dw_app.py
