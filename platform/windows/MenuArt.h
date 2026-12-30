/*
 * SPDX-FileCopyrightText: 2026 Devamanussānaṃ
 * SPDX-License-Identifier: PolyForm-Noncommercial-1.0.0
 * Copyright (C) 2026 Devamanussānaṃ. See LICENSE.
 */

#pragma once
// Menu chuột phải ở khay: biểu tượng nét mảnh cho các mục, vẽ bằng GDI+ (có từ Windows XP).
// Chân menu có logo DhammaKey đã bỏ (Tổng Biên tập duyệt mẫu 28/12/2026).
#include <windows.h>

namespace menuart {

enum Icon { ICON_PALI, ICON_OFF, ICON_CHARSET, ICON_SETTINGS, ICON_ABOUT,
           ICON_CS_UNICODE, ICON_CS_COMBINING, ICON_CS_OLDFONT, ICON_CS_TEXT,   // danh sách Bảng mã (0.3.34)
           ICON_UPDATE,     // mũi tên vòng: Kiểm tra cập nhật (0.4.0)
           ICON_HAN };      // chữ 中: gõ tiếng Hoa (Beta)

bool Begin();                    // khởi động GDI+ — gọi trước khi dựng menu
void End();                      // tắt GDI+ — gọi sau khi menu đóng
HBITMAP MakeIcon(Icon kind);     // ảnh 32-bit có kênh alpha cho MENUITEMINFO::hbmpItem; người gọi DeleteObject

} // namespace menuart
