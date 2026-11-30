# ShanWan Redgear XInput Promoter & Converter for macOS
User-space utility for macOS that promotes ShanWan / Redgear wired controllers into XInput mode via libusb and translates DirectInput HID reports into standard XInput frames.


## Adding Custom Controller Support (Vendor ID & Product ID)

If you have a different variant of a ShanWan or Redgear controller whose USB IDs are not recognized by default, you can easily map it by adding its specific hardware IDs to the source code.

### 1. Find Your Controller's IDs
1. Plug your controller into your Mac.
2. Click the Apple logo ($\apple$) in the top-left corner -> **About This Mac** -> **System Report...**
3. Select **USB** under the Hardware menu on the left.
4. Locate your controller in the device tree and note down its **Vendor ID** (VID) and **Product ID** (PID) (formatted like `0x2563` and `0x0575`).

### 2. Edit `shanwan_xinput.c`
Open the C file in your text editor:
```bash
nano shanwan_xinput.c
