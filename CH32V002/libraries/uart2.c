// ===================================================================================
// Basic UART Functions (USART2) for CH32V005, V006, V007, M007               * v1.0 *
// ===================================================================================
// 2026 by Stefan Wagner:   https://github.com/wagiminator

#include "uart2.h"

// Pin assignment for the selected mapping (CH32V00X RM: AFIO_PCFR1 USART2_RM[2:0])
#if   UART2_MAP == 0                    // TX: PA7, RX: PB3
  #define UART2_TX_GPIO GPIOA
  #define UART2_TX_PIN  7
  #define UART2_RX_GPIO GPIOB
  #define UART2_RX_PIN  3
  #define UART2_PORT_EN (RCC_IOPAEN | RCC_IOPBEN)
#elif UART2_MAP == 1                    // TX: PA4, RX: PA5
  #define UART2_TX_GPIO GPIOA
  #define UART2_TX_PIN  4
  #define UART2_RX_GPIO GPIOA
  #define UART2_RX_PIN  5
  #define UART2_PORT_EN RCC_IOPAEN
#elif UART2_MAP == 2                    // TX: PA2, RX: PA3
  #define UART2_TX_GPIO GPIOA
  #define UART2_TX_PIN  2
  #define UART2_RX_GPIO GPIOA
  #define UART2_RX_PIN  3
  #define UART2_PORT_EN RCC_IOPAEN
#elif UART2_MAP == 3                    // TX: PD2, RX: PD3
  #define UART2_TX_GPIO GPIOD
  #define UART2_TX_PIN  2
  #define UART2_RX_GPIO GPIOD
  #define UART2_RX_PIN  3
  #define UART2_PORT_EN RCC_IOPDEN
#elif UART2_MAP == 4                    // TX: PB0, RX: PB1
  #define UART2_TX_GPIO GPIOB
  #define UART2_TX_PIN  0
  #define UART2_RX_GPIO GPIOB
  #define UART2_RX_PIN  1
  #define UART2_PORT_EN RCC_IOPBEN
#elif UART2_MAP == 5                    // TX: PC4, RX: PD1
  #define UART2_TX_GPIO GPIOC
  #define UART2_TX_PIN  4
  #define UART2_RX_GPIO GPIOD
  #define UART2_RX_PIN  1
  #define UART2_PORT_EN (RCC_IOPCEN | RCC_IOPDEN)
#elif UART2_MAP == 6                    // TX: PA6, RX: PA5
  #define UART2_TX_GPIO GPIOA
  #define UART2_TX_PIN  6
  #define UART2_RX_GPIO GPIOA
  #define UART2_RX_PIN  5
  #define UART2_PORT_EN RCC_IOPAEN
#else
  #error Wrong UART2_MAP (0..6)
#endif

// Init UART
void UART2_init(void) {
  // Enable AFIO, GPIO port(s) and USART2
  RCC->PB2PCENR |= RCC_AFIOEN | UART2_PORT_EN;
  RCC->PB1PCENR |= RCC_USART2EN;

  // Select pin mapping (USART2_RM[2:0] = AFIO_PCFR1[22:20])
  AFIO->PCFR1 = (AFIO->PCFR1 & ~AFIO_PCFR1_USART2_REMAP) | ((uint32_t)UART2_MAP << 20);

  // Set TX pin to output, push-pull, 30MHz, multiplex
  UART2_TX_GPIO->CFGLR = (UART2_TX_GPIO->CFGLR & ~((uint32_t)0b1111 << (UART2_TX_PIN << 2)))
                                               |  ((uint32_t)0b1001 << (UART2_TX_PIN << 2));

  // Set RX pin to input, pullup
  UART2_RX_GPIO->CFGLR = (UART2_RX_GPIO->CFGLR & ~((uint32_t)0b1111 << (UART2_RX_PIN << 2)))
                                               |  ((uint32_t)0b1000 << (UART2_RX_PIN << 2));
  UART2_RX_GPIO->BSHR  = (uint32_t)1 << UART2_RX_PIN;

  // Setup and start UART (8N1, RX/TX, default BAUD rate)
  USART2->CTLR1 = 0;
  USART2->CTLR2 = 0;
  USART2->CTLR3 = 0;
  USART2->BRR   = ((2 * F_CPU / UART2_BAUD) + 1) / 2;
  USART2->CTLR1 = USART_CTLR1_RE | USART_CTLR1_TE | USART_CTLR1_UE;
}

// Read byte via UART
char UART2_read(void) {
  while(!UART2_available());
  return USART2->DATAR;
}

// Send byte via UART
void UART2_write(const char c) {
  while(!UART2_ready());
  USART2->DATAR = c;
}

// ===================================================================================
// Buffer Functions
// ===================================================================================

// Send buffer (*buf) with length (len) via UART
void UART2_writeBuffer(const uint8_t* buf, uint16_t len) {
  while(len--) UART2_write(*buf++);
}

// Receive buffer (*buf) with length (len) via UART
void UART2_readBuffer(uint8_t* buf, uint16_t len) {
  while(len--) *buf++ = UART2_read();
}
