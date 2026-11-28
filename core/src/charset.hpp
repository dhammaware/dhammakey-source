/*
 * SPDX-FileCopyrightText: 2026 Ujudhammo
 * SPDX-License-Identifier: PolyForm-Noncommercial-1.0.0
 * Copyright (C) 2026 Ujudhammo. See LICENSE.
 */
#pragma once
// Bảng mã tiếng Việt cũ (0.3.20): đổi chữ Unicode dựng sẵn sang cách ghi của từng bảng mã.
#include <string>

namespace dk {

// Đổi một chuỗi Unicode dựng sẵn (NFC) sang bảng mã cs (DK_CHARSET_*).
// Bảng mã 8-bit (TCVN3, VNI, VPS, VISCII) trả về mỗi byte thành ký tự mà phông .VnTime, VNI-Times, VPS…
// gắn với byte đó (gần như Windows-1252, xem legacyChar). CP1258 trả về chữ Unicode của bảng mã 1258.
// Chữ không có trong bảng mã (Pāli ā ṃ…) giữ nguyên Unicode, trừ NCR (mọi chữ ngoài ASCII thành &#…;).
std::u32string toCharset(const std::u32string& nfc, int cs);

} // namespace dk
