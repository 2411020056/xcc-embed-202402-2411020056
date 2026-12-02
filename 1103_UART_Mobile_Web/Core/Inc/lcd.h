#ifndef LCD_H
#define LCD_H
#include <stdint.h>
#define WHITE 0xffff
#define BLUE 0x001f
#define RED 0xf800
#define GREEN 0x07e0
extern volatile uint16_t lcd_id;
void LCD_Init(void);
void LCD_Fill(unsigned x,unsigned y,unsigned w,unsigned h,uint16_t color);
void LCD_Text(unsigned x,unsigned y,const char *s,unsigned height,uint16_t fg,uint16_t bg);
#endif
