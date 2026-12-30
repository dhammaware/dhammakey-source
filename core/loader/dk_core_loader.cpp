/*
 * SPDX-FileCopyrightText: 2026 Devamanussānaṃ
 * SPDX-License-Identifier: PolyForm-Noncommercial-1.0.0
 * Copyright (C) 2026 Devamanussānaṃ. See LICENSE.
 */
// Vỏ nạp lõi: xem dk_core_shim.h. Biên dịch vào DLL bộ gõ Windows và ứng dụng bộ gõ macOS (cũng thử được trên Linux).
// KHÔNG gọi mạng, KHÔNG ghi đĩa; chỉ đọc thư mục dữ liệu người dùng. Không dùng Qt.
#include "dhammakey.h"     // khai báo dk_* thật (chưa đổi tên)
#include "dk_core_shim.h"  // khai báo dkx_* (và đổi tên macro, không ảnh hưởng tệp này vì ta gọi qua ::real_*)
#undef dk_engine_new
#undef dk_engine_free
#undef dk_set_option
#undef dk_get_option
#undef dk_process_key
#undef dk_commit
#undef dk_reset
#undef dk_version
#include <dk_patch.hpp>
#include <dk_public_key.hpp>
#include <cstdlib>
#include <cstring>
#include <fstream>
#include <mutex>
#include <sstream>
#include <string>
#include <vector>

#if defined(_WIN32)
#  ifndef NOMINMAX
#    define NOMINMAX
#  endif
#  include <windows.h>
#else
#  include <dlfcn.h>
#endif

#ifndef DKX_BUNDLED_VERSION
#  define DKX_BUNDLED_VERSION "0.0.0.0"   // bản lõi gộp sẵn trong bộ cài, dạng x.y.z.BUILD (CMake đặt)
#endif

