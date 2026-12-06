// ===================================================================================
// USB HID Composite Device Functions for ATtiny45/85                         * v1.0 *
// ===================================================================================
// 2026 by Stefan Wagner:   https://github.com/wagiminator

#include "usb_composite.h"

// ===================================================================================
// HID reports (first byte: report ID)
// ===================================================================================
volatile uint8_t KBD_report[]   = {1,0,0,0,0,0,0,0};
volatile uint8_t CON_report[]   = {2,0,0};
volatile uint8_t MOUSE_report[] = {3,0,0,0,0};
volatile uint8_t KBD_state;                       // keyboard LED states
static volatile uint8_t KBD_pending, CON_pending, MOUSE_pending;

// ===================================================================================
// ASCII to keycode mapping table
// ===================================================================================
static const uint8_t KBD_map[128] PROGMEM = {
  0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x2a, 0x2b, 0x28, 0x00, 0x00, 0x00,
  0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
  0x00, 0x00, 0x00, 0x00, 0x2c, 0x9e, 0xb4, 0xa0, 0xa1, 0xa2, 0xa4, 0x34, 0xa6, 0xa7,
  0xa5, 0xae, 0x36, 0x2d, 0x37, 0x38, 0x27, 0x1e, 0x1f, 0x20, 0x21, 0x22, 0x23, 0x24,
  0x25, 0x26, 0xb3, 0x33, 0xb6, 0x2e, 0xb7, 0xb8, 0x9f, 0x84, 0x85, 0x86, 0x87, 0x88,
  0x89, 0x8a, 0x8b, 0x8c, 0x8d, 0x8e, 0x8f, 0x90, 0x91, 0x92, 0x93, 0x94, 0x95, 0x96,
  0x97, 0x98, 0x99, 0x9a, 0x9b, 0x9c, 0x9d, 0x2f, 0x31, 0x30, 0xa3, 0xad, 0x35, 0x04,
  0x05, 0x06, 0x07, 0x08, 0x09, 0x0a, 0x0b, 0x0c, 0x0d, 0x0e, 0x0f, 0x10, 0x11, 0x12,
  0x13, 0x14, 0x15, 0x16, 0x17, 0x18, 0x19, 0x1a, 0x1b, 0x1c, 0x1d, 0xaf, 0xb1, 0xb0,
  0xb5, 0x00
};

// ===================================================================================
// Keyboard Functions
// ===================================================================================

// Convert key to keycode, set/clear modifier bits (returns 0 for modifiers/invalid keys)
static uint8_t KBD_convert(uint8_t key, uint8_t press) {
  uint8_t mod = 0;
  if(key >= 136) key -= 136;                      // non-printing key/not a modifier?
  else if(key >= 128) {                           // modifier key?
    mod = 1 << (key - 128);
    key = 0;
  }
  else {                                          // printing key?
    key = pgm_read_byte(&KBD_map[key]);           // convert ascii to keycode
    if(key & 0x80) {                              // capital letter/shift character?
      mod = 0x02;                                 // left shift modifier
      key &= 0x7f;                                // remove shift from key itself
    }
  }
  if(press) KBD_report[1] |=  mod;
  else      KBD_report[1] &= ~mod;
  return key;
}

// Press a key on keyboard
void KBD_press(uint8_t key) {
  uint8_t i;
  key = KBD_convert(key, 1);
  if(key) {
    for(i=3; i<8; i++) if(KBD_report[i] == key) break;  // already in report?
    if(i == 8) {
      for(i=3; i<8; i++) {                           // find an empty slot
        if(KBD_report[i] == 0) { KBD_report[i] = key; break; }
      }
    }
  }
  KBD_pending = 1;                                  // send report
}

// Release a key on keyboard
void KBD_release(uint8_t key) {
  key = KBD_convert(key, 0);
  if(key) {
    for(uint8_t i=3; i<8; i++) if(KBD_report[i] == key) KBD_report[i] = 0;
  }
  KBD_pending = 1;                                  // send report
}

// Press and release a key on keyboard
void KBD_type(uint8_t key) {
  KBD_press(key);                                 // press key
  usb_wait(&KBD_pending);                           // wait until the host has the report
  KBD_release(key);                               // release key
  usb_wait(&KBD_pending);                           // wait until the host has the report
}

// Release all keys on keyboard
void KBD_releaseAll(void) {
  for(uint8_t i=1; i<8; i++) KBD_report[i] = 0;    // delete all keys in report
  KBD_pending = 1;                                  // send report
}

