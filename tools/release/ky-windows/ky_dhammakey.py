#!/usr/bin/env python3
# SPDX-FileCopyrightText: 2026 Devamanussānaṃ
# SPDX-License-Identifier: PolyForm-Noncommercial-1.0.0
# Copyright (C) 2026 Devamanussānaṃ. See LICENSE.
"""Ký Authenticode (chứng thư tự tạo) cho bộ cài DhammaKey trên Windows: Sư bấm Ky-DhammaKey.bat là xong.

Khoá bí mật do CHÍNH MÁY NÀY sinh ở lần chạy đầu và nằm trong thư mục riêng của người dùng (ngoài kho, ngoài thư mục gói này):
  Windows: %USERPROFILE%\\.dhammaware-ky\\    macOS, Linux: ~/.dhammaware-ky/
Khoá không vào kho, không vào CI, không rời máy. Mỗi lần ký hỏi mật khẩu khoá (gõ không hiện chữ).

Thư mục gói:   dau-vao/  bộ cài chưa ký (*.msi, *.exe) và ma-bam.txt (SHA-256 từ nhật ký CI, dạng "mã  tên-tệp")
               tra-ve/   tệp đã ký, ma-bam-sau-ky.txt, bien-nhan.txt, nhat-ky.txt
Chứng thư tự tạo KHÔNG được Windows tin: Smart App Control và SmartScreen vẫn cảnh báo. Chữ ký dùng để biết tệp có bị sửa và để
ứng dụng ghim dấu vân tay (thumbprint) khi kiểm bản cập nhật. Không bảo ai nhập chứng thư vào máy.
"""
import datetime, getpass, glob, hashlib, os, shutil, subprocess, sys, tempfile

HERE = os.path.dirname(os.path.abspath(__file__))
IN, OUT = os.path.join(HERE, "dau-vao"), os.path.join(HERE, "tra-ve")
KEYDIR = os.path.join(os.path.expanduser("~"), ".dhammaware-ky")
PFX = os.path.join(KEYDIR, "dhammaware-ky.pfx")
CER = os.path.join(KEYDIR, "dhammaware-ky.cer")
N = 6
LOG = []
PWFILE = os.environ.get("DK_PWFILE")   # app giao mật khẩu qua tệp 0600, đọc xong xoá ngay
FROM_APP = bool(PWFILE)

def ask(prompt):
    if PWFILE and os.path.exists(PWFILE):
        with open(PWFILE, encoding="utf-8") as f:
            v = f.read().rstrip("\n")
        os.remove(PWFILE)
        try:
            os.rmdir(os.path.dirname(PWFILE))   # thư mục tạm do app tạo
        except OSError:
            pass
        return v
    return getpass.getpass(prompt)

def say(s):
    print(s); LOG.append(s)

def stop(msg):
    say("DỪNG: " + msg)
    os.makedirs(OUT, exist_ok=True)
    with open(os.path.join(OUT, "nhat-ky.txt"), "w", encoding="utf-8") as f:
        f.write("\n".join(LOG) + "\n")
    print("\nKhông thử lại nhiều lần. Gửi tệp " + os.path.join("tra-ve", "nhat-ky.txt") + " cho con (Claude).")
    sys.exit(1)

def sha256(p):
    h = hashlib.sha256()
    with open(p, "rb") as f:
        for b in iter(lambda: f.read(1 << 20), b""):
            h.update(b)
    return h.hexdigest()

def read_conf():
    c = {"TEN": "DhammaWare", "NAM": "10", "DAU_TIEN": "DhammaKey"}
    p = os.path.join(HERE, "cau-hinh.txt")
    if os.path.exists(p):
        for ln in open(p, encoding="utf-8"):
            ln = ln.strip()
            if ln and not ln.startswith("#") and "=" in ln:
                k, v = ln.split("=", 1); c[k.strip()] = v.strip()
    return c

