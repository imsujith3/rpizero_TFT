#ifndef TFT_H
#define TFT_H

#include <stdint.h>

/*display size*/
#define TFT_WIDTH  128
#define TFT_HEIGHT 160

/* Colours RGB565 */
#define BLACK 0x0000
#define WHITE 0xFFFF
#define RED   0xF800
#define GREEN 0x07E0
#define BLUE  0x001F
#define YELLOW 0xFFE0
void tft_init(void);
void tft_fill(unsigned short color);
void tft_draw_pixel(uint16_t x,uint16_t y,uint16_t colour);
void tft_draw_char(uint16_t x,uint16_t y,char c, uint16_t colur);
void tft_draw_string(uint16_t x,uint16_t y,const char *s, uint16_t color);


#endif

