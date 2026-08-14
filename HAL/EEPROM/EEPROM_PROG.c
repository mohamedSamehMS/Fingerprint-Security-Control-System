/*
 * EEPROM_PROG.c
 *
 *  Created on: Aug 3, 2026
 *      Author: dell
 */
#include "../../STD_TYPES.h"
#include "../../BIT_MATH.h"
#include "../../MCAL/TWI/TWI_INT.h"
#include "EEPROM_CONFIG.h"
#include "EEPROM_INT.h"
#include <util/delay.h>

// Global variable to keep track of registered users
static u8 EEPROM_u8RegisteredUsers = 0;

void EEPROM_voidInit(void) {
    // Initialize the manager to count existing users
    EEPROM_uddtManagerInit();
}

// Private helper function: Ack Polling to wait for EEPROM write cycle
static EEPROM_ErrorType EEPROM_WaitForWriteComplete(u8 Copy_u8DeviceAddress) {
    u16 Local_u16Timeout = 1000; // Timeout counter
    while (Local_u16Timeout > 0) {
        if (TWI_SendStartCondition() == E_OK) {
            if (TWI_SendSlaveAddressWrite(Copy_u8DeviceAddress) == E_OK) {
                TWI_SendStopCondition();
                return EEPROM_OK; // EEPROM responded, write complete!
            }
        }
        Local_u16Timeout--;
    }
    // Timeout: the last attempt may have left the bus mid-transaction
    // (START issued, address NACKed, or start itself failed). Always
    // release the bus before reporting failure, or later transactions
    // on the shared I2C bus (LCD included) can hang.
    TWI_SendStopCondition();
    return EEPROM_DATA_WRITE_ERROR; // Timeout reached
}
EEPROM_ErrorType EEPROM_uddtWriteByte(u16 Copy_u16Address, u8 Copy_u8Data) {
    EEPROM_ErrorType Local_ErrorStatus = EEPROM_OK;
    u8 Local_u8EEPROMDeviceAddress = EEPROM_BASE_ADDRESS | (Copy_u16Address >> 8);
    u8 Local_u8EEPROMMemoryByte = (u8)Copy_u16Address;

    if(TWI_SendStartCondition() != E_OK){
        Local_ErrorStatus = EEPROM_START_ERROR;
    }
    else if(TWI_SendSlaveAddressWrite(Local_u8EEPROMDeviceAddress) != E_OK){
        Local_ErrorStatus = EEPROM_CHIP_ADDRESS_ERROR;
    }
    else if(TWI_MasterWriteDataByte(Local_u8EEPROMMemoryByte) != E_OK){
        Local_ErrorStatus = EEPROM_MEMORY_ADDRESS_ERROR;
    }
    else if(TWI_MasterWriteDataByte(Copy_u8Data) != E_OK){
        Local_ErrorStatus = EEPROM_DATA_WRITE_ERROR;
    }

    TWI_SendStopCondition();

    // Bypass Ack Polling for Proteus, use fixed delay
    if(Local_ErrorStatus == EEPROM_OK){
        _delay_ms(10); // Give the EEPROM time to write
    }

    return Local_ErrorStatus;
}

EEPROM_ErrorType EEPROM_uddtReadByte(u16 Copy_u16Address, u8 *Copy_pu8Data) {
    EEPROM_ErrorType Local_ErrorStatus = EEPROM_OK;
    u8 Local_u8EEPROMDeviceAddress = EEPROM_BASE_ADDRESS | (Copy_u16Address >> 8);
    u8 Local_u8EEPROMMemoryByte = (u8)Copy_u16Address;

    if(Copy_pu8Data == NULL){
        Local_ErrorStatus = EEPROM_NULL_POINTER_ERROR;
    }
    else{
        if(TWI_SendStartCondition() != E_OK){
            Local_ErrorStatus = EEPROM_START_ERROR;
        }
        else if(TWI_SendSlaveAddressWrite(Local_u8EEPROMDeviceAddress) != E_OK){
            Local_ErrorStatus = EEPROM_CHIP_ADDRESS_ERROR;
        }
        else if(TWI_MasterWriteDataByte(Local_u8EEPROMMemoryByte) != E_OK){
            Local_ErrorStatus = EEPROM_MEMORY_ADDRESS_ERROR;
        }
        else if(TWI_SendRepeatedStartCondition() != E_OK){
            Local_ErrorStatus = EEPROM_REPEATED_START_ERROR;
        }
        else if(TWI_SendSlaveAddressRead(Local_u8EEPROMDeviceAddress) != E_OK){
            Local_ErrorStatus = EEPROM_CHIP_ADDRESS_ERROR;
        }
        else if(TWI_MasterReadDataByteNack(Copy_pu8Data) != E_OK){
            Local_ErrorStatus = EEPROM_DATA_READ_ERROR;
        }
    }

    TWI_SendStopCondition();
    return Local_ErrorStatus;
}

