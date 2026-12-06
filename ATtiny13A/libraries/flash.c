// ===================================================================================
// Flash Self-Programming Functions for ATtiny13/13A                          * v1.0 *
// ===================================================================================
// 2026 by Stefan Wagner:   https://github.com/wagiminator

#include "flash.h"

// Erase flash page containing address
void FLASH_erasePage(uint16_t addr) {
  uint8_t sreg = SREG;                            // save interrupt status
  cli();                                          // disable interrupts
  eeprom_busy_wait();                             // no SPM while EEPROM is written
  boot_page_erase(addr);                          // erase page (CPU halts)
  boot_spm_busy_wait();
  SREG = sreg;                                    // restore interrupt status
}

// Erase page and write buffer (FLASH_PAGE_SIZE bytes) to it
void FLASH_writePage(uint16_t addr, const uint8_t* buf) {
  addr &= ~(FLASH_PAGE_SIZE - 1);                 // start of page
  FLASH_erasePage(addr);                          // erase page
  uint8_t sreg = SREG;                            // save interrupt status
  cli();                                          // disable interrupts
  for(uint8_t i = 0; i < FLASH_PAGE_SIZE; i += 2) {
    boot_page_fill(addr + i, buf[i] | (buf[i+1] << 8)); // fill page buffer
  }
  boot_page_write(addr);                          // write page (CPU halts)
  boot_spm_busy_wait();
  SREG = sreg;                                    // restore interrupt status
}
