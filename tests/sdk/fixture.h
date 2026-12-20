/* SPDX-License-Identifier: BSD-3-Clause */
#ifndef OPENBLINK_VM_FIXTURE_H
#define OPENBLINK_VM_FIXTURE_H

#include <stdint.h>

void fixture_start(void);
void fixture_sleep(void);
void fixture_enter(void *user);
void fixture_leave(void *user);
void fixture_storage_enter(void *user);
void fixture_storage_leave(void *user);
uint32_t fixture_now(void *user);
void fixture_owner(void);
void fixture_run(void);

#endif
