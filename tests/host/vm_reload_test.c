/* SPDX-License-Identifier: BSD-3-Clause */
#include "vm_reload.h"

#include <stdio.h>
#include <stdlib.h>

#define CHECK(condition) do { \
  if (!(condition)) { \
    fprintf(stderr, "%d: %s\n", __LINE__, #condition); \
    return EXIT_FAILURE; \
  } \
} while (0)

int main(void)
{
  struct vm_reload state = {0};
  CHECK(vm_reload_request(&state, 0, 1));
  CHECK(!vm_reload_should_stop(&state));
  CHECK(!vm_reload_timed_out(&state, 500, 100));
  vm_reload_begin(&state);
  CHECK(!state.pending && state.generation == 1);
  CHECK(!vm_reload_request(&state, 0, 510));
  CHECK(vm_reload_request(&state, 1, 520));
  CHECK(!vm_reload_timed_out(&state, 700, 100));
  vm_reload_running(&state, 720);
  CHECK(vm_reload_should_stop(&state));
  CHECK(!vm_reload_timed_out(&state, 819, 100));
  state.running = false;
  state.busy = false;
  CHECK(!vm_reload_timed_out(&state, 820, 100));
  vm_reload_begin(&state);
  vm_reload_running(&state, UINT32_MAX - 200);
  state.locked = true;
  CHECK(vm_reload_request(&state, 2, UINT32_MAX - 180));
  CHECK(!vm_reload_timed_out(&state, UINT32_MAX - 40, 100));
  vm_reload_unlock(&state, UINT32_MAX - 30);
  CHECK(vm_reload_should_stop(&state));
  CHECK(vm_reload_request(&state, 2, 20));
  CHECK(!vm_reload_timed_out(&state, 68, 100));
  CHECK(vm_reload_timed_out(&state, 69, 100));
  CHECK(!vm_reload_timed_out(&state, 500, 100));
  CHECK(!vm_reload_request(&state, 2, 500));
  return EXIT_SUCCESS;
}
