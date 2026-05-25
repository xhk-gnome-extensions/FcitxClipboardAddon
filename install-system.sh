#!/bin/sh
set -e
cd "$(dirname "$0")"

rm -rf build
cmake -B build -DCMAKE_INSTALL_PREFIX=/usr
cmake --build build
sudo cmake --install build

# Drop old user-local install so fcitx5 does not load stale .so first.
rm -f "$HOME/.local/lib/fcitx5/clipboardhistory.so"
rm -f "$HOME/.local/share/fcitx5/addon/clipboardhistory.conf"
rm -f "$HOME/.config/environment.d/99-fcitx5-clipboardhistory.conf"

echo ""
echo "Installed (system-wide):"
echo "  /usr/lib/x86_64-linux-gnu/fcitx5/clipboardhistory.so"
echo "  /usr/share/fcitx5/addon/clipboardhistory.conf"
echo ""
echo "Default hotkey: Super+V"
echo "Restart fcitx5:  fcitx5 -r"
