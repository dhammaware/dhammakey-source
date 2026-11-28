/*
 * SPDX-FileCopyrightText: 2026 Ujudhammo
 * SPDX-License-Identifier: PolyForm-Noncommercial-1.0.0
 * Copyright (C) 2026 Ujudhammo. See LICENSE.
 */

#pragma once
// Menu chuột phải ở khay (0.3.20, duyệt mẫu 15/11/2026): biểu tượng nét mảnh cho các mục,
// chân menu tự vẽ có logo DhammaKey kèm slogan, chấm xanh của chữ ṃ nảy như bóng tennis
// (nảy tại chỗ → bật cao, to dần → rơi ra khỏi phím xuống nền menu → nảy thấp dần → nhảy về chỗ cũ),
// dòng © 2026 Ujudhammo canh giữa câu slogan. Vẽ bằng GDI+ (có từ Windows XP), nền theo uxtheme.
#include <windows.h>

namespace menuart {

enum Icon { ICON_PALI, ICON_OFF, ICON_CHARSET, ICON_SETTINGS, ICON_ABOUT,
           ICON_CS_UNICODE, ICON_CS_COMBINING, ICON_CS_OLDFONT, ICON_CS_TEXT,   // danh sách Bảng mã (0.3.34)
           ICON_UPDATE };   // mũi tên vòng: Kiểm tra cập nhật (0.4.0)
constexpr UINT ID_FOOTER = 900;  // mục chân menu (tự vẽ, không bấm được)

bool Begin();                    // khởi động GDI+ — gọi trước khi dựng menu
void End();                      // tắt GDI+ — gọi sau khi menu đóng
HBITMAP MakeIcon(Icon kind);     // ảnh 32-bit có kênh alpha cho MENUITEMINFO::hbmpItem; người gọi DeleteObject
HWND CreateOwner(POINT pt);      // cửa sổ chủ của menu: đo, vẽ và chạy hoạt cảnh chân menu
void DestroyOwner(HWND owner);

} // namespace menuart
