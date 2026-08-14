# Engineering Retrospective

This document is the detailed record of the problems hit while building this system, how they were diagnosed, and how they were fixed. The [main README](../README.md) covers the highlights — this is the full version, kept because most of the real engineering on this project happened *here*, not in the happy-path code.

## 1. Flash Memory

**Self-reported vs. actual flash usage.** Early on, the build reported 23,450 bytes (71.6%) of flash used. That didn't match intuition for the amount of code written so far. Direct inspection of the `.map`/`.elf` files showed true usage was actually 11,194 bytes (~34.2%) — roughly half what the summary line suggested. From that point on, any flash/memory question was answered by reading the build artifacts directly, never by trusting a self-reported summary number.

**`-O0` vs. `-Os` overflow crisis.** While investigating an unrelated Proteus upload failure, optimization was disabled (`-O0`) to make debugging easier. Flash usage ballooned to ~35,018 bytes — overflowing the ATmega32's 32KB by about 2,250 bytes. That overflow was the actual cause of the original upload failure. The gap comes down to what `-Os` does that `-O0` doesn't: inlining, dead-code elimination, and redundant-code merging. On this project, `-Os` isn't a style preference — it's a hard requirement for the build to fit.

**Ongoing flash budget management.** Phase 2 features (idle timeout, the 3-LED status system, Admin PIN, servo control, and expanding device control from 2 to 4 devices) were all layered on top of a Phase 1 MVP that already used a meaningful chunk of flash. Headroom had to be tracked continuously through development, not checked once and forgotten.

## 2. SRAM

**Stack overflows with indirect symptoms.** The ATmega32 has only 2KB of SRAM, shared between global variables, the call stack, and local buffers (LCD strings, name-entry buffers, PIN buffers). Unlike flash overflow, SRAM/stack exhaustion doesn't produce a clean linker error — it shows up as LCD garbling, random resets, variables silently changing value, or an `Invalid opcode 0xFFFF` fault. This class of bug was flagged early as something that needed active margin management, not just a "does it compile" check.

**Resolution.** LCD string literals were drastically shortened, and per-function local buffers were replaced with a single shared global scratch buffer (`Global_USRMGMT_Scratch`). That freed roughly 400 bytes of SRAM and restored a safe stack margin.

## 3. Timer Resource Conflicts

**Timer1 double-duty: idle-timeout tick vs. servo PWM.** Once the servo was added, its required Fast-PWM-ICR1 mode was fundamentally incompatible with the CTC mode originally used to generate the idle-timeout's 1-second tick — both configurations need exclusive control of the same physical Timer1 peripheral.

The fix: instead of a separate Compare-Match channel, the 1-second tick is re-derived from the servo's own PWM overflow event, via the Timer1 Overflow Interrupt (`__vector_9`):

```
20 ms PWM period × 50 overflows = 1 second
```

One physical hardware event now serves two logical purposes, verified all the way down to the actual `TCCR1B` prescaler math and the ISR binding itself.

**Pin conflict from the same addition.** The servo's PWM output (`OC1A`) is hardware-fixed to `PD5`, which collided with the Yellow status LED's original pin assignment. The three status LEDs were reassigned to `PD3` / `PD4` / `PD6` before the servo could be safely added.

## 4. Security-Critical Logic Bugs

**Idle-timeout bypass of the alarm/lockout system.** An intruder could trigger the 3-fail alarm and simply wait out the idle timeout — the system would silently return to the unlocked idle state with no PIN required, buzzer still stuck on. Fixed by pausing the idle timer for the full duration of the alarm state.

**The double-pause bug.** That same fix introduced a new bug: re-entering the alarm state after a failed PIN attempt re-triggered the pause call a second time, permanently sticking the idle timer in a paused state for the rest of runtime. Fixed with an `if (PauseCount == 0)` guard.

**Non-atomic alarm activation race condition.** A theoretical window existed where the Timer ISR could read a stale alarm counter between two non-atomic writes, potentially letting the alarm auto-release itself instantly. Fixed by reordering the writes — clearing the counter *before* setting the active flag.

## 5. Architecture and Layering

**Dependency inversion.** The `Control` module briefly ended up including the state machine's header and switching on its state enum directly — inverting the intended one-way dependency (`Core` depends on `Control`, never the reverse). Fixed by changing the LED-update function to accept a plain boolean (`isAuthenticatedContext`) instead of state-machine knowledge.

