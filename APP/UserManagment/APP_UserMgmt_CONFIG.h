#ifndef APP_USERMGMT_APP_USERMGMT_CONFIG_H_
#define APP_USERMGMT_APP_USERMGMT_CONFIG_H_

#include "../../HAL/EEPROM/EEPROM_CONFIG.h"

/* The maximum length of a user's name buffer.
 * Derived directly from the EEPROM HAL to ensure single-source-of-truth. */
#define APP_USRMGMT_NAME_MAX_LEN     EEPROM_NAME_BUFFER_SIZE

#endif /* APP_USERMGMT_APP_USERMGMT_CONFIG_H_ */
