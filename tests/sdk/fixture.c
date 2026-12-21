/* SPDX-License-Identifier: BSD-3-Clause */
#include "fixture.h"
#include "fixture_bytecode.h"
#include "openblink/openblink.h"
#include "openblink/vm.h"

#include <mrubyc.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#define CHECK(condition) do { \
  if (!(condition)) { \
    printf("VM fixture failure at %d: %s\n", __LINE__, #condition); \
    abort(); \
  } \
} while (0)

enum { STOP_TIMEOUT = 200, WAIT_LIMIT = 4000, SLOT_TEST_GENERATIONS = 2 };
static uint8_t staging[sizeof(fixture_bytecode)], images[2][sizeof(fixture_bytecode)];
static _Alignas(8) uint8_t heap[48 * 1024];
static unsigned registrations, prints, reboots, locks, unlocks;
static bool owner_done, release_lock;
static mrbc_tcb *extra_task;
static enum { SLOTS_EMPTY, SLOT_READ_FAILURE, SLOTS_WITH_DEFAULTS } slot_fixture;

static enum openblink_status storage_length(void *user, uint32_t id, size_t *size)
{
  (void)user;
  if (slot_fixture == SLOT_READ_FAILURE && id == 1) {
    *size = sizeof(fixture_bytecode);
    return OPENBLINK_OK;
  }
  return OPENBLINK_NOT_FOUND;
}

static enum openblink_status storage_read(void *user, uint32_t id, uint8_t *data,
                                          size_t capacity, size_t *size)
{
  (void)user; (void)id; (void)data; (void)capacity; (void)size;
  return OPENBLINK_IO_ERROR;
}

static enum openblink_status no_write(void *user, uint32_t id, const uint8_t *data,
                                      size_t length, size_t *size)
{
  (void)user; (void)id; (void)data; (void)length; (void)size;
  return OPENBLINK_READ_ONLY;
}

static enum openblink_status no_delete(void *user, uint32_t id)
{
  (void)user; (void)id;
  return OPENBLINK_READ_ONLY;
}

static enum openblink_status get_default(void *user, uint8_t slot,
                                         const uint8_t **bytes, size_t *length)
{
  (void)user; (void)slot;
  if (slot_fixture != SLOTS_WITH_DEFAULTS) {
    return OPENBLINK_NOT_FOUND;
  }
  *bytes = fixture_bytecode;
  *length = sizeof(fixture_bytecode);
  return OPENBLINK_OK;
}

static void response(void *user, const char *bytes, size_t length)
{
  (void)user; (void)bytes; (void)length;
  CHECK(false);
}

static void reboot(void *user)
{
  fixture_enter(user);
  reboots++;
  fixture_leave(user);
}

static void lock(void *user)
{
  fixture_enter(user);
  locks++;
  fixture_leave(user);
}

static void unlock(void *user)
{
  fixture_enter(user);
  unlocks++;
  fixture_leave(user);
}

static char console_context;
static const char diagnostic[] = "VM stderr\n";
static unsigned diagnostic_writes;

static void console(void *user, int fd, const void *bytes, size_t length)
{
  CHECK(user == &console_context);
  if (fd == 2) {
    CHECK(length == sizeof(diagnostic) - 1);
    CHECK(memcmp(bytes, diagnostic, length) == 0);
    diagnostic_writes++;
    return;
  }
  CHECK(fd == 1);
  if (length == 10 && memcmp(bytes, "VM fixture", length) == 0) {
    fixture_enter(user);
    prints++;
    fixture_leave(user);
  }
}

static void probe_done(mrbc_vm *vm, mrbc_value v[], int argc)
{
  (void)argc;
  fixture_enter(NULL);
  bool done = mrbc_get_tcb(vm) == extra_task && reboots != 0;
  fixture_leave(NULL);
  SET_BOOL_RETURN(done);
}

static void probe_hold(mrbc_vm *vm, mrbc_value v[], int argc)
{
  (void)vm;
  (void)argc;
  fixture_enter(NULL);
  bool hold = registrations == 1 && locks == 0;
  fixture_leave(NULL);
  SET_BOOL_RETURN(hold);
}

static void probe_release(mrbc_vm *vm, mrbc_value v[], int argc)
{
  (void)vm;
  (void)argc;
  fixture_enter(NULL);
  bool release = release_lock;
  fixture_leave(NULL);
  SET_BOOL_RETURN(release);
}

