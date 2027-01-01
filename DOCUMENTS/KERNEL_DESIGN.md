# Kernel Design Notes

Status: **Draft** — proposed kernel direction recorded for discussion; it is not
yet a settled decision in [ARCHITECTURE.md](ARCHITECTURE.md).

Date: 2026-12-26

Classification: Confidential

These notes capture the kernel direction discussed after the initial boot
milestone: a modular monolithic kernel with runtime-loadable modules, a
thread/task scheduler, and a portable core with per-architecture backends. The
current bring-up work stays focused on producing a valid kernel ELF and proving
the loader handoff before any of these subsystems are implemented.

## 1. Kernel model: modular monolithic

- The kernel runs in ring 0 with the core services in kernel space: memory
  management, scheduler, interrupt handling, IPC, and module management.
- "Semi-modular" means kernel modules can be loaded and unloaded at runtime.
  This is a modular monolithic kernel, not a microkernel or a user-space server
  architecture.
- Modules run in kernel space. A buggy module can still corrupt the kernel;
  module loading is not a security or fault-isolation boundary.
- The first module framework should link modules into the kernel image
  (built-in modules). Runtime load/unload comes later, after the kernel has
  the memory and lifecycle machinery needed to make it safe.

[ARCHITECTURE.md](ARCHITECTURE.md), Section 1, currently describes a hybrid
direction with a monolithic core and narrow interfaces intended to allow some
components to move into user space later. This note proposes replacing that
direction with modular monolithic. The "monolithic first" part is compatible;
the user-space-server aspiration is not part of this proposal.

## 2. Execution model: threads and tasks

- The scheduler schedules threads (tasks), not raw CPU instructions.
- A process is an address space and resource container; threads share the
  process address space and are the unit the scheduler runs. The exact object
  model is still open.
- Preemptive scheduling will need a timer interrupt, per-thread kernel stacks,
  and context switching. One kernel stack per thread is the intended model;
  the x86-64 red zone remains disabled globally.
- Splitting a large workload into smaller tasks is a scheduler/concurrency
  experiment, not an instruction-decoding mechanism. It can improve
  parallelism and responsiveness in some workloads, but it also adds context
  switch and scheduling overhead. It does not automatically save power.

### 2.1 What the kernel does not do

The kernel does not translate CISC instructions into RISC micro-operations.
Modern x86 CPUs decode complex instructions into internal micro-operations in
hardware; the kernel cannot change the instruction set of the CPU it runs on.
Software binary translation or emulation (for example, running one ISA on
another through a JIT or emulator) is a separate research project, not part of
the scheduler or the early kernel.

Power management is separate from task splitting. Idle states, tickless
timers, frequency/voltage scaling, core affinity, and heterogeneous-core
scheduling are future features that depend on hardware and must be measured.

## 3. Portability: machine-independent core, per-architecture builds

The intended model is similar to FreeBSD's split between machine-independent
kernel code and machine-dependent architecture code:

- one source tree;
- a portable core for memory management, scheduling, IPC, and module
  management;
- a separate `arch/<arch>/` backend for entry, page tables, interrupts,
  context switch, CPU features, timers, and architecture-specific boot state;
- one build per target architecture, not one universal binary that runs on all
  CPUs.

Each architecture's entry code should establish its required CPU state and then
call a common kernel entry function receiving `boot_info *`. Architecture
details must not leak into portable core code.

x86-64 remains the first target. The current decision D-2
in [ARCHITECTURE.md](ARCHITECTURE.md) is x86-64 only. Additional ports such as
ARM64 or RISC-V are future work and each requires its own entry code, linker
script, boot contract details, loader support, and ELD architecture value.

ELD format version 1 is x86-64 only. A new architecture needs explicit format
and loader support; it is not only a compiler-target change.

## 4. Dynamic module constraints

Runtime kernel modules cannot be implemented with ELD format version 1 as it
exists today:

- ELD version 1 has `kind = EXEC` for the boot image; `kind = LIB` is reserved
  and rejected by version 1 loaders.
- ELD version 1 has no relocation or symbol metadata.
- The boot loader is not a runtime module loader.

Before runtime modules can exist, the project needs:

1. physical and virtual memory management, plus a kernel heap;
2. a kernel module ABI/versioning rule;
3. a module image format with relocation and symbol/export handling, or an
   explicit decision to extend ELD in a new version;
4. module `init`/`exit` conventions, dependency and reference-count rules, and
   safe unload semantics;
5. memory ownership rules for module code, data, BSS, and per-module metadata.

Built-in modules do not require the on-disk module loader. They can be added
with a descriptor table and initialization ordering before runtime loading is
designed.

## 5. Possible future layout

```text
kern/
  arch/
    x86_64/        entry, linker script, paging, interrupts, context switch
  core/
    boot/          boot_info validation
    mm/            physical/virtual memory, heap, address spaces
    ke/            threads, scheduler, synchronization
    ipc/           shared memory and message channels
    modules/       module registry, built-in modules, later runtime loader
  include/         portable internal interfaces
```

This is a direction, not an immediate directory move. The current `kern/`
layout (`arch/amd64/`, `main.c`, and the linker script) stays in place until
the first boot milestone is complete.

## 6. Implementation order

1. Finish the current boot milestone: valid `kern.elf`, `elf2eld`, initial ELD
   loader, `ExitBootServices`, and the first kernel entry output.
2. Validate `boot_info` and bring up the kernel's own serial/logging path.
3. Physical memory manager, virtual memory/page tables, kernel heap, GDT/IDT,
   timer, and interrupt handling.
4. Kernel threads and a preemptive scheduler; then run controlled task-splitting
   experiments and measure overhead.
5. Module framework with built-in modules; runtime module loading and unloading
   after the module ABI/format is decided.
6. Architecture abstraction and additional ports; SMP, power management, and
   heterogeneous-core support later.
7. Processes, syscalls, IPC, and filesystems as later layers on top.

## 7. Open questions

- What is the exact module ABI: extend ELD in a new version or define a
  separate kernel module format?
- Which architecture is the first port after x86-64 (for example, arm64 or
  riscv64)?
- What is the first process/thread object model, and which resources are owned
  by a process versus a thread?
- What scheduling policy should the first implementation use, and when should
  SMP be addressed?
- When should the hybrid direction in `ARCHITECTURE.md` be formally replaced,
  and which decision number records the change?

## 8. Experiments and learning notes

- **Task decomposition:** once a timer and basic scheduler exist, compare one
  large task with several smaller tasks. Measure context-switch cost,
  throughput, latency, and any available power data. Do not assume that more
  tasks mean better performance or lower power.
- **Instruction translation:** if the CISC/RISC question remains interesting,
  explore it as a separate user-space emulator or binary-translation exercise.
  Do not put it in the boot path or early kernel scheduler.
- **Portability:** the portable-core/architecture-backend boundary should be
  tested by keeping architecture-specific code out of generic interfaces, not
  by claiming support for a second architecture before a working port exists.

## 9. References

- [ARCHITECTURE.md](ARCHITECTURE.md)
- [BOOT_CONTRACT.md](BOOT_CONTRACT.md)
- [ELD_FORMAT.md](ELD_FORMAT.md)
