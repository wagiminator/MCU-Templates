# MCU Template for ATmega8/48/88/168/328 (A/P/PA/PB) Microcontrollers
## Overview
The ATmega48/88/168/328 family and its predecessor, the ATmega8, from Microchip (formerly Atmel) are the classic 8-bit AVR microcontrollers that became popular with the Arduino Uno and Nano. They run at up to 20MHz (ATmega8: 16MHz) from an external crystal or at 8MHz from the internal RC oscillator and operate at a supply voltage of 1.8V (ATmega8: 2.7V) to 5.5V. All family members have the same pinout and the same set of peripherals:
- a 10-bit ADC with 6 (PDIP) or 8 (TQFP, QFN) channels, an internal temperature sensor (not ATmega8) and an analog comparator
- two 8-bit timers (timer 0, timer 2) and one 16-bit timer (timer 1) with up to 6 PWM channels, timer 2 also as real-time counter with a 32.768kHz watch crystal
- a USART (also usable as SPI master), SPI and TWI (I2C)
- watchdog timer, brown-out detector, EEPROM, external and pin change interrupts

The ATmega328PB additionally has a second USART, SPI and TWI, two more 16-bit timers (timer 3 and 4) and four additional I/O pins (PE0-PE3). All chips are programmed via the ISP interface (SPI) with a programmer like the USBasp.

This template is a lightweight starting point for bare-metal firmware development in C with AVR-GCC without any IDE. It contains:
- a makefile, a PlatformIO configuration and a wrapper file for the Arduino IDE
- the system and GPIO functions
- an example program
- the device support files for the ATmega328PB, so that the avr-gcc/avr-libc of common Linux distributions can be used

Optional libraries for the internal peripherals are also included.

## Supported Microcontrollers

| Part | Pins (Package) | Flash | SRAM | EEPROM | Boot Section | `DEVICE` |
|:-|:-|-:|-:|-:|:-:|:-|
| ATmega8, ATmega8A | 28 (PDIP28), 32 (TQFP32, QFN32) | 8KB | 1KB | 512B | yes | atmega8, atmega8a |
| ATmega48, 48A, 48P, 48PA | 28 (PDIP28), 32 (TQFP32, QFN32) | 4KB | 512B | 256B | no | atmega48, atmega48a, atmega48p, atmega48pa |
| ATmega48PB | 32 (TQFP32, QFN32) | 4KB | 512B | 256B | no | atmega48pb |
| ATmega88, 88A, 88P, 88PA | 28 (PDIP28), 32 (TQFP32, QFN32) | 8KB | 1KB | 512B | yes | atmega88, atmega88a, atmega88p, atmega88pa |
| ATmega88PB | 32 (TQFP32, QFN32) | 8KB | 1KB | 512B | yes | atmega88pb |
| ATmega168, 168A, 168P, 168PA | 28 (PDIP28), 32 (TQFP32, QFN32) | 16KB | 1KB | 512B | yes | atmega168, atmega168a, atmega168p, atmega168pa |
| ATmega168PB | 32 (TQFP32, QFN32) | 16KB | 1KB | 512B | yes | atmega168pb |
| ATmega328, 328P | 28 (PDIP28), 32 (TQFP32, QFN32) | 32KB | 2KB | 1KB | yes | atmega328, atmega328p (default) |
| ATmega328PB | 32 (TQFP32, QFN32) | 32KB | 2KB | 1KB | yes | atmega328pb |

Variants:
- **A**: same functions as the device without suffix, newer manufacturing process.
- **P/PA** (picoPower): brown-out detector can be switched off during sleep, the signature row (signature, oscillator calibration) can be read by the firmware.
- **PB**: additional I/O pins PE0-PE3, unique serial number, clock failure detection, comparator output on PE0. The ATmega328PB additionally has USART1, SPI1, TWI1, timer 3 and timer 4.
- **ATmega8(A)**: the predecessor with the same pinout but an older register set: no clock prescaler, no pin change interrupts, no PWM on timer 0, no temperature sensor, no watchdog interrupt, no power reduction register, 2.56V instead of 1.1V internal reference. The functions that are not available are marked in the headers.

