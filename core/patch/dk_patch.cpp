/*
 * SPDX-FileCopyrightText: 2026 Devamanussānaṃ
 * SPDX-License-Identifier: PolyForm-Noncommercial-1.0.0
 * Copyright (C) 2026 Devamanussānaṃ. See LICENSE.
 */
#include "dk_patch.hpp"
#include <cctype>
#include <cstdio>
#include <cstring>
#include <fstream>
#include <map>
#include <memory>
#include <sstream>
extern "C" {
#include "monocypher-ed25519.h"
}
#if defined(_WIN32)
#  ifndef NOMINMAX
#    define NOMINMAX
#  endif
#  include <windows.h>
#else
#  include <dirent.h>
#  include <sys/stat.h>
#  include <unistd.h>
#endif


// ---------- Tệp và thư mục (không dùng std::filesystem: macOS 10.13 không có) ----------
// Đường dẫn là UTF-8; trên Windows đổi sang UTF-16 trước khi gọi API.
namespace fsx {
#if defined(_WIN32)
static std::wstring W(const std::string& u) {
    if (u.empty()) return L"";
    int n = MultiByteToWideChar(CP_UTF8, 0, u.data(), (int)u.size(), nullptr, 0);
    std::wstring w((size_t)n, L'\0'); MultiByteToWideChar(CP_UTF8, 0, u.data(), (int)u.size(), &w[0], n);
    for (auto& c : w) if (c == L'/') c = L'\\';
    return w;
}
static std::string U(const std::wstring& w) {
    if (w.empty()) return "";
    int n = WideCharToMultiByte(CP_UTF8, 0, w.data(), (int)w.size(), nullptr, 0, nullptr, nullptr);
    std::string u((size_t)n, '\0'); WideCharToMultiByte(CP_UTF8, 0, w.data(), (int)w.size(), &u[0], n, nullptr, nullptr);
    return u;
}
static bool is_dir(const std::string& p) { DWORD a = GetFileAttributesW(W(p).c_str()); return a != INVALID_FILE_ATTRIBUTES && (a & FILE_ATTRIBUTE_DIRECTORY); }
static bool exists(const std::string& p) { return GetFileAttributesW(W(p).c_str()) != INVALID_FILE_ATTRIBUTES; }
static bool mkdir1(const std::string& p) { return CreateDirectoryW(W(p).c_str(), nullptr) || GetLastError() == ERROR_ALREADY_EXISTS; }
static bool rename_(const std::string& a, const std::string& b) { return MoveFileExW(W(a).c_str(), W(b).c_str(), MOVEFILE_REPLACE_EXISTING) != 0; }
static bool unlink_(const std::string& p) { return DeleteFileW(W(p).c_str()) != 0; }
static bool rmdir_(const std::string& p) { return RemoveDirectoryW(W(p).c_str()) != 0; }
static bool list(const std::string& p, std::vector<std::string>& out) {
    WIN32_FIND_DATAW d; HANDLE h = FindFirstFileW(W(p + "/*").c_str(), &d);
    if (h == INVALID_HANDLE_VALUE) return false;
    do { std::string n = U(d.cFileName); if (n != "." && n != "..") out.push_back(n); } while (FindNextFileW(h, &d));
    FindClose(h); return true;
}
static std::ifstream in(const std::string& p) { return std::ifstream(W(p), std::ios::binary); }
static std::ofstream out(const std::string& p) { return std::ofstream(W(p), std::ios::binary); }
#else
static bool is_dir(const std::string& p) { struct stat st; return stat(p.c_str(), &st) == 0 && S_ISDIR(st.st_mode); }
static bool exists(const std::string& p) { struct stat st; return lstat(p.c_str(), &st) == 0; }
static bool mkdir1(const std::string& p) { return mkdir(p.c_str(), 0755) == 0 || is_dir(p); }
static bool rename_(const std::string& a, const std::string& b) { return rename(a.c_str(), b.c_str()) == 0; }
static bool unlink_(const std::string& p) { return unlink(p.c_str()) == 0; }
static bool rmdir_(const std::string& p) { return rmdir(p.c_str()) == 0; }
static bool list(const std::string& p, std::vector<std::string>& out) {
    DIR* d = opendir(p.c_str()); if (!d) return false;
    while (dirent* e = readdir(d)) { std::string n = e->d_name; if (n != "." && n != "..") out.push_back(n); }
    closedir(d); return true;
}
static std::ifstream in(const std::string& p) { return std::ifstream(p, std::ios::binary); }
static std::ofstream out(const std::string& p) { return std::ofstream(p, std::ios::binary); }
#endif
static std::string join(const std::string& a, const std::string& b) { return a.empty() ? b : a + "/" + b; }
static std::string parent(const std::string& p) { size_t k = p.find_last_of("/\\"); return k == std::string::npos ? std::string() : p.substr(0, k); }
static bool mkdirs(const std::string& p) {
    if (p.empty() || is_dir(p)) return true;
    std::string par = parent(p);
    if (!par.empty() && par != p && !mkdirs(par)) return false;
    return mkdir1(p);
}
// Xoá cả thư mục (không đi theo liên kết mềm). Trả true nếu không còn gì.
static bool rmall(const std::string& p) {
    if (!exists(p)) return true;
    if (!is_dir(p)) return unlink_(p);
    std::vector<std::string> names; list(p, names);
    for (const auto& n : names) rmall(join(p, n));
    return rmdir_(p);
}
static bool copy_file(const std::string& a, const std::string& b) {
    std::ifstream i = in(a); if (!i) return false;
    std::ofstream o = out(b); if (!o) return false;
    o << i.rdbuf(); o.flush(); return bool(o);
}
}  // namespace fsx

