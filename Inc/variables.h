/**
 * @file    variables.h
 * @brief   Global Display Variables for UI
 * @version 1.0.0
 * @date    2026-05-24
 * @author  Seyed Reza Rasaei
 *
 * @details Defines all global variables used for UI display:
 *          - Voltage, current, and duty cycle values
 *          - System state flags
 *          - Menu navigation state
 *
 * @note    These variables are updated by Update_Parameters() using EMA filtering
 * @see     https://github.com/your-repo/cascaded-boost-stm32
 */

#ifndef VARIABLES_H
#define VARIABLES_H

#include <stdint.h>
#include "screens.h"

#ifdef __cplusplus
extern "C" {
#endif

/* ============================================================================
 * Voltage Variables (Unit: Volts, filtered for display)
 * ============================================================================*/
extern float v_ref;     /* Reference voltage (V) */
extern float v_in;      /* Input voltage (V) */
extern float v_out;     /* Output voltage (V) */
extern float v_mid;     /* Intermediate voltage (V) */

/* ============================================================================
 * Current Variables (Unit: Amperes, filtered for display)
 * ============================================================================*/
extern float i_in;      /* Input current (A) - stage 1 output current */
extern float i_out;     /* Output current (A) - stage 2 output current */

/* ============================================================================
 * Duty Cycle Variables (Range: 0.0 to 1.0, filtered for display)
 * ============================================================================*/
extern float duty1;     /* Stage 1 duty cycle */
extern float duty2;     /* Stage 2 duty cycle */

/* ============================================================================
 * Switching Frequency Variables (Unit: Hertz)
 * @note Fixed values based on timer configuration
 * ============================================================================*/
extern uint32_t fsw1;   /* Stage 1 switching frequency (TIM16) */
extern uint32_t fsw2;   /* Stage 2 switching frequency (TIM2) */

/* ============================================================================
 * System State Variables
 * ============================================================================*/
extern ScreenID_t currentScreen;   /* Currently active screen */
extern uint8_t    system_running;  /* 1 = converter active, 0 = stopped */
extern uint8_t    menuIndex;       /* Current selection in main menu (0-4) */

/* ============================================================================
 * Public Functions
 * ============================================================================*/

/**
 * @brief Update display parameters from sensor snapshot
 * @details Called from main loop (not ISR). Performs:
 *          - Reads sensor snapshot via power_get_snapshot()
 *          - Applies EMA filtering for smooth display
 *          - Updates all global display variables
 *
 * @note Race-condition free: uses power_get_snapshot() for thread safety
 */
void Update_Parameters(void);

#ifdef __cplusplus
}
#endif

#endif /* VARIABLES_H */