#!/usr/bin/env python3
# SPDX-FileCopyrightText: 2026 Devamanussānaṃ
# SPDX-License-Identifier: PolyForm-Noncommercial-1.0.0
# Copyright (C) 2026 Devamanussānaṃ. See LICENSE.

"""Đưa bộ cài DhammaKey lên website trong MỘT bước, để nút tải trên web và kênh cập nhật luôn khớp nhau
(Nguyên tắc: mọi thay đổi có tác dụng khi người dùng bấm kiểm tra cập nhật trên mọi nền tảng;
liên kết tải trên web cũng phải đồng bộ).

Đọc các bộ cài (kèm tệp .sha256 do CI sinh) trong một thư mục, nhận ra nền tảng và chip theo tên tệp:
  DhammaKey-<x.y.z.B>-win-x64.msi     -> mục "dhammakey" (và dạng phẳng ở gốc, cho bản 0.3.18)
  DhammaKey-<x.y.z.B>-win-arm64.msi   -> mục "dhammakey-win-arm64"
  DhammaKey-<x.y.z.B>-mac-x64.dmg     -> mục "dhammakey-mac-x64"
  DhammaKey-<x.y.z.B>-mac-arm64.dmg   -> mục "dhammakey-mac-arm64"
  DhammaKey-<x.y.z.B>-linux-x64.tar.gz -> mục "dhammakey-linux-x64" (từ 03/12/2026 có số bản dựng; gói cũ 0.4.0 ba phần; arm64 tương tự)
Cũng chép tools/release/install-mac.sh vào gốc website thành install-mac.sh (lệnh cài một dòng cho macOS).
Rồi trong kho website:
  1. chép tệp vào download/dhammakey/<phiên bản>/<tên tệp> (tệp đã có thì phải trùng mã băm, không ghi đè);
  2. ghi các mục tương ứng vào update/latest.json, GIỮ mục của ứng dụng khác;
  3. ghi cùng số liệu vào config.js: khối "dhammakey" (Windows x64, trang Tải về hiện có) và khối
     "dhammakeyBuilds" (mọi nền tảng, mỗi khoá như trong latest.json).
Không commit, không đẩy: người duyệt xem bản xem trước rồi mới đưa lên nhánh main (quy trình website).

Cách dùng:
  python3 tools/release/publish_website.py <thư-mục-bộ-cài> <kho-website> [--notes "ghi chú"] [--date YYYY-MM-DD]
  python3 tools/release/publish_website.py <thư-mục-bộ-cài> <kho-website> --signed <thư-mục-tra-ve>
      Bộ cài Windows lấy từ tra-ve đã ký (ky_dhammakey.py); mã băm đăng là mã sau ký trong ma-bam-sau-ky.txt.
      Chưa ký hoặc khác mã băm thì dừng, không đăng. Nền tảng khác vẫn lấy từ thư mục bộ cài.
Chỉ đưa những nền tảng có tệp trong thư mục; nền tảng khác giữ nguyên.
"""
import argparse, datetime, hashlib, json, os, re, shutil, sys

PATTERN = re.compile(r"^DhammaKey-(\d+\.\d+\.\d+(?:\.\d+)?)-(win|mac|linux)-(x64|arm64)\.(msi|dmg|tar\.gz)$")
KEYS = {("win", "x64"): "dhammakey", ("win", "arm64"): "dhammakey-win-arm64",
        ("mac", "x64"): "dhammakey-mac-x64", ("mac", "arm64"): "dhammakey-mac-arm64",
        ("linux", "x64"): "dhammakey-linux-x64", ("linux", "arm64"): "dhammakey-linux-arm64"}
EXT = {"win": "msi", "mac": "dmg", "linux": "tar.gz"}
MAX_BYTES = 25 * 1024 * 1024   # giới hạn mỗi tệp của Cloudflare Pages
BASE = "https://dhammaware.org/download/dhammakey/"


