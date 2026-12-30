/*
 * SPDX-FileCopyrightText: 2026 Devamanussānaṃ
 * SPDX-License-Identifier: PolyForm-Noncommercial-1.0.0
 * Copyright (C) 2026 Devamanussānaṃ. See LICENSE.
 */
#include "linux_logic.hpp"
#include <fstream>
#include <iterator>
#include <unistd.h>
#include <cctype>
#include <cstdlib>
#include <chrono>
#include "dhammakey_pali_keys.h"
#include "dk_store.hpp"

namespace dklinux {
namespace {
const uint32_t XK_BackSpace = 0xff08, XK_Tab = 0xff09, XK_Return = 0xff0d, XK_Escape = 0xff1b, XK_Delete = 0xffff,
               XK_Alt_L = 0xffe9, XK_Alt_R = 0xffea, XK_ISO_Level3 = 0xfe03, XK_ISO_Left_Tab = 0xfe20, XK_KP_Enter = 0xff8d,
               XK_Page_Up = 0xff55, XK_Page_Down = 0xff56, XK_KP_1 = 0xffb1;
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
bool isViet(int m) { return dk_method_is_viet(m); }
long long nowMs() { return std::chrono::duration_cast<std::chrono::milliseconds>(std::chrono::steady_clock::now().time_since_epoch()).count(); }
}  // namespace

Logic::Logic() : eng_(dk_engine_new()) { loadSettings(); }
Logic::~Logic() { if (han_) dk_han_close(han_); dk_engine_free(eng_); }

// Bảng dữ liệu han.bin nằm cạnh tệp chạy của bộ gõ (gói cài chép vào bin/). DK_HAN_DATA đổi chỗ, dùng khi thử.
static std::string hanDataPath() {
    if (const char* e = getenv("DK_HAN_DATA")) return e;
    char exe[4096];
    ssize_t n = readlink("/proc/self/exe", exe, sizeof exe - 1);
    if (n <= 0) return "";
    std::string p(exe, (size_t)n);
    return p.substr(0, p.rfind('/') + 1) + "han.bin";
}

bool Logic::hanEnsure() {
    if (han_) return true;
    std::ifstream f(hanDataPath(), std::ios::binary);
    if (!f) return false;
    hanData_.assign(std::istreambuf_iterator<char>(f), std::istreambuf_iterator<char>());
    if (hanData_.empty()) return false;
    han_ = dk_han_open(hanData_.data(), hanData_.size());
    if (han_) dk_han_set_option(han_, DK_HAN_OPT_TRADITIONAL, hanTrad_ ? 1 : 0);
    return han_ != nullptr;
}

bool Logic::hanAvailable() { return hanBeta_ && hanEnsure(); }
bool Logic::hanComposing() const { return han_ && *dk_han_preedit(han_) != '\0'; }

Result Logic::hanState() {
    Result o; o.handled = true; o.preeditChanged = true; o.candidatesChanged = true;
    o.preedit = dk_han_preedit(han_);
    for (int i = 0; i < dk_han_candidate_count(han_); ++i) o.candidates.push_back(dk_han_candidate(han_, i));
    o.page = dk_han_page(han_); o.pages = dk_han_page_total(han_);
    return o;
}

Result Logic::hanSelect(int index) {
    Result none;
    if (!hanComposing() || index < 0 || index >= dk_han_candidate_count(han_)) return none;
    dk_han_result r;
    if (!dk_han_select(han_, index, &r) || !r.consumed) return none;
    std::string commit = r.commit;                 // sao chép trước khi gọi tiếp
    Result o = hanState();                         // chọn một phần thì còn chữ la-tinh ở lại
    o.commit = commit;
    return o;
}

Result Logic::hanFlip(int delta) {
    Result none;
    if (!hanComposing() || !dk_han_flip(han_, delta)) return none;
    return hanState();
}

Result Logic::hanCommitRaw() {
    Result o;
    if (!hanComposing()) return o;
    dk_han_result r;
    if (dk_han_commit_raw(han_, &r) && r.consumed) o.commit = r.commit;
    o.preeditChanged = o.candidatesChanged = true;
    dk_han_reset(han_);
    return o;
}

// Phím khi đang ở kiểu Hán, theo đúng bản Windows.
Result Logic::hanKey(uint32_t keyval, uint32_t state) {
    Result none;
    const bool mod = state & (CONTROL | ALT | SUPER);
    const bool letter = keyval < 128 && isalpha((int)keyval);
    if (keyval >= 0xffe1 && keyval <= 0xffee) return none;        // Shift, Ctrl, Caps… đứng một mình
    const bool printable = keyval >= 0x20 && keyval < 0x7f;
    if (!hanComposing()) {
        if (composing_ && (mod || !letter) && !(printable && !mod && dk_han_is_punct(han_, keyval)))
            return commitNow();                                   // chữ Pāli đang soạn: chốt, phím đi tiếp
        if (!mod && !letter && hanEnsure()) {                     // chưa gõ pinyin: dấu câu tiếng Hoa
            if (printable && dk_han_is_punct(han_, keyval)) {
                Result o = commitNow(); o.handled = true; o.commit += dk_han_punct(han_, keyval); return o;
            }
            dk_han_note(han_, keyval);                            // phím đi thẳng (sau chữ số thì giữ . , :)
        }
        if (mod || !letter || !hanEnsure()) return none;          // chưa gõ gì: chỉ nhận chữ cái
        Result before = commitNow();                              // chữ đang soạn dở: chốt trước
        dk_han_result r; dk_han_key(han_, keyval, &r);
        Result o = hanState(); o.commit = before.commit; return o;
    }
    if (!mod) {
        dk_han_result r;
        if (printable && !letter && keyval != '\'' && keyval != '-' && keyval != '=' && dk_han_is_punct(han_, keyval)) {
            dk_han_commit_first(han_, &r);                        // dấu câu: chốt chữ đầu rồi chèn dấu
            const std::string text = r.commit;
            Result o = hanState(); o.commit = text + dk_han_punct(han_, keyval); return o;
        }
        switch (keyval) {
            case XK_Escape: { dk_han_reset(han_); return hanState(); }
            case XK_Return: case XK_KP_Enter: { Result o = hanCommitRaw(); o.handled = true; return o; }
            case 0x20: {
                if (dk_han_candidate_count(han_) > 0) return hanSelect(0);
                return hanCommitRaw();                            // handled=false: dấu cách đi tiếp
            }
            case XK_Page_Up: case '-': { Result o = hanFlip(-1); o.handled = true; return o; }
            case XK_Page_Down: case '=': { Result o = hanFlip(+1); o.handled = true; return o; }
            case XK_BackSpace: { dk_han_key(han_, DK_KEY_BACKSPACE, &r); return hanState(); }
        }
        int d = -1;
        if (keyval >= '1' && keyval <= '9') d = (int)keyval - '1';
        else if (keyval >= XK_KP_1 && keyval <= XK_KP_1 + 8) d = (int)(keyval - XK_KP_1);
        if (d >= 0) {
            if (d < dk_han_candidate_count(han_)) return hanSelect(d);
            Result o; o.handled = true; return o;                 // số ngoài danh sách: bỏ qua
        }
        if (letter || keyval == '\'') { dk_han_key(han_, keyval, &r); return hanState(); }
    }
    return hanCommitRaw();                                        // phím khác: chốt chữ la-tinh, phím đi tiếp
}

void Logic::loadSettings() {
    auto m = dkstore::load();
    auto g = [&](const char* k, int d) { auto it = m.find(k); return it == m.end() ? d : it->second; };
    dk_set_option(eng_, DK_OPT_TONE_NEW_STYLE, g("ToneNewStyle", 0));
    dk_set_option(eng_, DK_OPT_SPELL_CHECK, g("SpellCheck", 1));
    dk_set_option(eng_, DK_OPT_W_TO_U, g("WToU", 1));
    dk_set_option(eng_, DK_OPT_CHARSET, g("Charset", g("OutputCombining", 0) ? DK_CHARSET_UNICODE_COMBINING : DK_CHARSET_UNICODE));
    dk_set_option(eng_, DK_OPT_PALI_M_DOT_ABOVE, g("PaliMDotAbove", 0));
    lastMethod_ = g("LastVietMethod", DK_METHOD_TELEX);
    if (!isViet(lastMethod_)) lastMethod_ = DK_METHOD_TELEX;
    lastOn_ = g("LastOnMethod", lastMethod_);
    hanBeta_ = g("HanBeta", 0) != 0;
    vietOn_ = g("VietOff", 0) == 0;
    paliOn_ = g("PaliOff", 0) == 0;
    hanTrad_ = g("HanTraditional", 0) != 0;
    // Kiểu Hán (5): lõi Việt không nhận số này nên giữ kiểu Việt cuối; việc gõ Hán do mô-đun Hán lo.
    const int method = g("Method", DK_METHOD_TELEX);
    hanOn_ = method == DK_METHOD_HAN_PINYIN && hanBeta_ && hanEnsure();
    if (han_) dk_han_set_option(han_, DK_HAN_OPT_TRADITIONAL, hanTrad_ ? 1 : 0);
    dk_set_option(eng_, DK_OPT_METHOD, method == DK_METHOD_HAN_PINYIN ? lastMethod_ : method);
    gPass_ = g("PasswordGuard", 1) != 0; gUrl_ = g("UrlGuard", 1) != 0;
    gConsole_ = g("ConsoleGuard", 1) != 0; gAscii_ = g("AsciiFieldGuard", 1) != 0;
}

int Logic::method() const { return hanOn_ ? DK_METHOD_HAN_PINYIN : dk_get_option(eng_, DK_OPT_METHOD); }

bool Logic::guarded() const {
    switch (purpose_) {
        case PASSWORD: case PIN: return gPass_;
        case URL: return gUrl_;
        case EMAIL: case NUMBER: case DIGITS: case PHONE: return gAscii_;
        case TERMINAL: return gConsole_;
        default: return false;
    }
}

void Logic::reset() { dk_reset(eng_); composing_ = false; if (han_) dk_han_reset(han_); }

Result Logic::consume(const dk_result& r) {
    Result o; o.handled = true; o.preedit = r.preedit ? r.preedit : ""; o.preeditChanged = true;
    composing_ = !o.preedit.empty();
    return o;
}

Result Logic::commitNow() {
    if (hanComposing()) return hanCommitRaw();
    Result o;
    if (!composing_) { dk_reset(eng_); return o; }
    dk_result c; dk_commit(eng_, &c);
    o.commit = c.preedit ? c.preedit : ""; o.preeditChanged = true; composing_ = false; dk_reset(eng_);
    return o;
}

void Logic::setHanTraditional(bool on) {
    hanTrad_ = on;
    if (han_) dk_han_set_option(han_, DK_HAN_OPT_TRADITIONAL, on ? 1 : 0);
    dkstore::set("HanTraditional", on ? 1 : 0);
}

Result Logic::setMethod(int m) {
    if (m == DK_METHOD_HAN_PINYIN && !hanAvailable()) return Result();   // chưa bật thử nghiệm, hoặc thiếu bảng
    Result o = commitNow();
    int old = method();
    hanOn_ = m == DK_METHOD_HAN_PINYIN;
    hanAscii_ = false;
    dk_set_option(eng_, DK_OPT_METHOD, hanOn_ ? lastMethod_ : m);
    if (isViet(m)) lastMethod_ = m;
    if (m == DK_METHOD_OFF && old != DK_METHOD_OFF) { lastOn_ = old; dkstore::set("LastOnMethod", old); }
    dkstore::set("Method", m); dkstore::set("LastVietMethod", lastMethod_);
    o.methodChanged = m != old;
    return o;
}

Result Logic::key(uint32_t keyval, uint32_t keycode, uint32_t state) {
    Result none;
    // Phím Alt (phải, AltGr hoặc trái) giữ/nhả: IBus không cho biết Alt nào đang giữ, nên nhớ lúc phím này được
    // bấm. Alt trái cũng gõ Pāli từ 10/12/2026 (biến rightAlt_ giữ tên cũ, nay nghĩa là "một phím Alt đang giữ").
    if (keyval == XK_Alt_R || keyval == XK_Alt_L || keyval == XK_ISO_Level3) { rightAlt_ = !(state & RELEASE); shiftAt_ = 0; return none; }
    // Kiểu Hán: nhấn rồi nhả riêng Shift (dưới nửa giây) để đổi Trung / Anh
    if ((keyval == 0xffe1 || keyval == 0xffe2) && hanOn_) {
        if (!(state & RELEASE)) { shiftAt_ = state & (CONTROL | ALT | SUPER) ? 0 : nowMs(); return none; }
        if (!shiftAt_ || nowMs() - shiftAt_ >= 500) return none;
        shiftAt_ = 0;
        Result r = hanComposing() ? hanCommitRaw() : Result();
        r.handled = false;
        hanAscii_ = !hanAscii_;
        r.hud = hanAscii_ ? DK_METHOD_OFF : DK_METHOD_HAN_PINYIN;
        return r;
    }
    if (state & RELEASE) return none;
    shiftAt_ = 0;
    const bool ctrl = state & CONTROL, shift = state & SHIFT, caps = state & LOCK;

    // Đổi kiểu gõ: Ctrl+Shift+Cách xoay vòng; Ctrl+` bật/tắt kiểu đang gõ; Ctrl+Shift+P (Pāli)
    if (ctrl && !(state & (ALT | SUPER))) {
        bool sp = shift && keyval == 0x20, grave = !shift && (keyval == '`' || keyval == '~' || keycode == 41);
        if (sp) { Result r = setMethod(dk_method_next_enabled(method(), lastMethod_, hanAvailable() ? 1 : 0, vietOn_, paliOn_)); r.handled = true; return r; }
        if (grave) {
            int back = lastOn_ == DK_METHOD_OFF || (lastOn_ == DK_METHOD_HAN_PINYIN && !hanAvailable()) ? lastMethod_ : lastOn_;
            Result r = setMethod(method() == DK_METHOD_OFF ? back : DK_METHOD_OFF); r.handled = true; return r;
        }
        if (shift && (keyval == 'P' || keyval == 'p' || keycode == 25)) {
            Result r = setMethod(method() == DK_METHOD_PALI_VELTHUIS ? lastMethod_ : DK_METHOD_PALI_VELTHUIS); r.handled = true; return r;
        }
    }
    if (method() == DK_METHOD_OFF) return none;
    if (guarded()) { Result r = commitNow(); return r; }          // ô mật khẩu…: phím đi thẳng
    if (hanOn_) {
        // Alt + chữ Pāli vẫn dùng được trong kiểu Hán (như bản Windows): chốt pinyin rồi để lõi gõ chữ Pāli
        char lo = letterFromKeycode(keycode);
        if (!lo && keyval < 128 && isalpha((int)keyval)) lo = (char)tolower((int)keyval);
        if (!(rightAlt_ && !ctrl && !(state & SUPER) && lo && isAltLetter(lo)))
            return hanAscii_ && !composing_ ? none : hanKey(keyval, state);
        Result o = hanComposing() ? hanCommitRaw() : Result();
        dk_result p; dk_process_key(eng_, shift != caps ? (uint32_t)(lo - 32) : (uint32_t)lo, DK_FLAG_ALTGR, &p);
        Result pali = consume(p);
        o.handled = true; o.preedit = pali.preedit; o.preeditChanged = true;
        return o;
    }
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
