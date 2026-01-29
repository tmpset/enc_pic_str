# GNU AS (AT&T syntax) - Minimal PE with 100KB .text section and int3
# This creates a freestanding executable that doesn't link with msvcrt
# Save this as: minimal.s
    .section .text
    .globl _mainCRTStartup

_mainCRTStartup:
    int3                    # First instruction - breakpoint (0xCC)
    ret

    # Pad the rest of the 100KB section with ret instructions
    # 100KB = 0x19000 = 102400 bytes, minus 2 bytes for int3 and ret
    # ret instruction is 0xC3
    .fill 3023980, 1, 0xC3