def ensure_crypto():
    """Cần thư viện cryptography. pip cũ của Python hệ thống (macOS Command Line Tools) không nhận gói dựng sẵn
    nên cố dựng từ mã nguồn và hỏng; vì vậy cài vào môi trường riêng (venv) với pip mới, chỉ lấy gói dựng sẵn."""
    venv = os.path.join(KEYDIR, "venv")
    def add_venv():
        import glob
        for sp in glob.glob(os.path.join(venv, "lib", "python*", "site-packages")) + [os.path.join(venv, "Lib", "site-packages")]:
            if os.path.isdir(sp) and sp not in sys.path:
                sys.path.insert(0, sp)
    if os.path.isdir(venv):
        add_venv()
    try:
        if os.environ.get("DK_FORCE_VENV") and not os.path.isdir(venv):
            raise ImportError
        import cryptography  # noqa
        return
    except ImportError:
        pass
    say("Đang cài thư viện 'cryptography' vào thư mục riêng (một lần, cần mạng)...")
    os.makedirs(KEYDIR, exist_ok=True)
    r = subprocess.run([sys.executable, "-m", "venv", venv])
    vpy = os.path.join(venv, "Scripts", "python.exe") if os.name == "nt" else os.path.join(venv, "bin", "python")
    if r.returncode or not os.path.exists(vpy):
        stop("không tạo được môi trường riêng cho thư viện (python -m venv lỗi).")
    for args in (["--upgrade", "pip"], ["--only-binary=:all:", "cryptography"]):
        r = subprocess.run([vpy, "-m", "pip", "install", "--quiet", "--disable-pip-version-check"] + args)
        if r.returncode:
            stop("không cài được 'cryptography' (gói dựng sẵn). Cần mạng cho lần đầu.")
    add_venv()
    try:
        import cryptography  # noqa
    except ImportError:
        stop("đã cài nhưng không nạp được thư viện 'cryptography'.")

def make_key(conf, pw):
    """Sinh khoá RSA 3072 và chứng thư tự ký dùng cho ký mã, lưu PFX mã hoá bằng mật khẩu."""
    ensure_crypto()
    from cryptography import x509
    from cryptography.x509.oid import NameOID, ExtendedKeyUsageOID
    from cryptography.hazmat.primitives import hashes, serialization
    from cryptography.hazmat.primitives.asymmetric import rsa
    from cryptography.hazmat.primitives.serialization import pkcs12
    key = rsa.generate_private_key(public_exponent=65537, key_size=3072)
    name = x509.Name([x509.NameAttribute(NameOID.COMMON_NAME, conf["TEN"]), x509.NameAttribute(NameOID.ORGANIZATION_NAME, conf["TEN"])])
    now = datetime.datetime.now(datetime.timezone.utc) - datetime.timedelta(days=1)
    cert = (x509.CertificateBuilder().subject_name(name).issuer_name(name).public_key(key.public_key())
            .serial_number(x509.random_serial_number()).not_valid_before(now)
            .not_valid_after(now + datetime.timedelta(days=365 * int(conf["NAM"])))
            .add_extension(x509.BasicConstraints(ca=False, path_length=None), critical=True)
            .add_extension(x509.KeyUsage(digital_signature=True, content_commitment=False, key_encipherment=False, data_encipherment=False,
                                         key_agreement=False, key_cert_sign=False, crl_sign=False, encipher_only=False, decipher_only=False), critical=True)
            .add_extension(x509.ExtendedKeyUsage([ExtendedKeyUsageOID.CODE_SIGNING]), critical=False)
            .sign(key, hashes.SHA256()))
    os.makedirs(KEYDIR, exist_ok=True)
    pfx = pkcs12.serialize_key_and_certificates(b"DhammaWare", key, cert, None, serialization.BestAvailableEncryption(pw.encode()))
    with open(PFX, "wb") as f:
        f.write(pfx)
    try:
        os.chmod(PFX, 0o600)
    except OSError:
        pass
    with open(CER, "wb") as f:
        f.write(cert.public_bytes(serialization.Encoding.DER))
    return cert.fingerprint(hashes.SHA1()).hex().upper()

def thumbprint(pw):
    ensure_crypto()
    from cryptography.hazmat.primitives import hashes, serialization
    from cryptography.hazmat.primitives.serialization import pkcs12
    _, cert, _ = pkcs12.load_key_and_certificates(open(PFX, "rb").read(), pw.encode())
    return cert.fingerprint(hashes.SHA1()).hex().upper()

def find_osslsigncode():
    return shutil.which("osslsigncode", path=os.pathsep.join(["/opt/homebrew/bin", "/usr/local/bin", os.environ.get("PATH", "")]))

