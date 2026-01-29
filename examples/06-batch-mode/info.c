#include <stdio.h>
#include "pic_str.h"

void show_info(void) {
    printf("%s", pic_str("Information from info.c:\n"));
    printf("%s", pic_str("  - Multiple files processed in batch mode\n"));
    printf("%s", pic_str("  - All strings are obfuscated\n"));
    printf("%s", pic_str("  - Compiled together into one binary\n"));
}
