#ifndef FRAMEBUFFER_H
#define FRAMEBUFFER_H

#define FB_BLACK 0
#define FB_WHITE 15
#define FB_BLUE 1
#define FB_GREEN 2
#define FB_RED 4

void fb_write(unsigned short x, unsigned short y, char c, unsigned char fg, unsigned char bg);
void fb_move(unsigned short x, unsigned short y);
void fb_colour_set(unsigned char fg, unsigned char bg);
void fb_putc(char c);
void fb_backspace(void);
void fb_print(const char *s);
void fb_clear(void);
void fb_print_dec(int n);
void fb_print_hex(unsigned int n);

#endif