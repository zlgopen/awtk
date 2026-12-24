/**
 * File:   thread.c
 * Author: AWTK Develop Team
 * Brief:  thread on freertos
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
#include "tkc/utils.h"
#include "tkc/thread.h"
#include "tkc/semaphore.h"

#include "freertos_headers.h"

struct _tk_thread_t {
  void* args;
  tk_thread_entry_t entry;

  TaskHandle_t task;
  volatile bool_t running;

  const char* name;
  uint32_t stack_size;
  UBaseType_t priority;
  tk_semaphore_t* semaphore;
};

ret_t tk_thread_set_name(tk_thread_t* thread, const char* name) {
  return_value_if_fail(thread != NULL && name != NULL, RET_BAD_PARAMS);

  thread->name = name;

  return RET_OK;
}

ret_t tk_thread_set_stack_size(tk_thread_t* thread, uint32_t stack_size) {
  return_value_if_fail(thread != NULL && stack_size >= 512, RET_BAD_PARAMS);

  thread->stack_size = stack_size;

  return RET_OK;
}

int32_t tk_thread_get_priority_from_platform(tk_thread_priority_t priority) {
  int32_t level = 3;

  // AWTK 有 7 个优先级语义，映射到 0..6 后按 FreeRTOS 优先级范围等比例缩放。
  switch (priority) {
    case TK_THREAD_PRIORITY_IDLE:
      level = 0;
      break;
    case TK_THREAD_PRIORITY_LOWEST:
      level = 1;
      break;
    case TK_THREAD_PRIORITY_BELOW_NORMAL:
      level = 2;
      break;
    case TK_THREAD_PRIORITY_NORMAL:
      level = 3;
      break;
    case TK_THREAD_PRIORITY_ABOVE_NORMAL:
      level = 4;
      break;
    case TK_THREAD_PRIORITY_HIGHEST:
      level = 5;
      break;
    case TK_THREAD_PRIORITY_TIME_CRITICAL:
      level = 6;
      break;
    default:
      level = 3;
      break;
  }

  return tskIDLE_PRIORITY + (level * ((int32_t)configMAX_PRIORITIES - 1)) / 6;
}

ret_t tk_thread_set_priority(tk_thread_t* thread, tk_thread_priority_t priority) {
  return_value_if_fail(thread != NULL, RET_BAD_PARAMS);

  thread->priority = (UBaseType_t)tk_thread_get_priority_from_platform(priority);
  if (thread->running) {
    vTaskPrioritySet(thread->task, thread->priority);
  }

  return RET_OK;
}

void* tk_thread_get_args(tk_thread_t* thread) {
  return_value_if_fail(thread != NULL, NULL);

  return thread->args;
}

static void tk_thread_entry(void* arg) {
  tk_thread_t* thread = (tk_thread_t*)arg;

  thread->running = TRUE;
  thread->entry(thread->args);
  thread->running = FALSE;
  tk_semaphore_post(thread->semaphore);

  vTaskDelete(NULL);
}

tk_thread_t* tk_thread_create(tk_thread_entry_t entry, void* args) {
  tk_thread_t* thread = NULL;
  return_value_if_fail(entry != NULL, NULL);

  thread = (tk_thread_t*)TKMEM_ZALLOC(tk_thread_t);
  return_value_if_fail(thread != NULL, NULL);

  thread->args = args;
  thread->entry = entry;
  thread->stack_size = 1024 * 4;
  thread->semaphore = tk_semaphore_create(0, NULL);

  return thread;
}

ret_t tk_thread_start(tk_thread_t* thread) {
  return_value_if_fail(thread != NULL && !thread->running, RET_BAD_PARAMS);

  xTaskCreate(tk_thread_entry, thread->name, thread->stack_size, thread, thread->priority,
              &(thread->task));

  if (thread->task == NULL) {
    return RET_FAIL;
  } else {
    return RET_OK;
  }
}

ret_t tk_thread_join(tk_thread_t* thread) {
  return_value_if_fail(thread != NULL, RET_BAD_PARAMS);

  return_value_if_fail(tk_semaphore_wait(thread->semaphore, UINT32_MAX) == RET_OK, RET_FAIL);

  return RET_OK;
}

ret_t tk_thread_destroy(tk_thread_t* thread) {
  return_value_if_fail(thread != NULL && &(thread->task), RET_BAD_PARAMS);

  if (thread->semaphore != NULL) {
    tk_semaphore_destroy(thread->semaphore);
  }

  memset(thread, 0x00, sizeof(tk_thread_t));
  TKMEM_FREE(thread);

  return RET_OK;
}

uint64_t tk_thread_self(void) {
  return (uint64_t)xTaskGetCurrentTaskHandle();
}
