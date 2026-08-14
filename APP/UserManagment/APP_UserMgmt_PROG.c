#include "APP_UserMgmt_INT.h"
#include "APP_UserMgmt_CONFIG.h"
#include "../../HAL/EEPROM/EEPROM_INT.h"
#include "../../HAL/EEPROM/EEPROM_CONFIG.h"
#include "../../HAL/R307/R307_INT.h"

/* Use a single global buffer to save SRAM stack space */
static u8 Global_USRMGMT_Scratch[APP_USRMGMT_NAME_MAX_LEN];

u8 APP_USRMGMT_FindFreeSlot(u8 *Copy_pu8FreeIndex) {
    for (u8 i = 0; i < EEPROM_MAX_USERS; i++) {
        if (EEPROM_uddtManagerReadName(i, Global_USRMGMT_Scratch) == EEPROM_SLOT_EMPTY) {
            *Copy_pu8FreeIndex = i;
            return 1;
        }
    }
    return 0;
}

u8 APP_USRMGMT_FindNextOccupiedSlot(u8 *Copy_pu8ViewID, s8 direction) {
    // FIX: Guard against direction == 0 to prevent infinite loop
    if (direction == 0) {
        return 0;
    }

    s16 i = (s16)*Copy_pu8ViewID + direction;
    while (i >= 0 && i < EEPROM_MAX_USERS) {
        if (EEPROM_uddtManagerReadName((u8)i, Global_USRMGMT_Scratch) == EEPROM_OK) {
            *Copy_pu8ViewID = (u8)i;
            return 1;
        }
        i += direction;
    }
    return 0;
}

/* Encapsulation Wrappers */
void APP_USRMGMT_SaveUserName(u8 index, u8* name) {
    EEPROM_uddtManagerSaveName(index, name);
}

void APP_USRMGMT_DeleteUser(u8 index) {
    R307_DeleteFinger(index);
    EEPROM_uddtManagerDeleteName(index);
}

void APP_USRMGMT_CancelEnrollment(u8 pageId) {
    R307_DeleteFinger(pageId);
}
