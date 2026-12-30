#!/usr/bin/env python3
# SPDX-FileCopyrightText: 2026 Devamanussānaṃ
# SPDX-License-Identifier: PolyForm-Noncommercial-1.0.0
# Copyright (C) 2026 Devamanussānaṃ. See LICENSE.
"""Vỏ đồ hoạ (chạy qua trình duyệt trên máy) cho ky_dhammakey.py.

Chỉ lắng nghe 127.0.0.1, có mã phiên ngẫu nhiên, không gửi gì ra mạng. Việc ký thật chạy trong Terminal
(ky_dhammakey.py); vỏ này chỉ gom lựa chọn, đưa mật khẩu qua một tệp 0600 (đọc xong xoá ngay), rồi đọc
tra-ve/nhat-ky.txt để báo kết quả. Vỏ không giữ mật khẩu, không giữ khoá, không có quyền ghi vào kho Git.
"""
import hashlib, platform, http.server, json, os, secrets, shlex, shutil, subprocess, sys, tempfile, threading, time, urllib.parse, webbrowser

HERE = os.path.dirname(os.path.abspath(__file__))
IN, OUT = os.path.join(HERE, "dau-vao"), os.path.join(HERE, "tra-ve")
KEYDIR = os.path.join(os.path.expanduser("~"), ".dhammaware-ky")
PFX, CER = os.path.join(KEYDIR, "dhammaware-ky.pfx"), os.path.join(KEYDIR, "dhammaware-ky.cer")
BACKUP_INFO = os.path.join(KEYDIR, "sao-luu.json")
LOGFILE = os.path.join(OUT, "nhat-ky.txt")
REVIEW_URL = "https://github.com/dhammaware/website-source/pulls"
TOKEN = secrets.token_urlsafe(16)
STATE = {"job": None, "started": 0.0, "last_seen": time.time(), "port": 0, "pwgen": ""}
MAX_UPLOAD = 400 * 1024 * 1024


def read_json(p, default):
    try:
        with open(p, encoding="utf-8") as f:
            return json.load(f)
    except Exception:
        return default


def volumes():
    """Nơi có thể là USB: chỉ liệt kê, không đoán thay người dùng."""
    out = []
    if sys.platform == "darwin":
        base = "/Volumes"
        for n in sorted(os.listdir(base)) if os.path.isdir(base) else []:
            p = os.path.join(base, n)
            if os.path.isdir(p) and not os.path.islink(p):
                out.append({"name": n, "path": p})
    elif os.name == "nt":
        for c in "DEFGHIJKLMNOPQRSTUVWXYZ":
            if os.path.exists(c + ":\\"):
                out.append({"name": c + ":", "path": c + ":\\"})
    else:
        u = os.environ.get("USER", "")
        for base in ("/media/" + u, "/run/media/" + u):
            if os.path.isdir(base):
                for n in sorted(os.listdir(base)):
                    out.append({"name": n, "path": os.path.join(base, n)})
    return out


EXTRA_PATH = os.pathsep.join(["/opt/homebrew/bin", "/usr/local/bin", os.environ.get("PATH", "")])


def need_tool():
    """Ngoài Windows cần osslsigncode để ký tệp Windows (tìm cả trong thư mục của Homebrew)."""
    if os.name == "nt":
        return None
    return None if shutil.which("osslsigncode", path=EXTRA_PATH) else "osslsigncode"


INSTALL_SH = r"""
B=$(command -v brew || ls /opt/homebrew/bin/brew /usr/local/bin/brew 2>/dev/null | head -1)
if [ -z "$B" ]; then
  echo 'Máy chưa có Homebrew (trình cài công cụ cho Mac). Sắp cài Homebrew; máy sẽ hỏi mật khẩu đăng nhập Mac.'
  /bin/bash -c "$(curl -fsSL https://raw.githubusercontent.com/Homebrew/install/HEAD/install.sh)"
  B=$(ls /opt/homebrew/bin/brew /usr/local/bin/brew 2>/dev/null | head -1)
fi
if [ -z "$B" ]; then echo 'Không cài được Homebrew. Báo lại cho con kèm dòng lỗi ở trên.'; exit 1; fi
"$B" install osslsigncode && echo 'OK: đã cài osslsigncode. Quay lại app, nút Ký sẽ tự sáng.'
"""


