# Ghi chú cho Claude khi làm việc trên kho DhammaKey

Kho CÔNG KHAI: ai cũng đọc được. Không ghi tên người sáng lập, người phát triển hay thông tin cá nhân ở bất cứ đâu trong kho (mã, tài liệu, thông điệp commit, ghi chú phát hành). Ngoại lệ duy nhất: dòng "Copyright © 2026 Devamanussānaṃ".

## Quy tắc kho (Tổng Biên tập quyết 29/11/2026)
- **Mặc định mọi kho của DhammaWare là công khai.** Kho mới tạo công khai, lịch sử sạch (một commit đầu, không tên riêng, không địa chỉ email cá nhân, không khoá).
- **Kho riêng tư ĐÓNG BĂNG từ 29/11/2026:** không đẩy commit, không tạo nhánh, không gộp, không chạy Actions ở kho riêng tư. Giữ nguyên làm bản lưu, không xoá. Hiện có: `dhammaware/dhammakey` (đã đóng băng), `dhammaware/website` (đang chờ chuyển sang kho công khai mới rồi đóng băng).
- Mọi việc mới làm ở kho công khai. Kho công khai chạy GitHub Actions miễn phí.
- Khoá bí mật, mã API, chứng thư KHÔNG bao giờ vào kho; bản nháp chưa duyệt để ngoài kho (ở tài liệu trong Project).
- Khoá ký bản vá Ed25519 chỉ nằm ở máy Tổng Biên tập; CI và AI không giữ.
- Ngoại lệ (kho riêng tư mới) cần Tổng Biên tập đồng ý từng trường hợp.

## Làm việc
- Trao đổi tiếng Việt, gọi "Sư", xưng "con".
- Mọi thay đổi trên macOS và Windows làm cả hai (và Linux khi có thể).
- Số bản dựng do quy trình TỰ ĐẶT, không ai đặt tay (Tổng Biên tập dặn 03/12/2026: "nền tảng nào không có sửa chữa thì không đưa lên, thì nó làm gì cần đánh số"). `platform/<hệ>/BUILD` là số ĐÃ PHÁT HÀNH; PR không sửa tệp này (job `pham-vi` báo lỗi nếu sửa), trừ PR ghi số sau khi đăng: BUILD tăng đúng 1 và cùng PR ghi số ấy, kèm commit, vào `tools/release/da-phat-hanh.json`. Mã của một hệ = thư mục riêng, bộ cài của hệ, cộng `core`, `settings`, `CMakeLists.txt` gốc (không tính tệp thử, tài liệu). Khi chạy tay workflow, `tools/release/pham_vi.py release` so với commit đã phát hành gần nhất (`tools/release/da-phat-hanh.json`, chưa có thì commit cuối sửa BUILD): hệ có thay đổi dựng với số BUILD + 1, hệ không đổi thì không dựng, không đưa lên. `release-bundle` để sẵn `ghi-so/<hệ>.BUILD` và `ghi-so/da-phat-hanh.json`; sau khi đăng, phiên phát hành chép hai thứ ấy vào kho bằng một PR. Linux cũng đánh số: gói tên `DhammaKey-<x.y.z.B>-linux-…`.
- Dựng tự động, chỉ dựng phần có thay đổi (Tổng Biên tập nhắc lần hai 03/12/2026; docs `luat/dung-ban-tu-dong.md`): đơn vị là từng bộ cài (windows, mac-x64, mac-arm64, linux); không đổi thì không dựng; cùng mã nguồn đã dựng thì CI dùng lại bản ấy; `release-bundle` gom hệ đủ chip, hệ thiếu chờ lần sau. Không chọn hệ bằng tay, không mở PR để vá phạm vi từng lần: dựng thừa hay thiếu thì sửa `PATHS`/`UNITS` trong `pham_vi.py`. Ô `tat_ca`, `bo_qua_ban_san` chỉ dùng khi Sư bảo. Lượt hỏng thì chạy workflow mới, đừng bấm "Re-run all jobs": chạy lại cả lượt sẽ xoá artifact của lượt cũ, nên không dùng lại được.
- Quy ước phát hành (Tổng Biên tập chốt 28/12/2026): DhammaKey đã chạy ổn định, nên có tính năng mới là đăng lên website luôn, không giữ lại chờ lâu. Tính năng chưa có người thử thực tế thì gắn nhãn "Beta" rõ ràng trên trang Tải về và trong ứng dụng (áp dụng ngay cho gõ tiếng Hoa khi xong Pha 4–5). Khi đăng bản mới, GIỮ liên kết tải của vài phiên bản trước trên web, không gỡ, để người cần quay lại bản cũ vẫn có (công cụ đăng không xoá thư mục `download/dhammakey/<phiên bản>/` cũ; tệp đã đăng không bao giờ thay). Số bản dựng vẫn do quy trình tự đặt.
- Ứng dụng gửi nhãn `DhammaKey/<x.y.z.B> (<hệ> <đời>; <chip>; <tuan|ngay|tay>)` khi kết nối (`settings/net.h`), để đếm số máy theo loại (Tổng Biên tập quyết 03/12/2026, ghi ở Chính sách bảo mật mục 3). Không thêm gì có thể nhận ra người dùng hay máy (mã máy, tên máy, tên tài khoản).
- Thay đổi lên website đi qua nhánh xem trước và chờ Tổng Biên tập duyệt.
- Commit có dòng `Tài-khoản: tk1` khi làm bằng tài khoản TK1.
