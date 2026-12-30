/*
 * SPDX-FileCopyrightText: 2026 Devamanussānaṃ
 * SPDX-License-Identifier: PolyForm-Noncommercial-1.0.0
 * Copyright (C) 2026 Devamanussānaṃ. See LICENSE.
 */

#include "LangBar.h"
#include "dk_core_shim.h"
#include "Guard.h"
#include "TextService.h"
#include "MenuArt.h"
#include "UiText.h"
#include "UiLangText.h"
#include "SystemUiLang.h"
#include <olectl.h>
#include <shellapi.h>
#include <string>
#include <vector>

namespace {

// GUID_LBI_INPUTMODE: Windows 8+ chỉ hiện ở khay hệ thống mục mang GUID này
const GUID kLbiInputMode = {0x2C77A81E, 0x41CC, 0x4178, {0xA3, 0xA7, 0x5F, 0x8A, 0x98, 0x75, 0x68, 0xE6}};
const DWORD kSinkCookie = 0x444B4C42; // "DKLB"

enum { ID_TELEX = 1 + DK_METHOD_TELEX, ID_VNI = 1 + DK_METHOD_VNI, ID_VIQR = 1 + DK_METHOD_VIQR,
       ID_PALI = 1 + DK_METHOD_PALI_VELTHUIS, ID_HAN = 1 + DK_METHOD_HAN_PINYIN, ID_OFF = 1 + DK_METHOD_OFF, ID_SETTINGS = 100, ID_CONVERT = 103, ID_VIET = 104, ID_HAN_SC = 105, ID_HAN_TC = 106,
       ID_CHARSET = 200 /* + DK_CHARSET_* (bảng mã, 0.3.20) */ };

// Bảng mã trong menu khay (0.3.20, duyệt mẫu 15/11/2026): tên đầy đủ trong danh sách, tên ngắn
// trên dòng "Bảng mã: …"; nhóm = vạch ngăn trước mục đó.
// icon, tag: biểu tượng theo nhóm và nhãn nhóm bên phải (0.3.34, duyệt mẫu gộp A+B 16/11/2026).
struct CharsetItem { int id; const wchar_t* full; const wchar_t* shortName; bool sepBefore; int icon; const wchar_t* tag; };
static const CharsetItem kCharsets[] = {
    {DK_CHARSET_UNICODE, L"Unicode dựng sẵn", L"Unicode", false, menuart::ICON_CS_UNICODE, L"Mặc định"},
    {DK_CHARSET_UNICODE_COMBINING, L"Unicode tổ hợp", L"Unicode tổ hợp", false, menuart::ICON_CS_COMBINING, nullptr},
    {DK_CHARSET_TCVN3, L"TCVN3 (ABC) · .VnTime", L"TCVN3 (ABC)", true, menuart::ICON_CS_OLDFONT, L"Phông cũ"},
    {DK_CHARSET_VNI, L"VNI Windows · VNI-Times", L"VNI Windows", false, menuart::ICON_CS_OLDFONT, L"Phông cũ"},
    {DK_CHARSET_VPS, L"VPS", L"VPS", false, menuart::ICON_CS_OLDFONT, L"Phông cũ"},
    {DK_CHARSET_VISCII, L"VISCII", L"VISCII", false, menuart::ICON_CS_OLDFONT, L"Phông cũ"},
    {DK_CHARSET_CP1258, L"Windows CP 1258", L"CP 1258", false, menuart::ICON_CS_OLDFONT, L"Phông cũ"},
    {DK_CHARSET_VIQR, L"VIQR", L"VIQR", true, menuart::ICON_CS_TEXT, L"Chữ thường"},
    {DK_CHARSET_NCR_DEC, L"NCR thập phân · &#7879;", L"NCR thập phân", false, menuart::ICON_CS_TEXT, L"Chữ thường"},
    {DK_CHARSET_NCR_HEX, L"NCR thập lục · &#x1EC7;", L"NCR thập lục", false, menuart::ICON_CS_TEXT, L"Chữ thường"},
};

// Dòng trong danh sách Bảng mã: "&" phải viết đôi (trong menu "&" đánh dấu phím tắt, trước 0.3.34 chữ & của
// "&#7879;" biến mất); nhãn nhóm đứng sau dấu Tab nên căn sang phải như cột phím tắt.
static int UiLangNow();   // 0 Việt, 1 Anh, 2 Hoa (định nghĩa bên dưới)
static const wchar_t* Tr(const wchar_t* vi, const wchar_t* en, const wchar_t* zh) {
    return DkPickText(UiLangNow(), vi, en, zh);
}
// Phần chữ tiếng Việt trong tên và nhãn nhóm của bảng mã, đổi theo ngôn ngữ giao diện
static std::wstring CharsetWords(std::wstring t) {
    static const wchar_t* const kWords[][3] = {
        {DK_TXT_UNICODE_PRECOMPOSED},
        {DK_TXT_UNICODE_COMBINING},
        {DK_TXT_NCR_DECIMAL},
        {DK_TXT_NCR_HEXADECIMAL},
        {DK_TXT_DEFAULT},
        {DK_TXT_OLD_FONTS},
        {DK_TXT_PLAIN_TEXT}};
    for (const auto& w : kWords) {
        const size_t at = t.find(w[0]);
        if (at != std::wstring::npos) t.replace(at, wcslen(w[0]), Tr(w[0], w[1], w[2]));
    }
    return t;
}

static std::wstring CharsetMenuText(const CharsetItem& c, bool withTag) {
    const std::wstring full = CharsetWords(c.full);
    std::wstring t;
    for (const wchar_t ch : full) { if (ch == L'&') t += L'&'; t += ch; }
    if (withTag && c.tag) { t += L'\t'; t += CharsetWords(c.tag); }
    return t;
}

static std::wstring CharsetLabel(int cs) {
    for (const auto& c : kCharsets)
        if (c.id == cs) return std::wstring(Tr(DK_TXT_CHARSET)) + CharsetWords(c.shortName);
    return Tr(DK_TXT_CHARSET2);
}

// Mở cửa sổ cài đặt: DhammaKeySettings.exe nằm cạnh DLL 64-bit (C:\Program Files\DhammaKey).
// DLL 32-bit nằm ở Program Files (x86) nên phải tìm sang thư mục 64-bit.
void LaunchSettings(const wchar_t* args = nullptr) {
    wchar_t path[MAX_PATH] = {};
    HMODULE self = nullptr;
    GetModuleHandleExW(GET_MODULE_HANDLE_EX_FLAG_FROM_ADDRESS | GET_MODULE_HANDLE_EX_FLAG_UNCHANGED_REFCOUNT,
                       (LPCWSTR)&LaunchSettings, &self);
    GetModuleFileNameW(self, path, MAX_PATH);
    std::wstring exe = path;
    size_t slash = exe.find_last_of(L'\\');
    exe = (slash == std::wstring::npos ? std::wstring() : exe.substr(0, slash + 1)) + L"DhammaKeySettings.exe";
    if (GetFileAttributesW(exe.c_str()) == INVALID_FILE_ATTRIBUTES) {
        wchar_t alt[MAX_PATH] = {};
        if (ExpandEnvironmentStringsW(L"%ProgramW6432%\\DhammaKey\\DhammaKeySettings.exe", alt, MAX_PATH))
            exe = alt;
    }
    // Bản vá của Bảng điều khiển (đã kiểm chữ ký) nếu có; không thì bản trong bộ cài
    if (const char* pe = dkx_patched_settings_exe(); pe && *pe) {
        int n = MultiByteToWideChar(CP_UTF8, 0, pe, -1, nullptr, 0);
        std::wstring w((size_t)(n > 0 ? n : 1), L'\0');
        if (n > 0 && MultiByteToWideChar(CP_UTF8, 0, pe, -1, &w[0], n) > 0) {
            w.resize((size_t)n - 1);
            for (auto& c : w) if (c == L'/') c = L'\\';
            if (GetFileAttributesW(w.c_str()) != INVALID_FILE_ATTRIBUTES) exe = w;
        }
    }
    ShellExecuteW(nullptr, L"open", exe.c_str(), args, nullptr, SW_SHOWNORMAL);
}

const wchar_t* MethodName(int m) {
    switch (m) {
        case DK_METHOD_TELEX: return L"Telex";
        case DK_METHOD_VNI: return L"VNI";
        case DK_METHOD_VIQR: return L"VIQR";
        case DK_METHOD_PALI_VELTHUIS: return L"Pāli";
        case DK_METHOD_HAN_PINYIN: return Tr(DK_TXT_CHINESE_BETA);
    }
    return Tr(DK_TXT_OFF);
}

// Dự phòng khi không nạp được tray icon từ tài nguyên: vẽ phím vuông màu có một chữ trắng
HICON MakeIcon(wchar_t letter, COLORREF bg) {
    int sz = GetSystemMetrics(SM_CXSMICON);
    if (sz <= 0) sz = 16;
    BITMAPINFO bi = {};
    bi.bmiHeader.biSize = sizeof(BITMAPINFOHEADER);
    bi.bmiHeader.biWidth = sz;
    bi.bmiHeader.biHeight = -sz;
    bi.bmiHeader.biPlanes = 1;
    bi.bmiHeader.biBitCount = 32;
    bi.bmiHeader.biCompression = BI_RGB;
    void* bits = nullptr;
    HDC screen = GetDC(nullptr);
    HBITMAP color = CreateDIBSection(screen, &bi, DIB_RGB_COLORS, &bits, nullptr, 0);
    if (!color) { ReleaseDC(nullptr, screen); return nullptr; }
    HDC dc = CreateCompatibleDC(screen);
    HGDIOBJ oldBmp = SelectObject(dc, color);

    RECT rc = {0, 0, sz, sz};
    HBRUSH br = CreateSolidBrush(bg);
    FillRect(dc, &rc, br);
    DeleteObject(br);

    HFONT font = CreateFontW(-(sz * 13 / 16), 0, 0, 0, FW_BOLD, FALSE, FALSE, FALSE, DEFAULT_CHARSET,
                             OUT_DEFAULT_PRECIS, CLIP_DEFAULT_PRECIS, ANTIALIASED_QUALITY,
                             DEFAULT_PITCH, L"Segoe UI");
    HGDIOBJ oldFont = SelectObject(dc, font);
    SetBkMode(dc, TRANSPARENT);
    SetTextColor(dc, RGB(255, 255, 255));
    wchar_t s[2] = {letter, 0};
    DrawTextW(dc, s, 1, &rc, DT_CENTER | DT_VCENTER | DT_SINGLELINE | DT_NOPREFIX);
    SelectObject(dc, oldFont);
    DeleteObject(font);
    SelectObject(dc, oldBmp);
    DeleteDC(dc);
    ReleaseDC(nullptr, screen);
    GdiFlush();

    // GDI không ghi kênh alpha: đặt đục toàn bộ, chừa 4 góc trong suốt cho mềm
    DWORD* px = (DWORD*)bits;
    for (int y = 0; y < sz; ++y)
        for (int x = 0; x < sz; ++x) {
            bool corner = (x == 0 || x == sz - 1) && (y == 0 || y == sz - 1);
            px[y * sz + x] = corner ? 0 : (px[y * sz + x] | 0xFF000000);
        }

    std::vector<BYTE> zeros(((sz + 15) / 16) * 2 * sz, 0);
    HBITMAP mask = CreateBitmap(sz, sz, 1, 1, zeros.data());
    ICONINFO ii = {};
    ii.fIcon = TRUE;
    ii.hbmMask = mask;
    ii.hbmColor = color;
    HICON icon = CreateIconIndirect(&ii);
    DeleteObject(mask);
    DeleteObject(color);
    return icon;
}

DWORD ReadDword(HKEY root, const wchar_t* key, const wchar_t* name, DWORD def) {
    HKEY k;
    if (RegOpenKeyExW(root, key, 0, KEY_READ, &k) != ERROR_SUCCESS) return def;
    DWORD v = def, sz = sizeof(v), type = 0;
    if (RegQueryValueExW(k, name, nullptr, &type, (BYTE*)&v, &sz) != ERROR_SUCCESS || type != REG_DWORD) v = def;
    RegCloseKey(k);
    return v;
}

// Thanh tác vụ sáng? (Windows 10 1903+ có giá trị SystemUsesLightTheme; máy cũ hơn: thanh tác vụ tối)
bool TaskbarIsLight() {
    return ReadDword(HKEY_CURRENT_USER, L"Software\\Microsoft\\Windows\\CurrentVersion\\Themes\\Personalize",
                     L"SystemUsesLightTheme", 0) != 0;
}

// Ngôn ngữ giao diện (0.4.0, bước 2): cùng registry UiLang với Cài đặt. 0 = Tiếng Việt, 1 = English, 2 = 中文.
static int UiLangNow() {
    const int v = (int)ReadDword(HKEY_CURRENT_USER, DK_REG_KEY, L"UiLang", (DWORD)-1);
    return v >= 0 ? v : DkSystemUiLang();  // chưa tự chọn thì theo ngôn ngữ Windows
}

// Nạp tray icon phím ṃ mang chữ bộ gõ theo trạng thái và màu thanh tác vụ (02/12/2026; bánh xe cam để dành cho Hub).
// Tệp .ico có sẵn 16/20/24/32/40/48/64 px nên ở 100–400% Windows lấy đúng cỡ, không phải co giãn.
HICON LoadTrayIcon(int state, bool pali, bool han = false) {
    int sz = GetSystemMetrics(SM_CXSMICON);
    if (sz <= 0) sz = 16;
    const int glyph = state == 1 ? 2 : state == 2 ? 3 : han ? 4 : (pali ? 1 : 0);
    int id = DK_KEY_ID(glyph, TaskbarIsLight() ? 0 : 1);
    return (HICON)LoadImageW(g_hInst, MAKEINTRESOURCEW(id), IMAGE_ICON, sz, sz, LR_DEFAULTCOLOR);
}

} // namespace