def install_tool():
    """macOS: mở Terminal cài osslsigncode (cài cả Homebrew nếu máy chưa có)."""
    if sys.platform != "darwin":
        return False
    d = tempfile.mkdtemp(prefix="dk-")
    sh = os.path.join(d, "cai.sh")
    with open(sh, "w", encoding="utf-8") as f:
        f.write(INSTALL_SH)
    osa = "bash %s" % shlex.quote(sh)
    subprocess.Popen(["osascript", "-e", 'tell application "Terminal" to do script "%s"' % osa.replace('"', '\\"'), "-e", 'tell application "Terminal" to activate'])
    STATE["installing"] = time.time()
    return True


def pick_folder():
    """Hộp chọn thư mục của hệ điều hành; trả đường dẫn, rỗng nếu Sư bấm Huỷ."""
    try:
        if sys.platform == "darwin":
            scr = 'tell application "System Events"\nactivate\nset f to choose folder with prompt "Chọn nơi lưu bản sao lưu khoá"\nend tell\nreturn POSIX path of f'
            r = subprocess.run(["osascript", "-e", scr], capture_output=True, text=True, timeout=600)
        elif os.name == "nt":
            ps = "Add-Type -AssemblyName System.Windows.Forms; $f=New-Object System.Windows.Forms.Form; $f.TopMost=$true; $f.ShowInTaskbar=$false; $f.Opacity=0; $f.StartPosition='CenterScreen'; $f.Show(); $f.Activate(); $d=New-Object System.Windows.Forms.FolderBrowserDialog; $d.Description='Chọn thư mục'; if($d.ShowDialog($f) -eq 'OK'){[Console]::OutputEncoding=[Text.Encoding]::UTF8; $d.SelectedPath}"
            r = subprocess.run(["powershell", "-NoProfile", "-STA", "-Command", ps], capture_output=True, text=True, encoding="utf-8", errors="replace", timeout=600)
        elif shutil.which("zenity"):
            r = subprocess.run(["zenity", "--file-selection", "--directory"], capture_output=True, text=True, timeout=600)
        else:
            return ""
        return r.stdout.strip() if r.returncode == 0 else ""
    except Exception:
        return ""


def parse_log():
    if not os.path.exists(LOGFILE):
        return None
    with open(LOGFILE, encoding="utf-8", errors="replace") as f:
        lines = [l.rstrip("\n") for l in f if l.strip()]
    err = [l for l in lines if l.startswith("DỪNG")]
    done = any(l.startswith("XONG") or l.startswith("OK 6/6") for l in lines)
    return {"lines": lines, "state": "error" if err else ("done" if done else "running")}


def state():
    have = os.path.exists(PFX)
    thumb = ""
    if have and os.path.exists(CER):
        thumb = hashlib.sha1(open(CER, "rb").read()).hexdigest().upper()
    files = []
    if os.path.isdir(IN):
        for n in sorted(os.listdir(IN)):
            if n.lower().endswith((".exe", ".msi")):
                files.append({"name": n, "size": os.path.getsize(os.path.join(IN, n))})
    signed = ""
    mb = os.path.join(OUT, "ma-bam-sau-ky.txt")
    if os.path.exists(mb):
        signed = open(mb, encoding="utf-8").read().strip()
    job = STATE["job"]
    res = parse_log() if job else None
    status = "idle"
    if job:
        status = res["state"] if res else "running"
        if status == "running" and time.time() - STATE["started"] > 900:
            status = "error"
            res = {"lines": ["DỪNG: quá 15 phút chưa thấy kết quả. Xem cửa sổ Terminal."], "state": "error"}
    return {"haveKey": have, "thumb": thumb, "backup": read_json(BACKUP_INFO, None), "files": files, "signed": signed,
            "job": job, "status": status, "lines": (res or {}).get("lines", []), "volumes": volumes(), "needTool": need_tool(),
            "installing": bool(STATE.get("installing")) and need_tool() is not None and time.time() - STATE["installing"] < 1800,
            "reviewUrl": REVIEW_URL, "platform": sys.platform,
            "intelMac": sys.platform == "darwin" and platform.machine() != "arm64"}


def clean_password_file():
    d = tempfile.mkdtemp(prefix="dk-")
    return os.path.join(d, "pw")


