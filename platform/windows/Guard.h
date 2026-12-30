/*
 * SPDX-FileCopyrightText: 2026 Devamanussānaṃ
 * SPDX-License-Identifier: PolyForm-Noncommercial-1.0.0
 * Copyright (C) 2026 Devamanussānaṃ. See LICENSE.
 */

#pragma once
#include <windows.h>
#include <string>

// Tự tắt gõ dấu ở ô mật khẩu, thanh địa chỉ web, dòng lệnh (0.3.23).
// Chỉ đọc, không đổi trạng thái kiểu gõ đã lưu: rời ô là gõ dấu lại như cũ.
namespace guard {

enum Kind { NONE = 0, PASSWORD = 1, URL = 2, CONSOLE = 3, ASCII = 4 };

// Tên ngắn hiện ở chú thích biểu tượng khay
const wchar_t* KindName(int kind);

// Tiến trình này là cửa sổ dòng lệnh (cmd, PowerShell, Windows Terminal, conhost, mintty…)?
// Tính một lần cho cả tiến trình.
bool IsConsoleProcess();

// Ô đang có con trỏ là ô EDIT Win32 kiểu ES_PASSWORD, hoặc nằm trong cửa sổ dòng lệnh?
int FromFocusWindow();

// Ô đang có con trỏ được ứng dụng đánh dấu "được bảo vệ" (mật khẩu) qua MSAA
// (STATE_SYSTEM_PROTECTED). Chrome/Edge báo ô mật khẩu chỉ bằng IS_PRIVATE (61) — giống hệt
// ô thường trong cửa sổ ẩn danh — nên phải hỏi thêm bằng cách này (0.3.26).
// Trả về 1 = được bảo vệ, 2 = thanh địa chỉ của trình duyệt (0.3.34), 0 = không, -1 = chưa biết (ứng dụng chưa dựng xong thông tin trợ năng).
// info: chuỗi ngắn ghi lại từng bước, để dò lỗi (GuardLast).
int FocusIsProtected(std::wstring& info);

// Kiểu ô theo InputScope mà ứng dụng báo qua TSF (IS_PASSWORD, IS_URL…)
int FromInputScope(int scope);

} // namespace guard
