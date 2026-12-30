#!/usr/bin/env python3
# SPDX-FileCopyrightText: 2026 Devamanussānaṃ
# SPDX-License-Identifier: PolyForm-Noncommercial-1.0.0
# Copyright (C) 2026 Devamanussānaṃ. See LICENSE.

"""Phạm vi dựng, số bản dựng và dùng lại bản đã dựng, theo từng bộ cài (hệ · chip).

Quy tắc (Tổng Biên tập dặn 03/12/2026, nhắc lần hai cùng ngày; docs `luat/dung-ban-tu-dong.md`):
  - Tự động: CI tự quyết bộ cài nào cần dựng, không ai chọn hệ hay chip bằng tay.
  - Không sửa gì thì không dựng, không đăng, không đánh số.
  - Dựng rồi thì dùng lại: cùng mã nguồn đi vào một bộ cài thì lấy lại bản đã dựng, không dựng lại.
  - Một chip hỏng (máy dựng hết chỗ...) không làm hỏng cả bộ gom: release-bundle gom hệ đủ chip, hệ thiếu chờ lần sau.

Số bản dựng
  - `platform/<hệ>/BUILD` là số ĐÃ PHÁT HÀNH gần nhất của hệ ấy. PR thường không sửa tệp này.
  - Mã của một hệ = thư mục riêng, bộ cài của nó, cộng phần dùng chung (core, settings, CMakeLists.txt gốc);
    không tính tệp thử, tài liệu (trừ "Có gì mới" nhúng trong Bảng điều khiển).
  - Hệ có thay đổi so với lần phát hành trước thì dựng với số mới = BUILD + 1. Hệ không đổi thì không dựng.
  - Sau khi đăng, phiên phát hành ghi số mới vào BUILD và commit đã phát hành vào `tools/release/da-phat-hanh.json`
    (release-bundle để sẵn hai thứ này trong nhánh release-bundle, thư mục `ghi-so/`).

Đơn vị dựng (UNITS): windows (x86, x64, arm64 dựng chung một máy), mac-x64, mac-arm64, linux.
  Mỗi đơn vị có MÃ BĂM = băm của mọi tệp đi vào nó (kể cả tệp thử) + số bản dựng + workflow + cờ dựng.
  Job dựng xong thì đưa lên artifact đánh dấu `dk-xong-<đơn vị>-<mã băm>`. Lần sau, đơn vị nào có cùng mã băm
  và artifact đánh dấu còn hạn (từ chính kho này, không từ fork) thì DÙNG LẠI lượt chạy ấy, không dựng lại.

  pham_vi.py check <commit-gốc> <commit-mới>
      Đẩy mã / PR: hệ nào có thay đổi giữa hai commit thì dựng thử (với số dự kiến BUILD + 1). Đổi workflow hay
      tệp này cũng dựng thử mọi hệ (để kiểm chính CI), nhưng không tính là thay đổi khi phát hành.
      Báo lỗi nếu PR tự sửa platform/<hệ>/BUILD (chỉ quy trình phát hành mới đổi số). Ngoại lệ: PR ghi số đã
      phát hành (chép từ `ghi-so/`), tức BUILD tăng đúng 1 và cùng PR ghi số ấy, kèm commit, vào da-phat-hanh.json.

  pham_vi.py release
      Chạy tay / gắn thẻ: hệ nào có thay đổi so với commit đã phát hành gần nhất thì dựng, với số BUILD + 1.

  Biến môi trường (CI đặt): TAT_CA=true ép dựng cả hệ không đổi (chỉ để thử, Sư bảo mới dùng);
  BO_QUA_BAN_SAN=true không dùng lại bản đã dựng; MAC=true cho dựng macOS (chạy tay có ô mac/bundle, hoặc thẻ);
  MAC_MODE_ICONS=ON|OFF; GITHUB_TOKEN, GITHUB_REPOSITORY, GITHUB_REPOSITORY_ID, GITHUB_API_URL để tìm bản đã dựng.

  In ra GITHUB_OUTPUT: `<hệ>=true|false`, `<hệ>_build=<số>` (hệ có bản mới), `dung_windows`, `dung_linux`
  (job dựng chạy hay không), `mac_matrix` (JSON các chip macOS phải dựng), `key_windows`, `key_linux`,
  `<đơn vị>_run` (id lượt chạy có bản dùng lại, rỗng nếu không), `dung_lai` (các cặp đơn-vị:id), `kiem_loi`.
"""
import fnmatch, hashlib, json, os, subprocess, sys, urllib.parse, urllib.request

