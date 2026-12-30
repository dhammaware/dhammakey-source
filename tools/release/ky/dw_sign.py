#!/usr/bin/env python3
# SPDX-FileCopyrightText: 2026 Devamanussānaṃ
# SPDX-License-Identifier: PolyForm-Noncommercial-1.0.0
# Copyright (C) 2026 Devamanussānaṃ. See LICENSE.
"""Lõi ký chung của DhammaWare (bước K1): kho khoá Ed25519 mã hoá bằng mật khẩu, ký và kiểm bản kê vá,
sao lưu .dwkey, tự nhận diện tệp. Dùng lại Ed25519 của dk_patch.py (không viết lại).

Không có kết nối mạng. Khoá bí mật không bao giờ được in ra, không ghi nhật ký. Chưa có giao diện (bước K2 trở đi).
"""
import base64, hashlib, json, os, sys, time
sys.path.insert(0, os.path.join(os.path.dirname(os.path.abspath(__file__)), ".."))
import dk_patch as _ed  # Ed25519 + sha256_file dùng chung với công cụ dựng bản vá

from cryptography.hazmat.primitives.ciphers.aead import AESGCM
from cryptography.hazmat.primitives.kdf.scrypt import Scrypt  # Python của macOS (LibreSSL) không có hashlib.scrypt

MAGIC = b"DWKEY1\n"
# Khoá công khai đã công bố (nhúng trong ứng dụng). Dùng để chặn nhận nhầm khoá lạ.
KNOWN = {
    "dhammakey": "Cb7j1EXtcf3pd4MWoEOyxzEqtGFx3hJGSR3DKMIMq0k=",
    "sampajanna": "ZchR2jcz6HXp7Y5HdQp/PzJkvs6OCx2lb3QS2Qqk1yo=",  # khoá Sampajañña mới (Sư cung cấp 10/12/2026, sinh trên Surface)
}
APPS = tuple(KNOWN)


class SignError(Exception):
    pass


def default_dir():
    return os.path.join(os.path.expanduser("~"), ".dhammaware-ky", "khoa")


def _kdf(password, salt):
    if not password:
        raise SignError("mật khẩu rỗng")
    return Scrypt(salt=salt, length=32, n=2 ** 15, r=8, p=1).derive(password.encode("utf-8"))


def _seal(password, plain, aad):
    salt, nonce = os.urandom(16), os.urandom(12)
    ct = AESGCM(_kdf(password, salt)).encrypt(nonce, plain, aad)
    return {"salt": base64.b64encode(salt).decode(), "nonce": base64.b64encode(nonce).decode(), "ct": base64.b64encode(ct).decode()}


def _open(password, box, aad):
    try:
        key = _kdf(password, base64.b64decode(box["salt"]))
        return AESGCM(key).decrypt(base64.b64decode(box["nonce"]), base64.b64decode(box["ct"]), aad)
    except SignError:
        raise
    except Exception:
        raise SignError("sai mật khẩu hoặc tệp hỏng")


def _b64(b):
    return base64.b64encode(b).decode()


def fingerprint(pub_b64):
    return hashlib.sha256(base64.b64decode(pub_b64)).hexdigest()[:16]


def _public_of(seed):
    return _b64(_ed._raw_pub(_ed.Ed25519PrivateKey.from_private_bytes(seed)))


def _key_path(store, app):
    if app not in APPS:
        raise SignError("ứng dụng không hợp lệ: " + str(app))
    return os.path.join(store, app + ".dwk")


def _write_private(path, data):
    os.makedirs(os.path.dirname(path), exist_ok=True)
    tmp = path + ".tmp"
    fd = os.open(tmp, os.O_WRONLY | os.O_CREAT | os.O_TRUNC, 0o600)
    with os.fdopen(fd, "wb") as f:
        f.write(data)
    os.replace(tmp, path)


def _store(store, app, seed, password):
    pub = _public_of(seed)
    rec = {"v": 1, "app": app, "kind": "ed25519", "public": pub, "created": time.strftime("%Y-%m-%d")}
    rec.update(_seal(password, seed, (app + pub).encode()))
    _write_private(_key_path(store, app), json.dumps(rec, indent=1).encode())
    return pub


def list_keys(store=None):
    """Thông tin công khai của từng khoá có trong kho (không cần mật khẩu)."""
    store = store or default_dir()
    out = {}
    for app in APPS:
        p = _key_path(store, app)
        if os.path.exists(p):
            r = json.load(open(p, encoding="utf-8"))
            out[app] = {"public": r["public"], "fingerprint": fingerprint(r["public"]), "created": r.get("created", ""),
                        "matches_embedded": r["public"] == KNOWN[app], "path": p}
    return out


