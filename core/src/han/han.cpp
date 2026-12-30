/*
 * SPDX-FileCopyrightText: 2026 Devamanussānaṃ
 * SPDX-License-Identifier: PolyForm-Noncommercial-1.0.0
 * Copyright (C) 2026 Devamanussānaṃ. See LICENSE.
 */

// Mô-đun Hán: bộ đệm Pinyin, tra bảng, xếp hạng ứng viên, đổi Giản → Phồn.
// Chỉ làm việc trong bộ nhớ: không mở tệp, không mạng, không ghi gì (có kiểm thử chặn các lệnh đó).
#include "../../include/dhammakey_han.h"
#include <algorithm>
#include <cstring>
#include <string>
#include <vector>

namespace {

// ---- Định dạng bảng (little-endian), khớp tools/han/build_han_data.py ----
//  "DKHN" u32 phiên bản(=1) u32 nSyl u32 nWords u32 nChars u32 nPhrases
//  nSyl   × { u8 len, bytes }                         (xếp tăng dần, mã âm tiết = thứ tự)
//  nWords × { u8 nSyl, u16[nSyl] mã, u8 len, UTF-8, u8 trọng số }  (xếp theo khoá, rồi trọng số giảm dần)
//  nChars, nPhrases × { u8 lenSrc, bytes, u8 lenDst, bytes }        (xếp tăng theo byte của nguồn)
constexpr uint32_t kVersion = 1;
constexpr size_t kMaxLetters = 48;      // bộ đệm tối đa; quá thì bỏ phím (chống treo)
constexpr size_t kMaxCandidates = 90;   // tối đa 10 trang x 9
constexpr size_t kMaxPhraseChars = 8;   // cụm Phồn dài nhất (ký tự) mà bộ đổi thử

struct Cur {   // con trỏ đọc có kiểm biên
    const uint8_t* p; const uint8_t* end; bool ok = true;
    bool need(size_t n) { if ((size_t)(end - p) < n) { ok = false; return false; } return true; }
    uint32_t u32() { if (!need(4)) return 0; uint32_t v = p[0] | p[1] << 8 | p[2] << 16 | (uint32_t)p[3] << 24; p += 4; return v; }
    uint32_t u16() { if (!need(2)) return 0; uint32_t v = p[0] | p[1] << 8; p += 2; return v; }
    uint32_t u8() { if (!need(1)) return 0; return *p++; }
    const uint8_t* take(size_t n) { if (!need(n)) return nullptr; const uint8_t* r = p; p += n; return r; }
};

struct Word { const uint8_t* key; uint8_t nKey; const uint8_t* text; uint8_t len; uint8_t weight; };
struct Pair { const uint8_t* src; uint8_t sl; const uint8_t* dst; uint8_t dl; };
struct Cand { std::string text; size_t cut; uint8_t weight; };   // text: chữ đã đổi Giản/Phồn; cut: số chữ la-tinh dùng hết
struct Token { std::string text; bool full; };                    // full: âm tiết đủ; không thì chỉ là âm đầu (gõ tắt)

bool hasVowel(const std::string& s) { return s.find_first_of("aeiouv") != std::string::npos; }

inline uint32_t keyAt(const Word& w, int i) { return w.key[i * 2] | w.key[i * 2 + 1] << 8; }

// So khoá của mục với dãy mã q (n mã), chỉ xét n mã đầu: <0, 0 (trùng tiền tố), >0
int cmpPrefix(const Word& w, const uint32_t* q, int n) {
    for (int i = 0; i < n; ++i) {
        if (i >= w.nKey) return -1;
        uint32_t a = keyAt(w, i);
        if (a != q[i]) return a < q[i] ? -1 : 1;
    }
    return 0;
}

} // namespace

struct dk_han {
    std::vector<std::string> syl;        // âm tiết, xếp tăng dần
    std::vector<Word> words;
    std::vector<Pair> chars, phrases;
    bool traditional = false;
    int pageSize = 9;

    std::string letters;                 // chữ la-tinh đang soạn (a-z và ')
    std::vector<int> sylLen;             // độ dài (ký tự trong letters) tính đến hết âm tiết thứ i của cách tách hiện tại
    std::vector<uint32_t> sylIds;        // mã âm tiết của cách tách hiện tại
    std::vector<Cand> cands;
    int page = 0;
    std::string preedit, out, convBuf;
    bool afterDigit = false, openDouble = false, openSingle = false;   // cho dấu câu

