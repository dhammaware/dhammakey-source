/*
 * SPDX-FileCopyrightText: 2026 Devamanussānaṃ
 * SPDX-License-Identifier: PolyForm-Noncommercial-1.0.0
 * Copyright (C) 2026 Devamanussānaṃ. See LICENSE.
 */

#pragma once
// ======================================================================
//  Cấu hình mạng của DhammaKey — sửa ở đây khi có trang web / Google Form
// ======================================================================

// Tệp cho biết bản mới nhất, đặt trên trang web DhammaWare (địa chỉ người dùng chốt 14/11/2026).
// Địa chỉ này nằm cứng trong mọi bản đã phát hành: phía website KHÔNG được đổi đường dẫn.
// Chỉ HTTPS; tải qua WinHTTP của Windows (không cần OpenSSL), giữ kiểm tra chứng chỉ.
// Đây là tệp CHUNG cho mọi ứng dụng DhammaWare (chốt 15/11/2026): mỗi ứng dụng một mục theo
// tên khoá; DhammaKey đọc mục DK_UPDATE_APP_KEY (vẫn nhận dạng phẳng cũ, các trường nằm ở gốc).
// Các trường ứng dụng đọc (tên trường phải đúng như dưới):
// {
//   "dhammakey": {
//     "version": "0.4.0",                       // số phiên bản x.y.z, so với DK_VERSION
//     "url":     "https://dhammaware.org/download/dhammakey/0.4.0/...",  // bộ cài (HTTPS)
//     "sha256":  "…64 ký tự hex…",              // mã băm bộ cài; khác mã thì không chạy bộ cài
//     "notes":   "Thêm gõ Sanskrit; sửa lỗi …"  // ghi chú ngắn, hiện cho người dùng
//   }
// }
// Chưa có tệp (404), tệp không phải JSON hoặc không có mục "dhammakey": trang Cập nhật báo
// "Chưa có thông tin bản mới trên máy chủ" (không phải lỗi); kiểm tra hằng tuần im lặng.
#define DK_UPDATE_URL "https://dhammaware.org/update/latest.json"
// Phiên bản dùng để SO SÁNH với bản mới trên máy chủ và để HIỆN cho người dùng.
// Mọi nền tảng: x.y.z.BUILD (vd 0.4.1.24) — mọi bản dựng có thay đổi đều phải tăng BUILD, nên bản mới luôn
// được đề nghị cài khi bấm Kiểm tra cập nhật (macOS chốt 25/11/2026, Windows 26/11/2026).
// Bản Windows cũ (chỉ x.y.z) vẫn nhận ra x.y.z.BUILD là mới hơn, vì so từng số và thiếu số thì coi là 0.
#if defined(DK_BUILD)
#  define DK_UPDATE_CURRENT DK_VERSION "." DK_BUILD
#else
#  define DK_UPDATE_CURRENT DK_VERSION
#endif
// macOS: mỗi chip một mục riêng, KHÔNG nhận dạng phẳng ở gốc (đó là của bản Windows).
#if defined(__APPLE__)
#  if defined(__aarch64__) || defined(__arm64__)
#    define DK_UPDATE_APP_KEY "dhammakey-mac-arm64"
#    define DK_UPDATE_PKG_NAME "DhammaKey-%1-mac-arm64.dmg"
#  else
#    define DK_UPDATE_APP_KEY "dhammakey-mac-x64"
#    define DK_UPDATE_PKG_NAME "DhammaKey-%1-mac-x64.dmg"
#  endif
#elif defined(__linux__)
// Linux (0.4.0): gói .tar.gz cài vào thư mục của người dùng bằng install.sh; mỗi chip một mục riêng
#  if defined(__aarch64__)
#    define DK_UPDATE_APP_KEY "dhammakey-linux-arm64"
#    define DK_UPDATE_PKG_NAME "DhammaKey-%1-linux-arm64.tar.gz"
#  else
#    define DK_UPDATE_APP_KEY "dhammakey-linux-x64"
#    define DK_UPDATE_PKG_NAME "DhammaKey-%1-linux-x64.tar.gz"
#  endif
#else
#  define DK_UPDATE_APP_KEY "dhammakey"
#  define DK_UPDATE_PKG_NAME "DhammaKey-%1-win-x64.msi"
// Windows trên chip ARM (22/11/2026): Bảng điều khiển là bản x64 chạy giả lập nên không biết
// máy là ARM qua lúc dựng; main.cpp hỏi Windows chip thật (IsWow64Process2) rồi đọc mục riêng
// này, KHÔNG nhận dạng phẳng ở gốc (đó là bộ cài x64).
#  define DK_UPDATE_APP_KEY_WIN_ARM64 "dhammakey-win-arm64"
#  define DK_UPDATE_PKG_NAME_WIN_ARM64 "DhammaKey-%1-win-arm64.msi"
#endif

// Google Form nhận góp ý. Cách lấy các mã: xem hướng dẫn trong docs/gop-y-google-form.md
//   DK_FEEDBACK_FORM_ID : đoạn giữa ".../forms/d/e/" và "/viewform" trong đường dẫn chia sẻ biểu mẫu
//   DK_FEEDBACK_ENTRY_* : mã "entry.123456789" của từng câu hỏi
#define DK_FEEDBACK_FORM_ID       "FORM_ID"
#define DK_FEEDBACK_ENTRY_KIND    "entry.1000000001"   // Loại: Góp ý / Báo lỗi / Đề nghị tính năng
#define DK_FEEDBACK_ENTRY_TEXT    "entry.1000000002"   // Nội dung
#define DK_FEEDBACK_ENTRY_CONTACT "entry.1000000003"   // Email / cách liên hệ
#define DK_FEEDBACK_ENTRY_SYSTEM  "entry.1000000004"   // Phiên bản DhammaKey, Windows
