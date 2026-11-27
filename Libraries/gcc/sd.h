// ===================================================================================
// Basic SD Card Functions (SPI Mode)                                         * v1.0 *
// ===================================================================================
//
// For SD cards version 1 (SDSC) and version 2 (SDSC, SDHC, SDXC) in SPI mode, incl.
// microSD cards. MMC cards are not supported.
//
// Functions available:
// --------------------
// SD_init()                init CS pin (and SPI) and SD card, returns 0 if successful
//                          (error code otherwise, e.g. 1: no card)
// SD_read(lba, buf)        read 512-byte sector (lba) into buffer, returns 0 if successful
// SD_write(lba, buf)       write 512-byte sector (lba) from buffer, returns 0 if successful
//
// SD_writeStart(lba)       start writing a sector in parts, returns 0 if successful
// SD_writeBytes(buf, len)  send the next len bytes of the sector
// SD_writeStop()           finish the sector (exactly 512 bytes sent), returns 0 if
//                          successful
//
// Notes:
// ------
// - The sector address (lba) is always counted in 512-byte sectors.
// - Between SD_writeStart() and SD_writeStop() the card stays selected, the SPI bus
//   must not be used for other devices in the meantime.
// - SPI: mode 0. The card must be initialized with a clock of 100..400kHz, after that
//   it supports up to 25MHz. Set the SPI clock with SD_SPI_SLOW() and SD_SPI_FAST()
//   below, e.g. "SPI_setBAUD(7)" and "SPI_setBAUD(1)" for CH32V. If left empty, the
//   clock set by SPI_init() is used (most cards also accept 0.5..1MHz during init).
// - The card needs 3.3V supply and signal levels (use a level shifter for 5V MCUs).
//   MISO needs a pull-up resistor (10k) if the card shares the bus.
// - Timeouts are made with DLY_us(), the functions are blocking.
//
// References:
// -----------
// - SD Association:        https://www.sdcard.org/downloads/pls/
// - ChaN (MMC/SDC):        http://elm-chan.org/docs/mmc/mmc_e.html
// - C64 Tapuino:           https://github.com/wagiminator/C64-Collection
//
// 2026 by Stefan Wagner:   https://github.com/wagiminator

#pragma once

#ifdef __cplusplus
extern "C" {
#endif

#include "gpio.h"
#include "spi.h"                      // choose your SPI library
#include "system.h"
#ifdef __SDCC
#include "delay.h"
#endif

// SD card parameters
#define SD_PIN_CS             PA4     // pin connected to CS
#define SD_INIT_SPI           1       // 1: init SPI with SD_init()
#define SD_SPI_SLOW()                 // set SPI clock to 100..400kHz (optional)
#define SD_SPI_FAST()                 // set SPI clock for data transfer (optional)

// SD card functions
uint8_t SD_init(void);                // init SD card
uint8_t SD_read(uint32_t lba, uint8_t* buf);          // read sector
uint8_t SD_write(uint32_t lba, const uint8_t* buf);   // write sector
uint8_t SD_writeStart(uint32_t lba);  // start writing a sector in parts
void SD_writeBytes(const uint8_t* buf, uint16_t len); // send part of the sector
uint8_t SD_writeStop(void);           // finish writing the sector

#ifdef __cplusplus
}
#endif
