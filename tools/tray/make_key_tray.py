#!/usr/bin/env python3
# SPDX-FileCopyrightText: 2026 Devamanussānaṃ
# SPDX-License-Identifier: PolyForm-Noncommercial-1.0.0
# Copyright (C) 2026 Devamanussānaṃ. See LICENSE.
#
# Biểu tượng khay DhammaKey (đã duyệt 02/12/2026): khung phím ṃ, thay chữ m bằng chữ bản địa của bộ gõ
# đang dùng — Vi (tiếng Việt), Pā (Pāli), 中 (tiếng Hoa), EN (tắt / ô mật khẩu), Vi đỏ (xung đột).
# Windows: chữ trơn không nền. Bản thử macOS (--mac): khung phím, chấm xanh dưới chữ.
# Bánh xe Pháp cam để dành cho Hub DhammaWare. Cũng dựng lại dhammakey-indicator.ico (phím ṃ) cho hồ sơ bộ gõ.
# Mỗi cỡ vẽ riêng (vẽ lớn gấp 8 rồi thu về đúng cỡ đó), không thu nhỏ từ một ảnh lớn.
# Chạy: python3 tools/tray/make_key_tray.py <thư mục platform/windows/res>   (cần Pillow, phông Inter Bold)
#       python3 tools/tray/make_key_tray.py --mac platform/macos/Resources     (mode-vi/pali/off.icns, bản thử)
import io, os, struct, sys
from PIL import Image, ImageDraw, ImageFont

FONT = os.environ.get('DK_INTER_BOLD', '/usr/share/fonts/opentype/inter/Inter-Bold.otf')
CJK = os.environ.get('DK_CJK_BOLD', '/usr/share/fonts/opentype/noto/NotoSansCJK-Bold.ttc')
SIZES = [16, 20, 24, 32, 40, 48, 64, 256]
MANGCUT, SUONG, COM, XANH = '#4B1E3F', '#D9C3D2', '#F8F4EE', '#8CB25A'
STATES = [  # tên, chữ, nền, chấm
    ('vi', 'Vi', MANGCUT, XANH),
    ('pali', 'Pā', MANGCUT, XANH),
    ('off', 'EN', '#6E6E6E', '#BDBDBD'),
    ('conflict', 'Vi', '#B3261E', COM),
    ('han', '中', MANGCUT, XANH),   # tiếng Hoa (duyệt 28/12/2026)
]
SS = 8

