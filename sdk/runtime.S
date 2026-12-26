# Stack probe the compiler calls before using more than one page of stack.
# rax = bytes wanted. Touches each page in order, changes only r10 and r11.
.intel_syntax noprefix
.text
.globl __chkstk
__chkstk:
    lea r10, [rsp + 8]
    mov r11, rax
1:  cmp r11, 4096
    jb 2f
    sub r10, 4096
    test byte ptr [r10], r10b
    sub r11, 4096
    jmp 1b
2:  sub r10, r11
    test byte ptr [r10], r10b
    ret
