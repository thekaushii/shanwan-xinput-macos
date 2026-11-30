#include <stdio.h>
#include <stdlib.h>
#include <stdint.h>
#include <stdbool.h>
#include <string.h>
#include <unistd.h>
#include <signal.h>
#include <libusb-1.0/libusb.h>

#define XINPUT_GAMEPAD_DPAD_UP        0x0001
#define XINPUT_GAMEPAD_DPAD_DOWN      0x0002
#define XINPUT_GAMEPAD_DPAD_LEFT      0x0004
#define XINPUT_GAMEPAD_DPAD_RIGHT     0x0008
#define XINPUT_GAMEPAD_START          0x0010
#define XINPUT_GAMEPAD_BACK           0x0020
#define XINPUT_GAMEPAD_LEFT_THUMB     0x0040
#define XINPUT_GAMEPAD_RIGHT_THUMB    0x0080
#define XINPUT_GAMEPAD_LEFT_SHOULDER  0x0100
#define XINPUT_GAMEPAD_RIGHT_SHOULDER 0x0200
#define XINPUT_GAMEPAD_GUIDE          0x0400
#define XINPUT_GAMEPAD_A              0x1000
#define XINPUT_GAMEPAD_B              0x2000
#define XINPUT_GAMEPAD_X              0x4000
#define XINPUT_GAMEPAD_Y              0x8000

typedef struct {
    uint16_t wButtons;
    uint8_t  bLeftTrigger;
    uint8_t  bRightTrigger;
    int16_t  sThumbLX;
    int16_t  sThumbLY;
    int16_t  sThumbRX;
    int16_t  sThumbRY;
} XINPUT_GAMEPAD;

typedef struct {
    uint16_t vid;
    uint16_t pid;
    const char *name;
    bool is_dinput_mode;
} KnownDevice;

static const KnownDevice KNOWN_DEVICES[] = {
    {0x2563, 0x0581, "My Redgear Custom Controller", true},
    {0x2563, 0x0575, "ShanWan Redgear Wired (DirectInput Mode)", true},
    {0x2563, 0x0526, "ShanWan Redgear Gamepad (HJD-X)", true},
    {0x20bc, 0x5001, "ShanWan Fallback Gamepad", true},
    {0x045e, 0x028e, "ShanWan / Xbox 360 Compatible XInput", false},
};

static volatile sig_atomic_t keep_running = 1;

void handle_sigint(int sig) {
    (void)sig;
    keep_running = 0;
}

static inline int16_t scale_axis_u8_to_i16(uint8_t val, bool invert) {
    int32_t centered = (int32_t)val - 128;
    if (invert) centered = -centered;
    int32_t scaled = centered * 256;
    if (scaled > 32767) scaled = 32767;
    if (scaled < -32768) scaled = -32768;
    return (int16_t)scaled;
}

int send_xinput_promotion_sequence(libusb_device_handle *handle, uint8_t ep_out) {
    int transferred = 0;
    uint8_t power_on[]    = {0x05, 0x20, 0x00, 0x01, 0x00};
    uint8_t led_on[]      = {0x0a, 0x20, 0x00, 0x03, 0x00, 0x01, 0x14};
    uint8_t auth_done[]   = {0x06, 0x20, 0x00, 0x02, 0x01, 0x00};
    uint8_t xbox360_led1[] = {0x01, 0x03, 0x06};

    libusb_interrupt_transfer(handle, ep_out, power_on, sizeof(power_on), &transferred, 200);
    usleep(10000);
    libusb_interrupt_transfer(handle, ep_out, led_on, sizeof(led_on), &transferred, 200);
    usleep(10000);
    libusb_interrupt_transfer(handle, ep_out, auth_done, sizeof(auth_done), &transferred, 200);
    usleep(10000);
    libusb_interrupt_transfer(handle, ep_out, xbox360_led1, sizeof(xbox360_led1), &transferred, 200);

    printf("[+] Sent XInput promotion and LED initialization handshake.\n");
    return 0;
}

