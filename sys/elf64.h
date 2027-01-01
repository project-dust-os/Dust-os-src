// SPDX-License-Identifier: LicenseRef-Dust-OS-Proprietary
/*
 * Copyright (c) 2026 devennw. All Rights Reserved. Confidential.
 */

#ifndef _ELF64_H_
#define _ELF64_H_ 1

#include <stdint.h>

#define ELFCLASS64 2 /* Check ident[4] */
#define ELFDATA2LSB 1 /* Check little-endian */
#define EV_CURRENT 1 /* Check version elf */
#define ET_EXEC 2 /* Check e_type */
#define EM_X86_64 62 /* Check e_machine */
#define PT_LOAD 1 /* Section loaded by elf */
#define PT_DYNAMIC 2 /* Must be rejected */
#define PT_INTERP 3 /* Must be rejected */
#define PT_TLS 7 /* Must be rejected */
#define PF_X 1 /* Flag execute elf */
#define PF_W 2 /* Flag write elf */
#define PF_R 4 /* Flag read elf */

#define EI_CLASS 4
#define EI_DATA 5
#define EI_VERSION 6
#define EI_NIDENT 16

// ELF header
typedef struct {
	unsigned char e_ident[EI_NIDENT]; /* File identification. */
	uint16_t e_type; /* File type. */
	uint16_t e_machine; /* Machine architecture. */
	uint32_t e_version; /* ELF format version. */
	uint64_t e_entry; /* Entry point. */
	uint64_t e_phoff; /* Program header file offset. */
	uint64_t e_shoff; /* Section header file offset. */
	uint32_t e_flags; /* Architecture-specific flags. */
	uint16_t e_ehsize; /* Size of ELF header in bytes. */
	uint16_t e_phentsize; /* Size of program header entry. */
	uint16_t e_phnum; /* Number of program header entries. */
	uint16_t e_shentsize; /* Size of section header entry. */
	uint16_t e_shnum; /* Number of section header entries. */
	uint16_t e_shstrndx; /* Section name strings section. */
} Elf64_hdr;

// Shared object information, found in SHT_MIPS_LIBLIST.
typedef struct {
	uint32_t l_name; /* The name of a shared object. */
	uint32_t l_time_stamp; /* 64-bit timestamp. */
	uint32_t l_checksum; /* Checksum of visible symbols, sizes. */
	uint32_t l_version; /* Interface version string index. */
	uint32_t l_flags; /* Flags (LL_*). */
} Elf64_lib;

// Section header
typedef struct {
	uint32_t s_name; /* Section name (index into the
		          * section header string table). */
	uint32_t s_type; /* Section type. */
	uint64_t s_flags; /* Section flags. */
	uint64_t s_addr; /* Address in memory image. */
	uint64_t s_offset; /* Offset in file. */
	uint64_t s_size; /* Size in bytes. */
	uint32_t s_link; /* Index of a related section. */
	uint32_t s_info; /* Depends on section type. */
	uint64_t s_addralign; /* Alignment in bytes. */
	uint64_t s_entsize; /* Size of each entry in section. */
} Elf64_sect;

// Program header
typedef struct {
	uint32_t p_type; /* Entry type. */
	uint32_t p_flags; /* Access permission flags. */
	uint64_t p_offset; /* File offset of contents. */
	uint64_t p_vaddr; /* Virtual address in memory image. */
	uint64_t p_paddr; /* Physical address (not used). */
	uint64_t p_filesz; /* Size of contents in file. */
	uint64_t p_memsz; /* Size of contents in memory. */
	uint64_t p_align; /* Alignment in memory and file. */
} Elf64_prog;

#endif /* !_SYS_ELF64_H_ */