**A link-time bug hiding behind a clean compile.** An `extern` declaration pointed at a variable that was actually `static` (internally linked). This kind of mismatch only fails at the link stage — the compiler alone won't catch it.

**Device pin resolver silently breaking on scale-up.** A two-way ternary operator correctly handled 2 controllable devices. When the control feature expanded to 4 devices plus a servo, that same ternary silently mapped the 2 new devices onto the wrong physical pins. Caught before it shipped; replaced with a proper `switch` statement.

## 6. Data Integrity: Ghost Fingerprints and Sparse Arrays

**Orphaned fingerprint templates.** A user could scan a finger successfully (physically stored in the R307 sensor) and then cancel before assigning a name, leaving an unlinked, still-scannable template with no owner. Fixed with an explicit cancel path that deletes the just-stored template via `APP_USRMGMT_CancelEnrollment()`.

**Sparse EEPROM navigation.** Deleting a user out of order leaves a gap in the EEPROM record array. Navigating the user list had to correctly skip empty slots in both directions, rather than assuming a contiguous list. Fixed by replacing count-based indexing with `APP_USRMGMT_FindNextOccupiedSlot()`.

## 7. Real Hardware vs. Simulation Discrepancies

**Clock speed mismatch (16MHz vs. 8MHz).** Code that worked perfectly in Proteus failed on physical hardware: a 30-second idle timer was firing in exactly 15 seconds, and the R307 sensor was completely unresponsive over UART. The physical crystal was 16MHz; the code was compiled assuming 8MHz. Updating the `F_CPU` macros corrected both the Timer1 math and the UART baud rate in one fix.

**JTAG port lock.** The buzzer and LEDs wired to `PORTC` (`PC2`–`PC5`) were completely unresponsive on physical hardware, despite working fine in simulation. The ATmega32 locks these pins to the JTAG interface by default. The `JTAGEN` fuse had to be explicitly disabled in the programmer software to free them for standard DIO use.

## 8. UART & Protocol Vulnerabilities (R307 Integration)

**Binary protocol truncation.** The initial UART driver used string-based send functions (`SendString`), which stop transmitting at the first null byte (`0x00`). The R307's binary protocol packets legitimately contain `0x00` in their headers and length fields, so transmissions were truncating mid-packet. Fixed by implementing `USART_SendBuffer` / `USART_ReceiveBuffer`, which transmit exact byte counts and ignore null-terminators entirely.

**Packet length synchronization bug.** A math error in the packet length calculation (`+2` instead of `+3` for the checksum) caused the Dummy Sensor and the real R307 to fall out of sync, producing constant timeout errors. Corrected to `ParamLen + 3` to properly include the Command Code byte, restoring correct packet framing and checksum validation.

## 9. Deliberate Design Tradeoffs (Not Bugs)

**`AlarmLockoutSetting`.** A configurable auto-release timer for the alarm state, which intentionally reopens the "must-enter-PIN" security guarantee when enabled. This exists specifically to satisfy a project requirement that lockout must end "after a set period of time or until reset." It defaults to **off** (PIN-mandatory) for safety, with the tradeoff documented directly in code.

**Admin PIN reuse.** A single PIN-entry state serves two different purposes — clearing the alarm, or accessing system settings — distinguished via a context variable (`PinPurpose`), rather than duplicating the PIN-entry logic for each case.

**Alarm reset button: interrupt-driven → polled.** The original design used a dedicated hardware interrupt to guarantee button responsiveness during a blocking alarm buzzer pattern. Once the alarm state was rewritten to be non-blocking, this was deliberately simplified to ordinary button polling — removing a dedicated-pin requirement without weakening security.

## 10. Tooling and Process

**Naming-convention migration.** Renaming files to match the project's `_INT.h` / `_PROG.c` / `_CONFIG.h` convention required updating include guards and include statements across the codebase, and flagged stale references left behind in Eclipse's auto-generated build folder.

**Dummy-to-real hardware driver transition.** Moving from a Proteus-only dummy R307 stand-in to the real UART binary protocol driver required building a second "smart dummy sensor" MCU in simulation, purpose-built to exercise the real protocol. This let checksum logic and packet-length math get verified before physical hardware was available.
