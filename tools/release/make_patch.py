#!/usr/bin/env python3
# SPDX-FileCopyrightText: 2026 Devamanussānaṃ
# SPDX-License-Identifier: PolyForm-Noncommercial-1.0.0
# Copyright (C) 2026 Devamanussānaṃ. See LICENSE.
"""Dựng bản kê cập nhật vá CHƯA KÝ từ thư mục bộ cài (nhánh release-bundle) — doc "DhammaKey — Cập nhật vá".

Cách dùng:  python3 tools/release/make_patch.py <thư-mục-release-bundle> <thư-mục-ra> [--notes "..."] [--notes-en "..."]
Với mỗi nền tảng có thư mục patch/<nền tảng>/core/ (lõi dạng thư viện động do CI dựng), ghi vào <thư-mục-ra>:
  patch-<nền tảng>.json   bản kê chưa ký (số phiên bản và bản dựng lấy từ tên bộ cài cùng nền tảng)
  obj/<2 đầu>/<sha256>    các tệp theo mã băm (dùng chung giữa các nền tảng)
Người phát hành ký từng bản kê trên máy của mình (khoá bí mật không rời máy):
  python3 dk_patch.py sign patch-<nền tảng>.json <khoá-bí-mật>
rồi đưa lên website bằng publish_patch.py. Bản kê chưa ký không dùng được: vỏ và Bảng điều khiển đều kiểm chữ ký.
"""
import argparse, os, re, subprocess, sys, tempfile

HERE = os.path.dirname(os.path.abspath(__file__))
INSTALLER = {"win-x64": r"win-x64\.msi", "win-arm64": r"win-arm64\.msi", "mac-x64": r"mac-x64\.dmg", "mac-arm64": r"mac-arm64\.dmg"}

def installer_version(bundle, plat):
    pat = re.compile(r"^DhammaKey-(\d+\.\d+\.\d+)\.(\d+)-" + INSTALLER[plat] + "$")
    for n in sorted(os.listdir(bundle)):
        m = pat.match(n)
        if m:
            return m.group(1), int(m.group(2))
    return None

def main():
    ap = argparse.ArgumentParser(description=__doc__.split("\n")[0])
    ap.add_argument("bundle"); ap.add_argument("out")
    ap.add_argument("--notes", default=""); ap.add_argument("--notes-en", default="")
    ap.add_argument("--min-shell", default="1")
    a = ap.parse_args()
    pdir = os.path.join(a.bundle, "patch")
    if not os.path.isdir(pdir):
        sys.exit("Không có thư mục patch/ trong bộ cài (CI chưa dựng lõi vá).")
    os.makedirs(a.out, exist_ok=True)
    empty = tempfile.mkdtemp()
    done = []
    for plat in sorted(os.listdir(pdir)):
        core = os.path.join(pdir, plat, "core")
        if plat not in INSTALLER or not os.path.isdir(core) or not os.listdir(core):
            continue
        v = installer_version(a.bundle, plat)
        if not v:
            print(f"Bỏ {plat}: không thấy bộ cài cùng nền tảng để lấy số phiên bản"); continue
        subprocess.check_call([sys.executable, os.path.join(HERE, "dk_patch.py"), "build", "--platform", plat,
            "--version", v[0], "--build", str(v[1]), "--min-shell", a.min_shell, "--core", core, "--files", empty,
            "--out", a.out, "--notes", a.notes, "--notes-en", a.notes_en])
        done.append(f"{plat} {v[0]}.{v[1]}")
    if not done:
        sys.exit("Không dựng được bản kê nào.")
    print("Đã dựng (CHƯA ký):", ", ".join(done))

if __name__ == "__main__":
    main()
