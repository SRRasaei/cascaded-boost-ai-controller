/**
 * @file    ili9488.c
 * @brief   ILI9488 TFT LCD Driver Implementation
 * @version 1.0.0
 * @date    2026-05-24
 * @author  Seyed Reza Rasaei
 *
 * @details This file implements the ILI9488 display driver with:
 *          - SPI communication core
 *          - Hardware-accelerated rectangle filling
 *          - 5x8 font rendering
 *          - Screen rotation and scrolling
 *          - Image drawing from flash
 *
 * @note    Uses SPI2 with CS, DC, and RESET pins configured in CubeMX
 */

#include "ili9488.h"
#include "lcd_colors.h"
#include "main.h"

/* ============================================================================
 * SPI Handle (defined in main.c)
 * ============================================================================*/
extern SPI_HandleTypeDef hspi2;

/* ============================================================================
 * Internal State
 * ============================================================================*/
static uint16_t width  = ILI9488_TFTWIDTH;
static uint16_t height = ILI9488_TFTHEIGHT;

/* ============================================================================
 * SPI Core Functions
 * ============================================================================*/

/**
 * @brief Send a single byte over SPI
 * @param data Byte to send
 */
static inline void spi_send(uint8_t data)
{
    HAL_SPI_Transmit(&hspi2, &data, 1, HAL_MAX_DELAY);
}

/**
 * @brief Send multiple bytes over SPI (burst transfer)
 * @param data Pointer to data buffer
 * @param len Number of bytes to send
 */
static inline void spi_send_multi(const uint8_t *data, uint32_t len)
{
    HAL_SPI_Transmit(&hspi2, (uint8_t*)data, len, HAL_MAX_DELAY);
}

/**
 * @brief Send command byte to display
 * @param cmd Command code
 */
void ILI9488_SendCommand(uint8_t cmd)
{
    CS_A();            /* CS LOW */
    DC_COMMAND();      /* Command mode */
    spi_send(cmd);
    CS_D();            /* CS HIGH */
}

/**
 * @brief Send data byte to display
 * @param data Data byte
 */
void ILI9488_SendData(uint8_t data)
{
    CS_A();
    DC_DATA();         /* Data mode */
    spi_send(data);
    CS_D();
}

/**
 * @brief Send multiple data bytes to display
 * @param buff Pointer to data buffer
 * @param size Number of bytes to send
 */
void ILI9488_SendData_Multi(uint8_t *buff, size_t size)
{
    CS_A();
    DC_DATA();
    spi_send_multi(buff, size);
    CS_D();
}

/* ============================================================================
 * Address Window
 * ============================================================================*/

/**
 * @brief Set the address window for drawing operations
 * @param x0 Start column
 * @param y0 Start row
 * @param x1 End column
 * @param y1 End row
 */
void setAddrWindow(uint16_t x0, uint16_t y0, uint16_t x1, uint16_t y1)
{
    uint8_t data[4];

    /* Column address set */
    ILI9488_SendCommand(ILI9488_CASET);
    data[0] = x0 >> 8; data[1] = x0 & 0xFF;
    data[2] = x1 >> 8; data[3] = x1 & 0xFF;
    ILI9488_SendData_Multi(data, 4);

    /* Row address set */
    ILI9488_SendCommand(ILI9488_PASET);
    data[0] = y0 >> 8; data[1] = y0 & 0xFF;
    data[2] = y1 >> 8; data[3] = y1 & 0xFF;
    ILI9488_SendData_Multi(data, 4);

    /* Write to RAM */
    ILI9488_SendCommand(ILI9488_RAMWR);
}

/* ============================================================================
 * Initialization
 * ============================================================================*/

/**
 * @brief Initialize the ILI9488 display
 * @details Performs hardware reset and sends initialization sequence
 *          based on datasheet recommendations.
 */
