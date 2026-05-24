/**
 * @file    screens.c
 * @brief   UI Screens Implementation
 * @version 1.0.0
 * @date    2026-05-24
 * @author  Seyed Reza Rasaei
 *
 * @details Implements all user interface screens with:
 *          - Status bar (always visible on top)
 *          - Partial refresh (only updates changed values)
 *          - Progress bars for voltage ratio and efficiency
 *          - Highlighted menu selection
 *          - RUN/STOP status indicator
 *
 * @note    Uses local display variables mapped to global sensor values
 */

#include "screens.h"
#include "ili9488.h"
#include "variables.h"
#include "set_value.h"
#include "power_control.h"
#include <stdio.h>
#include <string.h>
#include <math.h>

/* ============================================================================
 * Local Display Variables (mapped to global sensor values)
 * ============================================================================*/
#define DISP_Vin   v_in
#define DISP_Vint  v_mid
#define DISP_Vout  v_out
#define DISP_Vref  v_ref
#define DISP_Iint  i_in
#define DISP_Iout  i_out
#define DISP_D1    duty1
#define DISP_D2    duty2

/* ============================================================================
 * Layout Constants
 * Display: 480×320 with rotation=2 → width=320, height=480
 * ============================================================================*/
#define LCD_W           320U        /* Display width in pixels */
#define LCD_H           480U        /* Display height in pixels */
#define STATUS_BAR_H    30U         /* Status bar height */
#define CONTENT_Y       (STATUS_BAR_H + 2U)  /* Content start Y */

/* ============================================================================
 * UI Color Definitions (RGB565)
 * ============================================================================*/
#define COLOR_STATUS_BG     0x0841U   /* Very dark gray */
#define COLOR_DIVIDER       0x4208U   /* Medium gray */
#define COLOR_HINT          0x8410U   /* Light gray (label color) */
#define COLOR_VALUE_V       ILI9488_CYAN      /* Voltage values */
#define COLOR_VALUE_A       ILI9488_ORANGE    /* Current values */
#define COLOR_VALUE_D       ILI9488_YELLOW    /* Duty cycle values */
#define COLOR_VALUE_REF     ILI9488_GREEN     /* Reference values */
#define COLOR_RUN           ILI9488_GREEN     /* RUN status */
#define COLOR_STOP          ILI9488_RED       /* STOP status */
#define COLOR_BAR_BG        0x2104U           /* Progress bar background */
#define COLOR_BAR_FG        ILI9488_GREEN     /* Progress bar fill */
#define COLOR_BAR_WARN      ILI9488_ORANGE    /* Warning bar color */
#define COLOR_MENU_HL_BG    0x2965U           /* Menu highlight background */
#define COLOR_MENU_HL_FG    ILI9488_YELLOW    /* Menu highlight text */

/* ============================================================================
 * Partial Refresh Buffers (track previous values)
 * ============================================================================*/
static float   prev_vin      = -999.f;
static float   prev_vint     = -999.f;
static float   prev_vout     = -999.f;
static float   prev_vref     = -999.f;
static float   prev_iint     = -999.f;
static float   prev_iout     = -999.f;
static float   prev_pout     = -999.f;
static float   prev_eta      = -999.f;
static float   prev_d1       = -999.f;
static float   prev_d2       = -999.f;
static float   prev_bar_v    = -1.f;
static float   prev_bar_eta  = -1.f;
static float   prev_bar_d1   = -1.f;
static float   prev_bar_d2   = -1.f;
static uint8_t prev_running  = 0xFF;
static uint8_t prev_menu_idx = 0xFF;

/* Thresholds for partial refresh (reduce flickering) */
#define THRESH_V    0.05f      /* Voltage change threshold (V) */
#define THRESH_A    0.01f      /* Current change threshold (A) */
#define THRESH_D    0.005f     /* Duty cycle change threshold */
#define THRESH_W    0.1f       /* Power change threshold (W) */
#define THRESH_ETA  0.2f       /* Efficiency change threshold (%) */

/* ============================================================================
 * Static Helper Functions
 * ============================================================================*/

/**
 * @brief Redraw a numeric value if changed
 */
