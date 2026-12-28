// ===================================================================================
// Basic FLASH Functions for STM32L0xx                                        * v1.0 *
// ===================================================================================
// 2026 by Stefan Wagner:   https://github.com/wagiminator

#include "flash.h"

// Flash keys
#define FLASH_PEKEY1      0x89ABCDEF
#define FLASH_PEKEY2      0x02030405
#define FLASH_PRGKEY1     0x8C9DAEBF
#define FLASH_PRGKEY2     0x13141516

// Unlock FLASH_PECR register and program memory
void FLASH_unlock(void) {
  while(FLASH->SR & FLASH_SR_BSY);        // wait for last operation
  if(FLASH->PECR & FLASH_PECR_PELOCK) {   // FLASH_PECR locked?
    FLASH->PEKEYR = FLASH_PEKEY1;         // unlock FLASH_PECR
    FLASH->PEKEYR = FLASH_PEKEY2;
  }
  if(FLASH->PECR & FLASH_PECR_PRGLOCK) {  // program memory locked?
    FLASH->PRGKEYR = FLASH_PRGKEY1;       // unlock program memory
    FLASH->PRGKEYR = FLASH_PRGKEY2;
  }
}

// Write 32-bit word to FLASH address (word aligned)
void FLASH_write(uint32_t addr, uint32_t data) {
  while(FLASH->SR & FLASH_SR_BSY);        // wait for last operation
  FLASH->SR = FLASH_ERRORS | FLASH_SR_EOP;// clear flags
  *(__IO uint32_t*)addr = data;           // write word
  while(FLASH->SR & FLASH_SR_BSY);        // wait until completed
}

// Erase FLASH page (128 bytes) containing address
void FLASH_PAGE_erase(uint32_t addr) {
  FLASH->PECR |= FLASH_PECR_ERASE | FLASH_PECR_PROG;    // page erase mode
  FLASH_write(addr & ~(FLASH_PAGE_SIZE - 1), 0);        // start erase
  FLASH->PECR &= ~(FLASH_PECR_ERASE | FLASH_PECR_PROG); // end page erase mode
}
