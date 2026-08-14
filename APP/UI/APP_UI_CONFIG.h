/*
 * APP_UI_CONFIG.h
 *
 * Layout and positioning constants for the User Interface.
 * Centralizing these prevents magic numbers from being scattered throughout the code.
 */
#ifndef APP_UI_APP_UI_CONFIG_H_
#define APP_UI_APP_UI_CONFIG_H_

/* ==================== Name Entry Layout ==================== */
/* Column where the typed name begins (after "Name: ") */
#define UI_NAME_DISPLAY_COL         6

/* Row where the character selector [A] is displayed */
#define UI_NAME_CHAR_ROW            2 // LCD_LINE_SECOND

/* ==================== PIN Entry Layout ==================== */
/* Column where the PIN asterisks/brackets begin (after "PIN: ") */
#define UI_PIN_DISPLAY_COL          5

/* Row where the PIN entry is displayed */
#define UI_PIN_CHAR_ROW             2 // LCD_LINE_SECOND

#endif /* APP_UI_APP_UI_CONFIG_H_ */