void ILI9488_Init(void)
{
    /* Hardware reset */
    RST_A();
    HAL_Delay(20);
    RST_D();
    HAL_Delay(20);

    /* Gamma correction positive */
    ILI9488_SendCommand(0xE0);
    uint8_t gamma1[] = {0x00, 0x03, 0x09, 0x08, 0x16, 0x0A, 0x3F,
                        0x78, 0x4C, 0x09, 0x0A, 0x08, 0x16, 0x1A, 0x0F};
    ILI9488_SendData_Multi(gamma1, sizeof(gamma1));

    /* Gamma correction negative */
    ILI9488_SendCommand(0xE1);
    uint8_t gamma2[] = {0x00, 0x16, 0x19, 0x03, 0x0F, 0x05, 0x32,
                        0x45, 0x46, 0x04, 0x0E, 0x0D, 0x35, 0x37, 0x0F};
    ILI9488_SendData_Multi(gamma2, sizeof(gamma2));

    /* Power control 1 */
    ILI9488_SendCommand(0xC0);
    uint8_t pwr1[] = {0x17, 0x15};
    ILI9488_SendData_Multi(pwr1, 2);

    /* Power control 2 */
    ILI9488_SendCommand(0xC1);
    ILI9488_SendData(0x41);

    /* Power control 3 */
    ILI9488_SendCommand(0xC5);
    uint8_t pwr3[] = {0x00, 0x12, 0x80};
    ILI9488_SendData_Multi(pwr3, 3);

    /* Memory access control */
    ILI9488_SendCommand(0x36);
    ILI9488_SendData(0x48);

    /* Pixel format: 18-bit */
    ILI9488_SendCommand(0x3A);
    ILI9488_SendData(0x66);

    /* Display function control */
    ILI9488_SendCommand(0xB0);
    ILI9488_SendData(0x80);
    ILI9488_SendCommand(0xB1);
    ILI9488_SendData(0xA0);
    ILI9488_SendCommand(0xB4);
    ILI9488_SendData(0x02);
    ILI9488_SendCommand(0xB6);
    uint8_t dispfunc[] = {0x02, 0x02};
    ILI9488_SendData_Multi(dispfunc, 2);

    /* Image function */
    ILI9488_SendCommand(0xE9);
    ILI9488_SendData(0x00);

    /* Adjust control */
    ILI9488_SendCommand(0xF7);
    uint8_t adjust[] = {0xA9, 0x51, 0x2C, 0x82};
    ILI9488_SendData_Multi(adjust, 4);

    /* Sleep out */
    ILI9488_SendCommand(0x11);
    HAL_Delay(120);

    /* Display on */
    ILI9488_SendCommand(0x29);
}

/* ============================================================================
 * Color Conversion (16-bit RGB565 → 24-bit RGB)
 * ============================================================================*/

/**
 * @brief Convert 16-bit RGB565 color to 24-bit RGB888
 * @param color 16-bit color in RGB565 format
 * @param rgb Output buffer (3 bytes: R, G, B)
 */
static inline void color565_to_rgb(uint16_t color, uint8_t *rgb)
{
    rgb[0] = ((color >> 11) & 0x1F) * 255 / 31;   /* Red   */
    rgb[1] = ((color >> 5)  & 0x3F) * 255 / 63;   /* Green */
    rgb[2] = ( color        & 0x1F) * 255 / 31;   /* Blue  */
}

/* ============================================================================
 * Drawing Primitives
 * ============================================================================*/

/**
 * @brief Draw a single pixel
 * @param x X coordinate
 * @param y Y coordinate
 * @param color 16-bit RGB565 color
 */
void drawPixel(int16_t x, int16_t y, uint16_t color)
{
    if (x < 0 || x >= width || y < 0 || y >= height)
        return;

    uint8_t rgb[3];
    color565_to_rgb(color, rgb);

    setAddrWindow(x, y, x, y);
    CS_A();
    DC_DATA();
    spi_send_multi(rgb, 3);
    CS_D();
}

/**
 * @brief Draw a fast vertical line
 * @param x X coordinate
 * @param y Start Y coordinate
 * @param h Height in pixels
 * @param color 16-bit RGB565 color
 */
void drawFastVLine(int16_t x, int16_t y, int16_t h, uint16_t color)
{
    if (x >= width || y >= height) return;
    if (y + h - 1 >= height) h = height - y;

    uint8_t rgb[3];
    color565_to_rgb(color, rgb);

    setAddrWindow(x, y, x, y + h - 1);

    CS_A();
    DC_DATA();
    for (int i = 0; i < h; i++)
        spi_send_multi(rgb, 3);
    CS_D();
}

/**
 * @brief Draw a fast horizontal line
 * @param x Start X coordinate
 * @param y Y coordinate
 * @param w Width in pixels
 * @param color 16-bit RGB565 color
 */
