# MCU Template for ATtiny13/13A Microcontrollers
## Overview
The ATtiny13A from Microchip (formerly Atmel) and its predecessor ATtiny13 are the smallest classic 8-bit AVR microcontrollers in 8-pin packages. They have only 1KB of flash and 64 bytes of SRAM, but they are cheap, robust and sufficient for many small tasks. They run at up to 20MHz from an external clock or at 9.6MHz or 4.8MHz from the internal RC oscillator and operate at a supply voltage of 1.8V (ATtiny13A, ATtiny13V) or 2.7V (ATtiny13) to 5.5V. Peripherals:
- a 10-bit ADC with 4 channels, internal 1.1V reference and an analog comparator
- an 8-bit timer (timer 0) with two PWM channels
- watchdog timer, brown-out detector, EEPROM, external and pin change interrupts, self-programming of the flash

There is no hardware UART, SPI or I2C. The chips are programmed via the ISP interface (SPI) with a programmer like the USBasp.

This template is a lightweight starting point for bare-metal firmware development in C with AVR-GCC without any IDE. It contains:
- a makefile, a PlatformIO configuration and a wrapper file for the Arduino IDE
- the system and GPIO functions
- an example program

Optional libraries for the internal peripherals and software interfaces are also included. They are made for the small memory: functions with constant parameters are macros or inline functions, there are no buffers except for the NeoPixel pixel data, and the serial interfaces work without timer and interrupt.

## Supported Microcontrollers

| Part | Pins (Package) | Flash | SRAM | EEPROM | `DEVICE` |
|:-|:-|-:|-:|-:|:-|
| ATtiny13A | 8 (PDIP8, SOIC8), MLF | 1KB | 64B | 64B | attiny13a (default) |
| ATtiny13, ATtiny13V | 8 (PDIP8, SOIC8), MLF | 1KB | 64B | 64B | attiny13 |

The ATtiny13A additionally has a power reduction register and can switch off the brown-out detector during sleep; the functions that are not available on the ATtiny13 are marked in the headers. Flash pages have 32 bytes, there is no boot section. The signature cannot be read by the firmware.

Available I/O pins: PB0-PB5 (6 I/O); PB5 is RESET (unless disabled by fuse, then the chip can no longer be programmed via ISP), PB3 is the input of an external clock.

## Pinout and Peripheral Mapping

```
              +-\/-+
RESET   PB5  1|°   |8  VCC
ADC3    PB3  2|    |7  PB2  ADC1  SCK
ADC2    PB4  3|    |6  PB1  OC0B  AIN1  INT0  MISO
        GND  4|    |5  PB0  OC0A  AIN0  MOSI
              +----+
```

| Port | ADC | Timer | AC | Other Functions |
|:-|:-|:-|:-|:-|
| PB0 |  | OC0A (PWM 0) | AIN0 | ISP MOSI, LED (template example) |
| PB1 |  | OC0B (PWM 1) | AIN1 | INT0, ISP MISO, UART TX (uart_soft default) |
| PB2 | ADC1 | T0 |  | ISP SCK, UART RX (uart_soft default) |
| PB3 | ADC3 |  |  | CLKI, debug TX (debug_serial default) |
| PB4 | ADC2 |  |  |  |
| PB5 | ADC0 |  |  | RESET, ISP RESET |

Notes:
- PWM 0 and PWM 1 are the channels of the *pwm* library, the *tc0* library uses OC0A (PB0) as square wave output and OC0B (PB1) as PWM output with adjustable period.
- All pins have pin change interrupts (one vector `PCINT0_vect`), PB1 also has the external interrupt INT0 with edge or level detection.
- The ADC has the references VCC and internal 1.1V. There is no temperature sensor and the bandgap cannot be measured by the ADC (only the comparator can use it).

## Template Structure

