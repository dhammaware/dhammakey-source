### 0.4.1
- Thêm công tắc "Hiện khung báo khi đổi kiểu gõ" ở mục "Giao diện": Windows tắt sẵn, macOS bật sẵn.
- Bảng điều khiển gom các ngôn ngữ vào một mục "Ngôn ngữ & Bộ gõ"; bấm "Cài" để chỉnh từng ngôn ngữ. Cửa sổ "Về DhammaKey" mở thêm được ở mục "Cập nhật".
- Menu khay gọn hơn: mỗi ngôn ngữ một dòng, bấm là chọn; "Kiểu gõ" mở các kiểu của ngôn ngữ đang chọn. "Kiểm tra cập nhật" và "Về DhammaKey" nằm ở Bảng điều khiển, mục "Cập nhật".
- Giao diện có thêm tiếng Miến, Thái, Hàn, Nhật và Hoa phồn thể (Beta): chọn ở mục "Giao diện".
- Gõ tiếng Hoa (Beta) trên Windows, macOS và Linux: gõ pinyin ra chữ Hán, chọn Giản thể hoặc Phồn thể, xử lý ngay trên máy. Mặc định đang tắt; bật ở Bảng điều khiển, mục "Ngôn ngữ & Bộ gõ", rồi bấm Control + Shift + Cách để chuyển sang Hoa.
- Tiếng Hoa (Beta): gõ tắt bằng âm đầu (nh ra 你好), dấu câu kiểu Trung, nhấn riêng Shift để đổi Trung / Anh.
- Bảng điều khiển: bấm vào chỗ trống rồi kéo để di chuyển.
- Bộ cài từng bước trên Windows và Linux: Chào, Giấy phép, Đang cài, Xong.
- Công cụ chuyển mã văn bản (mục "Chuyển mã văn bản…" ở menu khay): chép đoạn văn, chọn bảng mã nguồn và đích trong 10 bảng mã (Unicode, TCVN3, VNI, VPS, VISCII, VIQR, CP 1258, NCR…), bấm Chuyển rồi chép kết quả. Chữ Pāli giữ nguyên.
- Bảng điều khiển gọn lại cho vừa màn hình, không phải cuộn.
- [Win] Menu khay xếp thành từng nhóm, gọn hơn.
- Giao diện có thêm tiếng Hoa (Giản thể) bên cạnh tiếng Việt và tiếng Anh: chọn "中文" ở mục Giao diện.
- Thông báo "Kiểm tra cập nhật" ở menu khay nay có dòng "Bấm để cập nhật" khi có bản mới: bấm vào khung thông báo thì Bảng điều khiển mở ra và tải bộ cài ngay, không phải tự tìm nút.
- Control + Shift + Cách đổi kiểu gõ theo vòng Việt → Pāli → Hoa → Anh (chưa bật tiếng Hoa thì bỏ qua Hoa; macOS chưa có tiếng Hoa); bấm trái biểu tượng khay trên Windows xoay cùng thứ tự. Control + ` bật/tắt nhanh kiểu đang gõ. Tên phím tắt ghi ở mục "Chung". Menu khay bỏ mục "Tắt – gõ tiếng Anh".
- Biểu tượng khay khi gõ tiếng Hoa mang chữ 中; trang Tiếng Hoa có bảng hướng dẫn gõ.
- [Win] Biểu tượng khay là phím ṃ mang chữ của bộ gõ đang dùng: Vi (tiếng Việt), Pā (Pāli), EN (gõ tiếng Anh), Vi nền đỏ khi có bộ gõ khác xung đột. Bánh xe Pháp cam để dành cho Hub DhammaWare.
- Popup báo đổi kiểu gõ và thông báo "Kiểm tra cập nhật" cùng một vị trí và một kiểu: kính mờ tím, bo bốn góc.
- Hộp "Về DhammaKey": logo nhỏ lại cho cân đối; chân hộp chỉ còn dòng bản quyền, không ghi tên thành viên. Bỏ ký hiệu ™ ở mọi nơi; chân Bảng điều khiển cũng chỉ còn dòng Copyright; bánh xe Pháp tám chữ đứng yên.
- [Mac] Sửa lỗi trang "Bộ gõ khác": tắt nguồn nhập tiếng Việt có thể thất bại âm thầm khi nguồn đó đang được chọn (macOS từ chối tắt nguồn đang dùng); nay chuyển sang DhammaKey trước khi tắt.
- [Mac] Bộ gõ tự dò và tắt Telex/Simple Telex có sẵn của macOS ngay lần đầu kích hoạt, không cần mở Bảng điều khiển (vốn có thể bị Gatekeeper chặn khi chưa ký). Chương trình gõ tiếng Việt khác (OpenKey, EVKey…) vẫn chỉ tắt khi được hỏi ở trang "Bộ gõ khác".
- [Mac] Trình cài 6 trang mới ("DhammaKey Installer.app" trong bản .dmg): ngôn ngữ, giới thiệu, điều khoản, chọn kiểu gõ mặc định, hỏi tắt bộ gõ khác, tiến trình. Dòng lệnh `Cai-dat.command` vẫn còn để dùng khi cần.
- [Mac] Sửa lỗi nghiêm trọng (phát hiện khi thử trên máy thật, 25/11/2026): sau khi cài xong, gõ không được gì nữa vì bản chép vào `~/Library/Input Methods` vẫn còn bị macOS đánh dấu "tải từ mạng" (cờ cách ly) — macOS từ chối tự chạy bộ gõ, không hiện lỗi rõ ràng, chỉ im lặng không gõ được chữ nào. Nay trình cài và `Cai-dat.command` đều tự gỡ cờ này khỏi bản chép.
- [Mac] Sửa lỗi Telex và Simple Telex vẫn hiện cùng DhammaKey trong một menu nguồn nhập: trình cài nay bật DhammaKey trước khi tắt nguồn tiếng Việt của macOS, và báo rõ nguồn nào chưa tắt được thay vì ghi "Đã cài xong". Việc tự tắt lần đầu khi gõ nay được thử lại ở các lần kích hoạt sau, cho đến khi xong, thay vì chỉ thử một lần.
- Bỏ ký hiệu ™ ở mọi nơi. Chân Bảng điều khiển và hộp "Về DhammaKey" chỉ còn dòng bản quyền (không ghi tên thành viên); bánh xe Pháp tám chữ đứng yên.
- Tinh chỉnh giao diện.

### 0.4.0
- Chọn ngôn ngữ giao diện: mục "Language" (Tiếng Việt | English) trong trang Giao diện. Tên các mục và nội dung các trang của Bảng điều khiển đổi ngay khi chọn; cửa sổ Giới thiệu đổi theo ngôn ngữ đã chọn khi mở.
- [Win] Menu chuột phải ở khay có mục "Kiểm tra cập nhật" (hoặc "Check for updates"), mở thẳng trang Cập nhật, không phải vào Bảng điều khiển.
- [Win] Menu khay theo ngôn ngữ đã chọn.
- [Mac] Bản đầu tiên cho macOS, cùng số phiên bản với Windows. Gõ Telex, VNI, VIQR; gõ Pāli và Sanskrit bằng phím Option; Control + Shift + Cách bật/tắt tiếng Việt; tự tắt gõ dấu ở ô mật khẩu.
- [Mac] Menu của bộ gõ trên thanh menu có mục "Bảng điều khiển" và "Kiểm tra cập nhật", theo ngôn ngữ đã chọn.
- [Mac] Một biểu tượng duy nhất trên thanh menu, tự đổi theo kiểu gõ: V (tiếng Việt), P (Pāli), E (tắt, gõ tiếng Anh). Ở ô mật khẩu và cửa sổ dòng lệnh (Terminal, iTerm…) gõ không dấu.
- [Mac] Trang "Bộ gõ khác" dò bộ gõ tiếng Việt có sẵn của macOS và chương trình gõ tiếng Việt chạy nền (OpenKey, EVKey, GoTiengViet…); bấm Tắt để bỏ chúng khỏi danh sách nguồn nhập hoặc thoát chương trình, không xoá gì; nút Bật lại trả lại như cũ.
- Tinh chỉnh giao diện.

### 0.3.34
- Sửa lỗi ở danh sách Bảng mã trên menu khay: hai mục NCR bị mất dấu "&" ở đầu mã (hiện `#7879;` thay vì `&#7879;`). Nay hiển thị đúng.
- Danh sách Bảng mã có thêm biểu tượng và nhãn nhóm để dễ phân biệt: Unicode, phông cũ (TCVN3, VNI, VPS, VISCII, CP 1258), chữ thường (VIQR, NCR).
- Thêm chế độ ghi lại thông tin dò lỗi cho thanh địa chỉ của Chrome ở cửa sổ ẩn danh (chỉ ghi khi bật dò lỗi, không đổi cách gõ), để các bản sau tự tắt gõ dấu ở đó được chính xác hơn.
- Tinh chỉnh giao diện.

