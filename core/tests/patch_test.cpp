/*
 * SPDX-FileCopyrightText: 2026 Devamanussānaṃ
 * SPDX-License-Identifier: PolyForm-Noncommercial-1.0.0
 * Copyright (C) 2026 Devamanussānaṃ. See LICENSE.
 */
// Thử dk_patch. Chạy: patch_test <thư-mục-thử> ; thư mục thử do tools/release/test_patch.sh dựng bằng dk_patch.py
// (patch-linux-x64.json, .sig, pub.b64, obj/).
#include "../patch/dk_patch.hpp"
#include <cstdio>
#include <filesystem>
#include <fstream>
#include <iterator>
namespace fs = std::filesystem;
using namespace dkpatch;
static int fails = 0;
#define CHECK(c) do { if (!(c)) { printf("SAI dòng %d: %s\n", __LINE__, #c); ++fails; } } while (0)
static std::string rd(const fs::path& p) { std::ifstream f(p, std::ios::binary); return {std::istreambuf_iterator<char>(f), {}}; }

int main(int argc, char** argv) {
    if (argc < 2) { puts("dùng: patch_test <thư-mục-thử>"); return 2; }
    fs::path d = argv[1];
    // SHA-256 chuẩn
    CHECK(sha256_hex("abc", 3) == "ba7816bf8f01cfea414140de5dae2223b00361a396177a9cb410ff61f20015ad");
    CHECK(sha256_hex("", 0) == "e3b0c44298fc1c149afbf4c8996fb92427ae41e4649b934ca495991b7852b855");
    // RFC 8032, thử 1 (thông điệp rỗng)
    std::vector<uint8_t> pk1, sg;
    base64_decode("11qYAYKxCrfVS/7TyWQHOg7hcvPapiMlrwIaaPcHURo=", pk1);
    CHECK(base64_decode("5VZDAMNgrHKQhuLMgG6CioSHfx645dl02HPgZSJJAVVfuIIVkKM7rMYeOXAc+bRr0lv18FlbviRlUUFDjnoQCw==", sg));
    CHECK(verify("", "5VZDAMNgrHKQhuLMgG6CioSHfx645dl02HPgZSJJAVVfuIIVkKM7rMYeOXAc+bRr0lv18FlbviRlUUFDjnoQCw==", {pk1}));
    CHECK(!verify("x", "5VZDAMNgrHKQhuLMgG6CioSHfx645dl02HPgZSJJAVVfuIIVkKM7rMYeOXAc+bRr0lv18FlbviRlUUFDjnoQCw==", {pk1}));

    std::string man = rd(d / "patch-linux-x64.json"), sig = rd(d / "patch-linux-x64.json.sig");
    std::vector<uint8_t> pk; base64_decode(rd(d / "pub.b64"), pk);
    std::vector<uint8_t> other(32, 7);
    CHECK(verify(man, sig, {pk}));
    CHECK(verify(man, sig, {other, pk}));      // hai ô khoá: khớp ô nào cũng được
    CHECK(!verify(man, sig, {other}));
    std::string tampered = man; tampered[tampered.size() / 2] ^= 1;
    CHECK(!verify(tampered, sig, {pk}));

    Manifest m; std::string err;
    CHECK(parse(man, m, err));
    CHECK(m.platform == "linux-x64" && m.version == "0.4.1" && m.build == 5 && !m.core.empty() && !m.app_files.empty());
    CHECK(!parse("{\"app\":1}", m, err));
    CHECK(!parse(man + "x", m, err));
    CHECK(acceptable(m, "linux-x64", "0.4.1", 4, 1, err));
    CHECK(!acceptable(m, "linux-x64", "0.4.1", 5, 1, err));   // không mới hơn
    CHECK(!acceptable(m, "linux-x64", "0.4.2", 1, 1, err));   // lùi phiên bản
    CHECK(!acceptable(m, "win-x64", "0.4.1", 4, 1, err));
    CHECK(compare_version("0.4.10", 1, "0.4.9", 99) > 0);
    CHECK(!safe_path("../x") && !safe_path("/etc/passwd") && !safe_path("a/../b") && safe_path("plugins/platforms/q.dll"));

    // Dựng thư mục phiên bản: lần 1 tải đủ; lần 2 (bản 6, một tệp đổi) chỉ tải tệp đổi
    fs::path root = d / "root"; fs::remove_all(root);
    int fetched = 0;
    Fetch fetch = [&](const std::string& h, std::string& out) { ++fetched; out = rd(d / "obj" / h.substr(0, 2) / h); return !out.empty(); };
    Local none = [](const std::string&) { return std::string(); };
    CHECK(stage(root.string(), "core", m, m.core, fetch, none, err));
    CHECK(stage(root.string(), "app", m, m.app_files, fetch, none, err));
    CHECK(fs::exists(root / "core" / "0.4.1.5"));
    int first = fetched; CHECK(first == (int)(m.core.size() + m.app_files.size()));

    Manifest m2; std::string man2 = rd(d / "patch-linux-x64-b6.json");
    CHECK(parse(man2, m2, err) && m2.build == 6);
    Local local = [&](const std::string& h) -> std::string {
        for (const char* kind : {"core", "app"})
            for (auto& v : fs::directory_iterator(root / kind))
                for (auto& f : fs::recursive_directory_iterator(v.path()))
                    if (f.is_regular_file() && sha256_hex(rd(f.path()).data(), fs::file_size(f.path())) == h) return f.path().string();
        return {};
    };
    fetched = 0;
    CHECK(stage(root.string(), "core", m2, m2.core, fetch, local, err));
    CHECK(stage(root.string(), "app", m2, m2.app_files, fetch, local, err));
    CHECK(fetched == 1);   // chỉ tệp đổi được tải
    // Tải sai nội dung bị từ chối, không để lại thư mục
    Manifest m3 = m2; m3.build = 7;
    Fetch evil = [](const std::string&, std::string& out) { out = "mã độc"; return true; };
    CHECK(!stage(root.string(), "core", m3, m3.core, evil, none, err));
    CHECK(!fs::exists(root / "core" / "0.4.1.7") && !fs::exists(root / "core" / "0.4.1.7.tmp"));

    std::string cur, prev;
    CHECK(write_current(root.string(), "0.4.1.6", "0.4.1.5", err));
    CHECK(read_current(root.string(), cur, prev) && cur == "0.4.1.6" && prev == "0.4.1.5");
    fs::create_directories(root / "core" / "0.4.1.3");
    CHECK(prune(root.string(), "core", cur, prev) == 1 && !fs::exists(root / "core" / "0.4.1.3"));
    printf(fails ? "CÓ %d LỖI\n" : "dk_patch: tất cả đạt\n", fails);
    return fails ? 1 : 0;
}
