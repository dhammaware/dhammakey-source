/*
 * SPDX-FileCopyrightText: 2026 Devamanussānaṃ
 * SPDX-License-Identifier: PolyForm-Noncommercial-1.0.0
 * Copyright (C) 2026 Devamanussānaṃ. See LICENSE.
 */

// Chọn chữ menu, khung báo theo ngôn ngữ giao diện (29/12/2026). Ba ngôn ngữ đủ chữ lấy từ UiText.h;
// ngôn ngữ Beta tra theo câu tiếng Anh ở settings/lang, không có thì hiện tiếng Anh.
#pragma once
#include <windows.h>
#include <map>
#include <mutex>
#include <string>
#include <utility>
#include "../../settings/lang/lang_all.h"

inline const wchar_t* DkPickText(int ui, const wchar_t* vi, const wchar_t* en, const wchar_t* zh) {
    if (ui == 2) return zh;
    if (ui == 0) return vi;
    if (ui < 3 || ui > kDkUiLangLast) return en;
    // Giữ chuỗi đã đổi sang UTF-16 để con trỏ trả ra còn dùng được
    static std::mutex lock;
    static std::map<std::pair<int, std::wstring>, std::wstring> cache;
    std::lock_guard<std::mutex> guard(lock);
    const auto key = std::make_pair(ui, std::wstring(en));
    auto it = cache.find(key);
    if (it == cache.end()) {
        std::wstring out(en);
        char narrow[1024];
        if (WideCharToMultiByte(CP_UTF8, 0, en, -1, narrow, sizeof(narrow), nullptr, nullptr) > 0) {
            if (const char* t = dkExtraText(ui, narrow)) {
                wchar_t wide[1024];
                if (MultiByteToWideChar(CP_UTF8, 0, t, -1, wide, 1024) > 0) out = wide;
            }
        }
        it = cache.emplace(key, out).first;
    }
    return it->second.c_str();
}

// Phông của khung báo theo chữ viết của ngôn ngữ giao diện
inline const wchar_t* DkUiFont(int ui) {
    switch (ui) {
        case 2: return L"Microsoft YaHei";
        case 3: return L"Myanmar Text";
        case 4: return L"Leelawadee UI";
        case 5: return L"Malgun Gothic";
        case 6: return L"Yu Gothic UI";
        case 7: return L"Microsoft JhengHei UI";
        default: return L"Segoe UI";
    }
}
