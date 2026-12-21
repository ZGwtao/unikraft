<!-- SPDX-License-Identifier: BSD-3-Clause -->
# Optional preemptive event delivery

Enable `CONFIG_CARRELS_PREEMPT_EVENTS` and configure the Microkit PD with
`passive="true"`, a strictly lower `background_priority`, one CPU/domain and
full budget/period. `init()` masks notifications and returns; `background()`
boots Unikraft. The normal Microkit TCB then acts as a passive IRQ dispatcher.
Both TCBs execute at the same hardware privilege level and share the PD VSpace.

`carrels_event_register_top(channel, handler, arg)` registers a bounded top half.
It executes on the high-priority TCB, with a private stack and IPC frame, but
without Unikraft TLS. It must not allocate, print, touch scheduler state, take
ordinary locks, call PPC, block or yield. Publish records using atomics or an
IRQ-safe queue. A Notification is a coalescing doorbell, not an event counter.
Top registration is currently static: there is no top-half unregister API.

The existing `carrels_event_register()` callback remains a bottom half in its
Unikraft worker. Pending badge bits are exchanged and workers made runnable by
the normal scheduler poll/idle path. The top half does not manipulate semaphores
or run queues. Without an explicit top handler, delivery simply defers the
registered ordinary callback. Cooperative scheduling remains unchanged: a busy
application must yield before a runnable bottom worker can execute.

The PAL IRQ API maps save/restore/enable/disable to Microkit's logical mask.
Mask queries use `microkit_irq_is_masked()` from the matching Microkit runtime;
there is no second PAL mask mirror or duplicate atomic stores.
Save returns the prior logical mask; restore is LIFO and supports nesting. The
high runtime can still run while masked, but it only latches badge bits and does
not call top handlers. Outermost enable kicks latched work. This protects
Unikraft's existing scheduler/lock critical sections against logical IRQ handlers.
The default cooperative platform continues using its original PAL behavior when
the option is disabled.

The event TCB is the only consumer of external Notifications. Ordinary wait and
wait-on-channel use a private background Notification. A waiting flag is set
before enabling/checking pending work; the top half signals only while waiting.
A signal between the pending check and Wait is retained, preventing lost wakeups.
The runtime receives fast MRs into local registers while the ordinary IPC pointer
is active and switches the pointer back to the event IPC frame during callbacks.
Callbacks must remain non-blocking for this same-core ownership protocol.

`CONFIG_CARRELS_LOCAL_CLOCK` is a separate optional counter-only timing backend
for service-free experiments. Its timed idle busy-waits and polls; it is not a
replacement for sDDF timer service power management. Normal indefinite idle can
block on the private Notification. Neither feature changes Monitor/FPU policy.
The optional backend also supports x86_64: map the prefilled read-only
`x86_tsc_freq` BootInfo MR with `setvar_vaddr="carrels_tsc_info"`. It reads
ordered RDTSC and converts the BootInfo MHz value to nanoseconds.

The full event SC avoids replenishment gaps when a handler crosses scheduling
slices. It does not bound event utilization: continuous arrivals or an unbounded
top half can still starve ordinary work. Interrupt-storm control is deferred.

See `examples/bench_uk_delivery` in the parent repository for external-event
masking/replay, idle wakeup, IPC preservation, allocator and RAMFS tests against
native Unikraft AArch64 IRQ delivery in a libvmm VM. Driver-specific top halves,
network/block workloads and dynamic registration teardown need separate review
and validation; the current benchmark does not establish those properties.

`CONFIG_CARRELS_PREEMPT_ACTIVE_IDLE` is an optional dedicated-CPU mode. The
ordinary idle path checks the software pending bits with an architecture spin
hint instead of blocking on its private Notification. The high TCB still
receives external Notifications and preempts the ordinary TCB; coroutines
remain cooperative. This mode occupies the application CPU while idle and
uses no fixed polling interval. It is disabled by default; ordinary blocking
idle and explicit `wait_on()` retain their existing behavior.
