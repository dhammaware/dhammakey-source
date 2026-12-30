/*
 * SPDX-FileCopyrightText: 2026 Devamanussānaṃ
 * SPDX-License-Identifier: PolyForm-Noncommercial-1.0.0
 * Copyright (C) 2026 Devamanussānaṃ. See LICENSE.
 */

// Kiểm bảng chữ giao diện: câu nào cũng đủ mọi ngôn ngữ, giữ đúng chỗ thay %1, %2, không có khoá trùng.
#include <cstdio>
#include <set>
#include <string>
#include "../../settings/strings.h"
#include "../../settings/lang/lang_all.h"

static int failures = 0;

static std::string holes(const std::string& s) {
    std::string out;
    for (char c = '1'; c <= '9'; ++c)
        if (s.find(std::string("%") + c) != std::string::npos) out += c;
    return out;
}

static void check(const DkText& r) {
    const std::string vi = r.vi, en = r.en, zh = r.zh;
    if (vi.empty() || en.empty() || zh.empty() || holes(vi) != holes(en) || holes(en) != holes(zh)) {
        std::printf("Thiếu chữ hoặc lệch %%n: %s\n", r.en);
        ++failures;
    }
}

// Ngôn ngữ Beta: không khoá trùng, đúng chỗ thay %n, phủ đủ các câu của Bảng điều khiển
template <int N>
static void checkExtra(const char* code, const DkPair (&t)[N], const std::set<std::string>& base) {
    std::set<std::string> seen;
    for (const DkPair& p : t) {
        if (!seen.insert(p.en).second) { std::printf("%s trùng khoá: %s\n", code, p.en); ++failures; }
        if (std::string(p.text).empty() || holes(p.en) != holes(p.text)) { std::printf("%s lệch: %s\n", code, p.en); ++failures; }
    }
    int missing = 0;
    for (const std::string& k : base)
        if (!seen.count(k)) ++missing;
    if (missing) std::printf("%s: %d câu còn hiện tiếng Anh\n", code, missing);
}

int main() {
    std::set<std::string> vi, en;
    for (const DkText& r : kDkPageTexts) {
        check(r);
        if (!vi.insert(r.vi).second) { std::printf("Trùng câu Việt: %s\n", r.vi); ++failures; }
        if (!en.insert(r.en).second) { std::printf("Trùng câu Anh: %s\n", r.en); ++failures; }
    }
    for (const DkText& r : kDkRuntimeTexts) {
        check(r);
        if (!en.insert(r.en).second) { std::printf("Trùng câu Anh: %s\n", r.en); ++failures; }
    }
    checkExtra("my", kDkMy, en);
    checkExtra("th", kDkTh, en);
    checkExtra("ko", kDkKo, en);
    checkExtra("ja", kDkJa, en);
    checkExtra("zh-hant", kDkZhHant, en);
    return failures ? 1 : 0;
}
