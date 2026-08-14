/*
 * APP_Control_PROG.c
 *
 * Implementation of the Control module's public API.
 * Handles physical hardware (Buzzer, Relays, LEDs, Servo), the Timer1 background
 * tick for the Idle Timeout, and the nested Pause/Resume counter logic.
 */

#include "../../STD_TYPES.h"
#include "../../BIT_MATH.h"
#include <util/delay.h>

#include "../../MCAL/DIO_INIT.h"
#include "../../MCAL/TIMERS/TIMER1_INT.h"
#include "../../MCAL/INTERRUPTS/GLBI_INT.h"
#include "../../HAL/SERVO_MOTOR/SERVO_INT.h"
#include "../Core/APP_HardwareMapping.h"

#include "APP_Control_INT.h"
#include "APP_Control_CONFIG.h"

/* ==================== Private Variables ==================== */
volatile u8 IdleCounter = 0;
volatile u8 PauseCount = 0;
volatile u8 TimeoutFlag = 0;
volatile u8 WarningFlag = 0;

// FIX: Initialize with the macro from CONFIG.h
volatile u8 IdleTimeoutSetting = IDLE_TIMEOUT_MAX;
volatile u8 AlarmLockoutSetting = 0;
volatile u8 AlarmTimeoutFlag = 0;
volatile u8 AlarmActive = 0; // NEW: Dedicated flag
static u8 AlarmCounter = 0;

static u8 Timer1OverflowCount = 0; // Counts 20ms ticks to 50 (1 second)

/* ==================== Private Helpers ==================== */
static u8 APP_CTRL_u8GetDevicePin(AppDeviceId_t deviceId) {
    switch(deviceId) {
        case APP_DEVICE_1: return APP_DEVICE_1_PIN;
        case APP_DEVICE_2: return APP_DEVICE_2_PIN;
        case APP_DEVICE_3: return APP_DEVICE_3_PIN;
        case APP_DEVICE_4: return APP_DEVICE_4_PIN;
        default: return APP_DEVICE_1_PIN; // Should never happen
    }
}

/* ==================== Timer1 Overflow ISR Callback ==================== */
/* Fires every 20ms. Counts to 50 to make exactly 1 second. */
void APP_CTRL_Timer1OverflowTick(void) {
    Timer1OverflowCount++;
    if (Timer1OverflowCount >= 50) {
        Timer1OverflowCount = 0; // Reset 20ms counter

        // 1. Idle Timeout Logic (Runs once per second)
        if (PauseCount == 0) {
            IdleCounter++;
            if (IdleCounter >= IdleTimeoutSetting) {
                TimeoutFlag = 1;
                IdleCounter = 0;
            }
            // FIX: Use IDLE_TIMEOUT_WARNING_LEAD_S macro for dynamic calculation
            else if (IdleCounter >= (IdleTimeoutSetting > IDLE_TIMEOUT_WARNING_LEAD_S ? IdleTimeoutSetting - IDLE_TIMEOUT_WARNING_LEAD_S : 0)) {
                WarningFlag = 1;
            }
        }

        // 2. Alarm Auto-Clear Logic (Runs once per second)
                // FIX: Check AlarmActive instead of PauseCount.
                // This ensures the alarm countdown ONLY runs when the alarm is actually blaring,
                // not when the idle timer is paused for fingerprint enrollment.
                if (AlarmLockoutSetting > 0 && AlarmTimeoutFlag == 0 && AlarmActive == 1) {
                    AlarmCounter++;
                    if (AlarmCounter >= AlarmLockoutSetting) {
                        AlarmTimeoutFlag = 1;
                        AlarmCounter = 0;
                    }
                }
    }
}

