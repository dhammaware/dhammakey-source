/*
 * SPDX-FileCopyrightText: 2026 Ujudhammo
 * SPDX-License-Identifier: PolyForm-Noncommercial-1.0.0
 * Copyright (C) 2026 Ujudhammo. See LICENSE.
 */
#pragma once
// Hud.h - popup ngắn báo đổi kiểu gõ V/P/E (26/11/2026, cùng thiết kế với bản macOS bản dựng 24).
// Tray icon nay luôn là bánh xe Pháp; mỗi lần người dùng đổi kiểu gõ thì hiện ô nhỏ 5 giây rồi mờ dần 3 giây.
// Không lấy tiêu điểm, bấm xuyên qua. Vị trí theo registry HudPos: 0 = cạnh bánh xe ở khay hệ thống, 1 = gần chỗ gõ.
namespace hud {
void Show(int method);   // gọi trên luồng giao diện của ứng dụng (luồng của TextService)
void Destroy();          // gọi khi TextService tắt trên luồng này
}