void LaunchDhammaKeySettings(const wchar_t* args) { LaunchSettings(args); }

LangBarButton::LangBarButton(TextService* ts) : ts_(ts) {}

LangBarButton::~LangBarButton() {
    if (sink_) sink_->Release();
}

STDMETHODIMP LangBarButton::QueryInterface(REFIID riid, void** ppv) {
    if (!ppv) return E_INVALIDARG;
    *ppv = nullptr;
    if (riid == IID_IUnknown || riid == IID_ITfLangBarItem || riid == IID_ITfLangBarItemButton)
        *ppv = static_cast<ITfLangBarItemButton*>(this);
    else if (riid == IID_ITfSource)
        *ppv = static_cast<ITfSource*>(this);
    if (!*ppv) return E_NOINTERFACE;
    AddRef();
    return S_OK;
}
STDMETHODIMP_(ULONG) LangBarButton::AddRef() { return InterlockedIncrement(&refs_); }
STDMETHODIMP_(ULONG) LangBarButton::Release() {
    LONG r = InterlockedDecrement(&refs_);
    if (!r) delete this;
    return r;
}

STDMETHODIMP LangBarButton::GetInfo(TF_LANGBARITEMINFO* info) {
    if (!info) return E_INVALIDARG;
    info->clsidService = CLSID_DhammaKey;
    info->guidItem = kLbiInputMode;
    info->dwStyle = TF_LBI_STYLE_BTN_BUTTON | TF_LBI_STYLE_SHOWNINTRAY;
    info->ulSort = 0;
    lstrcpynW(info->szDescription, L"DhammaKey", TF_LBI_DESC_MAXLEN);
    return S_OK;
}

