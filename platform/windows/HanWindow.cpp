/*
 * SPDX-FileCopyrightText: 2026 Devamanussānaṃ
 * SPDX-License-Identifier: PolyForm-Noncommercial-1.0.0
 * Copyright (C) 2026 Devamanussānaṃ. See LICENSE.
 */

#include "HanWindow.h"
#include "Globals.h"
#include <algorithm>

namespace {

const wchar_t kClass[] = L"DhammaKeyHan";

// Mỗi luồng giao diện của ứng dụng có một TextService, nên cửa sổ và trạng thái thuộc về luồng (như Hud.cpp)
thread_local HWND t_hwnd = nullptr;
thread_local hanwin::View t_view;
thread_local HFONT t_fontText = nullptr, t_fontSmall = nullptr;
thread_local int t_fontDpi = 0;
thread_local bool t_fontTrad = false;
thread_local bool t_light = true;

struct Palette { COLORREF bg, border, text, muted, accent, preedit; };

bool LightTheme() {
    HKEY k;
    DWORD v = 0, sz = sizeof(v), type = 0;
    if (RegOpenKeyExW(HKEY_CURRENT_USER, L"Software\\Microsoft\\Windows\\CurrentVersion\\Themes\\Personalize", 0, KEY_READ, &k) != ERROR_SUCCESS)
        return true;
    if (RegQueryValueExW(k, L"AppsUseLightTheme", nullptr, &type, (BYTE*)&v, &sz) != ERROR_SUCCESS || type != REG_DWORD) v = 1;
    RegCloseKey(k);
    return v != 0;
}

Palette Colors(bool light) {
    // Bảng màu bộ nhận diện: Măng cụt #4B1E3F, Cơm trắng #F8F4EE, Tím sương #D9C3D2
    if (light) return {RGB(0xF8, 0xF4, 0xEE), RGB(0xC9, 0xBB, 0xC4), RGB(0x2B, 0x21, 0x19), RGB(0x80, 0x72, 0x7A), RGB(0x4B, 0x1E, 0x3F), RGB(0x6A, 0x5B, 0x49)};
    return {RGB(0x2A, 0x0F, 0x24), RGB(0x5A, 0x3A, 0x52), RGB(0xF8, 0xF4, 0xEE), RGB(0xA8, 0x95, 0xA2), RGB(0xD9, 0xC3, 0xD2), RGB(0xC8, 0xB6, 0xC2)};
}

void MakeFonts(int dpi, bool trad) {
    if (t_fontText && t_fontDpi == dpi && t_fontTrad == trad) return;
    if (t_fontText) DeleteObject(t_fontText);
    if (t_fontSmall) DeleteObject(t_fontSmall);
    // GDI tự thay phông khi máy thiếu: YaHei cho chữ Giản, JhengHei cho chữ Phồn
    const wchar_t* face = trad ? L"Microsoft JhengHei UI" : L"Microsoft YaHei UI";
    t_fontText = CreateFontW(-MulDiv(19, dpi, 96), 0, 0, 0, FW_NORMAL, FALSE, FALSE, FALSE, DEFAULT_CHARSET,
                             OUT_DEFAULT_PRECIS, CLIP_DEFAULT_PRECIS, CLEARTYPE_QUALITY, DEFAULT_PITCH, face);
    t_fontSmall = CreateFontW(-MulDiv(14, dpi, 96), 0, 0, 0, FW_NORMAL, FALSE, FALSE, FALSE, DEFAULT_CHARSET,
                              OUT_DEFAULT_PRECIS, CLIP_DEFAULT_PRECIS, CLEARTYPE_QUALITY, DEFAULT_PITCH, L"Segoe UI");
    t_fontDpi = dpi;
    t_fontTrad = trad;
}

int TextWidth(HDC dc, HFONT font, const std::wstring& s) {
    if (s.empty()) return 0;
    HGDIOBJ old = SelectObject(dc, font);
    SIZE sz = {};
    GetTextExtentPoint32W(dc, s.c_str(), (int)s.size(), &sz);
    SelectObject(dc, old);
    return sz.cx;
}

int TextHeight(HDC dc, HFONT font) {
    HGDIOBJ old = SelectObject(dc, font);
    TEXTMETRICW tm = {};
    GetTextMetricsW(dc, &tm);
    SelectObject(dc, old);
    return tm.tmHeight;
}

void DrawAt(HDC dc, HFONT font, COLORREF color, int x, int y, const std::wstring& s) {
    if (s.empty()) return;
    HGDIOBJ old = SelectObject(dc, font);
    SetTextColor(dc, color);
    TextOutW(dc, x, y, s.c_str(), (int)s.size());
    SelectObject(dc, old);
}

struct Layout { int w, h, padX, padY, gap; int preedY, candY; };

Layout Measure(HDC dc, int dpi) {
    Layout L = {};
    L.padX = MulDiv(10, dpi, 96); L.padY = MulDiv(6, dpi, 96); L.gap = MulDiv(14, dpi, 96);
    int hT = TextHeight(dc, t_fontText), hS = TextHeight(dc, t_fontSmall);
    int wPre = TextWidth(dc, t_fontSmall, t_view.preedit);
    int wCand = 0;
    for (size_t i = 0; i < t_view.cands.size(); ++i) {
        std::wstring idx = std::to_wstring(i + 1) + L" ";
        wCand += TextWidth(dc, t_fontSmall, idx) + TextWidth(dc, t_fontText, t_view.cands[i]) + (i + 1 < t_view.cands.size() ? L.gap : 0);
    }
    if (t_view.pages > 1) {
        std::wstring pg = L"‹ " + std::to_wstring(t_view.page + 1) + L"/" + std::to_wstring(t_view.pages) + L" ›";
        wCand += L.gap + TextWidth(dc, t_fontSmall, pg);
    }
    L.preedY = L.padY;
    L.candY = L.padY + hS + MulDiv(4, dpi, 96);
    bool anyCand = !t_view.cands.empty();
    L.w = (std::max)(wPre, wCand) + 2 * L.padX;
    L.w = (std::max)(L.w, MulDiv(120, dpi, 96));
    L.h = L.candY + (anyCand ? hT : 0) + L.padY;
    if (!anyCand) L.h = L.preedY + hS + L.padY;
    return L;
}

void Paint(HWND hwnd) {
    PAINTSTRUCT ps;
    HDC dc = BeginPaint(hwnd, &ps);
    RECT rc;
    GetClientRect(hwnd, &rc);
    Palette p = Colors(t_light);
    HBRUSH bg = CreateSolidBrush(p.bg);
    FillRect(dc, &rc, bg);
    DeleteObject(bg);
    HBRUSH bd = CreateSolidBrush(p.border);
    FrameRect(dc, &rc, bd);
    DeleteObject(bd);
    SetBkMode(dc, TRANSPARENT);
    int dpi = GetDeviceCaps(dc, LOGPIXELSY);
    Layout L = Measure(dc, dpi);
    DrawAt(dc, t_fontSmall, p.preedit, L.padX, L.preedY, t_view.preedit);
    int x = L.padX;
    for (size_t i = 0; i < t_view.cands.size(); ++i) {
        std::wstring idx = std::to_wstring(i + 1) + L" ";
        DrawAt(dc, t_fontSmall, p.muted, x, L.candY + MulDiv(4, dpi, 96), idx);
        x += TextWidth(dc, t_fontSmall, idx);
        DrawAt(dc, t_fontText, i == 0 ? p.accent : p.text, x, L.candY, t_view.cands[i]);   // ứng viên đầu: chốt bằng dấu cách
        x += TextWidth(dc, t_fontText, t_view.cands[i]) + L.gap;
    }
    if (t_view.pages > 1) {
        std::wstring pg = L"‹ " + std::to_wstring(t_view.page + 1) + L"/" + std::to_wstring(t_view.pages) + L" ›";
        DrawAt(dc, t_fontSmall, p.muted, x, L.candY + MulDiv(4, dpi, 96), pg);
    }
    EndPaint(hwnd, &ps);
}

LRESULT CALLBACK WndProc(HWND hwnd, UINT msg, WPARAM wp, LPARAM lp) {
    if (msg == WM_PAINT) { Paint(hwnd); return 0; }
    if (msg == WM_ERASEBKGND) return 1;
    if (msg == WM_MOUSEACTIVATE) return MA_NOACTIVATE;
    if (msg == WM_NCHITTEST) return HTTRANSPARENT;   // chỉ chọn bằng bàn phím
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
        wc.hCursor = LoadCursorW(nullptr, IDC_ARROW);
        if (!RegisterClassExW(&wc)) return false;
    }
    t_hwnd = CreateWindowExW(WS_EX_TOPMOST | WS_EX_TOOLWINDOW | WS_EX_NOACTIVATE | WS_EX_TRANSPARENT,
                             kClass, L"DhammaKey Han", WS_POPUP, 0, 0, 1, 1, nullptr, nullptr, g_hInst, nullptr);
    return t_hwnd != nullptr;
}

} // namespace