    int findSyl(const char* s, size_t n) const {
        int lo = 0, hi = (int)syl.size() - 1;
        while (lo <= hi) {
            int m = (lo + hi) / 2;
            int c = syl[m].compare(0, std::string::npos, s, n);
            if (c == 0) return m;
            if (c < 0) lo = m + 1; else hi = m - 1;
        }
        return -1;
    }

    // Tách letters thành âm tiết: bao phủ nhiều chữ nhất, ít âm tiết nhất; dấu ' là ranh giới cứng.
    void segment() {
        sylIds.clear(); sylLen.clear();
        const size_t n = letters.size();
        // best[i]: {số chữ cái phủ được từ i, -số âm tiết}, next[i]: độ dài âm tiết chọn tại i
        std::vector<int> cover(n + 1, 0), cnt(n + 1, 0), pick(n + 1, 0);
        for (int i = (int)n - 1; i >= 0; --i) {
            if (letters[i] == '\'') { cover[i] = cover[i + 1]; cnt[i] = cnt[i + 1]; pick[i] = -1; continue; }
            cover[i] = 0; cnt[i] = 0; pick[i] = 0;
            for (int l = 1; l <= 6 && i + l <= (int)n; ++l) {
                if (letters[i + l - 1] == '\'') break;
                if (findSyl(letters.data() + i, l) < 0) continue;
                int c = l + cover[i + l], k = 1 + cnt[i + l];
                if (c > cover[i] || (c == cover[i] && k < cnt[i]) || (c == cover[i] && k == cnt[i] && l > pick[i])) {
                    cover[i] = c; cnt[i] = k; pick[i] = l;
                }
            }
        }
        for (size_t i = 0; i < n;) {
            if (pick[i] == -1) { ++i; continue; }
            if (pick[i] == 0) break;               // chỗ không tách được: phần còn lại giữ nguyên
            sylIds.push_back((uint32_t)findSyl(letters.data() + i, pick[i]));
            i += pick[i];
            sylLen.push_back((int)i);
        }
    }

    // Gõ tắt: tách chữ đã gõ thành âm tiết đủ hoặc âm đầu (nh → n, h; nih → ni, h). Rỗng nếu không phải gõ tắt.
    std::vector<Token> tokenize() const {
        std::vector<Token> t;
        bool abbreviated = false;
        for (size_t i = 0; i < letters.size();) {
            if (letters[i] == '\'') { ++i; continue; }
            size_t len = 0;
            for (size_t l = std::min<size_t>(6, letters.size() - i); l >= 1 && !len; --l) {
                const int id = findSyl(letters.data() + i, l);
                if (id >= 0 && hasVowel(syl[id])) len = l;
            }
            const bool full = len > 0;
            if (!full) {
                if (strchr("iuv", letters[i])) return {};
                len = i + 1 < letters.size() && letters[i + 1] == 'h' && strchr("zcs", letters[i]) ? 2 : 1;
                abbreviated = true;
            }
            t.push_back({letters.substr(i, len), full});
            i += len;
            if (t.size() > 8) return {};
        }
        if (!abbreviated) t.clear();
        return t;
    }

    // Chỉ xét gõ tắt khi cách tách thường không trọn: còn chữ thừa, hoặc có "âm tiết" không nguyên âm (n, ng, hm…)
    bool mayBeAbbreviated() const {
        if ((sylLen.empty() ? 0 : (size_t)sylLen.back()) < letters.size()) return true;
        for (uint32_t id : sylIds) if (!hasVowel(syl[id])) return true;
        return false;
    }

    // Đặt các từ khớp gõ tắt lên đầu danh sách; quét cả bảng, không nhớ gì giữa các lần gõ
    bool addAbbreviations() {
        const std::vector<Token> t = tokenize();
        if (t.empty()) return false;
        std::vector<const Word*> got;
        for (const Word& w : words) {
            if (w.nKey != t.size()) continue;
            bool ok = true;
            for (size_t k = 0; k < t.size() && ok; ++k) {
                const std::string& s = syl[keyAt(w, (int)k)];
                ok = t[k].full ? s == t[k].text : s.compare(0, t[k].text.size(), t[k].text) == 0;
            }
            if (ok) got.push_back(&w);
        }
        std::stable_sort(got.begin(), got.end(), [](const Word* a, const Word* b) { return a->weight > b->weight; });
        std::vector<Cand> front;
        for (const Word* w : got) {
            if (front.size() >= kMaxCandidates) break;
            const std::string text = convert(std::string((const char*)w->text, w->len));
            bool dup = false;
            for (auto& e : front) if (e.text == text) { dup = true; break; }
            if (!dup) front.push_back({text, letters.size(), w->weight});
        }
        if (front.empty()) return false;
        for (auto& c : cands) {
            if (front.size() >= kMaxCandidates) break;
            bool dup = false;
            for (auto& e : front) if (e.text == c.text) { dup = true; break; }
            if (!dup) front.push_back(c);
        }
        cands.swap(front);
        preedit.clear();
        for (auto& k : t) { if (!preedit.empty()) preedit += ' '; preedit += k.text; }
        return true;
    }

