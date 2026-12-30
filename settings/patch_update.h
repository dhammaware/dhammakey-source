// SPDX-FileCopyrightText: 2026 Devamanussānaṃ
// SPDX-License-Identifier: PolyForm-Noncommercial-1.0.0
// Copyright (C) 2026 Devamanussānaṃ. See LICENSE.
#pragma once
// Cập nhật vá (doc "DhammaKey — Cập nhật vá 1.1" mục 4): đọc mục "patch" trong latest.json, tải bản kê và chữ ký,
// kiểm chữ ký bằng khoá công khai nhúng trong chương trình, chỉ tải phần đổi, dựng thư mục phiên bản mới, ghi current.json.
// Không dùng quyền quản trị. Chạy trên luồng phụ (gọi mạng, ghi đĩa).
#include <QString>

namespace patchupd {

struct Result {
    bool checked = false;   // đã đọc được thông tin trên máy chủ
    bool available = false; // có bản vá mới hơn bản đang dùng
    bool updated = false;   // đã tải, kiểm và đặt xong
    QString version, notes, notes_en, error;
};

// "win-x64", "mac-arm64", "linux-x64"... theo máy đang chạy.
QString platformId();
// Thư mục dữ liệu cập nhật của người dùng (không cần quyền quản trị).
QString dataRoot();
// Chạy trọn quy trình. currentVersion dạng "x.y.z" hoặc "x.y.z.BUILD" (bản đang chạy).
Result run(const QString& currentVersion);

}  // namespace patchupd
