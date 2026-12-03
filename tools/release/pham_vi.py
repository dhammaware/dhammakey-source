#!/usr/bin/env python3
# SPDX-FileCopyrightText: 2026 Ujudhammo
# SPDX-License-Identifier: PolyForm-Noncommercial-1.0.0
# Copyright (C) 2026 Ujudhammo. See LICENSE.

"""Phạm vi dựng theo từng hệ điều hành (Tổng Biên tập dặn 03/12/2026: hệ điều hành nào không có sửa đổi thì
không dựng, để số phiên bản không tăng khi bản chất không đổi).

Quy tắc: số bản dựng platform/<hệ>/BUILD tăng KHI VÀ CHỈ KHI mã của hệ ấy đổi. Mã của một hệ là thư mục riêng
của nó, bộ cài của nó, cộng phần dùng chung (core, settings, CMakeLists.txt gốc); không tính tệp thử, tài liệu.

  pham_vi.py check <commit-gốc> <commit-mới>
      Kiểm quy tắc trên giữa hai commit, cho cả ba hệ. Sai thì báo lỗi (thoát 1):
        - có thay đổi mà BUILD chưa tăng;
        - BUILD tăng mà không có thay đổi nào của hệ ấy.
      In ra windows=true|false, macos=..., linux=... (hệ có thay đổi) để ghi vào GITHUB_OUTPUT.

  pham_vi.py release <latest.json>
      So số bản trong kho với số bản đang phát hành (latest.json của dhammaware.org). Hệ nào cùng số thì không
      có gì mới, không dựng. In ra windows=..., macos=..., linux=... (hệ cần dựng).
"""
import fnmatch, json, re, subprocess, sys

SHARED = ["core", "settings", "CMakeLists.txt"]
PATHS = {
    "windows": ["platform/windows", "installer/windows", "tools/release/make-latest.bat", "tools/release/build-all.bat"],
    "macos": ["platform/macos", "installer/macos"],
    "linux": ["platform/linux", "installer/linux"],
}
# Không làm đổi bộ cài: tệp thử, tài liệu (trừ "Có gì mới" nhúng trong Bảng điều khiển), số bản dựng của hệ khác.
IGNORE = ["*/tests/*", "*_test.cpp", "*_test.c", "*.md", "platform/*/BUILD"]
KEEP = ["settings/whatsnew*.md"]
# Mục trong latest.json ứng với từng hệ (lấy một chip làm đại diện: mọi chip của một hệ dựng cùng lúc).
LATEST_KEY = {"windows": "dhammakey", "macos": "dhammakey-mac-x64", "linux": "dhammakey-linux-x64"}


def git(*a):
    return subprocess.run(["git", *a], check=True, capture_output=True, text=True).stdout


def relevant(path, os_name):
    if not any(path == p or path.startswith(p + "/") for p in SHARED + PATHS[os_name]):
        return False
    if any(fnmatch.fnmatch(path, k) for k in KEEP):
        return True
    return not any(fnmatch.fnmatch(path, i) for i in IGNORE)


def build_at(rev, os_name):
    try:
        return int(git("show", f"{rev}:platform/{os_name}/BUILD").strip() or 0)
    except subprocess.CalledProcessError:
        return 0


def check(base, head):
    files = [f for f in git("diff", "--name-only", base, head).splitlines() if f]
    bad = 0
    for os_name in PATHS:
        changed = [f for f in files if relevant(f, os_name)]
        old, new = build_at(base, os_name), build_at(head, os_name)
        if changed and new <= old:
            print(f"LỖI {os_name}: mã đổi ({', '.join(changed[:5])}{'…' if len(changed) > 5 else ''}) "
                  f"nhưng platform/{os_name}/BUILD ({new}) chưa tăng so với {old}.", file=sys.stderr)
            bad += 1
        elif not changed and new != old:
            print(f"LỖI {os_name}: platform/{os_name}/BUILD đổi {old} -> {new} mà không có thay đổi nào của {os_name}. "
                  f"Trả lại {old}.", file=sys.stderr)
            bad += 1
        else:
            print(f"{os_name}: {'có thay đổi, BUILD ' + str(old) + ' -> ' + str(new) if changed else 'không đổi'}",
                  file=sys.stderr)
        print(f"{os_name}={'true' if changed else 'false'}")
    return 1 if bad else 0


def repo_version(os_name):
    build = git("show", f"HEAD:platform/{os_name}/BUILD").strip()
    if os_name == "linux":
        base = git("show", "HEAD:platform/linux/phien-ban.txt").strip()
    else:
        m = re.search(r"^project\(DhammaKey VERSION ([0-9.]+)", git("show", "HEAD:CMakeLists.txt"), re.M)
        base = m.group(1)
    return f"{base}.{build}"


def release(latest_path):
    latest = json.load(open(latest_path, encoding="utf-8"))
    for os_name, key in LATEST_KEY.items():
        have = (latest.get(key) or {}).get("version", "")
        want = repo_version(os_name)
        need = have != want
        print(f"{os_name}: đang phát hành {have or '(chưa có)'}, trong kho {want}: {'DỰNG' if need else 'không dựng'}",
              file=sys.stderr)
        print(f"{os_name}={'true' if need else 'false'}")
    return 0


if __name__ == "__main__":
    if len(sys.argv) == 4 and sys.argv[1] == "check":
        sys.exit(check(sys.argv[2], sys.argv[3]))
    if len(sys.argv) == 3 and sys.argv[1] == "release":
        sys.exit(release(sys.argv[2]))
    sys.exit(__doc__)
