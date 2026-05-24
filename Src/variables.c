/**
 * @file    variables.c
 * @brief   Global Display Variables Implementation
 * @version 1.0.0
 * @date    2026-05-24
 * @author  Seyed Reza Rasaei
 *
 * @details Implements:
 *          - EMA filtering for flicker-free display
 *          - Race-condition safe snapshot reading
 *          - Default initial values
 *
 * @note    Update_Parameters() must be called from main loop, not from ISR
 */

#include "variables.h"
#include "power_control.h"

/* ============================================================================
 * Constants
 * ============================================================================*/

/**
 * @brief EMA filter coefficient for display smoothing
 * @details Alpha = 0.3 gives moderate smoothing.
 *          Smaller alpha = slower/smoother, larger alpha = faster/rawer.
 *          With 200ms refresh rate, tau ≈ 460ms.
 */
#define DISPLAY_ALPHA   0.3f

/* ============================================================================
 * Global Variable Definitions
 * ============================================================================*/

/* System state - initially stopped */
uint8_t system_running = 0U;

/* Voltage variables (initial values) */
float v_ref  = 20.0f;     /* Default reference voltage (V) */
float v_in   = 0.0f;
float v_out  = 0.0f;
float v_mid  = 0.0f;

/* Current variables */
float i_in   = 0.0f;
float i_out  = 0.0f;

/* Duty cycle variables */
float duty1  = 0.0f;
float duty2  = 0.0f;

/**
 * @brief Switching frequency
 * @details Calculation: Fsw = Fclk / (PSC+1) / (ARR+1)
 *          170 MHz / 170 / 334 ≈ 2994 Hz (~3 kHz)
 * @note To achieve 30 kHz, set ARR = 32 (170MHz/170/33 ≈ 30.3kHz)
 *       Current hardware uses PSC=169, ARR=333 for stable operation.
 */
uint32_t fsw1 = 2994UL;    /* TIM16: ~3 kHz */
uint32_t fsw2 = 2994UL;    /* TIM2:  ~3 kHz */

/* Menu state */
ScreenID_t currentScreen = SCREEN_SPLASH;
uint8_t    menuIndex      = 0U;

/* ============================================================================
 * Static Helper Functions
 * ============================================================================*/

/**
 * @brief Exponential Moving Average (EMA) filter
 * @param prev   Previous filtered value
 * @param new_val New raw value
 * @return Filtered value
 */
static inline float ema(float prev, float new_val)
{
    return (DISPLAY_ALPHA * new_val) + ((1.0f - DISPLAY_ALPHA) * prev);
}

/* ============================================================================
 * Public Functions
 * ============================================================================*/

/**
 * @brief Update display parameters from sensor snapshot
 *
 * @details Workflow:
 *          1. If system is stopped, call power_read_sensors_safe() to update
 *             snapshot with safe reading (no ISR interference)
 *          2. Read snapshot via power_get_snapshot() (race-condition free)
 *          3. If new data is available, apply EMA filtering to all values
 *          4. Update global display variables
 *
 * @note Must be called ONLY from main loop, NOT from ISR
 */
void Update_Parameters(void)
{
    /* If system is stopped, safely read sensors without ISR interference */
    if (!system_running) {
        power_read_sensors_safe();
    }

    float s_vin, s_vint, s_iint, s_vout, s_iout, s_vref;
    float s_duty1, s_duty2;

    /* Read snapshot - this is race-condition safe */
    uint8_t fresh = power_get_snapshot(&s_vin,  &s_vint, &s_iint,
                                        &s_vout, &s_iout, &s_vref,
                                        &s_duty1, &s_duty2);

    if (!fresh) {
        /* No new data - keep existing display values */
        return;
    }

    /* Apply EMA filtering for smooth display (flicker reduction) */
    v_ref  = ema(v_ref,  s_vref);
    v_in   = ema(v_in,   s_vin);
    v_mid  = ema(v_mid,  s_vint);
    i_in   = ema(i_in,   s_iint);
    v_out  = ema(v_out,  s_vout);
    i_out  = ema(i_out,  s_iout);
    duty1  = ema(duty1,  s_duty1);
    duty2  = ema(duty2,  s_duty2);

    /* fsw1/fsw2 are constants - no update needed */
}