/*
 * SPDX-FileCopyrightText: 2026 Devamanussānaṃ
 * SPDX-License-Identifier: PolyForm-Noncommercial-1.0.0
 * Copyright (C) 2026 Devamanussānaṃ. See LICENSE.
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

// Chiều ngược (công cụ chuyển mã văn bản, giai đoạn 1): đọc chuỗi ghi theo bảng mã cs, trả về Unicode dựng sẵn.
// Nhận cả hai dạng của bảng mã 8-bit: byte thô (U+0000–U+00FF) và ký tự Windows-1252 mà phông cũ dùng.
// Chữ không đọc được theo bảng mã giữ nguyên. TCVN3, VPS, VISCII ghi chữ hoa có dấu bằng mã chữ thường,
// nên chiều ngược ra chữ thường ở những chữ đó. Unicode tổ hợp (cả NFD) được ghép thành chữ dựng sẵn.
std::u32string fromCharset(const std::u32string& text, int cs);

// Chuyển cả đoạn văn từ bảng mã from sang bảng mã to (DK_CHARSET_*), qua Unicode dựng sẵn.
std::u32string convertText(const std::u32string& text, int from, int to);

} // namespace dk
