/**
 * @file    set_value.h
 * @brief   Numeric Value Adjustment Module with Keypad Navigation
 * @version 1.0.0
 * @date    2026-05-24
 * @author  Seyed Reza Rasaei
 * @details Provides a generic interface for adjusting numeric parameters
 *          using directional keys (UP/DOWN to change, SELECT to save).
 *          Features include:
 *          - Configurable min/max limits
 *          - Configurable step size
 *          - Visual progress bar
 *          - Real-time value display
 *
 * @note    The adjusted value is only written to target variable on SELECT
 * @see     https://github.com/your-repo/cascaded-boost-stm32
 */

#ifndef SET_VALUE_H
#define SET_VALUE_H

#include <stdint.h>
#include "key.h"

#ifdef __cplusplus
extern "C" {
#endif

/* ============================================================================
 * SetValueState Structure
 * Holds the current state of the value adjustment session
 * ============================================================================*/
typedef struct {
    uint8_t     active;          /* 1 = editing in progress, 0 = inactive */
    const char *label;           /* Parameter name (e.g., "Vref") */
    float      *target_var;      /* Pointer to variable to modify */
    float       min;             /* Minimum allowed value */
    float       max;             /* Maximum allowed value */
    float       step;            /* Step size per key press */
    float       current_value;   /* Current temporary value (before confirm) */
} SetValueState;

/* ============================================================================
 * Public Functions
 * ============================================================================*/

/**
 * @brief Initialize the set_value module
 * @details Resets internal state. Call once at system startup.
 */
void set_value_init(void);

/**
 * @brief Start a value adjustment session
 * @param label       Parameter name (must persist in memory)
 * @param target_var  Pointer to variable to modify
 * @param min_val     Minimum allowed value
 * @param max_val     Maximum allowed value
 * @param step_size   Step size per key press
 */
void set_value_start(const char *label, float *target_var,
                     float min_val, float max_val, float step_size);

/**
 * @brief Process key input during adjustment session
 * @param key Key code from Key_GetEvent()
 * @details Handles:
 *          - KEY_UP:   Increase value (with clamping)
 *          - KEY_DOWN: Decrease value (with clamping)
 *          - KEY_SELECT: Save value and exit session
 */
void set_value_process(Key_Code_t key);

/**
 * @brief Draw the current value and progress bar on screen
 * @details Displays:
 *          - Parameter label and current value
 *          - Visual progress bar relative to min/max range
 */
void set_value_draw(void);

/**
 * @brief Check if a value adjustment session is active
 * @return 1 if active, 0 if inactive
 */
uint8_t set_value_is_active(void);

#ifdef __cplusplus
}
#endif

#endif /* SET_VALUE_H */