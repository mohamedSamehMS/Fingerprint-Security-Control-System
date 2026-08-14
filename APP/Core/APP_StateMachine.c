#include "../../STD_TYPES.h"
#include "../../BIT_MATH.h"
#include <util/delay.h>
#include <string.h>

/* MCAL and HAL Layers */
#include "../../MCAL/DIO_INIT.h"
#include "../../MCAL/TWI/TWI_INT.h"
#include "../../MCAL/USART/USART_INT.h"
#include "../../MCAL/INTERRUPTS/GLBI_INT.h"
#include "../../HAL/EEPROM/EEPROM_INT.h"
#include "../../HAL/EEPROM/EEPROM_CONFIG.h" // For EEPROM_NAME_MAX_LEN
#include "../../HAL/R307/R307_INT.h"
#include "../../HAL/LCD/LCD_INIT.h"

/* APP Modules */
#include "APP_StateMachine.h"
#include "APP_HardwareMapping.h"
#include "../Control/APP_Control_INT.h"
#include "../UserManagment/APP_UserMgmt_INT.h"
#include "../UI/APP_UI_INT.h"

// =========================================================================
//                           PRIVATE VARIABLES
// =========================================================================

static AppState_t CurrentState = STATE_INIT;
static u8 FailCounter = 0;
static u16 MatchedUserID = 0;
static u8 StateFirstEntryFlag = 1;

static u8 SelectedDeviceIndex = 0;
static u8 ServoAngle = 0;

static u8 NameBuffer[16];
static u8 CharIndex = 0;
static u8 CurrentChar = 'A';
static u8 EnrollTargetID = 0;
static u8 DeleteViewID = 0;
static u8 EnrollScanNum = 0;
static u8 ModifyTargetID = 0;
static u8 IsNewEnrollment = 0;

#define ADMIN_PIN "1234"
static u8 PinBuffer[5];
static u8 PinIndex = 0;
static u8 CurrentDigit = '0';
static u8 PinAttempts = 0;
// PinPurpose: 0 = Clear Alarm, 1 = Open Admin Menu, 2 = Admin Login from Idle
static u8 PinPurpose = 0;

#define EEPROM_ADDR_IDLE_TIMEOUT  0x00A0
#define EEPROM_ADDR_ALARM_LOCKOUT 0x00A1

/* ==============================================================================
 * SECURITY DESIGN TRADEOFF: AlarmLockoutSetting
 * ==============================================================================
 * A non-zero value (e.g., 30s) means the alarm will auto-clear and return to
 * STATE_IDLE without requiring the Admin PIN. This intentionally trades away
 * the "PIN-mandatory" security to satisfy the project requirement:
 * "lock out further attempts for a set period of time OR until reset."
 * The factory default is 0 (Manual PIN Reset only) to ensure the system is
 * secure out-of-the-box. Changing this to a non-zero value is an explicit
 * administrative choice to enable "timed lockout" fail-safe mode.
 * ============================================================================== */

// =========================================================================
//                           PUBLIC FUNCTIONS
// =========================================================================

void APP_FSM_Init(void) {
    APP_CTRL_InitHardware();
    APP_UI_Init();

    TWI_voidInit();
    EEPROM_voidInit();

    DIO_setPinDirection(DIO_PORTD, DIO_PIN0, DIO_PIN_INPUT);
    DIO_setPinDirection(DIO_PORTD, DIO_PIN1, DIO_PIN_OUTPUT);
    USART_voidInit();
    R307_voidInit();

    u8 idleSetting, alarmSetting;
    EEPROM_uddtReadByte(EEPROM_ADDR_IDLE_TIMEOUT, &idleSetting);
    EEPROM_uddtReadByte(EEPROM_ADDR_ALARM_LOCKOUT, &alarmSetting);

    IdleTimeoutSetting = (idleSetting == 0xFF) ? 30 : idleSetting;
    AlarmLockoutSetting = (alarmSetting == 0xFF) ? 0 : alarmSetting;

    APP_UI_ClearScreen();
    APP_UI_PrintString((u8*)"Security Sys");
    APP_UI_GotoPosition(LCD_LINE_SECOND, 0);
    APP_UI_PrintString((u8*)"Boot...");
    _delay_ms(1000);

    FailCounter = 0;

    // FIX: Enable Global Interrupts LAST, after all hardware is fully initialized
    GLBI_voidEnableGlobal();

    APP_FSM_SetState(STATE_IDLE);
}

