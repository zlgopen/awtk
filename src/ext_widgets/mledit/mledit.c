/**
 * File:   mledit.c
 * Author: AWTK Develop Team
 * Brief:  mledit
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
 * 2019-06-08 Li XianJing <xianjimli@hotmail.com> created
 *
 */

#include "tkc/mem.h"
#include "tkc/utf8.h"
#include "tkc/utils.h"
#include "tkc/time_now.h"
#include "base/events.h"
#include "base/layout.h"
#include "mledit/mledit.h"
#include "mledit/line_number.h"
#include "base/input_method.h"
#include "base/window_manager.h"
#include "scroll_view/scroll_bar.h"

static ret_t mledit_init(widget_t* widget);
static ret_t mledit_update_status(widget_t* widget);
static uint32_t mledit_update_text(widget_t* widget);
static ret_t mledit_dispatch_event(widget_t* widget, uint32_t type);

static ret_t mledit_save_text(widget_t* widget) {
  mledit_t* mledit = MLEDIT(widget);
  return_value_if_fail(mledit != NULL, RET_BAD_PARAMS);

  if (mledit->cancelable) {
    wstr_set(&(mledit->saved_text), widget->text.str);
  }

  return RET_OK;
}

static ret_t mledit_rollback_text(widget_t* widget) {
  mledit_t* mledit = MLEDIT(widget);
  return_value_if_fail(mledit != NULL, RET_BAD_PARAMS);

  if (mledit->cancelable) {
    wstr_set(&(mledit->last_changing_text), widget->text.str);
    widget_set_text(widget, mledit->saved_text.str);
    mledit_dispatch_event(widget, EVT_VALUE_CHANGING);
  }

  return RET_OK;
}

static ret_t mledit_commit_text(widget_t* widget) {
  mledit_t* mledit = MLEDIT(widget);
  return_value_if_fail(mledit != NULL, RET_BAD_PARAMS);

  if (mledit->cancelable) {
    wstr_set(&(mledit->saved_text), widget->text.str);
    mledit_update_status(widget);
  }

  return RET_OK;
}

static ret_t mledit_dispatch_event(widget_t* widget, uint32_t type) {
  value_change_event_t evt;
  mledit_t* mledit = MLEDIT(widget);
  wstr_t* text = &(widget->text);
  wstr_t* last = &(mledit->last_changing_text);

  if (type == EVT_VALUE_CHANGED) {
    last = &(mledit->last_changed_text);
  }

  if ((last->size == 0 && text->size == 0) || wstr_equal(last, text)) {
    return RET_NOT_MODIFIED;
  }

  value_change_event_init(&evt, type, widget);
  value_set_wstr(&(evt.old_value), last->str);
  value_set_wstr(&(evt.new_value), text->str);

  widget_dispatch(widget, (event_t*)&evt);

  if (type == EVT_VALUE_CHANGED) {
    wstr_set(last, text->str);
  }

  return RET_OK;
}

ret_t mledit_set_tips(widget_t* widget, const char* tips) {
  mledit_t* mledit = MLEDIT(widget);
  return_value_if_fail(mledit != NULL, RET_BAD_PARAMS);

  mledit->tips = tk_str_copy(mledit->tips, tips);
  text_edit_set_tips(mledit->model, mledit->tips, TRUE);

  return RET_OK;
}

static ret_t mledit_apply_tr_text_before_paint(void* ctx, event_t* e) {
  widget_t* widget = WIDGET(ctx);
  mledit_t* mledit = MLEDIT(widget);
  return_value_if_fail(mledit != NULL, RET_BAD_PARAMS);
  if (mledit->tr_tips != NULL) {
    const char* tr_tips = locale_info_tr(widget_get_locale_info(widget), mledit->tr_tips);
    mledit_set_tips(widget, tr_tips);
  }

  return RET_REMOVE;
}

ret_t mledit_set_tr_tips(widget_t* widget, const char* tr_tips) {
  mledit_t* mledit = MLEDIT(widget);
  widget_t* win = widget_get_window(widget);
  return_value_if_fail(mledit != NULL, RET_BAD_PARAMS);

  if (TK_STR_IS_EMPTY(tr_tips)) {
    TKMEM_FREE(mledit->tr_tips);
    return RET_OK;
  }

  mledit->tr_tips = tk_str_copy(mledit->tr_tips, tr_tips);
  if (win != NULL) {
    tr_tips = locale_info_tr(widget_get_locale_info(widget), tr_tips);
    mledit_set_tips(widget, tr_tips);
  } else {
    widget_on(widget, EVT_BEFORE_PAINT, mledit_apply_tr_text_before_paint, widget);
  }

  return RET_OK;
}

ret_t mledit_set_keyboard(widget_t* widget, const char* keyboard) {
  mledit_t* mledit = MLEDIT(widget);
  return_value_if_fail(mledit != NULL, RET_BAD_PARAMS);

  mledit->keyboard = tk_str_copy(mledit->keyboard, keyboard);

  return RET_OK;
}

ret_t mledit_set_focus(widget_t* widget, bool_t focus) {
  mledit_t* mledit = MLEDIT(widget);
  return_value_if_fail(mledit != NULL, RET_BAD_PARAMS);

  widget_set_focused(widget, focus);
  mledit_update_status(widget);

  return RET_OK;
}

ret_t mledit_set_readonly(widget_t* widget, bool_t readonly) {
  mledit_t* mledit = MLEDIT(widget);
  return_value_if_fail(mledit != NULL, RET_BAD_PARAMS);

  mledit->readonly = readonly;

  return RET_OK;
}

ret_t mledit_set_cancelable(widget_t* widget, bool_t cancelable) {
  mledit_t* mledit = MLEDIT(widget);
  return_value_if_fail(mledit != NULL, RET_BAD_PARAMS);

  mledit->cancelable = cancelable;

  return RET_OK;
}

ret_t mledit_set_wrap_word(widget_t* widget, bool_t wrap_word) {
  mledit_t* mledit = MLEDIT(widget);
  return_value_if_fail(mledit != NULL, RET_BAD_PARAMS);

  mledit->wrap_word = wrap_word;
  text_edit_set_wrap_word(mledit->model, wrap_word);

  return RET_OK;
}

ret_t mledit_set_partial_layout(widget_t* widget, bool_t partial_layout) {
  mledit_t* mledit = MLEDIT(widget);
  return_value_if_fail(mledit != NULL, RET_BAD_PARAMS);

  mledit->partial_layout = partial_layout;
  text_edit_set_partial_layout(mledit->model, partial_layout);

  // 属性可能在 canvas 就绪前设置，这里不要求立即 layout，由下一次绘制完成。
  text_edit_layout(mledit->model);
  widget_invalidate(widget, NULL);

  return RET_OK;
}

ret_t mledit_set_overwrite(widget_t* widget, bool_t overwrite) {
  mledit_t* mledit = MLEDIT(widget);
  return_value_if_fail(mledit != NULL, RET_BAD_PARAMS);

  mledit->overwrite = overwrite;

  return RET_OK;
}

ret_t mledit_set_max_lines(widget_t* widget, uint32_t max_lines) {
  mledit_t* mledit = MLEDIT(widget);
  return_value_if_fail(mledit != NULL, RET_BAD_PARAMS);

  mledit->max_lines = max_lines;
  text_edit_set_max_rows(mledit->model, max_lines);
  mledit_update_text(widget);
  text_edit_layout(mledit->model);

  return RET_OK;
}

