// TIMER1_CONFIG.h

#ifndef MCAL_TIMERS_TIMER1_CONFIG_H_
#define MCAL_TIMERS_TIMER1_CONFIG_H_

// TIMER1 MODES
#define TIMER1_MODE_NORMAL                        0
#define TIMER1_MODE_CTC_OCR1A                     4
#define TIMER1_MODE_CTC_ICR1                      12
#define TIMER1_MODE_FAST_PWM_ICR1                 14

// TIMER1 MODE SELECTION
// CHANGED: Switched to Fast PWM with ICR1 as TOP to generate the 50Hz Servo signal
#define TIMER1_MODE                               TIMER1_MODE_FAST_PWM_ICR1

// TIMER1 PRESCALER MODES
#define TIMER1_NO_CLOCK                           0
#define TIMER1_NO_PRESCALER                       1
#define TIMER1_PRESCALER_8                        2
#define TIMER1_PRESCALER_64                       3
#define TIMER1_PRESCALER_256                      4
#define TIMER1_PRESCALER_1024                     5
#define TIMER1_EXT_FALLING                        6
#define TIMER1_EXT_RISING                         7

// TIMER1 PRESCALER MODE SELECTION
// CHANGED: Prescaler 8 gives us 1MHz timer clock (1 tick = 1us), required for precise Servo PWM
#define TIMER1_PRESCALER                          TIMER1_PRESCALER_8

// CTC COMPARE OUTPUT MODES
#define TIMER1_COMP_OUT_DISCONNECTED              0
#define TIMER1_COMP_OUT_TOGGLE                    1
#define TIMER1_COMP_OUT_CLEAR                     2
#define TIMER1_COMP_OUT_SET                       3

// CTC COMPARE OUTPUT MODE SELECTIONS
// CHANGED: Non-inverting PWM on OC1A (PD5) so the Servo driver can control the pulse width
#define TIMER1_COMP_OUT_MODE_A                    TIMER1_COMP_OUT_CLEAR
#define TIMER1_COMP_OUT_MODE_B                    TIMER1_COMP_OUT_DISCONNECTED

// INTERRUPT OR FLAG ENABLE OPTIONS
#define TIMER1_INTERRUPT_DISABLE                  0
#define TIMER1_INTERRUPT_ENABLE                   1

// Overflow Interrupt
// CHANGED: ENABLED! The timer overflows every 20ms. We count 50 overflows in software to get 1 second.
#define TIMER1_OVF_INTERRUPT                      TIMER1_INTERRUPT_ENABLE

// Compare Match A Interrupt
// CHANGED: DISABLED. We no longer need the Compare A interrupt because we use the Overflow interrupt for the 1s tick.
#define TIMER1_COMPA_INTERRUPT                    TIMER1_INTERRUPT_DISABLE

// Compare Match B Interrupt
#define TIMER1_COMPB_INTERRUPT                    TIMER1_INTERRUPT_DISABLE

// Input Capture Interrupt
#define TIMER1_ICU_INTERRUPT                      TIMER1_INTERRUPT_DISABLE

// INITIAL VALUES FOR TIMER1
// Preload value for TCNT1
#define TIMER1_INITIAL_VALUE                      0

// CTC Compare value for OCR1A
// CHANGED: Set to 0. The Servo driver (SERVO_voidSetAngle) will update this dynamically during runtime.
#define TIMER1_COMPARE_VALUE_A                    0

// CTC Compare value for OCR1B
#define TIMER1_COMPARE_VALUE_B                    0

// Initial value for ICR1 (Used as Top in CTC_ICR1 and FAST_PWM_ICR1 mode)
// 1MHz clock / 50Hz = 20,000 ticks = 20ms period (Perfect for Servo)
#define TIMER1_ICU_INITIAL_VALUE                  20000

// ICU OPTIONS
#define TIMER1_ICU_RISING_EDGE      1
#define TIMER1_ICU_FALLING_EDGE     0

// ICU OPTION SELECTION
#define TIMER1_ICU_TRIGGER      TIMER1_ICU_RISING_EDGE

#endif
