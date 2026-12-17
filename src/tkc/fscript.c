/**
 * File:   fscript.c
 * Author: AWTK Develop Team
 * Brief:  a simple script language
 *
 * Copyright (c) 2020 - 2026 Guangzhou ZHIYUAN Electronics Co.,Ltd.
 *
 */

/**
 * History:
 * ================================================================
 * 2020-11-09 Li XianJing <lixianjing@zlg.cn> created
 *
 */

#include "tkc/mem.h"
#include "tkc/utf8.h"
#include "tkc/utils.h"
#include "tkc/darray.h"
#include "tkc/fscript.h"
#include "tkc/int_str.h"
#include "tkc/buffer.h"
#include "tkc/object_default.h"
#include "tkc/general_factory.h"
#include "tkc/object_locker.h"

#ifndef WITHOUT_FSCRIPT
#define value_id_index(v) (v)->value.id.index
#define value_id_suboffset(v) (v)->value.id.suboffset

static tk_object_t* s_global_obj = NULL;
static tk_object_t* s_consts_obj = NULL;
static const fscript_hooks_t* s_hooks;
static ret_t fscript_locals_create(fscript_t* fscript, const char* name, const value_t* v);

static ret_t fscript_hook_on_init(fscript_t* fscript, const char* code) {
  const fscript_hooks_t* hooks = fscript->hooks != NULL ? fscript->hooks : s_hooks;
  if (hooks != NULL && hooks->on_init != NULL) {
    return hooks->on_init(fscript, code);
  }
  return RET_OK;
}

static ret_t fscript_hook_on_deinit(fscript_t* fscript) {
  const fscript_hooks_t* hooks = fscript->hooks != NULL ? fscript->hooks : s_hooks;
  if (hooks != NULL && hooks->on_deinit != NULL) {
    return hooks->on_deinit(fscript);
  }
  return RET_OK;
}

static ret_t fscript_hook_before_exec(fscript_t* fscript) {
  const fscript_hooks_t* hooks = fscript->hooks != NULL ? fscript->hooks : s_hooks;
  if (hooks != NULL && hooks->before_exec != NULL) {
    return hooks->before_exec(fscript);
  }
  return RET_OK;
}

static ret_t fscript_hook_after_exec(fscript_t* fscript) {
  const fscript_hooks_t* hooks = fscript->hooks != NULL ? fscript->hooks : s_hooks;
  if (hooks != NULL && hooks->after_exec != NULL) {
    return hooks->after_exec(fscript);
  }
  return RET_OK;
}

static ret_t fscript_hook_set_var(fscript_t* fscript, const char* name, const value_t* v) {
  const fscript_hooks_t* hooks = fscript->hooks != NULL ? fscript->hooks : s_hooks;
  if (hooks != NULL && hooks->set_var != NULL) {
    return hooks->set_var(fscript, name, v);
  }
  return RET_NOT_IMPL;
}

static ret_t fscript_hook_exec_func(fscript_t* fscript, const char* name, fscript_func_call_t* iter,
                                    value_t* result) {
  const fscript_hooks_t* hooks = fscript->hooks != NULL ? fscript->hooks : s_hooks;
  if (hooks != NULL && hooks->exec_func != NULL) {
    return hooks->exec_func(fscript, name, iter, result);
  }
  return RET_NOT_IMPL;
}

ret_t fscript_set_hooks(const fscript_hooks_t* hooks) {
  s_hooks = hooks;
  return RET_OK;
}

ret_t fscript_set_self_hooks(fscript_t* fscript, const fscript_hooks_t* hooks) {
  return_value_if_fail(fscript != NULL, RET_BAD_PARAMS);
  fscript->hooks = hooks;
  return RET_OK;
}

static ret_t func_function_def(fscript_t* fscript, fscript_args_t* args, value_t* result) {
  return RET_OK;
}
static ret_t func_if(fscript_t* fscript, fscript_args_t* args, value_t* result) {
  return RET_OK;
}
static ret_t func_while(fscript_t* fscript, fscript_args_t* args, value_t* result) {
  return RET_OK;
}
static ret_t func_until(fscript_t* fscript, fscript_args_t* args, value_t* result) {
  return RET_OK;
}
static ret_t func_repeat_times(fscript_t* fscript, fscript_args_t* args, value_t* result) {
  return RET_OK;
}
static ret_t func_repeat(fscript_t* fscript, fscript_args_t* args, value_t* result) {
  return RET_OK;
}
static ret_t func_for(fscript_t* fscript, fscript_args_t* args, value_t* result) {
  return RET_OK;
}
static ret_t func_for_in(fscript_t* fscript, fscript_args_t* args, value_t* result) {
  return RET_OK;
}
static ret_t func_noop(fscript_t* fscript, fscript_args_t* args, value_t* result) {
  return RET_OK;
}
static ret_t func_pending(fscript_t* fscript, fscript_args_t* args, value_t* result) {
  return RET_OK;
}
static ret_t func_return(fscript_t* fscript, fscript_args_t* args, value_t* result) {
  if (args->size > 0) {
    value_deep_copy(result, args->args);
  }
  fscript->returned = TRUE;
  return RET_OK;
}
static ret_t func_get(fscript_t* fscript, fscript_args_t* args, value_t* result);
static ret_t func_set(fscript_t* fscript, fscript_args_t* args, value_t* result);
static ret_t func_unset(fscript_t* fscript, fscript_args_t* args, value_t* result);
static ret_t func_set_local(fscript_t* fscript, fscript_args_t* args, value_t* result);
static ret_t fscript_func_call_init_func(fscript_func_call_t* call, tk_object_t* obj,
                                         tk_object_t* funcs_def, const char* name, uint32_t size);

ret_t fscript_ensure_locals(fscript_t* fscript) {
  return_value_if_fail(fscript != NULL, RET_BAD_PARAMS);

  if (fscript->locals == NULL) {
    fscript->locals = darray_create(5, (tk_destroy_t)named_value_destroy,
                                    (tk_compare_t)named_value_compare_by_name);
  }

  return fscript->locals != NULL ? RET_OK : RET_FAIL;
}

ret_t fscript_ensure_locals_by_symbols(fscript_t* fscript) {
  value_t v;
  uint32_t i = 0;
  const char* id = NULL;
  return_value_if_fail(fscript != NULL, RET_BAD_PARAMS);

  if (fscript->symbols != NULL) {
    memset(&v, 0x00, sizeof(value_t));
    for (i = 0; i < fscript->symbols->size; i++) {
      id = (const char*)darray_get(fscript->symbols, i);
      fscript_locals_create(fscript, id, &v);
    }
  }

  return RET_OK;
}

static ret_t fscript_locals_remove(fscript_t* fscript, uint32_t index) {
  named_value_t* nv = (named_value_t*)(fscript->locals->elms[index]);
  return value_reset(&(nv->value));
}

static tk_object_t* fscript_locals_get_object(fscript_t* fscript, const char* name) {
  named_value_t* nv = (named_value_t*)darray_find(fscript->locals, (void*)name);

  return nv != NULL ? value_object(&(nv->value)) : NULL;
}

static ret_t fscript_locals_get(fscript_t* fscript, const value_t* name, value_t* v) {
  int32_t index = value_id_index(name);
  int32_t suboffset = value_id_suboffset(name);
  named_value_t* nv = (named_value_t*)(fscript->locals->elms[index]);
  return_value_if_fail(nv != NULL, RET_FAIL);

  if (!suboffset) {
    return value_copy(v, &(nv->value));
  } else {
    tk_object_t* obj = value_object(&(nv->value));
    const char* subname = value_id(name) + suboffset;
    return_value_if_fail(obj != NULL, RET_BAD_PARAMS);

    return tk_object_get_prop(obj, subname, v);
  }
}

static ret_t fscript_locals_set_with_index(fscript_t* fscript, uint32_t index, const value_t* v) {
  named_value_t* nv = (named_value_t*)(fscript->locals->elms[index]);
  return value_replace(&(nv->value), v, TRUE);
}

static ret_t fscript_locals_set(fscript_t* fscript, const value_t* name, value_t* v) {
  int32_t index = value_id_index(name);
  int32_t suboffset = value_id_suboffset(name);
  named_value_t* nv = (named_value_t*)(fscript->locals->elms[index]);
  if (!suboffset) {
    return fscript_locals_set_with_index(fscript, index, v);
  } else {
    tk_object_t* obj = value_object(&(nv->value));
    const char* subname = value_id(name) + suboffset;
    return_value_if_fail(obj != NULL, RET_BAD_PARAMS);

    return tk_object_set_prop(obj, subname, v);
  }
}

static ret_t fscript_locals_create(fscript_t* fscript, const char* name, const value_t* v) {
  int32_t index = 0;
  named_value_t* nv = NULL;
  return_value_if_fail(fscript_ensure_locals(fscript) == RET_OK, RET_BAD_PARAMS);
  index = darray_find_index(fscript->locals, (void*)name);

  if (index >= 0) {
    if (fscript->symbols != NULL && darray_find_index(fscript->symbols, (void*)name) < 0) {
      char msg[128];
      tk_snprintf(msg, sizeof(msg) - 1, "duplicated var name \"%s\".", name);
      fscript_set_error(fscript, RET_FAIL, "<>", msg);
    }
    return fscript_locals_set_with_index(fscript, index, v);
  }

  nv = named_value_create_ex(name, v);
  return_value_if_fail(nv != NULL, RET_BAD_PARAMS);

  if (darray_push_unique(fscript->locals, nv) != RET_OK) {
    named_value_destroy(nv);
    return RET_FAIL;
  }
  return RET_OK;
}

static ret_t fscript_locals_destroy(fscript_t* fscript) {
  return_value_if_fail(fscript != NULL, RET_BAD_PARAMS);
  if (fscript->locals != NULL) {
    darray_destroy(fscript->locals);
    fscript->locals = NULL;
  }
  return RET_OK;
}

static ret_t fscript_exec_func(fscript_t* fscript, const char* name, fscript_func_call_t* iter,
                               value_t* result) {
  ret_t ret = fscript_hook_exec_func(fscript, name, iter, result);
  if (ret == RET_NOT_IMPL) {
    ret = fscript_exec_func_default(fscript, iter, result);
  }

  return ret;
}

static ret_t ret_name_from_value(ret_t value, const char** name);

ret_t fscript_set_error(fscript_t* fscript, ret_t code, const char* func, const char* message) {
  fscript->error_code = code;
  fscript->error_message = tk_str_copy(fscript->error_message, message);

  if (fscript->curr != NULL) {
    fscript->error_func = fscript->curr;
    fscript->error_row = fscript->curr->row;
    fscript->error_col = fscript->curr->col;

    if (code != RET_OK) {
      const char* code_str = NULL;
      const char* name = fscript->name != NULL ? fscript->name : "";
      if (ret_name_from_value(code, &code_str) == RET_OK) {
        log_debug("%s(%d:%d): %s code=%s %s\n", name, fscript->curr->row, fscript->curr->col, func,
                  code_str, message);
      } else {
        log_debug("%s(%d:%d): %s code=%d %s\n", name, fscript->curr->row, fscript->curr->col, func,
                  code, message);
      }
    }
  }

  if (fscript->on_error != NULL) {
    fscript->on_error(fscript->on_error_ctx, fscript);
  }

  return RET_OK;
}

ret_t fscript_set_on_error(fscript_t* fscript, fscript_on_error_t on_error, void* ctx) {
  return_value_if_fail(fscript != NULL, RET_BAD_PARAMS);
  fscript->on_error = on_error;
  fscript->on_error_ctx = ctx;

  return RET_OK;
}

ret_t fscript_set_print_func(fscript_t* fscript, fscript_func_t print) {
  return_value_if_fail(fscript != NULL, RET_BAD_PARAMS);

  fscript->print = print;

  return RET_OK;
}

static bool_t value_is_digit(value_t* v) {
  uint32_t type = 0;
  bool_t ret = TRUE;
  return_value_if_fail(v != NULL, FALSE);

  type = v->type;
  if (type == VALUE_TYPE_INVALID || type == VALUE_TYPE_POINTER || type == VALUE_TYPE_STRING ||
      type == VALUE_TYPE_WSTRING || type == VALUE_TYPE_OBJECT || type == VALUE_TYPE_SIZED_STRING ||
      type == VALUE_TYPE_BINARY || type == VALUE_TYPE_UBJSON) {
    ret = FALSE;
  }

  return ret;
}

static ret_t func_args_extend(fscript_args_t* args) {
  if (args->size < args->capacity) {
    return RET_OK;
  }

  if (args->capacity < FSCRIPT_MAX_ARGS) {
    value_t* new_args = NULL;
    uint16_t capacity = args->capacity + 2;
    capacity = tk_min(capacity, FSCRIPT_MAX_ARGS);
    new_args = TKMEM_REALLOC(args->args, capacity * sizeof(value_t));
    return_value_if_fail(new_args != NULL, RET_OOM);
    args->args = new_args;
    args->capacity = capacity;
    return RET_OK;
  }

  return RET_FAIL;
}

static ret_t func_args_push(fscript_args_t* args, value_t* v) {
  return_value_if_fail(v != NULL && func_args_extend(args) == RET_OK, RET_BAD_PARAMS);
  args->args[args->size++] = *v;
  v->free_handle = FALSE;
  value_reset(v);

  return RET_OK;
}

static ret_t func_args_init(fscript_args_t* args, uint16_t init_args_capacity) {
  memset(args, 0x00, sizeof(fscript_args_t));
  if (init_args_capacity > 0) {
    args->args = TKMEM_ZALLOCN(value_t, init_args_capacity);
    return_value_if_fail(args->args != NULL, RET_OOM);
    args->capacity = init_args_capacity;
  }

  return RET_OK;
}

static ret_t fscript_func_call_destroy(fscript_func_call_t* call);

static ret_t func_args_reset(fscript_args_t* args) {
  uint32_t i = 0;
  for (i = 0; i < args->size; i++) {
    value_t* v = args->args + i;
    if (v->type == VALUE_TYPE_FSCRIPT_FUNC) {
      fscript_func_call_destroy(value_func(v));
    }
    value_reset(args->args + i);
  }

  return RET_OK;
}

static ret_t func_args_deinit(fscript_args_t* args) {
  func_args_reset(args);
  TKMEM_FREE(args->args);
  memset(args, 0x00, sizeof(fscript_args_t));

  return RET_OK;
}

static ret_t fscript_func_call_destroy(fscript_func_call_t* call) {
  fscript_func_call_t* iter = call;
  fscript_func_call_t* next = NULL;

  while (iter != NULL) {
    if (iter->func == func_pending) {
      TKMEM_FREE(iter->ctx);
    }
    next = iter->next;
    func_args_deinit(&(iter->args));
    TKMEM_FREE(iter);
    iter = next;
  }

  return RET_OK;
}

static fscript_function_def_t* fscript_function_def_create(const char* name,
                                                           fscript_func_call_t* body) {
  fscript_function_def_t* func = TKMEM_ZALLOC(fscript_function_def_t);
  return_value_if_fail(func != NULL, NULL);
  func->body = body;
  func->name = tk_strdup(name);

  darray_init(&(func->params), 3, default_destroy, NULL);
  return func;
}

static ret_t fscript_function_def_destroy(fscript_function_def_t* func) {
  return_value_if_fail(func != NULL, RET_BAD_PARAMS);
  darray_deinit(&(func->params));
  fscript_func_call_destroy(func->body);
  TKMEM_FREE(func->name);
  memset(func, 0x00, sizeof(fscript_function_def_t));
  TKMEM_FREE(func);

  return RET_OK;
}

static ret_t fscript_function_def_add_param(fscript_function_def_t* func, const char* name) {
  return_value_if_fail(func != NULL, RET_BAD_PARAMS);
  return darray_push(&(func->params), tk_strdup(name));
}

typedef enum _token_type_t {
  TOKEN_ID = 1,
  TOKEN_VAR,
  TOKEN_FUNC,
  TOKEN_RETURN,
  TOKEN_FUNC_DEF,
  TOKEN_STR,
  TOKEN_NUMBER,
  TOKEN_LPAREN,
  TOKEN_RPAREN,
  TOKEN_LBRACKET,
  TOKEN_RBRACKET,
  TOKEN_COMMA,
  TOKEN_SEMICOLON,
  /*for expr*/
  TOKEN_QUESTION,
  TOKEN_COLON,
  TOKEN_EOF
} token_type_t;

typedef struct _token_t {
  const char* token;
  token_type_t type;
  uint32_t size;
  bool_t valid;
} token_t;

