// SPDX-License-Identifier: LicenseRef-Dust-OS-Proprietary
/*
 * Copyright (c) 2026 devennw. All Rights Reserved. Confidential.
 */

#include <stdint.h>
#include <stddef.h>
#include <sys/bootinfo.h>
#include <include/cdef.h>
#include <include/errno.h>

#define UART_INIT 0x3FD
#define SERIAL_COM1 0x3F8
#define UART_BYTE 0x20U

static inline void output(uint16_t port, uint8_t val)
{
	__asm__ volatile("outb %0, %1" : : "a"(val), "Nd"(port));
}

static inline uint8_t input(uint16_t port)
{
	uint8_t val;

	__asm__ volatile("inb %1, %0" : "=a"(val) : "Nd"(port));

	return val;
}

static void serial_putc(char chr)
{
	while ((input(UART_INIT) & UART_BYTE) == 0U) {
	}
	output(SERIAL_COM1, (uint8_t)chr);
}

static void serial_write(const char *txt)
{
	while (*txt != '\0') {
		serial_putc(*txt);
		txt++;
	}
}

void kern_main(void)
{
	serial_write("kernel entered \r\n");

	for (;;) {
		__asm__ volatile("hlt");
	}
}
