#ifndef HAL_R307_R307_INT_H_
#define HAL_R307_R307_INT_H_
#include "../../STD_TYPES.h"
#include "R307_CONFIG.h"

/* Public Status Enum for Application Layer.
 * R307_STATUS_BUSY is new: it means "still working, call
 * R307_EnrollFingerStep() again next loop tick — this is not an error." */
typedef enum {
    R307_STATUS_OK = 0,
    R307_STATUS_NO_FINGER,
    R307_STATUS_MESSY_IMAGE,
    R307_STATUS_NOT_FOUND,
    R307_STATUS_TIMEOUT,
    R307_STATUS_BUSY,
    R307_STATUS_UNKNOWN_ERROR
} R307_StatusType;

/* Initialization */
void R307_voidInit(void);

/* Core Fingerprint Operations (all non-blocking, single UART round trip each) */
R307_StatusType R307_CaptureImage(void);
R307_StatusType R307_GenerateTemplate(u8 Copy_u8BufferID);
R307_StatusType R307_CreateModel(void);
R307_StatusType R307_StoreTemplate(u8 Copy_u8BufferID, u16 Copy_u16PageID);

/* Authentication & Management */
R307_StatusType R307_SearchFinger(u8 Copy_u8BufferID, u16 *Copy_pu16PageID, u16 *Copy_pu16MatchScore);
R307_StatusType R307_DeleteTemplate(u16 Copy_u16PageID, u16 Copy_u16Count);
R307_StatusType R307_EmptyLibrary(void);

/* =======================================================================
 * Non-blocking Enroll state machine.
 * Usage from the Application FSM's Enroll state:
 *
 *   On entering Enroll-capture sub-state:
 *       R307_voidEnrollStart(targetPageID);
 *
 *   Every loop tick while in that sub-state:
 *       u8 scanNum;
 *       R307_StatusType st = R307_EnrollFingerStep(&scanNum);
 *       if (st == R307_STATUS_BUSY) {
 *           // update LCD based on scanNum (1 or 2), keep polling buttons, stay in this sub-state
 *       } else {
 *           // st is the final result: OK (enrolled), TIMEOUT, MESSY_IMAGE, or UNKNOWN_ERROR
 *           // transition out of this sub-state
 *       }
 * ======================================================================= */
void R307_voidEnrollStart(u16 Copy_u16PageID);
R307_StatusType R307_EnrollFingerStep(u8 *Copy_pu8ScanNumber);

/* Delete is a single round trip already — safe to call directly, no state machine needed */
R307_StatusType R307_DeleteFinger(u16 Copy_u16PageID);

#endif /* HAL_R307_R307_INT_H_ */
