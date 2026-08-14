/*
 * APP_UI_PROG.c
 *
 * Implementation of the UI module's public API.
 * Abstracts all LCD hardware calls and cursor positioning logic.
 */

#include "APP_UI_INT.h"
#include "APP_UI_CONFIG.h"
#include "../../HAL/LCD/LCD_INIT.h"
#include "../Control/APP_Control_INT.h"  // <--- ADD THIS LINE

/* ==================== Initialization ==================== */
void APP_UI_Init(void) {
    LCD_voidInit();
}

/* ==================== General UI Helpers ==================== */
void APP_UI_ClearScreen(void) { LCD_voidClearScreen(); }
void APP_UI_PrintString(u8* str) { LCD_voidSendString(str); }
void APP_UI_PrintNumber(u32 num) { LCD_voidSendNumber(num); }
void APP_UI_PrintChar(u8 ch) { LCD_voidSendChar(ch); }
void APP_UI_GotoPosition(u8 row, u8 col) { LCD_voidGoToPosition(row, col); }

/* ==================== Name Entry UI ==================== */
void APP_UI_DrawNameEntryScreen(u8 currentChar) {
    LCD_voidClearScreen();
    LCD_voidSendString((u8*)"Name: ");
    LCD_voidGoToPosition(UI_NAME_CHAR_ROW, 0);
    LCD_voidSendChar('[');
    LCD_voidSendChar(currentChar);
    LCD_voidSendChar(']');
}

void APP_UI_UpdateNameChar(u8 currentChar) {
    LCD_voidGoToPosition(UI_NAME_CHAR_ROW, 0);
    LCD_voidSendChar('[');
    LCD_voidSendChar(currentChar);
    LCD_voidSendChar(']');
}

void APP_UI_UpdateNameBuffer(u8* nameBuffer) {
    LCD_voidGoToPosition(LCD_LINE_ONE, UI_NAME_DISPLAY_COL);
    LCD_voidSendString(nameBuffer);
    LCD_voidSendChar('_'); // Cursor indicator
}

/* ==================== PIN Entry UI ==================== */
void APP_UI_DrawPinEntryScreen(u8 pinIndex, u8 currentDigit) {
    LCD_voidClearScreen();
    LCD_voidSendString((u8*)"Enter Admin PIN:");
    LCD_voidGoToPosition(UI_PIN_CHAR_ROW, 0);
    LCD_voidSendString((u8*)"PIN: ");
    APP_UI_UpdatePinDisplay(pinIndex, currentDigit);
}

void APP_UI_UpdatePinDisplay(u8 pinIndex, u8 currentDigit) {
    LCD_voidGoToPosition(UI_PIN_CHAR_ROW, UI_PIN_DISPLAY_COL);

    // Print asterisks for confirmed digits
    for (u8 i = 0; i < pinIndex; i++) {
        LCD_voidSendChar('*');
    }

    // Print the currently selected digit in brackets
    LCD_voidSendChar('[');
    LCD_voidSendChar(currentDigit);
    LCD_voidSendChar(']');

    // Print a trailing space to clear any leftover bracket when backspacing
    LCD_voidSendChar(' ');
}

/* ==================== Control Menu UI ==================== */
void APP_UI_DrawControlMenu(u8 deviceIndex, u16 deviceValue) {
    // Only update Line 1 to prevent flickering the instructions on Line 2
    LCD_voidGoToPosition(LCD_LINE_ONE, 0);

    if (deviceIndex < APP_DEVICE_SERVO) {
        // It's an LED
        LCD_voidSendString((u8*)"LED ");
        LCD_voidSendNumber((u32)(deviceIndex + 1));
        LCD_voidSendString((u8*)": ");

        if (deviceValue == 1) { // 1 means DIO_PIN_HIGH
            LCD_voidSendString((u8*)"ON  ");
        } else {
            LCD_voidSendString((u8*)"OFF ");
        }
        LCD_voidSendString((u8*)"     "); // FIX: 5 trailing spaces to exactly hit 16 chars
    } else {
        // It's the Servo Motor (Index == APP_DEVICE_SERVO)
        LCD_voidSendString((u8*)"Servo: ");
        LCD_voidSendNumber((u32)deviceValue);
        LCD_voidSendString((u8*)"deg   ");
    }
}