STDMETHODIMP LangBarButton::GetStatus(DWORD* status) {
    if (!status) return E_INVALIDARG;
    *status = 0;
    return S_OK;
}

STDMETHODIMP LangBarButton::GetTooltipString(BSTR* tip) {
    if (!tip) return E_INVALIDARG;
    int m = ts_ ? ts_->Method() : DK_METHOD_OFF;
    std::wstring s = L"DhammaKey – ";
    s += MethodName(m);
    if (ts_ && ts_->Guard() && m != DK_METHOD_OFF)
        {
        const int k = ts_->Guard();
        const wchar_t* where = k == guard::PASSWORD ? Tr(guard::KindName(k), DK_TXT_FIELD_PASSWORD)
                             : k == guard::URL ? Tr(guard::KindName(k), DK_TXT_FIELD_URL)
                             : k == guard::CONSOLE ? Tr(guard::KindName(k), DK_TXT_FIELD_CONSOLE)
                             : Tr(guard::KindName(k), DK_TXT_FIELD_EMAIL_NUMBER);
        s += std::wstring(L"\n") + where + Tr(DK_TXT_DIACRITICS_OFF_FOR_NOW);
    }
    else if (ts_ && ts_->HasConflict() && m != DK_METHOD_OFF)
        s += std::wstring(L"\n") + Tr(DK_TXT_WARNING) + ts_->ConflictName() +
             Tr(DK_TXT_IS_RUNNING_AND_MAY_CAUSE_WRONG_TYP);
    else
        s += Tr(DK_TXT_RIGHT_CLICK_TO_CHOOSE_A_MODE);
    *tip = SysAllocString(s.c_str());
    return *tip ? S_OK : E_OUTOFMEMORY;
}

