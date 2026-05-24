/**
 * @file    set_value.c
 * @brief   Numeric Value Adjustment Module Implementation
 * @version 1.0.0
 * @date    2026-05-24
 * @author  Seyed Reza Rasaei
 *
 * @details Implements a generic numeric value editor with:
 *          - Increment/decrement with bounds checking
 *          - Visual feedback via progress bar
 *          - SELECT to save, UP/DOWN to adjust
 *          - No persistent storage (caller manages the target variable)
 */

#include "set_value.h"
#include "ili9488.h"
#include <stdio.h>
#include <string.h>

/* ============================================================================
 * Layout Constants (aligned with Screen_SetVref in screens.c)
 * ============================================================================*/
#define CONTENT_Y           32U         /* Content start Y (from screens.c) */
#define VALUE_DRAW_Y        164U        /* Y position for value text */
#define VALUE_AREA_X        14U         /* X position for value area */
#define VALUE_AREA_WIDTH    290U        /* Width for value area */
#define VALUE_AREA_HEIGHT   36U         /* Height for value area */
#define BAR_Y               210U        /* Y position for progress bar */
#define BAR_X               14U         /* X position for progress bar */
#define BAR_WIDTH           290U        /* Width for progress bar */
#define BAR_HEIGHT          14U         /* Height for progress bar */
#define PROGRESS_BAR_BG     0x2104U     /* Dark gray for background */
#define VALUE_TEXT_COLOR    ILI9488_YELLOW

/* ============================================================================
 * Internal State
 * ============================================================================*/
static SetValueState set_state = {0};

/* ============================================================================
 * Public Functions
 * ============================================================================*/

/**
 * @brief Initialize the set_value module
 */
void set_value_init(void)
{
    set_state.active = 0U;
    set_state.target_var = NULL;
}

/**
 * @brief Start a value adjustment session
 */
void set_value_start(const char *label, float *target_var,
                     float min_val, float max_val, float step_size)
{
    set_state.active        = 1U;
    set_state.label         = label;       /* Pointer - label must persist */
    set_state.target_var    = target_var;
    set_state.min           = min_val;
    set_state.max           = max_val;
    set_state.step          = step_size;
    set_state.current_value = (target_var != NULL) ? *target_var : min_val;
}

/**
 * @brief Check if a value adjustment session is active
 */
uint8_t set_value_is_active(void)
{
    return set_state.active;
}

/**
 * @brief Process key input during adjustment session
 */
void set_value_process(Key_Code_t key)
{
    if (!set_state.active) return;

    if (key == KEY_UP) {
        set_state.current_value += set_state.step;
        if (set_state.current_value > set_state.max) {
            set_state.current_value = set_state.max;
        }
    }
    else if (key == KEY_DOWN) {
        set_state.current_value -= set_state.step;
        if (set_state.current_value < set_state.min) {
            set_state.current_value = set_state.min;
        }
    }
    else if (key == KEY_SELECT) {
        /* Save value and deactivate */
        if (set_state.target_var != NULL) {
            *(set_state.target_var) = set_state.current_value;
        }
        set_state.active = 0U;
    }
}

/**
 * @brief Draw the current value and progress bar
 */
void set_value_draw(void)
{
    if (!set_state.active) return;

    /* Format and display current value */
    char buf[32];
    snprintf(buf, sizeof(buf), "%s: %.1f V",
             (set_state.label != NULL) ? set_state.label : "?",
             set_state.current_value);

    /* Clear and redraw value area */
    fillRect(VALUE_AREA_X, CONTENT_Y + VALUE_DRAW_Y - 4,
             VALUE_AREA_WIDTH, VALUE_AREA_HEIGHT, ILI9488_BLACK);
    drawString(VALUE_AREA_X, CONTENT_Y + VALUE_DRAW_Y,
               buf, VALUE_TEXT_COLOR, ILI9488_BLACK, 3);

    /* Calculate fill percentage for progress bar */
    float range = set_state.max - set_state.min;
    float pct = (range > 0.f) ? (set_state.current_value - set_state.min) / range : 0.f;
    if (pct < 0.f) pct = 0.f;
    if (pct > 1.f) pct = 1.f;

    int16_t filled = (int16_t)(pct * (float)BAR_WIDTH);

    /* Redraw progress bar */
    fillRect(BAR_X, CONTENT_Y + BAR_Y, filled, BAR_HEIGHT, ILI9488_GREEN);
    fillRect(BAR_X + filled, CONTENT_Y + BAR_Y,
             BAR_WIDTH - filled, BAR_HEIGHT, PROGRESS_BAR_BG);
}