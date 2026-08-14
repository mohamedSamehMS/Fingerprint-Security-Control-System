/*
 * USART_PROG.c
 * Created on: Aug 1, 2026
 * Author: dell
 */
#include "../../STD_TYPES.h"
#include "../../BIT_MATH.h"
#include "USART_REG.h"
#include "USART_CONFIG.h"
#include "USART_PRIVATE.h"
#include "USART_INT.h"

static void (*RX_INTERRUPT_CallBack)(void) = NULL;
static void (*TX_INTERRUPT_CallBack)(void) = NULL;
static void (*UDREmpty_INTERRUPT_CallBack)(void) = NULL;

// PRIVATE WAIT FUNCTIONS (timeout-guarded)
static u8 USART_u8WaitTXReady(void) {
    u32 Local_u32Timeout = 0; // Changed to u32 to handle larger timeout values
    while (GET_BIT(USART_UCSRA_REG, USART_UDRE_BIT) == 0) {
        Local_u32Timeout++;
        if (Local_u32Timeout > USART_FLAG_TIMEOUT) {
            return 0;
        }
    }
    return 1;
}

static u8 USART_u8WaitRXReady(void) {
    u32 Local_u32Timeout = 0; // Changed to u32 to handle larger timeout values
    while (GET_BIT(USART_UCSRA_REG, USART_RXC_BIT) == 0) {
        Local_u32Timeout++;
        if (Local_u32Timeout > USART_FLAG_TIMEOUT) {
            return 0;
        }
    }
    return 1;
}


void USART_voidInit(void) {

    // Set Baud Rate by splitting the values into two 8 bit variables
    USART_UBRRH_REG = (u8) ( (USART_UBRR_VALUE >> 8) & 0x0F);
    USART_UBRRL_REG = (u8) USART_UBRR_VALUE;

    // Double Speed Asynchronous Mode Selection
    #if USART_MODE == USART_MODE_ASYNC
        #if USART_DOUBLE_SPEED == USART_DOUBLE_SPEED_ENABLE
            SET_BIT(USART_UCSRA_REG, USART_U2X_BIT);
        #else
            CLR_BIT(USART_UCSRA_REG, USART_U2X_BIT);
        #endif
    #else
            // U2X must be cleared when operating in Synchronous mode
            CLR_BIT(USART_UCSRA_REG, USART_U2X_BIT);
    #endif

    u8 Local_u8UCSRC = 0;
    // Configure UCSRC Register (URSEL BIT MUST BE 1 to write to UCSRC (REGISTER SELECT) )
    SET_BIT(Local_u8UCSRC, USART_URSEL_BIT);

    // Mode Selection: SYNC or ASYNC MODES
    #if USART_MODE == USART_MODE_ASYNC
        CLR_BIT(Local_u8UCSRC, USART_UMSEL_BIT);
    #elif USART_MODE == USART_MODE_SYNC
        SET_BIT(Local_u8UCSRC, USART_UMSEL_BIT);
    #endif

    // Parity Selection
    #if USART_PARITY == USART_PARITY_DISABLE
        CLR_BIT(Local_u8UCSRC, USART_UPM1_BIT);
        CLR_BIT(Local_u8UCSRC, USART_UPM0_BIT);
    #elif USART_PARITY == USART_PARITY_EVEN
        SET_BIT(Local_u8UCSRC, USART_UPM1_BIT);
        CLR_BIT(Local_u8UCSRC, USART_UPM0_BIT);
    #elif USART_PARITY == USART_PARITY_ODD
        SET_BIT(Local_u8UCSRC, USART_UPM1_BIT);
        SET_BIT(Local_u8UCSRC, USART_UPM0_BIT);
    #endif

    // Stop Bit Selection
    #if USART_STOP_BITS == USART_STOP_1_BIT
        CLR_BIT(Local_u8UCSRC, USART_USBS_BIT);
    #elif USART_STOP_BITS == USART_STOP_2_BIT
        SET_BIT(Local_u8UCSRC, USART_USBS_BIT);
    #endif

    // Data Bits Selection, BIT Masking first, then getting the two first bits by AND
    u8 Local_u8DataSize = USART_DATA_BITS & 0b00000011;
    Local_u8UCSRC |= (Local_u8DataSize << 1);

    // Write the calculated bit value to UCSRC in one clock cycle
    USART_UCSRC_REG = Local_u8UCSRC;

    // the UCSZ2 bit in UCSRB REGISTER for 9 bit data size
    #if USART_DATA_BITS == USART_DATA_9_BIT
        SET_BIT(USART_UCSRB_REG, USART_UCSZ2_BIT);
    #else
        CLR_BIT(USART_UCSRB_REG, USART_UCSZ2_BIT);
    #endif

    // Enable RX Complete Interrupt
    #if USART_RX_INTERRUPT == USART_INTERRUPT_ENABLE
        SET_BIT(USART_UCSRB_REG, USART_RXCIE_BIT);
    #else
        CLR_BIT(USART_UCSRB_REG, USART_RXCIE_BIT);
    #endif

    // Enable TX Complete Interrupt
    #if USART_TX_INTERRUPT == USART_INTERRUPT_ENABLE
       SET_BIT(USART_UCSRB_REG, USART_TXCIE_BIT);
    #else
       CLR_BIT(USART_UCSRB_REG, USART_TXCIE_BIT);
    #endif

    // Enable TX AND RX
    SET_BIT(USART_UCSRB_REG, USART_TXEN_BIT);
    SET_BIT(USART_UCSRB_REG, USART_RXEN_BIT);
}