STDMETHODIMP LangBarButton::GetText(BSTR* text) {
    if (!text) return E_INVALIDARG;
    *text = SysAllocString(MethodName(ts_ ? ts_->Method() : DK_METHOD_OFF));
    return *text ? S_OK : E_OUTOFMEMORY;
}

STDMETHODIMP LangBarButton::GetIcon(HICON* icon) {
    if (!icon) return E_INVALIDARG;
    int m = ts_ ? ts_->Method() : DK_METHOD_OFF;
    if (ts_ && ts_->HanAscii()) m = DK_METHOD_OFF;   // Shift đang tạm gõ tiếng Anh trong kiểu Hán
    // Trạng thái biểu tượng: 0 đang gõ (Việt/Pāli) · 1 tắt hoặc ô mật khẩu (0.3.23) · 2 xung đột bộ gõ khác.
    // Chữ trên biểu tượng theo kiểu gõ: Vi, Pā, 中, EN; khi đổi còn có popup (Hud.cpp).
    int state = 0;
    if (m == DK_METHOD_OFF || (ts_ && ts_->Guard())) state = 1;
    else if (ts_ && ts_->HasConflict()) state = 2;
    *icon = LoadTrayIcon(state, m == DK_METHOD_PALI_VELTHUIS, m == DK_METHOD_HAN_PINYIN);
    if (!*icon) {
        static const wchar_t letters[] = {L'V', L'E', L'V'};
        static const COLORREF colors[] = {RGB(0x4B, 0x1E, 0x3F), RGB(110, 110, 110), RGB(0xB3, 0x26, 0x1E)};
        *icon = MakeIcon(state ? letters[state] : m == DK_METHOD_PALI_VELTHUIS ? L'P' : m == DK_METHOD_HAN_PINYIN ? L'中' : letters[0], colors[state]);
    }
    return *icon ? S_OK : E_FAIL;
}

