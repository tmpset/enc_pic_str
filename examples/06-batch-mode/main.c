#include <stdio.h>
#include "pic_str.h"

// External functions from other files
extern void greet_user(void);
extern void show_info(void);

int main() {
    printf("%s", pic_str("=== Batch Mode Demo ===\n"));

    greet_user();
    show_info();

    printf("%s", pic_str("Program complete!\n"));

    return 0;
}
