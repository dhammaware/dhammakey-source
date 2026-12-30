#!/usr/bin/env python3
# SPDX-FileCopyrightText: 2026 Devamanussānaṃ
# SPDX-License-Identifier: PolyForm-Noncommercial-1.0.0
# Copyright (C) 2026 Devamanussānaṃ. See LICENSE.
#
# Hình cho bộ cài Windows từng bước (WixUI), theo mẫu duyệt 02/12/2026: cột trái màu Măng cụt có phím ṃ.
#   ui/dialog.bmp  493×312  nền trang Chào và trang Xong (chữ của WixUI nằm ở phần trắng bên phải)
#   ui/banner.bmp  493×58   dải đầu các trang giữa (Giấy phép, Đang cài); phím ṃ nhỏ ở góc phải
#   ui/license.rtf          giấy phép (chép từ LICENSE) cho trang Giấy phép
# Chạy: python3 tools/installer/make_installer_art.py   (cần Pillow, phông Inter)
import os, sys
from PIL import Image, ImageDraw, ImageFont

ROOT = os.path.abspath(os.path.join(os.path.dirname(__file__), '..', '..'))
sys.path.insert(0, os.path.join(ROOT, 'tools', 'tray'))
from make_key_tray import key_image, MANGCUT, XANH, SUONG   # cùng một hình phím ṃ với khay

INTER = os.environ.get('DK_INTER', '/usr/share/fonts/opentype/inter/Inter-Bold.otf')
INTER_REG = INTER.replace('Bold', 'Regular')
OUT = os.path.join(ROOT, 'installer', 'windows', 'ui')
PANEL = 164   # cột trái; chữ của WixUI bắt đầu ở x = 135 đơn vị hộp thoại (≈ 180 px)

def dialog():
    im = Image.new('RGB', (493, 312), 'white')
    d = ImageDraw.Draw(im)
    d.rectangle([0, 0, PANEL - 1, 311], fill=MANGCUT)
    key = key_image(56, 'ṃ', '#2E1027', XANH)
    im.paste(key, (20, 24), key)
    d.text((20, 92), 'DhammaKey', font=ImageFont.truetype(INTER, 17), fill='white')
    d.text((20, 116), 'DhammaWare', font=ImageFont.truetype(INTER_REG, 12), fill=SUONG)
    im.save(os.path.join(OUT, 'dialog.bmp'))

def banner():
    im = Image.new('RGB', (493, 58), 'white')
    key = key_image(40, 'ṃ', MANGCUT, XANH)
    im.paste(key, (493 - 40 - 12, 9), key)
    im.save(os.path.join(OUT, 'banner.bmp'))

def rtf_escape(s):
    out = []
    for ch in s:
        if ch in '\\{}': out.append('\\' + ch)
        elif ord(ch) < 128: out.append(ch)
        else: out.append('\\u%d?' % (ord(ch) if ord(ch) < 32768 else ord(ch) - 65536))
    return ''.join(out)

def license_rtf():
    text = open(os.path.join(ROOT, 'LICENSE'), encoding='utf-8').read()
    body = []
    for line in text.splitlines():
        if line.startswith('#'):
            body.append('\\b ' + rtf_escape(line.lstrip('# ')) + '\\b0\\par')
        else:
            body.append(rtf_escape(line) + '\\par')
    rtf = ('{\\rtf1\\ansi\\ansicpg1252\\deff0{\\fonttbl{\\f0\\fswiss Segoe UI;}}\\f0\\fs18\n'
           + '\n'.join(body) + '\n}\n')
    open(os.path.join(OUT, 'license.rtf'), 'w', encoding='ascii', newline='\r\n').write(rtf)

if __name__ == '__main__':
    os.makedirs(OUT, exist_ok=True)
    dialog(); banner(); license_rtf()
