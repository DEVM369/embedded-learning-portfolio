.syntax unified
.cpu cortex-m4
.thumb
.section .vectors,"a",%progbits
.word _stack_top, Reset_Handler
.rept 13
.word Default_Handler
.endr
.word SysTick_Handler
.rept 38
.word Default_Handler
.endr
.word USART2_IRQHandler
.rept 43
.word Default_Handler
.endr

.section .text.Reset_Handler,"ax",%progbits
.global Reset_Handler
.thumb_func
Reset_Handler:
    ldr r0, =_data_rom
    ldr r1, =_data_begin
    ldr r2, =_data_end
1:  cmp r1, r2
    bhs 2f
    ldr r3, [r0], #4
    str r3, [r1], #4
    b 1b
2:  ldr r1, =_bss_begin
    ldr r2, =_bss_end
    movs r3, #0
3:  cmp r1, r2
    bhs 4f
    str r3, [r1], #4
    b 3b
4:  bl main
.global Default_Handler
.thumb_func
Default_Handler:
    b Default_Handler
.section .note.GNU-stack,"",%progbits
