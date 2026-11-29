# Ghi chú cho Claude khi làm việc trên kho DhammaKey

Kho CÔNG KHAI: ai cũng đọc được. Không ghi tên người sáng lập, người phát triển hay thông tin cá nhân ở bất cứ đâu trong kho (mã, tài liệu, thông điệp commit, ghi chú phát hành). Ngoại lệ duy nhất: dòng "Copyright © 2026 Ujudhammo".

## Quy tắc kho (Tổng Biên tập quyết 29/11/2026)
- **Mặc định mọi kho của DhammaWare là công khai.** Kho mới tạo công khai, lịch sử sạch (một commit đầu, không tên riêng, không địa chỉ email cá nhân, không khoá).
- **Kho riêng tư ĐÓNG BĂNG từ 29/11/2026:** không đẩy commit, không tạo nhánh, không gộp, không chạy Actions ở kho riêng tư. Giữ nguyên làm bản lưu, không xoá. Hiện có: `dhammaware/dhammakey` (đã đóng băng), `dhammaware/website` (đang chờ chuyển sang kho công khai mới rồi đóng băng).
- Mọi việc mới làm ở kho công khai. Kho công khai chạy GitHub Actions miễn phí.
- Khoá bí mật, mã API, chứng thư KHÔNG bao giờ vào kho; bản nháp chưa duyệt để ngoài kho (ở tài liệu trong Project).
- Khoá ký bản vá Ed25519 chỉ nằm ở máy Tổng Biên tập; CI và AI không giữ.
- Ngoại lệ (kho riêng tư mới) cần Tổng Biên tập đồng ý từng trường hợp.

## Làm việc
- Trao đổi tiếng Việt, gọi "Sư", xưng "con".
- Mọi thay đổi trên macOS và Windows làm cả hai (và Linux khi có thể); tăng `platform/<hệ>/BUILD` khi mã dùng chung đổi.
- Thay đổi lên website đi qua nhánh xem trước và chờ Tổng Biên tập duyệt.
- Commit có dòng `Tài-khoản: tk1` khi làm bằng tài khoản TK1.
