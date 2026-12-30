/*
 * SPDX-FileCopyrightText: 2026 Devamanussānaṃ
 * SPDX-License-Identifier: PolyForm-Noncommercial-1.0.0
 * Copyright (C) 2026 Devamanussānaṃ. See LICENSE.
 */
#include "charset.hpp"
#include "vn.hpp"
#include "../include/dhammakey.h"
#include <cstdio>
#include <unordered_map>
#include <vector>

namespace dk {
namespace {
#include "charset_tables.inc"

const VnLegacy* find(char32_t c) {
    for (const VnLegacy& v : kVnLegacy)
        if (v.uni == c) return &v;
    return nullptr;
}

// Byte → ký tự Unicode đưa vào ứng dụng, để Windows tìm đúng nét chữ trong phông .VnTime, VNI-Times, VPS…
// Theo Windows-1252, TRỪ ba byte mà các phông tiếng Việt cũ (dựng từ phông Mac) không gắn theo 1252
// — đã soát bảng cmap của VNI-Aptima, VPS Thanh Hoa (15/11/2026, phông nhận được):
//   0x80 → U+0080 (không phải €), 0x8E → U+008E (không phải Ž), 0x9E → U+009E (không phải ž).
// 0xB7 (ã trong TCVN3) giữ U+00B7 như 1252 — thử trong Word 15/11/2026: .VnTime nhận cả U+00B7 lẫn
// U+2219, .VnArialH chỉ nhận U+00B7 (U+2219 ra dấu chấm "Đ·"). Tệp VHTIME.TTF nhận được (chỉ có U+2219)
// không cài trên máy thử, nên không lấy làm căn cứ.
// Năm ô trống của 1252 (81 8D 8F 90 9D) giữ nguyên giá trị như Windows làm.
char32_t legacyChar(unsigned char b) {
    static const char16_t hi[32] = {
        0x0080, 0x0081, 0x201A, 0x0192, 0x201E, 0x2026, 0x2020, 0x2021, 0x02C6, 0x2030, 0x0160, 0x2039, 0x0152, 0x008D, 0x008E, 0x008F,
        0x0090, 0x2018, 0x2019, 0x201C, 0x201D, 0x2022, 0x2013, 0x2014, 0x02DC, 0x2122, 0x0161, 0x203A, 0x0153, 0x009D, 0x009E, 0x0178};
    return (b >= 0x80 && b < 0xA0) ? (char32_t)hi[b - 0x80] : (char32_t)b;
}

// Windows CP 1258 là bảng mã thật của Windows: đưa vào ứng dụng đúng chữ Unicode của byte đó
// (chữ gốc + dấu thanh tổ hợp U+0300…), không qua phông riêng.
char32_t cp1258Char(unsigned char b) {
    static const char16_t hi[128] = {
        0x20AC, 0x0081, 0x201A, 0x0192, 0x201E, 0x2026, 0x2020, 0x2021, 0x02C6, 0x2030, 0x008A, 0x2039, 0x0152, 0x008D, 0x008E, 0x008F,
        0x0090, 0x2018, 0x2019, 0x201C, 0x201D, 0x2022, 0x2013, 0x2014, 0x02DC, 0x2122, 0x009A, 0x203A, 0x0153, 0x009D, 0x009E, 0x0178,
        0x00A0, 0x00A1, 0x00A2, 0x00A3, 0x00A4, 0x00A5, 0x00A6, 0x00A7, 0x00A8, 0x00A9, 0x00AA, 0x00AB, 0x00AC, 0x00AD, 0x00AE, 0x00AF,
        0x00B0, 0x00B1, 0x00B2, 0x00B3, 0x00B4, 0x00B5, 0x00B6, 0x00B7, 0x00B8, 0x00B9, 0x00BA, 0x00BB, 0x00BC, 0x00BD, 0x00BE, 0x00BF,
        0x00C0, 0x00C1, 0x00C2, 0x0102, 0x00C4, 0x00C5, 0x00C6, 0x00C7, 0x00C8, 0x00C9, 0x00CA, 0x00CB, 0x0300, 0x00CD, 0x00CE, 0x00CF,
        0x0110, 0x00D1, 0x0309, 0x00D3, 0x00D4, 0x01A0, 0x00D6, 0x00D7, 0x00D8, 0x00D9, 0x00DA, 0x00DB, 0x00DC, 0x01AF, 0x0303, 0x00DF,
        0x00E0, 0x00E1, 0x00E2, 0x0103, 0x00E4, 0x00E5, 0x00E6, 0x00E7, 0x00E8, 0x00E9, 0x00EA, 0x00EB, 0x0301, 0x00ED, 0x00EE, 0x00EF,
        0x0111, 0x00F1, 0x0323, 0x00F3, 0x00F4, 0x01A1, 0x00F6, 0x00F7, 0x00F8, 0x00F9, 0x00FA, 0x00FB, 0x00FC, 0x01B0, 0x20AB, 0x00FF};
    return b < 0x80 ? (char32_t)b : (char32_t)hi[b - 0x80];
}

void putBytes(std::u32string& out, unsigned v, char32_t (*conv)(unsigned char)) {
    out += conv((unsigned char)(v & 0xFF));
    if (v >> 8) out += conv((unsigned char)(v >> 8));
}

void putNcr(std::u32string& out, char32_t c, bool hex) {
    char buf[16];
    std::snprintf(buf, sizeof buf, hex ? "&#x%X;" : "&#%u;", (unsigned)c);
    for (const char* p = buf; *p; ++p) out += (char32_t)*p;
}
// ---- Chiều ngược ----

// Ký tự trong văn bản → byte của bảng mã 8-bit. Ký tự ≤ U+00FF là chính byte đó; còn lại tra ngược legacyChar
// (vùng 0x80–0x9F của 1252), và U+2219 mà vài phông gắn cho byte 0xB7. Không phải byte nào thì trả -1.
int legacyByte(char32_t c) {
    if (c < 0x100) return (int)c;
    if (c == 0x2219) return 0xB7;
    for (int b = 0x80; b < 0xA0; ++b)
        if (legacyChar((unsigned char)b) == c) return b;
    return -1;
}

int cp1258Byte(char32_t c) {
    if (c < 0x80) return (int)c;
    for (int b = 0x80; b < 0x100; ++b)
        if (cp1258Char((unsigned char)b) == c) return b;
    return -1;
}

bool isUpperVn(char32_t c) {
    Letter l; int t = 0;
    if (decomposeVn(c, l, t)) return l.upper;
    return c == U'Đ';
}

// Bảng ngược mã → chữ của một bảng mã. Hai chữ trùng mã (chữ hoa ghi bằng mã chữ thường) thì giữ chữ thường.
typedef std::unordered_map<unsigned, char32_t> Rev;
const Rev& reverseOf(int cs) {
    // Dựng một lần cho mọi bảng mã (khởi tạo biến tĩnh cục bộ an toàn giữa các luồng từ C++11)
    static const std::vector<Rev> tables = [] {
        std::vector<Rev> t(DK_CHARSET_COUNT);
        for (int c = 0; c < DK_CHARSET_COUNT; ++c) {
            for (const VnLegacy& v : kVnLegacy) {
                unsigned code = 0;
                switch (c) {
                    case DK_CHARSET_TCVN3:  code = v.tcvn3; break;
                    case DK_CHARSET_VPS:    code = v.vps; break;
                    case DK_CHARSET_VISCII: code = v.viscii; break;
                    case DK_CHARSET_VNI:    code = v.vni; break;
                    case DK_CHARSET_CP1258: code = v.cp1258; break;
                    default: continue;
                }
                Rev& r = t[c];
                auto it = r.find(code);
                if (it == r.end() || (isUpperVn(it->second) && !isUpperVn(v.uni))) r[code] = v.uni;
            }
        }
        return t;
    }();
    return tables[cs];
}

Mod modOfCombining(char32_t m) {
    switch (m) {
        case 0x0302: return M_HAT;
        case 0x0306: return M_BREVE;
        case 0x031B: return M_HORN;
    }
    return M_NONE;
}

int toneOfCombining(char32_t m) {
    for (int t = 1; t <= 5; ++t)
        if (combiningTone(t) == m) return t;
    return 0;
}

// Ghép chữ + dấu tổ hợp thành chữ dựng sẵn: nhận NFD đầy đủ (a + U+0302 + U+0301, dấu theo thứ tự nào cũng được)
// và kiểu "chữ có mũ + dấu thanh" (â + U+0301) mà Unicode tổ hợp, CP 1258 dùng. Chỗ không ghép được giữ nguyên.
std::u32string composeVn(const std::u32string& s) {
    std::u32string out;
    size_t i = 0;
    while (i < s.size()) {
        const char32_t c = s[i];
        size_t j = i + 1;
        Mod mod = M_NONE;
        int tone = 0;
        while (j < s.size()) {
            const Mod md = modOfCombining(s[j]);
            const int t = toneOfCombining(s[j]);
            if (md != M_NONE && mod == M_NONE) mod = md;
            else if (t && !tone) tone = t;
            else break;
            ++j;
        }
        if (j == i + 1) { out += c; ++i; continue; }
        bool upper = false;
        char32_t lo = 0;
        Letter l; int t0 = 0;
        if (isAsciiLetter(c)) {
            upper = c < 'a';
            lo = asciiLower(c);
            if (mod != M_NONE) {
                const char32_t m = modded(lo, mod);
                lo = (m == lo) ? 0 : m;   // dấu phụ không hợp chữ này
            }
        } else if (mod == M_NONE && decomposeVn(c, l, t0) && t0 == 0) {
            upper = l.upper;
            lo = modded(l.base, l.mod);
        }
        char32_t r = 0;
        if (lo) {
            const char32_t plain = upper ? upperOf(lo) : lo;
            r = tone ? toned(lo, tone, upper) : plain;
            if (tone && r == plain) r = 0;   // chữ này không mang dấu thanh
        }
        if (r) out += r;
        else out += s.substr(i, j - i);
        i = j;
    }
    return out;
}

// Tách chữ dựng sẵn thành chữ có mũ + dấu thanh tổ hợp, đúng như engine xuất Unicode tổ hợp.
std::u32string decomposeText(const std::u32string& s) {
    std::u32string out;
    for (char32_t c : s) {
        Letter l; int t = 0;
        if (decomposeVn(c, l, t) && t > 0) {
            const char32_t m = modded(l.base, l.mod);
            out += l.upper ? upperOf(m) : m;
            out += combiningTone(t);
        } else {
            out += c;
        }
    }
    return out;
}

// Bảng mã 8-bit một byte một chữ: TCVN3, VPS, VISCII
std::u32string fromSingleByte(const std::u32string& s, int cs) {
    const Rev& r = reverseOf(cs);
    std::u32string out;
    for (char32_t c : s) {
        const int b = c < 0x80 ? -1 : legacyByte(c);
        auto it = b < 0 ? r.end() : r.find((unsigned)b);
        out += it != r.end() ? it->second : c;
    }
    return out;
}

// VNI, CP 1258: một hoặc hai byte một chữ (byte đầu là byte thấp của mã trong bảng)
std::u32string fromDoubleByte(const std::u32string& s, int cs, int (*toByte)(char32_t)) {
    const Rev& r = reverseOf(cs);
    std::u32string out;
    size_t i = 0;
    while (i < s.size()) {
        const int b0 = toByte(s[i]);
        if (b0 >= 0 && i + 1 < s.size()) {
            const int b1 = toByte(s[i + 1]);
            if (b1 >= 0x80) {
                auto it = r.find((unsigned)b0 | ((unsigned)b1 << 8));
                if (it != r.end()) { out += it->second; i += 2; continue; }
            }
        }
        if (b0 >= 0x80) {
            auto it = r.find((unsigned)b0);
            if (it != r.end()) { out += it->second; ++i; continue; }
        }
        out += s[i];
        ++i;
    }
    return out;
}

// VIQR: so khớp dài nhất với cách ghi trong bảng (a^' dd u+o+`…); "\" đứng trước một ký tự thì giữ ký tự đó.
std::u32string fromViqr(const std::u32string& s) {
    std::u32string out;
    size_t i = 0;
    while (i < s.size()) {
        if (s[i] == '\\' && i + 1 < s.size()) { out += s[i + 1]; i += 2; continue; }
        size_t best = 0;
        char32_t bestCh = 0;
        for (const VnLegacy& v : kVnLegacy) {
            size_t n = 0;
            while (v.viqr[n] && i + n < s.size() && s[i + n] == (char32_t)(unsigned char)v.viqr[n]) ++n;
            if (!v.viqr[n] && n > best) { best = n; bestCh = v.uni; }
        }
        if (best == 0 && i + 1 < s.size() && s[i] == 'D' && s[i + 1] == 'd') { best = 2; bestCh = U'Đ'; }
        if (best) { out += bestCh; i += best; }
        else { out += s[i]; ++i; }
    }
    return out;
}

// NCR: &#7889; và &#x1ED1; (cả &#X…;) thành chữ
std::u32string fromNcr(const std::u32string& s) {
    std::u32string out;
    size_t i = 0;
    while (i < s.size()) {
        if (s[i] == '&' && i + 2 < s.size() && s[i + 1] == '#') {
            size_t j = i + 2;
            const bool hex = s[j] == 'x' || s[j] == 'X';
            if (hex) ++j;
            unsigned long v = 0;
            size_t digits = 0;
            while (j < s.size() && digits < 8) {
                const char32_t d = s[j];
                int dv = -1;
                if (d >= '0' && d <= '9') dv = (int)(d - '0');
                else if (hex && d >= 'a' && d <= 'f') dv = (int)(d - 'a' + 10);
                else if (hex && d >= 'A' && d <= 'F') dv = (int)(d - 'A' + 10);
                if (dv < 0) break;
                v = v * (hex ? 16 : 10) + (unsigned long)dv;
                ++j; ++digits;
            }
            if (digits && j < s.size() && s[j] == ';' && v > 0 && v <= 0x10FFFF && !(v >= 0xD800 && v <= 0xDFFF)) {
                out += (char32_t)v;
                i = j + 1;
                continue;
            }
        }
        out += s[i];
        ++i;
    }
    return out;
}
} // namespace

std::u32string fromCharset(const std::u32string& s, int cs) {
    switch (cs) {
        case DK_CHARSET_TCVN3:
        case DK_CHARSET_VPS:
        case DK_CHARSET_VISCII:  return fromSingleByte(s, cs);
        case DK_CHARSET_VNI:     return fromDoubleByte(s, cs, legacyByte);
        case DK_CHARSET_CP1258:  return composeVn(fromDoubleByte(s, cs, cp1258Byte));
        case DK_CHARSET_VIQR:    return fromViqr(s);
        case DK_CHARSET_NCR_DEC:
        case DK_CHARSET_NCR_HEX: return composeVn(fromNcr(s));
        default:                 return composeVn(s);   // Unicode dựng sẵn hay tổ hợp: ghép về dựng sẵn
    }
}

std::u32string convertText(const std::u32string& s, int from, int to) {
    const std::u32string u = fromCharset(s, from);
    if (to == DK_CHARSET_UNICODE_COMBINING) return decomposeText(u);
    return toCharset(u, to);
}

std::u32string toCharset(const std::u32string& s, int cs) {
    if (cs == DK_CHARSET_UNICODE || cs == DK_CHARSET_UNICODE_COMBINING) return s;  // tổ hợp: engine lo
    std::u32string out;
    for (char32_t c : s) {
        if (c < 0x80) { out += c; continue; }
        if (cs == DK_CHARSET_NCR_DEC || cs == DK_CHARSET_NCR_HEX) { putNcr(out, c, cs == DK_CHARSET_NCR_HEX); continue; }
        const VnLegacy* v = find(c);
        if (!v) { out += c; continue; }   // chữ Pāli, ký hiệu…: giữ Unicode
        switch (cs) {
            case DK_CHARSET_TCVN3:  out += legacyChar(v->tcvn3); break;
            case DK_CHARSET_VPS:    out += legacyChar(v->vps); break;
            case DK_CHARSET_VISCII: out += legacyChar(v->viscii); break;
            case DK_CHARSET_VNI:    putBytes(out, v->vni, legacyChar); break;
            case DK_CHARSET_CP1258: putBytes(out, v->cp1258, cp1258Char); break;
            case DK_CHARSET_VIQR:   for (const char* p = v->viqr; *p; ++p) out += (char32_t)(unsigned char)*p; break;
            default:                out += c;
        }
    }
    return out;
}

} // namespace dk
