OUTPUT_FORMAT("elf64-x86-64")
ENTRY(_start)

PHDRS
{
    text PT_LOAD FLAGS(5);  /* R + X */
    data PT_LOAD FLAGS(6);  /* R + W */
}

SECTIONS
{
	. = 0x100000;

	.text : ALIGN(16) {
		*(.text._start)
		*(.text)
		*(.text.*)
	} :text

	.rodata : ALIGN(16) {
		*(.rodata)
		*(.rodata.*)
	} :text

	. = ALIGN(0x1000);

	.data : {
		*(.data)
		*(.data.*)
	} :data

	.bss : ALIGN(16) {
		__bss_start = .;
		*(.bss)
		*(.bss.*)
		*(COMMON)
		__bss_end = .;
	} :data

	/DISCARD/ : {
		*(.comment)
		*(.note)
		*(.note.*)
		*(.eh_frame*)
	}
}