typedef struct _fscript_parser_t {
  tk_object_t* obj;
  token_t token;
  char* code_id;
  const char* str;
  const char* cursor;

  char c;
  str_t temp;
  uint16_t row;
  uint16_t col;
  tk_object_t* funcs_def;
  fscript_func_call_t* first;
  fscript_parser_error_t* error;
  bool_t keep_func_name;
  darray_t* symbols;
} fscript_parser_t;

static ret_t fexpr_parse(fscript_parser_t* parser, value_t* result);
static ret_t fscript_parse_statements(fscript_parser_t* parser, fscript_func_call_t* acall);
static fscript_func_call_t* fscript_func_call_create(fscript_parser_t* parser, const char* name,
                                                     uint32_t size);

static ret_t ret_name_to_value(const char* name, value_t* v) {
  bool_t valid = FALSE;
  ret_t ret = tk_ret_from_str(name, &valid);
  if (valid) {
    value_set_int32(v, ret);
    return RET_OK;
  }
  value_set_int32(v, RET_FAIL);
  return RET_NOT_FOUND;
}

static ret_t ret_name_from_value(ret_t value, const char** name) {
  char buf[TK_NUM_MAX_LEN + 1];
  const char* ret_str = tk_ret_to_str(value, buf);
  if (ret_str != buf) {
    *name = ret_str;
    return RET_OK;
  }
  return RET_NOT_FOUND;
}

static ret_t fscript_get_var(fscript_t* fscript, const char* name, value_t* value) {
  if (tk_str_eq_with_len(name, "RET_", 4)) {
    return ret_name_to_value(name + 4, value);
  }

  value_set_str(value, NULL);
  return_value_if_fail(name != NULL, RET_BAD_PARAMS);
  if (*name == '$') {
    name += 1;
  }

  if (strncmp(name, FSCRIPT_STR_GLOBAL_PREFIX, FSCRIPT_GLOBAL_PREFIX_LEN) == 0) {
    return tk_object_get_prop(fscript_get_global_object(), name + FSCRIPT_GLOBAL_PREFIX_LEN, value);
  }

  return tk_object_get_prop(fscript->obj, name, value);
}

ret_t fscript_set_var_default(fscript_t* fscript, const char* name, const value_t* value) {
  if (strncmp(name, FSCRIPT_STR_GLOBAL_PREFIX, FSCRIPT_GLOBAL_PREFIX_LEN) == 0) {
    return tk_object_set_prop(fscript_get_global_object(), name + FSCRIPT_GLOBAL_PREFIX_LEN, value);
  }

  return tk_object_set_prop(fscript->obj, name, value);
}

ret_t fscript_set_var(fscript_t* fscript, const char* name, const value_t* value) {
  ret_t ret = fscript_hook_set_var(fscript, name, value);
  if (ret == RET_NOT_IMPL) {
    ret = fscript_set_var_default(fscript, name, value);
  }

  return ret;
}

static ret_t fscript_eval_arg(fscript_t* fscript, fscript_func_call_t* iter, uint32_t i,
                              value_t* d) {
  value_t v;
  value_t* s = iter->args.args + i;
  value_set_str(&v, NULL);
  value_set_str(d, NULL);
  if (s->type == VALUE_TYPE_FSCRIPT_ID) {
    if ((iter->func == func_set_local || iter->func == func_set || iter->func == func_unset ||
         iter->func == func_get) &&
        i == 0) {
      value_copy(d, s); /*func_set accept id/str as first param*/
    } else {
      const char* name = value_id(s);
      ENSURE(name);
      if (value_id_index(s) >= 0) {
        return fscript_locals_get(fscript, s, d);
      }

      if (fscript->loop_count > 0) {
        if (tk_str_eq(name, "break")) {
          fscript->breaked = TRUE;
          return RET_OK;
        } else if (tk_str_eq(name, "continue")) {
          fscript->continued = TRUE;
          return RET_OK;
        }
      } else if (tk_str_eq(name, "return")) {
        fscript->returned = TRUE;
        value_set_int(d, 0);
        return RET_OK;
      } else if (*name == '.') {
        value_copy(d, s);
        return RET_OK;
      }

      if (tk_str_start_with(name, FSCRIPT_CONSTS_PREFIX)) {
        name += sizeof(FSCRIPT_CONSTS_PREFIX) - 1;
        if (tk_object_get_prop(s_consts_obj, name, d) == RET_OK) {
          value_reset(s);
          value_copy(s, d);
          return RET_OK;
        }
      }

      if (fscript_get_var(fscript, name, d) != RET_OK) {
        if (name == NULL || *name != '$') {
          char msg[128];
          tk_snprintf(msg, sizeof(msg) - 1, "not found var %s", name);
          fscript_set_error(fscript, RET_NOT_FOUND, "get_var", msg);
          value_set_str(d, value_id(s));
        } else if (*name == '$') {
          value_reset(d);
        }
      }
    }
  } else if (s->type == VALUE_TYPE_FSCRIPT_FUNC) {
    fscript_exec_func(fscript, NULL, value_func(s), d);
  } else {
    value_copy(d, s);
  }

  return RET_OK;
}

static ret_t fscript_exec_if(fscript_t* fscript, fscript_func_call_t* iter, value_t* result) {
  uint32_t i = 0;
  uint32_t n = 0;
  value_t condition;
  return_value_if_fail(iter->args.size >= 2, RET_FAIL);

  n = iter->args.size / 2;
  for (i = 0; i < n; i++) {
    value_set_bool(&condition, FALSE);
    return_value_if_fail(fscript_eval_arg(fscript, iter, 2 * i, &condition) == RET_OK, RET_FAIL);
    if (value_bool(&condition)) {
      return fscript_eval_arg(fscript, iter, 2 * i + 1, result);
    }
  }

  if ((2 * i) < iter->args.size) {
    return fscript_eval_arg(fscript, iter, 2 * i, result);
  } else {
    value_set_int(result, 0);
    return RET_OK;
  }
}

static ret_t fscript_exec_loop_body(fscript_t* fscript, fscript_func_call_t* iter, uint32_t start,
                                    value_t* result, bool_t* done) {
  uint32_t i = 1;
  for (i = start; i < iter->args.size; i++) {
    value_reset(result);
    fscript_eval_arg(fscript, iter, i, result);
    if (fscript->breaked) {
      *done = TRUE;
      fscript->breaked = FALSE;
      break;
    } else if (fscript->returned) {
      *done = TRUE;
    } else if (fscript->continued) {
      fscript->continued = FALSE;
      break;
    }
  }

  return RET_OK;
}

static ret_t fscript_exec_while_or_until(fscript_t* fscript, fscript_func_call_t* iter,
                                         value_t* result, bool_t is_while) {
  value_t condition;
  bool_t done = FALSE;
  FSCRIPT_FUNC_CHECK(iter->args.size > 1, RET_FAIL);

  fscript->loop_count++;
  value_set_int(&condition, 0);
  while (!done && fscript_eval_arg(fscript, iter, 0, &condition) == RET_OK) {
    if (is_while ? !value_bool(&condition) : value_bool(&condition)) {
      break;
    }
    fscript_exec_loop_body(fscript, iter, 1, result, &done);
  }
  fscript->loop_count--;

  return RET_OK;
}

/*repeat(a, 0, 100, 1) {*/
static ret_t fscript_exec_repeat(fscript_t* fscript, fscript_func_call_t* iter, value_t* result) {
  value_t v;
  int32_t start = 0;
  int32_t end = 0;
  int32_t delta = 0;
  bool_t done = FALSE;
  value_t* var = iter->args.args;
  int32_t index = value_id_index(var);
  const char* name = value_id(iter->args.args);
  FSCRIPT_FUNC_CHECK(iter->args.size > 4, RET_FAIL);

  FSCRIPT_FUNC_CHECK(fscript_eval_arg(fscript, iter, 1, &v) == RET_OK, RET_BAD_PARAMS);
  start = value_int(&v);
  FSCRIPT_FUNC_CHECK(fscript_eval_arg(fscript, iter, 2, &v) == RET_OK, RET_BAD_PARAMS);
  end = value_int(&v);
  FSCRIPT_FUNC_CHECK(fscript_eval_arg(fscript, iter, 3, &v) == RET_OK, RET_BAD_PARAMS);
  delta = value_int(&v);

  fscript->loop_count++;
  while ((start != end) && !done) {
    value_set_int(&v, start);
    if (index >= 0) {
      break_if_fail(fscript_locals_set(fscript, var, &v) == RET_OK);
    } else {
      break_if_fail(fscript_set_var(fscript, name, &v) == RET_OK);
    }
    fscript_exec_loop_body(fscript, iter, 4, result, &done);
    start += delta;
  }
  fscript->loop_count--;

  return RET_OK;
}

static ret_t fscript_exec_for(fscript_t* fscript, fscript_func_call_t* iter, value_t* result) {
  value_t v;
  bool_t done = FALSE;
  FSCRIPT_FUNC_CHECK(iter->args.size > 3, RET_FAIL);
  FSCRIPT_FUNC_CHECK(fscript_eval_arg(fscript, iter, 0, &v) == RET_OK, RET_BAD_PARAMS);

  fscript->loop_count++;
  while (!done) {
    break_if_fail(fscript_eval_arg(fscript, iter, 1, &v) == RET_OK);
    if (!value_bool(&v)) {
      break;
    }
    fscript_exec_loop_body(fscript, iter, 3, result, &done);
    break_if_fail(fscript_eval_arg(fscript, iter, 2, &v) == RET_OK);
  }
  fscript->loop_count--;

  return RET_OK;
}

static ret_t fscript_exec_for_in(fscript_t* fscript, fscript_func_call_t* iter, value_t* result) {
  value_t v;
  char prop[32];
  uint32_t i = 0;
  uint32_t n = 0;
  bool_t done = FALSE;
  tk_object_t* obj = NULL;
  value_t* var = iter->args.args;
  int32_t index = value_id_index(var);
  const char* name = value_id(var);

  FSCRIPT_FUNC_CHECK(iter->args.size > 2, RET_FAIL);
  FSCRIPT_FUNC_CHECK(fscript_eval_arg(fscript, iter, 1, &v) == RET_OK, RET_BAD_PARAMS);
  obj = value_object(&v);
  FSCRIPT_FUNC_CHECK(obj != NULL, RET_FAIL);

  fscript->loop_count++;
  n = tk_object_get_prop_int(obj, TK_OBJECT_PROP_SIZE, 0);
  for (i = 0; ((i < n) && !done); i++) {
    tk_snprintf(prop, sizeof(prop) - 1, "[%u]", i);
    break_if_fail(tk_object_get_prop(obj, prop, &v) == RET_OK);

    if (index >= 0) {
      fscript_locals_set(fscript, var, &v);
    } else {
      fscript_set_var(fscript, name, &v);
    }
    fscript_exec_loop_body(fscript, iter, 2, result, &done);
  }
  fscript->loop_count--;

  return RET_OK;
}

static ret_t fscript_exec_repeat_times(fscript_t* fscript, fscript_func_call_t* iter,
                                       value_t* result) {
  value_t v;
  uint32_t i = 0;
  uint32_t n = 0;
  bool_t done = FALSE;
  FSCRIPT_FUNC_CHECK(iter->args.size > 1, RET_FAIL);
  FSCRIPT_FUNC_CHECK(fscript_eval_arg(fscript, iter, 0, &v) == RET_OK, RET_BAD_PARAMS);

  n = value_int(&v);
  fscript->loop_count++;
  for (i = 0; i < n && !done; i++) {
    fscript_exec_loop_body(fscript, iter, 1, result, &done);
  }
  fscript->loop_count--;

  return RET_OK;
}
static ret_t fscript_exec_while(fscript_t* fscript, fscript_func_call_t* iter, value_t* result) {
  return fscript_exec_while_or_until(fscript, iter, result, TRUE);
}

static ret_t fscript_exec_until(fscript_t* fscript, fscript_func_call_t* iter, value_t* result) {
  return fscript_exec_while_or_until(fscript, iter, result, FALSE);
}

static ret_t fscript_exec_core_func(fscript_t* fscript, fscript_func_call_t* iter,
                                    value_t* result) {
  if (iter->func == func_if) {
    return fscript_exec_if(fscript, iter, result);
  } else if (iter->func == func_while) {
    return fscript_exec_while(fscript, iter, result);
  } else if (iter->func == func_until) {
    return fscript_exec_until(fscript, iter, result);
  } else if (iter->func == func_repeat) {
    return fscript_exec_repeat(fscript, iter, result);
  } else if (iter->func == func_for) {
    return fscript_exec_for(fscript, iter, result);
  } else if (iter->func == func_for_in) {
    return fscript_exec_for_in(fscript, iter, result);
  } else if (iter->func == func_repeat_times) {
    return fscript_exec_repeat_times(fscript, iter, result);
  } else if (iter->func == func_function_def) {
    return RET_OK;
  }

  return RET_NOT_FOUND;
}

static ret_t fscript_exec_ext_func(fscript_t* fscript, fscript_func_call_t* iter, value_t* result) {
  value_t v;
  uint32_t i = 0;
  ret_t ret = RET_OK;
  fscript_args_t args;
  value_t args_values[5];

  value_set_int(&v, 0);
  if (iter->args.size <= ARRAY_SIZE(args_values)) {
    memset(&args, 0x00, sizeof(args));
    memset(&args_values, 0x00, sizeof(args_values));
    args.capacity = ARRAY_SIZE(args_values);
    args.args = args_values;
  } else {
    func_args_init(&args, iter->args.size);
  }
  args.size = iter->args.size;

  return_value_if_fail((args.args != NULL || args.size == 0), RET_OOM);
  for (i = 0; i < iter->args.size; i++) {
    ret = fscript_eval_arg(fscript, iter, i, args.args + i);
    if (fscript->breaked || fscript->continued || fscript->returned) {
      value_deep_copy(result, args.args + i);
      if (iter->args.size <= ARRAY_SIZE(args_values)) {
        func_args_reset(&args);
      } else {
        func_args_deinit(&args);
      }
      return RET_OK;
    }
  }

  value_set_int(result, 0);
  fscript->curr = iter;
  ret = iter->func(fscript, &args, result);

  if (iter->args.size <= ARRAY_SIZE(args_values)) {
    func_args_reset(&args);
  } else {
    func_args_deinit(&args);
  }

  return ret;
}

ret_t fscript_exec_func_default(fscript_t* fscript, fscript_func_call_t* iter, value_t* result) {
  fscript->curr = iter;
  result->type = VALUE_TYPE_INVALID;

  if (iter->func == func_pending && iter->ctx != NULL) {
    tk_object_t* obj = NULL;
    void* ctx = iter->ctx;
    char* name = (char*)(iter->ctx);
    char* p = strchr(name, '.');
    iter->ctx = NULL;

    if (p != NULL) {
      *p = '\0';
      obj = fscript_locals_get_object(fscript, name);
      name = p + 1;
    }
    obj = obj != NULL ? obj : fscript->obj;
    fscript_func_call_init_func(iter, obj, fscript->funcs_def, name, tk_strlen(name));

    if (iter->func == func_noop) {
      log_warn("not found func %s\n", name);
    }
    TKMEM_FREE(ctx);
  }

  if (fscript_exec_core_func(fscript, iter, result) == RET_NOT_FOUND) {
    return_value_if_fail(fscript_exec_ext_func(fscript, iter, result) == RET_OK, RET_FAIL);
  }

  return RET_OK;
}

ret_t fscript_exec(fscript_t* fscript, value_t* result) {
  fscript_func_call_t* iter = NULL;
  return_value_if_fail(fscript != NULL, RET_FAIL);

  do {
    fscript->rerun = FALSE;
    fscript_hook_before_exec(fscript);
    fscript_ensure_locals_by_symbols(fscript);

    value_set_str(result, NULL);
    iter = fscript->first;
    while (iter != NULL) {
      break_if_fail(iter->func != NULL);
      value_reset(result);
      break_if_fail(fscript_exec_func(fscript, NULL, iter, result) == RET_OK);
      if (fscript->returned) {
        fscript->returned = FALSE;
        break;
      }
      iter = iter->next;
    }
    fscript_hook_after_exec(fscript);
    fscript_locals_destroy(fscript);
  } while (fscript->rerun);

  return RET_OK;
}

static ret_t on_free_func_def(void* ctx, const void* data) {
  named_value_t* iter = (named_value_t*)(data);
  fscript_function_def_destroy(value_func_def(&(iter->value)));

  return RET_OK;
}

