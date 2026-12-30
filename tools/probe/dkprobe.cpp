// SPDX-FileCopyrightText: 2026 Devamanussānaṃ
// SPDX-License-Identifier: PolyForm-Noncommercial-1.0.0
// Copyright (C) 2026 Devamanussānaṃ. See LICENSE.

// dkprobe - kiểm DhammaKey đã cài có NẠP ĐƯỢC vào một tiến trình cùng loại chip với chương trình này không.
// Dùng trên máy dựng Windows ARM của CI: dựng ba bản x86, x64, arm64, chạy từng bản sau khi cài bộ cài arm64.
// Không thử gõ (cần màn hình và ứng dụng thật); chỉ kiểm phần khó nhất: Windows tìm đúng DLL qua COM.
// In ra: kiểu chip của tiến trình, mã HRESULT, và tệp DhammaKey*.dll đã nạp. Trả 0 nếu đạt.
#include <windows.h>
#include <psapi.h>
#include <cstdio>
#include <cwchar>
#pragma comment(lib, "ole32.lib")
#pragma comment(lib, "psapi.lib")

static const CLSID kClsid = {0x83dbf8f6, 0xb142, 0x4729, {0xb1, 0x19, 0xe9, 0x7b, 0xb9, 0x41, 0xbb, 0x71}};

int wmain(int argc, wchar_t** argv) {
    const wchar_t* expect = argc > 1 ? argv[1] : nullptr;   // tên tệp DLL mong đợi (vd DhammaKey_arm64.dll)
#if defined(_M_ARM64)
    const char* arch = "arm64";
#elif defined(_M_X64)
    const char* arch = "x64";
#else
    const char* arch = "x86";
#endif
    if (FAILED(CoInitializeEx(nullptr, COINIT_APARTMENTTHREADED))) { std::printf("[%s] CoInitializeEx loi\n", arch); return 2; }
    IUnknown* obj = nullptr;
    HRESULT hr = CoCreateInstance(kClsid, nullptr, CLSCTX_INPROC_SERVER, IID_IUnknown, (void**)&obj);
    std::printf("[%s] CoCreateInstance: 0x%08lX\n", arch, (unsigned long)hr);
    bool found = false;
    HMODULE mods[1024]; DWORD need = 0;
    if (EnumProcessModules(GetCurrentProcess(), mods, sizeof(mods), &need)) {
        for (DWORD i = 0; i < need / sizeof(HMODULE); ++i) {
            wchar_t path[MAX_PATH];
            if (!GetModuleFileNameW(mods[i], path, MAX_PATH)) continue;
            const wchar_t* name = wcsrchr(path, L'\\'); name = name ? name + 1 : path;
            if (_wcsnicmp(name, L"DhammaKey", 9) == 0) {
                std::wprintf(L"[%hs] da nap: %ls\n", arch, path);
                if (!expect || _wcsicmp(name, expect) == 0) found = true;
            }
        }
    }
    if (obj) obj->Release();
    CoUninitialize();
    bool ok = SUCCEEDED(hr) && found;
    std::printf("[%s] %s\n", arch, ok ? "DAT" : "KHONG DAT");
    return ok ? 0 : 1;
}
