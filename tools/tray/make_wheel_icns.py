#!/usr/bin/env python3
# SPDX-FileCopyrightText: 2026 Devamanussānaṃ
# SPDX-License-Identifier: PolyForm-Noncommercial-1.0.0
# Copyright (C) 2026 Devamanussānaṃ. See LICENSE.

"""Biểu tượng nguồn nhập macOS: bánh xe Pháp tám nan.

Hình theo svg/dhammaware-wheel-small.svg (khung 100), giống wheelPixmap() trong settings/main.cpp:
vành r 38 nét 9, nan từ r 9 đến r 36 nét 6.5, lệch 22.5°, trục r 8.
Ảnh template (đen + kênh alpha): macOS tự tô màu theo thanh menu sáng/tối.
Mỗi cỡ dựng riêng từ vector bằng rsvg-convert (giữ sắc nét), rồi ghép thành .icns.

Chạy:  python3 tools/tray/make_wheel_icns.py platform/macos/Resources/wheel.icns "#D97757"
Cần: rsvg-convert.
"""
import math, os, struct, subprocess, sys, tempfile


def wheel_svg(color="#000000"):
    spokes = []
    for i in range(8):
        a = math.radians(22.5 + i * 45)
        spokes.append(f'<line x1="{math.cos(a)*9:.3f}" y1="{math.sin(a)*9:.3f}" '
                      f'x2="{math.cos(a)*36:.3f}" y2="{math.sin(a)*36:.3f}"/>')
    return ('<svg xmlns="http://www.w3.org/2000/svg" viewBox="0 0 100 100">'
            '<g transform="translate(50 50)">'
            f'<circle r="38" fill="none" stroke="{color}" stroke-width="9"/>'
            f'<g stroke="{color}" stroke-width="6.5" stroke-linecap="round">{"".join(spokes)}</g>'
            f'<circle r="8" fill="{color}"/>'
            '</g></svg>')


# (mã khối icns, cỡ điểm ảnh)
CHUNKS = [("icp4", 16), ("icp5", 32), ("ic11", 32), ("ic12", 64), ("ic07", 128),
          ("ic13", 256), ("ic08", 256), ("ic14", 512), ("ic09", 512)]


def main():
    # Tham số 2 (tuỳ chọn): màu. Bản dựng 26: cam DhammaWare #D97757 khi bộ gõ đang chọn,
    # không còn ảnh template (Info.plist TISIconIsTemplate = false).
    out = sys.argv[1] if len(sys.argv) > 1 else "wheel.icns"
    color = sys.argv[2] if len(sys.argv) > 2 else "#000000"
    with tempfile.TemporaryDirectory() as tmp:
        svg = os.path.join(tmp, "wheel.svg")
        open(svg, "w").write(wheel_svg(color))
        body = b""
        for code, px in CHUNKS:
            png = os.path.join(tmp, f"{px}.png")
            if not os.path.exists(png):
                subprocess.check_call(["rsvg-convert", "-w", str(px), "-h", str(px), svg, "-o", png])
            data = open(png, "rb").read()
            body += code.encode() + struct.pack(">I", len(data) + 8) + data
        open(out, "wb").write(b"icns" + struct.pack(">I", len(body) + 8) + body)
    print("đã ghi", out)


if __name__ == "__main__":
    main()
