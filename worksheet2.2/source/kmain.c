#include "framebuffer.h"
#include "interrupts.h"
#include "hardware_interrupt_enabler.h"
#include "terminal.h"

int sum_of_three(int arg1, int arg2, int arg3) {
    return arg1 + arg2 + arg3;
}

int max(int a, int b) {
    if (a > b) return a;
    return b;
}

int min(int a, int b) {
    if (a < b) return a;
    return b;
}

int kmain(void) {
    int a = sum_of_three(1, 2, 3);
    int b = max(9, 7);
    int c = min(3, 5);

    fb_clear();
    fb_print("Framebuffer test\n");

    fb_colour_set(FB_GREEN, FB_BLACK);
    fb_print("sum = ");   fb_print_dec(a);
    fb_print("  max = "); fb_print_dec(b);
    fb_print("  min = "); fb_print_dec(c);
    fb_putc('\n');

    fb_colour_set(FB_WHITE, FB_BLACK);
    fb_putc('\n');

    interrupts_install_idt();
    enable_hardware_interrupts();
    terminal_run();

    return 0;
}