namespace dkpatch {

// ---------- SHA-256 ----------
namespace {
struct Sha256 {
    uint32_t h[8]; uint64_t len = 0; uint8_t buf[64]; size_t n = 0;
    Sha256() { static const uint32_t i[8] = {0x6a09e667,0xbb67ae85,0x3c6ef372,0xa54ff53a,0x510e527f,0x9b05688c,0x1f83d9ab,0x5be0cd19}; memcpy(h, i, 32); }
    static uint32_t R(uint32_t x, int n) { return (x >> n) | (x << (32 - n)); }
    void block(const uint8_t* p) {
        static const uint32_t K[64] = {
            0x428a2f98,0x71374491,0xb5c0fbcf,0xe9b5dba5,0x3956c25b,0x59f111f1,0x923f82a4,0xab1c5ed5,0xd807aa98,0x12835b01,0x243185be,0x550c7dc3,0x72be5d74,0x80deb1fe,0x9bdc06a7,0xc19bf174,
            0xe49b69c1,0xefbe4786,0x0fc19dc6,0x240ca1cc,0x2de92c6f,0x4a7484aa,0x5cb0a9dc,0x76f988da,0x983e5152,0xa831c66d,0xb00327c8,0xbf597fc7,0xc6e00bf3,0xd5a79147,0x06ca6351,0x14292967,
            0x27b70a85,0x2e1b2138,0x4d2c6dfc,0x53380d13,0x650a7354,0x766a0abb,0x81c2c92e,0x92722c85,0xa2bfe8a1,0xa81a664b,0xc24b8b70,0xc76c51a3,0xd192e819,0xd6990624,0xf40e3585,0x106aa070,
            0x19a4c116,0x1e376c08,0x2748774c,0x34b0bcb5,0x391c0cb3,0x4ed8aa4a,0x5b9cca4f,0x682e6ff3,0x748f82ee,0x78a5636f,0x84c87814,0x8cc70208,0x90befffa,0xa4506ceb,0xbef9a3f7,0xc67178f2};
        uint32_t w[64];
        for (int i = 0; i < 16; ++i) w[i] = (uint32_t)p[4*i] << 24 | (uint32_t)p[4*i+1] << 16 | (uint32_t)p[4*i+2] << 8 | p[4*i+3];
        for (int i = 16; i < 64; ++i) {
            uint32_t s0 = R(w[i-15], 7) ^ R(w[i-15], 18) ^ (w[i-15] >> 3), s1 = R(w[i-2], 17) ^ R(w[i-2], 19) ^ (w[i-2] >> 10);
            w[i] = w[i-16] + s0 + w[i-7] + s1;
        }
        uint32_t a=h[0],b=h[1],c=h[2],d=h[3],e=h[4],f=h[5],g=h[6],hh=h[7];
        for (int i = 0; i < 64; ++i) {
            uint32_t t1 = hh + (R(e,6)^R(e,11)^R(e,25)) + ((e&f)^(~e&g)) + K[i] + w[i];
            uint32_t t2 = (R(a,2)^R(a,13)^R(a,22)) + ((a&b)^(a&c)^(b&c));
            hh=g; g=f; f=e; e=d+t1; d=c; c=b; b=a; a=t1+t2;
        }
        h[0]+=a;h[1]+=b;h[2]+=c;h[3]+=d;h[4]+=e;h[5]+=f;h[6]+=g;h[7]+=hh;
    }
    void update(const uint8_t* p, size_t l) {
        len += l;
        while (l) { size_t k = std::min(l, 64 - n); memcpy(buf + n, p, k); n += k; p += k; l -= k; if (n == 64) { block(buf); n = 0; } }
    }
    std::string hex() {
        uint64_t bits = len * 8; uint8_t pad = 0x80; update(&pad, 1);
        uint8_t z = 0; while (n != 56) update(&z, 1);
        uint8_t lb[8]; for (int i = 0; i < 8; ++i) lb[i] = (uint8_t)(bits >> (56 - 8 * i));
        update(lb, 8);
        char o[65]; for (int i = 0; i < 8; ++i) snprintf(o + 8 * i, 9, "%08x", h[i]);
        return o;
    }
};
}  // namespace

std::string sha256_hex(const void* data, size_t len) { Sha256 s; s.update((const uint8_t*)data, len); return s.hex(); }

bool base64_decode(const std::string& in, std::vector<uint8_t>& out) {
    out.clear(); uint32_t acc = 0; int bits = 0;
    for (char c : in) {
        int v;
        if (c >= 'A' && c <= 'Z') v = c - 'A'; else if (c >= 'a' && c <= 'z') v = c - 'a' + 26;
        else if (c >= '0' && c <= '9') v = c - '0' + 52; else if (c == '+') v = 62; else if (c == '/') v = 63;
        else if (c == '=' || c == '\n' || c == '\r' || c == ' ') continue; else return false;
        acc = (acc << 6) | (uint32_t)v; bits += 6;
        if (bits >= 8) { bits -= 8; out.push_back((uint8_t)(acc >> bits)); acc &= (1u << bits) - 1; }
    }
    return true;
}

bool verify(const std::string& m, const std::string& sig_b64, const std::vector<std::vector<uint8_t>>& keys) {
    std::vector<uint8_t> sig;
    if (!base64_decode(sig_b64, sig) || sig.size() != 64) return false;
    for (const auto& k : keys) {
        if (k.size() != 32) continue;
        if (crypto_ed25519_check(sig.data(), k.data(), (const uint8_t*)m.data(), m.size()) == 0) return true;
    }
    return false;
}

// ---------- JSON tối thiểu ----------
namespace {
struct J {
    enum T { Null, Bool, Num, Str, Arr, Obj } t = Null;
    double num = 0; std::string s; std::vector<J> a; std::map<std::string, J> o;
};
struct P {
    const std::string& s; size_t i = 0; bool bad = false; int depth = 0;
    explicit P(const std::string& x) : s(x) {}
    void ws() { while (i < s.size() && isspace((unsigned char)s[i])) ++i; }
    bool lit(const char* w) { size_t l = strlen(w); if (s.compare(i, l, w) == 0) { i += l; return true; } return false; }
    std::string str() {
        std::string r; ++i;
        while (i < s.size() && s[i] != '"') {
            if (s[i] == '\\') {
                if (++i >= s.size()) break;
                switch (s[i]) {
                    case 'n': r += '\n'; break; case 't': r += '\t'; break; case 'r': r += '\r'; break;
                    case 'b': r += '\b'; break; case 'f': r += '\f'; break; case '/': r += '/'; break; case '\\': r += '\\'; break; case '"': r += '"'; break;
                    case 'u': {
                        if (i + 4 >= s.size()) { bad = true; return r; }
                        unsigned cp = (unsigned)strtoul(s.substr(i + 1, 4).c_str(), nullptr, 16); i += 4;
                        if (cp < 0x80) r += (char)cp;
                        else if (cp < 0x800) { r += (char)(0xC0 | cp >> 6); r += (char)(0x80 | (cp & 63)); }
                        else { r += (char)(0xE0 | cp >> 12); r += (char)(0x80 | ((cp >> 6) & 63)); r += (char)(0x80 | (cp & 63)); }
                        break; }
                    default: bad = true; return r;
                }
                ++i;
            } else r += s[i++];
        }
        if (i >= s.size()) bad = true; else ++i;
        return r;
    }
    J val() {
        J v; ws();
        if (i >= s.size() || ++depth > 32) { bad = true; return v; }
        char c = s[i];
        if (c == '{') {
            v.t = J::Obj; ++i; ws();
            if (i < s.size() && s[i] == '}') ++i;
            else for (;;) {
                ws(); if (i >= s.size() || s[i] != '"') { bad = true; break; }
                std::string k = str(); ws();
                if (i >= s.size() || s[i] != ':') { bad = true; break; }
                ++i; v.o[k] = val(); ws();
                if (bad || i >= s.size()) { bad = true; break; }
                if (s[i] == ',') { ++i; continue; }
                if (s[i] == '}') { ++i; break; }
                bad = true; break;
            }
        } else if (c == '[') {
            v.t = J::Arr; ++i; ws();
            if (i < s.size() && s[i] == ']') ++i;
            else for (;;) {
                v.a.push_back(val()); ws();
                if (bad || i >= s.size()) { bad = true; break; }
                if (s[i] == ',') { ++i; continue; }
                if (s[i] == ']') { ++i; break; }
                bad = true; break;
            }
        } else if (c == '"') { v.t = J::Str; v.s = str(); }
        else if (lit("true")) { v.t = J::Bool; v.num = 1; }
        else if (lit("false")) { v.t = J::Bool; }
        else if (lit("null")) {}
        else if (c == '-' || isdigit((unsigned char)c)) { char* e; v.num = strtod(s.c_str() + i, &e); v.t = J::Num; i = (size_t)(e - s.c_str()); }
        else bad = true;
        --depth;
        return v;
    }
};
const J* get(const J& o, const char* k, J::T t) {
    auto it = o.o.find(k); return (it != o.o.end() && it->second.t == t) ? &it->second : nullptr;
}
bool files(const J& o, const char* k, std::vector<File>& out, std::string& err) {
    const J* a = get(o, k, J::Arr);
    if (!a) { err = std::string("thiếu danh sách ") + k; return false; }
    for (const J& f : a->a) {
        const J *p = get(f, "path", J::Str), *h = get(f, "sha256", J::Str), *z = get(f, "size", J::Num);
        if (!p || !h || !z || h->s.size() != 64 || z->num < 0) { err = "tệp trong bản kê sai"; return false; }
        for (char c : h->s) if (!isxdigit((unsigned char)c) || isupper((unsigned char)c)) { err = "sha256 phải là 64 ký tự hex thường"; return false; }
        out.push_back({p->s, h->s, (uint64_t)z->num});
    }
    return true;
}
}  // namespace

bool parse(const std::string& bytes, Manifest& m, std::string& err) {
    P p(bytes); J root = p.val(); p.ws();
    if (p.bad || p.i != bytes.size() || root.t != J::Obj) { err = "bản kê không phải JSON hợp lệ"; return false; }
    const J *app = get(root, "app", J::Str), *pl = get(root, "platform", J::Str), *ver = get(root, "version", J::Str),
            *bu = get(root, "build", J::Num), *ms = get(root, "min_shell", J::Num);
    if (!app || !pl || !ver || !bu || !ms) { err = "thiếu trường bắt buộc"; return false; }
    m.app = app->s; m.platform = pl->s; m.version = ver->s; m.build = (int)bu->num; m.min_shell = (int)ms->num;
    if (const J* x = get(root, "issued", J::Str)) m.issued = x->s;
    if (const J* x = get(root, "notes", J::Str)) m.notes = x->s;
    if (const J* x = get(root, "notes_en", J::Str)) m.notes_en = x->s;
    return files(root, "core", m.core, err) && files(root, "files", m.app_files, err);
}

bool safe_path(const std::string& p) {
    if (p.empty() || p.size() > 200 || p[0] == '/' || p[0] == '\\' || p.find("..") != std::string::npos) return false;
    for (char c : p) if (!(isalnum((unsigned char)c) || c == '.' || c == '-' || c == '_' || c == '/' || c == ' ' || c == '(' || c == ')')) return false;
    return true;
}

static std::vector<int> nums(const std::string& v) {
    std::vector<int> r; std::stringstream ss(v); std::string t;
    while (std::getline(ss, t, '.')) r.push_back(atoi(t.c_str()));
    return r;
}
int compare_version(const std::string& va, int ba, const std::string& vb, int bb) {
    auto a = nums(va), b = nums(vb); size_t n = std::max(a.size(), b.size()); a.resize(n); b.resize(n);
    for (size_t i = 0; i < n; ++i) if (a[i] != b[i]) return a[i] > b[i] ? 1 : -1;
    return ba == bb ? 0 : (ba > bb ? 1 : -1);
}

bool acceptable(const Manifest& m, const std::string& platform, const std::string& cv, int cb, int shell, std::string& err) {
    if (m.app != "dhammakey") { err = "sai ứng dụng"; return false; }
    if (m.platform != platform) { err = "sai nền tảng"; return false; }
    if (compare_version(m.version, m.build, cv, cb) <= 0) { err = "không mới hơn bản đang dùng"; return false; }
    if (m.min_shell > shell) { err = "cần bộ cài mới (vỏ quá cũ)"; return false; }
    for (const auto* v : {&m.core, &m.app_files}) for (const File& f : *v) if (!safe_path(f.path)) { err = "đường dẫn tệp không an toàn"; return false; }
    return true;
}

bool stage(const std::string& root, const std::string& kind, const Manifest& m, const std::vector<File>& list,
           const Fetch& fetch, const Local& local, std::string& err) {
    std::string name = m.version + "." + std::to_string(m.build);
    std::string dst = fsx::join(fsx::join(root, kind), name), tmp = fsx::join(fsx::join(root, kind), name + ".tmp");
    if (fsx::exists(dst)) return true;
    fsx::rmall(tmp);
    if (!fsx::mkdirs(tmp)) { err = "không tạo được thư mục tạm"; return false; }
    for (const File& f : list) {
        if (!safe_path(f.path)) { err = "đường dẫn không an toàn"; fsx::rmall(tmp); return false; }
        std::string out = fsx::join(tmp, f.path); fsx::mkdirs(fsx::parent(out));
        std::string have = local ? local(f.sha256) : std::string();
        bool ok = false;
        if (!have.empty()) ok = fsx::copy_file(have, out);
        if (!ok) {
            std::string bytes;
            if (!fetch || !fetch(f.sha256, bytes)) { err = "không tải được " + f.path; fsx::rmall(tmp); return false; }
            if (bytes.size() != f.size || sha256_hex(bytes.data(), bytes.size()) != f.sha256) { err = "sai mã băm: " + f.path; fsx::rmall(tmp); return false; }
            std::ofstream o = fsx::out(out); o.write(bytes.data(), (std::streamsize)bytes.size());
            if (!o) { err = "không ghi được " + f.path; fsx::rmall(tmp); return false; }
        }
        // kiểm lại tệp đã chép/ghi (chặn tệp trên máy bị sửa)
        std::ifstream in = fsx::in(out); std::string got((std::istreambuf_iterator<char>(in)), {});
        if (got.size() != f.size || sha256_hex(got.data(), got.size()) != f.sha256) { err = "tệp trên máy không khớp mã băm: " + f.path; fsx::rmall(tmp); return false; }
    }
    if (!fsx::rename_(tmp, dst)) { err = "không đổi tên được thư mục phiên bản"; fsx::rmall(tmp); return false; }
    return true;
}

bool write_current(const std::string& root, const std::string& cur, const std::string& prev, std::string& err) {
    fsx::mkdirs(root);
    std::string tmp = fsx::join(root, "current.json.tmp"), dst = fsx::join(root, "current.json");
    { std::ofstream o = fsx::out(tmp); o << "{\"current\":\"" << cur << "\",\"previous\":\"" << prev << "\"}\n"; o.flush(); if (!o) { err = "không ghi được current.json"; return false; } }
    if (!fsx::rename_(tmp, dst)) { err = "không đổi tên được current.json"; return false; }
    return true;
}

bool read_current(const std::string& root, std::string& cur, std::string& prev) {
    std::ifstream in = fsx::in(fsx::join(root, "current.json"));
    std::string b((std::istreambuf_iterator<char>(in)), {});
    P p(b); J r = p.val();
    if (p.bad || r.t != J::Obj) return false;
    const J* c = get(r, "current", J::Str); if (!c) return false;
    cur = c->s; const J* pv = get(r, "previous", J::Str); prev = pv ? pv->s : "";
    return safe_path(cur) && (prev.empty() || safe_path(prev));
}

int prune(const std::string& root, const std::string& kind, const std::string& cur, const std::string& prev) {
    int n = 0; std::vector<std::string> names;
    std::string dir = fsx::join(root, kind);
    if (!fsx::list(dir, names)) return 0;
    for (const auto& nm : names) {
        if (nm == cur || nm == prev) continue;
        if (fsx::rmall(fsx::join(dir, nm))) ++n;   // bản còn bị khoá thì không xoá được, để lần sau
    }
    return n;
}

}  // namespace dkpatch
