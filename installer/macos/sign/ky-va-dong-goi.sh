#!/bin/bash
# SPDX-FileCopyrightText: 2026 Devamanussānaṃ
# SPDX-License-Identifier: PolyForm-Noncommercial-1.0.0
# Copyright (C) 2026 Devamanussānaṃ. See LICENSE.
#
# ky-va-dong-goi.sh - ký, đóng bộ cài .pkg, công chứng và đóng ổ đĩa .dmg cho DhammaKey (macOS).
# Chạy trên máy Mac có chứng thư "Developer ID Application" VÀ "Developer ID Installer".
#   bash ky-va-dong-goi.sh
# Kết quả nằm trong thư mục tra-ve/: một tệp .dmg đã ký và công chứng (bên trong: bộ cài .pkg đã ký,
# bộ gỡ "Uninstall DhammaKey.app" đã ký), tệp .sha256, nhat-ky.txt, bien-nhan.txt.
# Script KHÔNG gửi khoá đi đâu; chỉ dùng khoá có sẵn trong Keychain của máy này.
set -uo pipefail
HERE="$(cd "$(dirname "$0")" && pwd)"; cd "$HERE"
OUT="$HERE/tra-ve"; W="$HERE/lam-viec"
rm -rf "$OUT" "$W"; mkdir -p "$OUT" "$W"
LOG="$OUT/nhat-ky.txt"; : > "$LOG"
exec > >(tee -a "$LOG") 2>&1
NOTARY_PROFILE="${NOTARY_PROFILE:-dhammakey-notary}"
dung() { echo; echo "DỪNG: $*"; echo "Gửi tệp tra-ve/nhat-ky.txt cho người gửi gói. Không sửa tệp, không chạy lại nhiều lần."; exit 1; }
ok() { echo "OK $1: $2"; }
date; echo "Thư mục: $HERE"

# ---- 1. Thông tin gói ----
[ -f thong-tin.txt ] || dung "thiếu thong-tin.txt (giải nén đủ gói chưa?)"
. ./thong-tin.txt   # VER BUILD CHIP CHIP_LABEL MINOS HOSTARCH
for v in VER BUILD CHIP CHIP_LABEL MINOS HOSTARCH; do [ -n "${!v:-}" ] || dung "thong-tin.txt thiếu $v"; done
NAME="DhammaKey-$VER.$BUILD-mac-$CHIP"
ok 1/8 "gói $NAME ($CHIP_LABEL, macOS $MINOS trở lên)"

# ---- 2. Kiểm tệp đầu vào không bị đổi ----
for t in codesign pkgbuild productbuild hdiutil xcrun shasum; do command -v $t >/dev/null || dung "thiếu công cụ $t (chạy: xcode-select --install)"; done
xcrun --find notarytool >/dev/null 2>&1 || dung "thiếu notarytool (cần Xcode 13 hoặc Command Line Tools mới)"
[ -f ma-bam.txt ] || dung "thiếu ma-bam.txt"
shasum -a 256 -c ma-bam.txt > "$W/kiem-ma-bam.txt" 2>&1 || { cat "$W/kiem-ma-bam.txt" | grep -v ': OK$'; dung "tệp trong gói khác mã băm (bị đổi hoặc thiếu)"; }
ok 2/8 "$(wc -l < ma-bam.txt | tr -d ' ') tệp khớp mã băm"

# ---- 3. Chứng thư và hồ sơ công chứng ----
pick() { security find-identity -v -p "$1" | grep "\"$2" | head -1 | sed 's/.*"\(.*\)"/\1/'; }
APP_ID="${APP_ID:-$(pick codesigning 'Developer ID Application')}"
INST_ID="${INST_ID:-$(pick basic 'Developer ID Installer')}"
[ -n "$APP_ID" ] || dung "không thấy chứng thư 'Developer ID Application' trong Keychain"
[ -n "$INST_ID" ] || dung "không thấy chứng thư 'Developer ID Installer' trong Keychain. Tạo ở developer.apple.com → Certificates → + → Developer ID Installer (chỉ chủ tài khoản tạo được), tải về và bấm đôi để cài."
xcrun notarytool history --keychain-profile "$NOTARY_PROFILE" >/dev/null 2>&1 \
  || dung "chưa có hồ sơ công chứng '$NOTARY_PROFILE'. Chạy: xcrun notarytool store-credentials $NOTARY_PROFILE"
ok 3/8 "ký ứng dụng: $APP_ID | ký bộ cài: $INST_ID | công chứng: $NOTARY_PROFILE"

# ---- 4. Ký ba ứng dụng (từ trong ra ngoài, hardened runtime, dấu thời gian) ----
cp -R ung-dung "$W/ung-dung"; cp -R pkg "$W/pkg"
xattr -cr "$W/ung-dung"
sign() { codesign --force --timestamp --options runtime -s "$APP_ID" "$1" || dung "ký không được: $1"; }
for app in "$W/ung-dung/"*.app; do
  # tệp nhị phân rời (dylib, plugin Qt) trước, rồi khung (.framework), rồi chính ứng dụng
  while IFS= read -r -d '' f; do sign "$f"; done < <(find "$app/Contents" -type f \( -name '*.dylib' -o -name '*.so' \) -print0)
  while IFS= read -r -d '' f; do sign "$f"; done < <(find "$app/Contents" -type d -name '*.framework' -prune -print0)
  sign "$app"
  codesign --verify --deep --strict "$app" || dung "chữ ký không hợp lệ: $(basename "$app")"