ret_t fscript_clean(fscript_t* fscript) {
  return_value_if_fail(fscript != NULL, RET_BAD_PARAMS);

  str_reset(&(fscript->str));
  fscript_locals_destroy(fscript);

  if (fscript->symbols) {
    darray_destroy(fscript->symbols);
  }

  if (fscript->funcs_def != NULL) {
    tk_object_foreach_prop(fscript->funcs_def, on_free_func_def, NULL);
    TK_OBJECT_UNREF(fscript->funcs_def);
  }

  TK_OBJECT_UNREF(fscript->funcs_def);
  TKMEM_FREE(fscript->error_message);
  TKMEM_FREE(fscript->code_id);
  TKMEM_FREE(fscript->name);

  if (fscript->first != NULL) {
    fscript_func_call_destroy(fscript->first);
    fscript->first = NULL;
  }

  return RET_OK;
}

static ret_t fscript_reset(fscript_t* fscript) {
  return_value_if_fail(fscript != NULL, RET_FAIL);

  fscript_hook_on_deinit(fscript);
  fscript_clean(fscript);

  tk_object_unref_by_lifecycle(fscript->obj, fscript->obj_life);
  memset(fscript, 0x00, sizeof(fscript_t));

  return RET_OK;
}

ret_t fscript_deinit(fscript_t* fscript) {
  return fscript_reset(fscript);
}

ret_t fscript_destroy(fscript_t* fscript) {
  return_value_if_fail(fscript != NULL, RET_FAIL);
  if (fscript->obj == NULL) {
    return RET_FAIL;
  }

  fscript_deinit(fscript);

  TKMEM_FREE(fscript);

  return RET_OK;
}

static ret_t fscript_parser_init(fscript_parser_t* parser, tk_object_t* obj, const char* str,
                                 fscript_parser_error_t* error) {
  memset(parser, 0x00, sizeof(fscript_parser_t));

  parser->obj = obj;
  parser->str = str;
  parser->cursor = str;
  parser->error = error;
  parser->symbols = darray_create(5, NULL, (tk_compare_t)tk_str_cmp);

  str_init(&(parser->temp), FSCRIPT_STR_CAPACITY);

  return RET_OK;
}

static ret_t fscript_parser_deinit(fscript_parser_t* parser) {
  str_reset(&(parser->temp));
  TKMEM_FREE(parser->code_id);
  fscript_func_call_destroy(parser->first);
  if (parser->symbols != NULL) {
    darray_destroy(parser->symbols);
  }
  if (parser->funcs_def != NULL) {
    tk_object_foreach_prop(parser->funcs_def, on_free_func_def, NULL);
  }
  TK_OBJECT_UNREF(parser->funcs_def);

  return RET_OK;
}

static char fscript_parser_peek_char(fscript_parser_t* parser) {
  return_value_if_fail(parser != NULL, '\0');

  if (parser->c) {
    return parser->c;
  }

  return parser->cursor[0];
}

static char fscript_parser_peek_next_non_space_char(fscript_parser_t* parser) {
  char c = '\0';
  const char* p = parser->cursor;
  return_value_if_fail(parser != NULL, c);

  if (parser->c && !tk_isspace(parser->c)) {
    return parser->c;
  }

  while (*p) {
    if (!tk_isspace(*p)) {
      return *p;
    } else {
      p++;
    }
  }

  return c;
}

static char fscript_parser_get_char(fscript_parser_t* parser) {
  char c = '\0';
  return_value_if_fail(parser != NULL, c);
  if (parser->c) {
    c = parser->c;
    parser->c = '\0';
    return c;
  }

  c = parser->cursor[0];
  if (c) {
    if (c == '\n') {
      parser->row++;
      parser->col = 0;
    } else {
      parser->col++;
    }

    parser->cursor++;
  }

  return c;
}

static ret_t fscript_parser_unget_char(fscript_parser_t* parser, char c) {
  return_value_if_fail(parser->cursor > parser->str, RET_BAD_PARAMS);
  parser->c = c;
  return RET_OK;
}

static ret_t fscript_parser_set_error(fscript_parser_t* parser, const char* str) {
  return_value_if_fail(parser != NULL && str != NULL, RET_BAD_PARAMS);

  if (parser->error != NULL) {
    parser->error->row = parser->row;
    parser->error->col = parser->col;
    parser->error->offset = parser->cursor - parser->str;
    parser->error->message = tk_str_copy(parser->error->message, str);
    parser->error->token = tk_str_copy(parser->error->token, parser->token.token);
  }

  log_warn("code: \"%s\"\n", parser->str);
  log_warn("token: \"%s\"\n", parser->token.token);
  log_warn("at line(%u) col (%u): %s\n", parser->row, parser->col, str);

  return RET_FAIL;
}

static ret_t fscript_parser_skip_seperators(fscript_parser_t* parser) {
  char c = '\0';
  do {
    c = fscript_parser_get_char(parser);
  } while (tk_isspace(c));
  fscript_parser_unget_char(parser, c);

  return RET_OK;
}

#define STR_CODE_ID_START "code_id(\""
#define STR_CODE_ID_END "\")"

char* fscript_get_code_id(const char* str) {
  const char* end = NULL;
  const char* start = NULL;
  return_value_if_fail(str != NULL, NULL);

  start = strstr(str, STR_CODE_ID_START);
  if (start != NULL) {
    start += strlen(STR_CODE_ID_START);
    end = strstr(start, STR_CODE_ID_END);
    if (end != NULL) {
      return tk_strndup(start, end - start);
    }
  }

  return NULL;
}

static ret_t fscript_parser_skip_line_comment(fscript_parser_t* parser) {
  char c = '\0';
  str_t* str = &(parser->temp);
  str_clear(str);
  do {
    c = fscript_parser_get_char(parser);
    str_append_char(str, c);
  } while (c != '\0' && c != '\r' && c != '\n');

  if (str->size > sizeof(STR_CODE_ID_START)) {
    char* code_id = fscript_get_code_id(str->str);
    if (code_id != NULL) {
      TKMEM_FREE(parser->code_id);
      parser->code_id = code_id;
      log_debug("code_id:%s\n", parser->code_id);
    }
  }

  return RET_OK;
}

static ret_t fscript_parser_skip_block_comment(fscript_parser_t* parser) {
  char c = '\0';
  do {
    c = fscript_parser_get_char(parser);
    if (c == '*' && parser->cursor[0] == '/') {
      c = fscript_parser_get_char(parser);
      break;
    }
  } while (c != '\0');

  return RET_OK;
}

static ret_t fscript_parser_skip_seperators_and_comments(fscript_parser_t* parser) {
  char c = '\0';

  while (TRUE) {
    fscript_parser_skip_seperators(parser);
    c = fscript_parser_get_char(parser);
    if (c == '/') {
      if (parser->cursor[0] == '/') {
        c = fscript_parser_get_char(parser);
        fscript_parser_skip_line_comment(parser);
      } else if (parser->cursor[0] == '*') {
        c = fscript_parser_get_char(parser);
        fscript_parser_skip_block_comment(parser);
      } else {
        break;
      }
    } else {
      break;
    }
  }

  if (c) {
    parser->cursor--;
    if (parser->col > 0) {
      parser->col--;
    }
  }

  return RET_OK;
}

#define TOKEN_INIT(t, ttype, str) \
  do {                            \
    (t)->type = (ttype);          \
    (t)->token = (str)->str;      \
    (t)->size = (str)->size;      \
  } while (0)

static ret_t fscript_parser_parse_str(fscript_parser_t* parser, char quota) {
  char c = '\0';
  bool_t escape = FALSE;
  str_t* str = &(parser->temp);
  token_t* t = &(parser->token);

  str_set(str, "");
  do {
    c = fscript_parser_get_char(parser);
    if (escape) {
      if (c == 'r') {
        str_append_char(str, '\r');
      } else if (c == 'n') {
        str_append_char(str, '\n');
      } else if (c == 't') {
        str_append_char(str, '\t');
      } else {
        str_append_char(str, c);
      }
      escape = FALSE;
      continue;
    }

    if (c == quota || c == '\0') {
      break;
    } else if (c == '\\') {
      escape = TRUE;
      continue;
    }
    str_append_char(str, c);
  } while (TRUE);

  TOKEN_INIT(t, TOKEN_STR, str);
  if (c != '\0' && c != quota) {
    fscript_parser_unget_char(parser, c);
  }

  return RET_OK;
}

static ret_t fscript_parser_get_non_ascii_char(fscript_parser_t* parser, str_t* str, uint8_t c,
                                               uint32_t n) {
  str_append_char(str, c);
  while (n > 1) {
    c = fscript_parser_get_char(parser);
    str_append_char(str, c);
    n--;
  }

  return RET_OK;
}

static ret_t fscript_parser_parse_id_or_number(fscript_parser_t* parser, token_type_t def_type) {
  char c = '\0';
  str_t* str = &(parser->temp);
  token_t* t = &(parser->token);
  c = fscript_parser_get_char(parser);

  str_set(str, "");
  if (c) {
    int32_t n = tk_utf8_get_bytes_of_leading((uint8_t)c);
    fscript_parser_get_non_ascii_char(parser, str, c, n);
  }

  do {
    c = fscript_parser_get_char(parser);
    if (tk_isxdigit(c) || tk_isdigit(c) || tk_isalpha(c) || c == '.' || c == '_' || c == '[' ||
        c == ']' || c == '#') {
      str_append_char(str, c);
    } else if (tk_isspace(c)) {
      break;
    } else {
      int32_t n = tk_utf8_get_bytes_of_leading((uint8_t)c);
      if (n > 1) {
        fscript_parser_get_non_ascii_char(parser, str, c, n);
      } else {
        break;
      }
    }
  } while (TRUE);

  if (tk_isspace(c)) {
    fscript_parser_skip_seperators(parser);
    c = fscript_parser_get_char(parser);
  }

  str_trim(str, " \t\r\n");
  TOKEN_INIT(t, (c == '(' ? TOKEN_FUNC : def_type), str);
  if (c != '\0') {
    fscript_parser_unget_char(parser, c);
  }

  if (t->type == TOKEN_ID) {
    if (tk_str_eq(t->token, "function")) {
      t->type = TOKEN_FUNC_DEF;
    } else if (tk_str_eq(t->token, "var")) {
      t->type = TOKEN_VAR;
    } else if (tk_str_eq(t->token, "return")) {
      t->type = TOKEN_RETURN;
    }
  }

  return RET_OK;
}

static ret_t fscript_parser_get_unary(fscript_parser_t* parser, char c, str_t* str) {
  do {
    fscript_parser_skip_seperators_and_comments(parser);
    c = fscript_parser_get_char(parser);
    if (c == str->str[0]) {
      str_append_char(str, c);
    } else {
      fscript_parser_unget_char(parser, c);
      break;
    }
  } while (TRUE);

  return RET_OK;
}

static token_t* fscript_parser_get_token_ex(fscript_parser_t* parser, bool_t operator) {
  char c = 0;
  str_t* str = &(parser->temp);
  token_t* t = &(parser->token);

  if (t->valid) {
    t->valid = FALSE;
    return t;
  }

  fscript_parser_skip_seperators_and_comments(parser);
  c = fscript_parser_get_char(parser);

  str_set_with_len(str, &c, 1);
  t->token = str->str;
  t->size = 1;
  switch (c) {
    case '\0': {
      t->type = TOKEN_EOF;
      return NULL;
    }
    case '(': {
      t->type = TOKEN_LPAREN;
      return t;
    }
    case ')': {
      t->type = TOKEN_RPAREN;
      return t;
    }
    case '{': {
      t->type = TOKEN_LBRACKET;
      return t;
    }
    case '}': {
      t->type = TOKEN_RBRACKET;
      return t;
    }
    case ',': {
      t->type = TOKEN_COMMA;
      return t;
    }
    case ';': {
      t->type = TOKEN_SEMICOLON;
      return t;
    }
    case '?': {
      t->type = TOKEN_QUESTION;
      return t;
    }
    case ':': {
      t->type = TOKEN_COLON;
      return t;
    }
    case '*':
    case '/':
    case '%':
    case '^':
    case '#': {
      t->type = TOKEN_FUNC;
      return t;
    }
    case '>':
    case '<':
    case '=': {
      c = fscript_parser_get_char(parser);
      if (str->str[0] == c || c == '=') {
        str_append_char(str, c);
      } else {
        fscript_parser_unget_char(parser, c);
      }
      t->type = TOKEN_FUNC;
      t->size = str->size;
      return t;
    }
    case '~':
    case '!': {
      c = fscript_parser_get_char(parser);
      if (c == '=') {
        str_append_char(str, c);
      } else {
        fscript_parser_unget_char(parser, c);
        fscript_parser_get_unary(parser, c, str);
      }
      TOKEN_INIT(t, TOKEN_FUNC, str);
      return t;
    }
    case '|':
    case '&': {
      c = fscript_parser_get_char(parser);
      if (c == str->str[0]) {
        str_append_char(str, c);
      } else {
        fscript_parser_unget_char(parser, c);
      }

      t->type = TOKEN_FUNC;
      t->size = str->size;
      return t;
    }
    case '\"':
    case '\'': {
      fscript_parser_parse_str(parser, c);
      return t;
    }
    default: {
      if (c == '+' || c == '-') {
        fscript_parser_skip_seperators_and_comments(parser);
        if (operator|| !tk_isdigit(parser->cursor[0])) {
          fscript_parser_get_unary(parser, c, str);
          TOKEN_INIT(t, TOKEN_FUNC, str);
        } else {
          fscript_parser_unget_char(parser, c);
          fscript_parser_parse_id_or_number(parser, TOKEN_NUMBER);
        }
      } else if (tk_isdigit(c)) {
        fscript_parser_unget_char(parser, c);
        fscript_parser_parse_id_or_number(parser, TOKEN_NUMBER);
      } else {
        fscript_parser_unget_char(parser, c);
        fscript_parser_parse_id_or_number(parser, TOKEN_ID);
      }
      return t;
    }
  }
}

static token_t* fscript_parser_get_token(fscript_parser_t* parser) {
  return fscript_parser_get_token_ex(parser, FALSE);
}

static ret_t fscript_parser_expect_token(fscript_parser_t* parser, token_type_t type,
                                         const char* msg) {
  token_t* t = fscript_parser_get_token(parser);
  if (t == NULL || t->type != type) {
    return fscript_parser_set_error(parser, msg);
  }

  return RET_OK;
}

static ret_t fscript_parser_unget_token(fscript_parser_t* parser) {
  if (parser->token.type != TOKEN_EOF) {
    parser->token.valid = TRUE;
  }
  return RET_OK;
}

static ret_t token_to_value(fscript_parser_t* parser, token_t* t, value_t* v) {
  if (t->type == TOKEN_NUMBER) {
    char number[64];
    tk_strncpy_s(number, sizeof(number), t->token, t->size);
    if (strchr(number, '.') != NULL) {
      value_set_double(v, tk_atof(number));
    } else {
      uint64_t vv = 0;
      const char* str = number;
      bool_t has_minus = FALSE;
      if (*str == '-') {
        has_minus = TRUE;
        str++;
      }

      vv = tk_atoul(str);
      if (vv < INT_MAX) {
        if (has_minus) {
          value_set_int32(v, -vv);
        } else {
          value_set_int32(v, vv);
        }
      } else if (vv < UINT32_MAX) {
        if (has_minus) {
          value_set_int64(v, -vv);
        } else {
          value_set_uint32(v, vv);
        }
      } else {
        if (has_minus) {
          value_set_int64(v, -vv);
        } else {
          value_set_uint64(v, vv);
        }
      }
    }
  } else if (t->type == TOKEN_STR) {
    value_dup_str_with_len(v, t->token, t->size);
  } else if (t->type == TOKEN_ID) {
    if (t->token[0] == 't' && strncmp(t->token, "true", 4) == 0) {
      value_set_bool(v, TRUE);
    } else if (t->token[0] == 'f' && strncmp(t->token, "false", 5) == 0) {
      value_set_bool(v, FALSE);
    } else {
      const char* name = NULL;
      const char* p = NULL;
      value_set_id(v, t->token, t->size);
      name = value_id(v);
      ENSURE(name);
      p = strchr(name, '.');
      if (p != NULL) {
        char first_name[TK_NAME_LEN + 1];
        tk_strncpy_s(first_name, sizeof(first_name), name, p - name);
        value_id_suboffset(v) = p - name + 1;
        value_id_index(v) = darray_find_index(parser->symbols, (void*)first_name);
      } else {
        value_id_suboffset(v) = 0;
        value_id_index(v) = darray_find_index(parser->symbols, (void*)name);
      }
    }
  } else {
    return RET_FAIL;
  }

  return RET_OK;
}

ret_t fscript_eval(tk_object_t* obj, const char* script, value_t* result) {
  value_t v;
  ret_t ret = RET_OK;
  fscript_t* fscript = NULL;

  if (result != NULL) {
    value_set_int(result, 0);
  }

  fscript = fscript_create(obj, script);
  return_value_if_fail(fscript != NULL, RET_BAD_PARAMS);

  if (fscript_exec(fscript, &v) == RET_OK && result != NULL) {
    value_deep_copy(result, &v);
  }
  value_reset(&v);
  fscript_destroy(fscript);

  return ret;
}

