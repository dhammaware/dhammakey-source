# Nhật ký thay đổi DhammaKey

Mỗi lần đổi số phiên bản, sửa đủ 2 chỗ (từ 0.3.18): `CMakeLists.txt` (project VERSION — Bảng điều khiển,
thông tin tệp của DhammaKey.dll và DhammaKeySettings.exe đều lấy từ đây) và `installer/windows/DhammaKey.wxs`
(dòng `<?define DkVersion = "x.y.z" ?>`).
Đồng thời thêm một mục lên ĐẦU `settings/whatsnew.md` và bản tiếng Anh `settings/whatsnew.en.md` và bản tiếng Hoa `settings/whatsnew.zh.md` (cùng các mục phiên bản, dịch đủ; dòng đầu `[Win]`/`[Mac]` chỉ hiện trên nền tảng đó) — nhật ký "Có gì mới" hiện ở trang Cập nhật, viết lời dễ hiểu cho người dùng
(tệp này là chi tiết kỹ thuật cho người làm).
Quy tắc viết `whatsnew.md` (người dùng yêu cầu 15/11/2026): thay đổi chỉ về giao diện ghi đúng một dòng "Tinh chỉnh giao diện."
(các bản liền nhau chỉ có tinh chỉnh giao diện thì gộp một mục, vd "0.3.14 – 0.3.16"); tính năng kỹ thuật ghi rõ, dòng
"Tinh chỉnh giao diện." đứng cuối. Chi tiết đầy đủ vẫn ghi ở tệp này.

## 0.4.1 — đang làm (chưa phát hành)

- Dòng bản quyền đổi thành "© 2026 Devamanussānaṃ" (Bảng điều khiển, hộp "Về DhammaKey", thông tin tệp, bộ cài, LICENSE, đầu tệp mã); giấy phép giữ PolyForm Noncommercial 1.0.0.

- Bảng điều khiển: tiêu đề có nút (i) không còn rớt chữ cuối khi còn chỗ; tên nền "Vừa" đổi thành "Sáng"; mô tả khung báo đổi kiểu gõ thêm tiếng Hoa (中, Windows) và ghi đúng là hiện vài giây.
- Công tắc "Hiện khung báo khi đổi kiểu gõ" (khoá `HudShow`, trang Giao diện): Windows mặc định tắt, macOS mặc định bật; bản Linux ẩn cả công tắc lẫn ô chọn chỗ hiện (Linux không có khung báo).
- Bảng điều khiển: cột trái 7 mục; Tiếng Việt, Tiếng Hoa, Pāli gom vào "Ngôn ngữ & Bộ gõ" (trang danh sách và trang chi tiết, `langStack_` ở `settings/main.cpp`); công tắc chỉ có ở tiếng Hoa; thêm lối mở "Về DhammaKey" ở trang Cập nhật. CI Windows chụp ảnh Bảng điều khiển (artifact `shots-windows`).
- Menu khay (Windows, macOS, Linux): mỗi ngôn ngữ một dòng; kiểu gõ phụ gom vào "Kiểu gõ: …" theo ngôn ngữ đang chọn; bỏ "Kiểm tra cập nhật", "Về DhammaKey" khỏi menu (ở Bảng điều khiển, trang Cập nhật).
- Windows, biểu tượng trạng thái ở khay (29/12/2026): chữ trơn không nền (Vi, Pā, 中, EN; xung đột chữ đỏ), để phân biệt với ô ṃ do Windows vẽ cho bộ gõ (`tools/tray/make_key_tray.py`).

