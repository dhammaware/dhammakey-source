/*
 * SPDX-FileCopyrightText: 2026 Devamanussānaṃ
 * SPDX-License-Identifier: PolyForm-Noncommercial-1.0.0
 * Copyright (C) 2026 Devamanussānaṃ. See LICENSE.
 */

// Cửa sổ cài đặt DhammaKey — Qt 5.15 Widgets, bố cục kiểu Settings của Windows 11:
// danh sách mục bên trái, trang nội dung bên phải (không phải cuộn).
// 3 giao diện: Theo hệ thống, Sáng, Tối. Mọi thay đổi được lưu ngay.
#include <dhammakey_pali_keys.h>
#include <QGraphicsOpacityEffect>
#include <QSettings>
#include "dhammakey_ui_language.h"
#include "i18n.h"
#include "../core/src/charset.hpp"   // công cụ chuyển mã văn bản (giai đoạn 1)
#if defined(__APPLE__)
#include "MacConflict.h"
#elif defined(DK_PREVIEW_MAC)
// Xem trước trên Linux: giả lập hai mục để chụp ảnh trang "Bộ gõ khác"
#include <string>
#include <vector>
namespace macconflict {
struct Item { bool app = false; std::string id, name; };
struct Result { std::vector<std::string> failed; bool quitApps = false; };
inline std::vector<Item> Find() {
    if (!qEnvironmentVariableIsSet("DK_PREVIEW_CONFLICT")) return {};
    return {{false, "com.apple.inputmethod.VietnameseIM.VietnameseSimpleTelex", "Simple Telex"},
            {false, "com.apple.inputmethod.VietnameseIM.VietnameseTelex", "Telex"},
            {true, "com.tuyenmai.openkey", "OpenKey"}};
}
inline Result DisableAll() { return {}; }
inline std::vector<std::string> TurnedOff() {
    if (!qEnvironmentVariableIsSet("DK_PREVIEW_CONFLICT")) return {};
    return {"Simple Telex", "Telex"};
}
inline std::vector<std::string> RestoreAll() { return {}; }
inline void OpenLoginItems() {}
}  // namespace macconflict
#endif
#include <QFontDatabase>
#include <QApplication>
#include <QLocale>
#include <QTimeZone>
#ifdef _WIN32
#include "SystemUiLang.h"   // DkInVietnam
#endif
#include <QAbstractButton>
#include <QButtonGroup>
#include <QComboBox>
#include <QCryptographicHash>
#include <QDesktopServices>
#include <QJsonDocument>
#include <QJsonParseError>
#include <QJsonObject>
#include <QLineEdit>
#include <QPlainTextEdit>
#include <QPointer>
#include <QProgressBar>
#include <QRegularExpression>

// Qt 6 đổi kiểu tham số của enterEvent (QEvent* → QEnterEvent*); bản Apple Silicon dựng bằng Qt 6.
#if QT_VERSION >= QT_VERSION_CHECK(6, 0, 0)
#include <QEnterEvent>
using DkEnterEvent = QEnterEvent;
#else
using DkEnterEvent = QEvent;
#endif
// Qt 6 luôn bật co giãn theo màn hình (high DPI); hai thuộc tính cũ chỉ còn ý nghĩa ở Qt 5.
static inline void dkHighDpi(bool pixmaps = true) {
#if QT_VERSION < QT_VERSION_CHECK(6, 0, 0)
    QApplication::setAttribute(Qt::AA_EnableHighDpiScaling);
    if (pixmaps) QApplication::setAttribute(Qt::AA_UseHighDpiPixmaps);
#else
    Q_UNUSED(pixmaps);
#endif
}
#include <QSaveFile>
#include <QSysInfo>
#include <QScreen>
#include <QUrl>
#include <QDir>
#include <QFile>
#include <QProcess>
#ifndef _WIN32
#include <QLocalServer>
#include <QLocalSocket>
#endif
#include <QFileInfo>
#include <QCoreApplication>
#include <QKeyEvent>
#include <QMouseEvent>
#include <QTextBrowser>
#include <QTextEdit>
#include <QFontMetrics>
#include <QtMath>
#include <QFrame>
#include <QGridLayout>
#include <QHBoxLayout>
#include <QLabel>
#include <QListWidget>
#include <QMap>
#include <QMessageBox>
#include <QPainter>
#include <QPainterPath>
#include <QPropertyAnimation>
#include <QPushButton>
#include <QClipboard>
#include <QCheckBox>
#include <QMenu>
#include <QSystemTrayIcon>
#include <QCursor>
#include <QScrollArea>
#include <QStackedWidget>
#include <QStyle>
#include <QTimer>
#include <QDateTime>
#include <QElapsedTimer>
#include <QRandomGenerator>
#include <QRadialGradient>
#include <cmath>
#include <QVBoxLayout>
#include <QVector>
#include <QWidget>
#include <QWindow>
#include <thread>

#include "dhammakey.h"
#include "config.h"
#include "net.h"
#include "patch_update.h"

#ifdef _WIN32
#include <windows.h>
#include <windowsx.h>  // GET_X_LPARAM
#include <dwmapi.h>
#include "Globals.h"   // DK_REG_KEY — cùng chỗ lưu với bộ gõ
#include "Conflict.h"
#endif

// Chữ khác nhau theo hệ điều hành: plat(chữ Windows, chữ macOS)
// (-DDK_PREVIEW_MAC để chụp thử chữ Mac trên máy khác)
#if defined(__APPLE__) || defined(DK_PREVIEW_MAC)
#define DK_MACUI 1
#endif
static QString plat(const char* win, const char* mac) {
#ifdef DK_MACUI
    (void)win; return QString::fromUtf8(mac);
#else
    (void)mac; return QString::fromUtf8(win);
#endif
}

// ---------------- Lưu / đọc cài đặt ----------------
#if !defined(_WIN32) && !defined(__APPLE__)
#include "dk_store.hpp"
#endif
namespace store {
#ifdef _WIN32
int get(const wchar_t* name, int def) {
    DWORD v = 0, sz = sizeof(v);
    if (RegGetValueW(HKEY_CURRENT_USER, DK_REG_KEY, name, RRF_RT_REG_DWORD, nullptr, &v, &sz) != ERROR_SUCCESS)
        return def;
    return (int)v;
}
void set(const wchar_t* name, int value) {
    HKEY k;
    if (RegCreateKeyExW(HKEY_CURRENT_USER, DK_REG_KEY, 0, nullptr, 0, KEY_SET_VALUE, nullptr, &k, nullptr) != ERROR_SUCCESS)
        return;
    DWORD v = (DWORD)value;
    RegSetValueExW(k, name, 0, REG_DWORD, (const BYTE*)&v, sizeof(v));
    RegCloseKey(k);
}
#elif defined(__APPLE__)
// macOS: NSUserDefaults, nhóm "org.dhammaware.dhammakey" (cùng nơi bộ gõ đọc) — xem mac_store.mm
extern "C" int dk_mac_get(const char* name, int def);
extern "C" void dk_mac_set(const char* name, int value);
int get(const wchar_t* name, int def) { return dk_mac_get(QString::fromWCharArray(name).toUtf8().constData(), def); }
void set(const wchar_t* name, int value) { dk_mac_set(QString::fromWCharArray(name).toUtf8().constData(), value); }
#else
// Linux: tệp ~/.config/dhammakey/settings.ini, dùng chung với bộ gõ IBus (platform/linux/dk_store.hpp).
int get(const wchar_t* name, int def) { return dkstore::get(QString::fromWCharArray(name).toStdString(), def); }
void set(const wchar_t* name, int value) { dkstore::set(QString::fromWCharArray(name).toStdString(), value); }
#endif
} // namespace store

// Ngôn ngữ giao diện (UiLang): 0 = Tiếng Việt, 1 = English, 2 = 中文 (giản thể), 3–7 = bản Beta (lang/lang_all.h).
// Chưa tự chọn thì theo ngôn ngữ của hệ điều hành; chưa có gói thì tiếng Anh
static bool inVietnam() {
#ifdef Q_OS_WIN
    return DkInVietnam();
#else
#ifdef Q_OS_MACOS
    if (QLocale::system().country() == QLocale::Vietnam) return true;
#else
    for (const char* name : {"LC_ALL", "LC_ADDRESS", "LC_TIME", "LANG"})
        if (dkTagInVietnam(qgetenv(name).toStdString())) return true;
#endif
    return dkZoneInVietnam(QTimeZone::systemTimeZoneId().toStdString());
#endif
}
static int systemUiLang() {
    static const int lang = [] {
        const QStringList tags = QLocale::system().uiLanguages();
        for (const QString& tag : tags) {
            const int l = dkUiLangForSystemTag(tag.toStdString(), inVietnam());
            if (l >= 0) return l;
        }
        return kDkUiLangFallback;
    }();
    return lang;
}
static int uiLang() { const int v = store::get(L"UiLang", -1); return v >= 0 && v <= kDkUiLangLast ? v : systemUiLang(); }
// Chuỗi theo ngôn ngữ đang chọn (dùng cho lời báo hiện ra lúc chạy, có %1). Từ Hoa trở đi tra theo câu tiếng Anh.
static QString lang(const QString& vi, const QString& en) {
    const int l = uiLang();
    return l == 0 ? vi : l == 1 ? en : dkTranslate(l, en);
}
QString dkLoc(const QString& vi, const QString& en) { return lang(vi, en); }  // dùng ở net.cpp cho lời báo lỗi mạng
// Ghép các cặp (câu tiếng Anh, chữ thay cho %1) theo ngôn ngữ đang chọn
static QString translateParts(const QStringList& parts) {
    QStringList out;
    for (int i = 0; i + 1 < parts.size(); i += 2) {
        const QString t = dkTranslate(uiLang(), parts[i]);
        out << (parts[i + 1].isNull() ? t : t.arg(parts[i + 1]));
    }
    const bool noSpace = uiLang() == 2 || uiLang() == 6 || uiLang() == 7;  // Hoa, Nhật viết liền câu
    return out.join(noSpace ? QString() : QStringLiteral(" "));
}
// Đặt chữ cho nhãn/nút đổi lúc chạy, nhớ bản Việt, Anh và câu khoá để translatePages đổi lại khi đổi ngôn ngữ
static void setTr(QWidget* w, const QString& vi, const QString& en, const QString& arg = QString()) {
    auto fill = [&](const QString& t) { return arg.isNull() ? t : t.arg(arg); };
    w->setProperty("dkVi", fill(vi));
    w->setProperty("dkViEn", fill(en));
    w->setProperty("dkViParts", QStringList{en, arg});
    const int l = uiLang();
    const QString t = l == 0 ? fill(vi) : l == 1 ? fill(en) : translateParts({en, arg});
    if (QLabel* lb = qobject_cast<QLabel*>(w)) lb->setText(t);
    else if (QAbstractButton* b = qobject_cast<QAbstractButton*>(w)) b->setText(t);
}

// ---------------- Giao diện (skin) ----------------
struct Theme {
    QString name;
    bool dark;
    QColor bg, nav, card, border, sep, text, hint, accent, accentText, ctrl, ctrlHover, ctrlBorder, navHover, navSel, warn;
    QString font, titleFont;
};

// Skin lưu trong cài đặt: 0 Sáng, 1 Tối, 3 Theo hệ thống. Số 2 là Cổ kính đã bỏ, người đang chọn thì về Sáng.
enum { SKIN_LIGHT = 0, SKIN_DARK = 1, SKIN_SYSTEM = 3 };
static int currentSkin() {
    const int v = store::get(L"Skin", SKIN_SYSTEM);
    return v == SKIN_DARK ? SKIN_DARK : v == SKIN_LIGHT || v == 2 ? SKIN_LIGHT : SKIN_SYSTEM;
}
static bool systemDark() {
#ifdef _WIN32
    return QSettings(QStringLiteral("HKEY_CURRENT_USER\\Software\\Microsoft\\Windows\\CurrentVersion\\Themes\\Personalize"),
                     QSettings::NativeFormat).value(QStringLiteral("AppsUseLightTheme"), 1).toInt() == 0;
#elif defined(DK_MACUI)
    return QSettings().value(QStringLiteral("AppleInterfaceStyle")).toString() == QStringLiteral("Dark");
#else
    static const bool dark = [] {
        QProcess p;
        p.start(QStringLiteral("gsettings"), {QStringLiteral("get"), QStringLiteral("org.gnome.desktop.interface"), QStringLiteral("color-scheme")});
        if (p.waitForFinished(1000) && p.exitCode() == 0 && p.readAllStandardOutput().contains("prefer-dark")) return true;
        return qApp->palette().color(QPalette::Window).lightness() < 128;  // đọc trước khi ta đặt bảng màu riêng
    }();
    return dark;
#endif
}

static Theme makeTheme(int i) {
    Theme t;
    const bool system = i == SKIN_SYSTEM;
    if (system) i = systemDark() ? SKIN_DARK : SKIN_LIGHT;
    if (i == SKIN_DARK) {  // màu nhấn hổ phách, cùng website
        t = {QStringLiteral("Tối"), true,
             "#202020", "#1c1c1c", "#2b2b2b", "#1d1d1d", "#3a3a3a", "#ffffff", "#c5c5c5",
             "#eab052", "#0b0a09", "#373737", "#3f3f3f", "#4a4a4a", "#2d2d2d", "#383838", "#ff99a4",
             "Segoe UI", "Segoe UI"};
    } else {  // Sáng: màu nhấn đỏ đất trầm
        t = {QStringLiteral("Sáng"), false,
             "#f3f3f3", "#eeeeee", "#ffffff", "#e5e5e5", "#ececec", "#1b1b1b", "#616161",
             "#8a3214", "#ffffff", "#fbfbfb", "#f3f3f3", "#d6d6d6", "#e5e5e5", "#e0e0e0", "#c42b1c",
             "Segoe UI", "Segoe UI"};
    }
    if (system) t.name = QStringLiteral("Theo hệ thống");
#ifdef DK_MACUI
    // Mac không có Segoe UI / Cambria: dùng phông hệ thống (Cổ kính: Georgia) để khoảng trắng sau dấu câu hiển thị đúng.
    {
        const QString f = QFontDatabase::systemFont(QFontDatabase::GeneralFont).family();
        t.font = f;
        t.titleFont = f;
    }
#endif
    return t;
}

#ifndef DK_COPYRIGHT_YEAR
#define DK_COPYRIGHT_YEAR "2026"
#endif
// Người giữ bản quyền (người dùng chốt 14/11/2026)
#ifndef DK_COPYRIGHT_HOLDER
#define DK_COPYRIGHT_HOLDER "Devamanussānaṃ"
#endif
// Slogan chính thức (bộ nhận diện 1.5, viết lại 15/11/2026): gạch dài U+2013 có dấu cách hai bên,
// KHÔNG có dấu chấm cuối. Luôn đi kèm logo DhammaKey, luôn bằng tiếng Anh — KHÔNG bọc tr().
// Bản ASCII cho thuộc tính tệp (.rc, .wxs) ghi riêng: "Breaking barriers - typing beyond".
#ifndef DK_SLOGAN
#define DK_SLOGAN "Breaking barriers \u2013 typing beyond"
#endif
// Windows: chữ Hán theo đúng vùng (Nhật, Phồn thể) và chữ Miến, Thái, Hàn lấy phông đúng của hệ; phông thiếu thì Qt tự thay
static Theme themeForUi(int i) {
    Theme t = makeTheme(i);
#ifdef _WIN32
    static const char* const kFont[] = {"Myanmar Text", "Leelawadee UI", "Malgun Gothic", "Yu Gothic UI", "Microsoft JhengHei UI"};
    const int l = uiLang();
    if (l >= 3 && QFontDatabase().families().contains(QLatin1String(kFont[l - 3])))
        t.font = t.titleFont = QLatin1String(kFont[l - 3]);
#endif
    return t;
}
static Theme g_theme = makeTheme(0);
// Bản tiếng Anh của lời giới thiệu, bản quyền và dòng phiên bản. Dùng khi giao diện là tiếng Anh. Giữ đồng bộ với bản tiếng Việt trong AboutWindow (duyệt 08/12/2026).
#define DK_ABOUT_EN_TEXT \
    "<p><b>DhammaKey</b> is an input method for Vietnamese, Pāli and Sanskrit, made for study, research and practice. " \
    "It types Telex, VNI and VIQR; it types Pāli and Sanskrit with the Velthuis table and academic Unicode letters; " \
    "and it switches between Vietnamese, English and Pāli.</p>" \
    "<p>DhammaKey does not replace other Vietnamese input methods. " \
    "<b>DhammaWare</b> develops DhammaKey.</p>"
#define DK_ABOUT_EN_VERSION "Version %1 · dāna"
#define DK_ABOUT_EN_LEGAL "Copyright © %1 %2"

// Màu slogan theo bộ nhận diện 1.5 (mẫu A): cùng màu chữ "Key" — tím nhạt #8C5A7C trên nền sáng,
// tím sương #D9C3D2 trên nền tối
static QColor sloganColor(const Theme& t) { return t.dark ? QColor("#D9C3D2") : QColor("#8C5A7C"); }
// Mẫu A: slogan dài đúng bằng chữ "DhammaKey" — tìm cỡ chữ (pixel) của phông gốc để vừa bề rộng đó
static QFont sloganFontForWidth(const QFont& base, int width) {
    QFont f(base);
    f.setWeight(QFont::Normal);
    f.setPixelSize(40);
    const qreal w40 = QFontMetricsF(f).horizontalAdvance(QStringLiteral(DK_SLOGAN));
    f.setPixelSize(qMax(7, int(40.0 * width / w40)));
    return f;
}
static QString sloganCss(const Theme& t) {   // cho style sheet (giữ độ trong)
    QColor c = sloganColor(t);
    return QStringLiteral("rgba(%1, %2, %3, %4)").arg(c.red()).arg(c.green()).arg(c.blue()).arg(c.alpha());
}

// Mũi tên ▾ cho ô chọn: vẽ ra tệp PNG tạm theo màu chữ của skin
static QString arrowImage(const QColor& c) {
    QString path = QDir::temp().filePath(QStringLiteral("dhammakey-arrow-%1.png").arg(c.name().mid(1)));
    if (!QFile::exists(path)) {
        QPixmap pm(24, 24);
        pm.fill(Qt::transparent);
        QPainter p(&pm);
        p.setRenderHint(QPainter::Antialiasing);
        p.setPen(QPen(c, 2.2, Qt::SolidLine, Qt::RoundCap, Qt::RoundJoin));
        p.drawPolyline(QPolygonF({QPointF(6, 9), QPointF(12, 15), QPointF(18, 9)}));
        p.end();
        pm.save(path);
    }
    return QDir::fromNativeSeparators(path);
}

// Nhật ký "Có gì mới" dùng chung: dòng đầu "- [Win] " chỉ hiện trên Windows, "- [Mac] " chỉ hiện trên Mac.
// Trên Mac chỉ giữ mục phiên bản đầu (bản Mac bắt đầu từ 0.4.0), bỏ các mục cũ của Windows.
static QString whatsNewForPlatform(const QString& md) {
    QStringList out;
    int headings = 0;
    const QStringList lines = md.split(QLatin1Char('\n'));
    for (const QString& ln : lines) {
        if (ln.startsWith(QLatin1String("### "))) {
            ++headings;
#ifdef DK_MACUI
            if (headings > 1) break;
#endif
        }
        if (ln.startsWith(QLatin1String("- [Win] "))) {
#ifdef DK_MACUI
            continue;
#else
            out << QStringLiteral("- ") + ln.mid(8);
            continue;
#endif
        }
        if (ln.startsWith(QLatin1String("- [Mac] "))) {
#ifdef DK_MACUI
            out << QStringLiteral("- ") + ln.mid(8);
#endif
            continue;
        }
        out << ln;
    }
    return out.join(QLatin1Char('\n'));
}

// Nhật ký "Có gì mới" theo ngôn ngữ giao diện: mỗi ngôn ngữ một tệp
static void loadWhatsNew(QTextBrowser* log) {
    const int l = uiLang();
    // Nhật ký chưa có bản Miến, Thái, Hàn, Nhật: hiện tiếng Anh
    QFile f(l == 0 ? QStringLiteral(":/whatsnew.md") : l == 2 ? QStringLiteral(":/whatsnew.zh.md")
            : l == 7 ? QStringLiteral(":/whatsnew.zht.md") : QStringLiteral(":/whatsnew.en.md"));
    if (f.open(QIODevice::ReadOnly)) log->setMarkdown(whatsNewForPlatform(QString::fromUtf8(f.readAll())));
}

static QString styleSheetFor(const Theme& t) {
    QString s = QStringLiteral(R"(
        /* Cỡ chữ (mẫu 800×592 duyệt 28/12/2026): chữ thường 11pt, không chữ nào dưới 10pt, không trang nào phải cuộn */
        QWidget { font-family: "${font}"; font-size: ${size}; color: ${text}; }
        #root, #page, QStackedWidget, QScrollArea, #scrollBody { background: ${bg}; border: none; }
        #nav { background: ${nav}; border: none; outline: none; padding: 6px; }
        QListWidget#nav { padding: 0; font-size: 10.5pt; }
        #nav::item { padding: 7px 2px 7px 4px; margin: 1px 0; border-radius: 5px; border-left: 3px solid transparent; }
        #nav::item:hover { background: ${navHover}; }
        #nav::item:selected { background: ${navSel}; color: ${text}; border-left: 3px solid ${accent}; }
        #navTitle { font-family: "${titleFont}"; font-size: 17pt; font-weight: 600; padding: 0; }
        #navSlogan { color: ${slogan}; padding: 0; }
        #sectionTitle { font-family: "${titleFont}"; font-size: 14pt; font-weight: 600; }
        QTextBrowser#whatsNew { background: transparent; border: none; color: ${text}; font-size: 11pt; }
        #navFoot { color: ${hint}; font-size: 10pt; padding: 0; }
        #navParent { font-family: "${titleFont}"; font-size: 14pt; font-weight: 700; padding: 0; }
        #pageTitle { font-family: "${titleFont}"; font-size: 16pt; font-weight: 600; }
        #card { background: ${card}; border: 1px solid ${border}; border-radius: 8px; }
        #sep { background: ${sep}; }
        #hint, #footer { color: ${hint}; font-size: 10pt; }
        #warn { color: ${warn}; }
        #keycap { background: ${ctrl}; border: 1px solid ${ctrlBorder}; border-bottom: 2px solid ${ctrlBorder};
                  border-radius: 4px; padding: 2px 8px; font-weight: 600; }
        #chipSk { background: ${ctrl}; border: 1px dashed ${ctrlBorder}; border-radius: 4px; padding: 2px 4px; font-size: 10pt; }
        #info { color: ${hint}; font-size: 12pt; padding: 0; }
        #info:hover { color: ${text}; }
        #chip { background: ${ctrl}; border: 1px solid ${ctrlBorder}; border-radius: 4px; padding: 2px 4px; font-size: 10pt; }
        QComboBox { background: ${ctrl}; border: 1px solid ${ctrlBorder}; border-radius: 4px;
                    padding: 4px 10px; min-width: 180px; }
        QComboBox:hover { background: ${ctrlHover}; }
        QComboBox::drop-down { border: none; width: 28px; }
        QComboBox:disabled { color: ${hint}; }
        QComboBox::down-arrow { image: url(${arrow}); width: 12px; height: 12px; }
        QComboBox QAbstractItemView { background: ${card}; color: ${text}; border: 1px solid ${ctrlBorder};
                                      outline: none; selection-background-color: ${navSel};
                                      selection-color: ${text}; padding: 4px; }
        QPushButton { background: ${ctrl}; border: 1px solid ${ctrlBorder}; border-radius: 4px; padding: 5px 16px; }
        QPushButton:hover { background: ${ctrlHover}; }
        QPushButton#back { padding: 0 9px 3px 9px; font-size: 14pt; }
        QPushButton#accent { background: ${accent}; color: ${accentText}; border: 1px solid ${accent}; }
        QScrollBar:vertical { background: transparent; width: 8px; }
        QScrollBar::handle:vertical { background: ${ctrlBorder}; border-radius: 4px; min-height: 30px; }
        QScrollBar::add-line, QScrollBar::sub-line { height: 0; }
        QToolTip { background: ${card}; color: ${text}; border: 1px solid ${ctrlBorder}; padding: 6px 8px; }
        QLineEdit, QPlainTextEdit { background: ${ctrl}; color: ${text}; border: 1px solid ${ctrlBorder};
                                    border-bottom: 2px solid ${ctrlBorder}; border-radius: 4px; padding: 5px 8px;
                                    selection-background-color: ${accent}; selection-color: ${accentText}; }
        QLineEdit:focus, QPlainTextEdit:focus { border-bottom: 2px solid ${accent}; }
        QPushButton:disabled { color: ${hint}; }
        QProgressBar { background: ${ctrl}; border: none; border-radius: 2px; height: 4px; max-height: 4px; }
        QProgressBar::chunk { background: ${accent}; border-radius: 2px; }
    )");
    QMap<QString, QString> v = {
        {"font", t.font}, {"titleFont", t.titleFont},
        // Chữ Miến cao dòng hơn: thu nhỏ một chút để trang không phải cuộn
        {"size", uiLang() == 3 ? QStringLiteral("9.5pt") : QStringLiteral("11pt")}, {"bg", t.bg.name()}, {"nav", t.nav.name()},
        {"card", t.card.name()}, {"border", t.border.name()}, {"sep", t.sep.name()}, {"text", t.text.name()},
        {"hint", t.hint.name()}, {"accent", t.accent.name()}, {"accentText", t.accentText.name()},
        {"ctrl", t.ctrl.name()}, {"ctrlHover", t.ctrlHover.name()}, {"ctrlBorder", t.ctrlBorder.name()},
        {"navHover", t.navHover.name()}, {"navSel", t.navSel.name()}, {"warn", t.warn.name()},
        {"arrow", arrowImage(t.text)}, {"slogan", sloganCss(t)},
    };
    for (auto it = v.constBegin(); it != v.constEnd(); ++it)
        s.replace("${" + it.key() + "}", it.value());
    return s;
}

// ---------------- Cập nhật: so sánh phiên bản ----------------
static bool newerThan(const QString& a, const QString& b) {  // a > b ?
    QStringList x = a.split('.'), y = b.split('.');
    for (int i = 0; i < qMax(x.size(), y.size()); ++i) {
        int p = i < x.size() ? x[i].toInt() : 0, q = i < y.size() ? y[i].toInt() : 0;
        if (p != q) return p > q;
    }
    return false;
}