STDMETHODIMP LangBarButton::OnClick(TfLBIClick click, POINT pt, const RECT*) {
    if (!ts_) return S_OK;
    if (click == TF_LBI_CLK_LEFT) ts_->CycleFromTray();
    else ShowMenu(pt);
    return S_OK;
}

// Menu kiểu thanh ngôn ngữ (Windows 7)
namespace {
// Một mục trong danh sách "Kiểu gõ" của ngôn ngữ đang chọn
struct StyleItem { UINT id; std::wstring text; bool checked; };

// Kiểu gõ phụ theo ngôn ngữ đang chọn (đang tắt thì theo tiếng Việt); trả nhãn "Kiểu gõ: …"
std::wstring StyleItems(TextService* ts, std::vector<StyleItem>& out) {
    const int m = ts->Method();
    std::wstring current;
    if (m == DK_METHOD_HAN_PINYIN) {
        const bool trad = ts->HanTraditional();
        out = {{ID_HAN_SC, Tr(DK_TXT_SIMPLIFIED), !trad}, {ID_HAN_TC, Tr(DK_TXT_TRADITIONAL), trad}};
    } else if (m == DK_METHOD_PALI_VELTHUIS) {
        out = {{ID_PALI, L"Velthuis", true}};
    } else {
        const int v = dk_method_is_viet(m) ? m : ts->LastVietMethod();
        out = {{ID_TELEX, L"Telex", v == DK_METHOD_TELEX}, {ID_VNI, L"VNI", v == DK_METHOD_VNI},
               {ID_VIQR, L"VIQR", v == DK_METHOD_VIQR}};
    }
    for (const auto& it : out) if (it.checked) current = it.text;
    return Tr(DK_TXT_INPUT_STYLE) + current;
}
}  // namespace

