/*
 * SPDX-FileCopyrightText: 2026 Devamanussānaṃ
 * SPDX-License-Identifier: PolyForm-Noncommercial-1.0.0
 * Copyright (C) 2026 Devamanussānaṃ. See LICENSE.
 */
// MacConflict - dò và tắt bộ gõ tiếng Việt khác trên macOS (dùng ở trang "Bộ gõ khác" của Bảng điều khiển).
// Hai loại:
//   1. Nguồn nhập tiếng Việt khác trong danh sách Nguồn nhập (bộ gõ có sẵn của Apple: Telex, Simple Telex,
//      VNI, VIQR; hoặc bộ gõ của hãng khác). Mỗi lúc macOS chỉ dùng một nguồn nhập, nên không gõ chồng,
//      nhưng dễ chọn nhầm (Control + Cách). Tắt = bỏ khỏi danh sách (TISDisableInputSource), không xoá.
//   2. Chương trình gõ tiếng Việt chạy nền (OpenKey, EVKey, GoTiengViet, NAKL…): bắt phím của mọi nguồn
//      nhập, nên chạy cùng DhammaKey sẽ biến chữ hai lần. Tắt = thoát chương trình, không xoá; mục tự chạy
//      khi mở máy phải tắt ở Cài đặt hệ thống → Cài đặt chung → Mục đăng nhập (macOS không cho ứng dụng
//      khác gỡ mục đăng nhập của chương trình kia).
#pragma once
#include <string>
#include <vector>

namespace macconflict {

struct Item {
    bool app = false;   // true: chương trình chạy nền; false: nguồn nhập
    std::string id;     // mã nguồn nhập hoặc mã gói của chương trình
    std::string name;   // tên hiển thị
};

std::vector<Item> Find();

struct Result {
    std::vector<std::string> failed;  // tên mục chưa tắt được
    bool quitApps = false;            // có thoát chương trình nào không (để nhắc tắt Mục đăng nhập)
};
Result DisableAll();   // tắt hết (nguồn nhập mọi hãng + chương trình nền) và nhớ lại những gì đã tắt

// Chỉ tắt nguồn nhập tiếng Việt CÓ SẴN CỦA APPLE (Telex, Simple Telex, VNI, VIQR của
// com.apple.inputmethod.VietnameseIM) — không đụng chương trình gõ của hãng khác (OpenKey, EVKey…),
// vì tắt chương trình người dùng đang chạy cần được hỏi trước, không tự ý làm.
// Dùng để tự chạy một lần lúc bộ gõ kích hoạt lần đầu (DhammaKeyController), không cần mở Bảng điều khiển
// (Bảng điều khiển là app riêng, có thể bị Gatekeeper chặn khi chưa ký; bộ gõ chạy qua InputMethodKit thì không).
Result DisableAppleBuiltIn();

// Bật các nguồn nhập của DhammaKey (đã đăng ký nhưng chưa bật thì macOS không chọn được, và
// SelectDhammaKey chỉ chọn nguồn đang bật). Gọi TRƯỚC khi tắt nguồn nhập khác (trình cài dùng).
// Trả về true nếu bật được ít nhất một nguồn.
bool EnableDhammaKey();

// Đăng ký bộ gõ tại appPath rồi bật, THỬ LẠI tới `seconds` giây: ngay sau TISRegisterInputSource macOS thường
// chưa đưa nguồn nhập vào danh sách, bật một lần là hụt và người dùng phải thêm tay bằng dấu +.
// Trả về true khi đã có nguồn nhập DhammaKey được bật.
bool RegisterAndEnableDhammaKey(const char* appPath, int seconds);

// Những gì DhammaKey đã tắt (để hiện nút "Bật lại"); rỗng nếu chưa tắt gì
std::vector<std::string> TurnedOff();
// Bật lại đúng những nguồn nhập đã tắt và mở lại chương trình đã thoát; trả về mục chưa bật lại được
std::vector<std::string> RestoreAll();

// Mở Cài đặt hệ thống ở trang Mục đăng nhập (Login Items)
void OpenLoginItems();

// Ẩn biểu tượng ở Dock (chế độ nền) — dùng khi Bảng điều khiển chạy chỉ để hiện thông báo nhỏ
void HideFromDock();

}  // namespace macconflict
