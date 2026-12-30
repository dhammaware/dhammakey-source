#!/usr/bin/env python3
# SPDX-FileCopyrightText: 2026 Devamanussānaṃ
# SPDX-License-Identifier: PolyForm-Noncommercial-1.0.0
# Copyright (C) 2026 Devamanussānaṃ. See LICENSE.

"""Tray icon Windows: bánh xe Pháp tám nan.

Ba trạng thái x hai màu thanh tác vụ:
  wheel-normal-*.ico    đang gõ (Việt hoặc Pāli): cam DhammaWare #D97757
  wheel-off-*.ico       tắt, hoặc đang ở ô mật khẩu: xám
  wheel-conflict-*.ico  có bộ gõ khác chạy cùng: đỏ
  -light = thanh tác vụ sáng, -dark = thanh tác vụ tối
Mỗi .ico có 16/20/24/32/40/48 px, mỗi cỡ dựng riêng từ vector (rsvg-convert), ghép bằng ImageMagick.

Chạy:  python3 tools/tray/make_wheel_ico.py platform/windows/res/tray
"""
import os, subprocess, sys, tempfile
sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
from make_wheel_icns import wheel_svg

COLORS = {
    ("normal", "light"): "#D97757", ("normal", "dark"): "#D97757",
    ("off", "light"): "#8A8A8A",    ("off", "dark"): "#A0A0A0",
    ("conflict", "light"): "#B3261E", ("conflict", "dark"): "#F2685E",
}
SIZES = [16, 20, 24, 32, 40, 48]

def main():
    out = sys.argv[1] if len(sys.argv) > 1 else "."
    os.makedirs(out, exist_ok=True)
    with tempfile.TemporaryDirectory() as tmp:
        for (state, bg), color in COLORS.items():
            svg = os.path.join(tmp, f"{state}-{bg}.svg")
            open(svg, "w").write(wheel_svg(color))
            pngs = []
            for px in SIZES:
                png = os.path.join(tmp, f"{state}-{bg}-{px}.png")
                subprocess.check_call(["rsvg-convert", "-w", str(px), "-h", str(px), svg, "-o", png])
                pngs.append(png)
            ico = os.path.join(out, f"wheel-{state}-{bg}.ico")
            subprocess.check_call(["convert", *pngs, ico])
            print("đã ghi", ico)

if __name__ == "__main__":
    main()
