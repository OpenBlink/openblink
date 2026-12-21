/* SPDX-License-Identifier: BSD-3-Clause */
#include <stdlib.h>
#include <openblink/vm.h>

void app_main(void)
{
  if (openblink_vm_run() != OPENBLINK_VM_ERROR) {
    abort();
  }
}
