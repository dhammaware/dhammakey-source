#!/usr/bin/env bash
# SPDX-FileCopyrightText: 2026 Devamanussānaṃ
# SPDX-License-Identifier: PolyForm-Noncommercial-1.0.0
# Copyright (C) 2026 Devamanussānaṃ. See LICENSE.
#
# Tải artifact của các bộ cài DÙNG LẠI từ lượt chạy trước (job pham-vi đã kiểm cùng mã băm, cùng kho).
#   tai_ban_san.sh <thư mục> <đơn-vị:id-lượt-chạy>...
# Mỗi artifact giải vào <thư mục>/<tên artifact>/, giống actions/download-artifact không gộp.
# Cần GH_TOKEN (quyền actions: read) và GITHUB_REPOSITORY.
set -euo pipefail
dir=$1; shift
mkdir -p "$dir"
for p in "$@"; do
  unit=${p%%:*}; run=${p#*:}
  case $unit in
    windows)   pats=('DhammaKey-*-win-*-chua-ky' 'patch-win-x64' 'windows-arm-test') ;;
    mac-x64)   pats=('DhammaKey-*-mac-x64-chua-ky' 'patch-mac-x64') ;;
    mac-arm64) pats=('DhammaKey-*-mac-arm64-chua-ky' 'patch-mac-arm64') ;;
    linux)     pats=('DhammaKey-linux-*-chua-ky') ;;
    *) echo "Đơn vị lạ: $unit" >&2; exit 1 ;;
  esac
  args=(); for x in "${pats[@]}"; do args+=(-p "$x"); done
  echo "Tải $unit từ lượt chạy $run"
  gh run download "$run" -R "$GITHUB_REPOSITORY" -D "$dir" "${args[@]}"
done
