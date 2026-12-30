// SPDX-FileCopyrightText: 2026 Devamanussānaṃ
// SPDX-License-Identifier: PolyForm-Noncommercial-1.0.0
// Copyright (C) 2026 Devamanussānaṃ. See LICENSE.

// DhammaKey.dll dạng Arm64X "chuyển tiếp bằng mã" (trình liên kết không dựng được bản chuyển tiếp thuần bằng .def).
// Mỗi hàm xuất chỉ nạp DLL thật cùng thư mục rồi gọi sang:
//   - bản arm64 (cl thường): DhammaKey_arm64.dll (ứng dụng arm64, rundll32 arm64)
//   - bản Arm64EC (cl /arm64EC): DhammaKey_x64.dll (ứng dụng x64 chạy giả lập)
// DLL thật được giữ nạp suốt đời tiến trình (đối tượng COM sống trong đó).
#include <windows.h>

extern "C" IMAGE_DOS_HEADER __ImageBase;

#if defined(_M_ARM64EC)
static const wchar_t kReal[] = L"DhammaKey_x64.dll";
#else
static const wchar_t kReal[] = L"DhammaKey_arm64.dll";
#endif

static HMODULE Real() {
    static HMODULE h = nullptr;
    if (h) return h;
    wchar_t p[MAX_PATH + 32];
    DWORD n = GetModuleFileNameW(reinterpret_cast<HMODULE>(&__ImageBase), p, MAX_PATH);
    if (n == 0 || n >= MAX_PATH) return nullptr;
    while (n > 0 && p[n - 1] != L'\\') --n;
    for (const wchar_t* s = kReal; *s; ++s) p[n++] = *s;
    p[n] = 0;
    h = LoadLibraryExW(p, nullptr, LOAD_WITH_ALTERED_SEARCH_PATH);
    return h;
}

template <class F> static F Fn(const char* name) {
    HMODULE h = Real();
    return h ? reinterpret_cast<F>(GetProcAddress(h, name)) : nullptr;
}

typedef HRESULT(STDAPICALLTYPE* PGetClassObject)(REFCLSID, REFIID, void**);
typedef HRESULT(STDAPICALLTYPE* PNoArg)();
typedef void(CALLBACK* PRun)(HWND, HINSTANCE, LPSTR, int);

extern "C" HRESULT STDAPICALLTYPE DllGetClassObject(REFCLSID c, REFIID i, void** pp) {
    if (pp) *pp = nullptr;
    auto f = Fn<PGetClassObject>("DllGetClassObject");
    return f ? f(c, i, pp) : CLASS_E_CLASSNOTAVAILABLE;
}
extern "C" HRESULT STDAPICALLTYPE DllCanUnloadNow() {
    return S_FALSE; // DLL thật luôn được giữ nạp, nên tệp chuyển tiếp cũng ở lại
}
extern "C" HRESULT STDAPICALLTYPE DllRegisterServer() {
    auto f = Fn<PNoArg>("DllRegisterServer");
    return f ? f() : E_FAIL;
}
extern "C" HRESULT STDAPICALLTYPE DllUnregisterServer() {
    auto f = Fn<PNoArg>("DllUnregisterServer");
    return f ? f() : E_FAIL;
}

#define DK_RUN(name)                                                       \
    extern "C" void CALLBACK name(HWND w, HINSTANCE i, LPSTR a, int s) {   \
        auto f = Fn<PRun>(#name);                                          \
        if (f) f(w, i, a, s);                                              \
    }
DK_RUN(DkSetupUser)
DK_RUN(DkLogon)
DK_RUN(DkSetDefault)
DK_RUN(DkUninstallUser)
