#!/usr/bin/env python3
# SPDX-FileCopyrightText: 2026 Devamanussānaṃ
# SPDX-License-Identifier: PolyForm-Noncommercial-1.0.0
# Copyright (C) 2026 Devamanussānaṃ. See LICENSE.

"""Biểu tượng bộ gỡ DhammaKey (macOS): hộp có mũi tên đi ra (không dùng bánh xe Pháp).

Nguồn: installer/macos/pkg/uninstall/uninstall-icon.svg. Mỗi cỡ dựng riêng từ vector rồi ghép thành .icns.
Chạy:  python3 tools/tray/make_uninstall_icns.py installer/macos/pkg/uninstall/uninstall.icns
Cần: rsvg-convert, hoặc gói Python cairosvg.
"""
import os, shutil, struct, subprocess, sys, tempfile

ROOT = os.path.dirname(os.path.dirname(os.path.dirname(os.path.abspath(__file__))))
SVG = os.path.join(ROOT, "installer/macos/pkg/uninstall/uninstall-icon.svg")
CHUNKS = [("icp4", 16), ("icp5", 32), ("ic11", 32), ("ic12", 64), ("ic07", 128),
          ("ic13", 256), ("ic08", 256), ("ic14", 512), ("ic09", 512), ("ic10", 1024)]


def render(px, out):
    if shutil.which("rsvg-convert"):
        subprocess.check_call(["rsvg-convert", "-w", str(px), "-h", str(px), SVG, "-o", out])
    else:
        import cairosvg
        cairosvg.svg2png(url=SVG, write_to=out, output_width=px, output_height=px)


def main():
    out = sys.argv[1] if len(sys.argv) > 1 else "uninstall.icns"
    with tempfile.TemporaryDirectory() as tmp:
        body = b""
        for code, px in CHUNKS:
            png = os.path.join(tmp, f"{px}.png")
            if not os.path.exists(png):
                render(px, png)
            data = open(png, "rb").read()
            body += code.encode() + struct.pack(">I", len(data) + 8) + data
        open(out, "wb").write(b"icns" + struct.pack(">I", len(body) + 8) + body)
    print("đã ghi", out)


if __name__ == "__main__":
    main()