struct UpdateInfo {
    bool ok = false;
    // notice = true: không phải lỗi, chỉ là máy chủ chưa có thông tin bản mới (website chưa đăng tệp).
    // Trang Cập nhật hiện câu thông tin, không ghi "Không kiểm tra được". (0.3.19)
    bool notice = false;
    QString error, version, url, sha256, notes;
};

// Đọc tệp latest.json trên trang web (chạy trên luồng phụ).
// Từ 0.3.19 tách bốn trường hợp để người dùng hiểu đúng (trước đây mọi lỗi đều thành "không đúng định dạng"):
//   1. Không kết nối được (mạng, DNS, TLS, hết giờ)            -> lỗi "Không kết nối được máy chủ cập nhật…"
//   2. Máy chủ chưa có thông tin: HTTP 404/410, nội dung không phải JSON (trang HTML),
//      hoặc JSON không có mục DK_UPDATE_APP_KEY                 -> thông tin "Chưa có thông tin bản mới…"
//   3. Máy chủ lỗi khác (5xx, 403…)                             -> lỗi "Máy chủ cập nhật đang trục trặc…"
//   4. Có mục "dhammakey" nhưng thiếu/sai trường                -> lỗi "Thông tin cập nhật không đúng định dạng."
// Mục trong latest.json và tên tệp bộ cài tải về, theo máy đang chạy.
// Windows: hỏi chip thật bằng IsWow64Process2 (có từ Windows 10 1709; Windows 7 không có -> x64).
static bool dkWinOnArm64() {
#if defined(Q_OS_WIN)
    static int cached = -1;
    if (cached < 0) {
        cached = 0;
        typedef BOOL(WINAPI * PIsWow64Process2)(HANDLE, USHORT*, USHORT*);
        HMODULE k = GetModuleHandleW(L"kernel32.dll");
        auto f = k ? reinterpret_cast<PIsWow64Process2>(GetProcAddress(k, "IsWow64Process2")) : nullptr;
        USHORT proc = 0, native = 0;
        if (f && f(GetCurrentProcess(), &proc, &native) && native == 0xAA64 /* IMAGE_FILE_MACHINE_ARM64 */)
            cached = 1;
    }
    return cached == 1;
#else
    return false;
#endif
}
static QString updateAppKey() {
#ifdef DK_UPDATE_APP_KEY_WIN_ARM64
    if (dkWinOnArm64()) return QStringLiteral(DK_UPDATE_APP_KEY_WIN_ARM64);
#endif
    return QStringLiteral(DK_UPDATE_APP_KEY);
}
static QString updatePkgName(const QString& version) {
#ifdef DK_UPDATE_PKG_NAME_WIN_ARM64
    if (dkWinOnArm64()) return QString::fromLatin1(DK_UPDATE_PKG_NAME_WIN_ARM64).arg(version);
#endif
    return QString::fromLatin1(DK_UPDATE_PKG_NAME).arg(version);
}

static UpdateInfo fetchUpdateInfo() {
    UpdateInfo u;
    net::Response r = net::get(QStringLiteral(DK_UPDATE_URL));
    const QString notYet = lang(QStringLiteral("Chưa có thông tin bản mới trên máy chủ. DhammaKey sẽ thử lại sau."),
                                QStringLiteral("There is no information about a new version on the server yet. DhammaKey will try again later."));
    if (r.status == 0 || (!r.error.isEmpty() && r.status >= 200 && r.status < 300)) {  // không nối được hoặc đứt giữa chừng
        u.error = r.cancelled ? r.error
                : lang(QStringLiteral("Không kết nối được máy chủ cập nhật. Hãy kiểm tra kết nối Internet rồi thử lại."),
                       QStringLiteral("Could not reach the update server. Please check the Internet connection and try again."));
        return u;
    }
    if (r.status == 404 || r.status == 410) { u.notice = true; u.error = notYet; return u; }
    if (!r.ok()) {
        u.error = lang(QStringLiteral("Máy chủ cập nhật đang trục trặc (mã %1). Hãy thử lại sau."),
                       QStringLiteral("The update server has a problem (code %1). Please try again later.")).arg(r.status);
        return u;
    }
    QJsonParseError pe;
    QJsonDocument doc = QJsonDocument::fromJson(r.body, &pe);
    if (pe.error != QJsonParseError::NoError || !doc.isObject()) { u.notice = true; u.error = notYet; return u; }
    QJsonObject root = doc.object();
    // Tệp chung của DhammaWare: mỗi ứng dụng một mục theo tên khoá ("dhammakey").
    // Vẫn nhận dạng phẳng cũ (các trường nằm ngay ở gốc).
    QJsonObject o;
    const QString key = updateAppKey();
    if (root.value(key).isObject()) o = root.value(key).toObject();
#if !defined(__APPLE__) && !defined(__linux__)
    else if (!dkWinOnArm64() && root.contains(QStringLiteral("version"))) o = root;  // dạng phẳng = bộ cài x64
#endif
    else { u.notice = true; u.error = notYet; return u; }
    u.version = o.value("version").toString().trimmed();
    u.url = o.value("url").toString().trimmed();
    u.sha256 = o.value("sha256").toString().trimmed().toLower();
    u.notes = o.value("notes").toString();
    // Bắt buộc đủ ba trường; bộ cài phải tải qua HTTPS và có mã SHA-256 (64 ký tự hex) để so trước khi chạy
    static const QRegularExpression hex64(QStringLiteral("^[0-9a-f]{64}$"));
    static const QRegularExpression ver(QStringLiteral("^\\d+(\\.\\d+){1,3}$"));
    if (!ver.match(u.version).hasMatch() || !u.url.startsWith(QStringLiteral("https://"), Qt::CaseInsensitive) ||
        !hex64.match(u.sha256).hasMatch()) {
        u.error = lang(QStringLiteral("Thông tin cập nhật trên máy chủ không đúng định dạng."),
                       QStringLiteral("The update information on the server is not in the right format."));
        return u;
    }
    u.ok = true;
    return u;
}

// ---------------- Công tắc gạt kiểu Windows 11 ----------------
class Toggle : public QAbstractButton {
    Q_OBJECT
    Q_PROPERTY(qreal pos READ pos WRITE setPos)
public:
    explicit Toggle(QWidget* parent = nullptr) : QAbstractButton(parent) {
        setCheckable(true);
        setCursor(Qt::PointingHandCursor);
        anim_ = new QPropertyAnimation(this, "pos", this);
        anim_->setDuration(120);
        connect(this, &QAbstractButton::toggled, this, [this](bool on) {
            anim_->stop();
            anim_->setStartValue(pos_);
            anim_->setEndValue(on ? 1.0 : 0.0);
            anim_->start();
        });
    }
    QSize sizeHint() const override { return QSize(40, 20); }
    qreal pos() const { return pos_; }
    void setPos(qreal p) { pos_ = p; update(); }
    void setCheckedNoAnim(bool on) {
        QSignalBlocker b(this);
        setChecked(on);
        pos_ = on ? 1.0 : 0.0;
        update();
    }

protected:
    void paintEvent(QPaintEvent*) override {
        QPainter p(this);
        p.setRenderHint(QPainter::Antialiasing);
        QRectF r(0.5, 0.5, width() - 1, height() - 1);
        qreal rad = r.height() / 2;
        bool hover = underMouse();
        if (isChecked()) {
            p.setPen(Qt::NoPen);
            p.setBrush(hover ? g_theme.accent.lighter(112) : g_theme.accent);
        } else {
            p.setPen(QPen(g_theme.hint, 1));
            p.setBrush(hover ? g_theme.ctrlHover : g_theme.ctrl);
        }
        p.drawRoundedRect(r, rad, rad);
        qreal d = isChecked() ? 12 : 10;
        qreal x = 5 + pos_ * (width() - 20);
        p.setPen(Qt::NoPen);
        p.setBrush(isChecked() ? g_theme.accentText : g_theme.hint);
        p.drawEllipse(QPointF(x + 5, height() / 2.0), d / 2, d / 2);
    }
    void enterEvent(DkEnterEvent*) override { update(); }
    void leaveEvent(QEvent*) override { update(); }

private:
    qreal pos_ = 0;
    QPropertyAnimation* anim_;
};

// ---------------- Ô chọn skin (có hình xem trước) ----------------
class SkinTile : public QAbstractButton {
public:
    SkinTile(int skin, QWidget* parent = nullptr)
        : QAbstractButton(parent), t_(makeTheme(skin)), skin_(skin) {
        setCheckable(true);
        setCursor(Qt::PointingHandCursor);
        setFixedSize(170, 150);
    }

protected:
    void paintEvent(QPaintEvent*) override {
        QPainter p(this);
        p.setRenderHint(QPainter::Antialiasing);
        QRectF outer(1, 1, width() - 2, 112);
        // Khung xem trước
        p.setPen(QPen(isChecked() ? g_theme.accent : g_theme.ctrlBorder, isChecked() ? 2.5 : 1));
        p.setBrush(t_.bg);
        p.drawRoundedRect(outer, 8, 8);
        QRectF nav(outer.left() + 8, outer.top() + 10, 36, outer.height() - 20);
        if (skin_ == SKIN_SYSTEM) {
            paintPreview(p, outer, nav, makeTheme(SKIN_LIGHT));
            p.save();
            p.setClipRect(QRectF(width() / 2.0, 0, width() / 2.0, 116));
            p.setPen(Qt::NoPen);
            const Theme dark = makeTheme(SKIN_DARK);
            p.setBrush(dark.bg);
            p.drawRoundedRect(outer.adjusted(1, 1, -1, -1), 7, 7);
            paintPreview(p, outer, nav, dark);
            p.restore();
        } else {
            paintPreview(p, outer, nav, t_);
        }
        // Tên skin
        QFont f(g_theme.font);
        f.setPointSizeF(12);
        f.setBold(isChecked());
        p.setFont(f);
        p.setPen(g_theme.text);
        p.drawText(QRectF(0, 118, width(), 28), Qt::AlignCenter, lang(t_.name, dkEnglish(t_.name)));
    }

private:
    static void paintPreview(QPainter& p, const QRectF& outer, const QRectF& nav, const Theme& t_) {
        p.setPen(Qt::NoPen);
        p.setBrush(t_.nav);
        p.drawRoundedRect(nav, 4, 4);
        p.setBrush(t_.accent);
        p.drawRoundedRect(QRectF(nav.left() + 4, nav.top() + 8, 3, 10), 1.5, 1.5);
        QRectF card(nav.right() + 8, outer.top() + 10, outer.right() - nav.right() - 16, outer.height() - 20);
        p.setPen(QPen(t_.border, 1));
        p.setBrush(t_.card);
        p.drawRoundedRect(card, 5, 5);
        p.setPen(Qt::NoPen);
        p.setBrush(t_.text);
        p.drawRoundedRect(QRectF(card.left() + 8, card.top() + 10, card.width() * 0.55, 6), 3, 3);
        p.setBrush(t_.hint);
        p.drawRoundedRect(QRectF(card.left() + 8, card.top() + 22, card.width() * 0.4, 4), 2, 2);
        p.setBrush(t_.accent);
        p.drawRoundedRect(QRectF(card.right() - 30, card.top() + 10, 22, 11), 5.5, 5.5);
        p.setBrush(t_.text);
        p.drawRoundedRect(QRectF(card.left() + 8, card.top() + 44, card.width() * 0.6, 6), 3, 3);
        p.setBrush(t_.hint);
        p.drawRoundedRect(QRectF(card.left() + 8, card.top() + 56, card.width() * 0.35, 4), 2, 2);
    }

    Theme t_;
    int skin_;
};

// ---------------- Biểu tượng nét mảnh (vẽ bằng mã, đổi màu theo skin) ----------------
// Hệ tọa độ 24×24, nét 1.6 — cùng tinh thần biểu tượng của Windows 11, nhưng chạy được cả Win7.
static void paintIcon(QPainter& p, const QString& name, const QColor& c) {
    QPen pen(c, 1.6, Qt::SolidLine, Qt::RoundCap, Qt::RoundJoin);
    p.setPen(pen);
    p.setBrush(Qt::NoBrush);
    auto dot = [&](qreal x, qreal y, qreal r = 1.0) {
        p.save(); p.setPen(Qt::NoPen); p.setBrush(c); p.drawEllipse(QPointF(x, y), r, r); p.restore();
    };
    if (name.startsWith("glyph:")) {
        QFont f(g_theme.font);
        f.setPixelSize(17);
        f.setWeight(QFont::DemiBold);
        p.setFont(f);
        p.drawText(QRectF(0, -1, 24, 24), Qt::AlignCenter, name.mid(6));
    } else if (name == "keyboard") {
        p.drawRoundedRect(QRectF(2.5, 6, 19, 12), 2, 2);
        for (qreal x : {6.0, 9.0, 12.0, 15.0, 18.0}) dot(x, 9.6, 0.9);
        for (qreal x : {7.5, 10.5, 13.5, 16.5}) dot(x, 12.4, 0.9);
        p.drawLine(QPointF(8, 15.2), QPointF(16, 15.2));
    } else if (name == "keys") {
        p.drawRoundedRect(QRectF(4, 4, 16, 16), 3, 3);
        p.drawRoundedRect(QRectF(7, 7, 10, 8), 1.5, 1.5);
    } else if (name == "check") {
        p.drawPolyline(QPolygonF({QPointF(4.5, 12.5), QPointF(9.5, 17.5), QPointF(19.5, 6.5)}));
    } else if (name == "power") {
        p.drawArc(QRectF(5, 5.5, 14, 14), 60 * 16, -300 * 16);
        p.drawLine(QPointF(12, 3.5), QPointF(12, 11));
    } else if (name == "mouse") {
        p.drawPolygon(QPolygonF({QPointF(6, 3), QPointF(6, 19), QPointF(10, 15.3), QPointF(12.8, 21),
                                 QPointF(15.3, 19.8), QPointF(12.6, 14.2), QPointF(18, 14)}));
    } else if (name == "shield") {
        QPainterPath s;
        s.moveTo(12, 3); s.lineTo(19, 6); s.lineTo(19, 11);
        s.cubicTo(19, 16, 16, 19.5, 12, 21); s.cubicTo(8, 19.5, 5, 16, 5, 11);
        s.lineTo(5, 6); s.closeSubpath();
        p.drawPath(s);
        p.drawLine(QPointF(12, 8), QPointF(12, 13));
        dot(12, 16.3);
    } else if (name == "bell") {
        QPainterPath b;
        b.moveTo(6, 16); b.lineTo(6, 11); b.arcTo(QRectF(6, 5, 12, 12), 180, -180);
        b.lineTo(18, 16); b.lineTo(19.5, 18); b.lineTo(4.5, 18); b.lineTo(6, 16);
        p.drawPath(b);
        p.drawLine(QPointF(10.5, 20.8), QPointF(13.5, 20.8));
        p.drawLine(QPointF(12, 3.2), QPointF(12, 5));
    } else if (name == "palette") {
        p.drawEllipse(QRectF(3, 3, 18, 18));
        dot(8.2, 9.5, 1.3); dot(12, 7.2, 1.3); dot(15.8, 9.5, 1.3); dot(8.6, 14, 1.3);
        p.drawEllipse(QRectF(13, 13, 4.5, 4.5));
    } else if (name == "refresh") {
        p.drawArc(QRectF(4, 4, 16, 16), 40 * 16, 290 * 16);
        QPointF tip(12 + 8 * 0.766, 12 - 8 * 0.643);
        p.drawLine(tip, tip + QPointF(0.4, -4.4));
        p.drawLine(tip, tip + QPointF(-4.3, -0.6));
    } else if (name == "calendar") {
        p.drawRoundedRect(QRectF(3.5, 5, 17, 15), 2, 2);
        p.drawLine(QPointF(3.5, 9.5), QPointF(20.5, 9.5));
        p.drawLine(QPointF(8, 3), QPointF(8, 6.5));
        p.drawLine(QPointF(16, 3), QPointF(16, 6.5));
        dot(12, 14.6, 1.2);
    } else if (name == "tag") {
        p.drawPolygon(QPolygonF({QPointF(3.5, 4.5), QPointF(11, 4.5), QPointF(20, 13.5), QPointF(13.5, 20),
                                 QPointF(3.5, 11)}));
        dot(8, 8.6, 1.2);
    } else if (name == "monitor") {
        p.drawRoundedRect(QRectF(3, 4, 18, 12), 1.5, 1.5);
        p.drawLine(QPointF(12, 16), QPointF(12, 20));
        p.drawLine(QPointF(8.5, 20), QPointF(15.5, 20));
    } else if (name == "chat") {
        QPainterPath b;
        b.addRoundedRect(QRectF(3, 4, 18, 13), 3, 3);
        p.drawPath(b);
        p.drawPolyline(QPolygonF({QPointF(8, 17), QPointF(7, 21), QPointF(12, 17)}));
        dot(8.5, 10.5); dot(12, 10.5); dot(15.5, 10.5);
    }
}

static QPixmap iconPixmap(const QString& name, const QColor& c, int size = 20) {
    qreal dpr = qApp->devicePixelRatio();
    QPixmap pm(QSize(size, size) * dpr);
    pm.setDevicePixelRatio(dpr);
    pm.fill(Qt::transparent);
    QPainter p(&pm);
    p.setRenderHint(QPainter::Antialiasing);
    p.setRenderHint(QPainter::TextAntialiasing);
    p.scale(size / 24.0, size / 24.0);
    paintIcon(p, name, c);
    return pm;
}

// Các nhãn biểu tượng đang hiện, để vẽ lại khi đổi skin
static QVector<QPair<QPointer<QLabel>, QString>> g_iconLabels;

static QLabel* iconLabel(const QString& name) {
    QLabel* l = new QLabel;
    l->setFixedSize(22, 22);
    l->setAlignment(Qt::AlignCenter);
    l->setPixmap(iconPixmap(name, g_theme.text));
    g_iconLabels.append({QPointer<QLabel>(l), name});
    return l;
}

// Mục "Tiếng Hoa" (Beta) có trên cả ba hệ
#define DK_HAN_UI

// Biểu tượng cho từng dòng cài đặt, theo tiêu đề dòng
static QString iconForRow(const QString& title) {
    static const QVector<QPair<QString, QString>> map = {
        {QStringLiteral("Kiểu gõ"), "keyboard"},
        // Các dòng ở trang danh sách Ngôn ngữ & Bộ gõ
        {QStringLiteral("Tiếng Việt"), QStringLiteral("glyph:à")},
        {QStringLiteral("Tiếng Hoa · Beta"), QStringLiteral("glyph:中")},
        {QStringLiteral("Pāli và Sanskrit"), QStringLiteral("glyph:ā")},
        {QStringLiteral("Về DhammaKey"), "chat"},
        {QStringLiteral("Cách gõ"), "keyboard"},
        {QStringLiteral("Đổi kiểu gõ"), "keys"},
        {QStringLiteral("Bật / tắt nhanh"), "keys"},
        {QStringLiteral("Biểu tượng khay"), "mouse"},
        {QStringLiteral("Bảng gõ Velthuis"), QStringLiteral("glyph:ā")},
        {QStringLiteral("Bỏ dấu kiểu mới"), QStringLiteral("glyph:à")},
        {QStringLiteral("Kiểm tra chính tả"), "check"},
        {QStringLiteral("Telex: w"), QStringLiteral("glyph:ư")},
        {QStringLiteral("Bảng mã"), QStringLiteral("glyph:ẫ")},
        {QStringLiteral("Chữ niggahīta"), QStringLiteral("glyph:ṃ")},
        {QStringLiteral("Gõ tiếng Hoa"), QStringLiteral("glyph:中")},
        {QStringLiteral("Chữ Hán"), QStringLiteral("glyph:汉")},
        {QStringLiteral("Gõ tắt, dấu câu, phím Shift"), "keys"},
        {QStringLiteral("Chế độ Pāli"), QStringLiteral("glyph:ā")},
        {QStringLiteral("Gõ nhanh bằng AltGr"), "keys"},
        {QStringLiteral("Gõ nhanh bằng Option"), "keys"},
        {QStringLiteral("Ô mật khẩu"), "shield"},
        {QStringLiteral("Thanh địa chỉ"), "mouse"},
        {QStringLiteral("Cửa sổ dòng lệnh"), "monitor"},
        {QStringLiteral("Ô email"), "keyboard"},
        {QStringLiteral("Bật / tắt tiếng Việt"), "power"},
        {QStringLiteral("Bật DhammaKey khi mở máy"), "power"},
        {QStringLiteral("Bật / tắt gõ Pāli"), QStringLiteral("glyph:ñ")},
        {QStringLiteral("Chọn kiểu gõ"), "mouse"},
        {QStringLiteral("Nhắc khi"), "bell"},
        {QStringLiteral("Giao diện"), "palette"},
        {QStringLiteral("Chữ trên biểu tượng"), "keyboard"},
        {QStringLiteral("Đang dùng DhammaKey"), "refresh"},
        {QStringLiteral("Tự kiểm tra cập nhật"), "calendar"},
        {QStringLiteral("Loại"), "tag"},
        {QStringLiteral("Gửi kèm phiên bản"), "monitor"},
    };
    if (title.isEmpty()) return QStringLiteral("shield");   // dòng trạng thái "Bộ gõ khác"
    for (const auto& m : map)
        if (title.startsWith(m.first)) return m.second;
    return QString();
}

// ---------------- Khung giao diện ----------------
static QVBoxLayout* makeCard(QVBoxLayout* page) {
    QFrame* card = new QFrame;
    card->setObjectName("card");
    QVBoxLayout* body = new QVBoxLayout(card);
    body->setContentsMargins(14, 2, 14, 2);
    body->setSpacing(0);
    page->addWidget(card);
    page->addSpacing(8);
    return body;
}

static void addSeparator(QVBoxLayout* body) {
    if (body->count() == 0) return;
    QFrame* line = new QFrame;
    line->setObjectName("sep");
    line->setFixedHeight(1);
    body->addWidget(line);
}

// Một dòng: tiêu đề + chú thích bên trái, điều khiển bên phải
// ⓘ: rê chuột vào hiện hướng dẫn (0.3.31). Văn bản có thể là HTML đơn giản.
static QLabel* infoIcon(const QString& tip) {
    QLabel* i = new QLabel(QStringLiteral("ⓘ"));
    i->setObjectName("info");
    i->setCursor(Qt::WhatsThisCursor);
    i->setToolTip(QStringLiteral("<div style='white-space:normal'>") + tip + QStringLiteral("</div>"));
    i->setToolTipDuration(30000);
    return i;
}

// Tiêu đề đứng cạnh nút (i): xin đủ bề ngang một dòng, chỉ xuống dòng khi thật sự thiếu chỗ
// (QLabel bật wordWrap tự xin bề ngang hẹp nên chữ cuối rớt dòng dù còn trống).
class RowTitle : public QLabel {
public:
    using QLabel::QLabel;
    QSize sizeHint() const override {
        ensurePolished();
        const int w = fontMetrics().horizontalAdvance(text()) + 2;
        return QSize(w, heightForWidth(w));
    }
};

static QWidget* addRow(QVBoxLayout* body, const QString& title, const QString& hint, QWidget* control,
                       QLabel** titleOut = nullptr, const QString& help = QString(), QLabel** infoOut = nullptr) {
    addSeparator(body);
    QWidget* row = new QWidget;
    QHBoxLayout* h = new QHBoxLayout(row);
    h->setContentsMargins(0, 7, 0, 7);
    h->setSpacing(12);
    row->setProperty("dkRow", true);
    QString icon = iconForRow(title);
    if (!icon.isEmpty()) h->addWidget(iconLabel(icon), 0, Qt::AlignVCenter);
    QVBoxLayout* text = new QVBoxLayout;
    text->setSpacing(1);
    QLabel* t = help.isEmpty() ? new QLabel(title) : new RowTitle(title);
    // Tiêu đề ngắn thì giữ một dòng: nhãn xuống dòng đứng cạnh ⓘ hay bị Qt bóp hẹp, rớt lẻ 1–2 chữ
    t->setWordWrap(help.isEmpty() || t->fontMetrics().horizontalAdvance(title) > 340);
    if (!help.isEmpty()) {
        QHBoxLayout* th = new QHBoxLayout;
        th->setSpacing(6);
        th->setContentsMargins(0, 0, 0, 0);
        th->addWidget(t, 0);
        QLabel* inf = infoIcon(help);
        if (infoOut) *infoOut = inf;
        th->addWidget(inf, 0, Qt::AlignVCenter);
        th->addStretch(1);
        text->addLayout(th);
    } else {
        text->addWidget(t);
    }
    if (titleOut) *titleOut = t;
    if (!hint.isEmpty()) {
        QLabel* s = new QLabel(hint);
        s->setObjectName("hint");
        s->setWordWrap(true);
        text->addWidget(s);
    }
    h->addLayout(text, 1);
    if (control) h->addWidget(control, 0, Qt::AlignVCenter);
    body->addWidget(row);
    return row;
}

static Toggle* addToggle(QVBoxLayout* body, const QString& title, const QString& hint,
                         const wchar_t* reg, int def, bool inverted = false, const QString& help = QString()) {
    Toggle* t = new Toggle;
    bool on = store::get(reg, def) != 0;
    t->setCheckedNoAnim(inverted ? !on : on);
    QObject::connect(t, &QAbstractButton::toggled, [reg, inverted](bool checked) {
        store::set(reg, (inverted ? !checked : checked) ? 1 : 0);
    });
    addRow(body, title, hint, t, nullptr, help);
    return t;
}

