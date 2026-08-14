#ifndef APP_APP_STATEMACHINE_H_
#define APP_APP_STATEMACHINE_H_

#include "../../STD_TYPES.h"

typedef enum {
    STATE_INIT,
    STATE_IDLE,
    STATE_AUTH_SUCCESS,
    STATE_AUTH_FAILED,
    STATE_ALARM,
    STATE_ENTER_ADMIN_PIN,

    // Post-Login Menus
    STATE_DASHBOARD,        // Main screen after login (1. Control, 2. System)
    STATE_CONTROL_MENU,     // LED toggling
    STATE_SYSTEM_MENU,      // 1. Fingerprint Mgmt, 2. Timer Settings

    // Fingerprint Management (Requires PIN)
    STATE_ADMIN_MENU,       // Add, Delete, Modify
    STATE_ENROLL_FINGER,
    STATE_ENTER_NAME,
    STATE_DELETE_USER,
    STATE_MODIFY_SELECT,
    STATE_MODIFY_CHOICE,

    // System Settings
    STATE_SETTINGS_MENU
} AppState_t;

void APP_FSM_Init(void);
void APP_FSM_Run(void);
void APP_FSM_SetState(AppState_t newState);

#endif /* APP_APP_STATEMACHINE_H_ */
