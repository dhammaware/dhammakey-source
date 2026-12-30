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
            const int l = dkUiLangForTag(tag);
            if (l >= 0) return l;
        }
        return kDkUiLangFallback;
    }();
    return lang;
}
