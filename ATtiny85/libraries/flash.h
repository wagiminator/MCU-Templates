// ===================================================================================
// Flash Self-Programming Functions for ATtiny25/45/85                        * v1.0 *
// ===================================================================================
//
// Functions available:
// --------------------
// FLASH_read(addr)         read byte from flash address
// FLASH_read_word(addr)    read 16-bit word from flash address
// FLASH_erasePage(addr)    erase flash page containing address (all bytes 0xFF)
// FLASH_writePage(addr,buf) erase page containing address and write FLASH_PAGE_SIZE
//                          bytes from RAM buffer to it
//
// Notes:
// ------
// - Self-programming must be enabled by the fuse SELFPRGEN (extended fuse 0xFE).
// - Page size is FLASH_PAGE_SIZE (64 bytes). Use a page-aligned area that is not used
//   by the program, e.g.:
//   const uint8_t data[FLASH_PAGE_SIZE] __attribute__((aligned(FLASH_PAGE_SIZE))) PROGMEM;
//   The address is then (uint16_t)data.
// - The CPU halts during erase and write (about 4.5ms each), interrupts are disabled.
// - The flash has an endurance of 10,000 write/erase cycles.
//
// 2026 by Stefan Wagner:   https://github.com/wagiminator

#pragma once

#ifdef __cplusplus
extern "C" {
#endif

#include "system.h"
#include <avr/pgmspace.h>

#define FLASH_PAGE_SIZE           SPM_PAGESIZE
#define FLASH_read(addr)          pgm_read_byte((uint16_t)(addr))
#define FLASH_read_word(addr)     pgm_read_word((uint16_t)(addr))

void FLASH_erasePage(uint16_t addr);
void FLASH_writePage(uint16_t addr, const uint8_t* buf);

#ifdef __cplusplus
}
#endif