void USART_voidRXEnable(void){
    // Enable RX
    SET_BIT(USART_UCSRB_REG, USART_RXEN_BIT);
}
void USART_voidRXDisable(void){
    // Disable RX
    CLR_BIT(USART_UCSRB_REG, USART_RXEN_BIT);
}


void USART_voidTXEnable(void){
    // Enable TX
    SET_BIT(USART_UCSRB_REG, USART_TXEN_BIT);
}
void USART_voidTXDisable(void){
    // Disable TX
    CLR_BIT(USART_UCSRB_REG, USART_TXEN_BIT);
}


void USART_voidRXInterruptEnable(void) {
    // Enable RX Complete Interrupt
    SET_BIT(USART_UCSRB_REG, USART_RXCIE_BIT);
}

void USART_voidRXInterruptDisable(void) {
    // Disable RX Complete Interrupt
    CLR_BIT(USART_UCSRB_REG, USART_RXCIE_BIT);
}


void USART_voidTXInterruptEnable(void){
    // Enable TX Complete Interrupt
    SET_BIT(USART_UCSRB_REG, USART_TXCIE_BIT);
}
void USART_voidTXInterruptDisable(void){
    // Disable TX Complete Interrupt
    CLR_BIT(USART_UCSRB_REG, USART_TXCIE_BIT);
}


void USART_voidUDREmptyInterruptEnable(void){
    // Enable UDR Empty Interrupt
    SET_BIT(USART_UCSRB_REG, USART_UDRIE_BIT);
}
void USART_voidUDREmptyInterruptDisable(void){
    // Disable UDR Empty Interrupt
    CLR_BIT(USART_UCSRB_REG, USART_UDRIE_BIT);
}


Std_ReturnType USART_SendChar(u8 Copy_u8Data) {
    Std_ReturnType Local_ErrorStatus = E_NOT_OK;

    // Wait until the Data Register is empty (UDRE flag), bounded by timeout
    if (USART_u8WaitTXReady() == 1) {
        USART_UDR_REG = Copy_u8Data;
        Local_ErrorStatus = E_OK;
    }

    return Local_ErrorStatus;
}