/*expr parser*/
static ret_t fexpr_parse_block(fscript_parser_t* parser, fscript_func_call_t* acall) {
  value_t v;
  fscript_func_call_t* statements = fscript_func_call_create(parser, "expr", 4);
  return_value_if_fail(statements != NULL, RET_OOM);

  if (fscript_parse_statements(parser, statements) == RET_OK) {
    func_args_push(&(acall->args), value_set_func(&v, statements));
  } else {
    fscript_func_call_destroy(statements);
  }

  fscript_parser_expect_token(parser, TOKEN_RBRACKET, "expect \"}\"");

  return RET_OK;
}

static ret_t fexpr_parse_function(fscript_parser_t* parser, value_t* result);

static ret_t fexpr_parse_if(fscript_parser_t* parser, fscript_func_call_t* acall) {
  uint32_t i = 0;
  token_t* t = NULL;
  fexpr_parse_block(parser, acall);
  t = fscript_parser_get_token(parser);

  if (t != NULL && t->type == TOKEN_ID && tk_str_eq(t->token, "else")) {
    t = fscript_parser_get_token(parser);
    if (t != NULL && t->type == TOKEN_FUNC && tk_str_eq(t->token, "if")) {
      value_t result;
      fscript_func_call_t* elseif = NULL;
      fscript_parser_unget_token(parser);
      return_value_if_fail(fexpr_parse_function(parser, &result) == RET_OK, RET_FAIL);
      elseif = value_func(&result);
      for (i = 0; i < elseif->args.size; i++) {
        func_args_push(&(acall->args), elseif->args.args + i);
      }
      elseif->args.size = 0;
      fscript_func_call_destroy(elseif);
      return RET_OK;
    } else {
      fscript_parser_unget_token(parser);
      fscript_parser_expect_token(parser, TOKEN_LBRACKET, "expect \"{\"");
      return fexpr_parse_block(parser, acall);
    }
  } else {
    fscript_parser_unget_token(parser);
    return RET_OK;
  }
}

static ret_t fexpr_parse_function(fscript_parser_t* parser, value_t* result) {
  value_t v;
  fscript_args_t* args = NULL;
  token_t* t = fscript_parser_get_token(parser);
  fscript_func_call_t* acall = NULL;
  if (t->token[0] == '-' && t->size == 1) {
    acall = fscript_func_call_create(parser, "minus", 5);
  } else {
    acall = fscript_func_call_create(parser, t->token, t->size);
  }
  value_set_func(result, acall);
  return_value_if_fail(acall != NULL, RET_BAD_PARAMS);

  args = &(acall->args);
  return_value_if_fail(fscript_parser_expect_token(parser, TOKEN_LPAREN, "expect \"(\"") == RET_OK,
                       RET_FAIL);

  do {
    t = fscript_parser_get_token(parser);
    if (t == NULL) {
      return fscript_parser_set_error(parser, "expect \")\"");
    }

    value_set_int(&v, 0);
    if (t->type == TOKEN_COMMA) {
      v.type = VALUE_TYPE_INVALID;
      func_args_push(args, &v);
      continue;
    } else if (t->type == TOKEN_RPAREN) {
      if (args->size > 0) {
        v.type = VALUE_TYPE_INVALID;
        func_args_push(args, &v);
      }
      break;
    } else {
      fscript_parser_unget_token(parser);
    }
    return_value_if_fail(fexpr_parse(parser, &v) == RET_OK, RET_FAIL);
    func_args_push(args, &v);
    t = fscript_parser_get_token(parser);

    if (t == NULL) {
      return fscript_parser_set_error(parser, "expect \")\"");
    } else if (t->type == TOKEN_RPAREN) {
      break;
    }
    fscript_parser_unget_token(parser);
    if (acall->func == func_for) {
      fscript_parser_expect_token(parser, TOKEN_SEMICOLON, "expect \";\"");
    } else {
      fscript_parser_expect_token(parser, TOKEN_COMMA, "expect \",\"");
    }
  } while (TRUE);

  if (acall->func == func_if && acall->args.size == 1) {
    if (fscript_parser_expect_token(parser, TOKEN_LBRACKET, "expect \"{\"") == RET_OK) {
      fexpr_parse_if(parser, acall);
    }
  } else if ((acall->func == func_while || acall->func == func_until ||
              acall->func == func_repeat_times) &&
             acall->args.size == 1) {
    if (fscript_parser_expect_token(parser, TOKEN_LBRACKET, "expect \"{\"") == RET_OK) {
      fexpr_parse_block(parser, acall);
    }
  } else if (acall->func == func_for && acall->args.size == 3) {
    if (fscript_parser_expect_token(parser, TOKEN_LBRACKET, "expect \"{\"") == RET_OK) {
      fexpr_parse_block(parser, acall);
    }
  } else if (acall->func == func_for_in && acall->args.size == 2) {
    if (fscript_parser_expect_token(parser, TOKEN_LBRACKET, "expect \"{\"") == RET_OK) {
      fexpr_parse_block(parser, acall);
    }
  } else if (acall->func == func_repeat && acall->args.size == 4) {
    if (fscript_parser_expect_token(parser, TOKEN_LBRACKET, "expect \"{\"") == RET_OK) {
      fexpr_parse_block(parser, acall);
    }
  }

  return RET_OK;
}

static ret_t fexpr_parse_term(fscript_parser_t* parser, value_t* result) {
  ret_t ret = RET_OK;
  token_t* t = fscript_parser_get_token(parser);
  value_set_int(result, 0);
  return_value_if_fail(t != NULL, RET_BAD_PARAMS);

  if (t->type == TOKEN_NUMBER || t->type == TOKEN_ID || t->type == TOKEN_STR) {
    if (t->type == TOKEN_ID && t->token[0] == '.') {
      fscript_parser_set_error(parser, "var can't begin with '.'");
    }
    ret = token_to_value(parser, t, result);
  } else if (t->type == TOKEN_FUNC) {
    char c = fscript_parser_peek_char(parser);
    char nsc = fscript_parser_peek_next_non_space_char(parser);
    if (tk_str_eq(t->token, "%") && tk_isalpha(c)) {
      token_t* t = fscript_parser_get_token(parser);
      str_t* str = &(parser->temp);

      str_insert(str, 0, "%");
      TOKEN_INIT(t, TOKEN_ID, str);

      ret = token_to_value(parser, t, result);
    } else if (nsc == '(') {
      fscript_parser_unget_token(parser);
      ret = fexpr_parse_function(parser, result);
    } else {
      fscript_parser_unget_token(parser);
      return fscript_parser_set_error(parser, "unexpected token");
    }
  } else if (t->type == TOKEN_RETURN) {
    fscript_func_call_t* acall = fscript_func_call_create(parser, "return", 6);
    return_value_if_fail(acall != NULL, RET_OOM);
    value_set_func(result, acall);
    t = fscript_parser_get_token(parser);
    if (t != NULL && t->type != TOKEN_SEMICOLON && t->type != TOKEN_RBRACKET) {
      value_t v;
      value_set_int(&v, 0);
      fscript_parser_unget_token(parser);
      if (fexpr_parse(parser, &v) == RET_OK) {
        func_args_push(&(acall->args), &v);
      }
    } else {
      fscript_parser_unget_token(parser);
    }
  } else if (t->type == TOKEN_LPAREN) {
    ret = fexpr_parse(parser, result);
    return_value_if_fail(ret == RET_OK, ret);
    ret = fscript_parser_expect_token(parser, TOKEN_RPAREN, "expect )");
  } else {
    fscript_parser_unget_token(parser);
  }

  return ret;
}

static ret_t fexpr_parse_unary(fscript_parser_t* parser, value_t* result) {
  char c = '\0';
  fscript_args_t* args = NULL;
  fscript_func_call_t* acall = NULL;
  token_t* t = fscript_parser_get_token_ex(parser, FALSE);
  if (t == NULL || t->type == TOKEN_EOF) {
    return RET_OK;
  }

  c = t->token[0];
  if (t->type == TOKEN_FUNC && (c == '!' || c == '~' || c == '-')) {
    value_t v;
    uint32_t i = 0;
    bool_t valid = FALSE;
    for (i = 0; i < t->size; i++) {
      if (t->token[i] != c) {
        return fscript_parser_set_error(parser, "unexpected token");
      } else {
        valid = !valid;
      }
    }

    if (valid) {
      acall = fscript_func_call_create(parser, &c, 1);
      return_value_if_fail(acall != NULL, RET_OOM);
      args = &(acall->args);
      value_set_func(result, acall);
      return_value_if_fail(fexpr_parse_term(parser, &v) == RET_OK, RET_FAIL);
      func_args_push(args, &v);
    } else {
      return_value_if_fail(fexpr_parse_term(parser, result) == RET_OK, RET_FAIL);
    }
  } else {
    fscript_parser_unget_token(parser);
    return_value_if_fail(fexpr_parse_term(parser, result) == RET_OK, RET_FAIL);
  }

  return RET_OK;
}

static ret_t fsexpr_parse_product(fscript_parser_t* parser, value_t* result) {
  value_t v;
  token_t* t = NULL;
  fscript_args_t* args = NULL;
  fscript_func_call_t* acall = NULL;
  return_value_if_fail(fexpr_parse_unary(parser, result) == RET_OK, RET_FAIL);

  while (TRUE) {
    t = fscript_parser_get_token_ex(parser, TRUE);
    if (t == NULL || t->type != TOKEN_FUNC) {
      fscript_parser_unget_token(parser);
      break;
    }

    if (t->token[0] == '*' || t->token[0] == '/' || t->token[0] == '%') {
      acall = fscript_func_call_create(parser, t->token, t->size);
      return_value_if_fail(acall != NULL, RET_OOM);
      args = &(acall->args);
      func_args_push(args, result);
      value_set_func(result, acall);
      v.type = VALUE_TYPE_INVALID;
      fexpr_parse_unary(parser, &v);
      if (v.type == VALUE_TYPE_INVALID) {
        fscript_parser_set_error(parser, "expect an expression");
      } else {
        func_args_push(args, &v);
      }
    } else {
      fscript_parser_unget_token(parser);
      break;
    }
  }

  return RET_OK;
}

static ret_t fexpr_parse_sum(fscript_parser_t* parser, value_t* result) {
  value_t v;
  token_t* t = NULL;
  fscript_args_t* args = NULL;
  fscript_func_call_t* acall = NULL;
  return_value_if_fail(fsexpr_parse_product(parser, result) == RET_OK, RET_FAIL);

  while (TRUE) {
    t = fscript_parser_get_token_ex(parser, TRUE);
    if (t == NULL || t->type != TOKEN_FUNC) {
      fscript_parser_unget_token(parser);
      break;
    }

    if (t->token[0] == '+' || t->token[0] == '-') {
      parser->token.valid = FALSE;
      acall = fscript_func_call_create(parser, t->token, t->size);
      return_value_if_fail(acall != NULL, RET_OOM);
      args = &(acall->args);
      func_args_push(args, result);
      value_set_func(result, acall);
      v.type = VALUE_TYPE_INVALID;
      fsexpr_parse_product(parser, &v);
      if (v.type == VALUE_TYPE_INVALID) {
        fscript_parser_set_error(parser, "expect an expression");
      } else {
        func_args_push(args, &v);
      }
    } else {
      fscript_parser_unget_token(parser);
      break;
    }
  }

  return RET_OK;
}

static ret_t fexpr_parse_compare(fscript_parser_t* parser, value_t* result) {
  value_t v;
  token_t* t = NULL;
  fscript_args_t* args = NULL;
  fscript_func_call_t* acall = NULL;

  value_set_int(result, 0);
  return_value_if_fail(fexpr_parse_sum(parser, result) == RET_OK, RET_FAIL);

  t = fscript_parser_get_token_ex(parser, TRUE);
  if (t == NULL || t->type != TOKEN_FUNC || tk_str_eq(t->token, "=")) {
    fscript_parser_unget_token(parser);
    return RET_OK;
  }

  if (t->token[0] == '>' || t->token[0] == '<' || t->token[0] == '=' ||
      (t->token[0] == '!' && t->token[1] == '=')) {
    acall = fscript_func_call_create(parser, t->token, t->size);
    return_value_if_fail(acall != NULL, RET_OOM);
    args = &(acall->args);
    func_args_push(args, result);
    value_set_func(result, acall);
    v.type = VALUE_TYPE_INVALID;
    fexpr_parse_sum(parser, &v);
    if (v.type == VALUE_TYPE_INVALID) {
      fscript_parser_set_error(parser, "expect an expression");
    } else {
      func_args_push(args, &v);
    }
  } else {
    fscript_parser_unget_token(parser);
  }

  return RET_OK;
}

static ret_t fexpr_parse_logic(fscript_parser_t* parser, value_t* result) {
  value_t v;
  token_t* t = NULL;
  fscript_args_t* args = NULL;
  fscript_func_call_t* acall = NULL;

  value_set_int(result, 0);
  return_value_if_fail(fexpr_parse_compare(parser, result) == RET_OK, RET_FAIL);

  while (TRUE) {
    t = fscript_parser_get_token_ex(parser, TRUE);
    if (t == NULL || t->type != TOKEN_FUNC || tk_str_eq(t->token, "=")) {
      fscript_parser_unget_token(parser);
      break;
    }

    if (t->token[0] == '|' || t->token[0] == '&' || t->token[0] == '^') {
      acall = fscript_func_call_create(parser, t->token, t->size);
      return_value_if_fail(acall != NULL, RET_OOM);
      args = &(acall->args);
      func_args_push(args, result);
      value_set_func(result, acall);
      v.type = VALUE_TYPE_INVALID;
      fexpr_parse_compare(parser, &v);
      if (v.type == VALUE_TYPE_INVALID) {
        fscript_parser_set_error(parser, "expect an expression");
      } else {
        func_args_push(args, &v);
      }
    } else {
      fscript_parser_unget_token(parser);
      break;
    }
  }

  return RET_OK;
}

static ret_t fexpr_parse_question(fscript_parser_t* parser, value_t* result) {
  value_t v;
  ret_t ret = RET_OK;
  token_t* t = NULL;
  fscript_args_t* args = NULL;
  fscript_func_call_t* acall = NULL;

  value_set_str(&v, NULL);
  if (fexpr_parse_logic(parser, result) == RET_OK) {
    t = fscript_parser_get_token(parser);
    if (t && t->type == TOKEN_QUESTION) {
      acall = fscript_func_call_create(parser, "if", 2);
      return_value_if_fail(acall != NULL, RET_OOM);
      args = &(acall->args);
      func_args_push(args, result);
      value_set_func(result, acall);

      value_reset(&v);
      return_value_if_fail(fexpr_parse_logic(parser, &v) == RET_OK, RET_FAIL);
      func_args_push(args, &v);

      return_value_if_fail(fscript_parser_expect_token(parser, TOKEN_COLON, "expect :") == RET_OK,
                           RET_FAIL);
      return_value_if_fail(fexpr_parse_logic(parser, &v) == RET_OK, RET_FAIL);
      func_args_push(args, &v);
    } else {
      fscript_parser_unget_token(parser);
    }
  } else {
    ret = RET_FAIL;
  }

  return ret;
}

static ret_t fexpr_parse(fscript_parser_t* parser, value_t* result) {
  value_t v;
  token_t* t = NULL;
  bool_t is_local = FALSE;
  fscript_args_t* args = NULL;
  fscript_func_call_t* acall = NULL;
  value_set_int(result, 0);

  t = fscript_parser_get_token_ex(parser, TRUE);
  if (t == NULL || t->type == TOKEN_RBRACKET || t->type == TOKEN_SEMICOLON) {
    value_reset(result);
    fscript_parser_unget_token(parser);
    return RET_OK;
  }

  if (t->type == TOKEN_VAR) {
    is_local = TRUE;
  } else {
    fscript_parser_unget_token(parser);
  }
  return_value_if_fail(fexpr_parse_question(parser, result) == RET_OK, RET_FAIL);

  t = fscript_parser_get_token_ex(parser, TRUE);
  if (t != NULL && tk_str_eq(t->token, "=")) {
    const char* name = is_local ? "set_local" : "=";
    acall = fscript_func_call_create(parser, name, strlen(name));
    return_value_if_fail(acall != NULL, RET_OOM);
    args = &(acall->args);
    func_args_push(args, result);
    value_set_func(result, acall);
    v.type = VALUE_TYPE_INVALID;
    fexpr_parse_question(parser, &v);
    if (v.type == VALUE_TYPE_INVALID) {
      fscript_parser_set_error(parser, "expect an expression");
    } else {
      func_args_push(args, &v);
    }

    if (is_local) {
      darray_push_unique(parser->symbols, (void*)value_id(args->args));
    }
  } else {
    fscript_parser_unget_token(parser);
  }

  return RET_OK;
}