| Path | Description |
|:-|:-|
| template/makefile | Makefile for compiling, uploading and setting fuses (AVR-GCC, avrprog) |
| template/platformio.ini | Configuration file for PlatformIO ([MicroCore](https://github.com/MCUdude/MicroCore)) |
| template/template.ino | Wrapper file for compiling with the Arduino IDE ([MicroCore](https://github.com/MCUdude/MicroCore)) |
| template/src/main.c | Example program (blinking LED on PB0) |
| template/src/system.h | Clock, watchdog, sleep, power reduction, reset, interrupt, EEPROM, chip ID and fuse functions |
| template/src/gpio.h | GPIO, port, pin change and external interrupt, ADC and analog comparator functions |
| libraries/ | Optional libraries (see below) |

## Libraries
The *libraries* folder contains optional libraries. To use a library, copy the corresponding *.c* and *.h* files (*tc0* has only a header file) into the *src* folder of the template and include the header file in your program. Parameters such as pins, baud rate or clock rate can be set in the parameter section at the beginning of the respective header file. The APIs are the same as in the other MCU templates (e.g. ATtiny85, ATmega328P, CH32V003), so code can easily be ported.

| Library | Description | Flash | SRAM |
|:-|:-|-:|-:|
| debug_serial | Serial debug output (TX only, 8N1) on any pin, bit-banged with exact cycle timing, with print functions | 48 | 0 |
| flash | Self-programming of the flash (erase and write pages), needs the fuse SELFPRGEN | 126 | 0 |
| i2c_soft | Software I2C master (bit-banging) on any pins | 262 | 0 |
| millis | Millisecond counter using timer 0 (exact on average for every F_CPU) | 174 | 6 |
| neo | NeoPixel (WS2812B, SK6812, ...) driver with cycle-accurate bit-banging (F_CPU >= 8MHz) | 190 | 3 x `NEO_COUNT` |
| print | Print functions (numbers, strings, printf) for the serial libraries | 902 | 0 |
| pwm | 8-bit PWM on 2 channels using timer 0 (fast or phase-correct, inline functions) | 8 | 0 |
| spi_soft | Software SPI master (bit-banging) on any pins | 120 | 0 |
| tc0 | Timer 0: periodic timer, square wave output, PWM with adjustable period (inline functions) | - | 0 |
| uart_soft | Software UART (8N1, blocking, half-duplex) on any pins, bit-banged with exact cycle timing | 164 | 0 |

Flash and SRAM in bytes with all functions of the library compiled (`-Os`); unused functions are removed by the linker. The print functions are only linked if they are used: `printD()`, `printH()`, `printB()` and `printS()` need about 30 to 80 bytes each, but `printf` (`DEBUG_printf`, `UART_printf`) needs about 600 bytes of flash and 60 bytes of stack and is therefore not practical on these chips. Keep string constants short, they also take up SRAM.

All serial libraries provide functions for buffers with the same API (`SPI_writeBuffer(buf,len)`, `I2C_sendBuffer(addr,buf,len)`, `UART_writeBuffer(buf,len)`, ...).

Libraries that use timer 0 cannot be combined: *millis*, *pwm* and *tc0*.

How some of the libraries work:
- **uart_soft**: The bits are sent and sampled in assembler loops with a fixed number of clock cycles per bit, interrupts are disabled during a character. The start bit is detected by a polling loop of 3 cycles, the first data bit is sampled 1.5 bit times after the edge. Characters are only received while `UART_read()` waits for them (half-duplex, no buffer). A bit needs at least 16 clock cycles, e.g. 115200 BAUD at 9.6MHz. The internal RC oscillator should be calibrated (`HSI_CAL_write()`), its factory tolerance is too high for reliable communication in all conditions.
- **debug_serial**: The same TX routine as *uart_soft*, the print functions from *print*.
- **millis**: Timer 0 in CTC mode, the interrupt period is a multiple of the prescaler close to 1ms (e.g. 150 x 64 cycles at 9.6MHz), the interrupt adds the exact number of clock cycles to an accumulator.
- **tc0**: The period is set by OCR0A (CTC mode and fast PWM mode 7), so only OC0B can be used as PWM output with an adjustable period. In CTC mode OC0A toggles and gives a square wave with the frequency F_CPU / TC0_PRESC / (2 * n), e.g. for tones.

Most of the external device libraries in the [Libraries](https://github.com/wagiminator/MCU-Templates/tree/main/Libraries) folder are too large for these chips, but simple ones (e.g. small I2C sensors) work with *i2c_soft* and *spi_soft*.

## Compiling Firmware
### Using the Makefile
To use the *makefile*, some additional software components must be installed to set up the toolchain.

#### Install GCC Toolchain for Compiling
```
sudo apt install build-essential gcc-avr avr-libc
```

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
Edit the *makefile* according to the needs of the project. Select the chip with `DEVICE` (default: attiny13a), the system clock with `F_CPU` and the frequency of the clock source with `CLKSRC` (default: 9.6MHz internal RC oscillator). `CLK_init()` sets the clock prescaler according to these values, e.g. `F_CPU = 1200000` with `CLKSRC = 9600000` runs the chip at 1.2MHz. Use one of the following commands inside the *template* folder to compile/upload:

```
make all       compile and build <firmware>.elf/.bin/.hex/.asm
make hex       compile and build <firmware>.hex
make asm       compile and disassemble to <firmware>.asm
make bin       compile and build <firmware>.bin
make flash     compile and upload to MCU
make fuses     burn fuses of MCU
make clean     remove all build files
```

New chips run at 1.2MHz (internal 9.6MHz RC oscillator divided by 8). `make fuses` must be run once; it uses a slow ISP clock (100kHz), so it also works with these chips. The fuses of the makefile:

| Clock | LFUSE | HFUSE | Settings |
|:-|:-:|:-:|:-|
| 9.6MHz internal RC (default) | 0x7A | 0xFB | brown-out detection at 2.7V |
| 4.8MHz internal RC | 0x79 | 0xFB | brown-out detection at 2.7V |
| external clock on PB3 | 0x78 | 0xFB | brown-out detection at 2.7V |

In all cases SPI programming is enabled and the EEPROM is erased during chip erase. Set `F_CPU` and `CLKSRC` accordingly. For the *flash* library, self-programming must be enabled with `HFUSE = 0xEB`. Never set the fuse RSTDISBL or DWEN: the chip can then no longer be programmed via ISP (avrprog refuses these settings unless forced).

### Using PlatformIO
- Install [PlatformIO](https://platformio.org). Linux/Mac users may also need to install [pyenv](https://realpython.com/intro-to-pyenv).
- Click on "Open Project" and select the *template* folder with the *platformio.ini* file.
- Edit the *platformio.ini* according to the needs of the project and your programmer (board, clock, BOD).
- Connect your programmer to the target board, click "Set Fuses" once, then click "Upload".

### Using the Arduino IDE
- Install the [Arduino IDE](https://www.arduino.cc/en/software) and [MicroCore](https://github.com/MCUdude/MicroCore).
- Open the *template.ino* file in the Arduino IDE.
- Select the board "ATtiny13", the clock (e.g. 9.6 MHz internal), no bootloader, the programmer (e.g. USBasp) and the correct port.
- Click "Burn Bootloader" once to set the fuses, then click "Upload Using Programmer".

The *template.ino* sketch intentionally contains no code and serves only as an anchor for the Arduino IDE. Ensure that this *.ino* file has the same name as the folder in which it is located. Additionally, the subfolder *src* must be present, as this is where the code and libraries are located.

## Uploading Firmware
### Via ISP with a USBasp or USBtinyISP Programmer
Connect the programmer to the ISP pins of the microcontroller:

```
Programmer                  ATtiny13/13A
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
  avrprog -B 10 -l 0x7a -H 0xfb
  ```
- **Web app**: Use the [AVR ISP Programmer web app](https://wagiminator.github.io/apps/avrisp/). It only works in Chrome, Edge or Opera on a desktop computer.
- **Native app**: Use the [AVR ISP Programmer native app](https://github.com/wagiminator/MCU-Flash-Tools/tree/main/native_apps/AVRISP) for Linux, Windows and macOS. It has a graphical user interface and needs neither Python nor a browser.
- **avrdude**: [AVRDUDE](https://github.com/avrdudes/avrdude) supports all common ISP programmers, e.g. `avrdude -c usbasp -p t13 -U flash:w:<firmware>.hex:i`.

Circuits on PB0, PB1, PB2 and PB5 must not load the ISP signals too much during programming.

## Notes and Tips
- The template uses `F_CPU` = 9.6MHz from the internal RC oscillator by default, which works from 2.7V. Up to 10MHz requires 2.7V, up to 20MHz 4.5V (external clock). The internal oscillator has a tolerance of +/-10% (calibrated about +/-2%), calibrate `OSCCAL` (`HSI_CAL_write()`) for exact timing and serial communication.
- `CLK_init()` sets the clock prescaler (CLKPR), so the fuse CKDIV8 does not matter.
- After a watchdog reset (also `RST_now()`), the watchdog stays enabled with the shortest period. If the watchdog is used, call `WDT_stop()` at the beginning of the program after reading the reset flags.
- `SLEEP_now_noBOD()` (ATtiny13A only) switches off the brown-out detector during sleep, which reduces the current in POWER-DOWN (with watchdog off).
- The stack is in the 64 bytes of SRAM, together with all variables and string constants. Check the SRAM usage that the makefile shows and leave about 20 bytes for the stack (more with interrupts or nested functions).
- The NeoPixel library requires `F_CPU` >= 8MHz (e.g. 9.6MHz); each pixel needs 3 bytes of SRAM.
- `ID_DEV_read()` returns the signature of the selected device (0x1E9007), the fuses can be read with `FUSE_LOW_read()` and `FUSE_HIGH_read()`.

## Testing
The template and the libraries were tested in the simulator [simavr](https://github.com/buserror/simavr) (ATtiny13A and ATtiny13 at 1.2, 4.8, 9.6, 16 and 20MHz) with a test harness that emulates the external devices on the pins: serial receiver and transmitter (also with +/-2.6% BAUD rate deviation), SPI slave, I2C slave (EEPROM), NeoPixel decoder, voltages for the ADC and the comparator, square waves for the interrupts. The phase-correct PWM mode was checked at register level (simavr does not simulate its pin output correctly). They have not been tested on real hardware yet.

## Development Boards and Programmers
- [USBasp (ATmega8A)](https://github.com/wagiminator/AVR-Programmer/tree/master/USBasp_SMD)
- [USBtinyISP (ATtiny45)](https://github.com/wagiminator/AVR-Programmer/tree/master/USBtinyISP_ATtiny45_SMD)
- [picoISP Programmer (CH552E)](https://github.com/wagiminator/AVR-Programmer/tree/master/picoISP_Programmer)
- [picoAVR - ISP/TPI/UPDI Combo Programmer](https://github.com/wagiminator/AVR-Programmer/tree/master/picoAVR_Programmer)
- The ATtiny13A is pin compatible with the ATtiny25/45/85, so the ATtiny85 development boards can also be used (see [AVR Development Boards](https://github.com/wagiminator/AVR-Development-Boards)).

## Links
- [MCU Flash Tools](https://github.com/wagiminator/MCU-Flash-Tools)
- [avrprog on PyPI](https://pypi.org/project/avrprog/)
- [AVR ISP Programmer Web App](https://wagiminator.github.io/apps/avrisp/)
- [AVR ISP Programmer Native App](https://github.com/wagiminator/MCU-Flash-Tools/tree/main/native_apps/AVRISP)
- [AVR Programmers](https://github.com/wagiminator/AVR-Programmer)
- [MicroCore](https://github.com/MCUdude/MicroCore)
- [ATtiny85 template](https://github.com/wagiminator/MCU-Templates/tree/main/ATtiny85) (for more memory and USI, timer 1)
- [Microchip: ATtiny13A](https://www.microchip.com/en-us/product/ATtiny13A)

## License

![license.png](https://i.creativecommons.org/l/by-sa/3.0/88x31.png)

This work is licensed under the Creative Commons Attribution-ShareAlike 3.0 Unported License ([CC BY-SA 3.0](http://creativecommons.org/licenses/by-sa/3.0/)).
