/**
 * File:   label.c
 * Author: AWTK Develop Team
 * Brief:  label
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
 * 2018-02-06 Li XianJing <xianjimli@hotmail.com> created
 * 2018-12-05 Li XianJing <xianjimli@hotmail.com> supported multi line
 *
 */

#include "tkc/mem.h"
#include "widgets/label.h"
#include "base/line_parser.h"
#include "base/widget_vtable.h"
#include "base/window_manager.h"

static ret_t label_paint_text_mlines(widget_t* widget, canvas_t* c, line_parser_t* p,
                                     glyphs_t* glyphs, int32_t x, int32_t y, int32_t w, int32_t h) {
  int32_t top = y;
  const wchar_t* str = NULL;
  int32_t bottom = y + h;
  style_t* style = widget->astyle;
  int32_t font_size = c->font_size;
  int32_t spacer = style_get_int(style, STYLE_ID_SPACER, 2);
  align_v_t align_v = (align_v_t)style_get_int(style, STYLE_ID_TEXT_ALIGN_V, ALIGN_V_MIDDLE);
  align_h_t align_h = (align_h_t)style_get_int(style, STYLE_ID_TEXT_ALIGN_H, ALIGN_H_CENTER);
  int32_t line_height = font_size + spacer;
  int32_t h_text = p->total_lines * line_height - spacer;
  str = glyphs_get_str(glyphs);

  switch (align_v) {
    case ALIGN_V_MIDDLE: {
      y = (widget->h - h_text) / 2;
      break;
    }
    case ALIGN_V_BOTTOM: {
      y = y + h - h_text;
      break;
    }
    default: {
      break;
    }
  }

  y = tk_max(y, top);
  canvas_set_text_align(c, align_h, align_v);

  while (line_parser_next(p) == RET_OK) {
    uint32_t size = 0;
    uint32_t glyph_count = p->line_size;
    rect_t r = rect_init(x, y, w, font_size);

    if ((y + font_size) > bottom) {
      break;
    }

    if (glyph_count > 0) {
      for (size = 0; size < p->line_size; size++) {
        if (str[size + p->line_index] == '\r' || str[size + p->line_index] == '\n') {
          break;
        }
      }

      widget_draw_text_in_rect_with_glyphs(widget, c, glyphs, p->line_index, size, &r, FALSE);
    }

    y += line_height;
  }

  return RET_OK;
}

static ret_t label_paint_text(widget_t* widget, canvas_t* c, const wchar_t* str, uint32_t size) {
  line_parser_t p;
  ret_t ret = RET_OK;
  label_t* label = LABEL(widget);
  glyphs_t* glyphs = label->glyphs;
  ENSURE(label);
  rect_t r = widget_get_content_area_ex(widget, 0);
  if (glyphs == NULL || !glyphs_get_valid(glyphs) || !tk_str_eq(glyphs->font->name, c->font_name) ||
      glyphs->font_size != c->font_size) {
    if (glyphs != NULL) {
      glyphs_destroy(glyphs);
    }
    glyphs = widget_create_glyphs(widget, c, widget->text.str, size);
    label->glyphs = glyphs;
  }

  return_value_if_fail(glyphs != NULL, RET_FAIL);
  return_value_if_fail((r.w > 0 && widget->h >= c->font_size), RET_FAIL);
  return_value_if_fail(
      line_parser_init(&p, glyphs, c->font_size, r.w, label->line_wrap, label->word_wrap) == RET_OK,
      RET_BAD_PARAMS);

  if (p.total_lines > 1 && !label->ellipses) {
    ret = label_paint_text_mlines(widget, c, &p, glyphs, r.x, r.y, r.w, r.h);
  } else {
    wstr_t str = widget->text;
    str.size = size;

    ret = widget_paint_helper(widget, c, NULL, &str);
  }

  line_parser_deinit(&p);
  return ret;
}

static ret_t label_on_paint_self(widget_t* widget, canvas_t* c) {
  if (widget->text.size > 0 && style_is_valid(widget->astyle)) {
    label_t* label = LABEL(widget);
    ENSURE(label);
    uint32_t size =
        label->length >= 0 ? tk_min(label->length, widget->text.size) : widget->text.size;

    widget_prepare_text_style(widget, c);

    label_paint_text(widget, c, widget->text.str, size);
  } else {
    widget_paint_helper(widget, c, NULL, NULL);
  }

  return RET_OK;
}

