/*
 * SPDX-FileCopyrightText: 2026 Devamanussānaṃ
 * SPDX-License-Identifier: PolyForm-Noncommercial-1.0.0
 * Copyright (C) 2026 Devamanussānaṃ. See LICENSE.
 */

// Các ngôn ngữ giao diện Beta (29/12/2026), dùng chung cho Bảng điều khiển, menu và khung báo.
// Mã UiLang: 0 Việt, 1 Anh, 2 Hoa giản thể (ba ngôn ngữ đủ chữ, ở strings.h và UiText.h);
// 3 Miến, 4 Thái, 5 Hàn, 6 Nhật, 7 Hoa phồn thể. Câu nào chưa có thì hiện tiếng Anh. Không dùng Qt.
#pragma once
#include <cstring>

struct DkPair {
    const char* en;
    const char* text;
};

#include "lang_my.h"
#include "lang_th.h"
#include "lang_ko.h"
#include "lang_ja.h"
#include "lang_zht.h"

inline constexpr int kDkUiLangLast = 7;

template <int N>
inline const char* dkFind(const DkPair (&t)[N], const char* en) {
    for (const DkPair& p : t)
        if (std::strcmp(p.en, en) == 0) return p.text;
    return nullptr;
}

// Chữ của ngôn ngữ Beta cho câu tiếng Anh này; nullptr nếu không có (hoặc ui không phải ngôn ngữ Beta)
inline const char* dkExtraText(int ui, const char* en) {
    switch (ui) {
        case 3: return dkFind(kDkMy, en);
        case 4: return dkFind(kDkTh, en);
        case 5: return dkFind(kDkKo, en);
        case 6: return dkFind(kDkJa, en);
        case 7: return dkFind(kDkZhHant, en);
        default: return nullptr;
    }
}
