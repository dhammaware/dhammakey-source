#!/usr/bin/env python3
# SPDX-FileCopyrightText: 2026 Devamanussānaṃ
# SPDX-License-Identifier: PolyForm-Noncommercial-1.0.0
# Copyright (C) 2026 Devamanussānaṃ. See LICENSE.
"""DhammaWare Ký số (app chung): trang cục bộ chỉ nghe 127.0.0.1, mã phiên ngẫu nhiên, KHÔNG nối mạng.
Khoá bí mật nằm trong kho mã hoá của dw_sign; mật khẩu chỉ đi qua 127.0.0.1 trong một lần gọi, không lưu, không ghi nhật ký.
Tab "Ký bộ cài Windows" dùng lại công cụ cũ ở ../ky-windows. App không có quyền ghi vào kho Git."""
import http.server, json, os, secrets, shutil, subprocess, sys, tempfile, threading, time, urllib.parse, webbrowser
HERE = os.path.dirname(os.path.abspath(__file__))
sys.path.insert(0, HERE); sys.path.insert(0, os.path.join(HERE, "..", "ky-windows"))
import dw_sign as D
try:
    import signer_app as W  # công cụ ký Authenticode cũ (tab Windows)
except Exception:  # thiếu thì tab Windows báo không dùng được
    W = None

TOKEN = secrets.token_urlsafe(16)
PW_RULE = {"khoa": (5, 5), "sao-luu": (6, 5), "chung-thu": (4, 4)}  # (số nhóm, ký tự mỗi nhóm): khoá ký 25, sao lưu 30, chứng thư 16
STATE = {"port": 0, "last_seen": time.time()}
HOME = os.path.expanduser("~")
STORE = os.environ.get("DW_KHOA_DIR") or D.default_dir()
RECV = os.path.join(os.path.dirname(STORE), "nhan")
MAX_UPLOAD = 64 * 1024 * 1024
OLD_DIRS = ["DhammaWare-khoa", "Desktop", "Downloads", "Documents", ".dhammaware-ky", "Library/Mobile Documents/com~apple~CloudDocs", "OneDrive"]
ALLOWED = set()  # đường dẫn app đã tự đưa ra hoặc tự nhận; chỉ những đường này mới được đọc


def kinds_for(path):
    k, d = D.detect(path)
    return {"path": path, "name": os.path.basename(path), "kind": k, "desc": d}


SKIP_DIRS = {"node_modules", ".git", "Library", "AppData", ".Trash", "venv", ".venv", "__pycache__"}


def find_old(extra=None, depth=4):
    """Tìm khoá cũ theo NỘI DUNG: mọi tệp nhỏ (40-200 byte) trong thư mục của Sư, không cần đúng tên.
    Chỉ nhận khoá bí mật khớp khoá đã công bố (xem dw_sign.detect)."""
    out, seen, n = [], set(), 0
    deadline = time.time() + 25  # thư mục đồng bộ đám mây (OneDrive) đọc từng tệp rất chậm: dừng đúng hạn, không treo
    find_old.partial = False
    bases = [os.path.join(HOME, sub) for sub in OLD_DIRS] + [HOME]
    if extra:
        bases = [extra]
    for base in bases:
        if not os.path.isdir(base):
            continue
        dp = 6 if base == extra else (1 if base == HOME else depth)
        for d, dirs, names in os.walk(base):
            if d[len(base):].count(os.sep) >= dp:
                dirs[:] = []
            dirs[:] = [x for x in dirs if x not in SKIP_DIRS and (not x.startswith(".") or x == ".dhammaware-ky")]
            for nm in names:
                if time.time() > deadline:
                    find_old.partial = True
                    return out
                p = os.path.join(d, nm)
                if p in seen:
                    continue
                seen.add(p)
                try:
                    sz = os.path.getsize(p)
                except OSError:
                    continue
                named = nm.endswith((".secret", ".public", ".dwkey", ".pfx", ".p12")) or nm.startswith(("khoa-bi-mat", "khoa-cong-khai"))
                if not named and not 40 <= sz <= 200:
                    continue
                n += 1
                if n > 20000:
                    return out
                try:
                    r = kinds_for(p)
                except Exception:
                    continue
                if r["kind"] in ("khoa-bi-mat", "khoa-la", "khoa-cong-khai", "sao-luu", "chung-thu-windows") or (named and r["kind"] != "khong-ro"):
                    out.append(r); ALLOWED.add(p)
    return out


