# VW Polo STM8 switch nodes

Firmware for four small STM8 boards that I designed to fit inside original switch housings of my VW Polo 6R, plus the latching relay board they drive. One of the boards reads live engine data from the diagnostic port over OBD-II on CAN.

The boards were designed in 2025 (EasyEDA, manufactured by JLCPCB). In 2026 I moved the firmware from ST Visual Develop and Cosmic to PlatformIO and SDCC. All four nodes and the relay board are installed in the car and have been working since November 2026.

<table>
  <tr>
    <td align="center"><img src="docs/images/exhaust-button.png" width="160" alt="Exhaust node, 3D render"><br><b>Exhaust</b></td>
    <td align="center"><img src="docs/images/horn-button.png" width="160" alt="Horn node, 3D render"><br><b>Horn</b></td>
    <td align="center"><img src="docs/images/nuke-button.png" width="160" alt="Nuke node, 3D render"><br><b>Nuke</b></td>
    <td align="center"><img src="docs/images/underglow-button.png" width="160" alt="Underglow node, 3D render"><br><b>Underglow</b></td>
  </tr>
</table>

<img src="docs/images/relay-board.png" width="640" alt="Latching relay board, 3D render">

*3D renders from EasyEDA (top view). The boards themselves are mounted in the car. On the Exhaust board, R3 (120 Ω CAN termination) is drawn but not fitted.*

## Overview

| Node | What it does | Worth a look |
|---|---|---|
| Exhaust | Drives the vacuum solenoid of an exhaust flap from live OBD-II data | CAN at 500 kbit/s, OBD-II mode 01 polling, back-off when another tester is on the bus, hysteresis, fail-safe |
| Horn | Drives the compressor relay of an aftermarket air horn | Play time learned once and stored in EEPROM |
| Nuke | Master switch for all aftermarket accessories | Latching relays, battery voltage watch with automatic cut-off and restore |
| Underglow | Switches an accessory LED strip, with three modes | Two latching relays addressed through one H-bridge |
| Relay board | Latching relays switching the accessory supply lines | No coil current once switched |

```mermaid
flowchart LR
    OBD["OBD-II port<br/>diagnostic CAN"] <-->|"500 kbit/s"| EX["Exhaust node"]
    EX --> SOL["Exhaust flap<br/>vacuum solenoid"]
    HO["Horn node"] --> HC["Air horn<br/>compressor relay"]
    NU["Nuke node"] -->|"coil pulses"| RB["Latching relay board"]
    UG["Underglow node"] -->|"coil pulses"| RB
    RB --> ACC["Accessory supply lines<br/>and LED strip"]
    IGN["Ignition 12 V"] -.-> EX & HO & NU & UG
```

## Hardware

Common to the four switch boards (schematics in [`docs/schematics`](docs/schematics)):

- **MCU:** STM8AF5286 (automotive STM8A line, 64 KB flash, 6 KB RAM, data EEPROM), clocked from its internal 16 MHz RC oscillator.
- **Supply:** ignition 12 V, SMF18A TVS diode, AP7370 5 V LDO.
- **Switch:** push button and two indicator LEDs on the original switch connector. The indicator LEDs were fed from 12 V in the original switch; their series resistors were changed so the MCU drives them at 5 V.
- **Outputs:** a logic-level MOSFET with a freewheeling diode (Exhaust, Horn), or a TI DRV8220 H-bridge for the latching relay coils (Nuke, Underglow).
- **Exhaust only:** SIT1050 CAN transceiver (TJA1050 compatible) with its silent pin under MCU control, PESD1CAN ESD protection.
- **Programming:** SWIM pads, ST-Link V2.

The relay board carries 16 A latching relays (Nuke: ignition, lighting and ceiling lines) and two latching DPDT relays plus a small signal relay (Underglow). Bidirectional TVS diodes clamp the coil lines.

**Relay board mounting.** Three 3D printed mounts (ABS, for the heat inside a parked car) clip into free positions of the car's original relay carrier. The relay board sits on them and is held by two M3 screws through mounts 1 and 2: the screw head goes into the 5.9 mm counterbore under the mount and the nut sits on top of the board. Mount 3 only supports the board. Pockets on top of the mounts clear the through-hole pins under the board.

<img src="docs/images/relay-mounts-assembly.png" width="560" alt="Relay board on its three mounts, SolidWorks assembly">

*SolidWorks assembly: the relay board (transparent) on its three mounts, clip side at the back.*

## Exhaust node

**Modes.** A short press cycles through closed, automatic and open. A 3 s press stores the current mode in EEPROM. Two LEDs show the mode. With a blank EEPROM (first power-up) the valve stays closed and the LEDs show a pattern that matches none of the three modes until the first press, so a missing configuration is visible.

**OBD-II polling.** In automatic mode the node sends one mode 01 request every 50 ms with physical addressing (request 0x7E0, response 0x7E8), rotating through four PIDs:

| PID | Value | Raw unit used in the code |
|---|---|---|
| 0x05 | Coolant temperature | °C + 40 |
| 0x0C | Engine speed | rpm × 4 |
| 0x49 | Accelerator pedal position D | raw byte |
| 0x0D | Vehicle speed | km/h |

Each value expires 500 ms after its last valid answer. Thresholds are compared in raw units, so the firmware does no scaling at run time. The pedal thresholds come from the raw range measured on this car's pedal sensor (about 52 to 189), not from the theoretical 0 to 255.

