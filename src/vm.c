/* SPDX-License-Identifier: BSD-3-Clause */
#include "openblink/vm.h"
#include "openblink/openblink.h"
#include "openblink_internal.h"
#include "vm_control_bytecode.h"
#include "vm_reload.h"

#include <limits.h>
#include <mrubyc.h>
#if defined(__ZEPHYR__)
#include <zephyr/sys/printk.h>
#else
#include <unistd.h>
#endif

#if MRBC_SCHEDULER_EXIT != 1 || defined(MRBC_NO_TIMER) || MAX_VM_COUNT < 3
#error "OpenBlink needs scheduler exit, hardware ticks and at least three VM IDs"
#endif
#if defined(MRBC_ALLOC_LIBC)
#error "OpenBlink requires the mruby/c pool allocator for VM reload"
#endif

enum { CONTROL_POLL_MS = 10, MIN_VM_HEAP_SIZE = 4096 };

struct openblink_vm {
  const struct openblink_port_ops *ops;
  void *user;
  struct openblink_vm_config cfg;
  struct vm_reload reload;
  mrbc_tcb *slots[2];
  mrbc_tcb *control;
  mrbc_tcb *lock_holder;
};

static struct openblink_vm owner;

static void enter(void)
{
  owner.cfg.enter(owner.user);
}

static void leave(void)
{
  owner.cfg.leave(owner.user);
}

static uint32_t now_ms(void)
{
  return owner.cfg.now_ms(owner.user);
}

enum openblink_status openblink_vm_init(const struct openblink_vm_config *cfg)
{
  if (owner.ops) {
    return OPENBLINK_ALREADY_INITIALIZED;
  }
  void *user;
  const struct openblink_port_ops *ops = openblink_core_port(&user);
  if (!ops) {
    return OPENBLINK_NOT_INITIALIZED;
  }
  if (!cfg || !cfg->heap || (uintptr_t)cfg->heap % 8 || cfg->heap_size < MIN_VM_HEAP_SIZE ||
      cfg->heap_size > UINT_MAX || !cfg->images[0] || !cfg->images[1] ||
      cfg->images[0] == cfg->images[1] || cfg->image_capacity < 20 ||
      !cfg->enter || !cfg->leave || !cfg->storage_enter || !cfg->storage_leave ||
      !cfg->now_ms || cfg->stop_timeout_ms <= CONTROL_POLL_MS ||
      cfg->stop_timeout_ms > INT32_MAX || !ops->reboot) {
    return OPENBLINK_INVALID_ARGUMENT;
  }
  owner = (struct openblink_vm){.ops = ops, .user = user, .cfg = *cfg};
  return OPENBLINK_OK;
}

void openblink_vm_deinit(void)
{
  owner = (struct openblink_vm){0};
}

uint64_t openblink_vm_generation(void)
{
  if (!owner.ops) {
    return 0;
  }
  enter();
  uint64_t generation = owner.reload.generation;
  leave();
  return generation;
}

bool openblink_vm_request_reload(uint64_t generation)
{
  if (!owner.ops) {
    return false;
  }
  enter();
  bool accepted = vm_reload_request(&owner.reload, generation, now_ms());
  leave();
  return accepted;
}

bool openblink_vm_reload_pending(void)
{
  if (!owner.ops) {
    return false;
  }
  enter();
  bool pending = owner.reload.pending && !owner.reload.rebooted;
  leave();
  return pending;
}

void openblink_vm_supervise(void)
{
  if (!owner.ops) {
    return;
  }
  enter();
  bool reboot = vm_reload_timed_out(&owner.reload, now_ms(), owner.cfg.stop_timeout_ms);
  leave();
  if (reboot) {
    owner.ops->reboot(owner.user);
  }
}

static void unlock_holder(void)
{
  if (!owner.lock_holder) {
    return;
  }
  if (owner.ops->unlock) {
    owner.ops->unlock(owner.user);
  }
  owner.lock_holder = NULL;
  enter();
  vm_reload_unlock(&owner.reload, now_ms());
  leave();
}

static void blink_lock(mrbc_vm *vm, mrbc_value v[], int argc)
{
  (void)argc;
  mrbc_tcb *task = mrbc_get_tcb(vm);
  if (owner.lock_holder && owner.lock_holder->state == TASKSTATE_DORMANT) {
    unlock_holder();
  }
  enter();
  bool locked = owner.lock_holder == task;
  bool acquire = !owner.lock_holder && !owner.reload.pending && !owner.reload.rebooted &&
                 owner.control && owner.control->state != TASKSTATE_DORMANT;
  if (acquire) {
    owner.reload.locked = true;
    owner.lock_holder = task;
  }
  leave();
  if (acquire && owner.ops->lock) {
    owner.ops->lock(owner.user);
  }
  SET_BOOL_RETURN(locked || acquire);
}

static void blink_unlock(mrbc_vm *vm, mrbc_value v[], int argc)
{
  (void)argc;
  bool held = owner.lock_holder == mrbc_get_tcb(vm);
  if (held) {
    unlock_holder();
  }
  SET_BOOL_RETURN(held);
}

