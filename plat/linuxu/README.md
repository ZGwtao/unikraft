# Linux process platform prototype

This branch restores a deliberately narrow Linux userspace target for the
current Unikraft PAL: x86_64, one Linux thread, cooperative Unikraft threads,
no Unikraft page-table ownership and no internal floating-point context support.
It is a new prototype, not the retired historical linuxu implementation.

Linux loads the static ELF. Raw Linux syscalls allocate a configurable heap
(default64MiB), access clocks, change FS TLS, install an alternate signal stack
and register SIGUSR1. No glibc is linked into the receiver. Unikraft still owns
its allocator, TLS objects, scheduler, VFS and RAMFS. Linux CPU faults retain
their normal signal dispositions rather than becoming Unikraft exceptions.
The hosted PAL shares native address/page definitions and adapts the Carrels
single-CPU PAL layout; the Carrels backend itself is preserved.

IRQ save/restore uses nested logical state plus rt_sigprocmask only when the
state changes. The host blocks SIGUSR1 before early initialization. Enabling
IRQs releases Linux's pending signal. The handler runs with SIGUSR1 blocked on
a64KiB sigaltstack, calls a bounded event callback and returns via rt_sigreturn.
Callbacks must be async-safe: no allocator, scheduler or libc calls. The benchmark
callback processes only its preallocated journal and marks bottom work pending.
Ordinary scheduler polling wakes the Unikraft bottom-half thread.

Idle uses rt_sigsuspend to atomically unblock the event signal and wait. This
closes the race between a scheduler no-work check with IRQs blocked and sleeping.
Timed idle currently polls the Linux monotonic clock; no timer-signal device is
implemented. Signal coalescing does not lose journal entries; it can combine
multiple events into one handler invocation. Interrupt storms remain out of scope.

The delivery benchmark maps an inherited memfd at0x60000000 from its application
boot hook; the platform has no benchmark-specific address or shared structures.
The Linux sender is a separate pinned process. It publishes the same journal,
uses kill(SIGUSR1), and reuses the existing source and full-event checks.

This measures a hosted configuration, including real rt_sigprocmask and
arch_prctl costs for IRQ masking and TLS switches. These costs affect no-event
baselines and must not be described as signal-entry cost alone. Application
workloads and bottom processing remain the same as PD/KVM/libvmm; the Linuxu
ELF is platform-specific and is not byte-identical to the VM ELF.

Build from the parent repository:

```sh
make -C examples/bench_uk_delivery/x86 BACKEND=linuxu MICROKIT_CONFIG=smp-debug
make -C examples/bench_uk_delivery/x86 BACKEND=linuxu MICROKIT_CONFIG=smp-benchmark
```

No SDK or /dev/kvm is required. The branch was created without committing the
pre-existing Carrels changes or the new Linuxu development, per user request.
