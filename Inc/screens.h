/**
 * @file    screens.h
 * @brief   UI Screens Manager for TFT Display
 * @version 1.0.0
 * @date    2026-05-24
 * @author  Seyed Reza Rasaei
 *
 * @details Manages all user interface screens including:
 *          - Splash screen (boot logo)
 *          - Main menu with 5 options
 *          - Voltage monitoring screen
 *          - Current/power/efficiency screen
 *          - Duty cycle display screen
 *          - Frequency configuration screen
 *          - Vref adjustment screen
 *
 * @note    Uses partial refresh to minimize flickering
 * @see     https://github.com/your-repo/cascaded-boost-stm32
 */

#ifndef SCREENS_H
#define SCREENS_H

#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

/* ============================================================================
 * Screen Identifiers
 * @note Order must match screens[] array in screens.c
 * ============================================================================*/
typedef enum {
    SCREEN_SPLASH       = 0,   /* Boot logo screen */
    SCREEN_MAIN_MENU    = 1,   /* Main navigation menu */
    SCREEN_VOLTAGES     = 2,   /* Voltage display (Vin, Vint, Vout, Vref) */
    SCREEN_CURRENTS     = 3,   /* Current, power, and efficiency display */
    SCREEN_DUTY_CYCLES  = 4,   /* Duty cycles and PWM info */
    SCREEN_FREQUENCY    = 5,   /* System clock and PWM frequency info */
    SCREEN_SET_VREF     = 6,   /* Vref adjustment submenu */
    SCREEN_COUNT        = 7    /* Total number of screens (must be last) */
} ScreenID_t;

/**
 * @brief Screen function pointer type
 */
typedef void (*ScreenFunc)(void);

/* ============================================================================
 * Screen Function Prototypes
 * ============================================================================*/
void Screen_Splash(void);
void Screen_MainMenu(void);
void Screen_Voltages(void);
void Screen_Currents(void);
void Screen_DutyCycles(void);
void Screen_Frequency(void);
void Screen_SetVref(void);

/**
 * @brief Invalidate and redraw screen background
 * @param screen Screen ID to invalidate
 * @details Call before navigating to a new screen to clear previous content.
 *          This function clears the entire display and redraws static elements
 *          (status bar, labels, borders) for the target screen.
 *
 * Usage:
 * @code
 *   currentScreen = SCREEN_VOLTAGES;
 *   Screen_Invalidate(currentScreen);   // Clear and draw static elements
 *   screens[currentScreen]();           // Draw dynamic values
 * @endcode
 */
void Screen_Invalidate(ScreenID_t screen);

/**
 * @brief Draw a string with background color
 * @param x        X coordinate (pixels)
 * @param y        Y coordinate (pixels)
 * @param str      String to draw
 * @param color    Text color (RGB565)
 * @param bg_color Background color (RGB565)
 * @param size     Font size multiplier (1=small, 2=medium, 3=large)
 * @note Wrapper around drawString() from ili9488.h
 */
void drawStringBG(int16_t x, int16_t y,
                  const char *str,
                  uint16_t color, uint16_t bg_color,
                  uint8_t size);

/**
 * @brief Array of screen function pointers
 * @note Defined in screens.c, order matches ScreenID_t enum
 */
extern ScreenFunc screens[SCREEN_COUNT];

#ifdef __cplusplus
}
#endif

#endif /* SCREENS_H */