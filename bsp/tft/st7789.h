#ifndef ST7789_H
#define ST7789_H

#define TFT_SOFTWAVE_RESET() {tft_write_cmd(0x01); delay_ms(150);}
#define TFT_SET_MADCTL(x) {tft_write_cmd(0x36); tft_write_param((uint8_t *)&dir_param[x], 1);}
#define TFT_SET_COLUM(x1, x2) {tft_write_cmd(0x2A); tft_write_param((uint8_t[]){x1 >> 8, x1 & 0xFF, x2 >> 8, x2 & 0xFF}, 4);}
#define TFT_SET_ROW(y1, y2) {tft_write_cmd(0x2B); tft_write_param((uint8_t[]){y1 >> 8, y1 & 0xFF, y2 >> 8, y2 & 0xFF}, 4);}
#define TFT_SET_CURSOR(x, y) {tft_write_cmd(0x2A); tft_write_param((uint8_t[]){x >> 8, x & 0xFF}, 2); tft_write_cmd(0x2B); tft_write_param((uint8_t[]){y >> 8, y & 0xFF}, 2);}
#define TFT_WRITE_GRAM() tft_write_cmd(0x2C)

static const tft_init_t tft_init_table[] =
{
    /* Interface Pixel Format, 16bit/pixel (RGB565) */
    {0x3A, {0x05}, 1, 0},
    /* VCOM1 offset */
    {0xC5, {0x1A}, 1, 0},
    /* Porch Setting */
    {0xB2, {0x05, 0x05, 0x00, 0x33, 0x33}, 5, 0},
    /* Gate Control */
    {0xB7, {0x05}, 1, 0},
    /* VCOM Setting */
    {0xBB, {0x3F}, 1, 0},
    /* LCM Control */
    {0xC0, {0x2C}, 1, 0},
    /* VDV and VRH Command Enable */
    {0xC2, {0x01}, 1, 0},
    /* VRH Set */
    {0xC3, {0x0F}, 1, 0},
    /* VDV Set */
    {0xC4, {0x20}, 1, 0},
    /* Frame Rate Control */
    {0xC6, {0x01}, 1, 0},
    /* Power Control 1 */
    {0xD0, {0xA4, 0xA1}, 2, 0},
    /* Power Control */
    {0xE8, {0x03}, 1, 0},
    /* Equalize time control */
    {0xE9, {0x09, 0x09, 0x08}, 3, 0},
    /* Positive Gamma */
    {0xE0, {0xD0, 0x05, 0x09, 0x09, 0x08, 0x14, 0x28, 0x33, 0x3F, 0x07, 0x13, 0x14, 0x28, 0x30}, 14, 0},
    /* Negative Gamma */
    {0xE1, {0xD0, 0x05, 0x09, 0x09, 0x08, 0x03, 0x24, 0x32, 0x32, 0x3B, 0x14, 0x13, 0x28, 0x2F}, 14, 0},
    /* Display Inversion Off */
    {0x20, {0}, 0, 0},
    /* Sleep Out */
    {0x11, {0}, 0, 120},
    /* Display On */
    {0x29, {0}, 0, 0},

    {0, {0}, 0, 0xFF}
};

static const uint8_t dir_param[] = {0x00, 0x80, 0x40, 0xC0, 0x20, 0x60, 0xA0, 0xE0};

static const tft_win_t tft_cfg_table[] =
{
#if (TFT_WIDTH_NATIVE == 240 && TFT_HEIGHT_NATIVE == 320)
    {TFT_WIDTH_NATIVE, TFT_HEIGHT_NATIVE, 0, 0, 0 + TFT_WIDTH_NATIVE - 1, 0 + TFT_HEIGHT_NATIVE - 1},
    {TFT_WIDTH_NATIVE, TFT_HEIGHT_NATIVE, 0, 0, 0 + TFT_WIDTH_NATIVE - 1, 0 + TFT_HEIGHT_NATIVE - 1},
    {TFT_WIDTH_NATIVE, TFT_HEIGHT_NATIVE, 0, 0, 0 + TFT_WIDTH_NATIVE - 1, 0 + TFT_HEIGHT_NATIVE - 1},
    {TFT_WIDTH_NATIVE, TFT_HEIGHT_NATIVE, 0, 0, 0 + TFT_WIDTH_NATIVE - 1, 0 + TFT_HEIGHT_NATIVE - 1},
    {TFT_HEIGHT_NATIVE, TFT_WIDTH_NATIVE, 0, 0, 0 + TFT_HEIGHT_NATIVE - 1, 0 + TFT_WIDTH_NATIVE - 1},
    {TFT_HEIGHT_NATIVE, TFT_WIDTH_NATIVE, 0, 0, 0 + TFT_HEIGHT_NATIVE - 1, 0 + TFT_WIDTH_NATIVE - 1},
    {TFT_HEIGHT_NATIVE, TFT_WIDTH_NATIVE, 0, 0, 0 + TFT_HEIGHT_NATIVE - 1, 0 + TFT_WIDTH_NATIVE - 1},
    {TFT_HEIGHT_NATIVE, TFT_WIDTH_NATIVE, 0, 0, 0 + TFT_HEIGHT_NATIVE - 1, 0 + TFT_WIDTH_NATIVE - 1}
#endif
};

#endif
