# SPDX-FileCopyrightText: 2026 Devamanussānaṃ
# SPDX-License-Identifier: PolyForm-Noncommercial-1.0.0
# Copyright (C) 2026 Devamanussānaṃ. See LICENSE.
"""Thử máy chủ cục bộ của app (không mở trình duyệt, không Terminal). Chạy: python3 -I tools/release/ky/test_dw_app.py"""
import http.server, json, os, shutil, subprocess, sys, tempfile, threading, unittest, urllib.request
HERE = os.path.dirname(os.path.abspath(__file__))
T = tempfile.mkdtemp()
os.environ["HOME"] = T; os.environ["USERPROFILE"] = T; os.environ["DW_KHOA_DIR"] = os.path.join(T, ".dhammaware-ky", "khoa")
sys.path.insert(0, HERE)
import dw_app as A, dw_sign as D


def call(base, path, body=None, tok=None, host=None):
    req = urllib.request.Request(base + path, data=None if body is None else json.dumps(body).encode(), headers={"X-Token": tok or A.TOKEN, **({"Host": host} if host else {})})
    try:
        return json.load(urllib.request.urlopen(req)), 200
    except urllib.error.HTTPError as e:
        return json.load(e), e.code


class T_(unittest.TestCase):
    @classmethod
    def setUpClass(cls):
        cls.srv = http.server.ThreadingHTTPServer(("127.0.0.1", 0), A.H); A.STATE["port"] = cls.srv.server_address[1]
        threading.Thread(target=cls.srv.serve_forever, daemon=True).start(); cls.b = "http://127.0.0.1:%d" % A.STATE["port"]

    @classmethod
    def tearDownClass(cls):
        cls.srv.shutdown(); shutil.rmtree(T, ignore_errors=True)

    def test_flow(self):
        # khoá cũ dạng chữ trơn trong ~/DhammaWare-khoa; bản thử coi khoá này là khoá đã công bố
        kd = os.path.join(T, "DhammaWare-khoa"); os.makedirs(kd)
        sec, pub = os.path.join(kd, "sampajanna-patch.secret"), os.path.join(kd, "sampajanna-patch.public")
        subprocess.run([sys.executable, "-I", os.path.join(HERE, "..", "dk_patch.py"), "keygen", sec, pub], capture_output=True, check=True)
        D.KNOWN["sampajanna"] = open(pub).read().strip()
        r, c = call(self.b, "/api/find-old", {}); self.assertEqual(c, 200)
        self.assertIn(("khoa-bi-mat", "khoá bí mật của sampajanna"), [(f["kind"], f["desc"]) for f in r["found"]])
        r, c = call(self.b, "/api/import", {"app": "sampajanna", "path": sec, "password": "mật-khẩu-1"}); self.assertEqual(c, 200)
        self.assertEqual(r["public"], D.KNOWN["sampajanna"])
        st, _ = call(self.b, "/api/state"); self.assertTrue(st["keys"]["sampajanna"]["matches_embedded"]); self.assertEqual(st["needMigrate"], ["dhammakey"])
        r, c = call(self.b, "/api/generate", {"app": "dhammakey", "password": "mật-khẩu-2"}); self.assertEqual(c, 200)
        # thư mục bản vá: một bản kê Sampajañña có obj đúng, một bản kê DhammaKey (phải bị bỏ qua khi chọn Sampajañña)
        pd = os.path.join(T, "bv"); os.makedirs(os.path.join(pd, "obj")); import hashlib
        data = b"xyz"; hh = hashlib.sha256(data).hexdigest(); os.makedirs(os.path.join(pd, "obj", hh[:2])); open(os.path.join(pd, "obj", hh[:2], hh), "wb").write(data)
        json.dump({"app": "sampajanna", "platform": "sampajanna-win-x64", "from": "0.1.0", "to": "0.1.1", "files": [{"path": "a", "sha256": hh, "size": 3}]}, open(os.path.join(pd, "Sampajanna-0.1.1-sampajanna-win-x64-patch.json"), "w"))
        json.dump({"app": "dhammakey", "platform": "win-x64", "version": "0.4.2", "core": [], "files": []}, open(os.path.join(pd, "patch-win-x64.json"), "w"))
        A.ALLOWED.add(pd)
        r, c = call(self.b, "/api/inspect-folder", {"path": pd}); self.assertTrue(all(i["obj_ok"] for i in r["items"]))
        r, c = call(self.b, "/api/sign", {"app": "sampajanna", "path": pd, "password": "sai"}); self.assertEqual(c, 400)
        r, c = call(self.b, "/api/sign", {"app": "sampajanna", "path": pd, "password": "mật-khẩu-1"}); self.assertEqual(c, 200)
        self.assertEqual([("sig" in x) for x in r["results"]].count(True), 1)  # bản kê DhammaKey bị bỏ qua
        r, c = call(self.b, "/api/verify", {"path": pd}); self.assertEqual({x["name"]: x["ok"] for x in r["results"]}["Sampajanna-0.1.1-sampajanna-win-x64-patch.json"], True)
        # sao lưu + thử khôi phục
        bd = os.path.join(T, "usb"); os.makedirs(bd); A.ALLOWED.add(bd)
        r, c = call(self.b, "/api/backup", {"dest": bd, "password": "sao-luu-1"}); self.assertEqual(c, 200); A.ALLOWED.add(r["path"])
        r2, c = call(self.b, "/api/test-restore", {"path": r["path"], "password": "sao-luu-1", "store_password": "mật-khẩu-1"})
        self.assertEqual(c, 400)  # hai khoá có hai mật khẩu khác nhau: thử khôi phục với một mật khẩu kho phải báo lỗi, không coi là đạt

    def test_discard_unknown_key(self):
        st, _ = call(self.b, "/api/state")
        if "dhammakey" in st["keys"]:
            r, c = call(self.b, "/api/discard-key", {"app": "dhammakey"}); self.assertEqual(c, 200)
            st, _ = call(self.b, "/api/state"); self.assertNotIn("dhammakey", st["keys"])
        r, c = call(self.b, "/api/discard-key", {"app": "dhammakey"}); self.assertEqual(c, 400)

    def test_status(self):
        r, c = call(self.b, "/api/status", {"app": "dhammakey"}); self.assertEqual(c, 200)
        self.assertIn("dhammakey", json.dumps(r))

    def test_backup_test_needs_key(self):
        r, c = call(self.b, "/api/backup-test", {"app": "sampajanna", "dest": tempfile.mkdtemp(), "password": "sao-luu-1", "store_password": "x"})
        self.assertIn(c, (400, 404))

    def test_forgot_password_needs_plain_key(self):
        st, _ = call(self.b, "/api/state")
        if "sampajanna" in st["keys"] and st["keys"]["sampajanna"]["matches_embedded"]:
            r, c = call(self.b, "/api/discard-key", {"app": "sampajanna"}); self.assertEqual(c, 400)  # không có forgot: giữ khoá
            r, c = call(self.b, "/api/discard-key", {"app": "sampajanna", "forgot": True}); self.assertEqual(c, 200)  # còn tệp khoá cũ: cho cất lại
            st, _ = call(self.b, "/api/state"); self.assertNotIn("sampajanna", st["keys"])

    def test_accept_new_key(self):
        pw = "mật-khẩu-mới-1"
        st, _ = call(self.b, "/api/state")
        if "dhammakey" in st["keys"]:
            call(self.b, "/api/discard-key", {"app": "dhammakey", "forgot": True})
        r, c = call(self.b, "/api/generate", {"app": "dhammakey", "password": pw}); self.assertEqual(c, 200)
        r, c = call(self.b, "/api/status", {"app": "dhammakey"}); self.assertEqual(c, 200)
        self.assertFalse(r["key"]["matches_embedded"]); self.assertFalse(r["key"]["accepted"]); self.assertTrue(r["key"]["fingerprint"])
        r, c = call(self.b, "/api/accept-key", {"app": "dhammakey"}); self.assertEqual(c, 200); self.assertTrue(r["fingerprint"])
        r, c = call(self.b, "/api/status", {"app": "dhammakey"}); self.assertTrue(r["key"]["accepted"])
        r, c = call(self.b, "/api/discard-key", {"app": "dhammakey"}); self.assertEqual(c, 200)
        r, c = call(self.b, "/api/status", {"app": "dhammakey"}); self.assertIsNone(r["key"])

    def test_genpw_lengths(self):
        for kind, n in (("khoa", 25), ("sao-luu", 30), ("chung-thu", 16)):
            r, c = call(self.b, "/api/genpw", {"kind": kind}); self.assertEqual(c, 200)
            self.assertEqual(r["length"], n); self.assertEqual(len(r["password"].replace("-", "")), n)
            self.assertFalse(set(r["password"]) & set("01ilo"))

    def test_security(self):
        r, c = call(self.b, "/api/state", tok="sai"); self.assertEqual(c, 403)
        r, c = call(self.b, "/api/state", host="evil.example"); self.assertEqual(c, 403)
        r, c = call(self.b, "/api/import", {"app": "dhammakey", "path": "/etc/passwd", "password": "12345678"}); self.assertEqual(c, 400)
        r, c = call(self.b, "/api/open", {"path": "/etc"}); self.assertEqual(c, 400)


if __name__ == "__main__":
    unittest.main()
