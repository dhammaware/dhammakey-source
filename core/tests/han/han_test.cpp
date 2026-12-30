/*
 * SPDX-FileCopyrightText: 2026 Devamanussānaṃ
 * SPDX-License-Identifier: PolyForm-Noncommercial-1.0.0
 * Copyright (C) 2026 Devamanussānaṃ. See LICENSE.
 */

// Kiểm thử mô-đun Hán trên bảng thử nhỏ (tools/han/fixture, dựng bằng build_han_data.py).
// Dùng: han_test <bảng.bin>
#include "../../include/dhammakey_han.h"
#include <cstdio>
#include <cstring>
#include <fstream>
#include <iterator>
#include <string>
#include <vector>

static int g_total = 0, g_fail = 0;
static void expect(bool ok, const char* what) {
    ++g_total;
    if (!ok) { ++g_fail; std::printf("SAI: %s\n", what); }
}
static void eq(const std::string& got, const std::string& want, const char* what) {
    ++g_total;
    if (got != want) { ++g_fail; std::printf("SAI: %s: được '%s', cần '%s'\n", what, got.c_str(), want.c_str()); }
}
static void type(dk_han* h, const char* s) { for (; *s; ++s) dk_han_key(h, (unsigned char)*s, nullptr); }
static std::string cands(dk_han* h) {
    std::string r;
    for (int i = 0; i < dk_han_candidate_count(h); ++i) { if (i) r += ","; r += dk_han_candidate(h, i); }
    return r;
}