/* ==================== Initialization ==================== */
void APP_CTRL_InitHardware(void) {
    // 1. Buttons
    DIO_setPinDirection(APP_BTN_PORT, APP_BTN_UP_PIN,     DIO_PIN_INPUT);
    DIO_setPinDirection(APP_BTN_PORT, APP_BTN_DOWN_PIN,   DIO_PIN_INPUT);
    DIO_setPinDirection(APP_BTN_PORT, APP_BTN_SELECT_PIN, DIO_PIN_INPUT);
    DIO_setPinDirection(APP_BTN_PORT, APP_BTN_BACK_PIN,   DIO_PIN_INPUT);
    DIO_setPinDirection(APP_BTN_PORT, APP_BTN_ADMIN_PIN,  DIO_PIN_INPUT);

    DIO_PinactivePullUpResistance(APP_BTN_PORT, APP_BTN_UP_PIN);
    DIO_PinactivePullUpResistance(APP_BTN_PORT, APP_BTN_DOWN_PIN);
    DIO_PinactivePullUpResistance(APP_BTN_PORT, APP_BTN_SELECT_PIN);
    DIO_PinactivePullUpResistance(APP_BTN_PORT, APP_BTN_BACK_PIN);
    DIO_PinactivePullUpResistance(APP_BTN_PORT, APP_BTN_ADMIN_PIN);

    // 2. Outputs (Relays/Buzzer)
    DIO_setPinDirection(APP_CTRL_PORT, APP_BUZZER_PIN,   DIO_PIN_OUTPUT);
    DIO_setPinDirection(APP_CTRL_PORT, APP_DEVICE_1_PIN, DIO_PIN_OUTPUT);
    DIO_setPinDirection(APP_CTRL_PORT, APP_DEVICE_2_PIN, DIO_PIN_OUTPUT);
    DIO_setPinDirection(APP_CTRL_PORT, APP_DEVICE_3_PIN, DIO_PIN_OUTPUT);
    DIO_setPinDirection(APP_CTRL_PORT, APP_DEVICE_4_PIN, DIO_PIN_OUTPUT);
    APP_CTRL_BuzzerOff();
    APP_CTRL_DeviceOff(APP_DEVICE_1);
    APP_CTRL_DeviceOff(APP_DEVICE_2);
    APP_CTRL_DeviceOff(APP_DEVICE_3);
    APP_CTRL_DeviceOff(APP_DEVICE_4);

    // 3. Status LEDs (Green, Yellow, Red)
    DIO_setPinDirection(APP_STATUS_LED_PORT, APP_STATUS_LED_GREEN_PIN, DIO_PIN_OUTPUT);
    DIO_setPinDirection(APP_STATUS_LED_PORT, APP_STATUS_LED_YELLOW_PIN, DIO_PIN_OUTPUT);
    DIO_setPinDirection(APP_STATUS_LED_PORT, APP_STATUS_LED_RED_PIN, DIO_PIN_OUTPUT);
    DIO_setPinValue(APP_STATUS_LED_PORT, APP_STATUS_LED_GREEN_PIN, DIO_PIN_LOW);
    DIO_setPinValue(APP_STATUS_LED_PORT, APP_STATUS_LED_YELLOW_PIN, DIO_PIN_LOW);
    DIO_setPinValue(APP_STATUS_LED_PORT, APP_STATUS_LED_RED_PIN, DIO_PIN_LOW);

    // 4. Timer1 & Servo
    TIMER1_voidInit();       // Configures Fast PWM mode & enables Overflow Interrupt
    SERVO_voidInit();        // Sets PD5 output, sets ICR1 to 20000 (20ms)
    SERVO_voidSetAngle(0);   // Start at 0 degrees

    // REGISTER THE OVERFLOW CALLBACK
    TIMER1_voidSetCallBack(APP_CTRL_Timer1OverflowTick);
    TIMER1_voidEnable();

    // REMOVED: GLBI_voidEnableGlobal(); -> Moved to APP_FSM_Init to ensure all hardware is ready first
}

/* ==================== Buzzer Control ==================== */
void APP_CTRL_BuzzerOn(void) { DIO_setPinValue(APP_CTRL_PORT, APP_BUZZER_PIN, DIO_PIN_HIGH); }
void APP_CTRL_BuzzerOff(void) { DIO_setPinValue(APP_CTRL_PORT, APP_BUZZER_PIN, DIO_PIN_LOW); }

void APP_CTRL_BuzzerBeepShort(void) {
    APP_CTRL_BuzzerOn();
    _delay_ms(APP_CTRL_BEEP_SHORT_MS);
    APP_CTRL_BuzzerOff();
}

void APP_CTRL_BuzzerBeepLong(void) {
    APP_CTRL_BuzzerOn();
    _delay_ms(APP_CTRL_BEEP_LONG_MS);
    APP_CTRL_BuzzerOff();
}

/* ==================== Controlled Devices ==================== */
void APP_CTRL_DeviceOn(AppDeviceId_t deviceId) {
    DIO_setPinValue(APP_CTRL_PORT, APP_CTRL_u8GetDevicePin(deviceId), DIO_PIN_HIGH);
}

