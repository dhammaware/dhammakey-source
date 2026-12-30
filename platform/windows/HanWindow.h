/*
 * SPDX-FileCopyrightText: 2026 Devamanussānaṃ
 * SPDX-License-Identifier: PolyForm-Noncommercial-1.0.0
 * Copyright (C) 2026 Devamanussānaṃ. See LICENSE.
 */
#pragma once
// HanWindow.h - cửa sổ chọn chữ của bộ gõ Hán (Pinyin, Beta). Cùng cách làm với Hud.cpp: cửa sổ nổi không giành
// tiêu điểm, bấm xuyên qua, mỗi luồng giao diện một cửa sổ. Chỉ vẽ chữ trong bộ nhớ, không ghi gì ra đĩa.
#include <string>
#include <vector>
#include <windows.h>

namespace hanwin {

struct View {
    std::wstring preedit;              // chữ la-tinh đang soạn (đã tách âm tiết)
    std::vector<std::wstring> cands;   // ứng viên của trang hiện tại (đánh số 1..9)
    int page = 0;
    int pages = 0;
    bool traditional = false;          // chọn phông theo Giản hay Phồn
};

// anchor: hình chữ nhật của chữ đang soạn, toạ độ màn hình. Cửa sổ nằm ngay dưới (hoặc trên nếu sát đáy màn hình).
void Show(const View& view, const RECT& anchor);
void Hide();
void Destroy();   // gọi khi TextService tắt trên luồng này

}
