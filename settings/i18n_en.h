/*
 * SPDX-FileCopyrightText: 2026 Ujudhammo
 * SPDX-License-Identifier: PolyForm-Noncommercial-1.0.0
 * Copyright (C) 2026 Ujudhammo. See LICENSE.
 */

// Bảng dịch Việt → Anh cho các trang của Bảng điều khiển (bước 2, 0.4.0).
// Khoá là đúng chuỗi tiếng Việt đang hiển thị; chuỗi không có trong bảng giữ nguyên tiếng Việt.
#pragma once
#include <QHash>
#include <QString>

static QString dkEnglish(const QString& vi) {
    static const QHash<QString, QString> kTable = {
        {QStringLiteral(R"DK(Góp ý)DK"), QStringLiteral(R"DK(Feedback)DK")},
        {QStringLiteral(R"DK(Loại)DK"), QStringLiteral(R"DK(Type)DK")},
        {QStringLiteral(R"DK(Báo lỗi)DK"), QStringLiteral(R"DK(Report a bug)DK")},
        {QStringLiteral(R"DK(Đề nghị tính năng)DK"), QStringLiteral(R"DK(Suggest a feature)DK")},
        {QStringLiteral(R"DK(Gửi kèm phiên bản DhammaKey và macOS)DK"), QStringLiteral(R"DK(Include the DhammaKey and macOS versions)DK")},
        {QStringLiteral(R"DK(Giúp tìm lỗi nhanh hơn. Không gửi thông tin cá nhân nào khác)DK"), QStringLiteral(R"DK(Helps find the problem sooner. No other personal information is sent)DK")},
        {QStringLiteral(R"DK(Gửi góp ý)DK"), QStringLiteral(R"DK(Send feedback)DK")},
        {QStringLiteral(R"DK(Cập nhật)DK"), QStringLiteral(R"DK(Updates)DK")},
        {QStringLiteral(R"DK(Đang dùng DhammaKey 0.4.0)DK"), QStringLiteral(R"DK(Using DhammaKey 0.4.0)DK")},
        {QStringLiteral(R"DK(Kiểm tra cập nhật)DK"), QStringLiteral(R"DK(Check for updates)DK")},
        {QStringLiteral(R"DK(Tự kiểm tra cập nhật mỗi tuần)DK"), QStringLiteral(R"DK(Check for updates every week)DK")},
        {QStringLiteral(R"DK(Khi có bản mới, DhammaKey hỏi trước khi tải về)DK"), QStringLiteral(R"DK(When a new version is out, DhammaKey asks before downloading)DK")},
        {QStringLiteral(R"DK(Tự cập nhật)DK"), QStringLiteral(R"DK(Update automatically)DK")},
        {QStringLiteral(R"DK(Tải và đặt bản vá nhỏ ở nền, không hỏi; có hiệu lực khi mở lại ứng dụng)DK"), QStringLiteral(R"DK(Downloads and applies small patches in the background without asking; takes effect when you reopen apps)DK")},
        {QStringLiteral(R"DK(Có gì mới)DK"), QStringLiteral(R"DK(What's new)DK")},
        {QStringLiteral(R"DK(Giao diện)DK"), QStringLiteral(R"DK(Appearance)DK")},
        {QStringLiteral(R"DK(Chọn ngôn ngữ cho cửa sổ này. Tên các mục và nội dung các trang đổi ngay)DK"), QStringLiteral(R"DK(Choose the language of this window. Section names and page content change right away)DK")},
        {QStringLiteral(R"DK(Giao diện cửa sổ cài đặt)DK"), QStringLiteral(R"DK(Look of this window)DK")},
        {QStringLiteral(R"DK(Vừa: sáng, nhẹ nhàng · Tối: dịu mắt ban đêm · Cổ kính: màu giấy bối diệp)DK"), QStringLiteral(R"DK(Light: bright and plain · Dark: easy on the eyes at night · Classic: the colour of palm-leaf paper)DK")},
        {QStringLiteral(R"DK(Chữ trên biểu tượng ở thanh menu)DK"), QStringLiteral(R"DK(Letter on the menu bar icon)DK")},
        {QStringLiteral(R"DK(Chữ bản địa theo văn tự của kiểu gõ: Vi, Pā, अ, က, ก, 中, 한, あ, 喃. Đổi xong, bấm vào chỗ gõ chữ là biểu tượng đổi theo)DK"), QStringLiteral(R"DK(Native letters follow the script of the input method: Vi, Pā, अ, က, ก, 中, 한, あ, 喃. After changing this, click into a text field and the icon follows)DK")},
        {QStringLiteral(R"DK(Chữ Latinh:  V · P · E)DK"), QStringLiteral(R"DK(Latin letters:  V · P · E)DK")},
        {QStringLiteral(R"DK(Chữ bản địa:  Vi · Pā · EN)DK"), QStringLiteral(R"DK(Native letters:  Vi · Pā · EN)DK")},
        {QStringLiteral(R"DK(Bộ gõ khác)DK"), QStringLiteral(R"DK(Other keyboards)DK")},
        {QStringLiteral(R"DK(Chọn DhammaKey ở biểu tượng bàn phím trên thanh menu)DK"), QStringLiteral(R"DK(Choose DhammaKey from the keyboard icon on the menu bar)DK")},
        {QStringLiteral(R"DK(Tắt)DK"), QStringLiteral(R"DK(Off)DK")},
        {QStringLiteral(R"DK(Bộ gõ tiếng Việt có sẵn của macOS (Telex, Simple Telex, VNI, VIQR) nằm chung danh sách nguồn nhập, dễ chọn nhầm. Chương trình OpenKey, EVKey, GoTiengViet… chạy cùng lúc với DhammaKey sẽ làm chữ bị biến hai lần (gõ sai dấu). Tắt ở đây không xoá gì: bộ gõ của macOS thêm lại được ở Cài đặt hệ thống → Bàn phím → Nguồn nhập; chương trình khác mở lại được từ thư mục Ứng dụng.)DK"), QStringLiteral(R"DK(The Vietnamese input methods built into macOS (Telex, Simple Telex, VNI, VIQR) sit in the same input source list and are easy to pick by mistake. Programs such as OpenKey, EVKey, GoTiengViet… running together with DhammaKey transform the letters twice (wrong marks). Turning them off here deletes nothing: the macOS input methods can be added again in System Settings → Keyboard → Input Sources; other programs can be opened again from the Applications folder.)DK")},
        {QStringLiteral(R"DK(Tự tắt gõ dấu)DK"), QStringLiteral(R"DK(Auto-off diacritics)DK")},
        {QStringLiteral(R"DK(Ở những ô sau, phím nào ra chữ nấy: không thêm dấu tiếng Việt, không đổi chữ Pāli, không đổi bảng mã. Rời ô là gõ dấu lại như cũ.)DK"), QStringLiteral(R"DK(In the fields below, each key gives its own letter: no Vietnamese marks are added, Pāli letters and character sets are not changed. Leaving the field restores normal typing.)DK")},
        {QStringLiteral(R"DK(Ô mật khẩu)DK"), QStringLiteral(R"DK(Password fields)DK")},
        {QStringLiteral(R"DK(Áp dụng cho ô mật khẩu và ô mã PIN, ở trình duyệt (kể cả cửa sổ ẩn danh) lẫn ứng dụng. Tắt: gõ <b>Tieengs</b> vào ô mật khẩu sẽ ra <b>Tiếng</b> — dễ gõ sai mật khẩu.)DK"), QStringLiteral(R"DK(Applies to password and PIN fields, in browsers (including private windows) and in apps. If turned off, typing <b>Tieengs</b> in a password field gives <b>Tiếng</b>, which makes it easy to mistype a password.)DK")},
        {QStringLiteral(R"DK(Không bao giờ làm sai mật khẩu. Nên để bật)DK"), QStringLiteral(R"DK(Never alters a password. Best left on)DK")},
        {QStringLiteral(R"DK(Thanh địa chỉ web)DK"), QStringLiteral(R"DK(Web address bar)DK")},
        {QStringLiteral(R"DK(Địa chỉ web chỉ có chữ không dấu. Nếu bạn quen gõ <b>từ khoá tiếng Việt</b> ngay trên thanh địa chỉ để tìm kiếm, hãy <b>tắt</b> mục này để vẫn gõ được dấu ở đó.)DK"), QStringLiteral(R"DK(Web addresses have no diacritics. If you are used to typing <b>Vietnamese search words</b> straight into the address bar, <b>turn this off</b> so marks can still be typed there.)DK")},
        {QStringLiteral(R"DK(Chrome, Edge, Firefox, Cốc Cốc… gõ địa chỉ web không bị thêm dấu)DK"), QStringLiteral(R"DK(Chrome, Edge, Firefox, Cốc Cốc…: web addresses are typed without added marks)DK")},
        {QStringLiteral(R"DK(Cửa sổ dòng lệnh)DK"), QStringLiteral(R"DK(Command-line windows)DK")},
        {QStringLiteral(R"DK(Lệnh và đường dẫn không dùng dấu tiếng Việt, nên tự tắt để gõ lệnh không bị biến chữ.)DK"), QStringLiteral(R"DK(Commands and paths do not use Vietnamese marks, so typing turns off automatically to keep commands unchanged.)DK")},
        {QStringLiteral(R"DK(Terminal, iTerm… gõ lệnh không bị biến chữ)DK"), QStringLiteral(R"DK(Terminal, iTerm…: commands are typed unchanged)DK")},
        {QStringLiteral(R"DK(Ô email và ô số)DK"), QStringLiteral(R"DK(Email and number fields)DK")},
        {QStringLiteral(R"DK(Chỉ áp dụng cho ô mà ứng dụng khai báo là ô email, số hoặc điện thoại. Tắt nếu bạn cần gõ dấu ở những ô đó.)DK"), QStringLiteral(R"DK(Applies only to fields that the app declares as email, number or phone fields. Turn off if you need to type marks in those fields.)DK")},
        {QStringLiteral(R"DK(Ô nhập email, số, số điện thoại: gõ chữ không dấu)DK"), QStringLiteral(R"DK(Email, number and phone fields: letters are typed without marks)DK")},
        {QStringLiteral(R"DK(Biểu tượng ở thanh menu hiện trạng thái tắt khi đang ở những ô này. Đổi ở đây có hiệu lực ngay khi bạn quay lại gõ.)DK"), QStringLiteral(R"DK(The menu bar icon shows the off state while you are in these fields. Changes here take effect as soon as you return to typing.)DK")},
        {QStringLiteral(R"DK(Phím tắt)DK"), QStringLiteral(R"DK(Shortcuts)DK")},
        {QStringLiteral(R"DK(Bật / tắt tiếng Việt)DK"), QStringLiteral(R"DK(Turn Vietnamese on / off)DK")},
        {QStringLiteral(R"DK(Hoặc chọn "Tắt" trong menu của biểu tượng trên thanh menu; Control + ` cũng được nếu bàn phím có phím này)DK"), QStringLiteral(R"DK(Or choose "Off" in the menu of the menu bar icon; Control + ` also works if the keyboard has that key)DK")},
        {QStringLiteral(R"DK(⌃ ⇧ Cách)DK"), QStringLiteral(R"DK(⌃ ⇧ Space)DK")},
        {QStringLiteral(R"DK(Bật / tắt gõ Pāli)DK"), QStringLiteral(R"DK(Turn Pāli typing on / off)DK")},
        {QStringLiteral(R"DK(Chế độ Pāli Velthuis)DK"), QStringLiteral(R"DK(Pāli Velthuis mode)DK")},
        {QStringLiteral(R"DK(Chọn kiểu gõ, mở cài đặt)DK"), QStringLiteral(R"DK(Choose the input method, open settings)DK")},
        {QStringLiteral(R"DK(Bấm vào biểu tượng DhammaKey trên thanh menu)DK"), QStringLiteral(R"DK(Click the DhammaKey icon on the menu bar)DK")},
        {QStringLiteral(R"DK(Pāli và Sanskrit)DK"), QStringLiteral(R"DK(Pāli and Sanskrit)DK")},
        {QStringLiteral(R"DK(Chữ niggahīta)DK"), QStringLiteral(R"DK(Niggahīta letter)DK")},
        {QStringLiteral(R"DK(Niggahīta viết <b>ṃ</b> (chấm dưới, bản VRI) hoặc <b>ṁ</b> (chấm trên, bản PTS). Chọn một kiểu cho thống nhất; đổi ở đây là đổi cả phím Option + m.)DK"), QStringLiteral(R"DK(Niggahīta is written <b>ṃ</b> (dot below, VRI edition) or <b>ṁ</b> (dot above, PTS edition). Choose one and keep to it; changing it here also changes the Option + m key.)DK")},
        {QStringLiteral(R"DK(Cách viết âm mũi niggahīta trong Pāli)DK"), QStringLiteral(R"DK(How the niggahīta nasal is written in Pāli)DK")},
        {QStringLiteral(R"DK(ṃ  chấm dưới (VRI))DK"), QStringLiteral(R"DK(ṃ  dot below (VRI))DK")},
        {QStringLiteral(R"DK(ṁ  chấm trên (PTS))DK"), QStringLiteral(R"DK(ṁ  dot above (PTS))DK")},
        {QStringLiteral(R"DK(Chế độ Pāli (Velthuis))DK"), QStringLiteral(R"DK(Pāli mode (Velthuis))DK")},
        {QStringLiteral(R"DK(Bấm <b>Control + Shift + P</b> để vào/ra chế độ Pāli. Trong chế độ này gõ chữ La-tinh thường: <b>nibbaana</b> → nibbāna, <b>sa"ngha</b> → saṅgha, <b>~naa.na</b> → ñāṇa. Bảng đủ các tổ hợp ở bên dưới.)DK"), QStringLiteral(R"DK(Press <b>Control + Shift + P</b> to enter or leave Pāli mode. In this mode, type plain Latin letters: <b>nibbaana</b> → nibbāna, <b>sa"ngha</b> → saṅgha, <b>~naa.na</b> → ñāṇa. The full list of combinations is below.)DK")},
        {QStringLiteral(R"DK(Gõ nhanh bằng Option + phím)DK"), QStringLiteral(R"DK(Quick typing with Option + key)DK")},
        {QStringLiteral(R"DK(Giữ phím <b>Option</b> (trái hoặc phải) rồi bấm chữ trong bảng. Thêm <b>Shift</b> để ra chữ hoa (Option + Shift + a → Ā). Dùng được cả giữa từ: <b>nibb</b> + Option + <b>a</b> + <b>na</b> → nibbāna.)DK"), QStringLiteral(R"DK(Hold <b>Option</b> (left or right) and press a letter from the table. Add <b>Shift</b> for a capital (Option + Shift + a → Ā). It works in the middle of a word too: <b>nibb</b> + Option + <b>a</b> + <b>na</b> → nibbāna.)DK")},
        {QStringLiteral(R"DK(Dùng được ngay khi đang gõ tiếng Việt, không cần đổi chế độ)DK"), QStringLiteral(R"DK(Works while typing Vietnamese, no need to change mode)DK")},
        {QStringLiteral(R"DK(Ô viền đứt (ṣ ś ṛ ḥ) dùng cho Sanskrit.)DK"), QStringLiteral(R"DK(Dashed boxes (ṣ ś ṛ ḥ) are for Sanskrit.)DK")},
        {QStringLiteral(R"DK(Bảng gõ Velthuis)DK"), QStringLiteral(R"DK(Velthuis table)DK")},
        {QStringLiteral(R"DK(Gõ chữ La-tinh thường; hai chữ ghép lại thành một chữ có dấu. Chữ hoa: <b>Aa</b> → Ā, <b>.T</b> → Ṭ. Chữ kép gõ liền: <b>.t.t</b> → ṭṭ, <b>~n~n</b> → ññ.)DK"), QStringLiteral(R"DK(Type plain Latin letters; two letters combine into one letter with a mark. Capitals: <b>Aa</b> → Ā, <b>.T</b> → Ṭ. Double letters are typed one after another: <b>.t.t</b> → ṭṭ, <b>~n~n</b> → ññ.)DK")},
        {QStringLiteral(R"DK(Trong chế độ Pāli (Control + Shift + P). Ô viền đứt dùng cho Sanskrit)DK"), QStringLiteral(R"DK(In Pāli mode (Control + Shift + P). Dashed boxes are for Sanskrit)DK")},
        {QStringLiteral(R"DK(Kiểu gõ)DK"), QStringLiteral(R"DK(Input method)DK")},
        {QStringLiteral(R"DK(Kiểu gõ tiếng Việt)DK"), QStringLiteral(R"DK(Vietnamese input method)DK")},
        {QStringLiteral(R"DK(<b>Telex</b> — dấu bằng chữ:<br>s sắc · f huyền · r hỏi · x ngã · j nặng · z xoá dấu<br>aa â · ee ê · oo ô · aw ă · ow ơ · uw ư · dd đ<br>Ví dụ: <b>aa</b> → â, <b>dd</b> → đ, <b>Vieetj</b> → Việt.)DK"), QStringLiteral(R"DK(<b>Telex</b>: tone marks by letters:<br>s acute · f grave · r hook above · x tilde · j dot below · z remove the mark<br>aa â · ee ê · oo ô · aw ă · ow ơ · uw ư · dd đ<br>Examples: <b>aa</b> → â, <b>dd</b> → đ, <b>Vieetj</b> → Việt.)DK")},
        {QStringLiteral(R"DK(Telex: aa → â, s → sắc · VNI: a6 → â, 1 → sắc · VIQR: a^ → â, ' → sắc)DK"), QStringLiteral(R"DK(Telex: aa → â, s → acute · VNI: a6 → â, 1 → acute · VIQR: a^ → â, ' → acute)DK")},
        {QStringLiteral(R"DK(Bỏ dấu kiểu mới)DK"), QStringLiteral(R"DK(New-style tone placement)DK")},
        {QStringLiteral(R"DK(Chọn nơi đặt dấu ở vần oa, oe, uy.<br>Bật: <b>hoà</b>, <b>thuỷ</b> (kiểu mới). Tắt: <b>hòa</b>, <b>thủy</b> (kiểu cũ).)DK"), QStringLiteral(R"DK(Chooses where the mark goes in the vowel groups oa, oe, uy.<br>On: <b>hoà</b>, <b>thuỷ</b> (new style). Off: <b>hòa</b>, <b>thủy</b> (old style).)DK")},
        {QStringLiteral(R"DK(Bật: hoà, thuỷ · Tắt: hòa, thủy)DK"), QStringLiteral(R"DK(On: hoà, thuỷ · Off: hòa, thủy)DK")},
        {QStringLiteral(R"DK(Kiểm tra chính tả)DK"), QStringLiteral(R"DK(Spell check)DK")},
        {QStringLiteral(R"DK(Bật: gõ <b>buddha</b>, <b>majjhima</b>… không bị biến thành chữ Việt.<br>Tắt: bộ gõ luôn cố gắng thêm dấu tiếng Việt.)DK"), QStringLiteral(R"DK(On: typing <b>buddha</b>, <b>majjhima</b>… is not turned into Vietnamese.<br>Off: the input method always tries to add Vietnamese marks.)DK")},
        {QStringLiteral(R"DK(Từ không phải tiếng Việt thì giữ nguyên phím đã gõ (buddha, majjhima))DK"), QStringLiteral(R"DK(Words that are not Vietnamese keep the keys as typed (buddha, majjhima))DK")},
        {QStringLiteral(R"DK(Telex: w đứng riêng thành ư)DK"), QStringLiteral(R"DK(Telex: a lone w becomes ư)DK")},
        {QStringLiteral(R"DK(Chỉ cho Telex. Bật: <b>w</b> ở đầu từ ra <b>ư</b>; gõ <b>ww</b> để ra chữ w.<br>Tắt: w chỉ dùng để thêm dấu móc (uw → ư, ow → ơ).)DK"), QStringLiteral(R"DK(For Telex only. On: <b>w</b> at the start of a word gives <b>ư</b>; type <b>ww</b> to get the letter w.<br>Off: w is used only to add the horn mark (uw → ư, ow → ơ).)DK")},
        {QStringLiteral(R"DK(Gõ w ở đầu từ ra ư; gõ ww ra w)DK"), QStringLiteral(R"DK(w at the start of a word gives ư; ww gives w)DK")},
        {QStringLiteral(R"DK(Bảng mã)DK"), QStringLiteral(R"DK(Character set)DK")},
        {QStringLiteral(R"DK(Bảng mã quyết định <b>mã</b> của chữ được gõ ra.<br>Dùng <b>Unicode dựng sẵn</b> cho mọi việc thông thường. Các bảng mã cũ (TCVN3, VNI, VPS…) chỉ để soạn tài liệu dùng phông cũ, và phải chọn đúng phông đó.)DK"), QStringLiteral(R"DK(The character set decides the <b>code</b> of the letters typed.<br>Use <b>precomposed Unicode</b> for everything ordinary. The old sets (TCVN3, VNI, VPS…) are only for documents that use old fonts, and the matching font must be chosen.)DK")},
        {QStringLiteral(R"DK(Cho văn bản cũ phông .VnTime, VNI-Times… Chữ Pāli vẫn ra Unicode)DK"), QStringLiteral(R"DK(For old documents in fonts such as .VnTime, VNI-Times… Pāli letters are still output as Unicode)DK")},
        {QStringLiteral(R"DK(Unicode dựng sẵn (mặc định))DK"), QStringLiteral(R"DK(Precomposed Unicode (default))DK")},
        {QStringLiteral(R"DK(Unicode tổ hợp)DK"), QStringLiteral(R"DK(Combining Unicode)DK")},
        {QStringLiteral(R"DK(NCR thập phân · &#7879;)DK"), QStringLiteral(R"DK(NCR decimal · &#7879;)DK")},
        {QStringLiteral(R"DK(NCR thập lục · &#x1EC7;)DK"), QStringLiteral(R"DK(NCR hexadecimal · &#x1EC7;)DK")},
        {QStringLiteral(R"DK(Gửi kèm phiên bản DhammaKey và Windows)DK"), QStringLiteral(R"DK(Include the DhammaKey and Windows versions)DK")},
        {QStringLiteral(R"DK(Chữ trên biểu tượng ở khay hệ thống)DK"), QStringLiteral(R"DK(Letter on the system tray icon)DK")},
        {QStringLiteral(R"DK(Chỗ hiện thông báo đổi kiểu gõ)DK"), QStringLiteral(R"DK(Where to show the input mode notice)DK")},
        {QStringLiteral(R"DK(Mỗi lần đổi giữa tiếng Việt (V), Pāli (P) và tiếng Anh (E), một ô nhỏ hiện lên khoảng một giây rồi tự tắt)DK"), QStringLiteral(R"DK(Each time you switch between Vietnamese (V), Pāli (P) and English (E), a small notice appears for about a second and then fades)DK")},
        {QStringLiteral(R"DK(Dưới bánh xe trên thanh menu)DK"), QStringLiteral(R"DK(Below the wheel in the menu bar)DK")},
        {QStringLiteral(R"DK(Gần chỗ đang gõ)DK"), QStringLiteral(R"DK(Near where you are typing)DK")},
        {QStringLiteral(R"DK(Cạnh bánh xe ở khay hệ thống)DK"), QStringLiteral(R"DK(Next to the wheel in the system tray)DK")},
        {QStringLiteral(R"DK(Nhắc khi có bộ gõ khác đang chạy)DK"), QStringLiteral(R"DK(Remind me when another input method is running)DK")},
        {QStringLiteral(R"DK(Nhắc tối đa một lần mỗi ngày)DK"), QStringLiteral(R"DK(At most one reminder a day)DK")},
        {QStringLiteral(R"DK(Biểu tượng ở khay hệ thống hiện trạng thái tắt khi đang ở những ô này. Đổi ở đây có hiệu lực ngay khi bạn quay lại gõ.)DK"), QStringLiteral(R"DK(The system tray icon shows the off state while you are in these fields. Changes here take effect as soon as you return to typing.)DK")},
        {QStringLiteral(R"DK(Hoặc bấm chuột trái vào biểu tượng bánh xe ở khay hệ thống)DK"), QStringLiteral(R"DK(Or left-click the wheel icon in the system tray)DK")},
        {QStringLiteral(R"DK(Bấm chuột phải vào biểu tượng ở khay hệ thống)DK"), QStringLiteral(R"DK(Right-click the icon in the system tray)DK")},
        {QStringLiteral(R"DK(Niggahīta viết <b>ṃ</b> (chấm dưới, bản VRI) hoặc <b>ṁ</b> (chấm trên, bản PTS). Chọn một kiểu cho thống nhất; đổi ở đây là đổi cả phím Alt phải + m.)DK"), QStringLiteral(R"DK(Niggahīta is written <b>ṃ</b> (dot below, VRI edition) or <b>ṁ</b> (dot above, PTS edition). Choose one and keep to it; changing it here also changes the right Alt + m key.)DK")},
        {QStringLiteral(R"DK(Bấm <b>Ctrl + Shift + P</b> để vào/ra chế độ Pāli. Trong chế độ này gõ chữ La-tinh thường: <b>nibbaana</b> → nibbāna, <b>sa"ngha</b> → saṅgha, <b>~naa.na</b> → ñāṇa. Bảng đủ các tổ hợp ở bên dưới.)DK"), QStringLiteral(R"DK(Press <b>Ctrl + Shift + P</b> to enter or leave Pāli mode. In this mode, type plain Latin letters: <b>nibbaana</b> → nibbāna, <b>sa"ngha</b> → saṅgha, <b>~naa.na</b> → ñāṇa. The full list of combinations is below.)DK")},
        {QStringLiteral(R"DK(Gõ nhanh bằng AltGr (Alt phải) + phím)DK"), QStringLiteral(R"DK(Quick typing with AltGr (right Alt) + key)DK")},
        {QStringLiteral(R"DK(Giữ phím <b>Alt bên phải</b> rồi bấm chữ trong bảng. Thêm <b>Shift</b> để ra chữ hoa (Alt phải + Shift + a → Ā). Dùng được cả giữa từ: <b>nibb</b> + Alt phải + <b>a</b> + <b>na</b> → nibbāna.)DK"), QStringLiteral(R"DK(Hold the <b>right Alt</b> key and press a letter from the table. Add <b>Shift</b> for a capital (right Alt + Shift + a → Ā). It works in the middle of a word too: <b>nibb</b> + right Alt + <b>a</b> + <b>na</b> → nibbāna.)DK")},
        {QStringLiteral(R"DK(Trong chế độ Pāli (Ctrl + Shift + P). Ô viền đứt dùng cho Sanskrit)DK"), QStringLiteral(R"DK(In Pāli mode (Ctrl + Shift + P). Dashed boxes are for Sanskrit)DK")},
        {QStringLiteral(R"DK(Bật DhammaKey khi mở máy)DK"), QStringLiteral(R"DK(Start DhammaKey with Windows)DK")},
        {QStringLiteral(R"DK(Đặt DhammaKey làm bộ gõ mặc định của Windows. Tắt: trở về bộ gõ cũ, vẫn chọn DhammaKey được bằng Win+Space)DK"), QStringLiteral(R"DK(Makes DhammaKey the default input method of Windows. Off: back to the previous input method; DhammaKey can still be chosen with Win+Space)DK")},
        {QStringLiteral(R"DK(Bật: mỗi lần mở máy Windows tự dùng DhammaKey.<br>Tắt: Windows dùng bộ gõ cũ; khi cần, bấm <b>Win + Space</b> để chọn DhammaKey.)DK"), QStringLiteral(R"DK(On: Windows uses DhammaKey every time it starts.<br>Off: Windows uses the previous input method; when needed, press <b>Win + Space</b> to choose DhammaKey.)DK")},
        {QStringLiteral(R"DK(UniKey, EVKey, GoTiengViet, OpenKey, Vietkey… chạy cùng lúc với DhammaKey sẽ làm chữ bị biến hai lần (gõ sai dấu). Khi tắt, chương trình đó không bị xóa; muốn dùng lại thì mở Task Manager → Startup → Enable.)DK"), QStringLiteral(R"DK(Running UniKey, EVKey, GoTiengViet, OpenKey, Vietkey and others together with DhammaKey transforms the letters twice (wrong marks). Turning one off does not delete it; to use it again, open Task Manager → Startup → Enable.)DK")},
        {QStringLiteral(R"DK(Xin ghi góp ý, lỗi gặp phải (gõ chữ gì, ở phần mềm nào, ra kết quả gì)…)DK"), QStringLiteral(R"DK(Please describe your feedback or the problem (what you typed, in which app, what came out)…)DK")},
        {QStringLiteral(R"DK(Email hoặc cách liên hệ (không bắt buộc))DK"), QStringLiteral(R"DK(Email or other contact (optional))DK")},
        {QStringLiteral(R"DK(Vừa)DK"), QStringLiteral(R"DK(Light)DK")},
        {QStringLiteral(R"DK(Tối)DK"), QStringLiteral(R"DK(Dark)DK")},
        {QStringLiteral(R"DK(Cổ kính)DK"), QStringLiteral(R"DK(Classic)DK")},
        {QStringLiteral(R"DK(Thu nhỏ)DK"), QStringLiteral(R"DK(Minimize)DK")},
        {QStringLiteral(R"DK(Đóng)DK"), QStringLiteral(R"DK(Close)DK")},
        {QStringLiteral(R"DK(Ở những ô này gõ không dấu. Đổi ở đây có hiệu lực ngay khi bạn quay lại gõ. Thanh địa chỉ web và ô email trên Mac đang phát triển.)DK"), QStringLiteral(R"DK(Typing has no marks in these fields. Changes here take effect as soon as you return to typing. Web address bar and email fields on the Mac are in development.)DK")},
    };
    // Chú thích (i) được bọc trong <div style='white-space:normal'>…</div>: tra phần bên trong rồi bọc lại
    static const QString pre = QStringLiteral("<div style='white-space:normal'>"), post = QStringLiteral("</div>");
    if (vi.startsWith(pre) && vi.endsWith(post)) {
        const QString inner = vi.mid(pre.size(), vi.size() - pre.size() - post.size());
        const auto it = kTable.constFind(inner);
        return it == kTable.constEnd() ? vi : pre + it.value() + post;
    }
    // Dòng phiên bản ở trang Cập nhật: "Đang dùng DhammaKey 0.4.0"
    static const QString using_ = QStringLiteral("Đang dùng DhammaKey ");
    if (vi.startsWith(using_)) return QStringLiteral("Using DhammaKey ") + vi.mid(using_.size());
    const auto it = kTable.constFind(vi);
    return it == kTable.constEnd() ? vi : it.value();
}