SHARED = ["core", "settings", "CMakeLists.txt"]
PATHS = {
    "windows": ["platform/windows", "installer/windows", "data/han", "tools/han/build_han_data.py", "tools/release/make-latest.bat", "tools/release/build-all.bat"],
    "macos": ["platform/macos", "installer/macos", "data/han", "tools/han/build_han_data.py"],
    "linux": ["platform/linux", "installer/linux", "data/han", "tools/han/build_han_data.py"],
}
# Tệp của CI: đổi thì PR dựng thử mọi hệ; không tính là thay đổi của bộ cài khi phát hành; luôn vào mã băm.
CI_FILES = [".github/workflows/build.yml", "tools/release/pham_vi.py"]
TESTS = ["*/tests/*", "*_test.cpp", "*_test.c"]
IGNORE = ["*.md", "platform/*/BUILD"]
KEEP = ["settings/whatsnew*.md"]
RELEASED = "tools/release/da-phat-hanh.json"
KEY_VERSION = "dk-dung-lai-1"   # đổi chuỗi này để bỏ mọi bản dựng sẵn cũ

# Đơn vị dựng: hệ của nó và (với macOS) thông số máy dựng. Thêm chip mới: thêm một dòng ở đây.
UNITS = {
    "windows": {"os": "windows"},
    # Intel: Qt 5.15.2 (sàn macOS 10.13). Apple Silicon: Qt 6.5.3 (sàn macOS 11), vì Qt 5.15.2 dựng sẵn chỉ có x86_64.
    "mac-x64": {"os": "macos", "chip": "x64", "runner": "macos-15-intel", "qt": "5.15.2", "qtdir": "5.15.2/clang_64"},
    "mac-arm64": {"os": "macos", "chip": "arm64", "runner": "macos-15", "qt": "6.5.3", "qtdir": "6.5.3/macos"},
    "linux": {"os": "linux"},
}


def git(*a):
    return subprocess.run(["git", *a], check=True, capture_output=True, text=True).stdout


def under(path, prefixes):
    return any(path == p or path.startswith(p + "/") for p in prefixes)


def relevant(path, os_name, tests=False):
    """Tệp có đi vào bộ cài của hệ không. tests=True: tính cả tệp thử (dùng cho mã băm)."""
    if not under(path, SHARED + PATHS[os_name]):
        return False
    if any(fnmatch.fnmatch(path, k) for k in KEEP):
        return True
    if not tests and any(fnmatch.fnmatch(path, i) for i in TESTS):
        return False
    return not any(fnmatch.fnmatch(path, i) for i in IGNORE)


def build_at(rev, os_name):
    try:
        return int(git("show", f"{rev}:platform/{os_name}/BUILD").strip() or 0)
    except subprocess.CalledProcessError:
        return 0


def released_at(rev, os_name):
    """Mục của hệ trong da-phat-hanh.json tại commit rev ({} nếu chưa có)."""
    try:
        return (json.loads(git("show", f"{rev}:{RELEASED}")).get(os_name) or {})
    except (subprocess.CalledProcessError, ValueError):
        return {}


def ghi_so_hop_le(base, head, os_name, old, new):
    """PR ghi số đã phát hành: BUILD tăng đúng 1 và da-phat-hanh.json của cùng PR ghi đúng số ấy kèm commit."""
    rec = released_at(head, os_name)
    return (new == old + 1 and rec.get("build") == new and bool(rec.get("commit"))
            and rec != released_at(base, os_name))


