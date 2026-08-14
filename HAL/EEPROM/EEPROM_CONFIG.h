/*
 * EEPROM_CONFIG.h
 *
 *  Created on: Aug 3, 2026
 *      Author: dell
 */

#ifndef HAL_EEPROM_EEPROM_CONFIG_H_
#define HAL_EEPROM_EEPROM_CONFIG_H_

#define EEPROM_BASE_ADDRESS          0b1010000
#define EEPROM_WRITE_DELAY_MS        20
#define EEPROM_ADDRESS_SIZE   		 1024




#define EEPROM_MAX_USERS   10u
#define EEPROM_NAME_MAX_LEN   14u
#define EEPROM_NAME_BUFFER_SIZE      (EEPROM_NAME_MAX_LEN + 1u)  /* +1 for null terminator; use this to size name buffers */


#define EEPROM_SLOT_SIZE            16u
#define EEPROM_SLOT_STATUS_VALID    0xAAu
#define EEPROM_SLOT_STATUS_EMPTY    0xFFu

#endif /* HAL_EEPROM_EEPROM_CONFIG_H_ */
