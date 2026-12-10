# DhammaWare Ký số: hướng dẫn ngắn

Một app cho khoá ký bản vá DhammaKey, Sampajañña và ký bộ cài Windows. Chạy trên máy của Sư, **không nối mạng**; khoá bí mật không rời máy, không vào kho, không vào CI, không qua chat hay web.

**Mở:** macOS nhấp đúp `Ky-so.command`; Windows nhấp đúp `Ky-so.bat`. App mở trong trình duyệt (chỉ nghe 127.0.0.1). Lần đầu cần mạng một lần để cài thư viện `cryptography`.

**Nguyên tắc:** ký ở đâu thì sinh khoá ở đó. Không chuyển khoá bí mật giữa Mac và Surface; tệp sao lưu `.dwkey` chỉ để cất.

## Đi theo một đường thẳng (wizard)
Màn đầu hỏi "Sư muốn làm gì?":
1. **Ký bản vá cập nhật**: DhammaKey hoặc Sampajañña.
2. **Ký bộ cài**: bộ cài Windows (.msi), trên máy Surface.

Thanh trên cùng luôn ghi rõ: Việc · Ứng dụng · Máy. App tự biết bước kế và chỉ hiện đúng bước ấy.

**Ký bản vá:** Cất khoá (tự tìm khoá cũ, sinh sẵn mật khẩu, chép ra giấy; chỉ nhận khoá khớp khoá đã công bố nên không phải phát lại bộ cài) → Sao lưu (app tự thử khôi phục, đạt mới đi tiếp) → Chọn thư mục bản vá chưa ký (từ CI; app chặn nếu là của ứng dụng khác) → Kiểm và ký (tệp `.sig` ghi cạnh bản kê, app tự kiểm lại) → Xong (đưa nguyên thư mục cho Claude để đăng).

**Ký bộ cài Windows:** Chứng thư → chọn bộ cài → ký → xong. Chứng thư tự tạo **không** giúp Smart App Control tin bộ cài.

**Việc khác** (chân trang): kiểm chữ ký, xem khoá, khôi phục từ sao lưu khi đổi máy.

## Tên tệp (nhìn tên là biết loại gì)
| Tệp | Tên | Ví dụ |
|---|---|---|
| Thư mục bản vá (từ CI) | `<ứng-dụng>-<hệ>-<chip>` | `dhammakey-mac-arm64` |
| Bản kê vá (trong thư mục) | `patch-<hệ>-<chip>.json` | `patch-mac-arm64.json` |
| Chữ ký bản vá | tên bản kê + `.sig`, nằm cạnh | `patch-mac-arm64.json.sig` |
| Sao lưu khoá | `SaoLuu-KhoaKy_<ứng dụng>_<máy>_<ngày-giờ>.dwkey` | `SaoLuu-KhoaKy_DhammaKey+Sampajanna_Mac_2026-12-09-1430.dwkey` |
| Khoá trong kho (app tự quản) | `<ứng-dụng>.dwk` | `dhammakey.dwk` |
| Khoá cũ chưa khoá mật khẩu | `khoa-bi-mat.txt`, `*.secret` | — |

App nhận diện theo **nội dung**, không theo tên; tên chỉ để mắt người đọc hiểu.

## Thử mã
`python3 -I tools/release/ky/test_dw_sign.py` và `python3 -I tools/release/ky/test_dw_app.py`.
