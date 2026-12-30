/*
 * SPDX-FileCopyrightText: 2026 Devamanussānaṃ
 * SPDX-License-Identifier: PolyForm-Noncommercial-1.0.0
 * Copyright (C) 2026 Devamanussānaṃ. See LICENSE.
 */

#include "net.h"

QString dkLoc(const QString& vi, const QString& en);  // main.cpp
static QString tl(const QString& vi, const QString& en) { return dkLoc(vi, en); }

#include "config.h"   // DK_UPDATE_CURRENT
#include <QRegularExpression>
#include <QSysInfo>
#ifdef _WIN32
#include <windows.h>
#endif

namespace net {
static const char* g_reason = "tay";
void setReason(const char* reason) { g_reason = reason; }

// Chỉ giữ chữ thường, số, dấu chấm, gạch nối; tối đa 32 ký tự (máy chủ chỉ nhận đúng dạng này).
static QString clean(QString s) {
    s = s.toLower();
    s.replace(QRegularExpression(QStringLiteral("[^a-z0-9.\\-]+")), QStringLiteral("-"));
    return s.left(32);
}

static QString osPart() {
#if defined(_WIN32)
    // Đời Windows thật (GetVersionEx bị "nói dối" theo manifest), ví dụ 10.0.22631
    typedef LONG(WINAPI * PRtlGetVersion)(OSVERSIONINFOW*);
    OSVERSIONINFOW v = {};
    v.dwOSVersionInfoSize = sizeof(v);
    HMODULE nt = GetModuleHandleW(L"ntdll.dll");
    auto f = nt ? reinterpret_cast<PRtlGetVersion>(GetProcAddress(nt, "RtlGetVersion")) : nullptr;
    if (f && f(&v) == 0)
        return QStringLiteral("windows %1.%2.%3").arg(v.dwMajorVersion).arg(v.dwMinorVersion).arg(v.dwBuildNumber);
    return QStringLiteral("windows ");
#elif defined(__APPLE__)
    return QStringLiteral("macos ") + clean(QSysInfo::productVersion());
#else
    return QStringLiteral("linux ") + clean(QSysInfo::productType() + QStringLiteral("-") + QSysInfo::productVersion());
#endif
}

static QString archPart() {
#if defined(_WIN32)
    // Chip thật của máy (tiến trình x64 có thể đang chạy giả lập trên máy ARM)
    typedef BOOL(WINAPI * PIsWow64Process2)(HANDLE, USHORT*, USHORT*);
    HMODULE k = GetModuleHandleW(L"kernel32.dll");
    auto f = k ? reinterpret_cast<PIsWow64Process2>(GetProcAddress(k, "IsWow64Process2")) : nullptr;
    USHORT proc = 0, native = 0;
    if (f && f(GetCurrentProcess(), &proc, &native)) {
        if (native == 0xAA64) return QStringLiteral("arm64");
        if (native == 0x8664) return QStringLiteral("x64");
        if (native == 0x014C) return QStringLiteral("x86");
    }
    SYSTEM_INFO si = {};
    GetNativeSystemInfo(&si);
    if (si.wProcessorArchitecture == PROCESSOR_ARCHITECTURE_AMD64) return QStringLiteral("x64");
    if (si.wProcessorArchitecture == 12 /* PROCESSOR_ARCHITECTURE_ARM64 */) return QStringLiteral("arm64");
    if (si.wProcessorArchitecture == PROCESSOR_ARCHITECTURE_INTEL) return QStringLiteral("x86");
    return QStringLiteral("khac");
#else
    const QString a = QSysInfo::currentCpuArchitecture();
    if (a == QStringLiteral("x86_64")) return QStringLiteral("x64");
    if (a == QStringLiteral("arm64")) return QStringLiteral("arm64");
    if (a == QStringLiteral("i386")) return QStringLiteral("x86");
    return QStringLiteral("khac");
#endif
}

QByteArray userAgent() {
    return (QStringLiteral("DhammaKey/") + QStringLiteral(DK_UPDATE_CURRENT) + QStringLiteral(" (") + osPart() +
            QStringLiteral("; ") + archPart() + QStringLiteral("; ") + QString::fromLatin1(g_reason) + QStringLiteral(")"))
        .toLatin1();
}
} // namespace net


