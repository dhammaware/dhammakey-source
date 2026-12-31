# DhammaKey

Bộ gõ tiếng Việt, Pāli và Sanskrit cho Windows, macOS và Linux; thành viên của DhammaWare. Gõ tiếng Hoa đang ở bản Beta.

A Vietnamese, Pāli and Sanskrit input method for Windows, macOS and Linux. Chinese input is in Beta.

- Tải về / Download: https://dhammaware.org/#software
- Cách dùng / How to use: https://dhammaware.org/#usage

## Cách gõ

| Kiểu gõ | Ví dụ |
|---|---|
| **Telex** (mặc định) | `tieengs vieetj` → tiếng việt · `dduwowngf` → đường |
| **VNI** | `tie61ng vie65t` → tiếng việt |
| **VIQR** | `vie^.t` → việt |
| **Pali Velthuis** | `nibbaana` → nibbāna · `sa"ngha` → saṅgha · `~naa.na` → ñāṇa |

### Pali trong lúc gõ tiếng Việt: Alt (trái hoặc phải)

| Alt + | a | i | u | m | n | k | j | t | d | l |
|---|---|---|---|---|---|---|---|---|---|---|
| ra chữ | ā | ī | ū | ṃ | ṇ | ṅ | ñ | ṭ | ḍ | ḷ |

Thêm cho Sanskrit: Alt + s → ṣ, c → ś, r → ṛ, h → ḥ. Giữ Shift để ra chữ hoa (Alt + Shift + a → Ā). Alt trái dùng được từ 10/12/2026 (Windows, Linux; macOS vốn nhận cả hai phím Option).

Mỗi chữ có một phím riêng nên gõ được chữ kép như puṇṇa, puñña, satipaṭṭhāna.

### Gõ Pali không dấu vẫn giữ nguyên

Khi một từ không phải là âm tiết tiếng Việt, bộ gõ tự trả lại đúng các phím đã gõ: buddha, dhamma, majjhima, vipassana, sutta, bhante. Chữ tiếng Anh cũng vậy (missing, were).

### Phím tắt

| Phím | Tác dụng |
|---|---|
| `Ctrl` + `` ` `` | Bật / tắt tiếng Việt |
| `Ctrl` + `Shift` + `P` | Bật / tắt chế độ Pali Velthuis |

Các tuỳ chọn khác nằm trong ứng dụng Cài đặt DhammaKey.

## Biên dịch

```bash
# Lõi và kiểm thử (Linux, macOS, Windows)
cmake -S . -B build && cmake --build build
./build/dk_tests                       # chạy kiểm thử
./build/dkdemo telex "tieengs vieetj"  # gõ thử
```

**Bộ cài:** GitHub Actions dựng bộ cài cho từng hệ (`.github/workflows/`).

## Cấu trúc thư mục

```
core/        Lõi C++17, dùng chung cho mọi nền tảng
  include/dhammakey.h   C API cho các lớp vỏ
  src/vn.*              Bảng nguyên âm, vị trí đặt dấu, kiểm tra âm tiết tiếng Việt
  src/pali.*            Bảng phím AltGr, kiểu gõ Velthuis
  src/engine.*          Xử lý Telex, VNI, VIQR, khôi phục từ, xoá lùi
  tests/                Kiểm thử tự động
settings/           Ứng dụng Cài đặt (Qt), dùng chung
platform/macos/     Bộ gõ cho macOS
platform/linux/     Bộ gõ IBus cho Linux
platform/windows/   Bộ gõ TSF (DLL COM)
  res/tray/             Tray icon (Latinh + bản địa, thanh tác vụ sáng/tối), mã trong resource.h
installer/windows/  Bộ cài MSI (WiX)
tools/              dkdemo (gõ thử), roundtrip.py (thử cả đoạn văn)
  tray/                 make_tray.py: sinh lại bộ tray icon từ font
```

## Bản quyền và giấy phép

Copyright © 2026 Devamanussānaṃ · DhammaKey là một dự án của DhammaWare — https://dhammaware.org

Mã nguồn được **công khai để học hỏi và dùng phi thương mại** theo giấy phép
[PolyForm Noncommercial 1.0.0](LICENSE) (bản dịch tham khảo: [LICENSE.vi.md](LICENSE.vi.md)).
Cá nhân, chùa, trường học, tổ chức từ thiện được dùng, sửa và chia sẻ tự do;
**nghiêm cấm bán, cho thuê hoặc đưa vào sản phẩm, dịch vụ thu phí.**

- Mỗi tệp mã có tiêu đề SPDX ở đầu tệp; tệp không ghi chú thích được (ảnh, biểu tượng, tài liệu) khai trong `REUSE.toml`.
- Thành phần bên thứ ba (Qt, VC++ runtime, phông chữ dùng vẽ tray icon) giữ giấy phép riêng: xem `THIRD-PARTY-NOTICES.txt` và thư mục `LICENSES/`.

