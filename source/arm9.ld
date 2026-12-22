ENTRY(_start)
MEMORY { RAM (rwx) : ORIGIN = 0x02000000, LENGTH = 0x1F0000 }
SECTIONS {
  .text : { *(.init) *(.text*) *(.rodata*) *(.data*) . = ALIGN(4); } > RAM
  .bss (NOLOAD) : { . = ALIGN(4); __bss_start = .; *(.bss*) *(COMMON) . = ALIGN(4); __bss_end = .; } > RAM
}
