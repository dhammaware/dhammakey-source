/*
 * SPDX-FileCopyrightText: 2026 Devamanussānaṃ
 * SPDX-License-Identifier: PolyForm-Noncommercial-1.0.0
 * Copyright (C) 2026 Devamanussānaṃ. See LICENSE.
 */

// Chữ của menu và khung báo (29/12/2026): mỗi câu một dòng, theo thứ tự Việt, Anh, Hoa giản thể.
// Thêm ngôn ngữ thì thêm một giá trị ở mọi dòng và một tham số ở hàm tr; thiếu là không biên dịch được.
#pragma once

#define DK_TXT_CHARSET L"Bảng mã: ", L"Charset: ", L"字符编码："
#define DK_TXT_CHARSET2 L"Bảng mã", L"Charset", L"字符编码"
#define DK_TXT_CHINESE_BETA L"Hán · Beta", L"Chinese · Beta", L"中文 · Beta"
#define DK_TXT_OFF L"Tắt", L"Off", L"关闭"
#define DK_TXT_DIACRITICS_OFF_FOR_NOW L" — tạm tắt gõ dấu", L" — diacritics off for now", L" — 暂时关闭加符号"
#define DK_TXT_WARNING L"Cảnh báo: ", L"Warning: ", L"注意："
#define DK_TXT_IS_RUNNING_AND_MAY_CAUSE_WRONG_TYP L" đang chạy, có thể gõ sai. Hãy thoát chương trình ấy.", L" is running and may cause wrong typing. Please quit it.", L" 正在运行，可能导致输入错误。请退出该程序。"
#define DK_TXT_RIGHT_CLICK_TO_CHOOSE_A_MODE L" (bấm chuột phải để chọn kiểu gõ)", L" (right-click to choose a mode)", L"（右键选择输入方式）"
#define DK_TXT_OFF_TYPE_ENGLISH L"Tắt – gõ tiếng Anh", L"Off – type English", L"关闭 – 输入英文"
#define DK_TXT_CHINESE_PINYIN_BETA L"Hán (Pinyin) · Beta", L"Chinese (Pinyin) · Beta", L"中文（拼音）· Beta"
#define DK_TXT_CONVERT_TEXT L"Chuyển mã văn bản…", L"Convert text…", L"文字编码转换…"
#define DK_TXT_DHAMMAKEY_CONTROL_PANEL L"Bảng điều khiển DhammaKey…", L"DhammaKey control panel…", L"DhammaKey 控制面板…"
#define DK_TXT_VIETNAMESE L"Tiếng Việt", L"Vietnamese", L"越南语"
#define DK_TXT_CHINESE L"Tiếng Hoa", L"Chinese", L"中文"
#define DK_TXT_MENU_CHINESE L"Tiếng Hoa · Beta", L"Chinese · Beta", L"中文 · Beta"
#define DK_TXT_MENU_PALI L"Pāli và Sanskrit", L"Pāli and Sanskrit", L"巴利语和梵语"
#define DK_TXT_INPUT_STYLE L"Kiểu gõ: ", L"Typing style: ", L"输入方式："
#define DK_TXT_SIMPLIFIED L"Giản thể  汉字", L"Simplified  汉字", L"简体  汉字"
#define DK_TXT_TRADITIONAL L"Phồn thể  漢字", L"Traditional  漢字", L"繁体  漢字"
#define DK_TXT_UNICODE_PRECOMPOSED L"Unicode dựng sẵn", L"Unicode precomposed", L"Unicode 预组合"
#define DK_TXT_UNICODE_COMBINING L"Unicode tổ hợp", L"Unicode combining", L"Unicode 组合"
#define DK_TXT_NCR_DECIMAL L"NCR thập phân", L"NCR decimal", L"NCR 十进制"
#define DK_TXT_NCR_HEXADECIMAL L"NCR thập lục", L"NCR hexadecimal", L"NCR 十六进制"
#define DK_TXT_DEFAULT L"Mặc định", L"Default", L"默认"
#define DK_TXT_OLD_FONTS L"Phông cũ", L"Old fonts", L"旧字体"
#define DK_TXT_PLAIN_TEXT L"Chữ thường", L"Plain text", L"纯文本"
// Loại ô đang tạm tắt gõ dấu: câu Việt lấy từ guard::KindName, ở đây chỉ Anh và Hoa
#define DK_TXT_FIELD_PASSWORD L"Password field", L"密码框"
#define DK_TXT_FIELD_URL L"Address bar", L"地址栏"
#define DK_TXT_FIELD_CONSOLE L"Command line", L"命令行"
#define DK_TXT_FIELD_EMAIL_NUMBER L"Email or number field", L"邮箱或数字框"