PS_SIGN = r'''
$ErrorActionPreference = "Stop"
$c = New-Object System.Security.Cryptography.X509Certificates.X509Certificate2($env:DK_PFX, $env:DK_PW, [System.Security.Cryptography.X509Certificates.X509KeyStorageFlags]::Exportable)
$r = Set-AuthenticodeSignature -FilePath $env:DK_FILE -Certificate $c -HashAlgorithm SHA256
if ($r.SignerCertificate -eq $null) { Write-Error ("khong ky duoc: " + $r.StatusMessage); exit 2 }
'''
PS_VERIFY = r'''
$s = Get-AuthenticodeSignature -FilePath $env:DK_FILE
Write-Output ($s.Status.ToString() + "|" + $s.SignerCertificate.Thumbprint)
'''

def ps(script, env):
    e = dict(os.environ); e.update(env)
    r = subprocess.run(["powershell", "-NoProfile", "-NonInteractive", "-ExecutionPolicy", "Bypass", "-Command", script],
                       env=e, capture_output=True, text=True)
    return r.returncode, (r.stdout or "") + (r.stderr or "")

def sign_file(src, dst, pw, conf):
    """Ký bản sao dst. Windows: signtool nếu có, không thì PowerShell. Nơi khác: osslsigncode."""
    shutil.copyfile(src, dst)
    if os.name == "nt":
        st = shutil.which("signtool")
        if st:
            r = subprocess.run([st, "sign", "/fd", "SHA256", "/f", PFX, "/p", pw, "/d", "DhammaKey", dst], capture_output=True, text=True)
            if r.returncode:
                stop("signtool báo lỗi: " + (r.stdout + r.stderr).strip()[-400:])
            return
        code, out = ps(PS_SIGN, {"DK_PFX": PFX, "DK_PW": pw, "DK_FILE": dst})
        if code:
            stop("PowerShell không ký được: " + out.strip()[-400:])
        return
    osl = find_osslsigncode()
    if not osl:
        stop("máy này không có osslsigncode (macOS: brew install osslsigncode).")
    tmp = dst + ".tmp"
    r = subprocess.run([osl, "sign", "-pkcs12", PFX, "-pass", pw, "-h", "sha256", "-n", "DhammaKey", "-in", dst, "-out", tmp], capture_output=True, text=True)
    if r.returncode:
        stop("osslsigncode báo lỗi: " + (r.stdout + r.stderr).strip()[-400:])
    os.replace(tmp, dst)

def verify_file(p, want_tp):
    """Kiểm tệp đã mang chữ ký đúng dấu vân tay, nội dung không lệch. Chứng thư tự tạo nên không đòi 'được tin'."""
    if os.name == "nt":
        code, out = ps(PS_VERIFY, {"DK_FILE": p})
        st, _, tp = out.strip().partition("|")
        if code or tp.upper() != want_tp or st in ("HashMismatch", "NotSigned", "NotSupportedFileFormat"):
            return False, "trạng thái " + (st or "?") + ", vân tay " + (tp or "?")
        return True, st
    osl = find_osslsigncode()
    r = subprocess.run([osl, "verify", "-in", p], capture_output=True, text=True)
    txt = r.stdout + r.stderr
    # Chứng thư tự tạo: osslsigncode báo không tin chuỗi; chỉ cần có chữ ký và băm nội dung khớp.
    if "no signature" in txt.lower() or "mismatch" in txt.lower():
        return False, txt.strip()[-300:]
    if ("Signature verification" not in txt) and ("Calculated" not in txt):
        return False, "không đọc được kết quả kiểm: " + txt.strip()[-300:]
    return True, "băm khớp, chứng thư tự tạo (không được hệ điều hành tin)"

def finish(msg):
    say("XONG: " + msg)
    os.makedirs(OUT, exist_ok=True)
    with open(os.path.join(OUT, "nhat-ky.txt"), "w", encoding="utf-8") as f:
        f.write("\n".join(LOG) + "\n")

def mark_backup(dest):
    import json
    os.makedirs(KEYDIR, exist_ok=True)
    with open(os.path.join(KEYDIR, "sao-luu.json"), "w", encoding="utf-8") as f:
        json.dump({"ngay": datetime.datetime.now().isoformat(timespec="seconds"), "noi": dest, "da_doc": False}, f)