    void buildPreedit() {
        preedit.clear();
        size_t pos = 0;
        for (size_t k = 0; k < sylLen.size(); ++k) {
            std::string part = letters.substr(pos, sylLen[k] - pos);
            while (!part.empty() && part.front() == '\'') part.erase(part.begin());
            if (!preedit.empty()) preedit += ' ';
            preedit += part; pos = sylLen[k];
        }
        std::string rest = letters.substr(pos);
        while (!rest.empty() && rest.front() == '\'') rest.erase(rest.begin());
        if (!rest.empty()) { if (!preedit.empty()) preedit += ' '; preedit += rest; }
    }

    void lookup() {
        cands.clear(); page = 0;
        const int k = (int)sylIds.size();
        auto addRange = [&](int j, bool exactOnly) {
            // chặn dưới theo khoá tiền tố j mã đầu của sylIds
            size_t lo = 0, hi = words.size();
            while (lo < hi) { size_t m = (lo + hi) / 2; if (cmpPrefix(words[m], sylIds.data(), j) < 0) lo = m + 1; else hi = m; }
            std::vector<Cand> got;
            for (size_t i = lo; i < words.size() && cmpPrefix(words[i], sylIds.data(), j) == 0; ++i) {
                bool exact = words[i].nKey == j;
                if (exact == exactOnly)
                    got.push_back({convert(std::string((const char*)words[i].text, words[i].len)), (size_t)sylLen[j - 1], words[i].weight});
            }
            std::stable_sort(got.begin(), got.end(), [](const Cand& a, const Cand& b) { return a.weight > b.weight; });
            for (auto& c : got) {
                if (cands.size() >= kMaxCandidates) return;
                bool dup = false;   // so sau khi đổi Phồn: hai chữ Giản khác nhau có thể cùng một chữ Phồn
                for (auto& e : cands) if (e.text == c.text) { dup = true; break; }
                if (!dup) cands.push_back(c);
            }
        };
        for (int j = k; j >= 1 && cands.size() < kMaxCandidates; --j) {
            addRange(j, true);
            if (j == k) addRange(j, false);   // từ dài hơn bắt đầu bằng đúng các âm tiết đã gõ (gợi ý)
        }
    }

    int pageCount() const { return (int)std::min<size_t>(cands.size() - (size_t)page * pageSize, (size_t)pageSize); }

    static const Pair* find(const std::vector<Pair>& t, const uint8_t* s, size_t n) {
        size_t lo = 0, hi = t.size();
        while (lo < hi) {
            size_t m = (lo + hi) / 2;
            size_t l = std::min<size_t>(t[m].sl, n);
            int c = memcmp(t[m].src, s, l);
            if (c == 0) c = (int)t[m].sl - (int)n;
            if (c < 0) lo = m + 1; else hi = m;
        }
        if (lo < t.size() && t[lo].sl == n && !memcmp(t[lo].src, s, n)) return &t[lo];
        return nullptr;
    }

    // Giản → Phồn: cụm dài nhất trước, rồi từng chữ (kiểu OpenCC s2t)
    std::string convert(const std::string& s) const {
        if (!traditional) return s;
        std::vector<size_t> starts;
        for (size_t i = 0; i < s.size();) {
            starts.push_back(i);
            unsigned char c = s[i]; i += c < 0x80 ? 1 : (c >> 5) == 6 ? 2 : (c >> 4) == 14 ? 3 : 4;
        }
        starts.push_back(s.size());
        std::string r;
        for (size_t a = 0; a + 1 < starts.size();) {
            bool done = false;
            for (size_t len = std::min(kMaxPhraseChars, starts.size() - 1 - a); len >= 2 && !done; --len) {
                const Pair* p = find(phrases, (const uint8_t*)s.data() + starts[a], starts[a + len] - starts[a]);
                if (p) { r.append((const char*)p->dst, p->dl); a += len; done = true; }
            }
            if (done) continue;
            const Pair* p = find(chars, (const uint8_t*)s.data() + starts[a], starts[a + 1] - starts[a]);
            if (p) r.append((const char*)p->dst, p->dl); else r.append(s, starts[a], starts[a + 1] - starts[a]);
            ++a;
        }
        return r;
    }

