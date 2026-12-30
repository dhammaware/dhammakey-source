/*
 * SPDX-FileCopyrightText: 2026 Devamanussānaṃ
 * SPDX-License-Identifier: PolyForm-Noncommercial-1.0.0
 * Copyright (C) 2026 Devamanussānaṃ. See LICENSE.
 */
#include "linux_logic.hpp"
#include "dk_store.hpp"
#include <cstdio>
#include <cstdlib>
using namespace dklinux;
static int fails = 0;
#define CHECK(c) do { if (!(c)) { printf("SAI dòng %d: %s\n", __LINE__, #c); ++fails; } } while (0)
// Gõ một chuỗi ASCII; trả chữ hiện ra (đã chốt + đang soạn), mô phỏng ô nhập
static std::string typeStr(Logic& L, const std::string& s, std::string* out = nullptr) {
    std::string text, pre;
    for (char c : s) {
        uint32_t st = (c >= 'A' && c <= 'Z') ? (uint32_t)SHIFT : 0u;
        Result r = L.key((uint32_t)c, 0, st);
        text += r.commit; if (r.preeditChanged) pre = r.preedit;
        if (!r.handled) { text += pre; pre.clear(); L.reset(); text += c; }
        else if (!r.commit.empty()) pre.clear();
    }
    if (out) *out = pre;
    return text + pre;
}
int main() {
    char tmpl[] = "/tmp/dkcfgXXXXXX"; setenv("XDG_CONFIG_HOME", mkdtemp(tmpl), 1);
    Logic L;
    CHECK(L.method() == DK_METHOD_TELEX);
    CHECK(typeStr(L, "Vieejt nam ") == "Việt nam ");
    CHECK(typeStr(L, "Dhamma") == "Dhamma");
    // Ctrl+Shift+Space xoay vòng Việt → Pāli → Anh → Việt (chưa bật tiếng Hoa thì bỏ qua Hoa)
    Result r = L.key(0x20, 65, CONTROL | SHIFT);
    CHECK(r.handled && r.methodChanged && L.method() == DK_METHOD_PALI_VELTHUIS);
    r = L.key(0x20, 65, CONTROL | SHIFT); CHECK(r.handled && L.method() == DK_METHOD_OFF);
    CHECK(typeStr(L, "Vieejt") == "Vieejt");
    r = L.key(0x20, 65, CONTROL | SHIFT); CHECK(r.handled && L.method() == DK_METHOD_TELEX);
    r = L.key('`', 41, CONTROL); CHECK(r.handled && L.method() == DK_METHOD_OFF);   // Ctrl+`: bật/tắt
    L.key('`', 41, CONTROL); CHECK(L.method() == DK_METHOD_TELEX);
    L.key('P', 25, CONTROL | SHIFT); L.key('`', 41, CONTROL); CHECK(L.method() == DK_METHOD_OFF);
    L.key('`', 41, CONTROL); CHECK(L.method() == DK_METHOD_PALI_VELTHUIS);           // về đúng Pāli
    L.key('P', 25, CONTROL | SHIFT); CHECK(L.method() == DK_METHOD_TELEX);
    CHECK(dkstore::get("Method", -1) == DK_METHOD_TELEX);                              // đã lưu
    // Tắt một ngôn ngữ ở Bảng điều khiển thì vòng xoay bỏ qua; tiếng Anh luôn còn
    CHECK(dk_method_next_enabled(DK_METHOD_TELEX, DK_METHOD_TELEX, 0, 1, 0) == DK_METHOD_OFF);
    CHECK(dk_method_next_enabled(DK_METHOD_OFF, DK_METHOD_VNI, 0, 0, 1) == DK_METHOD_PALI_VELTHUIS);
    CHECK(dk_method_next_enabled(DK_METHOD_PALI_VELTHUIS, DK_METHOD_TELEX, 1, 0, 1) == DK_METHOD_HAN_PINYIN);
    CHECK(dk_method_next_enabled(DK_METHOD_OFF, DK_METHOD_TELEX, 0, 0, 0) == DK_METHOD_OFF);
    // Ctrl+Shift+P: Pāli
    L.key('P', 25, CONTROL | SHIFT); CHECK(L.method() == DK_METHOD_PALI_VELTHUIS);
    CHECK(typeStr(L, "bhikkhu") == "bhikkhu");
    L.key('P', 25, CONTROL | SHIFT); CHECK(L.method() == DK_METHOD_TELEX);
    // Alt phải + a → ā ; Alt phải + m → ṃ
    L.key(0xffea, 108, 0);                      // bấm Alt_R
    r = L.key('a', 30, ALT); CHECK(r.handled && r.preedit == "ā");
    L.key(0xffea, 108, RELEASE);
    L.reset();
    // Alt trái + chữ Pāli (10/12/2026): giống Alt phải
    L.key(0xffe9, 64, 0);                       // bấm Alt_L
    r = L.key('a', 30, ALT); CHECK(r.handled && r.preedit == "ā");
    L.key(0xffe9, 64, RELEASE);
    L.reset();
    // Chưa bấm phím Alt nào (không có sự kiện Alt) mà có cờ ALT + chữ: phím tắt ứng dụng, đi thẳng
    r = L.key('f', 33, ALT); CHECK(!r.handled && r.commit.empty());
    // Ctrl+C: đi thẳng
    r = L.key('c', 46, CONTROL); CHECK(!r.handled);
    // Ô mật khẩu: gõ nguyên chữ (Telex "aa" không thành â)
    L.setPurpose(PASSWORD);
    r = L.key('a', 30, 0); CHECK(!r.handled);
    r = L.key('a', 30, 0); CHECK(!r.handled);
    L.setPurpose(TERMINAL); CHECK(L.guarded());
    L.setPurpose(FREE); CHECK(!L.guarded());
    CHECK(typeStr(L, "aa") == "â");
    // Tắt công tắc PasswordGuard thì ô mật khẩu gõ dấu
    dkstore::set("PasswordGuard", 0); L.loadSettings(); L.setPurpose(PASSWORD); CHECK(!L.guarded());
    // Enter chốt từ
    L.setPurpose(FREE); L.reset();
    L.key('v', 47, 0); L.key('i', 23, 0); r = L.key(0xff0d, 28, 0);
    CHECK(!r.handled && r.commit == "vi");
    // Kiểu Hán (Beta): chưa bật thử nghiệm thì không vào được; bật rồi thì gõ pinyin, chọn chữ
    setenv("DK_HAN_DATA", DK_HAN_FIXTURE, 1);
    Logic H; H.setMethod(DK_METHOD_TELEX);
    H.setMethod(DK_METHOD_HAN_PINYIN); CHECK(H.method() == DK_METHOD_TELEX);
    dkstore::set("HanBeta", 1); H.loadSettings(); CHECK(H.hanAvailable());
    H.setMethod(DK_METHOD_HAN_PINYIN); CHECK(H.method() == DK_METHOD_HAN_PINYIN);
    for (char ch : std::string("nihao")) r = H.key((uint32_t)ch, 0, 0);
    CHECK(r.handled && r.preedit == "ni hao" && !r.candidates.empty() && r.pages >= 1);
    const std::string first = r.candidates.empty() ? "" : r.candidates[0];
    r = H.key(0x20, 65, 0); CHECK(r.handled && r.commit == first && r.candidates.empty());      // Cách: chữ đầu
    for (char ch : std::string("ni")) H.key((uint32_t)ch, 0, 0);
    r = H.key(0xffe1, 50, 0); CHECK(!r.handled && r.commit.empty());                             // Shift: giữ nguyên
    r = H.key(0xff0d, 28, 0); CHECK(r.handled && r.commit == "ni");                              // Enter: la-tinh
    H.key('n', 0, 0); r = H.key(0xff1b, 1, 0); CHECK(r.handled && r.commit.empty() && r.preedit.empty());   // Esc
    H.key('n', 0, 0); r = H.key(0xff09, 15, 0); CHECK(!r.handled && r.commit == "n");            // phím khác: chốt rồi đi tiếp
    r = H.key('1', 2, 0); CHECK(!r.handled && r.commit.empty());                                 // chưa gõ gì: số đi thẳng
    r = H.key('.', 52, 0); CHECK(!r.handled && r.commit.empty());                                 // 1. giữ dấu chấm ASCII
    r = H.key('.', 52, 0); CHECK(r.handled && r.commit == "。");                                  // dấu câu tiếng Hoa
    H.key('n', 0, 0); H.key('h', 0, 0); r = H.key(',', 51, 0); CHECK(r.handled && r.commit == "你好，" && r.preedit.empty());   // gõ tắt + phẩy
    H.key(0xffe1, 50, 0); r = H.key(0xffe1, 50, SHIFT | RELEASE); CHECK(r.hud == DK_METHOD_OFF);  // Shift: sang Anh
    r = H.key('n', 0, 0); CHECK(!r.handled && r.preedit.empty());
    H.key(0xffe1, 50, 0); r = H.key(0xffe1, 50, SHIFT | RELEASE); CHECK(r.hud == DK_METHOD_HAN_PINYIN);
    H.key(0xffe1, 50, 0); H.key('A', 30, SHIFT); r = H.key(0xffe1, 50, SHIFT | RELEASE); CHECK(r.hud < 0);   // Shift + chữ: không đổi
    H.key(0xffe9, 0, 0); r = H.key('a', 30, ALT); H.key(0xffe9, 0, RELEASE);
    CHECK(r.handled && r.preedit == "ā");                                                         // Alt + a trong kiểu Hán
    r = H.key(0x20, 65, 0); CHECK(!r.handled && r.commit == "ā");
    H.key(0xffe1, 50, 0); H.key(0xffe9, 0, SHIFT); H.key(0xffe9, 0, RELEASE); r = H.key(0xffe1, 50, SHIFT | RELEASE); CHECK(r.hud < 0);   // Shift + Alt: không đổi
    H.key(0xffe1, 50, 0); H.key(0xffe3, 37, SHIFT); r = H.key(0xffe1, 50, SHIFT | RELEASE); CHECK(r.hud < 0);   // Shift + Ctrl: không đổi
    H.reset();
    r = H.key(0x20, 65, CONTROL | SHIFT); CHECK(H.method() == DK_METHOD_OFF);        // Hoa → Anh
    H.key('`', 41, CONTROL); CHECK(H.method() == DK_METHOD_HAN_PINYIN);               // Ctrl+`: về đúng Hoa
    H.key('`', 41, CONTROL); H.setMethod(DK_METHOD_PALI_VELTHUIS);
    H.key(0x20, 65, CONTROL | SHIFT); CHECK(H.method() == DK_METHOD_HAN_PINYIN);      // Pāli → Hoa
    H.key(0x20, 65, CONTROL | SHIFT); CHECK(H.method() == DK_METHOD_OFF);
    H.setMethod(DK_METHOD_HAN_PINYIN); H.setPurpose(TERMINAL);
    r = H.key('n', 49, 0); CHECK(!r.handled && r.preedit.empty());                               // cửa sổ dòng lệnh: gõ nguyên chữ
    L.loadSettings();
    printf(fails ? "CÓ %d LỖI\n" : "linux_logic: tất cả đạt\n", fails);
    return fails ? 1 : 0;
}