def open_folder(path):
    """Mở Finder/Explorer đúng chỗ, chọn sẵn tệp."""
    path = os.path.abspath(path)
    if sys.platform == "darwin":
        subprocess.Popen(["open", "-R", path] if os.path.isfile(path) else ["open", path])
    elif os.name == "nt":
        subprocess.Popen(["explorer", "/select,", path] if os.path.isfile(path) else ["explorer", path])
    else:
        subprocess.Popen(["xdg-open", path if os.path.isdir(path) else os.path.dirname(path)])


def pick_file():
    try:
        if sys.platform == "darwin":
            r = subprocess.run(["osascript", "-e", 'tell application "System Events"\nactivate\nset f to choose file\nend tell\nreturn POSIX path of f'], capture_output=True, text=True, timeout=600)
        elif os.name == "nt":
            # Cửa sổ chủ TopMost: không có nó, hộp chọn tệp hay nằm SAU trình duyệt, người dùng không thấy mà máy chủ vẫn chờ
            ps = "Add-Type -AssemblyName System.Windows.Forms; $f=New-Object System.Windows.Forms.Form; $f.TopMost=$true; $f.ShowInTaskbar=$false; $f.Opacity=0; $f.StartPosition='CenterScreen'; $f.Show(); $f.Activate(); $d=New-Object System.Windows.Forms.OpenFileDialog; if($d.ShowDialog($f) -eq 'OK'){[Console]::OutputEncoding=[Text.Encoding]::UTF8; $d.FileName}"
            r = subprocess.run(["powershell", "-NoProfile", "-STA", "-Command", ps], capture_output=True, text=True, encoding="utf-8", errors="replace", timeout=600)
        elif shutil.which("zenity"):
            r = subprocess.run(["zenity", "--file-selection"], capture_output=True, text=True, timeout=600)
        else:
            return ""
        return r.stdout.strip() if r.returncode == 0 else ""
    except Exception:
        return ""


def manifests_in(folder):
    out = []
    for n in sorted(os.listdir(folder)):
        if n.endswith(".json") and (n.startswith("patch-") or n.endswith("-patch.json")):
            out.append(os.path.join(folder, n))
    return out


def folder_report(folder):
    items = []
    obj = os.path.join(folder, "obj")
    for m in manifests_in(folder):
        try:
            i = D.manifest_info(m)
            bad = D.check_obj(m, obj) if os.path.isdir(obj) else ["(không có thư mục obj/)"]
            items.append({"name": os.path.basename(m), "app": i["app"], "platform": i["platform"], "version": i["version"], "build": i["build"],
                          "obj_ok": not bad, "obj_bad": bad[:5], "signed": os.path.exists(m + ".sig")})
        except D.SignError as e:
            items.append({"name": os.path.basename(m), "error": str(e)})
    return items


BACKUP_MARK = os.path.join(os.path.dirname(STORE), "sao-luu.json")


def backup_marks():
    try:
        return json.load(open(BACKUP_MARK, encoding="utf-8"))
    except Exception:
        return {}


ACCEPT_FILE = os.path.join(os.path.dirname(STORE), "doi-khoa.json")


def accepted_map():
    """Khoá mới Sư đã xác nhận đổi có chủ ý: {ứng dụng: khoá công khai}. Chỉ ghi nhận, không đổi khoá nhúng trong mã."""
    try:
        return json.load(open(ACCEPT_FILE, encoding="utf-8"))
    except Exception:
        return {}


def set_accepted(app, pub):
    m = accepted_map()
    if pub is None:
        m.pop(app, None)
    else:
        m[app] = pub
    with open(ACCEPT_FILE, "w", encoding="utf-8") as fh:
        json.dump(m, fh)


def status(app):
    """Trạng thái của một ứng dụng cho wizard: khoá trong kho, khoá cũ tự tìm thấy, đã sao lưu chưa."""
    keys = D.list_keys(STORE)
    cands = [f for f in find_old() if f["kind"] == "khoa-bi-mat" and f["desc"].endswith(app)]
    k = keys.get(app)
    if k:
        k = dict(k, accepted=(accepted_map().get(app) == k["public"]))
    return {"key": k, "candidates": cands, "backup": backup_marks().get(app)}


def state():
    keys = D.list_keys(STORE)
    return {"store": STORE, "keys": keys, "platform": sys.platform, "known": D.KNOWN,
            "win": (W.state() if W else None), "needMigrate": [a for a in D.APPS if a not in keys]}