void drawFastHLine(int16_t x, int16_t y, int16_t w, uint16_t color)
{
    if (x >= width || y >= height) return;
    if (x + w - 1 >= width) w = width - x;

    uint8_t rgb[3];
    color565_to_rgb(color, rgb);

    setAddrWindow(x, y, x + w - 1, y);

    CS_A();
    DC_DATA();
    for (int i = 0; i < w; i++)
        spi_send_multi(rgb, 3);
    CS_D();
}

/**
 * @brief Fill a rectangle with solid color (optimized)
 * @param x Start X coordinate
 * @param y Start Y coordinate
 * @param w Width in pixels
 * @param h Height in pixels
 * @param color 16-bit RGB565 color
 */
void fillRect(int16_t x, int16_t y, int16_t w, int16_t h, uint16_t color)
{
    /* Clipping */
    if (x >= width || y >= height) return;
    if (x + w - 1 >= width)  w = width  - x;
    if (y + h - 1 >= height) h = height - y;
    if (w <= 0 || h <= 0) return;

    uint8_t rgb[3];
    color565_to_rgb(color, rgb);

    /* Line buffer (80 pixels * 3 bytes = 240 bytes) */
    uint8_t linebuf[240];
    for (int i = 0; i < sizeof(linebuf); i += 3) {
        linebuf[i]   = rgb[0];
        linebuf[i+1] = rgb[1];
        linebuf[i+2] = rgb[2];
    }

    setAddrWindow(x, y, x + w - 1, y + h - 1);

    CS_A();
    DC_DATA();

    uint32_t pixels = (uint32_t)w * h;
    while (pixels > 0) {
        uint32_t chunk = (pixels > 80) ? 80 : pixels;
        spi_send_multi(linebuf, chunk * 3);
        pixels -= chunk;
    }

    CS_D();
}

/**
 * @brief Fill entire screen with a solid color
 * @param color 16-bit RGB565 color
 */
void fillScreen(uint16_t color)
{
    fillRect(0, 0, width, height, color);
}

/* ============================================================================
 * Font and Text Rendering (5x8 Font)
 * ============================================================================*/

