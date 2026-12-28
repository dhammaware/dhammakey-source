/*
 * SPDX-FileCopyrightText: 2026 Ujudhammo
 * SPDX-License-Identifier: PolyForm-Noncommercial-1.0.0
 * Copyright (C) 2026 Ujudhammo. See LICENSE.
 */

#include "LangBar.h"
#include "dk_core_shim.h"
#include "Guard.h"
#include "TextService.h"
#include "MenuArt.h"
#include <olectl.h>
#include <shellapi.h>
#include <string>
#include <vector>

namespace {

// GUID_LBI_INPUTMODE: Windows 8+ chỉ hiện ở khay hệ thống mục mang GUID này
const GUID kLbiInputMode = {0x2C77A81E, 0x41CC, 0x4178, {0xA3, 0xA7, 0x5F, 0x8A, 0x98, 0x75, 0x68, 0xE6}};
const DWORD kSinkCookie = 0x444B4C42; // "DKLB"

enum { ID_TELEX = 1 + DK_METHOD_TELEX, ID_VNI = 1 + DK_METHOD_VNI, ID_VIQR = 1 + DK_METHOD_VIQR,
       ID_PALI = 1 + DK_METHOD_PALI_VELTHUIS, ID_HAN = 1 + DK_METHOD_HAN_PINYIN, ID_OFF = 1 + DK_METHOD_OFF, ID_SETTINGS = 100, ID_ABOUT = 101, ID_UPDATE = 102, ID_CONVERT = 103,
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
    const int l = UiLangNow();
    return l == 2 ? zh : l == 1 ? en : vi;
}
// Phần chữ tiếng Việt trong tên và nhãn nhóm của bảng mã, đổi theo ngôn ngữ giao diện
static std::wstring CharsetWords(std::wstring t) {
    static const wchar_t* const kWords[][3] = {
        {L"Unicode dựng sẵn", L"Unicode precomposed", L"Unicode 预组合"},
        {L"Unicode tổ hợp", L"Unicode combining", L"Unicode 组合"},
        {L"NCR thập phân", L"NCR decimal", L"NCR 十进制"},
        {L"NCR thập lục", L"NCR hexadecimal", L"NCR 十六进制"},
        {L"Mặc định", L"Default", L"默认"},
        {L"Phông cũ", L"Old fonts", L"旧字体"},
        {L"Chữ thường", L"Plain text", L"纯文本"}};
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
        if (c.id == cs) return std::wstring(Tr(L"Bảng mã: ", L"Charset: ", L"字符编码：")) + CharsetWords(c.shortName);
    return Tr(L"Bảng mã", L"Charset", L"字符编码");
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
        case DK_METHOD_HAN_PINYIN: return Tr(L"Hán · Beta", L"Chinese · Beta", L"中文 · Beta");
    }
    return Tr(L"Tắt", L"Off", L"关闭");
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
static int UiLangNow() { return (int)ReadDword(HKEY_CURRENT_USER, DK_REG_KEY, L"UiLang", 0); }

// Nạp tray icon phím ṃ mang chữ bộ gõ theo trạng thái và màu thanh tác vụ (02/12/2026; bánh xe cam để dành cho Hub).
// Tệp .ico có sẵn 16/20/24/32/40/48/64 px nên ở 100–400% Windows lấy đúng cỡ, không phải co giãn.
HICON LoadTrayIcon(int state, bool pali) {
    int sz = GetSystemMetrics(SM_CXSMICON);
    if (sz <= 0) sz = 16;
    const int glyph = state == 1 ? 2 : state == 2 ? 3 : (pali ? 1 : 0);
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
        const wchar_t* where = k == guard::PASSWORD ? Tr(guard::KindName(k), L"Password field", L"密码框")
                             : k == guard::URL ? Tr(guard::KindName(k), L"Address bar", L"地址栏")
                             : k == guard::CONSOLE ? Tr(guard::KindName(k), L"Command line", L"命令行")
                             : Tr(guard::KindName(k), L"Email or number field", L"邮箱或数字框");
        s += std::wstring(L"\n") + where + Tr(L" — tạm tắt gõ dấu", L" — diacritics off for now", L" — 暂时关闭加符号");
    }
    else if (ts_ && ts_->HasConflict() && m != DK_METHOD_OFF)
        s += std::wstring(L"\n") + Tr(L"Cảnh báo: ", L"Warning: ", L"注意：") + ts_->ConflictName() +
             Tr(L" đang chạy, có thể gõ sai. Hãy thoát chương trình ấy.", L" is running and may cause wrong typing. Please quit it.", L" 正在运行，可能导致输入错误。请退出该程序。");
    else
        s += Tr(L" (bấm chuột phải để chọn kiểu gõ)", L" (right-click to choose a mode)", L"（右键选择输入方式）");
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
    // Trạng thái biểu tượng: 0 đang gõ (Việt/Pāli) · 1 tắt hoặc ô mật khẩu (0.3.23) · 2 xung đột bộ gõ khác.
    // Chế độ V/P/E hiện ở popup khi đổi (Hud.cpp), không còn chữ trên biểu tượng.
    int state = 0;
    if (m == DK_METHOD_OFF || (ts_ && ts_->Guard())) state = 1;
    else if (ts_ && ts_->HasConflict()) state = 2;
    *icon = m == DK_METHOD_HAN_PINYIN && state == 0 ? MakeIcon(L'H', RGB(0x4B, 0x1E, 0x3F))   // kiểu Hán (Beta): chưa có biểu tượng riêng
                                                    : LoadTrayIcon(state, m == DK_METHOD_PALI_VELTHUIS);
    if (!*icon) {
        static const wchar_t letters[] = {L'V', L'E', L'V'};
        static const COLORREF colors[] = {RGB(0x4B, 0x1E, 0x3F), RGB(110, 110, 110), RGB(0xB3, 0x26, 0x1E)};
        *icon = MakeIcon(m == DK_METHOD_PALI_VELTHUIS && state == 0 ? L'P' : letters[state], colors[state]);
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
STDMETHODIMP LangBarButton::InitMenu(ITfMenu* menu) {
    if (!menu || !ts_) return S_OK;
    int m = ts_->Method();
    struct { UINT id; const wchar_t* text; } items[] = {
        {ID_TELEX, L"Telex"}, {ID_VNI, L"VNI"}, {ID_VIQR, L"VIQR"},
        {ID_PALI, L"Pāli (Velthuis)"}, {ID_OFF, Tr(L"Tắt – gõ tiếng Anh", L"Off – type English", L"关闭 – 输入英文")},
        {ID_HAN, Tr(L"Hán (Pinyin) · Beta", L"Chinese (Pinyin) · Beta", L"中文（拼音）· Beta")},
    };
    for (auto& it : items) {
        if (it.id == ID_HAN && !ts_->HanMenuVisible()) continue;
        DWORD fl = ((int)it.id - 1 == m) ? TF_LBMENUF_CHECKED : 0;
        menu->AddMenuItem(it.id, fl, nullptr, nullptr, it.text, (ULONG)wcslen(it.text), nullptr);
    }
    menu->AddMenuItem(0, TF_LBMENUF_SEPARATOR, nullptr, nullptr, nullptr, 0, nullptr);
    {   // Bảng mã (0.3.20)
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
    std::wstring convert = Tr(L"Chuyển mã văn bản…", L"Convert text…", L"文字编码转换…");
    menu->AddMenuItem(ID_CONVERT, 0, nullptr, nullptr, convert.c_str(), (ULONG)convert.size(), nullptr);
    std::wstring settings = Tr(L"Bảng điều khiển DhammaKey…", L"DhammaKey control panel…", L"DhammaKey 控制面板…");
    menu->AddMenuItem(ID_SETTINGS, 0, nullptr, nullptr, settings.c_str(), (ULONG)settings.size(), nullptr);
    std::wstring update = Tr(L"Kiểm tra cập nhật", L"Check for updates", L"检查更新");
    menu->AddMenuItem(ID_UPDATE, 0, nullptr, nullptr, update.c_str(), (ULONG)update.size(), nullptr);
    menu->AddMenuItem(0, TF_LBMENUF_SEPARATOR, nullptr, nullptr, nullptr, 0, nullptr);  // ngăn "Về chúng tôi" (0.3.15)
    std::wstring about = Tr(L"Về DhammaKey", L"About DhammaKey", L"关于 DhammaKey");  // đổi từ "Về chúng tôi" (yêu cầu 15/11/2026, bản 0.3.19)
    menu->AddMenuItem(ID_ABOUT, 0, nullptr, nullptr, about.c_str(), (ULONG)about.size(), nullptr);
    return S_OK;
}

STDMETHODIMP LangBarButton::OnMenuSelect(UINT id) {
    if (id == ID_SETTINGS) { LaunchSettings(); return S_OK; }
    if (id == ID_UPDATE) { LaunchSettings(L"--updates"); return S_OK; }
    if (id == ID_ABOUT) { LaunchSettings(L"--about"); return S_OK; }
    if (id == ID_CONVERT) { LaunchSettings(L"--convert"); return S_OK; }
    if (ts_ && id >= ID_CHARSET && id < ID_CHARSET + DK_CHARSET_COUNT) { ts_->ChooseCharset((int)id - ID_CHARSET); return S_OK; }
    if (ts_ && id >= 1 && id <= 6) ts_->ChooseMethod((int)id - 1);
    return S_OK;
}

void LangBarButton::ShowMenu(POINT pt) {
    // Menu khay (mẫu duyệt 28/12/2026): các kiểu gõ xếp theo nhóm có tiêu đề nhỏ, biểu tượng nét mảnh,
    // mục "Bảng mã: …" mở danh sách bên cạnh.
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
    auto add = [&](UINT id, const wchar_t* text) {
        AppendMenuW(menu, MF_STRING | (((int)id - 1 == m) ? MF_CHECKED : 0), id, text);
    };
    auto header = [&](const wchar_t* text) { AppendMenuW(menu, MF_STRING | MF_GRAYED, 0, text); };
    header(Tr(L"Tiếng Việt", L"Vietnamese", L"越南语"));
    add(ID_TELEX, L"Telex\tCtrl+Shift+Space");   // phím tắt Việt ↔ Anh ghi ở nhóm gõ tiếng Việt
    add(ID_VNI, L"VNI");
    add(ID_VIQR, L"VIQR");
    if (ts_->HanMenuVisible()) {   // Beta: chỉ hiện khi bật cờ HanBeta
        AppendMenuW(menu, MF_SEPARATOR, 0, nullptr);
        header(Tr(L"Tiếng Hoa", L"Chinese", L"中文"));
        add(ID_HAN, Tr(L"Hán (Pinyin) · Beta", L"Chinese (Pinyin) · Beta", L"中文（拼音）· Beta"));
        setIcon(ID_HAN, menuart::ICON_HAN);
    }
    AppendMenuW(menu, MF_SEPARATOR, 0, nullptr);
    header(L"Pāli");
    add(ID_PALI, L"Pāli (Velthuis)\tCtrl+Shift+P");
    setIcon(ID_PALI, menuart::ICON_PALI);
    AppendMenuW(menu, MF_SEPARATOR, 0, nullptr);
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
    std::wstring csLabel = CharsetLabel(cur);
    AppendMenuW(menu, MF_POPUP, (UINT_PTR)csMenu, csLabel.c_str());
    setIcon(GetMenuItemCount(menu) - 1, menuart::ICON_CHARSET, true);
    AppendMenuW(menu, MF_STRING, ID_CONVERT, Tr(L"Chuyển mã văn bản…", L"Convert text…", L"文字编码转换…"));   // giai đoạn 1 (02/12/2026)
    AppendMenuW(menu, MF_SEPARATOR, 0, nullptr);
    AppendMenuW(menu, MF_STRING, ID_SETTINGS, Tr(L"Bảng điều khiển DhammaKey…", L"DhammaKey control panel…", L"DhammaKey 控制面板…"));
    setIcon(ID_SETTINGS, menuart::ICON_SETTINGS);
    AppendMenuW(menu, MF_STRING, ID_UPDATE, Tr(L"Kiểm tra cập nhật", L"Check for updates", L"检查更新"));
    setIcon(ID_UPDATE, menuart::ICON_UPDATE);
    AppendMenuW(menu, MF_SEPARATOR, 0, nullptr);  // ngăn "Về DhammaKey" với Bảng điều khiển (0.3.15)
    AppendMenuW(menu, MF_STRING, ID_ABOUT, Tr(L"Về DhammaKey", L"About DhammaKey", L"关于 DhammaKey"));  // đổi từ "Về chúng tôi" (0.3.19)
    setIcon(ID_ABOUT, menuart::ICON_ABOUT);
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
    else if (cmd == ID_UPDATE) LaunchSettings(L"--updates");
    else if (cmd == ID_ABOUT) LaunchSettings(L"--about");
    else if (cmd == ID_CONVERT) LaunchSettings(L"--convert");
    else if (cmd >= ID_CHARSET && cmd < (UINT)(ID_CHARSET + DK_CHARSET_COUNT) && ts_) ts_->ChooseCharset((int)cmd - ID_CHARSET);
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
