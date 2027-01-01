OUTPUT_FORMAT("elf64-x86-64", "elf64-x86-64", "elf64-x86-64")
OUTPUT_ARCH(i368:x86-64)

ENTRY(efi_entry)

SECTIONS
{
	. = 0;
	ImageBase = .;

	.eh_frame = {
		*(.eh_frame)
	}

	.text : ALIGN(16) {
		_text = .;
		*(.text)
		*(.text.*)
	}
	_etext = .;
	_text_size = _etext - _text;

	.reloc : ALIGN(4096) {
		KEEP(*(.reloc))
	}

	.data : ALIGN(4096) {
		_data = .;

		*(.data)
		*(.data.*)
		*(.sdata)
		*(.sbss)
		*(.scommon)
		*(.dynbss)
		*(.bss)
		*(.bss.*)
		*(COMMON)
		*(.rel.local)
	}
	_edata = .;
	_data_size = _edata - _etext;


}
