// ===================================================================================
// Basic USART Functions (no buffer, no interrupt) for ATmega8/48/88/168/328  * v1.0 *
// ===================================================================================
// 2026 by Stefan Wagner:   https://github.com/wagiminator

#include "uart.h"

// USART pins (TX, RX)
#if UART_NUM == 0
  #define UART_PORT     PORTD
  #define UART_DDR      DDRD
  #define UART_TX       1
  #define UART_RX       0
#else
  #define UART_PORT     PORTB
  #define UART_DDR      DDRB
  #define UART_TX       3
  #define UART_RX       4
#endif

// BAUD rate calculation: normal or double-speed mode, whichever has the smaller error
#define UART_UBRR_N     ((F_CPU + 8 * UART_BAUD) / (16 * UART_BAUD) - 1)
#define UART_UBRR_D     ((F_CPU + 4 * UART_BAUD) / ( 8 * UART_BAUD) - 1)
#define UART_RATE_N     (F_CPU * 1000 / (16 * (UART_UBRR_N + 1)) / UART_BAUD)
#define UART_RATE_D     (F_CPU * 1000 / ( 8 * (UART_UBRR_D + 1)) / UART_BAUD)
#define UART_ERR_N      (UART_RATE_N > 1000 ? UART_RATE_N - 1000 : 1000 - UART_RATE_N)
#define UART_ERR_D      (UART_RATE_D > 1000 ? UART_RATE_D - 1000 : 1000 - UART_RATE_D)
#if UART_ERR_D < UART_ERR_N
  #define UART_U2X      1
  #define UART_UBRR     UART_UBRR_D
  #define UART_ERR      UART_ERR_D
#else
  #define UART_U2X      0
  #define UART_UBRR     UART_UBRR_N
  #define UART_ERR      UART_ERR_N
#endif
#if UART_ERR > 25
  #warning BAUD rate error above 2.5%, use a lower BAUD rate or another F_CPU
#endif

// Init UART
void UART_init(void) {
  // Set GPIO pins (TX output high to avoid a start bit glitch, pullup on RX)
  UART_PORT |= (1 << UART_TX) | (1 << UART_RX);
  UART_DDR  |= (1 << UART_TX);

  // Set BAUD rate
  UART_UBRR_write(UART_UBRR);
  UART_UCSRA = UART_U2X << 1;                     // double-speed mode (U2X)

  // Start UART (8N1, RX/TX)
  UART_UCSRC_write(3 << 1);                       // 8 data bits, no parity, 1 stop bit
  UART_UCSRB = (1 << 4) | (1 << 3);               // enable RX and TX
}

// Read byte via UART
char UART_read(void) {
  while(!UART_available());
  return UART_UDR;
}

// Send byte via UART
void UART_write(const char c) {
  while(!UART_ready());
  UART_UDR = c;
}

// ===================================================================================
// Buffer Functions
// ===================================================================================

// Send buffer (*buf) with length (len) via UART
void UART_writeBuffer(const uint8_t* buf, uint16_t len) {
  while(len--) UART_write(*buf++);
}

// Receive buffer (*buf) with length (len) via UART
void UART_readBuffer(uint8_t* buf, uint16_t len) {
  while(len--) *buf++ = UART_read();
}
