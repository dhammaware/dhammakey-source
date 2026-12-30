/*
 * SPDX-FileCopyrightText: 2026 Devamanussānaṃ
 * SPDX-License-Identifier: PolyForm-Noncommercial-1.0.0
 * Copyright (C) 2026 Devamanussānaṃ. See LICENSE.
 */

#pragma once
#include <string>

namespace dk {
// Trả ký tự Pali cho AltGr + key, hoặc 0 nếu phím không có ánh xạ.
char32_t paliAltGr(char32_t key, bool mDotAbove);
// Chuyển chuỗi gõ kiểu Velthuis sang chữ Pali/Sanskrit có dấu.
std::u32string velthuis(const std::u32string& in, bool mDotAbove);
}
