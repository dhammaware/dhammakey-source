#!/usr/bin/env python3
# SPDX-FileCopyrightText: 2026 Devamanussānaṃ
# SPDX-License-Identifier: PolyForm-Noncommercial-1.0.0
# Copyright (C) 2026 Devamanussānaṃ. See LICENSE.
"""Dựng bảng dữ liệu nhị phân cho mô-đun Hán (core/src/han) từ nguồn khoan dung.

Nguồn (xem THIRD-PARTY-NOTICES.txt khi đưa bảng thật vào bộ cài):
  - bảng Pinyin dạng Rime (cột: chữ <TAB> pinyin cách âm tiết <TAB> trọng số), vd. rime-pinyin-simp (Apache 2.0);
  - bảng OpenCC STCharacters.txt, STPhrases.txt (Apache 2.0);
  - tuỳ chọn: danh sách thuật ngữ riêng cùng dạng cột (chữ, pinyin, trọng số).
Định dạng đầu ra khớp core/src/han/han.cpp. Chạy lại cho cùng đầu vào phải cho đúng cùng một tệp."""
import argparse, math, struct, sys


def read_rime(path):
    text = open(path, encoding='utf-8').read()
    body = text.split('\n...\n', 1)[1] if '\n...\n' in text else text
    for line in body.splitlines():
        if not line.strip() or line.startswith('#'):
            continue
        cols = line.split('\t')
        if len(cols) < 2:
            continue
        yield cols[0], cols[1].split(), int(cols[2]) if len(cols) > 2 and cols[2].strip().isdigit() else 0


def read_opencc(path):
    d = {}
    for line in open(path, encoding='utf-8'):
        if line.startswith('#') or '\t' not in line:
            continue
        k, v = line.rstrip('\n').split('\t', 1)
        d[k] = v.split()[0]   # OpenCC liệt kê nhiều đích; lấy đích đầu
    return d


def weight_byte(w):
    return min(255, int(math.log2(w + 1) * 10))


def build(rime_files, opencc_dir, out_path, max_phrase_chars=8):
    entries = {}
    for rf in rime_files:
        for text, pys, w in read_rime(rf):
            if len(text.encode('utf-8')) > 255 or not pys or len(pys) > 255:
                continue
            key = (tuple(pys), text)
            entries[key] = max(entries.get(key, 0), w)
    syl = sorted({s for (pys, _t) in entries for s in pys})
    sid = {s: i for i, s in enumerate(syl)}
    if len(syl) > 4096 or any(len(s) > 6 for s in syl):
        sys.exit('âm tiết bất thường: kiểm lại bảng nguồn')
    rows = sorted(((tuple(sid[s] for s in pys), text, w) for (pys, text), w in entries.items()),
                  key=lambda r: (r[0], -r[2], r[1]))
    chars = read_opencc(opencc_dir + '/STCharacters.txt')
    phrases = read_opencc(opencc_dir + '/STPhrases.txt')
    # chỉ giữ cụm cho kết quả khác với đổi từng chữ, và không quá dài
    phrases = {k: v for k, v in phrases.items()
               if 2 <= len(k) <= max_phrase_chars and ''.join(chars.get(c, c) for c in k) != v}

    def pairs(d):
        out = bytearray()
        for k in sorted(d, key=lambda s: s.encode('utf-8')):
            kb, vb = k.encode('utf-8'), d[k].encode('utf-8')
            if len(kb) > 255 or len(vb) > 255:
                continue
            out += bytes([len(kb)]) + kb + bytes([len(vb)]) + vb
        return bytes(out), sum(1 for k in d if len(k.encode()) <= 255 and len(d[k].encode()) <= 255)

    cb, nc = pairs(chars)
    pb, npr = pairs(phrases)
    buf = bytearray(b'DKHN' + struct.pack('<5I', 1, len(syl), len(rows), nc, npr))
    for s in syl:
        buf += bytes([len(s)]) + s.encode('ascii')
    for key, text, w in rows:
        tb = text.encode('utf-8')
        buf += bytes([len(key)]) + b''.join(struct.pack('<H', i) for i in key) + bytes([len(tb)]) + tb + bytes([weight_byte(w)])
    buf += cb + pb
    open(out_path, 'wb').write(bytes(buf))
    return len(syl), len(rows), nc, npr, len(buf)


if __name__ == '__main__':
    ap = argparse.ArgumentParser(description=__doc__)
    ap.add_argument('--rime', action='append', required=True, help='bảng Pinyin dạng Rime (có thể lặp để ghép thêm danh sách riêng)')
    ap.add_argument('--opencc', required=True, help='thư mục có STCharacters.txt và STPhrases.txt')
    ap.add_argument('--out', required=True)
    a = ap.parse_args()
    print('âm tiết %d, từ %d, chữ Phồn %d, cụm Phồn %d, %d byte' % build(a.rime, a.opencc, a.out))
