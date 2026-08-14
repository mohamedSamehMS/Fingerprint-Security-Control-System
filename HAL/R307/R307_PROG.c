/*
 * R307_PROG.c
 */
#include "../../STD_TYPES.h"
#include "../../BIT_MATH.h"
#include <util/delay.h>

#include "../../MCAL/USART/USART_INT.h"
#include "R307_PRIVATE.h"
#include "R307_CONFIG.h"
#include "R307_INT.h"

#ifndef NULL
#define NULL ((void*)0)
#endif

#define R307_ADDR_BYTE0 (u8)(R307_SENSOR_ADDRESS >> 24)
#define R307_ADDR_BYTE1 (u8)(R307_SENSOR_ADDRESS >> 16)
#define R307_ADDR_BYTE2 (u8)(R307_SENSOR_ADDRESS >> 8)
#define R307_ADDR_BYTE3 (u8)(R307_SENSOR_ADDRESS & 0xFF)

static R307_StatusType R307_MapStatus(u8 Copy_u8ConfCode) {
    switch (Copy_u8ConfCode) {
        case R307_OK:               return R307_STATUS_OK;
        case R307_ERR_NOFINGER:     return R307_STATUS_NO_FINGER;
        case R307_ERR_IMG_FAIL:
        case R307_ERR_IMG_MESSY:
        case R307_ERR_IMG_LESS:
        case R307_ERR_IMG_INVALID:  return R307_STATUS_MESSY_IMAGE;
        case R307_ERR_NOTFOUND:
        case R307_ERR_NOMATCH:      return R307_STATUS_NOT_FOUND;
        default:                    return R307_STATUS_UNKNOWN_ERROR;
    }
}

static Std_ReturnType R307_SendCommand(u8 Copy_u8CmdCode, u8 *Copy_pu8Params, u8 Copy_u8ParamLen) {
    u8 Local_u8Packet[20];
    u16 Local_u16Checksum = 0;
    // THE CRITICAL FIX IS HERE: +3 (Command Code + Params + Checksum)
    u16 Local_u16Length = Copy_u8ParamLen + 3;
    u8 Local_u8Idx = 0;
    u8 Local_u8LenHigh = (u8)(Local_u16Length >> 8);
    u8 Local_u8LenLow  = (u8)(Local_u16Length & 0xFF);

    Local_u8Packet[0] = R307_HEADER_HIGH;
    Local_u8Packet[1] = R307_HEADER_LOW;

    Local_u8Packet[2] = R307_ADDR_BYTE0;
    Local_u8Packet[3] = R307_ADDR_BYTE1;
    Local_u8Packet[4] = R307_ADDR_BYTE2;
    Local_u8Packet[5] = R307_ADDR_BYTE3;

    Local_u8Packet[6] = 0x01; // Packet ID

    Local_u8Packet[7] = Local_u8LenHigh;
    Local_u8Packet[8] = Local_u8LenLow;

    Local_u8Packet[9] = Copy_u8CmdCode;
    for (Local_u8Idx = 0; Local_u8Idx < Copy_u8ParamLen; Local_u8Idx++) {
        Local_u8Packet[10 + Local_u8Idx] = Copy_pu8Params[Local_u8Idx];
    }

    Local_u16Checksum = 0x01;
    Local_u16Checksum += Local_u8LenHigh;
    Local_u16Checksum += Local_u8LenLow;
    Local_u16Checksum += Copy_u8CmdCode;
    for (Local_u8Idx = 0; Local_u8Idx < Copy_u8ParamLen; Local_u8Idx++) {
        Local_u16Checksum += Copy_pu8Params[Local_u8Idx];
    }

    Local_u8Packet[10 + Copy_u8ParamLen] = (u8)(Local_u16Checksum >> 8);
    Local_u8Packet[11 + Copy_u8ParamLen] = (u8)(Local_u16Checksum & 0xFF);

    u8 Local_u8TotalLen = 12 + Copy_u8ParamLen;
    return USART_SendBuffer(Local_u8Packet, Local_u8TotalLen);
}