def generate(app, password, store=None):
    store = store or default_dir()
    if os.path.exists(_key_path(store, app)):
        raise SignError("đã có khoá " + app + "; không ghi đè")
    return _store(store, app, os.urandom(32), password)


def import_secret_file(app, path, password, store=None, allow_unknown=False):
    """Nhập tệp khoá bí mật chữ trơn (dk_patch/sj_patch keygen). Chỉ nhận khi khớp khoá đã công bố."""
    store = store or default_dir()
    if os.path.exists(_key_path(store, app)):
        raise SignError("đã có khoá " + app + "; không ghi đè")
    seed = _read_secret_text(path)
    if seed is None:
        raise SignError("tệp không phải khoá bí mật Ed25519 (một dòng base64, 32 byte)")
    pub = _public_of(seed)
    if pub != KNOWN[app] and not allow_unknown:
        raise SignError("khoá lạ: khoá công khai suy ra không khớp khoá đã công bố của " + app)
    return _store(store, app, seed, password)


def _read_secret_text(path):
    try:
        t = open(path, "r", encoding="ascii").read().strip()
        raw = base64.b64decode(t, validate=True)
        return raw if len(raw) == 32 else None
    except Exception:
        return None


def _unlock(app, password, store):
    p = _key_path(store, app)
    if not os.path.exists(p):
        raise SignError("chưa có khoá " + app + " trên máy này")
    r = json.load(open(p, encoding="utf-8"))
    return _open(password, r, (app + r["public"]).encode()), r["public"]


def manifest_info(path):
    try:
        m = json.load(open(path, encoding="utf-8"))
    except Exception:
        raise SignError("bản kê không đọc được (JSON sai)")
    app = m.get("app")
    if app not in APPS:
        raise SignError("bản kê không ghi ứng dụng hợp lệ (trường app)")
    return {"app": app, "platform": m.get("platform"), "version": m.get("version") or m.get("to"), "build": m.get("build"), "manifest": m}


def check_obj(manifest_path, obj_dir):
    m = manifest_info(manifest_path)["manifest"]
    bad = []
    for e in list(m.get("core", [])) + list(m.get("files", [])):
        p = os.path.join(obj_dir, e["sha256"][:2], e["sha256"])
        if not os.path.exists(p) or _ed.sha256_file(p) != e["sha256"] or os.path.getsize(p) != e["size"]:
            bad.append(e["path"])
    return bad


def sign_manifest(app, manifest_path, password, store=None, obj_dir=None, out_dir=None):
    """Ký đúng các byte của bản kê. Chặn khi bản kê thuộc ứng dụng khác khoá; kiểm obj nếu có; kiểm lại chữ ký."""
    store = store or default_dir()
    info = manifest_info(manifest_path)
    if info["app"] != app:
        raise SignError("bản kê của '%s' nhưng đang chọn khoá '%s': dừng, không ký" % (info["app"], app))
    if obj_dir:
        bad = check_obj(manifest_path, obj_dir)
        if bad:
            raise SignError("obj thiếu hoặc sai mã băm: " + ", ".join(bad[:5]))
    seed, pub = _unlock(app, password, store)
    data = open(manifest_path, "rb").read()
    sig = _ed.Ed25519PrivateKey.from_private_bytes(seed).sign(data)
    if not verify_bytes(pub, data, sig):
        raise SignError("kiểm lại chữ ký thất bại; không ghi")
    out = os.path.join(out_dir or os.path.dirname(os.path.abspath(manifest_path)), os.path.basename(manifest_path) + ".sig")
    open(out, "w").write(_b64(sig) + "\n")
    return out


def verify_bytes(pub_b64, data, sig):
    try:
        _ed.Ed25519PublicKey.from_public_bytes(base64.b64decode(pub_b64)).verify(sig, data)
        return True
    except _ed.InvalidSignature:
        return False


def verify_file(manifest_path, sig_path, pub_b64):
    sig = base64.b64decode(open(sig_path).read().strip())
    return verify_bytes(pub_b64, open(manifest_path, "rb").read(), sig)


