# SPDX-FileCopyrightText: 2026 Devamanussānaṃ
# SPDX-License-Identifier: PolyForm-Noncommercial-1.0.0
# Copyright (C) 2026 Devamanussānaṃ. See LICENSE.

# make-pkg.sh - dựng DhammaKey cho macOS theo chip, đóng .dmg + .sha256.
# Chạy trên Mac:  installer/macos/make-pkg.sh x64    (Intel, macOS 10.13+)
#                 installer/macos/make-pkg.sh arm64  (Apple Silicon, macOS 11+)
# Bản dựng CHƯA ký. Người có Developer ID ký + công chứng sau (xem cuối tệp).
set -euo pipefail
CHIP="${1:?dùng: make-pkg.sh x64|arm64}"
# Tên hiển thị theo dòng chip, để nhìn tên là biết đúng bản cho máy nào (Intel hay Apple Silicon)
case "$CHIP" in x64) CHIP_LABEL="Intel" ;; arm64) CHIP_LABEL="Apple Silicon" ;; esac
ROOT="$(cd "$(dirname "$0")/../.." && pwd)"
VER="$(sed -n 's/^project(DhammaKey VERSION \([0-9.]*\).*/\1/p' "$ROOT/CMakeLists.txt")"   # cùng số phiên bản với Windows
BUILD="$(tr -d ' \n' < "$ROOT/platform/macos/BUILD")"   # số bản dựng, xem tệp BUILD
[ -n "$VER" ] || { echo "không đọc được số phiên bản từ CMakeLists.txt"; exit 1; }
case "$CHIP" in
  x64)   ARCH=x86_64; TARGET=10.13 ;;
  arm64) ARCH=arm64;  TARGET=11.0 ;;
  *) echo "chip phải là x64 hoặc arm64"; exit 1 ;;
esac
CMAKE="${CMAKE:-cmake}"
QT_DIR="${QT_DIR:-$HOME/5.15.2/clang_64}"
B="$ROOT/build-mac-$CHIP"; OUT="$ROOT/dist-mac"; mkdir -p "$OUT"
$CMAKE -S "$ROOT" -B "$B" -DCMAKE_BUILD_TYPE=Release -DDK_MAC_MODE_ICONS="${DK_MAC_MODE_ICONS:-OFF}" \
  -DCMAKE_OSX_ARCHITECTURES=$ARCH -DCMAKE_OSX_DEPLOYMENT_TARGET=$TARGET -DCMAKE_PREFIX_PATH="$QT_DIR" 
$CMAKE --build "$B" --target DhammaKeyMac -j4
$CMAKE --build "$B" --target DhammaKeySettings -j4 || echo "CẢNH BÁO: không dựng được Bảng điều khiển"
$CMAKE --build "$B" --target DhammaKeyInstaller -j4 || echo "CẢNH BÁO: không dựng được trình cài 6 trang"
APP="$B/platform/macos/DhammaKey.app"
[ -d "$APP" ] || { echo "không thấy $APP"; exit 1; }

STAGE="$B/dmg"; rm -rf "$STAGE"; mkdir -p "$STAGE"
cp -R "$APP" "$STAGE/DhammaKey.app"
cp "$ROOT/LICENSE" "$ROOT/LICENSE.vi.md" "$STAGE/" 2>/dev/null || true   # trình cài 6 trang đọc để hiện trang Điều khoản

# Bảng điều khiển (Qt 5.15): cần Qt cho macOS. Mặc định ~/5.15.2/clang_64, đổi bằng QT_DIR=...
SET_APP="$B/settings/DhammaKey Settings.app"
# Chỉ đóng gói khi đã dựng ra tệp chạy (khi liên kết lỗi, CMake vẫn để lại thư mục .app rỗng).
# Bản arm64: Qt 5.15.2 dựng sẵn chỉ có x86_64 nên Bảng điều khiển chưa dựng được, gói chỉ có bộ gõ.
if [ -x "$SET_APP/Contents/MacOS/DhammaKey Settings" ]; then
  cp -R "$SET_APP" "$STAGE/DhammaKey Settings.app"
  "$QT_DIR/bin/macdeployqt" "$STAGE/DhammaKey Settings.app" -always-overwrite
  HAVE_SETTINGS=1