static enum openblink_status register_api(void *user)
{
  if (slot_fixture != SLOTS_WITH_DEFAULTS) {
    return OPENBLINK_OK;
  }
  unsigned previous_diagnostics = diagnostic_writes;
  CHECK(mrbc_hal_write(2, diagnostic, sizeof(diagnostic) - 1) == sizeof(diagnostic) - 1);
  CHECK(diagnostic_writes == previous_diagnostics + 1);
  mrbc_class *probe = mrbc_define_class(NULL, "Probe", NULL);
  CHECK(probe);
  mrbc_define_method(NULL, probe, "done", probe_done);
  mrbc_define_method(NULL, probe, "hold", probe_hold);
  mrbc_define_method(NULL, probe, "release_lock", probe_release);
  fixture_enter(user);
  unsigned generation = ++registrations;
  prints = 0;
  fixture_leave(user);
  if (generation == 3) {
    extra_task = mrbc_create_task(fixture_bytecode, NULL);
    CHECK(extra_task);
  }
  return OPENBLINK_OK;
}

void fixture_owner(void)
{
  CHECK(openblink_vm_run() == OPENBLINK_VM_IDLE);
  slot_fixture = SLOT_READ_FAILURE;
  CHECK(openblink_vm_run() == OPENBLINK_VM_ERROR);
  slot_fixture = SLOTS_WITH_DEFAULTS;
  CHECK(openblink_vm_run() == OPENBLINK_VM_RELOAD);
  CHECK(openblink_vm_run() == OPENBLINK_VM_RELOAD);
  CHECK(openblink_vm_run() == OPENBLINK_VM_REBOOTING);
  CHECK(mrbc_hal_write(1, "VM fixture", 10) == 10);
  fixture_enter(NULL);
  CHECK(prints == 3);
  owner_done = true;
  fixture_leave(NULL);
}

static void wait_ready(unsigned generation, unsigned expected_prints)
{
  uint32_t start = fixture_now(NULL);
  for (;;) {
    fixture_enter(NULL);
    bool ready = registrations == generation && prints == expected_prints;
    CHECK(reboots == 0);
    fixture_leave(NULL);
    if (ready) {
      return;
    }
    CHECK(fixture_now(NULL) - start < WAIT_LIMIT);
    fixture_sleep();
  }
}

void fixture_run(void)
{
  const struct openblink_port_ops ops = {
    .storage_length = storage_length, .storage_read = storage_read, .storage_write = no_write,
    .storage_delete = no_delete, .default_bytecode = get_default, .send_response = response,
    .lock = lock, .unlock = unlock, .reboot = reboot,
    .console_sink = console, .register_api = register_api,
  };
  const struct openblink_config cfg = {
    .ops = &ops, .user = &console_context, .staging = staging,
    .staging_capacity = sizeof(staging), .storage_ids = {1, 2},
  };
  const struct openblink_vm_config vm = {
    .heap = heap, .heap_size = sizeof(heap), .images = {images[0], images[1]},
    .image_capacity = sizeof(images[0]), .enter = fixture_enter, .leave = fixture_leave,
    .storage_enter = fixture_storage_enter, .storage_leave = fixture_storage_leave,
    .now_ms = fixture_now, .stop_timeout_ms = STOP_TIMEOUT,
    .report_pending_reload = true,
  };
  CHECK(openblink_init(&cfg) == OPENBLINK_OK);
  CHECK(openblink_vm_init(&vm) == OPENBLINK_OK);
  fixture_start();
  for (unsigned generation = 1; generation <= 3; generation++) {
    wait_ready(generation, generation == 3 ? 3 : 2);
    uint64_t token = generation + SLOT_TEST_GENERATIONS;
    CHECK(openblink_vm_generation() == token);
    CHECK(!openblink_vm_request_reload(token - 1));
    const uint8_t reload[] = {1, 'L'};
    enum openblink_frame_status frame;
    fixture_storage_enter(NULL);
    CHECK(openblink_receive(openblink_generation(), reload, sizeof(reload), &frame) ==
          OPENBLINK_OK && frame == OPENBLINK_FRAME_RELOAD);
    fixture_storage_leave(NULL);
    CHECK(openblink_vm_request_reload(token));
    if (generation == 1) {
      uint32_t start = fixture_now(NULL);
      while (fixture_now(NULL) - start <= STOP_TIMEOUT) {
        openblink_vm_supervise();
        fixture_sleep();
      }
      fixture_enter(NULL);
      CHECK(registrations == 1 && locks == 1 && unlocks == 0 && reboots == 0);
      release_lock = true;
      fixture_leave(NULL);
    }
  }
  uint32_t start = fixture_now(NULL);
  for (;;) {
    fixture_enter(NULL);
    bool done = owner_done;
    CHECK(reboots <= 1);
    fixture_leave(NULL);
    if (done) {
      break;
    }
    CHECK(fixture_now(NULL) - start < WAIT_LIMIT);
    openblink_vm_supervise();
    fixture_sleep();
  }
  openblink_vm_supervise();
  CHECK(locks == 1 && unlocks == 1 && reboots == 1);
  openblink_vm_deinit();
  openblink_deinit();
  puts("\nOpenBlink VM lifecycle and timeout passed");
}