static void redraw_val(float new_v, float *prev, float thresh,
                        int16_t x, int16_t y, int16_t cw,
                        const char *fmt, uint16_t clr, uint8_t sz)
{
    if (fabsf(new_v - *prev) < thresh) return;
    *prev = new_v;
    fillRect(x, y, cw, sz * 8 + 2, ILI9488_BLACK);
    char buf[32];
    snprintf(buf, sizeof(buf), fmt, new_v);
    drawString(x, y, buf, clr, ILI9488_BLACK, sz);
}

/**
 * @brief Redraw a progress bar if percentage changed
 */
static void redraw_bar(float pct, float *prev_pct,
                        int16_t x, int16_t y, int16_t w, int16_t h,
                        uint16_t clr_fg)
{
    if (fabsf(pct - *prev_pct) < 0.005f) return;
    *prev_pct = pct;
    if (pct < 0.f) pct = 0.f;
    if (pct > 1.f) pct = 1.f;
    int16_t filled = (int16_t)(pct * (float)w);
    if (filled > 0) fillRect(x, y, filled, h, clr_fg);
    if (filled < w) fillRect(x + filled, y, w - filled, h, COLOR_BAR_BG);
}

/**
 * @brief Draw a rectangular border
 */
static void draw_border(int16_t x, int16_t y, int16_t w, int16_t h, uint16_t clr)
{
    drawFastHLine(x, y,         w, clr);
    drawFastHLine(x, y + h - 1, w, clr);
    drawFastVLine(x,         y, h, clr);
    drawFastVLine(x + w - 1, y, h, clr);
}

/* ============================================================================
 * Status Bar Functions
 * ============================================================================*/

/**
 * @brief Draw the status bar at the top of all screens
 * @param force 1 = force redraw, 0 = redraw only if changed
 */
static void draw_status_bar(uint8_t force)
{
    uint8_t run = system_running;
    if (!force && run == prev_running) return;
    prev_running = run;

    /* Status bar background */
    fillRect(0, 0, LCD_W, STATUS_BAR_H, COLOR_STATUS_BG);
    drawString(6, 8, "RezaSeek PS", ILI9488_WHITE, COLOR_STATUS_BG, 1);

    /* Output voltage display */
    char vbuf[20];
    snprintf(vbuf, sizeof(vbuf), "Vo:%.1fV", DISP_Vout);
    drawString(108, 8, vbuf, COLOR_VALUE_V, COLOR_STATUS_BG, 1);

    /* RUN/STOP indicator */
    if (run) {
        fillRect(228, 4, 86, 22, COLOR_RUN);
        drawString(237, 9, " RUN ", ILI9488_BLACK, COLOR_RUN, 1);
    } else {
        fillRect(228, 4, 86, 22, COLOR_STOP);
        drawString(237, 9, " STOP", ILI9488_WHITE, COLOR_STOP, 1);
    }

    drawFastHLine(0, STATUS_BAR_H, LCD_W, COLOR_DIVIDER);
}

/**
 * @brief Update only the Vout value in the status bar
 */
static void update_status_vout(void)
{
    char vbuf[20];
    fillRect(108, 6, 112, 18, COLOR_STATUS_BG);
    snprintf(vbuf, sizeof(vbuf), "Vo:%.1fV", DISP_Vout);
    drawString(108, 8, vbuf, COLOR_VALUE_V, COLOR_STATUS_BG, 1);
}

/**
 * @brief Draw hint bar at the bottom of the screen
 * @param txt_l Left hint text (e.g., "LEFT: Back")
 * @param txt_r Right hint text (e.g., "SELECT: Enter")
 */
static void draw_hint_bar(const char *txt_l, const char *txt_r)
{
    fillRect(0, LCD_H - 20, LCD_W, 20, COLOR_STATUS_BG);
    drawFastHLine(0, LCD_H - 21, LCD_W, COLOR_DIVIDER);
    if (txt_l) drawString(6, LCD_H - 14, txt_l, COLOR_HINT, COLOR_STATUS_BG, 1);
    if (txt_r) {
        int16_t rx = LCD_W - (int16_t)(strlen(txt_r) * 6) - 6;
        drawString(rx, LCD_H - 14, txt_r, COLOR_HINT, COLOR_STATUS_BG, 1);
    }
}

/* ============================================================================
 * Screen Function Array
 * ============================================================================*/