### 0.3.32
- Trang mới "Tự tắt gõ dấu" trong Cài đặt: bật hoặc tắt riêng từng nơi — ô mật khẩu, thanh địa chỉ web, cửa sổ dòng lệnh, ô email và ô số. Ai quen gõ từ khoá tiếng Việt trên thanh địa chỉ có thể tắt mục đó để gõ dấu lại.
- Tinh chỉnh giao diện.

### 0.3.31
- Gõ ṅ bằng Alt phải + k (thay cho Alt phải + g, vì Alt + g trùng phím tắt gọi Gemini của Google). Các chữ còn lại giữ nguyên.
- Có dấu ⓘ ở các mục trong Cài đặt: rê chuột vào để xem hướng dẫn gõ (Telex, VNI, VIQR, bảng mã, Pāli).
- Trang Pāli và Sanskrit có thêm bảng gõ Velthuis đầy đủ.
- Tinh chỉnh giao diện.

### 0.3.30
- Sửa lỗi gõ Pāli và Sanskrit bằng Alt phải + chữ (ā ī ū ṃ ṇ ṅ ñ ṭ ḍ ḷ ṣ ś ṛ ḥ), kể cả khi đang gõ dở một từ.
- Chế độ Pāli (Velthuis): gõ được dấu chấm ngay đầu từ (.t → ṭ, .thaana → ṭhāna).