def diff_names(base, head):
    return [f for f in git("diff", "--name-only", base, head).splitlines() if f]


def changed_files(base, head, os_name):
    return [f for f in diff_names(base, head) if relevant(f, os_name)]


def unit_key(unit, build, rev="HEAD"):
    """Mã băm của một đơn vị: mọi tệp đi vào nó (theo mã blob của git) + số bản dựng + tệp CI + cờ dựng."""
    os_name = UNITS[unit]["os"]
    h = hashlib.sha256()
    h.update(f"{KEY_VERSION}\n{unit}\n{build}\n".encode())
    if os_name == "macos":
        h.update(f"mac_mode_icons={os.environ.get('MAC_MODE_ICONS', 'OFF')}\n".encode())
    for line in git("ls-tree", "-r", rev).splitlines():
        meta, path = line.split("\t", 1)
        if relevant(path, os_name, tests=True) or path in CI_FILES:
            h.update(f"{meta.split()[2]} {path}\n".encode())
    return h.hexdigest()[:24]


def find_prebuilt(unit, key):
    """Id lượt chạy (chính kho này) đã dựng xong đơn vị với đúng mã băm, artifact còn hạn; rỗng nếu không có."""
    token, repo = os.environ.get("GITHUB_TOKEN"), os.environ.get("GITHUB_REPOSITORY")
    if not token or not repo or os.environ.get("BO_QUA_BAN_SAN") == "true":
        return ""
    api = os.environ.get("GITHUB_API_URL", "https://api.github.com")
    name = f"dk-xong-{unit}-{key}"
    url = f"{api}/repos/{repo}/actions/artifacts?per_page=100&name={urllib.parse.quote(name)}"
    req = urllib.request.Request(url, headers={"Authorization": f"Bearer {token}",
                                               "Accept": "application/vnd.github+json"})
    try:
        with urllib.request.urlopen(req, timeout=30) as r:
            arts = json.load(r).get("artifacts", [])
    except Exception as e:   # không tìm được thì dựng, không dừng
        print(f"{unit}: không tra được bản đã dựng ({e}); dựng mới", file=sys.stderr)
        return ""
    repo_id = str(os.environ.get("GITHUB_REPOSITORY_ID", ""))
    for a in sorted(arts, key=lambda a: a.get("created_at", ""), reverse=True):
        wr = a.get("workflow_run") or {}
        if a.get("expired") or str(wr.get("head_repository_id")) != repo_id or str(wr.get("repository_id")) != repo_id:
            continue
        return str(wr.get("id", ""))
    return ""


def plan(need, builds):
    """need/builds theo hệ → in GITHUB_OUTPUT cho từng hệ và từng đơn vị."""
    mac_ok = os.environ.get("MAC") == "true"
    out, mac_matrix, reuse = {}, [], []
    for os_name in PATHS:
        out[os_name] = "true" if need[os_name] else "false"
        out[f"{os_name}_build"] = str(builds[os_name])
    for unit, u in UNITS.items():
        os_name = u["os"]
        run, key = "", ""
        if need[os_name] and (os_name != "macos" or mac_ok):
            key = unit_key(unit, builds[os_name])
            run = find_prebuilt(unit, key)
            if run:
                print(f"  {unit}: DÙNG LẠI bản đã dựng ở lượt chạy {run} (mã băm {key})", file=sys.stderr)
                reuse.append(f"{unit}:{run}")
            else:
                print(f"  {unit}: DỰNG (mã băm {key})", file=sys.stderr)
                if os_name == "macos":
                    mac_matrix.append({"chip": u["chip"], "runner": u["runner"], "qt": u["qt"],
                                       "qtdir": u["qtdir"], "key": key})
        elif need[os_name]:
            print(f"  {unit}: có thay đổi, nhưng lượt này không dựng macOS (chỉ khi chạy tay có ô mac/bundle, hoặc thẻ)",
                  file=sys.stderr)
        else:
            print(f"  {unit}: BỎ QUA (không đổi)", file=sys.stderr)
        out[f"{unit.replace('-', '_')}_run"] = run
        if os_name != "macos":
            out[f"dung_{unit}"] = "true" if need[os_name] and not run else "false"
            out[f"key_{unit}"] = key
    out["mac_matrix"] = json.dumps({"include": mac_matrix}, separators=(",", ":"))
    out["dung_mac"] = "true" if mac_matrix else "false"
    out["dung_lai"] = " ".join(reuse)
    out["kiem_loi"] = "true" if any(need.values()) else "false"
    for k, v in out.items():
        print(f"{k}={v}")


