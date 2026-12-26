/* The game owns the machine: everything sits at fixed addresses in chip RAM. */
ENTRY(_start)
SECTIONS
{
  . = 0x1000;
  .text : { *(.start) *(.text .text.*) *(.rodata .rodata.*) }
  . = ALIGN(4);
  .data : { *(.data .data.*) . = ALIGN(4); }
  _image_end = .;
  .bss (NOLOAD) : { _bss_start = .; *(.bss .bss.* COMMON) . = ALIGN(4); _bss_end = .; }
  ASSERT(_bss_end <= 0x7f000, "does not fit in 512 KB of chip RAM")
  /DISCARD/ : { *(.note*) *(.comment) *(.eh_frame*) *(.gnu*) }
}