ScreenFunc screens[SCREEN_COUNT] = {
    Screen_Splash,
    Screen_MainMenu,
    Screen_Voltages,
    Screen_Currents,
    Screen_DutyCycles,
    Screen_Frequency,
    Screen_SetVref
};

/* ============================================================================
 * Screen Implementations
 * ============================================================================*/

/**
 * @brief Splash screen shown at boot
 */
void Screen_Splash(void)
{
    fillScreen(ILI9488_BLACK);

    int16_t cx = LCD_W / 2;
    int16_t cy = LCD_H / 2 - 20;

    draw_border(cx - 140, cy - 55, 280, 110, ILI9488_DARKGREEN);
    draw_border(cx - 138, cy - 53, 276, 106, COLOR_DIVIDER);

    drawString(cx - 100, cy - 36, "RezaSeek", ILI9488_GREEN,  ILI9488_BLACK, 3);
    drawString(cx -  90, cy +   5, "Power System", ILI9488_WHITE,  ILI9488_BLACK, 2);
    drawString(cx -  15, cy +  68, "v3.0",        COLOR_HINT,  ILI9488_BLACK, 1);

    /* Loading bar */
    draw_border(cx - 90, cy + 88, 180, 14, COLOR_DIVIDER);
    fillRect   (cx - 88, cy + 90, 176,  9, ILI9488_DARKGREEN);
}

/**
 * @brief Main menu with 5 selectable items
 */
void Screen_MainMenu(void)
{
    static const char *items[5] = {
        " Voltages",
        " Currents",
        " Duty Cycles",
        " Frequency",
        " Set Vref"
    };

    const int16_t ITEM_H   = 46;
    const int16_t ITEM_MARGIN = 8;
    const int16_t START_Y  = CONTENT_Y + 14;

    draw_status_bar(prev_menu_idx == 0xFF);

    if (prev_menu_idx == 0xFF) {
        /* First time: full draw */
        for (int i = 0; i < 5; i++) {
            int16_t iy = START_Y + i * (ITEM_H + ITEM_MARGIN);

            if (i == (int)menuIndex) {
                fillRect(8, iy, LCD_W - 16, ITEM_H, COLOR_MENU_HL_BG);
                draw_border(8, iy, LCD_W - 16, ITEM_H, COLOR_MENU_HL_FG);
                drawString(18, iy + ITEM_H/2 - 8, items[i], COLOR_MENU_HL_FG, COLOR_MENU_HL_BG, 2);
            } else {
                fillRect(8, iy, LCD_W - 16, ITEM_H, ILI9488_BLACK);
                draw_border(8, iy, LCD_W - 16, ITEM_H, COLOR_DIVIDER);
                drawString(18, iy + ITEM_H/2 - 8, items[i], ILI9488_WHITE, ILI9488_BLACK, 2);
            }

            /* Right arrow */
            drawString(LCD_W - 22, iy + ITEM_H/2 - 8, ">",
                       (i == (int)menuIndex) ? COLOR_MENU_HL_FG : COLOR_DIVIDER,
                       (i == (int)menuIndex) ? COLOR_MENU_HL_BG : ILI9488_BLACK, 2);
        }
        draw_hint_bar("START/STOP: Toggle", "SELECT: Enter");

    } else if (prev_menu_idx != menuIndex) {
        /* Only redraw changed items */
        int16_t oy = START_Y + prev_menu_idx * (ITEM_H + ITEM_MARGIN);
        int16_t ny = START_Y + menuIndex      * (ITEM_H + ITEM_MARGIN);

        /* Previous item → normal */
        fillRect(8, oy, LCD_W - 16, ITEM_H, ILI9488_BLACK);
        draw_border(8, oy, LCD_W - 16, ITEM_H, COLOR_DIVIDER);
        drawString(18, oy + ITEM_H/2 - 8, items[prev_menu_idx], ILI9488_WHITE, ILI9488_BLACK, 2);
        drawString(LCD_W - 22, oy + ITEM_H/2 - 8, ">", COLOR_DIVIDER, ILI9488_BLACK, 2);

        /* New item → highlight */
        fillRect(8, ny, LCD_W - 16, ITEM_H, COLOR_MENU_HL_BG);
        draw_border(8, ny, LCD_W - 16, ITEM_H, COLOR_MENU_HL_FG);
        drawString(18, ny + ITEM_H/2 - 8, items[menuIndex], COLOR_MENU_HL_FG, COLOR_MENU_HL_BG, 2);
        drawString(LCD_W - 22, ny + ITEM_H/2 - 8, ">", COLOR_MENU_HL_FG, COLOR_MENU_HL_BG, 2);
    }

    draw_status_bar(0);
    prev_menu_idx = menuIndex;
}

