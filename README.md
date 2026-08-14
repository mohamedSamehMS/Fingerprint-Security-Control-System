<picture>
  <source media="(prefers-color-scheme: dark)" srcset="docs/images/iti-logo-dark.png">
  <source media="(prefers-color-scheme: light)" srcset="docs/images/iti-logo-light.png">
  <img alt="ITI - Information Technology Institute" src="docs/images/iti-logo-light.png" width="260">
</picture>

# Fingerprint-Based Security & Control System

![Language](https://img.shields.io/badge/language-C-blue) ![Platform](https://img.shields.io/badge/platform-ATmega32-red) ![Toolchain](https://img.shields.io/badge/toolchain-AVR--GCC-orange) ![Simulation](https://img.shields.io/badge/simulated-Proteus-6366f1) ![License](https://img.shields.io/badge/license-MIT-green) ![Status](https://img.shields.io/badge/status-defended%20%26%20certified-brightgreen)

An industrial-grade embedded access control and automation system built on the ATmega32 microcontroller. It bridges biometric authentication with physical hardware control: authorized users unlock the system by fingerprint and gain menu-driven control over connected devices, while unauthorized attempts trigger multi-layered security protocols.

Graduation project for the AVR Embedded Systems track at the Information Technology Institute (ITI). Code-complete, certified, and defended after several rounds of deep code review.

> Built on and extending the driver stack from [AVR-Driver-Library](https://github.com/mohamedSamehMS/AVR-Driver-Library) — this repo contains the drivers as they exist in the final, frozen/defended build, plus the full application layer on top of them.

## Table of Contents

- [Overview](#overview)
- [Architecture](#architecture)
- [State Machine](#state-machine)
- [Engineering Highlights](#engineering-highlights)
- [Testing & Simulation](#testing--simulation)
- [Hardware](#hardware)
- [Build](#build)
- [Operation](#operation)
- [Troubleshooting](#troubleshooting)
- [Repository Layout](#repository-layout)

---

## Overview

At its core, the system uses an R307 optical fingerprint sensor to capture and match biometric templates. Rather than making the microcontroller process raw fingerprint images, the R307's internal DSP handles the biometric matching itself — the ATmega32 communicates with it over a binary UART protocol, mapping the sensor's internal Page IDs to a dynamic user database stored in an external 24C08 EEPROM. This lets the system associate physical fingerprints with human-readable names for a personalized experience, without ever touching image data.

### Real-World Applications

The architecture generalizes beyond a single fingerprint door lock:

- **Smart access control** (door locks / gates) — the primary use case. Scan a finger to unlock; the Admin PIN gives maintenance personnel a fallback if the sensor is dirty or malfunctioning.
- **Automotive push-to-start ignition** — only authenticated drivers trigger the ignition relay or control subsystems like wipers/AC actuators.
- **Industrial machine authorization** — restrict dangerous machinery to trained, enrolled operators, with identity logged via the EEPROM name on access.
- **Smart home / vault management** — securing a personal safe or hub, with the LCD providing real-time status, greetings, and menu-driven device control.

---

## Architecture

The firmware is strictly layered into MCAL → HAL → APP, with a one-way dependency: application logic never touches hardware registers directly, and lower layers never know about upper-layer state.

![Layered architecture diagram](docs/images/architecture-diagram.svg)

- **MCAL (Microcontroller Abstraction Layer)** — direct ATmega32 register access: `DIO`, `USART`, `TWI`, `Timer0`/`Timer1`, `EXTI`, global interrupt control (`GLBI`), `Watchdog`.
- **HAL (Hardware Abstraction Layer)** — drivers for external components: `LCD`, `R307` fingerprint sensor, `EEPROM`, `Servo`. Translates business intent into protocol commands.
- **APP (Application Layer)** — the system orchestrator, split into `Core` (FSM + hardware pin mapping), `Control` (buzzer/relays/LEDs + Timer1 idle/alarm ISR), `UI` (LCD rendering + menu navigation), and `UserManagment` (EEPROM traversal + R307 enrollment wrappers).

Each module follows a consistent convention: `*_INT.h` (public API — the only thing the layer above may call), `*_PROG.c` (implementation), `*_CONFIG.h` (compile-time tunables like pins and timeouts).

## State Machine

A 16-state FSM drives the entire system: idle fingerprint scanning, PIN-protected admin functions, fingerprint enrollment/deletion/modification, device control, and configurable idle-timeout/alarm-lockout settings persisted to EEPROM.

![Simplified FSM diagram](docs/images/fsm-diagram.svg)

The full transition table lives in [`APP/Core/APP_StateMachine.c`](APP/Core/APP_StateMachine.c); the diagram above groups the 16 real states into 7 functional clusters for readability (e.g. individual arcade text-entry character states are collapsed into their parent box).

---

## Engineering Highlights

This project goes well beyond a basic prototype, applying real defensive-programming practices:

- **Non-blocking state machine.** Fingerprint enrollment runs as a non-blocking UART state machine, and all timekeeping is interrupt-driven via Timer1. The LCD stays responsive and buttons keep working even while the system is mid-scan.
- **Timer1 multiplexing.** With only one 16-bit hardware timer available, Timer1 runs in Fast-PWM-ICR1 mode to drive the servo's 50Hz signal, while its Overflow Interrupt *simultaneously* derives a 1-second tick for idle/alarm timeouts (50 overflows × 20ms = 1s) — one physical event serving two purposes.
- **Dynamic, sparse-safe EEPROM database.** Deleting a user out of order leaves a gap that's correctly reclaimed on the next enrollment; navigation menus skip empty slots automatically.
- **Brute-force protection.** Three consecutive failed fingerprint scans trigger a continuous buzzer alarm and lockout, clearable only via a 4-digit Admin PIN (which itself limits the user to 3 attempts).
- **Ghost-fingerprint cleanup.** Cancelling enrollment after the finger is scanned but before a name is entered actively deletes the orphaned template from the R307 sensor.

**The harder problems — and how each was actually diagnosed and fixed — are documented in full in [`docs/engineering-retrospective.md`](docs/engineering-retrospective.md):** the flash self-reported-vs-actual discrepancy, the `-O0` vs. `-Os` overflow crisis, the Timer1 CTC-vs-Fast-PWM-ICR1 conflict, the JTAG fuse lock on PC2–PC5, the alarm/idle-timeout security bypass and its double-pause follow-up bug, the binary-safe UART protocol fix for the R307, and the deliberate interrupt-driven → polled simplification for the alarm reset button.

---

## Testing & Simulation

The system was never built hardware-first. Every layer — FSM logic, menu navigation, EEPROM handling, and later the R307 binary protocol itself — was proven in Proteus simulation before touching physical components.

![Testing methodology diagram](docs/images/testing-methodology.svg)

Because the real R307 sensor wasn't available for the early simulation work, a **second simulated MCU** was built purpose-built to act as a "smart dummy sensor" — speaking the actual binary UART protocol (headers, checksums, packet-length framing) rather than just stubbing out a response. This caught the packet-length synchronization bug (`+2` vs `+3` for the checksum byte) before any physical hardware was involved.

Moving to real hardware then surfaced the class of bugs simulation can't: a 16MHz-vs-8MHz crystal mismatch that broke both timing and UART baud rate, and the ATmega32's JTAG fuse silently locking `PC2`–`PC5`. Both are covered in detail in the [engineering retrospective](docs/engineering-retrospective.md), §7.

---

## Hardware

| Component | Interface | Role |
|---|---|---|
| ATmega32 MCU (8MHz) | — | Core controller |
| R307 fingerprint sensor | UART | Biometric enrollment/matching |
| 24C08 EEPROM | I2C (TWI) | Persists user records, admin PIN, idle-timeout/alarm-lockout settings |
| 16×2 LCD | 4-bit parallel | UI display |
| 4× push buttons | DIO | Navigation / input |
| Buzzer | DIO | Audio feedback (access granted/denied, alarm) |
| 3× status LEDs | DIO | Green / Yellow / Red system status |
| 4× controllable devices (LED/relay) | DIO | User-controlled outputs |
| Servo motor | Timer1 Fast-PWM (`OC1A`/ICR1) | Physical lock actuation |

### Pin Mapping

![Wiring overview diagram](docs/images/wiring-diagram.svg)

| Peripheral | Component Pin | ATmega32 Pin | Notes |
|---|---|---|---|
| R307 Sensor | TX / RX | PD0 (RX) / PD1 (TX) | Cross-wire (MCU TX → sensor RX) |
| 24C08 EEPROM | SCL / SDA | PC0 / PC1 | Needs 4.7kΩ pull-ups |
| LCD (4-bit) | RS / RW / EN, D4–D7 | PORTA | Kept on its own port to avoid conflicting with buttons |
| Push Buttons | UP / DOWN / SEL / BACK | PB0 / PB1 / PB2 / PB3 | |
| Buzzer | + | PC4 | |
| Control LEDs | LED1 / LED2 / LED3 / LED4 | PC2 / PC3 / PC5 / PC6 | |
| Servo Motor | Signal | PD5 (`OC1A`) | Hardware PWM pin — power the servo from a separate 5V supply, shared ground |
| Status LEDs | Green / Yellow / Red | PD4 / PD3 / PD6 | Reassigned off PD5 to make room for the servo |

---

## Build

- **Toolchain:** AVR-GCC, Eclipse + AVR-Eclipse plugin project
- **Optimization:** `-Os` is **required**, not a preference — `-O0` overflows the 32KB flash budget (see retrospective, §1)
- **Footprint:** ~43% flash, ~31% SRAM in the final build, confirmed via `.map`/`.elf` analysis rather than self-reported figures
- Simulation and testing methodology: see [Testing & Simulation](#testing--simulation) above

### Before Flashing

- **`F_CPU`** must be set to `8000000UL` in `USART_CONFIG.h` and `SERVO_CONFIG.h`, matching the physical 8MHz crystal — a mismatch here breaks both Timer1 timing and the UART baud rate (see retrospective, §7).
- **JTAG fuse:** the ATmega32 locks `PC2`–`PC5` to the JTAG interface by default. Disable the `JTAGEN` fuse in your programmer software or the buzzer and control LEDs will not respond.

---

## Operation

### Login

- **Fingerprint:** on boot the LCD shows `SECURE DOOR` / `Scan Finger...`. A matching scan greets the user by name and opens the Dashboard.
- **Admin PIN:** entering the alarm state (after 3 failed scans) or the System menu prompts for the 4-digit Admin PIN (default `1234`). Pressing `SELECT` directly from the Idle screen also jumps straight to Admin PIN entry — a maintenance bypass that lets an administrator log in even if the fingerprint sensor is dirty, damaged, or a user simply isn't enrolled yet.

### Dashboard

- **Control Menu** — scroll through 4 devices and the servo. `SELECT` toggles a device, or cycles the servo through 0° → 90° → 180°.
- **System Menu** (PIN-gated) — Fingerprint Management and Timer Settings.
- **BACK** from the Dashboard logs out and turns off every connected device.

### System Settings

- **Idle Timeout** — 15s / 30s / 60s / 120s, default 30s.
- **Alarm Lockout** — 0s / 30s / 60s / 120s. `0s` means the alarm requires the Admin PIN to clear manually (secure default).
- Settings persist to EEPROM across reboots.

### Fingerprint Management (PIN-gated)

1. **Add User** — scans a finger twice, then prompts for a name via arcade-style text entry.
2. **Delete User** — scroll the saved-user list, `SELECT` to delete.
3. **Modify** — edit a name or re-scan a fingerprint.

**Arcade text entry:** `UP`/`DOWN` cycles characters (A–Z, 0–9), `SELECT` confirms and advances, `BACK` acts as backspace — pressed at the very start of a name, it cancels enrollment and deletes the newly-scanned fingerprint from the sensor (ghost cleanup).

### Alarm & Security Protocol

1. 3 consecutive unrecognized scans trigger `ALARM` — buzzer on, LCD shows `ALARM!` / `Press for PIN`.
2. Any button press prompts for the Admin PIN.
3. Correct PIN clears the alarm and returns to Idle. 3 incorrect attempts re-locks into `ALARM`.
4. If **Alarm Lockout** is set above `0s`, the alarm also auto-clears after that duration without a PIN — an intentional fail-safe, off by default.

---

## Troubleshooting

| Symptom | Likely Cause |
|---|---|
| LCD shows garbage characters | Check LCD wiring against `LCD_CONFIG.h` (port assignment, 4-bit mode) |
| Buzzer / control LEDs don't respond | `JTAGEN` fuse still enabled — see **Before Flashing** |
| R307 sensor unresponsive / "Sensor Err!" | Check TX/RX are cross-wired and `F_CPU` matches the physical crystal |
| Servo jitters or resets the MCU | Servo is drawing too much current from the MCU regulator — use a separate 5V supply, shared ground |
| Random resets / garbled state, worse in simulation | SRAM exhaustion — confirm `-Os` is set, avoid large local string buffers in state handlers |

---

## Repository Layout

```
main.c, STD_TYPES.h, BIT_MATH.h    - entry point and shared type/bit-manipulation helpers

APP/
├── Core/            - FSM dispatcher (APP_StateMachine), hardware pin mapping
├── Control/          - buzzer, relays, LEDs, Timer1 idle/alarm ISR
├── UI/                - LCD rendering, menu navigation
└── UserManagment/     - EEPROM traversal, R307 enrollment wrappers

HAL/
├── LCD/               - 4-bit parallel LCD driver
├── R307/              - fingerprint sensor binary UART protocol driver
├── EEPROM/            - 24C08 I2C driver
└── SERVO_MOTOR/       - Timer1 Fast-PWM servo driver

MCAL/
├── DIO_*.{c,h}         - digital I/O (flat, no subfolder)
├── USART/              - UART driver
├── TWI/                - I2C driver
├── TIMERS/              - Timer0 + Timer1 drivers
├── EXTI_INTERRUPT/     - external interrupt driver
├── INTERRUPTS/          - global interrupt enable/disable (GLBI)
└── WATCHDOG/            - watchdog timer driver

docs/
├── engineering-retrospective.md   - full write-up of every hard problem hit and fixed
└── images/                         - architecture, FSM, testing, and wiring diagrams + ITI logo
```

---

## Status

Code-complete, defended, and certified. This repository is a frozen snapshot of the final defended build; ongoing driver development continues in [AVR-Driver-Library](https://github.com/mohamedSamehMS/AVR-Driver-Library).

## License

MIT — see [`LICENSE`](LICENSE).

---

*Mohamed Sameh — AVR Embedded Systems Track, Information Technology Institute (ITI)*
