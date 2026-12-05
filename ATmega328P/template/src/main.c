// ===================================================================================
// Project:   Example for ATmega8/48/88/168/328 (A/P/PA/PB)
// Version:   v1.0
// Year:      2026
// Author:    Stefan Wagner
// Github:    https://github.com/wagiminator
// EasyEDA:   https://easyeda.com/wagiminator
// License:   http://creativecommons.org/licenses/by-sa/3.0/
// ===================================================================================
//
// Description:
// ------------
// Blink example.
//
// Compilation Instructions:
// -------------------------
// - Make sure GCC toolchain (gcc-avr, avr-libc) and Python3 with avrprog (via pip)
//   are installed. On Linux, the access rights for the programmer must be set
//   (see readme).
// - Connect an ISP programmer (USBasp or USBtinyISP) to the MCU.
// - Run 'make fuses' once (new chips), then 'make flash'.


// ===================================================================================
// Libraries, Definitions and Macros
// ===================================================================================
#include "system.h"             // for system functions
#include "gpio.h"               // for GPIO functions

#define PIN_LED   PB5           // define LED pin

// ===================================================================================
// Main Function
// ===================================================================================
int main (void) {
  // Setup
  CLK_init();                   // set system clock frequency
  PIN_output(PIN_LED);          // set LED pin to output

  // Loop
  while(1) {
    PIN_toggle(PIN_LED);        // toggle LED
    DLY_ms(100);                // wait 100ms
  }
}
