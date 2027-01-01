#ifndef _EFI_BOOT_H
#define _EFI_BOOT_H

#if defined(__x86_64__) || defined(__amd64__) || defined(_M_X64)
#include "amd64/efibind.h"
#include "amd64/setjmp_amd64.h"
#endif

// including all of header file from uefi bootloader
#include "efidef.h"
#include "efifs.h"
#include "efigpt.h"
#include "efiui.h"
#include "eficompiler.h"

#endif // _EFI_BOOT_H
