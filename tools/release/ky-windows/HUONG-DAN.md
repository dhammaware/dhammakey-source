# Ký DhammaKey bằng chứng thư tự tạo (Windows)

Dành cho người giữ khoá phát hành (Tổng Biên tập). Khoá do chính máy này sinh, nằm trong `%USERPROFILE%\.dhammaware-ky\`, không vào kho, không vào CI, không gửi cho ai.

## Mỗi lần ký
1. Đặt bộ cài chưa ký (`DhammaKey-….msi`) và `ma-bam.txt` (mã SHA-256 từ nhật ký CI, dạng `mã  tên-tệp`) vào thư mục `dau-vao`. Không đặt thì công cụ tự lấy tệp `DhammaKey-*.msi` hoặc `.exe` mới nhất ở Downloads.
2. Bấm đúp `Ky-DhammaKey.bat`, gõ mật khẩu khoá (gõ không hiện chữ).
3. Thấy `OK 6/6: xong` là xong. Thư mục `tra-ve` mở ra, có tệp đã ký, `ma-bam-sau-ky.txt`, `bien-nhan.txt`, `nhat-ky.txt`.

Lần đầu chưa có khoá: công cụ hỏi đặt mật khẩu rồi tự tạo khoá và chứng thư (RSA 3072, SHA-256, 10 năm). **Ghi mật khẩu giấy và sao lưu thư mục `.dhammaware-ky` ra USB cất riêng**: mất khoá thì phải tạo khoá mới, dấu vân tay đổi.

## Cần biết
- Ký làm **mã băm đổi**. Mã công bố là mã trong `ma-bam-sau-ky.txt`, không phải mã của CI. Đăng bản: `python3 publish_website.py <thư-mục-bộ-cài> <kho-website> --signed <thư-mục-tra-ve>`. Công cụ từ chối bộ cài Windows chưa ký hoặc không khớp mã băm.
- Chứng thư tự tạo **không được Windows tin**: Smart App Control vẫn chặn, SmartScreen vẫn cảnh báo. Chữ ký dùng để phát hiện tệp bị sửa và để ứng dụng ghim dấu vân tay khi kiểm bản cập nhật (chưa làm).
- Không bảo ai nhập chứng thư vào máy.
- Thấy chữ `DỪNG`: không chạy lại nhiều lần, gửi `tra-ve\nhat-ky.txt` cho Claude.

## Cần có
Python 3 (python.org). Lần đầu cần mạng để cài thư viện `cryptography`. Ký bằng `signtool` nếu máy có, không thì PowerShell. Trên Mac hoặc Linux: `osslsigncode` (`brew install osslsigncode`) và chạy `python3 ky_dhammakey.py`.

## App đồ hoạ (macOS, Windows, Linux)

Nhấp đúp `Sign-DhammaKey.command` (macOS) hoặc `Sign-DhammaKey.bat` (Windows). App mở trong trình duyệt, chỉ nghe ở 127.0.0.1, không gửi gì ra mạng. Ba bước tự chuyển: Tạo khoá, Ký, Kết quả.
- Mật khẩu khoá: Sư tự đặt hoặc bấm "Sinh mật khẩu ngẫu nhiên". App không lưu mật khẩu; nó chuyển cho Terminal qua một tệp tạm (quyền 0600) và xoá ngay khi đọc.
- Việc ký thật chạy trong Terminal bằng `ky_dhammakey.py`; app đọc `tra-ve/nhat-ky.txt` để báo kết quả.
- "Sao lưu khoá ra USB": chép tệp khoá (đã mã hoá bằng mật khẩu) ra USB; đổi máy thì "Nhập khoá từ bản sao lưu". Tệp sao lưu dùng chung giữa Mac và Windows.
- Trên Mac cần `osslsigncode` (`brew install osslsigncode`) để ký tệp Windows.
- App không có quyền ghi vào kho Git. Bản đã ký đưa cho Claude mở PR; Sư duyệt trên GitHub.
