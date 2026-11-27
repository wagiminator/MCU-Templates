// ===================================================================================
// Basic SD Card Functions (SPI Mode)                                         * v1.0 *
// ===================================================================================
// 2026 by Stefan Wagner:   https://github.com/wagiminator

#include "sd.h"

// SD card commands
#define SD_CMD0               0       // GO_IDLE_STATE
#define SD_CMD8               8       // SEND_IF_COND
#define SD_CMD16              16      // SET_BLOCKLEN
#define SD_CMD17              17      // READ_SINGLE_BLOCK
#define SD_CMD24              24      // WRITE_BLOCK
#define SD_CMD55              55      // APP_CMD
#define SD_CMD58              58      // READ_OCR
#define SD_ACMD41             41      // SD_SEND_OP_COND (after CMD55)

// Card types
#define SD_TYPE_NONE          0       // no card or not initialized
#define SD_TYPE_SDSC          1       // byte addressed (SD version 1 or 2)
#define SD_TYPE_SDHC          2       // block addressed (SDHC/SDXC)

// Timeouts in steps of 10us (plus the time of the SPI transfer)
#define SD_TIMEOUT_READ       20000   // data token after read command (200ms)
#define SD_TIMEOUT_BUSY       50000   // card busy after write (500ms)

static uint8_t SD_type = SD_TYPE_NONE;  // type of the inserted card

// Select and deselect the card (one extra clock byte releases MISO)
#define SD_select()           PIN_low(SD_PIN_CS)
#define SD_deselect()         do { PIN_high(SD_PIN_CS); SPI_transfer(0xFF); } while(0)

// Wait until the card is ready (MISO high), returns 1 if ready (internal)
static uint8_t SD_waitReady(void) {
  uint16_t n = SD_TIMEOUT_BUSY;
  do {
    if(SPI_transfer(0xFF) == 0xFF) return 1;
    DLY_us(10);
  } while(--n);
  return 0;
}

// Send a command, returns the R1 response, bit 7 set: no response (internal)
static uint8_t SD_command(uint8_t cmd, uint32_t arg) {
  uint8_t r1, n;

  // Select the card and wait until it is ready
  SD_deselect();
  SD_select();
  if(cmd != SD_CMD0 && !SD_waitReady()) return 0xFF;

  // Send command frame
  SPI_transfer(0x40 | cmd);
  SPI_transfer(arg >> 24);
  SPI_transfer(arg >> 16);
  SPI_transfer(arg >>  8);
  SPI_transfer(arg);
  SPI_transfer(cmd == SD_CMD0 ? 0x95 : cmd == SD_CMD8 ? 0x87 : 0x01); // CRC

  // Wait for the response (up to 10 bytes)
  n = 10;
  do r1 = SPI_transfer(0xFF); while((r1 & 0x80) && --n);
  return r1;
}

// Send ACMD41 (application specific command) with argument (internal)
static uint8_t SD_opCond(uint32_t arg) {
  uint8_t r1 = SD_command(SD_CMD55, 0);
  if(r1 > 1) return r1;
  return SD_command(SD_ACMD41, arg);
}

// Wait until the initialization is finished (up to 1s), returns 0 if ok (internal)
static uint8_t SD_waitInit(uint32_t arg) {
  uint16_t n = 1000;
  while(SD_opCond(arg)) {
    if(!--n) return 1;
    DLY_ms(1);
  }
  return 0;
}