static fscript_t* fscript_init_with_parser(fscript_t* fscript, fscript_parser_t* parser,
                                           tk_object_life_t obj_life) {
  fscript = fscript != NULL ? fscript : TKMEM_ZALLOC(fscript_t);
  return_value_if_fail(fscript != NULL, NULL);
  fscript->str = parser->temp;
  fscript->obj_life = obj_life;
  fscript->obj = tk_object_ref_by_lifecycle(parser->obj, obj_life);
  fscript->first = parser->first;
  fscript->funcs_def = parser->funcs_def;
  fscript->code_id = parser->code_id;
  fscript->symbols = parser->symbols;
  fscript->lines = parser->row + 1;

  fscript_hook_on_init(fscript, parser->str);

  parser->obj = NULL;
  parser->first = NULL;
  parser->temp.str = NULL;
  parser->funcs_def = NULL;
  parser->code_id = NULL;
  parser->symbols = NULL;

  return fscript;
}

static ret_t func_function(fscript_t* fscript, fscript_args_t* args, value_t* result) {
  ret_t ret = RET_OK;
  darray_t* saved_locals = fscript->locals;
  fscript_function_def_t* func_def = (fscript_function_def_t*)(fscript->curr->ctx);
  fscript_func_call_t* func = func_def->body;

  func->func = func_noop;
  fscript->locals = NULL;
  if (func_def->params.size > 0 && args->size > 0) {
    uint32_t i = 0;
    uint32_t n = tk_min(func_def->params.size, args->size);
    for (i = 0; i < n; i++) {
      const value_t* value = args->args + i;
      const char* name = (const char*)(func_def->params.elms[i]);
      fscript_locals_create(fscript, name, value);
    }
  }

  ret = fscript_exec_func(fscript, func_def->name, func, result);

  fscript_locals_destroy(fscript);
  fscript->locals = saved_locals;
  fscript->returned = FALSE;

  return ret;
}

static ret_t fscript_parse_function_def(fscript_parser_t* parser, fscript_func_call_t* acall) {
  value_t v;
  char func_name[TK_NAME_LEN + 1];
  fscript_function_def_t* func_def = NULL;
  fscript_func_call_t* statements = NULL;
  token_t* t = fscript_parser_get_token(parser);
  darray_t* saved_symbols = parser->symbols;

  if (t->type != TOKEN_FUNC) {
    return fscript_parser_set_error(parser, "expect function name\n");
  }
  tk_strncpy(func_name, t->token, TK_NAME_LEN);
  fscript_parser_expect_token(parser, TOKEN_LPAREN, "expect \"(\"");
  if (parser->funcs_def == NULL) {
    parser->funcs_def = object_default_create();
  }

  if (tk_object_get_prop(parser->funcs_def, func_name, &v) == RET_OK) {
    return fscript_parser_set_error(parser, "duplicate function\n");
  }
  statements = fscript_func_call_create(parser, "func", 4);
  return_value_if_fail(statements != NULL, RET_OOM);

  func_def = fscript_function_def_create(func_name, statements);
  return_value_if_fail(func_def != NULL, RET_OOM);
  value_set_func_def(&v, func_def);
  tk_object_set_prop(parser->funcs_def, func_name, &v);

  parser->symbols = darray_create(5, NULL, (tk_compare_t)tk_str_cmp);
  while (TRUE) {
    t = fscript_parser_get_token(parser);
    if (t == NULL || t->type == TOKEN_EOF || t->type == TOKEN_RPAREN) {
      fscript_parser_unget_token(parser);
      break;
    }
    if (t->type == TOKEN_ID) {
      fscript_function_def_add_param(func_def, t->token);
      darray_push_unique(parser->symbols,
                         (void*)darray_get(&(func_def->params), func_def->params.size - 1));
    } else if (t->type == TOKEN_COMMA) {
    } else {
      fscript_parser_unget_token(parser);
      break;
    }
  }
  fscript_parser_expect_token(parser, TOKEN_RPAREN, "expect \")\"");
  fscript_parser_expect_token(parser, TOKEN_LBRACKET, "expect \"{\"");
  fscript_parse_statements(parser, statements);
  fscript_parser_expect_token(parser, TOKEN_RBRACKET, "expect \"}\"");
  darray_destroy(parser->symbols);
  parser->symbols = saved_symbols;

  return RET_OK;
}

static ret_t fscript_parse_statements(fscript_parser_t* parser, fscript_func_call_t* acall) {
  value_t v;
  ret_t ret = RET_OK;
  fscript_args_t* args = NULL;
  return_value_if_fail(parser != NULL && acall != NULL, RET_BAD_PARAMS);

  args = &(acall->args);

  do {
    token_t* t = NULL;
    value_set_int(&v, 0);
    ret = fexpr_parse(parser, &v);
    if (ret == RET_OK) {
      if (v.type != VALUE_TYPE_INVALID) {
        func_args_push(args, &v);
      }
      t = fscript_parser_get_token(parser);
      if (t == NULL) {
        break;
      }

      if (t->type == TOKEN_FUNC || t->type == TOKEN_ID || t->type == TOKEN_NUMBER ||
          t->type == TOKEN_STR || t->type == TOKEN_VAR || t->type == TOKEN_RETURN) {
        fscript_parser_unget_token(parser);
      } else if (t->type == TOKEN_RBRACKET || t->type == TOKEN_FUNC_DEF) {
        fscript_parser_unget_token(parser);
        break;
      } else if (t->type != TOKEN_COMMA && t->type != TOKEN_SEMICOLON) {
        return fscript_parser_set_error(parser, "unexpected token\n");
      }
    } else {
      if (v.type == VALUE_TYPE_FSCRIPT_FUNC) {
        fscript_func_call_destroy(value_func(&v));
      } else {
        value_reset(&v);
      }

      break;
    }
  } while (parser->token.type != TOKEN_EOF);

  return ret;
}

static ret_t fscript_parse_all(fscript_parser_t* parser, fscript_func_call_t* acall) {
  ret_t ret = RET_OK;
  while (ret == RET_OK) {
    token_t* t = fscript_parser_get_token(parser);
    if (t && t->type == TOKEN_FUNC_DEF) {
      ret = fscript_parse_function_def(parser, acall);
    } else if (t == NULL || t->type == TOKEN_EOF) {
      break;
    } else if (t->type == TOKEN_RBRACKET) {
      fscript_parser_set_error(parser, "unexpected token");
      break;
    } else {
      fscript_parser_unget_token(parser);
      ret = fscript_parse_statements(parser, acall);
    }
  }

  if (parser->error != NULL && parser->error->message != NULL) {
    return RET_FAIL;
  } else {
    return ret;
  }
}

fscript_parser_error_t* fscript_parser_error_init(fscript_parser_error_t* error) {
  return_value_if_fail(error != NULL, NULL);
  memset(error, 0x00, sizeof(fscript_parser_error_t));

  return error;
}

ret_t fscript_parser_error_deinit(fscript_parser_error_t* error) {
  return_value_if_fail(error != NULL, RET_BAD_PARAMS);
  TKMEM_FREE(error->token);
  TKMEM_FREE(error->message);

  return RET_OK;
}

ret_t fscript_set_name(fscript_t* fscript, const char* name) {
  return_value_if_fail(fscript != NULL && name != NULL, RET_BAD_PARAMS);
  TKMEM_FREE(fscript->name);
  fscript->name = tk_strdup(name);

  return RET_OK;
}

ret_t fscript_syntax_check(tk_object_t* obj, const char* script, fscript_parser_error_t* error) {
  ret_t ret = RET_OK;
  fscript_parser_t parser;
  return_value_if_fail(obj != NULL && script != NULL && error != NULL, RET_BAD_PARAMS);
  fscript_parser_error_init(error);
  fscript_parser_init(&parser, obj, script, error);

  parser.first = fscript_func_call_create(&parser, "expr", 4);
  ret = fscript_parse_all(&parser, parser.first);
  fscript_parser_deinit(&parser);

  return ret;
}

static fscript_t* fscript_load(fscript_t* fscript, tk_object_t* obj, const char* script,
                               const char* first_call_name, bool_t keep_func_name,
                               tk_object_life_t obj_life) {
  ret_t ret = RET_OK;
  fscript_parser_t parser;
  fscript_parser_error_t error;
  return_value_if_fail(script != NULL, NULL);

  fscript_parser_error_init(&error);
  fscript_parser_init(&parser, obj, script, &error);
  parser.keep_func_name = keep_func_name;
  parser.first = fscript_func_call_create(&parser, first_call_name, strlen(first_call_name));
  ret = fscript_parse_all(&parser, parser.first);
  if (ret == RET_OK) {
    fscript = fscript_init_with_parser(fscript, &parser, obj_life);
    fscript_parser_deinit(&parser);
  } else {
    log_warn("parser error:%s\n", script);
    fscript_parser_deinit(&parser);
  }
  fscript_parser_error_deinit(&error);

  return fscript;
}

ret_t fscript_reload(fscript_t* fscript, const char* script) {
  tk_object_t* obj = NULL;
  return_value_if_fail(fscript != NULL && fscript->obj != NULL && script != NULL, RET_BAD_PARAMS);
  obj = fscript->obj;
  fscript_reset(fscript);

  return fscript_load(fscript, obj, script, "expr", FALSE, TK_OBJECT_LIFE_HOLD) != NULL ? RET_OK
                                                                                        : RET_FAIL;
}

fscript_t* fscript_init(fscript_t* fscript, tk_object_t* obj, const char* script,
                        const char* first_call_name, bool_t keep_func_name) {
  return fscript_load(fscript, obj, script, first_call_name, keep_func_name, TK_OBJECT_LIFE_HOLD);
}

fscript_t* fscript_create_ex(tk_object_t* obj, const char* script, bool_t keep_func_name) {
  return fscript_load(NULL, obj, script, "expr", keep_func_name, TK_OBJECT_LIFE_HOLD);
}

fscript_t* fscript_create_ex2(tk_object_t* obj, const char* script, bool_t keep_func_name,
                              tk_object_life_t obj_life) {
  return fscript_load(NULL, obj, script, "expr", keep_func_name, obj_life);
}

fscript_t* fscript_create(tk_object_t* obj, const char* script) {
  return fscript_create_ex(obj, script, FALSE);
}

/*functions*/
static ret_t func_get_last_error(fscript_t* fscript, fscript_args_t* args, value_t* result) {
  if (fscript->error_code != RET_OK) {
    tk_object_t* obj = object_default_create();
    return_value_if_fail(obj != NULL, RET_OOM);
    tk_object_set_prop_int(obj, "col", fscript->error_col);
    tk_object_set_prop_int(obj, "line", fscript->error_row);
    tk_object_set_prop_int(obj, "code", fscript->error_code);
    tk_object_set_prop_str(obj, "message", fscript->error_message);
    value_set_object(result, obj);
    result->free_handle = TRUE;
  } else {
    value_set_int(result, 0);
    value_reset(result);
  }

  return RET_OK;
}

static ret_t func_has_error(fscript_t* fscript, fscript_args_t* args, value_t* result) {
  value_set_bool(result, fscript->error_code != RET_OK);
  return RET_OK;
}

static ret_t func_clear_error(fscript_t* fscript, fscript_args_t* args, value_t* result) {
  fscript_set_error(fscript, RET_OK, NULL, NULL);
  return RET_OK;
}

static ret_t func_sum(fscript_t* fscript, fscript_args_t* args, value_t* result) {
  double v = 0;
  uint32_t i = 0;
  bool_t has_str = FALSE;
  bool_t has_bin = FALSE;
  bool_t has_float = FALSE;
  FSCRIPT_FUNC_CHECK(args->size > 0, RET_BAD_PARAMS);

  for (i = 0; i < args->size; i++) {
    int type = args->args[i].type;
    if (type == VALUE_TYPE_STRING) {
      has_str = TRUE;
    } else if (type == VALUE_TYPE_BINARY) {
      has_bin = TRUE;
    } else if (type == VALUE_TYPE_FLOAT || type == VALUE_TYPE_DOUBLE ||
               type == VALUE_TYPE_FLOAT32) {
      has_float = TRUE;
    }
  }

  if (has_str) {
    str_t str;
    char buff[64];
    str_init(&str, FSCRIPT_STR_CAPACITY);
    for (i = 0; i < args->size; i++) {
      str_append(&str, value_str_ex(args->args + i, buff, sizeof(buff) - 1));
    }
    value_dup_str(result, str.str);
    str_reset(&str);
  } else if (has_bin) {
    wbuffer_t wb;
    char buff[64];
    wbuffer_init_extendable(&wb);
    for (i = 0; i < args->size; i++) {
      value_t* iter = args->args + i;

      if (iter->type == VALUE_TYPE_BINARY) {
        binary_data_t* b = value_binary_data(iter);
        wbuffer_write_binary(&wb, b->data, b->size);
      } else {
        wbuffer_write_string(&wb, value_str_ex(iter, buff, sizeof(buff) - 1));
      }
    }
    value_set_binary_data(result, wb.data, wb.cursor);
    result->free_handle = TRUE;
  } else {
    for (i = 0; i < args->size; i++) {
      v += value_double(args->args + i);
    }
    if (has_float) {
      value_set_double(result, v);
    } else {
      value_set_int(result, (int)v);
    }
  }

  return RET_OK;
}

static ret_t func_int(fscript_t* fscript, fscript_args_t* args, value_t* result) {
  FSCRIPT_FUNC_CHECK(args->size == 1, RET_BAD_PARAMS);
  value_set_int(result, value_int(args->args));
  return RET_OK;
}

static ret_t func_i8(fscript_t* fscript, fscript_args_t* args, value_t* result) {
  FSCRIPT_FUNC_CHECK(args->size == 1, RET_BAD_PARAMS);
  value_set_int8(result, value_int8(args->args));
  return RET_OK;
}

static ret_t func_i16(fscript_t* fscript, fscript_args_t* args, value_t* result) {
  FSCRIPT_FUNC_CHECK(args->size == 1, RET_BAD_PARAMS);
  value_set_int16(result, value_int16(args->args));
  return RET_OK;
}

static ret_t func_i32(fscript_t* fscript, fscript_args_t* args, value_t* result) {
  FSCRIPT_FUNC_CHECK(args->size == 1, RET_BAD_PARAMS);
  value_set_int(result, value_int(args->args));
  return RET_OK;
}

static ret_t func_i64(fscript_t* fscript, fscript_args_t* args, value_t* result) {
  FSCRIPT_FUNC_CHECK(args->size == 1, RET_BAD_PARAMS);
  value_set_int64(result, value_int64(args->args));
  return RET_OK;
}

static ret_t func_u8(fscript_t* fscript, fscript_args_t* args, value_t* result) {
  FSCRIPT_FUNC_CHECK(args->size == 1, RET_BAD_PARAMS);
  value_set_uint8(result, value_uint8(args->args));
  return RET_OK;
}

static ret_t func_u16(fscript_t* fscript, fscript_args_t* args, value_t* result) {
  FSCRIPT_FUNC_CHECK(args->size == 1, RET_BAD_PARAMS);
  value_set_uint16(result, value_uint16(args->args));
  return RET_OK;
}

static ret_t func_u32(fscript_t* fscript, fscript_args_t* args, value_t* result) {
  FSCRIPT_FUNC_CHECK(args->size == 1, RET_BAD_PARAMS);
  value_set_uint32(result, value_uint32(args->args));
  return RET_OK;
}

static ret_t func_u64(fscript_t* fscript, fscript_args_t* args, value_t* result) {
  FSCRIPT_FUNC_CHECK(args->size == 1, RET_BAD_PARAMS);
  value_set_uint64(result, value_uint64(args->args));
  return RET_OK;
}

static ret_t func_f32(fscript_t* fscript, fscript_args_t* args, value_t* result) {
  FSCRIPT_FUNC_CHECK(args->size == 1, RET_BAD_PARAMS);
  value_set_float32(result, value_float32(args->args));
  return RET_OK;
}

static ret_t func_double(fscript_t* fscript, fscript_args_t* args, value_t* result) {
  FSCRIPT_FUNC_CHECK(args->size == 1, RET_BAD_PARAMS);
  value_set_double(result, value_double(args->args));
  return RET_OK;
}