// Hướng dẫn ⓘ của trang Kiểu gõ, theo kiểu đang chọn
static QString methodHelpVi(int m);
static QString methodHelpEn(int m) {
    if (m == DK_METHOD_VNI)
        return QStringLiteral("<b>VNI</b>: tone marks by numbers:<br>1 acute · 2 grave · 3 hook above · 4 tilde · 5 dot below<br>"
                              "6 â ê ô · 7 ơ ư · 8 ă · 9 đ<br>Examples: <b>a6</b> → â, <b>o7</b> → ơ, <b>d9</b> → đ, "
                              "<b>Viet65</b> → Việt.");
    if (m == DK_METHOD_VIQR)
        return QStringLiteral("<b>VIQR</b>: tone marks by symbols:<br>' acute · ` grave · ? hook above · ~ tilde · . dot below<br>"
                              "^ â ê ô · + ơ ư · ( ă · dd đ<br>Examples: <b>a^</b> → â, <b>o+</b> → ơ, <b>dd</b> → đ, "
                              "<b>Vie^.t</b> → Việt.");
    return QStringLiteral("<b>Telex</b>: tone marks by letters:<br>s acute · f grave · r hook above · x tilde · j dot below · z remove the mark<br>"
                          "aa â · ee ê · oo ô · aw ă · ow ơ · uw ư · dd đ<br>Examples: <b>aa</b> → â, <b>dd</b> → đ, "
                          "<b>Vieetj</b> → Việt.");
}
static QString methodHelp(int m) { return lang(methodHelpVi(m), methodHelpEn(m)); }
static QString methodHelpVi(int m) {
    if (m == DK_METHOD_VNI)
        return QStringLiteral("<b>VNI</b> — dấu bằng số:<br>1 sắc · 2 huyền · 3 hỏi · 4 ngã · 5 nặng<br>"
                              "6 â ê ô · 7 ơ ư · 8 ă · 9 đ<br>Ví dụ: <b>a6</b> → â, <b>o7</b> → ơ, <b>d9</b> → đ, "
                              "<b>Viet65</b> → Việt.");
    if (m == DK_METHOD_VIQR)
        return QStringLiteral("<b>VIQR</b> — dấu bằng ký hiệu:<br>' sắc · ` huyền · ? hỏi · ~ ngã · . nặng<br>"
                              "^ â ê ô · + ơ ư · ( ă · dd đ<br>Ví dụ: <b>a^</b> → â, <b>o+</b> → ơ, <b>dd</b> → đ, "
                              "<b>Vie^.t</b> → Việt.");
    return QStringLiteral("<b>Telex</b> — dấu bằng chữ:<br>s sắc · f huyền · r hỏi · x ngã · j nặng · z xoá dấu<br>"
                          "aa â · ee ê · oo ô · aw ă · ow ơ · uw ư · dd đ<br>Ví dụ: <b>aa</b> → â, <b>dd</b> → đ, "
                          "<b>Vieetj</b> → Việt.");
}

static QLabel* keycap(const QString& text) {
    QLabel* k = new QLabel(text);
    k->setObjectName("keycap");
    return k;
}

// Trang nội dung: tiêu đề lớn + các thẻ; bọc trong vùng cuộn phòng khi màn hình nhỏ
static QVBoxLayout* makePage(QStackedWidget* stack, const QString& title) {
    QScrollArea* scroll = new QScrollArea;
    scroll->setWidgetResizable(true);
    scroll->setHorizontalScrollBarPolicy(Qt::ScrollBarAlwaysOff);
    QWidget* body = new QWidget;
    body->setObjectName("scrollBody");
    QVBoxLayout* v = new QVBoxLayout(body);
    v->setContentsMargins(20, 8, 20, 12);
    v->setSpacing(0);
    QLabel* t = new QLabel(title);
    t->setObjectName("pageTitle");
    v->addWidget(t);
    v->addSpacing(8);
    scroll->setWidget(body);
    stack->addWidget(scroll);
    return v;
}

// Logo phím ṃ, thu nhỏ mịn từ ảnh 256 px; dpr = tỉ lệ màn hình (125%, 150%…) để không bị nhoè
static QPixmap logoPixmap(int size, qreal dpr) {
    QPixmap src(QStringLiteral(":/logo.png"));
    if (src.isNull()) return QPixmap();
    int px = qRound(size * dpr);
    QPixmap pm = src.scaled(px, px, Qt::KeepAspectRatio, Qt::SmoothTransformation);
    pm.setDevicePixelRatio(dpr);
    return pm;
}

// Logo DhammaWare có bánh xe Pháp và chữ DhammaWare.ORG (Sư chọn 07/12/2026: thay logo DhammaKey ở mọi
// nơi xuất hiện trong Bảng điều khiển và cửa sổ Về). Ảnh ngang, bản sáng và bản tối; chỉ đặt chiều cao,
// thu nhỏ mịn theo tỉ lệ màn hình.
static QPixmap logo2Pixmap(int height, qreal dpr, bool dark) {
    QPixmap src(dark ? QStringLiteral(":/dhammaware-lockup-dark.png") : QStringLiteral(":/dhammaware-lockup.png"));
    if (src.isNull()) return QPixmap();
    QPixmap pm = src.scaledToHeight(qRound(height * dpr), Qt::SmoothTransformation);
    pm.setDevicePixelRatio(dpr);
    return pm;
}

// Cỡ bánh xe DhammaWare ở chân cột trái: to để thương hiệu mẹ là chủ đạo (người dùng yêu cầu, bản 0.3.8)
static const int kWheelSize = 28;
static const int kWheelPad = 2;     // lề quanh bánh xe cho quầng sáng khi loé

// Logo mẹ DhammaWare cỡ nhỏ: bánh xe Pháp rút gọn (tám nan, không chữ — dưới 96 px theo hướng dẫn thương hiệu).
// Màu cam #D97757 (người dùng chọn 14/11/2026), giống nhau ở cả ba skin.
static QPixmap wheelPixmap(int size, qreal dpr, const Theme& t) {
    Q_UNUSED(t);
    QColor c("#D97757");
    int px = qRound(size * dpr);
    QPixmap pm(px, px);
    pm.fill(Qt::transparent);
    pm.setDevicePixelRatio(dpr);
    QPainter p(&pm);
    p.setRenderHint(QPainter::Antialiasing);
    // Hình theo svg/dhammaware-wheel-small.svg (khung 100): vành r 38 nét 9, nan từ r 9 đến r 36 nét 6.5,
    // nan lệch 22.5°, trục r 8.
    p.scale(size / 100.0, size / 100.0);
    p.translate(50, 50);
    p.setBrush(Qt::NoBrush);
    p.setPen(QPen(c, 9));
    p.drawEllipse(QPointF(0, 0), 38, 38);
    p.setPen(QPen(c, 6.5, Qt::SolidLine, Qt::RoundCap));
    for (int i = 0; i < 8; ++i) {               // tám nan = Bát chánh đạo
        qreal a = (22.5 + i * 45) * M_PI / 180;
        p.drawLine(QPointF(qCos(a) * 9, qSin(a) * 9), QPointF(qCos(a) * 36, qSin(a) * 36));
    }
    p.setPen(Qt::NoPen);
    p.setBrush(c);
    p.drawEllipse(QPointF(0, 0), 8, 8);         // trục
    return pm;
}

// ---------------- Bánh xe DhammaWare có hiệu ứng (dùng ở chân cột trái và cửa sổ Về chúng tôi) ----------------
struct EmbossColors { QColor hi, lo; };
static EmbossColors embossColors(const Theme& t) {
    if (t.dark) return {QColor(255, 255, 255, 46), QColor(0, 0, 0, 170)};
    return {QColor(255, 255, 255, 220), QColor(0, 0, 0, 80)};
}

// Tô một hình (giữ kênh alpha) bằng một màu
static QPixmap tinted(const QPixmap& src, const QColor& c) {
    QPixmap out(src.size());
    out.setDevicePixelRatio(src.devicePixelRatio());
    out.fill(Qt::transparent);
    QPainter p(&out);
    p.drawPixmap(0, 0, src);
    p.setCompositionMode(QPainter::CompositionMode_SourceIn);
    p.fillRect(out.rect(), c);
    return out;
}

// Bánh xe DhammaWare có vòng chữ (Sư chọn 07/12/2026), dùng ở chân cột trái Bảng điều khiển
// và cửa sổ Về. Đứng yên: không timer, không hoạt ảnh (Sư quyết 07/12/2026).
// Ảnh cắt từ logo DhammaWare trong installer/macos/pkg/resources (res/wheel-dhammaware.png).
class EmbossWheel : public QWidget {
public:
    explicit EmbossWheel(int size, bool emboss = true, int pad = 10, QWidget* parent = nullptr)
        : QWidget(parent), size_(size), pad_(pad) {
        Q_UNUSED(emboss);
        setFixedSize(size + 2 * pad_, size + 2 * pad_);
        img_.load(QStringLiteral(":/wheel-dhammaware.png"));
    }
    // Đổi skin: không cần vẽ lại theo màu nền, ảnh có sẵn màu cam DhammaWare
    void refresh() { update(); }
protected:
    void paintEvent(QPaintEvent*) override {
        if (img_.isNull()) return;
        QPainter p(this);
        p.setRenderHint(QPainter::SmoothPixmapTransform);
        p.drawImage(QRectF(pad_, pad_, size_, size_), img_);
    }
private:
    int size_;
    int pad_ = 10;
    QImage img_;
};

// Logo DhammaKey 2.0 ở đầu cột trái (rộng ≈ 182 px): dùng chung mọi nền tảng,
// nên đặt ngoài khối #ifdef _WIN32 bên dưới — trong đó chỉ còn những gì thật sự riêng của Windows.
static const int kNavLogo2H = 28;  // chiều cao logo (rộng ≈ 152 px)

#ifdef _WIN32
// ---------------- Thanh tiêu đề tự vẽ (Windows) ----------------
// Thanh tiêu đề của Windows chỉ cho biểu tượng 16 px và chữ nhỏ, nên Bảng điều khiển tự vẽ thanh tiêu đề:
// logo 28 px, chữ to và đậm, hai nút thu nhỏ / đóng kiểu Windows 11.
// Cửa sổ cỡ cố định vừa đủ các trang: không phóng to, không kéo giãn (người dùng chốt 14/11/2026).
// Khung vẫn là của Windows: bóng đổ, kéo thanh tiêu đề để dời, chuột phải ra menu hệ thống.
static const int kTitleH = 32;     // chiều cao thanh tiêu đề
static const int kCapBtnW = 46;    // bề ngang mỗi nút
static const int kNavW = 178;      // bề ngang cột trái (để tô hai màu cho liền với hai cột bên dưới)

class CaptionButton : public QAbstractButton {
public:
    enum Kind { Min, Max, Close };
    CaptionButton(Kind k, QWidget* parent) : QAbstractButton(parent), k_(k) {
        setFixedSize(kCapBtnW, kTitleH);
        setFocusPolicy(Qt::NoFocus);
        setAttribute(Qt::WA_Hover);
    }
    void setMaximized(bool m) { maxed_ = m; update(); }
protected:
    void paintEvent(QPaintEvent*) override {
        QPainter p(this);
        bool hot = underMouse(), down = isDown();
        QColor fg = window()->isActiveWindow() ? g_theme.text : g_theme.hint;
        if (k_ == Close && (hot || down)) {
            p.fillRect(rect(), down ? QColor("#a8271b") : QColor("#c42b1c"));
            fg = Qt::white;
        } else if (hot || down) {
            p.fillRect(rect(), down ? g_theme.navSel : g_theme.navHover);
        }
        p.setRenderHint(QPainter::Antialiasing);
        p.setPen(QPen(fg, 1.0));
        p.translate(width() / 2.0, height() / 2.0);
        const qreal r = 5;  // nửa cạnh hình vẽ (10 px)
        if (k_ == Min) {
            p.drawLine(QPointF(-r, 0.5), QPointF(r, 0.5));
        } else if (k_ == Max) {
            if (!maxed_) {
                p.drawRoundedRect(QRectF(-r + 0.5, -r + 0.5, 2 * r - 1, 2 * r - 1), 1.5, 1.5);
            } else {  // hai ô chồng nhau = Thu về
                p.drawRoundedRect(QRectF(-r + 0.5, -r + 2.5, 2 * r - 3, 2 * r - 3), 1.5, 1.5);
                QPainterPath back;
                back.moveTo(-r + 2.5, -r + 0.5);
                back.lineTo(r - 1.5, -r + 0.5);
                back.quadTo(r - 0.5, -r + 0.5, r - 0.5, -r + 1.5);
                back.lineTo(r - 0.5, r - 2.5);
                p.drawPath(back);
            }
        } else {
            p.drawLine(QPointF(-r, -r), QPointF(r, r));
            p.drawLine(QPointF(-r, r), QPointF(r, -r));
        }
    }
    void enterEvent(DkEnterEvent* e) override { QAbstractButton::enterEvent(e); update(); }
    void leaveEvent(QEvent* e) override { QAbstractButton::leaveEvent(e); update(); }
private:
    Kind k_;
    bool maxed_ = false;
};

class TitleBar : public QWidget {
public:
    explicit TitleBar(QWidget* win) : QWidget(win) {
        setFixedHeight(kTitleH);
        QHBoxLayout* h = new QHBoxLayout(this);
        h->setContentsMargins(0, 0, 0, 0);
        h->setSpacing(0);
        h->addStretch(1);
        minBtn = new CaptionButton(CaptionButton::Min, this);
        closeBtn = new CaptionButton(CaptionButton::Close, this);
        minBtn->setToolTip(QStringLiteral("Thu nhỏ"));
        closeBtn->setToolTip(QStringLiteral("Đóng"));
        h->addWidget(minBtn);
        h->addWidget(closeBtn);
        connect(minBtn, &QAbstractButton::clicked, win, &QWidget::showMinimized);
        connect(closeBtn, &QAbstractButton::clicked, win, &QWidget::close);
    }
    void syncState() {
        update();
        minBtn->update();
        closeBtn->update();
    }
    CaptionButton *minBtn, *closeBtn;
protected:
    void paintEvent(QPaintEvent*) override {
        QPainter p(this);
        // Tô hai màu cho liền với cột trái và vùng nội dung bên dưới
        p.fillRect(QRect(0, 0, kNavW, height()), g_theme.nav);
        p.fillRect(QRect(kNavW, 0, width() - kNavW, height()), g_theme.bg);
        // Không vẽ bánh xe ở thanh tiêu đề nữa (29/11/2026): cột trái đã có bánh xe DhammaWare, hai bánh xe liền nhau bị thừa.
        const int icon = 0, x0 = 16;
        // Tiêu đề: to, đậm; mờ đi khi cửa sổ không được chọn (giống Windows)
        QFont f(g_theme.titleFont);
        f.setPointSizeF(11);
        f.setWeight(QFont::Bold);
        p.setFont(f);
        p.setPen(window()->isActiveWindow() ? g_theme.text : g_theme.hint);
        int tx = x0 + icon;
        const int avail = width() - tx - 2 * kCapBtnW - 8;
        QFontMetrics fm(f);
        const QString title = fm.elidedText(window()->windowTitle(), Qt::ElideRight, avail);
        const int base = (height() - fm.height()) / 2 + fm.ascent();   // đường chân chữ của tiêu đề
        p.drawText(tx, base, title);
        // Khẩu hiệu không còn đứng cạnh tiêu đề: từ bộ nhận diện 2.0 khẩu hiệu nằm trong logo ở đầu cột trái.
    }
};
#endif

// ---------------- Cửa sổ chính ----------------
class SettingsWindow : public QWidget {
    Q_OBJECT
public:
    SettingsWindow() {
        setObjectName("root");
        setWindowTitle(QStringLiteral("Bảng điều khiển DhammaKey"));  // Windows tìm cửa sổ theo tên này

        QVBoxLayout* outer = new QVBoxLayout(this);
        outer->setContentsMargins(0, 0, 0, 0);
        outer->setSpacing(0);
#ifdef _WIN32
        setupCustomFrame();
        titleBar_ = new TitleBar(this);
        outer->addWidget(titleBar_);
#endif
        QHBoxLayout* main = new QHBoxLayout;
        main->setContentsMargins(0, 0, 0, 0);
        main->setSpacing(0);
        outer->addLayout(main, 1);

        // --- Cột trái: danh sách mục ---
        QWidget* side = new QWidget;
        side->setObjectName("nav");
        side->setFixedWidth(178);  // = kNavW (Windows)
        QVBoxLayout* sv = new QVBoxLayout(side);
        sv->setContentsMargins(8, 12, 8, 8);
        // Đầu cột trái: logo DhammaKey 2.0 kèm khẩu hiệu; macOS cùng kiểu với Windows.
        // Windows không có thanh tiêu đề hệ thống nên lề trên nhỏ hơn.
#ifdef _WIN32
        sv->setContentsMargins(8, 4, 8, 8);
#endif
        logo2_ = new QLabel;
        logo2_->setObjectName("navLogo2");
        logo2_->setPixmap(logo2Pixmap(kNavLogo2H, devicePixelRatioF(), g_theme.dark));
        sv->addWidget(logo2_, 0, Qt::AlignLeft);
        sv->addSpacing(12);
        nav_ = new QListWidget;
        nav_->setObjectName("nav");
        nav_->setFrameShape(QFrame::NoFrame);
        nav_->setHorizontalScrollBarPolicy(Qt::ScrollBarAlwaysOff);
        nav_->setVerticalScrollBarPolicy(Qt::ScrollBarAlwaysOff);
        sv->addWidget(nav_, 1);
        nav_->viewport()->installEventFilter(this);
        // Chân cột trái: logo mẹ DhammaWare (bánh xe Pháp rút gọn) + phiên bản
        QFrame* footSep = new QFrame;
        footSep->setObjectName("sep");
        footSep->setFixedHeight(1);
        sv->addWidget(footSep);
        sv->addSpacing(qMax(0, 8 + 2 - kWheelPad));
        QHBoxLayout* foot = new QHBoxLayout;
        // Bánh xe xoay và loé sáng như ở cửa sổ Về chúng tôi (0.3.17, làm lại ở 0.3.18); lề 6 px cho quầng sáng
        // nên bỏ lề trái và rút khoảng cách để chữ giữ nguyên chỗ cũ (bánh xe lệch phải 2 px).
        foot->setContentsMargins(0, 0, 0, 0);
        foot->setSpacing(5);
        wheel_ = new EmbossWheel(kWheelSize, false, kWheelPad);
        foot->addWidget(wheel_, 0, Qt::AlignVCenter);
        QVBoxLayout* footText = new QVBoxLayout;
        footText->setSpacing(0);
        QLabel* copy = new QLabel(QStringLiteral("© %1\n%2").arg(QStringLiteral(DK_COPYRIGHT_YEAR), QStringLiteral(DK_COPYRIGHT_HOLDER)));  // hai dòng: cột trái hẹp, một dòng bị cắt
        copy->setObjectName("navFoot");
        footText->addWidget(copy);
        foot->addLayout(footText, 1);
        sv->addLayout(foot);
        main->addWidget(side);

        stack_ = new QStackedWidget;
        main->addWidget(stack_, 1);

        buildGeneralPage();
        buildLanguagesPage();
        buildGuardPage();
        buildSkinPage();
        buildUpdatePage();
        buildFeedbackPage();

        static const char* kNavIcons[] = {"keys", "keyboard", "power", "palette", "refresh", "chat"};
        const QStringList navLabels = navTexts();
        nav_->setIconSize(QSize(18, 18));
        for (int i = 0; i < navLabels.size(); ++i) {
            QListWidgetItem* it = new QListWidgetItem(navLabels[i], nav_);
            it->setData(Qt::UserRole, QString::fromUtf8(kNavIcons[i]));
        }
        connect(nav_, &QListWidget::currentRowChanged, stack_, &QStackedWidget::setCurrentIndex);
        // Vào (hoặc bấm lại) mục Ngôn ngữ & Bộ gõ thì về trang danh sách
        connect(nav_, &QListWidget::currentRowChanged, this, [this](int i) { if (i == PAGE_LANGUAGES) openLanguage(LANG_LIST); });
        connect(nav_, &QListWidget::itemClicked, this, [this] { if (nav_->currentRow() == PAGE_LANGUAGES) openLanguage(LANG_LIST); });
        nav_->setCurrentRow(0);
        if (uiLang() != 0) translatePages();

#ifdef _WIN32
        setFixedSize(860, 560 + kTitleH);  // 860×592 (rộng thêm cho cột chữ): vừa đủ các trang với chữ 11pt (28/12/2026; trước 960×706)
#else
        resize(860, 560);
        setMinimumSize(800, 560);
#endif
    }

    void applySkin(int skin) {
        g_theme = themeForUi(skin);
        qApp->setStyleSheet(styleSheetFor(g_theme));
        QPalette pal = qApp->palette();
        pal.setColor(QPalette::Window, g_theme.bg);
        pal.setColor(QPalette::WindowText, g_theme.text);
        pal.setColor(QPalette::Base, g_theme.card);
        pal.setColor(QPalette::Text, g_theme.text);
        pal.setColor(QPalette::Button, g_theme.ctrl);
        pal.setColor(QPalette::ButtonText, g_theme.text);
        pal.setColor(QPalette::Highlight, g_theme.accent);
        pal.setColor(QPalette::HighlightedText, g_theme.accentText);
        qApp->setPalette(pal);
        // Chữ Miến cao dòng hơn: thu lề dòng để trang đỡ phải cuộn
        const int rowPad = uiLang() == 3 ? 2 : 7;
        for (QWidget* w : findChildren<QWidget*>())
            if (w->property("dkRow").toBool()) w->layout()->setContentsMargins(0, rowPad, 0, rowPad);
#ifdef _WIN32
        // Thanh tiêu đề tối theo skin (Windows 10 1809+; máy cũ bỏ qua)
        BOOL dark = g_theme.dark ? TRUE : FALSE;
        HWND hwnd = (HWND)winId();
        if (FAILED(DwmSetWindowAttribute(hwnd, 20, &dark, sizeof(dark))))
            DwmSetWindowAttribute(hwnd, 19, &dark, sizeof(dark));
#endif
        for (auto& il : g_iconLabels)
            if (il.first) il.first->setPixmap(iconPixmap(il.second, g_theme.text));
        for (int i = 0; i < nav_->count(); ++i)
            nav_->item(i)->setIcon(QIcon(iconPixmap(nav_->item(i)->data(Qt::UserRole).toString(), g_theme.text)));
        // Vẽ lại logo theo tỉ lệ màn hình thật (lúc dựng cửa sổ có thể chưa biết)
        if (logo_) logo_->setPixmap(logoPixmap(32, devicePixelRatioF()));
        if (logo2_) logo2_->setPixmap(logo2Pixmap(kNavLogo2H, devicePixelRatioF(), g_theme.dark));
        // Mẫu A: slogan dài bằng chữ "DhammaKey" (tính lại theo phông của skin)
        if (navBrand_ && navSlogan_) {
            navBrand_->ensurePolished();
            // style sheet chung đặt cỡ chữ cho mọi QWidget, nên cỡ riêng phải đặt bằng style sheet của nhãn
            const QFont sf = sloganFontForWidth(navSlogan_->font(),
                                                QFontMetrics(navBrand_->font()).horizontalAdvance(navBrand_->text()));
            navSlogan_->setStyleSheet(QStringLiteral("font-size: %1px;").arg(sf.pixelSize()));
        }
        if (wheel_) wheel_->refresh();
#ifdef _WIN32
        if (titleBar_) titleBar_->syncState();
#endif
        for (QWidget* w : findChildren<QWidget*>()) w->update();
        refreshConflict();
    }

    enum { PAGE_LANGUAGES = 1, PAGE_UPDATE = 4, PAGE_FEEDBACK = 5, PAGE_COUNT = 6 };
    // Các trang trong mục Ngôn ngữ & Bộ gõ: 0 là danh sách, còn lại là trang chi tiết
#ifdef DK_HAN_UI
    enum { LANG_LIST = 0, LANG_VIET = 1, LANG_HAN = 2, LANG_PALI = 3, LANG_COUNT = 4 };
#else
    enum { LANG_LIST = 0, LANG_VIET = 1, LANG_PALI = 2, LANG_COUNT = 3 };
#endif
    void openLanguage(int i) {
        if (i == LANG_LIST) refreshLanguageList();
        langStack_->setCurrentIndex(i);
    }
    void openPage(int i) { nav_->setCurrentRow(i); }
    void checkUpdateNow() { checkUpdate(); }

    // Tên các mục bên trái theo ngôn ngữ (0.4.0). Dùng chung lúc dựng cửa sổ và lúc đổi Language ngay
    // (retranslateNav, không cần đóng mở lại Bảng điều khiển nữa — chỉ nhãn menu, nội dung từng trang
    // vẫn là bước 2 chưa làm).
    static QStringList navTexts() {
        auto T = [](const char* vi, const char* e) { return lang(QString::fromUtf8(vi), QString::fromUtf8(e)); };
        return {T("Chung", "General"), T("Ngôn ngữ & Bộ gõ", "Languages & input"),
                T("Tự tắt gõ dấu", "Auto-off diacritics"),
                T("Giao diện", "Appearance"),
                T("Cập nhật", "Updates"), T("Góp ý", "Feedback")};
    }
    void retranslateNav() {
        const QStringList labels = navTexts();
        for (int i = 0; i < nav_->count() && i < labels.size(); ++i) nav_->item(i)->setText(labels[i]);
#ifdef DK_MACUI
        setWindowTitle(lang(QStringLiteral("Bảng điều khiển DhammaKey"), QStringLiteral("DhammaKey control panel")));
#endif
        translatePages();
    }

