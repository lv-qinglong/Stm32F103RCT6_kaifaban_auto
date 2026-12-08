/*
 * STM32F103RCT6 linker script
 * Flash: 256KB @ 0x08000000
 * RAM:   48KB  @ 0x20000000
 * Last 2KB flash reserved for ComfortNest settings/log
 */

MEMORY
{
  FLASH (rx) : ORIGIN = 0x08000000, LENGTH = 254K
  CFG   (r)  : ORIGIN = 0x0803F800, LENGTH = 2K
  RAM   (rwx): ORIGIN = 0x20000000, LENGTH = 48K
}

ENTRY(Reset_Handler)

_estack = ORIGIN(RAM) + LENGTH(RAM);

SECTIONS
{
  .isr_vector :
  {
    KEEP(*(.isr_vector))
  } > FLASH

  .text :
  {
    *(.text*)
    *(.rodata*)
    KEEP(*(.init))
    KEEP(*(.fini))
    _etext = .;
  } > FLASH

  _sidata = LOADADDR(.data);

  .data :
  {
    _sdata = .;
    *(.data*)
    _edata = .;
  } > RAM AT> FLASH

  .bss :
  {
    _sbss = .;
    *(.bss*)
    *(COMMON)
    _ebss = .;
  } > RAM

  ._user_heap_stack :
  {
    . = ALIGN(8);
    PROVIDE(end = .);
    . = . + 0x400;
    . = ALIGN(8);
  } > RAM
}

__config_flash_start = ORIGIN(CFG);
__config_flash_end   = ORIGIN(CFG) + LENGTH(CFG);
