/*
 * APP_HardwareMapping.h
 *
 *  Created on: Aug 5, 2026
 *      Author: dell
 */
#ifndef APP_HARDWAREMAPPING_H
#define APP_HARDWAREMAPPING_H

#include "../../MCAL/DIO_INIT.h"

/* ==================== UI Navigation Push Buttons ==================== */
/* Using PORTB with internal pull-up resistors enabled (Active Low) */
#define APP_BTN_PORT            DIO_PORTB
#define APP_BTN_UP_PIN          DIO_PIN0
#define APP_BTN_DOWN_PIN        DIO_PIN1
#define APP_BTN_SELECT_PIN      DIO_PIN2
#define APP_BTN_BACK_PIN        DIO_PIN3
#define APP_BTN_ADMIN_PIN       DIO_PIN4

/* ==================== Output Devices (Relays & Buzzer) ==================== */
#define APP_CTRL_PORT           DIO_PORTC
#define APP_BUZZER_PIN          DIO_PIN4

#define APP_DEVICE_1_PIN        DIO_PIN2  /* LED 1 */
#define APP_DEVICE_2_PIN        DIO_PIN3  /* LED 2 */
#define APP_DEVICE_3_PIN        DIO_PIN5  /* LED 3 */
#define APP_DEVICE_4_PIN        DIO_PIN6  /* LED 4 */


/* INT1 (PD3) and INT2 (PB2) are free external-interrupt-capable pins,
 * reserved for future use if another asynchronous input is ever needed. */

/* ==================== Status LEDs (Phase 2 — Idle Timeout System) ====================
 * 3-LED session-state indicator: Green = active, Yellow = idle warning,
 * Red = session expired / logged out. Placed on PORTD to avoid sharing pins
 * with the ATmega32's JTAG interface. */
#define APP_STATUS_LED_PORT       DIO_PORTD
#define APP_STATUS_LED_GREEN_PIN  DIO_PIN4
#define APP_STATUS_LED_YELLOW_PIN DIO_PIN3
#define APP_STATUS_LED_RED_PIN    DIO_PIN6

/* ==============================================================================
 * CRITICAL HARDWARE BRING-UP NOTE: JTAG FUSE MUST BE DISABLED
 * ==============================================================================
 * The ATmega32 locks pins PC2 (TCK), PC3 (TMS), PC4 (TDO), and PC5 (TDI) to
 * the JTAG interface by default from the factory.
 *
 * Because this project uses PC2, PC3, PC4, and PC5 for the Buzzer and LEDs 1-3,
 * you MUST disable the JTAGEN fuse when programming the physical chip.
 * If you do not disable the JTAG fuse, these 4 pins will not respond to DIO
 * commands and the buzzer/LEDs will remain silent/off.
 *
 * In AVR Studio / Atmel Studio:
 *   Project Properties -> Toolchain -> AVR Fuse Settings -> Uncheck "JTAGEN".
 * ============================================================================================ */

/* ==================== Reserved / Peripheral-Owned Pins (documentation only) ====================
 * These pins are claimed automatically by their respective MCAL/HAL
 * drivers (USART, TWI, Timer1) and are never touched via DIO_* calls directly.
 * Listed here so they're never accidentally reassigned to a button, LED,
 * or other DIO_setPinDirection() call elsewhere in the project. */

#define APP_RESERVED_UART_RX_PORT   DIO_PORTD
#define APP_RESERVED_UART_RX_PIN    DIO_PIN0  /* USART RX — R307 sensor link */

#define APP_RESERVED_UART_TX_PORT   DIO_PORTD
#define APP_RESERVED_UART_TX_PIN    DIO_PIN1  /* USART TX — R307 sensor link */

#define APP_RESERVED_TWI_SCL_PORT   DIO_PORTC
#define APP_RESERVED_TWI_SCL_PIN    DIO_PIN0  /* I2C SCL — 24C08 EEPROM */

#define APP_RESERVED_TWI_SDA_PORT   DIO_PORTC
#define APP_RESERVED_TWI_SDA_PIN    DIO_PIN1  /* I2C SDA — 24C08 EEPROM */

/* Note: The Servo Motor PWM signal is physically fixed to PD5 (OC1A) by the
 * ATmega32 hardware. The SERVO_PROG.c driver handles its own pin initialization
 * directly, so no macro is defined here to avoid a conflicting source of truth. */

#endif /* APP_HARDWAREMAPPING_H */