ret_t mledit_set_max_chars(widget_t* widget, uint32_t max_chars) {
  mledit_t* mledit = MLEDIT(widget);
  return_value_if_fail(mledit != NULL, RET_BAD_PARAMS);

  mledit->max_chars = max_chars;
  text_edit_set_max_chars(mledit->model, max_chars);
  mledit_update_text(widget);
  text_edit_layout(mledit->model);

  return RET_OK;
}

static ret_t mledit_auto_adjust_height(mledit_t* mledit) {
  ret_t ret = RET_OK;

  if (mledit->auto_adjust_height) {
    wh_t h = 0;
    const uint32_t max_line = 5;
    widget_t* widget = WIDGET(mledit);
    int32_t margin = style_get_int(widget->astyle, STYLE_ID_MARGIN, 0);
    int32_t margin_top = style_get_int(widget->astyle, STYLE_ID_MARGIN_TOP, margin);
    int32_t margin_bottom = style_get_int(widget->astyle, STYLE_ID_MARGIN_BOTTOM, margin);
    text_edit_state_t state = {0};
    text_edit_get_state(mledit->model, &state);
    h = margin_top + margin_bottom +
        tk_clamp(state.last_line_number + 1, 1, max_line) * state.line_height;
    ret = widget_set_prop_int(widget, WIDGET_PROP_H, h);
    if (RET_OK == ret) {
      widget_layout_self(widget);
      text_edit_layout(mledit->model);
    }
  }

  return ret;
}

static ret_t mledit_set_auto_adjust_height(widget_t* widget, bool_t auto_adjust_height) {
  mledit_t* mledit = MLEDIT(widget);
  return_value_if_fail(mledit != NULL, RET_BAD_PARAMS);

  mledit->auto_adjust_height = auto_adjust_height;
  mledit_auto_adjust_height(mledit);

  return RET_OK;
}

static ret_t mledit_get_prop(widget_t* widget, const char* name, value_t* v) {
  mledit_t* mledit = MLEDIT(widget);
  return_value_if_fail(mledit != NULL && name != NULL && v != NULL, RET_BAD_PARAMS);
  if (tk_str_eq(name, WIDGET_PROP_READONLY)) {
    value_set_bool(v, mledit->readonly);
    return RET_OK;
  } else if (tk_str_eq(name, WIDGET_PROP_CANCELABLE)) {
    value_set_bool(v, mledit->cancelable);
    return RET_OK;
  } else if (tk_str_eq(name, MLEDIT_PROP_WRAP_WORD)) {
    value_set_bool(v, mledit->wrap_word);
    return RET_OK;
  } else if (tk_str_eq(name, MLEDIT_PROP_PARTIAL_LAYOUT)) {
    value_set_bool(v, mledit->partial_layout);
    return RET_OK;
  } else if (tk_str_eq(name, MLEDIT_PROP_OVERWRITE)) {
    value_set_bool(v, mledit->overwrite);
    return RET_OK;
  } else if (tk_str_eq(name, MLEDIT_PROP_MAX_LINES)) {
    value_set_int(v, mledit->max_lines);
    return RET_OK;
  } else if (tk_str_eq(name, MLEDIT_PROP_MAX_CHARS)) {
    value_set_int(v, mledit->max_chars);
    return RET_OK;
  } else if (tk_str_eq(name, MLEDIT_PROP_AUTO_ADJUST_HEIGHT)) {
    value_set_bool(v, mledit->auto_adjust_height);
    return RET_OK;
  } else if (tk_str_eq(name, WIDGET_PROP_LEFT_MARGIN)) {
    uint32_t margin = 0;
    if (widget->astyle != NULL) {
      TEXT_EDIT_GET_STYLE_MARGIN(widget->astyle, margin, LEFT);
    }
    if (margin == 0) {
      margin = mledit->left_margin != 0 ? mledit->left_margin : mledit->margin;
    }
    value_set_int(v, margin);
    return RET_OK;
  } else if (tk_str_eq(name, WIDGET_PROP_RIGHT_MARGIN)) {
    uint32_t margin = 0;
    if (widget->astyle != NULL) {
      TEXT_EDIT_GET_STYLE_MARGIN(widget->astyle, margin, RIGHT);
    }
    if (margin == 0) {
      margin = mledit->right_margin != 0 ? mledit->right_margin : mledit->margin;
    }
    value_set_int(v, margin);
    return RET_OK;
  } else if (tk_str_eq(name, WIDGET_PROP_TOP_MARGIN)) {
    uint32_t margin = 0;
    if (widget->astyle != NULL) {
      TEXT_EDIT_GET_STYLE_MARGIN(widget->astyle, margin, TOP);
    }
    if (margin == 0) {
      margin = mledit->top_margin != 0 ? mledit->top_margin : mledit->margin;
    }
    value_set_int(v, margin);
    return RET_OK;
  } else if (tk_str_eq(name, WIDGET_PROP_BOTTOM_MARGIN)) {
    uint32_t margin = 0;
    if (widget->astyle != NULL) {
      TEXT_EDIT_GET_STYLE_MARGIN(widget->astyle, margin, BOTTOM);
    }
    if (margin == 0) {
      margin = mledit->bottom_margin != 0 ? mledit->bottom_margin : mledit->margin;
    }
    value_set_int(v, margin);
    return RET_OK;
  } else if (tk_str_eq(name, WIDGET_PROP_TIPS)) {
    value_set_str(v, mledit->tips);
    return RET_OK;
  } else if (tk_str_eq(name, WIDGET_PROP_TR_TIPS)) {
    value_set_str(v, mledit->tr_tips);
    return RET_OK;
  } else if (tk_str_eq(name, WIDGET_PROP_KEYBOARD)) {
    value_set_str(v, mledit->keyboard);
    return RET_OK;
  } else if (tk_str_eq(name, WIDGET_PROP_FOCUSABLE)) {
    value_set_bool(v, !(mledit->readonly));
    return RET_OK;
  } else if (tk_str_eq(name, WIDGET_PROP_VALUE)) {
    value_set_wstr(v, widget->text.str);
    return RET_OK;
  } else if (tk_str_eq(name, WIDGET_PROP_CARET_X)) {
    text_edit_state_t state;
    text_edit_get_state(mledit->model, &state);
    value_set_int(v, state.caret.x - state.ox);
    return RET_OK;
  } else if (tk_str_eq(name, WIDGET_PROP_CARET_Y)) {
    text_edit_state_t state;
    text_edit_get_state(mledit->model, &state);
    value_set_int(v, state.caret.y - state.oy);
    return RET_OK;
  } else if (tk_str_eq(name, WIDGET_PROP_LINE_HEIGHT) ||
             tk_str_eq(name, WIDGET_PROP_ROW) /* scroll_bar need */) {
    text_edit_state_t state;
    text_edit_get_state(mledit->model, &state);
    value_set_int(v, state.line_height);
    return RET_OK;
  } else if (tk_str_eq(name, WIDGET_PROP_OPEN_IM_WHEN_FOCUSED)) {
    value_set_bool(v, mledit->open_im_when_focused);
    return RET_OK;
  } else if (tk_str_eq(name, WIDGET_PROP_CLOSE_IM_WHEN_BLURED)) {
    value_set_bool(v, mledit->close_im_when_blured);
    return RET_OK;
  } else if (tk_str_eq(name, WIDGET_PROP_INPUTING)) {
    input_method_t* im = input_method();
    bool_t inputing = (im != NULL && im->widget == widget) || mledit->is_key_inputing;
    /* 当控件没有父集窗口或者父集窗口没有打开的时候，通过 focused 来判断是否正在输入 */
    if (!inputing && !widget_is_window_opened(widget)) {
      inputing = widget->focused;
    }
    value_set_bool(v, inputing);
    return RET_OK;
  } else if (tk_str_eq(name, WIDGET_PROP_ACCEPT_RETRUN)) {
    value_set_bool(v, mledit->accept_return);
    return RET_OK;
  } else if (tk_str_eq(name, WIDGET_PROP_ACCEPT_TAB)) {
    value_set_bool(v, mledit->accept_tab);
    return RET_OK;
  }

  return RET_NOT_FOUND;
}

