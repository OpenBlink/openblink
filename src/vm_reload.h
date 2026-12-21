/* SPDX-License-Identifier: BSD-3-Clause */
#ifndef OPENBLINK_VM_RELOAD_H
#define OPENBLINK_VM_RELOAD_H

#include <stdbool.h>
#include <stdint.h>

struct vm_reload {
  uint64_t generation;
  uint32_t stop_since;
  bool busy;
  bool running;
  bool pending;
  bool locked;
  bool rebooted;
};

/* Caller serializes all access. Time is a wrapping monotonic millisecond clock. */
static inline void vm_reload_begin(struct vm_reload *state)
{
  state->generation++;
  state->busy = true;
  state->pending = false;
}

static inline void vm_reload_running(struct vm_reload *state, uint32_t now)
{
  state->running = true;
  state->stop_since = now;
}

static inline bool vm_reload_request(struct vm_reload *state, uint64_t generation, uint32_t now)
{
  if (generation != state->generation || state->rebooted) {
    return false;
  }
  if (!state->pending) {
    state->pending = true;
    state->stop_since = now;
  }
  return true;
}

static inline bool vm_reload_should_stop(const struct vm_reload *state)
{
  return state->running && state->pending && !state->locked && !state->rebooted;
}

static inline void vm_reload_unlock(struct vm_reload *state, uint32_t now)
{
  state->locked = false;
  state->stop_since = now;
}

static inline bool vm_reload_timed_out(struct vm_reload *state, uint32_t now, uint32_t timeout)
{
  if (vm_reload_should_stop(state) && (uint32_t)(now - state->stop_since) >= timeout) {
    state->rebooted = true;
    return true;
  }
  return false;
}

#endif
