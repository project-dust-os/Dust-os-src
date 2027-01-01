# Boot Contract (D-1)

Status: **Draft** — proposed handoff contract, boot_info ABI version 1.0.
Decisions confirmed on 2026-12-24 are recorded in Section 9; the contract stays
Pending in [ARCHITECTURE.md](ARCHITECTURE.md) until the remaining items are
settled.

Date: 2026-12-23

Classification: Confidential

This document is the draft for decision D-1: the contract between the DUST-OS
UEFI boot application (`bootldr/`) and the kernel at the moment the loader
transfers control. It complements [ELD_FORMAT.md](ELD_FORMAT.md), which defines
the on-disk kernel image. A statement in this document marked *proposed* is a
default to review; the Open items section lists the choices still to confirm.

---

## 1. Scope

The contract covers:

- the CPU and register state when the kernel entry point is entered;
- the initial kernel stack;
- the in-memory layout and meaning of `boot_info`;
- ownership and lifetime of memory regions after handoff;
- the required ordering of the final `GetMemoryMap` and
  `ExitBootServices` calls.

The contract applies to x86-64 long mode and ELD format version 1 with identity
addressing (`vaddr == paddr`). The ELD loader is the last Boot Services user;
after `ExitBootServices` succeeds, no firmware Boot Services may be called.

## 2. Handoff sequence

The loader performs the handoff in this order:

1. Validate the complete ELD image, reserve the destination ranges for all
   kernel segments in the UEFI memory map, copy file-backed segment bytes, and
   zero every BSS tail.
2. Allocate and prepare the kernel stack.
3. Prepare `boot_info` and the normalized memory-map array in loader-owned
   memory that does not overlap the kernel image, kernel stack, ELD image, or
   other preserved regions.
4. Call `GetMemoryMap` for the final map after every allocation and reservation
   is complete. Convert that map into normalized `mem_desc` entries and fill
   `boot_info.mmap`.
5. Finish all `boot_info` fields and set flags to match what was actually done.
   Reserved fields must be zero.
6. If the UEFI watchdog is active, cancel it before the final map is taken
   (`SetWatchdogTimer(0)` is a Boot Services call and must occur before the
   final `GetMemoryMap`).
7. Use the final `MapKey` from step 4 to call
   `ExitBootServices(ImageHandle, map_key)` as the last Boot Services call.
   If it returns `EFI_INVALID_PARAMETER` because the map changed, refresh the
   map and `boot_info.mmap`, take the new key, and retry. Do not transfer
   control until it succeeds.
8. Clear maskable interrupts (`cli`) before the final `ExitBootServices` call.
   If firmware re-enables `IF` during the call, clear it again immediately after
   the call returns. Then jump to the ELD `entry` address with the register
   state in Section 3.

Once `ExitBootServices` has returned success, the loader must not call any Boot
Services function, must not return to firmware, and must not return from
`efi_main`. On failure before a successful `ExitBootServices`, the loader may
report an error through its already-initialized serial port and return the
failure status.

## 3. CPU entry state

At the jump to the kernel entry point:

| State | Contract |
| --- | --- |
| Mode | x86-64 long mode, ring 0 (CPL 0), 64-bit code |
| `RIP` | ELD header `entry`; canonical address inside an executable segment |
| `RSP` | `boot_info.kns.stack_top`; see Section 4.6 |
| `RDI` | Identity address of `boot_info`; equals `boot_info.pl.boot_info_addr` |
| `RSI`, `RDX`, `RCX`, `R8`–`R11` | Unspecified; the kernel must not rely on values |
| `RBX`, `RBP`, `R12`–`R15` | Unspecified; the kernel must not rely on values |
| `RFLAGS.IF` | 0 (maskable interrupts disabled) |
| `RFLAGS.DF` | 0 (string operations increment) |
| `RFLAGS.IOPL` | 0 |
| `CS` | Ring 0 64-bit code selector; selector value not fixed |
| `SS`, `DS`, `ES` | Valid ring 0 flat data selectors; selector values not fixed |
| `FS`, `GS` | Unspecified; kernel must initialize bases/selectors before use |
| Paging | Enabled: long mode with `CR0.PG`, `CR4.PAE`, `EFER.LME`, `EFER.LMA` set |
| `CR3` | Firmware page-table root; value not fixed |
| Address mapping | Identity mapping covers kernel segments, stack, `boot_info`, map, and flagged firmware data |
| GDT/IDT | Firmware/loader tables; kernel must install its own before relying on descriptor layout or enabling interrupts |
| FPU/SSE/AVX state | Not guaranteed; kernel must initialize before use |

