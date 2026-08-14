/*
 * EEPROM_INT.h
 *
 *  Created on: Aug 3, 2026
 *      Author: dell
 */
#ifndef HAL_EEPROM_EEPROM_INT_H_
#define HAL_EEPROM_EEPROM_INT_H_

#include "../../STD_TYPES.h"

typedef enum {
    EEPROM_OK = 0,
    EEPROM_START_ERROR,
    EEPROM_REPEATED_START_ERROR,
    EEPROM_CHIP_ADDRESS_ERROR,
    EEPROM_MEMORY_ADDRESS_ERROR,
    EEPROM_DATA_WRITE_ERROR,
    EEPROM_DATA_READ_ERROR,
    EEPROM_NULL_POINTER_ERROR,
    EEPROM_SLOT_EMPTY,          // NEW: Specific error for empty user slots
    EEPROM_SLOT_OUT_OF_BOUNDS   // NEW: If index >= MAX_USERS
} EEPROM_ErrorType;

void EEPROM_voidInit(void);

EEPROM_ErrorType EEPROM_uddtWriteByte(u16 Copy_u16Address, u8 Copy_u8Data);
EEPROM_ErrorType EEPROM_uddtReadByte(u16 Copy_u16Address, u8 *Copy_pu8Data);

EEPROM_ErrorType EEPROM_uddtWriteString(u16 Copy_u16Address, u8 *Copy_pu8String);
EEPROM_ErrorType EEPROM_uddtReadString(u16 Copy_u16Address, u8 *Copy_pu8String);

EEPROM_ErrorType EEPROM_uddtDeleteByte(u16 Copy_u16Address);
EEPROM_ErrorType EEPROM_uddtEraseEEPROM(void);

// Manager Functions
EEPROM_ErrorType EEPROM_uddtManagerInit(void);
EEPROM_ErrorType EEPROM_uddtManagerSaveName(u8 Copy_u8Index, u8 *Copy_pu8Name);
EEPROM_ErrorType EEPROM_uddtManagerReadName(u8 Copy_u8Index, u8 *Copy_pu8String);
EEPROM_ErrorType EEPROM_uddtManagerDeleteName(u8 Copy_u8Index);

u8 EEPROM_u8ManagerGetUserCount(void); // NEW: To know how many users are registered

#endif