bool parse_to_xinput(const uint8_t *buf, int len, bool is_dinput, XINPUT_GAMEPAD *out) {
    memset(out, 0, sizeof(XINPUT_GAMEPAD));

    if (!is_dinput && len >= 20 && buf[0] == 0x00 && buf[1] == 0x14) {
        out->wButtons      = (uint16_t)(buf[2] | (buf[3] << 8));
        out->bLeftTrigger  = buf[4];
        out->bRightTrigger = buf[5];
        out->sThumbLX      = (int16_t)(buf[6]  | (buf[7] << 8));
        out->sThumbLY      = (int16_t)(buf[8]  | (buf[9] << 8));
        out->sThumbRX      = (int16_t)(buf[10] | (buf[11] << 8));
        out->sThumbRY      = (int16_t)(buf[12] | (buf[13] << 8));
        return true;
    }

    if (len >= 8) {
        uint8_t b0 = buf[0];
        uint8_t b1 = buf[1];
        uint8_t hat = buf[2] & 0x0F;

        if (b0 & 0x01) out->wButtons |= XINPUT_GAMEPAD_Y;
        if (b0 & 0x02) out->wButtons |= XINPUT_GAMEPAD_B;
        if (b0 & 0x04) out->wButtons |= XINPUT_GAMEPAD_A;
        if (b0 & 0x08) out->wButtons |= XINPUT_GAMEPAD_X;
        if (b0 & 0x10) out->wButtons |= XINPUT_GAMEPAD_LEFT_SHOULDER;
        if (b0 & 0x20) out->wButtons |= XINPUT_GAMEPAD_RIGHT_SHOULDER;

        out->bLeftTrigger  = (b0 & 0x40) ? 255 : 0;
        out->bRightTrigger = (b0 & 0x80) ? 255 : 0;

        if (b1 & 0x01) out->wButtons |= XINPUT_GAMEPAD_BACK;
        if (b1 & 0x02) out->wButtons |= XINPUT_GAMEPAD_START;
        if (b1 & 0x04) out->wButtons |= XINPUT_GAMEPAD_LEFT_THUMB;
        if (b1 & 0x08) out->wButtons |= XINPUT_GAMEPAD_RIGHT_THUMB;
        if (b1 & 0x10) out->wButtons |= XINPUT_GAMEPAD_GUIDE;

        if (hat == 0 || hat == 1 || hat == 7) out->wButtons |= XINPUT_GAMEPAD_DPAD_UP;
        if (hat >= 1 && hat <= 3)             out->wButtons |= XINPUT_GAMEPAD_DPAD_RIGHT;
        if (hat >= 3 && hat <= 5)             out->wButtons |= XINPUT_GAMEPAD_DPAD_DOWN;
        if (hat >= 5 && hat <= 7)             out->wButtons |= XINPUT_GAMEPAD_DPAD_LEFT;

        out->sThumbLX = scale_axis_u8_to_i16(buf[3], false);
        out->sThumbLY = scale_axis_u8_to_i16(buf[4], true);
        out->sThumbRX = scale_axis_u8_to_i16(buf[5], false);
        out->sThumbRY = scale_axis_u8_to_i16(buf[6], true);
        return true;
    }

    return false;
}

void print_sdl_config(void) {
    printf("\n=== macOS SDL2 XInput Environment Configuration ===\n");
    printf("Add this line to ~/.zshrc or your game launcher environment variables:\n\n");
    printf("export SDL_GAMECONTROLLERCONFIG=\"03000000632500007505000000010000,ShanWan Redgear XInput,a:b2,b:b1,x:b3,y:b0,back:b8,guide:b12,start:b9,leftstick:b10,rightstick:b11,leftshoulder:b4,rightshoulder:b5,dpup:h0.1,dpdown:h0.4,dpleft:h0.8,dpright:h0.2,leftx:a0,lefty:a1,rightx:a2,righty:a3,lefttrigger:b6,righttrigger:b7,platform:Mac OS X;\"\n\n");
}

int main(void) {
    signal(SIGINT, handle_sigint);
    libusb_context *ctx = NULL;

    if (libusb_init(&ctx) < 0) {
        fprintf(stderr, "[-] Failed to initialize libusb.\n");
        return 1;
    }

    libusb_device_handle *handle = NULL;
    const KnownDevice *matched = NULL;

    for (size_t i = 0; i < sizeof(KNOWN_DEVICES) / sizeof(KNOWN_DEVICES[0]); i++) {
        handle = libusb_open_device_with_vid_pid(ctx, KNOWN_DEVICES[i].vid, KNOWN_DEVICES[i].pid);
        if (handle != NULL) {
            matched = &KNOWN_DEVICES[i];
            break;
        }
    }

    print_sdl_config();

    if (!handle) {
        printf("[-] No ShanWan / Redgear controller detected on USB.\n");
        printf("    Tip: Hold the Home button for 5 seconds to toggle XInput/DInput mode and retry.\n");
        libusb_exit(ctx);
        return 1;
    }

    printf("[+] Connected to: %s (VID: 0x%04x, PID: 0x%04x)\n",
           matched->name, matched->vid, matched->pid);

    libusb_set_auto_detach_kernel_driver(handle, 1);
    if (libusb_claim_interface(handle, 0) < 0) {
        fprintf(stderr, "[-] Could not claim USB interface 0 (try running with sudo if macOS HID seized it).\n");
    }

    send_xinput_promotion_sequence(handle, 0x02);
    send_xinput_promotion_sequence(handle, 0x01);

    printf("[+] Streaming converted XInput frames (Press Ctrl+C to stop)...\n");

    uint8_t buffer[64];
    XINPUT_GAMEPAD pad;

    while (keep_running) {
        int transferred = 0;
        int res = libusb_interrupt_transfer(handle, 0x81, buffer, sizeof(buffer), &transferred, 100);
        if (res == 0 && transferred > 0) {
            if (parse_to_xinput(buffer, transferred, matched->is_dinput_mode, &pad)) {
                printf("\r[XInput] Buttons: 0x%04X | LT: %3u RT: %3u | L:(%6d,%6d) R:(%6d,%6d)   ",
                       pad.wButtons, pad.bLeftTrigger, pad.bRightTrigger,
                       pad.sThumbLX, pad.sThumbLY, pad.sThumbRX, pad.sThumbRY);
                fflush(stdout);
            }
        }
    }

    printf("\n[+] Releasing controller interface.\n");
    libusb_release_interface(handle, 0);
    libusb_close(handle);
    libusb_exit(ctx);
    return 0;
}