    // Dịch nội dung các trang (bước 2, 0.4.0): đi qua mọi nhãn, nút, ô chọn và chú thích (i) trong các trang,
    // lưu bản tiếng Việt gốc vào thuộc tính rồi tra bảng dkEnglish() (i18n.h). Chuỗi không có trong bảng giữ
    // nguyên tiếng Việt. Gọi lại được nhiều lần (đổi qua lại Việt/Anh). Nếu `dump` khác null thì chỉ ghi các chuỗi
    // gốc ra danh sách (dùng khi soạn bảng dịch).
    void dumpStrings(QStringList* out) { translatePages(out); }
    void translatePages(QStringList* dump = nullptr) {
        const bool en = uiLang() != 0;
        auto conv = [&](QObject* o, const char* prop, const QString& cur) -> QString {
            const QVariant enFixed = o->property((QByteArray(prop) + "En").constData());
            QVariant orig = o->property(prop);
            if (!orig.isValid()) {
                o->setProperty(prop, cur);
                orig = cur;
            }
            const QString vi = orig.toString();
            if (dump) {
                if (!vi.isEmpty() && !dump->contains(vi)) dump->append(vi);
                return cur;
            }
            const QVariant parts = o->property((QByteArray(prop) + "Parts").constData());
            if (uiLang() >= 2 && parts.isValid()) return translateParts(parts.toStringList());
            if (en && enFixed.isValid()) return lang(vi, enFixed.toString());
            return en ? lang(vi, dkEnglish(vi)) : vi;
        };
        const QList<QWidget*> ws = findChildren<QWidget*>();
        for (QWidget* w : ws) {
            if (w->objectName() == QLatin1String("whatsNew")) {
                if (!dump) if (QTextBrowser* tb = qobject_cast<QTextBrowser*>(w)) loadWhatsNew(tb);
                continue;
            }
            if (w == nav_) continue;
            if (QLineEdit* e = qobject_cast<QLineEdit*>(w)) {
                if (!e->placeholderText().isEmpty()) {
                    const QString t = conv(e, "dkViPh", e->placeholderText());
                    if (!dump) e->setPlaceholderText(t);
                }
            } else if (QPlainTextEdit* e = qobject_cast<QPlainTextEdit*>(w)) {
                if (!e->placeholderText().isEmpty()) {
                    const QString t = conv(e, "dkViPh", e->placeholderText());
                    if (!dump) e->setPlaceholderText(t);
                }
            } else if (QTextEdit* e = qobject_cast<QTextEdit*>(w)) {
                if (!e->placeholderText().isEmpty() && !qobject_cast<QTextBrowser*>(w)) {
                    const QString t = conv(e, "dkViPh", e->placeholderText());
                    if (!dump) e->setPlaceholderText(t);
                }
            }
            if (QLabel* l = qobject_cast<QLabel*>(w)) {
                if (!l->text().isEmpty()) {
                    const QString t = conv(l, "dkVi", l->text());
                    if (!dump && t != l->text()) l->setText(t);
                }
            } else if (QAbstractButton* b = qobject_cast<QAbstractButton*>(w)) {
                if (!b->text().isEmpty()) {
                    const QString t = conv(b, "dkVi", b->text());
                    if (!dump && t != b->text()) b->setText(t);
                }
            } else if (QComboBox* cb = qobject_cast<QComboBox*>(w)) {
                if (cb->property("dkNoTr").toBool()) continue;   // ô chọn ngôn ngữ: tên mỗi tiếng giữ nguyên
                for (int i = 0; i < cb->count(); ++i) {
                    const QString key = QStringLiteral("dkViItem%1").arg(i);
                    const QString t = conv(cb, key.toUtf8().constData(), cb->itemText(i));
                    if (!dump && t != cb->itemText(i)) cb->setItemText(i, t);
                }
            }
            if (!w->toolTip().isEmpty()) {
                const QString t = conv(w, "dkViTip", w->toolTip());
                if (!dump && t != w->toolTip()) w->setToolTip(t);
            }
            if (!dump) w->update();  // ô xem trước giao diện vẽ tên skin theo ngôn ngữ
        }
    }

private:
    // --- Trang: Ngôn ngữ & Bộ gõ (danh sách, bấm "Cài" để mở trang chi tiết) ---
    void buildLanguagesPage() {
        langStack_ = new QStackedWidget;
        stack_->addWidget(langStack_);
        QVBoxLayout* v = makePage(langStack_, QStringLiteral("Ngôn ngữ & Bộ gõ"));
        QLabel* lead = new QLabel(QStringLiteral("Chọn một ngôn ngữ để chỉnh cách gõ"));
        lead->setObjectName("hint");
        lead->setWordWrap(true);
        v->addWidget(lead);
        v->addSpacing(8);
        QVBoxLayout* body = makeCard(v);
        addLanguageRow(body, QStringLiteral("Tiếng Việt"), QStringLiteral("Telex"), languageSwitch(L"VietOff"), LANG_VIET, &vietMethod_);
#ifdef DK_HAN_UI
        hanSwitch_ = new Toggle;
        hanSwitch_->setCheckedNoAnim(store::get(L"HanBeta", 0) != 0);
        connect(hanSwitch_, &QAbstractButton::toggled, this, [this](bool on) { setHanEnabled(on); });
        addLanguageRow(body, QStringLiteral("Tiếng Hoa · Beta"), QStringLiteral("Pinyin"), hanSwitch_, LANG_HAN, nullptr);
#endif
        addLanguageRow(body, QStringLiteral("Pāli và Sanskrit"), QStringLiteral("Velthuis"), languageSwitch(L"PaliOff"), LANG_PALI, nullptr);
        v->addStretch(1);
        buildVietPage();
#ifdef DK_HAN_UI
        buildHanPage();
#endif
        buildPaliPage();
    }

    // Công tắc một ngôn ngữ: tắt thì Ctrl+Shift+Cách và menu bỏ qua ngôn ngữ ấy
    Toggle* languageSwitch(const wchar_t* offKey) {
        Toggle* t = new Toggle;
        t->setCheckedNoAnim(store::get(offKey, 0) == 0);
        connect(t, &QAbstractButton::toggled, this, [this, offKey](bool on) {
            store::set(offKey, on ? 0 : 1);
            updateRotationHint();
        });
        return t;
    }

    void addLanguageRow(QVBoxLayout* body, const QString& name, const QString& method, QWidget* toggle, int page,
                        QLabel** methodOut) {
        QWidget* right = new QWidget;
        QHBoxLayout* h = new QHBoxLayout(right);
        h->setContentsMargins(0, 0, 0, 0);
        h->setSpacing(12);
        if (toggle) h->addWidget(toggle);
        QPushButton* open = new QPushButton(QStringLiteral("Cài ›"));
        connect(open, &QPushButton::clicked, this, [this, page] { openLanguage(page); });
        h->addWidget(open);
        QWidget* row = addRow(body, name, method, right);
        if (methodOut) *methodOut = row->findChild<QLabel*>(QStringLiteral("hint"));
    }

    void refreshLanguageList() {
        if (!vietMethod_) return;
        const int m = store::get(L"LastVietMethod", DK_METHOD_TELEX);
        vietMethod_->setText(m == DK_METHOD_VNI ? "VNI" : m == DK_METHOD_VIQR ? "VIQR" : "Telex");
        vietMethod_->setProperty("dkVi", vietMethod_->text());
    }

#ifdef DK_HAN_UI
    // Công tắc tiếng Hoa có ở trang danh sách và trang chi tiết: đổi một nơi thì nơi kia theo
    void setHanEnabled(bool on) {
        store::set(L"HanBeta", on ? 1 : 0);
        for (Toggle* t : {hanSwitch_, hanDetailSwitch_}) {
            if (!t || t->isChecked() == on) continue;
            const QSignalBlocker block(t);
            t->setCheckedNoAnim(on);
        }
        updateRotationHint();
    }
#endif

    // Dòng mô tả vòng xoay ở trang Chung theo các bộ gõ đang bật
    void updateRotationHint() {
        if (!rotationHint_) return;
        QStringList vi, en;
        auto add = [&](const char* v, const char* e) { vi << QString::fromUtf8(v); en << QString::fromUtf8(e); };
        if (store::get(L"VietOff", 0) == 0) add("Việt", "Vietnamese");
        if (store::get(L"PaliOff", 0) == 0) add("Pāli", "Pāli");
#ifdef DK_HAN_UI
        if (store::get(L"HanBeta", 0) != 0) add("Hoa", "Chinese");
#endif
        add("Anh", "English");
        const QString arrow = QStringLiteral(" → ");
        setTr(rotationHint_, vi.join(arrow), en.join(arrow));
    }

    // Trang chi tiết: tên ngôn ngữ kèm nút quay lại cùng một dòng (không tốn thêm chiều cao)
    QVBoxLayout* makeDetailPage(const QString& title) {
        QVBoxLayout* v = makePage(langStack_, title);
        QLabel* t = qobject_cast<QLabel*>(v->itemAt(0)->widget());
        v->removeWidget(t);
        QHBoxLayout* h = new QHBoxLayout;
        h->setContentsMargins(0, 0, 0, 0);
        h->setSpacing(10);
        QPushButton* back = new QPushButton(QStringLiteral("‹"));
        back->setObjectName("back");
        back->setToolTip(QStringLiteral("Quay lại Ngôn ngữ & Bộ gõ"));
        connect(back, &QPushButton::clicked, this, [this] { openLanguage(LANG_LIST); });
        h->addWidget(back, 0, Qt::AlignVCenter);
        h->addWidget(t, 1);
        v->insertLayout(0, h);
        return v;
    }

    // --- Trang: Chung (khởi động, phím tắt, biểu tượng) ---
    void buildGeneralPage() {
        QVBoxLayout* v = makePage(stack_, QStringLiteral("Chung"));
        QVBoxLayout* body = makeCard(v);
#ifdef _WIN32
        // Bật DhammaKey khi mở máy = đặt làm bộ gõ mặc định của Windows, và đặt lại mỗi lần đăng nhập
        // (DkLogon). Tắt: trả lại bộ gõ mặc định cũ; DhammaKey vẫn còn trong danh sách để chọn bằng Win+Space.
        Toggle* defIme = new Toggle;
        defIme->setCheckedNoAnim(store::get(L"DefaultIme", 1) != 0);
        connect(defIme, &QAbstractButton::toggled, [](bool on) {
            store::set(L"DefaultIme", on ? 1 : 0);
            QString dll = QDir::toNativeSeparators(QCoreApplication::applicationDirPath() + "/DhammaKey.dll");
            if (!QFileInfo::exists(dll)) return;  // chạy thử từ thư mục build: chỉ lưu lựa chọn
            wchar_t sys[MAX_PATH];
            GetSystemDirectoryW(sys, MAX_PATH);
            QProcess p;
            p.setProgram(QString::fromWCharArray(sys) + "\\rundll32.exe");
            p.setNativeArguments(QStringLiteral("\"%1\",DkSetDefault %2").arg(dll).arg(on ? 1 : 0));
            p.startDetached();
        });
        addRow(body, QStringLiteral("Bật DhammaKey khi mở máy"),
               QStringLiteral("Đặt DhammaKey làm bộ gõ mặc định của Windows. Tắt: trở về bộ gõ cũ, "
                              "vẫn chọn DhammaKey được bằng Win+Space"),
               defIme, nullptr,
               QStringLiteral("Bật: mỗi lần mở máy Windows tự dùng DhammaKey.<br>Tắt: Windows dùng bộ gõ cũ; "
                              "khi cần, bấm <b>Win + Space</b> để chọn DhammaKey."));
#endif

        QWidget* rotationRow = addRow(body, QStringLiteral("Đổi kiểu gõ"),
               plat("Việt → Pāli → Hoa → Anh", "Việt → Pāli → Anh"),
               keycap(plat("Ctrl + Shift + Space", "⌃ ⇧ Cách")), nullptr,
               plat("Mỗi lần bấm sang kiểu kế tiếp. Chưa bật gõ tiếng Hoa thì bỏ qua Hoa. Bấm trái biểu tượng khay cũng xoay theo thứ tự này.",
                    "Mỗi lần bấm sang kiểu kế tiếp: tiếng Việt, Pāli, tiếng Anh."));
        rotationHint_ = rotationRow->findChild<QLabel*>(QStringLiteral("hint"));
        updateRotationHint();
        addRow(body, QStringLiteral("Bật / tắt nhanh"), QStringLiteral("Kiểu đang gõ ↔ tiếng Anh"),
               keycap(plat("Ctrl + `", "⌃ `")), nullptr,
               QStringLiteral("Chuyển sang tiếng Anh, bấm lần nữa thì trở về đúng kiểu vừa gõ."));
        addRow(body, QStringLiteral("Bật / tắt gõ Pāli"), QStringLiteral("Chế độ Pāli Velthuis"),
               keycap(plat("Ctrl + Shift + P", "⌃ ⇧ P")), nullptr,
               QStringLiteral("Vào hoặc ra chế độ Pāli. Bảng gõ ở mục <b>Pāli và Sanskrit</b>."));
#ifdef _WIN32
        addRow(body, QStringLiteral("Biểu tượng khay"),
               QStringLiteral("Bấm trái để đổi kiểu gõ, bấm phải mở menu"), nullptr, nullptr,
               QStringLiteral("Biểu tượng DhammaKey nằm ở góc phải thanh tác vụ, cạnh đồng hồ."));
#elif defined(__linux__) && !defined(DK_MACUI)
        addRow(body, QStringLiteral("Chọn kiểu gõ, mở cài đặt"),
               QStringLiteral("Bấm vào biểu tượng bàn phím trên thanh trạng thái, chọn DhammaKey"), nullptr);
#else
        addRow(body, QStringLiteral("Chọn kiểu gõ, mở cài đặt"),
               plat("Bấm chuột phải vào biểu tượng ở khay hệ thống", "Bấm vào biểu tượng DhammaKey trên thanh menu"), nullptr);
#endif
        buildConflictCard(v);
        v->addStretch(1);
    }

    // --- Trang: Tiếng Việt ---
    void buildVietPage() {
        QVBoxLayout* v = makeDetailPage(QStringLiteral("Tiếng Việt"));
        QVBoxLayout* body = makeCard(v);
        QComboBox* method = new QComboBox;
        method->addItem(QStringLiteral("Telex"), DK_METHOD_TELEX);
        method->addItem(QStringLiteral("VNI"), DK_METHOD_VNI);
        method->addItem(QStringLiteral("VIQR"), DK_METHOD_VIQR);
        method->setCurrentIndex(qMax(0, method->findData(store::get(L"LastVietMethod", DK_METHOD_TELEX))));
        connect(method, QOverload<int>::of(&QComboBox::currentIndexChanged), [method](int) {
            int m = method->currentData().toInt();
            store::set(L"LastVietMethod", m);
            int cur = store::get(L"Method", DK_METHOD_TELEX);
            if (dk_method_is_viet(cur)) store::set(L"Method", m);
        });
        QLabel* methodInfo = nullptr;
        addRow(body, QStringLiteral("Kiểu gõ"),
               QStringLiteral("Telex: aa → â, s → sắc · VNI: a6 → â, 1 → sắc · VIQR: a^ → â, ' → sắc"), method,
               nullptr, methodHelp(method->currentData().toInt()), &methodInfo);
        connect(method, QOverload<int>::of(&QComboBox::currentIndexChanged), [method, methodInfo](int) {
            if (!methodInfo) return;
            const int m = method->currentData().toInt();
            const QString a = QStringLiteral("<div style='white-space:normal'>"), b = QStringLiteral("</div>");
            methodInfo->setProperty("dkViTip", a + methodHelpVi(m) + b);
            methodInfo->setProperty("dkViTipEn", a + methodHelpEn(m) + b);
            methodInfo->setToolTip(a + methodHelp(m) + b);
        });
        addToggle(body, QStringLiteral("Bỏ dấu kiểu mới"),
                  QStringLiteral("Bật: hoà, thuỷ · Tắt: hòa, thủy"), L"ToneNewStyle", 0, false,
                  QStringLiteral("Chọn nơi đặt dấu ở vần oa, oe, uy.<br>Bật: <b>hoà</b>, <b>thuỷ</b> (kiểu mới). "
                                 "Tắt: <b>hòa</b>, <b>thủy</b> (kiểu cũ)."));
        addToggle(body, QStringLiteral("Kiểm tra chính tả"),
                  QStringLiteral("Từ không phải tiếng Việt thì giữ nguyên phím đã gõ (buddha, majjhima)"),
                  L"SpellCheck", 1, false,
                  QStringLiteral("Bật: gõ <b>buddha</b>, <b>majjhima</b>… không bị biến thành chữ Việt.<br>"
                                 "Tắt: bộ gõ luôn cố gắng thêm dấu tiếng Việt."));
        addToggle(body, QStringLiteral("Telex: w đứng riêng thành ư"),
                  QStringLiteral("Gõ w ở đầu từ ra ư; gõ ww ra w"), L"WToU", 1, false,
                  QStringLiteral("Chỉ cho Telex. Bật: <b>w</b> ở đầu từ ra <b>ư</b>; gõ <b>ww</b> để ra chữ w.<br>"
                                 "Tắt: w chỉ dùng để thêm dấu móc (uw → ư, ow → ơ)."));
        // Bảng mã (0.3.20) — thay công tắc "Unicode tổ hợp" cũ; registry Charset (DK_CHARSET_*),
        // vẫn ghi OutputCombining cho khớp khi đang chạy DLL cũ.
        QComboBox* cs = new QComboBox;
        const struct { const char* name; int id; } charsets[] = {
            {"Unicode dựng sẵn (mặc định)", DK_CHARSET_UNICODE},
            {"Unicode tổ hợp", DK_CHARSET_UNICODE_COMBINING},
            {"TCVN3 (ABC) · .VnTime", DK_CHARSET_TCVN3},
            {"VNI Windows · VNI-Times", DK_CHARSET_VNI},
            {"VPS", DK_CHARSET_VPS},
            {"VISCII", DK_CHARSET_VISCII},
            {"VIQR", DK_CHARSET_VIQR},
            {"Windows CP 1258", DK_CHARSET_CP1258},
            {"NCR thập phân · &#7879;", DK_CHARSET_NCR_DEC},
            {"NCR thập lục · &#x1EC7;", DK_CHARSET_NCR_HEX},
        };
        for (const auto& c : charsets) cs->addItem(QString::fromUtf8(c.name), c.id);
        int curCs = store::get(L"Charset", store::get(L"OutputCombining", 0) ? DK_CHARSET_UNICODE_COMBINING
                                                                          : DK_CHARSET_UNICODE);
        cs->setCurrentIndex(qMax(0, cs->findData(curCs)));
        connect(cs, QOverload<int>::of(&QComboBox::currentIndexChanged), [cs](int) {
            int id = cs->currentData().toInt();
            store::set(L"Charset", id);
            store::set(L"OutputCombining", id == DK_CHARSET_UNICODE_COMBINING ? 1 : 0);
        });
        addRow(body, QStringLiteral("Bảng mã"),
               QStringLiteral("Cho văn bản cũ phông .VnTime, VNI-Times… Chữ Pāli vẫn ra Unicode"), cs, nullptr,
               QStringLiteral("Bảng mã quyết định <b>mã</b> của chữ được gõ ra.<br>Dùng <b>Unicode dựng sẵn</b> "
                              "cho mọi việc thông thường. Các bảng mã cũ (TCVN3, VNI, VPS…) chỉ để soạn tài liệu "
                              "dùng phông cũ, và phải chọn đúng phông đó."));
        v->addStretch(1);
    }

#ifdef DK_HAN_UI
    // --- Trang: Tiếng Hoa (Beta) ---
    void buildHanPage() {
        QVBoxLayout* v = makeDetailPage(QStringLiteral("Tiếng Hoa (Beta)"));
        // Hai khoá HanBeta, HanTraditional mà bộ gõ đọc mỗi khi đổi cửa sổ
        QVBoxLayout* body = makeCard(v);
#ifdef __linux__
        addToggle(body, QStringLiteral("Gõ tiếng Hoa (Beta)"),
                  QStringLiteral("Pinyin → chữ Hán. Bật xong, bấm Ctrl + Shift + Space để chuyển sang Hoa"),
                  L"HanBeta", 0, false,
                  QStringLiteral("Tính năng thử nghiệm, có trên Windows, macOS và Linux. Bật rồi bấm <b>Ctrl + Shift + Space</b> để chuyển sang Hoa, hoặc chọn <b>Hán (Pinyin) · Beta</b> ở menu bộ gõ."));
#else
        addToggle(body, QStringLiteral("Gõ tiếng Hoa (Beta)"),
                  QStringLiteral("Pinyin → chữ Hán. Bật xong, bấm Ctrl + Shift + Space để chuyển sang Hoa"),
                  L"HanBeta", 0, false,
                  QStringLiteral("Tính năng thử nghiệm, có trên Windows, macOS và Linux. Bật rồi bấm <b>Ctrl + Shift + Space</b> hoặc bấm trái biểu tượng khay để chuyển sang Hoa; bấm phải cũng chọn được <b>Hán (Pinyin) · Beta</b>."));
#endif
        hanDetailSwitch_ = body->parentWidget()->findChild<Toggle*>();
        connect(hanDetailSwitch_, &QAbstractButton::toggled, this, [this](bool on) { setHanEnabled(on); });
        QComboBox* han = new QComboBox;
        han->addItem(QStringLiteral("Giản thể  汉字"), 0);
        han->addItem(QStringLiteral("Phồn thể  漢字"), 1);
        han->setCurrentIndex(store::get(L"HanTraditional", 0) ? 1 : 0);
        connect(han, QOverload<int>::of(&QComboBox::currentIndexChanged), [han](int) {
            store::set(L"HanTraditional", han->currentData().toInt());
        });
        addRow(body, QStringLiteral("Chữ Hán"), QStringLiteral("Chữ hiện trong bảng chọn khi gõ tiếng Hoa"), han, nullptr,
               QStringLiteral("<b>Giản thể</b> là chữ đơn giản hoá (汉字, mặc định); <b>Phồn thể</b> là chữ truyền thống (漢字), "
                              "theo chuẩn Phồn thể trung tính. Đổi ở đây có hiệu lực khi bạn quay lại gõ."));
        body = makeCard(v);
        addRow(body, QStringLiteral("Cách gõ"), QStringLiteral("Gõ pinyin không dấu thanh, chữ Hán hiện ngay dưới chỗ gõ"), nullptr, nullptr,
               QStringLiteral("Gõ cả từ hoặc từng âm tiết rồi chọn chữ. Chữ <b>ü</b> gõ là <b>v</b>; dấu <b>'</b> tách hai âm tiết dễ lẫn (xi'an)."));
        auto grid = [body](const QStringList& items) {
            QWidget* host = new QWidget;
            QGridLayout* g = new QGridLayout(host);
            g->setContentsMargins(0, 0, 0, 6);
            g->setHorizontalSpacing(5);
            g->setVerticalSpacing(5);
            for (int i = 0; i < items.size(); ++i) {
                QLabel* c = new QLabel(items[i]);
                c->setObjectName("chip");
                c->setAlignment(Qt::AlignCenter);
                g->addWidget(c, i / 3, i % 3);
            }
            body->addWidget(host);
        };
        grid({QStringLiteral("nihao  →  你好"), QStringLiteral("zhongwen  →  中文"), QStringLiteral("xiexie  →  谢谢"),
              QStringLiteral("xi'an  →  西安"), QStringLiteral("nv  →  女"), QStringLiteral("fofa  →  佛法")});
        QLabel* keys = new QLabel(QStringLiteral("Trong khi bảng chọn chữ đang mở"));
        keys->setObjectName("hint");
        body->addWidget(keys);
        body->addSpacing(4);
        grid({QStringLiteral("Dấu cách  →  chữ đầu"), QStringLiteral("1 – 9  →  chọn chữ"), QStringLiteral("- =  →  lật trang"),
              QStringLiteral("Enter  →  giữ La-tinh"), QStringLiteral("Esc  →  bỏ"), QStringLiteral("'  →  tách âm tiết")});
        addRow(body, QStringLiteral("Gõ tắt, dấu câu, phím Shift"), QStringLiteral("Gõ âm đầu là ra từ; nhấn Shift để đổi Trung / Anh"),
               nullptr, nullptr,
               QStringLiteral("<b>nh</b> ra 你好, <b>zg</b> ra 这个 hoặc 中国. Dấu câu tự đổi sang kiểu Trung (， 。 ？); sau chữ số thì . , : giữ nguyên. "
                              "Nhấn rồi nhả riêng phím <b>Shift</b> để tạm gõ tiếng Anh, nhấn lần nữa để quay lại."));
        grid({QStringLiteral("nh  →  你好"), QStringLiteral("zg  →  这个"), QStringLiteral(",  .  ?  →  ，。？")});
        v->addStretch(1);
    }
#endif

