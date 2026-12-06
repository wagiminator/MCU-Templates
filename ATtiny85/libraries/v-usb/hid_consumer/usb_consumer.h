// ===================================================================================
// USB HID Consumer Media Keyboard Device Functions for ATtiny45/85           * v1.0 *
// ===================================================================================
//
// Functions available:
// --------------------
// CON_init()               init HID consumer device
// CON_press(k)             press a consumer/multimedia key (see below)
// CON_release()            release consumer/multimedia key
// CON_type(k)              press and release a consumer/multimedia key
//
// Notes:
// -------
// - The report is sent with the next USB poll (watchdog interrupt, every 16ms) after
//   it has changed. The type functions wait until the host has fetched the report.
// - Copy all files of this folder (including usb_handler.S) into the src folder and
//   set the USB pins in config.h. F_CPU must be 16.5MHz or 16MHz (PLL
//   clock, the RC oscillator is calibrated by the library) or 12MHz/20MHz (crystal).
// - Uses V-USB (GNU GPL v2/v3), see usb_handler.h.
//
// 2026 by Stefan Wagner:   https://github.com/wagiminator

#pragma once

#ifdef __cplusplus
extern "C" {
#endif

#include <stdint.h>
#include "usb_handler.h"

// Functions
#define CON_init usb_setup                  // init HID consumer device
void CON_press(uint16_t key);                // press a consumer key on keyboard
void CON_release(void);                     // release consumer key on keyboard
void CON_type(uint16_t key);                // press and release a consumer key

// Consumer Keyboard Keycodes
#define CON_SYS_POWER           0x30
#define CON_SYS_RESET           0x31
#define CON_SYS_SLEEP           0x32

#define CON_VOL_MUTE            0xE2
#define CON_VOL_UP              0xE9
#define CON_VOL_DOWN            0xEA

#define CON_MEDIA_PLAY          0xB0
#define CON_MEDIA_PAUSE         0xB1
#define CON_MEDIA_RECORD        0xB2
#define CON_MEDIA_FORWARD       0xB3
#define CON_MEDIA_REWIND        0xB4
#define CON_MEDIA_NEXT          0xB5
#define CON_MEDIA_PREV          0xB6
#define CON_MEDIA_STOP          0xB7
#define CON_MEDIA_EJECT         0xB8
#define CON_MEDIA_RANDOM        0xB9

#define CON_MENU                0x40
#define CON_MENU_PICK           0x41
#define CON_MENU_UP             0x42
#define CON_MENU_DOWN           0x43
#define CON_MENU_LEFT           0x44
#define CON_MENU_RIGHT          0x45
#define CON_MENU_ESCAPE         0x46
#define CON_MENU_INCR           0x47
#define CON_MENU_DECR           0x48

#ifdef __cplusplus
}
#endif