EEPROM_ErrorType EEPROM_uddtWriteString(u16 Copy_u16Address, u8 *Copy_pu8String) {
    EEPROM_ErrorType Local_Status = EEPROM_OK;
    u8 i = 0;

    if (Copy_pu8String == NULL) {
        return EEPROM_NULL_POINTER_ERROR;
    }

    while (i < EEPROM_NAME_MAX_LEN && Copy_pu8String[i] != '\0') {
        Local_Status = EEPROM_uddtWriteByte(Copy_u16Address + i, Copy_pu8String[i]);
        if (Local_Status != EEPROM_OK) {
            return Local_Status;
        }
        i++;
    }
    // Ensure null terminator is written
    Local_Status = EEPROM_uddtWriteByte(Copy_u16Address + i, '\0');
    return Local_Status;
}

EEPROM_ErrorType EEPROM_uddtReadString(u16 Copy_u16Address, u8 *Copy_pu8String) {
    EEPROM_ErrorType Local_Status;
    u8 Local_u8Byte;
    u8 i = 0;

    if (Copy_pu8String == NULL) {
        return EEPROM_NULL_POINTER_ERROR;
    }

    while (i < EEPROM_NAME_MAX_LEN) {
        Local_Status = EEPROM_uddtReadByte(Copy_u16Address + i, &Local_u8Byte);
        if (Local_Status != EEPROM_OK) {
            return Local_Status;
        }
        if (Local_u8Byte == '\0' || Local_u8Byte == 0xFF) {
            break; // Stop at null terminator or empty EEPROM byte
        }
        Copy_pu8String[i] = Local_u8Byte;
        i++;
    }
    Copy_pu8String[i] = '\0';
    return EEPROM_OK;
}

EEPROM_ErrorType EEPROM_uddtDeleteByte(u16 Copy_u16Address) {
    return EEPROM_uddtWriteByte(Copy_u16Address, 0xFF);
}

EEPROM_ErrorType EEPROM_uddtEraseEEPROM(void){
    EEPROM_ErrorType Local_uddtErrorState = EEPROM_OK;

    // Only erase the memory space used by the 10 users (10 * 16 = 160 bytes)
    // This prevents the 20-second freeze!
    for(u16 Local_u16Address = 0; Local_u16Address < (EEPROM_MAX_USERS * EEPROM_SLOT_SIZE); Local_u16Address++){
        Local_uddtErrorState = EEPROM_uddtWriteByte(Local_u16Address, 0xFF);
        if(Local_uddtErrorState != EEPROM_OK){
            break;
        }
    }

    EEPROM_u8RegisteredUsers = 0; // Reset counter
    return Local_uddtErrorState;
}


// =========================================================================================
// MANAGER FUNCTIONS
// =========================================================================================

EEPROM_ErrorType EEPROM_uddtManagerInit(void) {
    EEPROM_ErrorType Local_Status;
    u8 Local_u8Status;
    EEPROM_u8RegisteredUsers = 0;

    // Count how many users are currently registered
    for(u8 i = 0; i < EEPROM_MAX_USERS; i++){
        Local_Status = EEPROM_uddtReadByte(i * EEPROM_SLOT_SIZE, &Local_u8Status);
        if(Local_Status != EEPROM_OK){
            return Local_Status;
        }
        if(Local_u8Status == EEPROM_SLOT_STATUS_VALID){
            EEPROM_u8RegisteredUsers++;
        }
    }
    return EEPROM_OK;
}

