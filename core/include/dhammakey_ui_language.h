/*
 * SPDX-FileCopyrightText: 2026 Devamanussānaṃ
 * SPDX-License-Identifier: PolyForm-Noncommercial-1.0.0
 * Copyright (C) 2026 Devamanussānaṃ. See LICENSE.
 */

// Ngôn ngữ giao diện mặc định khi người dùng chưa tự chọn: theo danh sách ngôn ngữ của hệ điều hành,
// ngôn ngữ nào chưa có gói thì xét tiếp, cuối cùng dùng tiếng Anh. Mã trả về trùng UiLang (lang/lang_all.h).
#pragma once
#include <string>

inline constexpr int kDkUiLangFallback = 1;  // English

// Nhận thẻ kiểu "vi-VN", "zh_TW", "zh-Hant-HK", "th"; trả -1 nếu chưa có gói cho ngôn ngữ này
inline int dkUiLangForTag(const std::string& tag) {
    std::string t;
    for (char c : tag) {
        if (c == '.' || c == '@') break;  // bỏ phần mã hoá kiểu POSIX
        t += c == '_' ? '-' : static_cast<char>(c >= 'A' && c <= 'Z' ? c + 32 : c);
    }
    t += '-';
    const std::string primary = t.substr(0, t.find('-'));
    if (primary == "vi") return 0;
    if (primary == "en") return 1;
    if (primary == "my") return 3;
    if (primary == "th") return 4;
    if (primary == "ko") return 5;
    if (primary == "ja") return 6;
    if (primary != "zh") return -1;
    auto has = [&](const char* sub) { return t.find(std::string("-") + sub + "-") != std::string::npos; };
    if (has("hans")) return 2;
    return has("hant") || has("tw") || has("hk") || has("mo") ? 7 : 2;
}

// Người Việt hay dùng máy tiếng Anh: máy đang tiếng Anh mà vùng, vị trí hoặc múi giờ là Việt Nam thì mở tiếng Việt.
// Nhận biết hoàn toàn trên máy, không dùng địa chỉ IP.
inline int dkUiLangForSystemTag(const std::string& tag, bool inVietnam) {
    const int l = dkUiLangForTag(tag);
    return l == 1 && inVietnam ? 0 : l;
}

// "vi_VN.UTF-8", "en-VN" → đúng
inline bool dkTagInVietnam(const std::string& tag) {
    const std::string t = tag.substr(0, tag.find_first_of(".@"));
    if (t.size() < 3) return false;
    const std::string end = t.substr(t.size() - 3);
    return end == "_VN" || end == "-VN";
}

// Tên múi giờ IANA, kể cả dạng đường dẫn /usr/share/zoneinfo/...
inline bool dkZoneInVietnam(const std::string& zone) {
    return zone.find("Asia/Ho_Chi_Minh") != std::string::npos || zone.find("Asia/Saigon") != std::string::npos;
}
