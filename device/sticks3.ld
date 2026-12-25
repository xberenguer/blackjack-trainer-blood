/* CPU0 APP at physical 0x10000. The resident loader maps 64 KiB pages.
 * 0x40378000 and 0x3fc88000 are aliases. Keep the first 32 KiB for IRAM.
 * The top SRAM, reserved for ROM, is excluded. Stack grows down. */
ENTRY(device_entry)
MEMORY {
  iram (rx)  : ORIGIN = 0x40378000, LENGTH = 32K
  dram (rw)  : ORIGIN = 0x3fc90000, LENGTH = 320K
  drom (r)   : ORIGIN = 0x3c000020, LENGTH = 0x27ffe0
  irom (rx)  : ORIGIN = 0x42280020, LENGTH = 0x37ffe0
}
SECTIONS {
  .flash.rodata : {
    KEEP(*(.appdesc))
    *(.rodata .rodata.* .srodata .srodata.* .gnu.linkonce.r.*)
    . = ALIGN(16);
    KEEP(*(.bank))
    . = ALIGN(4);
  } >drom
  .flash.text 0x42280020 : {
    *(.literal .literal.* .text .text.* .gnu.linkonce.t.* .gnu.linkonce.literal.*)
    . = ALIGN(16);
    /* Reserve prefetch space past the last instruction. */
    . += 16;
  } >irom
  .iram0.text : {
    KEEP(*(.vectors))
    *(.iram .iram.*)
    . = ALIGN(16);
  } >iram
  .dram0.data : {
    *(.data .data.* .sdata .sdata.* .gnu.linkonce.d.*)
    . = ALIGN(4);
  } >dram
  .bss (NOLOAD) : ALIGN(16) {
    __bss_start = .;
    *(.bss .bss.* .sbss .sbss.* .gnu.linkonce.b.* COMMON)
    . = ALIGN(16);
    __bss_end = .;
  } >dram
  __stack_top = ORIGIN(dram) + LENGTH(dram);
  ASSERT(__stack_top - __bss_end >= 65536, "Less than 64 KiB of stack available")
  ASSERT(ADDR(.flash.rodata) == 0x3c000020, "Invalid DROM alignment")
  ASSERT(ADDR(.flash.text) == 0x42280020, "Invalid IROM alignment")
  /DISCARD/ : { *(.eh_frame .eh_frame.* .comment .note*) }
}