/* 5x8 font bitmap - ASCII 32 to 126 */
static const unsigned char font1[] = {
    0x00,0x00,0x00,0x00,0x00, /* space */
    0x00,0x00,0x2f,0x00,0x00, /* ! */
    0x00,0x07,0x00,0x07,0x00, /* " */
    0x14,0x7f,0x14,0x7f,0x14, /* # */
    0x24,0x2a,0x7f,0x2a,0x12, /* $ */
    0x23,0x13,0x08,0x64,0x62, /* % */
    0x36,0x49,0x55,0x22,0x50, /* & */
    0x00,0x05,0x03,0x00,0x00, /* ' */
    0x00,0x1c,0x22,0x41,0x00, /* ( */
    0x00,0x41,0x22,0x1c,0x00, /* ) */
    0x14,0x08,0x3e,0x08,0x14, /* * */
    0x08,0x08,0x3e,0x08,0x08, /* + */
    0x00,0x50,0x30,0x00,0x00, /* , */
    0x08,0x08,0x08,0x08,0x08, /* - */
    0x00,0x30,0x30,0x00,0x00, /* . */
    0x20,0x10,0x08,0x04,0x02, /* / */
    0x3e,0x51,0x49,0x45,0x3e, /* 0 */
    0x00,0x42,0x7f,0x40,0x00, /* 1 */
    0x42,0x61,0x51,0x49,0x46, /* 2 */
    0x21,0x41,0x45,0x4b,0x31, /* 3 */
    0x18,0x14,0x12,0x7f,0x10, /* 4 */
    0x27,0x45,0x45,0x45,0x39, /* 5 */
    0x3c,0x4a,0x49,0x49,0x30, /* 6 */
    0x01,0x71,0x09,0x05,0x03, /* 7 */
    0x36,0x49,0x49,0x49,0x36, /* 8 */
    0x06,0x49,0x49,0x29,0x1e, /* 9 */
    0x00,0x36,0x36,0x00,0x00, /* : */
    0x00,0x56,0x36,0x00,0x00, /* ; */
    0x08,0x14,0x22,0x41,0x00, /* < */
    0x14,0x14,0x14,0x14,0x14, /* = */
    0x00,0x41,0x22,0x14,0x08, /* > */
    0x02,0x01,0x51,0x09,0x06, /* ? */
    0x32,0x49,0x79,0x41,0x3e, /* @ */
    0x7e,0x11,0x11,0x11,0x7e, /* A */
    0x7f,0x49,0x49,0x49,0x36, /* B */
    0x3e,0x41,0x41,0x41,0x22, /* C */
    0x7f,0x41,0x41,0x22,0x1c, /* D */
    0x7f,0x49,0x49,0x49,0x41, /* E */
    0x7f,0x09,0x09,0x09,0x01, /* F */
    0x3e,0x41,0x49,0x49,0x7a, /* G */
    0x7f,0x08,0x08,0x08,0x7f, /* H */
    0x00,0x41,0x7f,0x41,0x00, /* I */
    0x20,0x40,0x41,0x3f,0x01, /* J */
    0x7f,0x08,0x14,0x22,0x41, /* K */
    0x7f,0x40,0x40,0x40,0x40, /* L */
    0x7f,0x02,0x0c,0x02,0x7f, /* M */
    0x7f,0x04,0x08,0x10,0x7f, /* N */
    0x3e,0x41,0x41,0x41,0x3e, /* O */
    0x7f,0x09,0x09,0x09,0x06, /* P */
    0x3e,0x41,0x51,0x21,0x5e, /* Q */
    0x7f,0x09,0x19,0x29,0x46, /* R */
    0x46,0x49,0x49,0x49,0x31, /* S */
    0x01,0x01,0x7f,0x01,0x01, /* T */
    0x3f,0x40,0x40,0x40,0x3f, /* U */
    0x1f,0x20,0x40,0x20,0x1f, /* V */
    0x3f,0x40,0x38,0x40,0x3f, /* W */
    0x63,0x14,0x08,0x14,0x63, /* X */
    0x07,0x08,0x70,0x08,0x07, /* Y */
    0x61,0x51,0x49,0x45,0x43, /* Z */
    0x00,0x7f,0x41,0x41,0x00, /* [ */
    0x02,0x04,0x08,0x10,0x20, /* backslash */
    0x00,0x41,0x41,0x7f,0x00, /* ] */
    0x04,0x02,0x01,0x02,0x04, /* ^ */
    0x40,0x40,0x40,0x40,0x40, /* _ */
    0x00,0x01,0x02,0x04,0x00, /* ` */
    0x20,0x54,0x54,0x54,0x78, /* a */
    0x7f,0x48,0x44,0x44,0x38, /* b */
    0x38,0x44,0x44,0x44,0x20, /* c */
    0x38,0x44,0x44,0x48,0x7f, /* d */
    0x38,0x54,0x54,0x54,0x18, /* e */
    0x08,0x7e,0x09,0x01,0x02, /* f */
    0x0c,0x52,0x52,0x52,0x3e, /* g */
    0x7f,0x08,0x04,0x04,0x78, /* h */
    0x00,0x44,0x7d,0x40,0x00, /* i */
    0x20,0x40,0x44,0x3d,0x00, /* j */
    0x7f,0x10,0x28,0x44,0x00, /* k */
    0x00,0x41,0x7f,0x40,0x00, /* l */
    0x7c,0x04,0x18,0x04,0x78, /* m */
    0x7c,0x08,0x04,0x04,0x78, /* n */
    0x38,0x44,0x44,0x44,0x38, /* o */
    0x7c,0x14,0x14,0x14,0x08, /* p */
    0x08,0x14,0x14,0x18,0x7c, /* q */
    0x7c,0x08,0x04,0x04,0x08, /* r */
    0x48,0x54,0x54,0x54,0x20, /* s */
    0x04,0x3f,0x44,0x40,0x20, /* t */
    0x3c,0x40,0x40,0x20,0x7c, /* u */
    0x1c,0x20,0x40,0x20,0x1c, /* v */
    0x3c,0x40,0x30,0x40,0x3c, /* w */
    0x44,0x28,0x10,0x28,0x44, /* x */
    0x0c,0x50,0x50,0x50,0x3c, /* y */
    0x44,0x64,0x54,0x4c,0x44  /* z */
};

/**
 * @brief Draw a single character
 * @param x X coordinate
 * @param y Y coordinate
 * @param c Character to draw (ASCII)
 * @param color Text color
 * @param bg Background color
 * @param size Font size multiplier (1, 2, 3...)
 */