def backup(store, password, dest_dir, store_password_check=None):
    """Gói mọi khoá (vẫn đang mã hoá bằng mật khẩu kho) vào một tệp .dwkey, mã hoá thêm bằng mật khẩu sao lưu."""
    bundle = {}
    for app in APPS:
        p = _key_path(store, app)
        if os.path.exists(p):
            bundle[app] = json.load(open(p, encoding="utf-8"))
    if not bundle:
        raise SignError("kho trống, không có gì để sao lưu")
    plain = json.dumps(bundle, sort_keys=True).encode()
    box = _seal(password, plain, MAGIC)
    # tên tệp tự nói rõ: loại việc, ứng dụng, máy, ngày giờ
    may = {"darwin": "Mac", "win32": "Windows"}.get(sys.platform, "Linux")
    ten = {"dhammakey": "DhammaKey", "sampajanna": "Sampajanna"}
    path = os.path.join(dest_dir, "SaoLuu-KhoaKy_%s_%s_%s.dwkey" % ("+".join(ten.get(a, a) for a in bundle), may, time.strftime("%Y-%m-%d-%H%M")))
    _write_private(path, MAGIC + json.dumps(box).encode())
    return path


def _read_backup(path, password):
    raw = open(path, "rb").read()
    if not raw.startswith(MAGIC):
        raise SignError("không phải tệp .dwkey")
    return json.loads(_open(password, json.loads(raw[len(MAGIC):]), MAGIC))


def test_restore(path, password, store_password, apps=None):
    """Mở bản sao lưu, ký thử một dòng với từng khoá, kiểm bằng khoá công khai. Trả danh sách ứng dụng đạt."""
    ok = []
    for app, rec in _read_backup(path, password).items():
        if apps and app not in apps:
            continue
        seed = _open(store_password, rec, (app + rec["public"]).encode())
        msg = b"dw-test-restore"
        sig = _ed.Ed25519PrivateKey.from_private_bytes(seed).sign(msg)
        if verify_bytes(rec["public"], msg, sig):
            ok.append(app)
    return ok


def restore(path, password, store=None, overwrite=False):
    store = store or default_dir()
    done = []
    for app, rec in _read_backup(path, password).items():
        if os.path.exists(_key_path(store, app)) and not overwrite:
            continue
        _write_private(_key_path(store, app), json.dumps(rec, indent=1).encode())
        done.append(app)
    return done


def detect(path):
    """Nhận diện tệp theo nội dung. Trả (loại, mô tả) hoặc ("khong-ro", lý do). Không bao giờ đoán."""
    if os.path.isdir(path):
        subs = [n for n in os.listdir(path)]
        if subs and all(len(n) == 2 and all(c in "0123456789abcdef" for c in n) for n in subs):
            return ("obj", "kho tệp của bản vá")
        return ("khong-ro", "thư mục không phải obj/")
    try:
        head = open(path, "rb").read(4096)
    except OSError:
        return ("khong-ro", "không đọc được")
    if head.startswith(MAGIC):
        return ("sao-luu", "bản sao lưu kho khoá (.dwkey)")
    if head[:8] == b"\xd0\xcf\x11\xe0\xa1\xb1\x1a\xe1" and path.lower().endswith(".msi"):
        return ("bo-cai-windows", "bộ cài Windows (.msi)")
    if head[:2] == b"MZ" and path.lower().endswith(".exe"):
        return ("bo-cai-windows", "bộ cài Windows (.exe)")
    if head[:1] == b"\x30" and path.lower().endswith((".pfx", ".p12")):
        return ("chung-thu-windows", "chứng thư Windows kèm khoá (PKCS#12)")
    if b"BEGIN CERTIFICATE" in head or (head[:1] == b"\x30" and path.lower().endswith(".cer")):
        return ("chung-thu-cong-khai", "chứng thư công khai")
    try:
        text = head.decode("utf-8")
    except UnicodeDecodeError:
        return ("khong-ro", "không nhận ra")
    t = text.strip()
    if t.startswith("{"):
        try:
            i = manifest_info(path)
            return ("ban-ke", "bản kê vá chưa ký của %s (%s)" % (i["app"], i["platform"]))
        except SignError as e:
            return ("khong-ro", str(e))
    try:
        raw = base64.b64decode(t, validate=True)
    except Exception:
        return ("khong-ro", "không nhận ra")
    if len(raw) == 64:
        return ("chu-ky", "chữ ký Ed25519 của một bản kê")
    if len(raw) == 32:
        pub = _public_of(raw)
        for app, k in KNOWN.items():
            if pub == k:  # nhận theo nội dung, không cần đúng tên tệp
                return ("khoa-bi-mat", "khoá bí mật của " + app)
        if path.lower().endswith((".secret",)) or os.path.basename(path).startswith("khoa-bi-mat"):
            return ("khoa-la", "khoá bí mật lạ: không khớp khoá đã công bố")
        for app, k in KNOWN.items():
            if t == k:
                return ("khoa-cong-khai", "khoá công khai của " + app)
        return ("khoa-cong-khai", "khoá công khai (không có trong danh sách đã công bố)")
    return ("khong-ro", "không nhận ra")
