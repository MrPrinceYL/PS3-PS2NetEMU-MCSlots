OUTPUT_FORMAT("elf64-powerpc")
OUTPUT_ARCH(powerpc:common64)
ENTRY(_start)
SECTIONS
{
	/* MCNE_BASE: in the zero tail of the text segment (0x2900AC..0x2FF940,
	 * nothing refers to it), below PS3-Headset-Output (0x2F0000..0x2FF940),
	 * up to MCNE_END in mc_netemu_patch.py */
	. = 0x2E0000;
	.text : { *(.text.start) *(.text .text.*) }
	.opd  : { *(.opd) }
	.rodata : { *(.rodata .rodata.*) }
	.toc  : { *(.toc .got) }
	.data : { *(.data .data.*) }
	.bss  : { *(.bss .bss.*) *(COMMON) }
	/DISCARD/ : { *(.comment) *(.note*) *(.eh_frame) }
}
