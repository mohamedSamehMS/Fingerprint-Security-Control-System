#ifndef APP_CONTROL_APP_CONTROL_INT_H_
#define APP_CONTROL_APP_CONTROL_INT_H_

#include "../../STD_TYPES.h"

/* ========================================================================== */
/* ============================ Type Definitions ============================ */
/* ========================================================================== */

typedef enum {
    APP_DEVICE_1 = 0,
    APP_DEVICE_2,
    APP_DEVICE_3,
    APP_DEVICE_4,
    APP_DEVICE_SERVO         // Used only for comparison (e.g., if (index == APP_DEVICE_SERVO))
} AppDeviceId_t;

#define APP_DEVICE_COUNT  (APP_DEVICE_SERVO + 1) // Total items in the control menu (5)

/* ========================================================================== */
/* ============================= Public API ================================ */
/* ========================================================================== */

void APP_CTRL_InitHardware(void);

void APP_CTRL_BuzzerOn(void);
void APP_CTRL_BuzzerOff(void);
void APP_CTRL_BuzzerBeepShort(void);
void APP_CTRL_BuzzerBeepLong(void);

void APP_CTRL_DeviceOn(AppDeviceId_t deviceId);
void APP_CTRL_DeviceOff(AppDeviceId_t deviceId);
void APP_CTRL_DeviceToggle(AppDeviceId_t deviceId);
u8   APP_CTRL_DeviceGetState(AppDeviceId_t deviceId);

/* Servo Control has its own dedicated API, separate from On/Off devices */
void APP_CTRL_ServoMove(u8 angle);

void APP_CTRL_IdleTimerPause(void);
void APP_CTRL_IdleTimerResume(void);
void APP_CTRL_IdleTimerResetActivity(void);
void APP_CTRL_ProcessTimeout(void);
void APP_CTRL_UpdateStatusLEDs(u8 isAuthenticatedContext);
void APP_CTRL_ClearStatusLEDs(void); // NEW: Clean layering for timeout handler
void APP_CTRL_Timer1OverflowTick(void);
void APP_CTRL_AlarmActivate(void); // NEW: Atomically activate alarm and reset counter

extern volatile u8 TimeoutFlag;
extern volatile u8 PauseCount;
extern volatile u8 WarningFlag;
extern volatile u8 IdleTimeoutSetting;
extern volatile u8 AlarmLockoutSetting;
extern volatile u8 AlarmTimeoutFlag;
extern volatile u8 AlarmActive; // NEW: Dedicated flag for alarm state
#endif /* APP_CONTROL_APP_CONTROL_INT_H_ */
