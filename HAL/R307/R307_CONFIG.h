/*
 * R307_CONFIG.h
 * Configuration layer for the R307 Fingerprint Sensor
 */
#ifndef HAL_R307_R307_CONFIG_H_
#define HAL_R307_R307_CONFIG_H_

/* Default Device Address (0xFFFFFFFF) */
#define R307_SENSOR_ADDRESS        0xFFFFFFFFUL

/* Enrollment timing, expressed in FSM loop iterations (NOT milliseconds).
 * R307_EnrollFingerStep() is meant to be called once per main-loop tick,
 * so these counts scale with how fast your loop runs. Tune them empirically,
 * or better: once the Timer0 tick driver exists, swap the internal counter
 * in R307_PROG.c for real elapsed-ms tracking instead of a call counter. */
#define R307_ENROLL_SCAN_TIMEOUT_TICKS      2000  /* max loop iterations to wait for a finger */
#define R307_ENROLL_INTERSCAN_DELAY_TICKS   400   /* loop iterations to pause between scan 1 and 2 */

#endif /* HAL_R307_R307_CONFIG_H_ */