    void reparse() {
        segment(); buildPreedit();
        if (sylIds.empty()) { cands.clear(); page = 0; } else lookup();
        if (!letters.empty() && mayBeAbbreviated()) addAbbreviations();
    }

    // Bỏ phần chữ la-tinh một ứng viên đã dùng
    void consume(size_t cut) {
        letters.erase(0, std::min(cut, letters.size()));
        while (!letters.empty() && letters.front() == '\'') letters.erase(letters.begin());
        reparse();
    }

    // Dấu câu toàn góc tương ứng phím ASCII
    static const char* fullWidth(uint32_t ch) {
        switch (ch) {
            case ',': return "，";  case '.': return "。";  case '?': return "？";  case '!': return "！";
            case ':': return "：";  case ';': return "；";  case '(': return "（";  case ')': return "）";
            case '[': return "【";  case ']': return "】";  case '<': return "《";  case '>': return "》";
            case '\\': return "、"; case '^': return "……"; case '_': return "——"; case '$': return "￥";
            case '"': return "“";  case '\'': return "‘";
            default: return nullptr;
        }
    }
};

static bool loadTable(Cur& c, uint32_t n, std::vector<Pair>& t) {
    t.reserve(n);
    for (uint32_t i = 0; i < n; ++i) {
        Pair p; p.sl = (uint8_t)c.u8(); p.src = c.take(p.sl); p.dl = (uint8_t)c.u8(); p.dst = c.take(p.dl);
        if (!c.ok || !p.sl) return false;
        t.push_back(p);
    }
    return true;
}

