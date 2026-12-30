/*
 * SPDX-FileCopyrightText: 2026 Devamanussānaṃ
 * SPDX-License-Identifier: PolyForm-Noncommercial-1.0.0
 * Copyright (C) 2026 Devamanussānaṃ. See LICENSE.
 */

/* Mô-đun Hán (Pinyin → chữ Hán, Giản hoặc Phồn) của DhammaKey.
 *
 * Tách riêng khỏi lõi Việt/Pāli (dhammakey.h): không đổi dk_result, không đổi DK_ABI_VERSION.
 * Mô-đun chỉ làm việc trong bộ nhớ:
 *  - bảng dữ liệu do vỏ nạp rồi đưa vào bằng con trỏ (chỉ đọc, mô-đun không mở tệp, không dùng mạng);
 *  - không học thói quen gõ, không ghi nhật ký, không giữ lịch sử; bộ đệm xoá khi chốt, huỷ hay đóng.
 * Bảng dữ liệu dựng bằng tools/han/build_han_data.py. */
#ifndef DHAMMAKEY_HAN_H
#define DHAMMAKEY_HAN_H

#include <stddef.h>
#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

#if defined(_WIN32) && defined(DK_BUILD_SHARED)
#  define DK_HAN_API __declspec(dllexport)
#else
#  define DK_HAN_API
#endif

typedef struct dk_han dk_han;

enum {
    DK_HAN_OPT_TRADITIONAL = 1, /* 0: chữ Giản (mặc định) | 1: chữ Phồn (chuẩn trung tính s2t) */
    DK_HAN_OPT_PAGE_SIZE = 2    /* số ứng viên mỗi trang, 1..9 (mặc định 9) */
};

typedef struct {
    int consumed;        /* 1: mô-đun đã xử lý phím, vỏ KHÔNG gửi phím gốc đi */
    const char* commit;  /* UTF-8 cần chèn vào văn bản (rỗng nếu chưa có gì để chốt); hợp lệ tới lần gọi kế */
} dk_han_result;

/* data: bảng dữ liệu (đã nạp vào bộ nhớ, phải sống lâu hơn dk_han). Trả NULL nếu bảng sai định dạng. */
DK_HAN_API dk_han* dk_han_open(const void* data, size_t size);
DK_HAN_API void    dk_han_close(dk_han* h);
DK_HAN_API int     dk_han_set_option(dk_han* h, int option, int value);

/* ch: 'a'..'z' (v = ü), dấu nháy ' để tách âm tiết (xi'an), hoặc 0x08 (Backspace). Chữ hoa được hạ về chữ thường.
 * Phím khác: consumed = 0 (vỏ tự xử lý, thường là chốt rồi gửi phím đi). */
DK_HAN_API int dk_han_key(dk_han* h, uint32_t ch, dk_han_result* out);

/* Chọn ứng viên thứ index (0..8) của trang hiện tại. Chữ chốt nằm trong out->commit.
 * Còn chữ la-tinh chưa dùng thì ở lại bộ đệm (chọn "zhong" của "zhongwen" thì còn "wen"). */
DK_HAN_API int dk_han_select(dk_han* h, int index, dk_han_result* out);
/* Enter: chốt đúng chữ la-tinh đã gõ, bỏ ứng viên. */
DK_HAN_API int dk_han_commit_raw(dk_han* h, dk_han_result* out);
/* Esc, đổi cửa sổ, đổi kiểu gõ: bỏ bộ đệm, không chốt gì. */
DK_HAN_API void dk_han_reset(dk_han* h);

/* Đổi một đoạn đang soạn thành chữ Hán bằng các ứng viên đầu (dùng khi gõ dấu câu giữa chừng). Chữ chốt ở out->commit. */
DK_HAN_API int dk_han_commit_first(dk_han* h, dk_han_result* out);

/* Dấu câu tiếng Hoa. Vỏ gọi khi KHÔNG soạn pinyin (hoặc sau khi đã chốt):
 *  - dk_han_is_punct: phím này có được đổi không (không đổi trạng thái, gọi được ở bước hỏi trước phím);
 *  - dk_han_punct: trả chữ dấu câu toàn góc, NULL nếu phím giữ nguyên; dấu nháy tự xen mở/đóng;
 *  - dk_han_note: báo phím đi thẳng vào ứng dụng (sau chữ số thì . , : giữ nguyên để gõ 3.14, 10:30). */
DK_HAN_API int         dk_han_is_punct(const dk_han* h, uint32_t ch);
DK_HAN_API const char* dk_han_punct(dk_han* h, uint32_t ch);
DK_HAN_API void        dk_han_note(dk_han* h, uint32_t ch);

/* Trạng thái để vỏ vẽ cửa sổ chọn chữ */
DK_HAN_API const char* dk_han_preedit(const dk_han* h);          /* chữ la-tinh đang soạn, tách âm tiết bằng dấu cách */
DK_HAN_API int         dk_han_candidate_count(const dk_han* h);  /* số ứng viên của trang hiện tại */
DK_HAN_API const char* dk_han_candidate(const dk_han* h, int i); /* ứng viên thứ i của trang hiện tại (đã đổi Giản/Phồn) */
DK_HAN_API int         dk_han_page(const dk_han* h);             /* trang hiện tại, từ 0 */
DK_HAN_API int         dk_han_page_total(const dk_han* h);       /* tổng số trang (0 nếu không có ứng viên) */
DK_HAN_API int         dk_han_flip(dk_han* h, int delta);        /* lật trang +1 / -1; trả 1 nếu trang đổi */

/* Đổi một đoạn chữ Giản sang Phồn (hoặc giữ nguyên nếu Giản); dùng được độc lập. Trả chuỗi hợp lệ tới lần gọi kế. */
DK_HAN_API const char* dk_han_convert(dk_han* h, const char* utf8_simplified);

#ifdef __cplusplus
}
#endif
#endif /* DHAMMAKEY_HAN_H */