static R307_StatusType R307_ReceiveAck(u8 *Copy_pu8ConfCode, u8 *Copy_pu8Data, u8 *Copy_pu8DataLen) {
    u8 Local_u8Header[9];
    u16 Local_u16RemainingLen;
    u8 Local_u8Payload[20];
    u16 Local_u16CalcChecksum = 0;
    u16 Local_u16RecvChecksum = 0;
    u8 i;

    if (USART_ReceiveBuffer(Local_u8Header, 9) != E_OK) {
        return R307_STATUS_TIMEOUT;
    }

    if (Local_u8Header[0] != R307_HEADER_HIGH || Local_u8Header[1] != R307_HEADER_LOW) {
        return R307_STATUS_UNKNOWN_ERROR;
    }

    Local_u16RemainingLen = ((u16)Local_u8Header[7] << 8) | Local_u8Header[8];

    if (Local_u16RemainingLen > 20) {
        return R307_STATUS_UNKNOWN_ERROR;
    }

    if (USART_ReceiveBuffer(Local_u8Payload, (u8)Local_u16RemainingLen) != E_OK) {
        return R307_STATUS_TIMEOUT;
    }

    Local_u16CalcChecksum = Local_u8Header[6];
    Local_u16CalcChecksum += Local_u8Header[7];
    Local_u16CalcChecksum += Local_u8Header[8];

    for (i = 0; i < (Local_u16RemainingLen - 2); i++) {
        Local_u16CalcChecksum += Local_u8Payload[i];
    }

    Local_u16RecvChecksum = ((u16)Local_u8Payload[Local_u16RemainingLen - 2] << 8) | Local_u8Payload[Local_u16RemainingLen - 1];

    if (Local_u16CalcChecksum != Local_u16RecvChecksum) {
        return R307_STATUS_UNKNOWN_ERROR;
    }

    *Copy_pu8ConfCode = Local_u8Payload[0];

    if (Copy_pu8Data != NULL && Copy_pu8DataLen != NULL) {
        *Copy_pu8DataLen = (u8)(Local_u16RemainingLen - 3);
        for (i = 0; i < *Copy_pu8DataLen; i++) {
            Copy_pu8Data[i] = Local_u8Payload[1 + i];
        }
    }

    return R307_STATUS_OK;
}

void R307_voidInit(void) {
    _delay_ms(500);
}

R307_StatusType R307_CaptureImage(void) {
    u8 Local_u8ConfCode;
    R307_StatusType Local_Status;

    if (R307_SendCommand(R307_CMD_GENIMG, NULL, 0) != E_OK) {
        return R307_STATUS_TIMEOUT;
    }

    Local_Status = R307_ReceiveAck(&Local_u8ConfCode, NULL, NULL);
    if (Local_Status != R307_STATUS_OK) return Local_Status;

    return R307_MapStatus(Local_u8ConfCode);
}

R307_StatusType R307_GenerateTemplate(u8 Copy_u8BufferID) {
    u8 Local_u8ConfCode;
    u8 Local_u8Param = Copy_u8BufferID;

    if (R307_SendCommand(R307_CMD_IMG2TZ, &Local_u8Param, 1) != E_OK) {
        return R307_STATUS_TIMEOUT;
    }

    R307_StatusType Local_Status = R307_ReceiveAck(&Local_u8ConfCode, NULL, NULL);
    if (Local_Status != R307_STATUS_OK) return Local_Status;

    return R307_MapStatus(Local_u8ConfCode);
}

R307_StatusType R307_CreateModel(void) {
    u8 Local_u8ConfCode;

    if (R307_SendCommand(R307_CMD_REGMODEL, NULL, 0) != E_OK) {
        return R307_STATUS_TIMEOUT;
    }

    R307_StatusType Local_Status = R307_ReceiveAck(&Local_u8ConfCode, NULL, NULL);
    if (Local_Status != R307_STATUS_OK) return Local_Status;

    return R307_MapStatus(Local_u8ConfCode);
}

R307_StatusType R307_StoreTemplate(u8 Copy_u8BufferID, u16 Copy_u16PageID) {
    u8 Local_u8ConfCode;
    u8 Local_u8Params[3];

    Local_u8Params[0] = Copy_u8BufferID;
    Local_u8Params[1] = (u8)(Copy_u16PageID >> 8);
    Local_u8Params[2] = (u8)(Copy_u16PageID & 0xFF);

    if (R307_SendCommand(R307_CMD_STORE, Local_u8Params, 3) != E_OK) {
        return R307_STATUS_TIMEOUT;
    }

    R307_StatusType Local_Status = R307_ReceiveAck(&Local_u8ConfCode, NULL, NULL);
    if (Local_Status != R307_STATUS_OK) return Local_Status;

    return R307_MapStatus(Local_u8ConfCode);
}