The kernel entry point is jumped to; it is not called. There is no return
address on the stack, and the entry code must not return.

The GDT and IDT active at entry belong to firmware or to the loader's minimal
setup. The kernel must install its own GDT and IDT before it enables interrupts,
uses interrupt gates, or depends on selector values. No Dust-OS IDT handlers
exist at entry; maskable interrupts are disabled, and NMI/SMI are outside this
contract.

`CR0`, `CR4`, and `EFER` are only guaranteed to provide the long-mode/paging
bits listed above. The kernel must check CPUID and configure write protection,
NX support, SSE/AVX enable bits, and similar controls itself before depending
on them. The kernel must not assume that the firmware page tables enforce
per-segment R/W/X permissions.

The page tables referenced by `CR3` are firmware-owned and are not described by
`boot_info`. The kernel must create and load its own page tables before it
reuses any memory that may contain those firmware page tables. The loader does
not hand off page-table metadata in version 1.

## 4. Boot information

### 4.1 Layout

The layout is defined by `sys/bootinfo.h`:

- total size `BOOT_TOTAL_SIZE` = 288 bytes;
- alignment `BOOT_ALIGN` = 8 bytes;
- little-endian fields matching the x86-64 ABI;
- header magic `BOOT_MAGIC`, version major `BOOT_VERSION_MAJOR` (1) and minor
  `BOOT_VERSION_MINOR` (0);
- `header.header_size` = 64, `header.total_size` = 288;
- reserved bytes in the header and the 16-byte `tail` are zero.

The loader must zero the whole `boot_info` before filling fields so unused
fields never contain stale data. The kernel should validate magic, version,
header/total sizes, alignment, reserved flags, and memory-map bounds before
trusting the structure.

`boot_info` and the memory-map array it points to are read-only for the kernel
and must remain unchanged until the kernel has copied the information it
needs.

### 4.2 Header flags

Flags are honest observations of the handoff, not requests from the kernel.
The kernel must check a flag before using the corresponding data.

| Flag | Meaning when set | Version 1 handoff |
| --- | --- | --- |
| `BOOT_FLAG_IDENTITY_MAP` | All kernel-visible physical addresses handed over (segments, stack, `boot_info`, map, flagged firmware data) are mapped at the same virtual address | Must be set |
| `BOOT_FLAG_PAGING` | Paging is enabled at entry | Must be set on x86-64 long mode |
| `BOOT_FLAG_FRAMEBUFFER` | `boot_info.fb` contains a valid GOP mode | Set only when GOP succeeded |
| `BOOT_FLAG_RSDP` | `boot_info.fm_table.rsdp_addr` contains a discovered RSDP | Set only when found |
| `BOOT_FLAG_SMBIOS` | `boot_info.fm_table.smbios_addr` contains a discovered SMBIOS entry point | Set only when found |
| `BOOT_FLAG_CMDLINE` | `boot_info.pl.cmdline_addr`/`cmdline_len` are valid | Clear in version 1; unsupported |
| `BOOT_FLAG_INITRD` | `boot_info.pl.initrd_addr`/`initrd_size` are valid | Clear in version 1; unsupported |
| `BOOT_FLAG_MMAP_NORMALIZED` | `boot_info.mmap` is a normalized `mem_desc` array, not raw UEFI descriptors | Must be set when the map is present |
| `BOOT_FLAG_CHECKSUM` | A checksum is present in the header | Clear in version 1; `checksum` = 0 |
| Reserved bits | Undefined | Must be zero |

