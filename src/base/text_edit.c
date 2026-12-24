/**
 * File:   text_edit.c
 * Author: AWTK Develop Team
 * Brief:  text_edit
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

#include <wctype.h>

#include "tkc/mem.h"
#include "tkc/utf8.h"
#include "tkc/utils.h"
#include "tkc/darray.h"
#include "base/bidi.h"
#include "base/line_parser.h"
#include "base/events.h"
#include "base/text_edit.h"
#include "base/line_break.h"
#include "base/clip_board.h"
#include "base/input_method.h"

#define CHAR_SPACING 1
#define FONT_BASELINE 1.25f
#define STB_TEXTEDIT_CHARTYPE wchar_t
#define STB_TEXTEDIT_NEWLINE (wchar_t)('\n')
#define STB_TEXTEDIT_NEWLINER (wchar_t)('\r')
#define STB_TEXTEDIT_STRING text_edit_t

#if !defined(WITH_SDL)
#define STB_TEXTEDIT_UNDOSTATECOUNT 10
#define STB_TEXTEDIT_UNDOCHARCOUNT 32
#endif /*WITH_SDL*/
#define STB_TEXTEDIT_GETWIDTH_NEWLINE 0xffff

#include "stb/stb_textedit.h"

#ifndef BRIEFLY_SHOW_CHAR_TIMER_DURATION
#define BRIEFLY_SHOW_CHAR_TIMER_DURATION 800
#endif /*BRIEFLY_SHOW_CHARS_TIMER_DURATION*/

#define GET_CANVAS(text_edit) widget_get_canvas(WIDGET(text_edit->widget))
typedef struct _text_layout_info_t {
  int32_t w;
  int32_t h;
  int32_t ox;
  int32_t oy;

  uint32_t virtual_w;
  uint32_t virtual_h;
  uint32_t widget_w;
  uint32_t widget_h;
  uint32_t margin_l;
  uint32_t margin_t;
  uint32_t margin_r;
  uint32_t margin_b;
} text_layout_info_t;

typedef struct _line_info_t {
  uint16_t x;
  uint32_t offset;
  uint16_t length;
  float_t text_w;
  int32_t glyph_count;
  int32_t* glyph_arr;
} line_info_t;

// 文档行索引，按换行符分行记录每行的信息
typedef struct _row_index_t {
  uint32_t start_offset;
  uint32_t char_len;
  uint32_t wrap_lines;
  uint32_t prefix_line;
  uint32_t pixel_width;
  bool_t is_layout;
  bool_t glyphs_valid;
} row_index_t;

typedef struct _row_info_t {
  uint16_t length;
  uint32_t line_num;
  darray_t info;
  row_index_t row_msg;
  glyphs_t* glyphs;
} row_info_t;

typedef struct _rows_t {
  uint32_t size;
  uint32_t capacity;
  uint32_t* row_line;
  row_info_t row[1];
} rows_t;

typedef struct _text_edit_impl_t {
  text_edit_t text_edit;
  STB_TexteditState state;

  rows_t* rows;
  glyphs_t* mask_glyphs;
  uint32_t max_chars;
  point_t caret;
  bool_t wrap_word;
  bool_t single_line;
  bool_t caret_visible;
  uint32_t line_height;
  uint32_t last_line_number;
  uint32_t last_row_number;
  uint32_t caret_row_index;
  uint32_t caret_line_index;
  text_layout_info_t layout_info;

  bool_t preedit;
  uint32_t preedit_chars_nr;

  bool_t briefly_show_char;
  uint32_t briefly_show_char_done_timer_id;

  bool_t lock_scrollbar_value;

  /*for single line edit*/
  wchar_t mask_char;
  bool_t mask;

  // 部分 layout 使用的脏标记和结构体数据
  bool_t index_dirty;
  bool_t prefix_dirty;
  bool_t partial_layout;
  bool_t caret_jump_layout;
  int32_t last_layout_w;
  bool_t incremental_edit;
  uint32_t stb_row_num;

  wstr_t tips;
  bool_t tips_is_mlines;
  bool_t is_first_time_layout;
  int32_t font_size;
  const char* font_name;
  void* on_state_changed_ctx;
  text_edit_on_state_changed_t on_state_changed;
  void* on_text_will_delete_ctx;
  text_edit_on_text_will_delete_t on_text_will_delete;
  void* on_char_will_input_ctx;
  text_edit_on_char_will_input_t on_char_will_input;
} text_edit_impl_t;

#define DECL_IMPL(te) text_edit_impl_t* impl = (text_edit_impl_t*)(te)

static ret_t text_edit_notify(text_edit_t* text_edit);
static bool_t text_edit_is_need_layout(text_edit_t* text_edit);
static bool_t text_edit_update_font_info(text_edit_t* text_edit);
static ret_t text_edit_update_caret_pos(text_edit_t* text_edit);
static int32_t text_edit_calc_x_on_canvas(text_edit_t* text_edit, line_info_t* iter,
                                          glyphs_t* glyphs, glyphs_t* mask_glyphs, canvas_t* c);
static ret_t text_edit_select_word_impl(text_edit_t* text_edit, uint32_t cursor, int32_t* start,
                                        int32_t* end);
static wh_t text_edit_measure_char(STB_TEXTEDIT_STRING* str, canvas_t* c,
                                   STB_TEXTEDIT_CHARTYPE* iter, STB_TEXTEDIT_CHARTYPE* chr);
static ret_t text_edit_paste_impl(text_edit_t* text_edit, const wchar_t* str, uint32_t size,
                                  bool_t merge_with_prev);

ret_t text_edit_adjust_ime_rect(rect_t* r, float_t device_pixel_ratio) {
  return_value_if_fail(r != NULL, RET_BAD_PARAMS);

#ifdef MACOS
  /* SDL/Cocoa IME 使用窗口点坐标，与 widget_to_screen 一致 */
  (void)device_pixel_ratio;
#else
  r->x = (xy_t)(r->x * device_pixel_ratio);
  r->y = (xy_t)(r->y * device_pixel_ratio);
  r->w = (wh_t)(r->w * device_pixel_ratio);
  r->h = (wh_t)(r->h * device_pixel_ratio);
#endif /*MACOS*/

  return RET_OK;
}

#ifdef WITH_SDL
#include "platforms/pc/sdl_api.h"
#include "base/native_window.h"
#include "base/window_manager.h"

static ret_t text_edit_update_input_rect(text_edit_t* text_edit) {
  point_t p = {0, 0};
  DECL_IMPL(text_edit);
  SDL_Rect r = {0, 0, 0, 0};
  return_value_if_fail(text_edit != NULL && text_edit->widget != NULL, RET_BAD_PARAMS);
  widget_t* widget = text_edit->widget;

  if (system_info()->app_type != APP_DESKTOP) {
    return RET_OK;
  }
  if (!widget->focused) {
    return RET_OK;
  }

  text_layout_info_t* layout_info = &(impl->layout_info);
  uint32_t x = layout_info->margin_l + impl->caret.x - layout_info->ox;
  uint32_t y = layout_info->margin_t + impl->caret.y - layout_info->oy;

  widget_to_screen(widget, &p);
  p.x = p.x + x;
  p.y = p.y + y;

  {
    rect_t ir = rect_init(p.x, p.y, text_edit->widget->w, impl->font_size);
    text_edit_adjust_ime_rect(&ir, system_info()->device_pixel_ratio);
    r.x = ir.x;
    r.y = ir.y;
    r.w = ir.w;
    r.h = ir.h;
  }

#ifdef AWTK_SDL3
  {
    native_window_t* nw =
        (native_window_t*)widget_get_prop_pointer(window_manager(), WIDGET_PROP_NATIVE_WINDOW);
    SDL_Window* win = nw != NULL ? (SDL_Window*)nw->handle : NULL;
    if (win != NULL) {
      SDL_SetTextInputArea(win, &r, 0);
    }
  }
#else
  SDL_SetTextInputRect(&r);
#endif

  return RET_OK;
}
#else
static ret_t text_edit_update_input_rect(text_edit_t* text_edit) {
  return RET_OK;
}
#endif /*WITH_SDL*/

static ret_t line_info_destroy(void* data) {
  line_info_t* line_info = (line_info_t*)data;
  if (line_info->glyph_arr != NULL) {
    TKMEM_FREE(line_info->glyph_arr);
  }
  TKMEM_FREE(data);

  return RET_OK;
}

static align_h_t widget_get_text_align_h(widget_t* widget) {
  return (align_h_t)style_get_int(widget->astyle, STYLE_ID_TEXT_ALIGN_H, ALIGN_H_LEFT);
}