def sha256(path):
    h = hashlib.sha256()
    with open(path, "rb") as f:
        for b in iter(lambda: f.read(1 << 20), b""):
            h.update(b)
    return h.hexdigest()


def size_vi(n):
    return f"{n / 1e6:.1f} MB".replace(".", ",")


def read_signed_digests(path):
    """Đọc ma-bam-sau-ky.txt (dạng "mã  tên-tệp", do ky_dhammakey.py ghi trong thư mục tra-ve)."""
    out = {}
    for line in open(path, encoding="utf-8"):
        parts = line.split()
        if len(parts) == 2:
            out[parts[1]] = parts[0].lower()
    return out


def find_builds(src, signed_digests=None):
    """signed_digests: mã băm sau khi ký của các bộ cài Windows (từ ma-bam-sau-ky.txt).
    Khi có, bộ cài Windows PHẢI nằm trong danh sách và trùng mã băm; mã CI không dùng nữa vì ký làm mã đổi."""
    out = {}
    for name in sorted(os.listdir(src)):
        m = PATTERN.match(name)
        if not m:
            continue
        ver, plat, chip, ext = m.groups()
        if EXT[plat] != ext:
            sys.exit(f"Sai đuôi tệp: {name}")
        path = os.path.join(src, name)
        digest = sha256(path)
        if plat == "win" and signed_digests is not None:
            if signed_digests.get(name) != digest:
                sys.exit(f"{name} chưa ký hoặc không khớp ma-bam-sau-ky.txt. Ký bằng Ky-DhammaKey.bat trước khi đăng.")
        else:
            side = path + ".sha256"
            if os.path.exists(side):
                want = open(side).read().split()[0].lower()
                if want != digest:
                    sys.exit(f"Mã băm của {name} không khớp tệp .sha256 đi kèm (tệp hỏng hoặc dựng lại sau khi tính mã)")
        size = os.path.getsize(path)
        if size > MAX_BYTES:
            sys.exit(f"{name} lớn hơn 25 MiB, Cloudflare Pages không nhận")
        key = KEYS[(plat, chip)]
        if key in out:
            sys.exit(f"Có hai bộ cài cho {key}: {out[key]['file']} và {name}")
        out[key] = {"version": ver, "file": name, "path": path, "sha256": digest, "size": size}
    return out


def copy_files(builds, site):
    for b in builds.values():
        d = os.path.join(site, "download", "dhammakey", b["version"])
        os.makedirs(d, exist_ok=True)
        dst = os.path.join(d, b["file"])
        if os.path.exists(dst):
            if sha256(dst) != b["sha256"]:
                sys.exit(f"{dst} đã đăng với mã băm khác. Tệp đã đăng không bao giờ thay: hãy tăng số bản dựng.")
            continue
        shutil.copy2(b["path"], dst)
        print("đã chép", os.path.relpath(dst, site))


def write_latest(builds, site, notes):
    p = os.path.join(site, "update", "latest.json")
    data = json.load(open(p, encoding="utf-8")) if os.path.exists(p) else {}
    for key, b in builds.items():
        old = data.get(key, {}) if isinstance(data.get(key), dict) else {}
        entry = {"version": b["version"], "url": BASE + b["version"] + "/" + b["file"], "sha256": b["sha256"],
                 "notes": notes if notes is not None else old.get("notes", "")}
        data[key] = entry
        if key == "dhammakey":   # dạng phẳng ở gốc: chỉ của bộ cài Windows x64 (bản 0.3.18 chỉ đọc dạng này)
            data.update(entry)
    # Thứ tự dễ đọc: dạng phẳng trước, rồi các mục ứng dụng
    flat = ["version", "url", "sha256", "notes"]
    ordered = {k: data[k] for k in flat if k in data}
    ordered.update({k: v for k, v in data.items() if k not in flat})
    with open(p, "w", encoding="utf-8") as f:
        json.dump(ordered, f, ensure_ascii=False, indent=2)
        f.write("\n")
    print("đã ghi update/latest.json:", ", ".join(builds))


def js_str(s):
    return json.dumps(s, ensure_ascii=False)