static void mledit_reset_text_edit_layout(text_edit_t* text_edit) {
  text_edit_set_cursor(text_edit, text_edit_get_cursor(text_edit));
  text_edit_set_offset(text_edit, 0, 0);
  text_edit_set_select(text_edit, 0, 0);
  text_edit_layout(text_edit);
}

static ret_t mledit_set_text(widget_t* widget, const value_t* v) {
  wstr_t str;
  wstr_init(&str, 0);
  mledit_t* mledit = MLEDIT(widget);
  ENSURE(mledit);
  return_value_if_fail(wstr_from_value(&str, v) == RET_OK, RET_BAD_PARAMS);

  if (!wstr_equal(&(widget->text), &str)) {
    uint32_t cursor = text_edit_get_cursor(mledit->model);
    text_edit_replace_text(mledit->model, 0, widget->text.size, str.str, str.size);
    mledit_update_text(widget);
    mledit_set_cursor(widget, cursor);
    mledit_reset_text_edit_layout(mledit->model);
    mledit_dispatch_event(widget, EVT_VALUE_CHANGED);
    mledit_update_status(widget);
  }

  wstr_reset(&str);

  return RET_OK;
}
static ret_t mledit_set_prop(widget_t* widget, const char* name, const value_t* v) {
  mledit_t* mledit = MLEDIT(widget);
  return_value_if_fail(widget != NULL && name != NULL && v != NULL, RET_BAD_PARAMS);

  if (tk_str_eq(name, WIDGET_PROP_TEXT) || tk_str_eq(name, WIDGET_PROP_VALUE)) {
    mledit_set_text(widget, v);
    return RET_OK;
  } else if (tk_str_eq(name, WIDGET_PROP_READONLY)) {
    mledit->readonly = value_bool(v);
    return RET_OK;
  } else if (tk_str_eq(name, WIDGET_PROP_CANCELABLE)) {
    mledit->cancelable = value_bool(v);
    return RET_OK;
  } else if (tk_str_eq(name, MLEDIT_PROP_WRAP_WORD)) {
    mledit_set_wrap_word(widget, value_bool(v));
    return RET_OK;
  } else if (tk_str_eq(name, MLEDIT_PROP_PARTIAL_LAYOUT)) {
    mledit_set_partial_layout(widget, value_bool(v));
    return RET_OK;
  } else if (tk_str_eq(name, MLEDIT_PROP_OVERWRITE)) {
    mledit_set_overwrite(widget, value_bool(v));
    return RET_OK;
  } else if (tk_str_eq(name, MLEDIT_PROP_MAX_LINES)) {
    mledit_set_max_lines(widget, value_int(v));
    return RET_OK;
  } else if (tk_str_eq(name, MLEDIT_PROP_MAX_CHARS)) {
    mledit_set_max_chars(widget, value_int(v));
    return RET_OK;
  } else if (tk_str_eq(name, MLEDIT_PROP_AUTO_ADJUST_HEIGHT)) {
    return mledit_set_auto_adjust_height(widget, value_bool(v));
  } else if (tk_str_eq(name, WIDGET_PROP_OPEN_IM_WHEN_FOCUSED)) {
    mledit->open_im_when_focused = value_bool(v);
    return RET_OK;
  } else if (tk_str_eq(name, WIDGET_PROP_CLOSE_IM_WHEN_BLURED)) {
    mledit->close_im_when_blured = value_bool(v);
    return RET_OK;
  } else if (tk_str_eq(name, WIDGET_PROP_MARGIN)) {
    mledit->margin = value_int(v);
    mledit_reset_text_edit_layout(mledit->model);
    return RET_OK;
  } else if (tk_str_eq(name, WIDGET_PROP_LEFT_MARGIN)) {
    mledit->left_margin = value_int(v);
    mledit_reset_text_edit_layout(mledit->model);
    return RET_OK;
  } else if (tk_str_eq(name, WIDGET_PROP_RIGHT_MARGIN)) {
    mledit->right_margin = value_int(v);
    mledit_reset_text_edit_layout(mledit->model);
    return RET_OK;
  } else if (tk_str_eq(name, WIDGET_PROP_TOP_MARGIN)) {
    mledit->top_margin = value_int(v);
    mledit_reset_text_edit_layout(mledit->model);
    return RET_OK;
  } else if (tk_str_eq(name, WIDGET_PROP_BOTTOM_MARGIN)) {
    mledit->bottom_margin = value_int(v);
    mledit_reset_text_edit_layout(mledit->model);
    return RET_OK;
  } else if (tk_str_eq(name, WIDGET_PROP_FOCUS) || tk_str_eq(name, WIDGET_PROP_FOCUSED)) {
    mledit_set_focus(widget, value_bool(v));
    return RET_OK;
  } else if (tk_str_eq(name, WIDGET_PROP_TIPS)) {
    mledit_set_tips(widget, value_str(v));
    return RET_OK;
  } else if (tk_str_eq(name, WIDGET_PROP_TR_TIPS)) {
    mledit_set_tr_tips(widget, value_str(v));
    return RET_OK;
  } else if (tk_str_eq(name, WIDGET_PROP_KEYBOARD)) {
    mledit_set_keyboard(widget, value_str(v));
    return RET_OK;
  } else if (tk_str_eq(name, WIDGET_PROP_ACCEPT_RETRUN)) {
    mledit->accept_return = value_bool(v);
    return RET_OK;
  } else if (tk_str_eq(name, WIDGET_PROP_ACCEPT_TAB)) {
    mledit->accept_tab = value_bool(v);
    return RET_OK;
  }

  return RET_NOT_FOUND;
}

static ret_t mledit_on_destroy(widget_t* widget) {
  mledit_t* mledit = MLEDIT(widget);
  return_value_if_fail(widget != NULL && mledit != NULL, RET_BAD_PARAMS);

  if (mledit->timer_id != TK_INVALID_ID) {
    timer_remove(mledit->timer_id);
  }

  wstr_reset(&(mledit->temp));
  TKMEM_FREE(mledit->tips);
  TKMEM_FREE(mledit->tr_tips);
  TKMEM_FREE(mledit->keyboard);
  wstr_reset(&(mledit->saved_text));
  wstr_reset(&(mledit->last_changing_text));
  wstr_reset(&(mledit->last_changed_text));
  text_edit_destroy(mledit->model);

  return RET_OK;
}

static ret_t mledit_on_paint_self(widget_t* widget, canvas_t* c) {
  mledit_t* mledit = MLEDIT(widget);
  return_value_if_fail(mledit != NULL, RET_BAD_PARAMS);
  text_edit_paint(mledit->model, c);

  return RET_OK;
}

static ret_t mledit_commit_str(widget_t* widget, const char* str) {
  mledit_t* mledit = MLEDIT(widget);
  ret_t ret = RET_BAD_PARAMS;
  return_value_if_fail(mledit != NULL, RET_BAD_PARAMS);
  wstr_set_utf8(&(mledit->temp), str);

  wstr_set(&(mledit->last_changing_text), widget->text.str);
  ret = text_edit_paste(mledit->model, mledit->temp.str, mledit->temp.size);
  if (ret == RET_OK) {
    mledit_dispatch_event(widget, EVT_VALUE_CHANGING);
  }

  return RET_OK;
}

