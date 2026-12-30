# SPDX-FileCopyrightText: 2026 Devamanussānaṃ
# SPDX-License-Identifier: PolyForm-Noncommercial-1.0.0
# Copyright (C) 2026 Devamanussānaṃ. See LICENSE.
"""Thử lõi dw_sign. Chạy: python3 -I tools/release/ky/test_dw_sign.py"""
import base64, json, os, shutil, subprocess, sys, tempfile, unittest
HERE = os.path.dirname(os.path.abspath(__file__))
sys.path.insert(0, HERE)
import dw_sign as D

DK = os.path.join(HERE, "..", "dk_patch.py")


class T(unittest.TestCase):
    def setUp(self):
        self.t = tempfile.mkdtemp(); self.store = os.path.join(self.t, "khoa")

    def tearDown(self):
        shutil.rmtree(self.t)

    def manifest(self, app="dhammakey"):
        p = os.path.join(self.t, "patch-win-x64.json")
        json.dump({"app": app, "platform": "win-x64", "version": "0.4.2", "build": 23, "core": [], "files": []}, open(p, "w"))
        return p

    def test_rfc8032_vector(self):
        seed = bytes.fromhex("9d61b19deffd5a60ba844af492ec2cc44449c5697b326919703bac031cae7f60")
        self.assertEqual(D._public_of(seed), base64.b64encode(bytes.fromhex("d75a980182b10ab7d54bfed3c964073a0ee172f3daa62325af021a68f707511a")).decode())
        sig = D._ed.Ed25519PrivateKey.from_private_bytes(seed).sign(b"")
        self.assertEqual(sig.hex(), "e5564300c360ac729086e2cc806e828a84877f1eb8e5d974d873e065224901555fb8821590a33bacc61e39701cf9b46bd25bf5f0595bbe24655141438e7a100b")

    def test_sign_then_dk_patch_verifies(self):
        pub = D.generate("dhammakey", "mk-1", self.store)
        m = self.manifest(); sig = D.sign_manifest("dhammakey", m, "mk-1", self.store)
        pf = os.path.join(self.t, "pub"); open(pf, "w").write(pub + "\n")
        r = subprocess.run([sys.executable, "-I", DK, "verify", m, pf, sig], capture_output=True, text=True)
        self.assertEqual(r.stdout.strip(), "OK", r.stderr)
        self.assertTrue(D.verify_file(m, sig, pub))

    def test_wrong_password_and_wrong_app(self):
        D.generate("dhammakey", "a", self.store); D.generate("sampajanna", "a", self.store)
        with self.assertRaises(D.SignError): D.sign_manifest("dhammakey", self.manifest(), "sai", self.store)
        with self.assertRaises(D.SignError): D.sign_manifest("sampajanna", self.manifest("dhammakey"), "a", self.store)

    def test_tamper_fails(self):
        pub = D.generate("dhammakey", "a", self.store); m = self.manifest(); sig = D.sign_manifest("dhammakey", m, "a", self.store)
        open(m, "ab").write(b" ")
        self.assertFalse(D.verify_file(m, sig, pub))

    def test_import_old_secret_matches_only_known(self):
        sec, pub = os.path.join(self.t, "s"), os.path.join(self.t, "p")
        subprocess.run([sys.executable, "-I", DK, "keygen", sec, pub], capture_output=True, check=True)
        with self.assertRaises(D.SignError): D.import_secret_file("dhammakey", sec, "a", self.store)  # khoá lạ
        got = D.import_secret_file("dhammakey", sec, "a", self.store, allow_unknown=True)
        self.assertEqual(got, open(pub).read().strip())
        self.assertFalse(D.list_keys(self.store)["dhammakey"]["matches_embedded"])

    def test_no_overwrite(self):
        D.generate("dhammakey", "a", self.store)
        with self.assertRaises(D.SignError): D.generate("dhammakey", "a", self.store)

    def test_backup_restore(self):
        D.generate("dhammakey", "a", self.store); D.generate("sampajanna", "a", self.store)
        b = D.backup(self.store, "bk", self.t)
        self.assertEqual(sorted(D.test_restore(b, "bk", "a")), ["dhammakey", "sampajanna"])
        with self.assertRaises(D.SignError): D.test_restore(b, "sai", "a")
        s2 = os.path.join(self.t, "may2")
        self.assertEqual(sorted(D.restore(b, "bk", s2)), ["dhammakey", "sampajanna"])
        m = self.manifest(); D.sign_manifest("dhammakey", m, "a", s2)

    def test_key_file_not_plain(self):
        D.generate("dhammakey", "a", self.store)
        raw = open(os.path.join(self.store, "dhammakey.dwk")).read()
        self.assertNotIn("seed", raw); self.assertEqual(oct(os.stat(os.path.join(self.store, "dhammakey.dwk")).st_mode & 0o777), "0o600")

    def test_check_obj(self):
        o = os.path.join(self.t, "obj", "ab"); os.makedirs(o)
        data = b"hello"; h = __import__("hashlib").sha256(data).hexdigest()
        os.makedirs(os.path.join(self.t, "obj", h[:2]), exist_ok=True); open(os.path.join(self.t, "obj", h[:2], h), "wb").write(data)
        p = os.path.join(self.t, "m.json")
        json.dump({"app": "dhammakey", "core": [{"path": "a", "sha256": h, "size": 5}], "files": [{"path": "b", "sha256": "0" * 64, "size": 1}]}, open(p, "w"))
        self.assertEqual(D.check_obj(p, os.path.join(self.t, "obj")), ["b"])

    def test_detect(self):
        sec, pub = os.path.join(self.t, "x.secret"), os.path.join(self.t, "p")
        subprocess.run([sys.executable, "-I", DK, "keygen", sec, pub], capture_output=True, check=True)
        self.assertEqual(D.detect(sec)[0], "khoa-la")
        self.assertEqual(D.detect(pub)[0], "khoa-cong-khai")
        self.assertEqual(D.detect(self.manifest())[0], "ban-ke")
        D.generate("dhammakey", "a", self.store); b = D.backup(self.store, "bk", self.t)
        self.assertEqual(D.detect(b)[0], "sao-luu")
        j = os.path.join(self.t, "r.txt"); open(j, "w").write("xin chào")
        self.assertEqual(D.detect(j)[0], "khong-ro")
        m = self.manifest(); sig = D.sign_manifest("dhammakey", m, "a", self.store)
        self.assertEqual(D.detect(sig)[0], "chu-ky")


if __name__ == "__main__":
    unittest.main()