STDMETHODIMP LangBarButton::InitMenu(ITfMenu* menu) {
    if (!menu || !ts_) return S_OK;
    const int m = ts_->Method();
    auto item = [](ITfMenu* to, UINT id, const std::wstring& text, bool checked) {
        to->AddMenuItem(id, checked ? TF_LBMENUF_CHECKED : 0, nullptr, nullptr, text.c_str(), (ULONG)text.size(), nullptr);
    };
    if (ts_->VietEnabled() || dk_method_is_viet(m)) item(menu, ID_VIET, Tr(DK_TXT_VIETNAMESE), dk_method_is_viet(m));
    if (ts_->HanMenuVisible()) item(menu, ID_HAN, Tr(DK_TXT_MENU_CHINESE), m == DK_METHOD_HAN_PINYIN);
    if (ts_->PaliEnabled() || m == DK_METHOD_PALI_VELTHUIS)
        item(menu, ID_PALI, Tr(DK_TXT_MENU_PALI), m == DK_METHOD_PALI_VELTHUIS);
    item(menu, ID_OFF, Tr(DK_TXT_OFF_TYPE_ENGLISH), m == DK_METHOD_OFF);
    menu->AddMenuItem(0, TF_LBMENUF_SEPARATOR, nullptr, nullptr, nullptr, 0, nullptr);
    // "Kiểu gõ" chỉ có nghĩa với tiếng Việt và tiếng Hoa, "Bảng mã" chỉ với tiếng Việt
    if (dk_method_is_viet(m) || m == DK_METHOD_HAN_PINYIN) {
        std::vector<StyleItem> styles;
        const std::wstring label = StyleItems(ts_, styles);
        ITfMenu* sub = nullptr;
        menu->AddMenuItem(0, TF_LBMENUF_SUBMENU, nullptr, nullptr, label.c_str(), (ULONG)label.size(), &sub);
        if (sub) {
            for (const auto& s : styles) item(sub, s.id, s.text, s.checked);
            sub->Release();
        }
    }
    if (dk_method_is_viet(m)) {   // Bảng mã (0.3.20)
        std::wstring label = CharsetLabel(ts_->Charset());
        ITfMenu* sub = nullptr;
        menu->AddMenuItem(0, TF_LBMENUF_SUBMENU, nullptr, nullptr, label.c_str(), (ULONG)label.size(), &sub);
        if (sub) {
            int cur = ts_->Charset();
            for (const auto& c : kCharsets) {
                if (c.sepBefore) sub->AddMenuItem(0, TF_LBMENUF_SEPARATOR, nullptr, nullptr, nullptr, 0, nullptr);
                std::wstring txt = CharsetMenuText(c, false);
                sub->AddMenuItem(ID_CHARSET + c.id, c.id == cur ? TF_LBMENUF_CHECKED : 0, nullptr, nullptr,
                                 txt.c_str(), (ULONG)txt.size(), nullptr);
            }
            sub->Release();
        }
        menu->AddMenuItem(0, TF_LBMENUF_SEPARATOR, nullptr, nullptr, nullptr, 0, nullptr);
    }
    std::wstring convert = Tr(DK_TXT_CONVERT_TEXT);
    menu->AddMenuItem(ID_CONVERT, 0, nullptr, nullptr, convert.c_str(), (ULONG)convert.size(), nullptr);
    std::wstring settings = Tr(DK_TXT_DHAMMAKEY_CONTROL_PANEL);
    menu->AddMenuItem(ID_SETTINGS, 0, nullptr, nullptr, settings.c_str(), (ULONG)settings.size(), nullptr);
    return S_OK;
}

