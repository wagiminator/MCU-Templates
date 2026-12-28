# MCU Template for ATtiny25/45/85 Microcontrollers
## Overview
The ATtiny25/45/85 from Microchip (formerly Atmel) are small 8-bit AVR microcontrollers in 8-pin packages that are very popular for simple projects (e.g. Digispark). They run at up to 20MHz from an external crystal, at 8MHz from the internal RC oscillator or at 16MHz from the internal PLL, and operate at a supply voltage of 1.8V (V devices) or 2.7V to 5.5V. All three chips have the same pinout and the same set of peripherals:
- a 10-bit ADC with 4 single-ended channels, 2 differential channel pairs with gain 1x or 20x, an internal temperature sensor, internal 1.1V and 2.56V references and an analog comparator
- an 8-bit timer (timer 0) with two PWM channels and an 8-bit high-speed timer (timer 1) with a 64MHz PLL clock, two PWM channels with complementary outputs and dead time generator
- a universal serial interface (USI) for SPI (three-wire mode) and I2C (two-wire mode), but no UART
- watchdog timer, brown-out detector, EEPROM, external and pin change interrupts, self-programming of the flash

The chips are programmed via the ISP interface (SPI) with a programmer like the USBasp.

This template is a lightweight starting point for bare-metal firmware development in C with AVR-GCC without any IDE. It contains:
- a makefile, a PlatformIO configuration and a wrapper file for the Arduino IDE
- the system and GPIO functions
- an example program

Optional libraries for the internal peripherals are also included. Since these chips have very little memory, the libraries are kept small: functions with constant parameters are macros or inline functions (they compile to a few instructions), buffers are only used where they are needed and their size can be set.

## Supported Microcontrollers

| Part | Pins (Package) | Flash | SRAM | EEPROM | `DEVICE` |
|:-|:-|-:|-:|-:|:-|
| ATtiny25, ATtiny25V | 8 (PDIP8, SOIC8, QFN20) | 2KB | 128B | 128B | attiny25 |
| ATtiny45, ATtiny45V | 8 (PDIP8, SOIC8, TSSOP8, QFN20) | 4KB | 256B | 256B | attiny45 |
| ATtiny85, ATtiny85V | 8 (PDIP8, SOIC8, QFN20) | 8KB | 512B | 512B | attiny85 (default) |

The V devices run from 1.8V with up to 10MHz (4MHz below 2.7V). The flash is organized in pages of 64 bytes, there is no boot section.

Available I/O pins: PB0-PB5 (6 I/O); PB5 is RESET (unless disabled by fuse, then the chip can no longer be programmed via ISP), PB3/PB4 are used by a crystal.

## Pinout and Peripheral Mapping

```
              +-\/-+
RESET   PB5  1|°   |8  VCC
ADC3    PB3  2|    |7  PB2  SCK  SCL  ADC1  INT0
ADC2    PB4  3|    |6  PB1  MISO DO   AIN1
        GND  4|    |5  PB0  MOSI DI   SDA   AIN0  AREF
              +----+
```

| Port | ADC | USI SPI | USI I2C | Timer | AC | Other Functions |
|:-|:-|:-|:-|:-|:-|:-|
| PB0 |  | DI (MISO) | SDA | OC0A (PWM 0), /OC1A | AIN0 | AREF, ISP MOSI |
| PB1 |  | DO (MOSI) |  | OC0B (PWM 1), OC1A | AIN1 | ISP MISO, UART TX (uart_soft), LED (template example) |
| PB2 | ADC1 | USCK (SCK) | SCL | T0 |  | INT0, ISP SCK |
| PB3 | ADC3 |  |  | /OC1B |  | XTAL1, CLKI |
| PB4 | ADC2 |  |  | OC1B (PWM 2) |  | XTAL2, CLKO |
| PB5 | ADC0 |  |  |  |  | RESET, ISP RESET |

