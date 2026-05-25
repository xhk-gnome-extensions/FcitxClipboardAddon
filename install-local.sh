#!/bin/sh
set -e
cd "$(dirname "$0")"

PREFIX="${PREFIX:-$HOME/.local}"
ADDON_LIB_DIR="$PREFIX/lib/fcitx5"
SYSTEM_ADDON_DIR="/usr/lib/x86_64-linux-gnu/fcitx5"

rm -rf build
cmake -B build -DCMAKE_INSTALL_PREFIX="$PREFIX"
cmake --build build
cmake --install build

ENV_FILE="$HOME/.config/environment.d/99-fcitx5-clipboardhistory.conf"
mkdir -p "$HOME/.config/environment.d"
cat >"$ENV_FILE" <<EOF
# Required so fcitx5 finds clipboardhistory.so in ~/.local
FCITX_ADDON_DIRS=${ADDON_LIB_DIR}:${SYSTEM_ADDON_DIR}
EOF

echo ""
echo "Installed:"
echo "  ${ADDON_LIB_DIR}/clipboardhistory.so"
echo "  ${PREFIX}/share/fcitx5/addon/clipboardhistory.conf"
echo "  ${ENV_FILE}"
echo ""
echo "Next steps:"
echo "  1. Log out and log in (or reboot) so FCITX_ADDON_DIRS is applied."
echo "  2. Restart fcitx5:  fcitx5 -r"
echo "  3. Open Fcitx5 Config -> tab Addons (not Input Method)."
echo "     Look for 'Clipboard History' (Module)."
echo "  4. Default hotkey: Ctrl+Shift+;"
echo ""
echo "Or install system-wide (no env file needed):"
echo "  rm -rf build && cmake -B build -DCMAKE_INSTALL_PREFIX=/usr"
echo "  cmake --build build && sudo cmake --install build"