static ret_t func_binary(fscript_t* fscript, fscript_args_t* args, value_t* result) {
  void* p = NULL;
  uint32_t size = 0;
  /*基本类型默认拷贝*/
  bool_t clone = TRUE;
  value_t* v = args->args;
  FSCRIPT_FUNC_CHECK(args->size >= 1, RET_BAD_PARAMS);

  switch (v->type) {
    case VALUE_TYPE_BOOL: {
      size = sizeof(int8_t);
      p = &(v->value.b);
      break;
    }
    case VALUE_TYPE_INT8: {
      size = sizeof(int8_t);
      p = &(v->value.i8);
      break;
    }
    case VALUE_TYPE_UINT8: {
      size = sizeof(uint8_t);
      p = &(v->value.u8);
      break;
    }
    case VALUE_TYPE_INT16: {
      size = sizeof(int16_t);
      p = &(v->value.i16);
      break;
    }
    case VALUE_TYPE_UINT16: {
      size = sizeof(uint16_t);
      p = &(v->value.u16);
      break;
    }
    case VALUE_TYPE_INT32: {
      size = sizeof(int32_t);
      p = &(v->value.i32);
      break;
    }
    case VALUE_TYPE_UINT32: {
      size = sizeof(uint32_t);
      p = &(v->value.u32);
      break;
    }
    case VALUE_TYPE_INT64: {
      size = sizeof(int64_t);
      p = &(v->value.i64);
      break;
    }
    case VALUE_TYPE_UINT64: {
      size = sizeof(uint64_t);
      p = &(v->value.u64);
      break;
    }
    case VALUE_TYPE_FLOAT: {
      size = sizeof(float_t);
      p = &(v->value.f32);
      break;
    }
    case VALUE_TYPE_FLOAT32: {
      size = sizeof(float);
      p = &(v->value.f32);
      break;
    }
    case VALUE_TYPE_DOUBLE: {
      size = sizeof(double);
      p = &(v->value.f64);
      break;
    }
    case VALUE_TYPE_STRING: {
      p = (void*)value_str(v);
      size = tk_strlen(value_str(v));
      clone = FALSE;
      break;
    }
    case VALUE_TYPE_WSTRING: {
      p = (void*)value_wstr(v);
      size = wcslen(value_wstr(v)) * sizeof(wchar_t);
      clone = FALSE;
      break;
    }
    case VALUE_TYPE_POINTER: {
      p = value_pointer(v);
      size = args->size > 1 ? value_uint32(args->args + 1) : 0;
      clone = FALSE;
      break;
    }
    case VALUE_TYPE_BINARY: {
      p = v->value.binary_data.data;
      size = v->value.binary_data.size;
      clone = FALSE;
      break;
    }
    case VALUE_TYPE_SIZED_STRING: {
      p = v->value.sized_str.str;
      size = v->value.sized_str.size;
      clone = FALSE;
      break;
    }
    default: {
      log_debug("not supported type\n");
      break;
    }
  }

  if (p == NULL || size == 0) {
    value_set_binary_data(result, p, size);
    return RET_OK;
  }

  /*参数1指定长度*/
  if (args->size > 1) {
    uint32_t esize = value_uint32(args->args + 1);
    if (esize <= size) {
      size = esize;
    } else {
      log_debug("size is too large, use default\n");
    }
  }

  /*参数2要求复制*/
  if (args->size > 2 && value_bool(args->args + 2)) {
    clone = TRUE;
  }

  if (clone) {
    p = tk_memdup(p, size);
    value_set_binary_data(result, p, size);
    result->free_handle = TRUE;
  } else {
    value_set_binary_data(result, p, size);
  }

  return RET_OK;
}

static ret_t func_str(fscript_t* fscript, fscript_args_t* args, value_t* result) {
  str_t* str = &(fscript->str);
  value_t* v = args->args;
  bool_t force_pointer_as_str = args->size == 2 && value_bool(args->args + 1);
  FSCRIPT_FUNC_CHECK(args->size >= 1, RET_BAD_PARAMS);

  if (force_pointer_as_str) {
    if (v->type == VALUE_TYPE_POINTER) {
      value_set_str(result, (const char*)value_pointer(v));
      return RET_OK;
    } else if (v->type == VALUE_TYPE_BINARY) {
      value_set_str(result, (const char*)(v->value.binary_data.data));
      return RET_OK;
    }
  }
  str_from_value(str, args->args);
  value_dup_str(result, str->str);

  return RET_OK;
}

static ret_t func_one_of(fscript_t* fscript, fscript_args_t* args, value_t* result) {
  char sep = ';';
  int32_t index = 0;
  const char* strs = NULL;
  const char* start = NULL;

  value_set_str(result, "");
  FSCRIPT_FUNC_CHECK(args->size >= 2, RET_BAD_PARAMS);
  FSCRIPT_FUNC_CHECK(args->args[0].type == VALUE_TYPE_STRING, RET_BAD_PARAMS);
  strs = value_str(args->args);
  FSCRIPT_FUNC_CHECK(strs != NULL, RET_BAD_PARAMS);

  if (args->size > 2 && args->args[2].type == VALUE_TYPE_STRING) {
    const char* p = value_str(args->args + 2);
    if (p != NULL) {
      sep = *p;
    }
  }

  start = strs;
  index = value_int(args->args + 1);

  while (index > 0) {
    while (*start && *start != sep) {
      start++;
    }
    if (*start == '\0') {
      break;
    }
    index--;
    start++;
  }

  if (start != NULL) {
    const char* end = strchr(start, sep);
    if (end != NULL) {
      value_dup_str_with_len(result, start, end - start);
    } else {
      value_dup_str(result, start);
    }
  }

  return RET_OK;
}

static ret_t func_join(fscript_t* fscript, fscript_args_t* args, value_t* result) {
  uint32_t i = 0;
  char buff[64];
  str_t* str = &(fscript->str);
  value_set_bool(result, FALSE);
  FSCRIPT_FUNC_CHECK(args->size > 1, RET_BAD_PARAMS);

  str_set(str, "");
  value_set_bool(result, TRUE);
  for (i = 1; i < args->size; i++) {
    if (i > 1) {
      str_append(str, value_str_ex(args->args, buff, sizeof(buff)));
    }
    str_append(str, value_str_ex(args->args + i, buff, sizeof(buff)));
  }

  value_dup_str(result, str->str);

  return RET_OK;
}

static ret_t func_set_local(fscript_t* fscript, fscript_args_t* args, value_t* result) {
  const char* name = NULL;
  FSCRIPT_FUNC_CHECK(args->size == 2, RET_BAD_PARAMS);
  name = value_id(args->args);
  FSCRIPT_FUNC_CHECK(name != NULL, RET_BAD_PARAMS);
  value_set_bool(result, fscript_locals_create(fscript, name, args->args + 1) == RET_OK);

  return RET_OK;
}

static ret_t func_get(fscript_t* fscript, fscript_args_t* args, value_t* result) {
  ret_t ret = RET_OK;
  value_t* v = args->args;
  FSCRIPT_FUNC_CHECK(args->size == 1, RET_BAD_PARAMS);
  return_value_if_fail(v->type == VALUE_TYPE_ID || v->type == VALUE_TYPE_STRING, RET_BAD_PARAMS);

  if (v->type == VALUE_TYPE_STRING) {
    const char* name = value_str(v);
    ret = fscript_get_var(fscript, name, result);
  } else {
    if (value_id_index(v) >= 0) {
      ret = fscript_locals_get(fscript, v, result);
    } else {
      const char* name = value_id(v);
      ret = fscript_get_var(fscript, name, result);
    }
  }

  if (ret != RET_OK) {
    result->type = VALUE_TYPE_INVALID;
  }

  return RET_OK;
}

static ret_t func_set(fscript_t* fscript, fscript_args_t* args, value_t* result) {
  int32_t index = 0;
  value_t* v = args->args;
  FSCRIPT_FUNC_CHECK(args->size == 2, RET_BAD_PARAMS);
  return_value_if_fail(v->type == VALUE_TYPE_ID || v->type == VALUE_TYPE_STRING, RET_BAD_PARAMS);

  if (v->type == VALUE_TYPE_STRING) {
    const char* name = value_str(v);
    value_set_bool(result, fscript_set_var(fscript, name, args->args + 1) == RET_OK);
  } else {
    index = value_id_index(v);
    if (index >= 0) {
      value_set_bool(result, fscript_locals_set(fscript, v, args->args + 1) == RET_OK);
    } else {
      const char* name = value_id(v);
      value_set_bool(result, fscript_set_var(fscript, name, args->args + 1) == RET_OK);
    }
  }

  return RET_OK;
}

static ret_t func_unset(fscript_t* fscript, fscript_args_t* args, value_t* result) {
  int32_t index = 0;
  value_t* v = args->args;
  FSCRIPT_FUNC_CHECK(args->size == 1, RET_BAD_PARAMS);
  return_value_if_fail(v->type == VALUE_TYPE_ID || v->type == VALUE_TYPE_STRING, RET_BAD_PARAMS);

  if (v->type == VALUE_TYPE_STRING) {
    const char* name = value_str(v);
    tk_object_remove_prop(fscript->obj, name);
  } else {
    index = value_id_index(v);
    if (index >= 0) {
      fscript_locals_remove(fscript, index);
    } else {
      const char* name = value_id(v);
      tk_object_remove_prop(fscript->obj, name);
    }
  }
  value_set_bool(result, TRUE);

  return RET_OK;
}

static ret_t func_expr(fscript_t* fscript, fscript_args_t* args, value_t* result) {
  if (args->size >= 1) {
    value_deep_copy(result, args->args + args->size - 1);
  } else {
    result->type = VALUE_TYPE_INVALID;
  }

  return RET_OK;
}

static ret_t func_print(fscript_t* fscript, fscript_args_t* args, value_t* result) {
  if (fscript->print != NULL) {
    return fscript->print(fscript, args, result);
  } else {
    uint32_t i = 0;
    char buff[64] = {0};

    value_set_bool(result, TRUE);
    for (i = 0; i < args->size; i++) {
      log_info("%s ", value_str_ex(args->args + i, buff, sizeof(buff) - 1));
    }
    log_info("\n");
    (void)buff;
  }

  return RET_OK;
}

static ret_t func_iformat(fscript_t* fscript, fscript_args_t* args, value_t* result) {
  str_t* str = &(fscript->str);
  const char* format = NULL;
  FSCRIPT_FUNC_CHECK(args->size == 2, RET_BAD_PARAMS);
  format = value_str(args->args);
  FSCRIPT_FUNC_CHECK(format != NULL, RET_BAD_PARAMS);

  tk_snprintf(str->str,
              str->capacity > FSCRIPT_STR_CAPACITY ? FSCRIPT_STR_CAPACITY - 1 : str->capacity - 1,
              format, value_int(args->args + 1));
  value_dup_str(result, str->str);

  return RET_OK;
}

static ret_t func_fformat(fscript_t* fscript, fscript_args_t* args, value_t* result) {
  str_t* str = &(fscript->str);
  const char* format = NULL;
  FSCRIPT_FUNC_CHECK(args->size == 2, RET_BAD_PARAMS);
  format = value_str(args->args);
  FSCRIPT_FUNC_CHECK(format != NULL, RET_BAD_PARAMS);

  tk_snprintf(str->str, str->capacity - 1, format, value_float(args->args + 1));
  value_dup_str(result, str->str);

  return RET_OK;
}

static ret_t func_and(fscript_t* fscript, fscript_args_t* args, value_t* result) {
  FSCRIPT_FUNC_CHECK(args->size == 2, RET_BAD_PARAMS);
  value_set_bool(result, value_bool(args->args) && value_bool(args->args + 1));

  return RET_OK;
}

static ret_t func_or(fscript_t* fscript, fscript_args_t* args, value_t* result) {
  FSCRIPT_FUNC_CHECK(args->size == 2, RET_BAD_PARAMS);
  value_set_bool(result, value_bool(args->args) || value_bool(args->args + 1));

  return RET_OK;
}

static ret_t func_not(fscript_t* fscript, fscript_args_t* args, value_t* result) {
  FSCRIPT_FUNC_CHECK(args->size == 1, RET_BAD_PARAMS);
  value_set_bool(result, !value_bool(args->args));

  return RET_OK;
}

static ret_t func_minus(fscript_t* fscript, fscript_args_t* args, value_t* result) {
  FSCRIPT_FUNC_CHECK(args->size == 1, RET_BAD_PARAMS);
  if (args->args[0].type == VALUE_TYPE_INT32) {
    value_set_int(result, -value_int(args->args));
  } else {
    value_set_double(result, -value_double(args->args));
  }

  return RET_OK;
}

static ret_t func_div(fscript_t* fscript, fscript_args_t* args, value_t* result) {
  FSCRIPT_FUNC_CHECK(args->size == 2, RET_BAD_PARAMS);
  value_set_double(result, value_double(args->args) / value_double(args->args + 1));

  return RET_OK;
}

static ret_t func_mod(fscript_t* fscript, fscript_args_t* args, value_t* result) {
  FSCRIPT_FUNC_CHECK(args->size == 2, RET_BAD_PARAMS);
  value_set_int(result, value_int(args->args) % value_int(args->args + 1));

  return RET_OK;
}

static ret_t func_mul(fscript_t* fscript, fscript_args_t* args, value_t* result) {
  FSCRIPT_FUNC_CHECK(args->size == 2, RET_BAD_PARAMS);
  value_set_double(result, value_double(args->args) * value_double(args->args + 1));

  return RET_OK;
}

static ret_t func_sub(fscript_t* fscript, fscript_args_t* args, value_t* result) {
  FSCRIPT_FUNC_CHECK(args->size >= 1, RET_BAD_PARAMS);
  if (args->size == 1) {
    func_minus(fscript, args, result);
  } else {
    if (args->args->type == VALUE_TYPE_INT32 && args->args[1].type == VALUE_TYPE_INT32) {
      value_set_int(result, value_int(args->args) - value_int(args->args + 1));
    } else {
      value_set_double(result, value_double(args->args) - value_double(args->args + 1));
    }
  }

  return RET_OK;
}

static ret_t func_random(fscript_t* fscript, fscript_args_t* args, value_t* result) {
  long v = random();
  if (args->size == 2) {
    int32_t min = value_int(args->args);
    int32_t max = value_int(args->args + 1);
    if (min < max) {
      v = min + v % (max - min);
    }
  }

  value_set_int(result, v);

  return RET_OK;
}

static ret_t func_le(fscript_t* fscript, fscript_args_t* args, value_t* result) {
  FSCRIPT_FUNC_CHECK(args->size == 2, RET_BAD_PARAMS);
  if (args->args[0].type == VALUE_TYPE_STRING && args->args[1].type == VALUE_TYPE_STRING) {
    value_set_bool(result, tk_str_cmp(value_str(args->args), value_str(args->args + 1)) <= 0);
  } else {
    value_set_bool(result, value_double(args->args) <= value_double(args->args + 1));
  }

  return RET_OK;
}

static ret_t func_less(fscript_t* fscript, fscript_args_t* args, value_t* result) {
  FSCRIPT_FUNC_CHECK(args->size == 2, RET_BAD_PARAMS);
  if (args->args[0].type == VALUE_TYPE_STRING && args->args[1].type == VALUE_TYPE_STRING) {
    value_set_bool(result, tk_str_cmp(value_str(args->args), value_str(args->args + 1)) < 0);
  } else {
    value_set_bool(result, value_double(args->args) < value_double(args->args + 1));
  }

  return RET_OK;
}

static ret_t func_ge(fscript_t* fscript, fscript_args_t* args, value_t* result) {
  FSCRIPT_FUNC_CHECK(args->size == 2, RET_BAD_PARAMS);
  if (args->args[0].type == VALUE_TYPE_STRING && args->args[1].type == VALUE_TYPE_STRING) {
    value_set_bool(result, tk_str_cmp(value_str(args->args), value_str(args->args + 1)) >= 0);
  } else {
    value_set_bool(result, value_double(args->args) >= value_double(args->args + 1));
  }
  return RET_OK;
}

static ret_t func_great(fscript_t* fscript, fscript_args_t* args, value_t* result) {
  FSCRIPT_FUNC_CHECK(args->size == 2, RET_BAD_PARAMS);
  if (args->args[0].type == VALUE_TYPE_STRING && args->args[1].type == VALUE_TYPE_STRING) {
    value_set_bool(result, tk_str_cmp(value_str(args->args), value_str(args->args + 1)) > 0);
  } else {
    value_set_bool(result, value_double(args->args) > value_double(args->args + 1));
  }

  return RET_OK;
}