namespace hanwin {

void Show(const View& view, const RECT& anchor) {
    if (!Ensure()) return;
    t_view = view;
    t_light = LightTheme();
    HDC sc = GetDC(nullptr);
    int dpi = sc ? GetDeviceCaps(sc, LOGPIXELSY) : 96;
    MakeFonts(dpi, view.traditional);
    Layout L = sc ? Measure(sc, dpi) : Layout{200, 60, 8, 6, 12, 6, 30};
    if (sc) ReleaseDC(nullptr, sc);

    POINT c = {anchor.left, anchor.bottom};
    MONITORINFO mi = {sizeof(mi)};
    GetMonitorInfoW(MonitorFromPoint(c, MONITOR_DEFAULTTONEAREST), &mi);
    RECT wa = mi.rcWork;
    int gap = MulDiv(4, dpi, 96);
    int x = anchor.left, y = anchor.bottom + gap;
    if (y + L.h > wa.bottom) y = anchor.top - L.h - gap;     // sát đáy: đặt phía trên dòng đang gõ
    x = std::max<int>(wa.left, std::min<int>(x, wa.right - L.w));
    y = std::max<int>(wa.top, y);
    SetWindowPos(t_hwnd, HWND_TOPMOST, x, y, L.w, L.h, SWP_NOACTIVATE | SWP_SHOWWINDOW);
    InvalidateRect(t_hwnd, nullptr, TRUE);
    UpdateWindow(t_hwnd);
}

void Hide() {
    if (t_hwnd) ShowWindow(t_hwnd, SW_HIDE);
    t_view = View();   // không giữ chữ đã gõ trong bộ nhớ sau khi ẩn
}

void Destroy() {
    if (t_hwnd) { DestroyWindow(t_hwnd); t_hwnd = nullptr; }
    if (t_fontText) { DeleteObject(t_fontText); t_fontText = nullptr; }
    if (t_fontSmall) { DeleteObject(t_fontSmall); t_fontSmall = nullptr; }
    t_fontDpi = 0;
    t_view = View();   // không giữ lại chữ đã gõ
    UnregisterClassW(kClass, g_hInst);   // còn cửa sổ ở luồng khác thì thất bại, không sao
}

} // namespace hanwin