#define TEXT_EDIT_GET_WIDGET_MARGIN(widget, style, out_value, type)             \
  {                                                                             \
    value_t v;                                                                  \
    value_set_int(&v, 0);                                                       \
    if (widget_get_prop((widget), WIDGET_PROP_##type##_MARGIN, &v) == RET_OK) { \
      (out_value) = value_int(&v);                                              \
    }                                                                           \
    TEXT_EDIT_GET_STYLE_MARGIN(style, out_value, type);                         \
  }

static ret_t widget_get_text_layout_info(widget_t* widget, text_layout_info_t* info) {
  style_t* style = widget->astyle;
  return_value_if_fail(widget != NULL && info != NULL && style != NULL, RET_BAD_PARAMS);

  info->widget_w = widget->w;
  info->widget_h = widget->h;
  info->virtual_w = tk_max(info->virtual_w, widget->w);
  info->virtual_h = tk_max(info->virtual_h, widget->h);

  TEXT_EDIT_GET_WIDGET_MARGIN(widget, style, info->margin_l, LEFT);
  TEXT_EDIT_GET_WIDGET_MARGIN(widget, style, info->margin_r, RIGHT);
  TEXT_EDIT_GET_WIDGET_MARGIN(widget, style, info->margin_t, TOP);
  TEXT_EDIT_GET_WIDGET_MARGIN(widget, style, info->margin_b, BOTTOM);

  info->w = info->widget_w - info->margin_l - info->margin_r;
  info->h = info->widget_h - info->margin_t - info->margin_b;

  return RET_OK;
}

// 失效指定范围的行级缓存，小范围改动时可以减少后续需要 layout 的内容
static void text_edit_invalidate_row_flags_cache(text_edit_impl_t* impl, uint32_t begin,
                                                 uint32_t end) {
  uint32_t i = 0;
  return_if_fail(impl != NULL && impl->rows != NULL);

  end = tk_min(end, impl->rows->capacity);
  for (i = begin; i < end; i++) {
    row_index_t* r = &impl->rows->row[i].row_msg;
    r->wrap_lines = 1;
    r->pixel_width = 0;
    r->is_layout = FALSE;
    r->glyphs_valid = FALSE;
  }
}

// 宽度变化后折行失效，但保留像素宽度用于估算新折行数。
static void text_edit_update_layout_width(text_edit_impl_t* impl) {
  uint32_t i = 0;
  text_layout_info_t* layout_info = &(impl->layout_info);
  widget_t* widget = impl->text_edit.widget;

  if (impl == NULL || impl->rows == NULL) {
    return;
  }

  widget_get_text_layout_info(widget, layout_info);
  if (layout_info->w != impl->last_layout_w) {
    impl->last_layout_w = layout_info->w;
    for (i = 0; i < impl->rows->capacity; i++) {
      impl->rows->row[i].row_msg.is_layout = FALSE;
    }
    impl->prefix_dirty = TRUE;
  }
}

static glyphs_t* text_edit_create_glyphs(text_edit_t* text_edit, const wchar_t* str,
                                         uint32_t size) {
  font_t* font = NULL;
  glyphs_t* glyphs = NULL;
  font_raster_params_t params;
  widget_t* widget = text_edit->widget;
  style_t* style = widget->astyle;
  font_manager_t* fm = widget_get_font_manager(widget);
  bool_t shaping = widget_get_shaping(widget);
  const char* bidi_type = widget_get_bidi(widget);
  const char* font_name = system_info_fix_font_name(style_get_str(style, STYLE_ID_FONT_NAME, NULL));
  canvas_t* c = GET_CANVAS(text_edit);
  uint32_t font_size = style_get_int(style, STYLE_ID_FONT_SIZE, TK_DEFAULT_FONT_SIZE);
  return_value_if_fail(fm != NULL && c != NULL, NULL);

  widget_prepare_text_style(widget, c);
  font_size = c->font_size;

  if (str != NULL && size > 0) {
    font = font_manager_get_font(fm, font_name, font_size);
    if (font != NULL) {
      font_get_raster_params(font, &params);
      params.shaping = shaping;
      params.bidi_type = bidi_type_from_name(bidi_type);
      font_set_raster_params(font, &params);

      glyphs = font_create_glyphs(font, str, size, font_size, NULL);
    }
  }

  return glyphs;
}

// 确保密码掩码字模可用，若非法则进行更新。
static glyphs_t* text_edit_ensure_mask_glyphs(text_edit_t* text_edit) {
  DECL_IMPL(text_edit);
  const wchar_t* mask_str = NULL;
  glyphs_t* mask_glyphs = NULL;

  if (!impl->mask) {
    return NULL;
  }

  if (impl->mask_glyphs != NULL && glyphs_get_valid(impl->mask_glyphs)) {
    mask_str = glyphs_get_str(impl->mask_glyphs);
    if (mask_str != NULL && mask_str[0] == impl->mask_char) {
      return impl->mask_glyphs;
    }
  }

  mask_glyphs = text_edit_create_glyphs(text_edit, &impl->mask_char, 1);
  if (impl->mask_glyphs != NULL) {
    glyphs_destroy(impl->mask_glyphs);
  }

  if (mask_glyphs == NULL) {
    impl->mask_glyphs = NULL;
    return NULL;
  }

  impl->mask_glyphs = mask_glyphs;

  return mask_glyphs;
}

static rows_t* rows_create(uint32_t capacity) {
  uint32_t msize = sizeof(rows_t) + capacity * sizeof(row_info_t);
  rows_t* rows = (rows_t*)TKMEM_ALLOC(msize);
  uint32_t i = 0;
  return_value_if_fail(rows != NULL, NULL);

  memset(rows, 0x00, msize);
  for (i = 0; i < capacity; i++) {
    darray_init(&rows->row[i].info, 4, line_info_destroy, NULL);
    darray_push(&rows->row[i].info, TKMEM_ZALLOC(line_info_t));
    rows->row[i].line_num = 1;
  }

  rows->row_line = TKMEM_ZALLOCN(uint32_t, capacity);
  rows->capacity = capacity;

  return rows;
}

static line_info_t* line_find_by_offset(rows_t* rows, uint32_t offset) {
  uint32_t i = 0;
  return_value_if_fail(rows != NULL, NULL);

  for (i = 0; i < rows->size; i++) {
    uint32_t j = 0;
    row_info_t* row = rows->row + i;
    for (j = 0; j < row->line_num; j++) {
      line_info_t* line = (line_info_t*)darray_get(&row->info, j);
      if (line->offset == offset) {
        return line;
      }
    }
  }

  return NULL;
}

static ret_t rows_destroy(rows_t* rows) {
  uint32_t i = 0;
  return_value_if_fail(rows != NULL, RET_BAD_PARAMS);

  for (i = 0; i < rows->capacity; i++) {
    if (rows->row[i].glyphs != NULL) {
      glyphs_destroy(rows->row[i].glyphs);
      rows->row[i].glyphs = NULL;
    }
    darray_deinit(&rows->row[i].info);
  }
  TKMEM_FREE(rows->row_line);
  TKMEM_FREE(rows);

  return RET_OK;
}

static ret_t text_edit_set_caret_pos(text_edit_impl_t* impl, uint32_t x, uint32_t y,
                                     uint32_t font_size, uint32_t line_number, uint32_t row_num) {
  text_layout_info_t* layout_info = &(impl->layout_info);
  uint32_t caret_top = layout_info->margin_t + y;
  uint32_t caret_bottom = layout_info->margin_t + y + font_size;
  uint32_t caret_left = layout_info->margin_l + x;
  uint32_t caret_right = layout_info->margin_l + x + 1;

  uint32_t view_top = layout_info->oy + layout_info->margin_t;
  uint32_t view_bottom = layout_info->oy + layout_info->margin_t + layout_info->h;
  uint32_t view_left = layout_info->ox + layout_info->margin_l;
  uint32_t view_right = layout_info->ox + layout_info->margin_l + layout_info->w;

  impl->caret.x = x;
  impl->caret.y = y;
  impl->caret_line_index = line_number;
  impl->caret_row_index = row_num;

  if (!impl->lock_scrollbar_value) {
    if (view_top > caret_top) {
      layout_info->oy = caret_top - layout_info->margin_t;
    }

    if (view_bottom < caret_bottom) {
      layout_info->oy = caret_bottom - layout_info->h;
    }

    if (view_left > caret_left) {
      layout_info->ox = caret_left - layout_info->margin_l;
    }

    if (view_right < caret_right || (view_left > caret_left + layout_info->w)) {
      layout_info->ox = caret_right - layout_info->w - layout_info->margin_l;
    }
  }

  if (layout_info->ox < 0) {
    layout_info->ox = 0;
  }

  if (impl->wrap_word) {
    layout_info->ox = 0;
  }

  if (impl->single_line) {
    layout_info->oy = 0;
  }

  return RET_OK;
}

static inline bool_t text_edit_is_preedit_char(text_edit_t* text_edit, uint32_t index) {
  DECL_IMPL(text_edit);
  return impl->preedit && index < impl->state.cursor &&
         index >= (impl->state.cursor - impl->preedit_chars_nr);
}

static inline bool_t text_edit_is_briefly_show_char(text_edit_t* text_edit, uint32_t index) {
  DECL_IMPL(text_edit);
  return impl->briefly_show_char && index == (impl->state.cursor - 1);
}

static float_t text_edit_measure_text_on_canvas(text_edit_t* text_edit, glyphs_t* glyphs,
                                                glyphs_t* mask_glyphs, uint32_t start,
                                                uint32_t size, canvas_t* c) {
  uint32_t i = 0;
  float_t w = 0;
  DECL_IMPL(text_edit);
  float_t mask_w = mask_glyphs != NULL ? glyphs_measure(mask_glyphs, 0, 1) : 0;
  for (i = 0; i < size; i++) {
    float_t chr_w = 0;
    bool_t preedit = text_edit_is_preedit_char(text_edit, i);
    bool_t briefly_show = text_edit_is_briefly_show_char(text_edit, i);
    if (mask_w > 0 && (!preedit && !briefly_show) && impl->mask) {
      chr_w = mask_w + CHAR_SPACING;
    } else {
      const glyph_t* g = glyphs_get(glyphs, i + start);
      if (impl->single_line && g->chr == STB_TEXTEDIT_NEWLINE) {
        chr_w = 4;
      } else {
        chr_w = glyphs_measure(glyphs, i + start, 1);
        if (g->next_glyph == NULL) {
          chr_w += CHAR_SPACING;
        }
      }
    }

    if (chr_w > 0) {
      w += chr_w;
    }
  }

  return w;
}

static void text_edit_adjust_hscroll(text_layout_info_t* layout_info, float_t text_w,
                                     float_t caret_x, uint32_t font_size) {
  if (layout_info->ox + font_size > caret_x) {
    if (layout_info->ox < font_size) {
      layout_info->ox = 0;
    } else {
      layout_info->ox -= font_size;
    }
  } else if (caret_x + font_size > layout_info->ox + layout_info->w) {
    // 超出可视区域右边缘的文本宽度
    float_t text_outside_right_w = text_w - layout_info->ox - layout_info->w;
    text_outside_right_w = tk_max(text_outside_right_w, 0);
    layout_info->ox += (int32_t)tk_min(text_outside_right_w, (float_t)font_size);
  }

  {
    // 文本结束位置到可视区域右边缘的空白宽度
    float_t blank_inside_right_w = layout_info->w - (text_w - layout_info->ox);
    if (blank_inside_right_w > 0) {
      layout_info->ox -= (int32_t)blank_inside_right_w;
      layout_info->ox = tk_max(0, layout_info->ox);
    }
  }
}

// 填充 glyph_arr 数组中的数据
static void text_edit_fill_glyph_arr(line_info_t* line, glyphs_t* glyphs, uint32_t str_start,
                                     uint32_t str_len) {
  int32_t cap = 0;
  int32_t* glyph_arr = glyphs_get_glyph_indexs_from_str_indexs(
      glyphs, str_start, str_len, line->glyph_arr, line->glyph_count, &cap);

  if (glyph_arr != NULL) {
    line->glyph_arr = glyph_arr;
    line->glyph_count = cap;
  }
}

// 记录当前行数据
static void text_edit_finish_line(row_info_t* row, glyphs_t* glyphs, uint32_t offset0,
                                  uint32_t line_start, uint32_t line_end, float_t x,
                                  bool_t add_num_line) {
  line_info_t* line = (line_info_t*)darray_get(&row->info, row->line_num - 1);
  line->x = 0;
  line->text_w = x;
  line->offset = offset0 + line_start;
  line->length = line_end - line_start;
  text_edit_fill_glyph_arr(line, glyphs, line_start, line->length);
  if (add_num_line) {
    row->line_num++;
  }
  if (row->info.size < row->line_num) {
    darray_push(&row->info, TKMEM_ZALLOC(line_info_t));
  }
}

static row_info_t* text_edit_single_line_layout_line(text_edit_t* text_edit, uint32_t row_num,
                                                     uint32_t line_index, uint32_t offset,
                                                     glyphs_t* glyphs, glyphs_t* mask_glyphs) {
  uint32_t y = 0;
  uint32_t index = 0;
  uint32_t caret_x = 0;
  DECL_IMPL(text_edit);
  const glyph_t* g = NULL;
  float_t caret_text_w = 0;
  canvas_t* c = GET_CANVAS(text_edit);
  wstr_t* text = &(text_edit->widget->text);
  STB_TexteditState* state = &(impl->state);
  row_info_t* row = impl->rows->row + row_num;
  text_layout_info_t* layout_info = &(impl->layout_info);
  line_info_t* line = (line_info_t*)darray_head(&row->info);
  align_h_t align_h = widget_get_text_align_h(text_edit->widget);
  int32_t cursor_index = glyphs_get_glyph_index_from_str_index(glyphs, state->cursor);
  float_t text_w = text_edit_measure_text_on_canvas(text_edit, glyphs, mask_glyphs, 0,
                                                    glyphs_get_length(glyphs), c);

  if (cursor_index < 0) {
    // 小于0 说明光标在末尾，查找最后一个字符的字模所在处
    index = glyphs_get_glyph_index_from_str_index(glyphs, text->size - 1);
    g = glyphs_get(glyphs, index);
    caret_text_w = text_edit_measure_text_on_canvas(text_edit, glyphs, mask_glyphs, index,
                                                    glyphs_get_length(glyphs) - index, c);
    if (g != NULL && g->bidi_type == FONT_BIDI_TYPE_RTL) {
      caret_text_w = text_w - caret_text_w;
    } else {
      caret_text_w = text_w;
    }
    assert(state->cursor >= text->size);
  } else {
    index = cursor_index;
    caret_text_w =
        text_edit_measure_text_on_canvas(text_edit, glyphs, mask_glyphs, 0, cursor_index, c);
    g = glyphs_get(glyphs, index);
    if (g != NULL && g->bidi_type == FONT_BIDI_TYPE_RTL) {
      caret_text_w += glyphs_measure(glyphs, index, g->glyph_count);
    }
  }

  assert(offset == 0 && row_num == 0);

  memset(row, 0x00, offsetof(row_info_t, info));
  line->offset = 0;
  line->text_w = text_w;
  line->length = glyphs_get_str_length(glyphs);
  text_edit_fill_glyph_arr(line, glyphs, 0, line->length);
  line->x = text_edit_calc_x_on_canvas(text_edit, line, glyphs, mask_glyphs, c);
  row->line_num = 1;
  row->length = line->length;
  layout_info->virtual_h = tk_max(y, layout_info->widget_h);

  caret_x = (int32_t)caret_text_w;
  if (text_w < layout_info->w) {
    layout_info->ox = 0;
    if (align_h == ALIGN_H_RIGHT) {
      caret_x = (int32_t)((float_t)layout_info->w - (text_w - caret_text_w));
    } else if (align_h == ALIGN_H_CENTER) {
      caret_x = (int32_t)(((float_t)layout_info->w - text_w) / 2 + caret_text_w);
    }
  }

  if (impl->state.select_start == impl->state.select_end) {
    text_edit_adjust_hscroll(layout_info, text_w, caret_x, c->font_size);
  }

  y += (layout_info->h - c->font_size) / 2;
  text_edit_set_caret_pos(impl, caret_x, y, c->font_size, line_index, row_num);

  return row;
}

static row_info_t* text_edit_multi_line_layout_line(text_edit_t* text_edit, uint32_t row_num,
                                                    uint32_t line_index, uint32_t offset,
                                                    glyphs_t* glyphs) {
  uint32_t i = 0;
  float_t x = 0;
  uint32_t gc = 0;
  float_t char_w = 0;
  uint32_t real_index = 0;
  uint32_t str_len = 0;
  uint32_t line_start = 0;
  uint32_t line_end = 0;
  uint32_t last_breakable_i = 0;
  float_t last_breakable_x = 0;
  const glyph_t* g = NULL;
  const glyph_t* last_g = NULL;
  DECL_IMPL(text_edit);
  row_info_t* row = impl->rows->row + row_num;
  uint32_t offset0 = offset;
  text_layout_info_t* layout_info = &(impl->layout_info);

  str_len = glyphs_get_str_length(glyphs);

  memset(row, 0x00, offsetof(row_info_t, info));
  row->line_num = 1;

  for (i = 0; i < str_len;) {
    real_index = glyphs_get_glyph_index_from_str_index(glyphs, i);
    g = glyphs_get(glyphs, real_index);
    if (g == NULL) break;
    gc = g->glyph_count;

    // 换行符强制换行
    if (g->chr == STB_TEXTEDIT_NEWLINER) {
      i++;
      if (i < str_len) {
        real_index = glyphs_get_glyph_index_from_str_index(glyphs, i);
        g = glyphs_get(glyphs, real_index);
        if (g != NULL && g->chr == STB_TEXTEDIT_NEWLINE) {
          i++;
        }
      }
      line_end = i;
    } else if (g->chr == STB_TEXTEDIT_NEWLINE) {
      i++;
      line_end = i;
    } else {
      char_w = glyphs_measure(glyphs, real_index, gc) + CHAR_SPACING;
      if (impl->wrap_word && (x + char_w) > layout_info->w) {
        // 换行，有 last_break 数据就使用，没有以当前位置换行
        if (last_breakable_x > 0) {
          x = last_breakable_x;
          line_end = last_breakable_i;
        } else if (line_start == i) {
          x = char_w;
          line_end = i + g->str_count;
        } else {
          line_end = i;
        }
      } else {
        // 记录 line_break 信息
        if (impl->wrap_word && i > 0) {
          real_index = glyphs_get_glyph_index_from_str_index(glyphs, i - 1);
          last_g = glyphs_get(glyphs, real_index);
          if (last_g != NULL && line_break_check(last_g->chr, g->chr) == LINE_BREAK_ALLOW) {
            last_breakable_i = i;
            last_breakable_x = x;
          }
        }
        x += char_w;
        i += g->str_count;
        continue;
      }
    }

    text_edit_finish_line(row, glyphs, offset0, line_start, line_end, x, TRUE);
    x = 0;
    line_index++;
    line_start = line_end;
    last_breakable_i = 0;
    last_breakable_x = 0;
    i = line_start;
  }

  while (row->info.size > row->line_num) {
    row->info.destroy(darray_pop(&row->info));
  }

  if (i > line_start || line_start == 0) {
    text_edit_finish_line(row, glyphs, offset0, line_start, i, x, FALSE);
  } else {
    // 去除末尾空行多余的 line
    row->line_num--;
    while (row->info.size > row->line_num) {
      row->info.destroy(darray_pop(&row->info));
    }
  }

  row->length = i;

  return row;
}

static ret_t text_edit_fix_oy(text_edit_impl_t* impl) {
  text_layout_info_t* layout_info = &(impl->layout_info);
  uint32_t total_line_height = (impl->last_line_number + 1) * impl->line_height;
  uint32_t max_oy = (total_line_height > layout_info->h) ? total_line_height - layout_info->h : 0;

  layout_info->oy = tk_min(layout_info->oy, max_oy);

  return RET_OK;
}

static row_info_t* text_edit_layout_line(text_edit_t* text_edit, uint32_t row_num,
                                         uint32_t line_index, uint32_t offset, glyphs_t* glyphs,
                                         glyphs_t* mask_glyphs) {
  DECL_IMPL(text_edit);
  if (impl->single_line) {
    return text_edit_single_line_layout_line(text_edit, row_num, line_index, offset, glyphs,
                                             mask_glyphs);
  } else {
    return text_edit_multi_line_layout_line(text_edit, row_num, line_index, offset, glyphs);
  }
}

// 初始化文档行索引信息，内容变化时清除对应的行级缓存，确保字模和 layout 信息准确
static void text_edit_index_set_row(text_edit_impl_t* impl, uint32_t row, uint32_t start_offset,
                                    uint32_t char_len, bool_t incremental) {
  row_index_t* r = &impl->rows->row[row].row_msg;
  uint32_t row_count = impl->rows->size;

  if (incremental && row < row_count) {
    if (r->start_offset == start_offset && r->char_len == char_len) {
      return;
    }

    if (r->char_len == char_len) {
      r->start_offset = start_offset;
      r->is_layout = FALSE;
      r->pixel_width = 0;
      return;
    }
  }

  r->start_offset = start_offset;
  r->char_len = char_len;
  r->wrap_lines = 1;
  r->pixel_width = 0;
  r->is_layout = FALSE;
  r->glyphs_valid = FALSE;
}

// 根据换行符重建行索引
static ret_t text_edit_index_rebuild(text_edit_impl_t* impl) {
  uint32_t i = 0;
  uint32_t row = 0;
  uint32_t row_start = 0;
  wstr_t* text = &(impl->text_edit.widget->text);
  uint32_t size = text->size;
  uint32_t capacity = impl->rows->capacity;
  bool_t incremental = impl->incremental_edit;
  return_value_if_fail(impl->rows != NULL, RET_BAD_PARAMS);

  // 单行编辑器直接设置一行并跳过
  if (impl->single_line) {
    text_edit_index_set_row(impl, 0, 0, size, incremental);
    impl->rows->size = 1;
    impl->index_dirty = FALSE;
    impl->prefix_dirty = TRUE;
    impl->incremental_edit = FALSE;
    return RET_OK;
  }

  // 根据换行符查找并进行换行
  for (i = 0; i + 1 < size; i++) {
    wchar_t c = text->str[i];
    if ((c == STB_TEXTEDIT_NEWLINE || c == STB_TEXTEDIT_NEWLINER) &&
        line_break_check(c, text->str[i + 1]) == LINE_BREAK_MUST) {
      text_edit_index_set_row(impl, row, row_start, i + 1 - row_start, incremental);
      row++;
      row_start = i + 1;

      if (row == capacity) {
        text->size = row_start;
        text->str[row_start] = L'\0';
        break;
      }
    }
  }

  // 末尾换行符后仍需要一个空行承载光标。
  if (size > 0 && row < capacity) {
    wchar_t last = text->str[size - 1];
    if (last == STB_TEXTEDIT_NEWLINE || last == STB_TEXTEDIT_NEWLINER) {
      text_edit_index_set_row(impl, row, row_start, size - row_start, incremental);
      row++;
      row_start = size;
    }
  }

  if (row < capacity) {
    text_edit_index_set_row(impl, row, row_start, size - row_start, incremental);
    row++;
  }

  impl->rows->size = row;
  impl->index_dirty = FALSE;
  impl->prefix_dirty = TRUE;
  impl->incremental_edit = FALSE;

  return RET_OK;
}

// 按字符编码粗略估算字符宽度，用于没有精确宽度时的行数估算。
static uint32_t text_edit_estimate_char_width(wchar_t c, uint32_t font_size) {
  if (c == STB_TEXTEDIT_NEWLINE || c == STB_TEXTEDIT_NEWLINER) {
    return 0;
  }
  if (c >= 0xD800 && c <= 0xDBFF) {
    // UTF-16 代理对的高半部分按一个全角字符估算。
    return font_size + CHAR_SPACING;
  }
  if (c >= 0xDC00 && c <= 0xDFFF) {
    // 低半部分不重复计算。
    return 0;
  }

  bool_t is_fullwidth = ((c >= 0x1100 && c <= 0x115F) || (c >= 0x2E80 && c <= 0xA4CF) ||
                         (c >= 0xAC00 && c <= 0xD7A3) || (c >= 0xF900 && c <= 0xFAFF) ||
                         (c >= 0xFE30 && c <= 0xFE4F) || (c >= 0xFF00 && c <= 0xFF60) ||
                         (c >= 0xFFE0 && c <= 0xFFE6) || (c >= 0x20000 && c <= 0x3FFFD));

  return (is_fullwidth ? font_size : font_size / 2) + CHAR_SPACING;
}

// 估算一行文本的像素宽度，全角按一个字号宽度，半角按半个字号宽度。
static uint64_t text_edit_estimate_row_width(text_edit_impl_t* impl, row_index_t* r,
                                             uint32_t font_size) {
  uint32_t i = 0;
  uint64_t width = 0;
  const wchar_t* str = impl->text_edit.widget->text.str;

  if (str == NULL || r->char_len == 0) {
    return 0;
  }

  for (i = 0; i < r->char_len; i++) {
    width += text_edit_estimate_char_width(str[r->start_offset + i], font_size);
  }

  return width;
}

// 估算未 layout 行的显示行数，已 layout 行使用精确值。
static uint32_t text_edit_estimate_row_wrap(text_edit_impl_t* impl, uint32_t row,
                                            uint32_t font_size) {
  row_index_t* r = &impl->rows->row[row].row_msg;
  uint32_t w = 0;
  uint64_t width = 0;

  // 已 layout 行使用精确值。
  if (r->is_layout) {
    return r->wrap_lines;
  }

  if (!impl->wrap_word || r->char_len == 0) {
    return 1;
  }

  w = impl->layout_info.w > 0 ? impl->layout_info.w : 1;
  width = r->pixel_width;
  if (width == 0 && font_size > 0) {
    width = text_edit_estimate_row_width(impl, r, font_size);
  }
  if (width == 0) {
    return 1;
  }

  return tk_max((width + w - 1) / w, 1);
}

// 某行精确显示行数变化后，增量调整后续前缀和
static ret_t text_edit_prefix_shift_from(text_edit_impl_t* impl, uint32_t row, int32_t delta) {
  uint32_t i = 0;
  uint32_t row_count = impl->rows->size;

  if (delta == 0 || row >= row_count) {
    return RET_OK;
  }

  for (i = row + 1; i < row_count; i++)
    impl->rows->row[i].row_msg.prefix_line =
        (uint32_t)((int32_t)impl->rows->row[i].row_msg.prefix_line + delta);

  return RET_OK;
}

// 整体计算所有行所占行数，没有layout的使用估计值，已经layout的使用精确值
static ret_t text_edit_prefix_rebuild(text_edit_impl_t* impl, uint32_t font_size) {
  uint32_t i = 0;
  uint32_t n = impl->rows->size;
  uint32_t prefix_line = 0;
  return_value_if_fail(impl->rows != NULL, RET_BAD_PARAMS);

  for (i = 0; i < n; i++) {
    row_index_t* r = &impl->rows->row[i].row_msg;
    r->wrap_lines = text_edit_estimate_row_wrap(impl, i, font_size);
    r->prefix_line = prefix_line;
    prefix_line += r->wrap_lines;
  }
  impl->last_line_number = prefix_line > 0 ? prefix_line - 1 : 0;
  impl->prefix_dirty = FALSE;

  return RET_OK;
}

// 外部查询使用，索引和前缀行数总是成对维护
static ret_t text_edit_index_ensure(text_edit_impl_t* impl) {
  canvas_t* c = NULL;
  uint32_t font_size = 0;
  return_value_if_fail(impl != NULL && impl->rows != NULL, RET_BAD_PARAMS);

  if (text_edit_update_font_info(&impl->text_edit)) {
    text_edit_invalidate_row_flags_cache(impl, 0, impl->rows->capacity);
  }

  c = widget_get_canvas(impl->text_edit.widget);
  if (c != NULL) {
    widget_prepare_text_style(impl->text_edit.widget, c);
    font_size = c->font_size;
  } else {
    font_size = (uint32_t)tk_max(impl->font_size, 0);
  }

  if (impl->index_dirty || impl->rows->size == 0) {
    text_edit_index_rebuild(impl);
  }
  if (impl->prefix_dirty) {
    return text_edit_prefix_rebuild(impl, font_size);
  }

  return RET_OK;
}

// 根据 offset 快速定位 row
static int32_t text_edit_index_row_at_offset(text_edit_impl_t* impl, uint32_t offset) {
  int32_t lo = 0;
  int32_t hi = (int32_t)impl->rows->size - 1;

  while (lo <= hi) {
    int32_t mid = (lo + hi) >> 1;
    row_index_t* r = &impl->rows->row[mid].row_msg;

    if (offset < r->start_offset) {
      hi = mid - 1;
    } else if (offset >= r->start_offset + r->char_len) {
      lo = mid + 1;
    } else {
      return mid;
    }
  }

  return impl->rows->size > 0 ? (int32_t)impl->rows->size - 1 : -1;
}

// 通过每行记录的显示行前缀快速定位 row
static int32_t text_edit_index_row_at_line(text_edit_impl_t* impl, uint32_t line) {
  int32_t low = 0;
  int32_t high = (int32_t)impl->rows->size;

  while (low < high) {
    int32_t mid = (low + high) >> 1;
    row_index_t* r = &impl->rows->row[mid].row_msg;

    if (line < r->prefix_line + r->wrap_lines) {
      high = mid;
    } else {
      low = mid + 1;
    }
  }

  return low < (int32_t)impl->rows->size ? low : -1;
}

// 从指定偏移所在的物理行开始失效缓存，保留之前行的精确 layout。
static void text_edit_invalidate_row_flags_cache_from_offset(text_edit_impl_t* impl,
                                                             uint32_t offset) {
  int32_t row = 0;
  return_if_fail(impl != NULL && impl->rows != NULL);

  text_edit_index_ensure(impl);
  if (impl->rows->size > 0) {
    row = text_edit_index_row_at_offset(impl, offset);
    if (row < 0) {
      row = 0;
    }
  }

  text_edit_invalidate_row_flags_cache(impl, (uint32_t)row, impl->rows->capacity);
}

// 根据标志位判断是否需要重新 layout 和获取字模，并返回 layout 完成的行
static row_info_t* text_edit_ensure_row_layout(text_edit_t* text_edit, uint32_t row_num) {
  DECL_IMPL(text_edit);
  canvas_t* c = GET_CANVAS(text_edit);
  row_index_t* ri = NULL;
  row_info_t* row = NULL;
  line_info_t* line = NULL;
  glyphs_t* mask_glyphs = NULL;
  uint32_t k = 0;
  float_t pw = 0;
  return_value_if_fail(c != NULL && row_num < impl->rows->size, NULL);
  return_value_if_fail(impl->rows != NULL && row_num < impl->rows->capacity, NULL);

  ri = &impl->rows->row[row_num].row_msg;
  row = impl->rows->row + row_num;
  if (ri->is_layout) {
    // is_layout 只表示折行缓存有效，字模是否有效需要单独判断。
    if (ri->char_len == 0 ||
        (ri->glyphs_valid && row->glyphs != NULL && glyphs_get_valid(row->glyphs))) {
      return impl->rows->row + row_num;
    }
  }

  if (ri->char_len > 0) {
    // 字库被卸载时 glyphs_t.valid 会被置假，这种缓存行也需要重建字模并重新 layout。
    if (!ri->glyphs_valid || row->glyphs == NULL || !glyphs_get_valid(row->glyphs)) {
      glyphs_t* glyphs = text_edit_create_glyphs(
          text_edit, text_edit->widget->text.str + ri->start_offset, ri->char_len);
      return_value_if_fail(glyphs != NULL, NULL);

      if (row->glyphs != NULL) {
        glyphs_destroy(row->glyphs);
      }
      row->glyphs = glyphs;
      ri->glyphs_valid = TRUE;
    }
    mask_glyphs = text_edit_ensure_mask_glyphs(text_edit);
    row = text_edit_layout_line(text_edit, row_num, ri->prefix_line, ri->start_offset, row->glyphs,
                                mask_glyphs);
    return_value_if_fail(row != NULL, NULL);
  } else {
    // 为空行时，清除行数据
    if (row->glyphs != NULL) {
      glyphs_destroy(row->glyphs);
      row->glyphs = NULL;
    }
    ri->glyphs_valid = FALSE;
    row->length = 0;
    row->line_num = 1;
    line = (line_info_t*)darray_get(&row->info, 0);
    memset(line, 0x00, offsetof(line_info_t, glyph_arr));
    line->offset = ri->start_offset;
    if (impl->single_line) {
      align_h_t align_h = widget_get_text_align_h(text_edit->widget);
      uint32_t caret_x = 0;
      uint32_t caret_y = (impl->layout_info.h - c->font_size) / 2;

      if (align_h == ALIGN_H_CENTER) {
        caret_x = impl->layout_info.w / 2;
      } else if (align_h == ALIGN_H_RIGHT) {
        caret_x = impl->layout_info.w;
      }

      impl->layout_info.ox = 0;
      text_edit_set_caret_pos(impl, caret_x, caret_y, c->font_size, 0, row_num);
    }
  }
  // layout 后同步精确行数，并修正后续行的前缀行号。
  {
    int32_t delta = (int32_t)row->line_num - (int32_t)ri->wrap_lines;
    ri->wrap_lines = row->line_num;
    text_edit_prefix_shift_from(impl, row_num, delta);
  }

  // 更新当前行的标志位信息
  ri->is_layout = TRUE;
  for (k = 0; k < row->line_num; k++) {
    line = (line_info_t*)darray_get(&row->info, k);
    if (line != NULL) {
      pw += line->text_w;
    }
  }
  ri->pixel_width = (int32_t)pw;
  return row;
}

// 同步整体行数和虚拟高度，部分 layout 后精确值可能改变。
static void text_edit_update_layout_metrics(text_edit_impl_t* impl) {
  text_layout_info_t* layout_info = &(impl->layout_info);
  uint32_t row_count = impl->rows->size;
  uint32_t total_line = 0;

  if (row_count > 0) {
    row_index_t* r = &impl->rows->row[row_count - 1].row_msg;
    total_line = r->prefix_line + r->wrap_lines;
  }

  impl->last_row_number = row_count > 0 ? row_count - 1 : 0;
  impl->last_line_number = total_line > 0 ? total_line - 1 : 0;
  layout_info->virtual_h = tk_max(total_line * impl->line_height, layout_info->widget_h);
}

// 按全量或可见范围 layout，必要时延伸到光标所在行。
static ret_t text_edit_layout_rows(text_edit_t* text_edit, bool_t layout_all, uint32_t first_row,
                                   uint32_t first_line, bool_t layout_to_caret) {
  DECL_IMPL(text_edit);
  text_layout_info_t* layout_info = &impl->layout_info;
  int32_t caret_row = -1;
  uint32_t last_row = 0;
  uint32_t visible_line_height = 0;
  uint32_t line_offset_in_row = 0;
  uint32_t i = 0;
  row_info_t* row = NULL;
  uint32_t row_count = impl->rows->size;

  if (row_count == 0) {
    return RET_OK;
  }

  if (layout_to_caret) {
    caret_row = text_edit_index_row_at_offset(impl, impl->state.cursor);
    caret_row = tk_clampi(caret_row, 0, (int32_t)row_count - 1);
    first_row = tk_min(first_row, caret_row);
  }

  last_row = first_row;

  // 全量时循环到末尾；部分 layout 时先覆盖视口，再按需延伸到光标行。
  for (i = (uint32_t)first_row; i < row_count; i++) {
    row = text_edit_ensure_row_layout(text_edit, i);
    if (row == NULL) {
      break;
    }
    last_row = (int32_t)i;

    if (!layout_all) {
      uint32_t row_start_line = impl->rows->row[i].row_msg.prefix_line;

      line_offset_in_row = 0;
      if (first_line > (int32_t)row_start_line) {
        line_offset_in_row = (uint32_t)first_line - row_start_line;
      }

      // 首行可能已滚过部分显示行，只累计视口内的高度。
      if (line_offset_in_row < row->line_num) {
        visible_line_height += (row->line_num - line_offset_in_row) * impl->line_height;
      }

      if (visible_line_height > (uint32_t)layout_info->h &&
          (!layout_to_caret || (int32_t)i >= caret_row)) {
        break;
      }
    }
  }

  if (!layout_all && last_row + 1 < row_count) {
    // 下方多 layout 一行，给估算值和精确值切换留出边界余量。
    text_edit_ensure_row_layout(text_edit, (uint32_t)last_row + 1);
  }

  text_edit_update_layout_metrics(impl);

  return RET_OK;
}

// 部分layout模式下退化为 layout，只更新标志位，保留原本的声明。
ret_t text_edit_multi_line_insert_text_layout(text_edit_t* text_edit, uint32_t offset,
                                              uint32_t insert_length, const wchar_t* wtext,
                                              bool_t overwrite, uint32_t rm_num) {
  DECL_IMPL(text_edit);
  (void)offset;
  (void)wtext;
  (void)overwrite;
  (void)rm_num;

  if (insert_length == 0) {
    return RET_SKIP;
  }

  impl->index_dirty = TRUE;
  return text_edit_layout(text_edit);
}

// 前缀和中的估算值被精确值替换时，按锚点修正 oy，避免视口跳变。
static void text_edit_restore_view_anchor(text_edit_impl_t* impl, uint32_t row,
                                          uint32_t offset_in_row) {
  row_index_t* r = NULL;
  uint32_t row_height = 0;
  int32_t oy = 0;
  int32_t max_oy = 0;
  text_layout_info_t* layout_info = &impl->layout_info;

  if (row >= impl->rows->size || impl->line_height == 0) {
    return;
  }

  r = &impl->rows->row[row].row_msg;
  row_height = r->wrap_lines * impl->line_height;
  offset_in_row = tk_min(offset_in_row, row_height > 0 ? row_height - 1 : 0);
  oy = (int32_t)(r->prefix_line * impl->line_height + offset_in_row);
  max_oy = tk_max((int32_t)layout_info->virtual_h - layout_info->h, 0);
  layout_info->oy = tk_clampi(oy, 0, max_oy);
}

/**
 * 新版 text_edit_layout 优化逻辑：只 layout 可视窗口内的文本，并将 glyphs 字模分段获取。
 * 在设置文本时，根据文本的换行符，将每行的字符串信息分段存储到 row_index 中，并根据字符字号粗略计算每行占用。
 * 在进行 layout 时，根据当前的 oy 与行高计算需要 layout 的起始行，并根据 layout 结果与视口高度决定终点。
 * 在 layout 时，将每行的具体信息覆盖到 row_msg，更新当前记录的精确值。
 * 在光标操作导致 layout，则需要将视口拉到光标所在位置，当前的做法是先根据估计行数计算光标位置并计算一次 oy，
 * 将 oy 拉近到光标附近，随后 layout 当前 oy 的起始行到视口底部或光标位置，最后重新再更新一次确切的光标位置和 oy
 * 若与操作无关，则本次 layout 不修改 oy，只进行文本 layout。
 */
static ret_t text_edit_layout_impl(text_edit_t* text_edit) {
  DECL_IMPL(text_edit);
  canvas_t* c = GET_CANVAS(text_edit);
  text_layout_info_t* layout_info = &(impl->layout_info);
  bool_t has_view_anchor = FALSE;
  uint32_t view_anchor_row = 0;
  uint32_t view_anchor_offset = 0;
  uint32_t first_line = 0;
  uint32_t first_row = 0;
  bool_t scroll_to_caret = FALSE;

  impl->caret.x = 0;
  impl->caret.y = 0;
  impl->last_row_number = 0;
  impl->last_line_number = 0;

  return_value_if_fail(c != NULL, RET_BAD_PARAMS);

  // 光标跳转只对下一次 layout 生效，锁定滚动时不更新到光标。
  scroll_to_caret = impl->caret_jump_layout && !impl->single_line && !impl->lock_scrollbar_value;
  impl->caret_jump_layout = FALSE;

  widget_prepare_text_style(text_edit->widget, c);

  impl->line_height = c->font_size * FONT_BASELINE;

  // 若字号变动，则需要全部置脏
  if (text_edit_update_font_info(text_edit)) {
    text_edit_invalidate_row_flags_cache(impl, 0, impl->rows != NULL ? impl->rows->capacity : 0);
  }
  text_edit_update_layout_width(impl);

  if (layout_info->w <= 0) {
    return RET_OK;
  }

  // 重建文档行索引。
  if (impl->index_dirty || impl->rows->size == 0) {
    text_edit_index_rebuild(impl);
  }

  // 索引重建完成后再记录锚点行号，避免文本变化导致行号平移。
  if (!impl->single_line && impl->rows->size > 0 && impl->line_height > 0 && layout_info->oy >= 0) {
    int32_t row = 0;
    first_line = (uint32_t)layout_info->oy / (uint32_t)impl->line_height;
    row = text_edit_index_row_at_line(impl, first_line);
    if (row >= 0) {
      row_index_t* r = &impl->rows->row[row].row_msg;
      has_view_anchor = TRUE;
      view_anchor_row = (uint32_t)row;
      view_anchor_offset = (uint32_t)layout_info->oy - r->prefix_line * impl->line_height;
      first_row = view_anchor_row;
    }
  }

  // 锚点行号确定后再重建前缀行数。
  if (impl->prefix_dirty) {
    text_edit_prefix_rebuild(impl, c->font_size);
  }

  if (has_view_anchor) {
    // prefix_rebuild 后同一文档行的显示行号会变化，只重算显示行，不改变锚定行。
    row_index_t* r = &impl->rows->row[view_anchor_row].row_msg;
    uint32_t line_offset = view_anchor_offset / (uint32_t)impl->line_height;
    first_line = r->prefix_line + tk_min(line_offset, r->wrap_lines - 1);
  }

  if (impl->single_line && impl->rows->size > 0) {
    row_index_t* r = &impl->rows->row[0].row_msg;
    r->start_offset = 0;
    r->char_len = text_edit->widget->text.size;
    r->is_layout = FALSE;
    r->glyphs_valid = FALSE;
  }

  if (impl->partial_layout) {
    text_edit_layout_rows(text_edit, FALSE, first_row, first_line, scroll_to_caret);
  } else {
    text_edit_layout_rows(text_edit, TRUE, 0, 0, FALSE);
  }
  if (has_view_anchor) {
    text_edit_restore_view_anchor(impl, view_anchor_row, view_anchor_offset);
  }

  // 根据是否光标移动导致的 layout 来决定是否更新 oy 位置到光标处
  if (!impl->single_line) {
    bool_t old_lock = impl->lock_scrollbar_value;
    if (!scroll_to_caret) {
      impl->lock_scrollbar_value = TRUE;
    }
    text_edit_update_caret_pos(text_edit);
    impl->lock_scrollbar_value = old_lock;
  }

  text_edit_update_input_rect(text_edit);
  text_edit_notify(text_edit);

  return RET_OK;
}

ret_t text_edit_layout(text_edit_t* text_edit) {
  if (text_edit == NULL || GET_CANVAS(text_edit) == NULL || text_edit->widget == NULL ||
      text_edit->widget->initializing || text_edit->widget->astyle == NULL) {
    return RET_BAD_PARAMS;
  }
  if (text_edit->ignore_layout) {
    return RET_OK;
  }

  return text_edit_layout_impl(text_edit);
}

// 将当前所有行置为脏，用于设置文本时
ret_t text_edit_set_text_changed(text_edit_t* text_edit) {
  DECL_IMPL(text_edit);

  return_value_if_fail(text_edit != NULL, RET_BAD_PARAMS);

  impl->index_dirty = TRUE;
  impl->prefix_dirty = TRUE;
  impl->incremental_edit = FALSE;
  text_edit_invalidate_row_flags_cache(impl, 0, impl->rows != NULL ? impl->rows->capacity : 0);

  return RET_OK;
}

ret_t text_edit_set_partial_layout(text_edit_t* text_edit, bool_t partial_layout) {
  DECL_IMPL(text_edit);

  return_value_if_fail(text_edit != NULL, RET_BAD_PARAMS);

  if (impl->partial_layout != partial_layout) {
    impl->partial_layout = partial_layout;
    if (!partial_layout) {
      impl->index_dirty = TRUE;
    }
  }

  return RET_OK;
}

static void text_edit_layout_for_stb(StbTexteditRow* row, STB_TEXTEDIT_STRING* str, int offset) {
  DECL_IMPL(str);
  canvas_t* c = GET_CANVAS(str);
  int32_t row_num = 0;
  uint32_t j = 0;
  row_info_t* rinfo = NULL;
  line_info_t* info = NULL;
  uint32_t font_size = c != NULL ? c->font_size : 0;

  row->x0 = 0;
  row->x1 = 0;
  row->num_chars = 1;
  row->num_glyph = 0;
  row->glyph_arr = NULL;

  row->ymin = 0;
  row->ymax = font_size;
  row->baseline_y_delta = impl->line_height;

  if (c == NULL) return;

  // 确保行索引和前缀行数有效
  text_edit_index_ensure(impl);
  row_num = text_edit_index_row_at_offset(impl, (uint32_t)offset);
  if (row_num < 0) return;

  // 记录当前 stb 使用的行数，用于后续 stb 调用相关接口使用对应行的数据并 layout 该行
  impl->stb_row_num = (uint32_t)row_num;
  rinfo = text_edit_ensure_row_layout(str, (uint32_t)row_num);
  if (rinfo == NULL) return;

  for (j = 0; j < rinfo->line_num; j++) {
    line_info_t* line = (line_info_t*)darray_get(&rinfo->info, j);
    if (line != NULL && line->offset == (uint32_t)offset) {
      info = line;
      break;
    }
  }
  if (info == NULL && rinfo->line_num > 0) {
    info = (line_info_t*)darray_get(&rinfo->info, rinfo->line_num - 1);
  }
  if (info != NULL) {
    row->x0 = info->x;
    row->x1 = info->x + info->text_w;
    row->num_chars = info->length;
    row->num_glyph = info->glyph_count;
    row->glyph_arr = info->glyph_arr;
  }

  return;
}

static ret_t text_edit_paint_caret(text_edit_t* text_edit, canvas_t* c) {
  DECL_IMPL(text_edit);
  widget_t* widget = text_edit->widget;
  style_t* style = widget->astyle;
  color_t black = color_init(0, 0, 0, 0xff);
  text_layout_info_t* layout_info = &(impl->layout_info);
  color_t caret_color = style_get_color(style, STYLE_ID_TEXT_COLOR, black);
  uint32_t x = layout_info->margin_l + impl->caret.x - layout_info->ox;
  uint32_t y = layout_info->margin_t + impl->caret.y - layout_info->oy;
  uint32_t caret_height = c->font_size;

  if (!impl->single_line && impl->line_height > 0) {
    caret_height = impl->line_height;
  }

  canvas_set_stroke_color(c, caret_color);
  canvas_draw_vline(c, x, y, caret_height);

  return RET_OK;
}

static ret_t text_edit_paint_tips_mlines_text(text_edit_t* text_edit, canvas_t* c, line_parser_t* p,
                                              glyphs_t* glyphs) {
  int32_t y = 0;
  int32_t w = 0;
  int32_t font_size = 0;
  int32_t line_height = 0;
  const wchar_t* str = NULL;
  DECL_IMPL(text_edit);
  widget_t* widget = text_edit->widget;
  text_layout_info_t* layout_info = 0;
  return_value_if_fail(text_edit != NULL && text_edit->widget != NULL && c != NULL, RET_BAD_PARAMS);

  str = glyphs_get_str(glyphs);
  font_size = c->font_size;
  layout_info = &(impl->layout_info);
  line_height = font_size + style_get_int(text_edit->widget->astyle, STYLE_ID_SPACER, 2);

  w = layout_info->w;
  y = layout_info->margin_t;
  while (line_parser_next(p) == RET_OK) {
    uint32_t size = 0;
    uint32_t glyph_count = p->line_size;
    rect_t r = rect_init(layout_info->margin_l, y, w, font_size);

    if ((y + font_size) > layout_info->h) {
      break;
    }

    if (glyph_count > 0) {
      for (size = 0; size < p->line_size; size++) {
        if (CHAR_IS_LINE_BREAK(str[size + p->line_index])) {
          break;
        }
      }
      widget_draw_text_in_rect_with_glyphs(widget, c, glyphs, p->line_index, size, &r, FALSE);
    }

    y += line_height;
  }

  return RET_OK;
}

static ret_t text_edit_paint_tips_text(text_edit_t* text_edit, canvas_t* c) {
  DECL_IMPL(text_edit);
  uint32_t glyphs_length = 0;
  wstr_t* text = &(impl->tips);
  widget_t* widget = text_edit->widget;
  text_layout_info_t* layout_info = &(impl->layout_info);

  if (text->size > 0) {
    glyphs_t glyphs;
    ret_t ret = widget_init_glyphs(widget, c, &glyphs, text->str, text->size);
    if (ret == RET_OK) {
      glyphs_length = glyphs_get_length(&glyphs);
      if (impl->tips_is_mlines) {
        line_parser_t p;
        line_parser_init(&p, &glyphs, c->font_size, layout_info->w, TRUE, TRUE);
        if (p.total_lines > 1) {
          text_edit_paint_tips_mlines_text(text_edit, c, &p, &glyphs);
        } else {
          align_h_t align_h = c->text_align_h;
          align_v_t align_v = c->text_align_v;
          rect_t r = rect_init(layout_info->margin_l, layout_info->margin_t, layout_info->w,
                               layout_info->h);
          canvas_set_text_align(c, align_h, ALIGN_V_TOP);
          canvas_draw_text_bidi_in_rect_by_glyphs(c, &glyphs, 0, glyphs_length, &r, FALSE);
          canvas_set_text_align(c, align_h, align_v);
        }
        line_parser_deinit(&p);
      } else {
        rect_t r =
            rect_init(layout_info->margin_l, layout_info->margin_t, layout_info->w, layout_info->h);
        canvas_draw_text_bidi_in_rect_by_glyphs(c, &glyphs, 0, glyphs_length, &r, FALSE);
      }
      glyphs_deinit(&glyphs);
    }
  }

  return RET_OK;
}

static int32_t text_edit_calc_x_on_canvas(text_edit_t* text_edit, line_info_t* iter,
                                          glyphs_t* glyphs, glyphs_t* mask_glyphs, canvas_t* c) {
  DECL_IMPL(text_edit);
  text_layout_info_t* layout_info = &(impl->layout_info);
  align_h_t align_h = widget_get_text_align_h(text_edit->widget);

  float_t row_width = text_edit_measure_text_on_canvas(text_edit, glyphs, mask_glyphs, iter->offset,
                                                       iter->glyph_count, c);
  if (row_width < layout_info->w) {
    switch (align_h) {
      case ALIGN_H_CENTER: {
        return (int32_t)(((float_t)layout_info->w - row_width) / 2);
      }
      case ALIGN_H_RIGHT: {
        return (int32_t)((float_t)layout_info->w - row_width);
      }
      default: {
        break;
      }
    }
  }

  return 0;
}

static bool_t text_edit_need_paint_line_background(text_edit_t* text_edit, line_info_t* iter) {
  DECL_IMPL(text_edit);
  STB_TexteditState* state = &(impl->state);
  uint32_t line_start = iter->offset;
  uint32_t line_end = iter->offset + iter->length;
  uint32_t select_start = tk_min(state->select_start, state->select_end);
  uint32_t select_end = tk_max(state->select_start, state->select_end);
  uint32_t preedit_start =
      state->cursor >= impl->preedit_chars_nr ? state->cursor - impl->preedit_chars_nr : 0;
  bool_t has_selected = select_start < line_end && select_end > line_start;
  bool_t has_preedit = impl->preedit && preedit_start < line_end && state->cursor > line_start;

  return has_selected || has_preedit;
}

static ret_t text_edit_paint_line_background(text_edit_t* text_edit, canvas_t* c, line_info_t* iter,
                                             uint32_t y, uint32_t row_start, glyphs_t* glyphs,
                                             glyphs_t* mask_glyphs) {
  float_t x = 0;
  uint32_t k = 0;
  widget_t* widget = text_edit->widget;
  DECL_IMPL(text_edit);
  style_t* style = widget->astyle;
  STB_TexteditState* state = &(impl->state);
  text_layout_info_t* layout_info = &(impl->layout_info);
  uint32_t view_left = layout_info->ox + layout_info->margin_l;
  uint32_t view_right = layout_info->ox + layout_info->margin_l + layout_info->w;
  color_t white = color_init(0xf0, 0xf0, 0xf0, 0xff);
  color_t select_bg_color = style_get_color(style, STYLE_ID_SELECTED_BG_COLOR, white);
  uint32_t select_start = tk_min(state->select_start, state->select_end);
  uint32_t select_end = tk_max(state->select_start, state->select_end);
  uint32_t background_height = c->font_size;

  if (!impl->single_line && impl->line_height > 0) {
    background_height = impl->line_height;
  }

  if (!text_edit_need_paint_line_background(text_edit, iter)) {
    return RET_OK;
  }

  if (impl->single_line) {
    x = layout_info->margin_l + iter->x;
  } else {
    x = layout_info->margin_l;
  }
  canvas_set_fill_color(c, select_bg_color);

  // 先画完所有选中背景，再绘制文字，避免后一个字符的背景覆盖前一个字形。
  for (k = 0; k < iter->glyph_count; k++) {
    uint32_t offset = row_start + glyphs_get_str_index_from_glyph_index(glyphs, iter->glyph_arr[k]);
    bool_t selected = offset >= select_start && offset < select_end;
    bool_t preedit = text_edit_is_preedit_char(text_edit, offset);
    bool_t briefly_show = text_edit_is_briefly_show_char(text_edit, offset);
    float_t char_w = glyphs_measure(glyphs, iter->glyph_arr[k], 1);
    const glyph_t* g = glyphs_get(glyphs, iter->glyph_arr[k]);
    wchar_t chr =
        (impl->mask && (!preedit && !briefly_show)) ? impl->mask_char : (g != NULL ? g->chr : 0);

    bool_t draw_space = FALSE;
    if (impl->single_line && chr == STB_TEXTEDIT_NEWLINE) {
      draw_space = TRUE;
      char_w = 4;
    }
    if (char_w > 0 && impl->mask && (!preedit && !briefly_show)) {
      char_w = glyphs_measure(mask_glyphs, 0, 1);
    }

    if ((x + char_w) < view_left) {
      x += (g->next_glyph != NULL ? char_w : char_w + CHAR_SPACING);
      continue;
    }

    if (x > view_right) {
      break;
    }

    if (draw_space || chr != STB_TEXTEDIT_NEWLINE) {
      float_t rx = x - layout_info->ox;
      xy_t ry = y - layout_info->oy;

      if (selected || preedit) {
        if (g != NULL) {
          canvas_fill_rect(c, (int32_t)rx, ry,
                           (int32_t)(g->next_glyph != NULL ? char_w : char_w + CHAR_SPACING),
                           background_height);
        }
      }

      x += (g->next_glyph != NULL ? char_w : char_w + CHAR_SPACING);
    }
  }

  return RET_OK;
}

static ret_t text_edit_paint_line(text_edit_t* text_edit, canvas_t* c, line_info_t* iter,
                                  uint32_t y, uint32_t row_start, glyphs_t* glyphs,
                                  glyphs_t* mask_glyphs) {
  float_t x = 0;
  uint32_t k = 0;
  widget_t* widget = text_edit->widget;
  DECL_IMPL(text_edit);
  style_t* style = widget->astyle;
  STB_TexteditState* state = &(impl->state);
  text_layout_info_t* layout_info = &(impl->layout_info);
  uint32_t view_left = layout_info->ox + layout_info->margin_l;
  uint32_t view_right = layout_info->ox + layout_info->margin_l + layout_info->w;

  color_t black = color_init(0, 0, 0, 0xff);
  color_t select_text_color = style_get_color(style, STYLE_ID_SELECTED_TEXT_COLOR, black);
  color_t text_color = style_get_color(style, STYLE_ID_TEXT_COLOR, black);

  uint32_t select_start = tk_min(state->select_start, state->select_end);
  uint32_t select_end = tk_max(state->select_start, state->select_end);

  if (impl->single_line) {
    x = layout_info->margin_l + iter->x;
  } else {
    x = layout_info->margin_l;
  }

  // 背景已在 text_edit_paint_line_background 中绘制。
  for (k = 0; k < iter->glyph_count; k++) {
    uint32_t offset = row_start + glyphs_get_str_index_from_glyph_index(glyphs, iter->glyph_arr[k]);
    bool_t selected = offset >= select_start && offset < select_end;
    bool_t preedit = text_edit_is_preedit_char(text_edit, offset);
    bool_t briefly_show = text_edit_is_briefly_show_char(text_edit, offset);
    float_t char_w = glyphs_measure(glyphs, iter->glyph_arr[k], 1);
    const glyph_t* g = glyphs_get(glyphs, iter->glyph_arr[k]);
    wchar_t chr =
        (impl->mask && (!preedit && !briefly_show)) ? impl->mask_char : (g != NULL ? g->chr : 0);

    bool_t draw_space = FALSE;
    if (impl->single_line && chr == STB_TEXTEDIT_NEWLINE) {
      draw_space = TRUE;
      char_w = 4;
    }
    if (char_w > 0 && impl->mask && (!preedit && !briefly_show)) {
      char_w = glyphs_measure(mask_glyphs, 0, 1);
    }

    if ((x + char_w) < view_left) {
      x += (g->next_glyph != NULL ? char_w : char_w + CHAR_SPACING);
      continue;
    }

    if (x > view_right) {
      break;
    }

    if (draw_space || chr != STB_TEXTEDIT_NEWLINE) {
      float_t rx = x - layout_info->ox;
      xy_t ry = y - layout_info->oy;

      if (selected || preedit) {
        canvas_set_text_color(c, select_text_color);
      } else {
        canvas_set_text_color(c, text_color);
      }

      /*FIXME: 密码编辑时，*字符本身偏高，看起来不像居中。但是无法拿到字模信息，只好手工修正一下。*/
      if (impl->mask && (!preedit && !briefly_show)) {
        int32_t oy = 0;
        if (impl->mask_char == '*') {
          oy = c->font_size / 6;
        }
        canvas_draw_text_by_glyphs(c, mask_glyphs, 0, 1, (int32_t)rx, ry + oy);
      } else if (!draw_space) {
        canvas_draw_text_by_glyphs(c, glyphs, iter->glyph_arr[k], 1, (int32_t)rx, ry);
      }

      x += (g->next_glyph != NULL ? char_w : char_w + CHAR_SPACING);
    }
  }

  return RET_OK;
}

static ret_t text_edit_paint_real_text(text_edit_t* text_edit, canvas_t* c) {
  DECL_IMPL(text_edit);
  glyphs_t* mask_glyphs = NULL;
  uint32_t line_height = impl->line_height;
  text_layout_info_t* layout_info = &(impl->layout_info);
  int32_t view_top = layout_info->oy + layout_info->margin_t;
  int32_t view_bottom = layout_info->oy + layout_info->margin_t + layout_info->h;
  mask_glyphs = text_edit_ensure_mask_glyphs(text_edit);

  if (impl->single_line) {
    row_info_t* row = impl->rows->size > 0 ? text_edit_ensure_row_layout(text_edit, 0) : NULL;
    if (row != NULL && row->line_num > 0) {
      line_info_t* line = (line_info_t*)darray_get(&row->info, 0);
      int32_t y = (layout_info->h - c->font_size) / 2 + layout_info->margin_t;
      if (line != NULL) {
        text_edit_paint_line_background(text_edit, c, line, y, 0, row->glyphs, mask_glyphs);
        text_edit_paint_line(text_edit, c, line, y, 0, row->glyphs, mask_glyphs);
      }
    }
    return RET_OK;
  }

  text_edit_index_ensure(impl);
  if (line_height == 0 || impl->rows->size == 0) {
    return RET_OK;
  }

  {
    uint32_t j = 0;
    int32_t row_idx = text_edit_index_row_at_line(impl, layout_info->oy / (int32_t)line_height);
    row_idx = row_idx < 0 ? 0 : row_idx;

    for (; row_idx < (int32_t)impl->rows->size; row_idx++) {
      row_index_t* ri = &impl->rows->row[row_idx].row_msg;
      row_info_t* row = text_edit_ensure_row_layout(text_edit, (uint32_t)row_idx);
      if (row == NULL || !ri->is_layout) {
        continue;
      }

      for (j = 0; j < row->line_num; j++) {
        line_info_t* line = (line_info_t*)darray_get(&row->info, j);
        int32_t y = (int32_t)((ri->prefix_line + j) * line_height) + layout_info->margin_t;

        if ((y + c->font_size) < view_top) {
          continue;
        }

        if (y > view_bottom) {
          return RET_OK;
        }

        if (line != NULL) {
          text_edit_paint_line_background(text_edit, c, line, y, ri->start_offset, row->glyphs,
                                          mask_glyphs);
          text_edit_paint_line(text_edit, c, line, y, ri->start_offset, row->glyphs, mask_glyphs);
        }
      }

      if ((int32_t)((ri->prefix_line + ri->wrap_lines) * line_height) + layout_info->margin_t >
          view_bottom) {
        break;
      }
    }
  }

  return RET_OK;
}

static ret_t text_edit_paint_text(text_edit_t* text_edit, canvas_t* c) {
  widget_t* widget = text_edit->widget;
  return_value_if_fail(widget != NULL, RET_BAD_PARAMS);

  if (widget->text.size > 0) {
    return text_edit_paint_real_text(text_edit, c);
  } else {
    color_t trans =
        style_get_color(widget->astyle, STYLE_ID_TEXT_COLOR, color_init(0x0, 0x0, 0x0, 0x0));
    color_t tc = style_get_color(widget->astyle, STYLE_ID_TIPS_TEXT_COLOR, trans);
    align_h_t align_h =
        (align_h_t)style_get_int(widget->astyle, STYLE_ID_TEXT_ALIGN_H, ALIGN_H_LEFT);
    align_v_t align_v =
        (align_v_t)style_get_int(widget->astyle, STYLE_ID_TEXT_ALIGN_V, ALIGN_V_MIDDLE);
    canvas_set_text_color(c, tc);
    canvas_set_text_align(c, align_h, align_v);
    return text_edit_paint_tips_text(text_edit, c);
  }
}

static ret_t text_edit_do_paint(text_edit_t* text_edit, canvas_t* c) {
  bool_t is_notify = FALSE;
  uint32_t new_line_height = 0;
  DECL_IMPL(text_edit);
  return_value_if_fail(text_edit != NULL && c != NULL, RET_BAD_PARAMS);

  widget_prepare_text_style(text_edit->widget, c);
  widget_get_text_layout_info(text_edit->widget, &(impl->layout_info));

  new_line_height = c->font_size * FONT_BASELINE;
  is_notify = impl->line_height != new_line_height;
  impl->line_height = new_line_height;

  if (is_notify || impl->rows->size == 0 || text_edit_is_need_layout(text_edit)) {
    text_edit_layout(text_edit);
  }

  if (text_edit_paint_text(text_edit, c) == RET_OK) {
    DECL_IMPL(text_edit);
    STB_TexteditState* state = &(impl->state);

    if (state->select_start == state->select_end && impl->caret_visible) {
      text_edit_paint_caret(text_edit, c);
    }
  }

  return RET_OK;
}

ret_t text_edit_paint(text_edit_t* text_edit, canvas_t* c) {
  rect_t save_r;
  rect_t clip_r;
  rect_t edit_r;
  DECL_IMPL(text_edit);
  text_layout_info_t* layout_info = &(impl->layout_info);
  style_t* style = text_edit->widget->astyle;

  if (impl->is_first_time_layout) {
    impl->font_size = style_get_int(style, STYLE_ID_FONT_SIZE, TK_DEFAULT_FONT_SIZE);
    impl->font_name = system_info_fix_font_name(style_get_str(style, STYLE_ID_FONT_NAME, NULL));
    text_edit_set_text_changed(text_edit);
    text_edit_layout(text_edit);
    impl->is_first_time_layout = FALSE;
  } else if (text_edit_is_need_layout(text_edit)) {
    text_edit_layout(text_edit);
  }

  canvas_get_clip_rect(c, &save_r);

  edit_r = rect_init(c->ox + layout_info->margin_l, c->oy + layout_info->margin_t, layout_info->w,
                     layout_info->h);
  clip_r = rect_intersect(&save_r, &edit_r);

  canvas_save(c);
  canvas_set_clip_rect(c, &clip_r);
  text_edit_do_paint(text_edit, c);
  canvas_restore(c);

  canvas_set_clip_rect(c, &save_r);

  return RET_OK;
}

// 统计文档行之间的换行次数，CRLF 只计一次。
static uint32_t text_edit_count_line_breaks(const wstr_t* text) {
  uint32_t count = 0;
  uint32_t i = 0;
  return_value_if_fail(text != NULL && text->str != NULL, 0);

  for (i = 0; i + 1 < text->size; i++) {
    if (TWINS_WCHAR_IS_LINE_BREAK(text->str[i], text->str[i + 1])) {
      count++;
      i++;
    } else if (WCHAR_IS_LINE_BREAK(text->str[i])) {
      count++;
    }
  }

  return count;
}

// remove 时更新 remove 位置后续的行信息
static int text_edit_remove(STB_TEXTEDIT_STRING* str, int pos, int num) {
  DECL_IMPL(str);
  wstr_t* text = &(str->widget->text);

  if (num > 0) {
    text_edit_invalidate_row_flags_cache_from_offset(impl, pos < 0 ? 0 : (uint32_t)pos);
    wstr_remove(text, pos, num);
    impl->index_dirty = TRUE;
    impl->incremental_edit = TRUE;
    impl->last_row_number = text_edit_count_line_breaks(text);
  }

  return TRUE;
}

static wh_t text_edit_measure_char(STB_TEXTEDIT_STRING* str, canvas_t* c,
                                   STB_TEXTEDIT_CHARTYPE* iter, STB_TEXTEDIT_CHARTYPE* chr) {
  STB_TEXTEDIT_CHARTYPE _chr;
  if (NULL == chr) {
    chr = &_chr;
  }
  *chr = *iter;
  DECL_IMPL(str);
  if (NULL == c) {
    c = GET_CANVAS(str);
  }

  if (impl->single_line) {
    if (*chr == STB_TEXTEDIT_NEWLINE) {
      *chr = ' ';
    } else if (*chr == STB_TEXTEDIT_NEWLINER && iter[1] == STB_TEXTEDIT_NEWLINE) {
      return 0;
    }
  }

  return canvas_measure_text(c, chr, 1) + CHAR_SPACING;
}

// 根据 layout_stb 中记录的行信息获取字模
static glyphs_t* text_edit_get_stb_glyphs(text_edit_impl_t* impl, uint32_t* row_start) {
  uint32_t row = impl->stb_row_num;

  if (row >= impl->rows->size || impl->rows == NULL || row >= impl->rows->capacity) {
    return NULL;
  }

  if (row_start != NULL) {
    *row_start = impl->rows->row[row].row_msg.start_offset;
  }

  return impl->rows->row[row].glyphs;
}

// 根据 layout_stb 中记录的行信息计算字符宽度
static float text_edit_get_char_width(STB_TEXTEDIT_STRING* str, int pos, int offset) {
  DECL_IMPL(str);
  uint32_t row_start = 0;
  glyphs_t* glyphs = text_edit_get_stb_glyphs(impl, &row_start);
  const glyph_t* g = glyphs != NULL ? glyphs_get(glyphs, pos + offset) : NULL;
  float_t mask_w = impl->mask_glyphs != NULL ? glyphs_measure(impl->mask_glyphs, 0, 1) : 0;
  uint32_t abs_str = 0;
  bool_t preedit = FALSE;
  bool_t briefly_show = FALSE;

  if (g == NULL) {
    return 0;
  }

  abs_str = row_start + glyphs_get_str_index_from_glyph_index(glyphs, pos + offset);
  preedit = text_edit_is_preedit_char(str, abs_str);
  briefly_show = text_edit_is_briefly_show_char(str, abs_str);

  if (g->chr == STB_TEXTEDIT_NEWLINE) {
    if (impl->single_line) {
      return 4;
    } else {
      return 0;
    }
  }

  {
    // 直接获取整个字模簇的宽度
    float_t chr_w = (mask_w > 0 && (!preedit && !briefly_show) && impl->mask)
                        ? mask_w
                        : glyphs_measure(glyphs, pos + offset, g->glyph_count);
    if (chr_w > 0) {
      chr_w += CHAR_SPACING;
    }
    return chr_w;
  }
}

static int text_edit_get_glyphs_num(STB_TEXTEDIT_STRING* str, int pos, bool_t is_str) {
  DECL_IMPL(str);
  glyphs_t* glyphs = text_edit_get_stb_glyphs(impl, NULL);
  const glyph_t* g = NULL;

  if (pos < 0 || glyphs == NULL) {
    return 1;
  }
  g = glyphs_get(glyphs, (uint32_t)pos);
  if (g != NULL) {
    if (is_str) {
      return g->str_count;
    }
    return g->glyph_count;
  }
  return 1;
}

static int text_edit_get_glyphs_str_num(STB_TEXTEDIT_STRING* str, int pos) {
  return text_edit_get_glyphs_num(str, pos, TRUE);
}

static int text_edit_get_glyphs_glyph_num(STB_TEXTEDIT_STRING* str, int pos) {
  return text_edit_get_glyphs_num(str, pos, FALSE);
}

static int text_edit_get_bidi_type(STB_TEXTEDIT_STRING* str, int pos) {
  DECL_IMPL(str);
  glyphs_t* glyphs = text_edit_get_stb_glyphs(impl, NULL);
  const glyph_t* g = glyphs != NULL ? glyphs_get(glyphs, pos) : NULL;

  if (g != NULL) {
    return g->bidi_type;
  } else {
    return 0;
  }
}

static STB_TEXTEDIT_CHARTYPE text_edit_get_char(STB_TEXTEDIT_STRING* str, int offset) {
  STB_TEXTEDIT_CHARTYPE chr = str->widget->text.str[offset];
  DECL_IMPL(str);
  if (impl->single_line) {
    if (chr == STB_TEXTEDIT_NEWLINE) {
      return ' ';
    }
  }
  return chr;
}

static int32_t text_edit_str_to_glyph(STB_TEXTEDIT_STRING* str, int n) {
  DECL_IMPL(str);
  int32_t row = 0;
  row_index_t* ri = NULL;
  row_info_t* r = NULL;
  int32_t gi = 0;

  if (n < 0) {
    return -1;
  }

  text_edit_index_ensure(impl);
  row = text_edit_index_row_at_offset(impl, (uint32_t)n);
  if (row < 0) {
    return -1;
  }

  impl->stb_row_num = (uint32_t)row;
  ri = &impl->rows->row[row].row_msg;
  r = text_edit_ensure_row_layout(str, (uint32_t)row);
  if (r == NULL || r->glyphs == NULL) {
    return -1;
  }

  gi = glyphs_get_glyph_index_from_str_index(r->glyphs, (uint32_t)n - ri->start_offset);
  return gi;
}

static int32_t text_edit_glyph_to_str(STB_TEXTEDIT_STRING* str, int g) {
  DECL_IMPL(str);
  uint32_t row_start = 0;
  glyphs_t* glyphs = text_edit_get_stb_glyphs(impl, &row_start);

  if (glyphs == NULL || g < 0) {
    return 0;
  }

  return (int32_t)(row_start + glyphs_get_str_index_from_glyph_index(glyphs, (uint32_t)g));
}

/* 按 max_chars/max_lines 限制计算最多能插入的字符数。 */
static uint32_t text_edit_calc_insert_num(text_edit_impl_t* impl, uint32_t text_size,
                                          uint32_t line_breaks, const wchar_t* newtext,
                                          uint32_t num) {
  uint32_t i = 0;
  uint32_t line_break_num =
      impl->rows->capacity > line_breaks ? impl->rows->capacity - line_breaks : 0;

  for (i = 0; i < num; i++) {
    if ((i + 1) < num && (TWINS_WCHAR_IS_LINE_BREAK(newtext[i], newtext[i + 1]))) {
      line_break_num--;
      i++;
    } else if (WCHAR_IS_LINE_BREAK(newtext[i])) {
      line_break_num--;
    }
    if (line_break_num == 0) {
      num = i;
      break;
    }
  }

  if (impl->max_chars > 0) {
    uint32_t surplus_char = impl->max_chars > text_size ? impl->max_chars - text_size : 0;
    num = tk_min(num, surplus_char);
  }

  return num;
}

/* 直接写入文本，num 需已按 text_edit_calc_insert_num() 裁剪。 */
static int text_edit_insert_impl(STB_TEXTEDIT_STRING* str, int pos, STB_TEXTEDIT_CHARTYPE* newtext,
                                 int num) {
  wstr_t* text = &(str->widget->text);
  DECL_IMPL(str);

  if (num > 0) {
    text_edit_invalidate_row_flags_cache_from_offset(impl, pos < 0 ? 0 : (uint32_t)pos);
    wstr_insert(text, pos, newtext, num);
    impl->index_dirty = TRUE;
    impl->incremental_edit = TRUE;
    impl->last_row_number = text_edit_count_line_breaks(text);
  }

  return num;
}

static int text_edit_insert(STB_TEXTEDIT_STRING* str, int pos, STB_TEXTEDIT_CHARTYPE* newtext,
                            int num) {
  wstr_t* text = &(str->widget->text);
  DECL_IMPL(str);

  num = (int)(text_edit_calc_insert_num(impl, text->size, impl->last_row_number, newtext,
                                        (uint32_t)num));

  return text_edit_insert_impl(str, pos, newtext, num);
}

#define KEYDOWN_BIT 0x80000000
#define STB_TEXTEDIT_STRINGLEN(str) ((str)->widget->text.size)
#define STB_TEXTEDIT_LAYOUTROW text_edit_layout_for_stb
#define STB_TEXTEDIT_GETWIDTH(str, n, i) text_edit_get_char_width(str, n, i)
#define STB_TEXTEDIT_STR_TO_GLYPH(str, n) text_edit_str_to_glyph(str, n)
#define STB_TEXTEDIT_GLYPH_TO_STR(str, n) text_edit_glyph_to_str(str, n)
#define STB_TEXTEDIT_GET_GLYPHS_STR_NUM(str, n) text_edit_get_glyphs_str_num(str, n)
#define STB_TEXTEDIT_GET_GLYPHS_GLYPH_NUM(str, n) text_edit_get_glyphs_glyph_num(str, n)
#define STB_TEXTEDIT_GETBIDITYPE(str, n) text_edit_get_bidi_type(str, n)
#define STB_TEXTEDIT_KEYTOTEXT(key) (((key) & KEYDOWN_BIT) ? 0 : ((uint16_t)key))
#define STB_TEXTEDIT_GETCHAR(str, i) text_edit_get_char(str, i)
#define STB_TEXTEDIT_IS_SPACE(ch) iswspace(ch)
#define STB_TEXTEDIT_DELETECHARS text_edit_remove
#define STB_TEXTEDIT_INSERTCHARS text_edit_insert

#define STB_TEXTEDIT_K_SHIFT 0x40000000
#define STB_TEXTEDIT_K_CONTROL 0x20000000
#define STB_TEXTEDIT_K_LEFT (KEYDOWN_BIT | 1)
#define STB_TEXTEDIT_K_RIGHT (KEYDOWN_BIT | 2)      // VK_RIGHT
#define STB_TEXTEDIT_K_UP (KEYDOWN_BIT | 3)         // VK_UP
#define STB_TEXTEDIT_K_DOWN (KEYDOWN_BIT | 4)       // VK_DOWN
#define STB_TEXTEDIT_K_LINESTART (KEYDOWN_BIT | 5)  // VK_HOME
#define STB_TEXTEDIT_K_LINEEND (KEYDOWN_BIT | 6)    // VK_END
#define STB_TEXTEDIT_K_TEXTSTART (STB_TEXTEDIT_K_LINESTART | STB_TEXTEDIT_K_CONTROL)
#define STB_TEXTEDIT_K_TEXTEND (STB_TEXTEDIT_K_LINEEND | STB_TEXTEDIT_K_CONTROL)
#define STB_TEXTEDIT_K_DELETE (KEYDOWN_BIT | 7)     // VK_DELETE
#define STB_TEXTEDIT_K_BACKSPACE (KEYDOWN_BIT | 8)  // VK_BACKSPACE
#define STB_TEXTEDIT_K_UNDO (KEYDOWN_BIT | STB_TEXTEDIT_K_CONTROL | 'z')
#define STB_TEXTEDIT_K_REDO (KEYDOWN_BIT | STB_TEXTEDIT_K_CONTROL | 'y')
#define STB_TEXTEDIT_K_INSERT (KEYDOWN_BIT | 9)  // VK_INSERT
#define STB_TEXTEDIT_K_WORDLEFT (STB_TEXTEDIT_K_LEFT | STB_TEXTEDIT_K_CONTROL)
#define STB_TEXTEDIT_K_WORDRIGHT (STB_TEXTEDIT_K_RIGHT | STB_TEXTEDIT_K_CONTROL)
#define STB_TEXTEDIT_K_PGUP (KEYDOWN_BIT | 10)    // VK_PGUP -- not implemented
#define STB_TEXTEDIT_K_PGDOWN (KEYDOWN_BIT | 11)  // VK_PGDOWN -- not implemented

#define STB_TEXTEDIT_IMPLEMENTATION 1

#include "stb/stb_textedit.h"

/* 打断当前的撤销分组：光标/选区变化或整段命令之后调用 */
inline static void text_edit_break_undo_group(text_edit_t* text_edit) {
  DECL_IMPL(text_edit);
  return_if_fail(impl != NULL);
  stb_text_end_undo_group(&(impl->state));
}

/* 编辑动作收尾：记下“编辑之后”的光标/选区，重做时用它恢复 */
inline static void text_edit_update_undo_after(text_edit_t* text_edit) {
  DECL_IMPL(text_edit);
  return_if_fail(impl != NULL);
  stb_text_update_undo_after(&(impl->state));
}

text_edit_t* text_edit_create(widget_t* widget, bool_t single_line) {
  text_edit_impl_t* impl = NULL;
  return_value_if_fail(widget != NULL, NULL);

  impl = TKMEM_ZALLOC(text_edit_impl_t);
  return_value_if_fail(impl != NULL, NULL);

  impl->is_first_time_layout = TRUE;
  impl->wrap_word = !single_line;
  impl->text_edit.widget = widget;
  impl->single_line = single_line;

  wstr_init(&(impl->tips), 0);
  stb_textedit_initialize_state(&(impl->state), single_line);
  if (!single_line) {
    text_edit_set_max_rows((text_edit_t*)impl, 100);
  } else {
    text_edit_set_max_rows((text_edit_t*)impl, 1);
  }

  return (text_edit_t*)impl;
}

/* 统计删除 [offset, offset + del_len) 之后的换行次数。 */
static uint32_t text_edit_count_line_breaks_after_remove(const wstr_t* text, uint32_t offset,
                                                         uint32_t del_len) {
  uint32_t i = 0;
  uint32_t size = 0;
  uint32_t count = 0;

  if (text == NULL || text->str == NULL) {
    return 0;
  }
  if (del_len > text->size || offset > text->size - del_len) {
    return 0;
  }

  size = text->size - del_len;

  for (i = 0; i + 1 < size; i++) {
    uint32_t i1 = i < offset ? i : i + del_len;
    uint32_t i2 = (i + 1) < offset ? (i + 1) : (i + 1) + del_len;

    if (TWINS_WCHAR_IS_LINE_BREAK(text->str[i1], text->str[i2])) {
      count++;
      i++;
    } else if (WCHAR_IS_LINE_BREAK(text->str[i1])) {
      count++;
    }
  }

  return count;
}

ret_t text_edit_replace_text(text_edit_t* text_edit, uint32_t offset, uint32_t del_len,
                             const wchar_t* text, uint32_t len) {
  wstr_t str;
  uint32_t size = 0;
  uint32_t insert_len = 0;
  STB_TexteditState* state = NULL;
  DECL_IMPL(text_edit);
  return_value_if_fail(text_edit != NULL && text_edit->widget != NULL, RET_BAD_PARAMS);

  state = &(impl->state);
  size = text_edit->widget->text.size;
  offset = tk_min(offset, size);
  del_len = tk_min(del_len, size - offset);

  wstr_init(&str, 0);
  if (text != NULL && len > 0) {
    wstr_set_with_len(&str, text, len);
  }

  /* 先算实际插入长度，保证与撤销记录一致；没有新文本时无需计算 */
  if (str.size > 0) {
    insert_len = text_edit_calc_insert_num(
        impl, size - del_len,
        text_edit_count_line_breaks_after_remove(&(text_edit->widget->text), offset, del_len),
        str.str, str.size);
  }

  if (del_len == 0 && insert_len == 0) {
    /* 保持“空文本也是有效字符串”，避免调用方拿到 str == NULL */
    if (text_edit->widget->text.str == NULL) {
      wstr_set_with_len(&(text_edit->widget->text), L"", 0);
    }
    goto done;
  }

  /* 先记：由 stb 写入 replace 记录，撤销时恢复旧文本 */
  stb_text_makeundo_replace(text_edit, state, (int)offset, (int)del_len, (int)insert_len);

  /* 再改：插入长度与记录一致 */
  text_edit_remove(text_edit, (int)offset, (int)del_len);
  text_edit_insert_impl(text_edit, (int)offset, str.str, (int)insert_len);

  state->cursor = offset + insert_len;
  state->select_start = state->cursor;
  state->select_end = state->cursor;

  /* 整段替换才需要全量置脏 */
  if (offset == 0 && del_len == size) {
    text_edit_set_text_changed(text_edit);
  }

done:
  wstr_reset(&str);
  return RET_OK;
}

ret_t text_edit_set_caret_visible(text_edit_t* text_edit, bool_t caret_visible) {
  DECL_IMPL(text_edit);
  return_value_if_fail(text_edit, RET_BAD_PARAMS);

  impl->caret_visible = caret_visible;

  return RET_OK;
}

ret_t text_edit_invert_caret_visible(text_edit_t* text_edit) {
  DECL_IMPL(text_edit);
  return_value_if_fail(text_edit, RET_BAD_PARAMS);

  impl->caret_visible = !impl->caret_visible;

  return RET_OK;
}

ret_t text_edit_set_max_rows(text_edit_t* text_edit, uint32_t max_rows) {
  DECL_IMPL(text_edit);
  rows_t* rows = NULL;

  return_value_if_fail(text_edit != NULL && max_rows >= 1, RET_BAD_PARAMS);

  rows = rows_create(max_rows);
  return_value_if_fail(rows != NULL, RET_OOM);

  if (impl->rows != NULL) {
    rows_destroy(impl->rows);
  }

  impl->rows = rows;
  impl->index_dirty = TRUE;
  impl->prefix_dirty = TRUE;

  return RET_OK;
}

ret_t text_edit_set_max_chars(text_edit_t* text_edit, uint32_t max_chars) {
  DECL_IMPL(text_edit);
  return_value_if_fail(text_edit != NULL, RET_BAD_PARAMS);

  impl->max_chars = max_chars;

  return RET_OK;
}

ret_t text_edit_get_offset_at_line(text_edit_t* text_edit, uint32_t line_index, uint32_t* start,
                                   uint32_t* end) {
  DECL_IMPL(text_edit);
  int32_t row = 0;
  uint32_t line_within = 0;
  row_index_t* ri = NULL;
  row_info_t* r = NULL;
  line_info_t* line = NULL;
  return_value_if_fail(text_edit != NULL && start != NULL && end != NULL, RET_BAD_PARAMS);

  text_edit_index_ensure(impl);
  row = text_edit_index_row_at_line(impl, line_index);
  if (row < 0) {
    return RET_NOT_FOUND;
  }

  ri = &impl->rows->row[row].row_msg;
  line_within = line_index - ri->prefix_line;
  r = text_edit_ensure_row_layout(text_edit, (uint32_t)row);
  line = r != NULL ? (line_info_t*)darray_get(&r->info, line_within) : NULL;
  if (line != NULL && line_within < r->line_num) {
    *start = line->offset;
    *end = line->offset + line->length;
    return RET_OK;
  }

  *start = ri->start_offset;
  *end = *start + ri->char_len;
  return RET_OK;
}

ret_t text_edit_get_offset_at_row(text_edit_t* text_edit, uint32_t row_index, uint32_t* start,
                                  uint32_t* end) {
  DECL_IMPL(text_edit);
  row_index_t* ri = NULL;
  return_value_if_fail(text_edit != NULL && start != NULL && end != NULL, RET_BAD_PARAMS);

  text_edit_index_ensure(impl);
  if (row_index < impl->rows->size) {
    ri = &impl->rows->row[row_index].row_msg;
    *start = ri->start_offset;
    *end = *start + ri->char_len;
    return RET_OK;
  }

  return RET_NOT_FOUND;
}

int32_t text_edit_get_line_at(text_edit_t* text_edit, uint32_t offset) {
  DECL_IMPL(text_edit);
  int32_t row = 0;
  row_info_t* r = NULL;
  return_value_if_fail(text_edit != NULL, -1);

  text_edit_index_ensure(impl);
  row = text_edit_index_row_at_offset(impl, offset);
  if (row < 0) {
    return -1;
  }

  r = text_edit_ensure_row_layout(text_edit, (uint32_t)row);
  if (r != NULL) {
    uint32_t j = 0;
    for (j = 0; j < r->line_num; j++) {
      line_info_t* line = (line_info_t*)darray_get(&r->info, j);
      if (line != NULL && offset < line->offset + line->length) {
        return impl->rows->row[row].row_msg.prefix_line + j;
      }
    }
  }

  return impl->rows->row[row].row_msg.prefix_line;
}

int32_t text_edit_get_row_at(text_edit_t* text_edit, uint32_t offset) {
  DECL_IMPL(text_edit);
  return_value_if_fail(text_edit != NULL, -1);

  text_edit_index_ensure(impl);
  return text_edit_index_row_at_offset(impl, offset);
}

int32_t text_edit_get_row_of_line(text_edit_t* text_edit, uint32_t line) {
  DECL_IMPL(text_edit);
  return_value_if_fail(text_edit != NULL, -1);

  text_edit_index_ensure(impl);
  return text_edit_index_row_at_line(impl, line);
}

ret_t text_edit_get_line_of_row(text_edit_t* text_edit, uint32_t row_index, uint32_t* start,
                                uint32_t* end) {
  DECL_IMPL(text_edit);
  return_value_if_fail(text_edit != NULL && start != NULL && end != NULL, RET_BAD_PARAMS);

  text_edit_index_ensure(impl);
  if (row_index < impl->rows->size) {
    row_index_t* ri = &impl->rows->row[row_index].row_msg;
    *start = ri->prefix_line;
    *end = ri->prefix_line + ri->wrap_lines;
    return RET_OK;
  }

  return RET_NOT_FOUND;
}

uint32_t text_edit_get_height(text_edit_t* text_edit, uint32_t offset) {
  DECL_IMPL(text_edit);
  int32_t line = 0;
  return_value_if_fail(text_edit != NULL, 0);

  line = text_edit_get_line_at(text_edit, offset);
  if (line < 0) {
    return 0;
  }

  return impl->line_height * line;
}

const uint32_t* text_edit_get_lines_of_each_row(text_edit_t* text_edit) {
  DECL_IMPL(text_edit);
  uint32_t i = 0;
  return_value_if_fail(text_edit != NULL && impl != NULL && impl->rows != NULL, NULL);

  text_edit_index_ensure(impl);
  if (impl->rows->row_line != NULL && impl->rows->capacity > 0) {
    memset(impl->rows->row_line, 0x00, sizeof(uint32_t) * impl->rows->capacity);
    for (i = 0; i < impl->rows->size && i < impl->rows->capacity; i++) {
      // 根据记录的 prefix_line 返回行号
      impl->rows->row_line[i] = impl->rows->row[i].row_msg.wrap_lines;
    }
  }

  return impl->rows->row_line;
}

ret_t text_edit_set_canvas(text_edit_t* text_edit, canvas_t* canvas) {
  return_value_if_fail(text_edit != NULL && canvas != NULL, RET_BAD_PARAMS);

  text_edit_layout(text_edit);

  return RET_OK;
}

static point_t text_edit_normalize_point(text_edit_t* text_edit, xy_t x, xy_t y) {
  DECL_IMPL(text_edit);
  point_t point = {x, y};
  text_layout_info_t* layout_info = &(impl->layout_info);

  widget_to_local(text_edit->widget, &point);

  point.x = point.x - layout_info->margin_l + layout_info->ox;
  point.y = point.y - layout_info->margin_t + layout_info->oy;

  return point;
}

// 在当前已经用于绘制的显示行内，根据 x 坐标计算文本偏移。
static uint32_t text_edit_get_offset_at_point_in_line(text_edit_t* text_edit, uint32_t row_num,
                                                      line_info_t* line, int32_t x) {
  DECL_IMPL(text_edit);
  uint32_t k = 0;
  uint32_t row_start = 0;
  float_t prev_x = 0;
  row_info_t* row = NULL;
  glyphs_t* glyphs = NULL;

  return_value_if_fail(text_edit != NULL && line != NULL, 0);

  if (x < line->x) {
    return line->offset;
  }

  row_start = impl->rows->row[row_num].row_msg.start_offset;
  row = impl->rows->row + row_num;
  glyphs = row->glyphs;
  if (glyphs == NULL || line->glyph_arr == NULL || line->glyph_count <= 0) {
    return line->offset + line->length;
  }

  impl->stb_row_num = row_num;
  prev_x = line->x;
  for (k = 0; k < (uint32_t)line->glyph_count;) {
    uint32_t glyph_index = line->glyph_arr[k];
    const glyph_t* g = glyphs_get(glyphs, glyph_index);
    float_t width = text_edit_get_char_width(text_edit, glyph_index, 0);

    if (g == NULL) {
      break;
    }

    if (x < prev_x + width) {
      uint32_t offset = row_start + glyphs_get_str_index_from_glyph_index(glyphs, glyph_index);
      bool_t left_half = x < prev_x + width / 2;
      bool_t ltr = g->bidi_type == FONT_BIDI_TYPE_AUTO || g->bidi_type == FONT_BIDI_TYPE_LTR;

      if (left_half) {
        return ltr ? offset : offset + g->str_count;
      } else {
        return ltr ? offset + g->str_count : offset;
      }
    }

    prev_x += width;
    k += g->glyph_count > 0 ? g->glyph_count : 1;
  }

  if (line->length > 0 &&
      WCHAR_IS_LINE_BREAK(text_edit->widget->text.str[line->offset + line->length - 1])) {
    return line->offset + line->length - 1;
  }

  return line->offset + line->length;
}

// 部分布局下按点击前的显示行前缀定位，避免点击过程把上方行从估算值切到精确值。
static uint32_t text_edit_locate_point_with_current_layout(text_edit_t* text_edit, int32_t x,
                                                           int32_t y) {
  DECL_IMPL(text_edit);
  uint32_t line_index = 0;
  uint32_t line_in_row = 0;
  int32_t row_num = 0;
  row_info_t* row = NULL;
  line_info_t* line = NULL;
  wstr_t* text = &(text_edit->widget->text);

  text_edit_index_ensure(impl);

  if (text->size == 0 || impl->rows->size == 0 || impl->line_height == 0) {
    return 0;
  }

  if (y < 0) {
    return 0;
  }

  if (y >= (int32_t)((impl->rows->row[impl->rows->size - 1].row_msg.prefix_line +
                      impl->rows->row[impl->rows->size - 1].row_msg.wrap_lines) *
                     impl->line_height)) {
    return text->size;
  }

  line_index = (uint32_t)(y / (int32_t)impl->line_height);
  row_num = text_edit_index_row_at_line(impl, line_index);
  if (row_num < 0) {
    return text->size;
  }

  // 先按点击前的行位置取出显示行，再确保该行有字模数据。
  line_in_row = line_index - impl->rows->row[row_num].row_msg.prefix_line;
  row = text_edit_ensure_row_layout(text_edit, (uint32_t)row_num);
  if (row == NULL || row->line_num == 0) {
    return text->size;
  }

  line_in_row = tk_min(line_in_row, row->line_num - 1);
  line = (line_info_t*)darray_get(&row->info, line_in_row);
  if (line == NULL) {
    return text->size;
  }

  return text_edit_get_offset_at_point_in_line(text_edit, (uint32_t)row_num, line, x);
}

static bool_t text_edit_is_font_changed(text_edit_t* text_edit) {
  DECL_IMPL(text_edit);
  style_t* style = text_edit->widget->astyle;
  uint16_t font_size = style_get_int(style, STYLE_ID_FONT_SIZE, TK_DEFAULT_FONT_SIZE);
  const char* font_name = system_info_fix_font_name(style_get_str(style, STYLE_ID_FONT_NAME, NULL));

  return !tk_str_eq(font_name, impl->font_name) || font_size != impl->font_size;
}

static bool_t text_edit_update_font_info(text_edit_t* text_edit) {
  DECL_IMPL(text_edit);
  style_t* style = text_edit->widget->astyle;
  uint16_t font_size = style_get_int(style, STYLE_ID_FONT_SIZE, TK_DEFAULT_FONT_SIZE);
  const char* font_name = system_info_fix_font_name(style_get_str(style, STYLE_ID_FONT_NAME, NULL));

  if (text_edit_is_font_changed(text_edit)) {
    impl->font_name = font_name;
    impl->font_size = font_size;
    impl->prefix_dirty = TRUE;
    return TRUE;
  }
  return FALSE;
}

static bool_t text_edit_is_need_layout(text_edit_t* text_edit) {
  DECL_IMPL(text_edit);

  if (text_edit_is_font_changed(text_edit)) {
    return TRUE;
  }

  return impl->index_dirty;
}

// 测量到指定行内字模位置的横向偏移
static float_t text_edit_measure_to_target(glyphs_t* glyphs, line_info_t* line, int32_t target,
                                           uint32_t* out_k) {
  float_t x = 0;
  uint32_t k = 0;

  for (k = 0; k < line->glyph_count;) {
    if (line->glyph_arr[k] == target) {
      break;
    }

    {
      const glyph_t* g = glyphs_get(glyphs, line->glyph_arr[k]);
      if (g == NULL) {
        break;
      }

      if (g->chr != STB_TEXTEDIT_NEWLINE && g->chr != STB_TEXTEDIT_NEWLINER) {
        x += glyphs_measure(glyphs, line->glyph_arr[k], g->glyph_count);
      }
      x += CHAR_SPACING;
      k += g->glyph_count > 0 ? g->glyph_count : 1;
    }
  }

  if (out_k != NULL) {
    *out_k = k;
  }

  return x;
}

static ret_t text_edit_update_caret_pos(text_edit_t* text_edit) {
  int32_t i = 0;
  uint32_t j = 0;
  uint32_t y = 0;
  DECL_IMPL(text_edit);
  row_info_t* row = NULL;
  row_info_t* next_row = NULL;
  line_info_t* line = NULL;
  glyphs_t* glyphs = NULL;
  uint32_t row_start = 0;
  uint32_t line_index = 0;
  canvas_t* c = GET_CANVAS(text_edit);
  return_value_if_fail(c != NULL, RET_BAD_PARAMS);
  widget_prepare_text_style(text_edit->widget, c);
  uint32_t font_size = c->font_size;
  uint32_t line_height = impl->line_height;

  text_edit_index_ensure(impl);
  if (impl->rows->size == 0) {
    goto end;
  }

  i = text_edit_index_row_at_offset(impl, impl->state.cursor);
  if (i < 0) {
    goto end;
  }

  row = text_edit_ensure_row_layout(text_edit, (uint32_t)i);
  if ((uint32_t)(i + 1) < impl->rows->size) {
    next_row = text_edit_ensure_row_layout(text_edit, (uint32_t)(i + 1));
  }
  if (row == NULL) {
    goto end;
  }

  glyphs = row->glyphs;
  row_start = impl->rows->row[i].row_msg.start_offset;
  line_index = impl->rows->row[i].row_msg.prefix_line;
  y = line_index * line_height;

  for (j = 0; j < row->line_num; j++, y += line_height, line_index++) {
    line = (line_info_t*)darray_get(&row->info, j);
    if (line == NULL) {
      continue;
    }

    {
      uint32_t line_begin = line->offset;
      uint32_t line_end = line->offset + line->length;

      if ((line_begin <= impl->state.cursor && impl->state.cursor <= line_end) ||
          (j + 1 == row->line_num && impl->state.cursor == line_end)) {
        float_t x = line->x;
        const glyph_t* g = NULL;
        int32_t cursor_index = 0;
        int32_t target = 0;

        if (glyphs == NULL) {
          text_edit_set_caret_pos(impl, x, y, font_size, line_index, (uint32_t)i);
          break;
        }

        if (impl->state.cursor == line_begin) {
          cursor_index =
              glyphs_get_glyph_index_from_str_index(glyphs, impl->state.cursor - row_start);
          target = cursor_index;
          x += text_edit_measure_to_target(glyphs, line, target, NULL);
          g = glyphs_get(glyphs, cursor_index);
          if (g != NULL && g->bidi_type == FONT_BIDI_TYPE_RTL) {
            x += glyphs_measure(glyphs, cursor_index, g->glyph_count);
          }
        } else {
          cursor_index =
              glyphs_get_glyph_index_from_str_index(glyphs, impl->state.cursor - 1 - row_start);
          g = glyphs_get(glyphs, cursor_index);

          if (g != NULL && (g->chr == STB_TEXTEDIT_NEWLINE || g->chr == STB_TEXTEDIT_NEWLINER)) {
            if (next_row != NULL && next_row->glyphs != NULL) {
              glyphs = next_row->glyphs;
              row_start = impl->rows->row[i + 1].row_msg.start_offset;
              line = (line_info_t*)darray_get(&next_row->info, 0);
            } else {
              line = NULL;
            }

            if (line != NULL) {
              cursor_index =
                  glyphs_get_glyph_index_from_str_index(glyphs, line->offset - row_start);
              target = cursor_index;
              x = text_edit_measure_to_target(glyphs, line, target, NULL);
              g = glyphs_get(glyphs, cursor_index);
              if (g != NULL && g->bidi_type == FONT_BIDI_TYPE_RTL &&
                  g->chr != STB_TEXTEDIT_NEWLINE && g->chr != STB_TEXTEDIT_NEWLINER) {
                x += glyphs_measure(glyphs, cursor_index, g->glyph_count);
              }
            } else {
              x = 0;
            }
            y += line_height;
            line_index++;
          } else {
            target = cursor_index;
            x += text_edit_measure_to_target(glyphs, line, target, NULL);
            if (g != NULL && g->bidi_type != FONT_BIDI_TYPE_RTL) {
              x += glyphs_measure(glyphs, cursor_index, g->glyph_count);
            }
          }
        }

        text_edit_set_caret_pos(impl, (int32_t)x, y, font_size, line_index, (uint32_t)i);
        break;
      }
    }
  }

end:
  text_edit_update_layout_metrics(impl);
  text_edit_fix_oy(impl);
  text_edit_notify(text_edit);

  return RET_OK;
}

// 部分 layout 模式下不使用 stb 内的逻辑，防止点击后会从起始开始 layout
ret_t text_edit_click(text_edit_t* text_edit, xy_t x, xy_t y) {
  point_t point;
  DECL_IMPL(text_edit);
  return_value_if_fail(impl != NULL, RET_BAD_PARAMS);

  widget_prepare_text_style(text_edit->widget, GET_CANVAS(text_edit));
  point = text_edit_normalize_point(text_edit, x, y);
  if (impl->single_line || !impl->partial_layout) {
    stb_textedit_click(text_edit, &(impl->state), point.x, point.y);
  } else {
    uint32_t cursor = text_edit_locate_point_with_current_layout(text_edit, point.x, point.y);
    impl->state.cursor = cursor;
    impl->state.select_start = cursor;
    impl->state.select_end = cursor;
    impl->state.has_preferred_x = 0;
  }

  if (impl->single_line) {
    text_edit_layout(text_edit);
  } else {
    text_edit_update_caret_pos(text_edit);
  }

  input_method_t* im = input_method();
  if (im != NULL && im->is_native && im->keyboard == NULL &&
      !widget_get_prop_bool(text_edit->widget, WIDGET_PROP_READONLY, FALSE)) {
    input_method_request(im, NULL);
    input_method_request(im, text_edit->widget);
  }

  /* 点击改变了光标/选区，撤销分组到此为止 */
  text_edit_break_undo_group(text_edit);
  text_edit_update_input_rect(text_edit);

  return RET_OK;
}

// 部分 layout 的模式下不使用 stb 内部的逻辑，防止从起始行开始 layout
ret_t text_edit_drag(text_edit_t* text_edit, xy_t x, xy_t y) {
  point_t point;
  DECL_IMPL(text_edit);
  return_value_if_fail(impl != NULL, RET_BAD_PARAMS);

  widget_prepare_text_style(text_edit->widget, GET_CANVAS(text_edit));
  point = text_edit_normalize_point(text_edit, x, y);
  if (impl->single_line || !impl->partial_layout) {
    stb_textedit_drag(text_edit, &(impl->state), point.x, point.y);
  } else {
    uint32_t cursor = text_edit_locate_point_with_current_layout(text_edit, point.x, point.y);
    if (impl->state.select_start == impl->state.select_end) {
      impl->state.select_start = impl->state.cursor;
    }
    impl->state.cursor = cursor;
    impl->state.select_end = cursor;
  }

  if (impl->single_line || text_edit_is_need_layout(text_edit)) {
    text_edit_layout(text_edit);
  } else {
    text_edit_update_caret_pos(text_edit);
  }

  /* 拖动改变了光标/选区，撤销分组到此为止 */
  text_edit_break_undo_group(text_edit);

  return RET_OK;
}

static ret_t text_edit_paste_from_clip_board(text_edit_t* text_edit) {
  value_t v;
  wstr_t str;
  DECL_IMPL(text_edit);
  const char* data = clip_board_get_text();
  if (data != NULL) {
    value_set_str(&v, data);
    wstr_init(&str, 0);
    wstr_from_value(&str, &v);
    wstr_normalize_newline(&str, impl->single_line ? L' ' : STB_TEXTEDIT_NEWLINE);
    /* 剪贴板粘贴是独立的用户操作，不与上一次粘贴合并成一条撤销记录 */
    text_edit_paste_impl(text_edit, str.str, str.size, FALSE);
    wstr_reset(&str);
  }

  return RET_OK;
}

static ret_t text_edit_handle_shortcut(text_edit_t* text_edit, key_event_t* evt,
                                       STB_TexteditState* state, wstr_t* text) {
#ifdef MACOS
  if (evt->cmd) {
#else
  if (evt->ctrl) {
#endif
    uint32_t key = evt->key;
    char c = tolower(key);
    DECL_IMPL(text_edit);
    bool_t update_caret_pos = FALSE;
    if (c == 'z' || c == 'Z') {
      stb_textedit_key(text_edit, state, STB_TEXTEDIT_K_UNDO);
      update_caret_pos = TRUE;
    } else if (c == 'y' || c == 'Y') {
      stb_textedit_key(text_edit, state, STB_TEXTEDIT_K_REDO);
      update_caret_pos = TRUE;
    } else if (c == 'c' || c == 'C') {
      text_edit_copy(text_edit);
    } else if (c == 'x' || c == 'X') {
      text_edit_cut(text_edit);
      return RET_OK;
    } else if (c == 'a' || c == 'A') {
      state->select_start = 0;
      state->select_end = text->size;
    } else if (c == 'v' || c == 'V') {
      text_edit_paste_from_clip_board(text_edit);
      return RET_OK;
    } else if (key > 128 || !tk_isprint(key)) {
      return RET_FAIL;
    }

    // 先更新一次光标位置和 oy，再进行 layout 后重新更新一次 oy
    if (!impl->single_line && update_caret_pos) {
      text_edit_update_caret_pos(text_edit);
      if (impl->partial_layout && !impl->lock_scrollbar_value) {
        impl->caret_jump_layout = TRUE;
      }
    }
    text_edit_layout(text_edit);

    return RET_OK;
  }

  return RET_FAIL;
}

ret_t text_edit_key_up(text_edit_t* text_edit, key_event_t* evt) {
  uint32_t key = 0;
  ret_t ret = RET_OK;
  widget_t* widget = NULL;
  input_method_t* im = input_method();
  return_value_if_fail(im != NULL, RET_FAIL);
  return_value_if_fail(text_edit != NULL && text_edit->widget != NULL && evt != NULL, RET_FAIL);

  key = evt->key;
  widget = text_edit->widget;
  if (key == TK_KEY_OPEN_INPUT_METHOD) {
    input_method_request(im, widget);
    ret = RET_STOP;
  } else if (key == TK_KEY_CLOSE_INPUT_METHOD) {
    input_method_request(im, NULL);
    ret = RET_STOP;
  } else if (key == TK_KEY_TOGGLE_INPUT_METHOD) {
    if (im->widget == widget) {
      input_method_request(im, NULL);
    } else {
      input_method_request(im, widget);
    }
    ret = RET_STOP;
  }

  return ret;
}

static ret_t text_edit_briefly_show_char_done_impl(text_edit_t* text_edit) {
  DECL_IMPL(text_edit);
  return_value_if_fail(text_edit != NULL, RET_BAD_PARAMS);

  if (impl->briefly_show_char) {
    impl->briefly_show_char = FALSE;
    text_edit_layout(text_edit);

    widget_invalidate(text_edit->widget, NULL);
  }

  return RET_OK;
}

static ret_t text_edit_briefly_show_char_done_on_timer(const timer_info_t* timer) {
  text_edit_t* text_edit = (text_edit_t*)(timer->ctx);
  DECL_IMPL(text_edit);

  text_edit_briefly_show_char_done_impl(text_edit);

  impl->briefly_show_char_done_timer_id = TK_INVALID_ID;

  return RET_REMOVE;
}

static ret_t text_edit_briefly_show_char(text_edit_t* text_edit) {
  ret_t ret = RET_FAIL;
  DECL_IMPL(text_edit);
  return_value_if_fail(text_edit != NULL, RET_BAD_PARAMS);

  if (impl->briefly_show_char_done_timer_id == TK_INVALID_ID) {
    impl->briefly_show_char_done_timer_id = timer_add(text_edit_briefly_show_char_done_on_timer,
                                                      text_edit, BRIEFLY_SHOW_CHAR_TIMER_DURATION);
  } else {
    timer_reset(impl->briefly_show_char_done_timer_id);
  }

  ret = (impl->briefly_show_char_done_timer_id != TK_INVALID_ID) ? RET_OK : RET_FAIL;

  if (ret == RET_OK) {
    impl->briefly_show_char = TRUE;
  }

  return ret;
}

static ret_t text_edit_briefly_show_char_done(text_edit_t* text_edit) {
  DECL_IMPL(text_edit);
  return_value_if_fail(text_edit != NULL, RET_BAD_PARAMS);

  if (impl->briefly_show_char_done_timer_id != TK_INVALID_ID) {
    timer_remove(impl->briefly_show_char_done_timer_id);
    impl->briefly_show_char_done_timer_id = TK_INVALID_ID;
  }

  return text_edit_briefly_show_char_done_impl(text_edit);
}

inline static ret_t text_edit_key_down_delete_word_prepare(text_edit_t* text_edit, key_event_t* evt,
                                                           bool_t is_prev) {
#ifdef MACOS
  bool_t is_control = evt->cmd;
#else
  bool_t is_control = evt->ctrl;
#endif
  DECL_IMPL(text_edit);
  STB_TexteditState* state = &(impl->state);
  ret_t ret = RET_SKIP;

  if (is_control && state->select_start == state->select_end) {
    uint32_t cursor = text_edit_get_cursor(text_edit);
    text_edit->ignore_layout = TRUE;
    if (is_prev) {
      ret = text_edit_select_word_impl(text_edit, cursor, NULL, (int32_t*)&cursor);
    } else {
      ret = text_edit_select_word_impl(text_edit, cursor, (int32_t*)&cursor, NULL);
    }
    text_edit->ignore_layout = FALSE;
  }

  return ret;
}

static ret_t text_edit_key_down_delete_word(text_edit_t* text_edit, key_event_t* evt,
                                            bool_t is_prev) {
  int32_t from = 0, to = 0;
  DECL_IMPL(text_edit);
  STB_TexteditState* state = &(impl->state);

  if (text_edit_key_down_delete_word_prepare(text_edit, evt, is_prev) != RET_OK) {
    return RET_SKIP;
  }
  if (state->select_start == state->select_end) {
    return RET_SKIP;
  }

  from = tk_min(state->select_start, state->select_end);
  to = tk_max(state->select_start, state->select_end);

  /* 收掉内部选区（光标保持删除前的位置，用它标明删除方向），再按范围删除 */
  state->select_start = state->select_end = state->cursor;
  stb_textedit_delete(text_edit, state, from, to - from);
  state->cursor = from;
  state->select_start = state->select_end = from;
  state->has_preferred_x = 0;

  /* 删词是独立的命令：后面紧跟的退格/Delete 要另起一条记录（对齐 VS Code） */
  text_edit_update_undo_after(text_edit);
  text_edit_break_undo_group(text_edit);

  return RET_OK;
}

ret_t text_edit_key_down(text_edit_t* text_edit, key_event_t* evt) {
  uint32_t key = 0;
  wstr_t* text = NULL;
  DECL_IMPL(text_edit);
  bool_t move_caret_pos = FALSE;
  STB_TexteditState* state = NULL;
  text_layout_info_t* layout_info = NULL;
  return_value_if_fail(impl != NULL, RET_BAD_PARAMS);

  key = evt->key;
  state = &(impl->state);
  text = &(text_edit->widget->text);
  layout_info = &(impl->layout_info);

  switch (key) {
#ifdef WITH_SDL
#ifdef WIN32
    case TK_KEY_CLEAR:  // win32下关闭小键盘，数字5会触发TK_KEY_CLEAR
#endif
#endif
    case TK_KEY_KP_DIVIDE:
    case TK_KEY_KP_MULTIPLY:
    case TK_KEY_KP_MINUS:
    case TK_KEY_KP_PLUS:
    case TK_KEY_KP_PERIOD:
    case TK_KEY_NUMLOCKCLEAR:
    case TK_KEY_KP_0:
    case TK_KEY_KP_1:
    case TK_KEY_KP_2:
    case TK_KEY_KP_3:
    case TK_KEY_KP_4:
    case TK_KEY_KP_5:
    case TK_KEY_KP_6:
    case TK_KEY_KP_7:
    case TK_KEY_KP_8:
    case TK_KEY_KP_9:
      return RET_OK;
#ifndef AWTK_WEB
    case TK_KEY_KP_ENTER:
#endif /*AWTK_WEB*/
    case TK_KEY_RETURN: {
      key = STB_TEXTEDIT_NEWLINE;
      break;
    }
    case TK_KEY_LEFT: {
      move_caret_pos = TRUE;
      key = STB_TEXTEDIT_K_LEFT;
      break;
    }
    case TK_KEY_RIGHT: {
      move_caret_pos = TRUE;
      key = STB_TEXTEDIT_K_RIGHT;
      break;
    }
    case TK_KEY_DOWN: {
      move_caret_pos = TRUE;
      key = STB_TEXTEDIT_K_DOWN;
      break;
    }
    case TK_KEY_UP: {
      move_caret_pos = TRUE;
      key = STB_TEXTEDIT_K_UP;
      break;
    }
    case TK_KEY_HOME: {
      move_caret_pos = TRUE;
      key = STB_TEXTEDIT_K_LINESTART;
      break;
    }
    case TK_KEY_END: {
      move_caret_pos = TRUE;
      key = STB_TEXTEDIT_K_LINEEND;
      break;
    }
    case TK_KEY_DELETE: {
      if (text_edit_key_down_delete_word(text_edit, evt, FALSE) == RET_OK) {
        goto layout;
      } else {
        key = STB_TEXTEDIT_K_DELETE;
      }
      break;
    }
    case TK_KEY_BACKSPACE: {
      if (text_edit_key_down_delete_word(text_edit, evt, TRUE) == RET_OK) {
        goto layout;
      } else {
        key = STB_TEXTEDIT_K_BACKSPACE;
      }
      break;
    }
    case TK_KEY_INSERT: {
      key = STB_TEXTEDIT_K_INSERT;
      break;
    }
    case TK_KEY_PAGEDOWN: {
      move_caret_pos = TRUE;
      if (impl->single_line) {
        key = STB_TEXTEDIT_K_LINEEND;
      } else {
        int32_t lines = layout_info->h / impl->line_height;
        int32_t next_lines = impl->caret_line_index + lines;
        int32_t next_y = next_lines * impl->line_height;
        if (layout_info->virtual_h > next_y) {
          while (lines-- > 0) {
            stb_textedit_key(text_edit, state, STB_TEXTEDIT_K_DOWN);
          }
        } else {
          state->cursor = text->size;
          stb_textedit_key(text_edit, state, STB_TEXTEDIT_K_LINEEND);
        }
        goto layout;
      }
      break;
    }
    case TK_KEY_PAGEUP: {
      move_caret_pos = TRUE;
      if (impl->single_line) {
        key = STB_TEXTEDIT_K_LINESTART;
      } else {
        int32_t lines = layout_info->h / impl->line_height;
        int32_t next_lines = impl->caret_line_index - lines;

        if (next_lines > 0) {
          while (lines-- > 0) {
            stb_textedit_key(text_edit, state, STB_TEXTEDIT_K_UP);
          }
        } else {
          state->cursor = 0;
          stb_textedit_key(text_edit, state, STB_TEXTEDIT_K_LINESTART);
        }
        goto layout;
      }
      break;
    }
    case TK_KEY_F1:
    case TK_KEY_F2:
    case TK_KEY_F3:
    case TK_KEY_F4:
    case TK_KEY_F5:
    case TK_KEY_F6:
    case TK_KEY_F7:
    case TK_KEY_F8:
    case TK_KEY_F9:
    case TK_KEY_F10:
    case TK_KEY_F11:
    case TK_KEY_F12:
#ifndef AWTK_WEB
    case TK_KEY_LSHIFT:
    case TK_KEY_LALT:
    case TK_KEY_LCTRL:
#endif /*AWTK_WEB*/
    case TK_KEY_RSHIFT:
    case TK_KEY_RCTRL:
    case TK_KEY_RALT:
    case TK_KEY_CAPSLOCK:
    case TK_KEY_COMMAND:
    case TK_KEY_MENU:
    case TK_KEY_WHEEL: {
      return RET_OK;
    }
    default: {
      if (key < 128 && tk_isprint(key)) {
        if (input_method_is_native(input_method())) {
          text_edit_handle_shortcut(text_edit, evt, state, text);
          return RET_OK;
        }
      }
      break;
    }
  }

  if (text_edit_handle_shortcut(text_edit, evt, state, text) == RET_OK) {
    return RET_OK;
  }

  if (impl->on_text_will_delete) {
    delete_type_t delete_type;
    if (key == STB_TEXTEDIT_K_DELETE) {
      delete_type = DELETE_BY_KEY_DELETE;
    } else if (key == STB_TEXTEDIT_K_BACKSPACE) {
      delete_type = DELETE_BY_KEY_BACKSPACE;
    } else if (key < 128 && tk_isprint(key)) {
      delete_type = DELETE_BY_INPUT;
    } else {
      goto on_text_will_delete_end;
    }
    if (impl->on_text_will_delete(impl->on_text_will_delete_ctx, delete_type) == RET_STOP) {
      return RET_STOP;
    }
  }
on_text_will_delete_end:

  if (key < 128 && tk_isprint(key)) {
    if (impl->on_char_will_input) {
      if (impl->on_char_will_input(impl->on_char_will_input_ctx, (wchar_t)key) == RET_STOP) {
        return RET_STOP;
      }
    }
    text_edit_briefly_show_char(text_edit);
  } else {
    text_edit_briefly_show_char_done(text_edit);
  }

  if (evt->shift) {
    key |= STB_TEXTEDIT_K_SHIFT;
  }

  stb_textedit_key(text_edit, state, key);
layout:
  if (move_caret_pos) {
    /* 用方向键等移动光标之后，撤销分组到此为止 */
    text_edit_break_undo_group(text_edit);
  }
  /* 记下“编辑之后”的光标/选区，供重做时恢复 */
  text_edit_update_undo_after(text_edit);
  if (!impl->single_line && impl->partial_layout && !impl->lock_scrollbar_value) {
    // 先更新一次光标位置和 oy，再进行 layout 后重新更新一次 oy
    text_edit_update_caret_pos(text_edit);
    impl->caret_jump_layout = TRUE;
    text_edit_layout(text_edit);
  } else {
    if (text_edit_is_need_layout(text_edit) || impl->single_line || !move_caret_pos) {
      text_edit_layout(text_edit);
    }

    if (!impl->single_line) {
      text_edit_update_caret_pos(text_edit);
    }
  }

  text_edit_update_input_rect(text_edit);

  return RET_OK;
}

ret_t text_edit_copy(text_edit_t* text_edit) {
  DECL_IMPL(text_edit);
  wstr_t* text = NULL;
  uint32_t select_end = 0;
  uint32_t select_start = 0;
  STB_TexteditState* state = NULL;
  return_value_if_fail(text_edit != NULL, RET_BAD_PARAMS);

  state = &(impl->state);
  text = &(text_edit->widget->text);
  select_start = tk_min(state->select_start, state->select_end);
  select_end = tk_max(state->select_start, state->select_end);

  if (select_end > select_start) {
    str_t str;
    wstr_t wstr;
    wchar_t* start = text->str + select_start;
    uint32_t size = select_end - select_start;

    wstr_init(&wstr, size + 1);
    wstr_append_with_len(&wstr, start, size);

    str_init(&str, 0);
    str_from_wstr(&str, wstr.str);
    clip_board_set_text(str.str);

    str_reset(&str);
    wstr_reset(&wstr);
  }

  return RET_OK;
}

char* text_edit_get_selected_text(text_edit_t* text_edit) {
  uint32_t size = 0;
  text_edit_state_t state = {0};
  char* ret = NULL;
  return_value_if_fail(text_edit != NULL, NULL);

  text_edit_get_state(text_edit, &state);
  size = state.select_end - state.select_start;

  if (size > 0) {
    ret = tk_utf8_dup_utf16(text_edit->widget->text.str + state.select_start, size);
  }

  return ret;
}

ret_t text_edit_cut(text_edit_t* text_edit) {
  DECL_IMPL(text_edit);
  return_value_if_fail(text_edit != NULL, RET_BAD_PARAMS);

  if (text_edit_copy(text_edit) == RET_OK) {
    stb_textedit_cut(text_edit, &(impl->state));
    if (!impl->single_line) {
      text_edit_update_caret_pos(text_edit);
      if (impl->partial_layout && !impl->lock_scrollbar_value) {
        impl->caret_jump_layout = TRUE;
      }
      text_edit_layout(text_edit);
    }
    /* 剪切是独立的用户操作，后面的删除不能并进这一条 */
    text_edit_update_undo_after(text_edit);
    text_edit_break_undo_group(text_edit);
  }

  return RET_OK;
}

inline static bool_t text_edit_str_is_delete_key(const wchar_t* str, uint32_t size, uint32_t* key,
                                                 delete_type_t* type) {
  uint32_t tmp_key = 0;
  delete_type_t tmp_type = DELETE_BY_INPUT;
  return_value_if_fail(str != NULL, FALSE);

  if (NULL == key) {
    key = &tmp_key;
  }
  if (NULL == type) {
    type = &tmp_type;
  }

  if (size == 1) {
    char text[4] = {0};
    tk_utf8_from_utf16(str, text, sizeof(text));
    if (1 == tk_strlen(text)) {
      switch (*text) {
        case TK_KEY_BACKSPACE: {
          *key = STB_TEXTEDIT_K_BACKSPACE;
          *type = DELETE_BY_KEY_BACKSPACE;
          return TRUE;
        }
        case TK_KEY_DELETE: {
          *key = STB_TEXTEDIT_K_DELETE;
          *type = DELETE_BY_KEY_DELETE;
          return TRUE;
        }
        default: {
        } break;
      }
    }
  }

  return FALSE;
}

/* 用 on_char_will_input 过滤待插入的字符，返回保留的字符数；filtered 由调用方 wstr_reset */
static uint32_t text_edit_paste_filter_chars(text_edit_t* text_edit, const wchar_t* str,
                                             uint32_t size, wstr_t* filtered) {
  uint32_t i = 0;
  DECL_IMPL(text_edit);
  return_value_if_fail(impl != NULL, 0);

  wstr_init(filtered, size + 1);
  for (i = 0; i < size; i++) {
    if (impl->on_char_will_input(impl->on_char_will_input_ctx, str[i]) == RET_STOP) {
      continue;
    }
    wstr_push(filtered, str[i]);
  }

  return filtered->size;
}

/* 按 max_chars/max_lines 算最多能插入多少字符；粘贴会先删掉选区，按删掉之后的长度算 */
static uint32_t text_edit_paste_calc_num(text_edit_t* text_edit, const wchar_t* text,
                                         uint32_t size) {
  int32_t from = 0;
  int32_t to = 0;
  uint32_t text_size = text_edit->widget->text.size;
  DECL_IMPL(text_edit);
  return_value_if_fail(impl != NULL, 0);

  from = tk_min(impl->state.select_start, impl->state.select_end);
  to = tk_max(impl->state.select_start, impl->state.select_end);
  to = tk_min(to, (int32_t)text_size);
  from = tk_max(from, 0);
  if (from < to) {
    text_size -= (uint32_t)(to - from);
  }

  return text_edit_calc_insert_num(impl, text_size, impl->last_row_number, text, size);
}

/* 过滤 → 按上限裁剪 → 整串一次插入（一次粘贴只产生一条撤销记录），返回实际插入的字符数 */
static uint32_t text_edit_paste_filtered(text_edit_t* text_edit, const wchar_t* str, uint32_t size,
                                         stb_text_merge_t kind) {
  uint32_t num = 0;
  unsigned char can_merge = 0;
  wstr_t filtered;
  DECL_IMPL(text_edit);
  return_value_if_fail(impl != NULL, 0);

  can_merge = impl->state.can_merge;
  if (text_edit_paste_filter_chars(text_edit, str, size, &filtered) == 0) {
    wstr_reset(&filtered);
    return 0;
  }

  /* 过滤回调可能移动光标/选区（如带掩码的输入），这里恢复分组标记 */
  impl->state.can_merge = can_merge;

  num = text_edit_paste_calc_num(text_edit, filtered.str, filtered.size);
  if (num > 0) {
    stb_textedit_paste(text_edit, &(impl->state), filtered.str, num, kind);
  }
  wstr_reset(&filtered);

  return num;
}

/* 插入完成后的收尾：preedit 计数、单字符提示、光标位置和 layout */
static void text_edit_paste_update(text_edit_t* text_edit, uint32_t size) {
  DECL_IMPL(text_edit);
  return_if_fail(impl != NULL);

  if (impl->preedit) {
    impl->preedit_chars_nr += size;
  }

  if (size == 1) {
    text_edit_briefly_show_char(text_edit);
  }

  // 先更新一次光标位置和 oy，再进行 layout 后重新更新一次 oy
  if (!impl->single_line) {
    if (!impl->lock_scrollbar_value) {
      text_edit_update_caret_pos(text_edit);
      impl->caret_jump_layout = TRUE;
    }
  }
  text_edit_layout(text_edit);
}

/* 粘贴/提交一段文本：merge_with_prev 为 TRUE 时与相邻输入合并成一条撤销记录 */
static ret_t text_edit_paste_impl(text_edit_t* text_edit, const wchar_t* str, uint32_t size,
                                  bool_t merge_with_prev) {
  stb_text_merge_t kind = merge_with_prev ? STB_TEXT_MERGE_TYPING : STB_TEXT_MERGE_PASTE;
  DECL_IMPL(text_edit);
  return_value_if_fail(impl != NULL && str != NULL, RET_BAD_PARAMS);

  if (size == 0) {
    return RET_SKIP;
  }

  if (!merge_with_prev) {
    /* 让本次粘贴单独成组，避免与上一条粘贴记录合并成一次撤销 */
    impl->state.can_merge = STB_TEXT_MERGE_NONE;
  }

  if (text_edit_str_is_delete_key(str, size, NULL, NULL)) {
    /* input_method 发过来的，text_edit_key_down 已经处理了，所以这里跳过 */
    return RET_SKIP;
  }

  if (impl->on_text_will_delete) {
    if (impl->on_text_will_delete(impl->on_text_will_delete_ctx, DELETE_BY_INPUT) == RET_STOP) {
      return RET_STOP;
    }
  }

  if (impl->on_char_will_input) {
    size = text_edit_paste_filtered(text_edit, str, size, kind);
    if (size == 0) {
      return RET_SKIP;
    }
  } else {
    stb_textedit_paste(text_edit, &(impl->state), str, size, kind);
  }

  text_edit_paste_update(text_edit, size);
  text_edit_update_undo_after(text_edit);

  return RET_OK;
}

ret_t text_edit_paste(text_edit_t* text_edit, const wchar_t* str, uint32_t size) {
  /* 输入法提交/逐字符输入：与相邻的连续输入合并成一条撤销记录 */
  return text_edit_paste_impl(text_edit, str, size, TRUE);
}

ret_t text_edit_set_cursor(text_edit_t* text_edit, uint32_t cursor) {
  wstr_t* text = NULL;
  DECL_IMPL(text_edit);
  return_value_if_fail(text_edit != NULL, RET_BAD_PARAMS);

  text = &(text_edit->widget->text);

  if (cursor > text->size) {
    cursor = text->size;
  }

  if (impl->state.cursor != cursor) {
    impl->state.cursor = cursor;
    /* 光标变了，撤销分组到此为止 */
    text_edit_break_undo_group(text_edit);
    if (impl->single_line) {
      text_edit_layout(text_edit);
    } else {
      // 先更新一次光标位置和 oy，再进行 layout 后重新更新一次 oy
      text_edit_update_caret_pos(text_edit);
      if (impl->partial_layout && !impl->lock_scrollbar_value) {
        impl->caret_jump_layout = TRUE;
        text_edit_layout(text_edit);
      }
      text_edit_update_input_rect(text_edit);
    }
  }

  return RET_OK;
}

uint32_t text_edit_get_cursor(text_edit_t* text_edit) {
  DECL_IMPL(text_edit);
  return_value_if_fail(text_edit != NULL, 0);

  return impl->state.cursor;
}

ret_t text_edit_set_wrap_word(text_edit_t* text_edit, bool_t wrap_word) {
  DECL_IMPL(text_edit);
  return_value_if_fail(text_edit != NULL, RET_BAD_PARAMS);

  if (impl->wrap_word != wrap_word) {
    impl->wrap_word = wrap_word;
    text_edit_invalidate_row_flags_cache(impl, 0, impl->rows != NULL ? impl->rows->capacity : 0);
  }
  text_edit_layout(text_edit);

  return RET_OK;
}

ret_t text_edit_set_mask(text_edit_t* text_edit, bool_t mask) {
  DECL_IMPL(text_edit);
  return_value_if_fail(text_edit != NULL, RET_BAD_PARAMS);

  if (impl->mask != mask) {
    impl->mask = mask;
    text_edit_layout(text_edit);
  }

  return RET_OK;
}

ret_t text_edit_set_tips(text_edit_t* text_edit, const char* tips, bool_t mlines) {
  DECL_IMPL(text_edit);
  return_value_if_fail(text_edit != NULL, RET_BAD_PARAMS);

  impl->tips_is_mlines = mlines;
  if (TK_STR_IS_EMPTY(tips)) {
    wstr_clear(&(impl->tips));
  } else {
    wstr_set_utf8(&(impl->tips), tips);
  }
  text_edit_layout(text_edit);

  return RET_OK;
}

ret_t text_edit_set_mask_char(text_edit_t* text_edit, wchar_t mask_char) {
  DECL_IMPL(text_edit);
  return_value_if_fail(text_edit != NULL, RET_BAD_PARAMS);

  impl->mask_char = mask_char;
  text_edit_layout(text_edit);

  return RET_OK;
}

ret_t text_edit_set_select(text_edit_t* text_edit, uint32_t start, uint32_t end) {
  DECL_IMPL(text_edit);
  return_value_if_fail(text_edit != NULL, RET_BAD_PARAMS);

  if (start > end) {
    tk_swap(start, end, uint32_t);
  }

  impl->state.select_start = start;
  impl->state.select_end = tk_min(end, text_edit->widget->text.size);
  /* 选区变了，撤销分组到此为止 */
  text_edit_break_undo_group(text_edit);

  if (impl->single_line) {
    text_edit_layout(text_edit);
  } else {
    text_edit_update_caret_pos(text_edit);
    text_edit_update_input_rect(text_edit);
  }

  return RET_OK;
}

static ret_t text_edit_select_word_impl(text_edit_t* text_edit, uint32_t cursor, int32_t* start,
                                        int32_t* end) {
  ret_t ret = RET_SKIP;

  if (start != NULL && end != NULL) {
    ret = text_edit_set_select(text_edit, *start, *end);
  } else {
    int32_t left = 0, right = 0;
    uint32_t len = text_edit->widget->text.size;
    wchar_t* text = text_edit->widget->text.str;

    ret = tk_wstr_select_word(text, len, cursor, &left, &right);
    if (RET_OK == ret) {
      if (start != NULL && right <= *start) {
        if (right + 1 <= len) {
          ret = tk_wstr_select_word(text, len, right + 1, &left, &right);
        } else {
          ret = RET_SKIP;
        }
      } else if (end != NULL && *end <= left) {
        if (left >= 1) {
          ret = tk_wstr_select_word(text, len, left - 1, &left, &right);
        } else {
          ret = RET_SKIP;
        }
      }
      if (RET_OK == ret) {
        ret = text_edit_set_select(text_edit, (start != NULL) ? *start : left,
                                   (end != NULL) ? *end : right);
      }
    }
  }

  return ret;
}

ret_t text_edit_select_word(text_edit_t* text_edit, uint32_t cursor) {
  return text_edit_select_word_impl(text_edit, cursor, NULL, NULL);
}

ret_t text_edit_select_all(text_edit_t* text_edit) {
  return_value_if_fail(text_edit != NULL, RET_BAD_PARAMS);

  return text_edit_set_select(text_edit, 0, text_edit->widget->text.size);
}

ret_t text_edit_unselect(text_edit_t* text_edit) {
  DECL_IMPL(text_edit);
  return_value_if_fail(text_edit != NULL, RET_BAD_PARAMS);

  impl->state.select_end = impl->state.select_start;

  if (impl->single_line) {
    text_edit_layout(text_edit);
  } else {
    text_edit_update_caret_pos(text_edit);
    text_edit_update_input_rect(text_edit);
  }

  return RET_OK;
}

ret_t text_edit_get_state(text_edit_t* text_edit, text_edit_state_t* state) {
  DECL_IMPL(text_edit);
  return_value_if_fail(text_edit != NULL && state != NULL, RET_BAD_PARAMS);

  memset(state, 0x00, sizeof(text_edit_state_t));

  state->ox = impl->layout_info.ox;
  state->oy = impl->layout_info.oy;
  state->virtual_w = impl->layout_info.virtual_w;
  state->virtual_h = impl->layout_info.virtual_h;
  state->rows = impl->rows->size;
  state->max_chars = impl->max_chars;
  state->caret = impl->caret;
  state->preedit = impl->preedit;
  state->line_height = impl->line_height;
  state->current_row_index = impl->caret_row_index;
  state->current_line_index = impl->caret_line_index;
  state->cursor = impl->state.cursor;
  state->max_rows = impl->rows->capacity;
  state->last_row_number = impl->last_row_number;
  state->last_line_number = impl->last_line_number;

  state->select_start = tk_min(impl->state.select_start, impl->state.select_end);
  state->select_end = tk_max(impl->state.select_start, impl->state.select_end);

  state->mask = impl->mask;
  state->wrap_word = impl->wrap_word;
  state->mask_char = impl->mask_char;
  state->caret_visible = impl->caret_visible;
  state->single_line = impl->single_line;

  return RET_OK;
}

ret_t text_edit_destroy(text_edit_t* text_edit) {
  DECL_IMPL(text_edit);
  return_value_if_fail(text_edit != NULL, RET_BAD_PARAMS);

  wstr_reset(&(impl->tips));
  rows_destroy(impl->rows);
  if (impl->briefly_show_char_done_timer_id != TK_INVALID_ID) {
    timer_remove(impl->briefly_show_char_done_timer_id);
  }
  if (impl->mask_glyphs != NULL) {
    glyphs_destroy(impl->mask_glyphs);
    impl->mask_glyphs = NULL;
  }

  TKMEM_FREE(text_edit);

  return RET_OK;
}

ret_t text_edit_set_offset(text_edit_t* text_edit, int32_t ox, int32_t oy) {
  DECL_IMPL(text_edit);
  return_value_if_fail(text_edit != NULL, RET_BAD_PARAMS);

  impl->layout_info.ox = ox;
  impl->layout_info.oy = oy;
  text_edit_layout(text_edit);

  return RET_OK;
}

static ret_t text_edit_notify(text_edit_t* text_edit) {
  DECL_IMPL(text_edit);
  if (impl->on_state_changed != NULL) {
    text_edit_state_t state = {0};
    text_edit_get_state(text_edit, &state);
    impl->on_state_changed(impl->on_state_changed_ctx, &state);
  }

  return RET_OK;
}

ret_t text_edit_set_on_state_changed(text_edit_t* text_edit,
                                     text_edit_on_state_changed_t on_state_changed, void* ctx) {
  DECL_IMPL(text_edit);
  return_value_if_fail(text_edit != NULL, RET_BAD_PARAMS);

  impl->on_state_changed = on_state_changed;
  impl->on_state_changed_ctx = ctx;

  return RET_OK;
}

ret_t text_edit_set_on_text_will_delete(text_edit_t* text_edit,
                                        text_edit_on_text_will_delete_t on_text_will_delete,
                                        void* ctx) {
  DECL_IMPL(text_edit);
  return_value_if_fail(text_edit != NULL, RET_BAD_PARAMS);

  impl->on_text_will_delete = on_text_will_delete;
  impl->on_text_will_delete_ctx = ctx;

  return RET_OK;
}

ret_t text_edit_set_on_char_will_input(text_edit_t* text_edit,
                                       text_edit_on_char_will_input_t on_char_will_input,
                                       void* ctx) {
  DECL_IMPL(text_edit);
  return_value_if_fail(text_edit != NULL, RET_BAD_PARAMS);

  impl->on_char_will_input = on_char_will_input;
  impl->on_char_will_input_ctx = ctx;

  return RET_OK;
}

ret_t text_edit_preedit(text_edit_t* text_edit) {
  DECL_IMPL(text_edit);
  return_value_if_fail(text_edit != NULL, RET_BAD_PARAMS);

  impl->preedit = TRUE;
  impl->preedit_chars_nr = 0;

  return RET_OK;
}

ret_t text_edit_preedit_confirm(text_edit_t* text_edit) {
  DECL_IMPL(text_edit);
  return_value_if_fail(text_edit != NULL, RET_BAD_PARAMS);

  impl->preedit = FALSE;
  impl->preedit_chars_nr = 0;

  return RET_OK;
}

ret_t text_edit_preedit_clear(text_edit_t* text_edit) {
  DECL_IMPL(text_edit);
  return_value_if_fail(text_edit != NULL, RET_BAD_PARAMS);

  if (impl->preedit_chars_nr > 0) {
    text_edit_remove(text_edit, impl->state.cursor - impl->preedit_chars_nr,
                     impl->preedit_chars_nr);
    impl->state.cursor = impl->state.cursor - impl->preedit_chars_nr;
    impl->preedit_chars_nr = 0;
  }

  return RET_OK;
}

ret_t text_edit_preedit_abort(text_edit_t* text_edit) {
  DECL_IMPL(text_edit);
  return_value_if_fail(text_edit != NULL, RET_BAD_PARAMS);

  impl->preedit = FALSE;
  text_edit_preedit_clear(text_edit);

  return RET_OK;
}

static ret_t text_edit_insert_wtext_with_len(text_edit_t* text_edit, uint32_t offset,
                                             const wchar_t* wtext, uint32_t len) {
  uint32_t size = 0;
  uint32_t old_size = 0;
  uint32_t inserted = 0;
  DECL_IMPL(text_edit);
  return_value_if_fail(text_edit != NULL && text_edit->widget != NULL && wtext != NULL,
                       RET_BAD_PARAMS);

  size = wcslen(wtext);
  len = tk_min(len, size);
  offset = tk_min(offset, text_edit->widget->text.size);
  if (len == 0) {
    return RET_SKIP;
  }

  old_size = text_edit->widget->text.size;

  text_edit_replace_text(text_edit, offset, 0, wtext, len);

  inserted = text_edit->widget->text.size - old_size;
  if (inserted == 0) {
    return RET_SKIP;
  }

  if (impl->single_line) {
    text_edit_layout(text_edit);
  } else {
    text_edit_update_caret_pos(text_edit);
    if (impl->partial_layout && !impl->lock_scrollbar_value) {
      impl->caret_jump_layout = TRUE;
    }
    text_edit_multi_line_insert_text_layout(text_edit, offset, inserted, wtext, FALSE, 0);
  }

  return RET_OK;
}

static ret_t text_edit_insert_text_with_len(text_edit_t* text_edit, uint32_t offset,
                                            const char* text, uint32_t len) {
  ret_t ret = RET_FAIL;
  wstr_t s = {0};
  return_value_if_fail(text_edit != NULL && text_edit->widget != NULL && text != NULL,
                       RET_BAD_PARAMS);

  wstr_init(&s, 0);
  wstr_set_utf8(&s, text);
  ret = text_edit_insert_wtext_with_len(text_edit, offset, s.str, len);
  wstr_reset(&s);

  return ret;
}

ret_t text_edit_insert_text(text_edit_t* text_edit, uint32_t offset, const char* text) {
  return text_edit_insert_text_with_len(text_edit, offset, text, tk_strlen(text));
}

ret_t text_edit_set_lock_scrollbar_value(text_edit_t* text_edit, bool_t lock) {
  DECL_IMPL(text_edit);
  return_value_if_fail(text_edit != NULL, RET_BAD_PARAMS);

  impl->lock_scrollbar_value = lock;

  return RET_OK;
}

#include "window.h"
#include "window_manager.h"

static ret_t text_edit_on_copy(void* ctx, event_t* e) {
  text_edit_t* text_edit = (text_edit_t*)ctx;
  text_edit_copy(text_edit);

  return RET_OK;
}

static ret_t text_edit_on_cut(void* ctx, event_t* e) {
  text_edit_t* text_edit = (text_edit_t*)ctx;
  text_edit_cut(text_edit);
  text_edit_layout(text_edit);

  return RET_OK;
}

static ret_t text_edit_on_paste(void* ctx, event_t* e) {
  text_edit_t* text_edit = (text_edit_t*)ctx;
  text_edit_paste_from_clip_board(text_edit);

  return RET_OK;
}

static ret_t text_edit_on_select_all(void* ctx, event_t* e) {
  text_edit_t* text_edit = (text_edit_t*)ctx;
  text_edit_select_all(text_edit);

  return RET_OK;
}

ret_t text_edit_show_context_menu(text_edit_t* text_edit, int32_t x, int32_t y) {
  widget_t* win = window_open("edit_menu");
  widget_t* wm = window_manager();

  if (win != NULL) {
    DECL_IMPL(text_edit);
    widget_t* copy = widget_lookup(win, "copy", TRUE);
    widget_t* cut = widget_lookup(win, "cut", TRUE);
    widget_t* paste = widget_lookup(win, "paste", TRUE);
    widget_t* select_all = widget_lookup(win, "select_all", TRUE);

    if ((x + win->w) > wm->w) {
      x = wm->w - win->w;
    }

    if ((y + win->h) > wm->h) {
      y = wm->h - win->h;
    }

    if (copy != NULL) {
      if (impl->state.select_start != impl->state.select_end) {
        widget_on(copy, EVT_CLICK, text_edit_on_copy, text_edit);
      } else {
        widget_set_enable(copy, FALSE);
      }
    }
    bool_t is_readonly = widget_get_prop_bool(text_edit->widget, WIDGET_PROP_READONLY, FALSE);
    if (cut != NULL) {
      if (!is_readonly && impl->state.select_start != impl->state.select_end) {
        widget_on(cut, EVT_CLICK, text_edit_on_cut, text_edit);
      } else {
        widget_set_enable(cut, FALSE);
      }
    }

    if (paste != NULL) {
      if (!is_readonly && clip_board_get_text() != NULL) {
        widget_on(paste, EVT_CLICK, text_edit_on_paste, text_edit);
      } else {
        widget_set_enable(paste, FALSE);
      }
    }

    if (select_all != NULL) {
      if (text_edit->widget->text.size > 0) {
        widget_on(select_all, EVT_CLICK, text_edit_on_select_all, text_edit);
      } else {
        widget_set_enable(select_all, FALSE);
      }
    }

    widget_move(win, x, y);
    widget_set_prop_bool(win, WIDGET_PROP_IS_NOACTIVATE, TRUE);
  }

  return RET_OK;
}