namespace {

struct Table {
    dk_engine* (*engine_new)(void) = &dk_engine_new;
    void (*engine_free)(dk_engine*) = &dk_engine_free;
    int (*set_option)(dk_engine*, int, int) = &dk_set_option;
    int (*get_option)(dk_engine*, int) = &dk_get_option;
    int (*process_key)(dk_engine*, uint32_t, uint32_t, dk_result*) = &dk_process_key;
    int (*commit)(dk_engine*, dk_result*) = &dk_commit;
    void (*reset)(dk_engine*) = &dk_reset;
    const char* (*version)(void) = &dk_version;
};
Table g_t;
std::string g_patched;
std::once_flag g_once;

std::string platformId() {
#if defined(_WIN32)
#  if defined(_M_ARM64)
    return "win-arm64";
#  elif defined(_M_X64)
    return "win-x64";
#  else
    return "win-x86";
#  endif
#elif defined(__APPLE__)
#  if defined(__aarch64__)
    return "mac-arm64";
#  else
    return "mac-x64";
#  endif
#else
#  if defined(__aarch64__)
    return "linux-arm64";
#  else
    return "linux-x64";
#  endif
#endif
}

#if defined(_WIN32)
const char* kLibName = "DhammaKeyCore.dll";
#elif defined(__APPLE__)
const char* kLibName = "libDhammaKeyCore.dylib";
#else
const char* kLibName = "libDhammaKeyCore.so";
#endif

std::string dataRoot() {
#ifdef DKX_TEST_ROOT_ENV
    if (const char* t = std::getenv("DHAMMAKEY_TEST_ROOT")) return t;
#endif
#if defined(_WIN32)
    wchar_t buf[MAX_PATH * 2];
    DWORD n = GetEnvironmentVariableW(L"LOCALAPPDATA", buf, (DWORD)(sizeof(buf) / sizeof(buf[0])));
    if (!n || n >= sizeof(buf) / sizeof(buf[0])) return "";
    int u = WideCharToMultiByte(CP_UTF8, 0, buf, (int)n, nullptr, 0, nullptr, nullptr);
    std::string s((size_t)u, '\0'); WideCharToMultiByte(CP_UTF8, 0, buf, (int)n, &s[0], u, nullptr, nullptr);
    return s + "/DhammaKey";
#else
    const char* h = std::getenv("HOME");
    if (!h) return "";
#  if defined(__APPLE__)
    return std::string(h) + "/Library/Application Support/DhammaKey";
#  else
    const char* x = std::getenv("XDG_DATA_HOME");
    return (x && *x ? std::string(x) : std::string(h) + "/.local/share") + "/dhammakey";
#  endif
#endif
}

bool readFile(const std::string& path, std::string& out) {
#if defined(_WIN32)
    int n = MultiByteToWideChar(CP_UTF8, 0, path.data(), (int)path.size(), nullptr, 0);
    std::wstring w((size_t)n, L'\0'); MultiByteToWideChar(CP_UTF8, 0, path.data(), (int)path.size(), &w[0], n);
    std::ifstream in(w, std::ios::binary);
#else
    std::ifstream in(path, std::ios::binary);
#endif
    if (!in) return false;
    std::ostringstream ss; ss << in.rdbuf(); out = ss.str();
    return true;
}

// Bản lõi gộp sẵn so với bản vá: >0 nếu a mới hơn b ("x.y.z.BUILD")
int cmpFull(const std::string& a, const std::string& b) {
    auto split = [](const std::string& s, std::string& v, int& bld) {
        size_t p = 0; int dots = 0;
        for (size_t i = 0; i < s.size(); ++i) if (s[i] == '.' && ++dots == 3) { p = i; break; }
        if (dots < 3) { v = s; bld = 0; } else { v = s.substr(0, p); bld = std::atoi(s.c_str() + p + 1); }
    };
    std::string va, vb; int ba, bb; split(a, va, ba); split(b, vb, bb);
    return dkpatch::compare_version(va, ba, vb, bb);
}

void* loadLib(const std::string& path) {
#if defined(_WIN32)
    int n = MultiByteToWideChar(CP_UTF8, 0, path.data(), (int)path.size(), nullptr, 0);
    std::wstring w((size_t)n, L'\0'); MultiByteToWideChar(CP_UTF8, 0, path.data(), (int)path.size(), &w[0], n);
    for (auto& c : w) if (c == L'/') c = L'\\';
    return (void*)LoadLibraryExW(w.c_str(), nullptr, LOAD_WITH_ALTERED_SEARCH_PATH);
#else
    return dlopen(path.c_str(), RTLD_NOW | RTLD_LOCAL);
#endif
}
void* sym(void* h, const char* n) {
#if defined(_WIN32)
    return (void*)GetProcAddress((HMODULE)h, n);
#else
    return dlsym(h, n);
#endif
}
void unload(void* h) {
#if defined(_WIN32)
    FreeLibrary((HMODULE)h);
#else
    dlclose(h);
#endif
}

// Kiểm một thư mục phiên bản <root>/<kind>/<name>: bản kê có chữ ký đúng, đúng nền tảng, tên khớp, mới hơn bản gộp sẵn,
// và MỌI tệp trong danh sách (lõi hoặc biên) khớp sha256 + size. Trả true thì m là bản kê đã tin.
bool verifyDir(const std::string& root, const std::string& kind, const std::string& name, dkpatch::Manifest& m) {
    const std::string dir = root + "/" + kind + "/" + name;
    std::string mb, sg;
    if (!readFile(dir + "/manifest.json", mb) || !readFile(dir + "/manifest.json.sig", sg)) return false;
    while (!sg.empty() && (sg.back() == '\n' || sg.back() == '\r' || sg.back() == ' ')) sg.pop_back();
    std::vector<std::vector<uint8_t>> keys{std::vector<uint8_t>(dkpatch::kPublicKey, dkpatch::kPublicKey + 32)};
#ifdef DKX_TEST_KEY_ENV
    if (const char* k = std::getenv("DHAMMAKEY_TEST_PUBKEY")) { std::vector<uint8_t> kk; if (dkpatch::base64_decode(k, kk)) keys = {kk}; }
#endif
    if (!dkpatch::verify(mb, sg, keys)) return false;
    std::string err;
    if (!dkpatch::parse(mb, m, err)) return false;
    if (m.app != "dhammakey" || m.platform != platformId()) return false;
    if (m.version + "." + std::to_string(m.build) != name) return false;          // tên thư mục phải khớp bản kê
    if (cmpFull(name, DKX_BUNDLED_VERSION) <= 0) return false;                       // không mới hơn bản gộp sẵn: bỏ
    for (const dkpatch::File& f : (kind == "core" ? m.core : m.app_files)) {
        if (!dkpatch::safe_path(f.path)) return false;
        std::string bytes;
        if (!readFile(dir + "/" + f.path, bytes) || bytes.size() != f.size || dkpatch::sha256_hex(bytes.data(), bytes.size()) != f.sha256)
            return false;
    }
    return true;
}

// Thử nạp thư mục lõi <root>/core/<name>. Thành công thì điền g_t và g_patched.
bool tryDir(const std::string& root, const std::string& name) {
    dkpatch::Manifest m;
    if (!verifyDir(root, "core", name, m)) return false;
    const std::string dir = root + "/core/" + name;
    bool haveLib = false;
    for (const dkpatch::File& f : m.core) if (f.path == kLibName) haveLib = true;
    if (!haveLib) return false;
    void* h = loadLib(dir + "/" + kLibName);
    if (!h) return false;
    typedef int (*AbiFn)(void);
    AbiFn abi = (AbiFn)sym(h, "dk_abi_version");
    Table t;
    t.engine_new = (decltype(t.engine_new))sym(h, "dk_engine_new");
    t.engine_free = (decltype(t.engine_free))sym(h, "dk_engine_free");
    t.set_option = (decltype(t.set_option))sym(h, "dk_set_option");
    t.get_option = (decltype(t.get_option))sym(h, "dk_get_option");
    t.process_key = (decltype(t.process_key))sym(h, "dk_process_key");
    t.commit = (decltype(t.commit))sym(h, "dk_commit");
    t.reset = (decltype(t.reset))sym(h, "dk_reset");
    t.version = (decltype(t.version))sym(h, "dk_version");
    if (!abi || abi() != DK_ABI_VERSION || !t.engine_new || !t.engine_free || !t.set_option || !t.get_option ||
        !t.process_key || !t.commit || !t.reset || !t.version) {
        unload(h);
        return false;
    }
    g_t = t;   // không dỡ h: lõi ở lại đến hết tiến trình
    g_patched = name;
    return true;
}

void init() {
    std::string root = dataRoot();
    if (root.empty()) return;
    std::string cur, prev;
    if (!dkpatch::read_current(root, cur, prev)) return;
    if (!cur.empty() && tryDir(root, cur)) return;
    if (!prev.empty()) tryDir(root, prev);   // bản mới hỏng: lùi về bản trước (nếu còn và vẫn hợp lệ)
}

inline const Table& T() { std::call_once(g_once, init); return g_t; }

}  // namespace

