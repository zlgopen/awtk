/**
 * File:   widget_cmd_ext.c
 * Author: aw-vispro
 * Brief:  Extended widget command registry and dispatch (AW_VISPRO).
 *
 * Copyright (c) 2026
 *
 */

#ifdef AW_VISPRO

#include "base/widget_cmd_ext.h"
#include "base/widget_vtable.h"
#include "tkc/darray.h"
#include "tkc/mem.h"
#include "tkc/utils.h"

#define WIDGET_CMD_EXT_REGISTRY_INIT_CAPACITY 8

typedef struct _widget_cmd_ext_entry_t {
  const char* type;
  widget_can_exec_t can_exec;
  widget_exec_ex_t exec_ex;
} widget_cmd_ext_entry_t;

static darray_t* s_cmd_registry = NULL;

static ret_t widget_cmd_ext_entry_destroy(void* data) {
  TKMEM_FREE(data);
  return RET_OK;
}

static widget_cmd_ext_entry_t* widget_cmd_ext_registry_find(const char* type, uint32_t* out_index) {
  uint32_t i = 0;

  if (s_cmd_registry == NULL || type == NULL) {
    return NULL;
  }

  for (i = 0; i < s_cmd_registry->size; i++) {
    widget_cmd_ext_entry_t* entry = (widget_cmd_ext_entry_t*)darray_get(s_cmd_registry, i);
    if (entry != NULL && tk_str_eq(entry->type, type)) {
      if (out_index != NULL) {
        *out_index = i;
      }
      return entry;
    }
  }
  return NULL;
}

ret_t widget_register_cmds(const char* type, widget_can_exec_t can_exec,
                           widget_exec_ex_t exec_ex) {
  uint32_t index = 0;
  widget_cmd_ext_entry_t* entry = NULL;

  return_value_if_fail(type != NULL, RET_BAD_PARAMS);

  entry = widget_cmd_ext_registry_find(type, &index);

  if (can_exec == NULL && exec_ex == NULL) {
    if (entry != NULL) {
      darray_remove_index(s_cmd_registry, index);
    }
    return RET_OK;
  }

  if (entry != NULL) {
    entry->can_exec = can_exec;
    entry->exec_ex = exec_ex;
    return RET_OK;
  }

  if (s_cmd_registry == NULL) {
    s_cmd_registry =
        darray_create(WIDGET_CMD_EXT_REGISTRY_INIT_CAPACITY, widget_cmd_ext_entry_destroy, NULL);
    return_value_if_fail(s_cmd_registry != NULL, RET_OOM);
  }

  entry = TKMEM_ZALLOC(widget_cmd_ext_entry_t);
  return_value_if_fail(entry != NULL, RET_OOM);
  entry->type = type;
  entry->can_exec = can_exec;
  entry->exec_ex = exec_ex;

  if (darray_push(s_cmd_registry, entry) != RET_OK) {
    TKMEM_FREE(entry);
    return RET_OOM;
  }
  return RET_OK;
}

bool_t widget_can_exec(widget_t* widget, const char* name, const char* args) {
  const widget_vtable_t* iter = NULL;
  return_value_if_fail(widget != NULL && widget->vt != NULL && name != NULL, FALSE);

  /* Walk vt chain; the first registered handler that accepts the command wins.
   * A registered type that rejects it does not shadow its parent types. */
  for (iter = widget->vt; iter != NULL; iter = widget_get_parent_vtable(iter)) {
    widget_cmd_ext_entry_t* entry = widget_cmd_ext_registry_find(iter->type, NULL);
    if (entry == NULL || entry->can_exec == NULL) {
      continue;
    }
    if (entry->can_exec(widget, name, args)) {
      return TRUE;
    }
  }

  return widget_exec_builtin_can_exec(name);
}

ret_t widget_exec_ex(widget_t* widget, const char* name, const char* args, value_t* result) {
  const widget_vtable_t* iter = NULL;
  return_value_if_fail(widget != NULL && widget->vt != NULL && name != NULL, RET_BAD_PARAMS);
  return_value_if_fail(result != NULL, RET_BAD_PARAMS);

  /* Walk vt chain; RET_NOT_IMPL means "not handled here", so keep walking to
   * parent types. Any other result (incl. failures) is returned immediately. */
  for (iter = widget->vt; iter != NULL; iter = widget_get_parent_vtable(iter)) {
    widget_cmd_ext_entry_t* entry = widget_cmd_ext_registry_find(iter->type, NULL);
    ret_t ret = RET_NOT_IMPL;
    if (entry == NULL || entry->exec_ex == NULL) {
      continue;
    }
    ret = entry->exec_ex(widget, name, args, result);
    if (ret != RET_NOT_IMPL) {
      return ret;
    }
  }

  /* No registry handler claimed it: fall back to AWTK built-in commands.
   * Only forward to the built-in table for recognized built-in names so that a
   * command's own RET_NOT_FOUND (e.g. no such animator) is not turned into
   * RET_NOT_IMPL. Unknown commands stay RET_NOT_IMPL. */
  if (widget_exec_builtin_can_exec(name)) {
    return widget_exec_builtin(widget, name, args);
  }
  return RET_NOT_IMPL;
}

ret_t widget_exec(widget_t* widget, const char* name, const char* args) {
  value_t result;
  ret_t ret = RET_OK;
  value_set_int(&result, 0);
  ret = widget_exec_ex(widget, name, args, &result);
  value_reset(&result);
  return ret;
}

#endif /*AW_VISPRO*/