static wh_t label_get_text_line_max_w(widget_t* widget, canvas_t* c, glyphs_t* glyphs) {
  wh_t line_max_w = 0;
  uint32_t tmp_cap = 0;
  int32_t* tmp = NULL;
  line_parser_t parser;
  line_parser_t* p = &parser;
  label_t* label = LABEL(widget);
  uint32_t size = label->length >= 0 ? tk_min(label->length, widget->text.size) : widget->text.size;
  return_value_if_fail(line_parser_init(p, glyphs, c->font_size, 0xffff, FALSE, FALSE) == RET_OK,
                       RET_BAD_PARAMS);

  while (line_parser_next(p) == RET_OK) {
    int32_t len = 0;
    tmp = glyphs_get_glyph_indexs_from_str_indexs(glyphs, p->line_index, p->line_size, tmp, tmp_cap,
                                                  &len);
    tmp_cap = len;
    if (len > 0) {
      float_t line_w = glyphs_measure(glyphs, tmp[0], (uint32_t)len);
      if (line_w > line_max_w) {
        line_max_w = (int32_t)line_w;
      }
    }
  }
  TKMEM_FREE(tmp);
  line_parser_deinit(p);
  return line_max_w;
}

ret_t label_set_length(widget_t* widget, int32_t length) {
  label_t* label = LABEL(widget);
  uint32_t size = 0;
  canvas_t* c = widget_get_canvas(widget);
  return_value_if_fail(label != NULL, RET_BAD_PARAMS);
  if (length != label->length) {
    label->length = length;
    if (label->glyphs != NULL) {
      glyphs_destroy(label->glyphs);
    }
    size = label->length >= 0 ? tk_min(label->length, widget->text.size) : widget->text.size;
    widget_prepare_text_style(widget, c);
    label->glyphs = widget_create_glyphs(widget, c, widget->text.str, size);
  }

  return widget_invalidate_force(widget, NULL);
}

ret_t label_set_max_w(widget_t* widget, int32_t max_w) {
  label_t* label = LABEL(widget);
  return_value_if_fail(label != NULL, RET_BAD_PARAMS);
  label->max_w = max_w;

  return widget_invalidate_force(widget, NULL);
}

ret_t label_set_line_wrap(widget_t* widget, bool_t line_wrap) {
  label_t* label = LABEL(widget);
  return_value_if_fail(label != NULL, RET_BAD_PARAMS);
  label->line_wrap = line_wrap;

  return widget_invalidate_force(widget, NULL);
}

ret_t label_set_word_wrap(widget_t* widget, bool_t word_wrap) {
  label_t* label = LABEL(widget);
  return_value_if_fail(label != NULL, RET_BAD_PARAMS);
  label->word_wrap = word_wrap;

  return widget_invalidate_force(widget, NULL);
}

ret_t label_set_ellipses(widget_t* widget, bool_t ellipses) {
  label_t* label = LABEL(widget);
  return_value_if_fail(label != NULL, RET_BAD_PARAMS);

  label->ellipses = ellipses;

  return widget_invalidate_force(widget, NULL);
}

ret_t label_set_text(widget_t* widget, const value_t* v) {
  label_t* label = LABEL(widget);
  uint32_t size = 0;
  canvas_t* c = widget_get_canvas(widget);

  return_value_if_fail(label != NULL, RET_BAD_PARAMS);

  wstr_from_value(&(widget->text), v);
  if (label->glyphs != NULL) {
    glyphs_destroy(label->glyphs);
  }
  size = label->length >= 0 ? tk_min(label->length, widget->text.size) : widget->text.size;
  widget_prepare_text_style(widget, c);
  label->glyphs = widget_create_glyphs(widget, c, widget->text.str, size);

  return widget_invalidate_force(widget, NULL);
}

