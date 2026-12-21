/* SPDX-License-Identifier: BSD-3-Clause */
#ifndef OPENBLINK_VM_H
#define OPENBLINK_VM_H

#include <stdbool.h>
#include "openblink/port.h"

enum openblink_vm_result {
  OPENBLINK_VM_IDLE,
  OPENBLINK_VM_RELOAD,
  OPENBLINK_VM_ERROR,
  OPENBLINK_VM_REBOOTING,
};

struct openblink_vm_config {
  /* Caller-owned, distinct buffers; heap must be 8-byte aligned. Each
   * image buffer must hold a full slot, retained until the generation ends.
   */
  void *heap;
  size_t heap_size;
  uint8_t *images[2];
  size_t image_capacity;
  /* Short, independent synchronization for the reload mailbox. Do not
   * use the transport/storage mutex here: the supervisor must not wait
   * for storage. now_ms must not reenter OpenBlink or take either mutex.
   */
  void (*enter)(void *user);
  void (*leave)(void *user);
  /* Serialize the owner's slot loads with transport/storage calls. Do
   * not hold either mutex when calling a VM API. */
  void (*storage_enter)(void *user);
  void (*storage_leave)(void *user);
  uint32_t (*now_ms)(void *user);
  uint32_t stop_timeout_ms;
  /* False preserves the nRF shim; true exposes the M5 pending flag. */
  bool report_pending_reload;
};

/* Configure once, after openblink_init, before starting any VM or supervisor
 * task. Config is copied; port context, storage and buffers remain borrowed.
 * Never deinitialize the core while the VM is configured. For shutdown,
 * quiesce all VM API callers and let the owner return before deinit.
 * Use only trusted bytecode with the current pinned mruby/c.
 */
enum openblink_status openblink_vm_init(const struct openblink_vm_config *cfg);
void openblink_vm_deinit(void);

/* Sole VM owner task; use the same owner task/CPU for every invocation.
 * Runs one full generation. On RELOAD call again, otherwise wait for a
 * request (or shutdown). Missing slots without defaults are allowed;
 * other slot load failures without a usable fallback prevent the
 * generation from running and return ERROR unless a reload is pending.
 * Do not restart after REBOOTING. Do not use the mruby/c runtime elsewhere.
 */
enum openblink_vm_result openblink_vm_run(void);

/* Transport/consumer task: capture the token when handing off an L, then
 * request that generation with it. A consumer should wake its idle owner
 * when a request is accepted. Tokens are invalid across init/deinit.
 */
uint64_t openblink_vm_generation(void);
bool openblink_vm_request_reload(uint64_t generation);
bool openblink_vm_reload_pending(void);

/* Independent supervisor task: poll periodically (more often than the
 * timeout) at a priority that can preempt a stuck owner. Reboots once if
 * mrbc_run has not returned since a request became eligible. This never
 * touches the VM. Clock time wraps after UINT32_MAX.
 */
void openblink_vm_supervise(void);

#endif
