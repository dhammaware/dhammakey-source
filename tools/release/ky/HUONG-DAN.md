# DhammaWare Ký số: hướng dẫn ngắn

Một app cho khoá ký bản vá DhammaKey, Sampajañña và chứng thư Windows. Chạy trên máy của Sư, **không nối mạng**; khoá bí mật không rời máy, không vào kho, không vào CI, không qua chat hay web.

**Mở:** macOS nhấp đúp `Ky-so.command`; Windows nhấp đúp `Ky-so.bat`. App mở trong trình duyệt (chỉ nghe 127.0.0.1). Lần đầu cần mạng một lần để cài thư viện `cryptography`.

**Nguyên tắc:** ký ở đâu thì sinh khoá ở đó. Không chuyển khoá bí mật giữa Mac và Surface; tệp sao lưu `.dwkey` chỉ để cất.

## Tab Kho khoá
- Mỗi khoá hiện đường dẫn đầy đủ và nút **Mở thư mục** (Finder/Explorer, chọn sẵn tệp).
- **Khoá cũ** (tệp `sampajanna-patch.secret`, `khoa-bi-mat.txt`): bấm **Tìm khoá cũ trên máy**, chọn ứng dụng, đặt mật khẩu mới, **Nhập khoá cũ vào kho**. App chỉ nhận khi khoá công khai suy ra khớp khoá đã công bố trong ứng dụng; khoá và chữ ký không đổi nên không phải phát lại bộ cài. App không tự xoá tệp cũ: xoá tay sau khi đã **sao lưu** và **thử khôi phục** đạt.
- Chưa có khoá: nhập mật khẩu (hoặc sinh ngẫu nhiên, chép đi cất), bấm **Tạo khoá**, rồi dán khoá công khai mới vào mã ứng dụng ở một PR riêng.

## Tab Ký bản vá
Chọn ứng dụng, chọn thư mục bản vá chưa ký (có `patch-….json` hoặc `…-patch.json` và `obj/`), xem phần kiểm, gõ mật khẩu, **Ký và kiểm lại**. Tệp `.sig` ghi **cạnh bản kê**, trong thư mục đó; đưa nguyên thư mục cho Claude để chạy `publish_patch.py` / công cụ đăng. App chặn ký khi bản kê thuộc ứng dụng khác khoá, hoặc `obj/` thiếu/sai mã băm.

## Tab Kiểm chữ ký
Chọn thư mục; app kiểm mọi `.sig` bằng khoá công khai. Không cần mật khẩu.

## Tab Ký bộ cài Windows
Dùng lại công cụ cũ (`../ky-windows`, mở Terminal). Chứng thư tự tạo **không** giúp Smart App Control tin bộ cài.

## Tab Sao lưu
**Sao lưu** gói mọi khoá của máy này vào `DhammaWare-khoa-<ngày>.dwkey` (mã hoá bằng mật khẩu sao lưu). Chép ra hai nơi. **Thử khôi phục** phải đạt thì mới coi là đã sao lưu. Thử khôi phục cần các khoá cùng mật khẩu kho; khuyến nghị dùng một mật khẩu kho cho mọi khoá trên một máy.

## Thử mã
`python3 -I tools/release/ky/test_dw_sign.py` và `python3 -I tools/release/ky/test_dw_app.py`.