static ret_t mledit_on_ime_stop(void* ctx, event_t* evt) {
  mledit_t* mledit = MLEDIT(ctx);
  widget_t* widget = WIDGET(ctx);
  mledit->is_open_input_method = FALSE;
  // 关闭软键盘后，根据控件本身的焦点状态来决定该控件是否为输入状态
  mledit->is_key_inputing = widget->focused;
  return RET_REMOVE;
}

static ret_t mledit_request_input_method_impl(widget_t* widget) {
  mledit_t* mledit = MLEDIT(widget);
  input_method_t* im = input_method();
  return_value_if_fail(mledit != NULL, RET_BAD_PARAMS);
  mledit->is_open_input_method = TRUE;
  input_method_request(im, widget);
  widget_on(window_manager(), EVT_IM_STOP, mledit_on_ime_stop, widget);
  return RET_OK;
}

static ret_t mledit_request_input_method_on_window_open(void* ctx, event_t* e) {
  mledit_t* mledit = MLEDIT(ctx);
  return_value_if_fail(mledit != NULL, RET_BAD_PARAMS);
  if (!mledit->readonly) {
    mledit_request_input_method_impl(WIDGET(ctx));
  }

  return RET_REMOVE;
}

static ret_t mledit_request_input_method(widget_t* widget) {
  mledit_t* mledit = MLEDIT(widget);
  return_value_if_fail(mledit != NULL, RET_BAD_PARAMS);
  if (mledit->readonly) {
    return RET_OK;
  }

  if (widget_is_window_opened(widget)) {
    mledit_request_input_method_impl(widget);
  } else {
    widget_t* win = widget_get_window(widget);
    if (win != NULL) {
      widget_on(win, EVT_WINDOW_OPEN, mledit_request_input_method_on_window_open, widget);
    }
  }

  return RET_OK;
}

static ret_t mledit_update_caret(const timer_info_t* timer) {
  mledit_t* mledit = NULL;
  widget_t* widget = NULL;
  return_value_if_fail(timer != NULL, RET_REMOVE);

  mledit = MLEDIT(timer->ctx);
  widget = WIDGET(timer->ctx);
  return_value_if_fail(mledit != NULL && widget != NULL, RET_REMOVE);

  if (mledit->readonly) {
    mledit->timer_id = TK_INVALID_ID;
    text_edit_set_caret_visible(mledit->model, FALSE);
    return RET_REMOVE;
  }

  widget_invalidate_force(widget, NULL);
  text_edit_invert_caret_visible(mledit->model);

  if (widget->focused) {
    return RET_REPEAT;
  } else {
    mledit->timer_id = TK_INVALID_ID;
    text_edit_set_caret_visible(mledit->model, FALSE);
    return RET_REMOVE;
  }
}

static ret_t mledit_start_update_caret(mledit_t* mledit) {
#define UPDATE_CARET_TIME 600
  if (mledit->readonly) {
    text_edit_set_caret_visible(mledit->model, FALSE);
  } else {
    if (mledit->timer_id == TK_INVALID_ID) {
      mledit->timer_id = timer_add(mledit_update_caret, WIDGET(mledit), UPDATE_CARET_TIME);
    } else {
      timer_reset(mledit->timer_id);
    }
    text_edit_set_caret_visible(mledit->model, TRUE);
  }
  return RET_OK;
}

static ret_t mledit_update_status(widget_t* widget) {
  mledit_t* mledit = MLEDIT(widget);
  return_value_if_fail(mledit != NULL && widget != NULL, RET_BAD_PARAMS);
  if (mledit->is_activated) {
    return RET_OK;
  }
  if (widget->text.size == 0) {
    if (widget->focused) {
      widget_set_state(widget, WIDGET_STATE_EMPTY_FOCUS);
    } else {
      widget_set_state(widget, WIDGET_STATE_EMPTY);
    }
  } else {
    if (mledit->cancelable) {
      if (!wstr_equal(&(mledit->saved_text), &(widget->text))) {
        widget_set_state(widget, WIDGET_STATE_CHANGED);
        return RET_OK;
      }
    }

    if (widget->focused) {
      widget_set_state(widget, WIDGET_STATE_FOCUSED);
    } else {
      widget_set_state(widget, WIDGET_STATE_NORMAL);
    }
  }

  return RET_OK;
}

static ret_t mledit_pointer_up_cleanup(widget_t* widget) {
  mledit_t* mledit = MLEDIT(widget);
  return_value_if_fail(mledit != NULL && widget != NULL, RET_BAD_PARAMS);

  widget_ungrab(widget->parent, widget);
  widget_set_state(widget, WIDGET_STATE_NORMAL);

  return RET_OK;
}

ret_t mledit_clear(mledit_t* mledit) {
  widget_t* widget = WIDGET(mledit);
  return_value_if_fail(widget != NULL && mledit != NULL, RET_BAD_PARAMS);

  text_edit_replace_text(mledit->model, 0, widget->text.size, NULL, 0);
  mledit_set_cursor(WIDGET(mledit), 0);

  return widget_invalidate_force(widget, NULL);
}

ret_t mledit_set_cursor(widget_t* widget, uint32_t cursor) {
  mledit_t* mledit = MLEDIT(widget);
  return_value_if_fail(widget != NULL && mledit != NULL, RET_BAD_PARAMS);

  return text_edit_set_cursor(mledit->model, cursor);
}

uint32_t mledit_get_cursor(widget_t* widget) {
  mledit_t* mledit = MLEDIT(widget);
  return_value_if_fail(widget != NULL && mledit != NULL, 0);

  return text_edit_get_cursor(mledit->model);
}

ret_t mledit_scroll_to_offset(widget_t* widget, uint32_t offset) {
  mledit_t* mledit = MLEDIT(widget);
  int32_t scroll_y = 0;
  scroll_bar_t* vscroll_bar =
      SCROLL_BAR(widget_lookup_by_type(widget, WIDGET_TYPE_SCROLL_BAR_DESKTOP, TRUE));

  return_value_if_fail(mledit != NULL && mledit->model != NULL, RET_BAD_PARAMS);

  scroll_y = text_edit_get_height(mledit->model, offset);

  if (vscroll_bar != NULL) {
    text_edit_state_t state = {0};
    text_edit_get_state(mledit->model, &state);

    scroll_y = tk_min(scroll_y, tk_max(vscroll_bar->virtual_size - vscroll_bar->widget.h, 0));
  }

  return text_edit_set_offset(mledit->model, 0, scroll_y);
}

static ret_t mledit_focus_request_input_method(const idle_info_t* info) {
  mledit_t* mledit = MLEDIT(info->ctx);
  return_value_if_fail(mledit != NULL, RET_BAD_PARAMS);

  if (mledit->widget.focused && mledit->open_im_when_focused && mledit->widget.target == NULL) {
    mledit->is_open_input_method = TRUE;
    mledit_request_input_method(WIDGET(mledit));
  }

  return RET_REMOVE;
}