static ret_t label_get_prop(widget_t* widget, const char* name, value_t* v) {
  label_t* label = LABEL(widget);
  return_value_if_fail(label != NULL && name != NULL && v != NULL, RET_BAD_PARAMS);

  if (tk_str_eq(name, WIDGET_PROP_VALUE)) {
    value_set_wstr(v, widget->text.str);
    return RET_OK;
  } else if (tk_str_eq(name, WIDGET_PROP_LENGTH)) {
    value_set_int(v, label->length);
    return RET_OK;
  } else if (tk_str_eq(name, WIDGET_PROP_MAX_W)) {
    value_set_int(v, label->max_w);
    return RET_OK;
  } else if (tk_str_eq(name, WIDGET_PROP_LINE_WRAP)) {
    value_set_bool(v, label->line_wrap);
    return RET_OK;
  } else if (tk_str_eq(name, WIDGET_PROP_WORD_WRAP)) {
    value_set_bool(v, label->word_wrap);
    return RET_OK;
  } else if (tk_str_eq(name, WIDGET_PROP_ELLIPSES)) {
    value_set_bool(v, label->ellipses);
    return RET_OK;
  }

  return RET_NOT_FOUND;
}

static ret_t label_set_prop(widget_t* widget, const char* name, const value_t* v) {
  return_value_if_fail(widget != NULL && name != NULL && v != NULL, RET_BAD_PARAMS);

  if (widget->auto_adjust_size) {
    widget_set_need_relayout(widget);
  }
  if (tk_str_eq(name, WIDGET_PROP_VALUE) || tk_str_eq(name, WIDGET_PROP_TEXT)) {
    return label_set_text(widget, v);
  } else if (tk_str_eq(name, WIDGET_PROP_LENGTH)) {
    return label_set_length(widget, tk_roundi(value_float(v)));
  } else if (tk_str_eq(name, WIDGET_PROP_MAX_W)) {
    return label_set_max_w(widget, value_int(v));
  } else if (tk_str_eq(name, WIDGET_PROP_LINE_WRAP)) {
    return label_set_line_wrap(widget, value_bool(v));
  } else if (tk_str_eq(name, WIDGET_PROP_WORD_WRAP)) {
    return label_set_word_wrap(widget, value_bool(v));
  } else if (tk_str_eq(name, WIDGET_PROP_ELLIPSES)) {
    return label_set_ellipses(widget, value_bool(v));
  }

  return RET_NOT_FOUND;
}

static ret_t label_auto_adjust_size_impl(widget_t* widget, canvas_t* c, uint32_t min_w,
                                         uint32_t max_w, uint32_t min_h, uint32_t max_h) {
  wh_t w = 0;
  line_parser_t p;
  wh_t widget_w = 0;
  wh_t widget_h = 0;
  wh_t max_line_w = 0;
  int32_t line_height = 0;
  label_t* label = LABEL(widget);
  glyphs_t* glyphs = label->glyphs;
  ENSURE(label);
  style_t* style = widget->astyle;
  int32_t margin = style_get_int(style, STYLE_ID_MARGIN, 2);
  int32_t margin_top = style_get_int(style, STYLE_ID_MARGIN_TOP, margin);
  int32_t margin_left = style_get_int(style, STYLE_ID_MARGIN_LEFT, margin);
  int32_t margin_right = style_get_int(style, STYLE_ID_MARGIN_RIGHT, margin);
  int32_t margin_bottom = style_get_int(style, STYLE_ID_MARGIN_BOTTOM, margin);
  int32_t spacer = style_get_int(style, STYLE_ID_SPACER, 2);
  uint32_t size = label->length >= 0 ? tk_min(label->length, widget->text.size) : widget->text.size;

  widget_prepare_text_style(widget, c);
  line_height = c->font_size + spacer;
  if (widget->text.size == 0) {
    return widget_resize(widget, widget->w, line_height);
  }

  if (glyphs == NULL || !glyphs_get_valid(glyphs) || !tk_str_eq(glyphs->font->name, c->font_name) ||
      glyphs->font_size != c->font_size) {
    if (glyphs != NULL) {
      glyphs_destroy(glyphs);
    }
    glyphs = widget_create_glyphs(widget, c, widget->text.str, size);
    label->glyphs = glyphs;
  }

  return_value_if_fail(glyphs != NULL, RET_FAIL);

  max_line_w = label_get_text_line_max_w(widget, c, glyphs);
  if (label->line_wrap) {
    w = widget->w - margin_left - margin_right;
    if (max_w != 0) {
      w = max_line_w + 1;
    }
  } else {
    w = max_line_w + 1;
  }

  if (max_w != 0) {
    if (w > max_w - margin_left - margin_right) {
      w = max_w - margin_left - margin_right;
    }
  }
  return_value_if_fail(w > 0, RET_BAD_PARAMS);

  return_value_if_fail(
      line_parser_init(&p, glyphs, c->font_size, w, label->line_wrap, label->word_wrap) == RET_OK,
      RET_BAD_PARAMS);

  widget_w = w + margin_left + margin_right;
  widget_h = line_height * p.total_lines + margin_top + margin_bottom;

  widget_w = tk_max(widget_w, min_w);
  widget_h = tk_max(widget_h, min_h);
  if (max_w > 0) {
    widget_w = tk_min(widget_w, max_w);
  }

  if (max_h > 0) {
    widget_h = tk_min(widget_h, max_h);
  }
  line_parser_deinit(&p);
  return widget_resize(widget, widget_w, widget_h);
}

