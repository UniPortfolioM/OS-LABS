#include <stdio.h>

/* Declare the external assembly main function */
extern int asm_main(void);

int main(void) {
    int ret_code;
    
    /* Call the assembly code entry point */
    ret_code = asm_main();
    
    return ret_code;
}