extern "C" {

dk_han* dk_han_open(const void* data, size_t size) {
    if (!data || size < 24) return nullptr;
    Cur c{(const uint8_t*)data, (const uint8_t*)data + size};
    if (memcmp(c.p, "DKHN", 4) != 0) return nullptr;
    c.p += 4;
    if (c.u32() != kVersion) return nullptr;
    uint32_t nSyl = c.u32(), nWords = c.u32(), nChars = c.u32(), nPhr = c.u32();
    if (nSyl == 0 || nSyl > 4096 || nWords > 2000000 || nChars > 200000 || nPhr > 2000000) return nullptr;
    dk_han* h = new dk_han();
    bool good = true;
    for (uint32_t i = 0; i < nSyl && good; ++i) {
        uint32_t l = c.u8(); const uint8_t* s = c.take(l);
        if (!c.ok || l == 0 || l > 6) { good = false; break; }
        h->syl.emplace_back((const char*)s, l);
        if (i && h->syl[i - 1] >= h->syl[i]) good = false;   // phải tăng dần để tra nhị phân
    }
    h->words.reserve(nWords);
    for (uint32_t i = 0; i < nWords && good; ++i) {
        Word w; w.nKey = (uint8_t)c.u8(); w.key = c.take((size_t)w.nKey * 2); w.len = (uint8_t)c.u8(); w.text = c.take(w.len); w.weight = (uint8_t)c.u8();
        if (!c.ok || w.nKey == 0 || w.len == 0) { good = false; break; }
        for (int k = 0; k < w.nKey; ++k) if (keyAt(w, k) >= nSyl) good = false;
        h->words.push_back(w);
    }
    if (good) good = loadTable(c, nChars, h->chars) && loadTable(c, nPhr, h->phrases);
    if (!good) { delete h; return nullptr; }
    return h;
}

void dk_han_close(dk_han* h) { delete h; }

int dk_han_set_option(dk_han* h, int option, int value) {
    if (!h) return 0;
    if (option == DK_HAN_OPT_TRADITIONAL) { h->traditional = value != 0; h->reparse(); return 1; }   // tra lại để loại chữ trùng sau khi đổi
    if (option == DK_HAN_OPT_PAGE_SIZE) { if (value < 1 || value > 9) return 0; h->pageSize = value; h->page = 0; return 1; }
    return 0;
}

int dk_han_key(dk_han* h, uint32_t ch, dk_han_result* out) {
    h->out.clear();
    if (out) { out->consumed = 0; out->commit = ""; }
    h->afterDigit = false;
    if (ch == 0x08) {
        if (h->letters.empty()) return 0;
        h->letters.pop_back(); h->reparse();
        if (out) out->consumed = 1;
        return 1;
    }
    if (ch >= 'A' && ch <= 'Z') ch += 32;
    bool ok = (ch >= 'a' && ch <= 'z') || (ch == '\'' && !h->letters.empty());
    if (!ok) return 0;
    if (out) out->consumed = 1;
    if (h->letters.size() >= kMaxLetters) return 1;     // đầy: nuốt phím, không đổi
    h->letters.push_back((char)ch);
    h->reparse();
    return 1;
}

int dk_han_select(dk_han* h, int index, dk_han_result* out) {
    h->out.clear();
    if (out) { out->consumed = 0; out->commit = ""; }
    if (index < 0 || index >= h->pageCount()) return 0;
    const Cand& c = h->cands[(size_t)h->page * h->pageSize + index];
    h->out = c.text;
    h->consume(c.cut);
    if (out) { out->consumed = 1; out->commit = h->out.c_str(); }
    return 1;
}

int dk_han_commit_raw(dk_han* h, dk_han_result* out) {
    h->out.clear();
    if (out) { out->consumed = 0; out->commit = ""; }
    if (h->letters.empty()) return 0;
    for (char ch : h->letters) if (ch != '\'') h->out.push_back(ch);
    h->letters.clear(); h->reparse();
    if (out) { out->consumed = 1; out->commit = h->out.c_str(); }
    return 1;
}

int dk_han_commit_first(dk_han* h, dk_han_result* out) {
    h->out.clear();
    if (out) { out->consumed = 0; out->commit = ""; }
    if (h->letters.empty()) return 0;
    std::string all;
    while (!h->cands.empty() && h->cands.front().cut > 0) {
        all += h->cands.front().text;
        h->consume(h->cands.front().cut);
    }
    for (char ch : h->letters) if (ch != '\'') all.push_back(ch);
    h->letters.clear(); h->reparse();
    h->out = all;
    if (out) { out->consumed = 1; out->commit = h->out.c_str(); }
    return 1;
}

int dk_han_is_punct(const dk_han* h, uint32_t ch) {
    if (h->afterDigit && (ch == '.' || ch == ',' || ch == ':')) return 0;
    return dk_han::fullWidth(ch) != nullptr;
}

const char* dk_han_punct(dk_han* h, uint32_t ch) {
    if (!dk_han_is_punct(h, ch)) { dk_han_note(h, ch); return nullptr; }
    h->afterDigit = false;
    if (ch == '"') { h->openDouble = !h->openDouble; return h->openDouble ? "“" : "”"; }
    if (ch == '\'') { h->openSingle = !h->openSingle; return h->openSingle ? "‘" : "’"; }
    return dk_han::fullWidth(ch);
}

void dk_han_note(dk_han* h, uint32_t ch) { h->afterDigit = ch >= '0' && ch <= '9'; }

void dk_han_reset(dk_han* h) { h->letters.clear(); h->out.clear(); h->reparse(); }

const char* dk_han_preedit(const dk_han* h) { return h->preedit.c_str(); }
int dk_han_candidate_count(const dk_han* h) { return h->cands.empty() ? 0 : h->pageCount(); }
const char* dk_han_candidate(const dk_han* h, int i) {
    return i >= 0 && i < dk_han_candidate_count(h) ? h->cands[(size_t)h->page * h->pageSize + i].text.c_str() : "";
}
int dk_han_page(const dk_han* h) { return h->page; }
int dk_han_page_total(const dk_han* h) { return h->cands.empty() ? 0 : ((int)h->cands.size() + h->pageSize - 1) / h->pageSize; }
int dk_han_flip(dk_han* h, int delta) {
    int total = dk_han_page_total(h), np = h->page + (delta > 0 ? 1 : -1);
    if (total == 0 || np < 0 || np >= total) return 0;
    h->page = np; return 1;
}
const char* dk_han_convert(dk_han* h, const char* s) { h->convBuf = h->convert(s ? s : ""); return h->convBuf.c_str(); }

} // extern "C"
