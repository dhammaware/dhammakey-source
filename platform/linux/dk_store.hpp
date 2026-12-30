/*
 * SPDX-FileCopyrightText: 2026 Devamanussānaṃ
 * SPDX-License-Identifier: PolyForm-Noncommercial-1.0.0
 * Copyright (C) 2026 Devamanussānaṃ. See LICENSE.
 */
#pragma once
// Nơi lưu cài đặt trên Linux: tệp văn bản ~/.config/dhammakey/settings.ini, mỗi dòng "Tên=số".
// Bộ gõ (IBus) và Bảng điều khiển dùng chung tệp này, giống registry (Windows) và NSUserDefaults (macOS).
// Chỉ lưu số nguyên; ghi tệp tạm rồi đổi tên nên không bao giờ đọc phải tệp dở dang.
#include <cstdio>
#include <cstdlib>
#include <fstream>
#include <map>
#include <sstream>
#include <string>
#include <sys/stat.h>
#include <unistd.h>

namespace dkstore {
inline std::string dir() {
    const char* x = getenv("XDG_CONFIG_HOME");
    std::string base = (x && *x) ? x : (std::string(getenv("HOME") ? getenv("HOME") : ".") + "/.config");
    return base + "/dhammakey";
}
inline std::string path() { return dir() + "/settings.ini"; }
inline std::map<std::string, int> load() {
    std::map<std::string, int> m; std::ifstream f(path()); std::string line;
    while (std::getline(f, line)) {
        size_t e = line.find('=');
        if (e == std::string::npos || e == 0) continue;
        char* end = nullptr; long v = strtol(line.c_str() + e + 1, &end, 10);
        if (end == line.c_str() + e + 1) continue;
        m[line.substr(0, e)] = (int)v;
    }
    return m;
}
inline int get(const std::string& name, int def) { auto m = load(); auto it = m.find(name); return it == m.end() ? def : it->second; }
inline void set(const std::string& name, int value) {
    auto m = load(); m[name] = value;
    mkdir((dir().substr(0, dir().rfind('/'))).c_str(), 0700); mkdir(dir().c_str(), 0700);
    std::string tmp = path() + ".tmp." + std::to_string((long)getpid());
    { std::ofstream o(tmp); for (auto& kv : m) o << kv.first << "=" << kv.second << "\n"; }
    rename(tmp.c_str(), path().c_str());
}
}  // namespace dkstore
