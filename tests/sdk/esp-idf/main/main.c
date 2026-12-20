/* SPDX-License-Identifier: BSD-3-Clause */
#include "../../fixture.h"

#include <stdlib.h>
#include <esp_timer.h>
#include <freertos/FreeRTOS.h>
#include <freertos/semphr.h>
#include <freertos/task.h>

static SemaphoreHandle_t fixture_lock;
static SemaphoreHandle_t storage_lock;

void fixture_enter(void *user)
{
  (void)user;
  xSemaphoreTake(fixture_lock, portMAX_DELAY);
}

void fixture_leave(void *user)
{
  (void)user;
  xSemaphoreGive(fixture_lock);
}

void fixture_storage_enter(void *user)
{
  (void)user;
  xSemaphoreTake(storage_lock, portMAX_DELAY);
}

void fixture_storage_leave(void *user)
{
  (void)user;
  xSemaphoreGive(storage_lock);
}

uint32_t fixture_now(void *user)
{
  (void)user;
  return (uint32_t)(esp_timer_get_time() / 1000);
}

void fixture_sleep(void)
{
  vTaskDelay(pdMS_TO_TICKS(5));
}

static void run(void *user)
{
  (void)user;
  fixture_owner();
  vTaskDelete(NULL);
}

void fixture_start(void)
{
  if (xTaskCreate(run, "blink_owner", 8192, NULL, 4, NULL) != pdPASS) {
    abort();
  }
}

void app_main(void)
{
  fixture_lock = xSemaphoreCreateMutex();
  storage_lock = xSemaphoreCreateMutex();
  if (!fixture_lock || !storage_lock) {
    abort();
  }
  vTaskPrioritySet(NULL, 5);
  fixture_run();
}