static void blink_req_reload(mrbc_vm *vm, mrbc_value v[], int argc)
{
  (void)vm;
  (void)argc;
  SET_BOOL_RETURN(owner.cfg.report_pending_reload && openblink_vm_reload_pending());
}

static void blink_poll_stop(mrbc_vm *vm, mrbc_value v[], int argc)
{
  (void)argc;
  if (mrbc_get_tcb(vm) != owner.control) {
    SET_FALSE_RETURN();
    return;
  }
  if (owner.lock_holder && owner.lock_holder->state == TASKSTATE_DORMANT) {
    unlock_holder();
  }
  enter();
  bool stop = vm_reload_should_stop(&owner.reload);
  leave();

  bool active = false;
  for (size_t i = 0; i < 2; i++) {
    if (owner.slots[i] && owner.slots[i]->state != TASKSTATE_DORMANT) {
      if (stop) {
        mrbc_terminate_task(owner.slots[i]);
      } else {
        active = true;
      }
    }
  }
  if (!stop && (active || owner.lock_holder)) {
    mrbc_sleep_ms(owner.control, CONTROL_POLL_MS);
    SET_FALSE_RETURN();
  } else {
    SET_TRUE_RETURN();
  }
}

static bool register_api(void)
{
  mrbc_class *blink = mrbc_define_class(NULL, "Blink", NULL);
  if (!blink) {
    return false;
  }
  mrbc_define_method(NULL, blink, "lock", blink_lock);
  mrbc_define_method(NULL, blink, "unlock", blink_unlock);
  mrbc_define_method(NULL, blink, "req_reload?", blink_req_reload);
  mrbc_define_method(NULL, blink, "__poll_vm_stop", blink_poll_stop);
  return !owner.ops->register_api || owner.ops->register_api(owner.user) == OPENBLINK_OK;
}

static void forward_console(int fd, const void *buf, int nbytes)
{
  if (fd == 1 || fd == 2) {
    owner.ops->console_sink(owner.user, fd, buf, (size_t)nbytes);
    return;
  }
#if defined(__ZEPHYR__)
  const unsigned char *bytes = buf;
  for (int i = 0; i < nbytes; ++i) {
    printk("%c", (int)bytes[i]);
  }
#else
  (void)write(fd, buf, (size_t)nbytes);
#endif
}

static bool create_slot_tasks(void)
{
  bool ok = true;
  for (size_t i = 0; i < 2; i++) {
    size_t length;
    owner.cfg.storage_enter(owner.user);
    enum openblink_status status = openblink_slot_load((uint8_t)(i + 1), owner.cfg.images[i],
                                                       owner.cfg.image_capacity, &length, NULL);
    owner.cfg.storage_leave(owner.user);
    if (status == OPENBLINK_OK || status == OPENBLINK_FACTORY_DEFAULT) {
      owner.slots[i] = mrbc_create_task(owner.cfg.images[i], NULL);
      ok = owner.slots[i] != NULL && ok;
    } else if (status != OPENBLINK_NOT_FOUND) {
      ok = false;
    }
  }
  return ok;
}

enum openblink_vm_result openblink_vm_run(void)
{
  if (!owner.ops) {
    return OPENBLINK_VM_ERROR;
  }
  enter();
  if (owner.reload.rebooted || owner.reload.busy) {
    enum openblink_vm_result result = owner.reload.rebooted ? OPENBLINK_VM_REBOOTING
                                                          : OPENBLINK_VM_ERROR;
    leave();
    return result;
  }
  vm_reload_begin(&owner.reload);
  leave();

  if (owner.ops->console_sink) {
    mrbc_hal_set_write_handler(forward_console);
  }
  mrbc_init(owner.cfg.heap, (unsigned int)owner.cfg.heap_size);
  bool ok = register_api() && create_slot_tasks();
  if (ok && (owner.slots[0] || owner.slots[1])) {
    /* This small Ruby task polls on the VM owner, including while UX/DIY sleep. */
    mrbc_tcb *control = mrbc_tcb_new(8, TASKSTATE_READY, 0);
    owner.control = control ? mrbc_create_task(vm_control_bytecode, control) : NULL;
    ok = owner.control != NULL;
    if (ok) {
      enter();
      vm_reload_running(&owner.reload, now_ms());
      leave();
      ok = mrbc_run() == 0;
    }
  }
  enter();
  owner.reload.running = false;
  leave();

  unlock_holder();
  if (owner.ops->console_sink) {
    mrbc_hal_set_write_handler(NULL);
  }
  /* mrbc_init starts the HAL timer once. Exclude that timer from queue cleanup. */
  mrbc_hal_disable_irq();
  mrbc_cleanup();
  mrbc_hal_enable_irq();
  owner.slots[0] = owner.slots[1] = owner.control = NULL;

  enter();
  owner.reload.busy = false;
  enum openblink_vm_result result = owner.reload.rebooted ? OPENBLINK_VM_REBOOTING
                                  : owner.reload.pending ? OPENBLINK_VM_RELOAD
                                  : ok ? OPENBLINK_VM_IDLE : OPENBLINK_VM_ERROR;
  leave();
  return result;
}