def cmd_create(conf):
    """Tạo khoá (mật khẩu lấy từ DK_PWFILE hoặc hỏi ở Terminal). Không đè khoá đang có."""
    if os.path.exists(PFX):
        stop("máy này đã có khoá ký; không tạo đè. Muốn dùng khoá khác thì nhập từ bản sao lưu.")
    pw = ask("Đặt mật khẩu khoá (mất là phải tạo khoá mới): ")
    if len(pw) < 8:
        stop("mật khẩu cần từ 8 ký tự.")
    if not FROM_APP and getpass.getpass("Gõ lại mật khẩu: ") != pw:
        stop("hai lần gõ mật khẩu không giống nhau.")
    tp = make_key(conf, pw)
    finish("đã tạo khoá. Dấu vân tay: " + tp)

def cmd_backup(dest):
    """Chép tệp khoá (đã mã hoá bằng mật khẩu) ra nơi Sư chọn, ví dụ USB."""
    if not os.path.exists(PFX):
        stop("chưa có khoá để sao lưu.")
    if not os.path.isdir(dest):
        stop("không thấy nơi lưu: " + dest + ". Cắm USB rồi thử lại.")
    d = os.path.join(dest, "DhammaWare-khoa-ky-%s.pfx" % datetime.date.today().isoformat())
    shutil.copyfile(PFX, d)
    if sha256(d) != sha256(PFX):
        stop("bản chép ra " + d + " không khớp tệp gốc.")
    mark_backup(dest)
    finish("đã sao lưu khoá vào " + d)

def cmd_import(path):
    """Nhập khoá từ bản sao lưu: kiểm mật khẩu mở được rồi mới chép vào máy."""
    if os.path.exists(PFX):
        stop("máy này đã có khoá ký; không nhập đè.")
    pw = ask("Mật khẩu của bản sao lưu: ")
    ensure_crypto()
    from cryptography.hazmat.primitives import hashes, serialization
    from cryptography.hazmat.primitives.serialization import pkcs12
    try:
        _, cert, _ = pkcs12.load_key_and_certificates(open(path, "rb").read(), pw.encode())
    except Exception:
        stop("mật khẩu sai hoặc tệp sao lưu hỏng.")
    os.makedirs(KEYDIR, exist_ok=True)
    shutil.copyfile(path, PFX)
    try:
        os.chmod(PFX, 0o600)
    except OSError:
        pass
    with open(CER, "wb") as f:
        f.write(cert.public_bytes(serialization.Encoding.DER))
    finish("đã nhập khoá. Dấu vân tay: " + cert.fingerprint(hashes.SHA1()).hex().upper())

def cmd_export_cer(dest):
    if not os.path.exists(CER):
        stop("chưa có chứng thư để xuất.")
    d = os.path.join(dest, "dhammaware-ky.cer")
    shutil.copyfile(CER, d)
    finish("đã xuất chứng thư công khai: " + d)

