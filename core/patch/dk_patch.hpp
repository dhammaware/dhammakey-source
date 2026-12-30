/*
 * SPDX-FileCopyrightText: 2026 Devamanussānaṃ
 * SPDX-License-Identifier: PolyForm-Noncommercial-1.0.0
 * Copyright (C) 2026 Devamanussānaṃ. See LICENSE.
 */
#pragma once
// dk_patch - cập nhật vá (doc "DhammaKey — Cập nhật vá 1.0"): kiểm chữ ký Ed25519 của bản kê,
// đọc bản kê, kiểm điều kiện, dựng thư mục phiên bản theo mã băm. Không phụ thuộc Qt hay API hệ điều hành,
// dùng chung cho vỏ Windows/macOS/Linux và Bảng điều khiển; thử bằng core/tests/patch_test.cpp.
#include <cstdint>
#include <functional>
#include <string>
#include <vector>

namespace dkpatch {

std::string sha256_hex(const void* data, size_t len);
bool base64_decode(const std::string& in, std::vector<uint8_t>& out);

// Chữ ký tách rời Ed25519 (base64) ký đúng các byte của bản kê. Chấp nhận nếu khớp một trong các khoá công khai.
bool verify(const std::string& manifest_bytes, const std::string& sig_b64,
            const std::vector<std::vector<uint8_t>>& pubkeys);

struct File { std::string path; std::string sha256; uint64_t size = 0; };
struct Manifest {
    std::string app, platform, version, issued, notes, notes_en;
    int build = 0, min_shell = 0;
    std::vector<File> core, app_files;
};
// false nếu JSON sai hoặc thiếu trường bắt buộc; err ghi lý do.
bool parse(const std::string& manifest_bytes, Manifest& m, std::string& err);

// Tên tệp phải là đường dẫn tương đối an toàn (không "..", không gốc, không ký tự lạ).
bool safe_path(const std::string& p);

// So "x.y.z" rồi build: >0 nếu (va,ba) mới hơn (vb,bb).
int compare_version(const std::string& va, int ba, const std::string& vb, int bb);

// Điều kiện nhận bản kê: đúng ứng dụng, đúng nền tảng, mới hơn bản đang dùng, vỏ đủ mới, đường dẫn an toàn.
bool acceptable(const Manifest& m, const std::string& platform, const std::string& cur_version, int cur_build,
                int shell_version, std::string& err);

// Lấy nội dung một tệp theo mã băm (tải từ website); trả false nếu không được.
using Fetch = std::function<bool(const std::string& sha256, std::string& bytes)>;
// Tìm tệp đã có trên máy theo mã băm (trong các thư mục phiên bản khác); trả đường dẫn hoặc rỗng.
using Local = std::function<std::string(const std::string& sha256)>;

// Dựng <root>/<kind>/<version>.<build>/ : tệp trùng chép từ máy, tệp thiếu tải rồi kiểm sha256+size.
// Làm trong thư mục tạm rồi đổi tên một lần. kind = "core" hoặc "app". Trả true nếu thư mục đích đã đủ.
bool stage(const std::string& root, const std::string& kind, const Manifest& m,
           const std::vector<File>& files, const Fetch& fetch, const Local& local, std::string& err);

// Ghi current.json (tệp tạm rồi đổi tên): {"current":"0.4.1.5","previous":"0.4.1.4"}.
bool write_current(const std::string& root, const std::string& current, const std::string& previous, std::string& err);
bool read_current(const std::string& root, std::string& current, std::string& previous);

// Giữ `keep` phiên bản mới nhất (theo current/previous trước, rồi theo tên); trả số thư mục đã xoá.
int prune(const std::string& root, const std::string& kind, const std::string& current, const std::string& previous);

}  // namespace dkpatch
