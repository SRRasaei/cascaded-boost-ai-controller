/**
 * @file    menu_manager.h
 * @brief   Menu Manager for LCD Navigation
 * @version 1.0.0
 * @date    2026-05-24
 * @author  Seyed Reza Rasaei
 *
 * @details Handles menu navigation, screen transitions, and system start/stop
 *          logic for the cascaded boost converter user interface.
 *
 * @note    Works with 6-key navigation (UP, DOWN, LEFT, RIGHT, SELECT, START/STOP)
 * @see     https://github.com/your-repo/cascaded-boost-stm32
 */

#ifndef MENU_MANAGER_H
#define MENU_MANAGER_H

#include "key.h"

#ifdef __cplusplus
extern "C" {
#endif

/* ============================================================================
 * Function Prototypes
 * ============================================================================*/

/**
 * @brief Initialize the menu system
 * @details Shows splash screen, then navigates to main menu
 */
void Menu_Init(void);

/**
 * @brief Process key input and update menu state
 * @param key Key code from Key_GetEvent()
 * @note   Non-blocking, called from main loop
 */
void Menu_ProcessInput(Key_Code_t key);

/**
 * @brief Periodic menu update (reserved for future use)
 * @note   Currently empty, kept for API compatibility
 */
void Menu_Update(void);

#ifdef __cplusplus
}
#endif

#endif /* MENU_MANAGER_H */