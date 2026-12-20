/* SPDX-License-Identifier: BSD-3-Clause */
#include "../fixture.h"

#include <zephyr/kernel.h>
#include <zephyr/ztest.h>

K_MUTEX_DEFINE(fixture_lock);
K_MUTEX_DEFINE(storage_lock);
K_THREAD_STACK_DEFINE(owner_stack, 4096);
static struct k_thread owner_thread;

void fixture_enter(void *user)
{
  ARG_UNUSED(user);
  k_mutex_lock(&fixture_lock, K_FOREVER);
}

void fixture_leave(void *user)
{
  ARG_UNUSED(user);
  k_mutex_unlock(&fixture_lock);
}

void fixture_storage_enter(void *user)
{
  ARG_UNUSED(user);
  k_mutex_lock(&storage_lock, K_FOREVER);
}

void fixture_storage_leave(void *user)
{
  ARG_UNUSED(user);
  k_mutex_unlock(&storage_lock);
}

uint32_t fixture_now(void *user)
{
  ARG_UNUSED(user);
  return k_uptime_get_32();
}

void fixture_sleep(void)
{
  k_msleep(5);
}

static void run(void *a, void *b, void *c)
{
  ARG_UNUSED(a);
  ARG_UNUSED(b);
  ARG_UNUSED(c);
  fixture_owner();
}

void fixture_start(void)
{
  k_thread_create(&owner_thread, owner_stack, K_THREAD_STACK_SIZEOF(owner_stack),
                  run, NULL, NULL, NULL, K_PRIO_PREEMPT(1), 0, K_NO_WAIT);
}

ZTEST(openblink_vm, test_lifecycle)
{
  fixture_run();
  zassert_equal(k_thread_join(&owner_thread, K_SECONDS(1)), 0);
}

ZTEST_SUITE(openblink_vm, NULL, NULL, NULL, NULL, NULL);