    // --- Trang 2: Pāli và Sanskrit ---
    void buildPaliPage() {
        QVBoxLayout* v = makeDetailPage(QStringLiteral("Pāli và Sanskrit"));
        QVBoxLayout* body = makeCard(v);
        QComboBox* mdot = new QComboBox;
        mdot->addItem(QStringLiteral("ṃ  chấm dưới (VRI)"), 0);
        mdot->addItem(QStringLiteral("ṁ  chấm trên (PTS)"), 1);
        mdot->setCurrentIndex(store::get(L"PaliMDotAbove", 0) ? 1 : 0);
        addRow(body, QStringLiteral("Chữ niggahīta"), QStringLiteral("Cách viết âm mũi niggahīta trong Pāli"), mdot,
               nullptr, QStringLiteral("Niggahīta viết <b>ṃ</b> (chấm dưới, bản VRI) hoặc <b>ṁ</b> (chấm trên, bản PTS). "
                                       "Chọn một kiểu cho thống nhất; đổi ở đây là đổi cả phím ") + plat("Alt", "Option") + QStringLiteral(" + m."));

        // Bảng phím AltGr: 10 chữ Pali + 4 chữ Sanskrit
        body = makeCard(v);
        addRow(body, plat("Gõ nhanh bằng Alt (trái hoặc phải) + phím", "Gõ nhanh bằng Option + phím"),
               QStringLiteral("Dùng được ngay khi đang gõ tiếng Việt, không cần đổi chế độ"), nullptr, nullptr,
               plat("Giữ phím <b>Alt</b> (bên trái hoặc bên phải) rồi bấm chữ trong bảng. Thêm <b>Shift</b> để ra chữ hoa "
                    "(Alt + Shift + a → Ā). Dùng được cả giữa từ: <b>nibb</b> + Alt + <b>a</b> + <b>na</b> → nibbāna.",
                    "Giữ phím <b>Option</b> (trái hoặc phải) rồi bấm chữ trong bảng. Thêm <b>Shift</b> để ra chữ hoa "
                    "(Option + Shift + a → Ā). Dùng được cả giữa từ: <b>nibb</b> + Option + <b>a</b> + <b>na</b> → nibbāna."));
        QWidget* gridHost = new QWidget;
        QGridLayout* g = new QGridLayout(gridHost);
        g->setContentsMargins(0, 0, 0, 6);
        g->setHorizontalSpacing(5);
        g->setVerticalSpacing(5);
        // Bảng đọc từ core/include/dhammakey_pali_keys.h (nơi duy nhất định nghĩa phím Alt phải)
        for (int i = 0; i < DK_PALI_ALT_COUNT; ++i) {
            QLabel* chip = new QLabel(QString(QChar(kDkPaliAltKeys[i].key)) + QStringLiteral("  →  ") +
                                      QString::fromUtf8(kDkPaliAltKeys[i].lower));
            chip->setObjectName(kDkPaliAltKeys[i].sanskrit ? "chipSk" : "chip");
            chip->setAlignment(Qt::AlignCenter);
            if (kDkPaliAltKeys[i].sanskrit) chip->setToolTip(QStringLiteral("Sanskrit"));
            if (kDkPaliAltKeys[i].key == 'm') mChip_ = chip;
            g->addWidget(chip, i / 7, i % 7);
        }
        body->addWidget(gridHost);
        auto updateM = [this](int above) {
            if (mChip_) mChip_->setText(above ? QStringLiteral("m  →  ṁ") : QStringLiteral("m  →  ṃ"));
        };
        updateM(mdot->currentData().toInt());
        connect(mdot, QOverload<int>::of(&QComboBox::currentIndexChanged), [mdot, updateM](int) {
            int above = mdot->currentData().toInt();
            store::set(L"PaliMDotAbove", above);
            updateM(above);
        });
        QLabel* note = new QLabel(QStringLiteral("Ô viền đứt (ṣ ś ṛ ḥ) dùng cho Sanskrit."));
        note->setObjectName("hint");
        body->addWidget(note);
        body->addSpacing(6);

        // Bảng Velthuis (Ctrl + Shift + P): đủ các tổ hợp; ô viền đứt = Sanskrit
        body = makeCard(v);
        addRow(body, plat("Bảng gõ Velthuis (Ctrl + Shift + P)", "Bảng gõ Velthuis (Control + Shift + P)"),
               QStringLiteral("Ô viền đứt dùng cho Sanskrit"), nullptr, nullptr,
               plat("Bấm <b>Ctrl + Shift + P</b>", "Bấm <b>Control + Shift + P</b>") +
                   QStringLiteral(" để vào/ra chế độ Pāli. Gõ chữ La-tinh thường; hai chữ ghép lại thành một chữ có dấu: "
                                  "<b>nibbaana</b> → nibbāna, <b>~naa.na</b> → ñāṇa. Chữ hoa: <b>Aa</b> → Ā, "
                                  "<b>.T</b> → Ṭ."));
        QWidget* vHost = new QWidget;
        QGridLayout* vg = new QGridLayout(vHost);
        vg->setContentsMargins(0, 0, 0, 6);
        vg->setHorizontalSpacing(5);
        vg->setVerticalSpacing(5);
        const char* vpairs[][2] = {{"aa", "ā"}, {"ii", "ī"}, {"uu", "ū"}, {".m", "ṃ"}, {".n", "ṇ"}, {"\"n", "ṅ"},
                                   {"~n", "ñ"}, {".t", "ṭ"}, {".d", "ḍ"}, {".l", "ḷ"}, {".s", "ṣ"}, {"\"s", "ś"},
                                   {".r", "ṛ"}, {".rr", "ṝ"}, {".ll", "ḹ"}, {".h", "ḥ"}};
        for (int i = 0; i < 16; ++i) {
            QLabel* chip = new QLabel(QString::fromUtf8(vpairs[i][0]) + QStringLiteral("  →  ") +
                                      QString::fromUtf8(vpairs[i][1]));
            chip->setObjectName(i >= 10 ? "chipSk" : "chip");
            chip->setAlignment(Qt::AlignCenter);
            if (i >= 10) chip->setToolTip(QStringLiteral("Sanskrit"));
            vg->addWidget(chip, i / 8, i % 8);
        }
        body->addWidget(vHost);
        v->addStretch(1);
    }

    // --- Trang 4: Bộ gõ khác ---
    // --- Trang: Tự tắt gõ dấu (0.3.32): bốn công tắc ứng với PasswordGuard, UrlGuard, ConsoleGuard, AsciiFieldGuard ---
    void buildGuardPage() {
        QVBoxLayout* v = makePage(stack_, QStringLiteral("Tự tắt gõ dấu"));
        QLabel* lead = new QLabel(QStringLiteral(
            "Ở những ô sau, phím nào ra chữ nấy: không thêm dấu tiếng Việt, không đổi chữ Pāli, không đổi bảng mã. "
            "Rời ô là gõ dấu lại như cũ."));
        lead->setObjectName("hint");
        lead->setWordWrap(true);
        v->addWidget(lead);
        QVBoxLayout* body = makeCard(v);
        addToggle(body, QStringLiteral("Ô mật khẩu"),
                  QStringLiteral("Không bao giờ làm sai mật khẩu. Nên để bật"), L"PasswordGuard", 1, false,
                  QStringLiteral("Áp dụng cho ô mật khẩu và ô mã PIN, ở trình duyệt (kể cả cửa sổ ẩn danh) lẫn ứng dụng. "
                                 "Tắt: gõ <b>Tieengs</b> vào ô mật khẩu sẽ ra <b>Tiếng</b> — dễ gõ sai mật khẩu."));
#ifndef DK_MACUI  // Mac: chưa có (cần quyền Trợ năng để biết ô đang gõ là thanh địa chỉ hay ô email)
        addToggle(body, QStringLiteral("Thanh địa chỉ web"),
                  QStringLiteral("Chrome, Edge, Firefox, Cốc Cốc… gõ địa chỉ web không bị thêm dấu"), L"UrlGuard", 1, false,
                  QStringLiteral("Địa chỉ web chỉ có chữ không dấu. Nếu bạn quen gõ <b>từ khoá tiếng Việt</b> ngay trên "
                                 "thanh địa chỉ để tìm kiếm, hãy <b>tắt</b> mục này để vẫn gõ được dấu ở đó."));
#endif
        addToggle(body, QStringLiteral("Cửa sổ dòng lệnh"),
                  plat("Command Prompt, PowerShell, Windows Terminal…", "Terminal, iTerm… gõ lệnh không bị biến chữ"), L"ConsoleGuard", 1, false,
                  QStringLiteral("Lệnh và đường dẫn không dùng dấu tiếng Việt, nên tự tắt để gõ lệnh không bị biến chữ."));
#ifndef DK_MACUI
        addToggle(body, QStringLiteral("Ô email và ô số"),
                  QStringLiteral("Ô nhập email, số, số điện thoại: gõ chữ không dấu"), L"AsciiFieldGuard", 1, false,
                  QStringLiteral("Chỉ áp dụng cho ô mà ứng dụng khai báo là ô email, số hoặc điện thoại. "
                                 "Tắt nếu bạn cần gõ dấu ở những ô đó."));
#endif
        QLabel* note = new QLabel(plat("Biểu tượng ở khay hệ thống hiện trạng thái tắt khi đang ở những ô này. "
                                       "Đổi ở đây có hiệu lực ngay khi bạn quay lại gõ.",
                                       "Ở những ô này gõ không dấu. Đổi ở đây có hiệu lực ngay khi bạn quay lại gõ. "
                                       "Thanh địa chỉ web và ô email trên Mac đang phát triển."));
        note->setObjectName("hint");
        note->setWordWrap(true);
        v->addWidget(note);
        v->addStretch(1);
    }

    // "Bộ gõ khác": một thẻ nhỏ cuối mục Chung, lời giải thích nằm trong ⓘ
    void buildConflictCard(QVBoxLayout* v) {
        v->addSpacing(8);
        QVBoxLayout* body = makeCard(v);
        conflictBtn_ = new QPushButton(QStringLiteral("Tắt"));
        conflictBtn_->setObjectName("accent");
        addRow(body, QString(), QString(), conflictBtn_, &conflictLabel_);
        connect(conflictBtn_, &QPushButton::clicked, this, &SettingsWindow::stopOtherIme);
#ifdef DK_MACUI
        // Mac: dò nguồn nhập tiếng Việt khác và chương trình gõ tiếng Việt chạy nền (MacConflict.mm)
        conflictLabel_->setWordWrap(true);
        // Bật lại những gì DhammaKey đã tắt
        restoreBtn_ = new QPushButton(QStringLiteral("Bật lại"));
        QVBoxLayout* rb = makeCard(v);
        restoreCard_ = rb->parentWidget();
        addRow(rb, QString(), QString(), restoreBtn_, &restoreLabel_);
        restoreLabel_->setWordWrap(true);
        connect(restoreBtn_, &QPushButton::clicked, this, &SettingsWindow::restoreOtherIme);
#else
        addToggle(body, QStringLiteral("Nhắc khi có bộ gõ khác đang chạy"),
                  QStringLiteral("Nhắc tối đa một lần mỗi ngày"), L"ConflictNoticeOff", 0, /*inverted=*/true,
                  plat(
            "UniKey, EVKey, GoTiengViet, OpenKey, Vietkey… chạy cùng lúc với DhammaKey sẽ làm chữ bị "
            "biến hai lần (gõ sai dấu). Khi tắt, chương trình đó không bị xóa; muốn dùng lại thì mở "
            "Task Manager → Startup → Enable.",
            "Bộ gõ tiếng Việt có sẵn của macOS (Telex, Simple Telex, VNI, VIQR) nằm chung danh sách nguồn nhập, "
            "dễ chọn nhầm. Chương trình OpenKey, EVKey, GoTiengViet… chạy cùng lúc với DhammaKey sẽ làm chữ bị "
            "biến hai lần (gõ sai dấu). Tắt ở đây không xoá gì: bộ gõ của macOS thêm lại được ở Cài đặt hệ thống "
            "→ Bàn phím → Nguồn nhập; chương trình khác mở lại được từ thư mục Ứng dụng."));
#endif
        // Dò bộ gõ khác mỗi 3 giây (Windows: liệt kê tiến trình; macOS: nguồn nhập + ứng dụng chạy).
        // Chỉ dò khi cửa sổ đang hiện và đang mở đúng trang này (syncConflictTimer); đóng hoặc chuyển trang thì dừng.
        refreshConflict();
        conflictTimer_ = new QTimer(this);
        conflictTimer_->setInterval(3000);
        connect(conflictTimer_, &QTimer::timeout, this, &SettingsWindow::refreshConflict);
        connect(stack_, &QStackedWidget::currentChanged, this, [this](int) { syncConflictTimer(); });
    }

    void showEvent(QShowEvent* e) override {
        QWidget::showEvent(e);
        syncConflictTimer();
    }
    void hideEvent(QHideEvent* e) override {
        QWidget::hideEvent(e);
        syncConflictTimer();
    }
    // Bật/tắt timer dò xung đột theo việc cửa sổ có hiện và trang Xung đột có đang mở không
    void syncConflictTimer() {
        if (!conflictTimer_ || !conflictLabel_ || !stack_) return;
        QWidget* page = conflictLabel_;
        while (page && page->parentWidget() != stack_) page = page->parentWidget();
        const bool on = isVisible() && page && stack_->currentWidget() == page;
        if (on && !conflictTimer_->isActive()) {
            refreshConflict();
            conflictTimer_->start();
        } else if (!on) {
            conflictTimer_->stop();
        }
    }

    // --- Trang 5: Giao diện ---
    void buildSkinPage() {
        QVBoxLayout* v = makePage(stack_, QStringLiteral("Giao diện"));
        // Ngôn ngữ giao diện (bước 1, 0.4.0): tên các mục bên trái đổi ngay (retranslateNav);
        // nội dung từng trang vẫn tiếng Việt, chờ bước 2 dịch hết
        {
            QVBoxLayout* lb = makeCard(v);
            QComboBox* lang = new QComboBox;
            lang->addItem(QStringLiteral("Tiếng Việt"), 0);
            lang->addItem(QStringLiteral("English"), 1);
            lang->addItem(QStringLiteral("中文"), 2);
            lang->addItem(QStringLiteral("繁體中文 · Beta"), 7);
            lang->addItem(QStringLiteral("日本語 · Beta"), 6);
            lang->addItem(QStringLiteral("한국어 · Beta"), 5);
            lang->addItem(QStringLiteral("ไทย · Beta"), 4);
            lang->addItem(QStringLiteral("မြန်မာ · Beta"), 3);
            lang->setProperty("dkNoTr", true);
            lang->setCurrentIndex(lang->findData(::uiLang()));
            connect(lang, QOverload<int>::of(&QComboBox::currentIndexChanged), [this, lang](int) {
                store::set(L"UiLang", lang->currentData().toInt());
                applySkin(currentSkin());   // đổi phông theo chữ viết
                retranslateNav();
            });
            addRow(lb, QStringLiteral("Language"),
                   QStringLiteral("Chọn ngôn ngữ cho cửa sổ này. Tên các mục và nội dung các trang đổi ngay"),
                   lang);
        }
        QVBoxLayout* body = makeCard(v);
        addRow(body, QStringLiteral("Giao diện cửa sổ cài đặt"),
               QStringLiteral("Theo hệ thống: sáng tối theo máy · Sáng: nhẹ nhàng · Tối: dịu mắt ban đêm"), nullptr);
        QWidget* tiles = new QWidget;
        QHBoxLayout* th = new QHBoxLayout(tiles);
        th->setContentsMargins(0, 4, 0, 14);
        th->setSpacing(14);
        QButtonGroup* group = new QButtonGroup(this);
        group->setExclusive(true);
        int cur = currentSkin();
        for (int i : {int(SKIN_SYSTEM), int(SKIN_LIGHT), int(SKIN_DARK)}) {
            SkinTile* tile = new SkinTile(i);
            tile->setChecked(i == cur);
            group->addButton(tile, i);
            th->addWidget(tile);
        }
        th->addStretch(1);
        body->addWidget(tiles);
        connect(group, &QButtonGroup::idClicked, [this](int id) {
            store::set(L"Skin", id);
            applySkin(id);
        });

        // Biểu tượng bộ gõ nay luôn là bánh xe Pháp (26/11/2026); đổi E/V/P thì hiện popup ngắn.
        // HudPos: 0 = cạnh bánh xe (thanh menu macOS / khay hệ thống Windows, mặc định), 1 = gần chỗ đang gõ.
#if defined(_WIN32) || defined(DK_MACUI)   // bản Linux không có khung báo
        body = makeCard(v);
#ifdef DK_MACUI
        const int hudDefault = 1;
#else
        const int hudDefault = 0;
#endif
        Toggle* hudOn = addToggle(body, QStringLiteral("Hiện khung báo khi đổi kiểu gõ"),
                                  plat("Khi tắt, biểu tượng ở khay hệ thống vẫn đổi theo kiểu gõ",
                                       "Biểu tượng trên thanh menu không đổi, khung báo cho biết đang gõ kiểu nào"),
                                  L"HudShow", hudDefault);
        QComboBox* hud = new QComboBox;
        hud->addItem(plat("Cạnh bánh xe ở khay hệ thống", "Dưới bánh xe trên thanh menu"), 0);
        hud->addItem(QStringLiteral("Gần chỗ đang gõ"), 1);
        hud->setCurrentIndex(store::get(L"HudPos", 0) == 1 ? 1 : 0);
        connect(hud, QOverload<int>::of(&QComboBox::currentIndexChanged), [hud](int) {
            store::set(L"HudPos", hud->currentData().toInt());
        });
        addRow(body, QStringLiteral("Chỗ hiện thông báo đổi kiểu gõ"),
               plat("Mỗi lần đổi giữa tiếng Việt (V), Pāli (P), tiếng Hoa (中) và tiếng Anh (E), một ô nhỏ hiện lên vài giây rồi tự tắt",
                    "Mỗi lần đổi giữa tiếng Việt (V), Pāli (P) và tiếng Anh (E), một ô nhỏ hiện lên vài giây rồi tự tắt"),
               hud);
        hud->setEnabled(hudOn->isChecked());
        connect(hudOn, &QAbstractButton::toggled, hud, &QWidget::setEnabled);
#endif
        v->addStretch(1);
    }

    // --- Trang 6: Cập nhật ---
    void buildUpdatePage() {
        QVBoxLayout* v = makePage(stack_, QStringLiteral("Cập nhật"));
        QVBoxLayout* body = makeCard(v);
        updateBtn_ = new QPushButton(QStringLiteral("Kiểm tra cập nhật"));
        updateBtn_->setObjectName("accent");
        addRow(body, QStringLiteral("Đang dùng DhammaKey %1").arg(QStringLiteral(DK_UPDATE_CURRENT)), QString(),
               updateBtn_, &updateTitle_);
        connect(updateBtn_, &QPushButton::clicked, this, [this] {
            if (pending_.ok && newerThan(pending_.version, QStringLiteral(DK_UPDATE_CURRENT))) downloadAndInstall();
            else checkUpdate();
        });
        updateStatus_ = new QLabel;
        updateStatus_->setObjectName("hint");
        updateStatus_->setWordWrap(true);
        updateStatus_->hide();
        body->addWidget(updateStatus_);
        updateProgress_ = new QProgressBar;
        updateProgress_->setTextVisible(false);
        updateProgress_->hide();
        body->addWidget(updateProgress_);
        body->addSpacing(8);
        addToggle(body, QStringLiteral("Tự kiểm tra cập nhật mỗi tuần"),
                  QStringLiteral("Khi có bản mới, DhammaKey hỏi trước khi tải về"), L"AutoUpdateCheck", 1);
#ifdef DK_PATCH_ENABLE
        addToggle(body, QStringLiteral("Tự cập nhật"),
                  QStringLiteral("Tải và đặt bản vá nhỏ ở nền, không hỏi; có hiệu lực khi mở lại ứng dụng"), L"AutoPatchUpdate", 1);
#endif

        // Lối mở cửa sổ "Về DhammaKey" (chạy riêng bằng --about như mục ở menu bộ gõ)
        QPushButton* about = new QPushButton(QStringLiteral("Mở"));
        connect(about, &QPushButton::clicked, this,
                [] { QProcess::startDetached(QCoreApplication::applicationFilePath(), {QStringLiteral("--about")}); });
        addRow(body, QStringLiteral("Về DhammaKey"), QString(), about);

        // Có gì mới: nhật ký từng phiên bản (settings/whatsnew.md, nhúng trong tài nguyên), cuộn trong thẻ
        v->addSpacing(18);
        QLabel* newsHead = new QLabel(QStringLiteral("Có gì mới"));
        newsHead->setObjectName("sectionTitle");
        v->addWidget(newsHead);
        v->addSpacing(8);
        QVBoxLayout* news = makeCard(v);
        news->setContentsMargins(18, 10, 10, 10);
        QTextBrowser* log = new QTextBrowser;
        log->setObjectName("whatsNew");
        log->setOpenExternalLinks(true);
        log->setFrameShape(QFrame::NoFrame);
        log->setMinimumHeight(160);
        loadWhatsNew(log);
        news->addWidget(log);
        v->setStretchFactor(news->parentWidget(), 1);
    }

    void setUpdateStatus(const QString& vi, const QString& en = QString(), const QString& arg = QString()) {
        setTr(updateStatus_, vi, en.isNull() ? vi : en, arg);
        updateStatus_->setVisible(!vi.isEmpty());
    }

    void checkUpdate() {
        updateBtn_->setEnabled(false);
        setUpdateStatus(QStringLiteral("Đang kiểm tra…"), QStringLiteral("Checking…"));
        QPointer<SettingsWindow> self(this);
        std::thread([self] {
            UpdateInfo u = fetchUpdateInfo();
            QMetaObject::invokeMethod(qApp, [self, u] {
                if (!self) return;
                self->updateBtn_->setEnabled(true);
                if (!u.ok) {
                    // Máy chủ chưa có thông tin bản mới thì chỉ báo tin, không coi là lỗi (0.3.19)
                    if (u.notice) self->setUpdateStatus(u.error);
                    else self->setUpdateStatus(QStringLiteral("Không kiểm tra được: %1"),
                                               QStringLiteral("Could not check: %1"), u.error);
                    return;
                }
                self->pending_ = u;
                if (newerThan(u.version, QStringLiteral(DK_UPDATE_CURRENT))) {
                    setTr(self->updateTitle_, QStringLiteral("Có bản mới: DhammaKey %1"),
                          QStringLiteral("New version: DhammaKey %1"), u.version);
                    if (u.notes.isEmpty()) self->setUpdateStatus(QString());
                    else self->setUpdateStatus(QStringLiteral("Thay đổi: %1"),
                                               QStringLiteral("Changes: %1"), u.notes);
                    setTr(self->updateBtn_, QStringLiteral("Tải và cài"), QStringLiteral("Download and install"));
                    if (self->autoInstall_) { self->autoInstall_ = false; self->downloadAndInstall(); }
                } else {
                    self->setUpdateStatus(QStringLiteral("Đây là bản mới nhất."),
                                          QStringLiteral("This is the latest version."));
                }
            }, Qt::QueuedConnection);
        }).detach();
    }

    void downloadAndInstall() {
        updateBtn_->setEnabled(false);
        updateProgress_->setRange(0, 0);
        updateProgress_->show();
        setUpdateStatus(QStringLiteral("Đang tải DhammaKey %1…"),
                        QStringLiteral("Downloading DhammaKey %1…"), pending_.version);
        QPointer<SettingsWindow> self(this);
        UpdateInfo u = pending_;
        std::thread([self, u] {
            net::Response r = net::get(u.url, [self](qint64 done, qint64 total) {
                QMetaObject::invokeMethod(qApp, [self, done, total] {
                    if (!self) return;
                    if (total > 0) { self->updateProgress_->setRange(0, 1000); self->updateProgress_->setValue(int(done * 1000 / total)); }
                }, Qt::QueuedConnection);
                return true;
            });
            QString error = r.error, file;
            if (error.isEmpty() &&
                QCryptographicHash::hash(r.body, QCryptographicHash::Sha256).toHex() != u.sha256.toLatin1())
                error = lang(QStringLiteral("Tệp tải về bị hỏng hoặc không đúng (sai mã kiểm tra). Hãy thử lại."),
                             QStringLiteral("The downloaded file is damaged or wrong (checksum mismatch). Please try again."));
            if (error.isEmpty()) {
                file = QDir::temp().filePath(updatePkgName(u.version));
                QSaveFile f(file);
                if (!f.open(QIODevice::WriteOnly) || f.write(r.body) != r.body.size() || !f.commit())
                    error = lang(QStringLiteral("Không lưu được tệp cài đặt."),
                                 QStringLiteral("Could not save the installer file."));
            }
            QMetaObject::invokeMethod(qApp, [self, error, file] {
                if (!self) return;
                self->updateProgress_->hide();
                self->updateBtn_->setEnabled(true);
                if (!error.isEmpty()) { self->setUpdateStatus(error); return; }
                self->setUpdateStatus(QStringLiteral("Đã tải xong. Đang mở bộ cài…"),
                                      QStringLiteral("Downloaded. Opening the installer…"));
                // Bộ cài tự gỡ bản cũ (MajorUpgrade); đóng cửa sổ này để không giữ tệp
#if defined(__linux__) && !defined(DK_MACUI)
                // Linux: giải nén gói rồi chạy install.sh --update (cài lại vào thư mục của người dùng, không cần quyền quản trị)
                {
                    const QString dir = QDir::temp().filePath(QStringLiteral("dhammakey-update"));
                    QDir(dir).removeRecursively(); QDir().mkpath(dir);
                    QProcess::execute(QStringLiteral("tar"), {QStringLiteral("-xzf"), file, QStringLiteral("-C"), dir});
                    QProcess::startDetached(QStringLiteral("bash"), {dir + QStringLiteral("/DhammaKey/install.sh"), QStringLiteral("--update")});
                }
#else
                QDesktopServices::openUrl(QUrl::fromLocalFile(file));
#endif
                QTimer::singleShot(800, qApp, &QApplication::quit);
            }, Qt::QueuedConnection);
        }).detach();
    }

    // --- Trang 7: Góp ý ---
    void buildFeedbackPage() {
        QVBoxLayout* v = makePage(stack_, QStringLiteral("Góp ý"));
        QVBoxLayout* body = makeCard(v);
        fbKind_ = new QComboBox;
        fbKind_->addItems({QStringLiteral("Góp ý"), QStringLiteral("Báo lỗi"), QStringLiteral("Đề nghị tính năng")});
        addRow(body, QStringLiteral("Loại"), QString(), fbKind_);
        addSeparator(body);
        body->addSpacing(10);
        fbText_ = new QPlainTextEdit;
        fbText_->setPlaceholderText(QStringLiteral("Xin ghi góp ý, lỗi gặp phải (gõ chữ gì, ở phần mềm nào, ra kết quả gì)…"));
        fbText_->setMinimumHeight(120);
        body->addWidget(fbText_);
        body->addSpacing(8);
        fbContact_ = new QLineEdit;
        fbContact_->setPlaceholderText(QStringLiteral("Email hoặc cách liên hệ (không bắt buộc)"));
        body->addWidget(fbContact_);
        body->addSpacing(4);
        fbSystem_ = addToggle(body, plat("Gửi kèm phiên bản DhammaKey và Windows", "Gửi kèm phiên bản DhammaKey và macOS"),
                              QStringLiteral("Giúp tìm lỗi nhanh hơn. Không gửi thông tin cá nhân nào khác"),
                              L"FeedbackSendSystem", 1);
        QWidget* actions = new QWidget;
        QHBoxLayout* ah = new QHBoxLayout(actions);
        ah->setContentsMargins(0, 6, 0, 12);
        fbStatus_ = new QLabel;
        fbStatus_->setObjectName("hint");
        fbStatus_->setWordWrap(true);
        ah->addWidget(fbStatus_, 1);
        fbSend_ = new QPushButton(QStringLiteral("Gửi góp ý"));
        fbSend_->setObjectName("accent");
        ah->addWidget(fbSend_);
        body->addWidget(actions);
        connect(fbSend_, &QPushButton::clicked, this, &SettingsWindow::sendFeedback);
        v->addStretch(1);
    }