def launch(kind, args, password=None):
    """Mở Terminal chạy ky_dhammakey.py; mật khẩu (nếu có) qua tệp 0600."""
    os.makedirs(OUT, exist_ok=True)
    if os.path.exists(LOGFILE):
        os.remove(LOGFILE)
    env = dict(os.environ)
    if password is not None:
        pwf = clean_password_file()
        fd = os.open(pwf, os.O_WRONLY | os.O_CREAT | os.O_EXCL, 0o600)
        with os.fdopen(fd, "w", encoding="utf-8") as f:
            f.write(password)
        env["DK_PWFILE"] = pwf
    cmd = [sys.executable, os.path.join(HERE, "ky_dhammakey.py")] + ([kind] if kind != "ky" else []) + args
    if sys.platform == "darwin":
        sh = "cd %s && %s%s; echo; echo 'Xong. Đóng cửa sổ này được.'" % (
            shlex.quote(HERE), ("DK_PWFILE=%s " % shlex.quote(env["DK_PWFILE"])) if "DK_PWFILE" in env else "", " ".join(shlex.quote(c) for c in cmd))
        osa = sh.replace("\\", "\\\\").replace('"', '\\"')
        subprocess.Popen(["osascript", "-e", 'tell application "Terminal" to do script "%s"' % osa, "-e", 'tell application "Terminal" to activate'])
    elif os.name == "nt":
        subprocess.Popen(cmd, env=env, cwd=HERE, creationflags=getattr(subprocess, "CREATE_NEW_CONSOLE", 0))
    else:
        term = shutil.which("x-terminal-emulator") or shutil.which("gnome-terminal") or shutil.which("xterm")
        if term:
            subprocess.Popen([term, "-e"] + cmd, env=env, cwd=HERE)
        else:
            subprocess.Popen(cmd, env=env, cwd=HERE)
    STATE["job"] = kind
    STATE["started"] = time.time()


def open_path(what):
    target = {"tra-ve": OUT, "github": REVIEW_URL}[what]
    if what == "tra-ve":
        os.makedirs(OUT, exist_ok=True)
    if sys.platform == "darwin":
        subprocess.Popen(["open", target])
    elif os.name == "nt":
        os.startfile(target)  # noqa
    else:
        subprocess.Popen(["xdg-open", target])