- Giao diện thêm Miến, Thái, Hàn, Nhật, Hoa phồn thể (Beta, `UiLang` 3–7, `settings/lang/`); bản dịch máy soạn, chờ người bản ngữ rà; câu thiếu hiện tiếng Anh.
- Mã: gom chữ giao diện về bảng theo ngôn ngữ (`settings/strings.h`, `platform/windows/UiText.h`, `platform/macos/DKUiText.h`), thêm phép thử `strings`; chữ hiển thị giữ nguyên.
- Phím tắt (duyệt 28/12/2026): `Ctrl+Shift+Cách` và bấm trái biểu tượng khay xoay vòng Việt → Pāli → Hoa → Anh (`dk_method_next` ở `core/include/dhammakey.h`, dùng chung Windows, Linux, macOS; chưa bật tiếng Hoa thì bỏ qua Hoa). `Ctrl+\`` bật/tắt kiểu đang gõ, nhớ ở `LastOnMethod`.
- Biểu tượng khay khi gõ tiếng Hoa: phím măng cụt chữ 中 (`key-han-*.ico`) thay chữ H; popup đổi kiểu gõ cũng dùng 中.
- Mục "Tiếng Hoa" có bảng hướng dẫn gõ (ví dụ và phím trong bảng chọn chữ).
- Linux: thêm gõ tiếng Hoa (Beta) trong bộ gõ IBus, cùng cách gõ với Windows: bảng chọn chữ của IBus, mục "Hán (Pinyin) · Beta" ở menu bộ gõ, mục "Tiếng Hoa · Beta" ở Bảng điều khiển. Bảng dữ liệu `han.bin` đi kèm trong gói cài.
- Bảng điều khiển: bấm vào chỗ trống (kể cả đầu cột trái) rồi kéo để di chuyển cửa sổ.
- Bảng điều khiển theo mẫu duyệt 28/12/2026: cửa sổ 800×592 (trước 960×706), chữ 11pt, không mục nào phải cuộn. Mục bên trái: Chung (khởi động cùng máy, phím tắt, biểu tượng khay; gộp mục "Phím tắt"), Tiếng Việt, Tiếng Hoa · Beta, Pāli và Sanskrit, rồi các mục cũ.
- Menu khay (Windows): kiểu gõ xếp theo nhóm có tiêu đề (Tiếng Việt, Tiếng Hoa, Pāli), bỏ chân menu có logo DhammaKey (xoá `res/menu-logo.png`). Menu trên macOS thêm cùng tiêu đề nhóm.
- Giao diện thêm ngôn ngữ thứ ba: Hoa giản thể (`UiLang` = 2) cho Bảng điều khiển, menu khay, menu macOS và thông báo; bảng dịch `settings/i18n_zh.h` khoá theo câu tiếng Anh. Nhật ký "Có gì mới" có bản Hoa (`settings/whatsnew.zh.md`); bộ cài Linux (theo ngôn ngữ máy) và macOS (chọn ở trang đầu, cùng gói `.pkg` và bộ gỡ) có tiếng Hoa; bộ cài Windows (MSI) vẫn chỉ tiếng Anh.
- Sửa lỗi Windows: chọn "Hán (Pinyin) · Beta" ở menu bấm phải không đổi được kiểu gõ.
- Lời giới thiệu trong Bảng điều khiển và bộ cài bỏ các chữ "miễn phí", "không thu phí".
- Gõ tiếng Hoa (Beta, Windows), chuẩn bị đăng: tên kiểu gõ ở popup đổi chế độ ghi "Hán · Beta"; "Có gì mới" (Việt, Anh) có mục riêng. `publish_website.py` chuyển bản vừa bị thay vào `dhammakeyPrevious` của `config.js` (giữ hai bản mỗi loại máy) để trang Tải về còn liên kết bản trước.
- Windows, Firefox: ô soạn tin Zalo Web (contenteditable) không còn bị coi là ô mật khẩu. GuardLast thu được: `firefox.exe | app:61 [0:r14 s160040] [1:r20 s100004] | kind=1` — Firefox báo ô ấy là nhóm (role 20) đang giữ tiêu điểm, không phải ROLE_SYSTEM_TEXT, nên `FocusIsProtected` trả -1 và 0.3.28 tạm tắt mãi. Nay phần tử cụ thể (không phải cửa sổ/ứng dụng/tài liệu/khung) đang giữ tiêu điểm mà không có STATE_SYSTEM_PROTECTED thì trả 0. Ô mật khẩu có PROTECTED vẫn tắt; Chrome dừng ở tài liệu (role 15) vẫn "chưa biết". Chưa thử trên máy Windows thật.
- Bỏ ký hiệu ™ và tên thành viên ở chân (Sư dặn 10/12/2026: "trông rất phản cảm"): mọi chữ DhammaKey™, DhammaWare™, DhammaPāṭha™ trong Bảng điều khiển, hộp "Về DhammaKey", menu khay (Windows, macOS, Linux), bộ cài macOS, README đã bỏ ™. Chân cột trái Bảng điều khiển và chân hộp Về chỉ còn "Copyright © 2026" (bỏ chữ DhammaWare, dòng phiên bản ở chân cột trái; hộp Về vẫn có dòng "Phiên bản … · dāna"). Bỏ trường LegalTrademarks ở hai tệp .rc và dòng trademarks ở THIRD-PARTY-NOTICES. Bánh xe Pháp tám chữ đã đứng yên (không timer, không hoạt ảnh) và dùng chung ở Bảng điều khiển và hộp Về; mã không đổi ở phần này. Chưa thử trên máy thật.
- Gõ Pāli bằng Alt TRÁI cũng được, như Alt phải (Sư dặn 10/12/2026). Windows: thêm phím giữ trước `TF_MOD_LALT` (+Shift) cho cùng bảng phím, GUID riêng (`PaliAltGuid(…, left)`), `OnPreservedKey` nhận cả hai. Linux: nhớ cả phím `Alt_L` (biến `rightAlt_` nay là "một phím Alt đang giữ"). macOS không đổi: đã nhận cả hai phím Option. Chưa thử trên máy Windows thật. Lưu ý: Alt trái + chữ nằm trong bảng Pāli (a i u m n k j t d l s c r h) không còn là phím tắt menu của ứng dụng khi bộ gõ đang bật.
- CI, dựng tự động theo thay đổi (Tổng Biên tập nhắc lần hai 03/12/2026; docs `luat/dung-ban-tu-dong.md`): (1) đơn vị dựng là từng bộ cài: windows, mac-x64, mac-arm64, linux; `pham_vi.py` tính mã băm các tệp đi vào mỗi đơn vị (kèm số bản dựng, workflow, cờ dựng). (2) Dùng lại: job dựng xong đưa lên artifact đánh dấu `dk-xong-<đơn vị>-<mã băm>`; lượt sau cùng mã băm thì không dựng lại mà tải bộ cài của lượt ấy (`tools/release/tai_ban_san.sh`), chỉ nhận lượt chạy của chính kho, không từ fork. (3) `release-bundle` gom hệ đủ chip; hệ thiếu chip (máy dựng hết chỗ, lỗi một chip) chờ lần sau, giữ số, ghi `CHO-LAN-SAU.txt`; các hệ khác vẫn gom. Bỏ ô `chi_he` (chọn hệ bằng tay). (4) Chỉ chạy khi đẩy `main`, thẻ `v*` và PR: không còn hai lượt trùng cho một lần đẩy nhánh. (5) Kiểm lõi chỉ khi có hệ đổi. (6) Ô ép dựng `tat_ca`, `bo_qua_ban_san` chỉ dùng khi Tổng Biên tập bảo. `windows-arm-test` giữ 30 ngày để dùng lại được.
- CI, ô `chi_he` khi chạy tay (03/12/2026): chỉ dựng và gom các hệ ghi trong ô (vd `windows`), hệ khác không dựng, giữ số (`CHI_HE` trong `pham_vi.py release`). Dùng khi chỉ đăng một hệ, hoặc khi máy dựng của hệ khác kẹt hàng chờ (03/12/2026 máy macOS ARM của GitHub không nhận việc hai lần, nên `release-bundle` hỏng dù Windows đã xanh).
- CI, `release-bundle`: đếm bộ cài bằng `find` thay cho `ls out/*.msi out/*.dmg out/*.tar.gz`; khi chỉ gom Windows, `ls` trả mã 2 vì không có `.dmg`, `.tar.gz`, và `pipefail` dừng job (lần dựng #30).
- Đếm máy theo loại (Tổng Biên tập quyết 03/12/2026: cách B, không công tắc, ghi ở Chính sách bảo mật mục 3): mọi kết nối gửi nhãn `DhammaKey/<x.y.z.B> (<windows|macos|linux> <đời>; <x64|x86|arm64>; <tuan|ngay|tay>)` thay cho `DhammaKey` (`net::userAgent`, `net::setReason` trong `settings/net.cpp`). Windows đọc đời thật bằng `RtlGetVersion`, chip thật bằng `IsWow64Process2`; macOS, Linux dùng `QSysInfo`. Không mã máy, không tên máy, không tên tài khoản. macOS nay tự kiểm bản mới 7 ngày một lần như Windows (`maybeUpdateCheck` trong `DhammaKeyController.mm`); Linux do Hub làm (`runHub`), cùng công tắc "Tự kiểm tra cập nhật mỗi tuần" (`AutoUpdateCheck`, `LastUpdateCheck`). Máy chủ chỉ cộng số đếm (website-source, Worker `dpt-api`, `src/dem-may.js`).
- Phạm vi dựng và số bản dựng tự động (Tổng Biên tập dặn 03/12/2026): `tools/release/pham_vi.py` và job `pham-vi` trong CI. `platform/<hệ>/BUILD` là số đã phát hành, PR không sửa. Hệ có thay đổi từ lần phát hành trước thì dựng với số BUILD + 1 (CI ghi số vào tệp trước khi dựng); hệ không đổi thì không dựng, không đưa lên. `release-bundle` chỉ gom hệ đã dựng, để sẵn số mới ở `ghi-so/` cho phiên phát hành ghi lại sau khi đăng. Gói Linux nay tên `DhammaKey-<x.y.z.B>-linux-…` như Windows, macOS.
- macOS, tự thêm bộ gõ vào Nguồn nhập (Sư báo 10/12/2026: bản tải trên web 0.4.1.45 không tự thêm DhammaKey, phải bấm dấu + thủ công): nghi nguyên nhân là bật nguồn nhập đúng một lần ngay sau `TISRegisterInputSource`, lúc macOS chưa đưa nguồn mới vào danh sách nên `TISEnableInputSource` không có gì để bật. Sửa: `macconflict::RegisterAndEnableDhammaKey` (`MacConflict.mm`) đăng ký, rồi thử lại mỗi 0,5 giây tới 15 giây cho đến khi có nguồn DhammaKey ĐÃ BẬT; giây thứ 2 chưa thấy thì mở bộ gõ một lần để hệ thống đọc Info.plist; bật bộ gõ mẹ trước, chế độ sau. Dùng ở trình cài có giao diện (`main.mm`) và `--register-input` (postinstall của .pkg, Cai-dat.command). CHƯA THỬ trên Mac (không có máy; nguyên nhân chưa xác nhận bằng nhật ký `/tmp/dhammakey-install.log`). Chưa đổi số bản dựng.
- macOS (bản dựng 51, gộp sau đợt giai đoạn 1; trước là 46, 02/12/2026): bộ gỡ trong ổ đĩa cài đổi tên "Go cai dat DhammaKey" → "Uninstall DhammaKey" (`make-pkg.sh` biến `UNAME`, `ky-va-dong-goi.sh`, trang kết thúc bộ cài .pkg Việt/Anh). Biểu tượng bộ gỡ không còn bánh xe Pháp (bánh xe chỉ dành cho DhammaKey và DhammaWare): hộp có mũi tên đi ra, nguồn `installer/macos/pkg/uninstall/uninstall-icon.svg`, dựng `uninstall.icns` bằng `tools/tray/make_uninstall_icns.py`.
- macOS, biểu tượng thanh menu (Tổng Biên tập chọn 02/12/2026): bánh xe Pháp cam là biểu tượng Hub DhammaWare, DhammaKey không dùng nữa. Cả ba chế độ (Viet, Pali, Off) dùng phím ṃ (`icon.icns`); đổi chế độ vẫn báo bằng popup. Bản thử biểu tượng theo chế độ: `-DDK_MAC_MODE_ICONS=ON` (hoặc ô "macOS: bản thử biểu tượng thanh menu theo chế độ" khi chạy tay workflow) dùng `mode-vi/pali/off.icns` (phím ṃ mang Vi, Pā, EN; `tools/tray/make_key_tray.py --mac`); bản dựng 3–6 từng thấy macOS không đổi biểu tượng theo chế độ, nên cần thử lại trên Mac thật. Bộ gỡ mang biểu tượng phím ṃ. `wheel.icns` không còn gói vào bộ gõ. macOS 50 (gộp sau #5, #7, #8).
- Windows, sửa lỗi hai biểu tượng bánh xe Pháp ở khay (Tổng Biên tập duyệt 02/12/2026): bánh xe cam là biểu tượng của Hub DhammaWare, DhammaKey không dùng. (1) `res/dhammakey-indicator.ico` (biểu tượng hồ sơ bộ gõ ở ô ngôn ngữ) đã bị thay bằng bánh xe; dựng lại phím ṃ. (2) Tray icon (`LoadTrayIcon`) đổi từ bánh xe sang phím ṃ mang chữ bản địa của bộ gõ đang dùng: Vi, Pā, EN (tắt / ô mật khẩu), Vi nền đỏ (xung đột); bản sáng/tối theo thanh tác vụ, 16–64 px (`tools/tray/make_key_tray.py`, mã tài nguyên `DK_KEY_ID`). (3) `TextService::ActivateEx` chỉ thêm nút khay một lần. Tệp bánh xe `res/tray/wheel-*.ico` giữ lại cho Hub. Chưa thử trên máy Windows thật. Windows 21 (gộp sau #5, #7, #8).
- Bộ cài từng bước (mẫu Tổng Biên tập duyệt 02/12/2026). Windows: MSI dùng WixUI_Minimal (Chào kèm Giấy phép → Đang cài → Xong), hình cột trái Măng cụt và phím ṃ (`installer/windows/ui/dialog.bmp`, `banner.bmp`), giấy phép `ui/license.rtf`; tất cả dựng bằng `tools/installer/make_installer_art.py`. Chữ trong các trang là chữ tiếng Anh của WixUI vì bảng mã MSI 1252 chưa chứa được chữ Việt. Trang Xong có ô "Run the DhammaWare Hub with Windows" (đánh sẵn) chạy `DhammaKeySettings.exe --hub` bằng tài khoản người dùng. CI và `build-all.bat` thêm `WixToolset.UI.wixext` 5.0.2. Tác vụ `StopHub` (taskkill) dừng Hub trước khi chép đè hoặc gỡ; gỡ hẳn thì `HubAutostartOff` xoá `HKCU\...\Run\DhammaWareHub`. Linux: cửa sổ Qt `dhammakey-settings --install <thư mục gói>` (lớp `InstallWizard`) bốn bước, chạy `install.sh` và hiện nhật ký; trang Xong có ô mở Bảng điều khiển và chạy Hub. `cai-dat.sh` gọi cửa sổ này khi có màn hình đồ hoạ và đủ thư viện Qt, nếu không thì lùi về zenity/kdialog/dòng lệnh như cũ. `uninstall.sh` dừng Hub và xoá `dhammaware-hub.desktop`. macOS: gói .pkg vốn đã là trình cài từng bước của Apple; ảnh nền đổi từ bánh xe sang phím ṃ mờ; `gocai.sh` gỡ thêm LaunchAgent `org.dhammaware.hub`. Windows 20, macOS 49. Chưa thử trên máy thật.
- Hub hệ sinh thái DhammaWare (Tổng Biên tập duyệt 02/12/2026): `DhammaKeySettings --hub` (hàm `runHub`), một bản duy nhất (Windows mutex `Local\\DhammaWareHub`; macOS/Linux QLocalServer), `QSystemTrayIcon` bánh xe Pháp cam (`wheelPixmap`). Menu: DhammaKey · Bảng điều khiển, Chuyển mã văn bản…, DhammaPāṭha, DhammaSadda (mở trang web; địa chỉ tạm là trang cổng, đổi khi có trang riêng), Kiểm tra cập nhật, Về DhammaWare, Ẩn biểu tượng Hub. Tự chạy khi đăng nhập: HKCU `Run\\DhammaWareHub` (Windows), `~/Library/LaunchAgents/org.dhammaware.hub.plist` (macOS), `~/.config/autostart/dhammaware-hub.desktop` (Linux). Ẩn thì ghi `HubHidden` = 1 và gỡ tự chạy. Bảng điều khiển khi mở sẽ chạy Hub nếu chưa chạy và chưa ẩn. Windows 19, macOS 48.
- Bảng điều khiển (Windows, macOS, Linux; Tổng Biên tập duyệt 02/12/2026): (1) Cỡ chữ: chữ thường 10pt → 12pt, gợi ý 9 → 10,5pt, chân cột trái 8,5 → 10pt, tiêu đề trang 19 → 22pt; cửa sổ Về DhammaKey không chữ nào dưới 10pt; cửa sổ 840×560 → 960×660, cột trái 210 → 236 px. (2) Cửa sổ Chuyển mã văn bản (`--convert`, lớp `ConvertWindow`): hai danh sách 10 bảng mã, nút đảo chiều, lấy từ clipboard, chép kết quả; nhớ lựa chọn (`ConvertFrom`, `ConvertTo`); ghi chú khi nguồn là TCVN3/VPS/VISCII. Phần đổi mã (`core/src/charset.cpp`, `vn.cpp`) biên dịch thẳng vào Bảng điều khiển (cùng lý do /MT–/MD như dkpatch). (3) Mục "Chuyển mã văn bản…" ở menu khay Windows (cả menu TSF Windows 7) và menu nguồn nhập macOS.
- Lõi, công cụ chuyển mã văn bản (phần 1/2, giai đoạn 1): `dk::fromCharset` đọc văn bản theo 10 bảng mã về Unicode dựng sẵn; `dk::convertText` chuyển cả đoạn giữa hai bảng mã bất kỳ (`core/src/charset.cpp`). Nhận bảng mã 8-bit ở cả dạng byte thô lẫn ký tự Windows-1252 của phông cũ (và U+2219 cho byte 0xB7); VNI, CP 1258 đọc cặp byte; VIQR so khớp dài nhất, `\` giữ ký tự sau nó; NCR thập phân và thập lục; Unicode tổ hợp (cả NFD, dấu theo thứ tự nào cũng được) ghép về dựng sẵn. TCVN3, VPS, VISCII ghi chữ hoa có dấu bằng mã chữ thường nên chiều ngược ra chữ thường. Không đổi C API, `DK_ABI_VERSION` giữ 1. Kiểm thử lõi thêm vòng đi–về cho cả 10 bảng mã và 17 ca chuyển mã (255/255 đạt). Phần 2 (cửa sổ Chuyển mã trong Bảng điều khiển, mục menu khay) làm sau khi duyệt mẫu.
- Sửa lỗi ảnh (23/11/2026, phiên macOS): `dhammakey.ico`, `logo2-light.png`, `logo2-dark.png`, `menu-logo.png` do lần đưa vào đầu tiên thực chất là hình "ảnh bị hỏng" của trình duyệt (dựng từ SVG chưa tải xong), không phải logo. Đã dựng lại từ logo trên website (logo.svg, logo-dark.svg, dhammaware-emblem.svg, dhammaware-wheel-small.svg), nền trong suốt; menu khay dùng bản sáng như mẫu cũ.
- Quy tắc: mọi biểu tượng phải luôn sắc nét nhất. Mỗi cỡ của `dhammakey.ico` (16–64 bánh xe rút gọn; 128, 256 bánh xe tám chữ) và `DhammaKey.icns` (16 đến 1024, kể cả @2x) được dựng riêng từ vector đúng cỡ đó, không thu nhỏ từ một ảnh lớn; logo 2.0 cao 480 px để thu nhỏ mịn ở màn hình 2x, 3x.
- macOS: Bảng điều khiển có logo DhammaKey 2.0 ở đầu cột trái (bỏ phím ṃ + chữ + khẩu hiệu cũ); cửa sổ Về DhammaKey đầu cửa sổ là logo 2.0; DhammaKey Settings.app dùng biểu tượng bánh xe Pháp cam (`settings/res/DhammaKey.icns`). Biểu tượng V/P/E trên thanh menu và `icon.icns` của bộ gõ giữ nguyên. Chưa thử trên Mac thật.
- Bộ nhận diện 2.0:
  - Biểu tượng ứng dụng `platform/windows/res/dhammakey.ico` (DhammaKeySettings.exe, lối tắt Start, Settings > Apps / ARP của MSI) đổi sang bánh xe Pháp cam DhammaWare, nền trong suốt (16–64 px bánh xe rút gọn, 128/256 px bánh xe tám chữ). Biểu tượng khay và ô ngôn ngữ giữ phím ṃ.
  - Bảng điều khiển (Windows): thanh tiêu đề tự vẽ dùng bánh xe cam 26 px thay phím ṃ; bỏ khẩu hiệu cạnh tiêu đề; đầu cột trái có logo DhammaKey 2.0 (chữ có chân, lằn chỉ, khẩu hiệu dưới chữ "Dhamma"), cao 44 px, bản sáng/tối theo skin (`settings/res/logo2-*.png`, hàm `logo2Pixmap`).
  - Cửa sổ "Về DhammaKey™" (Windows): đầu cửa sổ là logo 2.0 cao 74 px thay phím ṃ + chữ + khẩu hiệu.
  - Chân menu khay: `res/menu-logo.png` là logo 2.0 (cao 240); bỏ chấm xanh nảy và bộ hẹn giờ vẽ lại; © canh giữa dưới logo.
- macOS: `platform/macos/BUILD` = 12 (chỉ đổi mã Windows trong `settings/main.cpp`, có `#ifdef _WIN32`).

## 0.4.0 — đang làm (chưa phát hành)
- macOS (bản dựng 6): nhật ký bản 5 cho thấy macOS NHẬN cả ba chế độ (enabled, selectCapable) và `selectInputMode:` CHỌN ĐƯỢC (sau 0,4 s nguồn hiện tại đổi Viet↔Pali), nhưng biểu tượng trên thanh menu không đổi. Ba tệp mode-*.icns vẽ đúng V/P/E. Bản 6 ghi thêm tên, ngôn ngữ, ASCII, tệp biểu tượng macOS đang dùng cho từng chế độ. Phương án dự phòng: ô chữ V/P/E riêng (DkStatus) + tắt biểu tượng "Hiện menu Nhập" của hệ thống.
- macOS (bản dựng 5): thử bản 4 (danh sách chỉ ABC + DhammaKey, sạch): Control+Shift+P và Tắt vẫn không đổi biểu tượng, có tiếng. Thêm nhật ký chẩn đoán `/tmp/dhammakey-mode.log` (DkLog: trạng thái ba nguồn `org.dhammaware.*` enabled/selectCapable/selected, lệnh chọn chế độ, nguồn hiện tại sau 0,4 s). TẠM; xoá khi biểu tượng V/P/E chạy ổn. Nếu nhật ký cho thấy macOS không nhận chế độ ẩn thì bỏ ý tự đổi biểu tượng.
- macOS (bản dựng 4): thử bản 3: Control+Shift+P không ra P; Tắt chuyển sang ABC chứ không ra E; macOS hiện hộp "DhammaKey would like to enable … DhammaKey Pāli". Lần DUY NHẤT Tắt ra E đúng là cấu hình ẩn + ba ngôn ngữ khác nhau (vi / pi / en). Nghi macOS chọn nguồn theo ngôn ngữ nên hai chế độ trùng ngôn ngữ (en+en, vi+vi) hoặc chế độ hiện làm nó rơi về ABC. Quay lại cấu hình ẩn, bỏ `EnsureModesEnabled`, Pali khai `id` (khác vi/en; `pi` từng không chọn được). Chưa thử.
- macOS (bản dựng 3): thử bản 2: một biểu tượng V đạt; Control+Shift+P và Tắt không đổi chữ vì Nguồn nhập chỉ có ABC + DhammaKey (hai chế độ Pāli/Tắt chưa được bật nên `selectInputMode:` không chọn được) → `EnsureModesEnabled()` tự `TISEnableInputSource` hai chế độ khi bộ gõ chạy; cửa sổ Về: `#aboutVer/#aboutLegal/#aboutLinks` cũng dùng Helvetica Neue (dòng nhỏ cuối thiếu dấu cách sau dấu phẩy). Ô mật khẩu trở lại gõ dấu chậm vài giây: trình duyệt giữ Secure Input một lúc sau khi rời ô; sửa dứt điểm cần quyền Trợ năng (đã nằm trong lộ trình). Chưa thử.
- macOS (bản dựng 2): khung giới thiệu trong cửa sổ Về mất khoảng trắng sau dấu phẩy (chữ RichText + phông hệ thống) → riêng `#aboutText` dùng Helvetica Neue (Cổ kính Georgia). Chưa thử trên Mac.
- macOS: SỐ BẢN DỰNG (yêu cầu 22/11/2026, vì ZIP GitHub không có lịch sử git nên không biết đang dựng bản nào): tệp `platform/macos/BUILD` (một số nguyên, tăng 1 mỗi lần đẩy mã Mac). Hiện ở: dòng cuối lệnh dựng ("BẢN DỰNG SỐ 0.4.0.N"), `dist-mac/BUILD.txt`, `Cai-dat.command`, `CFBundleVersion` của DhammaKey.app, cửa sổ Về DhammaKey™ (" · bản dựng N"). Số phiên bản dùng so sánh cập nhật vẫn là 0.4.0, không đổi.
- macOS: MỘT biểu tượng trên thanh menu (đã chọn 22/11/2026, bỏ ô chữ V/P/E riêng `DkStatus` vì thành hai biểu tượng): ba chế độ nguồn nhập `…DhammaKey.Viet/Pali/Off` với biểu tượng template V/P/E (`mode-*.icns`, vẽ bằng `tools/tray/make_tray.py`); đổi kiểu gõ thì `selectInputMode:` chọn chế độ tương ứng, người dùng chọn chế độ thì `setValue:forTag:` đổi kiểu gõ. Chỉ chế độ Viet hiện trong danh sách; Pali/Off ẩn (chưa thử trên Mac: nếu macOS không chọn được chế độ ẩn thì cho hiện cả ba). Ô mật khẩu và dòng lệnh (Terminal, iTerm, Warp, Alacritty, kitty, WezTerm, Ghostty) gõ không dấu nhưng biểu tượng không đổi. thử 22/11: Tắt đổi được E, Control+Shift+P không đổi chữ P → chế độ Pali khai ngôn ngữ "pi" (macOS không có), đổi thành "en" như chế độ Off. thử lại: bấm Tắt thì macOS rơi về ABC và làm xám DhammaKey (bộ gõ vẫn chạy, không sập) → chế độ ẩn không chọn được; cho hiện cả ba chế độ (Viet/Pali/Off) trong danh sách nguồn nhập, Pali khai ngôn ngữ vi.
- macOS, trang "Bộ gõ khác" (`platform/macos/MacConflict.mm`): dò nguồn nhập tiếng Việt khác đang bật (Text Input Sources: chế độ bộ gõ có ngôn ngữ `vi` hoặc gói `com.apple.inputmethod.VietnameseIM`, bỏ bố cục bàn phím và DhammaKey) và chương trình gõ tiếng Việt chạy nền theo tên (OpenKey, EVKey, GoTiengViet, NAKL, UniKey, VietKey, XKey). Nút Tắt: `TISDisableInputSource` rồi chọn lại DhammaKey; thoát chương trình (`terminate`, sau 3 giây `forceTerminate`); hỏi mở Mục đăng nhập vì không gỡ được mục tự chạy của chương trình khác. Tắt cả "bộ gõ mẹ" (kTISTypeKeyboardInputMethodModeEnabled) vì macOS không cho tắt chế độ cuối cùng khi bộ gõ mẹ còn bật (thử 22/11: Telex còn lại). Nhớ những gì đã tắt (`ConflictOffSources/Names/Apps`) để nút "Bật lại" bật đúng những thứ đó và mở lại chương trình. Kiểm 3 giây một lần.
- Menu chuột phải ở khay (cả menu Win32 `ShowMenu` lẫn menu TSF `InitMenu`): thêm mục "Kiểm tra cập nhật" / "Check for updates" ngay dưới "Bảng điều khiển"; biểu tượng mũi tên vòng (`MenuArt.cpp`, `ICON_UPDATE`).
- Bấm "Kiểm tra cập nhật" từ menu khay (`DhammaKeySettings.exe --updates`, hàm `updateToast`): hiện khung thông báo nhỏ tự vẽ (`UpdateToast`, góc phải dưới màn hình) nêu kết quả — có bản mới, đã là bản mới nhất, hoặc không kiểm tra được — rồi tự đóng sau vài giây. KHÔNG mở Bảng điều khiển (yêu cầu 17/11/2026). Lúc đầu dùng `QSystemTrayIcon::showMessage` (toast của Windows) nhưng thử không thấy thông báo nào hiện ra (chỉ thấy icon tạm hiện rồi tắt) — có thể do Windows lặng lẽ chặn toast của ứng dụng chưa đăng ký Action Center — nên đổi sang tự vẽ khung để chắc chắn hiện ra, không phụ thuộc cài đặt thông báo của Windows.
- Menu khay đổi theo ngôn ngữ giao diện (registry `UiLang`): Telex/VNI/VIQR giữ nguyên; "Off – type English", "Charset: …", "DhammaKey control panel…", "About DhammaKey™", chú thích con trỏ chuột.
- Đổi ngôn ngữ (trang Giao diện) có hiệu lực ngay: tên 8 mục bên trái (`navTexts`, `retranslateNav`) đổi liền khi bấm, không cần đóng mở lại Bảng điều khiển (thấy khi thử còn chưa đổi ngay 17/11/2026). Ghi chú dưới mục Language cũng đổi theo cho đúng — tên mục đổi ngay, nhưng tiêu đề và nội dung từng trang vẫn tiếng Việt.
- Bước 2: dịch nội dung 8 trang của Bảng điều khiển sang tiếng Anh, đổi ngay khi chọn ngôn ngữ. Bảng dịch ở `settings/i18n_en.h` (khoá là đúng chuỗi tiếng Việt; chú thích (i) tra phần bên trong khung `<div>`); `translatePages()` đi qua mọi nhãn, nút, ô chọn, chữ mờ trong ô nhập và chú thích, lưu bản gốc vào thuộc tính `dkVi…`; chữ đổi lúc chạy (trạng thái cập nhật, góp ý, bộ gõ khác) dùng `setTr(vi, en)`; lời báo lỗi mạng (`net.cpp`) theo ngôn ngữ đang chọn. Tên giao diện: Light / Dark / Classic. "Có gì mới" có bản `whatsnew.en.md`. Sửa chữ "thủy" → "thuỷ" ở mô tả Bỏ dấu kiểu mới. Kiểm bằng ảnh chụp trên Linux (cấu hình Mac và cấu hình không phải Mac); chưa thử trên máy Windows.

## 0.3.34 — 16/11/2026
Gộp cả 0.3.33 (menu khay dời chữ, chưa cài/đăng riêng).
- Danh sách "Bảng mã" của menu khay (đã duyệt mẫu gộp A+B `DhammaKey-0.3.34-xem-truoc-bang-ma-gop.png`, 13:06): mỗi mục có biểu tượng theo nhóm (quả cầu Unicode dựng sẵn; chữ a kèm dấu rời Unicode tổ hợp; tờ giấy TCVN3/VNI/VPS/VISCII/CP 1258; `</>` VIQR/NCR; `menuart::ICON_CS_*`) và nhãn nhóm bên phải sau dấu Tab ("Mặc định", "Phông cũ", "Chữ thường"). Khác mẫu: nhãn nhóm dùng màu chữ mặc định của menu (không xám); mục đang chọn do Windows vẽ khung quanh biểu tượng, không phải dấu ✓ riêng — cần xem trên máy thật.
- Sửa lỗi: trong menu "&" là dấu phím tắt nên "NCR thập phân · &#7879;" mất chữ "&" (thấy khi thử ở ảnh chụp 13:01) → `CharsetMenuText` viết đôi "&&" (cả menu Win32 và menu TSF `InitMenu`).
- Thanh địa chỉ cửa sổ ẩn danh Chrome (báo InputScope mặc định, không IS_URL): CHƯA tắt được. Thêm (1) `FocusIsProtected` trả 2 khi ô chữ nằm ngoài vùng trang web (không đi qua role 15) và tên ô trợ năng có "address" / "địa chỉ" / "search or type" — chỉ chạy khi InputScope báo IS_PRIVATE (61), nên chưa chắc chạm thanh địa chỉ ẩn danh; (2) khi GuardDebug=1, ở chrome/msedge/firefox/brave/opera/vivaldi/coccoc mà chưa nhận ra ô nào thì ghi cây trợ năng vào `GuardLast` ("[dò trợ năng] …"). CHƯA thử trên Windows thật; chờ dữ liệu thu được để viết luật chắc chắn ở bản sau.
- ExcludedApps (danh sách ứng dụng luôn tắt gõ dấu, cho terminal trong VS Code): CHƯA làm — cần mẫu giao diện trước.
- Mã đã qua `x86_64-w64-mingw32-g++ -fsyntax-only` ở `MenuArt.cpp`, `Guard.cpp`; `LangBar.cpp`, `TextService.cpp` không báo lỗi ở các dòng sửa (lỗi còn lại do thiếu tiêu đề TSF của mingw).

## 0.3.33 — 16/11/2026
- Menu khay (đã duyệt mẫu `DhammaKey-0.3.33-xem-truoc-menu-khay-gian-cach.png`, 16/11 12:57): biểu tượng sát chữ ở các mục Pāli, Tắt, Bảng mã, Bảng điều khiển, Về → `menuart::MakeIcon` tạo bitmap rộng hơn `Px(8)` (vùng trong suốt bên phải), chữ dời ra, khoảng cách ~12 px. Chưa chạy trên Windows thật; nếu lệch, chỉnh hằng `Px(8)`.
- Chỉ giao diện; không đổi lõi và bộ gõ.

## 0.3.32 — 16/11/2026
- macOS (16/11 08:05): khung đầu tiên `platform/macos` (IMKit: `DhammaKeyController.mm`, `main.mm`, `Info.plist.in`, `CMakeLists.txt`) + `tools/macos/make-pkg.sh` (dựng, ký, công chứng, `.pkg`) + gốc `CMakeLists.txt` có khối `if(APPLE)`. Option PHẢI + chữ → Pāli (cùng bảng `dhammakey_pali_keys.h`), Secure Input → phím nào ra chữ nấy. CHƯA biên dịch lần nào trên Mac; không ảnh hưởng bản Windows.
- Thử 0.3.31: Alt phải + a, Alt phải + k chạy tốt ở Notepad, Word, Chrome (0.3.31 đã đăng). đã duyệt mẫu trang "Tự tắt gõ dấu" (08:02).
- Cài đặt: trang mới "Tự tắt gõ dấu" (`buildGuardPage`, mục thứ 4 ở cột trái; `PAGE_UPDATE` 5→6, `PAGE_FEEDBACK` 6→7) với 4 công tắc ghi registry `PasswordGuard`, `UrlGuard`, `ConsoleGuard`, `AsciiFieldGuard` (mặc định 1; TextService đã đọc các khoá này từ 0.3.23 và đọc lại mỗi lần đổi cửa sổ). Mỗi công tắc có ⓘ; chú thích thanh địa chỉ nhắc tắt nếu quen gõ từ khoá tiếng Việt. Thêm biểu tượng cho các dòng.
- Không đổi lõi và bộ gõ.

## 0.3.31 — 16/11/2026
- (16/11 07:38): Alt + g trùng phím tắt Gemini của Google → ṅ nay là Alt phải + **k** (cùng nhóm âm k). Bỏ phím g khỏi danh sách phím giữ trước (không còn chiếm Alt+G của ứng dụng khác).
- Bảng phím Alt phải gom về MỘT nơi: `core/include/dhammakey_pali_keys.h` (`kDkPaliAltKeys`). `pali.cpp`, `TextService.cpp` (phím giữ trước, OnPreservedKey) và trang Pāli của Cài đặt đều đọc từ đây; đổi phím chỉ sửa tệp này (rồi cập nhật README, app.js trang web, whatsnew).
- Cài đặt: dấu ⓘ (rê chuột xem hướng dẫn) ở các mục trang Kiểu gõ (đổi theo Telex/VNI/VIQR đang chọn, kèm bảng mã, kiểm tra chính tả, w→ư, bỏ dấu kiểu mới, bật khi mở máy) và trang Pāli; thêm bảng Velthuis 16 tổ hợp (ô viền đứt = Sanskrit), ô Sanskrit trong bảng Alt phải cũng viền đứt.
- Lõi: 228/228 phép thử đạt (`sa{k}gha` → saṅgha).

## 0.3.30 — 16/11/2026
- Thử 0.3.29 (tệp "Phần gõ Pali còn chưa được.docx"): Alt phải + chữ không ra chữ Pāli nào, máy kêu "boong"; Velthuis `.t` đầu từ không ra ṭ (aa, "n, ~n thì được).
- Velthuis: `Engine::isWordKey` nhận dấu chấm cả khi từ đang trống; `OnTestKeyDown` nhận '.' ở chế độ Velthuis. Thêm 6 ca thử (228/228 đạt).
- Alt phải + chữ — CHƯA rõ nguyên nhân gốc (không có máy Windows để thử); sửa hai chỗ chắc chắn sai + thêm đường dự phòng:
  1. Phím bổ trợ đứng riêng (Shift/Ctrl/Alt/Caps/Win) không còn bị bộ gõ nhận khi đang soạn (trước: nhấn Alt phải giữa từ → chốt từ + gửi lại phím Alt bằng SendInput).
  2. Đăng ký 28 phím giữ trước (preserved key) `TF_MOD_RALT` (+Shift) cho A I U M N K J T D L S C R H; `OnPreservedKey` đưa thẳng vào lõi với DK_FLAG_ALTGR. Bàn phím có AltGr thật (RAlt = Ctrl+Alt) không khớp phím giữ trước → vẫn đi đường OnKeyDown cũ.
- Dò lỗi: `GuardDebug`=1 → `KeyLast` ghi "test wp=… ok=… ch=… fl=…" (OnTestKeyDown lúc Alt phải đang giữ) hoặc "preserved ch=… consumed=…".

## 0.3.29 — 15/11/2026
- Bộ cài: bỏ `ARPCONTACT` (tên riêng hiện ở mục Hỗ trợ của Programs and Features) — tên riêng không công khai. Mã giống hệt 0.3.28 (đã thử đạt).
- 0.3.28 không phát hành (tệp cài có tên trong ARPCONTACT).

## 0.3.28 — 15/11/2026 (không phát hành)
- Thử 0.3.27: ô mật khẩu login.live.com (Chrome) vẫn gõ dấu; GuardLast `app:61 … role=15` (MSAA dừng ở "tài liệu"). Ô tìm kiếm Google trong cửa sổ ẩn danh: `app:61 … role=42 state=100004` (ô chữ, không bảo vệ) → IS_PRIVATE không phân biệt được ô mật khẩu với ô ẩn danh; phải dựa MSAA.
- `FocusIsProtected` đi xuống theo `get_accFocus` (tối đa 12 tầng: cửa sổ → tài liệu → … → ô đang gõ), dừng khi gặp STATE_SYSTEM_PROTECTED (mật khẩu) hoặc ROLE_SYSTEM_TEXT không bảo vệ (ô thường). GuardLast ghi từng tầng `[tầng:r<role> s<state>]`.
- Có IS_PRIVATE mà MSAA chưa trả lời rõ → TẠM TẮT gõ dấu (coi như mật khẩu), phím sau hỏi lại. Đổi lại: ở cửa sổ ẩn danh, mấy chữ đầu sau khi mở Chrome có thể không dấu.
- Sửa: `guardUnsure_` đặt lại mỗi lần hỏi.
- Còn ghi nhận (chưa sửa): thanh địa chỉ trong cửa sổ ẩn danh báo IS_DEFAULT (0), không IS_URL → chưa tắt; bộ kiểm tra chính tả trả lại phần lớn địa chỉ web nên để sau.
- 0.3.27 không phát hành.

## 0.3.27 — 15/11/2026 (không phát hành)
- Thử 0.3.26 (đã xác nhận đúng 0.3.26): ô mật khẩu Chrome vẫn gõ dấu; GuardLast `app:61 | kind=0`, không có dấu MSAA → MSAA trả "không bảo vệ" hoặc không trả lời. Nghi: Chrome dựng thông tin trợ năng KHÔNG ĐỒNG BỘ sau lần hỏi đầu, mà 0.3.26 nhớ kết quả 0,5 giây (gõ 3 chữ trong 0,5 giây).
- `FocusIsProtected` trả 1/0/-1: chỉ kết luận "không" khi ô đang trỏ là ô chữ (ROLE_SYSTEM_TEXT) không có STATE_SYSTEM_PROTECTED; còn lại là "chưa biết" → không nhớ kết quả, phím sau hỏi lại. GuardLast ghi thêm: lớp cửa sổ, focus.vt, state, role.
- 0.3.26 không phát hành.

## 0.3.26 — 15/11/2026 (không phát hành)
- Thử 0.3.25: dòng lệnh + thanh địa chỉ OK; ô mật khẩu Chrome (trang đăng nhập Microsoft) KHÔNG tắt. GuardLast: `chrome.exe | app:61 | kind=0` — Chrome báo ô mật khẩu chỉ bằng IS_PRIVATE (61), không có IS_PASSWORD; ô thường trong cửa sổ ẩn danh cũng báo 61 (lần đọc thứ hai cũng ra app:61).
- Sửa: chỉ khi có IS_PRIVATE mới hỏi thêm qua MSAA (`AccessibleObjectFromWindow` → `get_accFocus` → `get_accState` có `STATE_SYSTEM_PROTECTED`) = ô mật khẩu. Ô ẩn danh thường vẫn gõ dấu. Lần hỏi đầu có thể bật chế độ trợ năng của Chrome (Chrome dựng cây trợ năng); chỉ xảy ra ở ô có IS_PRIVATE. Liên kết thêm `oleacc`.
- "Có gì mới": thêm lại "cửa sổ dòng lệnh" (thử OK ở 0.3.25).
- 0.3.25 không phát hành.

## 0.3.25 — 15/11/2026 (không phát hành)
- Thử 0.3.24: thanh địa chỉ OK; cửa sổ dòng lệnh (Developer Command Prompt, chạy quyền Administrator) vẫn gõ dấu. Thêm kiểm tra loại ô ở đầu `OnKeyDown` (phòng trường hợp ứng dụng bỏ qua OnTestKeyDown). Chưa có GuardLast từ máy thử nên chưa rõ nguyên nhân thật.
- "Có gì mới" (app + web) KHÔNG ghi "dòng lệnh" cho tới khi thử thấy chạy (đã chọn đăng ngay, 15:17).
- 0.3.23, 0.3.24 không phát hành.

## 0.3.24 — 15/11/2026 (không phát hành)
- Sửa 0.3.23: thử, thanh địa chỉ Chrome vẫn gõ dấu ("gô"). Nguyên nhân: Chrome/Edge/Firefox báo InputScope qua thuộc tính ỨNG DỤNG (ITextStoreACP::RetrieveRequestedAttrs → `ITfContext::GetAppProperty(GUID_PROP_INPUTSCOPE)`), 0.3.23 chỉ đọc `GetProperty`. Nay đọc app property trước, rồi mới đến property TSF.
- Dò lỗi: HKCU\Software\DhammaKey\GuardDebug = 1 (DWORD) → mỗi lần đọc ghi `GuardLast` (REG_SZ): tên tiến trình, mã trả về của edit session, các InputScope đọc được, loại ô.
- Báo lỗi ở 0.3.23: Ctrl+A rồi Ctrl+C, Ctrl+V không chép được như thường. 0.3.23 hỏi loại ô (edit session đồng bộ) ở MỌI phím, kể cả Ctrl, Ctrl+A/C/V. Nay chỉ hỏi khi bộ gõ định nhận phím (chữ cái, dấu Pāli, AltGr) — phím tắt của ứng dụng đi thẳng như trước 0.3.23.
- `tools/release/build-all.bat` (mới): tự đọc số phiên bản ở CMakeLists.txt, đối chiếu DkVersion trong DhammaKey.wxs (lệch thì dừng), dựng x86 + x64, chạy dk_tests, dựng .msi, chạy make-latest.bat; dừng ngay ở bước lỗi. không phải gõ số phiên bản nữa.
- 0.3.23 không phát hành; mục "Có gì mới" chuyển sang 0.3.24.

## 0.3.23 — 15/11/2026 (không phát hành)
- Tự tắt gõ dấu (đã duyệt 14:05): `platform/windows/Guard.cpp/.h` (mới) + `TextService::UpdateGuard`, `ReadInputScopeGuard`. Trong `OnTestKeyDown`, khi không đang soạn: nếu ô là mật khẩu / URL / dòng lệnh / email-số thì không nhận phím → phím đi thẳng vào ứng dụng (không dấu, không Pāli AltGr, không đổi bảng mã). Không đổi kiểu gõ đã lưu.
- Cách nhận ra: (1) tiến trình dòng lệnh (cmd, powershell, pwsh, conhost, OpenConsole, WindowsTerminal, wsl, bash, mintty, putty…) hoặc cửa sổ gốc lớp `ConsoleWindowClass` / `CASCADIA_HOSTING_WINDOW_CLASS`…; (2) ô EDIT Win32 có `ES_PASSWORD`; (3) `GUID_PROP_INPUTSCOPE` đọc bằng edit session đồng bộ chỉ đọc: `IS_PASSWORD`, `IS_NUMERIC_PASSWORD`, các loại PIN → mật khẩu; `IS_URL` → thanh địa chỉ; `IS_EMAIL_*`, `IS_DIGITS`, `IS_NUMBER`, `IS_TELEPHONE_*` → ô email/số. Nhớ kết quả 0,5 giây cho cùng ngữ cảnh; đổi ô thì hỏi lại.
- Khay: đang ở ô được bảo vệ thì biểu tượng hiện trạng thái tắt, chú thích thêm "Ô mật khẩu — tạm tắt gõ dấu" (hoặc Thanh địa chỉ / Dòng lệnh / Ô email / số).
- Registry HKCU\Software\DhammaKey: `PasswordGuard`, `UrlGuard`, `ConsoleGuard`, `AsciiFieldGuard` (mặc định 1). Chưa có công tắc trong Bảng điều khiển — chờ mẫu giao diện để duyệt.
- Trang "Về DhammaKey™" và README: "DhammaKey™ và DhammaWare™ thuộc về DhammaWare." (đổi 15/11/2026, thống nhất với chân trang website). Văn bản pháp lý (LegalTrademarks trong .rc, THIRD-PARTY-NOTICES) giữ chữ "trademarks".
- Chưa làm: dò bằng UI Automation cho trình duyệt không báo IS_URL; danh sách ứng dụng loại trừ (`ExcludedApps`, ví dụ terminal trong VS Code).

## 0.3.22 — 15/11/2026
- `legacyChar`: bỏ ánh xạ riêng byte 0xB7 → U+2219, trả về U+00B7 như cp1252. Thử trong Word: .VnTime nhận cả hai mã; .VnArialH chỉ nhận U+00B7 (với U+2219 ra "CẦU Đ· GẪY"). Tệp Word mẫu (.VnArialH) cũng lưu ã là U+00B7. Phông VHTIME.TTF (.VnTimeH, chỉ có U+2219) mà 0.3.20 dựa vào không cài trên máy thử — máy thử không có .VnTimeH — nên bỏ căn cứ đó.

## 0.3.21 — 15/11/2026
- Bộ cài (`installer/windows/DhammaKey.wxs`, gói mã gửi lên lần đầu có thư mục này): `MajorUpgrade` thêm `AllowSameVersionUpgrades="yes"` và `Schedule="afterInstallInitialize"` — gỡ hẳn bản cũ trước khi chép tệp. Lý do: cài 0.3.20 dựng lại (bổ sung 2) đè lên 0.3.20 → Windows Installer giữ DLL/EXE cũ vì cùng số phiên bản, không hỏi khởi động lại, để lại hai mục DhammaKey; gỡ bằng Microsoft PC Manager báo lỗi.
- `ScheduleReboot` sau `SetupUser` (điều kiện `NOT REMOVE`): luôn nhắc khởi động lại sau khi cài (yêu cầu).
- `DisplayIcon` trong khoá Uninstall (component `ArpIcon`, GUID cố định) trỏ vào `DhammaKeySettings.exe,0` (bản x86: `DhammaKey.dll,0`): công cụ gỡ ngoài Settings > Apps (Microsoft PC Manager…) hiện đúng biểu tượng DhammaKey.
- Gồm mọi thay đổi của 0.3.20 (bảng mã, menu khay mới) — bản 0.3.20 dựng lại không vào được máy thử.

## 0.3.20 — 15/11/2026
- Bảng mã tiếng Việt cũ (yêu cầu 15/11/2026; doc Quyết định kỹ thuật dự kiến 0.5.x, làm sớm): tuỳ chọn mới `DK_OPT_CHARSET` + `DK_CHARSET_*` trong `dhammakey.h` — Unicode dựng sẵn (0, mặc định), Unicode tổ hợp (1, = `DK_OPT_OUTPUT_COMBINING`), TCVN3/ABC (2), VNI Windows (3), VPS (4), VISCII (5), VIQR (6), Windows CP 1258 (7), NCR thập phân (8), NCR thập lục (9).
- Lõi: `core/src/charset.cpp` (`toCharset`) đổi chữ dựng sẵn sang bảng mã trong `Engine::toOutput`; xoá lùi và so khác biệt (kiểu hook) tính trên chuỗi đã đổi nên VNI/CP1258 (2 byte một chữ) vẫn đúng. Bảng mã 8-bit trả mỗi byte thành một ký tự theo Windows-1252 (cách phông .VnTime, VNI-Times nhận chữ). Chữ không có trong bảng mã (Pāli ā ṃ…) giữ Unicode; NCR đổi mọi chữ ngoài ASCII (cả Pāli).
- Bảng 134 chữ: `core/src/charset_tables.inc`, kiểm tra độc lập bằng `tools/charset/verify_tables.py` (TCVN3 chữ thường khớp glibc iconv TCVN5712-1; VISCII khớp iconv VISCII; CP1258 giải mã Python ra đúng chữ; VPS đối chiếu bảng Wikipedia). Chữ hoa nằm ở vùng mã điều khiển của VISCII/VPS và chữ hoa có dấu của TCVN3 ghi bằng mã chữ thường như các bộ gõ quen dùng (TCVN3 dùng phông chữ hoa .VnTimeH). TCVN1 (VN1) không hỗ trợ: đặt chữ hoa vào mã điều khiển 0x01–0x17, ứng dụng Windows không nhận.
- DLL: đọc registry `Charset`; chưa có thì theo `OutputCombining` cũ. Bảng điều khiển: dòng "Unicode tổ hợp" đổi thành danh sách thả xuống "Bảng mã" (vẫn ghi `OutputCombining` cho khớp).
- Kiểm thử lõi: thêm 17 ca bảng mã (212/212 đạt).
- Gói bổ sung 1 (15/11/2026, sau khi thử trên Word):
  - Lỗi TCVN3 "ĐÃ" ra ô vuông: byte 0xB7 (ã) được đưa vào thành U+00B7 nhưng cmap Windows của phông .VnTimeH/.VnArialH, VPS gắn byte này vào U+2219. Soát 3 phông nhận được (.VnTimeH, VNI-Aptima, VPS Thanh Hoa): 0x80, 0x8E, 0x9E cũng gắn vào U+0080, U+008E, U+009E (không phải € Ž ž). `legacyChar` = 1252 trừ 4 byte đó. Ảnh hưởng VPS À Ằ Ờ Ỉ, VISCII Ạ Ệ Ụ ở. Thêm ca thử (216/216 đạt).
  - CP1258 đưa đúng chữ Unicode của bảng mã 1258 (chữ gốc + dấu tổ hợp U+0300…), không qua 1252.
  - Word tự đổi sang phông Unicode (Calibri) khi gõ bảng mã cũ vì đoạn chữ mang ngôn ngữ tiếng Việt (hồ sơ TSF): `TextService::DoUpdate` gắn `GUID_PROP_LANGID` = en-US cho đoạn chữ khi bảng mã ≥ TCVN3.
  - Menu chuột phải ở khay (đã duyệt mẫu): mục "Bảng mã: <tên ngắn>" mở danh sách 10 bảng mã (✓ ở bảng đang dùng) → `TextService::ChooseCharset` (chốt chữ đang gõ, ghi `Charset` + `OutputCombining`); cả menu TSF `InitMenu` (Windows 7) cũng có danh sách này. Biểu tượng nét mảnh vẽ bằng GDI+ (`MenuArt.cpp`): ā (Pāli), bàn phím gạch chéo (Tắt), ẫ (Bảng mã), thanh trượt (Bảng điều khiển), i trong vòng tròn (Về DhammaKey™).
  - Chân menu tự vẽ (`MF_OWNERDRAW`, cửa sổ chủ lớp `DhammaKeyMenuOwner`): logo DhammaKey kèm slogan (`res/menu-logo.png`, RCDATA `IDR_MENU_LOGO`, cao 60 px ở 96 dpi), chấm xanh ṃ nảy như bóng tennis (nảy tại chỗ, bật cao to dần, rơi ra khỏi phím xuống nền menu có bóng đổ, nhảy về), ~30 hình/giây chỉ khi menu mở; © 2026 Devamanussānaṃ canh giữa câu slogan. Nền vẽ bằng uxtheme `MENU_POPUPBACKGROUND`. Liên kết thêm `gdiplus`, `uxtheme`.
- Gói bổ sung 2: sửa lỗi biên dịch `MenuArt.cpp` (C2628): biến tên `small` trùng macro `#define small char` của windows.h (rpcndr.h) → đổi thành `hops`. Gói này gồm luôn mọi tệp của bổ sung 1.
- Chưa làm: công cụ chuyển mã văn bản (clipboard).

## 0.3.19 — 15/11/2026
- Kiểm tra cập nhật (`fetchUpdateInfo` trong `settings/main.cpp`): máy người dùng (0.3.16) báo "Không kiểm tra được: Thông tin cập nhật không đúng định dạng" vì website chưa đăng `latest.json` (máy chủ trả trang HTML / 404). Tách bốn trường hợp: (1) không kết nối được hoặc đứt giữa chừng (`status == 0`, hoặc lỗi khi đang đọc) → "Không kết nối được máy chủ cập nhật…"; (2) HTTP 404/410, nội dung không phải JSON, hoặc không có mục `"dhammakey"` → `notice` "Chưa có thông tin bản mới trên máy chủ. DhammaKey sẽ thử lại sau." (hiện không kèm "Không kiểm tra được:"); (3) mã HTTP lỗi khác → "Máy chủ cập nhật đang trục trặc (mã N)…"; (4) có mục nhưng sai trường → "Thông tin cập nhật trên máy chủ không đúng định dạng." `version` phải dạng số x.y[.z[.w]]; các trường được `trimmed()`. `--check-update` hằng tuần vẫn im lặng khi không có bản mới hoặc lỗi.
- `latest.json` chung của DhammaWare: đọc mục `DK_UPDATE_APP_KEY` = `"dhammakey"` (hằng mới trong `settings/config.h`), vẫn nhận dạng phẳng cũ. (Gói bổ sung 2 đã có phần này; gói 0.3.19 giữ nguyên và viết lại hàm đọc.)
- `settings/whatsnew.md` viết lại theo quy tắc mới (gói bổ sung 1, 15/11/2026: rà lại theo yêu cầu — mục thuần giao diện như điều khoản trong Về chúng tôi, thông tin tệp, mục "Có gì mới", dòng menu "Về chúng tôi" gộp vào "Tinh chỉnh giao diện."; gộp 0.3.12–0.3.16 và 0.3.7–0.3.10; câu ngắn hơn).
- Đổi "Về chúng tôi" thành "Về DhammaKey™" (yêu cầu 15/11/2026, gói bổ sung 2): dòng cuối menu chuột phải ở khay (cả menu TSF `InitMenu` lẫn Win32 `ShowMenu` trong `LangBar.cpp`) và tiêu đề trong cửa sổ; tên cửa sổ `kAboutTitle` = "Về DhammaKey" (không ™, vì là tiêu đề cửa sổ). Phải dựng lại cả DLL x86 + x64.
- Số phiên bản: `CMakeLists.txt` 0.3.19. `installer/windows/DhammaKey.wxs` (`DkVersion`) người dùng sửa tay — gói mã gửi lên không có thư mục `installer/`.

## 0.3.18 — 15/11/2026
- Cập nhật tự động: địa chỉ mới `https://dhammaware.org/update/latest.json` (hằng `DK_UPDATE_URL` trong `settings/config.h`, người dùng chốt 14/11/2026). `latest.json` bắt buộc có `version`, `url` (phải là HTTPS) và `sha256` (64 ký tự hex); thiếu hoặc sai thì báo "không đúng định dạng". Bộ cài tải về LUÔN được so mã SHA-256 trước khi chạy (trước đây bỏ qua nếu không có mã). Vẫn dùng WinHTTP của Windows — không cần OpenSSL.
- Slogan "Breaking barriers – typing beyond" (bộ nhận diện 1.5: gạch dài U+2013, không dấu chấm cuối; hằng `DK_SLOGAN`, không dịch): cạnh tiêu đề ở thanh tiêu đề tự vẽ (9pt, cùng đường chân chữ, mờ khi cửa sổ không được chọn, không đủ chỗ thì ẩn); dưới chữ DhammaKey ở đầu cột trái (macOS/Linux) theo mẫu A — dài đúng bằng chữ DhammaKey (`sloganFontForWidth`); dưới tiêu đề cửa sổ Về chúng tôi. Màu như chữ "Key": tím nhạt #8C5A7C trên nền sáng, tím sương #D9C3D2 trên nền tối (`sloganColor`, `sloganCss`). Thuộc tính tệp và MSI dùng bản ASCII "Breaking barriers - typing beyond".
- Làm lại thay đổi của 0.3.17 (gói mã gửi lên còn ở 0.3.16): bánh xe DhammaWare ở chân cột trái xoay và loé sáng như ở Về chúng tôi — `EmbossWheel(kWheelSize, false, kWheelPad)`; lớp `EmbossWheel` có thêm tham số `emboss`, `pad` và hàm `refresh()` khi đổi skin, chuyển lên trước `SettingsWindow`.
- Bản quyền và giấy phép (doc "Bản quyền và giấy phép mã nguồn" 1.0): tiêu đề SPDX + điều khoản phi thương mại (tiếng Anh, chỉ ASCII) ở đầu mọi tệp mã (C/C++, .rc, .def, CMake, WiX, .qrc, Python, YAML); thêm `LICENSE` (PolyForm Noncommercial 1.0.0 + Required Notice + ghi chú quyền LGPL của Qt), `LICENSE.vi.md` (bản dịch tham khảo), `THIRD-PARTY-NOTICES.txt`, `LICENSES/` (PolyForm, LGPL-3.0, GPL-3.0, OFL-1.1), `REUSE.toml`. Sau khi biên dịch, `settings/CMakeLists.txt` chép `LICENSE.txt`, `LICENSE.vi.txt`, `THIRD-PARTY-NOTICES.txt` và `licenses/` vào cạnh DhammaKeySettings.exe — bộ cài tự gom.
- Cửa sổ Về chúng tôi: dòng cuối có hai liên kết "Điều khoản sử dụng" (mở LICENSE.vi.txt) và "Giấy phép và ghi công bên thứ ba" (mở THIRD-PARTY-NOTICES.txt); thiếu tệp thì mở dhammaware.org.
- Thông tin tệp (doc "Ký số và thông tin tệp", duyệt 15/11/2026): DhammaKey.dll có FileDescription "DhammaKey Input Method", InternalName, Comments (slogan + dana + dhammaware.org), khối ngôn ngữ 0409; số phiên bản lấy từ CMake (`DK_VER_*`, `DK_VERSION`) thay vì sửa tay. DhammaKeySettings.exe thêm InternalName, Comments. MSI: ARPURLINFOABOUT/ARPURLUPDATEINFO/ARPHELPLINK = https://dhammaware.org (bỏ github.com/dhammakey), ARPCONTACT (đã bỏ ở 0.3.29), ARPCOMMENTS = slogan, SummaryInformation (Description, Keywords); số phiên bản ở `DkVersion`.
- Công cụ phát hành `tools/release/make-latest.bat` (gói bổ sung 1 và 2, 15/11/2026): dùng `certutil` có sẵn từ Win7 tính SHA-256 của bộ cài, ghi `DhammaKey-x.y.z-x64.msi.sha256` và `latest-x.y.z.json` (mục `"dhammakey": {version, url, sha256, notes}`; `notes` để trống cho website điền) cạnh tệp .msi. Đường dẫn tải mặc định `https://dhammaware.org/download/dhammakey/x.y.z/` (người dùng chốt 15/11/2026).
- Hệ sinh thái DhammaWare (gói bổ sung 2, người dùng chốt 15/11/2026): `https://dhammaware.org/update/latest.json` là tệp CHUNG cho mọi ứng dụng DhammaWare, mỗi ứng dụng một mục theo tên. DhammaKey đọc mục `"dhammakey"` (hằng `DK_UPDATE_APP_KEY` trong `settings/config.h`); vẫn nhận dạng phẳng cũ.

## 0.3.17 — 14/11/2026 (không có trong mã)
- Thay đổi này đã soạn ở phiên 14/11/2026 nhưng không về tới mã nguồn của người dùng; làm lại ở 0.3.18.

## 0.3.16 — 14/11/2026
- "Về chúng tôi": bánh xe đứng yên ở 0.3.15 trên máy người dùng (nghi do Windows tắt "Animation effects" → SPI_GETCLIENTAREAANIMATION = FALSE). Bỏ điều kiện đó: luôn quay; đồng hồ và QTimer chạy ngay trong hàm dựng của `EmbossWheel`, không chờ showEvent.
- "Về chúng tôi": bỏ khoảng trống dưới phần chữ — khung giới thiệu không còn giãn (bỏ stretch), cửa sổ rộng 440 và cao vừa nội dung (`heightForWidth(440)` sau `ensurePolished()`), nên lời Việt/Anh dài ngắn khác nhau vẫn vừa.
- "Về chúng tôi": logo DhammaKey (phím ṃ, 34 px, `logoPixmap`) đứng trước chữ "Về chúng tôi".

## 0.3.15 — 14/11/2026
- Menu chuột phải (khay và thanh ngôn ngữ): thêm đường kẻ ngăn "Về chúng tôi" với "Bảng điều khiển DhammaKey…" (`LangBar.cpp`, cả menu TSF lẫn menu Win32).
- "Về chúng tôi": bánh xe DhammaWare xoay liên tục (một vòng 24 giây, QTimer ~30 hình/giây, chỉ chạy khi cửa sổ hiện) và loé sáng khoảng 8–12 giây một lần (~0,7 giây: phủ sáng + quầng cam). Bóng nổi đứng yên, chỉ bánh xe quay. Windows tắt hiệu ứng động (SPI_GETCLIENTAREAANIMATION) thì đứng yên. Ô bánh xe rộng thêm (96 + 2×10 px) cho quầng sáng.
- "Về chúng tôi": lời giới thiệu mới do người dùng đưa ("DhammaKey™ là bộ gõ đa ngôn ngữ miễn phí được phát triển bởi DhammaWare™…", "Ứng dụng từng bước hỗ trợ…"); bỏ kệ Pháp Cú 100 và câu khẩu hiệu. Cửa sổ giữ 440 × 720.

## 0.3.14 — 14/11/2026
- "Về chúng tôi": thay lời giới thiệu bằng bản ngắn đã duyệt 14/11/2026 (doc "Giới thiệu DhammaKey"): ba đoạn + khẩu hiệu "Đúng ngôn ngữ. Đúng truyền thống. Không rào cản."; giữ kệ Pháp Cú 100 bên dưới. Bản tiếng Anh vào ở 0.4.0 cùng giao diện Anh–Việt.

## 0.3.13 — 14/11/2026
- Trang Cập nhật có mục "Có gì mới": hiện `settings/whatsnew.md` (nhúng qua settings.qrc, QTextBrowser::setMarkdown), cuộn trong thẻ, bản mới nhất ở trên. Ghi lại lịch sử từ 0.2.0 đến nay.

## 0.3.12 — 14/11/2026
- "Về chúng tôi": câu mở đầu mới — "DhammaKey™ là bộ gõ đa ngôn ngữ dành cho mọi người, trong đó đặc biệt hữu dụng cho người học và nghiên cứu Phật pháp…".

## 0.3.11 — 14/11/2026
- Sửa lỗi biên dịch Bảng điều khiển ở 0.3.9–0.3.10 (`'i': undeclared identifier` trong main: vòng lặp đọc tham số dòng lệnh thiếu ngoặc). Bản 0.3.10 đã đóng thành MSI thì vẫn mang Bảng điều khiển cũ — không dùng.

## 0.3.10 — 14/11/2026
- Người giữ bản quyền: Devamanussānaṃ. "© 2026 Devamanussānaṃ" ở chân cột trái, cửa sổ "Về chúng tôi" và thuộc tính tệp (Copyright (C) 2026 Devamanussānaṃ).

## 0.3.9 — 14/11/2026
- Menu chuột phải ở khay hệ thống có dòng cuối "Về chúng tôi": mở cửa sổ giới thiệu ngắn DhammaKey và DhammaWare (khung chữ khoảng 10 × 8 cm), dưới là bánh xe cam DhammaWare 96 px và phiên bản; bánh xe và chữ DhammaWare có hiệu ứng nổi (emboss), khung giới thiệu viền vát. Mở bằng `DhammaKeySettings.exe --about`; Esc hoặc nút × để đóng.
- Cửa sổ "Về chúng tôi": tiêu đề ở giữa; lời giới thiệu mang ý Pháp, không nhắc thương hiệu khác; kệ Pháp Cú 100 (Pāli + lời dịch); dòng © 2026 DhammaWare và câu nhãn hiệu.
- Ký hiệu ™ cho DhammaKey và DhammaWare (lần nhắc đầu, dưới logo, chân cột trái); chân cột trái thêm dòng "© 2026".
- Thuộc tính tệp (DLL và DhammaKeySettings.exe): CompanyName DhammaWare, LegalCopyright, LegalTrademarks; bộ cài: Manufacturer = DhammaWare.

## 0.3.8 — 14/11/2026
- Bánh xe DhammaWare màu cam ở chân cột trái to lên 44 px (trước 28 px), chữ "DhammaWare" 12pt đậm, để thương hiệu mẹ nổi rõ.

## 0.3.7 — 14/11/2026
- Dòng "Bật DhammaKey khi mở máy" có biểu tượng nút nguồn, thẳng hàng với các dòng khác.

## 0.3.6 — 14/11/2026
- Công tắc mới "Bật DhammaKey khi mở máy" (trang Kiểu gõ, mặc định bật, registry `DefaultIme`): đặt DhammaKey làm bộ gõ mặc định của Windows và đặt lại mỗi lần đăng nhập (dòng `DhammaKey` trong khoá Run của người dùng chạy `rundll32 DhammaKey.dll,DkLogon`), vì Windows có lúc không giữ bộ gõ mặc định sau khi khởi động lại. Tắt: trả lại bộ gõ mặc định trước đó (lưu ở `PrevInputMethodOverride`), DhammaKey vẫn còn trong danh sách bàn phím.
- DLL có thêm `DkLogon`, `DkSetDefault`, `DkUninstallUser`. Cài bản mới theo lựa chọn công tắc của người dùng (không tự bật lại nếu đã tắt).
- Gỡ hẳn DhammaKey: trả lại bộ gõ mặc định cũ và xoá dòng tự chạy (không chạy khi nâng cấp).

## 0.3.5 — 14/11/2026
Bảng điều khiển DhammaKey:
- Thanh tiêu đề tự vẽ (Windows): logo DhammaKey 28 px, tiêu đề chữ to và đậm (13pt), hai nút thu nhỏ và đóng kiểu Windows 11.
- Cửa sổ cỡ cố định 840 × 606, vừa đủ các trang: bỏ phóng to, không kéo giãn mép.
- Mỗi logo một chỗ: logo DhammaKey (phím ṃ) ở thanh tiêu đề; logo DhammaWare (bánh xe Pháp, màu cam #D97757) ở chân cột trái, cạnh dòng "DhammaWare" và "Phiên bản · dāna".
- Thương hiệu: logo DhammaWare đổi sang màu cam #D97757 trên mọi nền (gói DhammaWare-brand.zip đã tô lại).

## 0.3.4
- Chữ trên tray icon to thêm khoảng 15%.
- Ô ngôn ngữ cạnh đồng hồ dùng biểu tượng riêng `dhammakey-indicator.ico` (phím ṃ chữ to, nét dày, không gờ).

## 0.3.3
- Logo phím ṃ cho ứng dụng (thay hình tròn cam cũ); lối tắt Start có biểu tượng.

## 0.3.2
- Tray icon thương hiệu, chữ Latinh hoặc chữ bản địa (tuỳ chọn `TrayGlyph`); đổi tên cửa sổ thành "Bảng điều khiển DhammaKey".