void drawChar(int16_t x, int16_t y, unsigned char c,
              uint16_t color, uint16_t bg, uint8_t size)
{
    if (c < 32 || c > 126) c = '?';
    c -= 32;

    if ((x >= width) || (y >= height) ||
        (x + 6 * size - 1 < 0) || (y + 8 * size - 1 < 0))
        return;

    for (int8_t i = 0; i < 6; i++) {
        uint8_t line = (i == 5) ? 0x00 : font1[c * 5 + i];
        for (int8_t j = 0; j < 8; j++) {
            uint16_t px = x + i * size;
            uint16_t py = y + j * size;
            if (line & 0x01) {
                if (size == 1)
                    drawPixel(px, py, color);
                else
                    fillRect(px, py, size, size, color);
            } else if (bg != color) {
                if (size == 1)
                    drawPixel(px, py, bg);
                else
                    fillRect(px, py, size, size, bg);
            }
            line >>= 1;
        }
    }
}

/**
 * @brief Draw a string of text
 * @param x Start X coordinate
 * @param y Start Y coordinate
 * @param str Null-terminated string
 * @param color Text color
 * @param bg Background color
 * @param size Font size multiplier
 */
void drawString(int16_t x, int16_t y, const char *str,
                uint16_t color, uint16_t bg, uint8_t size)
{
    while (*str) {
        if (*str == '\n') {
            y += size * 8;
            x = 0;
        } else if (*str != '\r') {
            drawChar(x, y, *str, color, bg, size);
            x += size * 6;
        }
        str++;
    }
}

/* ============================================================================
 * Color Buffer Functions
 * ============================================================================*/

/**
 * @brief Write a 16-bit color to current address window
 * @param color 16-bit RGB565 color
 */
void write16BitColor(uint16_t color)
{
    uint8_t rgb[3];
    color565_to_rgb(color, rgb);
    ILI9488_SendData_Multi(rgb, 3);
}

/**
 * @brief Push a single color to display
 * @param color 16-bit RGB565 color
 */
void pushColor(uint16_t color)
{
    uint8_t rgb[3];
    color565_to_rgb(color, rgb);
    CS_A();
    DC_DATA();
    spi_send_multi(rgb, 3);
    CS_D();
}

/**
 * @brief Push multiple colors to display
 * @param data Array of 16-bit colors
 * @param len Number of colors
 * @param first Not used (kept for compatibility)
 */
void pushColors(uint16_t *data, uint8_t len, uint8_t first)
{
    (void)first;
    CS_A();
    DC_DATA();
    while (len--) {
        uint8_t rgb[3];
        color565_to_rgb(*data++, rgb);
        spi_send_multi(rgb, 3);
    }
    CS_D();
}

/* ============================================================================
 * Image Drawing
 * ============================================================================*/

/**
 * @brief Draw an image from flash memory
 * @param img Pointer to image data (16-bit colors stored as 2 bytes each)
 * @param x Top-left X coordinate
 * @param y Top-left Y coordinate
 * @param w Image width in pixels
 * @param h Image height in pixels
 */
void drawImage(const uint8_t *img, uint16_t x, uint16_t y,
               uint16_t w, uint16_t h)
{
    if (x >= width || y >= height) return;
    if (x + w - 1 >= width)  w = width  - x;
    if (y + h - 1 >= height) h = height - y;

    setAddrWindow(x, y, x + w - 1, y + h - 1);

    CS_A();
    DC_DATA();

    uint8_t linebuf[3 * 240];  /* Max line buffer for 240 pixels */
    uint32_t idx = 0;

    for (uint16_t row = 0; row < h; row++) {
        uint16_t pix = 0;
        while (pix < w) {
            uint16_t chunk = (w - pix);
            if (chunk > 80) chunk = 80;  /* 80 pixels per burst */

            uint16_t count = 0;
            for (uint16_t i = 0; i < chunk; i++) {
                uint8_t b1 = img[idx++];
                uint8_t b2 = img[idx++];
                uint16_t c = (b1 << 8) | b2;
                color565_to_rgb(c, &linebuf[count]);
                count += 3;
            }
            spi_send_multi(linebuf, count);
            pix += chunk;
        }
    }

    CS_D();
}

/* ============================================================================
 * Scrolling Functions
 * ============================================================================*/

/**
 * @brief Set the scroll area on the display
 * @param topFixedArea Height of fixed top area (in pixels)
 * @param bottomFixedArea Height of fixed bottom area (in pixels)
 */
void setScrollArea(uint16_t topFixedArea, uint16_t bottomFixedArea)
{
    uint16_t scrollArea = height - topFixedArea - bottomFixedArea;
    uint8_t data[6] = {
        topFixedArea >> 8,     topFixedArea & 0xFF,
        scrollArea   >> 8,     scrollArea   & 0xFF,
        bottomFixedArea >> 8,  bottomFixedArea & 0xFF
    };
    ILI9488_SendCommand(0x33);
    ILI9488_SendData_Multi(data, 6);
}

