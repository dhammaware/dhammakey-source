// SPDX-FileCopyrightText: 2026 Devamanussānaṃ
// SPDX-License-Identifier: PolyForm-Noncommercial-1.0.0
// Copyright (C) 2026 Devamanussānaṃ. See LICENSE.
#include "patch_update.h"
#include "config.h"
#include "net.h"
#include <dk_patch.hpp>
#include <dk_public_key.hpp>
#include <QByteArray>
#include <QCryptographicHash>
#include <QDir>
#include <QDirIterator>
#include <QFile>
#include <QJsonDocument>
#include <QJsonObject>
#include <QSaveFile>
#include <QStandardPaths>
#include <QSysInfo>
#include <QUrl>
#include <map>

#if defined(_WIN32)
#  include <windows.h>
#endif

namespace patchupd {

#if defined(_WIN32)
static bool winArm64() {
    typedef BOOL(WINAPI * P)(HANDLE, USHORT*, USHORT*);
    HMODULE k = GetModuleHandleW(L"kernel32.dll");
    auto f = k ? reinterpret_cast<P>(GetProcAddress(k, "IsWow64Process2")) : nullptr;
    USHORT proc = 0, native = 0;
    return f && f(GetCurrentProcess(), &proc, &native) && native == 0xAA64;
}
#endif

QString platformId() {
#if defined(_WIN32)
    return winArm64() ? QStringLiteral("win-arm64") : QStringLiteral("win-x64");
#else
    const QString a = QSysInfo::currentCpuArchitecture();
    const QString chip = (a.contains(QLatin1String("arm64")) || a.contains(QLatin1String("aarch64"))) ? QStringLiteral("arm64")
                                                                                                    : QStringLiteral("x64");
#  if defined(__APPLE__)
    return QStringLiteral("mac-") + chip;
#  else
    return QStringLiteral("linux-") + chip;
#  endif
#endif
}

QString dataRoot() {
#ifdef DK_PATCH_TEST
    const QByteArray t = qgetenv("DHAMMAKEY_TEST_ROOT");
    if (!t.isEmpty()) return QString::fromLocal8Bit(t);
#endif
#if defined(_WIN32)
    return QString::fromLocal8Bit(qgetenv("LOCALAPPDATA")) + QStringLiteral("/DhammaKey");
#elif defined(__APPLE__)
    return QDir::homePath() + QStringLiteral("/Library/Application Support/DhammaKey");
#else
    const QByteArray x = qgetenv("XDG_DATA_HOME");
    return (x.isEmpty() ? QDir::homePath() + QStringLiteral("/.local/share") : QString::fromLocal8Bit(x)) + QStringLiteral("/dhammakey");
#endif
}

// "0.4.1.8" -> ("0.4.1", 8); "0.4.0" -> ("0.4.0", 0)
static void splitVersion(const QString& s, std::string& ver, int& build) {
    const QStringList p = s.trimmed().split('.');
    ver = p.mid(0, 3).join('.').toStdString();
    build = p.size() > 3 ? p[3].toInt() : 0;
}

static QString trustedUrl(const QString& u) {
    const QUrl url(u);
#ifdef DK_PATCH_TEST
    if (url.scheme() == QLatin1String("http") && url.host() == QLatin1String("127.0.0.1")) return u;
#endif
    return (url.scheme() == QLatin1String("https") && url.host() == QLatin1String("dhammaware.org")) ? u : QString();
}

Result run(const QString& currentVersion) {
    Result r;
    QString latestUrl = QStringLiteral(DK_UPDATE_URL);
    QString objBase = QStringLiteral("https://dhammaware.org/download/dhammakey/obj/");
    std::vector<std::vector<uint8_t>> keys{std::vector<uint8_t>(dkpatch::kPublicKey, dkpatch::kPublicKey + 32)};
#ifdef DK_PATCH_TEST
    if (!qgetenv("DHAMMAKEY_TEST_LATEST").isEmpty()) latestUrl = QString::fromLocal8Bit(qgetenv("DHAMMAKEY_TEST_LATEST"));
    if (!qgetenv("DHAMMAKEY_TEST_OBJ").isEmpty()) objBase = QString::fromLocal8Bit(qgetenv("DHAMMAKEY_TEST_OBJ"));
    if (!qgetenv("DHAMMAKEY_TEST_PUBKEY").isEmpty()) {
        std::vector<uint8_t> k;
        if (dkpatch::base64_decode(qgetenv("DHAMMAKEY_TEST_PUBKEY").toStdString(), k)) keys = {k};
    }
#endif
    // 1. latest.json -> mục patch của nền tảng này
    net::Response lj = net::get(latestUrl);
    if (!lj.ok()) { r.error = QStringLiteral("không đọc được latest.json"); return r; }
    const QJsonObject root = QJsonDocument::fromJson(lj.body).object();
    r.checked = true;
    const QString plat = platformId();
    const QJsonObject ent = root.value(QStringLiteral("patch")).toObject().value(plat).toObject();
    const QString murl = trustedUrl(ent.value(QStringLiteral("manifest")).toString());
    if (murl.isEmpty()) return r;   // chưa có bản vá cho máy này: không phải lỗi

    // 2. bản đang dùng = lớn hơn trong (chương trình đang chạy, current.json)
    const QString root_ = dataRoot();
    std::string curV; int curB;
    splitVersion(currentVersion, curV, curB);
    std::string cur, prev;
    if (dkpatch::read_current(root_.toStdString(), cur, prev) && !cur.empty()) {
        std::string v2; int b2;
        splitVersion(QString::fromStdString(cur), v2, b2);
        if (dkpatch::compare_version(v2, b2, curV, curB) > 0) { curV = v2; curB = b2; }
    }

    // 3. bản kê + chữ ký
    net::Response mj = net::get(murl), sg = net::get(murl + QStringLiteral(".sig"));
    if (!mj.ok() || !sg.ok()) { r.error = QStringLiteral("không tải được bản kê"); return r; }
    const std::string mbytes(mj.body.constData(), size_t(mj.body.size()));
    if (!dkpatch::verify(mbytes, QString::fromUtf8(sg.body).trimmed().toStdString(), keys)) {
        r.error = QStringLiteral("chữ ký không đúng"); return r;
    }
    dkpatch::Manifest m; std::string err;
    if (!dkpatch::parse(mbytes, m, err)) { r.error = QString::fromStdString(err); return r; }
    // vỏ chưa có: min_shell phải <= 1 (vỏ hiện tại là bản 1)
    if (!dkpatch::acceptable(m, plat.toStdString(), curV, curB, 1, err)) return r;   // không mới hơn / không hợp: bỏ im lặng
    r.available = true;
    r.version = QString::fromStdString(m.version) + QStringLiteral(".") + QString::number(m.build);
    r.notes = QString::fromStdString(m.notes); r.notes_en = QString::fromStdString(m.notes_en);

    // 4. dựng thư mục phiên bản: tệp trùng chép từ máy, tệp thiếu tải rồi kiểm sha256 + size
    std::map<std::string, std::string> have;   // sha256 -> đường dẫn
    bool scanned = false;
    dkpatch::Local local = [&](const std::string& sha) -> std::string {
        if (!scanned) {
            scanned = true;
            QDirIterator it(root_, QDir::Files, QDirIterator::Subdirectories);
            while (it.hasNext()) {
                const QString p = it.next();
                QFile f(p);
                if (!f.open(QIODevice::ReadOnly)) continue;
                QCryptographicHash h(QCryptographicHash::Sha256);
                h.addData(&f);
                have.emplace(h.result().toHex().toStdString(), p.toStdString());
            }
        }
        auto f = have.find(sha);
        return f == have.end() ? std::string() : f->second;
    };
    dkpatch::Fetch fetch = [&](const std::string& sha, std::string& bytes) {
        const QString u = objBase + QString::fromStdString(sha.substr(0, 2)) + QLatin1Char('/') + QString::fromStdString(sha);
        net::Response o = net::get(u);
        if (!o.ok()) return false;
        bytes.assign(o.body.constData(), size_t(o.body.size()));
        return true;
    };
    QDir().mkpath(root_);
    const std::string rs = root_.toStdString();
    if (!dkpatch::stage(rs, "core", m, m.core, fetch, local, err) || !dkpatch::stage(rs, "app", m, m.app_files, fetch, local, err)) {
        r.error = QString::fromStdString(err); return r;
    }
    // Lưu bản kê và chữ ký cạnh các tệp: vỏ kiểm lại chữ ký mỗi lần nạp (chống sửa tệp sau khi tải)
    const QString name = QString::fromStdString(m.version) + QStringLiteral(".") + QString::number(m.build);
    for (const char* kind : {"core", "app"}) {
        const QString d = root_ + QLatin1Char('/') + QLatin1String(kind) + QLatin1Char('/') + name;
        for (int i = 0; i < 2; ++i) {
            QSaveFile f(d + (i ? QStringLiteral("/manifest.json.sig") : QStringLiteral("/manifest.json")));
            if (!f.open(QIODevice::WriteOnly) || f.write(i ? sg.body : mj.body) < 0 || !f.commit()) {
                r.error = QStringLiteral("không lưu được bản kê"); return r;
            }
        }
    }
    const std::string newCur = m.version + "." + std::to_string(m.build);
    if (!dkpatch::write_current(rs, newCur, cur, err)) { r.error = QString::fromStdString(err); return r; }
    dkpatch::prune(rs, "core", newCur, cur);
    dkpatch::prune(rs, "app", newCur, cur);
    r.updated = true;
    return r;
}

}  // namespace patchupd
