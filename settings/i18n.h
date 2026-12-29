/*
 * SPDX-FileCopyrightText: 2026 Ujudhammo
 * SPDX-License-Identifier: PolyForm-Noncommercial-1.0.0
 * Copyright (C) 2026 Ujudhammo. See LICENSE.
 */

// Tra bảng chữ (strings.h) cho Bảng điều khiển. Câu không có trong bảng giữ nguyên câu khoá.
#pragma once
#include <QHash>
#include <QString>
#include "strings.h"

// Việt → Anh: chỉ chữ cố định trên các trang
static QString dkEnglish(const QString& vi) {
    static const QHash<QString, QString> kTable = [] {
        QHash<QString, QString> t;
        for (const DkText& r : kDkPageTexts) t.insert(QString::fromUtf8(r.vi), QString::fromUtf8(r.en));
        return t;
    }();
    // Chú thích (i) được bọc trong <div style='white-space:normal'>…</div>: tra phần bên trong rồi bọc lại
    static const QString pre = QStringLiteral("<div style='white-space:normal'>"), post = QStringLiteral("</div>");
    if (vi.startsWith(pre) && vi.endsWith(post)) {
        const QString inner = vi.mid(pre.size(), vi.size() - pre.size() - post.size());
        const auto it = kTable.constFind(inner);
        return it == kTable.constEnd() ? vi : pre + it.value() + post;
    }
    // Dòng phiên bản ở trang Cập nhật: "Đang dùng DhammaKey 0.4.0"
    static const QString using_ = QStringLiteral("Đang dùng DhammaKey ");
    if (vi.startsWith(using_)) return QStringLiteral("Using DhammaKey ") + vi.mid(using_.size());
    const auto it = kTable.constFind(vi);
    return it == kTable.constEnd() ? vi : it.value();
}

// Anh → Hoa (giản thể): cả hai bảng
static QString dkChinese(const QString& en) {
    static const QHash<QString, QString> kTable = [] {
        QHash<QString, QString> t;
        for (const DkText& r : kDkPageTexts) t.insert(QString::fromUtf8(r.en), QString::fromUtf8(r.zh));
        for (const DkText& r : kDkRuntimeTexts) t.insert(QString::fromUtf8(r.en), QString::fromUtf8(r.zh));
        return t;
    }();
    // Chú thích (i) được bọc trong <div style='white-space:normal'>…</div>: tra phần bên trong rồi bọc lại
    static const QString pre = QStringLiteral("<div style='white-space:normal'>"), post = QStringLiteral("</div>");
    if (en.startsWith(pre) && en.endsWith(post)) {
        const QString inner = en.mid(pre.size(), en.size() - pre.size() - post.size());
        const auto it = kTable.constFind(inner);
        return it == kTable.constEnd() ? en : pre + it.value() + post;
    }
    // Dòng phiên bản ở trang Cập nhật: "Using DhammaKey 0.4.1"
    static const QString using_ = QStringLiteral("Using DhammaKey ");
    if (en.startsWith(using_)) return kTable.value(using_, using_) + en.mid(using_.size());
    return kTable.value(en, en);
}