int main(int argc, char** argv) {
    if (argc < 2) { std::printf("cần đường dẫn bảng thử\n"); return 2; }
    std::ifstream f(argv[1], std::ios::binary);
    std::vector<unsigned char> data((std::istreambuf_iterator<char>(f)), {});
    dk_han* h = dk_han_open(data.data(), data.size());
    expect(h != nullptr, "mở bảng thử");
    if (!h) return 1;

    // Tra cơ bản: khớp đủ âm tiết trước, rồi từ dài hơn bắt đầu bằng chúng (gợi ý)
    type(h, "zhong");
    eq(dk_han_preedit(h), "zhong", "preedit một âm tiết");
    eq(cands(h), "中,种,钟,中文,中国", "ứng viên zhong (trọng số giảm dần, rồi gợi ý)");
    // Hai âm tiết: từ đủ khớp trước, rồi chữ của âm tiết đầu
    type(h, "wen");
    eq(dk_han_preedit(h), "zhong wen", "preedit tách âm tiết");
    eq(cands(h), "中文,中,种,钟", "ứng viên zhongwen");
    // Chọn một phần: chọn 中 (âm tiết đầu), phần còn lại ở lại bộ đệm
    dk_han_result r;
    expect(dk_han_select(h, 1, &r) == 1, "chọn ứng viên 1");
    eq(r.commit, "中", "chữ chốt");
    eq(dk_han_preedit(h), "wen", "còn lại wen");
    eq(cands(h), "文,闻", "ứng viên wen");
    dk_han_select(h, 0, &r);
    eq(r.commit, "文", "chốt nốt");
    eq(dk_han_preedit(h), "", "bộ đệm trống");
    expect(dk_han_candidate_count(h) == 0, "không còn ứng viên");

    // Tách âm tiết: ưu tiên ít âm tiết; dấu ' ép ranh giới
    type(h, "xian");
    eq(cands(h).substr(0, 3), "先", "xian là một âm tiết");  // 先 (3 byte)
    dk_han_reset(h);
    type(h, "xi'an");
    eq(dk_han_preedit(h), "xi an", "xi'an tách đôi");
    eq(cands(h).substr(0, 6), "西安", "xi'an → 西安");
    dk_han_reset(h);

    // ü gõ bằng v; chữ hoa được hạ
    type(h, "NV");
    eq(cands(h), "女", "NV → nv → 女");
    dk_han_reset(h);

    // Backspace: bỏ từng chữ la-tinh, hết thì trả phím cho vỏ
    type(h, "zhongx");
    eq(dk_han_preedit(h), "zhong x", "chữ thừa giữ nguyên ở cuối");
    expect(dk_han_candidate_count(h) > 0, "vẫn có ứng viên cho phần tách được");
    dk_han_key(h, 0x08, &r);
    eq(dk_han_preedit(h), "zhong", "Backspace xoá một chữ");
    for (int i = 0; i < 5; ++i) dk_han_key(h, 0x08, &r);
    eq(dk_han_preedit(h), "", "xoá hết");
    expect(dk_han_key(h, 0x08, &r) == 0 && r.consumed == 0, "Backspace khi trống: trả phím cho vỏ");

    // Phím không thuộc mô-đun: không nhận, không đổi trạng thái
    type(h, "ni");
    expect(dk_han_key(h, '1', &r) == 0 && r.consumed == 0, "số không do mô-đun nhận");
    expect(dk_han_key(h, ' ', &r) == 0, "dấu cách không do mô-đun nhận");
    eq(dk_han_preedit(h), "ni", "bộ đệm giữ nguyên");
    expect(dk_han_commit_raw(h, &r) == 1, "Enter chốt chữ la-tinh");
    eq(r.commit, "ni", "chữ la-tinh được chốt đúng như gõ");
    expect(dk_han_commit_raw(h, &r) == 0, "Enter khi trống");
    expect(dk_han_key(h, '\'', &r) == 0, "dấu ' đứng đầu không nhận");

    // Phân trang
    expect(dk_han_set_option(h, DK_HAN_OPT_PAGE_SIZE, 2) == 1, "đặt cỡ trang 2");
    expect(dk_han_set_option(h, DK_HAN_OPT_PAGE_SIZE, 10) == 0, "cỡ trang 10 bị từ chối");
    type(h, "zhong");
    eq(cands(h), "中,种", "trang 0");
    eq(std::to_string(dk_han_page_total(h)), "3", "ba trang");
    expect(dk_han_flip(h, 1) == 1, "lật tới");
    eq(cands(h), "钟,中文", "trang 1");
    expect(dk_han_select(h, 1, &r) == 1, "chọn trong trang 1");
    eq(r.commit, "中文", "chọn đúng ứng viên của trang");
    expect(dk_han_flip(h, -1) == 0, "không lật lùi khi trống");
    dk_han_set_option(h, DK_HAN_OPT_PAGE_SIZE, 9);

    // Giản ↔ Phồn
    expect(dk_han_set_option(h, DK_HAN_OPT_TRADITIONAL, 1) == 1, "bật Phồn");
    type(h, "toufa");
    eq(cands(h).substr(0, 6), "頭髮", "toufa → 頭髮 (cụm Phồn, không phải 頭發)");
    dk_han_reset(h);
    type(h, "zhongguo");
    eq(cands(h).substr(0, 6), "中國", "中国 → 中國");
    dk_han_reset(h);
    eq(dk_han_convert(h, "头发"), "頭髮", "cụm 头发 → 頭髮 (không phải 頭發)");
    eq(dk_han_convert(h, "发现"), "發現", "từng chữ khi không có cụm");
    eq(dk_han_convert(h, "abc 文 x"), "abc 文 x", "chữ la-tinh và chữ không đổi giữ nguyên");
    type(h, "fa");
    eq(cands(h), "發,發現", "Phồn: 发 và 發 cùng thành 發, chỉ hiện một lần");
    dk_han_set_option(h, DK_HAN_OPT_TRADITIONAL, 0);
    eq(cands(h), "发,發,发现", "tắt Phồn: tra lại, giữ cả hai chữ Giản");
    dk_han_reset(h);
    eq(dk_han_convert(h, "头发"), "头发", "tắt Phồn thì giữ Giản");

    // Chống tràn: gõ rất nhiều chữ không treo, không lỗi
    for (int i = 0; i < 500; ++i) dk_han_key(h, 'a' + (i % 26), nullptr);
    expect((int)strlen(dk_han_preedit(h)) < 200, "bộ đệm bị giới hạn");
    dk_han_reset(h);
    eq(dk_han_preedit(h), "", "reset xoá sạch");

    // Bảng hỏng: bị từ chối, không sập
    expect(dk_han_open(nullptr, 0) == nullptr, "bảng rỗng");
    expect(dk_han_open("DKHX", 64) == nullptr, "sai chữ ký");
    int bad = 0;
    for (size_t cut = 0; cut < data.size(); cut += (cut < 400 ? 1 : 97)) {
        dk_han* t = dk_han_open(data.data(), cut);
        if (t) { ++bad; dk_han_close(t); }
    }
    expect(bad == 0, "mọi bảng bị cắt cụt đều bị từ chối");
    for (size_t i = 0; i < 2000; ++i) {   // làm hỏng ngẫu nhiên từng byte: không được sập
        std::vector<unsigned char> d = data;
        d[(i * 2654435761u) % d.size()] ^= (unsigned char)(1 + i % 255);
        dk_han* t = dk_han_open(d.data(), d.size());
        if (t) { type(t, "zhongwen"); dk_han_convert(t, "头发"); dk_han_close(t); }
    }
    // Gõ tắt: âm đầu của từng âm tiết, hoặc âm tiết đủ rồi âm đầu
    dk_han_reset(h);
    type(h, "nh");
    eq(cands(h).substr(0, 6), "你好", "nh → 你好");
    eq(dk_han_preedit(h), "n h", "preedit gõ tắt");
    dk_han_select(h, 0, &r);
    eq(r.commit, "你好", "chốt gõ tắt");
    eq(dk_han_preedit(h), "", "dùng hết chữ");
    type(h, "nih");
    eq(cands(h).substr(0, 6), "你好", "nih → 你好");
    dk_han_reset(h);
    type(h, "zhg");
    eq(cands(h).substr(0, 6), "中国", "zhg → 中国");
    dk_han_commit_first(h, &r);
    eq(r.commit, "中国", "chốt ứng viên đầu khi gõ dấu câu");
    type(h, "zhongwen");
    dk_han_commit_first(h, &r);
    eq(r.commit, "中文", "chốt trọn từ");

    // Dấu câu
    eq(dk_han_punct(h, ','), "，", "phẩy");
    eq(dk_han_punct(h, '"'), "“", "nháy mở");
    eq(dk_han_punct(h, '"'), "”", "nháy đóng");
    dk_han_note(h, '3');
    expect(!dk_han_is_punct(h, '.') && dk_han_punct(h, '.') == nullptr, "3. giữ dấu chấm ASCII");
    eq(dk_han_punct(h, '.'), "。", "chấm");
    expect(dk_han_punct(h, 'a') == nullptr && dk_han_punct(h, '-') == nullptr, "chữ và gạch giữ nguyên");

    dk_han_close(h);
    std::printf("Kết quả Hán: %d/%d đạt\n", g_total - g_fail, g_total);
    return g_fail ? 1 : 0;
}