else
  echo "CẢNH BÁO: chưa dựng được Bảng điều khiển (không thấy Qt ở $QT_DIR); gói này chỉ có bộ gõ."
  HAVE_SETTINGS=0
fi

# Trình cài 6 trang (nếu dựng được) — cách cài chính cho người dùng thường.
INST_APP="$B/installer/macos/DhammaKey Installer.app"
if [ -x "$INST_APP/Contents/MacOS/DhammaKey Installer" ]; then
  cp -R "$INST_APP" "$STAGE/DhammaKey Installer ($CHIP_LABEL).app"
  HAVE_INSTALLER=1
else
  echo "CẢNH BÁO: chưa dựng được trình cài 6 trang; .dmg chỉ có Cai-dat.command (dòng lệnh)."
  HAVE_INSTALLER=0
fi

# ---- Gói cài kiểu wizard (.pkg) + bộ gỡ cài ----
# Cài vào /Library/Input Methods và /Applications (hỏi mật khẩu quản trị); script postinstall bật nguồn nhập cho người dùng
# đang đăng nhập. Chưa ký (cần "Developer ID Installer" để ký .pkg).
PK="$B/pkg"; rm -rf "$PK"; mkdir -p "$PK/root/Library/Input Methods" "$PK/root/Applications" "$PK/res"
cp -R "$STAGE/DhammaKey.app" "$PK/root/Library/Input Methods/"
[ "$HAVE_SETTINGS" = 1 ] && cp -R "$STAGE/DhammaKey Settings.app" "$PK/root/Applications/"
# Không cho macOS "dời" gói: nếu không, pkgbuild đánh dấu các .app/.framework là relocatable và Installer có thể
# ghi đè bản cùng tên ở nơi khác (ví dụ khung Qt của ứng dụng khác) thay vì cài vào đúng chỗ.
pkgbuild --analyze --root "$PK/root" "$PK/components.plist" >/dev/null
python3 - "$PK/components.plist" <<'PY'
import plistlib, sys
p = sys.argv[1]
d = plistlib.load(open(p, "rb"))
for c in d:
    c["BundleIsRelocatable"] = False
    c["BundleOverwriteAction"] = "upgrade"
plistlib.dump(d, open(p, "wb"))
PY
pkgbuild --root "$PK/root" --component-plist "$PK/components.plist" --identifier org.dhammaware.dhammakey --version "$VER.$BUILD" --install-location / \
  --scripts "$ROOT/installer/macos/pkg/scripts" --ownership recommended "$PK/DhammaKey-component.pkg"
cp -R "$ROOT/installer/macos/pkg/resources/." "$PK/res/"
cp "$ROOT/LICENSE.vi.md" "$PK/res/vi.lproj/license.txt"; cp "$ROOT/LICENSE" "$PK/res/en.lproj/license.txt"; cp "$ROOT/LICENSE" "$PK/res/zh-Hans.lproj/license.txt"
MINOS=$TARGET; [ "$CHIP" = arm64 ] && HOSTARCH=arm64 || HOSTARCH=x86_64
sed -e "s/@HOSTARCH@/$HOSTARCH/; s/@MINOS@/$MINOS/; s/@VERSION@/$VER.$BUILD/" "$ROOT/installer/macos/pkg/distribution.xml.in" > "$PK/distribution.xml"
productbuild --distribution "$PK/distribution.xml" --resources "$PK/res" --package-path "$PK" "$STAGE/DhammaKey $VER ($CHIP_LABEL).pkg"

