// ===================================================================================
// USB HID Game Controller (Joystick) Functions for ATtiny45/85               * v1.0 *
// ===================================================================================
//
// Functions available:
// --------------------
// JOY_init()               init HID joystick
// JOY_press(b)             press joystick button(s) (bitwise)
// JOY_release(b)           release joystick button(s)
// JOY_stick(x,y)           set joystick position (x,y) [-127...127]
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
#define JOY_init usb_setup                  // init HID joystick
void JOY_press(uint8_t buttons);            // press joystick button(s)
void JOY_release(uint8_t buttons);          // release joystick button(s)
void JOY_stick(int8_t xpos, int8_t ypos);   // set joystick position

#ifdef __cplusplus
}
#endif
