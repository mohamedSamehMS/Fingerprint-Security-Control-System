#ifndef HAL_LCD_LCD_INIT_H_
#define HAL_LCD_LCD_INIT_H_

#include "../../STD_TYPES.h"

/* LCD rows */
#define LCD_LINE_ONE                1
#define LCD_LINE_SECOND             2

/* LCD shift directions */
#define LCD_SHIFT_LEFT              0
#define LCD_SHIFT_RIGHT             1

/* LCD initialization */
void LCD_voidInit(void);

/* LCD commands */
void LCD_voidSendCommand(u8 Copy_u8Command);
void LCD_voidClearScreen(void);
void LCD_voidGoToPosition(u8 Copy_u8Row, u8 Copy_u8Column);

/* LCD data */
void LCD_voidSendChar(u8 Copy_u8Char);
void LCD_voidSendString(u8* Copy_u8String); // Removed Size parameter
void LCD_voidSendNumber(u32 Copy_u32Number);

#endif /* HAL_LCD_LCD_INIT_H_ */
