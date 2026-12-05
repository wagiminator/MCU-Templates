// ===================================================================================
// 16-bit Timer/Counter (TC1, TC3, TC4) Functions for ATmega8/48/88/168/328   * v1.0 *
// ===================================================================================
// 2026 by Stefan Wagner:   https://github.com/wagiminator

#include "tc16.h"

// Input capture interrupt vector and pins (output A, output B, input capture)
#if   TC16_NUM == 1
  #define TC16_CAPT_vect  TIMER1_CAPT_vect
  #define TC16_DDR_A      DDRB
  #define TC16_PORT_A     PORTB
  #define TC16_BIT_A      1
  #define TC16_DDR_B      DDRB
  #define TC16_PORT_B     PORTB
  #define TC16_BIT_B      2
#elif TC16_NUM == 3
  #define TC16_CAPT_vect  TIMER3_CAPT_vect
  #define TC16_DDR_A      DDRD
  #define TC16_PORT_A     PORTD
  #define TC16_BIT_A      0
  #define TC16_DDR_B      DDRD
  #define TC16_PORT_B     PORTD
  #define TC16_BIT_B      2
#else
  #define TC16_CAPT_vect  TIMER4_CAPT_vect
  #define TC16_DDR_A      DDRD
  #define TC16_PORT_A     PORTD
  #define TC16_BIT_A      1
  #define TC16_DDR_B      DDRD
  #define TC16_PORT_B     PORTD
  #define TC16_BIT_B      2
#endif

// TCCRnB bits
#define TC16_ICNC       (1<<7)          // input capture noise canceler
#define TC16_ICES       (1<<6)          // input capture edge select (1: rising)

// ===================================================================================
// Timer and PWM Functions
// ===================================================================================

// Init periodic timer with period n timer ticks (CTC mode, TOP = OCRnA)
void TC16_timer_init(uint16_t n) {
  TC16_TCCRB = 0;                               // stop timer
  TC16_TCCRA = 0;                               // CTC mode (WGM = 4), outputs off
  TC16_TCNT  = 0;                               // reset counter
  TC16_OCRA  = n - 1;                           // set period
  TC16_TCCRB = (1<<3) | TC16_CS;                // WGMn2, start timer
}

// Init 16-bit fast PWM with TOP = ICRn (WGM = 14), outputs off
void TC16_PWM_init(void) {
  TC16_TCCRB = 0;                               // stop timer
  TC16_TCCRA = (1<<1);                          // WGMn1
  TC16_ICR   = TC16_PWM_TOP;                    // set TOP value
  TC16_TCNT  = 0;                               // reset counter
  TC16_TCCRB = (1<<4) | (1<<3) | TC16_CS;       // WGMn3, WGMn2, start timer
}

// Enable PWM output on channel (0: A, 1: B)
void TC16_PWM_start(uint8_t ch) {
  if(ch) {
    TC16_TCCRA |= (1<<5);                       // COMnB1: non-inverting output
    TC16_DDR_B |= (1<<TC16_BIT_B);
  }
  else {
    TC16_TCCRA |= (1<<7);                       // COMnA1: non-inverting output
    TC16_DDR_A |= (1<<TC16_BIT_A);
  }
}

// Disable PWM output on channel (0: A, 1: B)
void TC16_PWM_stop(uint8_t ch) {
  if(ch) {
    TC16_TCCRA  &= ~(1<<5);                     // disconnect output
    TC16_PORT_B &= ~(1<<TC16_BIT_B);            // pin LOW
  }
  else {
    TC16_TCCRA  &= ~(1<<7);
    TC16_PORT_A &= ~(1<<TC16_BIT_A);
  }
}

// ===================================================================================
// Measurement Functions (Input Capture)
// ===================================================================================
#define TC16_MODE_FRQ   0               // period
#define TC16_MODE_PW    1               // pulse width
#define TC16_MODE_FRQPW 2               // period and pulse width

#if TC16_EDGE == 0
  #define TC16_START    TC16_ICES       // measurement starts at rising edge
#else
  #define TC16_START    0               // measurement starts at falling edge
#endif

volatile uint8_t TC16_new = 0;                  // new value flag
static volatile uint16_t TC16_value;            // measured value
static volatile uint16_t TC16_period;           // measured period (FRQPW mode)
static uint16_t TC16_last;                      // time of last start edge
static uint8_t  TC16_mode;                      // measurement mode
static uint8_t  TC16_edges;                     // number of start edges seen (max 2)

// Init input capture in normal mode
static void TC16_CAPT_init(uint8_t mode) {
  TC16_TIMSK &= ~TC16_ICIE;                     // disable capture interrupt
  TC16_mode   = mode;
  TC16_new    = 0;
  TC16_edges  = 0;
  TC16_TCCRB  = 0;                              // stop timer
  TC16_TCCRA  = 0;                              // normal mode
  TC16_TCNT   = 0;                              // reset counter
  TC16_TCCRB  = TC16_ICNC | TC16_START | TC16_CS; // noise canceler, edge, start timer
  TC16_TIFR   = TC16_ICIE;                      // clear capture flag
  TC16_TIMSK |= TC16_ICIE;                      // enable capture interrupt
  INT_enable();                                 // global interrupt enable
}

void TC16_FRQ_init(void)   { TC16_CAPT_init(TC16_MODE_FRQ);   }
void TC16_PW_init(void)    { TC16_CAPT_init(TC16_MODE_PW);    }
void TC16_FRQPW_init(void) { TC16_CAPT_init(TC16_MODE_FRQPW); }

// Read measured value (pulse width or period) and clear the flag
uint16_t TC16_CAPT_read(void) {
  uint16_t result;
  INT_ATOMIC_BLOCK {
    result   = TC16_value;
    TC16_new = 0;
  }
  return result;
}

// Read measured period (FRQPW mode)
uint16_t TC16_PER_read(void) {
  uint16_t result;
  INT_ATOMIC_BLOCK {
    result = TC16_period;
  }
  return result;
}

// Input capture interrupt service routine
ISR(TC16_CAPT_vect) {
  uint16_t time = TC16_ICR;                     // time of the edge
  if(TC16_mode == TC16_MODE_FRQ) {              // period: start edge to start edge
    if(TC16_edges) {
      TC16_value = time - TC16_last;
      TC16_new   = 1;
    }
    TC16_edges = 1;
    TC16_last  = time;
    return;
  }
  if((TC16_TCCRB & TC16_ICES) == TC16_START) {  // start edge?
    if(TC16_edges) TC16_period = time - TC16_last;
    if(TC16_edges < 2) TC16_edges++;
    TC16_last = time;
  }
  else if(TC16_edges && (TC16_mode == TC16_MODE_PW || TC16_edges == 2)) {
    TC16_value = time - TC16_last;              // end edge: pulse width
    TC16_new   = 1;
  }
  TC16_TCCRB ^= TC16_ICES;                      // wait for the other edge
  TC16_TIFR   = TC16_ICIE;                      // clear flag (may be set by edge change)
}