Std_ReturnType USART_ReceiveChar(u8 *Copy_pu8Data) {
    Std_ReturnType Local_ErrorStatus = E_NOT_OK;

    if (Copy_pu8Data != NULL) {
        // Wait until the Receive Complete flag is set (RXC), bounded by timeout
        if (USART_u8WaitRXReady() == 1) {
            *Copy_pu8Data = USART_UDR_REG; // Read data directly
            Local_ErrorStatus = E_OK;
        }
    }

    return Local_ErrorStatus;
}


/* NEW: Send a specific number of bytes (ignores null terminators) */
Std_ReturnType USART_SendBuffer(u8 *Copy_pu8Data, u8 Copy_u8Length) {
    Std_ReturnType Local_ErrorStatus = E_NOT_OK;
    if (Copy_pu8Data != NULL) {
        Local_ErrorStatus = E_OK;
        for (u8 i = 0; i < Copy_u8Length; i++) {
            if (USART_SendChar(Copy_pu8Data[i]) != E_OK) {
                Local_ErrorStatus = E_NOT_OK;
                break;
            }
        }
    }
    return Local_ErrorStatus;
}

/* NEW: Receive a specific number of bytes (ignores null terminators) */
Std_ReturnType USART_ReceiveBuffer(u8 *Copy_pu8Data, u8 Copy_u8Length) {
    Std_ReturnType Local_ErrorStatus = E_NOT_OK;
    if (Copy_pu8Data != NULL) {
        Local_ErrorStatus = E_OK;
        for (u8 i = 0; i < Copy_u8Length; i++) {
            if (USART_ReceiveChar(&Copy_pu8Data[i]) != E_OK) {
                Local_ErrorStatus = E_NOT_OK;
                break;
            }
        }
    }
    return Local_ErrorStatus;
}


Std_ReturnType USART_SendString(u8 *Copy_pu8String) {
    Std_ReturnType Local_ErrorStatus = E_NOT_OK;

    if (Copy_pu8String != NULL) {
        u8 Local_u8Index = 0;
        Local_ErrorStatus = E_OK;

        // Loop until the null terminator '\0' is found, abort early on timeout
        while (Copy_pu8String[Local_u8Index] != '\0') {
            if (USART_SendChar(Copy_pu8String[Local_u8Index]) != E_OK) {
                Local_ErrorStatus = E_NOT_OK;
                break;
            }
            Local_u8Index++;
        }
    }

    return Local_ErrorStatus;
}

Std_ReturnType USART_SendNumber(s32 Copy_s32Number) {
    Std_ReturnType Local_ErrorStatus = E_OK;
    u8 Local_au8Digits[10];
    s8 Local_s8Idx = -1;
    u8 Local_u8IsNegative = 0;

    // Handle negative numbers
    if (Copy_s32Number < 0) {
        Local_u8IsNegative = 1;
        Copy_s32Number = -Copy_s32Number;
    }

    // If the number is exactly 0, just send '0'
    if (Copy_s32Number == 0) {
        return USART_SendChar('0');
    }

    // Extract digits and store them in reverse order
    while (Copy_s32Number > 0) {
        Local_s8Idx++;
        Local_au8Digits[Local_s8Idx] = (Copy_s32Number % 10) + '0';
        Copy_s32Number /= 10;
    }

    // Send the negative sign if needed
    if (Local_u8IsNegative) {
        if (USART_SendChar('-') != E_OK) {
            return E_NOT_OK;
        }
    }

    // Send the digits in the correct order, abort early on timeout
    while (Local_s8Idx >= 0) {
        if (USART_SendChar(Local_au8Digits[Local_s8Idx]) != E_OK) {
            Local_ErrorStatus = E_NOT_OK;
            break;
        }
        Local_s8Idx--;
    }

    return Local_ErrorStatus;
}