static ret_t label_auto_adjust_size(widget_t* widget) {
  int32_t max_w = 0;
  label_t* label = LABEL(widget);
  canvas_t* c = widget_get_canvas(widget);
  return_value_if_fail(c != NULL, RET_BAD_PARAMS);
  return_value_if_fail(label != NULL && widget->astyle != NULL, RET_BAD_PARAMS);

  if (!widget->auto_adjust_size || !widget_is_window_created(widget)) {
    return RET_OK;
  }

  if (label->max_w != 0) {
    max_w = label->max_w > 0 ? label->max_w : (widget->parent->w + label->max_w);
  }

  return label_auto_adjust_size_impl(widget, c, 0, max_w, 0, 0xffff);
}

ret_t label_resize_to_content(widget_t* widget, uint32_t min_w, uint32_t max_w, uint32_t min_h,
                              uint32_t max_h) {
  label_t* label = LABEL(widget);
  canvas_t* c = widget_get_canvas(widget);
  return_value_if_fail(label != NULL && c != NULL && widget->astyle != NULL, RET_BAD_PARAMS);
  widget_update_style(widget);

  return label_auto_adjust_size_impl(widget, c, min_w, max_w, min_h, max_h);
}

static ret_t label_on_event(widget_t* widget, event_t* e) {
  uint16_t type = e->type;
  label_t* label = LABEL(widget);
  return_value_if_fail(label != NULL && widget != NULL, RET_BAD_PARAMS);

  switch (type) {
    case EVT_RESIZE:
    case EVT_MOVE_RESIZE: {
      widget_set_need_relayout(widget);
      break;
    }
    default:
      break;
  }

  return RET_OK;
}

static ret_t label_on_destroy(widget_t* widget) {
  label_t* label = LABEL(widget);
  return_value_if_fail(label != NULL, RET_BAD_PARAMS);

  if (label->glyphs != NULL) {
    glyphs_destroy(label->glyphs);
    label->glyphs = NULL;
  }
  return RET_OK;
}

static ret_t label_init(widget_t* widget) {
  label_t* label = LABEL(widget);
  return_value_if_fail(label != NULL, RET_BAD_PARAMS);

  label->max_w = 0;
  label->length = -1;
  label->line_wrap = FALSE;
  label->word_wrap = FALSE;

  return RET_OK;
}

static const char* const s_label_properties[] = {WIDGET_PROP_LENGTH,   WIDGET_PROP_LINE_WRAP,
                                                 WIDGET_PROP_MAX_W,    WIDGET_PROP_WORD_WRAP,
                                                 WIDGET_PROP_ELLIPSES, NULL};

TK_DECL_VTABLE(label) = {.size = sizeof(label_t),
                         .type = WIDGET_TYPE_LABEL,
                         .get_parent_vt = TK_GET_PARENT_VTABLE(widget),
                         .clone_properties = s_label_properties,
                         .persistent_properties = s_label_properties,
                         .create = label_create,
                         .init = label_init,
                         .set_prop = label_set_prop,
                         .get_prop = label_get_prop,
                         .on_event = label_on_event,
                         .auto_adjust_size = label_auto_adjust_size,
                         .on_paint_self = label_on_paint_self,
                         .on_destroy = label_on_destroy};

widget_t* label_create(widget_t* parent, xy_t x, xy_t y, wh_t w, wh_t h) {
  widget_t* widget = widget_create(parent, TK_REF_VTABLE(label), x, y, w, h);
  return_value_if_fail(label_init(widget) == RET_OK, NULL);

  return widget;
}

widget_t* label_cast(widget_t* widget) {
  return_value_if_fail(WIDGET_IS_INSTANCE_OF(widget, label), NULL);

  return widget;
}