static ret_t mledit_on_event(widget_t* widget, event_t* e) {
  ret_t ret = RET_OK;
  uint32_t type = e->type;
  mledit_t* mledit = MLEDIT(widget);
  keyboard_type_t keyboard_type = system_info()->keyboard_type;
  return_value_if_fail(widget != NULL && mledit != NULL && e != NULL, RET_BAD_PARAMS);

  if (!widget->visible) {
    return RET_OK;
  }

  switch (type) {
    case EVT_POINTER_LEAVE: {
      mledit_update_status(widget);
      break;
    }
    case EVT_POINTER_ENTER:
      if (widget->text.size == 0) {
        widget_set_state(widget, WIDGET_STATE_EMPTY_OVER);
      } else {
        widget_set_state(widget, WIDGET_STATE_OVER);
      }
      break;
    case EVT_POINTER_DOWN: {
      pointer_event_t evt = *(pointer_event_t*)e;
      if (widget_find_target(widget, evt.x, evt.y) == NULL) {
        text_edit_click(mledit->model, evt.x, evt.y);
        widget_grab(widget->parent, widget);
      }

      // 处理在 focused 状态下，再次打开软键盘的情况
      if (widget->focused && !mledit->is_open_input_method) {
        if (widget->target == NULL && !mledit->readonly) {
          mledit_request_input_method(widget);
        }
      }
      mledit_update_status(widget);
      widget_invalidate(widget, NULL);
      mledit_start_update_caret(mledit);
      break;
    }
    case EVT_POINTER_DOWN_ABORT: {
      mledit_pointer_up_cleanup(widget);
      widget_invalidate(widget, NULL);
      break;
    }
    case EVT_POINTER_MOVE: {
      pointer_event_t evt = *(pointer_event_t*)e;
      if (widget->parent && widget->parent->grab_widget == widget) {
        if (widget->target == NULL) {
          text_edit_set_lock_scrollbar_value(mledit->model, FALSE);
          text_edit_drag(mledit->model, evt.x, evt.y);
          text_edit_set_lock_scrollbar_value(mledit->model, mledit->lock_scrollbar_value);
          ret = RET_STOP;
        }
      }

      widget_invalidate(widget, NULL);
      break;
    }
    case EVT_POINTER_UP: {
      widget_ungrab(widget->parent, widget);
      widget_invalidate(widget, NULL);
      break;
    }
    case EVT_DOUBLE_CLICK: {
      pointer_event_t evt = *(pointer_event_t*)e;

      if (widget_find_target(widget, evt.x, evt.y) == NULL) {
        text_edit_select_word(mledit->model, mledit_get_cursor(widget));
      }
      break;
    }
    case EVT_KEY_DOWN: {
      ENSURE(key_event_cast(e));
      key_event_t evt = *key_event_cast(e);
#ifdef MACOS
      bool_t is_control = evt.cmd;
#else
      bool_t is_control = evt.ctrl;
#endif

      if (keyboard_type == KEYBOARD_3KEYS || keyboard_type == KEYBOARD_5KEYS) {
        if (!mledit->is_activated) {
          break;
        } else if (key_code_is_enter(evt.key)) {
          break;
        } else if (key_code_is_up(evt.key)) {
          evt.key = TK_KEY_UP;
        } else if (key_code_is_down(evt.key)) {
          evt.key = TK_KEY_DOWN;
        } else if (keyboard_type == KEYBOARD_5KEYS && key_code_is_left(evt.key)) {
          evt.key = TK_KEY_LEFT;
        } else if (keyboard_type == KEYBOARD_5KEYS && key_code_is_right(evt.key)) {
          evt.key = TK_KEY_RIGHT;
        }
      }

      if (evt.key == TK_KEY_ESCAPE || (evt.key >= TK_KEY_F1 && evt.key <= TK_KEY_F12)) {
        break;
      }

      if (mledit->readonly) {
        if (is_control && (evt.key == TK_KEY_C || evt.key == TK_KEY_c || evt.key == TK_KEY_A ||
                           evt.key == TK_KEY_a)) {
          log_debug("copy\n");
        } else {
          break;
        }
      }
      if ((!mledit->accept_tab && !is_control && evt.key == TK_KEY_TAB) ||
          (!mledit->accept_return && !is_control && key_code_is_enter(evt.key))) {
        ret = RET_OK;
        break;
      }
      if ((evt.key < 128 && tk_isprint(evt.key)) || evt.key == TK_KEY_BACKSPACE ||
          evt.key == TK_KEY_DELETE || evt.key == TK_KEY_TAB || key_code_is_enter(evt.key)) {
        wstr_set(&(mledit->last_changing_text), widget->text.str);
        text_edit_key_down(mledit->model, &evt);
        mledit_dispatch_event(widget, EVT_VALUE_CHANGING);
      } else {
        text_edit_key_down(mledit->model, &evt);
      }

      mledit_update_status(widget);
      ret = RET_STOP;
      mledit->is_key_inputing = TRUE;
      widget_invalidate(widget, NULL);
      mledit_start_update_caret(mledit);
      break;
    }
    case EVT_IM_COMMIT: {
      text_edit_state_t state;
      text_edit_get_state(mledit->model, &state);
      im_commit_event_t* evt = (im_commit_event_t*)e;

      if (mledit->readonly) {
        break;
      }
#ifndef AWTK_WEB
      if (!widget->focused) {
        break;
      }
#endif /*AWTK_WEB*/

      if (state.preedit) {
        text_edit_preedit_clear(mledit->model);
      }

      if (evt->replace) {
        mledit_clear(mledit);
      }
      mledit_commit_str(widget, evt->text);
      mledit_update_status(widget);
      widget_invalidate(widget, NULL);
      break;
    }
    case EVT_IM_PREEDIT: {
      text_edit_preedit(mledit->model);
      break;
    }
    case EVT_IM_PREEDIT_CONFIRM: {
      text_edit_preedit_confirm(mledit->model);
      break;
    }
    case EVT_IM_PREEDIT_ABORT: {
      wstr_set(&(mledit->last_changing_text), widget->text.str);
      text_edit_preedit_abort(mledit->model);
      mledit_dispatch_event(widget, EVT_VALUE_CHANGING);
      break;
    }
    case EVT_IM_ACTION: {
      mledit_commit_str(widget, "\n");
      widget_invalidate(widget, NULL);
      break;
    }
    case EVT_KEY_UP: {
      ENSURE(key_event_cast(e));
      key_event_t evt = *key_event_cast(e);

      if (keyboard_type == KEYBOARD_3KEYS || keyboard_type == KEYBOARD_5KEYS) {
        if (!mledit->is_activated) {
          break;
        } else if (key_code_is_up(evt.key)) {
          evt.key = TK_KEY_UP;
        } else if (key_code_is_down(evt.key)) {
          evt.key = TK_KEY_DOWN;
        } else if (keyboard_type == KEYBOARD_5KEYS && key_code_is_left(evt.key)) {
          evt.key = TK_KEY_LEFT;
        } else if (keyboard_type == KEYBOARD_5KEYS && key_code_is_right(evt.key)) {
          evt.key = TK_KEY_RIGHT;
        }
      }

      if (evt.key == TK_KEY_ESCAPE || (evt.key >= TK_KEY_F1 && evt.key <= TK_KEY_F12)) {
        break;
      }

      if (key_code_is_enter(evt.key)) {
        ret = RET_STOP;
      } else {
        ret = text_edit_key_up(mledit->model, &evt);
      }
      mledit->is_key_inputing = TRUE;
      widget_invalidate(widget, NULL);
      break;
    }
    case EVT_IM_CANCEL: {
      mledit_rollback_text(widget);
      break;
    }
    case EVT_UNACTIVATED: {
      mledit->is_activated = FALSE;
      input_method_request(input_method(), NULL);
      if (mledit->timer_id != TK_INVALID_ID) {
        timer_remove(mledit->timer_id);
        mledit->timer_id = TK_INVALID_ID;
        text_edit_set_caret_visible(mledit->model, FALSE);
      }
      break;
    }
    case EVT_ACTIVATED: {
      mledit->is_activated = TRUE;
      mledit_start_update_caret(mledit);
      if (widget->target == NULL) {
        widget_add_idle(widget, mledit_focus_request_input_method);
      }
      mledit_update_status(widget);
      widget_invalidate(widget, NULL);
      mledit_start_update_caret(mledit);
      break;
    }
    case EVT_BLUR: {
      if (mledit->close_im_when_blured) {
        mledit->is_key_inputing = FALSE;
        input_method_request(input_method(), NULL);
      }
      mledit_update_status(widget);
      text_edit_set_lock_scrollbar_value(mledit->model, TRUE);
      text_edit_preedit_confirm(mledit->model);
      text_edit_unselect(mledit->model);
      text_edit_set_lock_scrollbar_value(mledit->model, mledit->lock_scrollbar_value);
      mledit_dispatch_event(widget, EVT_VALUE_CHANGED);
      mledit_commit_text(widget);
      break;
    }
    case EVT_FOCUS: {
      keyboard_type_t keyboard_type = system_info()->keyboard_type;
      if (keyboard_type != KEYBOARD_3KEYS && keyboard_type != KEYBOARD_5KEYS) {
        mledit_start_update_caret(mledit);

        if (widget->target == NULL) {
          mledit->is_open_input_method = TRUE;
          widget_add_idle(widget, mledit_focus_request_input_method);
        }
      }
      mledit_save_text(widget);
      break;
    }
    case EVT_WHEEL: {
      wheel_event_t* evt = (wheel_event_t*)e;
      text_edit_state_t state = {0};
      int32_t oy = 0;
      int32_t max_oy = 0;

      if (evt->dy != 0 && text_edit_get_state(mledit->model, &state) == RET_OK &&
          state.line_height > 0) {
        // 滚轮只滚动视口，不移动光标。
        oy = state.oy + (evt->dy < 0 ? (int32_t)state.line_height : -(int32_t)state.line_height);
        max_oy = tk_max(state.virtual_h - widget->h, 0);
        text_edit_set_offset(mledit->model, 0, tk_clampi(oy, 0, max_oy));
      }
      ret = RET_STOP;
      widget_invalidate(widget, NULL);
      break;
    }
    case EVT_WIDGET_UPDATE_STYLE: {
      widget_invalidate(widget, NULL);
      break;
    }
    case EVT_RESIZE:
    case EVT_MOVE_RESIZE: {
      int32_t saved_offset = -1;
      int32_t start_line = mledit_get_start_line_index(widget);
      if (start_line >= 0) {
        uint32_t start = -1;
        uint32_t end = -1;
        if (mledit_get_offset_at_line(widget, start_line, &start, &end) == RET_OK) {
          saved_offset = start;
        }
      }

      mledit_reset_text_edit_layout(mledit->model);

      if (saved_offset >= 0) {
        mledit_scroll_to_offset(widget, saved_offset);
      }

      mledit_auto_adjust_height(mledit);

      widget_invalidate(widget, NULL);
      break;
    }
    case EVT_VALUE_CHANGED: {
      mledit_auto_adjust_height(mledit);
      break;
    }
    case EVT_VALUE_CHANGING: {
      mledit_update_status(widget);
      mledit_auto_adjust_height(mledit);
      widget_invalidate(widget, NULL);
      break;
    }
    case EVT_WIDGET_LOAD: {
      uint32_t max_size = widget->text.size;
      uint32_t line_break_num = mledit->max_lines;
      uint32_t i = 0;

      for (i = 0; i < max_size; i++) {
        if (i + 1 < max_size &&
            TWINS_WCHAR_IS_LINE_BREAK(widget->text.str[i], widget->text.str[i + 1])) {
          line_break_num--;
          i++;
        } else if (WCHAR_IS_LINE_BREAK(widget->text.str[i])) {
          line_break_num--;
        }
        if (line_break_num == 0) {
          max_size = i;
          break;
        }
      }

      if (mledit->max_chars != 0) {
        max_size = tk_min(max_size, mledit->max_chars);
      }

      wstr_shrink(&(widget->text), max_size);
      text_edit_set_text_changed(mledit->model);

      break;
    }
    case EVT_CONTEXT_MENU: {
      pointer_event_t* evt = (pointer_event_t*)e;
      point_t p = {evt->x, evt->y};
      widget_to_local(widget, &p);
      widget_to_screen(widget, &p);
      text_edit_show_context_menu(mledit->model, p.x, p.y);
      break;
    }
    default:
      break;
  }

  return ret;
}