Flags not backed by real data must be clear, and their associated fields must
be zero. An unavailable optional feature (for example the framebuffer) does not
block handoff; the loader clears the flag and continues.

### 4.3 Memory map

After the final `GetMemoryMap` and normalizing conversion:

- `mmap.map_addr` is the identity address of the `mem_desc` array;
- `mmap.map_bytes` is `map_count * 32`;
- `mmap.map_count` is the descriptor count;
- `mmap.map_desc_size` is `BOOT_DESC_SIZE` (32);
- `mmap.map_version` is `BOOT_MMAP_VERSION` (1);
- `mmap.map_flags` claims `BOOT_MMAP_SORTED`, `BOOT_MMAP_MERGED`, or
  `BOOT_MMAP_NO_OVERLAP` only when the loader actually sorted, merged, or
  verified non-overlap. A plain translated map has `map_flags == 0`.

Each `mem_desc` contains `base`, `length`, normalized `type` from `mem_loader`,
`attributes`, and `reserved == 0`. `base + length` must never overflow. The map
reports the real firmware state after all loader allocations and reservations;
the loader must not fabricate `UsableMemory` for ranges it has reserved.

`BOOT_FLAG_MMAP_NORMALIZED` means only that raw UEFI descriptors were
translated into the normalized descriptor format. It does not imply sorting,
merging, or a specific allocation policy.

The normalized map is the authoritative ownership table after handoff. The
original UEFI `MapKey` is not part of `boot_info` and is not valid after
`ExitBootServices`.

### 4.4 Framebuffer

`boot_info.fb` is valid only when `BOOT_FLAG_FRAMEBUFFER` is set. When valid,
the loader fills the GOP mode's framebuffer address, size, width, height,
pitch, bits per pixel, pixel format, and channel masks as reported by GOP. When
the flag is clear, the structure is zero and the kernel must not touch it.
Framebuffer memory is owned by the kernel's video path and must not be treated
as general-purpose RAM.

### 4.5 Firmware tables

The loader reports firmware tables by physical identity address; it does not
parse ACPI tables beyond discovering the RSDP or copy them into a new
allocation.

- `BOOT_FLAG_RSDP`: `fm_table.rsdp_addr` is the physical RSDP address.
- `BOOT_FLAG_SMBIOS`: `fm_table.smbios_addr` is the physical SMBIOS entry point
  address.
- `fm_table.table_flags` records the loader's `BOOT_FW_*` discovery flags. It
  must agree with the corresponding `boot_info.header.flags` bits.

ACPI reclaimable/NVS memory and firmware table memory remain identified by the
normalized memory map. The kernel must parse or copy table data before reusing
or reclaiming those regions. The loader does not promise that firmware tables
survive if the loader overwrites their memory.

### 4.6 Kernel image and stack

`boot_info.kns` reports the loaded kernel and the initial stack:

- `kern_phys_base`: lowest segment `paddr`;
- `kern_phys_end`: highest `paddr + mem_size`;
- `kern_entry`: ELD header `entry`;
- `kern_size`: `kern_phys_end - kern_phys_base`;
- `stack_top`: one past the highest usable stack byte; initial `RSP`;
- `stack_size`: usable stack bytes.

The kernel stack range is `[stack_top - stack_size, stack_top)`, is writable
and identity mapped, and does not overlap kernel segments, `boot_info`, or the
memory map. `stack_top` is 16-byte aligned; the stack grows downward. The
loader allocates the initial stack before the final memory map, reports the
real range in `kns` and in the memory map, and provides at least 16 KiB. The
kernel may switch to its own stack later.