class H(http.server.BaseHTTPRequestHandler):
    def log_message(self, *a):
        pass

    def _ok_host(self):
        return self.headers.get("Host", "") in ("127.0.0.1:%d" % STATE["port"], "localhost:%d" % STATE["port"])

    def _json(self, obj, code=200):
        b = json.dumps(obj, ensure_ascii=False).encode()
        self.send_response(code)
        self.send_header("Content-Type", "application/json; charset=utf-8")
        self.send_header("Cache-Control", "no-store")
        self.send_header("Content-Length", str(len(b)))
        self.end_headers()
        self.wfile.write(b)

    def _auth(self):
        if not self._ok_host() or self.headers.get("X-Token") != TOKEN:
            self._json({"error": "không được phép"}, 403)
            return False
        return True

    def do_GET(self):
        u = urllib.parse.urlparse(self.path)
        if not self._ok_host():
            return self._json({"error": "không được phép"}, 403)
        if u.path == "/":
            if urllib.parse.parse_qs(u.query).get("t", [""])[0] != TOKEN:
                return self._json({"error": "thiếu mã phiên"}, 403)
            b = open(os.path.join(HERE, "signer_app.html"), "rb").read().replace(b"__TOKEN__", TOKEN.encode())
            self.send_response(200)
            self.send_header("Content-Type", "text/html; charset=utf-8")
            self.send_header("Cache-Control", "no-store")
            self.send_header("Content-Security-Policy", "default-src 'self'; style-src 'unsafe-inline'; script-src 'unsafe-inline'; connect-src 'self'")
            self.send_header("Content-Length", str(len(b)))
            self.end_headers()
            self.wfile.write(b)
            return
        if u.path == "/api/state" and self._auth():
            STATE["last_seen"] = time.time()
            return self._json(state())
        if not u.path.startswith("/api/"):
            self._json({"error": "không có"}, 404)

    def do_POST(self):
        if not self._auth():
            return
        u = urllib.parse.urlparse(self.path)
        n = int(self.headers.get("Content-Length") or 0)
        try:
            if u.path in ("/api/upload", "/api/upload-key"):
                if n <= 0 or n > MAX_UPLOAD:
                    return self._json({"error": "tệp rỗng hoặc quá lớn"}, 400)
                name = os.path.basename(urllib.parse.parse_qs(u.query).get("name", [""])[0])
                if u.path == "/api/upload":
                    if not name.lower().endswith((".exe", ".msi")):
                        return self._json({"error": "chỉ nhận .exe hoặc .msi"}, 400)
                    os.makedirs(IN, exist_ok=True)
                    for old in os.listdir(IN):
                        if old.lower().endswith((".exe", ".msi")):
                            os.remove(os.path.join(IN, old))
                    dst = os.path.join(IN, name)
                else:
                    if not name.lower().endswith((".pfx", ".p12")):
                        return self._json({"error": "chỉ nhận tệp khoá .pfx"}, 400)
                    dst = os.path.join(tempfile.mkdtemp(prefix="dk-key-"), name)
                left = n
                with open(dst, "wb") as f:
                    while left:
                        chunk = self.rfile.read(min(1 << 20, left))
                        if not chunk:
                            break
                        f.write(chunk)
                        left -= len(chunk)
                return self._json({"ok": True, "path": dst, "name": name})
            body = json.loads(self.rfile.read(n) or b"{}")
            if u.path == "/api/genpw":
                a = "23456789abcdefghjkmnpqrstuvwxyz"
                return self._json({"password": "-".join("".join(secrets.choice(a) for _ in range(5)) for _ in range(5))})
            if u.path == "/api/job":
                k = body.get("kind")
                pw = body.get("password")
                if k == "tao":
                    if not pw or len(pw) < 8:
                        return self._json({"error": "Mật khẩu cần từ 8 ký tự."}, 400)
                    ten = "".join(c for c in str(body.get("ten") or "DhammaWare") if c.isalnum() or c in " -_")[:40] or "DhammaWare"
                    nam = str(int(body.get("nam") or 10))
                    launch("tao", ["TEN=" + ten, "NAM=" + nam], pw)
                elif k == "ky":
                    if not pw:
                        return self._json({"error": "Gõ mật khẩu khoá."}, 400)
                    if not state()["files"]:
                        return self._json({"error": "Chưa có bộ cài. Thả tệp vào ô trên."}, 400)
                    launch("ky", [], pw)
                elif k == "nhap":
                    p = body.get("path")
                    if not pw or not p or not os.path.exists(p):
                        return self._json({"error": "Chọn tệp sao lưu và gõ mật khẩu của nó."}, 400)
                    launch("nhap", [p], pw)
                elif k == "sao-luu":
                    d = body.get("dest")
                    if not d or not os.path.isdir(d):
                        return self._json({"error": "usb"}, 400)
                    launch("sao-luu", [d])
                elif k == "cai-tool":
                    if not install_tool():
                        return self._json({"error": "Máy này cài osslsigncode bằng trình quản lý gói của hệ điều hành."}, 400)
                elif k == "xuat-cer":
                    d = os.path.join(os.path.expanduser("~"), "Desktop")
                    launch("xuat-cer", [d if os.path.isdir(d) else os.path.expanduser("~")])
                else:
                    return self._json({"error": "việc lạ"}, 400)
                return self._json({"ok": True})
            if u.path == "/api/pick-folder":
                return self._json({"path": pick_folder()})
            if u.path == "/api/ack":
                info = read_json(BACKUP_INFO, None)
                if info:
                    info["da_doc"] = True
                    with open(BACKUP_INFO, "w", encoding="utf-8") as f:
                        json.dump(info, f)
                STATE["job"] = None
                return self._json({"ok": True})
            if u.path == "/api/reset":
                STATE["job"] = None
                return self._json({"ok": True})
            if u.path == "/api/open":
                open_path(body.get("what"))
                return self._json({"ok": True})
            self._json({"error": "không có"}, 404)
        except Exception as e:  # lỗi cục bộ, không ghi mật khẩu
            self._json({"error": "lỗi: " + type(e).__name__}, 500)


def main():
    srv = http.server.ThreadingHTTPServer(("127.0.0.1", 0), H)
    STATE["port"] = srv.server_address[1]
    url = "http://127.0.0.1:%d/?t=%s" % (STATE["port"], TOKEN)
    threading.Thread(target=srv.serve_forever, daemon=True).start()
    print("Ký số DhammaKey đang mở trong trình duyệt. Đóng cửa sổ trình duyệt thì chương trình này tự dừng.")
    print(url)
    webbrowser.open(url)
    while time.time() - STATE["last_seen"] < 120:  # trang gọi mỗi 2 giây; im quá 2 phút là đã đóng
        time.sleep(2)
    srv.shutdown()


if __name__ == "__main__":
    main()
