# fcitx5-clipboardhistory

Addon Fcitx5 quản lý **lịch sử clipboard** với điều hướng bằng phím rõ ràng hơn module clipboard mặc định.

## Tính năng

- Tự ghi nhận nội dung text khi bạn copy (đồng bộ từ module **Clipboard** gốc của Fcitx5 — cần **bật** addon đó).
- **Lưu / tải** lịch sử ra đĩa (`~/.local/share/fcitx5/clipboardhistory/history.txt`), bật/tắt trong cấu hình.
- Gọi danh sách bằng phím tắt (mặc định `Super+V`).

### Phím khi đang chọn mục

| Phím | Hành động |
|------|-----------|
| `↑` / `↓` | Di chuyển lên / xuống |
| `Space` | **Mục tiếp theo** (không dán ngay) |
| `Enter` | Dán mục đang chọn |
| `1` … `0` | Chọn nhanh theo số |
| `Esc` | Hủy |
| `Backspace` / `Delete` | Xóa toàn bộ lịch sử |

Khác với clipboard mặc định của Fcitx5: **`Space` chỉ chuyển mục**, **`Enter` mới dán**.

## Yêu cầu

```bash
sudo apt install libfcitx5core-dev libfcitx5utils-dev libfcitx5config-dev \
  fcitx5-modules-dev cmake pkg-config
```

## Build & cài (system-wide — khuyên dùng)

```bash
./install-system.sh
fcitx5 -r
```

Hoặc thủ công:

```bash
rm -rf build
cmake -B build -DCMAKE_INSTALL_PREFIX=/usr
cmake --build build
sudo cmake --install build
fcitx5 -r
```

Cài vào `/usr` — **không cần** `FCITX_ADDON_DIRS` hay file `environment.d`.

Nếu trước đó chạy `install-local.sh`, xóa bản cũ trong `~/.local` (script `install-system.sh` tự xóa).

## Cấu hình

- **Fcitx5 → Cấu hình → Addons → Clipboard History**
- Hoặc chỉnh `~/.config/fcitx5/conf/clipboardhistory.conf`

Gợi ý: tắt hoặc đổi phím tắt module **Clipboard** gốc (`Ctrl+;`) để tránh trùng.

**Phím không hoạt động?** Bấm hotkey khi con trỏ đang trong ô gõ. Copy vài dòng text trước. Mặc định `Super+V` — nếu GNOME/KDE đã gán paste, đổi phím trong Config → Addons → Clipboard History.

**Lịch sử loạn / mất?** Bản mới: chỉ Ctrl+C, bỏ trùng, ghi file trễ + atomic rename.

**Ctrl+C / copy “chết”?** File `history.txt` **không** chặn clipboard hệ thống. Thường do addon **Clipboard** Fcitx5 bị tắt, hoặc trùng listener X11 (bản mới chỉ đọc qua module Clipboard). `Super+V` = mở lịch sử, **không** thay Ctrl+V paste.

Nếu lỗi: bật **Addons → Clipboard**, `fcitx5 -r`, hoặc xóa `~/.local/share/fcitx5/clipboardhistory/history.txt`.

## Giấy phép

LGPL-2.1-or-later
