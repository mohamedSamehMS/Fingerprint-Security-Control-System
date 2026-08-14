#ifndef APP_CONTROL_APP_CONTROL_CONFIG_H_
#define APP_CONTROL_APP_CONTROL_CONFIG_H_

/* ==================== Buzzer Behavior ==================== */
#define APP_CTRL_BEEP_SHORT_MS          50
#define APP_CTRL_BEEP_LONG_MS           600

/* ==================== Button Debounce ==================== */
#define APP_CTRL_DEBOUNCE_MS            300

/* ==================== Status LED Behavior ==================== */
#define APP_CTRL_LED_BLINK_INTERVAL_MS  250

/* ==================== Idle Timeout System ==================== */
/* Default total seconds of inactivity before the system auto-logs out. */
#define IDLE_TIMEOUT_MAX                30

/* FIX: Renamed to make it explicitly a "lead time" (seconds before timeout). */
#define IDLE_TIMEOUT_WARNING_LEAD_S     5

#endif /* APP_CONTROL_APP_CONTROL_CONFIG_H_ */