#ifdef _WIN32
#include <windows.h>
#include <winhttp.h>
#include <string>

namespace net {
namespace {

#ifndef WINHTTP_FLAG_SECURE_PROTOCOL_TLS1_2
#define WINHTTP_FLAG_SECURE_PROTOCOL_TLS1_2 0x00000800
#endif

struct Handle {
    HINTERNET h = nullptr;
    ~Handle() { if (h) WinHttpCloseHandle(h); }
};

Response send(const QString& url, const wchar_t* verb, const QByteArray& body, const wchar_t* headers,
              const Progress& progress) {
    Response r;
    std::wstring w = url.toStdWString();
    wchar_t host[256] = {}, path[4096] = {}, extra[4096] = {};
    URL_COMPONENTS uc = {};
    uc.dwStructSize = sizeof(uc);
    uc.lpszHostName = host;  uc.dwHostNameLength = 256;
    uc.lpszUrlPath = path;   uc.dwUrlPathLength = 4096;
    uc.lpszExtraInfo = extra; uc.dwExtraInfoLength = 4096;
    if (!WinHttpCrackUrl(w.c_str(), 0, 0, &uc)) { r.error = tl(QStringLiteral("Địa chỉ không hợp lệ."), QStringLiteral("Invalid address.")); return r; }

    Handle session, connect, request;
    const std::wstring ua = QString::fromLatin1(userAgent()).toStdWString();
    session.h = WinHttpOpen(ua.c_str(), WINHTTP_ACCESS_TYPE_DEFAULT_PROXY, WINHTTP_NO_PROXY_NAME,
                            WINHTTP_NO_PROXY_BYPASS, 0);
    if (!session.h) { r.error = tl(QStringLiteral("Không mở được kết nối mạng."), QStringLiteral("Could not open a network connection.")); return r; }
    // Windows 7 mặc định chưa bật TLS 1.2
    DWORD protocols = WINHTTP_FLAG_SECURE_PROTOCOL_TLS1_2;
    WinHttpSetOption(session.h, WINHTTP_OPTION_SECURE_PROTOCOLS, &protocols, sizeof(protocols));
    WinHttpSetTimeouts(session.h, 10000, 10000, 15000, 30000);

    connect.h = WinHttpConnect(session.h, host, uc.nPort, 0);
    std::wstring object = std::wstring(path) + extra;
    if (connect.h)
        request.h = WinHttpOpenRequest(connect.h, verb, object.c_str(), nullptr, WINHTTP_NO_REFERER,
                                       WINHTTP_DEFAULT_ACCEPT_TYPES,
                                       uc.nScheme == INTERNET_SCHEME_HTTPS ? WINHTTP_FLAG_SECURE : 0);
    if (!request.h) { r.error = tl(QStringLiteral("Không kết nối được tới máy chủ."), QStringLiteral("Could not connect to the server.")); return r; }

    BOOL sent = WinHttpSendRequest(request.h, headers ? headers : WINHTTP_NO_ADDITIONAL_HEADERS,
                                   headers ? (DWORD)-1L : 0,
                                   body.isEmpty() ? WINHTTP_NO_REQUEST_DATA : (LPVOID)body.constData(),
                                   (DWORD)body.size(), (DWORD)body.size(), 0);
    if (!sent || !WinHttpReceiveResponse(request.h, nullptr)) {
        r.error = tl(QStringLiteral("Không kết nối được. Hãy kiểm tra kết nối Internet."), QStringLiteral("Could not connect. Please check the Internet connection."));
        return r;
    }
    DWORD status = 0, len = sizeof(status);
    WinHttpQueryHeaders(request.h, WINHTTP_QUERY_STATUS_CODE | WINHTTP_QUERY_FLAG_NUMBER,
                        WINHTTP_HEADER_NAME_BY_INDEX, &status, &len, WINHTTP_NO_HEADER_INDEX);
    r.status = (int)status;
    qint64 total = -1;
    DWORD cl = 0;
    len = sizeof(cl);
    if (WinHttpQueryHeaders(request.h, WINHTTP_QUERY_CONTENT_LENGTH | WINHTTP_QUERY_FLAG_NUMBER,
                            WINHTTP_HEADER_NAME_BY_INDEX, &cl, &len, WINHTTP_NO_HEADER_INDEX))
        total = cl;

    for (;;) {
        DWORD avail = 0;
        if (!WinHttpQueryDataAvailable(request.h, &avail)) { r.error = tl(QStringLiteral("Mất kết nối khi đang tải."), QStringLiteral("The connection was lost while downloading.")); break; }
        if (avail == 0) break;
        QByteArray chunk((int)avail, Qt::Uninitialized);
        DWORD read = 0;
        if (!WinHttpReadData(request.h, chunk.data(), avail, &read)) { r.error = tl(QStringLiteral("Mất kết nối khi đang tải."), QStringLiteral("The connection was lost while downloading.")); break; }
        r.body.append(chunk.constData(), (int)read);
        if (progress && !progress(r.body.size(), total)) { r.cancelled = true; r.error = tl(QStringLiteral("Đã hủy."), QStringLiteral("Cancelled.")); break; }
    }
    if (r.error.isEmpty() && (r.status < 200 || r.status >= 300))
        r.error = tl(QStringLiteral("Máy chủ trả lỗi %1."), QStringLiteral("The server returned error %1.")).arg(r.status);
    return r;
}

} // namespace

Response get(const QString& url, const Progress& progress) {
    return send(url, L"GET", QByteArray(), nullptr, progress);
}

Response postForm(const QString& url, const QByteArray& formData) {
    return send(url, L"POST", formData, L"Content-Type: application/x-www-form-urlencoded; charset=UTF-8\r\n", {});
}

} // namespace net