// Write text with keyboard
void KBD_print(char* str) {
  while(*str) KBD_type(*str++);                   // type each character of the string
}

// ===================================================================================
// Consumer Multimedia Keyboard Functions
// ===================================================================================

// Press a consumer key on keyboard
void CON_press(uint16_t key) {
  CON_report[1] = key & 0xff;
  CON_report[2] = key >> 8;
  CON_pending = 1;
}

// Release a consumer key on keyboard
void CON_release(void) {
  CON_report[1] = 0;
  CON_report[2] = 0;
  CON_pending = 1;
}

// Press and release a consumer key on keyboard
void CON_type(uint16_t key) {
  CON_press(key);
  usb_wait(&CON_pending);
  CON_release();
  usb_wait(&CON_pending);
}

// ===================================================================================
// Mouse Functions
// ===================================================================================

// Add relative movement with saturation (-127..127)
static int8_t MOUSE_add(int8_t a, int8_t b) {
  int16_t r = (int16_t)a + b;
  return (r > 127) ? 127 : (r < -127) ? -127 : (int8_t)r;
}

// Press mouse button(s)
void MOUSE_press(uint8_t buttons) {
  MOUSE_report[1] |= buttons;
  MOUSE_pending = 1;
}

// Release mouse button(s)
void MOUSE_release(uint8_t buttons) {
  MOUSE_report[1] &= ~buttons;
  MOUSE_pending = 1;
}

// Move mouse pointer
void MOUSE_move(int8_t xrel, int8_t yrel) {
  USB_POLL_disable();                             // no report sending meanwhile
  MOUSE_report[2] = MOUSE_add(MOUSE_report[2], xrel);    // add x-movement
  MOUSE_report[3] = MOUSE_add(MOUSE_report[3], yrel);    // add y-movement
  MOUSE_pending = 1;
  USB_POLL_enable();
}

// Move mouse wheel
void MOUSE_wheel(int8_t rel) {
  USB_POLL_disable();                             // no report sending meanwhile
  MOUSE_report[4] = MOUSE_add(MOUSE_report[4], rel);     // add wheel movement
  MOUSE_pending = 1;
  USB_POLL_enable();
}

// ===================================================================================
// V-USB Functions: HID Class Requests
// ===================================================================================
static uint8_t HID_idle = 0;                      // HID idle rate (not used)
static uint8_t HID_protocol = 1;                  // HID protocol (report protocol)

usbMsgLen_t usbFunctionSetup(uchar data[8]) {
  usbRequest_t *rq = (void *)data;
  if((rq->bmRequestType & USBRQ_TYPE_MASK) != USBRQ_TYPE_CLASS) return 0;
  switch(rq->bRequest) {
    case USBRQ_HID_GET_REPORT:
      usbMsgPtr = (usbMsgPtr_t)KBD_report;
      return sizeof(KBD_report);
    case USBRQ_HID_SET_REPORT:
      return USB_NO_MSG;                          // data comes with usbFunctionWrite()
    case USBRQ_HID_GET_IDLE:
      usbMsgPtr = (usbMsgPtr_t)&HID_idle;
      return 1;
    case USBRQ_HID_SET_IDLE:
      HID_idle = rq->wValue.bytes[1];
      return 0;
    case USBRQ_HID_GET_PROTOCOL:
      usbMsgPtr = (usbMsgPtr_t)&HID_protocol;
      return 1;
    case USBRQ_HID_SET_PROTOCOL:
      HID_protocol = rq->wValue.bytes[0];
      return 0;
  }
  return 0;
}

// Receive LED states (SET_REPORT with report ID 1: [ID, LEDs])
uchar usbFunctionWrite(uchar *data, uchar len) {
  if((len >= 2) && (data[0] == 1)) KBD_state = data[1];
  return 1;                                       // all data received
}

// ===================================================================================
// USB Handler: send one changed report per poll
// ===================================================================================
void usb_handle_user_poll(void) {
  if(!usbInterruptIsReady()) return;
  if(KBD_pending) {
    usbSetInterrupt((uchar *)KBD_report, sizeof(KBD_report));
    KBD_pending = 0;
  }
  else if(CON_pending) {
    usbSetInterrupt((uchar *)CON_report, sizeof(CON_report));
    CON_pending = 0;
  }
  else if(MOUSE_pending) {
    usbSetInterrupt((uchar *)MOUSE_report, sizeof(MOUSE_report));
    MOUSE_report[2] = 0;                          // reset movements
    MOUSE_report[3] = 0;
    MOUSE_report[4] = 0;
    MOUSE_pending = 0;
  }
}
