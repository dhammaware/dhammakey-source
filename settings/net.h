/*
 * SPDX-FileCopyrightText: 2026 Devamanussānaṃ
 * SPDX-License-Identifier: PolyForm-Noncommercial-1.0.0
 * Copyright (C) 2026 Devamanussānaṃ. See LICENSE.
 */

#pragma once
#include <QByteArray>
#include <QString>
#include <functional>

// Gửi/nhận qua mạng. Windows dùng WinHTTP (có sẵn HTTPS, không cần OpenSSL).
namespace net {

struct Response {
    int status = 0;       // mã HTTP (200 = thành công), 0 = không kết nối được
    QByteArray body;
    QString error;        // mô tả lỗi cho người dùng (theo ngôn ngữ giao diện), rỗng nếu ổn
    bool cancelled = false;  // người dùng đã hủy
    bool ok() const { return error.isEmpty() && status >= 200 && status < 300; }
};

// progress(đã nhận, tổng số byte hoặc -1); trả false để hủy
using Progress = std::function<bool(qint64, qint64)>;

Response get(const QString& url, const Progress& progress = {});

// Nhãn User-Agent gửi kèm mỗi lần kết nối (Tổng Biên tập quyết 03/12/2026: đếm máy theo loại, không biết là ai):
//   DhammaKey/<x.y.z.B> (<windows|macos|linux> <đời hệ điều hành>; <x64|x86|arm64|khac>; <lý do>)
// Chỉ có loại máy và số bản; không mã máy, không tên máy, không tên tài khoản. Chính sách bảo mật mục 3 ghi điều này.
// Lý do: "tuan" (tự kiểm 7 ngày một lần), "ngay" (kiểm bản vá), "tay" (người dùng bấm; mặc định).
void setReason(const char* reason);
QByteArray userAgent();
Response postForm(const QString& url, const QByteArray& formData);

} // namespace net
