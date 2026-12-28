// ===================================================================================
// UART with DMA (RX only) for CH32V002, V004, V005, V006, V007, M007         * v1.0 *
// ===================================================================================
//
// Functions available:
// --------------------
// UART_init()              Init UART with default BAUD rate (115200)
// UART_available()         Check if there is something to read
// UART_read()              Read character via UART
// UART_readBuffer(buf,len) Read buffer (*buf) with length (len) via UART (waits)
//
// UART_setBAUD(n)          Set BAUD rate
// UART_setStopBits(n)      Set number of stop bits (n = 1, 2)
// UART_setNoParity()       Set no parity bit
// UART_setOddParity()      Set parity bit, odd
// UART_setEvenParity()     Set parity bit, even
//
// UART_enable()            Enable USART
// UART_disable()           Disable USART
//
// USART1 pin mapping (set below in UART parameters, value = AFIO_PCFR1 USART1_RM):
// ---------------------------------------------------------------------------------
// UART_MAP   0     1     2     3     4     5     6     7     8     9
// RX-pin    PD6   PD5   PD1   PC1   PB3   PD1   PC6   PB6   PA1   PC4
//
// Notes:
// ------
// - Not all pins are available on every package/chip variant.
// - PD1 is also the SWIO (programming/debug) pin, PD7 is the reset pin (if enabled).
// - Attention: The mapping numbers differ from the CH32V003 library (there, 1 = PD1,
//   2 = PD5). Here the number is written directly to the USART1_RM bits.
// - Received data is written into a circular buffer (UART_RX_BUF_SIZE) by DMA1
//   channel 5 in the background, so no data is lost while the CPU is busy. The buffer
//   must be read frequently enough to avoid overflow.
//
// 2026 by Stefan Wagner:   https://github.com/wagiminator

#pragma once

#ifdef __cplusplus
extern "C" {
#endif

#include "system.h"

// UART Parameters
#define UART_BAUD             115200      // default UART baud rate
#define UART_MAP              0           // UART pin remapping (see above)
#define UART_RX_BUF_SIZE      64          // UART RX buffer size

// UART Functions
void UART_init(void);                     // init UART with default BAUD rate
char UART_read(void);                     // read character via UART
void UART_readBuffer(uint8_t* buf, uint16_t len); // receive buffer
uint8_t UART_available(void);             // check if there is something to read

// UART Macros
#define UART_setBAUD(n)       USART1->BRR = ((2*F_CPU/(n))+1)/2   // set BAUD rate
#define UART_setStopBits(n)   (USART1->CTLR2 = (USART1->CTLR2 & ~USART_CTLR2_STOP) | \
                              ((n) == 2 ? USART_CTLR2_STOP_1 : 0))
#define UART_setEvenParity()  {USART1->CTLR1 |= USART_CTLR1_PCE; USART1->CTLR1 &= ~USART_CTLR1_PS;}
#define UART_setOddParity()   {USART1->CTLR1 |= USART_CTLR1_PCE; USART1->CTLR1 |=  USART_CTLR1_PS;}
#define UART_setNoParity()    USART1->CTLR1 &= ~USART_CTLR1_PCE
#define UART_enable()         USART1->CTLR1 |= USART_CTLR1_UE     // enable USART
#define UART_disable()        USART1->CTLR1 &= ~USART_CTLR1_UE    // disable USART

#ifdef __cplusplus
};
#endif