def block_span(text, name):
    """Vị trí khối '  name: { ... }' cấp một trong config.js (đếm ngoặc, bỏ qua chữ trong chuỗi)."""
    m = re.search(r"^  " + re.escape(name) + r": \{", text, re.M)
    if not m:
        return None
    i, depth, q = m.end() - 1, 0, None
    while i < len(text):
        c = text[i]
        if q:
            if c == "\\":
                i += 1
            elif c == q:
                q = None
        elif c in "\"'":
            q = c
        elif c == "{":
            depth += 1
        elif c == "}":
            depth -= 1
            if depth == 0:
                return m.start(), i + 1
        i += 1
    sys.exit(f"config.js: khối {name} không đóng ngoặc")


def set_field(block, field, value_js):
    pat = re.compile(r"(^\s*" + field + r': )("(?:[^"\\]|\\.)*"|[^,\n/]*?)(,?)(\s*(//.*)?)$', re.M)
    if not pat.search(block):
        sys.exit(f"config.js: khối dhammakey thiếu trường {field}")
    return pat.sub(lambda m: m.group(1) + value_js + m.group(3) + m.group(4), block, count=1)


def write_config(builds, site, date, beta_set=(), stable_set=()):
    p = os.path.join(site, "config.js")
    text = open(p, encoding="utf-8").read()
    # 1. Khối "dhammakey" (Windows x64), trang Tải về hiện tại đọc khối này
    w = builds.get("dhammakey")
    if w:
        a, b = block_span(text, "dhammakey")
        blk = text[a:b]
        for field, val in (("version", js_str(w["version"])), ("released", js_str(date)),
                           ("file", js_str(w["file"])), ("size", js_str(size_vi(w["size"]))),
                           ("sha256", js_str(w["sha256"])), ("published", "true"), ("url", '""')):
            blk = set_field(blk, field, val)
        text = text[:a] + blk + text[b:]
    # 2. Khối "dhammakeyBuilds": mọi nền tảng, cùng khoá với latest.json (cho trang Tải về nhiều nền tảng)
    span = block_span(text, "dhammakeyBuilds")
    cur = {}
    if span:
        body = text[span[0]:span[1]].split(":", 1)[1].strip()
        try:
            cur = json.loads(body)
        except ValueError:
            sys.exit("config.js: khối dhammakeyBuilds không còn là JSON thuần, sửa tay rồi chạy lại")
    # Bản vừa bị thay được giữ liên kết ở trang Tải về (khoá dhammakeyPrevious, Sư chốt 28/12/2026)
    keep_previous = {key: dict(cur[key]) for key, bb in builds.items()
                     if key in cur and cur[key].get("version") != bb["version"]}
    for key, bb in builds.items():
        # "beta": true thì website hiện nhãn Beta (cam), false thì "Đang có" (xanh). Mặc định: chỉ Windows x64 là bản chính thức;
        # bản đã đăng giữ giá trị cũ; --stable / --beta đổi cho khoá được nêu.
        beta = key != "dhammakey"
        if key in cur and "beta" in cur[key]:
            beta = bool(cur[key]["beta"])
        if key in stable_set:
            beta = False
        if key in beta_set:
            beta = True
        cur[key] = {"version": bb["version"], "released": date, "file": bb["file"],
                    "size": size_vi(bb["size"]), "sha256": bb["sha256"], "beta": beta}
    order = ["dhammakey", "dhammakey-win-arm64", "dhammakey-mac-x64", "dhammakey-mac-arm64",
             "dhammakey-linux-x64", "dhammakey-linux-arm64"]
    cur = {k: cur[k] for k in order if k in cur}
    body = json.dumps(cur, ensure_ascii=False, indent=2).replace("\n", "\n  ")
    new = "  dhammakeyBuilds: " + body
    if span:
        text = text[:span[0]] + new + text[span[1]:]
    else:
        a, b = block_span(text, "dhammakey")
        text = (text[:b] + ",\n\n  // Mọi bản DhammaKey đã đăng, theo nền tảng và chip; khoá giống update/latest.json.\n"
                "  // Do tools/release/publish_website.py (kho dhammakey) ghi cùng lúc với latest.json, đừng sửa tay.\n"
                + new + text[b:])
    if keep_previous:
        text = write_previous(text, keep_previous)
    open(p, "w", encoding="utf-8").write(text)
    print("đã ghi config.js")


