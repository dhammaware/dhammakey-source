/*
 * SPDX-FileCopyrightText: 2026 Devamanussānaṃ
 * SPDX-License-Identifier: PolyForm-Noncommercial-1.0.0
 * Copyright (C) 2026 Devamanussānaṃ. See LICENSE.
 */

#include "Hud.h"
#include "Globals.h"
#include <dhammakey.h>
#include "dk_core_shim.h"
#include "UiText.h"
#include "UiLangText.h"
#include "SystemUiLang.h"
#include <algorithm>
#include <objidl.h>
namespace Gdiplus { using std::min; using std::max; }  // GDI+ cần min/max khi có NOMINMAX
#include <gdiplus.h>
#include <cmath>
#include <string>

using namespace Gdiplus;

namespace {

const wchar_t kClass[] = L"DhammaKeyHud";
const UINT_PTR kTimerHide = 1, kTimerFade = 2;
const int kHoldMs = 5000, kFadeMs = 3000, kFadeStep = 30;   // hiện 5 giây, mờ dần 3 giây

// Bộ gõ TSF chạy trong mỗi ứng dụng, mỗi luồng giao diện một TextService: popup thuộc luồng đã tạo nó.
thread_local HWND t_hwnd = nullptr;
thread_local int t_alpha = 255;
thread_local SIZE t_size = {0, 0};
thread_local POINT t_pos = {0, 0};
thread_local HBITMAP t_bmp = nullptr;

DWORD ReadDword(const wchar_t* key, const wchar_t* name, DWORD def) {
    HKEY k;
    if (RegOpenKeyExW(HKEY_CURRENT_USER, key, 0, KEY_READ, &k) != ERROR_SUCCESS) return def;
    DWORD v = def, sz = sizeof(v), type = 0;
    if (RegQueryValueExW(k, name, nullptr, &type, (BYTE*)&v, &sz) != ERROR_SUCCESS || type != REG_DWORD) v = def;
    RegCloseKey(k);
    return v;
}
bool LightTheme() {
    return ReadDword(L"Software\\Microsoft\\Windows\\CurrentVersion\\Themes\\Personalize", L"SystemUsesLightTheme", 0) != 0;
}

void Present(BYTE alpha) {
    if (!t_hwnd || !t_bmp) return;
    HDC screen = GetDC(nullptr);
    HDC mem = CreateCompatibleDC(screen);
    HGDIOBJ old = SelectObject(mem, t_bmp);
    POINT src = {0, 0};
    BLENDFUNCTION bf = {AC_SRC_OVER, 0, alpha, AC_SRC_ALPHA};
    UpdateLayeredWindow(t_hwnd, screen, &t_pos, &t_size, mem, &src, 0, &bf, ULW_ALPHA);
    SelectObject(mem, old);
    DeleteDC(mem);
    ReleaseDC(nullptr, screen);
}

LRESULT CALLBACK WndProc(HWND hwnd, UINT msg, WPARAM wp, LPARAM lp) {
    if (msg == WM_TIMER) {
        if (wp == kTimerHide) {
            KillTimer(hwnd, kTimerHide);
            t_alpha = 255;
            SetTimer(hwnd, kTimerFade, kFadeStep, nullptr);
        } else if (wp == kTimerFade) {
            t_alpha -= 255 * kFadeStep / kFadeMs;
            if (t_alpha <= 0) { KillTimer(hwnd, kTimerFade); ShowWindow(hwnd, SW_HIDE); t_alpha = 255; }
            else Present((BYTE)t_alpha);
        }
        return 0;
    }
    if (msg == WM_MOUSEACTIVATE) return MA_NOACTIVATE;
    if (msg == WM_NCHITTEST) return HTTRANSPARENT;
    return DefWindowProcW(hwnd, msg, wp, lp);
}

bool Ensure() {
    if (t_hwnd) return true;
    WNDCLASSEXW wc = {sizeof(wc)};
    if (!GetClassInfoExW(g_hInst, kClass, &wc)) {
        wc = {sizeof(wc)};
        wc.lpfnWndProc = WndProc;
        wc.hInstance = g_hInst;
        wc.lpszClassName = kClass;
        if (!RegisterClassExW(&wc)) return false;
    }
    t_hwnd = CreateWindowExW(WS_EX_LAYERED | WS_EX_TOPMOST | WS_EX_TOOLWINDOW | WS_EX_NOACTIVATE | WS_EX_TRANSPARENT,
                             kClass, L"DhammaKey", WS_POPUP, 0, 0, 1, 1, nullptr, nullptr, g_hInst, nullptr);
    return t_hwnd != nullptr;
}

// Bánh xe Pháp tám nan (khung 100, giống tools/tray/make_wheel_ico.py và Bảng điều khiển)
void DrawWheel(Graphics& g, REAL cx, REAL cy, REAL size, BYTE alpha) {
    REAL k = size / 100.0f;
    Color c(alpha, 0xD9, 0x77, 0x57);
    Pen rim(c, 9 * k);
    g.DrawEllipse(&rim, cx - 38 * k, cy - 38 * k, 76 * k, 76 * k);
    Pen sp(c, 6.5f * k);
    sp.SetStartCap(LineCapRound);
    sp.SetEndCap(LineCapRound);
    for (int i = 0; i < 8; ++i) {
        double a = (22.5 + i * 45) * 3.14159265358979 / 180;
        g.DrawLine(&sp, cx + (REAL)cos(a) * 9 * k, cy + (REAL)sin(a) * 9 * k,
                   cx + (REAL)cos(a) * 36 * k, cy + (REAL)sin(a) * 36 * k);
    }
    SolidBrush hub(c);
    g.FillEllipse(&hub, cx - 8 * k, cy - 8 * k, 16 * k, 16 * k);
}

void AddRoundRect(GraphicsPath& p, REAL x, REAL y, REAL w, REAL h, REAL r) {
    REAL d = r * 2;
    p.AddArc(x, y, d, d, 180, 90);
    p.AddArc(x + w - d, y, d, d, 270, 90);
    p.AddArc(x + w - d, y + h - d, d, d, 0, 90);
    p.AddArc(x, y + h - d, d, d, 90, 90);
    p.CloseFigure();
}

// Vẽ popup vào ảnh 32 bit có kênh alpha (t_bmp)
bool Render(int method, int w, int h, REAL s) {
    if (t_bmp) { DeleteObject(t_bmp); t_bmp = nullptr; }
    BITMAPINFO bi = {};
    bi.bmiHeader.biSize = sizeof(BITMAPINFOHEADER);
    bi.bmiHeader.biWidth = w;
    bi.bmiHeader.biHeight = -h;
    bi.bmiHeader.biPlanes = 1;
    bi.bmiHeader.biBitCount = 32;
    bi.bmiHeader.biCompression = BI_RGB;
    void* bits = nullptr;
    t_bmp = CreateDIBSection(nullptr, &bi, DIB_RGB_COLORS, &bits, nullptr, 0);
    if (!t_bmp) return false;
    ZeroMemory(bits, (size_t)w * h * 4);

    ULONG_PTR token = 0;
    GdiplusStartupInput in;
    if (GdiplusStartup(&token, &in, nullptr) != Ok) return false;
    {
        Bitmap bmp(w, h, w * 4, PixelFormat32bppPARGB, (BYTE*)bits);
        Graphics g(&bmp);
        g.SetSmoothingMode(SmoothingModeAntiAlias);
        g.SetTextRenderingHint(TextRenderingHintAntiAliasGridFit);
        // Kính mờ tím: nền Vỏ sẫm trong suốt một phần + vệt sáng phía trên + viền Tím nhạt,
        // bo 4 góc; cùng kiểu với thông báo "Kiểm tra cập nhật" của Bảng điều khiển. Chữ luôn sáng.
        Color fg(255, 0xF8, 0xF4, 0xEE);
        Color fg2(255, 0xD9, 0xC3, 0xD2);
        GraphicsPath box;
        AddRoundRect(box, 0.5f, 0.5f, w - 1.0f, h - 1.0f, 12 * s);
        SolidBrush bgb(Color(178, 0x2A, 0x0F, 0x24));
        g.FillPath(&bgb, &box);
        LinearGradientBrush sheen(PointF(0, 0), PointF(0, (REAL)h * 0.6f), Color(46, 255, 255, 255), Color(0, 255, 255, 255));
        g.FillPath(&sheen, &box);
        Pen border(Color(150, 0x8C, 0x5A, 0x7C), 1.2f);
        g.DrawPath(&border, &box);

        DWORD ui = ReadDword(DK_REG_KEY, L"UiLang", (DWORD)-1);   // 0 Việt, 1 Anh, 2 Hoa
        if (ui == (DWORD)-1) ui = (DWORD)DkSystemUiLang();
        auto tr = [ui](const wchar_t* vi, const wchar_t* en, const wchar_t* zh) { return DkPickText((int)ui, vi, en, zh); };
        const wchar_t* letter = method == DK_METHOD_OFF ? L"E" : method == DK_METHOD_PALI_VELTHUIS ? L"P" : method == DK_METHOD_HAN_PINYIN ? L"中" : L"V";
        const wchar_t* name = method == DK_METHOD_OFF ? tr(DK_TXT_OFF_TYPE_ENGLISH)
                            : method == DK_METHOD_PALI_VELTHUIS ? L"Pāli (Velthuis)"
                            : method == DK_METHOD_HAN_PINYIN ? tr(DK_TXT_CHINESE_PINYIN_BETA)
                            : method == DK_METHOD_VNI ? L"VNI" : method == DK_METHOD_VIQR ? L"VIQR" : L"Telex";
        FontFamily fam(L"Segoe UI");
        FontFamily hanFam(L"Microsoft YaHei");   // Segoe UI không có chữ Hán
        Font big(method == DK_METHOD_HAN_PINYIN && hanFam.IsAvailable() ? &hanFam : &fam, 36 * s, FontStyleBold, UnitPixel);
        FontFamily uiFam(DkUiFont((int)ui));   // chữ tên kiểu gõ theo phông của ngôn ngữ giao diện
        Font subFont(uiFam.IsAvailable() ? &uiFam : &fam, 13 * s, FontStyleRegular, UnitPixel);
        StringFormat fmt;
        fmt.SetAlignment(StringAlignmentCenter);
        fmt.SetLineAlignment(StringAlignmentCenter);
        RectF lr;
        g.MeasureString(letter, -1, &big, PointF(0, 0), &lr);
        REAL wheel = 30 * s, gap = 8 * s;
        REAL rowW = wheel + gap + lr.Width, rx = (w - rowW) / 2, rowCy = 42 * s;
        DrawWheel(g, rx + wheel / 2, rowCy, wheel, method == DK_METHOD_OFF ? 115 : 255);   // E: bánh xe mờ
        SolidBrush fb(fg), fb2(fg2);
        g.DrawString(letter, -1, &big, RectF(rx + wheel + gap, rowCy - lr.Height / 2, lr.Width, lr.Height), &fmt, &fb);
        g.DrawString(name, -1, &subFont, RectF(0, 72 * s, (REAL)w, 22 * s), &fmt, &fb2);
    }
    GdiplusShutdown(token);
    return true;
}

// Cạnh bánh xe ở khay hệ thống: ô chỉ báo nhập (Windows 10 có cửa sổ TrayInputIndicatorWClass),
// không có thì vùng khay, không có nữa thì cuối thanh tác vụ.
bool TrayAnchor(RECT* r) {
    HWND bar = FindWindowW(L"Shell_TrayWnd", nullptr);
    if (!bar) return false;
    HWND notify = FindWindowExW(bar, nullptr, L"TrayNotifyWnd", nullptr);
    HWND ind = notify ? FindWindowExW(notify, nullptr, L"TrayInputIndicatorWClass", nullptr) : nullptr;
    if (ind && IsWindowVisible(ind) && GetWindowRect(ind, r) && r->right > r->left) return true;
    if (notify && GetWindowRect(notify, r) && r->right > r->left) return true;
    if (!GetWindowRect(bar, r)) return false;
    if (r->right - r->left > r->bottom - r->top) r->left = r->right - 120;   // thanh ngang: lấy đầu bên phải
    else r->top = r->bottom - 120;                                          // thanh dọc: lấy đầu bên dưới
    return true;
}

bool CaretAnchor(RECT* r) {
    GUITHREADINFO gi = {sizeof(gi)};
    if (!GetGUIThreadInfo(GetCurrentThreadId(), &gi) || !gi.hwndCaret) return false;
    if (gi.rcCaret.bottom <= gi.rcCaret.top) return false;
    *r = gi.rcCaret;
    MapWindowPoints(gi.hwndCaret, nullptr, (POINT*)r, 2);
    return true;
}

POINT Place(int w, int h, int pad) {
    RECT a = {};
    bool caret = ReadDword(DK_REG_KEY, L"HudPos", 0) == 1 && CaretAnchor(&a);
    bool have = caret || TrayAnchor(&a);
    POINT c = {(a.left + a.right) / 2, (a.top + a.bottom) / 2};
    if (!have) GetCursorPos(&c);
    MONITORINFO mi = {sizeof(mi)};
    GetMonitorInfoW(MonitorFromPoint(c, MONITOR_DEFAULTTONEAREST), &mi);
    RECT wa = mi.rcWork;
    POINT p = {c.x - w / 2, c.y - h / 2};
    if (caret) {
        p.y = a.bottom + pad;                                     // dưới dòng đang gõ
        if (p.y + h > wa.bottom) p.y = a.top - h - pad;           // sát đáy thì lên trên
    } else {
        // Cùng chỗ với thông báo cập nhật (Bảng điều khiển): sát cạnh có thanh tác vụ, cách mép 14 px
        const int m = (int)std::lround(14 * (pad / 8.0));
        RECT sc = mi.rcMonitor;
        if (wa.top > sc.top) p = {wa.right - w - m, wa.top + m};            // thanh tác vụ ở trên
        else if (wa.left > sc.left) p = {wa.left + m, wa.bottom - h - m};   // ở trái
        else p = {wa.right - w - m, wa.bottom - h - m};                      // ở dưới, ở phải, hoặc tự ẩn
    }
    p.x = std::max<LONG>(wa.left + pad, std::min<LONG>(p.x, wa.right - w - pad));
    p.y = std::max<LONG>(wa.top + pad, std::min<LONG>(p.y, wa.bottom - h - pad));
    return p;
}

} // namespace

