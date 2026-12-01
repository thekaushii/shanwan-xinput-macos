#!/bin/zsh
cd "$(dirname "$0")"

echo "===================================================="
echo " ShanWan Redgear to XInput Converter Setup (macOS)  "
echo "===================================================="

# Ensure Homebrew is in PATH on Apple Silicon & Intel Macs
export PATH="/opt/homebrew/bin:/usr/local/bin:$PATH"

if ! command -v brew >/dev/null 2>&1; then
    echo "[-] Homebrew is not installed yet. Installing Homebrew now..."
    /bin/bash -c "$(curl -fsSL https://raw.githubusercontent.com/Homebrew/install/HEAD/install.sh)"
    export PATH="/opt/homebrew/bin:/usr/local/bin:$PATH"
fi

echo "[+] Checking for libusb..."
if ! brew list libusb >/dev/null 2>&1; then
    echo "[+] Installing libusb via Homebrew..."
    brew install libusb
fi

BREW_PREFIX=$(brew --prefix)
echo "[+] Compiling shanwan-xinput using libusb at $BREW_PREFIX..."
clang -Wall -Wextra -O2 -I"$BREW_PREFIX/include" -L"$BREW_PREFIX/lib" -lusb-1.0 -o shanwan-xinput shanwan_xinput.c

if [ $? -ne 0 ]; then
    echo "[-] Compilation failed. Please check the error output above."
    read -k1 "?Press any key to exit..."
    exit 1
fi

echo "[+] Successfully compiled shanwan-xinput!"
echo "[+] Starting controller promoter (enter your Mac password if asked)..."
sudo ./shanwan-xinput
read -k1 "?Press any key to close..."