    void sendFeedback() {
        QString text = fbText_->toPlainText().trimmed();
        if (text.isEmpty()) {
            setTr(fbStatus_, QStringLiteral("Xin ghi nội dung góp ý."), QStringLiteral("Please write your feedback."));
            return;
        }
        if (QStringLiteral(DK_FEEDBACK_FORM_ID) == QStringLiteral("FORM_ID")) {
            setTr(fbStatus_, QStringLiteral("Mục góp ý chưa được thiết lập (thiếu mã Google Form)."),
                  QStringLiteral("Feedback is not set up yet (Google Form ID missing)."));
            return;
        }
        auto enc = [](const QString& s) { return QUrl::toPercentEncoding(s); };
        QByteArray data;
        data += DK_FEEDBACK_ENTRY_KIND "=" + enc(fbKind_->currentText());
        data += "&" DK_FEEDBACK_ENTRY_TEXT "=" + enc(text);
        data += "&" DK_FEEDBACK_ENTRY_CONTACT "=" + enc(fbContact_->text().trimmed());
        if (fbSystem_->isChecked())
            data += "&" DK_FEEDBACK_ENTRY_SYSTEM "=" +
                    enc(QStringLiteral("DhammaKey %1 · %2 (%3) · %4")
                            .arg(QStringLiteral(DK_UPDATE_CURRENT), QSysInfo::prettyProductName(),
                                 QSysInfo::kernelVersion(),
                                 dkWinOnArm64() ? QStringLiteral("arm64 (x64 giả lập)")
                                                : QSysInfo::currentCpuArchitecture()));
        QString url = QStringLiteral("https://docs.google.com/forms/d/e/%1/formResponse").arg(DK_FEEDBACK_FORM_ID);
        fbSend_->setEnabled(false);
        setTr(fbStatus_, QStringLiteral("Đang gửi…"), QStringLiteral("Sending…"));
        QPointer<SettingsWindow> self(this);
        std::thread([self, url, data] {
            net::Response r = net::postForm(url, data);
            QMetaObject::invokeMethod(qApp, [self, r] {
                if (!self) return;
                self->fbSend_->setEnabled(true);
                if (r.ok()) {
                    self->fbText_->clear();
                    setTr(self->fbStatus_, QStringLiteral("Đã gửi. Xin cảm ơn!"), QStringLiteral("Sent. Thank you!"));
                } else {
                    setTr(self->fbStatus_, QStringLiteral("Chưa gửi được: %1"),
                          QStringLiteral("Could not send: %1"), r.error);
                }
            }, Qt::QueuedConnection);
        }).detach();
    }

private slots:
    void refreshConflict() {
#ifdef _WIN32
        if (!conflictLabel_) return;
        std::wstring name = conflict::FindRunning();
        if (name.empty()) {
            setTr(conflictLabel_, QStringLiteral("Không có bộ gõ tiếng Việt nào khác đang chạy."),
                  QStringLiteral("No other Vietnamese input method is running."));
            conflictLabel_->setObjectName("");
            conflictBtn_->hide();
        } else {
            other_ = QString::fromStdWString(name);
            setTr(conflictLabel_, QStringLiteral("%1 đang chạy, có thể làm gõ sai dấu."),
                  QStringLiteral("%1 is running and may cause wrong marks."), other_);
            conflictLabel_->setObjectName("warn");
            setTr(conflictBtn_, QStringLiteral("Tắt %1"), QStringLiteral("Turn off %1"), other_);
            conflictBtn_->show();
        }
        conflictLabel_->style()->unpolish(conflictLabel_);
        conflictLabel_->style()->polish(conflictLabel_);
#elif defined(__linux__) && !defined(DK_MACUI)
        if (!conflictLabel_) return;
        setTr(conflictLabel_, QStringLiteral("Trên Linux, DhammaKey chạy qua IBus; chọn DhammaKey ở cài đặt bàn phím (nguồn nhập). Không có chương trình nào cần tắt."),
              QStringLiteral("On Linux DhammaKey runs through IBus; choose DhammaKey in your keyboard (input source) settings. There is nothing to turn off."));
        conflictLabel_->setWordWrap(true);
        if (conflictBtn_) conflictBtn_->hide();
#elif defined(DK_MACUI)
        if (!conflictLabel_) return;
        QStringList src, apps;
        for (const auto& it : macconflict::Find())
            (it.app ? apps : src) << QString::fromStdString(it.name);
        if (src.isEmpty() && apps.isEmpty()) {
            setTr(conflictLabel_, QStringLiteral("Không có bộ gõ tiếng Việt nào khác."),
                  QStringLiteral("No other Vietnamese input method."));
            conflictLabel_->setObjectName("");
            conflictBtn_->hide();
        } else {
            QStringList vi, en, parts;
            if (!apps.isEmpty()) {
                const QString list = apps.join(QStringLiteral(", "));
                vi << QStringLiteral("%1 đang chạy, có thể làm gõ sai dấu.").arg(list);
                en << QStringLiteral("%1 is running and may cause wrong marks.").arg(list);
                parts << QStringLiteral("%1 is running and may cause wrong marks.") << list;
            }
            if (!src.isEmpty()) {
                const QString list = src.join(QStringLiteral(", "));
                vi << QStringLiteral("Bộ gõ của macOS đang có trong danh sách nguồn nhập: %1.").arg(list);
                en << QStringLiteral("macOS input methods in the input source list: %1.").arg(list);
                parts << QStringLiteral("macOS input methods in the input source list: %1.") << list;
            }
            setTr(conflictLabel_, vi.join(QLatin1Char(' ')), en.join(QLatin1Char(' ')));
            // Câu ghép không tra được nguyên câu: nhớ từng câu khoá để dịch riêng
            conflictLabel_->setProperty("dkViParts", parts);
            if (uiLang() >= 2) conflictLabel_->setText(translateParts(parts));
            conflictLabel_->setObjectName("warn");
            setTr(conflictBtn_, QStringLiteral("Tắt"), QStringLiteral("Turn off"));
            conflictBtn_->show();
        }
        other_ = (apps + src).join(QStringLiteral(", "));
        QStringList off;
        for (const auto& n : macconflict::TurnedOff()) off << QString::fromStdString(n);
        const bool showRestore = !off.isEmpty();
        restoreCard_->setVisible(showRestore);
        if (showRestore) {
            setTr(restoreLabel_, QStringLiteral("DhammaKey đã tắt: %1."),
                  QStringLiteral("Turned off by DhammaKey: %1."), off.join(QStringLiteral(", ")));
            setTr(restoreBtn_, QStringLiteral("Bật lại"), QStringLiteral("Turn back on"));
        }
        conflictLabel_->style()->unpolish(conflictLabel_);
        conflictLabel_->style()->polish(conflictLabel_);
#endif
    }

    void stopOtherIme() {
#ifdef _WIN32
        auto ans = QMessageBox::question(
            this, QStringLiteral("DhammaKey"),
            lang(QStringLiteral("Tắt %1 và không cho nó tự chạy khi mở máy?\n\n"
                                "%1 không bị xóa. Muốn dùng lại: Task Manager → Startup → %1 → Enable."),
                 QStringLiteral("Turn off %1 and stop it from starting with Windows?\n\n"
                                "%1 is not deleted. To use it again: Task Manager → Startup → %1 → Enable.")).arg(other_));
        if (ans != QMessageBox::Yes) return;
        conflict::Result r = conflict::DisableAndStop();
        if (r.failed || r.stopFailed)
            QMessageBox::warning(this, QStringLiteral("DhammaKey"),
                                 lang(QStringLiteral("Chưa tắt được hết %1 (cần quyền quản trị).\n\n"
                                                     "Hãy mở Task Manager → Startup → %1 → Disable, rồi thoát %1 "
                                                     "ở khay hệ thống."),
                                      QStringLiteral("Could not fully turn off %1 (administrator rights needed).\n\n"
                                                     "Open Task Manager → Startup → %1 → Disable, then quit %1 "
                                                     "from the system tray.")).arg(other_));
        refreshConflict();
#elif defined(DK_MACUI)
        auto ans = QMessageBox::question(
            this, QStringLiteral("DhammaKey"),
            lang(QStringLiteral("Tắt %1?\n\nBộ gõ của macOS được bỏ khỏi danh sách nguồn nhập; chương trình khác được "
                                "thoát. Không xoá gì."),
                 QStringLiteral("Turn off %1?\n\nmacOS input methods are removed from the input source list; other "
                                "programs are quit. Nothing is deleted.")).arg(other_));
        if (ans != QMessageBox::Yes) return;
        macconflict::Result r = macconflict::DisableAll();
        if (!r.failed.empty()) {
            QStringList f;
            for (const auto& s : r.failed) f << QString::fromStdString(s);
            QMessageBox::warning(this, QStringLiteral("DhammaKey"),
                                 lang(QStringLiteral("Chưa tắt được: %1.\n\nHãy bỏ ở Cài đặt hệ thống → Bàn phím → Nguồn nhập, "
                                                     "hoặc thoát chương trình đó."),
                                      QStringLiteral("Could not turn off: %1.\n\nRemove it in System Settings → Keyboard → "
                                                     "Input Sources, or quit that program.")).arg(f.join(QStringLiteral(", "))));
        }
        if (r.quitApps) {
            auto again = QMessageBox::question(
                this, QStringLiteral("DhammaKey"),
                lang(QStringLiteral("Đã thoát chương trình gõ tiếng Việt khác. Nó có thể tự chạy lại khi mở máy.\n\n"
                                    "Mở Mục đăng nhập trong Cài đặt hệ thống để tắt nó?"),
                     QStringLiteral("The other Vietnamese typing program was quit. It may start again with the Mac.\n\n"
                                    "Open Login Items in System Settings to turn it off?")));
            if (again == QMessageBox::Yes) macconflict::OpenLoginItems();
        }
        refreshConflict();
#endif
    }

    void restoreOtherIme() {
#ifdef DK_MACUI
        const auto failed = macconflict::RestoreAll();
        if (!failed.empty())
            QMessageBox::warning(this, QStringLiteral("DhammaKey"),
                                 lang(QStringLiteral("Chưa bật lại được hết. Hãy thêm ở Cài đặt hệ thống → Bàn phím → Nguồn nhập."),
                                      QStringLiteral("Could not turn everything back on. Add it in System Settings → Keyboard → Input Sources.")));
        refreshConflict();
#endif
    }

protected:
    // Bấm vào chỗ trống rồi kéo để di chuyển Bảng điều khiển. Nút, công tắc, ô chọn tự nhận cú bấm nên không tới đây.
    void mousePressEvent(QMouseEvent* e) override {
        if (e->button() == Qt::LeftButton) startDrag();
        QWidget::mousePressEvent(e);
    }
    bool eventFilter(QObject* o, QEvent* e) override {
        // Cột trái là QListWidget, tự nuốt cú bấm: chỉ kéo khi bấm vào chỗ không có mục
        if (nav_ && o == nav_->viewport() && e->type() == QEvent::MouseButtonPress) {
            QMouseEvent* m = static_cast<QMouseEvent*>(e);
            if (m->button() == Qt::LeftButton && !nav_->itemAt(m->pos())) { startDrag(); return true; }
        }
        return QWidget::eventFilter(o, e);
    }
    void startDrag() {
        if (windowHandle()) windowHandle()->startSystemMove();
    }
#ifdef _WIN32
    // Bỏ thanh tiêu đề của Windows nhưng giữ khung: Qt coi là cửa sổ không viền (FramelessWindowHint),
    // rồi trả lại các kiểu WS_THICKFRAME/WS_CAPTION để vẫn kéo giãn, Snap, thu nhỏ/phóng to có hiệu ứng.
    void setupCustomFrame() {
        setWindowFlags((windowFlags() | Qt::FramelessWindowHint | Qt::WindowSystemMenuHint |
                        Qt::WindowMinimizeButtonHint) & ~Qt::WindowMaximizeButtonHint);
        HWND hwnd = (HWND)winId();
        LONG style = GetWindowLongW(hwnd, GWL_STYLE);
        // Không có WS_MAXIMIZEBOX: nhấp đúp thanh tiêu đề, kéo lên mép màn hình, Win+↑ đều không phóng to.
        // Giữ WS_THICKFRAME chỉ để Windows vẽ bóng đổ; mép không kéo giãn được (xem WM_NCHITTEST).
        SetWindowLongW(hwnd, GWL_STYLE, (style | WS_THICKFRAME | WS_CAPTION | WS_SYSMENU | WS_MINIMIZEBOX) &
                                            ~WS_MAXIMIZEBOX);
        updateShadow();
        SetWindowPos(hwnd, nullptr, 0, 0, 0, 0,
                     SWP_FRAMECHANGED | SWP_NOMOVE | SWP_NOSIZE | SWP_NOZORDER | SWP_NOACTIVATE);
    }
    static bool dwmOn() {
        BOOL on = FALSE;
        return SUCCEEDED(DwmIsCompositionEnabled(&on)) && on;
    }
    void updateShadow() {
        // Kéo khung DWM vào 1 px để Windows vẫn vẽ bóng đổ và viền (Win7 Aero trở lên)
        if (!dwmOn()) return;
        MARGINS m = {1, 1, 1, 1};
        DwmExtendFrameIntoClientArea((HWND)winId(), &m);
    }
    // Bề dày khung (px thật) — khi phóng to, Windows đẩy khung ra ngoài màn hình đúng bằng chừng này
    static int frameThickness() {
        return GetSystemMetrics(SM_CXSIZEFRAME) + GetSystemMetrics(SM_CXPADDEDBORDER);
    }
    void syncMaximized() {
        // Phóng to: chừa lề bằng bề dày khung để nội dung không bị cắt mất ở mép màn hình
        int m = isMaximized() ? qRound(frameThickness() / devicePixelRatioF()) : 0;
        layout()->setContentsMargins(m, m, m, m);
        if (titleBar_) titleBar_->syncState();
    }
    void changeEvent(QEvent* e) override {
        if (e->type() == QEvent::WindowStateChange) syncMaximized();
        if (e->type() == QEvent::ActivationChange && titleBar_) titleBar_->syncState();
        QWidget::changeEvent(e);
    }
    bool nativeEvent(const QByteArray& type, void* message, long* result) override {
        MSG* msg = static_cast<MSG*>(message);
        switch (msg->message) {
        case WM_NCCALCSIZE:
            if (msg->wParam) {  // cả cửa sổ là vùng của mình, không còn thanh tiêu đề Windows
                *result = 0;
                return true;
            }
            break;
        case WM_NCACTIVATE:
            // Máy tắt hiệu ứng Aero (Win7 Basic/Classic): chặn Windows vẽ đè thanh tiêu đề cũ lên cửa sổ
            if (!dwmOn()) {
                *result = DefWindowProcW(msg->hwnd, msg->message, msg->wParam, -1);
                return true;
            }
            break;
        case WM_DWMCOMPOSITIONCHANGED:
            updateShadow();
            break;
        case WM_NCHITTEST: {
            RECT wr;
            GetWindowRect(msg->hwnd, &wr);
            const int x = GET_X_LPARAM(msg->lParam) - wr.left, y = GET_Y_LPARAM(msg->lParam) - wr.top;
            // Thanh tiêu đề (trừ hai nút): kéo để dời cửa sổ, chuột phải ra menu hệ thống. Mép cửa sổ là HTCLIENT nên không kéo giãn được.
            if (titleBar_) {
                const qreal dpr = devicePixelRatioF();
                QPoint pt = titleBar_->mapFrom(this, QPoint(qRound(x / dpr), qRound(y / dpr)));
                if (titleBar_->rect().contains(pt) && !titleBar_->childAt(pt)) {
                    *result = HTCAPTION;
                    return true;
                }
            }
            *result = HTCLIENT;
            return true;
        }
        default:
            break;
        }
        return QWidget::nativeEvent(type, message, result);
    }
    TitleBar* titleBar_ = nullptr;
#endif

private:
    QListWidget* nav_ = nullptr;
    QStackedWidget* stack_ = nullptr;
    QStackedWidget* langStack_ = nullptr;
    QLabel* vietMethod_ = nullptr;
    QLabel* rotationHint_ = nullptr;
#ifdef DK_HAN_UI
    Toggle* hanSwitch_ = nullptr;
    Toggle* hanDetailSwitch_ = nullptr;
#endif
    QLabel* conflictLabel_ = nullptr;
    QPushButton* conflictBtn_ = nullptr;
    QTimer* conflictTimer_ = nullptr;
    QLabel* restoreLabel_ = nullptr;
    QPushButton* restoreBtn_ = nullptr;
    QWidget* restoreCard_ = nullptr;
    QLabel* mChip_ = nullptr;
    QString other_;
    // Cập nhật
    QPushButton* updateBtn_ = nullptr;
    QLabel* updateTitle_ = nullptr;
    QLabel* logo_ = nullptr;
    QLabel* navBrand_ = nullptr;   // macOS/Linux: chữ DhammaKey ở đầu cột trái
    QLabel* logo2_ = nullptr;      // Windows: logo DhammaKey 2.0 ở đầu cột trái
    QLabel* navSlogan_ = nullptr;
    EmbossWheel* wheel_ = nullptr;
    QLabel* updateStatus_ = nullptr;
public:
    bool autoInstall_ = false;   // --update-install: tải và cài ngay khi thấy bản mới
private:
    QProgressBar* updateProgress_ = nullptr;
    UpdateInfo pending_;
    // Góp ý
    QComboBox* fbKind_ = nullptr;
    QPlainTextEdit* fbText_ = nullptr;
    QLineEdit* fbContact_ = nullptr;
    Toggle* fbSystem_ = nullptr;
    QLabel* fbStatus_ = nullptr;
    QPushButton* fbSend_ = nullptr;
};

// Bộ gõ gọi "DhammaKeySettings.exe --check-update" mỗi tuần một lần: kiểm tra lặng lẽ,
// chỉ hiện cửa sổ khi có bản mới và người dùng đồng ý xem.
// ---------------- Cửa sổ "Về chúng tôi" (bản 0.3.9) ----------------
// Mở từ dòng cuối menu chuột phải ở khay hệ thống: DhammaKeySettings.exe --about
// Giới thiệu ngắn (khung chữ khoảng 10 × 10 cm ở 100%, hơn 36 cm²; chỉ nói về DhammaKey và DhammaWare, không nhắc thương hiệu khác), dưới là bánh xe cam DhammaWare và phiên bản.
// Hiệu ứng nổi (emboss): bánh xe và chữ DhammaWare có vệt sáng phía trên-trái, bóng phía dưới-phải;
// khung giới thiệu có viền vát (sáng trên-trái, tối dưới-phải).
static const wchar_t kAboutTitle[] = L"Về DhammaKey";  // tên cửa sổ (thanh tác vụ, Alt+Tab); đổi từ "Về chúng tôi — DhammaKey" ở 0.3.19

class EmbossText : public QWidget {
public:
    EmbossText(const QString& text, const QFont& f, QWidget* parent = nullptr) : QWidget(parent), text_(text), f_(f) {
        QFontMetrics fm(f_);
        setFixedSize(fm.horizontalAdvance(text_) + 6, fm.height() + 4);
    }
protected:
    void paintEvent(QPaintEvent*) override {
        QPainter p(this);
        p.setRenderHint(QPainter::TextAntialiasing);
        p.setFont(f_);
        EmbossColors ec = embossColors(g_theme);
        QRectF r = QRectF(rect()).adjusted(3, 2, -3, -2);
        p.setPen(ec.lo);
        p.drawText(r.translated(1.2, 1.2), Qt::AlignCenter, text_);
        p.setPen(ec.hi);
        p.drawText(r.translated(-1, -1), Qt::AlignCenter, text_);
        p.setPen(g_theme.text);
        p.drawText(r, Qt::AlignCenter, text_);
    }
private:
    QString text_;
    QFont f_;
};

class AboutWindow : public QWidget {
public:
    AboutWindow() {
#ifdef DK_MACUI
        setWindowTitle(lang(QString::fromWCharArray(kAboutTitle), QStringLiteral("About DhammaKey")));
#else
        setWindowTitle(QString::fromWCharArray(kAboutTitle));  // Windows tìm cửa sổ theo tên này (FindWindowW)
#endif
        setObjectName("aboutRoot");
        setFixedWidth(440);    // chiều cao tính theo nội dung ở cuối hàm dựng (0.3.16)
        const Theme& t = g_theme;
        QPalette pal = palette();
        pal.setColor(QPalette::Window, t.bg);
        setPalette(pal);
        setAutoFillBackground(true);
        // Viền vát cho khung giới thiệu: sáng ở trên-trái, tối ở dưới-phải
        QString lite = t.dark ? "#3d3d3d" : "#ffffff";
        QString deep = t.dark ? "#0e0e0e" : t.border.darker(125).name();
        // Không đặt #ifdef bên trong đối số của macro QStringLiteral: MSVC (Windows) báo lỗi C2121.
        QString css = QStringLiteral(
            "QWidget { font-family: \"%1\"; color: %2; }"
            "#aboutHead { font-family: \"%3\"; font-size: 20pt; font-weight: 700; }"
            "#aboutPanel { background: %4; border: 1px solid; border-radius: 8px;"
            "  border-top-color: %5; border-left-color: %5; border-bottom-color: %6; border-right-color: %6; }");
#ifdef DK_MACUI
        // Chữ định dạng (RichText) với phông hệ thống của Mac bị mất khoảng trắng sau dấu phẩy: dùng Helvetica Neue (Cổ kính giữ Georgia)
        css += QStringLiteral(
            "#aboutText { font-size: 12pt; background: transparent; }"
            "#aboutText, #aboutVer, #aboutLegal, #aboutLinks { font-family: \"%9\"; }");
#else
        css += QStringLiteral("#aboutText { font-size: 12pt; background: transparent; }");
#endif
        css += QStringLiteral(
            "#aboutVer { color: %7; font-size: 10.5pt; }"
            "#aboutLegal { color: %7; font-size: 10pt; }"
            "#aboutSlogan { color: %8; font-size: 11pt; }"
            "#aboutLinks { color: %7; font-size: 10pt; }");
        css = css.arg(t.font, t.text.name(), t.titleFont, t.card.name(), lite, deep, t.hint.name(), sloganCss(t));
#ifdef DK_MACUI
        css = css.arg(t.font == QLatin1String("Georgia") ? t.font : QStringLiteral("Helvetica Neue"));
#endif
        setStyleSheet(css);

        QVBoxLayout* v = new QVBoxLayout(this);
        v->setContentsMargins(32, 28, 32, 26);
        v->setSpacing(0);

        // Đầu cửa sổ: logo DhammaWare (bánh xe có chữ và DhammaWare.ORG), Sư chọn 07/12/2026.
        // Chữ "Về DhammaKey" nằm ở thanh tên cửa sổ.
        QLabel* headLogo = new QLabel;
        headLogo->setPixmap(logo2Pixmap(52, devicePixelRatioF(), t.dark));
        v->addWidget(headLogo, 0, Qt::AlignHCenter);
        v->addSpacing(14);

        QFrame* panel = new QFrame;
        panel->setObjectName("aboutPanel");
        panel->setMinimumSize(376, 250);   // ≈ 10 × 6,6 cm ở 100% (96 dpi)
        QVBoxLayout* pv = new QVBoxLayout(panel);
        pv->setContentsMargins(20, 16, 20, 16);
        QLabel* text = new QLabel(lang(QStringLiteral(
            // Lời giới thiệu ngắn (duyệt 08/12/2026, bản nháp "de-xuat/dhammakey-hien-chuong-gioi-thieu.md" mục 2a)
            "<p><b>DhammaKey</b> là bộ gõ tiếng Việt, Pāli và Sanskrit, làm cho việc học, nghiên cứu và thực hành. "
            "Gõ được Telex, VNI và VIQR; gõ Pāli và Sanskrit bằng bảng Velthuis và ký tự học thuật Unicode; "
            "chuyển linh hoạt giữa tiếng Việt, tiếng Anh và Pāli.</p>"
            "<p>DhammaKey không thay thế các bộ gõ tiếng Việt khác. "
            "<b>DhammaWare</b> phát triển DhammaKey.</p>"), QString::fromUtf8(DK_ABOUT_EN_TEXT)));
        text->setObjectName("aboutText");
        text->setWordWrap(true);
        text->setTextFormat(Qt::RichText);
        pv->addWidget(text);
        v->addWidget(panel);   // khung vừa đủ chữ, không còn khoảng trống bên dưới (0.3.16)
        v->addSpacing(22);

        EmbossWheel* wheel = new EmbossWheel(96);
        v->addWidget(wheel, 0, Qt::AlignHCenter);
        v->addSpacing(8);
        QString verText = lang(QStringLiteral("Phiên bản %1 · dāna"), QStringLiteral(DK_ABOUT_EN_VERSION)).arg(QStringLiteral(DK_UPDATE_CURRENT));
#ifdef DK_BUILD
        verText += lang(QStringLiteral(" · bản dựng "), QStringLiteral(" · build ")) + QStringLiteral(DK_BUILD);
#endif
        QLabel* ver = new QLabel(verText);
        ver->setObjectName("aboutVer");
        v->addWidget(ver, 0, Qt::AlignHCenter);
        v->addSpacing(10);
        // Chân cửa sổ chỉ còn dòng Copyright (Sư dặn 10/12/2026): không tên thành viên, không ký hiệu nhãn hiệu
        QLabel* legal = new QLabel(lang(QStringLiteral("Copyright © %1 %2"), QStringLiteral(DK_ABOUT_EN_LEGAL))
                                       .arg(QStringLiteral(DK_COPYRIGHT_YEAR), QStringLiteral(DK_COPYRIGHT_HOLDER)));
        legal->setObjectName("aboutLegal");
        legal->setAlignment(Qt::AlignHCenter);
        v->addWidget(legal, 0, Qt::AlignHCenter);
        // Giấy phép (bản 0.3.18): điều khoản của DhammaKey (PolyForm Noncommercial 1.0.0) và giấy phép
        // của thành phần bên thứ ba (Qt, phông chữ…). Các tệp .txt nằm cạnh DhammaKeySettings.exe.
        v->addSpacing(6);
        QLabel* links = new QLabel(QStringLiteral(
            "<a href=\"LICENSE.vi.txt\" style=\"color:%1; text-decoration:none\">%2</a>"
            " &nbsp;·&nbsp; "
            "<a href=\"THIRD-PARTY-NOTICES.txt\" style=\"color:%1; text-decoration:none\">%3</a>")
                                       .arg(t.accent.name(),
                                            lang(QStringLiteral("Điều khoản sử dụng"), QStringLiteral("Terms of use")),
                                            lang(QStringLiteral("Giấy phép và ghi công bên thứ ba"),
                                                 QStringLiteral("Third-party licenses and credits"))));
        links->setObjectName("aboutLinks");
        links->setTextFormat(Qt::RichText);
        links->setTextInteractionFlags(Qt::LinksAccessibleByMouse);
        links->setAlignment(Qt::AlignHCenter);
        connect(links, &QLabel::linkActivated, this, [](const QString& file) {
            const QString path = QDir(QCoreApplication::applicationDirPath()).filePath(file);
            if (QFileInfo::exists(path)) QDesktopServices::openUrl(QUrl::fromLocalFile(path));
            else QDesktopServices::openUrl(QUrl(QStringLiteral("https://dhammaware.org")));
        });
        v->addWidget(links, 0, Qt::AlignHCenter);
        links_ = links;

        // Cửa sổ cao vừa đủ nội dung (lời Việt hay Anh dài ngắn khác nhau), không để khoảng trống
        ensurePolished();
        int h = heightForWidth(440);
        if (h <= 0) h = sizeHint().height();
        setFixedHeight(h);

#ifdef _WIN32
        // Khung kiểu Windows 11 như Bảng điều khiển: không thanh tiêu đề hệ thống, có bóng đổ; kéo ở bất kỳ chỗ trống nào
        setWindowFlags(windowFlags() | Qt::FramelessWindowHint | Qt::WindowSystemMenuHint);
        HWND hwnd = (HWND)winId();
        LONG style = GetWindowLongW(hwnd, GWL_STYLE);
        SetWindowLongW(hwnd, GWL_STYLE, (style | WS_THICKFRAME | WS_CAPTION | WS_SYSMENU) & ~(WS_MAXIMIZEBOX | WS_MINIMIZEBOX));
        BOOL dwm = FALSE;
        if (SUCCEEDED(DwmIsCompositionEnabled(&dwm)) && dwm) {
            MARGINS m = {1, 1, 1, 1};
            DwmExtendFrameIntoClientArea(hwnd, &m);
        }
        SetWindowPos(hwnd, nullptr, 0, 0, 0, 0, SWP_FRAMECHANGED | SWP_NOMOVE | SWP_NOSIZE | SWP_NOZORDER | SWP_NOACTIVATE);
        close_ = new CaptionButton(CaptionButton::Close, this);
        close_->setToolTip(QStringLiteral("Đóng"));
        close_->move(width() - kCapBtnW, 0);
        connect(close_, &QAbstractButton::clicked, this, &QWidget::close);
#endif
    }
protected:
    void keyPressEvent(QKeyEvent* e) override {
        if (e->key() == Qt::Key_Escape) close();
        else QWidget::keyPressEvent(e);
    }
#ifdef _WIN32
    void changeEvent(QEvent* e) override {
        if (e->type() == QEvent::ActivationChange && close_) close_->update();
        QWidget::changeEvent(e);
    }
    bool nativeEvent(const QByteArray& type, void* message, long* result) override {
        MSG* msg = static_cast<MSG*>(message);
        switch (msg->message) {
        case WM_NCCALCSIZE:
            if (msg->wParam) { *result = 0; return true; }
            break;
        case WM_NCACTIVATE: {
            BOOL on = FALSE;
            if (!(SUCCEEDED(DwmIsCompositionEnabled(&on)) && on)) {
                *result = DefWindowProcW(msg->hwnd, msg->message, msg->wParam, -1);
                return true;
            }
            break;
        }
        case WM_NCHITTEST: {
            RECT wr;
            GetWindowRect(msg->hwnd, &wr);
            const qreal dpr = devicePixelRatioF();
            QPoint pt(qRound((GET_X_LPARAM(msg->lParam) - wr.left) / dpr), qRound((GET_Y_LPARAM(msg->lParam) - wr.top) / dpr));
            const bool onButton = (close_ && close_->geometry().contains(pt)) || (links_ && links_->geometry().contains(pt));
            *result = onButton ? HTCLIENT : HTCAPTION;
            return true;
        }
        default:
            break;
        }
        return QWidget::nativeEvent(type, message, result);
    }
    CaptionButton* close_ = nullptr;
#endif
    QLabel* links_ = nullptr;
};