namespace hud {

void Show(int method) {
    if (!ReadDword(DK_REG_KEY, L"HudShow", 0)) return;   // Windows tắt sẵn: biểu tượng ở khay đã đổi theo kiểu gõ
    if (!Ensure()) return;
    HDC sc = GetDC(nullptr);
    int dpi = sc ? GetDeviceCaps(sc, LOGPIXELSY) : 96;
    if (sc) ReleaseDC(nullptr, sc);
    REAL s = dpi / 96.0f;
    int w = (int)std::lround(176 * s), h = (int)std::lround(104 * s);
    if (!Render(method, w, h, s)) return;
    t_size = {w, h};
    t_pos = Place(w, h, (int)std::lround(8 * s));
    KillTimer(t_hwnd, kTimerFade);
    t_alpha = 255;
    Present(255);
    SetWindowPos(t_hwnd, HWND_TOPMOST, t_pos.x, t_pos.y, w, h, SWP_NOACTIVATE | SWP_SHOWWINDOW);
    SetTimer(t_hwnd, kTimerHide, kHoldMs, nullptr);   // đổi liên tục: đặt lại giờ, chỉ lần cuối mới mờ dần
}

void Destroy() {
    if (t_hwnd) { DestroyWindow(t_hwnd); t_hwnd = nullptr; }
    if (t_bmp) { DeleteObject(t_bmp); t_bmp = nullptr; }
    UnregisterClassW(kClass, g_hInst);   // còn cửa sổ ở luồng khác thì thất bại, không sao
}

} // namespace hud