The kernel image is every ELD segment range reported by the ELD loader, including
file-backed bytes and zero-filled BSS. Kernel image and stack memory are reserved in the final UEFI map and reported
as normalized `ImageLoader`; no separate kernel-image memory type is required
for version 1. The kernel takes ownership at handoff and must reserve these
ranges in its own physical allocator rather than treating them as free memory.

### 4.7 Payload fields

In boot_info version 1.0:

- `pl.boot_info_addr` is the identity address of `boot_info`; it must equal
  `RDI` and `(uint64_t)&boot_info` as seen by the loader;
- `pl.cmdline_addr` and `pl.cmdline_len` are zero;
- `pl.initrd_flags`, `pl.initrd_addr`, and `pl.initrd_size` are zero;
- `pl.hhdm_offset` is zero; no higher-half direct map exists in this contract;
- `BOOT_FLAG_CMDLINE` and `BOOT_FLAG_INITRD` are clear.

## 5. Memory ownership after handoff

At handoff, every region in the final normalized map is under kernel
responsibility unless it is firmware-reserved. Ownership transfers when
`ExitBootServices` succeeds and the kernel entry is entered.

| Region | Created/reserved by | Final map class | Owner and lifetime after handoff |
| --- | --- | --- | --- |
| Kernel segments (code/data/rodata/BSS) | Loader reserves each ELD destination range, copies bytes, zeroes BSS | `ImageLoader` if reserved through loader allocations | Kernel; keep reserved in PMM until kernel records image extent |
| Initial kernel stack | Loader allocates before final map | `ImageLoader` (or firmware type actually assigned) | Kernel; may switch to another stack and reuse only after that |
| `boot_info` and normalized `mem_desc` array | Loader static data or loader-allocated pages | `ImageLoader` / `BootServices` as reported | Kernel may read/copy; storage becomes reclaimable after kernel copies it |
| Loader image, loader stack, temporary buffers, ELD file buffer | UEFI loader image and its allocations | `ImageLoader` | No loader state is live after jump; kernel may reclaim after preserving `boot_info`/map |
| Framebuffer | Firmware GOP | Firmware-reported type, not general usable RAM | Kernel video; never PMM free memory |
| ACPI reclaimable/NVS, SMBIOS tables | Firmware | `AcpiReclaimable`, `AcpiNvs`, or firmware-reported | Kernel; parse/copy before reclaiming or overwriting |
| Runtime Services code/data | Firmware | `RuntimeService` | Firmware runtime ownership; must not be overwritten |
| Boot Services code/data | Firmware | `BootServices` | Reclaimable by kernel after `ExitBootServices`; validate before reuse |
| Conventional memory | Firmware | `UsableMemory` | Kernel PMM may allocate after reserving kernel/stack/other live regions |
| MMIO, reserved, bad memory | Firmware | `Mmio`, `Reserved`, `BadMemory` | Not usable as RAM; access only through the owning driver |

The loader must reserve kernel destinations before copying and must not copy
into `Reserved`, `RuntimeService`, `BadMemory`, or ranges it did not reserve.
The kernel must not assume that the loader's old image, stack, page tables, or
buffers are free until it has validated and reserved the regions it still
needs.

## 6. Loader obligations

- Complete all ELD validation (header, segment table, segment ranges, entry,
  overlap with preserved regions) before writing segment bytes.
- Reserve kernel segment destinations and stack in firmware memory management,
  and ensure the final map reflects those reservations.
- Read the ELD image from `\sys\kernel.eld` relative to the boot application's
  device; do not hard-code `fs0:`.
- Build `boot_info` in zeroed memory, populate only fields supported by flags,
  and keep all reserved fields zero.
- Take the final memory map after all allocations/reservations and use its
  `MapKey` for `ExitBootServices`.
- Clear maskable interrupts before the final `ExitBootServices` call, keep
  `DF` clear, and never call Boot Services after successful
  `ExitBootServices`.
- Ensure `entry` is executable and identity mapped, and jump directly to it;
  do not return from the loader entry point.

