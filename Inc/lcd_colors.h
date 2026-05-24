/**
 * @file    lcd_colors.h
 * @brief   Standard 16-bit RGB565 Color Definitions for TFT Display
 * @version 1.0.0
 * @date    2026-05-24
 * @author  Seyed Reza Rasaei
 *
 * @details Provides a comprehensive set of color constants in RGB565 format
 *          (5 bits red, 6 bits green, 5 bits blue) for use with ILI9488
 *          and compatible TFT displays.
 *
 * @note    RGB565 format: RRRRRGGG GGGBBBBB (16 bits total)
 * @see     https://github.com/your-repo/cascaded-boost-stm32
 */

#ifndef LCD_COLORS_H
#define LCD_COLORS_H

#ifdef __cplusplus
extern "C" {
#endif

/* ============================================================================
 * Standard 16-bit RGB565 Colors
 * ============================================================================*/

/* Basic Colors */
#define COLOR_BLACK     0x0000U    /*   0,   0,   0 */
#define COLOR_WHITE     0xFFFFU    /* 255, 255, 255 */
#define COLOR_RED       0xF800U    /* 255,   0,   0 */
#define COLOR_GREEN     0x07E0U    /*   0, 255,   0 */
#define COLOR_BLUE      0x001FU    /*   0,   0, 255 */
#define COLOR_CYAN      0x07FFU    /*   0, 255, 255 */
#define COLOR_MAGENTA   0xF81FU    /* 255,   0, 255 */
#define COLOR_YELLOW    0xFFE0U    /* 255, 255,   0 */

/* Extended Colors */
#define COLOR_ORANGE    0xFC00U    /* 255, 128,   0 */
#define COLOR_PINK      0xFE19U    /* 255, 192, 203 */
#define COLOR_GRAY      0x8410U    /* 128, 128, 128 (middle gray) */
#define COLOR_DARK_GRAY 0x4208U    /*  64,  64,  64 */
#define COLOR_BROWN     0xA145U    /* 165,  42,  42 */
#define COLOR_NAVY      0x000FU    /*   0,   0, 128 */
#define COLOR_OLIVE     0x7BE0U    /* 128, 128,   0 */
#define COLOR_PURPLE    0x780FU    /* 128,   0, 128 */
#define COLOR_GOLD      0xFE00U    /* 255, 215,   0 */
#define COLOR_SILVER    0xC618U    /* 192, 192, 192 */

/* ============================================================================
 * UI Semantic Colors
 * These aliases improve code readability for UI components
 * ============================================================================*/
#define COLOR_BACKGROUND_DEFAULT   COLOR_BLACK
#define COLOR_TEXT_DEFAULT         COLOR_WHITE
#define COLOR_HIGHLIGHT            COLOR_RED
#define COLOR_MENU_SELECTED        COLOR_YELLOW

/* ============================================================================
 * Legacy Compatibility Aliases
 * Used by ili9488.h and screens.c
 * ============================================================================*/
#define ILI9488_BLACK       COLOR_BLACK
#define ILI9488_WHITE       COLOR_WHITE
#define ILI9488_RED         COLOR_RED
#define ILI9488_GREEN       COLOR_GREEN
#define ILI9488_BLUE        COLOR_BLUE
#define ILI9488_CYAN        COLOR_CYAN
#define ILI9488_MAGENTA     COLOR_MAGENTA
#define ILI9488_YELLOW      COLOR_YELLOW
#define ILI9488_ORANGE      COLOR_ORANGE
#define ILI9488_PINK        COLOR_PINK
#define ILI9488_GRAY        COLOR_GRAY
#define ILI9488_DARKGREY    COLOR_DARK_GRAY
#define ILI9488_NAVY        COLOR_NAVY
#define ILI9488_OLIVE       COLOR_OLIVE
#define ILI9488_PURPLE      COLOR_PURPLE
#define ILI9488_GREENYELLOW 0xAFE5U   /* 173, 255,  47 */
#define ILI9488_DARKGREEN   0x03E0U   /*   0, 128,   0 */
#define ILI9488_DARKCYAN    0x03EFU   /*   0, 128, 128 */
#define ILI9488_MAROON      0x7800U   /* 128,   0,   0 */
#define ILI9488_LIGHTGREY   0xC618U   /* 192, 192, 192 */

#ifdef __cplusplus
}
#endif

#endif /* LCD_COLORS_H */