// Reset the card and detect its type, returns 0 if successful (internal)
static uint8_t SD_reset(void) {
  uint8_t i, ocr[4];

  // At least 74 clock cycles with CS high
  for(i = 10; i; i--) SPI_transfer(0xFF);

  // Reset the card into SPI mode (idle state)
  for(i = 10; i; i--) {
    if(SD_command(SD_CMD0, 0) == 0x01) break;
  }
  if(!i) return 1;                              // no card

  // Check voltage range (only SD version 2 knows CMD8)
  if(SD_command(SD_CMD8, 0x1AA) == 0x01) {
    for(i = 0; i < 4; i++) ocr[i] = SPI_transfer(0xFF);
    if(ocr[2] != 0x01 || ocr[3] != 0xAA) return 2;      // wrong voltage range

    // Initialize with support for high capacity cards (HCS)
    if(SD_waitInit(1UL << 30)) return 3;        // initialization timeout

    // Read OCR: CCS bit tells if the card is block addressed
    if(SD_command(SD_CMD58, 0)) return 4;       // OCR not readable
    for(i = 0; i < 4; i++) ocr[i] = SPI_transfer(0xFF);
    SD_type = (ocr[0] & 0x40) ? SD_TYPE_SDHC : SD_TYPE_SDSC;
  }
  else {
    // SD version 1
    if(SD_waitInit(0)) return 3;                // initialization timeout
    SD_type = SD_TYPE_SDSC;
  }

  // Byte addressed cards: set block length to 512 bytes
  if(SD_type == SD_TYPE_SDSC && SD_command(SD_CMD16, 512)) return 5;
  return 0;
}

// Init CS pin (and SPI) and SD card, returns 0 if successful
uint8_t SD_init(void) {
  uint8_t err;
  SD_type = SD_TYPE_NONE;
  PIN_high(SD_PIN_CS);
  PIN_output(SD_PIN_CS);
  #if SD_INIT_SPI > 0
  SPI_init();
  #endif
  SD_SPI_SLOW();
  err = SD_reset();
  SD_deselect();
  if(err) {
    SD_type = SD_TYPE_NONE;
    return err;
  }
  SD_SPI_FAST();
  return 0;
}

// Read 512-byte sector into buffer, returns 0 if successful
uint8_t SD_read(uint32_t lba, uint8_t* buf) {
  uint16_t n;
  uint8_t  token;

  if(SD_type == SD_TYPE_NONE) return 1;
  if(SD_type == SD_TYPE_SDSC) lba <<= 9;        // byte address
  if(SD_command(SD_CMD17, lba)) {
    SD_deselect();
    return 2;
  }

  // Wait for the data token
  n = SD_TIMEOUT_READ;
  while((token = SPI_transfer(0xFF)) == 0xFF && --n) DLY_us(10);
  if(token != 0xFE) {
    SD_deselect();
    return 3;
  }

  // Read data and skip CRC
  n = 512;
  do *buf++ = SPI_transfer(0xFF); while(--n);
  SPI_transfer(0xFF);
  SPI_transfer(0xFF);
  SD_deselect();
  return 0;
}

// Start writing a sector in parts, returns 0 if successful
uint8_t SD_writeStart(uint32_t lba) {
  if(SD_type == SD_TYPE_NONE) return 1;
  if(SD_type == SD_TYPE_SDSC) lba <<= 9;        // byte address
  if(SD_command(SD_CMD24, lba)) {
    SD_deselect();
    return 2;
  }
  SPI_transfer(0xFF);                           // one byte gap
  SPI_transfer(0xFE);                           // data token
  return 0;
}

// Send the next part of the sector
void SD_writeBytes(const uint8_t* buf, uint16_t len) {
  while(len--) SPI_transfer(*buf++);
}

// Finish writing the sector (after exactly 512 bytes), returns 0 if successful
uint8_t SD_writeStop(void) {
  uint8_t response;

  SPI_transfer(0xFF);                           // dummy CRC
  SPI_transfer(0xFF);

  // Data response: xxx00101 = accepted
  response = SPI_transfer(0xFF);
  if((response & 0x1F) != 0x05) {
    SD_deselect();
    return 3;
  }

  // Wait until the card has written the data
  response = SD_waitReady();
  SD_deselect();
  return response ? 0 : 4;
}

// Write 512-byte sector from buffer, returns 0 if successful
uint8_t SD_write(uint32_t lba, const uint8_t* buf) {
  uint8_t err = SD_writeStart(lba);
  if(err) return err;
  SD_writeBytes(buf, 512);
  return SD_writeStop();
}
