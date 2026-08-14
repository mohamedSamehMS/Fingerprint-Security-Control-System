#include <util/delay.h>
#include "../../STD_TYPES.h"
#include "../../MCAL/DIO_INIT.h"
#include "LCD_INIT.h"
#include "LCD_CMD.h"
#include "LCD_CONFIG.h"

/* Private Helper Function Prototype */
static void LCD_voidwriteHalfPort(u8 Copy_u8Value);

void LCD_voidInit(void){

    DIO_setPinDirection(LCD_CTRL_PORT, LCD_RS_PIN, DIO_PIN_OUTPUT);
    DIO_setPinDirection(LCD_CTRL_PORT, LCD_RW_PIN, DIO_PIN_OUTPUT);
    DIO_setPinDirection(LCD_CTRL_PORT, LCD_EN_PIN, DIO_PIN_OUTPUT);

    #if LCD_MODE == LCD_8_BIT_MODE
        DIO_setPortDirection(LCD_DATA_PORT, DIO_PORT_OUTPUT);
    #elif LCD_MODE == LCD_4_BIT_MODE
        DIO_setPinDirection(LCD_DATA_PORT, LCD_D4_PIN, DIO_PIN_OUTPUT);
        DIO_setPinDirection(LCD_DATA_PORT, LCD_D5_PIN, DIO_PIN_OUTPUT);
        DIO_setPinDirection(LCD_DATA_PORT, LCD_D6_PIN, DIO_PIN_OUTPUT);
        DIO_setPinDirection(LCD_DATA_PORT, LCD_D7_PIN, DIO_PIN_OUTPUT);
    #endif

    DIO_setPinValue(LCD_RS_PORT, LCD_RS_PIN, DIO_PIN_LOW);
    DIO_setPinValue(LCD_RW_PORT, LCD_RW_PIN, DIO_PIN_LOW);
    DIO_setPinValue(LCD_EN_PORT, LCD_EN_PIN, DIO_PIN_LOW);
    _delay_ms(40);

    #if LCD_MODE == LCD_8_BIT_MODE
        LCD_voidSendCommand(LCD_FUNCTION_SET_8_BIT);
        _delay_ms(2);
    #elif LCD_MODE == LCD_4_BIT_MODE
        LCD_voidwriteHalfPort(0b00000011);

        DIO_setPinValue(LCD_EN_PORT, LCD_EN_PIN, DIO_PIN_HIGH);
        _delay_us(1);
        DIO_setPinValue(LCD_EN_PORT, LCD_EN_PIN, DIO_PIN_LOW);
        _delay_ms(5);

        LCD_voidwriteHalfPort(0b00000011);

        DIO_setPinValue(LCD_EN_PORT, LCD_EN_PIN, DIO_PIN_HIGH);
        _delay_us(1);
        DIO_setPinValue(LCD_EN_PORT, LCD_EN_PIN, DIO_PIN_LOW);
        _delay_us(150);

        LCD_voidwriteHalfPort(0b00000011);

        DIO_setPinValue(LCD_EN_PORT, LCD_EN_PIN, DIO_PIN_HIGH);
        _delay_us(1);
        DIO_setPinValue(LCD_EN_PORT, LCD_EN_PIN, DIO_PIN_LOW);
        _delay_us(150);

        LCD_voidwriteHalfPort(0b00000010);

        DIO_setPinValue(LCD_EN_PORT, LCD_EN_PIN, DIO_PIN_HIGH);
        _delay_us(1);
        DIO_setPinValue(LCD_EN_PORT, LCD_EN_PIN, DIO_PIN_LOW);
        _delay_us(150);

        LCD_voidSendCommand(LCD_FUNCTION_SET_4_BIT);
    #endif

    LCD_voidSendCommand(LCD_DISPLAY_ON);
    _delay_ms(2);

    LCD_voidSendCommand(LCD_CLEAR_DISPLAY);
    _delay_ms(2);

    LCD_voidSendCommand(LCD_ENTRY_MODE);
    _delay_ms(2);
}

