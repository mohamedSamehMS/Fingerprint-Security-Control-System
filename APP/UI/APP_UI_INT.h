#ifndef APP_UI_APP_UI_INT_H_
#define APP_UI_APP_UI_INT_H_

#include "../../STD_TYPES.h"

/* ========================================================================== */
/* ============================= Public API ================================= */
/* ========================================================================== */

/* Initialization */
void APP_UI_Init(void);

/* Name Entry UI */
void APP_UI_DrawNameEntryScreen(u8 currentChar);
void APP_UI_UpdateNameChar(u8 currentChar);
void APP_UI_UpdateNameBuffer(u8* nameBuffer);

/* PIN Entry UI */
void APP_UI_DrawPinEntryScreen(u8 pinIndex, u8 currentDigit);
void APP_UI_UpdatePinDisplay(u8 pinIndex, u8 currentDigit);

/* General UI Helpers */
void APP_UI_ClearScreen(void);
void APP_UI_PrintString(u8* str);
void APP_UI_PrintNumber(u32 num);
void APP_UI_PrintChar(u8 ch);
void APP_UI_GotoPosition(u8 row, u8 col);

/* Control Menu UI */
/* deviceValue is 0/1 (OFF/ON) for LEDs, or the angle (0-180) for the Servo */
void APP_UI_DrawControlMenu(u8 deviceIndex, u16 deviceValue);

#endif /* APP_UI_APP_UI_INT_H_ */