done
IM="$W/ung-dung/DhammaKey.app"; SET="$W/ung-dung/DhammaKey Settings.app"; UNI="$W/ung-dung/Uninstall DhammaKey.app"
for a in "$IM" "$SET" "$UNI"; do [ -d "$a" ] || dung "thiếu $(basename "$a")"; done
ok 4/8 "đã ký DhammaKey.app, DhammaKey Settings.app, $(basename "$UNI")"

# ---- 5. Đóng bộ cài .pkg từ ứng dụng đã ký, ký bằng Developer ID Installer ----
R="$W/root"; mkdir -p "$R/Library/Input Methods" "$R/Applications"
cp -R "$IM" "$R/Library/Input Methods/"; cp -R "$SET" "$R/Applications/"
pkgbuild --analyze --root "$R" "$W/components.plist" >/dev/null || dung "pkgbuild --analyze"
PB=/usr/libexec/PlistBuddy; i=0
while $PB -c "Print :$i" "$W/components.plist" >/dev/null 2>&1; do
  $PB -c "Set :$i:BundleIsRelocatable false" "$W/components.plist"
  $PB -c "Delete :$i:BundleOverwriteAction" "$W/components.plist" 2>/dev/null
  $PB -c "Add :$i:BundleOverwriteAction string upgrade" "$W/components.plist"
  i=$((i+1))
done
chmod +x "$W/pkg/scripts/postinstall"
pkgbuild --root "$R" --component-plist "$W/components.plist" --identifier org.dhammaware.dhammakey \
  --version "$VER.$BUILD" --install-location / --scripts "$W/pkg/scripts" --ownership recommended \
  "$W/DhammaKey-component.pkg" || dung "pkgbuild"
PKG="$W/DhammaKey $VER ($CHIP_LABEL).pkg"
productbuild --distribution "$W/pkg/distribution.xml" --resources "$W/pkg/res" --package-path "$W" \
  --sign "$INST_ID" --timestamp "$PKG" || dung "productbuild --sign"
pkgutil --check-signature "$PKG" | head -3
ok 5/8 "bộ cài $(basename "$PKG") đã ký"

# ---- 6. Công chứng bộ cài, gắn vé ----
notarize() {
  local f="$1" res id st
  echo "Gửi Apple công chứng: $(basename "$f") (thường 2–15 phút)..."
  res=$(xcrun notarytool submit "$f" --keychain-profile "$NOTARY_PROFILE" --wait 2>&1); echo "$res"
  id=$(echo "$res" | awk '/^ *id:/{print $2; exit}'); st=$(echo "$res" | awk '/^ *status:/{s=$2} END{print s}')
  echo "$(basename "$f") | id $id | $st" >> "$OUT/bien-nhan.txt"
  if [ "$st" != "Accepted" ]; then
    [ -n "$id" ] && xcrun notarytool log "$id" --keychain-profile "$NOTARY_PROFILE" 2>&1 | tee -a "$LOG" >/dev/null
    dung "Apple không chấp nhận $(basename "$f") (trạng thái: ${st:-không rõ})"
  fi
  xcrun stapler staple "$f" || dung "không gắn được vé công chứng vào $(basename "$f")"
}
notarize "$PKG"
spctl --assess --type install -vv "$PKG" 2>&1 || dung "Gatekeeper chưa chấp nhận bộ cài"
ok 6/8 "bộ cài đã công chứng và gắn vé"

# ---- 7. Ổ đĩa .dmg: bộ cài + bộ gỡ; ký, công chứng, gắn vé ----
D="$W/dmg"; mkdir -p "$D"; cp -R "$PKG" "$UNI" "$D/"
DMG="$OUT/$NAME.dmg"
for try in 1 2 3; do
  hdiutil create -volname "DhammaKey $VER ($CHIP_LABEL)" -srcfolder "$D" -ov -format UDZO "$DMG" && break
  [ "$try" = 3 ] && dung "hdiutil thất bại 3 lần"; sleep 5
done
codesign --force --timestamp -s "$APP_ID" "$DMG" || dung "ký .dmg"
notarize "$DMG"
spctl --assess --type open --context context:primary-signature -vv "$DMG" 2>&1 || dung "Gatekeeper chưa chấp nhận .dmg"
ok 7/8 "$(basename "$DMG") đã ký, công chứng và gắn vé"

# ---- 8. Mã băm sau ký ----
( cd "$OUT" && shasum -a 256 "$NAME.dmg" > "$NAME.dmg.sha256" && cat "$NAME.dmg.sha256" )
( cd "$OUT" && shasum -a 256 "$NAME.dmg" > ma-bam-sau-ky.txt )
rm -rf "$W"
ok 8/8 "xong. Gửi cả thư mục tra-ve cho người gửi gói."