def do(path, b, self_):
    pw = b.get("password")
    if path == "/api/genpw":
        # Độ dài theo loại mật khẩu: khoá ký 25, sao lưu 30, chứng thư Windows 16 (bảng trong HUONG-DAN.md)
        kind = b.get("kind", "khoa")
        groups, size = PW_RULE.get(kind, PW_RULE["khoa"])
        a = "23456789abcdefghjkmnpqrstuvwxyz"
        return {"password": "-".join("".join(secrets.choice(a) for _ in range(size)) for _ in range(groups)), "kind": kind,
                "length": groups * size}
    if path == "/api/find-old":
        extra = ""
        if b.get("pick"):
            extra = W.pick_folder() if W else ""
            if extra:
                ALLOWED.add(extra)
        found = find_old(extra or None)
        return {"found": found, "folder": extra, "partial": bool(find_old.partial)}
    if path == "/api/pick-folder":
        p = W.pick_folder() if W else ""
        if p:
            ALLOWED.add(p)
        return {"path": p}
    if path == "/api/pick-file":
        p = pick_file()
        if p:
            ALLOWED.add(p)
        return {"path": p, **(kinds_for(p) if p else {})}
    if path == "/api/open":
        p = b.get("path", "")
        if not (p in ALLOWED or os.path.abspath(p).startswith(os.path.abspath(os.path.dirname(STORE)))) or not os.path.exists(p):
            raise D.SignError("đường dẫn không được phép mở")
        open_folder(p); return {"ok": True}
    if path == "/api/generate":
        if not pw or len(pw) < 8:
            raise D.SignError("Mật khẩu cần từ 8 ký tự.")
        return {"public": D.generate(b["app"], pw, STORE)}
    if path == "/api/status":
        return status(b["app"])
    if path == "/api/backup-test":
        # sao lưu rồi thử mở lại ngay; chỉ khi đạt mới ghi dấu "đã sao lưu"
        d, app = b.get("dest"), b.get("app")
        if d not in ALLOWED or not os.path.isdir(d):
            raise D.SignError("chọn nơi lưu bằng nút chọn")
        if not pw or len(pw) < 8:
            raise D.SignError("Mật khẩu sao lưu cần từ 8 ký tự.")
        path_ = D.backup(STORE, pw, d)
        ok = D.test_restore(path_, pw, b.get("store_password", ""), apps=[app])
        if app not in ok:
            os.remove(path_)
            raise D.SignError("Thử mở lại bản sao lưu không đạt (sai mật khẩu khoá?). Chưa tính là đã sao lưu.")
        marks = backup_marks(); marks[app] = {"date": time.strftime("%Y-%m-%d %H:%M"), "path": path_}
        _w = open(BACKUP_MARK, "w", encoding="utf-8"); json.dump(marks, _w); _w.close()
        ALLOWED.add(path_)
        return {"path": path_}
    if path == "/api/accept-key":
        # đổi khoá có chủ ý: chỉ khoá chưa khớp khoá đã công bố mới cần; Sư phải gửi khoá công khai để cập nhật mã ứng dụng
        k = D.list_keys(STORE).get(b.get("app"))
        if not k:
            raise D.SignError("không có khoá này")
        if k["matches_embedded"]:
            raise D.SignError("khoá này đã khớp khoá đã công bố, không cần xác nhận")
        set_accepted(b["app"], k["public"])
        return {"public": k["public"], "fingerprint": k["fingerprint"]}
    if path == "/api/discard-key":
        # Chỉ bỏ khoá KHÔNG khớp khoá đã công bố; chuyển sang da-bo/ (không xoá hẳn, lấy lại được)
        k = D.list_keys(STORE).get(b.get("app"))
        if not k:
            raise D.SignError("không có khoá này")
        if k["matches_embedded"]:
            # khoá đúng chỉ được bỏ khi quên mật khẩu VÀ còn tệp khoá cũ chưa khoá để cất lại; không thì mất khoá
            if not b.get("forgot"):
                raise D.SignError("khoá này khớp khoá đã công bố, không bỏ")
            if not any(f["kind"] == "khoa-bi-mat" and f["desc"].endswith(b["app"]) for f in find_old()):
                raise D.SignError("Không còn tệp khoá cũ (chưa khoá mật khẩu) để cất lại, nên không thể đặt mật khẩu mới. Hãy nhớ lại mật khẩu, hoặc khôi phục từ bản sao lưu.")
        dst = os.path.join(STORE, "da-bo"); os.makedirs(dst, exist_ok=True)
        os.replace(k["path"], os.path.join(dst, "%s-%s.dwk" % (b["app"], time.strftime("%Y%m%d-%H%M%S"))))
        set_accepted(b["app"], None)
        return {"ok": True}
    if path == "/api/import":
        if b.get("path") not in ALLOWED:
            raise D.SignError("chọn tệp từ danh sách hoặc bằng nút chọn tệp")
        if not pw or len(pw) < 8:
            raise D.SignError("Mật khẩu mới cần từ 8 ký tự.")
        return {"public": D.import_secret_file(b["app"], b["path"], pw, STORE)}
    if path == "/api/inspect-folder":
        if b.get("path") not in ALLOWED:
            raise D.SignError("chọn thư mục bằng nút chọn")
        return {"items": folder_report(b["path"])}
    if path == "/api/sign":
        folder = b.get("path")
        if folder not in ALLOWED:
            raise D.SignError("chọn thư mục bằng nút chọn")
        res = []
        for m in manifests_in(folder):
            i = D.manifest_info(m)
            if i["app"] != b["app"]:
                res.append({"name": os.path.basename(m), "error": "bản kê của '%s', không phải '%s': bỏ qua" % (i["app"], b["app"])})
                continue
            sig = D.sign_manifest(b["app"], m, pw, STORE, obj_dir=os.path.join(folder, "obj"))
            res.append({"name": os.path.basename(m), "sig": sig})
        if not res:
            raise D.SignError("không thấy bản kê (patch-….json) trong thư mục")
        return {"results": res}
    if path == "/api/verify":
        folder = b.get("path")
        if folder not in ALLOWED:
            raise D.SignError("chọn thư mục bằng nút chọn")
        keys, res = D.list_keys(STORE), []
        for m in manifests_in(folder):
            i = D.manifest_info(m)
            pub = keys.get(i["app"], {}).get("public") or D.KNOWN[i["app"]]
            if not os.path.exists(m + ".sig"):
                res.append({"name": os.path.basename(m), "app": i["app"], "ok": None}); continue
            res.append({"name": os.path.basename(m), "app": i["app"], "ok": D.verify_file(m, m + ".sig", D.KNOWN[i["app"]]) or D.verify_file(m, m + ".sig", pub)})
        return {"results": res}
    if path == "/api/backup":
        d = b.get("dest")
        if d not in ALLOWED or not os.path.isdir(d):
            raise D.SignError("chọn nơi lưu bằng nút chọn")
        if not pw or len(pw) < 8:
            raise D.SignError("Mật khẩu sao lưu cần từ 8 ký tự.")
        return {"path": D.backup(STORE, pw, d), "restored_ok": None}
    if path == "/api/test-restore":
        if b.get("path") not in ALLOWED:
            raise D.SignError("chọn tệp sao lưu bằng nút chọn")
        return {"ok": D.test_restore(b["path"], pw, b.get("store_password", ""))}
    if path == "/api/restore":
        if b.get("path") not in ALLOWED:
            raise D.SignError("chọn tệp sao lưu bằng nút chọn")
        return {"done": D.restore(b["path"], pw, STORE)}
    if path.startswith("/api/win/") and W:
        k = path[9:]
        if k == "bo":
            # quên mật khẩu chứng thư tự tạo: chuyển sang da-bo (không xoá) để tạo cái mới; chứng thư này chỉ để phát hiện tệp bị sửa
            dst = os.path.join(STORE, "da-bo"); os.makedirs(dst, exist_ok=True)
            st_ = time.strftime("%Y%m%d-%H%M%S")
            for f_ in (W.PFX, W.CER):
                if os.path.exists(f_):
                    os.replace(f_, os.path.join(dst, "windows-%s-%s" % (st_, os.path.basename(f_))))
            return {"ok": True}
        if k == "open-out":
            os.makedirs(W.OUT, exist_ok=True); ALLOWED.add(W.OUT); open_folder(W.OUT); return {"ok": True}
        if k in ("tao", "ky", "nhap", "sao-luu", "xuat-cer"):
            args = []
            if k == "tao":
                if not pw or len(pw) < 8:
                    raise D.SignError("Mật khẩu cần từ 8 ký tự.")
                args = ["TEN=" + "".join(c for c in str(b.get("ten") or "DhammaWare") if c.isalnum() or c in " -_")[:40], "NAM=" + str(int(b.get("nam") or 10))]
            elif k == "ky":
                if not pw: raise D.SignError("Gõ mật khẩu khoá.")
                if not W.state()["files"]: raise D.SignError("Chưa có bộ cài. Thả tệp vào ô trên.")
            elif k == "nhap":
                if b.get("path") not in ALLOWED: raise D.SignError("chọn tệp bằng nút chọn")
                args = [b["path"]]
            elif k == "sao-luu":
                if b.get("dest") not in ALLOWED: raise D.SignError("chọn nơi lưu bằng nút chọn")
                args = [b["dest"]]; pw = None
            elif k == "xuat-cer":
                d = os.path.join(HOME, "Desktop"); args = [d if os.path.isdir(d) else HOME]; pw = None
            W.launch(k, args, pw)
            return {"ok": True}
    raise D.SignError("việc lạ")