static ret_t mledit_on_re_translate(widget_t* widget) {
  mledit_t* mledit = MLEDIT(widget);
  return_value_if_fail(mledit != NULL, RET_BAD_PARAMS);
  if (mledit->tr_tips != NULL) {
    const char* tr_tips = locale_info_tr(widget_get_locale_info(widget), mledit->tr_tips);
    mledit_set_tips(widget, tr_tips);
  }

  return RET_OK;
}

static ret_t mledit_sync_line_number(widget_t* widget, text_edit_state_t* state) {
  mledit_t* mledit = MLEDIT(widget);
  widget_t* line_number = widget_lookup_by_type(widget, WIDGET_TYPE_LINE_NUMBER, TRUE);
  return_value_if_fail(mledit != NULL, RET_BAD_PARAMS);
  if (line_number != NULL) {
    const uint32_t* lines_of_each_row = text_edit_get_lines_of_each_row(mledit->model);
    if (lines_of_each_row != NULL) {
      line_number_set_lines_of_each_row(line_number, lines_of_each_row, state->max_rows);
    }

    line_number_set_yoffset(line_number, state->oy);
    line_number_set_line_height(line_number, state->line_height);
    line_number_set_top_margin(line_number, widget_get_prop_int(widget, WIDGET_PROP_TOP_MARGIN, 0));
    line_number_set_bottom_margin(line_number,
                                  widget_get_prop_int(widget, WIDGET_PROP_BOTTOM_MARGIN, 0));

    widget_invalidate_force(line_number, NULL);
  }

  return RET_BAD_PARAMS;
}

static ret_t mledit_sync_scrollbar(widget_t* widget, text_edit_state_t* state) {
  xy_t y = 0;
  wh_t virtual_h = 0;
  int32_t margin = 0;
  int32_t margin_top = 0;
  int32_t margin_bottom = 0;
  widget_t* vscroll_bar = NULL;
  mledit_t* mledit = MLEDIT(widget);
  return_value_if_fail(mledit != NULL, RET_BAD_PARAMS);

  margin = style_get_int(widget->astyle, STYLE_ID_MARGIN, 0);
  margin_top = style_get_int(widget->astyle, STYLE_ID_MARGIN_TOP, margin);
  margin_bottom = style_get_int(widget->astyle, STYLE_ID_MARGIN_BOTTOM, margin);

  virtual_h = (state->last_line_number + 1) * state->line_height + margin_top + margin_bottom;
  vscroll_bar = widget_lookup_by_type(widget, WIDGET_TYPE_SCROLL_BAR_DESKTOP, TRUE);

  if (vscroll_bar != NULL) {
    virtual_h = virtual_h >= vscroll_bar->h ? virtual_h : vscroll_bar->h;

    if (virtual_h > vscroll_bar->h) {
      y = (int64_t)state->oy * (int64_t)virtual_h / (virtual_h - vscroll_bar->h);
    } else {
      y = 0;
    }

    scroll_bar_set_params(vscroll_bar, virtual_h, state->line_height);
    scroll_bar_set_value_only(vscroll_bar, y);
    widget_invalidate_force(vscroll_bar, NULL);
  }

  return RET_OK;
}

static ret_t mledit_on_text_edit_state_changed(void* ctx, text_edit_state_t* state) {
  widget_t* widget = WIDGET(ctx);

  mledit_sync_line_number(widget, state);
  mledit_sync_scrollbar(widget, state);

  widget_invalidate_force(widget, NULL);

  return RET_OK;
}