/**
 * @brief Voltage monitoring screen
 */
void Screen_Voltages(void)
{
    draw_status_bar(0);
    update_status_vout();

    const int16_t ROW_H = 72;
    const struct {
        float val;
        float *prev;
        float thresh;
        const char *label;
        const char *fmt;
        uint16_t clr;
    } rows[] = {
        { DISP_Vin,  &prev_vin,  THRESH_V, "Vin  (Input)",    "%.2f V", COLOR_VALUE_V  },
        { DISP_Vint, &prev_vint, THRESH_V, "Vint (Mid)",      "%.2f V", COLOR_VALUE_V  },
        { DISP_Vout, &prev_vout, THRESH_V, "Vout (Output)",   "%.2f V", COLOR_VALUE_V  },
        { DISP_Vref, &prev_vref, THRESH_V, "Vref (Target)",   "%.1f V", COLOR_VALUE_REF},
    };

    for (int i = 0; i < 4; i++) {
        int16_t y = CONTENT_Y + 8 + i * ROW_H;
        if (fabsf(rows[i].val - *rows[i].prev) >= rows[i].thresh) {
            *rows[i].prev = rows[i].val;
            drawString(14, y,      rows[i].label, COLOR_HINT,    ILI9488_BLACK, 1);
            fillRect  (14, y + 13, 200, 26,       ILI9488_BLACK);
            char buf[24];
            snprintf(buf, sizeof(buf), rows[i].fmt, rows[i].val);
            drawString(14, y + 13, buf, rows[i].clr, ILI9488_BLACK, 3);
        }
    }

    /* Vout/Vref progress bar */
    float pct = (DISP_Vref > 0.1f) ? DISP_Vout / DISP_Vref : 0.f;
    uint16_t bar_c = (pct > 0.97f) ? COLOR_BAR_WARN : COLOR_BAR_FG;
    redraw_bar(pct, &prev_bar_v, 14, CONTENT_Y + 4*ROW_H + 8, LCD_W - 28, 14, bar_c);

    draw_hint_bar("LEFT: Back", "START/STOP: Toggle");
}

/**
 * @brief Current, power, and efficiency screen
 */
void Screen_Currents(void)
{
    draw_status_bar(0);

    float p_out = DISP_Vout * DISP_Iout;
    float p_in  = DISP_Vint * DISP_Iint;
    float eta   = (p_in > 0.5f) ? (p_out / p_in * 100.f) : 0.f;
    if (eta > 100.f) eta = 100.f;

    /* Iint row */
    redraw_val(DISP_Iint, &prev_iint, THRESH_A,
               14, CONTENT_Y + 22, 200, "%.3f A", COLOR_VALUE_A, 3);

    /* Iout row */
    redraw_val(DISP_Iout, &prev_iout, THRESH_A,
               14, CONTENT_Y + 112, 200, "%.3f A", COLOR_VALUE_A, 3);

    /* Output power */
    redraw_val(p_out, &prev_pout, THRESH_W,
               14, CONTENT_Y + 202, 220, "%.2f W", ILI9488_YELLOW, 3);

    /* Efficiency */
    redraw_val(eta, &prev_eta, THRESH_ETA,
               14, CONTENT_Y + 292, 180, "%.1f %%", COLOR_VALUE_REF, 3);

    /* Efficiency progress bar */
    uint16_t eta_c = (eta > 80.f) ? COLOR_BAR_FG : COLOR_BAR_WARN;
    redraw_bar(eta / 100.f, &prev_bar_eta,
               14, CONTENT_Y + 328, LCD_W - 28, 14, eta_c);

    draw_hint_bar("LEFT: Back", "START/STOP: Toggle");
}

/**
 * @brief Duty cycle display screen
 */
