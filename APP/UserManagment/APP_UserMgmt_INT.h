#ifndef APP_USERMGMT_APP_USERMGMT_INT_H_
#define APP_USERMGMT_APP_USERMGMT_INT_H_

#include "../../STD_TYPES.h"

u8 APP_USRMGMT_FindFreeSlot(u8 *Copy_pu8FreeIndex);
u8 APP_USRMGMT_FindNextOccupiedSlot(u8 *Copy_pu8ViewID, s8 direction);

/* Wrappers to encapsulate Database + Sensor actions */
void APP_USRMGMT_SaveUserName(u8 index, u8* name);
void APP_USRMGMT_DeleteUser(u8 index);
void APP_USRMGMT_CancelEnrollment(u8 pageId);

#endif /* APP_USERMGMT_APP_USERMGMT_INT_H_ */
