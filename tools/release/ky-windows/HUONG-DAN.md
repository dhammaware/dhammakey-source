# Ký DhammaKey bằng chứng thư tự tạo (Windows)

Dành cho người giữ khoá phát hành (Tổng Biên tập). Khoá do chính máy này sinh, nằm trong `%USERPROFILE%\.dhammaware-ky\`, không vào kho, không vào CI, không gửi cho ai.

## Mỗi lần ký
1. Đặt bộ cài chưa ký (`DhammaKey-….msi`) và `ma-bam.txt` (mã SHA-256 từ nhật ký CI, dạng `mã  tên-tệp`) vào thư mục `dau-vao`. Không đặt thì công cụ tự lấy tệp `DhammaKey-*.msi` hoặc `.exe` mới nhất ở Downloads.
2. Bấm đúp `Ky-DhammaKey.bat`, gõ mật khẩu khoá (gõ không hiện chữ).
3. Thấy `OK 6/6: xong` là xong. Thư mục `tra-ve` mở ra, có tệp đã ký, `ma-bam-sau-ky.txt`, `bien-nhan.txt`, `nhat-ky.txt`.

Lần đầu chưa có khoá: công cụ hỏi đặt mật khẩu rồi tự tạo khoá và chứng thư (RSA 3072, SHA-256, 10 năm). **Ghi mật khẩu giấy và sao lưu thư mục `.dhammaware-ky` ra USB cất riêng**: mất khoá thì phải tạo khoá mới, dấu vân tay đổi.

## Cần biết
- Ký làm **mã băm đổi**. Mã công bố là mã trong `ma-bam-sau-ky.txt`, không phải mã của CI. Công cụ đăng bản (`publish_website.py`) phải lấy tệp đã ký trong `tra-ve`.
- Chứng thư tự tạo **không được Windows tin**: Smart App Control vẫn chặn, SmartScreen vẫn cảnh báo. Chữ ký dùng để phát hiện tệp bị sửa và để ứng dụng ghim dấu vân tay khi kiểm bản cập nhật (chưa làm).
- Không bảo ai nhập chứng thư vào máy.
- Thấy chữ `DỪNG`: không chạy lại nhiều lần, gửi `tra-ve\nhat-ky.txt` cho Claude.

## Cần có
Python 3 (python.org). Lần đầu cần mạng để cài thư viện `cryptography`. Ký bằng `signtool` nếu máy có, không thì PowerShell. Trên Mac hoặc Linux: `osslsigncode` (`brew install osslsigncode`) và chạy `python3 ky_dhammakey.py`.
