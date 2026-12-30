/*
 * SPDX-FileCopyrightText: 2026 Devamanussānaṃ
 * SPDX-License-Identifier: PolyForm-Noncommercial-1.0.0
 * Copyright (C) 2026 Devamanussānaṃ. See LICENSE.
 */
#pragma once
// Vỏ nạp lõi (doc "DhammaKey — Cập nhật vá 1.1" mục 2): lớp vỏ Windows/macOS gọi lõi qua các hàm dkx_*.
// Mặc định dkx_* gọi thẳng lõi đã gộp trong bộ cài (dk_*). Nếu thư mục dữ liệu người dùng có bản lõi mới đã ĐƯỢC KÝ
// và mới hơn bản gộp sẵn, dkx_* chuyển sang bản đó. Mọi trục trặc (không có, sai chữ ký, sai mã băm, sai ABI) đều
// rơi về lõi gộp sẵn — vỏ không bao giờ làm hỏng việc gõ.
// Dùng: #include "dhammakey.h" rồi #include "dk_core_shim.h" (sau đó mọi lời gọi dk_xxx trong tệp tự thành dkx_xxx).
#include "dhammakey.h"

#ifdef __cplusplus
extern "C" {
#endif
dk_engine* dkx_engine_new(void);
void       dkx_engine_free(dk_engine* e);
int        dkx_set_option(dk_engine* e, int option, int value);
int        dkx_get_option(dk_engine* e, int option);
int        dkx_process_key(dk_engine* e, uint32_t ch, uint32_t flags, dk_result* out);
int        dkx_commit(dk_engine* e, dk_result* out);
void       dkx_reset(dk_engine* e);
const char* dkx_version(void);
/* Phiên bản lõi đang dùng, dạng "x.y.z.BUILD" của bản kê nếu là lõi vá, hoặc rỗng nếu là lõi gộp sẵn. */
const char* dkx_patched_version(void);
/* Đường dẫn Bảng điều khiển bản vá đã kiểm chữ ký, hoặc "" (dùng bản trong bộ cài). Chuỗi hợp lệ đến lần gọi kế trong cùng luồng. */
const char* dkx_patched_settings_exe(void);
#ifdef __cplusplus
}
#endif

#define dk_engine_new dkx_engine_new
#define dk_engine_free dkx_engine_free
#define dk_set_option dkx_set_option
#define dk_get_option dkx_get_option
#define dk_process_key dkx_process_key
#define dk_commit dkx_commit
#define dk_reset dkx_reset
#define dk_version dkx_version
