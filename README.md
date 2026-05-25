# fcitx5-clipboardhistory

Addon Fcitx5 quản lý **lịch sử clipboard** với điều hướng bằng phím rõ ràng hơn module clipboard mặc định.

## Tính năng

- Tự ghi nhận nội dung text khi bạn copy (qua module `xcb` trên X11 / XWayland).
- **Lưu / tải** lịch sử ra đĩa (`~/.local/share/fcitx5/clipboardhistory/history.txt`), bật/tắt trong cấu hình.
- Gọi danh sách bằng phím tắt (mặc định `Ctrl+Shift+;`).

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
  fcitx5-modules-dev libxcb1-dev libxcb-ewmh-dev cmake pkg-config
```

## Build & cài

Nếu từng chạy cmake với `-DCMAKE_PREFIX_PATH=/tmp/fcitx5prefix`, **xóa thư mục build** trước khi build lại:

```bash
cd /home/xuanhong/FcitxClipboardAddon
./install-local.sh
```

Hoặc cài system-wide:

```bash
rm -rf build
cmake -B build -DCMAKE_INSTALL_PREFIX=/usr
cmake --build build
sudo cmake --install build
```

Sau `install-local.sh`: **đăng xuất / đăng nhập lại** (để áp dụng `FCITX_ADDON_DIRS`), rồi `fcitx5 -r`.

## Không thấy trong Config?

Cài vào `~/.local` thì fcitx5 **không tự tìm** file `.so` — cần `FCITX_ADDON_DIRS` (script đã tạo `~/.config/environment.d/99-fcitx5-clipboardhistory.conf`).

1. Mở **Fcitx5 Config** → tab **Addons** (không phải Input Method).
2. Tìm **Clipboard History** (Module).
3. Vẫn không có → đăng nhập lại, hoặc cài system-wide (`sudo cmake --install build` với `-DCMAKE_INSTALL_PREFIX=/usr`).

## Cấu hình

- **Fcitx5 → Cấu hình → Addons → Clipboard History**
- Hoặc chỉnh `~/.config/fcitx5/conf/clipboardhistory.conf`

Gợi ý: tắt hoặc đổi phím tắt module **Clipboard** gốc (`Ctrl+;`) để tránh trùng.

**Phím không hoạt động?** Bấm hotkey khi con trỏ đang trong ô gõ (browser, editor). Copy vài dòng text trước. Nếu dùng Lotus/bộ gõ khác, cần bản addon mới (trigger chạy *trước* IME). `Shift+Super+V` có thể bị hệ thống chiếm — thử `Ctrl+Shift+;`.

**Lịch sử loạn / mất?** Bản mới: chỉ theo dõi Ctrl+C (không nhét selection/primary vào giữa list), bỏ trùng liên tiếp, ghi file trễ 0.5s + atomic rename, không xóa history khi reload config.

## Wayland thuần

Giám sát clipboard qua `xcb` hoạt động tốt trên X11 và nhiều session XWayland. Trên Wayland thuần không có XWayland, cần bổ sung listener Wayland (chưa có trong bản này) — có thể dùng song song module clipboard gốc của Fcitx5 để thu thập, hoặc báo issue nếu bạn cần.

## Giấy phép

LGPL-2.1-or-later (mã tham khảo từ module clipboard của fcitx5).