static ret_t func_eq(fscript_t* fscript, fscript_args_t* args, value_t* result) {
  value_t* v1 = NULL;
  value_t* v2 = NULL;
  FSCRIPT_FUNC_CHECK(args->size == 2, RET_BAD_PARAMS);
  v1 = args->args;
  v2 = args->args + 1;

  if (v1->type == VALUE_TYPE_STRING && v2->type == VALUE_TYPE_STRING) {
    value_set_bool(result, tk_str_eq(value_str(v1), value_str(v2)));
  } else if (v1->type == VALUE_TYPE_POINTER && v2->type == VALUE_TYPE_POINTER) {
    value_set_bool(result, value_pointer(v1) == value_pointer(v2));
  } else if (v1->type == VALUE_TYPE_OBJECT && v2->type == VALUE_TYPE_OBJECT) {
    value_set_bool(result, value_object(v1) == value_object(v2));
  } else if (v1->type == VALUE_TYPE_BINARY && v2->type == VALUE_TYPE_BINARY) {
    binary_data_t* bin1 = value_binary_data(v1);
    binary_data_t* bin2 = value_binary_data(v2);
    if (bin1->size == bin2->size) {
      value_set_bool(result, tk_str_cmp((const char*)bin1->data, (const char*)bin2->data) == 0);
    } else {
      value_set_bool(result, FALSE);
    }
  } else if (v1->type == VALUE_TYPE_INT64 || v2->type == VALUE_TYPE_INT64) {
    value_set_bool(result, value_int64(v1) == value_int64(v2));
  } else if (v1->type == VALUE_TYPE_UINT64 || v2->type == VALUE_TYPE_UINT64) {
    value_set_bool(result, value_uint64(v1) == value_uint64(v2));
  } else if (v1->type != v2->type && !(value_is_digit(v1) && value_is_digit(v2))) {
    value_set_bool(result, FALSE);
  } else {
    value_set_bool(result, tk_fequal(value_double(v1), value_double(v2)));
  }

  return RET_OK;
}

static ret_t func_not_eq(fscript_t* fscript, fscript_args_t* args, value_t* result) {
  FSCRIPT_FUNC_CHECK(args->size == 2, RET_BAD_PARAMS);
  func_eq(fscript, args, result);
  value_set_bool(result, !value_bool(result));

  return RET_OK;
}

static ret_t func_assert(fscript_t* fscript, fscript_args_t* args, value_t* result) {
  FSCRIPT_FUNC_CHECK(args->size >= 1, RET_BAD_PARAMS);
  if (!value_bool(args->args)) {
    fscript_set_error(fscript, RET_FAIL, __FUNCTION__,
                      args->size > 1 ? value_str(args->args + 1) : "unkown");
    if (args->size > 1 && value_bool(args->args + 1)) {
      assert(0);
    } else {
      log_debug("assert failed at: (%d %d)\n", (int)(fscript->curr->row),
                (int)(fscript->curr->col));
    }
  }

  return RET_OK;
}

static ret_t func_min(fscript_t* fscript, fscript_args_t* args, value_t* result) {
  FSCRIPT_FUNC_CHECK(args->size == 2, RET_BAD_PARAMS);

  if (value_double(args->args) < value_double(args->args + 1)) {
    value_deep_copy(result, args->args);
  } else {
    value_deep_copy(result, args->args + 1);
  }

  return RET_OK;
}

static ret_t func_max(fscript_t* fscript, fscript_args_t* args, value_t* result) {
  FSCRIPT_FUNC_CHECK(args->size == 2, RET_BAD_PARAMS);

  if (value_double(args->args) > value_double(args->args + 1)) {
    value_deep_copy(result, args->args);
  } else {
    value_deep_copy(result, args->args + 1);
  }

  return RET_OK;
}

static ret_t func_clamp(fscript_t* fscript, fscript_args_t* args, value_t* result) {
  FSCRIPT_FUNC_CHECK(args->size == 3, RET_BAD_PARAMS);

  if (value_double(args->args) < value_double(args->args + 1)) {
    value_deep_copy(result, args->args + 1);
  } else if (value_double(args->args) > value_double(args->args + 2)) {
    value_deep_copy(result, args->args + 2);
  } else {
    value_deep_copy(result, args->args);
  }

  return RET_OK;
}

static ret_t func_round(fscript_t* fscript, fscript_args_t* args, value_t* result) {
  FSCRIPT_FUNC_CHECK(args->size == 1, RET_BAD_PARAMS);
  value_set_int64(result, tk_roundi64(value_double(args->args)));
  return RET_OK;
}

static ret_t func_floor(fscript_t* fscript, fscript_args_t* args, value_t* result) {
  FSCRIPT_FUNC_CHECK(args->size == 1, RET_BAD_PARAMS);
  value_set_int64(result, floor(value_double(args->args)));
  return RET_OK;
}

static ret_t func_ceil(fscript_t* fscript, fscript_args_t* args, value_t* result) {
  FSCRIPT_FUNC_CHECK(args->size == 1, RET_BAD_PARAMS);
  value_set_int64(result, ceil(value_double(args->args)));
  return RET_OK;
}

static ret_t func_abs(fscript_t* fscript, fscript_args_t* args, value_t* result) {
  value_t* v = NULL;
  FSCRIPT_FUNC_CHECK(args->size == 1, RET_BAD_PARAMS);
  v = args->args;
  switch (v->type) {
    case VALUE_TYPE_INT8: {
      value_set_int8(result, tk_abs(value_int8(v)));
      break;
    }
    case VALUE_TYPE_UINT8: {
      value_set_uint8(result, value_uint8(v));
      break;
    }
    case VALUE_TYPE_INT16: {
      value_set_int16(result, tk_abs(value_int16(v)));
      break;
    }
    case VALUE_TYPE_UINT16: {
      value_set_uint16(result, value_uint16(v));
      break;
    }
    case VALUE_TYPE_INT32: {
      value_set_int(result, tk_abs(value_int(v)));
      break;
    }
    case VALUE_TYPE_UINT32: {
      value_set_uint32(result, value_uint32(v));
      break;
    }
    case VALUE_TYPE_INT64: {
      value_set_int64(result, tk_abs(value_int64(v)));
      break;
    }
    case VALUE_TYPE_UINT64: {
      value_set_uint64(result, value_uint64(v));
      break;
    }
    default: {
      value_set_double(result, tk_abs(value_double(v)));
      break;
    }
  }
  return RET_OK;
}

static ret_t func_var_exists(fscript_t* fscript, fscript_args_t* args, value_t* result) {
  value_t v;
  const char* name = NULL;
  FSCRIPT_FUNC_CHECK(args->size == 1, RET_BAD_PARAMS);
  name = value_str(args->args);
  return_value_if_fail(name != NULL, RET_BAD_PARAMS);

  value_set_int(&v, 0);
  if (fscript_get_var(fscript, name, &v) == RET_OK) {
    value_set_bool(result, TRUE);
  } else {
    value_set_bool(result, FALSE);
  }
  value_reset(&v);

  return RET_OK;
}

static ret_t func_len(fscript_t* fscript, fscript_args_t* args, value_t* result) {
  char buff[64];
  const char* str = NULL;
  FSCRIPT_FUNC_CHECK(args->size == 1, RET_BAD_PARAMS);

  if (args->args->type == VALUE_TYPE_OBJECT) {
    tk_object_t* obj = value_object(args->args);
    value_set_uint32(result, tk_object_get_prop_int32(obj, "size", 0));
  } else if (args->args->type == VALUE_TYPE_BINARY) {
    binary_data_t* data = value_binary_data(args->args);
    value_set_uint32(result, data != NULL ? data->size : 0);
  } else if (args->args->type == VALUE_TYPE_STRING) {
    value_set_uint32(result, tk_strlen(value_str(args->args)));
  } else {
    str = value_str_ex(args->args, buff, sizeof(buff) - 1);
    value_set_uint32(result, tk_strlen(str));
  }

  return RET_OK;
}

static ret_t func_toupper(fscript_t* fscript, fscript_args_t* args, value_t* result) {
  str_t* str = &(fscript->str);
  FSCRIPT_FUNC_CHECK(args->size == 1, RET_BAD_PARAMS);
  str_set(str, value_str(args->args));
  str_to_upper(str);
  value_dup_str(result, str->str);

  return RET_OK;
}

static ret_t func_eval(fscript_t* fscript, fscript_args_t* args, value_t* result) {
  FSCRIPT_FUNC_CHECK(args->size == 1, RET_BAD_PARAMS);
  return fscript_eval(fscript->obj, value_str(args->args), result);
}

static ret_t func_tolower(fscript_t* fscript, fscript_args_t* args, value_t* result) {
  str_t* str = &(fscript->str);
  FSCRIPT_FUNC_CHECK(args->size == 1, RET_BAD_PARAMS);
  str_set(str, value_str(args->args));
  str_to_lower(str);
  value_dup_str(result, str->str);

  return RET_OK;
}

static ret_t func_trim(fscript_t* fscript, fscript_args_t* args, value_t* result) {
  str_t* str = &(fscript->str);
  FSCRIPT_FUNC_CHECK(args->size == 1, RET_BAD_PARAMS);
  str_set(str, value_str(args->args));
  str_trim(str, " \t\r\n");
  value_dup_str(result, str->str);

  return RET_OK;
}

static ret_t func_substr(fscript_t* fscript, fscript_args_t* args, value_t* result) {
  str_t* str = &(fscript->str);
  const char* org = NULL;
  uint32_t total_len = 0;
  uint32_t from = 0;
  uint32_t len = 0;
  FSCRIPT_FUNC_CHECK(args->size == 3, RET_BAD_PARAMS);
  org = value_str(args->args);
  from = value_uint32(args->args + 1);
  len = value_uint32(args->args + 2);
  total_len = tk_strlen(org);
  FSCRIPT_FUNC_CHECK(org != NULL, RET_BAD_PARAMS);

  if (from < total_len) {
    len = tk_min(len, (total_len - from));
    str_set_with_len(str, org + from, len);
  } else {
    str_set(str, "");
  }

  value_dup_str(result, str->str);

  return RET_OK;
}

static ret_t func_replace(fscript_t* fscript, fscript_args_t* args, value_t* result) {
  str_t* str = &(fscript->str);
  const char* org = NULL;
  const char* replace = NULL;
  const char* replace_with = NULL;
  FSCRIPT_FUNC_CHECK(args->size == 3, RET_BAD_PARAMS);

  org = value_str(args->args);
  replace = value_str(args->args + 1);
  replace_with = value_str(args->args + 2);
  FSCRIPT_FUNC_CHECK(org != NULL && replace != NULL && replace_with != NULL, RET_BAD_PARAMS);

  str_set(str, org);
  str_replace(str, replace, replace_with);

  value_dup_str(result, str->str);

  return RET_OK;
}

static ret_t func_contains(fscript_t* fscript, fscript_args_t* args, value_t* result) {
  const char* org = NULL;
  const char* target = NULL;
  value_set_bool(result, FALSE);
  FSCRIPT_FUNC_CHECK(args->size == 2, RET_BAD_PARAMS);

  org = value_str(args->args);
  target = value_str(args->args + 1);
  FSCRIPT_FUNC_CHECK(org != NULL && target != NULL, RET_BAD_PARAMS);
  value_set_bool(result, strstr(org, target) != NULL);

  return RET_OK;
}

static ret_t func_can_exec(fscript_t* fscript, fscript_args_t* args, value_t* result) {
  char buff[64];
  const char* cmd = NULL;
  const char* cmd_args = NULL;
  FSCRIPT_FUNC_CHECK(args->size == 2, RET_BAD_PARAMS);
  cmd = value_str(args->args);
  cmd_args = value_str_ex(args->args + 1, buff, sizeof(buff) - 1);
  value_set_bool(result, tk_object_can_exec(fscript->obj, cmd, cmd_args));
  return RET_OK;
}

static ret_t func_exec(fscript_t* fscript, fscript_args_t* args, value_t* result) {
  char buff[64];
  const char* cmd = NULL;
  const char* cmd_args = NULL;
  FSCRIPT_FUNC_CHECK(args->size == 2, RET_BAD_PARAMS);
  cmd = value_str(args->args);
  cmd_args = value_str_ex(args->args + 1, buff, sizeof(buff) - 1);
  value_set_bool(result, tk_object_exec(fscript->obj, cmd, cmd_args) == RET_OK);
  return RET_OK;
}

static ret_t func_exec_ex(fscript_t* fscript, fscript_args_t* args, value_t* result) {
  char buff[64];
  const char* cmd = NULL;
  const char* cmd_args = NULL;
  FSCRIPT_FUNC_CHECK(args->size == 2, RET_BAD_PARAMS);
  cmd = value_str(args->args);
  cmd_args = value_str_ex(args->args + 1, buff, sizeof(buff) - 1);
  tk_object_exec_ex(fscript->obj, cmd, cmd_args, result);
  return RET_OK;
}

static ret_t func_sleep_ms(fscript_t* fscript, fscript_args_t* args, value_t* result) {
  FSCRIPT_FUNC_CHECK(args->size == 1, RET_BAD_PARAMS);
  sleep_ms(value_uint32(args->args));
  value_set_bool(result, TRUE);

  return RET_OK;
}

typedef struct _func_entry_t {
  const char* name;
  fscript_func_t func;
  uint32_t max_args_nr;
} func_entry_t;

static const func_entry_t s_builtin_funcs[] = {{"func", func_function_def, 4},
                                               {"return", func_return, 1},
                                               {"print", func_print, 4},
                                               {"expr", func_expr, 4},
                                               {"=", func_set, 2},
                                               {"get", func_get, 1},
                                               {"set", func_set, 2},
                                               {"set_local", func_set_local, 2},
                                               {"max", func_max, 2},
                                               {"min", func_min, 2},
                                               {"==", func_eq, 2},
                                               {"!=", func_not_eq, 2},
                                               {">=", func_ge, 2},
                                               {">", func_great, 2},
                                               {"<=", func_le, 2},
                                               {"<", func_less, 2},
                                               {"!", func_not, 1},
                                               {"minus", func_minus, 1},
                                               {"||", func_or, 2},
                                               {"and", func_and, 2},
                                               {"can_exec", func_can_exec, 2},
                                               {"exec", func_exec, 2},
                                               {"exec_ex", func_exec_ex, 2},
                                               {"join", func_join, 8},
                                               {"one_of", func_one_of, 3},
                                               {"if", func_if, 3},
                                               {"while", func_while, 10},
                                               {"until", func_until, 10},
                                               {"repeat", func_repeat, 10},
                                               {"for", func_for, 10},
                                               {"for_in", func_for_in, 10},
                                               {"repeat_times", func_repeat_times, 10},
                                               {"int", func_int, 1},
                                               {"i8", func_i8, 1},
                                               {"i16", func_i16, 1},
                                               {"i32", func_i32, 1},
                                               {"i64", func_i64, 1},
                                               {"u8", func_u8, 1},
                                               {"u16", func_u16, 1},
                                               {"u32", func_u32, 1},
                                               {"u64", func_u64, 1},
                                               {"f32", func_f32, 1},
                                               {"f64", func_double, 1},
                                               {"binary", func_binary, 1},
                                               {"float", func_f32, 1},
                                               {"number", func_double, 1},
                                               {"double", func_double, 1},
                                               {"iformat", func_iformat, 2},
                                               {"fformat", func_fformat, 2},
                                               {"unset", func_unset, 1},
                                               {"str", func_str, 1},
                                               {"string", func_str, 1},
                                               {"sub", func_sub, 2},
                                               {"assert", func_assert, 2},
                                               {"substr", func_substr, 3},
                                               {"has_error", func_has_error, 0},
                                               {"get_last_error", func_get_last_error, 0},
                                               {"clear_error", func_clear_error, 0},
                                               {"sum", func_sum, 8},
                                               {"tolower", func_tolower, 1},
                                               {"toupper", func_toupper, 1},
                                               {"eval", func_eval, 1},
                                               {"trim", func_trim, 1},
                                               {"&&", func_and, 2},
                                               {"abs", func_abs, 1},
                                               {"var_exists", func_var_exists, 1},
                                               {"round", func_round, 1},
                                               {"floor", func_floor, 1},
                                               {"ceil", func_ceil, 1},
                                               {"clamp", func_clamp, 3},
                                               {"contains", func_contains, 2},
                                               {"div", func_div, 2},
                                               {"eq", func_eq, 2},
                                               {"ge", func_ge, 2},
                                               {"great", func_great, 2},
                                               {"le", func_le, 2},
                                               {"len", func_len, 1},
                                               {"strlen", func_len, 1},
                                               {"less", func_less, 2},
                                               {"mul", func_mul, 2},
                                               {"#", func_noop, 0},
                                               {"noop", func_noop, 0},
                                               {"seq", func_noop, 4},
                                               {"not", func_not, 1},
                                               {"or", func_or, 2},
                                               {"random", func_random, 2},
                                               {"replace", func_replace, 3},
                                               {"/", func_div, 2},
                                               {"%", func_mod, 2},
                                               {"*", func_mul, 2},
                                               {"-", func_sub, 2},
                                               {"+", func_sum, 8},
                                               {"sleep_ms", func_sleep_ms, 1}};