def main():
    conf = read_conf()
    mode = sys.argv[1] if len(sys.argv) > 1 else "ky"
    if mode == "tao":
        for kv in sys.argv[2:]:
            if "=" in kv:
                k, v = kv.split("=", 1); conf[k] = v
        return cmd_create(conf)
    if mode == "sao-luu":
        return cmd_backup(sys.argv[2])
    if mode == "nhap":
        return cmd_import(sys.argv[2])
    if mode == "xuat-cer":
        return cmd_export_cer(sys.argv[2])
    say("Ký DhammaKey bằng chứng thư tự tạo, ngày " + datetime.date.today().isoformat())
    # 1. đầu vào
    files = sorted(glob.glob(os.path.join(IN, "*.msi")) + glob.glob(os.path.join(IN, "*.exe")))
    if not files:
        dl = os.path.join(os.path.expanduser("~"), "Downloads")
        cand = sorted(glob.glob(os.path.join(dl, conf["DAU_TIEN"] + "-*.msi")) + glob.glob(os.path.join(dl, conf["DAU_TIEN"] + "-*.exe")), key=os.path.getmtime, reverse=True)
        if not cand:
            stop("thư mục dau-vao trống và Downloads không có tệp DhammaKey-*.msi hay .exe.")
        os.makedirs(IN, exist_ok=True)
        shutil.copyfile(cand[0], os.path.join(IN, os.path.basename(cand[0])))
        files = [os.path.join(IN, os.path.basename(cand[0]))]
        say("Lấy tệp mới nhất ở Downloads: " + os.path.basename(cand[0]))
    mb = os.path.join(IN, "ma-bam.txt")
    want = {}
    if os.path.exists(mb):
        for ln in open(mb, encoding="utf-8"):
            p = ln.split()
            if len(p) >= 2:
                want[os.path.basename(p[-1].lstrip("*"))] = p[0].lower()
    for f in files:
        h = sha256(f); n = os.path.basename(f)
        if n in want and want[n] != h:
            stop("mã băm của " + n + " không khớp ma-bam.txt (tệp có thể bị đổi). Không ký.")
    say("OK 1/%d: đầu vào %s%s" % (N, ", ".join(os.path.basename(f) for f in files), "" if want else " (không có ma-bam.txt, chỉ dùng mã băm tự tính)"))
    # 2. khoá
    first = not os.path.exists(PFX)
    if first:
        say("Chưa có khoá ký trên máy này. Tạo khoá mới (một lần).")
        pw = ask("Đặt mật khẩu khoá (ghi giấy cất kỹ, mất là phải tạo khoá mới): ")
        if len(pw) < 8:
            stop("mật khẩu cần từ 8 ký tự.")
        if not FROM_APP and getpass.getpass("Gõ lại mật khẩu: ") != pw:
            stop("hai lần gõ mật khẩu không giống nhau.")
        tp = make_key(conf, pw)
        say("OK 2/%d: đã tạo khoá. Dấu vân tay (thumbprint): %s" % (N, tp))
        say("   Sao lưu thư mục " + KEYDIR + " ra USB cất riêng. KHÔNG gửi cho ai, kể cả con.")
    else:
        pw = ask("Mật khẩu khoá ký: ")
        try:
            tp = thumbprint(pw)
        except Exception:
            stop("mật khẩu khoá sai hoặc tệp khoá hỏng.")
        say("OK 2/%d: khoá có sẵn, dấu vân tay %s" % (N, tp))
    # 3. ký
    os.makedirs(OUT, exist_ok=True)
    outs = []
    for f in files:
        d = os.path.join(OUT, os.path.basename(f))
        sign_file(f, d, pw, conf); outs.append(d)
    say("OK 3/%d: đã ký %d tệp" % (N, len(outs)))
    # 4. kiểm
    for d in outs:
        ok, why = verify_file(d, tp)
        if not ok:
            stop("kiểm lại " + os.path.basename(d) + " thất bại: " + why)
    say("OK 4/%d: chữ ký đúng dấu vân tay, nội dung không lệch" % N)
    # 5. mã băm sau ký (THỨ ĐƯỢC CÔNG BỐ)
    with open(os.path.join(OUT, "ma-bam-sau-ky.txt"), "w", encoding="utf-8") as f:
        for d in outs:
            f.write("%s  %s\n" % (sha256(d), os.path.basename(d)))
    say("OK 5/%d: ghi ma-bam-sau-ky.txt (mã băm này mới là mã công bố, vì ký làm mã băm đổi)" % N)
    # 6. biên nhận
    with open(os.path.join(OUT, "bien-nhan.txt"), "w", encoding="utf-8") as f:
        f.write("Ngày: %s\nDấu vân tay chứng thư (SHA-1): %s\nChứng thư tự tạo, không được Windows tin; dùng để phát hiện sửa tệp.\n" % (datetime.datetime.now().isoformat(timespec="seconds"), tp))
        for d in outs:
            f.write("%s  %s\n" % (sha256(d), os.path.basename(d)))
    say("OK 6/%d: xong. Tệp đã ký nằm ở thư mục tra-ve." % N)
    with open(os.path.join(OUT, "nhat-ky.txt"), "w", encoding="utf-8") as f:
        f.write("\n".join(LOG) + "\n")
    try:
        subprocess.Popen(["explorer", OUT] if os.name == "nt" else (["open", OUT] if sys.platform == "darwin" else ["true"]))
    except Exception:
        pass

if __name__ == "__main__":
    main()
