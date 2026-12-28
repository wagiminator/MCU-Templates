// ===================================================================================
// Basic FLASH Functions for PY32F002A, PY32F003 and PY32F030                 * v1.0 *
// ===================================================================================
// 2026 by Stefan Wagner:   https://github.com/wagiminator

#include "flash.h"

#define FLASH_RAMFUNC   __attribute__((section(".RamFunc"), noinline))

// HSI frequency in kHz according to the HSI_FS bits
static const uint16_t FLASH_HSI[] = {4000, 8000, 16000, 22120, 24000};

// Unlock FLASH and set program/erase timing (RM table 4-2: values proportional to HSI)
void FLASH_unlock(void) {
  uint32_t idx = (RCC->ICSCR & RCC_ICSCR_HSI_FS_Msk) >> RCC_ICSCR_HSI_FS_Pos;
  uint32_t khz = FLASH_HSI[idx > 4 ? 4 : idx];
  RCC->CR |= RCC_CR_HSION;                // HSI must run for programming
  while(!(RCC->CR & RCC_CR_HSIRDY));      // wait for HSI ready
  if(FLASH_locked()) {                    // unlock only if locked (else hard fault)
    FLASH->KEYR = FLASH_KEY_1;
    FLASH->KEYR = FLASH_KEY_2;
  }
  FLASH->TS0     = (khz * 15 + 1999) / 2000;  //  7.5 * MHz
  FLASH->TS1     = (khz * 18 +  999) / 1000;  //   18 * MHz
  FLASH->TS2P    = (khz * 15 + 1999) / 2000;  //  7.5 * MHz
  FLASH->TPS3    = (khz * 72 +  999) / 1000;  //   72 * MHz
  FLASH->TS3     = (khz * 15 + 1999) / 2000;  //  7.5 * MHz
  FLASH->PERTPE  = khz * 3;                   // 3000 * MHz
  FLASH->SMERTPE = khz * 3;                   // 3000 * MHz
  FLASH->PRGTPE  = khz;                       // 1000 * MHz
  FLASH->PRETPE  = khz / 5;                   //  200 * MHz
}

// Start operation (mode bit in FLASH_CR), write len words and wait until completed.
// This function must run in RAM, since the FLASH is not accessible meanwhile.
FLASH_RAMFUNC static void FLASH_exec(uint32_t mode, uint32_t addr, const uint32_t* buf, uint32_t len) {
  uint32_t primask = __get_PRIMASK();     // save interrupt state
  __disable_irq();                        // disable interrupts
  while(FLASH->SR & FLASH_SR_BSY);        // wait for last operation
  FLASH->SR  = FLASH_SR_EOP | FLASH_SR_WRPERR | FLASH_SR_OPTVERR; // clear flags
  FLASH->CR |= mode;                      // set operation mode
  while(len--) {
    if(!len && (mode & FLASH_CR_PG)) FLASH->CR |= FLASH_CR_PGSTRT;// before last word
    *(__IO uint32_t*)addr = *buf++;       // write word (last one starts operation)
    addr += 4;
  }
  __DSB();                                // make sure that the write is completed
  while(FLASH->SR & FLASH_SR_BSY);        // wait until operation is completed
  FLASH->CR &= ~mode;                     // clear operation mode
  FLASH->SR  = FLASH_SR_EOP;              // clear end of operation flag
  __set_PRIMASK(primask);                 // restore interrupt state
}

// Erase FLASH page (128 bytes) containing address
void FLASH_PAGE_erase(uint32_t addr) {
  uint32_t dummy = 0xFFFFFFFF;
  FLASH_exec(FLASH_CR_PER, addr & ~(FLASH_PAGE_SIZE - 1), &dummy, 1);
}

// Erase FLASH sector (4096 bytes) containing address
void FLASH_SECTOR_erase(uint32_t addr) {
  uint32_t dummy = 0xFFFFFFFF;
  FLASH_exec(FLASH_CR_SER, addr & ~(FLASH_SECTOR_SIZE - 1), &dummy, 1);
}

// Write page buffer (32 words) to FLASH page address
void FLASH_PAGE_write(uint32_t addr, const uint32_t* buf) {
  FLASH_exec(FLASH_CR_PG, addr & ~(FLASH_PAGE_SIZE - 1), buf, FLASH_PAGE_SIZE / 4);
}
