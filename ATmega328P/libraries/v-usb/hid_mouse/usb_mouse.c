// ===================================================================================
// USB HID Mouse Functions for ATmega48/88/168/328                            * v1.0 *
// ===================================================================================
// 2026 by Stefan Wagner:   https://github.com/wagiminator

#include "usb_mouse.h"

// ===================================================================================
// Mouse HID report: buttons, x-movement, y-movement, wheel movement
// ===================================================================================
volatile uint8_t MOUSE_report[4] = {0,0,0,0};
static volatile uint8_t MOUSE_pending;            // report has to be sent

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
  MOUSE_report[0] |= buttons;
  MOUSE_pending = 1;
}

// Release mouse button(s)
void MOUSE_release(uint8_t buttons) {
  MOUSE_report[0] &= ~buttons;
  MOUSE_pending = 1;
}

// Move mouse pointer
void MOUSE_move(int8_t xrel, int8_t yrel) {
  USB_POLL_disable();                             // no report sending meanwhile
  MOUSE_report[1] = MOUSE_add(MOUSE_report[1], xrel);    // add x-movement
  MOUSE_report[2] = MOUSE_add(MOUSE_report[2], yrel);    // add y-movement
  MOUSE_pending = 1;
  USB_POLL_enable();
}

// Move mouse wheel
void MOUSE_wheel(int8_t rel) {
  USB_POLL_disable();                             // no report sending meanwhile
  MOUSE_report[3] = MOUSE_add(MOUSE_report[3], rel);     // add wheel movement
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
      usbMsgPtr = (usbMsgPtr_t)MOUSE_report;
      return sizeof(MOUSE_report);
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

// ===================================================================================
// USB Handler: send report if it has changed, reset movements
// ===================================================================================
void usb_handle_user_poll(void) {
  if(MOUSE_pending && usbInterruptIsReady()) {
    usbSetInterrupt((uchar *)MOUSE_report, sizeof(MOUSE_report));
    MOUSE_report[1] = 0;                          // reset movements
    MOUSE_report[2] = 0;
    MOUSE_report[3] = 0;
    MOUSE_pending = 0;
  }
}
