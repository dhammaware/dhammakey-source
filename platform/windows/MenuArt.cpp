/*
 * SPDX-FileCopyrightText: 2026 Devamanussānaṃ
 * SPDX-License-Identifier: PolyForm-Noncommercial-1.0.0
 * Copyright (C) 2026 Devamanussānaṃ. See LICENSE.
 */

#include "MenuArt.h"
#include <algorithm>
#include <objidl.h>
#ifdef NOMINMAX
namespace Gdiplus { using std::min; using std::max; }  // GDI+ cần min/max khi có NOMINMAX
#endif
#include <gdiplus.h>
#include <cmath>

namespace menuart {
namespace {

using namespace Gdiplus;

ULONG_PTR g_token = 0;
int g_dpi = 96;
float Px(float v) { return v * g_dpi / 96.0f; }

const Color kInk(255, 40, 40, 40);
// ---------- biểu tượng ----------
void DrawGlyph(Graphics& g, const wchar_t* text, float s, const wchar_t* face = L"Segoe UI") {
    FontFamily want(face), base(L"Segoe UI");
    const FontFamily& fam = want.IsAvailable() ? want : base;   // máy thiếu phông chữ Hán thì để Windows tự thay
    Font font(&fam, s * 0.95f, FontStyleRegular, UnitPixel);
    StringFormat sf;
    sf.SetAlignment(StringAlignmentCenter);
    sf.SetLineAlignment(StringAlignmentCenter);
    SolidBrush b(kInk);
    g.SetTextRenderingHint(TextRenderingHintAntiAliasGridFit);
    g.DrawString(text, -1, &font, RectF(-s * 0.2f, -s * 0.12f, s * 1.4f, s * 1.2f), &sf, &b);
}

HBITMAP NewDib(int w, int h, void** bits) {
    BITMAPINFO bi = {};
    bi.bmiHeader.biSize = sizeof(bi.bmiHeader);
    bi.bmiHeader.biWidth = w;
    bi.bmiHeader.biHeight = -h;  // từ trên xuống
    bi.bmiHeader.biPlanes = 1;
    bi.bmiHeader.biBitCount = 32;
    bi.bmiHeader.biCompression = BI_RGB;
    return CreateDIBSection(nullptr, &bi, DIB_RGB_COLORS, bits, nullptr, 0);
}

} // namespace

bool Begin() {
    HDC sc = GetDC(nullptr);
    g_dpi = sc ? GetDeviceCaps(sc, LOGPIXELSY) : 96;
    if (sc) ReleaseDC(nullptr, sc);
    if (g_token) return true;
    GdiplusStartupInput in;
    if (GdiplusStartup(&g_token, &in, nullptr) != Ok) { g_token = 0; return false; }
    return true;
}

void End() {
    if (g_token) { GdiplusShutdown(g_token); g_token = 0; }
}

HBITMAP MakeIcon(Icon kind) {
    if (!g_token) return nullptr;
    int s = (int)std::lround(Px(16));
    // 0.3.33 (duyệt mẫu 16/11/2026): đệm vùng trong suốt bên phải để chữ dời ra, cách biểu tượng ~12 px
    // (trước đó ~4 px, sát chữ). Hình vẽ vẫn ở góc trái, kích thước s x s.
    int w = s + (int)std::lround(Px(8));
    void* bits = nullptr;
    HBITMAP bmp = NewDib(w, s, &bits);
    if (!bmp) return nullptr;
    memset(bits, 0, (size_t)w * s * 4);
    {
        Bitmap canvas(w, s, w * 4, PixelFormat32bppPARGB, (BYTE*)bits);
        Graphics g(&canvas);
        g.SetSmoothingMode(SmoothingModeAntiAlias);
        g.SetPixelOffsetMode(PixelOffsetModeHalf);
        float k = s / 16.0f;
        Pen pen(kInk, std::fmax(1.0f, 1.3f * k));
        pen.SetLineCap(LineCapRound, LineCapRound, DashCapRound);
        pen.SetLineJoin(LineJoinRound);
        SolidBrush ink(kInk);
        switch (kind) {
        case ICON_PALI: DrawGlyph(g, L"ā", (float)s); break;      // ā
        case ICON_CHARSET: DrawGlyph(g, L"ẫ", (float)s); break;   // ẫ
        case ICON_HAN: DrawGlyph(g, L"中", (float)s, L"Microsoft YaHei"); break;
        case ICON_OFF: {  // bàn phím gạch chéo
            GraphicsPath p;
            RectF r(1 * k, 4 * k, 14 * k, 8.5f * k);
            float rr = 2 * k;
            p.AddArc(r.X, r.Y, rr * 2, rr * 2, 180, 90);
            p.AddArc(r.GetRight() - rr * 2, r.Y, rr * 2, rr * 2, 270, 90);
            p.AddArc(r.GetRight() - rr * 2, r.GetBottom() - rr * 2, rr * 2, rr * 2, 0, 90);
            p.AddArc(r.X, r.GetBottom() - rr * 2, rr * 2, rr * 2, 90, 90);
            p.CloseFigure();
            g.DrawPath(&pen, &p);
            for (int i = 0; i < 4; ++i) g.FillEllipse(&ink, (3.6f + i * 2.6f) * k - 0.8f * k, 7 * k - 0.8f * k, 1.6f * k, 1.6f * k);
            g.DrawLine(&pen, 5 * k, 10 * k, 11 * k, 10 * k);
            g.DrawLine(&pen, 1.5f * k, 1.5f * k, 14.5f * k, 14.5f * k);
            break;
        }
        case ICON_SETTINGS: {  // ba thanh trượt
            const float rows[3][2] = {{4, 10}, {8, 5}, {12, 9}};
            SolidBrush clear(Color(0, 0, 0, 0));
            for (auto& rw : rows) {
                g.DrawLine(&pen, 1.5f * k, rw[0] * k, 14.5f * k, rw[0] * k);
                g.SetCompositingMode(CompositingModeSourceCopy);   // khoét lỗ dưới núm cho rõ
                g.FillEllipse(&clear, (rw[1] - 1.8f) * k, (rw[0] - 1.8f) * k, 3.6f * k, 3.6f * k);
                g.SetCompositingMode(CompositingModeSourceOver);
                g.DrawEllipse(&pen, (rw[1] - 1.8f) * k, (rw[0] - 1.8f) * k, 3.6f * k, 3.6f * k);
            }
            break;
        }
        case ICON_CS_UNICODE:  // quả cầu: Unicode, chữ dùng chung mọi ngôn ngữ (0.3.34)
            g.DrawEllipse(&pen, 1.5f * k, 1.5f * k, 13.0f * k, 13.0f * k);
            g.DrawEllipse(&pen, 5.0f * k, 1.5f * k, 6.0f * k, 13.0f * k);
            g.DrawLine(&pen, 1.5f * k, 8.0f * k, 14.5f * k, 8.0f * k);
            break;
        case ICON_CS_COMBINING:  // chữ a kèm dấu rời: Unicode tổ hợp
            g.TranslateTransform(-2.0f * k, 2.0f * k);
            DrawGlyph(g, L"a", (float)s);
            g.ResetTransform();
            g.DrawLine(&pen, 10.0f * k, 3.0f * k, 13.0f * k, 1.5f * k);
            g.DrawLine(&pen, 8.5f * k, 5.0f * k, 11.0f * k, 3.5f * k);
            break;
        case ICON_CS_OLDFONT: {  // tờ giấy gập góc: bảng mã theo phông cũ
            PointF poly[5] = {PointF(3 * k, 1.5f * k), PointF(10 * k, 1.5f * k), PointF(13.5f * k, 5 * k),
                              PointF(13.5f * k, 14.5f * k), PointF(3 * k, 14.5f * k)};
            g.DrawPolygon(&pen, poly, 5);
            g.DrawLine(&pen, 10 * k, 1.5f * k, 10 * k, 5 * k);
            g.DrawLine(&pen, 10 * k, 5 * k, 13.5f * k, 5 * k);
            g.DrawLine(&pen, 5.5f * k, 9 * k, 11 * k, 9 * k);
            g.DrawLine(&pen, 5.5f * k, 11.8f * k, 11 * k, 11.8f * k);
            break;
        }
        case ICON_CS_TEXT:  // </>: bảng mã viết bằng chữ thường (VIQR, NCR)
            g.DrawLine(&pen, 5.5f * k, 4 * k, 1.5f * k, 8 * k);
            g.DrawLine(&pen, 1.5f * k, 8 * k, 5.5f * k, 12 * k);
            g.DrawLine(&pen, 10.5f * k, 4 * k, 14.5f * k, 8 * k);
            g.DrawLine(&pen, 14.5f * k, 8 * k, 10.5f * k, 12 * k);
            g.DrawLine(&pen, 9.2f * k, 2.5f * k, 6.8f * k, 13.5f * k);
            break;
        case ICON_UPDATE: {  // hai cung tròn có mũi tên: kiểm tra cập nhật (0.4.0)
            const float cx = 8 * k, cy = 8 * k, r = 6 * k;
            g.DrawArc(&pen, cx - r, cy - r, 2 * r, 2 * r, 200, 140);
            g.DrawArc(&pen, cx - r, cy - r, 2 * r, 2 * r, 20, 140);
            auto head = [&](float deg) {
                float a = deg * 3.14159265f / 180.0f;
                float px = cx + r * std::cos(a), py = cy + r * std::sin(a);
                float bx = std::sin(a), by = -std::cos(a);   // lùi ngược chiều cung
                for (float turn : {-0.6f, 0.6f}) {
                    float cs = std::cos(turn), sn = std::sin(turn);
                    float dx = bx * cs - by * sn, dy = bx * sn + by * cs;
                    g.DrawLine(&pen, px, py, px + 3.2f * k * dx, py + 3.2f * k * dy);
                }
            };
            head(340);
            head(160);
            break;
        }
        case ICON_ABOUT:  // chữ i trong vòng tròn
            g.DrawEllipse(&pen, 1.2f * k, 1.2f * k, 13.6f * k, 13.6f * k);
            g.DrawLine(&pen, 8 * k, 7.2f * k, 8 * k, 11.6f * k);
            g.FillEllipse(&ink, 8 * k - 1.1f * k, 4.6f * k - 1.1f * k, 2.2f * k, 2.2f * k);
            break;
        }
    }
    return bmp;
}

} // namespace menuart