### 0.3.29
- Tự tắt gõ dấu ở ô mật khẩu, thanh địa chỉ của trình duyệt, cửa sổ dòng lệnh (Command Prompt, PowerShell, Windows Terminal…), ô email và ô số: phím nào ra chữ nấy. Rời ô là gõ dấu lại như cũ; biểu tượng ở khay tạm hiện trạng thái tắt.

### 0.3.22
- Sửa lỗi bảng mã TCVN3: chữ ã không còn hiện thành dấu chấm trong Word.

### 0.3.21
- Sau khi cài hoặc cập nhật, bộ cài nhắc khởi động lại máy để bộ gõ mới có hiệu lực trong mọi ứng dụng.
- Cài đè lên bản cũ gọn gàng hơn: bản cũ được gỡ hẳn trước khi cài bản mới.
- Tinh chỉnh giao diện.

### 0.3.20
- Chọn được bảng mã khi gõ (trang Kiểu gõ, mục Bảng mã): Unicode dựng sẵn, Unicode tổ hợp, TCVN3 (ABC), VNI Windows, VPS, VISCII, VIQR, Windows CP 1258, NCR — để soạn tiếp văn bản cũ dùng phông .VnTime, VNI-Times… Chữ Pāli vẫn ra Unicode.
- Đổi bảng mã ngay ở menu chuột phải của biểu tượng DhammaKey ở khay hệ thống.
- Tinh chỉnh giao diện.

### 0.3.19
- Khi không kiểm tra được bản mới, DhammaKey báo rõ lý do: không có mạng, máy chủ chưa có bản mới, hoặc thông tin trên máy chủ bị sai.
- Tinh chỉnh giao diện.

### 0.3.18
- Cập nhật an toàn hơn: tải bộ cài qua HTTPS và luôn kiểm tra mã SHA-256 trước khi chạy.
- Tinh chỉnh giao diện.

### 0.3.12 – 0.3.16
- Tinh chỉnh giao diện.

### 0.3.11
- Sửa lỗi Bảng điều khiển của bản 0.3.9 và 0.3.10 không dựng được.

### 0.3.7 – 0.3.10
- Tinh chỉnh giao diện.

### 0.3.6
- Công tắc mới **Bật DhammaKey khi mở máy** (trang Kiểu gõ, mặc định bật): DhammaKey luôn là bộ gõ mặc định sau khi khởi động lại máy. Tắt công tắc thì trở về bộ gõ cũ.
- Gỡ DhammaKey thì Windows trở về bộ gõ mặc định trước đó.

### 0.3.3 – 0.3.5
- Tinh chỉnh giao diện.

### 0.3.2
- Chữ trên biểu tượng ở khay hệ thống chọn được kiểu Latinh (V, P) hoặc chữ bản địa (Vi, Pā).
- Tinh chỉnh giao diện.

### 0.3.0 – 0.3.1
- Bảng điều khiển: chọn kiểu gõ, phím tắt, giao diện Vừa, Tối, Cổ kính.
- Tự kiểm tra và cài bản mới; gửi góp ý.
- Nhận ra bộ gõ tiếng Việt khác đang chạy cùng lúc và đề nghị tắt để khỏi gõ ra chữ hai lần.

### 0.2.0
- Gõ tiếng Việt (Telex, VNI, VIQR) và Pāli, Sanskrit (phím Alt phải, chế độ Velthuis) trong mọi ứng dụng Windows.