def check(base, head):
    bad = 0
    names = diff_names(base, head)
    ci = [f for f in names if f in CI_FILES]
    if ci:
        print(f"Đổi tệp CI ({', '.join(ci)}): dựng thử mọi hệ để kiểm CI", file=sys.stderr)
    need, builds = {}, {}
    for os_name in PATHS:
        old, new = build_at(base, os_name), build_at(head, os_name)
        if old != new and ghi_so_hop_le(base, head, os_name, old, new):
            print(f"{os_name}: ghi số đã phát hành {old} -> {new} (khớp {RELEASED})", file=sys.stderr)
        elif old != new:
            print(f"LỖI {os_name}: PR không tự sửa platform/{os_name}/BUILD ({old} -> {new}). Số bản dựng do quy trình "
                  f"phát hành đặt, chỉ cho hệ có thay đổi. Trả lại {old}.", file=sys.stderr)
            bad += 1
        ch = [f for f in names if relevant(f, os_name)]
        print(f"{os_name}: {('có ' + str(len(ch)) + ' tệp đổi, dựng thử với số dự kiến ' + str(old + 1)) if ch else 'không đổi'}",
              file=sys.stderr)
        need[os_name] = bool(ch or ci or os.environ.get("TAT_CA") == "true")
        builds[os_name] = old + 1
    plan(need, builds)
    return 1 if bad else 0


def released_commit(os_name):
    """Commit đã phát hành gần nhất của hệ: theo da-phat-hanh.json; chưa có thì lấy commit cuối cùng sửa BUILD."""
    if os.path.exists(RELEASED):
        sha = (json.load(open(RELEASED, encoding="utf-8")).get(os_name) or {}).get("commit", "")
        if sha:
            return sha
    return git("log", "-1", "--format=%H", "--", f"platform/{os_name}/BUILD").strip()


def release():
    need, builds = {}, {}
    tat_ca = os.environ.get("TAT_CA") == "true"
    for os_name in PATHS:
        base = released_commit(os_name)
        cur = build_at("HEAD", os_name)
        ch = changed_files(base, "HEAD", os_name) if base else ["(chưa phát hành lần nào)"]
        if ch:
            print(f"{os_name}: có {len(ch)} tệp đổi từ {base[:7]}: {', '.join(ch[:8])}{' …' if len(ch) > 8 else ''}"
                  f" → bản mới số {cur + 1}", file=sys.stderr)
        elif tat_ca:
            print(f"{os_name}: không đổi từ {base[:7]}, nhưng ép dựng (tat_ca, chỉ để thử) với số {cur}", file=sys.stderr)
        else:
            print(f"{os_name}: không đổi từ {base[:7]}: KHÔNG dựng, giữ số {cur}", file=sys.stderr)
        need[os_name] = bool(ch) or tat_ca
        builds[os_name] = cur + 1 if ch else cur
    plan(need, builds)
    return 0


if __name__ == "__main__":
    if len(sys.argv) == 4 and sys.argv[1] == "check":
        sys.exit(check(sys.argv[2], sys.argv[3]))
    if len(sys.argv) == 2 and sys.argv[1] == "release":
        sys.exit(release())
    sys.exit(__doc__)
