#include "input.h"
#include "framebuffer.h"
#include "hardware_interrupt_enabler.h"

#define INPUT_BUFFER_SIZE 256


static volatile char input_buffer[INPUT_BUFFER_SIZE];
static volatile unsigned int head = 0;
static volatile unsigned int tail = 0;

void input_put(char c)
{
    unsigned int next = (head + 1) % INPUT_BUFFER_SIZE;

    if (next == tail) {
        return;
    }
    input_buffer[head] = c;
    head = next;
}

char getc(void)
{
    char c;

    for (;;) {
        disable_hardware_interrupts();
        if (head != tail) {
            c = input_buffer[tail];
            tail = (tail + 1) % INPUT_BUFFER_SIZE;
            enable_hardware_interrupts();
            return c;
        }

        __asm__ volatile ("sti; hlt");
    }
}

int readline(char *buf, int size)
{
    int len = 0;
    char c;

    if (size < 1) {
        return -1;
    }

    for (;;) {
        c = getc();

        if (c == '\n') {
            fb_putc('\n');
            buf[len] = '\0';
            return len;
        }
        if (c == '\b') {
            if (len > 0) {
                len--;
                fb_backspace();
            }
            continue;
        }
        if (len < size - 1) {
            buf[len++] = c;
            fb_putc(c);
        }

    }
}
