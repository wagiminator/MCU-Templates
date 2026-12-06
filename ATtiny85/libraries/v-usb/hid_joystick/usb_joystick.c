// ===================================================================================
// USB HID Joystick Functions for ATtiny45/85                                 * v1.0 *
// ===================================================================================
// 2026 by Stefan Wagner:   https://github.com/wagiminator

#include "usb_joystick.h"

// ===================================================================================
// Joystick HID report: x-position, y-position, buttons
// ===================================================================================
volatile uint8_t JOY_report[3] = {0,0,0};
static volatile uint8_t JOY_pending;              // report has to be sent

// ===================================================================================
// Joystick Functions
// ===================================================================================

// Press joystick button(s)
void JOY_press(uint8_t buttons) {
  JOY_report[2] |= buttons;
  JOY_pending = 1;
}

// Release joystick button(s)
void JOY_release(uint8_t buttons) {
  JOY_report[2] &= ~buttons;
  JOY_pending = 1;
}

// Set joystick position
void JOY_stick(int8_t xpos, int8_t ypos) {
  JOY_report[0] = xpos;
  JOY_report[1] = ypos;
  JOY_pending = 1;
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
      usbMsgPtr = (usbMsgPtr_t)JOY_report;
      return sizeof(JOY_report);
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
// USB Handler: send report if it has changed
// ===================================================================================
void usb_handle_user_poll(void) {
  if(JOY_pending && usbInterruptIsReady()) {
    usbSetInterrupt((uchar *)JOY_report, sizeof(JOY_report));
    JOY_pending = 0;
  }
}
