#ifndef HAL_R307_R307_PRIVATE_H_
#define HAL_R307_R307_PRIVATE_H_
#include "R307_INT.h"

#define R307_HEADER_HIGH        0xEF
#define R307_HEADER_LOW         0x01
#define R307_DEFAULT_ADDRESS    0xFFFFFFFFUL

#define R307_CMD_GENIMG         0x01
#define R307_CMD_IMG2TZ         0x02
#define R307_CMD_REGMODEL       0x05
#define R307_CMD_STORE          0x06
#define R307_CMD_SEARCH         0x04
#define R307_CMD_DELET          0x0C
#define R307_CMD_EMPTY          0x0D

#define R307_OK                 0x00
#define R307_ERR_RECV           0x01
#define R307_ERR_NOFINGER       0x02
#define R307_ERR_IMG_FAIL       0x03
#define R307_ERR_IMG_MESSY      0x04
#define R307_ERR_IMG_LESS       0x05
#define R307_ERR_IMG_INVALID    0x06
#define R307_ERR_MISMATCH       0x07
#define R307_ERR_NOMATCH        0x08  /* Finger doesn't match (used by Match cmd, not Search) */
#define R307_ERR_NOTFOUND       0x09
#define R307_ERR_DUPLICATE      0x0A
#define R307_ERR_FLASH          0x0C

#define R307_CMD_PKT_LEN        12
#define R307_ACK_PKT_MIN_LEN    12
#endif /* HAL_R307_R307_PRIVATE_H_ */
