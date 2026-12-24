/**
 * File:   semaphore.c
 * Author: AWTK Develop Team
 * Brief:  semaphore base on freertos
 *
 * Copyright (c) 2018 - 2026 Guangzhou ZHIYUAN Electronics Co.,Ltd.
 *
 * This program is distributed in the hope that it will be useful,
 * but WITHOUT ANY WARRANTY; without even the implied warranty of
 * MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
 * License file for more details.
 *
 */

/**
 * History:
 * ================================================================
 * 2021-05-29 Li XianJing <xianjimli@hotmail.com> created
 *
 */

#include "tkc/mem.h"
#include "tkc/time_now.h"
#include "tkc/platform.h"
#include "tkc/semaphore.h"

#include "freertos_headers.h"

struct _tk_semaphore_t {
  SemaphoreHandle_t sem;
};

static TickType_t tk_semaphore_timeout_to_ticks(uint32_t timeout_ms) {
  uint64_t max_timeout_ms = ((uint64_t)portMAX_DELAY * 1000U) / configTICK_RATE_HZ;

  if ((uint64_t)timeout_ms > max_timeout_ms) {
    return portMAX_DELAY;
  }

  return (TickType_t)(((uint64_t)timeout_ms * configTICK_RATE_HZ) / 1000U);
}

tk_semaphore_t* tk_semaphore_create(uint32_t value, const char* name) {
  tk_semaphore_t* semaphore = TKMEM_ZALLOC(tk_semaphore_t);
  return_value_if_fail(semaphore != NULL, NULL);

  semaphore->sem = xSemaphoreCreateCounting(0xff, value);
  if (semaphore->sem == NULL) {
    TKMEM_FREE(semaphore);
  }

  return semaphore;
}

ret_t tk_semaphore_wait(tk_semaphore_t* semaphore, uint32_t timeout_ms) {
  TickType_t ticks = tk_semaphore_timeout_to_ticks(timeout_ms);
  return_value_if_fail(semaphore != NULL, RET_BAD_PARAMS);

  if (xSemaphoreTake(semaphore->sem, ticks) != pdTRUE) {
    return RET_TIMEOUT;
  }

  return RET_OK;
}

ret_t tk_semaphore_post(tk_semaphore_t* semaphore) {
  return_value_if_fail(semaphore != NULL, RET_BAD_PARAMS);

  return_value_if_fail(xSemaphoreGive(semaphore->sem) == pdTRUE, RET_FAIL);

  return RET_OK;
}

ret_t tk_semaphore_destroy(tk_semaphore_t* semaphore) {
  return_value_if_fail(semaphore != NULL, RET_BAD_PARAMS);

  vSemaphoreDelete(semaphore->sem);
  memset(semaphore, 0x00, sizeof(tk_semaphore_t));
  TKMEM_FREE(semaphore);

  return RET_OK;
}