static int runAbout(int argc, char* argv[]) {
#ifdef _WIN32
    HANDLE mutex = CreateMutexW(nullptr, TRUE, L"Local\\DhammaKeyAbout");
    if (mutex && GetLastError() == ERROR_ALREADY_EXISTS) {
        if (HWND w = FindWindowW(nullptr, kAboutTitle)) { ShowWindow(w, SW_RESTORE); SetForegroundWindow(w); }
        return 0;
    }
#endif
    QApplication app(argc, argv);
    app.setStyle("Fusion");
    g_theme = themeForUi(currentSkin());
#ifndef _WIN32
    // macOS/Linux: chỉ một cửa sổ Về. Lần mở thứ hai nhắn cho bản đang chạy hiện lên rồi thoát
    // (như Bảng điều khiển; Windows đã làm bằng mutex ở trên).
    const QString aboutSock = QStringLiteral("dhammakey-about-%1").arg(QString::fromLocal8Bit(qgetenv("USER")));
    {
        QLocalSocket probe;
        probe.connectToServer(aboutSock);
        if (probe.waitForConnected(400)) {
            probe.write("show"); probe.waitForBytesWritten(400);
            return 0;
        }
    }
    QLocalServer::removeServer(aboutSock);   // ổ cắm mồ côi của lần chạy trước
    QLocalServer aboutServer;
    aboutServer.listen(aboutSock);
#endif
    AboutWindow w;
    w.show();
#ifndef _WIN32
    QObject::connect(&aboutServer, &QLocalServer::newConnection, &w, [&aboutServer, &w] {
        while (QLocalSocket* c = aboutServer.nextPendingConnection()) c->deleteLater();
        w.show(); w.raise(); w.activateWindow();
    });
#endif
    return app.exec();
}

// ---------------- Cửa sổ Chuyển mã văn bản (giai đoạn 1, mẫu duyệt 02/12/2026) ----------------
// Mở bằng "DhammaKeySettings --convert" (menu khay Windows, menu nguồn nhập macOS).
// Chép đoạn văn, chọn bảng mã nguồn và đích, bấm Chuyển, rồi chép kết quả. Phần đổi mã nằm ở lõi
// (core/src/charset.cpp: dk::convertText), biên dịch thẳng vào Bảng điều khiển.
static const wchar_t* const kConvertTitle = L"Chuyển mã — DhammaKey";

class ConvertWindow : public QWidget {
public:
    ConvertWindow() {
        
        setObjectName("root");
        setWindowTitle(lang(QString::fromWCharArray(kConvertTitle), QStringLiteral("Convert text — DhammaKey")));
        auto L = [](const char* vi, const char* e) { return lang(QString::fromUtf8(vi), QString::fromUtf8(e)); };
        QVBoxLayout* v = new QVBoxLayout(this);
        v->setContentsMargins(22, 18, 22, 18);
        v->setSpacing(8);

        from_ = new QComboBox;
        to_ = new QComboBox;
        const struct { const char* vi; const char* en; int id; } cs[] = {
            {"Unicode dựng sẵn", "Unicode (precomposed)", DK_CHARSET_UNICODE},
            {"Unicode tổ hợp", "Unicode (combining)", DK_CHARSET_UNICODE_COMBINING},
            {"TCVN3 (ABC)", "TCVN3 (ABC)", DK_CHARSET_TCVN3},
            {"VNI Windows", "VNI Windows", DK_CHARSET_VNI},
            {"VPS", "VPS", DK_CHARSET_VPS},
            {"VISCII", "VISCII", DK_CHARSET_VISCII},
            {"VIQR", "VIQR", DK_CHARSET_VIQR},
            {"Windows CP 1258", "Windows CP 1258", DK_CHARSET_CP1258},
            {"NCR thập phân", "NCR decimal", DK_CHARSET_NCR_DEC},
            {"NCR thập lục", "NCR hexadecimal", DK_CHARSET_NCR_HEX},
        };
        for (const auto& c : cs) {
            from_->addItem(L(c.vi, c.en), c.id);
            to_->addItem(L(c.vi, c.en), c.id);
        }
        // Nhớ lựa chọn lần trước (mặc định: TCVN3 → Unicode dựng sẵn)
        from_->setCurrentIndex(qMax(0, from_->findData(store::get(L"ConvertFrom", DK_CHARSET_TCVN3))));
        to_->setCurrentIndex(qMax(0, to_->findData(store::get(L"ConvertTo", DK_CHARSET_UNICODE))));

        QHBoxLayout* pick = new QHBoxLayout;
        auto column = [&](const QString& label, QComboBox* box) {
            QVBoxLayout* c = new QVBoxLayout;
            c->setSpacing(4);
            QLabel* l = new QLabel(label);
            l->setObjectName("hint");
            c->addWidget(l);
            c->addWidget(box);
            return c;
        };
        pick->addLayout(column(L("Từ bảng mã", "From"), from_), 1);
        QPushButton* swap = new QPushButton(QStringLiteral("⇄"));
        swap->setToolTip(L("Đảo chiều", "Swap"));
        swap->setFixedWidth(44);
        pick->addWidget(swap, 0, Qt::AlignBottom);
        pick->addLayout(column(L("Sang bảng mã", "To"), to_), 1);
        v->addLayout(pick);

        QLabel* srcL = new QLabel(L("Văn bản gốc", "Source text"));
        srcL->setObjectName("hint");
        v->addWidget(srcL);
        src_ = new QPlainTextEdit;
        v->addWidget(src_, 1);

        QHBoxLayout* mid = new QHBoxLayout;
        QPushButton* paste = new QPushButton(L("Lấy từ clipboard", "Paste from clipboard"));
        QPushButton* go = new QPushButton(L("Chuyển ↓", "Convert ↓"));
        go->setObjectName("accent");
        go->setDefault(true);
        mid->addWidget(paste);
        mid->addWidget(go);
        mid->addStretch(1);
        QLabel* pali = new QLabel(L("Chữ Pāli giữ nguyên", "Pāli letters are kept as they are"));
        pali->setObjectName("hint");
        mid->addWidget(pali);
        v->addLayout(mid);

        QLabel* dstL = new QLabel(L("Kết quả", "Result"));
        dstL->setObjectName("hint");
        v->addWidget(dstL);
        dst_ = new QPlainTextEdit;
        dst_->setReadOnly(true);
        v->addWidget(dst_, 1);

        QHBoxLayout* bottom = new QHBoxLayout;
        note_ = new QLabel;
        note_->setObjectName("hint");
        note_->setWordWrap(true);
        bottom->addWidget(note_, 1);
        QPushButton* copy = new QPushButton(L("Chép kết quả", "Copy result"));
        copy->setObjectName("accent");
        bottom->addWidget(copy);
        v->addLayout(bottom);

        connect(swap, &QPushButton::clicked, this, [this] {
            const int a = from_->currentIndex();
            from_->setCurrentIndex(to_->currentIndex());
            to_->setCurrentIndex(a);
            if (!dst_->toPlainText().isEmpty()) src_->setPlainText(dst_->toPlainText());
            convert();
        });
        connect(paste, &QPushButton::clicked, this, [this] {
            src_->setPlainText(QGuiApplication::clipboard()->text());
            convert();
        });
        connect(go, &QPushButton::clicked, this, [this] { convert(); });
        connect(copy, &QPushButton::clicked, this, [this] {
            QGuiApplication::clipboard()->setText(dst_->toPlainText());
        });
        auto changed = [this] {
            store::set(L"ConvertFrom", from_->currentData().toInt());
            store::set(L"ConvertTo", to_->currentData().toInt());
            updateNote();
            if (!src_->toPlainText().isEmpty()) convert();
        };
        connect(from_, QOverload<int>::of(&QComboBox::currentIndexChanged), this, changed);
        connect(to_, QOverload<int>::of(&QComboBox::currentIndexChanged), this, changed);
        updateNote();
        resize(640, 560);
    }

    void convert() {
        const QString in = src_->toPlainText();
        const auto ucs = in.toUcs4();
        const std::u32string u(reinterpret_cast<const char32_t*>(ucs.constData()), (size_t)ucs.size());
        const std::u32string out = dk::convertText(u, from_->currentData().toInt(), to_->currentData().toInt());
        dst_->setPlainText(QString::fromUcs4(out.data(), (qsizetype)out.size()));
    }

private:
    void updateNote() {
        const int f = from_->currentData().toInt();
        const bool caseless = f == DK_CHARSET_TCVN3 || f == DK_CHARSET_VPS || f == DK_CHARSET_VISCII;
        note_->setText(caseless ? lang(QStringLiteral("Bảng mã này ghi chữ hoa có dấu bằng mã chữ thường (phông chữ hoa lo phần hoa), "
                                                      "nên kết quả ra chữ thường ở những chữ đó."),
                                       QStringLiteral("This charset stores accented capitals with lowercase codes (capital fonts draw them), "
                                                      "so those letters come out in lowercase."))
                                : QString());
    }

    QComboBox* from_ = nullptr;
    QComboBox* to_ = nullptr;
    QPlainTextEdit* src_ = nullptr;
    QPlainTextEdit* dst_ = nullptr;
    QLabel* note_ = nullptr;
};

static int runConvert(int argc, char* argv[]) {
#ifdef _WIN32
    HANDLE mutex = CreateMutexW(nullptr, TRUE, L"Local\\DhammaKeyConvert");
    if (mutex && GetLastError() == ERROR_ALREADY_EXISTS) {
        if (HWND w = FindWindowW(nullptr, kConvertTitle)) { ShowWindow(w, SW_RESTORE); SetForegroundWindow(w); }
        return 0;
    }
#endif
    QApplication app(argc, argv);
    app.setStyle("Fusion");
    g_theme = themeForUi(currentSkin());
    app.setStyleSheet(styleSheetFor(g_theme));
    QPalette pal = app.palette();
    pal.setColor(QPalette::Window, g_theme.bg);
    pal.setColor(QPalette::WindowText, g_theme.text);
    app.setPalette(pal);
    ConvertWindow w;
    w.show();
    return app.exec();
}

// ---------------- Dọn dấu vết Hub cũ (Hub DhammaWare đã bị loại ngày 10/12/2026) ----------------
// Bản cũ có "Hub" (bánh xe Pháp ở khay) tự chạy khi đăng nhập bằng "DhammaKeySettings --hub". Nay không còn Hub:
// ai còn dòng tự chạy cũ thì chạy lệnh ấy một lần, gỡ dòng tự chạy rồi thoát, không hiện gì.
static QIcon keyIcon() {   // phím ṃ của DhammaKey
    QPixmap pm(64, 64);
    pm.fill(Qt::transparent);
    QPainter p(&pm);
    p.setRenderHint(QPainter::Antialiasing);
    p.setPen(Qt::NoPen);
    p.setBrush(QColor("#4B1E3F"));
    p.drawRoundedRect(QRectF(1, 1, 62, 62), 13, 13);
    QPen pen(QColor("#F8F4EE"), 8.4, Qt::SolidLine, Qt::RoundCap, Qt::RoundJoin);
    p.setPen(pen);
    p.setBrush(Qt::NoBrush);
    QPainterPath m;   // chữ m nét tròn (tools/tray/dhammakey-indicator.svg, khung 100 → 64)
    auto P = [](qreal x, qreal y) { return QPointF((50 + (x - 48) * 0.88) * 0.64, (50 + (y - 58) * 0.88) * 0.64); };
    m.moveTo(P(18, 70)); m.lineTo(P(18, 44));
    m.cubicTo(P(18, 24), P(48, 24), P(48, 44)); m.lineTo(P(48, 70));
    m.moveTo(P(48, 44)); m.cubicTo(P(48, 24), P(78, 24), P(78, 44)); m.lineTo(P(78, 70));
    p.drawPath(m);
    p.setPen(Qt::NoPen);
    p.setBrush(QColor("#8CB25A"));
    p.drawEllipse(P(48, 90), 5.6, 5.6);
    p.end();
    return QIcon(pm);
}


// Gỡ dòng tự chạy của Hub cũ (Windows: HKCU\...\Run; macOS: LaunchAgent; Linux: autostart).
static void legacyHubAutostartOff() {
#ifdef _WIN32
    HKEY k;
    if (RegOpenKeyExW(HKEY_CURRENT_USER, L"Software\\Microsoft\\Windows\\CurrentVersion\\Run", 0, KEY_SET_VALUE, &k) == ERROR_SUCCESS) {
        RegDeleteValueW(k, L"DhammaWareHub");
        RegCloseKey(k);
    }
#elif defined(__APPLE__)
    QFile::remove(QDir::homePath() + QStringLiteral("/Library/LaunchAgents/org.dhammaware.hub.plist"));
#else
    QFile::remove(QDir::homePath() + QStringLiteral("/.config/autostart/dhammaware-hub.desktop"));
#endif
}

// Thông báo nhỏ tự đóng ở góc phải dưới màn hình (0.4.0, sửa lại cùng ngày): QSystemTrayIcon::showMessage
// không đáng tin cậy — khi thử thấy biểu tượng hiện vài giây rồi tắt nhưng không có thông báo nào cả
// (Windows có thể lặng lẽ bỏ qua balloon của ứng dụng không đăng ký AppUserModelID/Action Center).
// Nên tự vẽ khung nhỏ thay vì nhờ Windows hiện toast; màu theo bộ nhận diện (Vỏ sẫm, Tím nhạt, Cơm trắng).
class UpdateToast : public QWidget {
public:
    // action = true: thêm dòng "Bấm để cập nhật"; bấm vào khung thì mở Bảng điều khiển và tải bộ cài ngay (--update-install)
    UpdateToast(const QString& title, const QString& body, bool action = false) : action_(action) {
        setWindowFlags(Qt::FramelessWindowHint | Qt::Tool | Qt::WindowStaysOnTopHint);
        setAttribute(Qt::WA_TranslucentBackground);
        setAttribute(Qt::WA_ShowWithoutActivating);
        setAttribute(Qt::WA_DeleteOnClose);
        QVBoxLayout* v = new QVBoxLayout(this);
        v->setContentsMargins(16, 14, 16, 14);
        v->setSpacing(4);
        QLabel* t = new QLabel(title);
        t->setStyleSheet(QStringLiteral("color:#F8F4EE; font-weight:600; font-size:13px; background:transparent;"));
        QLabel* b = new QLabel(body);
        b->setWordWrap(true);
        b->setStyleSheet(QStringLiteral("color:#D9C3D2; font-size:12px; background:transparent;"));
        v->addWidget(t);
        v->addWidget(b);
        if (action_) {
            QLabel* c = new QLabel(lang(QStringLiteral("Bấm để cập nhật"), QStringLiteral("Click to update")));
            c->setStyleSheet(QStringLiteral("color:#F8F4EE; font-weight:600; font-size:12px; background:transparent;"));
            v->addWidget(c);
            setCursor(Qt::PointingHandCursor);
        }
        setFixedWidth(300);
        adjustSize();
        move(nearTaskbar(width(), height()));
        // Hiện 5 giây rồi mờ dần 3 giây
        QTimer::singleShot(5000, this, [this] {
            QPropertyAnimation* fade = new QPropertyAnimation(this, "windowOpacity", this);
            fade->setDuration(3000);
            fade->setStartValue(1.0);
            fade->setEndValue(0.0);
            connect(fade, &QPropertyAnimation::finished, this, &QWidget::close);
            fade->start();
        });
    }
    // Đặt cạnh thanh tác vụ, ở bất kỳ cạnh nào:
    // Windows: thanh tác vụ là cạnh mà vùng làm việc hụt so với màn hình, đặt ở đầu có khay hệ thống.
    // macOS: ngay dưới thanh menu, phía phải (chỗ biểu tượng bánh xe).
    static QPoint nearTaskbar(int w, int h) {
        const int m = 14;
        QScreen* scr = QGuiApplication::primaryScreen();
        QRect g = scr ? scr->geometry() : QRect(0, 0, 1280, 720);
        QRect a = scr ? scr->availableGeometry() : g;
#ifdef __APPLE__
        return QPoint(a.right() - w - m, a.top() + m);
#else
        if (a.top() > g.top()) return QPoint(a.right() - w - m, a.top() + m);         // thanh tác vụ ở trên
        if (a.left() > g.left()) return QPoint(a.left() + m, a.bottom() - h - m);     // ở trái
        if (a.right() < g.right()) return QPoint(a.right() - w - m, a.bottom() - h - m); // ở phải
        return QPoint(a.right() - w - m, a.bottom() - h - m);                          // ở dưới, hoặc tự ẩn
#endif
    }
protected:
    void paintEvent(QPaintEvent*) override {
        QPainter p(this);
        p.setRenderHint(QPainter::Antialiasing);
        // Kính mờ tím (28/11/2026): nền trong suốt một phần, vệt sáng phía trên, viền Tím nhạt; cùng kiểu popup đổi kiểu gõ
        QRectF r = QRectF(rect()).adjusted(0.6, 0.6, -0.6, -0.6);
        p.setPen(Qt::NoPen);
        p.setBrush(QColor(0x2A, 0x0F, 0x24, 178));
        p.drawRoundedRect(r, 12, 12);
        QLinearGradient sheen(0, 0, 0, height() * 0.6);
        sheen.setColorAt(0, QColor(255, 255, 255, 46));
        sheen.setColorAt(1, QColor(255, 255, 255, 0));
        p.setBrush(sheen);
        p.drawRoundedRect(r, 12, 12);
        p.setPen(QPen(QColor(0x8C, 0x5A, 0x7C, 150), 1.2));
        p.setBrush(Qt::NoBrush);
        p.drawRoundedRect(r, 12, 12);
    }
    void mousePressEvent(QMouseEvent*) override {
        if (action_) QProcess::startDetached(QCoreApplication::applicationFilePath(), {QStringLiteral("--update-install")});
        close();
    }
private:
    bool action_ = false;
};

// Popup báo đổi kiểu gõ trên Linux (--hud <kiểu gõ>): kính mờ tím như thông báo cập nhật, hiện 5 giây rồi mờ dần 3 giây.
// Windows và macOS vẽ popup này ngay trong bộ gõ; trên Linux bộ gõ (IBus) gọi Bảng điều khiển để vẽ.
static int hudToast(int argc, char* argv[], int method) {
    QApplication app(argc, argv);
    const QString letter = method == DK_METHOD_OFF ? "E" : method == DK_METHOD_PALI_VELTHUIS ? "P" : method == DK_METHOD_HAN_PINYIN ? "H" : "V";
    const QString name = method == DK_METHOD_OFF ? lang(QStringLiteral("Tắt – gõ tiếng Anh"), QStringLiteral("Off – type English"))
                       : method == DK_METHOD_PALI_VELTHUIS ? "Pāli (Velthuis)"
                       : method == DK_METHOD_HAN_PINYIN ? lang(QStringLiteral("Hán (Pinyin) · Beta"), QStringLiteral("Chinese (Pinyin) · Beta"))
                       : method == DK_METHOD_VNI ? "VNI" : method == DK_METHOD_VIQR ? "VIQR" : "Telex";
    QWidget* w = new QWidget;
    w->setWindowFlags(Qt::FramelessWindowHint | Qt::Tool | Qt::WindowStaysOnTopHint | Qt::WindowDoesNotAcceptFocus);
    w->setAttribute(Qt::WA_TranslucentBackground);
    w->setAttribute(Qt::WA_ShowWithoutActivating);
    w->setAttribute(Qt::WA_TransparentForMouseEvents);
    QVBoxLayout* v = new QVBoxLayout(w);
    v->setContentsMargins(18, 14, 18, 12); v->setSpacing(2);
    QHBoxLayout* row = new QHBoxLayout; row->setSpacing(10); row->addStretch(1);
    QLabel* wh = new QLabel; wh->setPixmap(wheelPixmap(30, 2.0, g_theme)); wh->setFixedSize(30, 30); wh->setScaledContents(true);
    if (method == DK_METHOD_OFF) { QGraphicsOpacityEffect* ef = new QGraphicsOpacityEffect; ef->setOpacity(0.45); wh->setGraphicsEffect(ef); }
    QLabel* le = new QLabel(letter); le->setStyleSheet("color:#F8F4EE; font-size:34px; font-weight:700; background:transparent;");
    row->addWidget(wh); row->addWidget(le); row->addStretch(1);
    QLabel* nm = new QLabel(name); nm->setAlignment(Qt::AlignHCenter);
    nm->setStyleSheet("color:#D9C3D2; font-size:13px; background:transparent;");
    v->addLayout(row); v->addWidget(nm);
    w->setFixedSize(176, 104);
    QScreen* scr = QGuiApplication::primaryScreen();
    QRect a = scr ? scr->availableGeometry() : QRect(0, 0, 1280, 720);
    w->move(a.right() - w->width() - 14, a.bottom() - w->height() - 14);   // cùng chỗ với thông báo cập nhật
    struct Paint : QObject { bool eventFilter(QObject* o, QEvent* e) override {
        if (e->type() != QEvent::Paint) return false;
        QWidget* x = static_cast<QWidget*>(o); QPainter p(x); p.setRenderHint(QPainter::Antialiasing);
        QRectF r = QRectF(x->rect()).adjusted(0.6, 0.6, -0.6, -0.6);
        p.setPen(Qt::NoPen); p.setBrush(QColor(0x2A, 0x0F, 0x24, 178)); p.drawRoundedRect(r, 12, 12);
        QLinearGradient g(0, 0, 0, x->height() * 0.6); g.setColorAt(0, QColor(255, 255, 255, 46)); g.setColorAt(1, QColor(255, 255, 255, 0));
        p.setBrush(g); p.drawRoundedRect(r, 12, 12);
        p.setPen(QPen(QColor(0x8C, 0x5A, 0x7C, 150), 1.2)); p.setBrush(Qt::NoBrush); p.drawRoundedRect(r, 12, 12);
        return false; } };
    w->installEventFilter(new Paint);
    w->show();
    QTimer::singleShot(5000, w, [w] {
        QPropertyAnimation* f = new QPropertyAnimation(w, "windowOpacity", w);
        f->setDuration(3000); f->setStartValue(1.0); f->setEndValue(0.0);
        QObject::connect(f, &QPropertyAnimation::finished, qApp, &QApplication::quit);
        f->start();
    });
    return app.exec();
}

