# ShanWan Redgear XInput Promoter & Converter for macOS
User-space utility for macOS that promotes ShanWan / Redgear wired controllers into XInput mode via libusb and translates DirectInput HID reports into standard XInput frames.

# ShanWan Redgear XInput Converter for macOS

A lightweight, user-space utility for macOS that initializes ShanWan-based wired gamepads and third-party controllers (such as the Redgear Pro) into true XInput mode via `libusb`, translating DirectInput HID reports into standard XInput frames and SDL2 mappings.

NOTE: VIBECODED WITH GEMINI ARGON 4
---

## 🚀 Quick Start Guide

1. Clone or download this repository to your local machine:
```bash
git clone https://github.com/thekaushii/shanwan-xinput-macos.git
cd shanwan-xinput-macos

```


2. Install the required USB communication library via Homebrew:
```bash
brew install libusb pkg-config

```


3. Compile the application using the provided Makefile:
```bash
make

```


4. Plug in your controller and run the converter with administrator privileges (required for macOS to release the default HID driver lock):
```bash
sudo ./shanwan-xinput

```



---

## 🛠️ Adding Custom Controller Support (Vendor ID & Product ID)

If you have a different variant or model of a ShanWan or Redgear controller whose USB hardware IDs are not recognized by default, you can easily map it by adding its specific IDs to the source code array.

### 1. Find Your Controller's IDs

1. Plug your controller into your Mac.
2. Click the Apple logo ($\apple$) in the top-left corner of your screen and select **About This Mac**.
3. Open **System Report...** (or **More Info**).
4. Select **USB** under the Hardware menu in the sidebar.
5. Locate your controller in the device tree and note down its hexadecimal **Vendor ID** (VID) and **Product ID** (PID) (formatted like `0x2563` and `0x0575`).

### 2. Edit `shanwan_xinput.c`

Open the C source file in your terminal using nano:

```bash
nano shanwan_xinput.c

```

Scroll down to the `KNOWN_DEVICES` array near the top of the file and add your custom controller entry (note: currently my personal controller's PID AND VID is entered in the code, you'll have to change that manually):

```c
static const KnownDevice KNOWN_DEVICES[] = {
    // Add your custom controller here:
    {0xYOUR_VID, 0xYOUR_PID, "My Custom Controller Name", true},
    
    // Default supported devices:
    {0x2563, 0x0575, "ShanWan Redgear Wired (DirectInput Mode)", true},
    {0x2563, 0x0526, "ShanWan Redgear Gamepad (HJD-X)", true},
    {0x20bc, 0x5001, "ShanWan Fallback Gamepad", true},
    {0x045e, 0x028e, "ShanWan / Xbox 360 Compatible XInput", false},
};

```

### 3. Rebuild and Test

Save your changes in nano by pressing `Control + O`, hitting `Return`, and exiting with `Control + X`. Then recompile and run your updated utility:

```bash
make clean && make
sudo ./shanwan-xinput

```
