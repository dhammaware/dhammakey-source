/*
 * SPDX-FileCopyrightText: 2026 Devamanussānaṃ
 * SPDX-License-Identifier: PolyForm-Noncommercial-1.0.0
 * Copyright (C) 2026 Devamanussānaṃ. See LICENSE.
 */

// Ngôn ngữ hiển thị của Windows, dùng khi registry chưa có UiLang (cùng quy tắc với Bảng điều khiển).
#pragma once
#include <windows.h>
#include <string>
#include "dhammakey_ui_language.h"

// Vùng định dạng hoặc vị trí của người dùng là Việt Nam. Không xét múi giờ: Windows dùng chung một múi với Thái Lan.
inline bool DkInVietnam() {
    wchar_t name[LOCALE_NAME_MAX_LENGTH] = {};
    if (GetUserDefaultLocaleName(name, LOCALE_NAME_MAX_LENGTH) > 0) {
        std::string tag;
        for (const wchar_t* p = name; *p; ++p) tag += static_cast<char>(*p);
        if (dkTagInVietnam(tag)) return true;
    }
    wchar_t iso[8] = {};
    const GEOID geo = GetUserGeoID(GEOCLASS_NATION);
    return geo != GEOID_NOT_AVAILABLE && GetGeoInfoW(geo, GEO_ISO2, iso, 8, 0) > 0 && lstrcmpiW(iso, L"VN") == 0;
}

inline int DkSystemUiLang() {
    static const int lang = [] {
        ULONG count = 0, len = 0;
        if (!GetUserPreferredUILanguages(MUI_LANGUAGE_NAME, &count, nullptr, &len) || len == 0) return kDkUiLangFallback;
        std::wstring list(len, L'\0');
        if (!GetUserPreferredUILanguages(MUI_LANGUAGE_NAME, &count, &list[0], &len)) return kDkUiLangFallback;
        // Danh sách các thẻ, ngăn nhau bằng ký tự 0
        for (size_t i = 0; i < list.size() && list[i]; ++i) {
            std::string tag;
            for (; i < list.size() && list[i]; ++i) tag += static_cast<char>(list[i]);
            const int l = dkUiLangForSystemTag(tag, DkInVietnam());
            if (l >= 0) return l;
        }
        return kDkUiLangFallback;
    }();
    return lang;
}
