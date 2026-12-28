/*
 * SPDX-FileCopyrightText: 2026 Ujudhammo
 * SPDX-License-Identifier: PolyForm-Noncommercial-1.0.0
 * Copyright (C) 2026 Ujudhammo. See LICENSE.
 */

#pragma once
// Mã tài nguyên dùng chung cho DhammaKey.rc và mã C++ (chỉ #define, để rc.exe đọc được)

#define IDI_DHAMMAKEY 101
#define IDR_HAN_DATA 310    // bảng dữ liệu bộ gõ Hán (tools/han/build_han_data.py), nhúng lúc dựng
#define IDR_MENU_LOGO 300   // logo DhammaKey kèm slogan, không chấm — chân menu khay (0.3.20)

// Tray icon bánh xe Pháp (26/11/2026, thay bộ chữ V/P/E): IDI_WHEEL_BASE + trạng thái * 2 + nền
//   trạng thái: 0 = đang gõ (Việt/Pāli, cam), 1 = tắt hoặc ô mật khẩu (xám), 2 = xung đột bộ gõ khác (đỏ)
//   nền:        0 = thanh tác vụ sáng, 1 = thanh tác vụ tối
#define IDI_WHEEL_BASE 220
#define DK_WHEEL_ID(state, dark) (IDI_WHEEL_BASE + (state) * 2 + (dark))
// Bánh xe Pháp cam nay để dành cho Hub DhammaWare (02/12/2026); DhammaKey không dùng nữa.

// Tray icon DhammaKey (đã duyệt 02/12/2026): khung phím ṃ mang chữ bản địa của bộ gõ đang dùng
// (tools/tray/make_key_tray.py). IDI_KEY_BASE + chữ * 2 + nền
//   chữ: 0 = Vi (tiếng Việt), 1 = Pā (Pāli), 2 = EN (tắt hoặc ô mật khẩu), 3 = Vi nền đỏ (xung đột bộ gõ khác)
//   nền: 0 = thanh tác vụ sáng, 1 = thanh tác vụ tối (viền tím sương)
#define IDI_KEY_BASE 240
#define DK_KEY_ID(glyph, dark) (IDI_KEY_BASE + (glyph) * 2 + (dark))