# Bộ gỡ: ứng dụng nhỏ chạy gocai.sh (hộp thoại tiếng Việt/Anh, hỏi giữ hay xoá cài đặt)
UNAME="Uninstall DhammaKey"   # tên bộ gỡ trong ổ đĩa cài (Sư dặn 02/12/2026)
UA="$STAGE/$UNAME.app"; mkdir -p "$UA/Contents/MacOS" "$UA/Contents/Resources"
cp "$ROOT/installer/macos/pkg/uninstall/gocai.sh" "$UA/Contents/Resources/gocai.sh"
# Chương trình chính (C) xin quyền quản trị bằng hộp thoại mang tên và biểu tượng ứng dụng, rồi chạy gocai.sh
clang -O2 -arch $ARCH -mmacosx-version-min=$TARGET -Wno-deprecated-declarations \
  -framework Security -o "$UA/Contents/MacOS/gocai" "$ROOT/installer/macos/pkg/uninstall/gocai-main.c"
# Biểu tượng riêng của bộ gỡ: hộp có mũi tên đi ra (phím ṃ là của DhammaKey, bánh xe Pháp là của Hub DhammaWare)
cp "$ROOT/installer/macos/pkg/uninstall/uninstall.icns" "$UA/Contents/Resources/icon.icns"
cat > "$UA/Contents/Info.plist" <<PL
<?xml version="1.0" encoding="UTF-8"?>
<!DOCTYPE plist PUBLIC "-//Apple//DTD PLIST 1.0//EN" "http://www.apple.com/DTDs/PropertyList-1.0.dtd">
<plist version="1.0"><dict>
<key>CFBundleExecutable</key><string>gocai</string>
<key>CFBundleIdentifier</key><string>org.dhammaware.dhammakey.uninstall</string>
<key>CFBundleName</key><string>$UNAME</string>
<key>CFBundleIconFile</key><string>icon</string>
<key>CFBundlePackageType</key><string>APPL</string>
<key>CFBundleShortVersionString</key><string>$VER.$BUILD</string>
<key>LSMinimumSystemVersion</key><string>$TARGET</string>
</dict></plist>
PL

cat > "$STAGE/Cai-dat.command" <<'SH'
#!/bin/bash
# Chép DhammaKey vào ~/Library/Input Methods và Bảng điều khiển vào ~/Applications, rồi nhắc đăng xuất.
set -e
HERE="$(dirname "$0")"
D="$HOME/Library/Input Methods"; mkdir -p "$D"
pkill -x DhammaKey 2>/dev/null || true
pkill -f "DhammaKey Settings" 2>/dev/null || true
# Nâng cấp: chưa từng chọn ngôn ngữ giao diện thì giữ tiếng Việt
if [ -d "$D/DhammaKey.app" ] || [ -d "/Library/Input Methods/DhammaKey.app" ]; then
  defaults read org.dhammaware.dhammakey UiLang >/dev/null 2>&1 || defaults write org.dhammaware.dhammakey UiLang -int 0
fi
rm -rf "$D/DhammaKey.app"; cp -R "$HERE/DhammaKey.app" "$D/"
xattr -dr com.apple.quarantine "$D/DhammaKey.app" 2>/dev/null || true
if [ -d "$HERE/DhammaKey Settings.app" ]; then
  mkdir -p "$HOME/Applications"
  rm -rf "$HOME/Applications/DhammaKey Settings.app"
  cp -R "$HERE/DhammaKey Settings.app" "$HOME/Applications/"
  xattr -dr com.apple.quarantine "$HOME/Applications/DhammaKey Settings.app" 2>/dev/null || true
fi
echo "Bản dựng số @BUILDNO@."
# Đăng ký và bật DhammaKey ngay (như trình cài có giao diện), để không phải đăng xuất mới thấy
REG="$HOME/Applications/DhammaKey Settings.app/Contents/MacOS/DhammaKey Settings"
if [ -x "$REG" ] && "$REG" --register-input; then
  echo "Đã cài. DhammaKey đã nằm trong Nguồn nhập: bấm biểu tượng bàn phím trên thanh menu để chọn DhammaKey."
  echo "Nếu chưa thấy, hãy đăng xuất rồi đăng nhập lại, sau đó thêm DhammaKey ở Cài đặt hệ thống → Bàn phím → Nguồn nhập."
else
  echo "Đã chép. Hãy ĐĂNG XUẤT rồi đăng nhập lại, sau đó thêm DhammaKey ở Cài đặt hệ thống → Bàn phím → Nguồn nhập."