/**
 * @brief Scroll the display by specified pixels
 * @param pixels Number of pixels to scroll
 */
void scroll(uint16_t pixels)
{
    uint8_t data[2] = { pixels >> 8, pixels & 0xFF };
    ILI9488_SendCommand(0x37);
    ILI9488_SendData_Multi(data, 2);
}

/* ============================================================================
 * Line Drawing (Bresenham Algorithm)
 * ============================================================================*/

/**
 * @brief Internal line drawing using Bresenham algorithm
 */
static inline void swap_int16(int16_t *a, int16_t *b)
{
    int16_t t = *a; *a = *b; *b = t;
}

void writeLine(int16_t x0, int16_t y0, int16_t x1, int16_t y1, uint16_t color)
{
    int16_t steep = (abs(y1 - y0) > abs(x1 - x0));
    if (steep) {
        swap_int16(&x0, &y0);
        swap_int16(&x1, &y1);
    }
    if (x0 > x1) {
        swap_int16(&x0, &x1);
        swap_int16(&y0, &y1);
    }

    int16_t dx = x1 - x0;
    int16_t dy = abs(y1 - y0);
    int16_t err = dx / 2;
    int16_t ystep = (y0 < y1) ? 1 : -1;

    for (; x0 <= x1; x0++) {
        if (steep)
            drawPixel(y0, x0, color);
        else
            drawPixel(x0, y0, color);
        err -= dy;
        if (err < 0) {
            y0 += ystep;
            err += dx;
        }
    }
}

/**
 * @brief Draw a line between two points
 * @param x0 Start X coordinate
 * @param y0 Start Y coordinate
 * @param x1 End X coordinate
 * @param y1 End Y coordinate
 * @param color 16-bit RGB565 color
 */
void drawLine(int16_t x0, int16_t y0,
              int16_t x1, int16_t y1, uint16_t color)
{
    if (x0 == x1) {
        if (y0 > y1) swap_int16(&y0, &y1);
        drawFastVLine(x0, y0, y1 - y0 + 1, color);
    } else if (y0 == y1) {
        if (x0 > x1) swap_int16(&x0, &x1);
        drawFastHLine(x0, y0, x1 - x0 + 1, color);
    } else {
        writeLine(x0, y0, x1, y1, color);
    }
}

/* ============================================================================
 * Configuration Functions
 * ============================================================================*/

/**
 * @brief Set display rotation
 * @param r Rotation value (0-3): 0=0°, 1=90°, 2=180°, 3=270°
 */
void setRotation(uint8_t r)
{
    uint8_t rotation = r % 4;
    ILI9488_SendCommand(ILI9488_MADCTL);

    switch (rotation) {
    case 0:
        ILI9488_SendData(MADCTL_MX | MADCTL_BGR);
        width  = ILI9488_TFTWIDTH;
        height = ILI9488_TFTHEIGHT;
        break;
    case 1:
        ILI9488_SendData(MADCTL_MV | MADCTL_BGR);
        width  = ILI9488_TFTHEIGHT;
        height = ILI9488_TFTWIDTH;
        break;
    case 2:
        ILI9488_SendData(MADCTL_MY | MADCTL_BGR);
        width  = ILI9488_TFTWIDTH;
        height = ILI9488_TFTHEIGHT;
        break;
    case 3:
        ILI9488_SendData(MADCTL_MX | MADCTL_MY | MADCTL_MV | MADCTL_BGR);
        width  = ILI9488_TFTHEIGHT;
        height = ILI9488_TFTWIDTH;
        break;
    default:
        break;
    }
}

/**
 * @brief Invert display colors
 * @param i 1=invert on, 0=invert off
 */
void invertDisplay(uint8_t i)
{
    ILI9488_SendCommand(i ? ILI9488_INVON : ILI9488_INVOFF);
}

/**
 * @brief Convert RGB888 to RGB565
 * @param r Red (0-255)
 * @param g Green (0-255)
 * @param b Blue (0-255)
 * @return 16-bit RGB565 color value
 */
uint16_t color565(uint8_t r, uint8_t g, uint8_t b)
{
    return ((r & 0xF8) << 8) |
           ((g & 0xFC) << 3) |
           (b >> 3);
}