STDMETHODIMP LangBarButton::OnMenuSelect(UINT id) {
    if (id == ID_SETTINGS) { LaunchSettings(); return S_OK; }
    if (id == ID_CONVERT) { LaunchSettings(L"--convert"); return S_OK; }
    if (ts_ && id >= ID_CHARSET && id < ID_CHARSET + DK_CHARSET_COUNT) { ts_->ChooseCharset((int)id - ID_CHARSET); return S_OK; }
    if (ts_ && id == ID_VIET) ts_->ChooseMethod(ts_->LastVietMethod());
    else if (ts_ && (id == ID_HAN_SC || id == ID_HAN_TC)) ts_->ChooseHanScript(id == ID_HAN_TC);
    else if (ts_ && id >= 1 && id <= 6) ts_->ChooseMethod((int)id - 1);
    return S_OK;
}

void LangBarButton::ShowMenu(POINT pt) {
    // Menu khay (mẫu duyệt 29/12/2026): mỗi ngôn ngữ một dòng, "Kiểu gõ: …" và "Bảng mã: …" mở danh sách bên cạnh.
    // Kiểm tra cập nhật và Về DhammaKey nằm ở Bảng điều khiển, trang Cập nhật.
    int m = ts_->Method();
    HMENU menu = CreatePopupMenu();
    HMENU csMenu = CreatePopupMenu();
    if (!menu || !csMenu) { if (menu) DestroyMenu(menu); if (csMenu) DestroyMenu(csMenu); return; }
    bool art = menuart::Begin();
    std::vector<HBITMAP> bitmaps;
    auto setIcon = [&](UINT id, menuart::Icon kind, bool byPos = false) {
        if (!art) return;
        HBITMAP b = menuart::MakeIcon(kind);
        if (!b) return;
        bitmaps.push_back(b);
        MENUITEMINFOW mi = {};
        mi.cbSize = sizeof(mi);
        mi.fMask = MIIM_BITMAP;
        mi.hbmpItem = b;
        SetMenuItemInfoW(menu, id, byPos ? TRUE : FALSE, &mi);
    };
    auto add = [&](UINT id, const wchar_t* text, bool checked) {
        AppendMenuW(menu, MF_STRING | (checked ? MF_CHECKED : 0), id, text);
    };
    // Mỗi ngôn ngữ một dòng thường, bấm là chọn (mẫu duyệt 29/12/2026)
    if (ts_->VietEnabled() || dk_method_is_viet(m)) add(ID_VIET, Tr(DK_TXT_VIETNAMESE), dk_method_is_viet(m));
    if (ts_->HanMenuVisible()) {   // Beta: chỉ hiện khi bật cờ HanBeta
        add(ID_HAN, Tr(DK_TXT_MENU_CHINESE), m == DK_METHOD_HAN_PINYIN);
        setIcon(ID_HAN, menuart::ICON_HAN);
    }
    std::wstring pali = std::wstring(Tr(DK_TXT_MENU_PALI)) + L"\tCtrl+Shift+P";
    if (ts_->PaliEnabled() || m == DK_METHOD_PALI_VELTHUIS) {
        add(ID_PALI, pali.c_str(), m == DK_METHOD_PALI_VELTHUIS);
        setIcon(ID_PALI, menuart::ICON_PALI);
    }
    AppendMenuW(menu, MF_SEPARATOR, 0, nullptr);
    if (dk_method_is_viet(m) || m == DK_METHOD_HAN_PINYIN) {   // Kiểu gõ phụ của ngôn ngữ đang chọn
        std::vector<StyleItem> styles;
        const std::wstring label = StyleItems(ts_, styles);
        HMENU sub = CreatePopupMenu();
        if (sub) {
            for (const auto& s : styles) AppendMenuW(sub, MF_STRING | (s.checked ? MF_CHECKED : 0), s.id, s.text.c_str());
            AppendMenuW(menu, MF_POPUP, (UINT_PTR)sub, label.c_str());
        }
    }
    int cur = ts_->Charset();
    for (const auto& c : kCharsets) {
        if (c.sepBefore) AppendMenuW(csMenu, MF_SEPARATOR, 0, nullptr);
        std::wstring txt = CharsetMenuText(c, true);
        AppendMenuW(csMenu, MF_STRING | (c.id == cur ? MF_CHECKED : 0), ID_CHARSET + c.id, txt.c_str());
        if (art) {
            HBITMAP b = menuart::MakeIcon((menuart::Icon)c.icon);
            if (b) {
                bitmaps.push_back(b);
                MENUITEMINFOW mi = {};
                mi.cbSize = sizeof(mi);
                mi.fMask = MIIM_BITMAP;
                mi.hbmpItem = b;
                SetMenuItemInfoW(csMenu, ID_CHARSET + c.id, FALSE, &mi);
            }
        }
    }
    if (dk_method_is_viet(m)) {
        std::wstring csLabel = CharsetLabel(cur);
        AppendMenuW(menu, MF_POPUP, (UINT_PTR)csMenu, csLabel.c_str());
        setIcon(GetMenuItemCount(menu) - 1, menuart::ICON_CHARSET, true);
    } else {
        DestroyMenu(csMenu);   // không gắn vào menu thì phải tự huỷ
    }
    AppendMenuW(menu, MF_STRING, ID_CONVERT, Tr(DK_TXT_CONVERT_TEXT));   // giai đoạn 1 (02/12/2026)
    AppendMenuW(menu, MF_SEPARATOR, 0, nullptr);
    AppendMenuW(menu, MF_STRING, ID_SETTINGS, Tr(DK_TXT_DHAMMAKEY_CONTROL_PANEL));
    setIcon(ID_SETTINGS, menuart::ICON_SETTINGS);
    // Menu cần một cửa sổ chủ
    HWND prev = GetForegroundWindow();
    HWND owner = CreateWindowExW(WS_EX_TOOLWINDOW, L"STATIC", L"", WS_POPUP,
                                 pt.x, pt.y, 0, 0, nullptr, nullptr, nullptr, nullptr);
    if (owner) SetForegroundWindow(owner);
    UINT cmd = (UINT)TrackPopupMenuEx(menu, TPM_RETURNCMD | TPM_RIGHTBUTTON | TPM_BOTTOMALIGN | TPM_NONOTIFY,
                                      pt.x, pt.y, owner, nullptr);
    if (owner) DestroyWindow(owner);
    DestroyMenu(menu);   // huỷ luôn menu con csMenu
    for (HBITMAP b : bitmaps) DeleteObject(b);
    if (art) menuart::End();
    if (prev) SetForegroundWindow(prev);
    if (cmd == ID_SETTINGS) LaunchSettings();
    else if (cmd == ID_CONVERT) LaunchSettings(L"--convert");
    else if (cmd >= ID_CHARSET && cmd < (UINT)(ID_CHARSET + DK_CHARSET_COUNT) && ts_) ts_->ChooseCharset((int)cmd - ID_CHARSET);
    else if (cmd == ID_VIET && ts_) ts_->ChooseMethod(ts_->LastVietMethod());
    else if ((cmd == ID_HAN_SC || cmd == ID_HAN_TC) && ts_) ts_->ChooseHanScript(cmd == ID_HAN_TC);
    else if (cmd && cmd <= ID_HAN && ts_) ts_->ChooseMethod((int)cmd - 1);
}

STDMETHODIMP LangBarButton::AdviseSink(REFIID riid, IUnknown* punk, DWORD* cookie) {
    if (!punk || !cookie) return E_INVALIDARG;
    if (riid != IID_ITfLangBarItemSink) return CONNECT_E_CANNOTCONNECT;
    if (sink_) return CONNECT_E_ADVISELIMIT;
    if (FAILED(punk->QueryInterface(IID_ITfLangBarItemSink, (void**)&sink_))) { sink_ = nullptr; return E_NOINTERFACE; }
    *cookie = kSinkCookie;
    return S_OK;
}

STDMETHODIMP LangBarButton::UnadviseSink(DWORD cookie) {
    if (cookie != kSinkCookie || !sink_) return CONNECT_E_NOCONNECTION;
    sink_->Release();
    sink_ = nullptr;
    return S_OK;
}

void LangBarButton::Refresh() {
    if (sink_) sink_->OnUpdate(TF_LBI_ICON | TF_LBI_TEXT | TF_LBI_TOOLTIP);
}

void LangBarButton::Detach() {
    ts_ = nullptr;
}
