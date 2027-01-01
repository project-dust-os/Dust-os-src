// SPDX-License-Identifier: LicenseRef-Dust-OS-Proprietary
/*
 * Copyright (c) 2026 devennw. All Rights Reserved. Confidential.
 */

.globl _start

.text

_start:
	cli
	cld

	call kern_main

.loop:
	hlt
	jmp .loop