R307_StatusType R307_SearchFinger(u8 Copy_u8BufferID, u16 *Copy_pu16PageID, u16 *Copy_pu16MatchScore) {
    u8 Local_u8ConfCode;
    u8 Local_u8Params[5];
    u8 Local_u8Data[4];
    u8 Local_u8DataLen;

    Local_u8Params[0] = Copy_u8BufferID;
    Local_u8Params[1] = 0x00;
    Local_u8Params[2] = 0x00;
    Local_u8Params[3] = 0x01;
    Local_u8Params[4] = 0xFF;

    if (R307_SendCommand(R307_CMD_SEARCH, Local_u8Params, 5) != E_OK) {
        return R307_STATUS_TIMEOUT;
    }

    R307_StatusType Local_Status = R307_ReceiveAck(&Local_u8ConfCode, Local_u8Data, &Local_u8DataLen);
    if (Local_Status != R307_STATUS_OK) return Local_Status;

    if (Local_u8ConfCode == R307_OK && Copy_pu16PageID != NULL && Copy_pu16MatchScore != NULL) {
        *Copy_pu16PageID = (Local_u8Data[0] << 8) | Local_u8Data[1];
        *Copy_pu16MatchScore = (Local_u8Data[2] << 8) | Local_u8Data[3];
    }

    return R307_MapStatus(Local_u8ConfCode);
}

R307_StatusType R307_DeleteTemplate(u16 Copy_u16PageID, u16 Copy_u16Count) {
    u8 Local_u8ConfCode;
    u8 Local_u8Params[4];

    Local_u8Params[0] = (u8)(Copy_u16PageID >> 8);
    Local_u8Params[1] = (u8)(Copy_u16PageID & 0xFF);
    Local_u8Params[2] = (u8)(Copy_u16Count >> 8);
    Local_u8Params[3] = (u8)(Copy_u16Count & 0xFF);

    if (R307_SendCommand(R307_CMD_DELET, Local_u8Params, 4) != E_OK) {
        return R307_STATUS_TIMEOUT;
    }

    R307_StatusType Local_Status = R307_ReceiveAck(&Local_u8ConfCode, NULL, NULL);
    if (Local_Status != R307_STATUS_OK) return Local_Status;

    return R307_MapStatus(Local_u8ConfCode);
}

R307_StatusType R307_EmptyLibrary(void) {
    u8 Local_u8ConfCode;

    if (R307_SendCommand(R307_CMD_EMPTY, NULL, 0) != E_OK) {
        return R307_STATUS_TIMEOUT;
    }

    R307_StatusType Local_Status = R307_ReceiveAck(&Local_u8ConfCode, NULL, NULL);
    if (Local_Status != R307_STATUS_OK) return Local_Status;

    return R307_MapStatus(Local_u8ConfCode);
}

typedef enum {
    R307_ENROLL_STEP_IDLE = 0,
    R307_ENROLL_STEP_WAIT_SCAN1,
    R307_ENROLL_STEP_CONVERT1,
    R307_ENROLL_STEP_INTERSCAN_DELAY,
    R307_ENROLL_STEP_WAIT_SCAN2,
    R307_ENROLL_STEP_CONVERT2,
    R307_ENROLL_STEP_MERGE,
    R307_ENROLL_STEP_STORE
} R307_EnrollStepType;

static R307_EnrollStepType R307_EnrollStep = R307_ENROLL_STEP_IDLE;
static u16 R307_EnrollPageID = 0;
static u16 R307_EnrollTickCounter = 0;

void R307_voidEnrollStart(u16 Copy_u16PageID) {
    R307_EnrollPageID = Copy_u16PageID;
    R307_EnrollTickCounter = 0;
    R307_EnrollStep = R307_ENROLL_STEP_WAIT_SCAN1;
}

