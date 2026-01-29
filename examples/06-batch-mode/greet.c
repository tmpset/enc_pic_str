#include <stdio.h>
#include "pic_str.h"

void greet_user(void) {
    printf("%s", pic_str("Hello from greet.c!\n"));
    printf("%s", pic_str("This file contains greeting functionality.\n"));
}
