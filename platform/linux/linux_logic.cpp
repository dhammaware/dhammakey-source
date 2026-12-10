/*
 * SPDX-FileCopyrightText: 2026 Ujudhammo
 * SPDX-License-Identifier: PolyForm-Noncommercial-1.0.0
 * Copyright (C) 2026 Ujudhammo. See LICENSE.
 */
#include "linux_logic.hpp"
#include <cctype>
#include "dhammakey_pali_keys.h"
#include "dk_store.hpp"

namespace dklinux {
namespace {
const uint32_t XK_BackSpace = 0xff08, XK_Tab = 0xff09, XK_Return = 0xff0d, XK_Escape = 0xff1b, XK_Delete = 0xffff,
               XK_Alt_L = 0xffe9, XK_Alt_R = 0xffea, XK_ISO_Level3 = 0xfe03, XK_ISO_Left_Tab = 0xfe20, XK_KP_Enter = 0xff8d;
std::string utf8(uint32_t c) {
    std::string s;
    if (c < 0x80) s += (char)c;
    else if (c < 0x800) { s += (char)(0xC0 | c >> 6); s += (char)(0x80 | (c & 63)); }
    else if (c < 0x10000) { s += (char)(0xE0 | c >> 12); s += (char)(0x80 | ((c >> 6) & 63)); s += (char)(0x80 | (c & 63)); }
    else { s += (char)(0xF0 | c >> 18); s += (char)(0x80 | ((c >> 12) & 63)); s += (char)(0x80 | ((c >> 6) & 63)); s += (char)(0x80 | (c & 63)); }
    return s;
}
// Chữ cái theo VỊ TRÍ phím (mã evdev, như IBus gửi), không phụ thuộc bố cục bàn phím
char letterFromKeycode(uint32_t kc) {
    static const struct { uint32_t k; char c; } t[] = {
        {16,'q'},{17,'w'},{18,'e'},{19,'r'},{20,'t'},{21,'y'},{22,'u'},{23,'i'},{24,'o'},{25,'p'},
        {30,'a'},{31,'s'},{32,'d'},{33,'f'},{34,'g'},{35,'h'},{36,'j'},{37,'k'},{38,'l'},
        {44,'z'},{45,'x'},{46,'c'},{47,'v'},{48,'b'},{49,'n'},{50,'m'}};
    for (auto& e : t) if (e.k == kc) return e.c;
    return 0;
}
bool isAltLetter(char lo) { for (int i = 0; i < DK_PALI_ALT_COUNT; ++i) if (kDkPaliAltKeys[i].key == lo) return true; return false; }
bool isViet(int m) { return m != DK_METHOD_OFF && m != DK_METHOD_PALI_VELTHUIS; }
}  // namespace

Logic::Logic() : eng_(dk_engine_new()) { loadSettings(); }
Logic::~Logic() { dk_engine_free(eng_); }

void Logic::loadSettings() {
    auto m = dkstore::load();
    auto g = [&](const char* k, int d) { auto it = m.find(k); return it == m.end() ? d : it->second; };
    dk_set_option(eng_, DK_OPT_METHOD, g("Method", DK_METHOD_TELEX));
    dk_set_option(eng_, DK_OPT_TONE_NEW_STYLE, g("ToneNewStyle", 0));
    dk_set_option(eng_, DK_OPT_SPELL_CHECK, g("SpellCheck", 1));
    dk_set_option(eng_, DK_OPT_W_TO_U, g("WToU", 1));
    dk_set_option(eng_, DK_OPT_CHARSET, g("Charset", g("OutputCombining", 0) ? DK_CHARSET_UNICODE_COMBINING : DK_CHARSET_UNICODE));
    dk_set_option(eng_, DK_OPT_PALI_M_DOT_ABOVE, g("PaliMDotAbove", 0));
    lastMethod_ = g("LastVietMethod", DK_METHOD_TELEX);
    if (!isViet(lastMethod_)) lastMethod_ = DK_METHOD_TELEX;
    gPass_ = g("PasswordGuard", 1) != 0; gUrl_ = g("UrlGuard", 1) != 0;
    gConsole_ = g("ConsoleGuard", 1) != 0; gAscii_ = g("AsciiFieldGuard", 1) != 0;
}

int Logic::method() const { return dk_get_option(eng_, DK_OPT_METHOD); }

bool Logic::guarded() const {
    switch (purpose_) {
        case PASSWORD: case PIN: return gPass_;
        case URL: return gUrl_;
        case EMAIL: case NUMBER: case DIGITS: case PHONE: return gAscii_;
        case TERMINAL: return gConsole_;
        default: return false;
    }
}

void Logic::reset() { dk_reset(eng_); composing_ = false; }

Result Logic::consume(const dk_result& r) {
    Result o; o.handled = true; o.preedit = r.preedit ? r.preedit : ""; o.preeditChanged = true;
    composing_ = !o.preedit.empty();
    return o;
}

Result Logic::commitNow() {
    Result o;
    if (!composing_) { dk_reset(eng_); return o; }
    dk_result c; dk_commit(eng_, &c);
    o.commit = c.preedit ? c.preedit : ""; o.preeditChanged = true; composing_ = false; dk_reset(eng_);
    return o;
}

Result Logic::setMethod(int m) {
    Result o = commitNow();
    int old = method();
    dk_set_option(eng_, DK_OPT_METHOD, m);
    if (isViet(m)) lastMethod_ = m;
    dkstore::set("Method", m); dkstore::set("LastVietMethod", lastMethod_);
    o.methodChanged = m != old;
    return o;
}

Result Logic::key(uint32_t keyval, uint32_t keycode, uint32_t state) {
    Result none;
    // Phím Alt (phải, AltGr hoặc trái) giữ/nhả: IBus không cho biết Alt nào đang giữ, nên nhớ lúc phím này được
    // bấm. Alt trái cũng gõ Pāli từ 10/12/2026 (biến rightAlt_ giữ tên cũ, nay nghĩa là "một phím Alt đang giữ").
    if (keyval == XK_Alt_R || keyval == XK_Alt_L || keyval == XK_ISO_Level3) { rightAlt_ = !(state & RELEASE); return none; }
    if (state & RELEASE) return none;
    const bool ctrl = state & CONTROL, shift = state & SHIFT, caps = state & LOCK;

    // Chuyển kiểu gõ: Ctrl+Shift+Cách hoặc Ctrl+` (Việt ↔ Anh); Ctrl+Shift+P (Pāli)
    if (ctrl && !(state & (ALT | SUPER))) {
        bool sp = shift && keyval == 0x20, grave = !shift && (keyval == '`' || keyval == '~' || keycode == 41);
        if (sp || grave) { Result r = setMethod(method() == DK_METHOD_OFF ? lastMethod_ : DK_METHOD_OFF); r.handled = true; return r; }
        if (shift && (keyval == 'P' || keyval == 'p' || keycode == 25)) {
            Result r = setMethod(method() == DK_METHOD_PALI_VELTHUIS ? lastMethod_ : DK_METHOD_PALI_VELTHUIS); r.handled = true; return r;
        }
    }
    if (method() == DK_METHOD_OFF) return none;
    if (guarded()) { Result r = commitNow(); return r; }          // ô mật khẩu…: phím đi thẳng
    if (ctrl || (state & (ALT | SUPER)) ) {
        // Phím tắt của hệ thống/ứng dụng. Riêng Alt (trái hoặc phải) + chữ Pāli (xử lý bên dưới)
        if (!(rightAlt_ && !ctrl && !(state & SUPER))) return commitNow();
    }

    uint32_t ch = 0, fl = 0;
    if (rightAlt_ && !ctrl) {
        char lo = letterFromKeycode(keycode);
        if (!lo && keyval < 128 && isalpha((int)keyval)) lo = (char)tolower((int)keyval);
        if (!lo || !isAltLetter(lo)) return commitNow();
        bool upper = shift != caps;
        ch = upper ? (uint32_t)(lo - 32) : (uint32_t)lo; fl = DK_FLAG_ALTGR;
    } else if (keyval == XK_BackSpace) {
        ch = DK_KEY_BACKSPACE;
    } else if (keyval == XK_Tab || keyval == XK_ISO_Left_Tab || keyval == XK_Return || keyval == XK_KP_Enter ||
               keyval == XK_Escape || keyval == XK_Delete || (keyval >= 0xff00 && keyval <= 0xffff) || (keyval >= 0xfe00 && keyval < 0xff00)) {
        return commitNow();                                       // Enter, Tab, Esc, mũi tên, phím chức năng…
    } else if (keyval >= 0x20 && keyval < 0x7f) {
        ch = keyval;
    } else if (keyval >= 0xa0 && keyval <= 0xff) {
        ch = keyval;
    } else if (keyval >= 0x01000000 && keyval <= 0x0110ffff) {
        ch = keyval - 0x01000000;
    } else {
        return commitNow();
    }

    const bool letter = ch < 128 && isalpha((int)ch);
    const bool paliMark = method() == DK_METHOD_PALI_VELTHUIS && (ch == '"' || ch == '~' || ch == '.');
    if (!composing_ && ch != DK_KEY_BACKSPACE && !letter && !paliMark && !(fl & DK_FLAG_ALTGR)) {
        dk_result probe; dk_process_key(eng_, ch, fl, &probe);      // VNI/VIQR dùng số và dấu câu làm phím dấu
        if (probe.consumed) return consume(probe);
        dk_reset(eng_); return none;
    }
    if (!composing_ && ch == DK_KEY_BACKSPACE) return none;

    dk_result r; dk_process_key(eng_, ch, fl, &r);
    if (r.consumed) return consume(r);

    // Phím không thuộc bộ gõ: chốt từ đang soạn rồi cho phím đi tiếp
    std::string word;
    if (r.commit && r.preedit) word = r.preedit;
    else if (composing_) { dk_result c; dk_commit(eng_, &c); word = c.preedit ? c.preedit : ""; }
    Result o;
    if (ch != DK_KEY_BACKSPACE && ch >= 0x20 && ch != 0x7f) {      // ký tự thường: chốt luôn cả từ lẫn ký tự
        o.handled = true; o.commit = word + utf8(ch); o.preeditChanged = composing_;
        composing_ = false; dk_reset(eng_); return o;
    }
    o.commit = word; o.preeditChanged = composing_; composing_ = false; dk_reset(eng_);
    return o;                                                       // handled=false: Backspace… trả lại ứng dụng
}

}  // namespace dklinux