// Kiểm tra cập nhật từ menu khay (0.4.0): hiện khung thông báo nhỏ ở góc màn hình, không mở Bảng điều khiển.
static int updateToast(int argc, char* argv[]) {
    QApplication app(argc, argv);
#if defined(__APPLE__)
    macconflict::HideFromDock();   // chỉ hiện thông báo nhỏ: không để biểu tượng nhảy ở Dock
#endif
    std::thread([] {
        UpdateInfo u = fetchUpdateInfo();
        QMetaObject::invokeMethod(qApp, [u] {
            QString title = QStringLiteral("DhammaKey");
            QString body;
            if (!u.ok) {
                body = u.notice ? u.error
                                : lang(QStringLiteral("Không kiểm tra được bản cập nhật."), QStringLiteral("Could not check for updates."));
            } else if (newerThan(u.version, QStringLiteral(DK_UPDATE_CURRENT))) {
                title = lang(QStringLiteral("Có bản cập nhật mới"), QStringLiteral("Update available"));
                body = lang(QStringLiteral("DhammaKey %1 đã có (máy đang dùng %2)."), QStringLiteral("DhammaKey %1 is available (you have %2).")).arg(u.version, QStringLiteral(DK_UPDATE_CURRENT));
            } else {
                body = lang(QStringLiteral("Đây là bản mới nhất (%1)."), QStringLiteral("You already have the latest version (%1).")).arg(QStringLiteral(DK_UPDATE_CURRENT));
            }
            const bool newer = u.ok && newerThan(u.version, QStringLiteral(DK_UPDATE_CURRENT));
            (new UpdateToast(title, body, newer))->show();
        });
    }).detach();
    return app.exec();
}

// --silent-update: kiểm tra lặng lẽ và đặt bản vá (không hộp thoại, không quyền quản trị); xong thì báo một thông báo nhỏ.
// Khi chưa bật DK_PATCH_ENABLE hoặc công tắc "Tự cập nhật" tắt hoặc chưa có bản vá: làm như --check-update (hỏi trước khi tải bộ cài).
static int silentUpdateCheck(int argc, char* argv[]);
static int silentPatchUpdate(int argc, char* argv[], bool fallback = true) {
    net::setReason(fallback ? "tuan" : "ngay");   // nhãn đếm máy (net.h)
#ifdef DK_PATCH_ENABLE
    if (store::get(L"AutoPatchUpdate", 1) != 0) {
        patchupd::Result r;
        {
            QCoreApplication core(argc, argv);   // net::get cần vòng lặp sự kiện; huỷ trước khi tạo QApplication bên dưới
            r = patchupd::run(QStringLiteral(DK_UPDATE_CURRENT));
        }
#ifdef DK_PATCH_TEST
        qWarning("patch: checked=%d available=%d updated=%d version=%s error=%s", r.checked, r.available, r.updated,
                 qPrintable(r.version), qPrintable(r.error));
#endif
        if (r.updated) {
            QApplication app(argc, argv);
#if defined(__APPLE__)
            macconflict::HideFromDock();
#endif
            const QString title = QStringLiteral("DhammaKey");
            const QString body = lang(QStringLiteral("DhammaKey đã cập nhật lên %1. Có hiệu lực khi mở lại ứng dụng."), QStringLiteral("DhammaKey updated to %1. Takes effect when you reopen apps.")).arg(r.version);
            (new UpdateToast(title, body))->show();
#ifdef DK_PATCH_TEST
            if (!qgetenv("DHAMMAKEY_TEST_NOTOAST").isEmpty()) return 0;
#endif
            return app.exec();
        }
        if (r.available) return 0;   // có bản vá nhưng chưa đặt được (lỗi mạng, chữ ký…): lần sau thử lại, không hỏi bộ cài
    }
#endif
    if (!fallback) return 0;   // --patch-update: chỉ bản vá, không hỏi bộ cài đầy đủ
    return silentUpdateCheck(argc, argv);
}

static int silentUpdateCheck(int argc, char* argv[]) {
    net::setReason("tuan");   // tự kiểm 7 ngày một lần (bộ gõ Windows, macOS)
    QApplication app(argc, argv);
    UpdateInfo u = fetchUpdateInfo();
    if (!u.ok || !newerThan(u.version, QStringLiteral(DK_UPDATE_CURRENT))) return 0;
    app.setStyle("Fusion");
    QMessageBox box(QMessageBox::Information, QStringLiteral("DhammaKey"),
                    lang(QStringLiteral("Đã có DhammaKey %1 (máy đang dùng %2)."),
                         QStringLiteral("DhammaKey %1 is available (you have %2).")).arg(u.version, QStringLiteral(DK_UPDATE_CURRENT)),
                    QMessageBox::Yes | QMessageBox::No);
    if (!u.notes.isEmpty())
        box.setInformativeText(lang(QStringLiteral("Thay đổi: %1\n\nCập nhật ngay?"),
                                    QStringLiteral("Changes: %1\n\nUpdate now?")).arg(u.notes));
    else box.setInformativeText(lang(QStringLiteral("Cập nhật ngay?"), QStringLiteral("Update now?")));
    box.setWindowFlag(Qt::WindowStaysOnTopHint);
    if (box.exec() != QMessageBox::Yes) return 0;
    SettingsWindow w;
    w.applySkin(currentSkin());
    w.openPage(SettingsWindow::PAGE_UPDATE);
    w.show();
    w.checkUpdateNow();
    return app.exec();
}

#if defined(__APPLE__)
// --register-input: đăng ký, bật và chọn DhammaKey làm nguồn nhập (như bước cuối của "DhammaKey Installer"), không giao diện.
// Cai-dat.command gọi lệnh này để không phải đăng xuất rồi tự thêm tay ở Nguồn nhập (cài bằng
// Cai-dat.command xong, đăng xuất/khởi động lại vẫn không thấy DhammaKey).
extern "C" int dk_mac_register_input(void);
#endif

// ---------------- Bộ cài từng bước cho Linux (mẫu duyệt 02/12/2026) ----------------
// cai-dat.sh gọi "bin/dhammakey-settings --install <thư mục gói>" khi máy đủ thư viện Qt; thiếu thì lùi về zenity.
// Bốn bước như bản Windows: Chào → Giấy phép → Đang cài (chạy install.sh) → Xong. Cột trái Măng cụt có phím ṃ.
#if defined(Q_OS_LINUX)
// Trình cài theo ngôn ngữ máy: Việt, Hoa (bản giản thể), còn lại tiếng Anh
static QString L(const char* vi, const char* en, const char* zh) {
    static const int ui = systemUiLang();
    return QString::fromUtf8(ui == 0 ? vi : ui == 2 || ui == 7 ? zh : en);
}

class InstallWizard : public QWidget {
public:
    explicit InstallWizard(const QString& pkg) : pkg_(pkg) {
        QFile vf(pkg_ + QStringLiteral("/VERSION"));
        QString ver = vf.open(QIODevice::ReadOnly) ? QString::fromUtf8(vf.readAll()).trimmed() : QString();
        setWindowTitle(L("Cài đặt DhammaKey %1", "Install DhammaKey %1", "安装 DhammaKey %1").arg(ver).trimmed());
        setWindowIcon(keyIcon());
        setFixedSize(680, 440);
        QHBoxLayout* h = new QHBoxLayout(this);
        h->setContentsMargins(0, 0, 0, 0);
        h->setSpacing(0);

        // Cột trái
        QFrame* side = new QFrame;
        side->setFixedWidth(184);
        side->setStyleSheet(QStringLiteral("QFrame{background:#4B1E3F;} QLabel{color:#D9C3D2;background:transparent;font-size:12pt;}"));
        QVBoxLayout* sv = new QVBoxLayout(side);
        sv->setContentsMargins(20, 24, 16, 20);
        sv->setSpacing(6);
        QLabel* logo = new QLabel;
        logo->setPixmap(keyIcon().pixmap(48, 48));
        sv->addWidget(logo);
        QLabel* name = new QLabel(QStringLiteral("DhammaKey"));
        name->setStyleSheet(QStringLiteral("color:#F8F4EE;font-weight:bold;font-size:14pt;"));
        sv->addWidget(name);
        sv->addSpacing(18);
        const QString steps[] = {L("1. Chào", "1. Welcome", "1. 欢迎"), L("2. Giấy phép", "2. License", "2. 许可协议"), L("3. Đang cài", "3. Installing", "3. 安装中"), L("4. Xong", "4. Done", "4. 完成")};
        for (const QString& s : steps) {
            QLabel* l = new QLabel(s);
            sv->addWidget(l);
            stepLabels_.push_back(l);
        }
        sv->addStretch(1);
        h->addWidget(side);

        // Phần phải
        QWidget* right = new QWidget;
        right->setStyleSheet(QStringLiteral(
            "QWidget{background:#FFFFFF;color:#1b1b1b;font-size:12pt;}"
            "QLabel#title{font-size:17pt;font-weight:bold;color:#4B1E3F;}"
            "QTextBrowser,QPlainTextEdit{border:1px solid #E3D6DE;border-radius:4px;background:#FBF8FA;font-size:10.5pt;}"
            "QPushButton{border:1px solid #CDBFC8;border-radius:4px;padding:6px 18px;background:#FFFFFF;}"
            "QPushButton:disabled{color:#A0A0A0;}"
            "QPushButton#primary{background:#4B1E3F;color:#F8F4EE;border-color:#4B1E3F;}"
            "QPushButton#primary:disabled{background:#B9A3B2;border-color:#B9A3B2;}"
            "QProgressBar{border:none;background:#EDE4EA;border-radius:3px;height:6px;}"
            "QProgressBar::chunk{background:#4B1E3F;border-radius:3px;}"
            "QLabel#hint{color:#6b6b6b;font-size:10.5pt;}"));
        QVBoxLayout* rv = new QVBoxLayout(right);
        rv->setContentsMargins(24, 22, 22, 18);
        stack_ = new QStackedWidget;
        rv->addWidget(stack_, 1);

        auto page = [this](const QString& title) {
            QWidget* w = new QWidget;
            QVBoxLayout* v = new QVBoxLayout(w);
            v->setContentsMargins(0, 0, 0, 0);
            v->setSpacing(10);
            QLabel* t = new QLabel(title);
            t->setObjectName("title");
            v->addWidget(t);
            stack_->addWidget(w);
            return v;
        };
        auto para = [](const QString& s) {
            QLabel* l = new QLabel(s);
            l->setWordWrap(true);
            return l;
        };

        // 1. Chào
        QVBoxLayout* p1 = page(L("Chào mừng", "Welcome", "欢迎"));
        p1->addWidget(para(L("DhammaKey là bộ gõ tiếng Việt và Pāli.", "DhammaKey is an input method for Vietnamese and Pāli.", "DhammaKey 是越南语和巴利语输入法。")));
        p1->addWidget(para(L("Bộ gõ không ghi lại phím gõ và không gửi dữ liệu đi đâu.", "It does not record keystrokes and does not send data anywhere.", "输入法不记录按键，也不向任何地方发送数据。")));
        p1->addWidget(para(L("Trình cài chép bộ gõ vào thư mục của tài khoản này, đặt hai tệp nhỏ cho IBus "
                           "(hỏi mật khẩu quản trị một lần), rồi thêm DhammaKey vào nguồn nhập bàn phím.", "The installer copies the input method into this account's folder, adds two small files for IBus (asks for the administrator password once), then adds DhammaKey to the keyboard input sources.",
                           "安装程序会将输入法复制到当前账户的文件夹，为 IBus 放置两个小文件"
                           "（需要输入一次管理员密码），然后将 DhammaKey 添加到键盘输入源。")));
        p1->addStretch(1);

        // 2. Giấy phép
        QVBoxLayout* p2 = page(L("Giấy phép", "License", "许可协议"));
        QTextBrowser* lic = new QTextBrowser;
        QFile lf(pkg_ + QStringLiteral("/LICENSE"));
        if (lf.open(QIODevice::ReadOnly)) lic->setMarkdown(QString::fromUtf8(lf.readAll()));   // LICENSE viết kiểu Markdown
        p2->addWidget(lic, 1);
        agree_ = new QCheckBox(L("Đồng ý với giấy phép", "I agree to the license", "我同意许可协议"));
        p2->addWidget(agree_);
        QLabel* h2 = para(L("Bước sau hỏi mật khẩu quản trị một lần để đặt hai tệp nhỏ cho IBus.", "The next step asks for the administrator password once, to add two small files for IBus.", "下一步需要输入一次管理员密码，以便为 IBus 放置两个小文件。"));
        h2->setObjectName("hint");
        p2->addWidget(h2);

        // 3. Đang cài
        QVBoxLayout* p3 = page(L("Đang cài", "Installing", "安装中"));
        status_ = para(L("Chép bộ gõ… Đăng ký với IBus…", "Copying the input method… Registering with IBus…", "正在复制输入法… 正在向 IBus 注册…"));
        p3->addWidget(status_);
        bar_ = new QProgressBar;
        bar_->setTextVisible(false);
        bar_->setRange(0, 0);
        p3->addWidget(bar_);
        log_ = new QPlainTextEdit;
        log_->setReadOnly(true);
        p3->addWidget(log_, 1);

        // 4. Xong
        QVBoxLayout* p4 = page(L("Đã cài xong", "Installation complete", "安装完成"));
        done_ = para(QString());
        p4->addWidget(done_);
        openPanel_ = new QCheckBox(L("Mở Bảng điều khiển", "Open the control panel", "打开控制面板"));
        openPanel_->setChecked(true);
        p4->addWidget(openPanel_);
        p4->addStretch(1);

        // Nút
        QHBoxLayout* b = new QHBoxLayout;
        b->addStretch(1);
        back_ = new QPushButton(L("Quay lại", "Back", "上一步"));
        cancel_ = new QPushButton(L("Thôi", "Cancel", "取消"));
        next_ = new QPushButton(L("Tiếp", "Next", "下一步"));
        next_->setObjectName("primary");
        next_->setDefault(true);
        b->addWidget(cancel_);
        b->addWidget(back_);
        b->addWidget(next_);
        rv->addLayout(b);
        h->addWidget(right, 1);

        connect(cancel_, &QPushButton::clicked, this, &QWidget::close);
        connect(back_, &QPushButton::clicked, [this] { go(stack_->currentIndex() - 1); });
        connect(next_, &QPushButton::clicked, [this] { onNext(); });
        connect(agree_, &QCheckBox::toggled, [this] { refresh(); });
        go(0);
    }

    void go(int i) {
        stack_->setCurrentIndex(qBound(0, i, 3));
        refresh();
        if (i == 2) runInstall();
    }

private:
    void refresh() {
        const int i = stack_->currentIndex();
        for (int k = 0; k < (int)stepLabels_.size(); ++k)
            stepLabels_[k]->setStyleSheet(k == i ? QStringLiteral("color:#F8F4EE;font-weight:bold;") : QString());
        back_->setVisible(i == 1);
        cancel_->setVisible(i < 3);
        cancel_->setEnabled(i != 2);
        next_->setVisible(i != 2);
        next_->setText(i == 1 ? L("Cài đặt", "Install", "安装") : i == 3 ? L("Xong", "Done", "完成") : L("Tiếp", "Next", "下一步"));
        next_->setEnabled(i != 1 || agree_->isChecked());
    }

    void onNext() {
        const int i = stack_->currentIndex();
        if (i < 3) { go(i + 1); return; }
        const QString data = qEnvironmentVariable("XDG_DATA_HOME", QDir::homePath() + QStringLiteral("/.local/share"))
                             + QStringLiteral("/dhammakey/dhammakey-settings");
        if (ok_ && openPanel_->isChecked()) QProcess::startDetached(data, {});
        close();
    }

    void runInstall() {
        QProcess* p = new QProcess(this);
        p->setProcessChannelMode(QProcess::MergedChannels);
        connect(p, &QProcess::readyRead, [this, p] {
            log_->appendPlainText(QString::fromUtf8(p->readAll()).trimmed());
        });
        connect(p, QOverload<int, QProcess::ExitStatus>::of(&QProcess::finished), [this, p](int rc, QProcess::ExitStatus st) {
            ok_ = rc == 0 && st == QProcess::NormalExit;
            p->deleteLater();
            if (!ok_) {
                bar_->setRange(0, 1);
                bar_->setValue(0);
                status_->setText(L("Chưa cài xong. Dòng cuối của trình cài ở bên dưới.", "Installation did not finish. The last lines from the installer are below.", "安装未完成。安装程序的最后输出见下方。"));
                cancel_->setEnabled(true);
                cancel_->setText(L("Đóng", "Close", "关闭"));
                return;
            }
            const bool sys = !log_->toPlainText().contains(QStringLiteral("Còn một bước cần quyền quản trị"));
            done_->setText(L("Đổi kiểu gõ: Ctrl + Shift + Cách\nBật / tắt nhanh: Ctrl + `\n\n", "Switch input method: Ctrl + Shift + Space\nQuick on / off: Ctrl + `\n\n", "切换输入方式：Ctrl + Shift + 空格\n快速开关：Ctrl + `\n\n")
                           + (sys ? L("Nếu chưa thấy DhammaKey: Cài đặt → Bàn phím → Nguồn nhập → Thêm → "
                                      "Tiếng Việt → DhammaKey, rồi đăng xuất và đăng nhập lại.", "If DhammaKey does not appear: Settings → Keyboard → Input Sources → Add → Vietnamese → DhammaKey, then log out and log in again.",
                                      "如果没有看到 DhammaKey：设置 → 键盘 → 输入源 → 添加 → 越南语 → DhammaKey，然后注销并重新登录。")
                                  : L("Còn một bước cần quyền quản trị: chạy lệnh in ở trang trước "
                                      "(sudo bash install-system.sh …), rồi đăng xuất và đăng nhập lại.", "One step still needs administrator rights: run the command shown on the previous page (sudo bash install-system.sh …), then log out and log in again.",
                                      "还有一步需要管理员权限：运行上一页显示的命令（sudo bash install-system.sh …），然后注销并重新登录。")));
            go(3);
        });
        p->start(QStringLiteral("bash"), {pkg_ + QStringLiteral("/install.sh")});
    }

    QString pkg_;
    bool ok_ = false;
    std::vector<QLabel*> stepLabels_;
    QStackedWidget* stack_ = nullptr;
    QCheckBox* agree_ = nullptr;
    QCheckBox* openPanel_ = nullptr;
    QLabel* status_ = nullptr;
    QLabel* done_ = nullptr;
    QProgressBar* bar_ = nullptr;
    QPlainTextEdit* log_ = nullptr;
    QPushButton* back_ = nullptr;
    QPushButton* cancel_ = nullptr;
    QPushButton* next_ = nullptr;
};

static int runInstallWizard(int argc, char* argv[], const QString& pkg) {
    QApplication app(argc, argv);
    app.setStyle("Fusion");
    InstallWizard w(pkg);
    w.show();
    return app.exec();
}
#endif

int main(int argc, char* argv[]) {
#if defined(__APPLE__)
    for (int i = 1; i < argc; ++i)
        if (QString::fromLocal8Bit(argv[i]) == QStringLiteral("--register-input")) return dk_mac_register_input();
#endif
    for (int i = 1; i < argc; ++i) {
        if (QString::fromLocal8Bit(argv[i]) == QStringLiteral("--update")) {
            // Mở thẳng trang Cập nhật và kiểm tra ngay (mục "Kiểm tra cập nhật" ở menu bộ gõ)
            dkHighDpi();
            QApplication app(argc, argv);
            app.setStyle("Fusion");
            SettingsWindow w;
            w.applySkin(currentSkin());
            w.openPage(SettingsWindow::PAGE_UPDATE);
            w.show();
            w.checkUpdateNow();
            return app.exec();
        }
        if (QString::fromLocal8Bit(argv[i]) == QStringLiteral("--update-install")) {
            // Từ thông báo "Bấm để cập nhật": mở trang Cập nhật, kiểm tra và tải bộ cài ngay
            dkHighDpi();
            QApplication app(argc, argv);
            app.setStyle("Fusion");
            SettingsWindow w;
            w.applySkin(currentSkin());
            w.openPage(SettingsWindow::PAGE_UPDATE);
            w.show();
            w.autoInstall_ = true;
            w.checkUpdateNow();
            return app.exec();
        }
        if (QString::fromLocal8Bit(argv[i]) == QStringLiteral("--hud") && i + 1 < argc) {
            dkHighDpi(false);
            return hudToast(argc, argv, QString::fromLocal8Bit(argv[i + 1]).toInt());
        }
        if (QString::fromLocal8Bit(argv[i]) == QStringLiteral("--updates")) {
            dkHighDpi(false);
            return updateToast(argc, argv);
        }
        if (QString::fromLocal8Bit(argv[i]) == QStringLiteral("--about")) {
            dkHighDpi();
            QApplication::setHighDpiScaleFactorRoundingPolicy(Qt::HighDpiScaleFactorRoundingPolicy::PassThrough);
            return runAbout(argc, argv);
        }
        if (QString::fromLocal8Bit(argv[i]) == QStringLiteral("--hub")) {
            legacyHubAutostartOff();   // dòng tự chạy của Hub cũ: gỡ rồi thoát
            return 0;
        }
#if defined(Q_OS_LINUX)
        if (QString::fromLocal8Bit(argv[i]) == QStringLiteral("--install") && i + 1 < argc) {
            dkHighDpi();
            return runInstallWizard(argc, argv, QString::fromLocal8Bit(argv[i + 1]));
        }
#endif
        if (QString::fromLocal8Bit(argv[i]) == QStringLiteral("--convert")) {
            dkHighDpi();
            return runConvert(argc, argv);
        }
        if (QString::fromLocal8Bit(argv[i]) == QStringLiteral("--silent-update")) return silentPatchUpdate(argc, argv);
        if (QString::fromLocal8Bit(argv[i]) == QStringLiteral("--patch-update")) return silentPatchUpdate(argc, argv, false);
        if (QString::fromLocal8Bit(argv[i]) == QStringLiteral("--check-update")) {
            dkHighDpi(false);
            return silentUpdateCheck(argc, argv);
        }
    }
#ifdef _WIN32
    // Chỉ mở một cửa sổ: nếu đã mở rồi thì đưa nó lên trước
    HANDLE mutex = CreateMutexW(nullptr, TRUE, L"Local\\DhammaKeySettings");
    if (mutex && GetLastError() == ERROR_ALREADY_EXISTS) {
        HWND w = FindWindowW(nullptr, L"Bảng điều khiển DhammaKey");
        if (w) {
            ShowWindow(w, SW_RESTORE);
            SetForegroundWindow(w);
        }
        return 0;
    }
#endif
    dkHighDpi();
    QApplication::setHighDpiScaleFactorRoundingPolicy(Qt::HighDpiScaleFactorRoundingPolicy::PassThrough);
    QApplication app(argc, argv);
    app.setStyle("Fusion");

#ifndef _WIN32
    // macOS/Linux: chỉ một Bảng điều khiển. Lần mở thứ hai nhắn cho bản đang chạy "hiện lên" rồi thoát
    //.
    bool preview = false;
    for (int i = 1; i < argc; ++i) {
        const QString a = QString::fromLocal8Bit(argv[i]);
        if (a == QStringLiteral("--shots") || a == QStringLiteral("--strings")) preview = true;
    }
    const QString sockName = QStringLiteral("dhammakey-settings-%1").arg(QString::fromLocal8Bit(qgetenv("USER")));
    QLocalServer* single = nullptr;
    if (!preview) {
        QLocalSocket probe;
        probe.connectToServer(sockName);
        if (probe.waitForConnected(400)) {
            probe.write("show"); probe.waitForBytesWritten(400);
            return 0;
        }
        QLocalServer::removeServer(sockName);   // ổ cắm mồ côi của lần chạy trước bị tắt đột ngột
        single = new QLocalServer(&app);
        single->listen(sockName);
    }
#endif
    SettingsWindow w;
    w.applySkin(currentSkin());
    w.show();
    w.raise();
    w.activateWindow();
#ifndef _WIN32
    if (single)
        QObject::connect(single, &QLocalServer::newConnection, &w, [single, &w] {
            while (QLocalSocket* c = single->nextPendingConnection()) { c->deleteLater(); }
            w.setWindowState((w.windowState() & ~Qt::WindowMinimized) | Qt::WindowActive);
            w.show(); w.raise(); w.activateWindow();
        });
#endif
    // Soạn bảng dịch: DhammaKeySettings --strings <tệp> ghi mọi chuỗi tiếng Việt của các trang (mỗi dòng một chuỗi, \n thành \\n)
    for (int i = 1; i + 1 < argc; ++i)
        if (QString::fromLocal8Bit(argv[i]) == QStringLiteral("--strings")) {
            QStringList all;
            w.dumpStrings(&all);
            QFile out(QString::fromLocal8Bit(argv[i + 1]));
            if (out.open(QIODevice::WriteOnly | QIODevice::Truncate)) {
                for (QString s : all) {
                    s.replace(QLatin1Char('\n'), QStringLiteral("\\n"));
                    out.write(s.toUtf8() + "\n");
                }
            }
            return 0;
        }
    // --en: xem trước giao diện tiếng Anh khi chụp ảnh
    for (int i = 1; i < argc; ++i)
        if (QString::fromLocal8Bit(argv[i]) == QStringLiteral("--en")) {
            store::set(L"UiLang", 1);
            w.retranslateNav();
        }
    // --ui <số>: xem trước một ngôn ngữ giao diện khi chụp ảnh (0–7)
    for (int i = 1; i + 1 < argc; ++i)
        if (QString::fromLocal8Bit(argv[i]) == QStringLiteral("--ui")) {
            store::set(L"UiLang", QString::fromLocal8Bit(argv[i + 1]).toInt());
            w.applySkin(currentSkin());
            w.retranslateNav();
        }
    // Chụp ảnh từng trang để xem trước giao diện: DhammaKeySettings --shots <thư mục> [skin]
    for (int i = 1; i + 1 < argc; ++i)
        if (QString::fromLocal8Bit(argv[i]) == QStringLiteral("--shots")) {
            const QString dir = QString::fromLocal8Bit(argv[i + 1]);
            if (i + 2 < argc) w.applySkin(QString::fromLocal8Bit(argv[i + 2]).toInt());
            QDir().mkpath(dir);
            for (int p = 0; p < SettingsWindow::PAGE_COUNT; ++p) {
                w.openPage(p);
                qApp->processEvents();
                w.grab().save(QStringLiteral("%1/page%2.png").arg(dir).arg(p));
            }
            w.openPage(SettingsWindow::PAGE_LANGUAGES);
            for (int p = 1; p < SettingsWindow::LANG_COUNT; ++p) {
                w.openLanguage(p);
                qApp->processEvents();
                w.grab().save(QStringLiteral("%1/page%2-%3.png").arg(dir).arg(SettingsWindow::PAGE_LANGUAGES).arg(p));
            }
            return 0;
        }
#ifdef _WIN32
    w.applySkin(currentSkin());  // lần nữa sau khi cửa sổ đã có trên màn hình (thanh tiêu đề tối)
#endif
    return app.exec();
}

#include "main.moc"
