    .section .init, "ax"
    .arm
    .global _start
_start:
    mov   r0, #0x04000000
    str   r0, [r0, #0x208]        @ IME = 0
    ldr   sp, =0x021F0000
    ldr   r0, =__bss_start
    ldr   r1, =__bss_end
    mov   r2, #0
1:  cmp   r0, r1
    strlo r2, [r0], #4
    blo   1b
    bl    main
2:  b     2b
    .pool
