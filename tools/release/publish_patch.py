#!/usr/bin/env python3
# SPDX-FileCopyrightText: 2026 Devamanussānaṃ
# SPDX-License-Identifier: PolyForm-Noncommercial-1.0.0
# Copyright (C) 2026 Devamanussānaṃ. See LICENSE.
"""Đưa bản kê cập nhật vá ĐÃ KÝ lên website (kho website, chưa commit, chờ người duyệt xem trước).

Cách dùng:  python3 tools/release/publish_patch.py <thư-mục-bản-kê-đã-ký> <kho-website>
Thư mục chứa bản kê và chữ ký (.json, .json.sig) cùng obj/ (do make_patch.py dựng, rồi ký).
Bản kê DhammaKey tên patch-<nền tảng>.json, có app "dhammakey", version và build.
Bản kê Sampajañña tên *-patch.json, có app "sampajanna", platform "sampajanna-win-x64" và "to" (phiên bản đích).
Với mỗi bản kê, công cụ TỪ CHỐI đăng nếu: chữ ký không đúng với khoá công khai trong core/patch/khoa-cong-khai.txt,
thiếu hay sai mã băm tệp nào trong obj/, hoặc tên nền tảng không khớp. Nếu đạt thì:
  1. chép obj/ vào download/<app>/obj/ (tệp đã có thì phải trùng mã băm, không ghi đè);
  2. chép bản kê và chữ ký vào update/patch-<nền tảng>.json(.sig);
  3. ghi mục "patch": {"<nền tảng>": {"version", "manifest"}} vào update/latest.json, giữ mọi mục khác.
Bản cũ hơn bản đã đăng cho cùng nền tảng bị từ chối (chống lùi phiên bản).
"""
import argparse, json, os, re, shutil, sys

HERE = os.path.dirname(os.path.abspath(__file__))
sys.path.insert(0, HERE)
import dk_patch as P

ROOT = os.path.dirname(os.path.dirname(HERE))
BASE = "https://dhammaware.org/update/"

# Ứng dụng được phép đăng và thư mục obj/ tương ứng trên website.
APP_OBJ_DIR = {"dhammakey": "dhammakey", "sampajanna": "sampajanna"}
# Khoá công khai của từng ứng dụng nằm trong core/patch/ (mỗi ứng dụng một khoá).
APP_KEY_FILE = {"dhammakey": "khoa-cong-khai.txt", "sampajanna": "khoa-sampajanna-cong-khai.txt"}

def vkey(m):
    if "build" in m:
        return tuple(int(x) for x in m["version"].split(".")) + (int(m["build"]),)
    return tuple(int(x) for x in m["to"].split("."))

def version_text(m):
    if "build" in m:
        return m["version"] + "." + str(m["build"])
    return m["to"]

def manifest_name_ok(f, m):
    plat = m.get("platform", "")
    if m.get("app") == "dhammakey":
        return f == "patch-" + plat + ".json"
    if m.get("app") == "sampajanna":
        return f.endswith("-patch.json") and plat in f
    return False

def main():
    ap = argparse.ArgumentParser(description=__doc__.split("\n")[0])
    ap.add_argument("src"); ap.add_argument("site")
    ap.add_argument("--pubkey", default=None,
                    help="khoá công khai dùng cho mọi bản kê; mặc định chọn theo ứng dụng trong core/patch/")
    a = ap.parse_args()
    files = sorted(f for f in os.listdir(a.src)
                   if re.match(r"^patch-[a-z0-9-]+\.json$", f) or re.match(r"^.+-patch\.json$", f))
    if not files:
        sys.exit("Không thấy bản kê patch nào (patch-<nền tảng>.json hoặc *-patch.json).")
    lp = os.path.join(a.site, "update", "latest.json")
    latest = json.load(open(lp, encoding="utf-8")) if os.path.exists(lp) else {}
    patch = latest.get("patch", {}) if isinstance(latest.get("patch"), dict) else {}
    jobs = []
    for f in files:
        mp, sp = os.path.join(a.src, f), os.path.join(a.src, f + ".sig")
        if not os.path.exists(sp):
            sys.exit(f"{f}: chưa có chữ ký ({f}.sig). Ký bằng dk_patch.py sign trên máy người phát hành.")
        data = open(mp, "rb").read()
        m = json.loads(data.decode("utf-8"))
        if m.get("app") not in APP_OBJ_DIR or not manifest_name_ok(f, m):
            sys.exit(f"{f}: nội dung bản kê không khớp tên tệp hoặc ứng dụng chưa được phép đăng.")
        key_path = a.pubkey or os.path.join(ROOT, "core", "patch", APP_KEY_FILE[m["app"]])
        try:
            P.load_public(key_path).verify(__import__("base64").b64decode(open(sp).read().strip()), data)
        except P.InvalidSignature:
            sys.exit(f"{f}: chữ ký SAI so với khoá công khai ở {key_path}. Không đăng.")
        plat = m["platform"]
        for e in m.get("core", []) + m["files"]:
            op = os.path.join(a.src, "obj", e["sha256"][:2], e["sha256"])
            if not os.path.exists(op) or P.sha256_file(op) != e["sha256"] or os.path.getsize(op) != e["size"]:
                sys.exit(f"{f}: thiếu hoặc sai tệp {e['path']} trong obj/.")
        old = patch.get(plat)
        if old:
            ov = tuple(int(x) for x in old["version"].split("."))
            if ov >= vkey(m):
                sys.exit(f"{f}: bản {version_text(m)} không mới hơn bản đã đăng {old['version']} cho {plat}.")
        jobs.append((plat, f, m))
    for plat, f, m in jobs:
        os.makedirs(os.path.join(a.site, "update"), exist_ok=True)
        dst_name = "patch-" + plat + ".json"
        for suffix in ("", ".sig"):
            shutil.copyfile(os.path.join(a.src, f + suffix), os.path.join(a.site, "update", dst_name + suffix))
        obj_dir = APP_OBJ_DIR[m["app"]]
        for e in m.get("core", []) + m["files"]:
            d = os.path.join(a.site, "download", obj_dir, "obj", e["sha256"][:2]); os.makedirs(d, exist_ok=True)
            dst = os.path.join(d, e["sha256"])
            if os.path.exists(dst):
                if P.sha256_file(dst) != e["sha256"]:
                    sys.exit(f"{dst}: đã có nhưng khác mã băm; không ghi đè.")
            else:
                shutil.copyfile(os.path.join(a.src, "obj", e["sha256"][:2], e["sha256"]), dst)
        patch[plat] = {"version": version_text(m), "manifest": BASE + dst_name}
        print(f"đã đăng {plat} {version_text(m)}")
    latest["patch"] = dict(sorted(patch.items()))
    with open(lp, "w", encoding="utf-8") as fh:
        json.dump(latest, fh, ensure_ascii=False, indent=2); fh.write("\n")
    print("đã ghi update/latest.json (mục patch). Chưa commit: chờ duyệt xem trước.")

if __name__ == "__main__":
    main()
