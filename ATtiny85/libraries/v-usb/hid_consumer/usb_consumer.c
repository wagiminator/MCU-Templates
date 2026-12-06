// ===================================================================================
// USB HID Consumer Multimedia Keyboard Functions for ATtiny45/85             * v1.0 *
// ===================================================================================
// 2026 by Stefan Wagner:   https://github.com/wagiminator

#include "usb_consumer.h"

// ===================================================================================
// Consumer HID report: report ID, key (16 bits)
// ===================================================================================
volatile uint8_t CON_report[3] = {1,0,0};
static volatile uint8_t CON_pending;              // report has to be sent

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
// V-USB Functions: HID Class Requests
// ===================================================================================
static uint8_t HID_idle = 0;                      // HID idle rate (not used)
static uint8_t HID_protocol = 1;                  // HID protocol (report protocol)

usbMsgLen_t usbFunctionSetup(uchar data[8]) {
  usbRequest_t *rq = (void *)data;
  if((rq->bmRequestType & USBRQ_TYPE_MASK) != USBRQ_TYPE_CLASS) return 0;
  switch(rq->bRequest) {
    case USBRQ_HID_GET_REPORT:
      usbMsgPtr = (usbMsgPtr_t)CON_report;
      return sizeof(CON_report);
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
  if(CON_pending && usbInterruptIsReady()) {
    usbSetInterrupt((uchar *)CON_report, sizeof(CON_report));
    CON_pending = 0;
  }
}