static general_factory_t* s_global_funcs;

fscript_func_t fscript_find_func(fscript_t* fscript, const char* name, uint32_t size) {
  uint32_t i = 0;
  fscript_func_t func = NULL;
  char func_name[TK_NAME_LEN + 1];
  char full_func_name[2 * TK_NAME_LEN + 1];
  tk_object_t* obj = fscript->obj;

  tk_strncpy(func_name, name, tk_min(size, TK_NAME_LEN));
  for (i = 0; i < ARRAY_SIZE(s_builtin_funcs); i++) {
    const func_entry_t* iter = s_builtin_funcs + i;
    if (tk_str_eq(iter->name, func_name)) {
      func = iter->func;
      break;
    }
  }

  if (func == NULL) {
    tk_snprintf(full_func_name, sizeof(full_func_name) - 1, STR_FSCRIPT_FUNCTION_PREFIX "%s",
                func_name);
    func = (fscript_func_t)tk_object_get_prop_pointer(obj, full_func_name);
  }

  if (func == NULL && s_global_funcs != NULL) {
    func = (fscript_func_t)general_factory_find(s_global_funcs, func_name);
  }

  return func;
}

static tk_object_t* s_custom_events;

uint32_t fscript_find_event(const char* name) {
  uint32_t etype = EVT_NONE;
  return_value_if_fail(name != NULL, EVT_NONE);

  if (s_custom_events != NULL) {
    etype = tk_object_get_prop_uint32(s_custom_events, name, EVT_NONE);
  }

  return etype;
}

static ret_t fscript_func_call_init_func(fscript_func_call_t* call, tk_object_t* obj,
                                         tk_object_t* funcs_def, const char* name, uint32_t size) {
  uint32_t i = 0;
  fscript_func_t func = NULL;
  char func_name[2 * TK_NAME_LEN + 1];
  char full_func_name[2 * TK_NAME_LEN + 1];

  tk_strncpy(func_name, name, tk_min_int(size, sizeof(func_name) - 1));
  for (i = 0; i < ARRAY_SIZE(s_builtin_funcs); i++) {
    const func_entry_t* iter = s_builtin_funcs + i;
    if (tk_str_eq(iter->name, func_name)) {
      call->func = iter->func;
      func_args_init(&(call->args), iter->max_args_nr);
      return RET_OK;
    }
  }

  if (func == NULL && s_global_funcs != NULL) {
    func = (fscript_func_t)general_factory_find(s_global_funcs, func_name);
  }

  if (func == NULL) {
    value_t v;
    if (tk_object_get_prop_by_path(obj, func_name, &v) == RET_OK) {
      if (v.type == VALUE_TYPE_FUNC_DEF) {
        fscript_function_def_t* def = (fscript_function_def_t*)value_func_def(&v);
        if (def != NULL) {
          func = func_function;
          call->ctx = def;
        }
      } else if (v.type == VALUE_TYPE_FUNC) {
        char object_name[MAX_PATH + 1] = {0};
        const char* p = strrchr(func_name, '.');

        func = value_func(&v);
        if (p != NULL) {
          tk_strncpy(object_name, func_name, p - func_name);
          call->ctx = tk_object_get_prop_object(obj, object_name);
        } else {
          call->ctx = obj;
        }
      }
    }
  }

  if (func == NULL) {
    tk_snprintf(full_func_name, sizeof(full_func_name) - 1, STR_FSCRIPT_FUNCTION_PREFIX "%s",
                func_name);
    func = (fscript_func_t)tk_object_get_prop_pointer(obj, full_func_name);
  }

  if (func == NULL && funcs_def != NULL) {
    value_t v;
    if (tk_object_get_prop(funcs_def, func_name, &v) == RET_OK) {
      func = func_function;
      call->ctx = value_func_def(&v);
    }
  }

  if (func == NULL) {
    func = func_noop;
  }

  call->func = func;

  return RET_OK;
}

static fscript_func_call_t* fscript_func_call_create(fscript_parser_t* parser, const char* name,
                                                     uint32_t size) {
  uint32_t mem_size = sizeof(fscript_func_call_t);
  fscript_func_call_t* call = NULL;
  if (parser->keep_func_name) {
    mem_size += size + 1;
  }
  call = TKMEM_ALLOC(mem_size);
  return_value_if_fail(call != NULL, NULL);
  memset(call, 0x00, mem_size);

  if (parser->keep_func_name) {
    char* p = (char*)call + sizeof(fscript_func_call_t);
    memcpy(p, name, size);
  }

  call->row = parser->row;
  call->col = parser->col;

  fscript_func_call_init_func(call, parser->obj, parser->funcs_def, name, size);

  if (call->func == func_noop) {
    call->func = func_pending;
    call->ctx = tk_strdup(name);
  }

  return call;
}

ret_t fscript_global_ensure_global_object(void) {
  if (s_global_obj == NULL) {
    tk_object_t* obj = object_default_create_ex(FALSE);
    return_value_if_fail(obj != NULL, RET_BAD_PARAMS);

    s_global_obj = object_locker_create(obj);
    TK_OBJECT_UNREF(obj);
  }

  return RET_OK;
}

tk_object_t* fscript_get_global_object(void) {
  fscript_global_ensure_global_object();

  return s_global_obj;
}

ret_t fscript_set_global_object(tk_object_t* obj) {
  tk_object_t* old_global_obj = s_global_obj;
  return_value_if_fail(obj != s_global_obj, RET_BAD_PARAMS);

  if (obj != NULL) {
    TK_OBJECT_REF(obj);
  }

  s_global_obj = obj;
  TK_OBJECT_UNREF(old_global_obj);

  return RET_OK;
}

ret_t fscript_global_init(void) {
  fscript_global_ensure_global_object();

  if (s_consts_obj == NULL) {
    tk_object_t* obj = object_default_create_ex(FALSE);
    return_value_if_fail(obj != NULL, RET_BAD_PARAMS);

    s_consts_obj = object_locker_create(obj);
    TK_OBJECT_UNREF(obj);
  }

  return RET_OK;
}

ret_t fscript_global_deinit(void) {
  TK_OBJECT_UNREF(s_consts_obj);
  TK_OBJECT_UNREF(s_global_obj);
  TK_OBJECT_UNREF(s_custom_events);
  general_factory_destroy(s_global_funcs);
  s_global_funcs = NULL;
  return RET_OK;
}

ret_t fscript_register_funcs(const general_factory_table_t* table) {
  return_value_if_fail(table != NULL, RET_BAD_PARAMS);

  if (s_global_funcs == NULL) {
    s_global_funcs = general_factory_create();
  }

  return general_factory_register_table(s_global_funcs, table);
}

ret_t fscript_register_const_value(const char* name, const value_t* value) {
  return_value_if_fail(name != NULL && value != NULL, RET_BAD_PARAMS);
  return_value_if_fail(s_consts_obj != NULL, RET_BAD_PARAMS);

  return tk_object_set_prop(s_consts_obj, name, value);
}

ret_t fscript_register_const_int(const char* name, int value) {
  return_value_if_fail(name != NULL, RET_BAD_PARAMS);
  return_value_if_fail(s_consts_obj != NULL, RET_BAD_PARAMS);

  return tk_object_set_prop_int(s_consts_obj, name, value);
}

ret_t fscript_register_const_double(const char* name, double value) {
  return_value_if_fail(name != NULL, RET_BAD_PARAMS);
  return_value_if_fail(s_consts_obj != NULL, RET_BAD_PARAMS);

  return tk_object_set_prop_double(s_consts_obj, name, value);
}

ret_t fscript_register_func(const char* name, fscript_func_t func) {
  return_value_if_fail(name != NULL && func != NULL, RET_BAD_PARAMS);
  if (s_global_funcs == NULL) {
    s_global_funcs = general_factory_create();
  }

  return general_factory_register(s_global_funcs, name, (tk_create_t)func);
}

ret_t fscript_register_event(const char* name, uint32_t etype) {
  return_value_if_fail(name != NULL, RET_BAD_PARAMS);

  if (fscript_find_event(name) != EVT_NONE) {
    return RET_FOUND;
  }

  if (s_custom_events == NULL) {
    s_custom_events = object_default_create();
  }

  return tk_object_set_prop_uint32(s_custom_events, name, etype);
}

static ret_t fscript_collect_var(fscript_t* fscript, const value_t* v, darray_t* result,
                                 uint32_t filter, bool_t in_func_body, tk_object_t* local_var_map) {
  const char* name = value_id(v);
  bool_t is_system = FALSE;
  bool_t is_local = FALSE;
  bool_t is_global = FALSE;
  bool_t is_dotted = FALSE;

  if (name == NULL || name[0] == '.') return RET_OK;

  /* Strip $ prefix - the runtime also strips $ so we store without it */
  if (name[0] == '$') {
    name++;
  }
  if (name == NULL || name[0] == '\0' || name[0] == '.') return RET_OK;

  is_system = (strncmp(name, FSCRIPT_STR_GLOBAL_PREFIX, FSCRIPT_GLOBAL_PREFIX_LEN) == 0);

  if (!is_system) {
    /* For dotted names (like item.name), check if the base part is local. */
    const char* dot = strchr(name, '.');
    is_dotted = (dot != NULL);

    if (is_dotted) {
      /* Check if the base part (before first '.') is a local variable */
      str_set_with_len(&(fscript->str), name, dot - name);
      const char* base_name = fscript->str.str;

      if (in_func_body) {
        is_local = (value_id_index(v) >= 0);
        if (!is_local && fscript != NULL && fscript->symbols != NULL) {
          is_local = (darray_find_index(fscript->symbols, (void*)base_name) >= 0);
        }
        if (!is_local && local_var_map != NULL) {
          is_local = (tk_object_get_prop(local_var_map, base_name, NULL) == RET_OK);
        }
      } else {
        is_local = (fscript != NULL && fscript->symbols != NULL &&
                    darray_find_index(fscript->symbols, (void*)base_name) >= 0);
      }

      if (is_local && (filter & FSCRIPT_VAR_FILTER_LOCAL)) {
        char* dup = tk_strdup(name);
        if (dup != NULL && darray_push_unique(result, dup) != RET_OK) {
          TKMEM_FREE(dup);
        }
      }

      if (is_local && (filter & FSCRIPT_VAR_FILTER_GLOBAL) && local_var_map != NULL) {
        const char* src = tk_object_get_prop_str(local_var_map, base_name);
        if (src != NULL) {
          str_t resolved;
          str_init(&resolved, 0);
          if (str_set(&resolved, src) == RET_OK && str_append(&resolved, dot) == RET_OK) {
            char* dup = tk_strdup(resolved.str);
            if (dup != NULL && darray_push_unique(result, dup) != RET_OK) {
              TKMEM_FREE(dup);
            }
          }
          str_reset(&resolved);
        }
      }

      is_global = !is_local;

      if (is_global && (filter & FSCRIPT_VAR_FILTER_GLOBAL)) {
        char* dup = tk_strdup(name);
        if (dup != NULL && darray_push_unique(result, dup) != RET_OK) {
          TKMEM_FREE(dup);
        }
      }

      return RET_OK;
    } else {
      if (in_func_body) {
        is_local = (value_id_index(v) >= 0);
      } else {
        is_local = (fscript != NULL && fscript->symbols != NULL &&
                    darray_find_index(fscript->symbols, (void*)name) >= 0);
      }
      is_global = !is_local;
    }
  }

  if (is_system && (filter & FSCRIPT_VAR_FILTER_SYSTEM)) {
    char* dup = tk_strdup(name);
    if (dup != NULL && darray_push_unique(result, dup) != RET_OK) {
      TKMEM_FREE(dup);
    }
  } else if (is_local && (filter & FSCRIPT_VAR_FILTER_LOCAL)) {
    char* dup = tk_strdup(name);
    if (dup != NULL && darray_push_unique(result, dup) != RET_OK) {
      TKMEM_FREE(dup);
    }
  } else if (is_global && (filter & FSCRIPT_VAR_FILTER_GLOBAL)) {
    char* dup = tk_strdup(name);
    if (dup != NULL && darray_push_unique(result, dup) != RET_OK) {
      TKMEM_FREE(dup);
    }
  }

  return RET_OK;
}

static ret_t fscript_get_vars_from_func_call(fscript_t* fscript, fscript_func_call_t* iter,
                                             darray_t* result, uint32_t filter, bool_t in_func_body,
                                             tk_object_t* local_var_map) {
  return_value_if_fail(result != NULL, RET_BAD_PARAMS);

  while (iter != NULL) {
    uint32_t i = 0;

    /* Track set_local assignments to resolve local-to-global paths */
    if (iter->func == func_set_local && iter->args.size >= 2 && local_var_map != NULL) {
      value_t* name_arg = iter->args.args;
      value_t* val_arg = iter->args.args + 1;
      if (name_arg->type == VALUE_TYPE_FSCRIPT_ID && val_arg->type == VALUE_TYPE_FSCRIPT_ID) {
        const char* local_name = value_id(name_arg);
        const char* src_name = value_id(val_arg);
        if (local_name != NULL && src_name != NULL && strchr(src_name, '.') != NULL &&
            strncmp(src_name, FSCRIPT_STR_GLOBAL_PREFIX, FSCRIPT_GLOBAL_PREFIX_LEN) != 0) {
          tk_object_set_prop_str(local_var_map, local_name, src_name);
        }
      }
    }

    if (iter->func == func_function_def && iter->ctx != NULL) {
      fscript_function_def_t* def = (fscript_function_def_t*)(iter->ctx);
      if (def->body != NULL) {
        fscript_get_vars_from_func_call(fscript, def->body, result, filter, TRUE, local_var_map);
      }
    }

    for (i = 0; i < iter->args.size; i++) {
      value_t* v = iter->args.args + i;

      if (v->type == VALUE_TYPE_FSCRIPT_ID) {
        fscript_collect_var(fscript, v, result, filter, in_func_body, local_var_map);
      } else if (v->type == VALUE_TYPE_FSCRIPT_FUNC) {
        fscript_func_call_t* sub = value_func(v);
        fscript_get_vars_from_func_call(fscript, sub, result, filter, in_func_body, local_var_map);
      }
    }

    iter = iter->next;
  }

  return RET_OK;
}

typedef struct _fscript_get_vars_ctx_t {
  darray_t* result;
  uint32_t filter;
  tk_object_t* local_var_map;
  fscript_t* fscript;
} fscript_get_vars_ctx_t;

static ret_t foreach_func_def_get_vars(void* ctx, const void* data) {
  fscript_get_vars_ctx_t* info = (fscript_get_vars_ctx_t*)ctx;
  tk_object_t* local_var_map = info->local_var_map;
  named_value_t* nv = (named_value_t*)(data);
  fscript_function_def_t* def = (fscript_function_def_t*)value_func_def(&(nv->value));

  if (def != NULL && def->body != NULL) {
    fscript_get_vars_from_func_call(info->fscript, def->body, info->result, info->filter, TRUE,
                                    local_var_map);
  }

  return RET_OK;
}

ret_t fscript_get_vars(fscript_t* fscript, uint32_t filter, darray_t* result) {
  fscript_get_vars_ctx_t ctx = {0};
  tk_object_t* local_var_map = object_default_create();
  return_value_if_fail(fscript != NULL && result != NULL, RET_BAD_PARAMS);

  if (filter == 0) filter = FSCRIPT_VAR_FILTER_ALL;

  if (fscript->first != NULL) {
    fscript_get_vars_from_func_call(fscript, fscript->first, result, filter, FALSE, local_var_map);
  }

  if (fscript->funcs_def != NULL) {
    ctx.result = result;
    ctx.filter = filter;
    ctx.fscript = fscript;
    ctx.local_var_map = local_var_map;
    tk_object_foreach_prop(fscript->funcs_def, foreach_func_def_get_vars, &ctx);
  }

  if (local_var_map != NULL) {
    TK_OBJECT_UNREF(local_var_map);
  }

  return RET_OK;
}

double tk_expr_eval(const char* expr) {
  value_t v;
  tk_object_t* obj = NULL;
  value_set_double(&v, 0);
  return_value_if_fail(expr != NULL, 0);

  obj = object_default_create();
  fscript_eval(obj, expr, &v);
  TK_OBJECT_UNREF(obj);

  return value_double(&v);
}

#endif /* WITHOUT_FSCRIPT */
