/**
 * @file    key.h
 * @brief   Keypad Driver with Rising-Edge Debouncing
 * @version 1.0.0
 * @date    2026-05-24
 * @author  Seyed Reza Rasaei
 *
 * @details 6-key navigation interface for menu control:
 *          - UP, DOWN, LEFT, RIGHT, SELECT, START/STOP
 *          - Debouncing with rising-edge detection
 *          - No repeated events while key is held (suitable for menus)
 *
 * @note    Keys are active-low (GPIO_PIN_RESET when pressed)
 * @see     https://github.com/your-repo/cascaded-boost-stm32
 */

#ifndef __KEY_H
#define __KEY_H

#ifdef __cplusplus
extern "C" {
#endif

#include "main.h"

/* ============================================================================
 * Key Codes
 * ============================================================================*/
typedef enum {
    KEY_NONE = 0,      /* No key pressed */
    KEY_UP,            /* UP button */
    KEY_DOWN,          /* DOWN button */
    KEY_LEFT,          /* LEFT button */
    KEY_RIGHT,         /* RIGHT button */
    KEY_SELECT,        /* SELECT/ENTER button */
    KEY_START_STOP     /* START/STOP toggle button */
} Key_Code_t;

/* ============================================================================
 * Function Prototypes
 * ============================================================================*/

/**
 * @brief Initialize the keypad driver
 * @details Resets internal debouncing state
 */
void Key_Init(void);

/**
 * @brief Get key press event (non-blocking)
 * @return Key_Code_t value:
 *         - KEY_NONE if no key is pressed or debounce active
 *         - Key code on first press after debounce
 * @note   Does NOT generate repeated events while key is held
 */
Key_Code_t Key_GetEvent(void);

#ifdef __cplusplus
}
#endif

#endif /* __KEY_H */