static ret_t mledit_on_scroll_bar_value_changed(void* ctx, event_t* e) {
  int32_t value = 0;
  mledit_t* mledit = MLEDIT(ctx);
  ENSURE(mledit);
  widget_t* vscroll_bar = e != NULL ? WIDGET(e->target) : NULL;
  scroll_bar_t* scroll_bar = SCROLL_BAR(vscroll_bar);

  return_value_if_fail(vscroll_bar != NULL && scroll_bar != NULL, RET_BAD_PARAMS);

  value = widget_get_value(vscroll_bar);
  value = (int64_t)(scroll_bar->virtual_size - vscroll_bar->h) * (int64_t)value /
          scroll_bar->virtual_size;

  if (mledit->overwrite && mledit->max_chars == 0 && mledit->max_lines != 0) {
    if (value == scroll_bar->virtual_size - vscroll_bar->h) {
      mledit->lock_scrollbar_value = FALSE;
    } else {
      mledit->lock_scrollbar_value = TRUE;
    }
    text_edit_set_lock_scrollbar_value(mledit->model, mledit->lock_scrollbar_value);
  }
  text_edit_set_offset(mledit->model, 0, value);

  return RET_OK;
}

static ret_t mledit_on_scroll_bar_move_resize(void* ctx, event_t* e) {
  mledit_t* mledit = MLEDIT(ctx);
  text_edit_state_t state;
  return_value_if_fail(mledit != NULL, RET_BAD_PARAMS);

  text_edit_get_state(mledit->model, &state);
  mledit_sync_scrollbar(&mledit->widget, &state);

  return RET_OK;
}

ret_t mledit_set_open_im_when_focused(widget_t* widget, bool_t open_im_when_focused) {
  mledit_t* mledit = MLEDIT(widget);
  return_value_if_fail(mledit != NULL, RET_BAD_PARAMS);

  mledit->open_im_when_focused = open_im_when_focused;

  return RET_OK;
}

ret_t mledit_set_close_im_when_blured(widget_t* widget, bool_t close_im_when_blured) {
  mledit_t* mledit = MLEDIT(widget);
  return_value_if_fail(mledit != NULL, RET_BAD_PARAMS);

  mledit->close_im_when_blured = close_im_when_blured;

  return RET_OK;
}

ret_t mledit_set_select(widget_t* widget, uint32_t start, uint32_t end) {
  mledit_t* mledit = MLEDIT(widget);
  return_value_if_fail(mledit != NULL && mledit->model != NULL, RET_BAD_PARAMS);

  return text_edit_set_select(mledit->model, start, end);
}

char* mledit_get_selected_text(widget_t* widget) {
  mledit_t* mledit = MLEDIT(widget);
  return_value_if_fail(mledit != NULL && mledit->model != NULL, NULL);

  return text_edit_get_selected_text(mledit->model);
}

static void mledit_fix_state(mledit_t* mledit, uint32_t offset, uint32_t rm_num, uint32_t cursor) {
  text_edit_state_t state = {0};
  text_edit_get_state(mledit->model, &state);

  if (state.select_start <= offset && state.select_end >= offset) {
    state.select_start = state.select_end = 0;
  } else {
    if (state.select_start >= rm_num && state.select_end >= rm_num) {
      state.select_start -= rm_num;
      state.select_end -= rm_num;
    } else {
      state.select_start = state.select_end = 0;
    }
  }

  mledit->model->ignore_layout = TRUE;
  mledit_set_select(WIDGET(mledit), state.select_start, state.select_end);
  mledit_set_cursor(WIDGET(mledit), cursor);
  mledit->model->ignore_layout = FALSE;
}

static uint32_t mledit_update_text(widget_t* widget) {
  mledit_t* mledit = MLEDIT(widget);
  int32_t i = 0;
  uint32_t rm_cnt = 0;
  uint32_t line_num = 1;
  wstr_t* text = &(mledit->model->widget->text);

  /* handle max_chars */
  if (mledit->max_chars != 0 && mledit->max_chars < text->size) {
    rm_cnt = text->size - mledit->max_chars;
    wstr_remove(text, 0, rm_cnt);
  }

  /* handle max_lines */
  if (mledit->max_lines > 0) {
    for (i = (int32_t)(text->size) - 1; i >= 0; --i) {
      if (i > 0 && TWINS_WCHAR_IS_LINE_BREAK(text->str[i - 1], text->str[i])) {
        ++line_num;
        if (line_num > mledit->max_lines) {
          break;
        }

        --i;
      } else if (WCHAR_IS_LINE_BREAK(text->str[i])) {
        ++line_num;
        if (line_num > mledit->max_lines) {
          break;
        }
      }
    }
  } else {
    rm_cnt = text->size;
    wstr_remove(text, 0, text->size);
  }
  if (i >= 0) {
    rm_cnt += i + 1;
    wstr_remove(text, 0, i + 1);
  }

  if (rm_cnt > 0) {
    text_edit_set_text_changed(mledit->model);
  }

  return rm_cnt;
}

static ret_t mledit_insert_text_overwrite(widget_t* widget, uint32_t offset, const char* newtext) {
  mledit_t* mledit = MLEDIT(widget);
  wstr_t s = {0};
  wstr_t* text = NULL;
  uint32_t rm_cnt = 0;
  uint32_t newtext_len = 0;
  return_value_if_fail(mledit != NULL && mledit->model != NULL, RET_BAD_PARAMS);

  /* generate new text */
  wstr_init(&s, 0);
  wstr_set_utf8(&s, newtext);
  text = &(mledit->model->widget->text);
  offset = tk_min(offset, text->size);
  wstr_insert(text, offset, s.str, s.size);
  newtext_len = s.size;
  if (newtext_len > 0) {
    text_edit_set_text_changed(mledit->model);
  }

  rm_cnt = mledit_update_text(widget);

  /* layout insert text & fix select & cursor */
  text_edit_multi_line_insert_text_layout(mledit->model, offset, newtext_len, s.str, TRUE, rm_cnt);
  mledit_fix_state(mledit, offset, rm_cnt, text->size);
  wstr_reset(&s);

  /* 新加入的文本 由于 max_chars 或 max_lines的限制， 实际上完全没加到文本中 */
  if (offset + newtext_len <= rm_cnt) {
    return RET_SKIP;
  }
  return RET_OK;
}

ret_t mledit_insert_text(widget_t* widget, uint32_t offset, const char* text) {
  ret_t ret = RET_OK;
  mledit_t* mledit = MLEDIT(widget);
  return_value_if_fail(mledit != NULL && mledit->model != NULL, RET_BAD_PARAMS);

  if (!mledit->overwrite || mledit->max_chars > 0 || mledit->max_lines == 0) {
    ret = text_edit_insert_text(mledit->model, offset, text);
  } else {
    ret = mledit_insert_text_overwrite(widget, offset, text);
  }

  if (ret == RET_OK) {
    mledit_dispatch_event(widget, EVT_VALUE_CHANGED);
    mledit_update_status(widget);
  }
  widget_invalidate(widget, NULL);

  return ret;
}

static ret_t mledit_on_add_child(widget_t* widget, widget_t* child) {
  mledit_t* mledit = MLEDIT(widget);
  const char* type = widget_get_type(child);
  return_value_if_fail(mledit != NULL && widget != NULL && child != NULL, RET_BAD_PARAMS);

  if (tk_str_eq(type, WIDGET_TYPE_SCROLL_BAR_DESKTOP)) {
    widget_on(child, EVT_VALUE_CHANGED, mledit_on_scroll_bar_value_changed, widget);
    widget_on(child, EVT_MOVE_RESIZE, mledit_on_scroll_bar_move_resize, widget);
  }

  text_edit_set_on_state_changed(mledit->model, mledit_on_text_edit_state_changed, widget);

  return RET_CONTINUE;
}

