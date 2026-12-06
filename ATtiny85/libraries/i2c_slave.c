// ===================================================================================
// USI I2C Slave Functions for ATtiny25/45/85                                 * v1.0 *
// ===================================================================================
//
// States of the USI overflow interrupt (after each byte or ACK bit):
// ADDR:     address byte received, ACK it if it is the own address
// SEND:     ACK of the master received (or own address + read): send next byte
// SENT:     byte sent, read ACK/NACK of the master
// RECV:     ACK sent to the master: receive next byte
// GOT:      byte received: store it and send ACK
//
// 2026 by Stefan Wagner:   https://github.com/wagiminator

#include "i2c_slave.h"

volatile uint8_t I2C_REG[I2C_REG_SIZE];           // register array
volatile uint8_t I2C_FLAG_changed = 0;            // register change flag
volatile uint8_t I2C_FLAG_busy = 0;               // I2C busy flag
static uint8_t I2C_REG_ptr;                       // register pointer
static uint8_t I2C_state;                         // state of the transmission
static uint8_t I2C_first;                         // first data byte of transaction

enum { I2C_ADDR_ST, I2C_SEND_ST, I2C_SENT_ST, I2C_ACK_ST, I2C_RECV_ST, I2C_GOT_ST };

#define I2C_SDA         PB0
#define I2C_SCL         PB2

// USI settings: two-wire mode, external clock, start interrupt (+ overflow interrupt
// and SCL hold after overflow)
#define I2C_USICR_IDLE  ((1<<USISIE) | (1<<USIWM1) | (1<<USICS1))
#define I2C_USICR_BUSY  ((1<<USISIE) | (1<<USIOIE) | (1<<USIWM1) | (1<<USIWM0) | (1<<USICS1))

// Clear flags (except start), set counter: 8 bits (0x00) or 1 bit (0x0e)
#define I2C_BYTE        ((1<<USIOIF) | (1<<USIPF) | (1<<USIDC) | 0x00)
#define I2C_BIT         ((1<<USIOIF) | (1<<USIPF) | (1<<USIDC) | 0x0e)

// I2C slave init
void I2C_init(void) {
  PORTB |=  (1<<I2C_SDA) | (1<<I2C_SCL);          // release SDA and SCL
  DDRB  |=  (1<<I2C_SCL);                         // SCL hold by USI
  DDRB  &= ~(1<<I2C_SDA);                         // SDA as input
  USICR  = I2C_USICR_IDLE;                        // wait for start condition
  USISR  = 0xf0;                                  // clear flags and counter
  INT_enable();                                   // global interrupt enable
}

// Next register (with wrap around)
static inline void I2C_REG_next(void) {
  if(++I2C_REG_ptr >= I2C_REG_SIZE) I2C_REG_ptr = 0;
}

// Start condition detected
ISR(USI_START_vect) {
  I2C_state = I2C_ADDR_ST;                        // next: address byte
  I2C_FLAG_busy = 0;                              // not addressed (yet)
  DDRB &= ~(1<<I2C_SDA);                          // SDA as input
  while(PIN_read(I2C_SCL) && !PIN_read(I2C_SDA)); // wait for SCL low or stop
  if(!PIN_read(I2C_SDA)) USICR = I2C_USICR_BUSY;  // start: receive address byte
  else                   USICR = I2C_USICR_IDLE;  // stop: wait for next start
  USISR = (1<<USISIF) | I2C_BYTE;                 // clear flags, release SCL
}

// Byte or ACK bit shifted
ISR(USI_OVF_vect) {
  uint8_t data = USIDR;
  switch(I2C_state) {

    // Address byte received
    case I2C_ADDR_ST:
      if((data >> 1) != I2C_ADDR) {               // not own address?
        USICR = I2C_USICR_IDLE;                   // wait for next start
        USISR = I2C_BYTE;
        return;
      }
      #if I2C_REG_SLCT == 0
      I2C_REG_ptr = 0;                            // always start with register 0
      #endif
      I2C_first = 1;                              // next byte is the first one
      I2C_FLAG_busy = 1;                          // set I2C busy flag
      I2C_state = (data & 1) ? I2C_SEND_ST : I2C_RECV_ST;
      USIDR = 0;                                  // send ACK
      DDRB |= (1<<I2C_SDA);
      USISR = I2C_BIT;
      return;

    // ACK/NACK of the master after a byte was sent
    case I2C_ACK_ST:
      if(data & 1) {                              // NACK: end of transmission
        I2C_FLAG_busy = 0;
        USICR = I2C_USICR_IDLE;                   // wait for next start
        USISR = I2C_BYTE;
        return;
      }
      /* fall through */                          // ACK: send next byte

    // Send next byte
    case I2C_SEND_ST:
      USIDR = I2C_REG[I2C_REG_ptr];               // send register value to master
      I2C_REG_next();                             // increase pointer
      DDRB |= (1<<I2C_SDA);
      I2C_state = I2C_SENT_ST;
      USISR = I2C_BYTE;
      return;

    // Byte sent: read ACK/NACK of the master
    case I2C_SENT_ST:
      DDRB &= ~(1<<I2C_SDA);
      USIDR = 0;
      I2C_state = I2C_ACK_ST;
      USISR = I2C_BIT;
      return;

    // ACK sent: receive next byte
    case I2C_RECV_ST:
      DDRB &= ~(1<<I2C_SDA);
      I2C_state = I2C_GOT_ST;
      USISR = I2C_BYTE;
      return;

    // Byte received: store it and send ACK
    default:
      #if I2C_REG_SLCT > 0
      if(I2C_first) {                             // first byte is register address
        I2C_REG_ptr = (data < I2C_REG_SIZE) ? data : 0;
      }
      else
      #endif
      {
        I2C_REG[I2C_REG_ptr] = data;              // write register value from master
        I2C_FLAG_changed = 1;                     // set register changed flag
        I2C_REG_next();                           // increase pointer
      }
      I2C_first = 0;
      USIDR = 0;                                  // send ACK
      DDRB |= (1<<I2C_SDA);
      I2C_state = I2C_RECV_ST;
      USISR = I2C_BIT;
      return;
  }
}
