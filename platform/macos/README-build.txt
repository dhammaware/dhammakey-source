Cách dựng thử trên MacBook Pro 2017 (Intel):
  cd ~/dhammakey            # thư mục mã nguồn đã giải nén, có chứa platform/macos
  CMAKE="python3 -m cmake" installer/macos/make-pkg.sh x64
Kết quả: dist-mac/DhammaKey-0.4.0-mac-x64.dmg (chưa ký). Mở .dmg, chạy Cai-dat.command (chuột phải → Mở),
đăng xuất/đăng nhập, rồi thêm DhammaKey ở Cài đặt hệ thống → Bàn phím → Nguồn nhập.
Nếu báo lỗi biên dịch: chép nguyên văn lỗi gửi con.
