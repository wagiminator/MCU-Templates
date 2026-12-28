// ===================================================================================
// Basic FLASH Functions for STM32L0xx                                        * v1.0 *
// ===================================================================================
//
// Functions available:
// --------------------
// FLASH_unlock()           Unlock FLASH (remove write protection)
// FLASH_lock()             Lock FLASH (set write protection)
// FLASH_locked()           Check if FLASH is locked (write protected)
//
// FLASH_read(a)            Read 32-bit word from FLASH address (a)
// FLASH_write(a, d)        Write 32-bit word (d) to FLASH address (a), word aligned
// FLASH_PAGE_erase(a)      Erase FLASH page (128 bytes) containing address (a)
// FLASH_error()            Check if last operation caused an error
//
// FLASH_END_erase()        Erase last page of FLASH (128 bytes)
// FLASH_END_read(a)        Read 32-bit word from FLASH END offset (a = 0..124)
// FLASH_END_write(a, d)    Write 32-bit word (d) to FLASH END offset (a = 0..124)
//
// Notes:
// ------
// - The FLASH must be unlocked prior to writing or erasing. FLASH areas must be
//   erased before being overwritten. Attention: An erased FLASH reads as 0x00000000.
// - The END functions use the last page of the FLASH (FLASH_SIZE, set below), so they
//   can be used to store user data without affecting the firmware code (if there is
//   enough space left). The offset (a) is counted from the start of the last page.
// - The CPU is stalled while the FLASH is being written or erased.
// - Use the eeprom library for small amounts of data that change frequently.
//
// 2026 by Stefan Wagner:   https://github.com/wagiminator

#pragma once

#ifdef __cplusplus
extern "C" {
#endif

#include "system.h"

// FLASH parameters
#define FLASH_SIZE          (16*1024)   // FLASH size in bytes (STM32L010x4: 16KB)
#define FLASH_PAGE_SIZE     128         // FLASH page size in bytes (erase unit)

// FLASH macros
#define FLASH_END_ADDR      (FLASH_BASE + FLASH_SIZE)
#define FLASH_ERRORS        (FLASH_SR_WRPERR | FLASH_SR_PGAERR | FLASH_SR_SIZERR \
                            | FLASH_SR_NOTZEROERR | FLASH_SR_FWWERR)

#define FLASH_lock()        (FLASH->PECR |= FLASH_PECR_PELOCK)
#define FLASH_locked()      (FLASH->PECR & FLASH_PECR_PRGLOCK)
#define FLASH_error()       (FLASH->SR & FLASH_ERRORS)
#define FLASH_read(a)       (*(__IO uint32_t*)(a))

#define FLASH_END_erase()       FLASH_PAGE_erase(FLASH_END_ADDR - FLASH_PAGE_SIZE)
#define FLASH_END_read(a)       FLASH_read(FLASH_END_ADDR - FLASH_PAGE_SIZE + (a))
#define FLASH_END_write(a, d)   FLASH_write(FLASH_END_ADDR - FLASH_PAGE_SIZE + (a), d)

// FLASH functions
void FLASH_unlock(void);
void FLASH_write(uint32_t addr, uint32_t data);
void FLASH_PAGE_erase(uint32_t addr);

#ifdef __cplusplus
};
#endif
