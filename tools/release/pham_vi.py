#!/usr/bin/env python3
# SPDX-FileCopyrightText: 2026 Ujudhammo
# SPDX-License-Identifier: PolyForm-Noncommercial-1.0.0
# Copyright (C) 2026 Ujudhammo. See LICENSE.

"""Phạm vi dựng và số bản dựng theo từng hệ điều hành (Tổng Biên tập dặn 03/12/2026: hệ nào không có sửa đổi
thì không dựng, không đưa lên, không đánh số; số do quy trình tự đặt, không ai phải đặt tay).

Quy tắc
  - `platform/<hệ>/BUILD` là số bản dựng ĐÃ PHÁT HÀNH gần nhất của hệ ấy. PR thường không sửa tệp này.
  - Mã của một hệ = thư mục riêng của nó, bộ cài của nó, cộng phần dùng chung (core, settings, CMakeLists.txt
    gốc); không tính tệp thử, tài liệu (trừ "Có gì mới" nhúng trong Bảng điều khiển).
  - Hệ có thay đổi so với lần phát hành trước thì dựng với số mới = BUILD + 1. Hệ không đổi thì không dựng.
  - Sau khi đăng, phiên phát hành ghi số mới vào BUILD và commit đã phát hành vào `tools/release/da-phat-hanh.json`
    (release-bundle để sẵn hai thứ này trong nhánh release-bundle, thư mục `ghi-so/`).

  pham_vi.py check <commit-gốc> <commit-mới>
      Đẩy mã / PR: hệ nào có thay đổi giữa hai commit thì dựng thử (với số dự kiến BUILD + 1).
      Báo lỗi nếu PR tự sửa platform/<hệ>/BUILD (chỉ quy trình phát hành mới đổi số).

  pham_vi.py release
      Chạy tay / gắn thẻ: hệ nào có thay đổi so với commit đã phát hành gần nhất thì dựng, với số BUILD + 1.
      Biến CHI_HE (vd "windows") giới hạn các hệ được xét; hệ ngoài danh sách không dựng, giữ số.

  Cả hai in ra từng dòng `<hệ>=true|false` và `<hệ>_build=<số>` để ghi vào GITHUB_OUTPUT.
"""
import fnmatch, json, os, subprocess, sys

SHARED = ["core", "settings", "CMakeLists.txt"]
PATHS = {
    "windows": ["platform/windows", "installer/windows", "tools/release/make-latest.bat", "tools/release/build-all.bat"],
    "macos": ["platform/macos", "installer/macos"],
    "linux": ["platform/linux", "installer/linux"],
}
IGNORE = ["*/tests/*", "*_test.cpp", "*_test.c", "*.md", "platform/*/BUILD"]
KEEP = ["settings/whatsnew*.md"]
RELEASED = "tools/release/da-phat-hanh.json"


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


def changed_files(base, head, os_name):
    return [f for f in git("diff", "--name-only", base, head).splitlines() if f and relevant(f, os_name)]


def emit(os_name, need, build):
    print(f"{os_name}={'true' if need else 'false'}")
    print(f"{os_name}_build={build}")


def check(base, head):
    bad = 0
    for os_name in PATHS:
        old, new = build_at(base, os_name), build_at(head, os_name)
        if old != new:
            print(f"LỖI {os_name}: PR không tự sửa platform/{os_name}/BUILD ({old} -> {new}). Số bản dựng do quy trình "
                  f"phát hành đặt, chỉ cho hệ có thay đổi. Trả lại {old}.", file=sys.stderr)
            bad += 1
        ch = changed_files(base, head, os_name)
        print(f"{os_name}: {'có thay đổi, dựng thử với số dự kiến ' + str(old + 1) if ch else 'không đổi, không dựng'}",
              file=sys.stderr)
        emit(os_name, bool(ch), old + 1)
    return 1 if bad else 0


def released_commit(os_name):
    """Commit đã phát hành gần nhất của hệ: theo da-phat-hanh.json; chưa có thì lấy commit cuối cùng sửa BUILD."""
    if os.path.exists(RELEASED):
        sha = (json.load(open(RELEASED, encoding="utf-8")).get(os_name) or {}).get("commit", "")
        if sha:
            return sha
    return git("log", "-1", "--format=%H", "--", f"platform/{os_name}/BUILD").strip()


def release():
    # CHI_HE (chạy tay, ô "chi_he"): chỉ xét các hệ ghi trong đó, ví dụ "windows" khi chỉ đăng Windows
    # hoặc khi máy dựng của hệ khác đang kẹt. Hệ ngoài danh sách: không dựng, giữ số.
    only = {x.strip().lower() for x in os.environ.get("CHI_HE", "").split(",") if x.strip()}
    bad = only - set(PATHS)
    if bad:
        print(f"LỖI: chi_he có hệ lạ: {', '.join(sorted(bad))} (chỉ nhận {', '.join(PATHS)})", file=sys.stderr)
        return 1
    for os_name in PATHS:
        base = released_commit(os_name)
        cur = build_at("HEAD", os_name)
        if only and os_name not in only:
            print(f"{os_name}: ngoài chi_he: KHÔNG dựng, giữ số {cur}", file=sys.stderr)
            emit(os_name, False, cur)
            continue
        ch = changed_files(base, "HEAD", os_name) if base else ["(chưa phát hành lần nào)"]
        if ch:
            print(f"{os_name}: có {len(ch)} tệp đổi từ {base[:7]}: DỰNG, số {cur + 1}", file=sys.stderr)
        else:
            print(f"{os_name}: không đổi từ {base[:7]}: KHÔNG dựng, giữ số {cur}", file=sys.stderr)
        emit(os_name, bool(ch), cur + 1 if ch else cur)
    return 0


if __name__ == "__main__":
    if len(sys.argv) == 4 and sys.argv[1] == "check":
        sys.exit(check(sys.argv[2], sys.argv[3]))
    if len(sys.argv) == 2 and sys.argv[1] == "release":
        sys.exit(release())
    sys.exit(__doc__)