u8 EEPROM_u8ManagerGetUserCount(void) {
    return EEPROM_u8RegisteredUsers;
}

EEPROM_ErrorType EEPROM_uddtManagerSaveName(u8 Copy_u8Index, u8 *Copy_pu8Name) {
    EEPROM_ErrorType Local_Status;
    u8 Local_u8PrevStatus;
    u16 Local_u16Base = (u16)Copy_u8Index * EEPROM_SLOT_SIZE;

    if (Copy_pu8Name == NULL) {
        return EEPROM_NULL_POINTER_ERROR;
    }
    if (Copy_u8Index >= EEPROM_MAX_USERS) {
        return EEPROM_SLOT_OUT_OF_BOUNDS;
    }

    // Check whether the slot was already occupied first, so re-saving
    // an already-valid slot doesn't double-count it.
    Local_Status = EEPROM_uddtReadByte(Local_u16Base, &Local_u8PrevStatus);
    if (Local_Status != EEPROM_OK) {
        return Local_Status;
    }

    Local_Status = EEPROM_uddtWriteByte(Local_u16Base, EEPROM_SLOT_STATUS_VALID);
    if (Local_Status != EEPROM_OK) {
        return Local_Status;
    }

    Local_Status = EEPROM_uddtWriteString(Local_u16Base + 1, Copy_pu8Name);
    if (Local_Status == EEPROM_OK && Local_u8PrevStatus != EEPROM_SLOT_STATUS_VALID) {
        EEPROM_u8RegisteredUsers++; // Increment counter only if slot was previously empty
    }

    return Local_Status;
}

EEPROM_ErrorType EEPROM_uddtManagerReadName(u8 Copy_u8Index, u8 *Copy_pu8String) {
    EEPROM_ErrorType Local_Status;
    u8 Local_u8Status;
    u16 Local_u16Base = (u16)Copy_u8Index * EEPROM_SLOT_SIZE;

    if (Copy_pu8String == NULL) {
        return EEPROM_NULL_POINTER_ERROR;
    }
    if (Copy_u8Index >= EEPROM_MAX_USERS) {
        return EEPROM_SLOT_OUT_OF_BOUNDS;
    }

    Local_Status = EEPROM_uddtReadByte(Local_u16Base, &Local_u8Status);
    if (Local_Status != EEPROM_OK) {
        return Local_Status;
    }

    if (Local_u8Status != EEPROM_SLOT_STATUS_VALID) {
        return EEPROM_SLOT_EMPTY;   // Return specific error for empty slot
    }

    return EEPROM_uddtReadString(Local_u16Base + 1, Copy_pu8String);
}

EEPROM_ErrorType EEPROM_uddtManagerDeleteName(u8 Copy_u8Index) {
    EEPROM_ErrorType Local_Status;
    u8 Local_u8PrevStatus;
    u16 Local_u16Base;

    if (Copy_u8Index >= EEPROM_MAX_USERS) {
        return EEPROM_SLOT_OUT_OF_BOUNDS;
    }
    Local_u16Base = (u16)Copy_u8Index * EEPROM_SLOT_SIZE;

    // Only decrement if this slot was actually registered, so deleting
    // an already-empty slot can't make the count drift.
    Local_Status = EEPROM_uddtReadByte(Local_u16Base, &Local_u8PrevStatus);
    if (Local_Status != EEPROM_OK) {
        return Local_Status;
    }

    Local_Status = EEPROM_uddtDeleteByte(Local_u16Base);
    if (Local_Status == EEPROM_OK && Local_u8PrevStatus == EEPROM_SLOT_STATUS_VALID
        && EEPROM_u8RegisteredUsers > 0) {
        EEPROM_u8RegisteredUsers--; // Decrement counter
    }

    return Local_Status;
}