void Screen_DutyCycles(void)
{
    draw_status_bar(0);

    float d1p = DISP_D1 * 100.f;
    float d2p = DISP_D2 * 100.f;

    /* D1 */
    redraw_val(d1p, &prev_d1, THRESH_D * 100.f,
               14, CONTENT_Y + 22, 180, "%.1f %%", COLOR_VALUE_D, 3);
    redraw_bar(DISP_D1, &prev_bar_d1,
               14, CONTENT_Y + 58, LCD_W - 28, 18, ILI9488_YELLOW);

    /* D2 */
    redraw_val(d2p, &prev_d2, THRESH_D * 100.f,
               14, CONTENT_Y + 112, 180, "%.1f %%", COLOR_VALUE_D, 3);
    redraw_bar(DISP_D2, &prev_bar_d2,
               14, CONTENT_Y + 148, LCD_W - 28, 18, ILI9488_ORANGE);

    draw_hint_bar("LEFT: Back", "START/STOP: Toggle");
}

/**
 * @brief Frequency information screen (static content)
 */
void Screen_Frequency(void)
{
    draw_status_bar(0);
}

/**
 * @brief Vref adjustment screen
 */
void Screen_SetVref(void)
{
    set_value_draw();
}

/* ============================================================================
 * Screen Invalidation
 * ============================================================================*/

/**
 * @brief Invalidate and redraw screen background
 */