def write_previous(text, replaced, limit=2):
    """Thêm bản vừa bị thay lên đầu danh sách 'dhammakeyPrevious' của từng khoá, giữ tối đa `limit` bản."""
    span = block_span(text, "dhammakeyPrevious")
    old = {}
    if span:
        try:
            old = json.loads(text[span[0]:span[1]].split(":", 1)[1].strip())
        except ValueError:
            sys.exit("config.js: khối dhammakeyPrevious không còn là JSON thuần, sửa tay rồi chạy lại")
    for key, entry in replaced.items():
        rest = [e for e in old.get(key, []) if e.get("version") != entry.get("version")]
        old[key] = ([entry] + rest)[:limit]
    new = "  dhammakeyPrevious: " + json.dumps(old, ensure_ascii=False, indent=2).replace("\n", "\n  ")
    if span:
        return text[:span[0]] + new + text[span[1]:]
    a, b = block_span(text, "dhammakeyBuilds")
    return (text[:b] + ",\n\n  // Vài bản trước, giữ liên kết tải (publish_website.py ghi, đừng sửa tay).\n"
            + new + text[b:])


def main():
    ap = argparse.ArgumentParser(description=__doc__.split("\n")[0])
    ap.add_argument("src")
    ap.add_argument("site")
    ap.add_argument("--notes", default=None, help="ghi chú cho latest.json (bỏ trống thì giữ ghi chú cũ)")
    ap.add_argument("--date", default=datetime.date.today().isoformat())
    ap.add_argument("--stable", nargs="*", default=[], metavar="KHOÁ", help="các khoá bản hết Beta, ví dụ dhammakey-mac-arm64")
    ap.add_argument("--beta", nargs="*", default=[], metavar="KHOÁ", help="các khoá bản đặt lại là Beta")
    ap.add_argument("--signed", default=None, metavar="THƯ_MỤC_TRA_VỀ",
                    help="thư mục tra-ve của ky_dhammakey.py: bộ cài Windows lấy từ đây, phải đã ký và khớp ma-bam-sau-ky.txt")
    a = ap.parse_args()
    signed = None
    if a.signed:
        signed_dir = os.path.abspath(a.signed)
        digests_path = os.path.join(signed_dir, "ma-bam-sau-ky.txt")
        if not os.path.exists(digests_path):
            sys.exit(f"Thiếu {digests_path}: chạy Ky-DhammaKey.bat trước")
        signed = read_signed_digests(digests_path)
        # Bộ cài Windows đã ký nằm ở thư mục tra-ve; các nền tảng khác lấy từ thư mục src như cũ.
        builds = {k: v for k, v in find_builds(a.src).items() if "-win-" not in v["file"]}
        builds.update({k: v for k, v in find_builds(signed_dir, signed).items() if "-win-" in v["file"]})
        if not any("-win-" in v["file"] for v in builds.values()):
            sys.exit("Thư mục tra-ve không có bộ cài Windows đã ký")
    else:
        builds = find_builds(a.src)
    if not builds:
        sys.exit("Không thấy bộ cài nào đúng mẫu DhammaKey-x.y.z[.B]-(win|mac|linux)-(x64|arm64).(msi|dmg|tar.gz)")
    copy_files(builds, a.site)
    shutil.copy2(os.path.join(os.path.dirname(os.path.abspath(__file__)), "install-mac.sh"), os.path.join(a.site, "install-mac.sh"))
    write_latest(builds, a.site, a.notes)
    write_config(builds, a.site, a.date, set(a.beta), set(a.stable))


if __name__ == "__main__":
    main()
