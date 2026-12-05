// ===================================================================================
// USART with RX Interrupt and Ring Buffer for ATmega8/48/88/168/328          * v1.0 *
// ===================================================================================
// 2026 by Stefan Wagner:   https://github.com/wagiminator

#include "uart_int.h"

#if (UART_RX_BUF_SIZE & (UART_RX_BUF_SIZE - 1)) || (UART_RX_BUF_SIZE > 128)
  #error UART_RX_BUF_SIZE must be a power of 2 (max 128)
#endif

static volatile uint8_t UART_buffer[UART_RX_BUF_SIZE]; // UART RX ring buffer
volatile uint8_t UART_rptr = 0;                // UART RX buffer read pointer
volatile uint8_t UART_wptr = 0;                // UART RX buffer write pointer

// USART RX complete interrupt vector
#if   defined(USART_RXC_vect)
  #define UART_RXC_vect USART_RXC_vect            // ATmega8
#elif defined(USART_RX_vect)
  #define UART_RXC_vect USART_RX_vect             // ATmega48/88/168/328(P)
#elif UART_NUM == 0
  #define UART_RXC_vect USART0_RX_vect            // ATmega328PB
#else
  #define UART_RXC_vect USART1_RX_vect
#endif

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

  // Start UART (8N1, RX/TX, RX interrupt)
  UART_UCSRC_write(3 << 1);                       // 8 data bits, no parity, 1 stop bit
  UART_UCSRB = (1 << 7) | (1 << 4) | (1 << 3);    // enable RX interrupt, RX and TX
  INT_enable();                                   // global interrupt enable
}

// Read byte via UART
char UART_read(void) {
  while(!UART_available());                       // wait for incoming data byte
  char result = UART_buffer[UART_rptr];           // get data byte from buffer
  UART_rptr = (UART_rptr + 1) & (UART_RX_BUF_SIZE - 1); // increase read pointer
  return result;                                  // return the received byte
}

// Send byte via UART
void UART_write(const char c) {
  while(!UART_ready());
  UART_UDR = c;
}

// UART RX complete interrupt service routine
ISR(UART_RXC_vect) {
  uint8_t data = UART_UDR;                        // read received byte (clears flag)
  uint8_t next = (UART_wptr + 1) & (UART_RX_BUF_SIZE - 1);
  if(next != UART_rptr) {                         // buffer not full?
    UART_buffer[UART_wptr] = data;                // push received byte to buffer...
    UART_wptr = next;                             // ...and increase write pointer
  }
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
