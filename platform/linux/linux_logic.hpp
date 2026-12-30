/*
 * SPDX-FileCopyrightText: 2026 Devamanussānaṃ
 * SPDX-License-Identifier: PolyForm-Noncommercial-1.0.0
 * Copyright (C) 2026 Devamanussānaṃ. See LICENSE.
 */
#pragma once
// Luật xử lý phím của DhammaKey trên Linux, KHÔNG phụ thuộc IBus (để thử được bằng core/tests-linux).
// Cùng hành vi với bản macOS/Windows: Ctrl+Shift+Space xoay vòng Việt → Pāli → Hoa → Anh, Ctrl+` bật/tắt kiểu đang gõ, Ctrl+Shift+P bật/tắt Pāli,
// Kiểu Hán (Pinyin, Beta) như bản Windows: gõ pinyin, chọn chữ bằng Cách hoặc 1–9 trong bảng của IBus.
// Alt phải + chữ ra chữ Pāli, tự tắt ở ô mật khẩu/PIN, thanh địa chỉ, ô email/số, cửa sổ dòng lệnh.
#include <cstdint>
#include <string>
#include <vector>
#include "dhammakey.h"
#include "dhammakey_han.h"

namespace dklinux {
// Mặt nạ trạng thái (giống IBus/X11)
enum : uint32_t { SHIFT = 1, LOCK = 2, CONTROL = 4, ALT = 8, MOD5 = 0x80, SUPER = 1u << 26, RELEASE = 1u << 30 };
// Mục đích ô nhập (giống GTK/IBus InputPurpose)
enum Purpose { FREE = 0, ALPHA = 1, DIGITS = 2, NUMBER = 3, PHONE = 4, URL = 5, EMAIL = 6, NAME = 7, PASSWORD = 8, PIN = 9, TERMINAL = 10 };

struct Result {
    bool handled = false;           // true: bộ gõ đã xử lý phím, KHÔNG chuyển phím gốc
    bool preeditChanged = false;    // cập nhật chữ đang soạn (preedit)
    std::string preedit;            // chữ đang soạn (rỗng: xoá)
    std::string commit;             // chữ cần chốt vào ô nhập (trước khi phím đi tiếp)
    bool methodChanged = false;     // đổi kiểu gõ (để hiện thông báo/menu)
    bool candidatesChanged = false; // vẽ lại (hoặc ẩn, khi rỗng) bảng chọn chữ Hán
    std::vector<std::string> candidates;   // ứng viên của trang hiện tại
    int page = 0, pages = 0;
    int hud = -1;                   // >= 0: hiện popup theo số kiểu gõ này (Shift đổi Trung/Anh trong kiểu Hán)
};

class Logic {
public:
    Logic();
    ~Logic();
    void loadSettings();                 // đọc ~/.config/dhammakey/settings.ini
    int method() const;
    int lastViet() const { return lastMethod_; }
    bool hanTraditional() const { return hanTrad_; }
    void setHanTraditional(bool on);    // Giản thể / Phồn thể từ menu; lưu lại
    void setPurpose(int purpose) { purpose_ = purpose; }
    Result setMethod(int m);             // lưu lại; chốt chữ đang soạn
    Result key(uint32_t keyval, uint32_t keycode, uint32_t state);
    Result commitNow();                  // chuyển ô, bấm chuột...: chốt chữ đang soạn
    void reset();
    bool composing() const { return composing_; }
    bool hanAvailable();                 // đã bật thử nghiệm và có bảng dữ liệu
    bool vietEnabled() const { return vietOn_; }
    bool paliEnabled() const { return paliOn_; }
    Result hanSelect(int index);         // bấm chuột vào ứng viên
    Result hanFlip(int delta);           // nút lật trang của bảng chọn
    bool guarded() const;                // đang ở ô cần gõ nguyên chữ
private:
    Result consume(const dk_result& r);
    bool hanEnsure();                    // nạp bảng khi cần
    bool hanComposing() const;
    Result hanState();                   // chữ đang soạn và bảng chọn hiện tại
    Result hanCommitRaw();
    Result hanKey(uint32_t keyval, uint32_t state);   // phím khi đang ở kiểu Hán
    dk_han* han_ = nullptr;
    std::vector<char> hanData_;          // phải sống lâu hơn han_
    bool hanOn_ = false, hanBeta_ = false, hanTrad_ = false;
    bool hanAscii_ = false;          // đang tạm gõ tiếng Anh trong kiểu Hán (nhấn nhả Shift)
    long long shiftAt_ = 0;          // lúc Shift được nhấn một mình (ms), 0: không chờ
    bool vietOn_ = true, paliOn_ = true;   // ngôn ngữ đang bật (Bảng điều khiển)
    dk_engine* eng_;
    bool composing_ = false, rightAlt_ = false;
    int lastMethod_ = DK_METHOD_TELEX, lastOn_ = DK_METHOD_TELEX, purpose_ = FREE;
    bool gPass_ = true, gUrl_ = true, gConsole_ = true, gAscii_ = true;
};
}  // namespace dklinux