## 7. Kernel obligations

- Treat `RDI` as the only defined argument register; do not rely on other
  registers or on a return address.
- Validate `boot_info` magic, version, sizes, flags, and memory-map bounds, and
  copy any data it needs before reusing loader-owned memory.
- Preserve the firmware page tables until its own page tables are loaded, then
  take over paging, GDT, IDT, and CPU feature configuration itself.
- Reserve kernel image, initial stack (until replaced), `boot_info`/map storage,
  framebuffer, and firmware tables as appropriate before adding memory to its
  physical allocator.
- Do not touch the framebuffer unless `BOOT_FLAG_FRAMEBUFFER` is set, and do not
  treat optional features as present when their flags are clear.

## 8. Versioning

`boot_info` currently carries `version_major` and `version_minor` in its
header. For this draft:

- a kernel must reject an unsupported major version;
- a version 1.0 loader sets exactly the flags defined in Section 4.2 and
  clears all reserved bits;
- adding new optional data requires a version change and a flag that makes the
  addition optional for older kernels;
- changing the meaning of an existing field, the entry register state, or a
  required rule is an incompatible contract change.

## 9. Decisions and open items

### Confirmed on 2026-12-24

1. **Entry argument register:** `boot_info` is passed in `RDI`; all other
   general-purpose registers are unspecified.
2. **Stack provisioning:** the loader allocates the initial stack, reports it
   in `kns.stack_top`/`kns.stack_size`, and provides at least 16 KiB. The
   kernel may switch to its own stack.
3. **Reservation model:** kernel image and stack are reserved through loader
   allocations and reported as normalized `ImageLoader`; no separate normalized
   memory type for kernel image memory is added for version 1.
4. **Identity/PAGING flags:** `BOOT_FLAG_IDENTITY_MAP` and
   `BOOT_FLAG_PAGING` are required at handoff. The current pre-handoff
   bootloader output does not set them yet; they must be set when the loader
   actually jumps to a kernel.
5. **Optional framebuffer:** GOP failure is non-fatal. The loader continues
   with `BOOT_FLAG_FRAMEBUFFER` clear and the framebuffer fields zeroed. The
   current bootloader still treats GOP failure as fatal and must be changed
   during loader implementation.
6. **boot_info versioning:** keep the existing major/minor scheme for now so
   current code that uses `BOOT_VERSION_MAJOR`/`BOOT_VERSION_MINOR` stays
   stable. Revisit later if there is a concrete reason to unify it with ELD's
   single version field.

### Still open

1. **Kernel link address:** keep absolute physical addresses chosen by the
   kernel linker script (`vaddr == paddr`) and let the loader validate and
   reserve them, rather than hard-coding an address in this contract.
2. **Paging ownership:** the loader leaves firmware page tables active and
   hands over no page-table metadata; the kernel must build its own page tables
   before reusing firmware page-table memory.
3. **Firmware table copying:** version 1 passes physical RSDP/SMBIOS addresses
   and leaves copying/parsing to the kernel; confirm that ACPI reclaim/NVS
   memory will not be reclaimed before kernel parsing.
4. **Unsupported payload fields:** keep command line, initrd, and
   `hhdm_offset` zero and unsupported in boot_info version 1; revisit together
   with higher-half boot and initrd support.
5. **Interrupt timing:** clear `IF` before the final `ExitBootServices` call,
   keep it clear through the jump, and retry with a refreshed map key if
   `ExitBootServices` returns `EFI_INVALID_PARAMETER`.

## 10. References

- [ELD_FORMAT.md](ELD_FORMAT.md)
- [ARCHITECTURE.md](ARCHITECTURE.md), Section 2 and D-1 in Section 10
- `sys/bootinfo.h`
- UEFI Specification: `GetMemoryMap`, `ExitBootServices`, memory types
- Intel 64 and IA-32 Architectures Software Developer's Manual, Volume 3