void APP_FSM_SetState(AppState_t newState) {
    CurrentState = newState;
    StateFirstEntryFlag = 1;
}

void APP_FSM_Run(void) {
    u8 btnUp = DIO_PIN_HIGH, btnDown = DIO_PIN_HIGH, btnSelect = DIO_PIN_HIGH, btnBack = DIO_PIN_HIGH, btnAdmin = DIO_PIN_HIGH;
    static u8 PreviousButtonPressed = 0;

    DIO_getPinValue(APP_BTN_PORT, APP_BTN_UP_PIN, &btnUp);
    DIO_getPinValue(APP_BTN_PORT, APP_BTN_DOWN_PIN, &btnDown);
    DIO_getPinValue(APP_BTN_PORT, APP_BTN_SELECT_PIN, &btnSelect);
    DIO_getPinValue(APP_BTN_PORT, APP_BTN_BACK_PIN, &btnBack);
    DIO_getPinValue(APP_BTN_PORT, APP_BTN_ADMIN_PIN, &btnAdmin);

    u8 AnyButtonPressed = (btnUp == DIO_PIN_LOW || btnDown == DIO_PIN_LOW || btnSelect == DIO_PIN_LOW || btnBack == DIO_PIN_LOW || btnAdmin == DIO_PIN_LOW);

    if (AnyButtonPressed) {
        APP_CTRL_IdleTimerResetActivity();
        if (!PreviousButtonPressed && AlarmActive == 0) {
            APP_CTRL_BuzzerBeepShort();
        }
    }
    PreviousButtonPressed = AnyButtonPressed;

    // FIX: Handle Idle Timeout Globally
    if (TimeoutFlag) {
        APP_CTRL_ProcessTimeout();

        if (CurrentState >= STATE_DASHBOARD && CurrentState <= STATE_SETTINGS_MENU) {
            APP_UI_ClearScreen();
            APP_UI_PrintString((u8*)"Expired!");
            _delay_ms(1500);
            APP_CTRL_ClearStatusLEDs();
            APP_FSM_SetState(STATE_IDLE);
            return;
        }
        APP_CTRL_ClearStatusLEDs();
    }

    if (AlarmTimeoutFlag) {
        AlarmActive = 0;
        AlarmTimeoutFlag = 0;
        APP_CTRL_BuzzerOff();
        APP_CTRL_IdleTimerResume();
        FailCounter = 0;

        APP_CTRL_DeviceOff(APP_DEVICE_1);
        APP_CTRL_DeviceOff(APP_DEVICE_2);
        APP_CTRL_DeviceOff(APP_DEVICE_3);
        APP_CTRL_DeviceOff(APP_DEVICE_4);
        APP_CTRL_ServoMove(0);
        ServoAngle = 0;

        APP_FSM_SetState(STATE_IDLE);
        return;
    }

    u8 isAuthContext = (CurrentState >= STATE_DASHBOARD && CurrentState <= STATE_SETTINGS_MENU);
    APP_CTRL_UpdateStatusLEDs(isAuthContext);

    switch (CurrentState) {
        case STATE_INIT:
            APP_FSM_Init();
            break;

        case STATE_IDLE:
            if (StateFirstEntryFlag) {
                if (PauseCount == 0) {
                    APP_CTRL_IdleTimerPause();
                }
                APP_UI_ClearScreen();
                APP_UI_PrintString((u8*)"SECURE DOOR");
                APP_UI_GotoPosition(LCD_LINE_SECOND, 0);
                APP_UI_PrintString((u8*)"Scan Finger...");
                StateFirstEntryFlag = 0;
            }

            // NEW FEATURE: Admin PIN Login from Idle Screen
            if (btnSelect == DIO_PIN_LOW) {
                _delay_ms(300);
                PinIndex = 0; CurrentDigit = '0'; PinAttempts = 0; memset(PinBuffer, 0, 5);
                PinPurpose = 2; // 2 = Admin Login from Idle
                APP_FSM_SetState(STATE_ENTER_ADMIN_PIN);
                break; // Exit state processing immediately
            }

            R307_StatusType Local_R307Status = R307_CaptureImage();
            if (Local_R307Status == R307_STATUS_OK) {
                _delay_ms(300);
                if (R307_GenerateTemplate(1) == R307_STATUS_OK) {
                    u16 Local_u16Score;
                    if (R307_SearchFinger(1, &MatchedUserID, &Local_u16Score) == R307_STATUS_OK) {
                        APP_FSM_SetState(STATE_AUTH_SUCCESS);
                    } else {
                        APP_FSM_SetState(STATE_AUTH_FAILED);
                    }
                } else {
                    APP_FSM_SetState(STATE_AUTH_FAILED);
                }
            } else if (Local_R307Status == R307_STATUS_TIMEOUT) {
                APP_UI_ClearScreen();
                APP_UI_PrintString((u8*)"Sensor Err!");
                _delay_ms(2000);
                StateFirstEntryFlag = 1;
            }
            break;

        case STATE_AUTH_SUCCESS:
            if (StateFirstEntryFlag) {
                FailCounter = 0;
                EEPROM_ErrorType readStatus = EEPROM_uddtManagerReadName(MatchedUserID, NameBuffer);
                APP_UI_ClearScreen();
                APP_UI_PrintString((u8*)"Welcome!");
                APP_UI_GotoPosition(LCD_LINE_SECOND, 0);
                if (readStatus == EEPROM_OK) APP_UI_PrintString(NameBuffer);
                else APP_UI_PrintString((u8*)"Unknown");
                _delay_ms(2000);
                APP_FSM_SetState(STATE_DASHBOARD);
            }
            break;

        case STATE_AUTH_FAILED:
            if (StateFirstEntryFlag) {
                FailCounter++;
                APP_UI_ClearScreen();
                APP_UI_PrintString((u8*)"Access Denied!");
                APP_UI_GotoPosition(LCD_LINE_SECOND, 0);
                APP_UI_PrintString((u8*)"Tries left: ");
                APP_UI_PrintNumber((u32)(3 - FailCounter));
                _delay_ms(2000);
                if (FailCounter >= 3) APP_FSM_SetState(STATE_ALARM);
                else APP_FSM_SetState(STATE_IDLE);
            }
            break;

        case STATE_ALARM:
            if (StateFirstEntryFlag) {
                if (PauseCount == 0) APP_CTRL_IdleTimerPause();
                APP_CTRL_AlarmActivate();
                APP_CTRL_BuzzerOn();
                APP_UI_ClearScreen();
                APP_UI_PrintString((u8*)"ALARM!");
                APP_UI_GotoPosition(LCD_LINE_SECOND, 0);
                APP_UI_PrintString((u8*)"Press for PIN");
                StateFirstEntryFlag = 0;
            }

            if (btnBack == DIO_PIN_LOW || btnSelect == DIO_PIN_LOW || btnUp == DIO_PIN_LOW || btnDown == DIO_PIN_LOW) {
                _delay_ms(300);
                PinIndex = 0; CurrentDigit = '0'; PinAttempts = 0; memset(PinBuffer, 0, 5);
                PinPurpose = 0;
                APP_FSM_SetState(STATE_ENTER_ADMIN_PIN);
            }
            break;

        case STATE_ENTER_ADMIN_PIN:
            if (StateFirstEntryFlag) {
                APP_UI_DrawPinEntryScreen(PinIndex, CurrentDigit);
                StateFirstEntryFlag = 0;
            }

            if (btnUp == DIO_PIN_LOW) {
                _delay_ms(200);
                if (CurrentDigit == '9') CurrentDigit = '0'; else CurrentDigit++;
                APP_UI_UpdatePinDisplay(PinIndex, CurrentDigit);
            } else if (btnDown == DIO_PIN_LOW) {
                _delay_ms(200);
                if (CurrentDigit == '0') CurrentDigit = '9'; else CurrentDigit--;
                APP_UI_UpdatePinDisplay(PinIndex, CurrentDigit);
            } else if (btnSelect == DIO_PIN_LOW) {
                _delay_ms(300);
                if (PinIndex < 4) {
                    PinBuffer[PinIndex++] = CurrentDigit;
                    APP_UI_UpdatePinDisplay(PinIndex, CurrentDigit);
                }
                if (PinIndex == 4) {
                    PinBuffer[4] = '\0';
                    if (memcmp(PinBuffer, ADMIN_PIN, 4) == 0) {
                        APP_UI_ClearScreen(); APP_UI_PrintString((u8*)"PIN OK!"); _delay_ms(1500);
                        FailCounter = 0;
                        if (PinPurpose == 0) {
                            AlarmActive = 0;
                            APP_CTRL_BuzzerOff();
                            APP_CTRL_IdleTimerResume();
                            APP_FSM_SetState(STATE_IDLE);
                        } else if (PinPurpose == 2) {
                            // NEW: Admin Login successful, go straight to Dashboard
                            APP_FSM_SetState(STATE_DASHBOARD);
                        } else {
                            APP_FSM_SetState(STATE_ADMIN_MENU);
                        }
                    } else {
                        PinAttempts++;
                        if (PinAttempts >= 3) {
                            APP_UI_ClearScreen(); APP_UI_PrintString((u8*)"Wrong PIN!"); _delay_ms(1500);
                            // NEW: If Admin Login (2) or Alarm Clear (0) fails 3 times, trigger Alarm
                            if (PinPurpose == 0 || PinPurpose == 2) APP_FSM_SetState(STATE_ALARM);
                            else APP_FSM_SetState(STATE_SYSTEM_MENU);
                        } else {
                            APP_UI_ClearScreen(); APP_UI_PrintString((u8*)"Retry PIN");
                            APP_UI_GotoPosition(LCD_LINE_SECOND, 0); APP_UI_PrintString((u8*)"Left: "); APP_UI_PrintNumber((u32)(3 - PinAttempts));
                            _delay_ms(1500);
                            PinIndex = 0; memset(PinBuffer, 0, 5); StateFirstEntryFlag = 1;
                        }
                    }
                }
            } else if (btnBack == DIO_PIN_LOW) {
                _delay_ms(300);
                if (PinIndex > 0) {
                    PinIndex--; PinBuffer[PinIndex] = '\0';
                    APP_UI_UpdatePinDisplay(PinIndex, CurrentDigit);
                } else {
                    // NEW: Cancel Admin Login returns to Idle
                    if (PinPurpose == 0) APP_FSM_SetState(STATE_ALARM);
                    else if (PinPurpose == 2) APP_FSM_SetState(STATE_IDLE);
                    else APP_FSM_SetState(STATE_SYSTEM_MENU);
                }
            }
            break;

        // =============================================================
        //                  POST-LOGIN DASHBOARD & MENUS
        // =============================================================

        case STATE_DASHBOARD:
            if (StateFirstEntryFlag) {
                if (PauseCount > 0) {
                    APP_CTRL_IdleTimerResume();
                }
                APP_UI_ClearScreen();
                APP_UI_PrintString((u8*)"1.Control");
                APP_UI_GotoPosition(LCD_LINE_SECOND, 0);
                APP_UI_PrintString((u8*)"2.System");
                StateFirstEntryFlag = 0;
            }
            if (btnUp == DIO_PIN_LOW) { _delay_ms(300); APP_FSM_SetState(STATE_CONTROL_MENU); }
            else if (btnDown == DIO_PIN_LOW) { _delay_ms(300); APP_FSM_SetState(STATE_SYSTEM_MENU); }
            else if (btnBack == DIO_PIN_LOW) {
                _delay_ms(300);
                APP_CTRL_DeviceOff(APP_DEVICE_1);
                APP_CTRL_DeviceOff(APP_DEVICE_2);
                APP_CTRL_DeviceOff(APP_DEVICE_3);
                APP_CTRL_DeviceOff(APP_DEVICE_4);
                APP_CTRL_ServoMove(0);
                ServoAngle = 0;
                APP_FSM_SetState(STATE_IDLE);
            }
            break;

        case STATE_CONTROL_MENU:
            if (StateFirstEntryFlag) {
                APP_UI_ClearScreen();
                APP_UI_GotoPosition(LCD_LINE_SECOND, 0);
                APP_UI_PrintString((u8*)"SEL:Tog BK:Out");

                if (SelectedDeviceIndex == APP_DEVICE_SERVO) {
                    APP_UI_DrawControlMenu(SelectedDeviceIndex, ServoAngle);
                } else {
                    APP_UI_DrawControlMenu(SelectedDeviceIndex, APP_CTRL_DeviceGetState(SelectedDeviceIndex));
                }
                StateFirstEntryFlag = 0;
            }

            if (btnUp == DIO_PIN_LOW) {
                _delay_ms(300);
                SelectedDeviceIndex = (SelectedDeviceIndex + 1) % APP_DEVICE_COUNT;
                if (SelectedDeviceIndex == APP_DEVICE_SERVO) {
                    APP_UI_DrawControlMenu(SelectedDeviceIndex, ServoAngle);
                } else {
                    APP_UI_DrawControlMenu(SelectedDeviceIndex, APP_CTRL_DeviceGetState(SelectedDeviceIndex));
                }
            } else if (btnDown == DIO_PIN_LOW) {
                _delay_ms(300);
                SelectedDeviceIndex = (SelectedDeviceIndex - 1 + APP_DEVICE_COUNT) % APP_DEVICE_COUNT;
                if (SelectedDeviceIndex == APP_DEVICE_SERVO) {
                    APP_UI_DrawControlMenu(SelectedDeviceIndex, ServoAngle);
                } else {
                    APP_UI_DrawControlMenu(SelectedDeviceIndex, APP_CTRL_DeviceGetState(SelectedDeviceIndex));
                }
            } else if (btnSelect == DIO_PIN_LOW) {
                _delay_ms(300);
                if (SelectedDeviceIndex == APP_DEVICE_SERVO) {
                    if (ServoAngle == 0) ServoAngle = 90;
                    else if (ServoAngle == 90) ServoAngle = 180;
                    else ServoAngle = 0;
                    APP_CTRL_ServoMove(ServoAngle);
                } else {
                    APP_CTRL_DeviceToggle(SelectedDeviceIndex);
                }
                if (SelectedDeviceIndex == APP_DEVICE_SERVO) {
                    APP_UI_DrawControlMenu(SelectedDeviceIndex, ServoAngle);
                } else {
                    APP_UI_DrawControlMenu(SelectedDeviceIndex, APP_CTRL_DeviceGetState(SelectedDeviceIndex));
                }
            } else if (btnBack == DIO_PIN_LOW) {
                _delay_ms(300);
                APP_FSM_SetState(STATE_DASHBOARD);
            }
            break;

        case STATE_SYSTEM_MENU:
            if (StateFirstEntryFlag) {
                APP_UI_ClearScreen();
                APP_UI_PrintString((u8*)"1.Finger Mgmt");
                APP_UI_GotoPosition(LCD_LINE_SECOND, 0);
                APP_UI_PrintString((u8*)"2.Timer Settings");
                StateFirstEntryFlag = 0;
            }
            if (btnUp == DIO_PIN_LOW) {
                _delay_ms(300);
                PinIndex = 0; CurrentDigit = '0'; PinAttempts = 0; memset(PinBuffer, 0, 5);
                PinPurpose = 1;
                APP_FSM_SetState(STATE_ENTER_ADMIN_PIN);
            } else if (btnDown == DIO_PIN_LOW) {
                _delay_ms(300);
                APP_FSM_SetState(STATE_SETTINGS_MENU);
            } else if (btnBack == DIO_PIN_LOW) {
                _delay_ms(300);
                APP_FSM_SetState(STATE_DASHBOARD);
            }
            break;

        // =============================================================
        //                  FINGERPRINT MANAGEMENT
        // =============================================================

        case STATE_ADMIN_MENU:
            if (StateFirstEntryFlag) {
                APP_UI_ClearScreen();
                APP_UI_PrintString((u8*)"1.Add 2.Del");
                APP_UI_GotoPosition(LCD_LINE_SECOND, 0);
                APP_UI_PrintString((u8*)"3.Mod BK:Out");
                StateFirstEntryFlag = 0;
            }
            if (btnUp == DIO_PIN_LOW) {
                _delay_ms(300);
                IsNewEnrollment = 1;
                APP_FSM_SetState(STATE_ENROLL_FINGER);
            }
            else if (btnDown == DIO_PIN_LOW) { _delay_ms(300); APP_FSM_SetState(STATE_DELETE_USER); }
            else if (btnSelect == DIO_PIN_LOW) { _delay_ms(300); APP_FSM_SetState(STATE_MODIFY_SELECT); }
            else if (btnBack == DIO_PIN_LOW) { _delay_ms(300); APP_FSM_SetState(STATE_SYSTEM_MENU); }
            break;

        case STATE_ENROLL_FINGER:
            if (StateFirstEntryFlag) {
                APP_CTRL_IdleTimerPause();

                if (IsNewEnrollment == 1) {
                    if (APP_USRMGMT_FindFreeSlot(&EnrollTargetID) == 0) {
                        APP_UI_ClearScreen(); APP_UI_PrintString((u8*)"Memory Full"); _delay_ms(2000);
                        APP_CTRL_IdleTimerResume(); APP_FSM_SetState(STATE_ADMIN_MENU); return;
                    }
                }

                R307_voidEnrollStart(EnrollTargetID); EnrollScanNum = 0;
                APP_UI_ClearScreen(); APP_UI_PrintString((u8*)"Scan...");
                APP_UI_GotoPosition(LCD_LINE_SECOND, 0); APP_UI_PrintString((u8*)"Wait...");
                StateFirstEntryFlag = 0;
            }

            R307_StatusType enrollStatus = R307_EnrollFingerStep(&EnrollScanNum);
            if (EnrollScanNum == 1) { APP_UI_GotoPosition(LCD_LINE_SECOND, 0); APP_UI_PrintString((u8*)"Scan 1 OK"); }
            else if (EnrollScanNum == 2) { APP_UI_GotoPosition(LCD_LINE_SECOND, 0); APP_UI_PrintString((u8*)"Scan 2 OK"); }

            if (enrollStatus == R307_STATUS_OK) {
                APP_UI_ClearScreen(); APP_UI_PrintString((u8*)"Saved!"); _delay_ms(1000);
                CharIndex = 0; CurrentChar = 'A'; memset(NameBuffer, 0, 16);
                APP_FSM_SetState(STATE_ENTER_NAME);
            } else if (enrollStatus != R307_STATUS_BUSY) {
                APP_UI_ClearScreen(); APP_UI_PrintString((u8*)"Failed!"); _delay_ms(2000);
                APP_CTRL_IdleTimerResume(); APP_FSM_SetState(STATE_ADMIN_MENU);
            }

            if (btnBack == DIO_PIN_LOW) { _delay_ms(300); APP_CTRL_IdleTimerResume(); APP_FSM_SetState(STATE_ADMIN_MENU); }
            break;

        case STATE_ENTER_NAME:
            if (StateFirstEntryFlag) {
                APP_UI_DrawNameEntryScreen(CurrentChar);
                StateFirstEntryFlag = 0;
            }

            if (btnUp == DIO_PIN_LOW) {
                _delay_ms(200);
                if (CurrentChar == 'Z') CurrentChar = '<';
                else if (CurrentChar == '<') CurrentChar = 'A';
                else CurrentChar++;
                APP_UI_UpdateNameChar(CurrentChar);
            } else if (btnDown == DIO_PIN_LOW) {
                _delay_ms(200);
                if (CurrentChar == 'A') CurrentChar = '<';
                else if (CurrentChar == '<') CurrentChar = 'Z';
                else CurrentChar--;
                APP_UI_UpdateNameChar(CurrentChar);
            } else if (btnSelect == DIO_PIN_LOW) {
                _delay_ms(300);
                if (CurrentChar == '<') {
                    APP_USRMGMT_SaveUserName(EnrollTargetID, NameBuffer);
                    APP_UI_ClearScreen(); APP_UI_PrintString((u8*)"Saved!"); _delay_ms(1500);
                    APP_CTRL_IdleTimerResume(); APP_FSM_SetState(STATE_ADMIN_MENU);
                } else if (CharIndex < EEPROM_NAME_MAX_LEN) {
                    NameBuffer[CharIndex++] = CurrentChar;
                    APP_UI_UpdateNameBuffer(NameBuffer);
                }
            } else if (btnBack == DIO_PIN_LOW) {
                _delay_ms(300);
                if (CharIndex > 0) {
                    CharIndex--; NameBuffer[CharIndex] = '\0';
                    APP_UI_GotoPosition(LCD_LINE_ONE, 6); APP_UI_PrintString((u8*)"              ");
                    APP_UI_GotoPosition(LCD_LINE_ONE, 6); APP_UI_PrintString(NameBuffer);
                } else {
                    if (IsNewEnrollment == 1) {
                        APP_USRMGMT_CancelEnrollment(EnrollTargetID);
                        APP_UI_ClearScreen(); APP_UI_PrintString((u8*)"Cancelled");
                        APP_UI_GotoPosition(LCD_LINE_SECOND, 0); APP_UI_PrintString((u8*)"Finger Del"); _delay_ms(2000);
                    }
                    APP_CTRL_IdleTimerResume(); APP_FSM_SetState(STATE_ADMIN_MENU);
                }
            }
            break;

        case STATE_DELETE_USER:
            if (StateFirstEntryFlag) {
                DeleteViewID = 0;
                if (EEPROM_uddtManagerReadName(DeleteViewID, NameBuffer) != EEPROM_OK) {
                    if (APP_USRMGMT_FindNextOccupiedSlot(&DeleteViewID, 1) == 0) {
                        APP_UI_ClearScreen(); APP_UI_PrintString((u8*)"No Users"); _delay_ms(2000);
                        APP_FSM_SetState(STATE_ADMIN_MENU); return;
                    }
                }
                EEPROM_uddtManagerReadName(DeleteViewID, NameBuffer);
                APP_UI_ClearScreen(); APP_UI_PrintString((u8*)"Del: "); APP_UI_PrintString(NameBuffer);
                APP_UI_GotoPosition(LCD_LINE_SECOND, 0); APP_UI_PrintString((u8*)"SEL:Del BK:Out");
                StateFirstEntryFlag = 0;
            }

            if (btnUp == DIO_PIN_LOW) {
                _delay_ms(300);
                if (APP_USRMGMT_FindNextOccupiedSlot(&DeleteViewID, 1) == 1) {
                    EEPROM_uddtManagerReadName(DeleteViewID, NameBuffer);
                    APP_UI_GotoPosition(LCD_LINE_ONE, 5); APP_UI_PrintString((u8*)"           ");
                    APP_UI_GotoPosition(LCD_LINE_ONE, 5); APP_UI_PrintString(NameBuffer);
                }
            } else if (btnDown == DIO_PIN_LOW) {
                _delay_ms(300);
                if (APP_USRMGMT_FindNextOccupiedSlot(&DeleteViewID, -1) == 1) {
                    EEPROM_uddtManagerReadName(DeleteViewID, NameBuffer);
                    APP_UI_GotoPosition(LCD_LINE_ONE, 5); APP_UI_PrintString((u8*)"           ");
                    APP_UI_GotoPosition(LCD_LINE_ONE, 5); APP_UI_PrintString(NameBuffer);
                }
            } else if (btnSelect == DIO_PIN_LOW) {
                _delay_ms(300);
                APP_USRMGMT_DeleteUser(DeleteViewID);
                APP_UI_ClearScreen(); APP_UI_PrintString((u8*)"Deleted!"); _delay_ms(1500);
                APP_FSM_SetState(STATE_DELETE_USER);
            } else if (btnBack == DIO_PIN_LOW) {
                _delay_ms(300); APP_FSM_SetState(STATE_ADMIN_MENU);
            }
            break;

        case STATE_MODIFY_SELECT:
            if (StateFirstEntryFlag) {
                ModifyTargetID = 0;
                if (EEPROM_uddtManagerReadName(ModifyTargetID, NameBuffer) != EEPROM_OK) {
                    if (APP_USRMGMT_FindNextOccupiedSlot(&ModifyTargetID, 1) == 0) {
                        APP_UI_ClearScreen(); APP_UI_PrintString((u8*)"No Users"); _delay_ms(2000);
                        APP_FSM_SetState(STATE_ADMIN_MENU); return;
                    }
                }
                EEPROM_uddtManagerReadName(ModifyTargetID, NameBuffer);
                APP_UI_ClearScreen(); APP_UI_PrintString((u8*)"Mod: "); APP_UI_PrintString(NameBuffer);
                APP_UI_GotoPosition(LCD_LINE_SECOND, 0); APP_UI_PrintString((u8*)"SEL:Pick BK:Out");
                StateFirstEntryFlag = 0;
            }

            if (btnUp == DIO_PIN_LOW) {
                _delay_ms(300);
                if (APP_USRMGMT_FindNextOccupiedSlot(&ModifyTargetID, 1) == 1) {
                    EEPROM_uddtManagerReadName(ModifyTargetID, NameBuffer);
                    APP_UI_GotoPosition(LCD_LINE_ONE, 5); APP_UI_PrintString((u8*)"           ");
                    APP_UI_GotoPosition(LCD_LINE_ONE, 5); APP_UI_PrintString(NameBuffer);
                }
            } else if (btnDown == DIO_PIN_LOW) {
                _delay_ms(300);
                if (APP_USRMGMT_FindNextOccupiedSlot(&ModifyTargetID, -1) == 1) {
                    EEPROM_uddtManagerReadName(ModifyTargetID, NameBuffer);
                    APP_UI_GotoPosition(LCD_LINE_ONE, 5); APP_UI_PrintString((u8*)"           ");
                    APP_UI_GotoPosition(LCD_LINE_ONE, 5); APP_UI_PrintString(NameBuffer);
                }
            } else if (btnSelect == DIO_PIN_LOW) {
                _delay_ms(300);
                APP_FSM_SetState(STATE_MODIFY_CHOICE);
            } else if (btnBack == DIO_PIN_LOW) {
                _delay_ms(300); APP_FSM_SetState(STATE_ADMIN_MENU);
            }
            break;

        case STATE_MODIFY_CHOICE:
            if (StateFirstEntryFlag) {
                APP_UI_ClearScreen();
                APP_UI_PrintString((u8*)"1.Edit Name");
                APP_UI_GotoPosition(LCD_LINE_SECOND, 0);
                APP_UI_PrintString((u8*)"2.Edit Finger");
                StateFirstEntryFlag = 0;
            }

            if (btnUp == DIO_PIN_LOW) {
                _delay_ms(300);
                EnrollTargetID = ModifyTargetID;
                IsNewEnrollment = 0;
                CharIndex = 0; CurrentChar = 'A'; memset(NameBuffer, 0, 16);
                APP_CTRL_IdleTimerPause();
                APP_FSM_SetState(STATE_ENTER_NAME);
            } else if (btnDown == DIO_PIN_LOW) {
                _delay_ms(300);
                EnrollTargetID = ModifyTargetID;
                IsNewEnrollment = 0;
                APP_FSM_SetState(STATE_ENROLL_FINGER);
            } else if (btnBack == DIO_PIN_LOW) {
                _delay_ms(300); APP_FSM_SetState(STATE_MODIFY_SELECT);
            }
            break;

        // =============================================================
        //                  SYSTEM SETTINGS
        // =============================================================

        case STATE_SETTINGS_MENU:
            if (StateFirstEntryFlag) {
                APP_UI_ClearScreen();
                APP_UI_PrintString((u8*)"1.Idle:");
                APP_UI_PrintNumber((u32)IdleTimeoutSetting);
                APP_UI_PrintString((u8*)"s");
                APP_UI_GotoPosition(LCD_LINE_SECOND, 0);
                APP_UI_PrintString((u8*)"2.Alarm:");
                APP_UI_PrintNumber((u32)AlarmLockoutSetting);
                APP_UI_PrintString((u8*)"s");
                StateFirstEntryFlag = 0;
            }

            if (btnUp == DIO_PIN_LOW) {
                _delay_ms(300);
                if (IdleTimeoutSetting == 15) IdleTimeoutSetting = 30;
                else if (IdleTimeoutSetting == 30) IdleTimeoutSetting = 60;
                else if (IdleTimeoutSetting == 60) IdleTimeoutSetting = 120;
                else IdleTimeoutSetting = 15;

                EEPROM_uddtWriteByte(EEPROM_ADDR_IDLE_TIMEOUT, IdleTimeoutSetting);
                StateFirstEntryFlag = 1;
            }
            else if (btnDown == DIO_PIN_LOW) {
                _delay_ms(300);
                if (AlarmLockoutSetting == 0) AlarmLockoutSetting = 30;
                else if (AlarmLockoutSetting == 30) AlarmLockoutSetting = 60;
                else if (AlarmLockoutSetting == 60) AlarmLockoutSetting = 120;
                else AlarmLockoutSetting = 0;

                EEPROM_uddtWriteByte(EEPROM_ADDR_ALARM_LOCKOUT, AlarmLockoutSetting);
                StateFirstEntryFlag = 1;
            }
            else if (btnBack == DIO_PIN_LOW || btnSelect == DIO_PIN_LOW) {
                _delay_ms(300);
                APP_FSM_SetState(STATE_SYSTEM_MENU);
            }
            break;

        default:
            APP_FSM_SetState(STATE_IDLE);
            break;
    }
}
