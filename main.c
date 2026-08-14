#define F_CPU 8000000UL
#include <util/delay.h>


#include "STD_TYPES.h"
#include "BIT_MATH.h"

/* MCAL and HAL Layers */
#include "MCAL/DIO_INIT.h"
#include "MCAL/DIO_CONFIG.h"
#include "HAL/LCD/LCD_INIT.h"

#include "MCAL/EXTI_INTERRUPT/EXTI_INIT.h"
#include "MCAL/INTERRUPTS/GLBI_INT.h"
#include "MCAL/TIMERS/TIMER1_INT.h"
#include "MCAL/USART/USART_INT.h"
#include "MCAL/TWI/TWI_INT.h"
#include "HAL/EEPROM/EEPROM_INT.h"


#include "APP/Core/APP_StateMachine.h"







int main(void) {
    // Initialize all drivers, DIO pins, and system state
    APP_FSM_Init();
    // TESTING
    // Super Loop
    while (1) {
        // Run the State Machine dispatcher
        APP_FSM_Run();
    }

    return 0;
}
