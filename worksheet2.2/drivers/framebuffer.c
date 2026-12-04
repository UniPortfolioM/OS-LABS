#include "framebuffer.h"
#include "io.h"

#define FB_ADDRESS 0x000B8000
#define FB_COL 80
#define FB_COM_PORT 0x3D4
#define FB_DATA_PORT 0x3D5
#define FB_HIGH_BYTE_COM 14
#define FB_LOW_BYTE_COM 15
#define FB_ROWS 25

void fb_write(unsigned short x, unsigned short y, char c, unsigned char fg, unsigned char bg)
{
    volatile unsigned short *fb = (volatile unsigned short *) FB_ADDRESS;
    unsigned short index = y * FB_COL + x;
    unsigned char colour = (bg << 4) | (fg & 0x0f);
    fb[index] = (colour << 8) | (unsigned char) c;
}

void fb_move(unsigned short x, unsigned short y)
{
    unsigned short pos = y * FB_COL + x;
    outb(FB_COM_PORT, FB_HIGH_BYTE_COM);
    outb(FB_DATA_PORT, (pos >> 8 & 0x00FF));
    outb(FB_COM_PORT, FB_LOW_BYTE_COM);
    outb(FB_DATA_PORT, pos & 0x00FF);
}

static unsigned short cursor_x = 0, cursor_y = 0;
static unsigned char cur_fg = FB_WHITE, cur_bg = FB_BLACK;

void fb_colour_set(unsigned char fg, unsigned char bg)
{
    cur_fg = fg;
    cur_bg = bg;
}

static void fb_scroll(void)
{
    volatile unsigned short *fb = (volatile unsigned short *) FB_ADDRESS;
    unsigned short i;
    unsigned char colour = (cur_bg << 4) | (cur_fg & 0x0f);

    for (i = 0; i < (FB_ROWS - 1) * FB_COL; i++)
        fb[i] = fb[i + FB_COL];
    for (i = 0; i < FB_COL; i++)
        fb[(FB_ROWS - 1) * FB_COL + i] = (colour << 8) | ' ';
}

void fb_putc(char c)
{
    if (c == '\n') {
        cursor_x = 0;
        cursor_y++;
    } else {
        fb_write(cursor_x, cursor_y, c, cur_fg, cur_bg);
        cursor_x++;
        if (cursor_x >= FB_COL) {
            cursor_x = 0;
            cursor_y++;
        }
    }
    if (cursor_y >= FB_ROWS) {
        fb_scroll();
        cursor_y = FB_ROWS - 1;
    }
    fb_move(cursor_x, cursor_y);
}

void fb_backspace(void)
{
    if (cursor_x > 0) {
        cursor_x--;
    } else if (cursor_y > 0) {
        cursor_y--;
        cursor_x = FB_COL - 1;
    } else {
        return;
    }
    fb_write(cursor_x, cursor_y, ' ', cur_fg, cur_bg);
    fb_move(cursor_x, cursor_y);
}

void fb_print(const char *s)
{
    while (*s)
        fb_putc(*s++);
}

void fb_clear(void)
{
    unsigned short x, y;
    for (y = 0; y < FB_ROWS; y++)
        for (x = 0; x < FB_COL; x++)
            fb_write(x, y, ' ', cur_fg, cur_bg);
    cursor_x = 0;
    cursor_y = 0;
    fb_move(0, 0);
}

void fb_print_dec(int n)
{
    char buf[11];
    int i = 0;
    unsigned int u;

    if (n < 0) {
        fb_putc('-');
        u = -(unsigned int) n;
    } else {
        u = n;
    }
    if (u == 0) {
        fb_putc('0');
        return;
    }
    while (u > 0) {
        buf[i++] = '0' + (u % 10);
        u /= 10;
    }
    while (i > 0)
        fb_putc(buf[--i]);
}

void fb_print_hex(unsigned int n)
{
    static const char *digits = "0123456789ABCDEF";
    int shift;

    fb_print("0x");
    for (shift = 28; shift >= 0; shift -= 4)
        fb_putc(digits[(n >> shift) & 0xF]);
}