extern "C" {
dk_engine* dkx_engine_new(void) { return T().engine_new(); }
void dkx_engine_free(dk_engine* e) { T().engine_free(e); }
int dkx_set_option(dk_engine* e, int o, int v) { return T().set_option(e, o, v); }
int dkx_get_option(dk_engine* e, int o) { return T().get_option(e, o); }
int dkx_process_key(dk_engine* e, uint32_t c, uint32_t f, dk_result* r) { return T().process_key(e, c, f, r); }
int dkx_commit(dk_engine* e, dk_result* r) { return T().commit(e, r); }
void dkx_reset(dk_engine* e) { T().reset(e); }
const char* dkx_version(void) { return T().version(); }
const char* dkx_patched_version(void) { T(); return g_patched.c_str(); }

// Đường dẫn chương trình Bảng điều khiển bản vá (đã kiểm chữ ký và mã băm mọi tệp), hoặc "" nếu không có/không hợp lệ
// (khi đó dùng bản trong bộ cài). Tính lại mỗi lần gọi (hiếm: chỉ khi mở Bảng điều khiển); không lưu.
const char* dkx_patched_settings_exe(void) {
    static thread_local std::string path;
    path.clear();
    std::string root = dataRoot(), cur, prev;
    if (root.empty() || !dkpatch::read_current(root, cur, prev)) return "";
    for (const std::string& name : {cur, prev}) {
        if (name.empty()) continue;
        dkpatch::Manifest m;
        if (!verifyDir(root, "app", name, m)) continue;
#if defined(_WIN32)
        const std::string rel = "DhammaKeySettings.exe";
#elif defined(__APPLE__)
        const std::string rel = "DhammaKey Settings.app/Contents/MacOS/DhammaKey Settings";
#else
        const std::string rel = "dhammakey-settings";
#endif
        bool has = false;
        for (const dkpatch::File& f : m.app_files) if (f.path == rel) has = true;
        if (!has) continue;
        path = root + "/app/" + name + "/" + rel;
        return path.c_str();
    }
    return "";
}
}