**Decision.** The flap opens when the coolant is at 60 °C or more, the engine at 1800 rpm or more, the pedal at 65 % of its travel or more and the car at 10 km/h or more. It closes at once below 55 °C or below 5 km/h, and 3 s after the engine drops below 1500 rpm or the pedal below 50 %. Any missing or expired value closes it.

**Sharing the diagnostic port.** The port is meant for one tester at a time, so the node behaves as a polite guest:

- It starts in listen-only mode, with both the CAN controller (silent mode) and the transceiver (silent pin) unable to transmit.
- Any frame with an identifier other than 0x7E8 means another tool is talking: the node falls back to listen-only for 5 s, and the timer restarts with every foreign frame.
- A negative response (0x7F 0x01) to an unsupported PID is ignored.

**Bit timing and clock.** 16 MHz with a prescaler of 2 and 1 + 12 + 3 time quanta gives 500 kbit/s with the sample point at 81.25 %. The internal RC oscillator was 1.03 % slow on this chip, measured on the bit rate with a CL2000 CAN logger. The HSI trim value 7 brought it to +0.27 %. The trim is per chip (`HSI_TRIM` in `main.c`) and has to be measured again for another board.

## Horn node

A short press (under 0.5 s) plays the horn for the stored time, and another press stops it. Holding the button plays it for as long as it is held.

The play time is learned: at power-up with the button held, or when no valid time is stored, the LED blinks and the next press is recorded (0.5 to 5 s). The time is stored in EEPROM and confirmed by fast blinking.

## Nuke node

A press cuts all aftermarket accessories through the latching relays (110 ms coil pulse) and stores the state in EEPROM, so the cut survives an ignition cycle. Another press restores them if the battery is at 12 V or more.

The node also watches the battery: below 12.0 V for 30 s it cuts automatically, and it restores after 10 s above 13.5 V (alternator charging). The voltage comes from the ADC through a 30 kΩ / 10 kΩ divider, sampled every 10 ms and smoothed by an exponential moving average (factor 1/16). An unreadable stored state is treated as "cut".

## Underglow node

A short press cycles through off and two on modes. A 3 s press stores the mode in EEPROM.

The LED strip uses two latching relays: one switches the strip, the other selects its supply line (ignition or lighting circuit). The DRV8220 gives a 50 ms pulse of the required polarity, and a MOSFET drives a small signal relay that routes the pulse to the right coil. One H-bridge therefore serves two latching relays.

## Firmware design

- **Bare-metal super loop, no interrupts.** Each node is a state machine (an enum and a switch), and every step returns quickly, so the loop never blocks.
- **1 ms time base.** TIM1 runs free at 16 MHz / 16000, and `Millis()` returns its 16-bit counter, which wraps every 65.536 s. Elapsed times are written `(uint16_t)(Millis() - start)`. SDCC uses a 16-bit `int`, so the plain subtraction already wraps correctly on STM8. The cast keeps it correct on a compiler with a 32-bit `int`, where the operands would be promoted to signed `int` and the comparison would break at the wrap.
- **Debounce.** A button state is accepted after 20 identical samples taken 1 ms apart.
- **EEPROM with integrity check.** One 16-bit value is stored with its one's complement (one 4-byte word write at 0x4000) and read back after writing. A mismatch reads as invalid, and each node then falls back to a safe default.
- **Bounded waits.** The ADC conversion and the EEPROM programming waits time out after 10 ms.
- **Independent watchdog,** refreshed once per loop.
- **Unused pins** are configured as push-pull outputs driven low.
- **Compiler note.** With SDCC 4.2.0, `--opt-code-size` produced code that did not do what the C source says on this project. The fault was found by reading the generated assembly, and `platformio.ini` removes the option.

## Building and flashing

Requires [PlatformIO](https://platformio.org/) (CLI or VS Code extension). The `ststm8` platform installs SDCC and the ST standard peripheral library.

```sh
pio run                                  # build the four firmwares
pio run -e exhaust_button                # build one node
pio run -e exhaust_button -t upload      # flash it with an ST-Link V2 (SWIM)
```

Build sizes with the SDCC 4.1.0 package of PlatformIO:

| Environment | Flash | RAM |
|---|---|---|
| `exhaust_button` | 10 146 B | 61 B |
| `horn_button` | 8 985 B | 28 B |
| `nuke_button` | 9 338 B | 32 B |
| `underglow_button` | 9 488 B | 29 B |

## Repository layout

```
boards/stm8af5286.json      PlatformIO board definition
lib/common/                 drivers shared by the four nodes: adc, button, can, eeprom, obd, timer, watchdog
src/<node>_button/main.c    one application per node
src/stm8s_conf.h            ST library configuration
docs/images/                3D renders (EasyEDA) and the mount assembly (SolidWorks)
docs/schematics/            schematics (PDF)
```

Schematics are published as PDF. The PCB layout sources, the Gerber files and the files of the 3D printed mounts are not part of this repository.

## License

The firmware is under the [MIT License](LICENSE). `src/stm8s_conf.h` comes from STMicroelectronics and keeps its own license (MCD-ST Liberty SW License Agreement V2, see its header).

This is a personal project. Check your local road regulations before modifying a vehicle.