void LCD_voidSendCommand(u8 Command){

    DIO_setPinValue(LCD_RS_PORT, LCD_RS_PIN, DIO_PIN_LOW);
    DIO_setPinValue(LCD_RW_PORT, LCD_RW_PIN, DIO_PIN_LOW);

    #if LCD_MODE == LCD_8_BIT_MODE
        DIO_setPortValue(LCD_DATA_PORT, Command);

        DIO_setPinValue(LCD_EN_PORT, LCD_EN_PIN, DIO_PIN_HIGH);
        _delay_us(1);
        DIO_setPinValue(LCD_EN_PORT, LCD_EN_PIN, DIO_PIN_LOW);

    #elif LCD_MODE == LCD_4_BIT_MODE
        LCD_voidwriteHalfPort(Command >> 4);

        DIO_setPinValue(LCD_EN_PORT, LCD_EN_PIN, DIO_PIN_HIGH);
        _delay_us(1);
        DIO_setPinValue(LCD_EN_PORT, LCD_EN_PIN, DIO_PIN_LOW);

        LCD_voidwriteHalfPort(Command & 0x0F);

        DIO_setPinValue(LCD_EN_PORT, LCD_EN_PIN, DIO_PIN_HIGH);
        _delay_us(1);
        DIO_setPinValue(LCD_EN_PORT, LCD_EN_PIN, DIO_PIN_LOW);

    #endif

    if((Command == LCD_CLEAR_DISPLAY) || (Command == LCD_RETURN_HOME)){
        _delay_ms(2);
    }
    else{
        _delay_us(50);
    }
}

void LCD_voidClearScreen(void){
    LCD_voidSendCommand(LCD_CLEAR_DISPLAY);
    _delay_ms(2);
}

void LCD_voidGoToPosition(u8 Row, u8 Column){

    u8 Address = 0;

    if(Row == LCD_LINE_ONE){
        Address = Column;
    }
    else if(Row == LCD_LINE_SECOND){
        Address = LCD_SECOND_LINE_ADDRESS + Column;
    }
    LCD_voidSendCommand(LCD_SET_DDRAM_ADDRESS | Address);
}

static void LCD_voidwriteHalfPort(u8 Copy_u8Value){
    DIO_setPinValue(LCD_DATA_PORT, LCD_D4_PIN, Copy_u8Value & 0b00000001);
    DIO_setPinValue(LCD_DATA_PORT, LCD_D5_PIN, (Copy_u8Value >> 1) & 0b00000001);
    DIO_setPinValue(LCD_DATA_PORT, LCD_D6_PIN, (Copy_u8Value >> 2) & 0b00000001);
    DIO_setPinValue(LCD_DATA_PORT, LCD_D7_PIN, (Copy_u8Value >> 3) & 0b00000001);
}

void LCD_voidSendNumber(u32 Number){
    if(Number >= 10){
        LCD_voidSendNumber(Number / 10);
    }
    LCD_voidSendChar((Number % 10) + '0');
}

void LCD_voidSendChar(u8 Char){

    DIO_setPinValue(LCD_RS_PORT, LCD_RS_PIN, DIO_PIN_HIGH);
    DIO_setPinValue(LCD_RW_PORT, LCD_RW_PIN, DIO_PIN_LOW);

    #if LCD_MODE == LCD_8_BIT_MODE
        DIO_setPortValue(LCD_DATA_PORT, Char);
        DIO_setPinValue(LCD_EN_PORT, LCD_EN_PIN, DIO_PIN_HIGH);
        _delay_us(1);
        DIO_setPinValue(LCD_EN_PORT, LCD_EN_PIN, DIO_PIN_LOW);

    #elif LCD_MODE == LCD_4_BIT_MODE

        LCD_voidwriteHalfPort(Char >> 4);

        DIO_setPinValue(LCD_EN_PORT, LCD_EN_PIN, DIO_PIN_HIGH);
        _delay_us(1);
        DIO_setPinValue(LCD_EN_PORT, LCD_EN_PIN, DIO_PIN_LOW);

        LCD_voidwriteHalfPort(Char & 0x0F);

        DIO_setPinValue(LCD_EN_PORT, LCD_EN_PIN, DIO_PIN_HIGH);
        _delay_us(1);
        DIO_setPinValue(LCD_EN_PORT, LCD_EN_PIN, DIO_PIN_LOW);
    #endif
    _delay_us(50);
}

void LCD_voidSendString(u8* Copy_u8String){
    u8 i = 0;
    // Loop until the null terminator '\0' is found
    while(Copy_u8String[i] != '\0'){
        LCD_voidSendChar(Copy_u8String[i]);
        i++;
    }
}