static ret_t mledit_init_idle_func(const idle_info_t* info) {
  text_edit_state_t state = {0};
  mledit_t* mledit = MLEDIT(info->ctx);
  return_value_if_fail(mledit != NULL, RET_BAD_PARAMS);

  text_edit_get_state(mledit->model, &state);
  mledit_on_text_edit_state_changed(mledit, &state);

  return RET_REMOVE;
}

const char* s_mledit_properties[] = {WIDGET_PROP_READONLY,
                                     WIDGET_PROP_CANCELABLE,
                                     WIDGET_PROP_MARGIN,
                                     WIDGET_PROP_LEFT_MARGIN,
                                     WIDGET_PROP_RIGHT_MARGIN,
                                     WIDGET_PROP_TOP_MARGIN,
                                     WIDGET_PROP_BOTTOM_MARGIN,
                                     WIDGET_PROP_TIPS,
                                     WIDGET_PROP_TR_TIPS,
                                     WIDGET_PROP_KEYBOARD,
                                     WIDGET_PROP_OPEN_IM_WHEN_FOCUSED,
                                     WIDGET_PROP_CLOSE_IM_WHEN_BLURED,
                                     MLEDIT_PROP_MAX_LINES,
                                     MLEDIT_PROP_MAX_CHARS,
                                     MLEDIT_PROP_WRAP_WORD,
                                     MLEDIT_PROP_OVERWRITE,
                                     NULL};

TK_DECL_VTABLE(mledit) = {.size = sizeof(mledit_t),
                          .type = WIDGET_TYPE_MLEDIT,
                          .focusable = TRUE,
                          .inputable = TRUE,
                          .pointer_cursor = WIDGET_CURSOR_EDIT,
                          .clone_properties = s_mledit_properties,
                          .persistent_properties = s_mledit_properties,
                          .get_parent_vt = TK_GET_PARENT_VTABLE(widget),
                          .create = mledit_create,
                          .init = mledit_init,
                          .on_paint_self = mledit_on_paint_self,
                          .on_re_translate = mledit_on_re_translate,
                          .set_prop = mledit_set_prop,
                          .get_prop = mledit_get_prop,
                          .on_event = mledit_on_event,
                          .on_add_child = mledit_on_add_child,
                          .on_destroy = mledit_on_destroy};

static ret_t mledit_init(widget_t* widget) {
  mledit_t* mledit = MLEDIT(widget);
  return_value_if_fail(mledit != NULL, RET_BAD_PARAMS);

  mledit->model = text_edit_create(widget, FALSE);
  ENSURE(mledit->model != NULL);

  mledit->wrap_word = TRUE;
  mledit->margin = 1;
  mledit->top_margin = 0;
  mledit->left_margin = 0;
  mledit->right_margin = 0;
  mledit->bottom_margin = 0;
  mledit->max_lines = 100;
  mledit->accept_tab = TRUE;
  mledit->accept_return = TRUE;
  wstr_init(&(mledit->temp), 0);
  wstr_init(&(mledit->last_changing_text), 0);
  wstr_init(&(mledit->last_changed_text), 0);
  widget_set_text(widget, L"");
  mledit->close_im_when_blured = TRUE;
  mledit->open_im_when_focused = TRUE;
  wstr_init(&(mledit->saved_text), 0);

  mledit_update_status(widget);
  widget_add_idle(widget, mledit_init_idle_func);
  return RET_OK;
}

widget_t* mledit_create(widget_t* parent, xy_t x, xy_t y, wh_t w, wh_t h) {
  widget_t* widget = widget_create(parent, TK_REF_VTABLE(mledit), x, y, w, h);
  return_value_if_fail(mledit_init(widget) == RET_OK, NULL);
  return widget;
}

widget_t* mledit_cast(widget_t* widget) {
  return_value_if_fail(WIDGET_IS_INSTANCE_OF(widget, mledit), NULL);

  return widget;
}

uint32_t mledit_get_current_line_index(widget_t* widget) {
  text_edit_state_t state;
  mledit_t* mledit = MLEDIT(widget);
  return_value_if_fail(mledit != NULL && mledit->model != NULL, 0);

  return_value_if_fail(text_edit_get_state(mledit->model, &state) == RET_OK, 0);

  return state.current_line_index;
}

uint32_t mledit_get_current_row_index(widget_t* widget) {
  text_edit_state_t state;
  mledit_t* mledit = MLEDIT(widget);
  return_value_if_fail(mledit != NULL && mledit->model != NULL, 0);

  return_value_if_fail(text_edit_get_state(mledit->model, &state) == RET_OK, 0);

  return state.current_row_index;
}

int32_t mledit_get_start_line_index(widget_t* widget) {
  text_edit_state_t state;
  mledit_t* mledit = MLEDIT(widget);
  return_value_if_fail(mledit != NULL && mledit->model != NULL, -1);
  return_value_if_fail(text_edit_get_state(mledit->model, &state) == RET_OK, -1);
  return_value_if_fail(state.line_height > 0, -1);

  return state.oy / state.line_height;
}

int32_t mledit_get_start_row_index(widget_t* widget) {
  text_edit_state_t state;
  mledit_t* mledit = MLEDIT(widget);
  return_value_if_fail(mledit != NULL && mledit->model != NULL, -1);
  return_value_if_fail(text_edit_get_state(mledit->model, &state) == RET_OK, -1);
  return_value_if_fail(state.line_height > 0, -1);

  return text_edit_get_row_of_line(mledit->model, state.oy / state.line_height);
}

ret_t mledit_get_offset_at_line(widget_t* widget, uint32_t line, uint32_t* start, uint32_t* end) {
  mledit_t* mledit = MLEDIT(widget);
  return_value_if_fail(mledit != NULL && mledit->model != NULL, RET_BAD_PARAMS);
  return text_edit_get_offset_at_line(mledit->model, line, start, end);
}

ret_t mledit_get_offset_at_row(widget_t* widget, uint32_t row, uint32_t* start, uint32_t* end) {
  mledit_t* mledit = MLEDIT(widget);
  return_value_if_fail(mledit != NULL && mledit->model != NULL, RET_BAD_PARAMS);
  return text_edit_get_offset_at_row(mledit->model, row, start, end);
}

int32_t mledit_get_line_at(widget_t* widget, uint32_t offset) {
  mledit_t* mledit = MLEDIT(widget);
  return_value_if_fail(mledit != NULL && mledit->model != NULL, -1);
  return text_edit_get_line_at(mledit->model, offset);
}

int32_t mledit_get_row_at(widget_t* widget, uint32_t offset) {
  mledit_t* mledit = MLEDIT(widget);
  return_value_if_fail(mledit != NULL && mledit->model != NULL, -1);
  return text_edit_get_row_at(mledit->model, offset);
}

int32_t mledit_get_row_of_line(widget_t* widget, uint32_t line) {
  mledit_t* mledit = MLEDIT(widget);
  return_value_if_fail(mledit != NULL && mledit->model != NULL, -1);
  return text_edit_get_row_of_line(mledit->model, line);
}

ret_t mledit_get_line_of_row(widget_t* widget, uint32_t row, uint32_t* start, uint32_t* end) {
  mledit_t* mledit = MLEDIT(widget);
  return_value_if_fail(mledit != NULL && mledit->model != NULL, RET_BAD_PARAMS);
  return text_edit_get_line_of_row(mledit->model, row, start, end);
}