class H(http.server.BaseHTTPRequestHandler):
    def log_message(self, *a): pass

    def _ok_host(self):
        return self.headers.get("Host", "") in ("127.0.0.1:%d" % STATE["port"], "localhost:%d" % STATE["port"])

    def _json(self, obj, code=200):
        b = json.dumps(obj, ensure_ascii=False).encode()
        self.send_response(code); self.send_header("Content-Type", "application/json; charset=utf-8")
        self.send_header("Cache-Control", "no-store"); self.send_header("Content-Length", str(len(b))); self.end_headers(); self.wfile.write(b)

    def _auth(self):
        if not self._ok_host() or self.headers.get("X-Token") != TOKEN:
            self._json({"error": "không được phép"}, 403); return False
        return True

    def do_GET(self):
        u = urllib.parse.urlparse(self.path)
        if not self._ok_host():
            return self._json({"error": "không được phép"}, 403)
        if u.path == "/":
            if urllib.parse.parse_qs(u.query).get("t", [""])[0] != TOKEN:
                return self._json({"error": "thiếu mã phiên"}, 403)
            b = open(os.path.join(HERE, "dw_app.html"), "rb").read().replace(b"__TOKEN__", TOKEN.encode())
            self.send_response(200); self.send_header("Content-Type", "text/html; charset=utf-8"); self.send_header("Cache-Control", "no-store")
            self.send_header("Content-Security-Policy", "default-src 'none'; style-src 'unsafe-inline'; script-src 'unsafe-inline'; connect-src 'self'; img-src data:; base-uri 'none'; form-action 'none'")
            self.send_header("Content-Length", str(len(b))); self.end_headers(); self.wfile.write(b); return
        if u.path == "/api/state" and self._auth():
            STATE["last_seen"] = time.time(); return self._json(state())
        if not u.path.startswith("/api/"):
            self._json({"error": "không có"}, 404)

    def do_POST(self):
        if not self._auth():
            return
        u = urllib.parse.urlparse(self.path)
        n = int(self.headers.get("Content-Length") or 0)
        try:
            if u.path == "/api/upload":  # thả tệp: lưu vào thư mục nhận (0700), rồi nhận diện
                if n <= 0 or n > MAX_UPLOAD:
                    return self._json({"error": "tệp rỗng hoặc quá lớn"}, 400)
                name = os.path.basename(urllib.parse.parse_qs(u.query).get("name", [""])[0]) or "tep"
                os.makedirs(RECV, mode=0o700, exist_ok=True)
                dst = os.path.join(RECV, name)
                with open(dst, "wb") as f:
                    f.write(self.rfile.read(n))
                ALLOWED.add(dst)
                return self._json(kinds_for(dst))
            if u.path.startswith("/api/win/upload") and W:
                name = os.path.basename(urllib.parse.parse_qs(u.query).get("name", [""])[0])
                if not name.lower().endswith((".exe", ".msi")):
                    return self._json({"error": "chỉ nhận .exe hoặc .msi"}, 400)
                os.makedirs(W.IN, exist_ok=True)
                for old in os.listdir(W.IN):
                    if old.lower().endswith((".exe", ".msi")): os.remove(os.path.join(W.IN, old))
                with open(os.path.join(W.IN, name), "wb") as f:
                    left = n
                    while left:
                        c = self.rfile.read(min(1 << 20, left))
                        if not c: break
                        f.write(c); left -= len(c)
                return self._json({"ok": True})
            body = json.loads(self.rfile.read(n) or b"{}")
            self._json(do(u.path, body, self))
        except D.SignError as e:
            self._json({"error": str(e)}, 400)
        except Exception as e:  # lỗi cục bộ, không ghi mật khẩu hay khoá
            self._json({"error": "%s: %s" % (type(e).__name__, str(e)[:160])}, 500)


def main():
    srv = http.server.ThreadingHTTPServer(("127.0.0.1", 0), H)
    STATE["port"] = srv.server_address[1]
    url = "http://127.0.0.1:%d/?t=%s" % (STATE["port"], TOKEN)
    threading.Thread(target=srv.serve_forever, daemon=True).start()
    print("DhammaWare Ký số đang mở trong trình duyệt. Đóng cửa sổ trình duyệt thì chương trình này tự dừng.")
    if os.environ.get("DW_NO_BROWSER"):
        print(url)
    else:
        webbrowser.open(url)
    while time.time() - STATE["last_seen"] < 120:
        time.sleep(2)
    srv.shutdown()


if __name__ == "__main__":
    main()
