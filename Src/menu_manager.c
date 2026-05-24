/**
 * @file    menu_manager.c
 * @brief   Menu Manager Implementation
 * @version 1.0.0
 * @date    2026-05-24
 * @author  Seyed Reza Rasaei
 *
 * @details Implements:
 *          - Screen navigation with 5 main menu items
 *          - System start/stop with soft-start sequence
 *          - Vref adjustment submenu
 *          - No flickering, partial screen refresh only
 */

#include "menu_manager.h"
#include "screens.h"
#include "variables.h"
#include "ili9488.h"
#include "tim.h"
#include "power_control.h"
#include "nn_controller.h"
#include "set_value.h"

/* ============================================================================
 * External References
 * ============================================================================*/
extern TIM_HandleTypeDef htim6;

/* ============================================================================
 * Constants
 * ============================================================================*/
#define MENU_ITEM_COUNT     5U          /* Number of items in main menu */
#define MAX_MENU_INDEX      4U          /* Last index (MENU_ITEM_COUNT - 1) */
#define VREF_MIN            5.0f        /* Minimum reference voltage (V) */
#define VREF_MAX            180.0f      /* Maximum reference voltage (V) */
#define VREF_STEP           1.0f        /* Adjustment step (V) */

/* ============================================================================
 * Static Functions
 * ============================================================================*/

/**
 * @brief Navigate to a new screen
 * @param new_screen Target screen ID
 * @details Invalidates the target screen and calls its draw function
 */
static void navigate_to(ScreenID_t new_screen)
{
    currentScreen = new_screen;
    Screen_Invalidate(new_screen);
    screens[new_screen]();
}

/**
 * @brief Start the power converter system
 * @details Performs:
 *          1. Reset neural network controller
 *          2. Start soft-start sequence
 *          3. Enable TIM6 interrupt (control loop)
 *          4. Set system_running flag
 */
static void do_start(void)
{
    /* Reset AI controller before starting */
    nn_controller_reset();
    
    /* Soft-start: from DUTY_MIN to SS_END_DUTY over 1 second */
    soft_start();
    
    /* Start control loop timer (1kHz) */
    HAL_TIM_Base_Start_IT(&htim6);
    
    /* Set system state */
    system_running = 1U;
}

/**
 * @brief Stop the power converter system
 * @details Performs:
 *          1. Stop TIM6 interrupt (control loop)
 *          2. Set PWM duty cycles to minimum
 *          3. Clear AI duty cycle values
 *          4. Reset system_running flag
 *          5. Reset neural network controller
 */
static void do_stop(void)
{
    /* Stop control loop timer */
    HAL_TIM_Base_Stop_IT(&htim6);
    
    /* Set PWM to minimum duty cycle */
    set_pwm1_duty(DUTY_MIN);
    set_pwm2_duty(DUTY_MIN);
    
    /* Clear AI output values */
    ai_duty1 = DUTY_MIN;
    ai_duty2 = DUTY_MIN;
    
    /* Update system state */
    system_running = 0U;
    
    /* Reset neural network for next start */
    nn_controller_reset();
}

/* ============================================================================
 * Public Functions
 * ============================================================================*/

/**
 * @brief Initialize menu system
 * @details Shows splash screen for 2 seconds, then navigates to main menu
 */
void Menu_Init(void)
{
    /* Set display rotation to landscape (480x320) */
    setRotation(2);

    /* Show splash screen */
    currentScreen = SCREEN_SPLASH;
    screens[SCREEN_SPLASH]();
    HAL_Delay(2000U);

    /* Initialize menu state */
    menuIndex      = 0U;
    system_running = 0U;

    /* Navigate to main menu */
    navigate_to(SCREEN_MAIN_MENU);
}

/**
 * @brief Process key input for menu navigation
 * @param key Key code from Key_GetEvent()
 */
void Menu_ProcessInput(Key_Code_t key)
{
    switch (currentScreen)
    {
        /* ================================================================== */
        case SCREEN_MAIN_MENU:
        /* ================================================================== */

            /* Navigate UP in menu */
            if (key == KEY_UP) {
                menuIndex = (menuIndex > 0U) ? (menuIndex - 1U) : MAX_MENU_INDEX;
                screens[SCREEN_MAIN_MENU]();
                return;
            }

            /* Navigate DOWN in menu */
            if (key == KEY_DOWN) {
                menuIndex = (menuIndex < MAX_MENU_INDEX) ? (menuIndex + 1U) : 0U;
                screens[SCREEN_MAIN_MENU]();
                return;
            }

            /* SELECT or RIGHT: Enter selected submenu */
            if (key == KEY_SELECT || key == KEY_RIGHT) {
                const ScreenID_t dest_map[MENU_ITEM_COUNT] = {
                    SCREEN_VOLTAGES,
                    SCREEN_CURRENTS,
                    SCREEN_DUTY_CYCLES,
                    SCREEN_FREQUENCY,
                    SCREEN_SET_VREF
                };
                navigate_to(dest_map[menuIndex]);
                return;
            }

            /* START/STOP: Toggle system operation */
            if (key == KEY_START_STOP) {
                if (system_running) {
                    do_stop();
                } else {
                    do_start();
                }
                screens[SCREEN_MAIN_MENU]();
                return;
            }
            break;

        /* ================================================================== */
        case SCREEN_VOLTAGES:
        case SCREEN_CURRENTS:
        case SCREEN_DUTY_CYCLES:
        case SCREEN_FREQUENCY:
        /* ================================================================== */

            /* LEFT: Return to main menu */
            if (key == KEY_LEFT) {
                navigate_to(SCREEN_MAIN_MENU);
                return;
            }

            /* START/STOP: Toggle system operation */
            if (key == KEY_START_STOP) {
                if (system_running) {
                    do_stop();
                } else {
                    do_start();
                }
                /* Refresh current screen after state change */
                screens[currentScreen]();
                return;
            }

            /* SELECT or RIGHT: Refresh current screen */
            if (key == KEY_SELECT || key == KEY_RIGHT) {
                screens[currentScreen]();
                return;
            }
            break;

        /* ================================================================== */
        case SCREEN_SET_VREF:
        /* ================================================================== */

            /* LEFT: Exit Vref adjustment menu */
            if (key == KEY_LEFT) {
                set_value_init();
                navigate_to(SCREEN_MAIN_MENU);
                return;
            }

            /* First entry: Initialize Vref adjustment */
            if (!set_value_is_active()) {
                set_value_start("Vref", &Vref, VREF_MIN, VREF_MAX, VREF_STEP);
                Screen_Invalidate(SCREEN_SET_VREF);
                screens[SCREEN_SET_VREF]();
                return;
            }

            /* Set_value is active: Process adjustment keys */
            if (key != KEY_NONE) {
                set_value_process(key);
            }

            /* Update displayed value */
            set_value_draw();
            return;

        /* ================================================================== */
        default:
            /* Unknown screen: Return to main menu */
            navigate_to(SCREEN_MAIN_MENU);
            break;
    }
}

/**
 * @brief Periodic menu update (reserved for future use)
 * @note   Currently empty, kept for API compatibility
 */
void Menu_Update(void)
{
    /* Reserved for future features (e.g., auto-refresh timers) */
}