void Screen_Invalidate(ScreenID_t screen)
{
    /* Reset all partial refresh buffers */
    prev_vin  = prev_vint = prev_vout = prev_vref = -999.f;
    prev_iint = prev_iout = prev_pout = prev_eta  = -999.f;
    prev_d1   = prev_d2   = -999.f;
    prev_bar_v = prev_bar_eta = prev_bar_d1 = prev_bar_d2 = -1.f;
    prev_running  = 0xFF;
    prev_menu_idx = 0xFF;

    fillScreen(ILI9488_BLACK);

    switch (screen)
    {
        case SCREEN_MAIN_MENU:
            break;   /* Screen_MainMenu draws itself */

        case SCREEN_VOLTAGES:
            draw_status_bar(1);
            drawString(14, CONTENT_Y + 8,   "Vin  (Input)",  COLOR_HINT, ILI9488_BLACK, 1);
            drawString(14, CONTENT_Y + 80,  "Vint (Mid)",    COLOR_HINT, ILI9488_BLACK, 1);
            drawString(14, CONTENT_Y + 152, "Vout (Output)", COLOR_HINT, ILI9488_BLACK, 1);
            drawString(14, CONTENT_Y + 224, "Vref (Target)", COLOR_HINT, ILI9488_BLACK, 1);
            drawString(14, CONTENT_Y + 296, "Vout / Vref",   COLOR_HINT, ILI9488_BLACK, 1);
            draw_border(13, CONTENT_Y + 307, LCD_W - 26, 16, COLOR_DIVIDER);
            draw_hint_bar("LEFT: Back", "START/STOP: Toggle");
            break;

        case SCREEN_CURRENTS:
            draw_status_bar(1);
            drawString(14, CONTENT_Y + 8,   "Iint (Stage 1)", COLOR_HINT, ILI9488_BLACK, 1);
            drawString(14, CONTENT_Y + 98,  "Iout (Output)",  COLOR_HINT, ILI9488_BLACK, 1);
            drawString(14, CONTENT_Y + 188, "Power Out",      COLOR_HINT, ILI9488_BLACK, 1);
            drawString(14, CONTENT_Y + 278, "Efficiency",     COLOR_HINT, ILI9488_BLACK, 1);
            drawString(14, CONTENT_Y + 316, "Eta %",          COLOR_HINT, ILI9488_BLACK, 1);
            draw_border(13, CONTENT_Y + 327, LCD_W - 26, 16, COLOR_DIVIDER);
            draw_hint_bar("LEFT: Back", "START/STOP: Toggle");
            break;

        case SCREEN_DUTY_CYCLES:
            draw_status_bar(1);
            drawString(14, CONTENT_Y + 8,   "D1 — Stage 1", COLOR_HINT, ILI9488_BLACK, 1);
            draw_border(13, CONTENT_Y + 57, LCD_W - 26, 20, COLOR_DIVIDER);
            drawString(14, CONTENT_Y + 98,  "D2 — Stage 2", COLOR_HINT, ILI9488_BLACK, 1);
            draw_border(13, CONTENT_Y + 147, LCD_W - 26, 20, COLOR_DIVIDER);
            /* Static info */
            drawFastHLine(14, CONTENT_Y + 200, LCD_W - 28, COLOR_DIVIDER);
            drawString(14, CONTENT_Y + 210, "PWM Freq:",  COLOR_HINT,    ILI9488_BLACK, 1);
            drawString(14, CONTENT_Y + 223, "~30 kHz",    ILI9488_WHITE, ILI9488_BLACK, 2);
            drawString(160, CONTENT_Y + 210, "Dead-time:", COLOR_HINT,    ILI9488_BLACK, 1);
            drawString(160, CONTENT_Y + 223, "HW ctrl",    ILI9488_WHITE, ILI9488_BLACK, 2);
            draw_hint_bar("LEFT: Back", "START/STOP: Toggle");
            break;

        case SCREEN_FREQUENCY:
            draw_status_bar(1);
            drawString(14, CONTENT_Y + 16, "Switching Frequency", ILI9488_WHITE, ILI9488_BLACK, 2);
            drawFastHLine(14, CONTENT_Y + 42, LCD_W - 28, COLOR_DIVIDER);

            drawString(14, CONTENT_Y + 56,  "TIM16  Stage 1:", COLOR_HINT,    ILI9488_BLACK, 1);
            drawString(14, CONTENT_Y + 68,  "~30 kHz",        ILI9488_WHITE, ILI9488_BLACK, 2);
            drawString(14, CONTENT_Y + 104, "TIM2   Stage 2:", COLOR_HINT,    ILI9488_BLACK, 1);
            drawString(14, CONTENT_Y + 116, "~30 kHz",        ILI9488_WHITE, ILI9488_BLACK, 2);

            drawFastHLine(14, CONTENT_Y + 156, LCD_W - 28, COLOR_DIVIDER);
            drawString(14, CONTENT_Y + 168, "System Clock:",  COLOR_HINT,    ILI9488_BLACK, 1);
            drawString(14, CONTENT_Y + 180, "170 MHz",        ILI9488_WHITE, ILI9488_BLACK, 2);
            drawString(14, CONTENT_Y + 216, "PSC / ARR:",     COLOR_HINT,    ILI9488_BLACK, 1);
            drawString(14, CONTENT_Y + 228, "169  /  333",    ILI9488_WHITE, ILI9488_BLACK, 2);
            drawString(14, CONTENT_Y + 264, "Resolution CCR:",COLOR_HINT,    ILI9488_BLACK, 1);
            drawString(14, CONTENT_Y + 276, "334 steps",      ILI9488_WHITE, ILI9488_BLACK, 2);
            draw_hint_bar("LEFT: Back", NULL);
            break;

        case SCREEN_SET_VREF:
            draw_status_bar(1);
            drawString(14, CONTENT_Y + 16, "Set Reference Voltage", ILI9488_WHITE, ILI9488_BLACK, 2);
            drawFastHLine(14, CONTENT_Y + 42, LCD_W - 28, COLOR_DIVIDER);
            drawString(14, CONTENT_Y + 56, "Range:",   COLOR_HINT,    ILI9488_BLACK, 1);
            drawString(14, CONTENT_Y + 68, "5 - 180 V", ILI9488_WHITE, ILI9488_BLACK, 2);
            drawString(14, CONTENT_Y + 104,"Step:",     COLOR_HINT,    ILI9488_BLACK, 1);
            drawString(14, CONTENT_Y + 116,"1 V",       ILI9488_WHITE, ILI9488_BLACK, 2);
            drawFastHLine(14, CONTENT_Y + 150, LCD_W - 28, COLOR_DIVIDER);
            draw_hint_bar("LEFT:Cancel  SELECT:Save", "UP/DN:Adjust");
            break;

        default:
            break;
    }
}

/**
 * @brief Draw a string with background color
 */
void drawStringBG(int16_t x, int16_t y,
                  const char *str,
                  uint16_t color, uint16_t bg_color,
                  uint8_t size)
{
    drawString(x, y, str, color, bg_color, size);
}