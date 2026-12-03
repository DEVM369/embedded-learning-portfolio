ENTRY(Reset_Handler)
MEMORY {
    FLASH (rx) : ORIGIN = 0x08000000, LENGTH = 1024K
    RAM (rwx) : ORIGIN = 0x20000000, LENGTH = 128K
}
_stack_top = ORIGIN(RAM) + LENGTH(RAM);
SECTIONS {
    .vectors : { KEEP(*(.vectors)) } > FLASH
    .text : { *(.text*) *(.rodata*) . = ALIGN(4); } > FLASH
    .ARM.exidx : { *(.ARM.exidx*) } > FLASH
    .data : { . = ALIGN(4); _data_begin = .; *(.data*) . = ALIGN(4); _data_end = .; } > RAM AT>FLASH
    _data_rom = LOADADDR(.data);
    .bss (NOLOAD) : { . = ALIGN(4); _bss_begin = .; *(.bss*) *(COMMON) . = ALIGN(4); _bss_end = .; } > RAM
    ASSERT(_bss_end + 4096 <= _stack_top, "RAM exhausted")
}
