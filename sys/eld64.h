// SPDX-License-Identifier: LicenseRef-Dust-OS-Proprietary
/*
 * Copyright (c) 2026 devennw. All rights reserved. Confidential.
 */

#ifndef _ELD64_H
#define _ELD64_H

#include <stdint.h>
#include <stddef.h>

#define EI_IDENT 8

typedef struct {
	unsigned char ident[EI_IDENT]; /* File Identification */
	uint32_t version; /* Eld format version */
	uint32_t hdr_size;
	uint32_t flags;
	uint16_t kind;
	uint16_t arch;
	uint64_t entry;
	uint32_t segment_count;
	uint32_t segment_table_offset;
	uint64_t image_size;
	uint32_t checksum;
	uint32_t reserved0;
	uint64_t reserved1;
} Eld64_hdr;

#define ELD_HEADER_SIZE 64
#define ELD_SEGMENT_SIZE 64
#define ELD_MAX_SEGMENTS 64
#define ELD_VERSION 1
#define ELD_KIND_EXEC 1
#define ELD_ARCH_X86_64 1

typedef struct {
	uint32_t flags; /* sg_flags: Bit 0 read, Bit 1 write,
			 * Bit 2 execute, Bit 3-31 must be 0 */
	uint32_t reserved0;
	uint64_t file_offset; /* offset of segment data in the image */
	uint64_t file_size; /* Number of bytes stored in the image */
	uint64_t vaddr; /* link-time virtual address */
	uint64_t paddr; /* physical load address */
	uint64_t mem_size; /* size of the segment in memory, including zero-filled tail */
	uint64_t attribute; /* required alignment; 0 or 1 means no requirement */
	uint64_t reserved1;
} Eld64_seg;

#define ELD_SEG_R 0x1
#define ELD_SEG_W 0x2
#define ELD_SEG_X 0x4
#define ELD_SEG_RWX 0x7

#endif
