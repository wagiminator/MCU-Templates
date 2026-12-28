// ===================================================================================
// Basic UART Functions (USART2) for CH32V005, V006, V007, M007               * v1.0 *
// (no buffer, no interrupt, no DMA)
// ===================================================================================
//
// Functions available:
// --------------------
// UART2_init()              Init UART with 8N1 and default BAUD rate (115200)
// UART2_setBAUD(n)          Set BAUD rate
// UART2_setDataBits(n)      Set number of data bits (n = 8, 9)
// UART2_setStopBits(n)      Set number of stop bits (n = 1, 2)
// UART2_setNoParity()       Set no parity bit
// UART2_setOddParity()      Set parity bit, odd
// UART2_setEvenParity()     Set parity bit, even
//
// UART2_ready()             Check if UART is ready to write
// UART2_available()         Check if there is something to read
// UART2_completed()         Check if transmission is completed
//
// UART2_read()              Read character via UART
// UART2_write(c)            Send character via UART
// UART2_writeBuffer(buf,len) Send buffer (*buf) with length (len) via UART
// UART2_readBuffer(buf,len) Read buffer (*buf) with length (len) via UART (waits)
// UART2_flush()             Wait until transmission is completed
//
// UART2_enable()            Enable USART
// UART2_disable()           Disable USART
// UART2_TX_enable()         Enable transmitter
// UART2_TX_disable()        Disable transmitter
// UART2_RX_enable()         Enable receiver
// UART2_RX_disable()        Disable receiver
//
// If print functions are activated (see below, print.c/h must be included):
// -----------------------------------------------------------------------
// UART2_printf(f, ...)      printf (supports %s, %c, %d, %u, %x, %b, %02d, %%)
// UART2_printD(n)           Print decimal value
// UART2_printW(n)           Print 32-bit hex word value
// UART2_printH(n)           Print 16-bit hex half-word value
// UART2_printB(n)           Print  8-bit hex byte value
// UART2_printS(s)           Print string
// UART2_print(s)            Print string (alias)
// UART2_println(s)          Print string with newline
// UART2_newline()           Send newline
//
// USART2 pin mapping (set below in UART2 parameters, value = AFIO_PCFR1 USART2_RM):
// ----------------------------------------------------------------------------------
// UART2_MAP  0     1     2     3     4     5     6
// TX-pin    PA7   PA4   PA2   PD2   PB0   PC4   PA6
// RX-pin    PB3   PA5   PA3   PD3   PB1   PD1   PA5
//
// Notes:
// ------
// - USART2 is not available on CH32V002 and CH32V004.
// - Not all pins are available on every package/chip variant.
// - PD1 is also the SWIO (programming/debug) pin.
// - PA1/PA2 cannot be used as GPIO if an external crystal is used.
//
// 2026 by Stefan Wagner:   https://github.com/wagiminator

#pragma once

#ifdef __cplusplus
extern "C" {
#endif

#include "system.h"

// UART Parameters
#define UART2_BAUD             115200    // default UART baud rate
#define UART2_MAP              0         // UART pin mapping (see above)
#define UART2_PRINT            0         // 1: include print functions (needs print.h)

// UART Macros
#define UART2_ready()          (USART2->STATR & USART_STATR_TXE)   // ready to write
#define UART2_available()      (USART2->STATR & USART_STATR_RXNE)  // ready to read
#define UART2_completed()      (USART2->STATR & USART_STATR_TC)    // transmission completed
#define UART2_flush()          do{}while(!UART2_completed())        // wait for completion

#define UART2_enable()         USART2->CTLR1 |= USART_CTLR1_UE     // enable USART
#define UART2_disable()        USART2->CTLR1 &= ~USART_CTLR1_UE    // disable USART
#define UART2_TX_enable()      USART2->CTLR1 |= USART_CTLR1_TE     // enable transmitter
#define UART2_TX_disable()     USART2->CTLR1 &= ~USART_CTLR1_TE    // disable transmitter
#define UART2_RX_enable()      USART2->CTLR1 |= USART_CTLR1_RE     // enable receiver
#define UART2_RX_disable()     USART2->CTLR1 &= ~USART_CTLR1_RE    // disable receiver

#define UART2_setBaud(n)       (USART2->BRR = ((2*(F_CPU)/(n))+1)/2)   // set BAUD rate
#define UART2_setBAUD          UART2_setBaud                            // alias
#define UART2_setDataBits(n)   ((n) == 9 ? (USART2->CTLR1 |= USART_CTLR1_M) : (USART2->CTLR1 &= ~USART_CTLR1_M))
#define UART2_setStopBits(n)   (USART2->CTLR2 = (USART2->CTLR2 & ~USART_CTLR2_STOP) | \
                              ((n) == 2 ? USART_CTLR2_STOP_1 : 0))
#define UART2_setEvenParity()  do{USART2->CTLR1 |= USART_CTLR1_PCE; USART2->CTLR1 &= ~USART_CTLR1_PS;}while(0)
#define UART2_setOddParity()   do{USART2->CTLR1 |= USART_CTLR1_PCE; USART2->CTLR1 |=  USART_CTLR1_PS;}while(0)
#define UART2_setNoParity()    USART2->CTLR1 &= ~USART_CTLR1_PCE

// UART Functions
void UART2_init(void);                   // init UART with default BAUD rate
char UART2_read(void);                   // read character via UART
void UART2_write(const char c);          // send character via UART
void UART2_writeBuffer(const uint8_t* buf, uint16_t len); // send buffer
void UART2_readBuffer(uint8_t* buf, uint16_t len); // receive buffer

// Additional print functions (if activated, see above)
#if UART2_PRINT == 1
#include "print.h"
#define UART2_printD(n)        printD(UART2_write, n)   // print decimal as string
#define UART2_printW(n)        printW(UART2_write, n)   // print word as string
#define UART2_printH(n)        printH(UART2_write, n)   // print half-word as string
#define UART2_printB(n)        printB(UART2_write, n)   // print byte as string
#define UART2_printS(s)        printS(UART2_write, s)   // print string
#define UART2_println(s)       println(UART2_write, s)  // print string with newline
#define UART2_print            UART2_printS             // alias
#define UART2_newline()        UART2_write('\n')        // send newline
#define UART2_printf(f, ...)   printF(UART2_write, f, ##__VA_ARGS__)
#endif

#ifdef __cplusplus
};
#endif
