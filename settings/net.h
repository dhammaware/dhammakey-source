/*
 * SPDX-FileCopyrightText: 2026 Ujudhammo
 * SPDX-License-Identifier: PolyForm-Noncommercial-1.0.0
 * Copyright (C) 2026 Ujudhammo. See LICENSE.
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
Response postForm(const QString& url, const QByteArray& formData);

} // namespace net
