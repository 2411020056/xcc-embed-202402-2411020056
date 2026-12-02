/* Board NE4/A6 bus adapted from existing ILI9341 classroom project. */
#include "main.h"
#include "lcd.h"
#include "lcdfont.h"
#define REG (*(volatile uint16_t *)0x6c000000u)
#define DAT (*(volatile uint16_t *)0x6c000080u)
volatile uint16_t lcd_id;
static void cmd(uint8_t x){REG=x;}
static void data(uint16_t x){DAT=x;}
static const uint8_t panel_init_tab[] = {
  0xCF, 3, 0x00, 0xC1, 0x30,
  0xED, 4, 0x64, 0x03, 0x12, 0x81,
  0xE8, 3, 0x85, 0x10, 0x7A,
  0xCB, 5, 0x39, 0x2C, 0x00, 0x34, 0x02,
  0xF7, 1, 0x20,
  0xEA, 2, 0x00, 0x00,
  0xC0, 1, 0x1B,
  0xC1, 1, 0x01,
  0xC5, 2, 0x30, 0x30,
  0xC7, 1, 0xB7,
  0x36, 1, 0x48,           /* MADCTL: 显存扫描方向 */
  0x3A, 1, 0x55,           /* COLMOD: 16 位/像素 RGB565 */
  0xB1, 2, 0x00, 0x1B,
  0xB6, 4, 0x0A, 0x82, 0x27, 0x00,
  0xF2, 1, 0x00,
  0x26, 1, 0x01,
  0xE0, 15, 0x0F, 0x31, 0x2B, 0x0C, 0x0E, 0x08, 0x4E, 0xF1,
        0x37, 0x07, 0x10, 0x03, 0x0E, 0x09, 0x00,
  0xE1, 15, 0x00, 0x0E, 0x14, 0x03, 0x11, 0x07, 0x31, 0xC1,
        0x48, 0x08, 0x0F, 0x0C, 0x31, 0x36, 0x0F,
};
void LCD_Init(void){
 HAL_Delay(50);cmd(0xd3);(void)DAT;(void)DAT;
 uint16_t hi=DAT;uint16_t lo=DAT;lcd_id=(hi<<8)|(lo&255);
 cmd(0x01);HAL_Delay(150);
 for(unsigned i=0;i<sizeof panel_init_tab;){uint8_t c=panel_init_tab[i++],n=panel_init_tab[i++];cmd(c);while(n--)data(panel_init_tab[i++]);}
 cmd(0x36);data(0x28);cmd(0x11);HAL_Delay(120);cmd(0x29);HAL_Delay(20);
}
static void window(unsigned x,unsigned y,unsigned w,unsigned h){
 cmd(0x2a);data(x>>8);data(x&255);data((x+w-1)>>8);data((x+w-1)&255);
 cmd(0x2b);data(y>>8);data(y&255);data((y+h-1)>>8);data((y+h-1)&255);cmd(0x2c);
}
void LCD_Fill(unsigned x,unsigned y,unsigned w,unsigned h,uint16_t c){
 if(!w||!h||x>=320||y>=240)return;
 if(x+w>320)w=320-x;
 if(y+h>240)h=240-y;
 window(x,y,w,h);for(unsigned n=w*h;n;n--)data(c);
}
void LCD_Text(unsigned x,unsigned y,const char *s,unsigned h,uint16_t fg,uint16_t bg){
 unsigned w=h/2;
 while(*s && x+w<=320 && y+h<=240){unsigned c=(unsigned char)*s++;if(c<32||c>126)c=63;
  const uint16_t *rows=h==32?font32[c-32]:h==24?font24[c-32]:font16[c-32];
  window(x,y,w,h);for(unsigned py=0;py<h;++py)for(unsigned px=0;px<w;++px)data((rows[py]&(1u<<px))?fg:bg);
  x+=w;
 }
}