fi
echo "Bảng điều khiển: bấm biểu tượng DhammaKey trên thanh menu → Bảng điều khiển DhammaKey…"
echo "(Cách này cài thẳng, không hỏi gì. Dùng 'DhammaKey Installer' (có ghi dòng chip) nếu muốn trình cài có giao diện.)"
SH
sed -i.bak "s/@BUILDNO@/$VER.$BUILD/" "$STAGE/Cai-dat.command" && rm -f "$STAGE/Cai-dat.command.bak"
chmod +x "$STAGE/Cai-dat.command"
DMG="$OUT/DhammaKey-$VER.$BUILD-mac-$CHIP.dmg"; rm -f "$DMG"
# hdiutil đôi khi báo "Resource busy" trên máy chạy CI (lỗi thoáng qua): thử lại tối đa 3 lần
for try in 1 2 3; do
  hdiutil create -volname "DhammaKey $VER ($CHIP_LABEL)" -srcfolder "$STAGE" -ov -format UDZO "$DMG" && break
  [ "$try" = 3 ] && { echo "LỖI: hdiutil thất bại 3 lần"; exit 1; }
  echo "hdiutil lỗi, thử lại ($try)..."; sleep 8
done
( cd "$OUT" && shasum -a 256 "$(basename "$DMG")" > "$(basename "$DMG").sha256" && cat "$(basename "$DMG").sha256" )
# Gói ký đầy đủ (mỗi chip một tệp zip): 3 ứng dụng chưa ký (bộ gõ, Bảng điều khiển, bộ gỡ) + phần dựng bộ cài .pkg
# (postinstall, màn hình, giấy phép) + script ky-va-dong-goi.sh. Người có Developer ID chạy script là ra .dmg đã ký,
# công chứng, trong có bộ cài .pkg đã ký: cài tự đăng ký bàn phím, tự mở Bảng điều khiển như bản chưa ký.
[ "$HAVE_SETTINGS" = 1 ] || { echo "LỖI: gói ký cần Bảng điều khiển"; exit 1; }
GK_NAME="DhammaKey-$VER.$BUILD-mac-$CHIP-goi-ky"; GK="$B/$GK_NAME"; rm -rf "$GK"
mkdir -p "$GK/ung-dung" "$GK/pkg/scripts" "$GK/pkg/res"
cp -R "$STAGE/DhammaKey.app" "$STAGE/DhammaKey Settings.app" "$UA" "$GK/ung-dung/"
cp "$ROOT/installer/macos/pkg/scripts/postinstall" "$GK/pkg/scripts/"
cp -R "$PK/res/." "$GK/pkg/res/"; cp "$PK/distribution.xml" "$GK/pkg/"
cp "$ROOT/installer/macos/sign/ky-va-dong-goi.sh" "$ROOT/installer/macos/sign/HUONG-DAN-KY.txt" "$GK/"
cat > "$GK/thong-tin.txt" <<TT
VER=$VER
BUILD=$BUILD
CHIP=$CHIP
CHIP_LABEL="$CHIP_LABEL"
MINOS=$MINOS
HOSTARCH=$HOSTARCH
TT
( cd "$GK" && find ung-dung pkg thong-tin.txt ky-va-dong-goi.sh -type f -print0 | sort -z | xargs -0 shasum -a 256 > ma-bam.txt )
ZIP="$OUT/$GK_NAME.zip"; rm -f "$ZIP"
( cd "$B" && /usr/bin/zip -qry "$ZIP" "$GK_NAME" )   # -y giữ liên kết mềm của khung Qt
( cd "$OUT" && shasum -a 256 "$(basename "$ZIP")" > "$(basename "$ZIP").sha256" )
echo "$VER.$BUILD" > "$OUT/BUILD.txt"
echo "Xong: $DMG (chưa ký) — BẢN DỰNG SỐ $VER.$BUILD"

# --- Ký và công chứng: xem installer/macos/sign/HUONG-DAN-KY.txt (gói *-goi-ky.zip ở trên) ---
