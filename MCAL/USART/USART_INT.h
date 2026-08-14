#ifndef MCAL_USART_USART_INT_H_
#define MCAL_USART_USART_INT_H_


// USART Hardware Error Types
typedef enum {
    USART_ERR_NONE = 0,       // No error
    USART_ERR_PARITY,         // Parity error (bit 2 in UCSRA)
    USART_ERR_DATA_OVERRUN,   // Data OverRun (bit 3 in UCSRA)
    USART_ERR_FRAMING,        // Framing Error (bit 4 in UCSRA)
    USART_ERR_UNKNOWN         // Any other unexpected state
} USART_ErrorType;



void USART_voidInit(void);

void USART_voidRXEnable(void);
void USART_voidRXDisable(void);
void USART_voidTXEnable(void);
void USART_voidTXDisable(void);

void USART_voidRXInterruptEnable(void);
void USART_voidRXInterruptDisable(void);
void USART_voidTXInterruptEnable(void);
void USART_voidTXInterruptDisable(void);
void USART_voidUDREmptyInterruptEnable(void);
void USART_voidUDREmptyInterruptDisable(void);

Std_ReturnType USART_SendChar(u8 Copy_u8Data);
Std_ReturnType USART_SendString(u8 *Copy_pu8String);
Std_ReturnType USART_SendNumber(s32 Copy_s32Number);

/* NEW: Buffer functions for R307 Packet Communication */
Std_ReturnType USART_SendBuffer(u8 *Copy_pu8Data, u8 Copy_u8Length);
Std_ReturnType USART_ReceiveBuffer(u8 *Copy_pu8Data, u8 Copy_u8Length);

Std_ReturnType USART_ReceiveChar(u8 *Copy_pu8Data);
Std_ReturnType USART_ReceiveString(u8 *Copy_pu8String, u8 Copy_u8MaxLen);
Std_ReturnType USART_ReceiveNumber(s32 *Copy_ps32Number);

USART_ErrorType USART_GetError(void);

void USART_voidRXCallBack(void (*Copy_pVoidCallBack)(void));
void USART_voidUDREmptyCallBack(void (*Copy_pVoidCallBack)(void));
void USART_voidTXCallBack(void (*Copy_pVoidCallBack)(void));

#endif