#else  // macOS / Linux: Qt Network (HTTPS của Qt, có kiểm tra chứng chỉ)

#include <QEventLoop>
#include <QNetworkAccessManager>
#include <QNetworkReply>
#include <QNetworkRequest>
#include <QUrl>

namespace net {
namespace {
Response send(const QString& url, const QByteArray* form, const Progress& progress) {
    Response r;
    const QUrl u(url);
#ifdef DK_PATCH_TEST   // chỉ khi dựng để thử cập nhật vá: cho phép máy chủ thử ở 127.0.0.1
    const bool testLocal = u.host() == QStringLiteral("127.0.0.1");
#else
    const bool testLocal = false;
#endif
    if (!testLocal && u.scheme().toLower() != QStringLiteral("https")) { r.error = tl(QStringLiteral("Chỉ dùng HTTPS."), QStringLiteral("Only HTTPS is used.")); return r; }
    QNetworkAccessManager mgr;
    QNetworkRequest req(u);
    req.setRawHeader("User-Agent", userAgent());
    req.setAttribute(QNetworkRequest::RedirectPolicyAttribute, QNetworkRequest::NoLessSafeRedirectPolicy);
    QNetworkReply* rep = form ? (req.setHeader(QNetworkRequest::ContentTypeHeader,
                                               QStringLiteral("application/x-www-form-urlencoded; charset=UTF-8")),
                                 mgr.post(req, *form))
                              : mgr.get(req);
    QEventLoop loop;
    bool cancelled = false;
    QObject::connect(rep, &QNetworkReply::downloadProgress, &loop, [&](qint64 done, qint64 total) {
        if (progress && !progress(done, total > 0 ? total : -1)) { cancelled = true; rep->abort(); }
    });
    QObject::connect(rep, &QNetworkReply::finished, &loop, &QEventLoop::quit);
    loop.exec();
    r.status = rep->attribute(QNetworkRequest::HttpStatusCodeAttribute).toInt();
    r.body = rep->readAll();
    if (cancelled) { r.cancelled = true; r.error = tl(QStringLiteral("Đã hủy."), QStringLiteral("Cancelled.")); }
    else if (rep->error() != QNetworkReply::NoError && r.status == 0)
        r.error = tl(QStringLiteral("Không kết nối được máy chủ."), QStringLiteral("Could not connect to the server."));
    else if (r.status < 200 || r.status >= 300)
        r.error = tl(QStringLiteral("Máy chủ trả lỗi %1."), QStringLiteral("The server returned error %1.")).arg(r.status);
    rep->deleteLater();
    return r;
}
} // namespace

Response get(const QString& url, const Progress& progress) { return send(url, nullptr, progress); }
Response postForm(const QString& url, const QByteArray& formData) { return send(url, &formData, {}); }
} // namespace net

#endif
