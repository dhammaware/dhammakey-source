/*
 * SPDX-FileCopyrightText: 2026 Ujudhammo
 * SPDX-License-Identifier: PolyForm-Noncommercial-1.0.0
 * Copyright (C) 2026 Ujudhammo. See LICENSE.
 */
#pragma once
// Luật xử lý phím của DhammaKey trên Linux, KHÔNG phụ thuộc IBus (để thử được bằng core/tests-linux).
// Cùng hành vi với bản macOS/Windows: Ctrl+Shift+Space (hoặc Ctrl+`) chuyển Việt ↔ Anh, Ctrl+Shift+P bật/tắt Pāli,
// Alt phải + chữ ra chữ Pāli, tự tắt ở ô mật khẩu/PIN, thanh địa chỉ, ô email/số, cửa sổ dòng lệnh.
#include <cstdint>
#include <string>
#include "dhammakey.h"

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
};

class Logic {
public:
    Logic();
    ~Logic();
    void loadSettings();                 // đọc ~/.config/dhammakey/settings.ini
    int method() const;
    int lastViet() const { return lastMethod_; }
    void setPurpose(int purpose) { purpose_ = purpose; }
    Result setMethod(int m);             // lưu lại; chốt chữ đang soạn
    Result key(uint32_t keyval, uint32_t keycode, uint32_t state);
    Result commitNow();                  // chuyển ô, bấm chuột...: chốt chữ đang soạn
    void reset();
    bool composing() const { return composing_; }
    bool guarded() const;                // đang ở ô cần gõ nguyên chữ
private:
    Result consume(const dk_result& r);
    dk_engine* eng_;
    bool composing_ = false, rightAlt_ = false;
    int lastMethod_ = DK_METHOD_TELEX, purpose_ = FREE;
    bool gPass_ = true, gUrl_ = true, gConsole_ = true, gAscii_ = true;
};
}  // namespace dklinux
