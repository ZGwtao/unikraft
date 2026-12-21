/* SPDX-License-Identifier: BSD-3-Clause */

#ifndef __CARRELS_EVENTS_H__
#define __CARRELS_EVENTS_H__

#include <microkit.h>
#include <stdbool.h>

typedef void (*carrels_event_handler_t)(microkit_channel ch, void *arg);

struct uk_semaphore;

enum carrels_event_error {
	CARRELS_EVENT_OK = 0,
	CARRELS_EVENT_EINVAL = -1,
	CARRELS_EVENT_EBUSY = -2,
	CARRELS_EVENT_ENOENT = -3,
};

int carrels_event_register(microkit_channel ch,
			   carrels_event_handler_t handler,
			   void *arg);

int carrels_event_unregister(microkit_channel ch,
			     carrels_event_handler_t handler,
			     void *arg);

/* The dispatcher semaphore remains live until its registration is removed. */
int carrels_event_register_semaphore(microkit_channel ch,
                                   struct uk_semaphore *events);
int carrels_event_unregister_semaphore(microkit_channel ch,
                                     struct uk_semaphore *events);

void carrels_dispatch_event_to(microkit_channel ch);
#if CONFIG_CARRELS_PREEMPT_EVENTS
/* Top halves run without Unikraft TLS; no scheduler, allocator or PPC calls. */
int carrels_event_register_top(microkit_channel ch,
			       carrels_event_handler_t handler, void *arg);
bool carrels_dispatch_events(seL4_Word badge);
#endif

/* Flush queued network output at a scheduling or blocking boundary. */
void carrels_net_flush_tx(void);

void uk_carrels_microkit_wait(void);
/* Consume one channel's notification while dispatching other channels. */
void uk_carrels_microkit_wait_on(seL4_Word channel_badge);
bool uk_carrels_microkit_poll(void);

#endif /* __CARRELS_EVENTS_H__ */
