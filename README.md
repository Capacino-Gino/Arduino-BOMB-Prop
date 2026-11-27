English | [繁體中文](README.zh-TW.md)
# Arduino BOMB Prop

A countdown bomb prop built using an Arduino (ATmega8A / Arduino-compatible board), a 4x4 matrix keypad, and a 16x2 LCD. Suitable for board games, escape rooms, murder mystery games, birthday surprises, and other entertainment scenarios.

> **Note:** This project is intended for gaming and theatrical purposes only. It does not contain any real explosives. Do not place it in public areas, and avoid designing or using the prop in a way that could cause it to be mistaken for a real dangerous device.

## Demo Video

[![DIY Arduino Bomb Prop for Games — Defuse It or BOOM!](https://img.youtube.com/vi/COiXi2ehVNQ/hqdefault.jpg)](https://www.youtube.com/watch?v=COiXi2ehVNQ)

> Click the image above to watch the project demonstration on YouTube!

## Features

- Enter the activation password to start the countdown. Default countdown: 40 seconds; configurable from 1–999 seconds.
- Customizable defuse password (up to 16 digits).
- Buzzer and LED flash faster during the final 10 seconds.
- Random events: add 10 seconds, subtract 10 seconds, or trigger an instant explosion effect.
- Password hint feature before activation.
- Toggle the buzzer, LED, and LCD backlight with a single key.
- Press the D key three times quickly to shut down the prop; it restarts automatically after 10 seconds.
- After an explosion or successful defusal, press `*` to return to the standby screen without rebooting. The configured countdown time and defuse password are retained (until power-off).

## Hardware Requirements

| Component | Description |
|---|---|
| Microcontroller | ATmega8A-PU (or Arduino Uno/Nano or another compatible board) |
| Display | 16x2 LCD (HD44780, 4-bit mode) |
| Keypad | 4x4 keypad module or 16 individual push buttons |
| Passive Buzzer | Driven using a transistor (C1815) |
| LED | Yellow LED + current-limiting resistor |
| Power Supply | 3 × AA batteries + power switch |
| Other | Capacitors and resistors (LCD backlight, contrast, etc.) |

If the LCD backlight current exceeds 20 mA, a transistor driver must be used.

**Wiring Diagram (Fritzing):**

![Circuit Diagram](docs/circuit.jpg)

## Pin Mapping

| Function | Pin |
|---|---|
| LCD (RS, E, D4, D5, D6, D7) | A0, A1, A2, A3, A4, A5 |
| LED | D2 |
| LCD Backlight (BACKLIGHT) | D3 |
| Buzzer | D4 |
| Keypad Rows (Row 1–4) | D5, D6, D7, D8 |
| Keypad Columns (Col 1–4) | D12, D11, D10, D9 |

## Software Requirements

- Arduino IDE
- Library: [Keypad](https://github.com/Chris--A/Keypad) (can be installed through the Arduino Library Manager)
- `LiquidCrystal` and `avr/wdt.h` are built-in libraries and do not require separate installation.

## Upload Instructions

### A. Arduino Uno / Nano

1. Install the **Keypad** library through the Library Manager.
2. Open `src/Arduino-BOMB-Prop.ino`, select the correct board and port, and upload the sketch.

### B. Bare ATmega8A-PU Chip

1. **Install MiniCore:**

   Go to Preferences → Additional Boards Manager URLs and add:

   `https://mcudude.github.io/MiniCore/package_MCUdude_MiniCore_index.json`

   Then open Boards Manager and install **MiniCore** by MCUdude.

2. **Select MiniCore → ATmega8** and configure the Tools menu as follows:

   - Clock: `8 MHz internal` (No external crystal is used in this wiring. Since the voltage of 3 × AA batteries will drop below 4.5V, using a 16 MHz external clock is not recommended.)
   - BOD: `2.7V`
   - Bootloader: `Yes` (allows future uploads via USB-TTL) or `No` (use ISP programming exclusively).

3. **Connect an ISP programmer:**

   Use a USBasp, or use an Uno/Nano loaded with the `ArduinoISP` example as an ISP programmer.

   | ISP Signal | ATmega8A Physical Pin |
   |---|---|
   | MOSI | 17 (PB3) |
   | MISO | 18 (PB4) |
   | SCK | 19 (PB5) |
   | RESET | 1 (PC6) |
   | VCC / GND | 7, 20 / 8, 22 |

   When using Arduino as ISP:

   Connect Uno D11/D12/D13/D10 to MOSI/MISO/SCK/RESET respectively.

   Add a 10µF capacitor between the Uno RESET and GND pins, then select **Arduino as ISP** as the programmer in the IDE.

4. **Click "Burn Bootloader" first:**

   This step also writes the clock fuse settings.

   The factory default clock is the internal 1 MHz oscillator. If this step is skipped, the chip will run at 1 MHz while the sketch is compiled for 8/16 MHz, causing the countdown and sound effects to run 8 or 16 times slower.

   ⚠️ Never select an external clock without connecting a crystal or external clock source. Otherwise, the chip may stop functioning until an external clock is supplied.

5. **Upload the sketch:**

   - **Bootloader = Yes:** Connect a USB-TTL adapter:
     - `TX → Pin 2 (RXD)`
     - `RX → Pin 3 (TXD)`
     - Connect GND together.
     - `DTR → 100nF capacitor → Pin 1 (RESET)` for automatic reset.

     After this, uploads work just like an Arduino Uno.

   - **Bootloader = No:** Use **Upload Using Programmer** (Ctrl+Shift+U) every time.

## Keypad Layout

```text
[1] [2] [3] [A]
[4] [5] [6] [B]
[7] [8] [9] [C]
[*] [0] [#] [D]
```

## Operation Instructions

### Standby Screen (ENTER PASSWORD)

| Key | Function |
|---|---|
| 0–9 | Enter the activation password (displayed as `*`) |
| `*` | Clear the current input |
| `#` | Confirm. If the password is correct, the countdown starts. Otherwise, `ERR` is displayed. |
| `A` | Set the countdown duration (SET TIME). Enter the number of seconds and press `#` to confirm. Range: 1–999 seconds. Values outside this range are automatically clamped. Pressing `#` without entering any digits keeps the current setting and returns to standby. |
| `B` | Set the defuse password (SET DEFUSE). Enter the password and press `#` to confirm. If no digits are entered before pressing `#`, `EMPTY! ENTER...` is displayed and the system continues waiting for input. |
| `C` | Reveal the next correct password digit for 1 second and automatically enter it. Minimum interval: 3 seconds. |

The default activation password is `7355608` (can be modified in the source code).

### Countdown Mode (BOMB ARMED) and Defuse Mode

| Key | Function |
|---|---|
| `B` | Enter defuse mode and input the defuse password. |
| `A` | Trigger a random event (45% chance of +10 seconds, 45% chance of -10 seconds, 10% chance of an instant explosion effect). If the countdown reaches zero after subtracting 10 seconds, the explosion effect is triggered immediately. |
| `C` | Toggle the buzzer, LED, and backlight ON/OFF. |

In defuse mode, `A` and `C` still work and the countdown keeps running. Defuse mode cannot be cancelled; you can only defuse or explode. Enter the password and press `#`:

- Correct password: Successfully defused (`DEFUSED! GOOD JOB!`).
- Incorrect password, or no defuse password configured: The explosion effect is triggered immediately.

Press `*` to clear the current input.

### Results

Every key press produces a short beep (unless the buzzer is toggled off).

- **Explosion:** The LCD displays `!!! BOOM !!!` and `GAME OVER`, and the backlight is forced ON. The buzzer and LED continue flashing.
- **Successful Defusal:** The LED and backlight remain continuously ON.
- After either result, press `*` to return to the standby screen. The buzzer, LED, and backlight toggles will be restored to their defaults.

### Shutdown

In standby, configuration, or countdown mode, press the `D` key three times quickly (with less than 1 second between each press).

The system will turn off the display and outputs, then automatically restart after 10 seconds using the watchdog timer.

Shutdown cannot be triggered after an explosion or successful defusal. Press `*` to return to standby instead.

## Example Usage

1. After powering on, press `A`, enter the desired countdown duration (e.g. `60`), and press `#`.
2. Press `B`, enter the defuse password (e.g. `6789`), and press `#`.
3. Enter the activation password (default: `7355608`) and press `#` to start the countdown.
4. During the countdown, press `B`, enter `6789`, and press `#` to successfully defuse the prop.

## Customizable Settings

| Setting | Location |
|---|---|
| Activation Password | `CORRECT_PASSWORD` |
| Default Countdown Duration | `countdownTime`, `configuredTime` (both use the same value) |
| Random Event Probabilities and Time Adjustments | `handleRandomEvent()` |
| Pin Assignments | `#define` statements and `rowPins` / `colPins` at the beginning of the source file |

## Known Limitations

- Random seed generation reads from A6. The ATmega8A-PU (DIP-28) does not have an A6 pin, so the reading is floating noise. The seed is additionally mixed with `millis()` and `micros()` for extra variation.
- Configured countdown time and defuse password are not saved after a reboot (EEPROM is not used).
- Random events (the `A` key) use `delay()`, which pauses the countdown for about 1.5 seconds while executing.
- Countdown duration uses integer seconds, with a maximum of three digits (999 seconds).

## License

This project is licensed under the [MIT License](LICENSE).