Std_ReturnType USART_ReceiveString(u8 *Copy_pu8String, u8 Copy_u8MaxLen) {
    Std_ReturnType Local_ErrorStatus = E_NOT_OK;

    if (Copy_pu8String != NULL) {
        u8 Local_u8Idx = 0;
        u8 Local_u8Data;

        if (USART_ReceiveChar(&Local_u8Data) == E_OK) {
            Local_ErrorStatus = E_OK;

            while ((Local_u8Data != '\r') && (Local_u8Data != '\n') && (Local_u8Idx < (Copy_u8MaxLen - 1))) {
                Copy_pu8String[Local_u8Idx] = Local_u8Data;
                Local_u8Idx++;

                if (USART_ReceiveChar(&Local_u8Data) != E_OK) {
                    // Timed out mid-string: keep the partial data but report failure
                    Local_ErrorStatus = E_NOT_OK;
                    break;
                }
            }

            Copy_pu8String[Local_u8Idx] = '\0';
        }
    }

    return Local_ErrorStatus;
}

Std_ReturnType USART_ReceiveNumber(s32 *Copy_ps32Number) {
    Std_ReturnType Local_ErrorStatus = E_NOT_OK;

    if (Copy_ps32Number != NULL) {
        u8 Local_u8Data;
        u32 Local_u32Result = 0;
        u8 Local_u8IsNegative = 0;

        if (USART_ReceiveChar(&Local_u8Data) == E_OK) {

            // Check for negative sign
            if (Local_u8Data == '-') {
                Local_u8IsNegative = 1;
                if (USART_ReceiveChar(&Local_u8Data) != E_OK) {
                    return E_NOT_OK;
                }
            }

            // Convert ASCII string to integer. A timeout on the lookahead
            // read just means no more digits followed, not a real failure.
            while ((Local_u8Data >= '0') && (Local_u8Data <= '9')) {
                Local_u32Result = (Local_u32Result * 10) + (Local_u8Data - '0');

                if (USART_ReceiveChar(&Local_u8Data) != E_OK) {
                    break;
                }
            }

            *Copy_ps32Number = Local_u8IsNegative ? -(s32)Local_u32Result : (s32)Local_u32Result;
            Local_ErrorStatus = E_OK;
        }
    }

    return Local_ErrorStatus;
}


//  RX CALLBACK FUNCTION
void USART_voidRXCallBack(void (*Copy_pVoidCallBack)(void)) {
    if (Copy_pVoidCallBack != NULL) {
        RX_INTERRUPT_CallBack = Copy_pVoidCallBack;
    }
}

// UDR Empty CALLBACK FUNCTION
void USART_voidUDREmptyCallBack(void (*Copy_pVoidCallBack)(void)){
    if (Copy_pVoidCallBack != NULL) {
        UDREmpty_INTERRUPT_CallBack = Copy_pVoidCallBack;
    }
}

//  TX CALLBACK FUNCTION
void USART_voidTXCallBack(void (*Copy_pVoidCallBack)(void)) {
    if (Copy_pVoidCallBack != NULL) {
        TX_INTERRUPT_CallBack = Copy_pVoidCallBack;
    }
}


USART_ErrorType USART_GetError(void) {
    u8 Local_u8ErrorMask = (USART_UCSRA_REG >> 2) & 0b00000111;

    switch (Local_u8ErrorMask) {
        case 0: return USART_ERR_NONE;
        case 1: return USART_ERR_PARITY;       // PE bit
        case 2: return USART_ERR_DATA_OVERRUN; // DOR bit
        case 4: return USART_ERR_FRAMING;      // FE bit
        default: return USART_ERR_UNKNOWN;
    }
}


// ISR FUNCTIONS
// RX ISR FUNCTION
void __vector_13(void) __attribute__((signal));
void __vector_13(void) {
    if (RX_INTERRUPT_CallBack != NULL) {
        RX_INTERRUPT_CallBack();
    }
}

// UDR Empty ISR FUNCTION
void __vector_14(void) __attribute__((signal));
void __vector_14(void) {
    if (UDREmpty_INTERRUPT_CallBack != NULL) {
        UDREmpty_INTERRUPT_CallBack();
    }
}

// TX ISR FUNCTION
void __vector_15(void) __attribute__((signal));
void __vector_15(void) {
    if (TX_INTERRUPT_CallBack != NULL) {
        TX_INTERRUPT_CallBack();
    }
}
