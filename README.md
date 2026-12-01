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

### This happens because your controller is successfully sending raw USB signals to your Mac, but games (which use standard input frameworks like SDL, Steam Input, or macOS `GCController`) do not automatically know how to map those specific button numbers and thumbstick axes to an Xbox layout without an **SDL game controller mapping string**.

To fix this so games pick up your inputs properly, you need to expose your custom SDL configuration string to your games or game launcher.

1. **Configure the SDL Environment Variable:**
Open your terminal and export the SDL mapping string so that any game or app using SDL2/SDL3 (like Steam, emulators, or native Mac games) recognizes your controller instantly:

```bash
export SDL_GAMECONTROLLERCONFIG="03000000632500007505000000010000,ShanWan Redgear XInput,a:b2,b:b1,x:b3,y:b0,back:b8,guide:b12,start:b9,leftstick:b10,rightstick:b11,leftshoulder:b4,rightshoulder:b5,dpup:h0.1,dpdown:h0.4,dpleft:h0.8,dpright:h0.2,leftx:a0,lefty:a1,rightx:a2,righty:a3,lefttrigger:b6,righttrigger:b7,platform:Mac OS X;"

```

*Verification:* Run `echo $SDL_GAMECONTROLLERCONFIG` in Terminal and ensure it prints out the full configuration string starting with `03000000...`.


2. **Make the Mapping Permanent:**
To ensure games pick up the controller every time without you having to retype that command, add it to your shell profile:

```bash
echo 'export SDL_GAMECONTROLLERCONFIG="03000000632500007505000000010000,ShanWan Redgear XInput,a:b2,b:b1,x:b3,y:b0,back:b8,guide:b12,start:b9,leftstick:b10,rightstick:b11,leftshoulder:b4,rightshoulder:b5,dpup:h0.1,dpdown:h0.4,dpleft:h0.8,dpright:h0.2,leftx:a0,lefty:a1,rightx:a2,righty:a3,lefttrigger:b6,righttrigger:b7,platform:Mac OS X;"' >> ~/.zshrc

```

*Verification:* Restart your Terminal app, run `echo $SDL_GAMECONTROLLERCONFIG`, and confirm the mapping string is still there.


3. **Run Your Game Alongside the Converter:**
Leave your converter tool running in the terminal (`sudo ./shanwan-xinput`), and launch your game or compatibility layer (like Steam, Whisky, or CrossOver) right after.
*Verification:* Open your game's controller settings menu; it should now highlight an active "Xbox 360 Controller" or "ShanWan Redgear XInput" gamepad and respond to your button presses.

**now, steam should be able to recognize the converted controller strokes**