R307_StatusType R307_EnrollFingerStep(u8 *Copy_pu8ScanNumber) {
    R307_StatusType Local_Status;

    switch (R307_EnrollStep) {

    case R307_ENROLL_STEP_WAIT_SCAN1:
        if (Copy_pu8ScanNumber != NULL) *Copy_pu8ScanNumber = 1;
        Local_Status = R307_CaptureImage();

        if (Local_Status == R307_STATUS_NO_FINGER) {
            R307_EnrollTickCounter++;
            if (R307_EnrollTickCounter >= R307_ENROLL_SCAN_TIMEOUT_TICKS) {
                R307_EnrollStep = R307_ENROLL_STEP_IDLE;
                return R307_STATUS_TIMEOUT;
            }
            return R307_STATUS_BUSY;
        }
        if (Local_Status != R307_STATUS_OK) {
            R307_EnrollStep = R307_ENROLL_STEP_IDLE;
            return Local_Status;
        }

        R307_EnrollStep = R307_ENROLL_STEP_CONVERT1;
        return R307_STATUS_BUSY;

    case R307_ENROLL_STEP_CONVERT1:
        if (Copy_pu8ScanNumber != NULL) *Copy_pu8ScanNumber = 1;
        Local_Status = R307_GenerateTemplate(1);
        if (Local_Status != R307_STATUS_OK) {
            R307_EnrollStep = R307_ENROLL_STEP_IDLE;
            return Local_Status;
        }
        R307_EnrollTickCounter = 0;
        R307_EnrollStep = R307_ENROLL_STEP_INTERSCAN_DELAY;
        return R307_STATUS_BUSY;

    case R307_ENROLL_STEP_INTERSCAN_DELAY:
        if (Copy_pu8ScanNumber != NULL) *Copy_pu8ScanNumber = 1;
        R307_EnrollTickCounter++;
        if (R307_EnrollTickCounter >= R307_ENROLL_INTERSCAN_DELAY_TICKS) {
            R307_EnrollTickCounter = 0;
            R307_EnrollStep = R307_ENROLL_STEP_WAIT_SCAN2;
        }
        return R307_STATUS_BUSY;

    case R307_ENROLL_STEP_WAIT_SCAN2:
        if (Copy_pu8ScanNumber != NULL) *Copy_pu8ScanNumber = 2;
        Local_Status = R307_CaptureImage();

        if (Local_Status == R307_STATUS_NO_FINGER) {
            R307_EnrollTickCounter++;
            if (R307_EnrollTickCounter >= R307_ENROLL_SCAN_TIMEOUT_TICKS) {
                R307_EnrollStep = R307_ENROLL_STEP_IDLE;
                return R307_STATUS_TIMEOUT;
            }
            return R307_STATUS_BUSY;
        }
        if (Local_Status != R307_STATUS_OK) {
            R307_EnrollStep = R307_ENROLL_STEP_IDLE;
            return Local_Status;
        }

        R307_EnrollStep = R307_ENROLL_STEP_CONVERT2;
        return R307_STATUS_BUSY;

    case R307_ENROLL_STEP_CONVERT2:
        if (Copy_pu8ScanNumber != NULL) *Copy_pu8ScanNumber = 2;
        Local_Status = R307_GenerateTemplate(2);
        if (Local_Status != R307_STATUS_OK) {
            R307_EnrollStep = R307_ENROLL_STEP_IDLE;
            return Local_Status;
        }
        R307_EnrollStep = R307_ENROLL_STEP_MERGE;
        return R307_STATUS_BUSY;

    case R307_ENROLL_STEP_MERGE:
        if (Copy_pu8ScanNumber != NULL) *Copy_pu8ScanNumber = 2;
        Local_Status = R307_CreateModel();
        if (Local_Status != R307_STATUS_OK) {
            R307_EnrollStep = R307_ENROLL_STEP_IDLE;
            return Local_Status;
        }
        R307_EnrollStep = R307_ENROLL_STEP_STORE;
        return R307_STATUS_BUSY;

    case R307_ENROLL_STEP_STORE:
        if (Copy_pu8ScanNumber != NULL) *Copy_pu8ScanNumber = 2;
        Local_Status = R307_StoreTemplate(1, R307_EnrollPageID);
        R307_EnrollStep = R307_ENROLL_STEP_IDLE;
        return Local_Status;

    case R307_ENROLL_STEP_IDLE:
    default:
        return R307_STATUS_UNKNOWN_ERROR;
    }
}

R307_StatusType R307_DeleteFinger(u16 Copy_u16PageID) {
    return R307_DeleteTemplate(Copy_u16PageID, 1);
}