Available I/O pins:
- PB0-PB7, PC0-PC6, PD0-PD7 (23 I/O); PB6/PB7 are used by the crystal, PC6 is RESET (unless disabled by fuse, then the chip can no longer be programmed via ISP)
- PB devices: additionally PE0-PE3 (32-pin packages only, PE0/PE1 replace a GND and a VCC pin)
- 32-pin packages: additionally ADC6 and ADC7 as analog-only inputs (PB devices: PE2/PE3)

## Pinout and Peripheral Mapping
The pin functions are the same for all packages; the pin numbers depend on the package (see datasheet).

| Port | ADC | USART | I2C | SPI | Timer | AC | Other Functions |
|:-|:-|:-|:-|:-|:-|:-|:-|
| PB0 |  |  |  |  | ICP1 |  | CLKO (fuse) |
| PB1 |  |  |  |  | OC1A (PWM 2) |  |  |
| PB2 |  |  |  | SS | OC1B (PWM 3) |  |  |
| PB3 |  | U1 TX |  | MOSI | OC2A (PWM 4), ATmega8: OC2 |  | ISP |
| PB4 |  | U1 RX |  | MISO |  |  | ISP |
| PB5 |  |  |  | SCK |  |  | ISP, U1 XCK, LED (template example) |
| PB6 |  |  |  |  | TOSC1 |  | XTAL1 (crystal) |
| PB7 |  |  |  |  | TOSC2 |  | XTAL2 (crystal) |
| PC0 | ADC0 |  |  | SPI1 MISO |  |  |  |
| PC1 | ADC1 |  |  | SPI1 SCK |  |  |  |
| PC2 | ADC2 |  |  |  |  |  |  |
| PC3 | ADC3 |  |  |  |  |  |  |
| PC4 | ADC4 |  | SDA |  |  |  |  |
| PC5 | ADC5 |  | SCL |  |  |  |  |
| PC6 |  |  |  |  |  |  | RESET, ISP |
| PD0 |  | U0 RX |  |  | OC3A |  |  |
| PD1 |  | U0 TX |  |  | OC4A |  |  |
| PD2 |  |  |  |  | OC3B/OC4B |  | INT0 |
| PD3 |  |  |  |  | OC2B (PWM 5) |  | INT1 |
| PD4 |  | U0 XCK |  |  | T0 |  |  |
| PD5 |  |  |  |  | OC0B (PWM 1), T1 |  |  |
| PD6 |  |  |  |  | OC0A (PWM 0) | AIN0 |  |
| PD7 |  |  |  |  |  | AIN1 |  |
| PE0 |  |  | I2C1 SDA |  | ICP4 | ACO | PB devices only |
| PE1 |  |  | I2C1 SCL |  | T4 |  | PB devices only |
| PE2 | ADC6 |  |  | SPI1 SS | ICP3 |  | PB devices only |
| PE3 | ADC7 |  |  | SPI1 MOSI | T3 |  | PB devices only |

Notes:
- U0/I2C/SPI and the timers 0, 1, 2 are available on all devices. U1, I2C1, SPI1 and the timers 3 and 4 (OC3x, OC4x, ICP3, ICP4, T3, T4) only on the ATmega328PB, they are selected with `UART_NUM`/`DEBUG_NUM`/`SPI_UART`, `I2C_NUM`, `SPI_NUM` and `TC16_NUM` in the parameter section of the libraries.
- PWM 0 ... PWM 5 are the channels of the *pwm* library. OC3B and OC4B share the pin PD2 (output compare modulator).
- The INT0/INT1 pins (PD2/PD3) have external interrupts with edge or level detection, all pins have pin change interrupts (not ATmega8).
- The template example blinks an LED on PB5 (the LED of the Arduino Uno/Nano).

## Template Structure

