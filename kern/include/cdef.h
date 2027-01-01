// SPDX-License-Identifier: LicenseRef-Dust-OS-Proprietary
/*
 * Copyright (c) 2026 devennw. All Rights Reserved. Confidential.
 */

#ifndef _KERN_DEFS_H
#define _KERN_DEFS_H

#include <stdint.h>
#include <stddef.h>

/* ====== data type for module of kernel ====== */
typedef uint64_t daddr_t; // Disk address
typedef uint8_t *caddr_t; // core address
typedef uint32_t fflags_t; // file flags
typedef uint32_t ino_t;
typedef uint32_t times_t;
typedef uint32_t label_t[8];
typedef uint32_t dev_t;
typedef uint64_t off_t;
typedef uint64_t nlink_t; // link count
typedef int64_t key_t; // IPC key to access user_mode and kernel_mode
typedef uint16_t mode_t; // premission
typedef uint32_t accmode_t; // access premission
typedef uint32_t spinlock_t;
typedef uint64_t rlim_t; /* resource limit - intentionally
			  * signed, because of legacy code
			  * that uses -1 for RLIM_INFINITY */
typedef int64_t id_t; // can hold a gid_t, pid_t, or uid_t
typedef uint32_t gid_t;
typedef int32_t pid_t; // process [group]
typedef uint32_t uid_t;

struct list_head {
	struct list_head *next, *prev;
	struct list_node *first;
};

struct list_node {
	struct list_head *next, *prev;
};

struct ustat {
	daddr_t f_free;
#ifdef CONFIG_ARCH_32_F_INODE_USTAT
	uint32_t f_inode;
#else
	uint64_t f_inode;
#endif
	int8_t f_name[6];
	int8_t f_pack[6];
};

struct callback_head {
	struct callback_head *next;
	void (*func)(struct callback_head *head);
} __attribute__((aligned(sizeof(void *))));

#endif // _KERN_DEF_H
