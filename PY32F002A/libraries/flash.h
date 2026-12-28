// ===================================================================================
// Basic FLASH Functions for PY32F002A, PY32F003 and PY32F030                 * v1.0 *
// ===================================================================================
//
// Functions available:
// --------------------
// FLASH_unlock()           Unlock FLASH (remove write protection)
// FLASH_lock()             Lock FLASH (set write protection)
// FLASH_locked()           Check if FLASH is locked (write protected)
//
// FLASH_read(a)            Read 32-bit word from FLASH address (a)
// FLASH_PAGE_erase(a)      Erase FLASH page (128 bytes) containing address (a)
// FLASH_SECTOR_erase(a)    Erase FLASH sector (4096 bytes) containing address (a)
// FLASH_PAGE_write(a, buf) Write page buffer (*buf, 32 words) to page address (a)
// FLASH_error()            Check if last operation caused an error (write protection)
//
// FLASH_END_erase()        Erase last page of FLASH (128 bytes)
// FLASH_END_read(a)        Read 32-bit word from FLASH END offset (a = 0..124)
// FLASH_END_write(buf)     Write page buffer (*buf, 32 words) to last page of FLASH
//
// Notes:
// ------
// - The FLASH must be unlocked prior to writing or erasing. FLASH areas must be
//   erased before being overwritten.
// - The FLASH can only be written page by page (32 words at once).
// - FLASH_unlock() sets the program and erase timing according to the frequency of the
//   HSI, which clocks the FLASH programming (reference manual, table 4-2).
// - Interrupts are disabled during erasing and writing, the functions for this run in
//   RAM.
// - The END functions use the last page of the FLASH (FLASH_SIZE, set below), so they
//   can be used to store user data without affecting the firmware code (if there is
//   enough space left). The offset (a) is counted from the start of the last page.
//
// 2026 by Stefan Wagner:   https://github.com/wagiminator

#pragma once

#ifdef __cplusplus
extern "C" {
#endif

#include "system.h"

// FLASH parameters
#define FLASH_SIZE          (20*1024)   // FLASH size in bytes (PY32F002Ax5: 20KB, x6: 32KB)
#define FLASH_PAGE_SIZE     128         // FLASH page size in bytes (write/erase unit)
#define FLASH_SECTOR_SIZE   4096        // FLASH sector size in bytes

// FLASH macros
#define FLASH_KEY_1         0x45670123
#define FLASH_KEY_2         0xCDEF89AB
#define FLASH_END_ADDR      (FLASH_BASE + FLASH_SIZE)

#define FLASH_lock()        (FLASH->CR |= FLASH_CR_LOCK)
#define FLASH_locked()      (FLASH->CR & FLASH_CR_LOCK)
#define FLASH_error()       (FLASH->SR & FLASH_SR_WRPERR)
#define FLASH_read(a)       (*(__IO uint32_t*)(a))

#define FLASH_END_erase()   FLASH_PAGE_erase(FLASH_END_ADDR - FLASH_PAGE_SIZE)
#define FLASH_END_read(a)   FLASH_read(FLASH_END_ADDR - FLASH_PAGE_SIZE + (a))
#define FLASH_END_write(b)  FLASH_PAGE_write(FLASH_END_ADDR - FLASH_PAGE_SIZE, b)

// FLASH functions
void FLASH_unlock(void);
void FLASH_PAGE_erase(uint32_t addr);
void FLASH_SECTOR_erase(uint32_t addr);
void FLASH_PAGE_write(uint32_t addr, const uint32_t* buf);

#ifdef __cplusplus
};
#endif