Notes:
- PWM 0 ... PWM 2 are the channels of the *pwm* library. OC1A/OC1B and the complementary outputs /OC1A, /OC1B are used by the *tc1* library.
- The USI pins are named from the view of the USI: as SPI master, DO (PB1) is MOSI and DI (PB0) is MISO. As SPI slave during ISP programming the chip uses PB0 as MOSI and PB1 as MISO.
- All pins have pin change interrupts (one vector `PCINT0_vect`), PB2 also has the external interrupt INT0 with edge or level detection.
- Differential ADC inputs: ADC2-ADC2, ADC2-ADC3 (PB4-PB3) and ADC0-ADC0, ADC0-ADC1 (PB5-PB2), each with gain 1x or 20x.

## Template Structure

| Path | Description |
|:-|:-|
| template/makefile | Makefile for compiling, uploading and setting fuses (AVR-GCC, avrprog) |
| template/platformio.ini | Configuration file for PlatformIO |
| template/template.ino | Wrapper file for compiling with the Arduino IDE ([ATTinyCore](https://github.com/SpenceKonde/ATTinyCore)) |
| template/src/main.c | Example program (blinking LED on PB1) |
| template/src/system.h | Clock, watchdog, sleep, power reduction, reset, interrupt, EEPROM, chip ID and fuse functions |
| template/src/gpio.h | GPIO, port, pin change and external interrupt, ADC (incl. differential inputs) and analog comparator functions |
| libraries/ | Optional libraries for internal peripherals (see below) |

## Libraries
The *libraries* folder contains optional libraries for the internal peripherals. To use a library, copy the corresponding *.c* and *.h* files into the *src* folder of the template and include the header file in your program. Parameters such as pins, baud rate or clock rate can be set in the parameter section at the beginning of the respective header file. The APIs are the same as in the other MCU templates (e.g. ATmega328P, ATtiny814, CH32V003), so code can easily be ported.

| Library | Description | Flash | SRAM |
|:-|:-|-:|-:|
| debug_serial | Serial debug output (TX only, 8N1) on any pin, bit-banged with exact cycle timing, with print functions | 44 | 0 |
| flash | Self-programming of the flash (erase and write pages), needs the fuse SELFPRGEN | 126 | 0 |
| i2c | I2C master functions using the USI (two-wire mode), with clock stretching | 270 | 0 |
| i2c_slave | I2C slave with register-based interface using the USI | 330 | 4 + `I2C_REG_SIZE` |
| i2c_soft | Software I2C master (bit-banging) on any pins | 238 | 0 |
| millis | Millisecond counter using timer 0 or timer 1 (exact on average for every F_CPU) | 174 | 6 |
| neo | NeoPixel (WS2812B, SK6812, ...) driver with cycle-accurate bit-banging (F_CPU >= 8MHz) | 190 | 3 x `NEO_COUNT` |
| print | Print functions (printf, numbers, strings) for the serial and other libraries | 918 | 0 |
| pwm | 8-bit fast PWM on 3 channels using timer 0 and 1 (inline functions) | 20 | 0 |
| spi | SPI master functions using the USI (three-wire mode), SPI modes 0 to 3 | 112 | 0 |
| spi_soft | Software SPI master (bit-banging) on any pins | 118 | 0 |
| tc1 | High-speed timer 1: periodic timer, PWM with adjustable period, 64MHz PLL clock, complementary outputs with dead time | 74 | 0 |
| uart_soft | Full-duplex software UART using timer 0 (TX on PB1 via OC0B, RX on any pin, interrupt-driven with ring buffer) | 508 | 6 + `UART_RXBUF` |
| v-usb/hid_keyboard | Software USB HID keyboard (low-speed USB via bit-banging, based on V-USB) | 2722* | 76* |
| v-usb/hid_mouse | Software USB HID mouse | 2398* | 69* |
| v-usb/hid_consumer | Software USB HID consumer control (multimedia keys) | 2282* | 67* |
| v-usb/hid_joystick | Software USB HID joystick | 2280* | 68* |
| v-usb/hid_composite | Software USB HID composite device (keyboard, consumer and mouse) | 3016* | 86* |

Flash and SRAM in bytes for the ATtiny85 with all functions of the library compiled (`-Os`); unused functions are removed by the linker. \*V-USB libraries: complete small example program at 16.5MHz (USB driver, descriptors, oscillator calibration and a few calls of the class functions), plus the stack. The V-USB libraries do not fit into the ATtiny25 (2KB flash). The print functions are only linked if they are used, `printf` (`DEBUG_printf`, `UART_printf`) needs about 1KB of flash and 60 bytes of stack. On the ATtiny25 with 128 bytes of SRAM, use the simple print functions (`DEBUG_printD()`, `DEBUG_printB()`, ...) instead of `printf`. The string constants also take up SRAM.

All I2C, SPI and UART libraries provide functions for buffers with the same API (e.g. `I2C_sendBuffer(addr,buf,len)`, `I2C_getBuffer(addr,buf,len)`, `I2C_writeBuffer(buf,len)`, `I2C_readBuffer(buf,len)`, `SPI_writeBuffer(buf,len)`, `SPI_readBuffer(buf,len)`, `UART_writeBuffer(buf,len)`, `UART_readBuffer(buf,len)`). The USI *i2c* library additionally returns the ACK bit of the slave in `I2C_start()` and `I2C_write()` (0: ACK, 1: NACK).

Libraries that use the same peripheral cannot be combined:
- USI: *spi*, *i2c* and *i2c_slave*
- timer 0: *uart_soft*, *pwm* channels 0 and 1, *millis* with `MIL_TIMER = 0`
- timer 1: *tc1*, *pwm* channel 2, *millis* with `MIL_TIMER = 1` (default)
- pin change interrupt: *uart_soft* uses `PCINT0_vect`, the *v-usb* libraries too (unless D+ is on PB2/INT0)
- watchdog: the *v-usb* libraries use the watchdog interrupt (`WDT_vect`), so the `WDT_...` functions of the template cannot be used

How some of the libraries work:
- **uart_soft**: Timer 0 runs freely with prescaler 8. Each TX bit is put out by the compare match unit B (OC0B on PB1) at the exact time, the interrupt only prepares the next bit. The start bit of a received character is detected by the pin change interrupt, then all bits are sampled in their middle by compare match A. The interrupt latency therefore does not affect the bit timing, and sending and receiving work at the same time. `UART_BAUD` must give 48 to 255 timer ticks per bit, e.g. 4800 to 19200 BAUD at 8MHz and 9600 to 38400 BAUD at 16MHz.
- **debug_serial**: The bits are generated in an assembler loop with a fixed number of clock cycles per bit (both levels change at the same cycle of the loop), interrupts are disabled during a character. A bit needs at least 16 clock cycles, e.g. 115200 BAUD needs F_CPU >= 2MHz.
- **i2c**: The USI shifts the bits, SCL is toggled by software (USITC) with delays for `I2C_CLKRATE`. The USI holds SCL low after a start condition until the flag is cleared, so the start and repeated start conditions are generated with the port bits.
- **i2c_slave**: The USI start condition interrupt waits until SCL is low, then the overflow interrupt handles each byte and ACK bit in a small state machine. The USI holds SCL low after each byte until it is handled (clock stretching), so the slave also works at a low F_CPU.
- **millis**: The interrupt period is a multiple of the prescaler close to 1ms, the interrupt adds the exact number of clock cycles to an accumulator. Timer 1 (default) has prescalers 1 to 16384 and leaves timer 0 free for *uart_soft*.
- **tc1**: Timer 1 can be clocked by the system clock or by the PLL (64MHz, or 32MHz in low-speed mode for supply voltages below 2.7V); the PLL runs from the internal RC oscillator. The PWM has 8 bits with an adjustable TOP value (OCR1C), e.g. 250kHz with TOP = 255 or 640kHz with TOP = 99 at 64MHz.

Silicon erratum (ATtiny25/45/85 revisions B and C): the PWM output OC1B only works if the COM1A bits are set to the same mode as the COM1B bits. If you have such a chip, set `PWM_OC1B_FIX` (pwm) or `TC1_OC1B_FIX` (tc1) to 1. PB1 is then also driven by timer 1 and cannot be used for other outputs (e.g. PWM channel 1).

### Notes on the V-USB Libraries
The ATtiny45/85 has no USB peripheral. The libraries in the *v-usb* folder implement a low-speed USB HID device in software. They are based on [V-USB](https://github.com/obdev/v-usb) by OBJECTIVE DEVELOPMENT Software GmbH and have the same structure and API as the V-USB libraries of the [CH32V003 template](https://github.com/wagiminator/MCU-Templates/tree/main/CH32V003): all hardware-specific code is in *usb_handler.h/.c/.S* (the V-USB driver with the configuration derived from *config.h*), the descriptors are in *usb_descr.h*, the class functions in *usb_\<class\>.h/.c*.
- Copy all files of a library (including the assembler file *usb_handler.S*) into the *src* folder.
- Set the USB pins in *config.h*. The default is D+ on PB4 and D- on PB3 (as on the Digispark). D+ on PB2 uses INT0, every other pin the pin change interrupt.
- D- needs a 1.5k pull-up resistor (either to VCC or to the GPIO defined by `USB_PIN_DPU`).
- The USB data lines need 3.3V levels: either supply the MCU with 3.3V (note the maximum clock frequency at this voltage in the datasheet) or use 5V with 3.6V zener diodes on D+ and D- (as on the Digispark).
- `F_CPU` must be 16.5MHz (recommended), 16MHz, 12MHz or 20MHz. 16.5MHz and 16MHz run from the PLL with the internal RC oscillator: set `F_CPU` and `CLKSRC` to 16500000 (or 16000000) and `LFUSE = 0xE1` in the makefile (`board_build.f_cpu = 16500000L` and `board_fuses.lfuse = 0xE1` in platformio.ini). 12MHz and 20MHz need an external crystal; the receiver of V-USB then tolerates only small clock deviations.
- With the PLL clock, the library calibrates the RC oscillator (`OSCCAL`) to the 1ms frames of the host: a binary search over `OSCCAL` with one frame measurement per step (9ms, interrupts disabled). It is started immediately at the end of each USB bus reset, while the host only sends keep-alive pulses. The result is only accepted if the frame length is within 1% of the target; otherwise the old value is restored. Until the calibration succeeds or the device is configured, it is repeated every 64ms by the watchdog interrupt (e.g. if the reset was missed, see below), at most 4 times after a reset; attempts without keep-alive pulses on the bus (e.g. no host) take only 2ms and are not counted.
- `usbPoll()` of V-USB is called by the watchdog interrupt every 16ms, so the main program does not have to call it. The class functions (e.g. `KBD_press()`) only store the new report, it is sent with the next poll. The type and print functions wait until the host has fetched the report (at most 100ms per report). Since a control request (e.g. during the enumeration) is handled by `usbPoll()`, the host has to wait up to 16ms for each answer.
- `usb_configured()` returns 1 when the host has configured the device, e.g. `while(!usb_configured());` before the first key press.
- The USB interrupt must be able to start at any time with a short delay (interrupts disabled for at most 52 clock cycles at 16.5MHz, 25 at 12MHz, see the comments in *usb_handler.S*). Other interrupt routines must therefore enable the interrupts again at their beginning (`ISR(..., ISR_NOBLOCK)`). The interrupt-driven libraries of this template (*millis*, *uart_soft*, *i2c_slave*) do not do this and can disturb the USB communication, as can the libraries that disable interrupts (*debug_serial*, *neo*) while they are active.
- The bus reset of the host (at least 10ms) is detected by the poll every 16ms, so a short reset can be missed. The device then keeps its old address until the host repeats the reset. When a reset is detected, the watchdog interrupt waits for its end (and calibrates the oscillator), the main program is stopped meanwhile.
- The keyboard LEDs (`KBD_getState()`) are set by the host with a SET_REPORT request on the control endpoint (there is no interrupt OUT endpoint).
- VID/PID and the strings can be set in *config.h*. The default VID/PID 0x1209/0xc003 is the same as in the CH32V003 libraries.
- License: V-USB is distributed under the GNU GPL v2 or v3. A firmware that uses the *v-usb* libraries must therefore also be distributed under the GPL (see the header of *usb_handler.h*). The other files of this template are CC BY-SA 3.0.

Most of the external device libraries in the [Libraries](https://github.com/wagiminator/MCU-Templates/tree/main/Libraries) folder (sensors, displays, memory, radio) work with the I2C and SPI libraries of this template. Libraries that include *i2c_dma* or *spi_tx* must be changed to *i2c* or *spi*. Note the small memory of these chips: libraries with large buffers (e.g. a frame buffer for an OLED) do not fit.

## Compiling Firmware
### Using the Makefile
To use the *makefile*, some additional software components must be installed to set up the toolchain.

#### Install GCC Toolchain for Compiling
```
sudo apt install build-essential gcc-avr avr-libc
```

The ATtiny25/45/85 are supported by all common versions of avr-gcc and avr-libc.

#### Install Python3 and Programming Tool
```
sudo apt install python3 python3-pip
pip install avrprog
```

On Linux, the programmer needs access rights:
```
echo 'SUBSYSTEM=="usb", ATTR{idVendor}=="16c0", ATTR{idProduct}=="05dc", MODE="666"' | sudo tee /etc/udev/rules.d/99-avrprog.rules
echo 'SUBSYSTEM=="usb", ATTR{idVendor}=="1781", ATTR{idProduct}=="0c9f", MODE="666"' | sudo tee -a /etc/udev/rules.d/99-avrprog.rules
sudo udevadm control --reload-rules
```

#### Compiling/Uploading
Edit the *makefile* according to the needs of the project. Select the chip with `DEVICE` (default: attiny85), the system clock with `F_CPU` and the frequency of the clock source with `CLKSRC` (default: 8MHz internal RC oscillator). `CLK_init()` sets the clock prescaler according to these values, e.g. `F_CPU = 1000000` with `CLKSRC = 8000000` runs the chip at 1MHz. Use one of the following commands inside the *template* folder to compile/upload:

```
make all       compile and build <firmware>.elf/.bin/.hex/.asm
make hex       compile and build <firmware>.hex
make asm       compile and disassemble to <firmware>.asm
make bin       compile and build <firmware>.bin
make flash     compile and upload to MCU
make fuses     burn fuses of MCU
make clean     remove all build files
```

New chips run at 1MHz (internal 8MHz RC oscillator divided by 8). `make fuses` must be run once; it uses a slow ISP clock (100kHz), so it also works with these chips. The default fuses of the makefile are the same for all three chips:

| Clock | LFUSE | HFUSE | EFUSE | Settings |
|:-|:-:|:-:|:-:|:-|
| 8MHz internal RC (default) | 0xE2 | 0xDD | 0xFF | brown-out detection at 2.7V |
| 16MHz internal PLL | 0xF1 | 0xDD | 0xFF | brown-out detection at 2.7V, needs 4.5V for full speed |
| external crystal (> 8MHz) | 0xFF | 0xDD | 0xFF | brown-out detection at 2.7V, crystal on PB3/PB4 |

In all cases SPI programming is enabled and the EEPROM is erased during chip erase. Set `F_CPU` and `CLKSRC` accordingly (e.g. 16000000 for the PLL). For the *flash* library, self-programming must be enabled with `EFUSE = 0xFE`. Never set the fuse RSTDISBL or DWEN: the chip can then no longer be programmed via ISP (avrprog refuses these settings unless forced).

### Using PlatformIO
- Install [PlatformIO](https://platformio.org). Linux/Mac users may also need to install [pyenv](https://realpython.com/intro-to-pyenv).
- Click on "Open Project" and select the *template* folder with the *platformio.ini* file.
- Edit the *platformio.ini* according to the needs of the project and your programmer (board, clock, fuses).
- Connect your programmer to the target board, click "Set Fuses" once, then click "Upload".

### Using the Arduino IDE
- Install the [Arduino IDE](https://www.arduino.cc/en/software) and [ATTinyCore](https://github.com/SpenceKonde/ATTinyCore).
- Open the *template.ino* file in the Arduino IDE.
- Select the board "ATtiny25/45/85 (No bootloader)", the chip, the clock (e.g. "8 MHz (internal)"), the programmer (e.g. USBasp) and the correct port.
- Click "Burn Bootloader" once to set the fuses, then click "Upload Using Programmer".

The *template.ino* sketch intentionally contains no code and serves only as an anchor for the Arduino IDE. Ensure that this *.ino* file has the same name as the folder in which it is located. Additionally, the subfolder *src* must be present, as this is where the code and libraries are located.

## Uploading Firmware
### Via ISP with a USBasp or USBtinyISP Programmer
Connect the programmer to the ISP pins of the microcontroller:

```
Programmer                  ATtiny25/45/85
+--------+                +-----------+
|    MOSI| -------------> |PB0 (MOSI) |
|    MISO| <------------- |PB1 (MISO) |
|     SCK| -------------> |PB2 (SCK)  |
|   RESET| -------------> |PB5 (RESET)|
|     VCC| -------------> |VCC        |
|     GND| -------------> |GND        |
+--------+                +-----------+
```

- **avrprog**: Use the platform-independent open-source command-line tool [avrprog](https://pypi.org/project/avrprog/) (`pip install avrprog`). It supports the USBasp and the USBtinyISP, detects the programmer and the chip automatically and refuses fuse settings that would disable ISP:
  ```
  avrprog -f <firmware>.hex
  avrprog -B 10 -l 0xe2 -H 0xdd -E 0xff
  ```
- **Web app**: Use the [AVR ISP Programmer web app](https://wagiminator.github.io/apps/avrisp/). It only works in Chrome, Edge or Opera on a desktop computer.
- **Native app**: Use the [AVR ISP Programmer native app](https://github.com/wagiminator/MCU-Flash-Tools/tree/main/native_apps/AVRISP) for Linux, Windows and macOS. It has a graphical user interface and needs neither Python nor a browser.
- **avrdude**: [AVRDUDE](https://github.com/avrdudes/avrdude) supports all common ISP programmers, e.g. `avrdude -c usbasp -p t85 -U flash:w:<firmware>.hex:i`.

Circuits on PB0, PB1, PB2 and PB5 must not load the ISP signals too much during programming.

## Notes and Tips
- The template uses `F_CPU` = 8MHz from the internal RC oscillator by default, which works from 2.7V. Up to 10MHz requires 2.7V, up to 20MHz 4.5V. The internal oscillator has a tolerance of +/-10% (calibrated about +/-1%), use a crystal or calibrate `OSCCAL` (`HSI_CAL_write()`) for exact timing.
- `CLK_init()` sets the clock prescaler (CLKPR), so the fuse CKDIV8 does not matter.
- After a watchdog reset (also `RST_now()`), the watchdog stays enabled with the shortest period. If the watchdog is used, call `WDT_stop()` at the beginning of the program after reading the reset flags.
- `SLEEP_now_noBOD()` switches off the brown-out detector during sleep on chips that support it (see datasheet), which reduces the current in POWER-DOWN (with watchdog off) to below 1uA.
- `ADC_read_VDD()` measures the internal bandgap reference (1.1V) with VCC as reference and returns the supply voltage in mV. The bandgap voltage varies by +/-10% from chip to chip.
- `ADC_read_TEMP()` uses the typical values of the datasheet (1.12 LSB/°C, 300 LSB at 25°C), the accuracy is about +/-10°C without calibration.
- For differential measurements with `ADC_bipolar()`, the result is a 10-bit two's complement value: `((int16_t)(ADC_read() << 6)) >> 6`.
- The NeoPixel library requires `F_CPU` >= 8MHz.

## Testing
The libraries were tested in the simulator [simavr](https://github.com/buserror/simavr) (ATtiny25, 45 and 85 at 1, 8, 16 and 20MHz) with a test harness that emulates the external devices on the pins: serial receiver and transmitter, SPI slave (modes 0 to 3), I2C slave (EEPROM) and I2C master, NeoPixel decoder, voltages for the ADC and the comparator. simavr does not simulate the PLL, the dead time generator and the complementary outputs of timer 1; these functions were checked at register level. They have not been tested on real hardware yet.

The V-USB libraries were tested with a simulated low-speed USB host at bit level (NRZI coding, bit stuffing, CRC5/CRC16, keep-alive every 1ms, bus reset, control transfers with retries like a real host, interrupt endpoint) on the ATtiny85 and ATtiny45 at 16.5 and 16MHz, D+ on PB4 and PB2 (INT0), with and without `USB_PIN_DPU`: enumeration, all descriptors, SET_CONFIGURATION, SET_IDLE, GET_REPORT, the reports of each class and the keyboard LEDs via SET_REPORT. For the calibration, the simulation uses a rough model of the RC oscillator (two overlapping `OSCCAL` ranges as in the datasheet); the calibration found the best value from different start values, also with a host clock deviation of +/-2% and with a bus reset of only 10ms (missed by the poll, calibrated by the repetition). The libraries have not been tested with a real USB host yet.

## Development Boards
- [ATtiny85 Development Board](https://github.com/wagiminator/AVR-Development-Boards/tree/master/ATtiny85_DevBoard)
- [ATtiny85 Development Board (DIP)](https://github.com/wagiminator/AVR-Development-Boards/tree/master/ATtiny85_DevBoard_DIP)
- [ATtiny85 Clock Development Board (DIP)](https://github.com/wagiminator/AVR-Development-Boards/tree/master/ATtiny85_ClockDevBoard_DIP)
- Digispark (ATtiny85 with 16.5MHz PLL clock and Micronucleus USB bootloader; the bootloader is not supported by this template, flash via ISP)
- [USBasp (ATmega8A)](https://github.com/wagiminator/AVR-Programmer/tree/master/USBasp_SMD)
- [USBtinyISP (ATtiny45)](https://github.com/wagiminator/AVR-Programmer/tree/master/USBtinyISP_ATtiny45_SMD)
- [picoISP Programmer (CH552E)](https://github.com/wagiminator/AVR-Programmer/tree/master/picoISP_Programmer)
- [picoAVR - ISP/TPI/UPDI Combo Programmer](https://github.com/wagiminator/AVR-Programmer/tree/master/picoAVR_Programmer)

## Links
- [MCU Flash Tools](https://github.com/wagiminator/MCU-Flash-Tools)
- [avrprog on PyPI](https://pypi.org/project/avrprog/)
- [AVR ISP Programmer Web App](https://wagiminator.github.io/apps/avrisp/)
- [AVR ISP Programmer Native App](https://github.com/wagiminator/MCU-Flash-Tools/tree/main/native_apps/AVRISP)
- [AVR Programmers](https://github.com/wagiminator/AVR-Programmer)
- [AVR Development Boards](https://github.com/wagiminator/AVR-Development-Boards)
- [ATTinyCore](https://github.com/SpenceKonde/ATTinyCore)
- [ATtiny85 TinyDFPlayer](https://github.com/wagiminator/ATtiny85-TinyDFPlayer) (example project with software UART)
- [V-USB](https://github.com/obdev/v-usb) (software USB driver by OBJECTIVE DEVELOPMENT, GPL)
- [VUSB-AVR](https://github.com/wagiminator/VUSB-AVR) (projects with V-USB)
- [Microchip: ATtiny85](https://www.microchip.com/en-us/product/ATtiny85)
- [Microchip: AVR310 Using the USI module as a TWI Master](https://www.microchip.com/en-us/application-notes/an2561)
- [Microchip: AVR312 Using the USI module as a TWI Slave](https://www.microchip.com/en-us/application-notes/an2560)

## License

![license.png](https://i.creativecommons.org/l/by-sa/3.0/88x31.png)

This work is licensed under the Creative Commons Attribution-ShareAlike 3.0 Unported License ([CC BY-SA 3.0](http://creativecommons.org/licenses/by-sa/3.0/)).

The files *usb_handler.h/.c/.S* in *libraries/v-usb* contain V-USB by OBJECTIVE DEVELOPMENT Software GmbH and are licensed under the GNU GPL v2 or v3 (see the file headers).