def key_image(size, glyph, bg, dot, outline=None):
    S = size * SS
    im = Image.new('RGBA', (S, S), (0, 0, 0, 0))
    d = ImageDraw.Draw(im)
    pad = max(SS // 2, int(S * 0.02))
    r = int(S * 0.2)
    d.rounded_rectangle([pad, pad, S - pad - 1, S - pad - 1], r, fill=bg,
                        outline=outline, width=(SS if outline else 0))
    if glyph == 'ṃ':   # logo DhammaKey (tools/tray/dhammakey-indicator.svg): chữ m nét tròn + chấm xanh
        import math
        k = S / 100.0
        def pt(x, y):   # translate(50 50) scale(.88) translate(-48 -58)
            return ((50 + (x - 48) * 0.88) * k, (50 + (y - 58) * 0.88) * k)
        def stroke(pts):
            w = 15 * 0.88 * k
            for p0, p1 in zip(pts, pts[1:]):
                d.line([p0, p1], fill=COM, width=int(w))
            for q in pts:
                d.ellipse([q[0] - w / 2, q[1] - w / 2, q[0] + w / 2, q[1] + w / 2], fill=COM)
        for cx in (33, 63):   # hai vòm: tâm (cx, 44), bán kính 15, từ trái qua đỉnh sang phải
            arc = [pt(cx + 15 * math.cos(math.radians(a)), 44 - 15 * math.sin(math.radians(a))) for a in range(180, -1, -6)]
            stroke([pt(cx - 15, 70)] + arc + [pt(cx + 15, 70)])
        c = pt(48, 90); cr = 10 * 0.88 * k
        d.ellipse([c[0] - cr, c[1] - cr, c[0] + cr, c[1] + cr], fill=XANH)
    else:
        fs = int(S * (0.50 if len(glyph) > 1 else 0.62))
        f = ImageFont.truetype(FONT, fs)
        if glyph == '中':   # Inter không có chữ Hán
            f = ImageFont.truetype(CJK, int(S * 0.60), index=2)
        bb = d.textbbox((0, 0), glyph, font=f)
        tw, th = bb[2] - bb[0], bb[3] - bb[1]
        # chữ hơi cao hơn giữa để chừa chỗ cho chấm
        top = S * 0.44 - th / 2
        if glyph == '中':
            top = S * 0.42 - th / 2
        if glyph == 'Pā':   # dấu ngang của ā làm khối chữ cao hơn; canh theo thân chữ
            top = S * 0.46 - th / 2
        d.text((S / 2 - tw / 2 - bb[0], top - bb[1]), glyph, font=f, fill=COM)
        cr = S * 0.075
        cy = S * 0.83
        d.ellipse([S / 2 - cr, cy - cr, S / 2 + cr, cy + cr], fill=dot)
    return im.resize((size, size), Image.LANCZOS)

# Nút trạng thái ở khay Windows: chữ trơn không nền (29/12/2026), để phân biệt với ô ṃ do Windows vẽ cho bộ gõ.
PLAIN_COLORS = {   # tên: (thanh tác vụ sáng, thanh tác vụ tối)
    'vi': (MANGCUT, COM), 'pali': (MANGCUT, COM), 'han': (MANGCUT, COM),
    'off': ('#6E6E6E', '#A8A8A8'), 'conflict': ('#B3261E', '#FF8A80'),
}

def plain_image(size, glyph, color):
    S = size * SS
    im = Image.new('RGBA', (S, S), (0, 0, 0, 0))
    d = ImageDraw.Draw(im)
    def font(fs):
        if glyph == '中':   # Inter không có chữ Hán
            return ImageFont.truetype(CJK, fs, index=2)
        return ImageFont.truetype(FONT, fs)
    fs = S                                   # thu dần tới khi chữ lọt khung
    while True:
        bb = d.textbbox((0, 0), glyph, font=font(fs))
        if bb[2] - bb[0] <= S * 0.98 and bb[3] - bb[1] <= S * 0.90:
            break
        fs -= 2
    d.text(((S - bb[2] - bb[0]) / 2, (S - bb[3] - bb[1]) / 2), glyph, font=font(fs), fill=color)
    return im.resize((size, size), Image.LANCZOS)

def save_ico(path, frames):
    frames[-1].save(path, format='ICO', sizes=[(f.width, f.height) for f in frames],
                    append_images=frames[:-1])

def main(out):
    os.makedirs(os.path.join(out, 'tray'), exist_ok=True)
    for name, glyph, _bg, _dot in STATES:
        for theme, color in zip(('light', 'dark'), PLAIN_COLORS[name]):
            frames = [plain_image(s, glyph, color) for s in SIZES if s <= 64]
            save_ico(os.path.join(out, 'tray', f'key-{name}-{theme}.ico'), frames)
            frames[-1].save(os.path.join('/tmp' if out != '.' else '.', f'key-{name}-{theme}-64.png'))
    save_ico(os.path.join(out, 'dhammakey-indicator.ico'), [key_image(s, 'ṃ', MANGCUT, XANH) for s in SIZES])

# (mã khối icns, cỡ điểm ảnh) — giống tools/tray/make_wheel_icns.py
ICNS_CHUNKS = [("icp4", 16), ("icp5", 32), ("ic11", 32), ("ic12", 64), ("ic07", 128),
               ("ic13", 256), ("ic08", 256), ("ic14", 512), ("ic09", 512)]

def save_icns(path, glyph, bg, dot):
    body = b""
    cache = {}
    for code, px in ICNS_CHUNKS:
        if px not in cache:
            buf = io.BytesIO()
            key_image(px, glyph, bg, dot).save(buf, format='PNG')
            cache[px] = buf.getvalue()
        body += code.encode() + struct.pack(">I", len(cache[px]) + 8) + cache[px]
    open(path, "wb").write(b"icns" + struct.pack(">I", len(body) + 8) + body)

def main_mac(out):
    # Bản thử biểu tượng theo chế độ trên thanh menu macOS (Tổng Biên tập chọn 02/12/2026):
    # dựng với -DDK_MAC_MODE_ICONS=ON. Mặc định thanh menu dùng icon.icns (phím ṃ cố định).
    for name, glyph, bg, dot in STATES[:3]:
        save_icns(os.path.join(out, f'mode-{name}.icns'), glyph, bg, dot)

if __name__ == '__main__':
    if len(sys.argv) > 2 and sys.argv[1] == '--mac':
        main_mac(sys.argv[2])
    else:
        main(sys.argv[1] if len(sys.argv) > 1 else 'platform/windows/res')
