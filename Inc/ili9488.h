/**
 * @file    ili9488.h
 * @brief   ILI9488 TFT LCD Driver (3.5" 320x480 SPI)
 * @version 1.0.0
 * @date    2026-05-24
 * @author  Seyed Reza Rasaei
 */

#ifndef INC_ILI9488_H_
#define INC_ILI9488_H_

#include <math.h>
#include <stdbool.h>
#include <stdlib.h>
#include <stdio.h>
#include <string.h>

#include "stm32g4xx_hal.h"
#include "main.h"
#include "lcd_colors.h"   /* ← تمام رنگ‌ها در این فایل تعریف شده‌اند */

extern SPI_HandleTypeDef hspi2;

/* ============================================================================
 * Hardware Control Macros
 * ============================================================================*/
#define RST_A()  HAL_GPIO_WritePin(LCD_RES_GPIO_Port, LCD_RES_Pin, GPIO_PIN_RESET)
#define RST_D()  HAL_GPIO_WritePin(LCD_RES_GPIO_Port, LCD_RES_Pin, GPIO_PIN_SET)
#define CS_A()   HAL_GPIO_WritePin(LCD_CS_GPIO_Port,  LCD_CS_Pin,  GPIO_PIN_RESET)
#define CS_D()   HAL_GPIO_WritePin(LCD_CS_GPIO_Port,  LCD_CS_Pin,  GPIO_PIN_SET)
#define DC_COMMAND() HAL_GPIO_WritePin(LCD_DC_GPIO_Port, LCD_DC_Pin, GPIO_PIN_RESET)
#define DC_DATA()    HAL_GPIO_WritePin(LCD_DC_GPIO_Port, LCD_DC_Pin, GPIO_PIN_SET)

/* ============================================================================
 * Display Dimensions
 * ============================================================================*/
#define ILI9488_TFTWIDTH   320U
#define ILI9488_TFTHEIGHT  480U
#define ILI9488_PIXEL_COUNT (ILI9488_TFTWIDTH * ILI9488_TFTHEIGHT)

/* ============================================================================
 * ILI9488 Command Set
 * ============================================================================*/
#define ILI9488_NOP         0x00U
#define ILI9488_SWRESET     0x01U
#define ILI9488_RDDID       0x04U
#define ILI9488_RDDST       0x09U

#define ILI9488_SLPIN       0x10U
#define ILI9488_SLPOUT      0x11U
#define ILI9488_PTLON       0x12U
#define ILI9488_NORON       0x13U

#define ILI9488_RDMODE      0x0AU
#define ILI9488_RDMADCTL    0x0BU
#define ILI9488_RDPIXFMT    0x0CU
#define ILI9488_RDIMGFMT    0x0DU
#define ILI9488_RDSELFDIAG  0x0FU

#define ILI9488_INVOFF      0x20U
#define ILI9488_INVON       0x21U
#define ILI9488_GAMMASET    0x26U
#define ILI9488_DISPOFF     0x28U
#define ILI9488_DISPON      0x29U

#define ILI9488_CASET       0x2AU
#define ILI9488_PASET       0x2BU
#define ILI9488_RAMWR       0x2CU
#define ILI9488_RAMRD       0x2EU

#define ILI9488_PTLAR       0x30U
#define ILI9488_MADCTL      0x36U
#define ILI9488_PIXFMT      0x3AU

#define ILI9488_FRMCTR1     0xB1U
#define ILI9488_FRMCTR2     0xB2U
#define ILI9488_FRMCTR3     0xB3U
#define ILI9488_INVCTR      0xB4U
#define ILI9488_DFUNCTR     0xB6U

#define ILI9488_PWCTR1      0xC0U
#define ILI9488_PWCTR2      0xC1U
#define ILI9488_PWCTR3      0xC2U
#define ILI9488_PWCTR4      0xC3U
#define ILI9488_PWCTR5      0xC4U
#define ILI9488_VMCTR1      0xC5U
#define ILI9488_VMCTR2      0xC7U

#define ILI9488_RDID1       0xDAU
#define ILI9488_RDID2       0xDBU
#define ILI9488_RDID3       0xDCU
#define ILI9488_RDID4       0xDDU

#define ILI9488_GMCTRP1     0xE0U
#define ILI9488_GMCTRN1     0xE1U

/* ============================================================================
 * MADCTL Register Bits
 * ============================================================================*/
#define MADCTL_MY   0x80U
#define MADCTL_MX   0x40U
#define MADCTL_MV   0x20U
#define MADCTL_ML   0x10U
#define MADCTL_RGB  0x00U
#define MADCTL_BGR  0x08U
#define MADCTL_MH   0x04U

/* ============================================================================
 * Utility Macros
 * ============================================================================*/
#define swap(a, b)  do { int16_t t = a; a = b; b = t; } while(0)
#define pgm_read_byte(addr) (*(const unsigned char *)(addr))
#define min(a,b)    (((a) < (b)) ? (a) : (b))

/* ============================================================================
 * NOTE: All color definitions (ILI9488_BLACK, ILI9488_WHITE, etc.)
 *       are defined in lcd_colors.h
 * ============================================================================*/

/* ============================================================================
 * Function Prototypes
 * ============================================================================*/

/* SPI Communication */
void ILI9488_SendCommand(uint8_t cmd);
void ILI9488_SendData(uint8_t data);
void ILI9488_SendData_Multi(uint8_t *buff, size_t buff_size);
void SendByte(uint8_t data);
void WaitLastData(void);

/* Initialization and Configuration */
void ILI9488_Init(void);
void setAddrWindow(uint16_t x0, uint16_t y0, uint16_t x1, uint16_t y1);
void setRotation(uint8_t r);
void invertDisplay(uint8_t i);
void setScrollArea(uint16_t topFixedArea, uint16_t bottomFixedArea);
void scroll(uint16_t pixels);

/* Drawing Primitives */
void drawPixel(int16_t x, int16_t y, uint16_t color);
void drawFastVLine(int16_t x, int16_t y, int16_t h, uint16_t color);
void drawFastHLine(int16_t x, int16_t y, int16_t w, uint16_t color);
void drawLine(int16_t x0, int16_t y0, int16_t x1, int16_t y1, uint16_t color);
void writeLine(int16_t x0, int16_t y0, int16_t x1, int16_t y1, uint16_t color);
void fillRect(int16_t x, int16_t y, int16_t w, int16_t h, uint16_t color);
void fillScreen(uint16_t color);

/* Color Conversion */
uint16_t color565(uint8_t r, uint8_t g, uint8_t b);
void write16BitColor(uint16_t color);

/* Text Rendering */
void drawChar(int16_t x, int16_t y, unsigned char c, uint16_t color, uint16_t bg, uint8_t size);
void drawString(int16_t x, int16_t y, const char *str, uint16_t color, uint16_t bg, uint8_t size);
void ILI9488_printText(char text[], int16_t x, int16_t y, uint16_t color, uint16_t bg, uint8_t size);

/* Image and Color Buffer */
void pushColor(uint16_t color);
void pushColors(uint16_t *data, uint8_t len, uint8_t first);
void drawImage(const uint8_t *img, uint16_t x, uint16_t y, uint16_t w, uint16_t h);

/* Debug */
void testLines(uint8_t color);

#endif /* INC_ILI9488_H_ */