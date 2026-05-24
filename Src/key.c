/**
 * @file    key.c
 * @brief   Keypad Driver with Rising-Edge Debouncing - Implementation
 * @version 1.0.0
 * @date    2026-05-24
 * @author  Seyed Reza Rasaei
 *
 * @details Debouncing logic:
 *          - First key press -> immediate event after debounce
 *          - Hold key -> no repeated events (menu navigation friendly)
 *          - Release and press again -> new event after DEBOUNCE_MS
 *
 * @note    Uses HAL_GetTick() for non-blocking debounce timing
 */

#include "key.h"
#include "stm32g4xx_hal.h"

/* ============================================================================
 * Constants
 * ============================================================================*/

/**
 * @brief Debounce time in milliseconds
 * @details Prevents multiple events from a single press
 */
#define DEBOUNCE_MS   150U

/* ============================================================================
 * Static Variables
 * ============================================================================*/

/**
 * @brief Timestamp of the last reported key press (milliseconds)
 */
static uint32_t last_key_time = 0U;

/**
 * @brief Last key that was reported to the user
 * @details Used to prevent repeated events while key is held
 */
static Key_Code_t last_key_held = KEY_NONE;

/* ============================================================================
 * Public Functions
 * ============================================================================*/

/**
 * @brief Initialize the keypad driver
 * @details Resets internal state variables
 */
void Key_Init(void)
{
    last_key_time = 0U;
    last_key_held = KEY_NONE;
}

/**
 * @brief Get key press event with rising-edge debouncing
 * @return Key code or KEY_NONE if no event
 */
Key_Code_t Key_GetEvent(void)
{
    uint32_t now = HAL_GetTick();

    /* Read current state of all keys (active-low) */
    Key_Code_t k = KEY_NONE;

    if (HAL_GPIO_ReadPin(KEY_UP_GPIO_Port, KEY_UP_Pin) == GPIO_PIN_RESET) {
        k = KEY_UP;
    }
    else if (HAL_GPIO_ReadPin(KEY_DOWN_GPIO_Port, KEY_DOWN_Pin) == GPIO_PIN_RESET) {
        k = KEY_DOWN;
    }
    else if (HAL_GPIO_ReadPin(KEY_LEFT_GPIO_Port, KEY_LEFT_Pin) == GPIO_PIN_RESET) {
        k = KEY_LEFT;
    }
    else if (HAL_GPIO_ReadPin(KEY_RIGHT_GPIO_Port, KEY_RIGHT_Pin) == GPIO_PIN_RESET) {
        k = KEY_RIGHT;
    }
    else if (HAL_GPIO_ReadPin(KEY_SELECT_GPIO_Port, KEY_SELECT_Pin) == GPIO_PIN_RESET) {
        k = KEY_SELECT;
    }
    else if (HAL_GPIO_ReadPin(KEY_START_STOP_GPIO_Port, KEY_START_STOP_Pin) == GPIO_PIN_RESET) {
        k = KEY_START_STOP;
    }

    /* No key is currently pressed */
    if (k == KEY_NONE) {
        last_key_held = KEY_NONE;   /* Released - ready for next press */
        return KEY_NONE;
    }

    /* Same key already reported (still being held) - no repeat event */
    if (k == last_key_held) {
        return KEY_NONE;
    }

    /* New key press - check debounce timer */
    if ((now - last_key_time) < DEBOUNCE_MS) {
        return KEY_NONE;
    }

    /* Valid key press event */
    last_key_time = now;
    last_key_held = k;
    return k;
}