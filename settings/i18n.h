/*
 * SPDX-FileCopyrightText: 2026 Devamanussānaṃ
 * SPDX-License-Identifier: PolyForm-Noncommercial-1.0.0
 * Copyright (C) 2026 Devamanussānaṃ. See LICENSE.
 */

// Tra bảng chữ (strings.h) cho Bảng điều khiển. Câu không có trong bảng giữ nguyên câu khoá.
#pragma once
#include <QHash>
#include <QString>
#include "strings.h"
#include "lang/lang_all.h"

// Việt → Anh: chỉ chữ cố định trên các trang
static QString dkEnglish(const QString& vi) {
    static const QHash<QString, QString> kTable = [] {
        QHash<QString, QString> t;
        // Tên mục, tên cửa sổ dùng chung với menu nằm ở bảng chữ lúc chạy; bảng trang được ưu tiên
        for (const DkText& r : kDkRuntimeTexts) t.insert(QString::fromUtf8(r.vi), QString::fromUtf8(r.en));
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

// Anh → ngôn ngữ giao diện ui (2 trở lên). Hoa giản thể lấy ở strings.h, ngôn ngữ Beta ở lang/.
// Câu không có thì giữ tiếng Anh.
static QString dkTranslate(int ui, const QString& en) {
    static const QHash<QString, QString> kZh = [] {
        QHash<QString, QString> t;
        for (const DkText& r : kDkPageTexts) t.insert(QString::fromUtf8(r.en), QString::fromUtf8(r.zh));
        for (const DkText& r : kDkRuntimeTexts) t.insert(QString::fromUtf8(r.en), QString::fromUtf8(r.zh));
        return t;
    }();
    auto find = [ui](const QString& key, QString* out) {
        if (ui == 2) {
            const auto it = kZh.constFind(key);
            if (it == kZh.constEnd()) return false;
            *out = it.value();
            return true;
        }
        const char* t = dkExtraText(ui, key.toUtf8().constData());
        if (t) *out = QString::fromUtf8(t);
        return t != nullptr;
    };
    QString out;
    // Chú thích (i) được bọc trong <div style='white-space:normal'>…</div>: tra phần bên trong rồi bọc lại
    static const QString pre = QStringLiteral("<div style='white-space:normal'>"), post = QStringLiteral("</div>");
    if (en.startsWith(pre) && en.endsWith(post)) {
        const QString inner = en.mid(pre.size(), en.size() - pre.size() - post.size());
        return find(inner, &out) ? pre + out + post : en;
    }
    // Dòng phiên bản ở trang Cập nhật: "Using DhammaKey 0.4.1"
    static const QString using_ = QStringLiteral("Using DhammaKey ");
    if (en.startsWith(using_)) return (find(using_, &out) ? out : using_) + en.mid(using_.size());
    return find(en, &out) ? out : en;
}