| Path | Description |
|:-|:-|
| template/makefile | Makefile for compiling, uploading and setting fuses (AVR-GCC, avrprog) |
| template/platformio.ini | Configuration file for PlatformIO |
| template/template.ino | Wrapper file for compiling with the Arduino IDE ([MiniCore](https://github.com/MCUdude/MiniCore)) |
| template/src/main.c | Example program (blinking LED on PB5) |
| template/src/system.h | Clock, watchdog, sleep, power reduction, reset, interrupt, EEPROM, chip ID and fuse functions |
| template/src/gpio.h | GPIO, port, pin change and external interrupt, ADC and analog comparator functions |
| template/avr/ | Device support files for the ATmega328PB (header, startup code, device library and device specs), so that avr-gcc 5.4 ... 7.3 with avr-libc 2.0 can be used, which do not support this chip |
| libraries/ | Optional libraries for internal peripherals (see below) |

## Libraries
The *libraries* folder contains optional libraries for the internal peripherals. To use a library, copy the corresponding *.c* and *.h* files into the *src* folder of the template and include the header file in your program. Parameters such as peripheral instance, baud rate or clock rate can be set in the parameter section at the beginning of the respective header file. The APIs are the same as in the other MCU templates (e.g. ATmega4808, ATtiny814, CH32V003), so code can easily be ported.

| Library | Description |
|:-|:-|
| debug_serial | Serial debug output (TX only) via USART0 or USART1 with simple printf, for debugging |
| i2c | I2C master functions using TWI0 or TWI1 |
| i2c_int | I2C master functions with interrupt (background transfer of write buffers) |
| i2c_slave | I2C slave with register-based interface using TWI0 or TWI1 |
| i2c_soft | Software I2C master (bit-banging) on any pins |
| i2c_tx | I2C master functions, TX only (e.g. for OLED displays) |
| millis | Millisecond counter using timer 0 or timer 2 (exact on average for every F_CPU) |
| neo | NeoPixel (WS2812B, SK6812, ...) driver with cycle-accurate bit-banging (F_CPU >= 8MHz) |
| print | Print functions (printf, numbers, strings) for the serial and other libraries |
| pwm | 8-bit PWM on up to 6 channels using timer 0, 1 and 2 (fast or phase-correct) |
| rtc | Real-time counter using timer 2 with a 32.768kHz watch crystal, runs in POWER-SAVE sleep |
| spi | SPI master functions using SPI0 or SPI1 |
| spi_int | SPI master functions with interrupt (background transfer of write buffers) |
| spi_soft | Software SPI master (bit-banging) on any pins |
| spi_usart | SPI master functions using USART0 or USART1 in master SPI mode (not ATmega8) |
| tc16 | 16-bit timer 1, 3 or 4: periodic timer, 16-bit PWM with adjustable period, period and pulse-width measurement (input capture) |
| uart | Basic USART0 or USART1 functions (polling, no buffer) |
| uart_int | USART0 or USART1 with RX interrupt and ring buffer |
| v-usb/hid_keyboard | Software USB HID keyboard (low-speed USB via bit-banging, based on V-USB) |
| v-usb/hid_mouse | Software USB HID mouse |
| v-usb/hid_consumer | Software USB HID consumer control (multimedia keys) |
| v-usb/hid_joystick | Software USB HID joystick |
| v-usb/hid_composite | Software USB HID composite device (keyboard, consumer and mouse) |

All I2C, SPI and UART libraries provide functions for buffers with the same API (e.g. `I2C_sendBuffer(addr,buf,len)`, `I2C_getBuffer(addr,buf,len)`, `I2C_writeBuffer(buf,len)`, `I2C_readBuffer(buf,len)`, `SPI_writeBuffer(buf,len)`, `SPI_readBuffer(buf,len)`, `UART_writeBuffer(buf,len)`, `UART_readBuffer(buf,len)`). The *_int* variants transfer write buffers in the background; in this case the buffer must not be changed until the respective `..._busy()` function returns 0.

Libraries that use the same peripheral cannot be combined, e.g. *millis* with `MIL_TIMER = 0` and *pwm* with timer 0 (channels 0 and 1), *pwm* with timer 1 and *tc16* with `TC16_NUM = 1`, *rtc* and *millis* with `MIL_TIMER = 2`, or *uart*, *uart_int*, *debug_serial* and *spi_usart* on the same USART. The UART libraries select the double-speed mode automatically and show a warning if the BAUD rate error is above 2.5% (e.g. 115200 BAUD at 8MHz); the default is 38400 BAUD.

### Notes on the V-USB Libraries
The ATmega48/88/168/328 has no USB peripheral. The libraries in the *v-usb* folder implement a low-speed USB HID device in software. They are based on [V-USB](https://github.com/obdev/v-usb) by OBJECTIVE DEVELOPMENT Software GmbH and have the same structure and API as the V-USB libraries of the [CH32V003 template](https://github.com/wagiminator/MCU-Templates/tree/main/CH32V003): all hardware-specific code is in *usb_handler.h/.c/.S* (the V-USB driver with the configuration derived from *config.h*), the descriptors are in *usb_descr.h*, the class functions in *usb_\<class\>.h/.c*.
- Copy all files of a library (including the assembler file *usb_handler.S*) into the *src* folder.
- Set the USB pins in *config.h*. The default is D+ on PD2 (INT0) and D- on PD7. D+ on PD3 uses INT1, every other pin the pin change interrupt of the port (B, C or D). D+ and D- must be on the same port.
- D- needs a 1.5k pull-up resistor (either to VCC or to the GPIO defined by `USB_PIN_DPU`).
- The USB data lines need 3.3V levels: either supply the MCU with 3.3V (note the maximum clock frequency at this voltage in the datasheet) or use 5V with 3.6V zener diodes on D+ and D-.
- `F_CPU` must be 12MHz, 16MHz or 20MHz from an external crystal (e.g. `F_CPU` and `CLKSRC` = 16000000 and `LFUSE = 0xFF` in the makefile). The receiver of V-USB tolerates only small clock deviations, so the internal RC oscillator cannot be used.
- The ATmega8 is not supported: the libraries call `usbPoll()` of V-USB from the watchdog interrupt, which the ATmega8 does not have. The library for the ATmega48 fits into its 4KB flash (about 2 to 2.7KB with a small example program).
- `usbPoll()` is called by the watchdog interrupt every 16ms, so the main program does not have to call it. The class functions (e.g. `KBD_press()`) only store the new report, it is sent with the next poll. The type and print functions wait until the host has fetched the report (at most 100ms per report). Since a control request (e.g. during the enumeration) is handled by `usbPoll()`, the host has to wait up to 16ms for each answer.
- `usb_configured()` returns 1 when the host has configured the device, e.g. `while(!usb_configured());` before the first key press.
- The USB interrupt must be able to start at any time with a short delay (interrupts disabled for at most 25 clock cycles at 12MHz, see the comments in *usb_handler.S*). Other interrupt routines must therefore enable the interrupts again at their beginning (`ISR(..., ISR_NOBLOCK)`). The interrupt-driven libraries of this template (e.g. *millis*, *uart_int*, *i2c_slave*) do not do this and can disturb the USB communication, as can the libraries that disable interrupts (*neo*) while they are active.
- The watchdog interrupt (`WDT_vect`) and the pin change interrupt of the USB port (if D+ is not on INT0/INT1) are used by the libraries, so the `WDT_...` functions of the template cannot be used.
- The bus reset of the host (at least 10ms) is detected by the poll every 16ms, so a short reset can be missed. The device then keeps its old address until the host repeats the reset.
- The keyboard LEDs (`KBD_getState()`) are set by the host with a SET_REPORT request on the control endpoint (there is no interrupt OUT endpoint).
- VID/PID and the strings can be set in *config.h*. The default VID/PID 0x1209/0xc003 is the same as in the CH32V003 libraries.
- License: V-USB is distributed under the GNU GPL v2 or v3. A firmware that uses the *v-usb* libraries must therefore also be distributed under the GPL (see the header of *usb_handler.h*). The other files of this template are CC BY-SA 3.0.

Most of the external device libraries in the [Libraries](https://github.com/wagiminator/MCU-Templates/tree/main/Libraries) folder (sensors, displays, memory, radio) work directly with the I2C and SPI libraries of this template. Libraries that include *i2c_dma* or *spi_tx* must be changed to *i2c* or *spi*.

## Compiling Firmware
### Using the Makefile
To use the *makefile*, some additional software components must be installed to set up the toolchain.

#### Install GCC Toolchain for Compiling
```
sudo apt install build-essential gcc-avr avr-libc
```

The ATmega328PB is not supported by avr-gcc 7.3 and avr-libc 2.0 (Debian, Ubuntu); the device support files in the *template/avr* folder are used instead. All other chips are supported natively.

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
Edit the *makefile* according to the needs of the project. Select the chip with `DEVICE` (default: atmega328p), the system clock with `F_CPU` and the frequency of the clock source with `CLKSRC` (default: 8MHz internal RC oscillator). `CLK_init()` sets the clock prescaler according to these values, e.g. `F_CPU = 1000000` with `CLKSRC = 8000000` runs the chip at 1MHz. The fuses `LFUSE`, `HFUSE` and `EFUSE` are set automatically for the selected chip. Use one of the following commands inside the *template* folder to compile/upload:

```
make all       compile and build <firmware>.elf/.bin/.hex/.asm
make hex       compile and build <firmware>.hex
make asm       compile and disassemble to <firmware>.asm
make bin       compile and build <firmware>.bin
make flash     compile and upload to MCU
make fuses     burn fuses of MCU
make clean     remove all build files
```

New chips run at 1MHz (internal 8MHz RC oscillator divided by 8). `make fuses` must be run once; it uses a slow ISP clock (100kHz), so it also works with these chips. The default fuses of the makefile:

| Chip | LFUSE | HFUSE | EFUSE | Settings |
|:-|:-:|:-:|:-:|:-|
| ATmega48/48A/48P/48PA/48PB | 0xE2 | 0xDD | 0xFF | internal 8MHz RC oscillator, brown-out detection at 2.7V |
| ATmega88/168 (A/P/PA/PB) | 0xE2 | 0xDD | 0xF9 | internal 8MHz RC oscillator, brown-out detection at 2.7V |
| ATmega328/328P | 0xE2 | 0xD9 | 0xFD | internal 8MHz RC oscillator, brown-out detection at 2.7V |
| ATmega328PB | 0xE2 | 0xD9 | 0xF5 | internal 8MHz RC oscillator, brown-out detection at 2.7V, CFD bit as delivered |
| ATmega8/8A | 0xA4 | 0xD9 | - | internal 8MHz RC oscillator, brown-out detection at 2.7V |

In all cases SPI programming is enabled, there is no bootloader and the EEPROM is erased during chip erase. For an external 16MHz crystal set `F_CPU = 16000000`, `CLKSRC = 16000000` and `LFUSE = 0xFF` (ATmega8: `LFUSE = 0xBF`, `HFUSE = 0xC9`). Never set the fuse RSTDISBL or DWEN: the chip can then no longer be programmed via ISP (avrprog refuses these settings unless forced).

### Using PlatformIO
- Install [PlatformIO](https://platformio.org). Linux/Mac users may also need to install [pyenv](https://realpython.com/intro-to-pyenv).
- Click on "Open Project" and select the *template* folder with the *platformio.ini* file.
- Edit the *platformio.ini* according to the needs of the project and your programmer (board, clock, fuses).
- Connect your programmer to the target board, click "Set Fuses" once, then click "Upload".

### Using the Arduino IDE
- Install the [Arduino IDE](https://www.arduino.cc/en/software) and [MiniCore](https://github.com/MCUdude/MiniCore).
- Open the *template.ino* file in the Arduino IDE.
- Select the board (e.g. "ATmega328"), the variant, the clock (e.g. "Internal 8 MHz"), "No bootloader", the programmer (e.g. "USBasp (MiniCore)") and the correct port.
- Click "Burn Bootloader" once to set the fuses, then click "Upload Using Programmer".

The *template.ino* sketch intentionally contains no code and serves only as an anchor for the Arduino IDE. Ensure that this *.ino* file has the same name as the folder in which it is located. Additionally, the subfolder *src* must be present, as this is where the code and libraries are located.

## Uploading Firmware
### Via ISP with a USBasp or USBtinyISP Programmer
Connect the programmer to the ISP pins of the microcontroller (standard 6-pin or 10-pin ISP header):

```
Programmer                  ATmega
+--------+                +-----------+
|    MOSI| -------------> |PB3 (MOSI) |
|    MISO| <------------- |PB4 (MISO) |
|     SCK| -------------> |PB5 (SCK)  |
|   RESET| -------------> |PC6 (RESET)|
|     VCC| -------------> |VCC, AVCC  |
|     GND| -------------> |GND        |
+--------+                +-----------+
```

- **avrprog**: Use the platform-independent open-source command-line tool [avrprog](https://pypi.org/project/avrprog/) (`pip install avrprog`). It supports the USBasp and the USBtinyISP, detects the programmer and the chip automatically and refuses fuse settings that would disable ISP:
  ```
  avrprog -f <firmware>.hex
  avrprog -B 10 -l 0xe2 -H 0xd9 -E 0xfd
  ```
- **Web app**: Use the [AVR ISP Programmer web app](https://wagiminator.github.io/apps/avrisp/). It only works in Chrome, Edge or Opera on a desktop computer.
- **Native app**: Use the [AVR ISP Programmer native app](https://github.com/wagiminator/MCU-Flash-Tools/tree/main/native_apps/AVRISP) for Linux, Windows and macOS. It has a graphical user interface and needs neither Python nor a browser.
- **avrdude**: [AVRDUDE](https://github.com/avrdudes/avrdude) supports all common ISP programmers, e.g. `avrdude -c usbasp -p m328p -U flash:w:<firmware>.hex:i`.

### Via Arduino Bootloader (Arduino Uno, Nano, Pro Mini)
Boards with an Arduino bootloader can also be flashed via their USB-to-serial converter without an ISP programmer. Do not change the fuses in this case (no `make fuses`) and set `F_CPU` and `CLKSRC` to the crystal frequency (e.g. 16000000). Then upload the HEX file with avrdude (Uno: 115200 BAUD, Nano with old bootloader: 57600 BAUD):
```
avrdude -c arduino -p m328p -P /dev/ttyUSB0 -b 115200 -U flash:w:bin/firmware.hex:i
```
Flashing via ISP erases the bootloader.

## Notes and Tips
- The template uses `F_CPU` = 8MHz from the internal RC oscillator by default, which works from 2.7V. Up to 10MHz requires 2.7V, up to 20MHz 4.5V (ATmega8A: up to 16MHz from 2.7V). The internal oscillator has a tolerance of +/-10% (calibrated about +/-1%), use a crystal for exact timing and high BAUD rates.
- `CLK_init()` sets the clock prescaler (CLKPR), so the fuse CKDIV8 does not matter. The ATmega8 has no prescaler, there the clock is set by the fuses alone.
- After a watchdog reset (also `RST_now()`), the watchdog stays enabled with the shortest period. If the watchdog is used, call `WDT_stop()` at the beginning of the program after reading the reset flags.
- `SLEEP_now_noBOD()` switches off the brown-out detector during sleep (P/PA/PB devices only), which reduces the current in POWER-DOWN (with watchdog off) to below 1uA.
- `ADC_read_VDD()` measures the internal bandgap reference (1.1V, ATmega8: 1.3V) with AVCC as reference and returns the supply voltage in mV. The bandgap voltage varies by +/-10% from chip to chip.
- `ID_DEV_read()` reads the signature on the P/PA/PB devices; on the other devices it returns the signature of the selected device. The PB devices have a unique serial number (`ID_SER_read(n)`).
- The NeoPixel library requires `F_CPU` >= 8MHz.
- The AVCC pin must also be connected to the supply voltage (also when the ADC is not used).

## Testing
The V-USB libraries were tested in the simulator [simavr](https://github.com/buserror/simavr) with a simulated low-speed USB host at bit level (NRZI coding, bit stuffing, CRC5/CRC16, keep-alive every 1ms, bus reset, control transfers with retries like a real host, interrupt endpoint) on the ATmega328P at 12, 16 and 20MHz, the ATmega168 at 20MHz and the ATmega88 at 12MHz, with D+ on INT0, INT1 and pin change interrupts of port B and C, with and without `USB_PIN_DPU`: enumeration, all descriptors, SET_CONFIGURATION, SET_IDLE, GET_REPORT, the reports of each class and the keyboard LEDs via SET_REPORT. The libraries have not been tested with a real USB host yet.

## Development Boards
- [ATmega Development Board (DIP)](https://github.com/wagiminator/AVR-Development-Boards/tree/master/ATmega_DevBoard_DIP) (ATmega8/168/328 in DIP package)
- [Arduino Uno](https://docs.arduino.cc/hardware/uno-rev3/), [Arduino Nano](https://docs.arduino.cc/hardware/nano/) (ATmega328P, 16MHz crystal)
- [USBasp (ATmega8A)](https://github.com/wagiminator/AVR-Programmer/tree/master/USBasp_SMD)
- [picoISP Programmer (CH552E)](https://github.com/wagiminator/AVR-Programmer/tree/master/picoISP_Programmer)
- [picoAVR - ISP/TPI/UPDI Combo Programmer](https://github.com/wagiminator/AVR-Programmer/tree/master/picoAVR_Programmer)

## Links
- [MCU Flash Tools](https://github.com/wagiminator/MCU-Flash-Tools)
- [avrprog on PyPI](https://pypi.org/project/avrprog/)
- [AVR ISP Programmer Web App](https://wagiminator.github.io/apps/avrisp/)
- [AVR ISP Programmer Native App](https://github.com/wagiminator/MCU-Flash-Tools/tree/main/native_apps/AVRISP)
- [AVR Programmers](https://github.com/wagiminator/AVR-Programmer)
- [AVR Development Boards](https://github.com/wagiminator/AVR-Development-Boards)
- [MiniCore](https://github.com/MCUdude/MiniCore)
- [AVR-LibC](https://github.com/avrdudes/avr-libc) (source of the ATmega328PB device files)
- [V-USB](https://github.com/obdev/v-usb) (software USB driver by OBJECTIVE DEVELOPMENT, GPL)
- [VUSB-AVR](https://github.com/wagiminator/VUSB-AVR) (projects with V-USB)
- [Microchip: ATmega328P](https://www.microchip.com/en-us/product/ATmega328P)
- [Microchip: ATmega328PB](https://www.microchip.com/en-us/product/ATmega328PB)
- [Microchip: ATmega168PB](https://www.microchip.com/en-us/product/ATmega168PB)
- [Microchip: ATmega8A](https://www.microchip.com/en-us/product/ATmega8A)
- [Microchip: Differences between ATmega328/P and ATmega328PB (AT15007)](https://www.microchip.com/en-us/application-notes/an42559)

## License

![license.png](https://i.creativecommons.org/l/by-sa/3.0/88x31.png)

This work is licensed under the Creative Commons Attribution-ShareAlike 3.0 Unported License ([CC BY-SA 3.0](http://creativecommons.org/licenses/by-sa/3.0/)).

The files *usb_handler.h/.c/.S* in *libraries/v-usb* contain V-USB by OBJECTIVE DEVELOPMENT Software GmbH and are licensed under the GNU GPL v2 or v3 (see the file headers).

The device support files in *template/avr* are part of [AVR-LibC](https://github.com/avrdudes/avr-libc) (modified BSD license, header file: Microchip license, see the file headers).