void APP_CTRL_DeviceOff(AppDeviceId_t deviceId) {
    DIO_setPinValue(APP_CTRL_PORT, APP_CTRL_u8GetDevicePin(deviceId), DIO_PIN_LOW);
}

void APP_CTRL_DeviceToggle(AppDeviceId_t deviceId) {
    DIO_togglePinValue(APP_CTRL_PORT, APP_CTRL_u8GetDevicePin(deviceId));
}

u8 APP_CTRL_DeviceGetState(AppDeviceId_t deviceId) {
    u8 Local_u8State = DIO_PIN_LOW;
    DIO_getPinValue(APP_CTRL_PORT, APP_CTRL_u8GetDevicePin(deviceId), &Local_u8State);
    return Local_u8State;
}

/* ==================== Servo Motor ==================== */
void APP_CTRL_ServoMove(u8 angle) {
    // FIX: Clamp angle to 180 degrees to protect physical motor
    if (angle > 180) {
        angle = 180;
    }
    SERVO_voidSetAngle(angle);
}

/* ==================== Idle Timer & Status LEDs ==================== */
void APP_CTRL_IdleTimerPause(void) { PauseCount++; }

void APP_CTRL_IdleTimerResume(void) {
    if (PauseCount > 0) PauseCount--;
    if (PauseCount == 0) {
        IdleCounter = 0;
        WarningFlag = 0;
    }
}

void APP_CTRL_IdleTimerResetActivity(void) {
    if (PauseCount == 0) {
        IdleCounter = 0;
        WarningFlag = 0;
    }
}

void APP_CTRL_ProcessTimeout(void) {
    TimeoutFlag = 0;
    PauseCount = 0;
    WarningFlag = 0;
    IdleCounter = 0;

    APP_CTRL_BuzzerOff(); // Safety net

    APP_CTRL_DeviceOff(APP_DEVICE_1);
    APP_CTRL_DeviceOff(APP_DEVICE_2);
    APP_CTRL_DeviceOff(APP_DEVICE_3);
    APP_CTRL_DeviceOff(APP_DEVICE_4);
    APP_CTRL_ServoMove(0); // Reset Servo

    DIO_setPinValue(APP_STATUS_LED_PORT, APP_STATUS_LED_RED_PIN, DIO_PIN_HIGH);
    DIO_setPinValue(APP_STATUS_LED_PORT, APP_STATUS_LED_GREEN_PIN, DIO_PIN_LOW);
    DIO_setPinValue(APP_STATUS_LED_PORT, APP_STATUS_LED_YELLOW_PIN, DIO_PIN_LOW);
}

void APP_CTRL_UpdateStatusLEDs(u8 isAuthenticatedContext) {
    if (isAuthenticatedContext) {
        DIO_setPinValue(APP_STATUS_LED_PORT, APP_STATUS_LED_GREEN_PIN, DIO_PIN_HIGH);
        DIO_setPinValue(APP_STATUS_LED_PORT, APP_STATUS_LED_YELLOW_PIN, WarningFlag ? DIO_PIN_HIGH : DIO_PIN_LOW);
    } else {
        DIO_setPinValue(APP_STATUS_LED_PORT, APP_STATUS_LED_GREEN_PIN, DIO_PIN_LOW);
        DIO_setPinValue(APP_STATUS_LED_PORT, APP_STATUS_LED_YELLOW_PIN, DIO_PIN_LOW);
    }
}

// NEW: Clean layering for timeout handler
void APP_CTRL_ClearStatusLEDs(void) {
    DIO_setPinValue(APP_STATUS_LED_PORT, APP_STATUS_LED_RED_PIN, DIO_PIN_LOW);
    DIO_setPinValue(APP_STATUS_LED_PORT, APP_STATUS_LED_GREEN_PIN, DIO_PIN_LOW);
    DIO_setPinValue(APP_STATUS_LED_PORT, APP_STATUS_LED_YELLOW_PIN, DIO_PIN_LOW);
}

// NEW: Atomically sets the alarm state and resets the countdown counter
void APP_CTRL_AlarmActivate(void) {
    AlarmCounter = 0;   // FIX: Reset the counter FIRST
    AlarmActive = 1;    // Only THEN let the ISR start counting
}
