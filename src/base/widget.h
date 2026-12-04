/**
 * File:   widget.h
 * Author: AWTK Develop Team
 * Brief:  basic class of all widget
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
 * 2018-01-13 Li XianJing <xianjimli@hotmail.com> created
 *
 */

#ifndef TK_WIDGET_H
#define TK_WIDGET_H

#include "tkc/str.h"
#include "tkc/mem.h"
#include "tkc/wstr.h"
#include "tkc/value.h"
#include "tkc/darray.h"
#include "tkc/rect.h"
#include "tkc/object.h"
#include "tkc/emitter.h"

#include "base/types_def.h"
#include "base/keys.h"
#include "base/idle.h"
#include "base/timer.h"
#include "base/events.h"
#include "base/canvas.h"
#include "base/style.h"
#include "base/theme.h"
#include "base/layout_def.h"
#include "base/locale_info.h"
#include "base/image_manager.h"
#include "base/widget_consts.h"
#include "base/self_layouter.h"
#include "base/widget_animator.h"
#include "base/children_layouter.h"
#include "base/native_window.h"

BEGIN_C_DECLS

typedef const widget_vtable_t* (*widget_get_vt_t)(void);

typedef ret_t (*widget_invalidate_t)(widget_t* widget, const rect_t* r);
typedef ret_t (*widget_on_event_t)(widget_t* widget, event_t* e);
typedef ret_t (*widget_on_event_before_children_t)(widget_t* widget, event_t* e);
typedef ret_t (*widget_on_paint_t)(widget_t* widget, canvas_t* c);
typedef ret_t (*widget_on_paint_background_t)(widget_t* widget, canvas_t* c);
typedef ret_t (*widget_on_paint_self_t)(widget_t* widget, canvas_t* c);
typedef ret_t (*widget_on_paint_children_t)(widget_t* widget, canvas_t* c);
typedef ret_t (*widget_on_paint_border_t)(widget_t* widget, canvas_t* c);
typedef ret_t (*widget_on_paint_begin_t)(widget_t* widget, canvas_t* c);
typedef ret_t (*widget_on_paint_end_t)(widget_t* widget, canvas_t* c);
typedef ret_t (*widget_on_wheel_t)(widget_t* widget, wheel_event_t* e);
typedef ret_t (*widget_on_multi_gesture_t)(widget_t* widget, multi_gesture_event_t* e);
typedef ret_t (*widget_on_keydown_t)(widget_t* widget, key_event_t* e);
typedef ret_t (*widget_on_keyup_t)(widget_t* widget, key_event_t* e);
typedef ret_t (*widget_on_re_translate_t)(widget_t* widget);
typedef ret_t (*widget_on_pointer_down_t)(widget_t* widget, pointer_event_t* e);
typedef ret_t (*widget_on_pointer_move_t)(widget_t* widget, pointer_event_t* e);
typedef ret_t (*widget_on_pointer_up_t)(widget_t* widget, pointer_event_t* e);
typedef ret_t (*widget_on_context_menu_t)(widget_t* widget, pointer_event_t* e);
typedef ret_t (*widget_on_add_child_t)(widget_t* widget, widget_t* child);
typedef ret_t (*widget_on_remove_child_t)(widget_t* widget, widget_t* child);
typedef ret_t (*widget_on_attach_parent_t)(widget_t* widget, widget_t* parent);
typedef ret_t (*widget_on_detach_parent_t)(widget_t* widget, widget_t* parent);
typedef ret_t (*widget_on_layout_children_t)(widget_t* widget);
typedef ret_t (*widget_auto_adjust_size_t)(widget_t* widget);
typedef ret_t (*widget_get_prop_t)(widget_t* widget, const char* name, value_t* v);
typedef ret_t (*widget_get_prop_default_value_t)(widget_t* widget, const char* name, value_t* v);
typedef ret_t (*widget_set_prop_t)(widget_t* widget, const char* name, const value_t* v);
typedef ret_t (*widget_on_copy_t)(widget_t* widget, widget_t* other);
typedef bool_t (*widget_is_point_in_t)(widget_t* widget, xy_t x, xy_t y);
typedef widget_t* (*widget_find_target_t)(widget_t* widget, xy_t x, xy_t y);
typedef widget_t* (*widget_create_t)(widget_t* parent, xy_t x, xy_t y, wh_t w, wh_t h);
typedef ret_t (*widget_init_t)(widget_t* widget);
typedef ret_t (*widget_on_destroy_t)(widget_t* widget);
typedef ret_t (*widget_get_offset_t)(widget_t* widget, xy_t* out_x, xy_t* out_y);
typedef ret_t (*widget_get_only_active_children_t)(widget_t* widget, darray_t* all_focusable);

typedef ret_t (*widget_exec_t)(widget_t* widget, const char* args);

#ifdef AW_VISPRO
/**
 * @method widget_can_exec
 * 判断控件是否可执行指定命令（aw-vispro）。
 * @param {widget_t*} widget 控件对象。
 * @param {const char*} name 命令名。
 * @param {const char*} args 命令参数（独立字符串，可为 NULL）。
 * @return {bool_t} 可执行返回 TRUE，否则返回 FALSE。
 */
typedef bool_t (*widget_can_exec_t)(widget_t* widget, const char* name, const char* args);

/**
 * @method widget_exec_ex
 * 执行控件命令并可选写出结果（aw-vispro）。
 * @param {widget_t*} widget 控件对象。
 * @param {const char*} name 命令名。
 * @param {const char*} args 命令参数（独立字符串，可为 NULL）。
 * @param {value_t*} result 成功时可由命令写入；不可为 NULL。
 * @return {ret_t} 返回 RET_OK 表示成功，否则表示失败。
 */
typedef ret_t (*widget_exec_ex_t)(widget_t* widget, const char* name, const char* args,
                                  value_t* result);
#endif /*AW_VISPRO*/

typedef struct _widget_cmd_t {
  const char* name;
  widget_exec_t exec;
} widget_cmd_t;

struct _widget_vtable_t {
  uint32_t size;
  const char* type;
  /*克隆widget时需要复制的属性*/
  const char* const* clone_properties;
  /*持久化widget时需要保存的属性*/
  const char* const* persistent_properties;
  /**
   * 是否可以滚动。
   *>子类无法继承。
   */
  bool_t scrollable;
  /**
   * 是否属于可输入的控件(如：edit/slider等，用户可通过界面输入/改变数据或值)。
   *>子类无法继承。
   */
  bool_t inputable;
  /**
   * 是否是focusable。
   *>子类无法继承。
   *>如编辑器。
   */
  bool_t focusable;
  /**
   * 在查找focusable的控件时，是否跳过子控件。
   *>子类无法继承。
   */
  bool_t disallow_children_focusable;
  /**
   * 收到空格键触发click事件。
   *>子类无法继承。
   */
  bool_t space_key_to_activate;
  /**
   * 收到回车键触发click事件。
   *>子类无法继承。
   */
  bool_t return_key_to_activate;
  /**
   * 是否是窗口。
   *>子类无法继承。
   */
  bool_t is_window;
  /**
   * 是否是窗口管理。
   *>子类无法继承。
   */
  bool_t is_window_manager;
  /**
   * 是否是设计窗口。
   *>子类无法继承。
   */
  bool_t is_designing_window;
  /**
   * 是否是软键盘(点击软键盘不改变编辑器的焦点)。
   *>子类无法继承。
   */
  bool_t is_keyboard;

  /**
   * 是否允许绘制到控件区域外部。
   *>子类无法继承。
   */
  bool_t allow_draw_outside;

  /**
   * dynamic parent class vtable
   * 该属性用于动态继承使用的获取父类虚表。（parent 和 get_parent_vt 只能二选一）
   * 备注：
   * 1，如果需要获取父类的虚表，请使用 widget_get_parent_vtable 函数来获取。
   * 2，动态继承需要通过 widget_vtable_init 函数来动态创建 vt 虚表
   * 3，动态继承是运行时的时候才会使用，所以 awtk 默认的控件都是属于静态继承的，所以静态继承状态下，该 parent 属性为 NULL。
   */
  const struct _widget_vtable_t* parent;
  /**
   * get parent class vtable
   * 该属性用于静态继承的时候的获取父类虚表指针。（parent 和 get_parent_vt 只能二选一）
   * 备注：
   * 1，如果需要获取父类的虚表，请使用 widget_get_parent_vtable 函数来获取。
   * 2，awtk 默认控件都是静态继承的，所以该 get_parent_vt 属性一般有值，但是一旦出现动态继承后，该 get_parent_vt 属性值为 NULL。
   */
  widget_get_vt_t get_parent_vt;
  /**
   * cursor image name
   */
  const char* pointer_cursor;

  widget_create_t create;
  widget_get_prop_t get_prop;
  widget_set_prop_t set_prop;
  widget_invalidate_t invalidate;
  widget_find_target_t find_target;
  widget_is_point_in_t is_point_in;
  /**
   * 该函数指针返回的偏移值，最好和 WIDGET_PROP_X/YOFFSET 的属性一致，如果两者不同的话，容易出现问题。
   * 注意：偏移值一般使用在动画，脏矩形以及点击等事件上面，所以一定要保持一致。详情请看 docs/how_to_use_offset_in_custom_widget.md 
   */
  widget_get_offset_t get_offset;
  widget_auto_adjust_size_t auto_adjust_size;
  widget_get_prop_default_value_t get_prop_default_value;
  /**
   * 只有active的子控件时可见的。如slide view和pages。
   *
   */
  widget_get_only_active_children_t get_only_active_children;

  widget_on_copy_t on_copy;
  widget_on_keyup_t on_keyup;
  widget_on_keydown_t on_keydown;
  widget_on_wheel_t on_wheel;
  widget_on_multi_gesture_t on_multi_gesture;
  widget_on_re_translate_t on_re_translate;
  widget_on_paint_background_t on_paint_background;
  widget_on_paint_self_t on_paint_self;
  widget_on_paint_children_t on_paint_children;
  widget_on_paint_border_t on_paint_border;
  widget_on_paint_begin_t on_paint_begin;
  widget_on_paint_end_t on_paint_end;
  widget_on_pointer_down_t on_pointer_down;
  widget_on_pointer_move_t on_pointer_move;
  widget_on_pointer_up_t on_pointer_up;
  widget_on_context_menu_t on_context_menu;
  widget_on_layout_children_t on_layout_children;
  widget_on_add_child_t on_add_child;
  widget_on_remove_child_t on_remove_child;
  widget_on_attach_parent_t on_attach_parent;
  widget_on_detach_parent_t on_detach_parent;
  widget_on_event_t on_event;
  widget_on_event_before_children_t on_event_before_children;
  widget_on_destroy_t on_destroy;
  widget_init_t init;
};

/**
 * @class widget_t
 * @annotation ["scriptable","widget"]
 * **widget_t** 是所有控件、窗口和窗口管理器的基类。
 * **widget_t**也是一个容器，可放其它**widget_t**到它的内部，形成一个树形结构。
 *
 * ```graphviz
 *   [default_style]
 *
 *   widget_t -> widget_t[arrowhead = "diamond"]
 *   window_t -> widget_t[arrowhead = "empty"]
 *   window_manager_t -> widget_t[arrowhead = "empty"]
 *   button_t -> widget_t[arrowhead = "empty"]
 *   label_t -> widget_t[arrowhead = "empty"]
 *   xxx_widget_t -> widget_t[arrowhead = "empty"]
 * ```
 *
 * 通常**widget_t**通过一个矩形区域向用户呈现一些信息，接受用户的输入，并据此做出适当的反应。
 * 它负责控件的生命周期、通用状态、事件分发和Style的管理。
 * 本类提供的接口(函数和属性)除非特别说明，一般都适用于子类控件。
 *
 * 为了便于解释，这里特别说明一下几个术语：
 *
 * * **父控件与子控件**：父控件与子控件指的两个控件的组合关系(这是在运行时决定的)。
 * 比如：在窗口中放一个按钮，此时，我们称按钮是窗口的子控件，窗口是按钮的父控件。
 *
 * ```graphviz
 *   [default_style]
 *
 *   子控件 -> 父控件[arrowhead = "ediamond"]
 * ```
 *
 * * **子类控件与父类控件**：子类控件与父类控件指的两类控件的继承关系(这是在设计时决定的)。
 * 比如：我们称**button_t**是**widget_t**的子类控件，**widget_t**是**button_t**的父类控件。
 *
 * ```graphviz
 *   [default_style]
 *
 *   子类控件 -> 父类控件[arrowhead = "empty"]
 *
 * ```
 *
 * widget相关的函数都只能在GUI线程中执行，如果需在非GUI线程中想调用widget相关函数，
 * 请用idle\_queue或timer\_queue进行串行化。
 * 请参考[demo thread](https://github.com/zlgopen/awtk/blob/master/demos/demo_thread_app.c)
 *
 * **widget\_t**是抽象类，不要直接创建**widget\_t**的实例。控件支持两种创建方式：
 *
 * * 通过XML创建。如：
 *
 * ```xml
 * <button x="c" y="m" w="80" h="30" text="OK"/>
 * ```
 *
 * * 通过代码创建。如：
 *
 * ```c
 *  widget_t* button = button_create(win, 10, 10, 128, 30);
 *  widget_set_text(button, L"OK");
 *  widget_on(button, EVT_CLICK, on_click, NULL);
 * ```
 *
 */
struct _widget_t {
  /**
   * @property {xy_t} x
   * @annotation ["set_prop","get_prop","readable","persitent","design","scriptable"]
   * x坐标(相对于父控件的x坐标)。
   */
  xy_t x;
  /**
   * @property {xy_t} y
   * @annotation ["set_prop","get_prop","readable","persitent","design","scriptable"]
   * y坐标(相对于父控件的y坐标)。
   */
  xy_t y;
  /**
   * @property {wh_t} w
   * @annotation ["set_prop","get_prop","readable","persitent","design","scriptable"]
   * 宽度。
   */
  wh_t w;
  /**
   * @property {wh_t} h
   * @annotation ["set_prop","get_prop","readable","persitent","design","scriptable"]
   * 高度。
   */
  wh_t h;
  /**
   * @property {char*} name
   * @annotation ["set_prop","get_prop","readable","persitent","design","scriptable"]
   * 控件名字。
   */
  char* name;
  /**
   * @property {char*} pointer_cursor
   * @annotation ["set_prop","get_prop","readable","persitent","design","scriptable"]
   * 鼠标光标图片名称。
   */
  char* pointer_cursor;
  /**
   * @property {char*} tr_text
   * @annotation ["set_prop","get_prop","readable","persitent","design","scriptable"]
   * 保存用于翻译的字符串。
   */
  char* tr_text;
  /**
   * @property {char*} style
   * @annotation ["set_prop","get_prop","readable","persitent","design","scriptable"]
   * style的名称。
   */
  char* style;
  /**
   * @property {char*} animation
   * @annotation ["set_prop","get_prop","readable","persitent","design","scriptable"]
   * 动画参数。请参考[控件动画](https://github.com/zlgopen/awtk/blob/master/docs/widget_animator.md)
   */
  char* animation;
  /**
   * @property {bool_t} enable
   * @annotation ["set_prop","get_prop","readable","persitent","design","scriptable"]
   * 启用/禁用状态。
   */
  bool_t enable;
  /**
   * @property {bool_t} feedback
   * @annotation ["set_prop","get_prop","readable","persitent","design","scriptable"]
   * 是否启用按键音、触屏音和震动等反馈。
   */
  bool_t feedback;
  /**
   * @property {bool_t} visible
   * @annotation ["set_prop","get_prop","readable","persitent","design","scriptable"]
   * 是否可见。
   */
  bool_t visible;
  /**
   * @property {bool_t} sensitive
   * @annotation ["set_prop","get_prop","readable","persitent","design","scriptable"]
   * 是否接受用户事件。
   */
  bool_t sensitive;
  /**
   * @property {bool_t} focusable
   * @annotation ["set_prop","get_prop","readable","persitent","design","scriptable"]
   * 是否支持焦点停留。
   */
  bool_t focusable;

  /**
   * @property {bool_t} with_focus_state
   * @annotation ["set_prop","get_prop","readable","persitent","design","scriptable"]
   * 是否支持焦点状态。
   * > 如果希望style支持焦点状态，但又不希望焦点停留，可用本属性。
   */
  bool_t with_focus_state;

  /**
   * @property {bool_t} auto_adjust_size
   * @annotation ["set_prop","get_prop","readable","persitent","design","scriptable"]
   * 是否根据子控件和文本自动调整控件自身大小。
   * 
   *> 为true时，最好不要使用 layout 的相关东西，否则可能有冲突。
   *> 注意：只是调整控件的本身的宽高，不会修改控件本身的位置，仅部分控件实现该效果。
   */
  bool_t auto_adjust_size;

  /**
   * @property {bool_t} focused
   * @annotation ["readable"]
   * 是否得到焦点。
   */
  bool_t focused;
  /**
   * @property {bool_t} auto_created
   * @annotation ["readable"]
   * 是否由父控件自动创建。
   */
  bool_t auto_created;
  /**
   * @property {bool_t} dirty
   * @annotation ["readable"]
   * 标识控件是否需要重绘。
   */
  bool_t dirty;
  /**
   * @property {bool_t} floating
   * @annotation ["set_prop","get_prop","readable","persitent","design","scriptable"]
   * 标识控件是否启用浮动布局，不受父控件的children_layout的控制。
   */
  bool_t floating;
  /**
   * @property {bool_t} need_update_style
   * @annotation ["readable"]
   * 标识控件是否需要update style。
   */
  bool_t need_update_style;
  /**
   * @property {int32_t} ref_count
   * @annotation ["readable"]
   * 引用计数，计数为0时销毁。
   */
  int32_t ref_count;

  /**
   * @property {bool_t} initializing
   * @annotation ["readable"]
   * 标识控件正在初始化。
   */
  bool_t initializing;
  /**
   * @property {bool_t} loading
   * @annotation ["readable"]
   * 标识控件正在加载。
   */
  bool_t loading;
  /**
   * @property {bool_t} destroying
   * @annotation ["readable"]
   * 标识控件正在被销毁。
   */
  bool_t destroying;
  /**
   * @property {bool_t} sync_state_to_children
   * @annotation ["set_prop","get_prop","readable","persitent","design","scriptable"]
   * 标识是否将当前控件状态同步到子控件中。
   */
  bool_t sync_state_to_children;
  /**
   * @property {bool_t} state_from_parent_sync
   * @annotation ["set_prop","get_prop","readable","persitent","design","scriptable"]
   * 标识是否接收父控件的状态同步。
   */
  bool_t state_from_parent_sync;
  /**
   * @property {char*} state
   * @annotation ["set_prop","get_prop","readable"]
   * 控件的状态(取值参考widget_state_t)。
   */
  char* state;
  /**
   * @property {uint8_t} opacity
   * @annotation ["set_prop","get_prop","readable","persitent","design","scriptable"]
   * 不透明度(0-255)，0完全透明，255完全不透明。
   */
  uint8_t opacity;
  /**
   * @property {uint16_t} dirty_rect_tolerance 
   * @annotation ["readable","design","scriptable"]
   * 脏矩形超出控件本身大小的最大范围(一般不用指定)。
   *
   *> 如果 border 太粗或 offset 太大等原因，导致脏矩形超出控件本身大小太多（大于缺省值）时，才需要指定。
   */
  uint16_t dirty_rect_tolerance;

  /**
   * @property {wstr_t} text
   * @annotation ["readable"]
   * 文本。用途视具体情况而定。
   */
  wstr_t text;
  /**
   * @property {widget_t*} parent
   * @annotation ["readable", "scriptable"]
   * 父控件
   */
  widget_t* parent;
  /**
   * @property {widget_t*} target
   * @annotation ["private"]
   * 接收事件的子控件。
   */
  widget_t* target;
  /**
   * @property {widget_t*} grab_widget
   * @annotation ["private"]
   * grab事件的子控件。
   */
  widget_t* grab_widget;
  /**
   * @property {int32_t} grab_widget_count
   * @annotation ["private"]
   * 有时子控件和控件自己都会grab widget，所需要grab的计数。
   */
  int32_t grab_widget_count;
  /**
   * @property {widget_t*} key_target
   * @annotation ["private"]
   * 接收按键事件的子控件。
   */
  widget_t* key_target;
  /**
   * @property {darray_t*} children
   * @annotation ["readable"]
   * 全部子控件。
   */
  darray_t* children;
  /**
   * @property {emitter_t*} emitter
   * @annotation ["readable"]
   * 事件发射器。
   */
  emitter_t* emitter;
  /**
   * @property {style_t*} astyle
   * @annotation ["readable"]
   * Style对象。
   */
  style_t* astyle;
  /**
   * @property {children_layouter_t*} children_layout
   * @annotation ["readable", "set_prop", "get_prop"]
   * 子控件布局器。请参考[控件布局参数](https://github.com/zlgopen/awtk/blob/master/docs/layout.md)
   */
  children_layouter_t* children_layout;
  /**
   * @property {self_layouter_t*} self_layout
   * @annotation ["readable", "set_prop", "get_prop"]
   * 控件布局器。请参考[控件布局参数](https://github.com/zlgopen/awtk/blob/master/docs/layout.md)
   */
  self_layouter_t* self_layout;
  /**
   * @property {tk_object_t*} custom_props
   * @annotation ["readable"]
   * 自定义属性。
   */
  tk_object_t* custom_props;

  /**
   * @property {const widget_vtable_t*} vt
   * @annotation ["readable"]
   * 虚函数表。
   */
  const widget_vtable_t* vt;

  /* private */
  char* last_state_for_style; /* 上一次的 state_for_style */
  /* 用于将分发的事件转给 object_widget */
  event_func_t dispatch_callback;
  void* dispatch_callback_ctx;
};

/**
 * @event {event_t} EVT_WILL_MOVE
 * 控件移动前触发。
 */

/**
 * @event {event_t} EVT_MOVE
 * 控件移动后触发。
 */

/**
 * @event {event_t} EVT_WILL_RESIZE
 * 控件调整大小前触发。
 */

/**
 * @event {event_t} EVT_RESIZE
 * 控件调整大小后触发。
 */

/**
 * @event {event_t} EVT_WILL_MOVE_RESIZE
 * 控件移动并调整大小前触发。
 */

/**
 * @event {event_t} EVT_MOVE_RESIZE
 * 控件移动并调整大小后触发。
 */

/**
 * @event {event_t} EVT_THEME_CHANGED
 * 主题变化事件。
 */

/**
 * @event {event_t} EVT_FOCUS
 * 控件得到焦点时触发。
 */

/**
 * @event {event_t} EVT_BLUR
 * 控件失去焦点时触发。
 */

/**
 * @event {event_t} EVT_WIDGET_ADD_CHILD
 * 控件加载新的子控件。
 */

/**
 * @event {event_t} EVT_WIDGET_REMOVE_CHILD
 * 控件移除子控件。
 */

/**
 * @event {prop_change_event_t} EVT_PROP_WILL_CHANGE
 * 控件属性改变前触发(通过set_prop设置属性，才会触发)。
 */

/**
 * @event {prop_change_event_t} EVT_PROP_CHANGED
 * 控件属性改变后触发(通过set_prop设置属性，才会触发)。
 */

/**
 * @event {paint_event_t} EVT_PAINT
 * 控件绘制时触发。
 */

/**
 * @event {paint_event_t} EVT_BEFORE_PAINT
 * 控件绘制前触发。
 */

/**
 * @event {paint_event_t} EVT_AFTER_PAINT
 * 控件绘制完成时触发。
 */

/**
 * @event {paint_event_t} EVT_PAINT_DONE
 * 控件绘制完成时(canvas状态已经恢复)触发。
 */

/**
 * @event {wheel_event_t} EVT_WHEEL_BEFORE_CHILDREN
 * 鼠标滚轮事件，在子控件处理之前触发。
 */

/**
 * @event {wheel_event_t} EVT_WHEEL
 * 鼠标滚轮事件。
 */

/**
 * @event {pointer_event_t} EVT_POINTER_LEAVE
 * 鼠标指针离开控件时触发。
 */

/**
 * @event {pointer_event_t} EVT_POINTER_ENTER
 * 鼠标指针进入控件时触发。
 */

/**
 * @event {key_event_t} EVT_KEY_DOWN_BEFORE_CHILDREN
 * 键按下事件，在子控件处理之前触发。
 */

/**
 * @event {key_event_t} EVT_KEY_DOWN
 * 键按下事件。
 */

/**
 * @event {key_event_t} EVT_KEY_LONG_PRESS
 * 键长按事件。
 */

/**
 * @event {key_event_t} EVT_KEY_UP_BEFORE_CHILDREN
 * 键释放事件，在子控件处理之前触发。
 */

/**
 * @event {key_event_t} EVT_KEY_UP
 * 键释放事件。
 */

/**
 * @event {pointer_event_t} EVT_POINTER_DOWN_BEFORE_CHILDREN
 * 指针设备按下事件，在子控件处理之前触发。
 */

/**
 * @event {pointer_event_t} EVT_POINTER_DOWN
 * 指针设备按下事件。
 */

/**
 * @event {pointer_event_t} EVT_POINTER_DOWN_ABORT
 * 取消指针设备按下事件。
 */

/**
 * @event {pointer_event_t} EVT_POINTER_MOVE
 * 指针设备移动事件。
 */

/**
 * @event {pointer_event_t} EVT_POINTER_MOVE_BEFORE_CHILDREN
 * 指针设备移动事件，在子控件处理之前触发。
 */

/**
 * @event {pointer_event_t} EVT_POINTER_UP
 * 指针设备释放事件。
 */

/**
 * @event {pointer_event_t} EVT_POINTER_UP_BEFORE_CHILDREN
 * 指针设备释放事件，在子控件处理之前触发。
 */

/**
 * @event {pointer_event_t} EVT_CONTEXT_MENU
 * 右键/长按弹出上下文菜单的事件名。
 */

/**
 * @event {pointer_event_t} EVT_DOUBLE_CLICK
 * 双击事件名。
 */

/**
 * @event {event_t} EVT_ANIM_START
 * 控件动画开始事件。
 */

/**
 * @event {event_t} EVT_ANIM_ONCE
 * 控件动画yoyo/repeat时，完成一次的事件。
 */

/**
 * @event {event_t} EVT_ANIM_END
 * 控件动画完成事件。
 */

/**
 * @event {event_t} EVT_WIDGET_WILL_UPDATE_STYLE
 * 控件根据自己当前状态即将更新style。
 */

/**
 * @event {event_t} EVT_WIDGET_UPDATE_STYLE
 * 控件根据自己当前状态更新style。
 */

/**
 * @event {event_t} EVT_DESTROY
 * 控件销毁时触发。
 */

/**
 * @method widget_count_children
 * 获取子控件的个数。
 * @annotation ["scriptable"]
 * @param {const widget_t*} widget 控件对象。
 *
 * @return {int32_t} 子控件的个数。
 */
int32_t widget_count_children(const widget_t* widget);

/**
 * @method widget_get_child
 * 获取指定索引的子控件。
 * @annotation ["scriptable"]
 * @param {widget_t*} widget 控件对象。
 * @param {int32_t}  index 索引。
 *
 * @return {widget_t*} 子控件。
 */
widget_t* widget_get_child(widget_t* widget, int32_t index);

/**
 * @method widget_find_parent_by_name
 * 通过名称查找父控件。
 * @annotation ["scriptable"]
 * @param {widget_t*} widget 控件对象。
 * @param {const char*} name 名称。
 *
 * @return {widget_t*} 父控件。
 */
widget_t* widget_find_parent_by_name(widget_t* widget, const char* name);

/**
 * @method widget_find_parent_by_type
 * 通过类型查找父控件。
 * @annotation ["scriptable"]
 * @param {widget_t*} widget 控件对象。
 * @param {const char*} type 类型。
 *
 * @return {widget_t*} 父控件。
 */
widget_t* widget_find_parent_by_type(widget_t* widget, const char* type);

/**
 * @method widget_get_focused_widget
 * 获取当前窗口中的焦点控件。
 * @annotation ["scriptable"]
 * @param {widget_t*} widget 控件对象。
 *
 * @return {widget_t*} 焦点控件。
 */
widget_t* widget_get_focused_widget(widget_t* widget);

/**
 * @method widget_get_native_window
 * 获取原生窗口对象。
 * @annotation ["scriptable"]
 * @param {widget_t*} widget 控件对象。
 *
 * @return {native_window_t*} 原生窗口对象。
 */
native_window_t* widget_get_native_window(widget_t* widget);

/**
 * @method widget_index_of
 * 获取控件在父控件中的索引编号。
 * @annotation ["scriptable"]
 * @param {const widget_t*} widget 控件对象。
 *
 * @return {int32_t} 在父控件中的索引编号。
 */
int32_t widget_index_of(const widget_t* widget);

/**
 * @method widget_close_window
 * 关闭控件所在的窗口。
 * @annotation ["deconstructor", "scriptable"]
 * @param {widget_t*} widget widget对象。
 *
 * @return {ret_t} 返回RET_OK表示成功，否则表示失败。
 */
ret_t widget_close_window(widget_t* widget);

/**
 * @method widget_close_window_force
 * 关闭控件所在的窗口。
 * @annotation ["deconstructor", "scriptable"]
 * @param {widget_t*} widget widget对象。
 *
 * @return {ret_t} 返回RET_OK表示成功，否则表示失败。
 */
ret_t widget_close_window_force(widget_t* widget);

/**
 * @method widget_back
 * 请求返回到前一个窗口。
 * @annotation ["scriptable"]
 * @param {widget_t*} widget widget对象。
 *
 * @return {ret_t} 返回RET_OK表示成功，否则表示失败。
 */
ret_t widget_back(widget_t* widget);

/**
 * @method widget_back_to_home
 * 请求返回到home窗口。
 * @annotation ["scriptable"]
 * @param {widget_t*} widget widget对象。
 *
 * @return {ret_t} 返回RET_OK表示成功，否则表示失败。
 */
ret_t widget_back_to_home(widget_t* widget);

/**
 * @method widget_move
 * 移动控件。
 * @annotation ["scriptable"]
 * @param {widget_t*} widget 控件对象。
 * @param {xy_t}   x x坐标
 * @param {xy_t}   y y坐标
 *
 * @return {ret_t} 返回RET_OK表示成功，否则表示失败。
 */
ret_t widget_move(widget_t* widget, xy_t x, xy_t y);

/**
 * @method widget_move_to_center
 * 移动控件到父控件中间。
 * @annotation ["scriptable"]
 * @param {widget_t*} widget 控件对象。
 *
 * @return {ret_t} 返回RET_OK表示成功，否则表示失败。
 */
ret_t widget_move_to_center(widget_t* widget);

/**
 * @method widget_resize
 * 调整控件的大小。
 * @annotation ["scriptable"]
 * @param {widget_t*} widget 控件对象。
 * @param {wh_t}   w 宽度
 * @param {wh_t}   h 高度
 *
 * @return {ret_t} 返回RET_OK表示成功，否则表示失败。
 */
ret_t widget_resize(widget_t* widget, wh_t w, wh_t h);

/**
 * @method widget_move_resize
 * 移动控件并调整控件的大小。
 * @annotation ["scriptable"]
 * @param {widget_t*} widget 控件对象。
 * @param {xy_t}   x x坐标
 * @param {xy_t}   y y坐标
 * @param {wh_t}   w 宽度
 * @param {wh_t}   h 高度
 *
 * @return {ret_t} 返回RET_OK表示成功，否则表示失败。
 */
ret_t widget_move_resize(widget_t* widget, xy_t x, xy_t y, wh_t w, wh_t h);

/**
 * @method widget_move_resize_ex
 * 移动控件并调整控件的大小。
 * @annotation ["scriptable"]
 * @param {widget_t*} widget 控件对象。
 * @param {xy_t}   x x坐标
 * @param {xy_t}   y y坐标
 * @param {wh_t}   w 宽度
 * @param {wh_t}   h 高度
 * @param {bool_t} update_layout 是否更新布局
 *
 * @return {ret_t} 返回RET_OK表示成功，否则表示失败。
 */
ret_t widget_move_resize_ex(widget_t* widget, xy_t x, xy_t y, wh_t w, wh_t h, bool_t update_layout);

/**
 * @method widget_get_value
 * 获取控件的值。只是对widget\_get\_prop的包装，值的意义由子类控件决定。
 * @annotation ["scriptable"]
 * @param {widget_t*} widget 控件对象。
 *
 * @return {float_t} 返回值。
 */
float_t widget_get_value(widget_t* widget);

/**
 * @method widget_set_value
 * 设置控件的值。
 * 只是对widget\_set\_prop的包装，值的意义由子类控件决定。
 * @annotation ["scriptable"]
 * @param {widget_t*} widget 控件对象。
 * @param {float_t}  value 值。
 *
 * @return {ret_t} 返回RET_OK表示成功，否则表示失败。
 */
ret_t widget_set_value(widget_t* widget, float_t value);

/**
 * @method widget_add_value
 * 增加控件的值。
 * 只是对widget\_set\_prop的包装，值的意义由子类控件决定。
 * @annotation ["scriptable"]
 * @param {widget_t*} widget 控件对象。
 * @param {float_t}  delta 增量。
 *
 * @return {ret_t} 返回RET_OK表示成功，否则表示失败。
 */
ret_t widget_add_value(widget_t* widget, float_t delta);

/**
 * @method widget_get_value_int
 * 获取控件的值。只是对widget\_get\_prop的包装，值的意义由子类控件决定。
 * @annotation ["scriptable"]
 * @param {widget_t*} widget 控件对象。
 *
 * @return {int32_t} 返回值。
 */
int32_t widget_get_value_int(widget_t* widget);

/**
 * @method widget_set_value_int
 * 设置控件的值。
 * 只是对widget\_set\_prop的包装，值的意义由子类控件决定。
 * @annotation ["scriptable"]
 * @param {widget_t*} widget 控件对象。
 * @param {int32_t}  value 值。
 *
 * @return {ret_t} 返回RET_OK表示成功，否则表示失败。
 */
ret_t widget_set_value_int(widget_t* widget, int32_t value);

/**
 * @method widget_add_value_int
 * 增加控件的值。
 * 只是对widget\_set\_prop的包装，值的意义由子类控件决定。
 * @annotation ["scriptable"]
 * @param {widget_t*} widget 控件对象。
 * @param {int32_t}  delta 增量。
 *
 * @return {ret_t} 返回RET_OK表示成功，否则表示失败。
 */
ret_t widget_add_value_int(widget_t* widget, int32_t delta);

/**
 * @method widget_animate_value_to
 * 设置控件的值(以动画形式变化到指定的值)。
 * 只是对widget\_set\_prop的包装，值的意义由子类控件决定。
 * @annotation ["scriptable"]
 * @param {widget_t*} widget 控件对象。
 * @param {float_t}  value 值。
 * @param {uint32_t}  duration 动画持续时间(毫秒)。
 *
 * @return {ret_t} 返回RET_OK表示成功，否则表示失败。
 */
ret_t widget_animate_value_to(widget_t* widget, float_t value, uint32_t duration);

/**
 * @method widget_animate_prop_float_to
 * 设置控件的属性(以动画形式变化到指定的值)。
 * @annotation ["scriptable"]
 * @param {widget_t*} widget 控件对象。
 * @param {const char*} name 属性名称。
 * @param {float_t} value 值。
 * @param {uint32_t} duration 动画持续时间(毫秒)。
 * @return {ret_t} 返回RET_OK表示成功，否则表示失败。
 */
ret_t widget_animate_prop_float_to(widget_t* widget, const char* name, float_t value,
                                   uint32_t duration);

/**
 * @method widget_animate_position_to
 * 设置控件的位置(以动画形式变化到指定的位置)。
 * @annotation ["scriptable"]
 * @param {widget_t*} widget 控件对象。
 * @param {xy_t} x x坐标。
 * @param {xy_t} y y坐标。
 * @param {uint32_t} duration 动画持续时间(毫秒)。
 * @return {ret_t} 返回RET_OK表示成功，否则表示失败。
 */
ret_t widget_animate_position_to(widget_t* widget, xy_t x, xy_t y, uint32_t duration);

/**
 * @method widget_animate_size_to
 * 设置控件的大小(以动画形式变化到指定的大小)。
 * @annotation ["scriptable"]
 * @param {widget_t*} widget 控件对象。
 * @param {wh_t} w 宽度。
 * @param {wh_t} h 高度。
 * @param {uint32_t} duration 动画持续时间(毫秒)。
 *
 * @return {ret_t} 返回RET_OK表示成功，否则表示失败。
 */
ret_t widget_animate_size_to(widget_t* widget, wh_t w, wh_t h, uint32_t duration);

/**
 * @method widget_set_text
 * 设置控件的文本。（如果字符串相同，则不会重复设置以及触发事件）
 * @param {widget_t*} widget 控件对象。
 * @param {const wchar_t*}  text 文本。
 *
 * @return {ret_t} 返回RET_OK表示成功，否则表示失败。
 */
ret_t widget_set_text(widget_t* widget, const wchar_t* text);

/**
 * @method widget_set_text_ex
 * 设置控件的文本。
 * @param {widget_t*} widget 控件对象。
 * @param {const wchar_t*}  text 文本。
 * @param {bool_t}  check_diff 是否检查设置的文本是否和控件中的文本一样。
 *
 * @return {ret_t} 返回RET_OK表示成功，否则表示失败。
 */
ret_t widget_set_text_ex(widget_t* widget, const wchar_t* text, bool_t check_diff);

/**
 * @method widget_get_window_theme
 * 获取控件的窗体样式。
 * @param {widget_t*} widget 控件对象。
 * @param {theme_t**}  win_theme 返回窗体样式。
 * @param {theme_t**}  default_theme 返回全局默认窗体样式。
 *
 * @return {ret_t} 返回RET_OK表示成功，否则表示失败。
 */
ret_t widget_get_window_theme(widget_t* widget, theme_t** win_theme, theme_t** default_theme);

/**
 * @method widget_is_style_exist
 * 查询指定的style是否存在。
 * @annotation ["scriptable"]
 * @param {widget_t*} widget 控件对象。
 * @param {const char*}  style_name style的名称（如果为 NULL，则默认为 default）。
 * @param {const char*}  state_name state的名称（如果为 NULL，则默认为 normal）。
 *
 * @return {bool_t} 存在返回 TRUE，不存在返回 FALSE。
 */
bool_t widget_is_style_exist(widget_t* widget, const char* style_name, const char* state_name);

/**
 * @method widget_is_support_highlighter
 * 判断widget是否支持高亮。
 * @annotation ["scriptable"]
 * @param {widget_t*} widget 控件对象。
 *
 * @return {bool_t} 支持返回 TRUE，不支持返回 FALSE。
 */
bool_t widget_is_support_highlighter(widget_t* widget);

/**
 * @method widget_has_highlighter
 * 判断widget拥有高亮属性。
 * @annotation ["scriptable"]
 * @param {widget_t*} widget 控件对象。
 *
 * @return {bool_t} 拥有返回 TRUE，没有返回 FALSE。
 */
bool_t widget_has_highlighter(widget_t* widget);

/**
 * @method widget_use_style
 * 启用指定的style。
 * @annotation ["scriptable"]
 * @param {widget_t*} widget 控件对象。
 * @param {const char*}  style style的名称。
 *
 * @return {ret_t} 返回RET_OK表示成功，否则表示失败。
 */
ret_t widget_use_style(widget_t* widget, const char* style);

/**
 * @method widget_set_text_utf8
 * 设置控件的文本。（如果字符串相同，则不会重复设置以及触发事件）
 * @annotation ["scriptable"]
 * @alias set_text
 * @param {widget_t*} widget 控件对象。
 * @param {const char*}  text 文本。
 *
 * @return {ret_t} 返回RET_OK表示成功，否则表示失败。
 */
ret_t widget_set_text_utf8(widget_t* widget, const char* text);

/**
 * @method widget_set_text_utf8_ex
 * 设置控件的文本。
 * @annotation ["scriptable"]
 * @alias set_text_ex
 * @param {widget_t*} widget 控件对象。
 * @param {const char*}  text 文本。
 * @param {bool_t}  check_diff 是否检查设置的文本是否和控件中的文本一样。
 *
 * @return {ret_t} 返回RET_OK表示成功，否则表示失败。
 */
ret_t widget_set_text_utf8_ex(widget_t* widget, const char* text, bool_t check_diff);

/**
 * @method widget_get_text_utf8
 * 获取控件的文本。
 * 只是对widget\_get\_prop的包装，文本的意义由子类控件决定。
 * @param {widget_t*} widget 控件对象。
 * @param {char*}  text 用于返回文本。
 * @param {uint32_t} size text内存长度。
 *
 * @return {ret_t} 返回RET_OK表示成功，否则表示失败。
 */
ret_t widget_get_text_utf8(widget_t* widget, char* text, uint32_t size);

/**
 * @method widget_set_child_text_utf8
 * 设置子控件的文本。
 * 只是对widget\_set\_prop的包装，文本的意义由子类控件决定。
 * @annotation ["scriptable"]
 * @alias set_child_text
 * @param {widget_t*} widget 控件对象。
 * @param {const char*}  name 子控件的名称。
 * @param {const char*}  text 文本。
 *
 * @return {ret_t} 返回RET_OK表示成功，否则表示失败。
 */
ret_t widget_set_child_text_utf8(widget_t* widget, const char* name, const char* text);

/**
 * @method widget_get_child_text_utf8
 * 获取子控件的文本。
 * 只是对widget\_get\_prop的包装，文本的意义由子类控件决定。
 * @param {widget_t*} widget 控件对象。
 * @param {const char*}  name 子控件的名称。
 * @param {char*}  text 用于返回文本。
 * @param {uint32_t} size text内存长度。
 *
 * @return {ret_t} 返回RET_OK表示成功，否则表示失败。
 */
ret_t widget_get_child_text_utf8(widget_t* widget, const char* name, char* text, uint32_t size);

/**
 * @method widget_set_child_text_with_double
 * 用一个浮点数去设置子控件的文本。
 * 只是对widget\_set\_prop的包装，文本的意义由子类控件决定。
 * @annotation ["scriptable"]
 * @param {widget_t*} widget 控件对象。
 * @param {const char*}  name 子控件的名称。
 * @param {const char*}  format 格式字符串(如："%2.2lf")。
 * @param {double} value 浮点数值。
 * 
 * @return {ret_t} 返回RET_OK表示成功，否则表示失败。
 */
ret_t widget_set_child_text_with_double(widget_t* widget, const char* name, const char* format,
                                        double value);

/**
 * @method widget_set_child_text_with_int
 * 用一个整数去设置子控件的文本。
 * 只是对widget\_set\_prop的包装，文本的意义由子类控件决定。
 * @annotation ["scriptable"]
 * @param {widget_t*} widget 控件对象。
 * @param {const char*}  name 子控件的名称。
 * @param {const char*}  format 格式字符串(如："%d")。
 * @param {int} value 值。
 * 
 * @return {ret_t} 返回RET_OK表示成功，否则表示失败。
 */
ret_t widget_set_child_text_with_int(widget_t* widget, const char* name, const char* format,
                                     int value);
/**
 * @method widget_set_tr_text
 * 获取翻译之后的文本，然后调用widget_set_text。
 * @annotation ["scriptable"]
 * @param {widget_t*} widget 控件对象。
 * @param {const char*}  text 文本。
 *
 * @return {ret_t} 返回RET_OK表示成功，否则表示失败。
 */
ret_t widget_set_tr_text(widget_t* widget, const char* text);

/**
 * @method widget_get_enable
 * 获取控件enable属性值。
 * @annotation ["scriptable"]
 * @param {widget_t*} widget 控件对象。
 *
 * @return {bool_t} 返回enable。
 */
bool_t widget_get_enable(widget_t* widget);

/**
 * @method widget_get_floating
 * 获取控件floating属性值。
 * @annotation ["scriptable"]
 * @param {widget_t*} widget 控件对象。
 *
 * @return {bool_t} 返回floating。
 */
bool_t widget_get_floating(widget_t* widget);

/**
 * @method widget_get_auto_adjust_size
 * 获取控件auto_adjust_size属性值。
 * @annotation ["scriptable"]
 * @param {widget_t*} widget 控件对象。
 *
 * @return {bool_t} 返回auto_adjust_size。
 */
bool_t widget_get_auto_adjust_size(widget_t* widget);

/**
 * @method widget_get_with_focus_state
 * 获取控件with_focus_state属性值。
 * @annotation ["scriptable"]
 * @param {widget_t*} widget 控件对象。
 *
 * @return {bool_t} 返回with_focus_state。
 */
bool_t widget_get_with_focus_state(widget_t* widget);

/**
 * @method widget_get_focusable
 * 获取控件focusable属性值。
 * @annotation ["scriptable"]
 * @param {widget_t*} widget 控件对象。
 *
 * @return {bool_t} 返回focusable。
 */
bool_t widget_get_focusable(widget_t* widget);

/**
 * @method widget_get_sensitive
 * 获取控件sensitive属性值。
 * @annotation ["scriptable"]
 * @param {widget_t*} widget 控件对象。
 *
 * @return {bool_t} 返回sensitive。
 */
bool_t widget_get_sensitive(widget_t* widget);

/**
 * @method widget_get_visible
 * 获取控件visible属性值。
 * @annotation ["scriptable"]
 * @param {widget_t*} widget 控件对象。
 *
 * @return {bool_t} 返回visible。
 */
bool_t widget_get_visible(widget_t* widget);

/**
 * @method widget_get_feedback
 * 获取控件feedback属性值。
 * @annotation ["scriptable"]
 * @param {widget_t*} widget 控件对象。
 *
 * @return {bool_t} 返回feedback。
 */
bool_t widget_get_feedback(widget_t* widget);

/**
 * @method widget_get_text
 * 获取控件的文本。
 * 只是对widget\_get\_prop的包装，文本的意义由子类控件决定。
 *
 * 如果希望获取UTF8格式的文本，可以参考下面的代码：
 *
 * ```c
 *  str_t str;
 *  str_init(&str, 0);
 *  str_from_wstr(&str, widget_get_text(target));
 *  log_debug("%s: %s\n", target->name, str.str);
 *  str_reset(&str);
 * ```
 *
 * @annotation ["scriptable"]
 * @param {widget_t*} widget 控件对象。
 *
 * @return {const wchar_t*} 返回文本。
 */
const wchar_t* widget_get_text(widget_t* widget);

/**
 * @method widget_to_local
 * 将屏幕坐标转换成控件内的本地坐标，即相对于控件左上角的坐标。
 * @param {widget_t*} widget 控件对象。
 * @param {point_t*} p 坐标点。
 *
 * @return {ret_t} 返回RET_OK表示成功，否则表示失败。
 */
ret_t widget_to_local(widget_t* widget, point_t* p);

/**
 * @method widget_to_global
 * 将控件内的本地坐标转换成全局坐标。
 * @param {widget_t*} widget 控件对象。
 * @param {point_t*} p 坐标点。
 *
 * @return {ret_t} 返回RET_OK表示成功，否则表示失败。
 */
ret_t widget_to_global(widget_t* widget, point_t* p);

/**
 * @method widget_to_screen_ex
 * 将控件内的本地坐标根据祖父级控件转换成相对于祖父级控件的屏幕相对坐标。
 * 备注：如果 parent 不是 widget 控件的父级或者祖父级话，该函数会退化为 widget_to_screen 函数。
 * @param {widget_t*} widget 控件对象。
 * @param {widget_t*} parent 祖父级控。
 * @param {point_t*} p 坐标点。
 *
 * @return {ret_t} 返回RET_OK表示成功，否则表示失败。
 */
ret_t widget_to_screen_ex(widget_t* widget, widget_t* parent, point_t* p);

/**
 * @method widget_to_screen
 * 将控件内的本地坐标转换成屏幕上的坐标。
 * @param {widget_t*} widget 控件对象。
 * @param {point_t*} p 坐标点。
 *
 * @return {ret_t} 返回RET_OK表示成功，否则表示失败。
 */
ret_t widget_to_screen(widget_t* widget, point_t* p);

/**
 * @method widget_set_name
 * 设置控件的名称。
 * @annotation ["scriptable"]
 * @param {widget_t*} widget 控件对象。
 * @param {const char*} name 名称。
 *
 * @return {ret_t} 返回RET_OK表示成功，否则表示失败。
 */
ret_t widget_set_name(widget_t* widget, const char* name);

/**
 * @method widget_set_theme
 * 设置theme的名称，用于动态切换主题。名称与当前主题名称相同，则重新加载全部资源。
 * @annotation ["scriptable"]
 * @param {widget_t*} widget 控件对象。
 * @param {const char*} name 主题的名称。
 *
 * @return {ret_t} 返回RET_OK表示成功，否则表示失败。
 */
ret_t widget_set_theme(widget_t* widget, const char* name);

/**
 * @method widget_get_theme_name
 * 获取 theme 的名称
 * @annotation ["scriptable"]
 * @param {widget_t*} widget 控件对象。
 *
 * @return {const char*} 成功返回主题名称，失败否则 NULL。
 */
const char* widget_get_theme_name(widget_t* widget);

/**
 * @method widget_set_pointer_cursor
 * 设置鼠标指针的图片名。
 * @annotation ["scriptable"]
 * @param {widget_t*} widget 控件对象。
 * @param {const char*} cursor 图片名称(无扩展名)。
 *
 * @return {ret_t} 返回RET_OK表示成功，否则表示失败。
 */
ret_t widget_set_pointer_cursor(widget_t* widget, const char* cursor);
#define widget_set_cursor widget_set_pointer_cursor

/**
 * @method widget_set_animation
 * 设置控件的动画参数(仅用于在UI文件使用)。
 * 请参考[控件动画](https://github.com/zlgopen/awtk/blob/master/docs/widget_animator.md)
 *
 * @annotation ["scriptable"]
 * @param {widget_t*} widget 控件对象。
 * @param {const char*} animation 动画参数。
 *
 * @return {ret_t} 返回RET_OK表示成功，否则表示失败。
 */
ret_t widget_set_animation(widget_t* widget, const char* animation);

/**
 * @method widget_create_animator
 * 创建动画。
 * 请参考[控件动画](https://github.com/zlgopen/awtk/blob/master/docs/widget_animator.md)
 *
 * * 除非指定auto_start=false，动画创建后自动启动。
 * * 除非指定auto_destroy=false，动画播放完成后自动销毁。
 *
 * @annotation ["scriptable"]
 * @param {widget_t*} widget 控件对象。
 * @param {const char*} animation 动画参数。
 *
 * @return {ret_t} 返回RET_OK表示成功，否则表示失败。
 */
ret_t widget_create_animator(widget_t* widget, const char* animation);

/**
 * @method widget_start_animator
 * 播放动画。
 * 请参考[控件动画](https://github.com/zlgopen/awtk/blob/master/docs/widget_animator.md)
 *
 * * 1.widget为NULL时，播放所有名称为name的动画。
 * * 2.name为NULL时，播放所有widget相关的动画。
 * * 3.widget和name均为NULL，播放所有动画。
 *
 * @annotation ["scriptable"]
 * @param {widget_t*} widget 控件对象。
 * @param {const char*} name 动画名称。
 *
 * @return {ret_t} 返回RET_OK表示成功，否则表示失败。
 */
ret_t widget_start_animator(widget_t* widget, const char* name);

/**
 * @method widget_set_animator_time_scale
 * 设置动画的时间倍率，<0: 时间倒退，<1: 时间变慢，>1 时间变快。
 * 请参考[控件动画](https://github.com/zlgopen/awtk/blob/master/docs/widget_animator.md)
 *
 * * 1.widget为NULL时，设置所有名称为name的动画的时间倍率。
 * * 2.name为NULL时，设置所有widget相关的动画的时间倍率。
 * * 3.widget和name均为NULL，设置所有动画的时间倍率。
 *
 * @annotation ["scriptable"]
 * @param {widget_t*} widget 控件对象。
 * @param {const char*} name 动画名称。
 * @param {float_t} time_scale 时间倍率。
 *
 * @return {ret_t} 返回RET_OK表示成功，否则表示失败。
 */
ret_t widget_set_animator_time_scale(widget_t* widget, const char* name, float_t time_scale);

/**
 * @method widget_pause_animator
 * 暂停动画。
 * 请参考[控件动画](https://github.com/zlgopen/awtk/blob/master/docs/widget_animator.md)
 *
 * * 1.widget为NULL时，暂停所有名称为name的动画。
 * * 2.name为NULL时，暂停所有widget相关的动画。
 * * 3.widget和name均为NULL，暂停所有动画。
 *
 * @annotation ["scriptable"]
 * @param {widget_t*} widget 控件对象。
 * @param {const char*} name 动画名称。
 *
 * @return {ret_t} 返回RET_OK表示成功，否则表示失败。
 */
ret_t widget_pause_animator(widget_t* widget, const char* name);

/**
 * @method widget_find_animator
 * 查找指定名称的动画。
 *
 * @param {widget_t*} widget 控件对象。
 * @param {const char*} name 动画名称。
 *
 * @return {widget_animator_t*} 成功返回动画对象，失败返回NULL。
 */
widget_animator_t* widget_find_animator(widget_t* widget, const char* name);

/**
 * @method widget_stop_animator
 * 停止动画(控件的相应属性回归原位)。
 * 请参考[控件动画](https://github.com/zlgopen/awtk/blob/master/docs/widget_animator.md)
 *
 * * 1.widget为NULL时，停止所有名称为name的动画。
 * * 2.name为NULL时，停止所有widget相关的动画。
 * * 3.widget和name均为NULL，停止所有动画。
 *
 * @annotation ["scriptable"]
 * @param {widget_t*} widget 控件对象。
 * @param {const char*} name 动画名称。
 *
 * @return {ret_t} 返回RET_OK表示成功，否则表示失败。
 */
ret_t widget_stop_animator(widget_t* widget, const char* name);

/**
 * @method widget_destroy_animator
 * 销毁动画。
 * 请参考[控件动画](https://github.com/zlgopen/awtk/blob/master/docs/widget_animator.md)
 *
 * * 1.widget为NULL时，销毁所有名称为name的动画。
 * * 2.name为NULL时，销毁所有widget相关的动画。
 * * 3.widget和name均为NULL，销毁所有动画。
 *
 * @annotation ["scriptable"]
 * @param {widget_t*} widget 控件对象。
 * @param {const char*} name 动画名称。
 *
 * @return {ret_t} 返回RET_OK表示成功，否则表示失败。
 */
ret_t widget_destroy_animator(widget_t* widget, const char* name);

/**
 * @method widget_set_enable
 * 设置控件的可用性。
 * @annotation ["scriptable"]
 * @param {widget_t*} widget 控件对象。
 * @param {bool_t} enable 是否可用性。
 *
 * @return {ret_t} 返回RET_OK表示成功，否则表示失败。
 */
ret_t widget_set_enable(widget_t* widget, bool_t enable);

/**
 * @method widget_set_feedback
 * 设置控件是否启用反馈。
 * @annotation ["scriptable"]
 * @param {widget_t*} widget 控件对象。
 * @param {bool_t} feedback 是否启用反馈。
 *
 * @return {ret_t} 返回RET_OK表示成功，否则表示失败。
 */
ret_t widget_set_feedback(widget_t* widget, bool_t feedback);

/**
 * @method widget_set_auto_adjust_size
 * 设置控件是否根据子控件和文本自动调整控件自身大小。
 * @annotation ["scriptable"]
 * @param {widget_t*} widget 控件对象。
 * @param {bool_t} auto_adjust_size 是否根据子控件和文本自动调整控件自身大小。
 *
 * @return {ret_t} 返回RET_OK表示成功，否则表示失败。
 */
ret_t widget_set_auto_adjust_size(widget_t* widget, bool_t auto_adjust_size);

/**
 * @method widget_set_floating
 * 设置控件的floating标志。
 *> floating的控件不受父控件的子控件布局参数的影响。
 *
 * @annotation ["scriptable"]
 * @param {widget_t*} widget 控件对象。
 * @param {bool_t} floating 是否启用floating布局。
 *
 * @return {ret_t} 返回RET_OK表示成功，否则表示失败。
 */
ret_t widget_set_floating(widget_t* widget, bool_t floating);

/**
 * @method widget_set_focused
 * 设置控件是否获得焦点。
 * @annotation ["scriptable"]
 * @param {widget_t*} widget 控件对象。
 * @param {bool_t} focused 是否获得焦点。
 *
 * @return {ret_t} 返回RET_OK表示成功，否则表示失败。
 */
ret_t widget_set_focused(widget_t* widget, bool_t focused);

/**
 * @method widget_set_focusable
 * 设置控件是否可获得焦点。
 * @annotation ["scriptable"]
 * @param {widget_t*} widget 控件对象。
 * @param {bool_t} focusable 是否可获得焦点。
 *
 * @return {ret_t} 返回RET_OK表示成功，否则表示失败。
 */
ret_t widget_set_focusable(widget_t* widget, bool_t focusable);

/**
 * @method widget_set_state
 * 设置控件的状态。
 * @annotation ["scriptable"]
 * @param {widget_t*} widget 控件对象。
 * @param {const char*} state 状态。
 *
 * @return {ret_t} 返回RET_OK表示成功，否则表示失败。
 */
ret_t widget_set_state(widget_t* widget, const char* state);

/**
 * @method widget_set_sync_state_to_children
 * 标识是否将当前控件状态同步到子控件中。
 * @annotation ["scriptable"]
 * @param {widget_t*} widget 控件对象。
 * @param {bool_t} sync_state_to_children 是否将当前控件状态同步到子控件中。
 *
 * @return {ret_t} 返回RET_OK表示成功，否则表示失败。
 */
ret_t widget_set_sync_state_to_children(widget_t* widget, bool_t sync_state_to_children);

/**
 * @method widget_set_state_from_parent_sync
 * 标识是否接收父控件的状态同步。
 * @annotation ["scriptable"]
 * @param {widget_t*} widget 控件对象。
 * @param {bool_t} state_from_parent_sync 是否接收父控件的状态同步。
 *
 * @return {ret_t} 返回RET_OK表示成功，否则表示失败。
 */
ret_t widget_set_state_from_parent_sync(widget_t* widget, bool_t state_from_parent_sync);

/**
 * @method widget_set_opacity
 * 设置控件的不透明度。
 *
 *>在嵌入式平台，半透明效果会使性能大幅下降，请谨慎使用。
 *
 * @annotation ["scriptable"]
 * @param {widget_t*} widget 控件对象。
 * @param {uint8_t} opacity 不透明度(取值0-255，0表示完全透明，255表示完全不透明)。
 *
 * @return {ret_t} 返回RET_OK表示成功，否则表示失败。
 */
ret_t widget_set_opacity(widget_t* widget, uint8_t opacity);

/**
 * @method widget_set_dirty_rect_tolerance
 * 设置控件脏矩形超出控件本身大小的最大范围(一般不用指定)。
 *
 * @annotation ["scriptable"]
 * @param {widget_t*} widget 控件对象。
 * @param {uint16_t} dirty_rect_tolerance 控件脏脏矩形超出控件本身大小的最大范。
 *
 * @return {ret_t} 返回RET_OK表示成功，否则表示失败。
 */
ret_t widget_set_dirty_rect_tolerance(widget_t* widget, uint16_t dirty_rect_tolerance);

/**
 * @method widget_destroy_children
 * 销毁全部子控件。
 *
 * @annotation ["scriptable"]
 * @param {widget_t*} widget 控件对象。
 *
 * @return {ret_t} 返回RET_OK表示成功，否则表示失败。
 */
ret_t widget_destroy_children(widget_t* widget);

/**
 * @method widget_add_child
 * 加入一个子控件。
 *
 * @annotation ["scriptable"]
 * @param {widget_t*} widget 控件对象。
 * @param {widget_t*} child 子控件对象。
 *
 * @return {ret_t} 返回RET_OK表示成功，否则表示失败。
 */
ret_t widget_add_child(widget_t* widget, widget_t* child);

/**
 * @method widget_remove_child
 * 移出指定的子控件(并不销毁)。
 *
 * @annotation ["scriptable"]
 * @param {widget_t*} widget 控件对象。
 * @param {widget_t*} child 子控件对象。
 *
 * @return {ret_t} 返回RET_OK表示成功，否则表示失败。
 */
ret_t widget_remove_child(widget_t* widget, widget_t* child);

/**
 * @method widget_insert_child
 * 插入子控件到指定的位置。
 *
 * @annotation ["scriptable"]
 * @param {widget_t*} widget 控件对象。
 * @param {uint32_t} index 位置序数(大于等于总个数，则放到最后)。
 * @param {widget_t*} child 子控件对象。
 *
 * @return {ret_t} 返回RET_OK表示成功，否则表示失败。
 */
ret_t widget_insert_child(widget_t* widget, uint32_t index, widget_t* child);

/**
 * @method widget_restack
 * 调整控件在父控件中的位置序数。
 *
 * @annotation ["scriptable"]
 * @param {widget_t*} widget 控件对象。
 * @param {uint32_t} index 位置序数(大于等于总个数，则放到最后)。
 *
 * @return {ret_t} 返回RET_OK表示成功，否则表示失败。
 */
ret_t widget_restack(widget_t* widget, uint32_t index);

/**
 * @method widget_child
 * 查找指定名称的子控件(同widget_lookup(widget, name, FALSE))。
 * @annotation ["scriptable"]
 * @param {widget_t*} widget 控件对象。
 * @param {const char*} name 子控件的名称。
 *
 * @return {widget_t*} 子控件或NULL。
 */
widget_t* widget_child(widget_t* widget, const char* name);

/**
 * @method widget_lookup
 * 查找指定名称的子控件(返回第一个)。
 * @annotation ["scriptable"]
 * @param {widget_t*} widget 控件对象。
 * @param {const char*} name 子控件的名称。
 * @param {bool_t} recursive 是否递归查找全部子控件。
 *
 * @return {widget_t*} 子控件或NULL。
 */
widget_t* widget_lookup(widget_t* widget, const char* name, bool_t recursive);

/**
 * @method widget_lookup_by_type
 * 查找指定类型的子控件(返回第一个)。
 * @annotation ["scriptable"]
 * @param {widget_t*} widget 控件对象。
 * @param {const char*} type 子控件的名称。
 * @param {bool_t} recursive 是否递归查找全部子控件。
 *
 * @return {widget_t*} 子控件或NULL。
 */
widget_t* widget_lookup_by_type(widget_t* widget, const char* type, bool_t recursive);

/**
 * @method widget_set_visible
 * 设置控件的可见性。
 * @annotation ["scriptable"]
 * @param {widget_t*} widget 控件对象。
 * @param {bool_t} visible 是否可见。
 *
 * @return {ret_t} 返回RET_OK表示成功，否则表示失败。
 */
/*为了避免脚本绑定时冲突，去掉了recursive参数。为了兼容旧版本，只好改成可变参数。*/
#ifdef AWTK_GO
ret_t widget_set_visible(widget_t* widget, bool_t visible);
#else
ret_t widget_set_visible(widget_t* widget, bool_t visible, ...);
#endif /*AWTK_GO*/

/**
 * @method widget_set_visible_only
 * 设置控件的可见性(不触发repaint和relayout)。
 * @annotation ["scriptable"]
 * @param {widget_t*} widget 控件对象。
 * @param {bool_t} visible 是否可见。
 *
 * @return {ret_t} 返回RET_OK表示成功，否则表示失败。
 */
ret_t widget_set_visible_only(widget_t* widget, bool_t visible);

/**
 * @method widget_set_sensitive
 * 设置控件是否接受用户事件。
 * @annotation ["scriptable"]
 * @param {widget_t*} widget 控件对象。
 * @param {bool_t} sensitive 是否接受用户事件。
 *
 * @return {ret_t} 返回RET_OK表示成功，否则表示失败。
 */
ret_t widget_set_sensitive(widget_t* widget, bool_t sensitive);

/**
 * @method widget_on
 * 注册指定事件的处理函数。
 * @annotation ["scriptable:custom"]
 * @param {widget_t*} widget 控件对象。
 * @param {uint32_t} type 事件类型。
 * @param {event_func_t} on_event 事件处理函数。
 * @param {void*} ctx 事件处理函数上下文。
 * 使用示例：
 *
 * ```c
 * widget_t* ok = button_create(win, 10, 10, 80, 30);
 * widget_on(ok, EVT_CLICK, on_click, NULL);
 *
 * ```
 *
 * @return {uint32_t} 返回id，用于widget_off。
 */
uint32_t widget_on(widget_t* widget, uint32_t type, event_func_t on_event, void* ctx);

/**
 * @method widget_on_with_tag
 * 注册指定tag的事件处理函数。
 *
 * > 注册时指定一个tag，可用widget\_off\_by\_tag注销相同tag的事件处理函数。
 *
 * @param {widget_t*} widget 控件对象。
 * @param {uint32_t} type 事件类型。
 * @param {event_func_t} on_event 事件处理函数。
 * @param {void*} ctx 事件处理函数上下文。
 * @param {uint32_t} tag tag。
 *
 * @return {uint32_t} 返回id，用于widget_off。
 */
uint32_t widget_on_with_tag(widget_t* widget, uint32_t type, event_func_t on_event, void* ctx,
                            uint32_t tag);

/**
 * @method widget_off
 * 注销指定事件的处理函数。
 * @annotation ["scriptable"]
 * @param {widget_t*} widget 控件对象。
 * @param {uint32_t} id widget_on返回的ID。
 *
 * @return {ret_t} 返回RET_OK表示成功，否则表示失败。
 */
ret_t widget_off(widget_t* widget, uint32_t id);

/**
 * @method widget_child_on
 * 为指定名称的子控件注册指定事件的处理函数。
 * 递归查找指定名称的子控件，然后为其注册指定事件的处理函数。
 * @param {widget_t*} widget 控件对象。
 * @param {const char*} name 子控件的名称。
 * @param {uint32_t} type 事件类型。
 * @param {event_func_t} on_event 事件处理函数。
 * @param {void*} ctx 事件处理函数上下文。
 *
 * @return {uint32_t} 返回id，用于widget_off。
 */
uint32_t widget_child_on(widget_t* widget, const char* name, uint32_t type, event_func_t on_event,
                         void* ctx);

/**
 * @method widget_off_by_func
 * 注销指定函数的事件处理函数。
 * @param {widget_t*} widget 控件对象。
 * @param {uint32_t} type 事件类型。
 * @param {event_func_t} on_event 事件处理函数。
 * @param {void*} ctx 事件处理函数上下文。
 *
 * @return {ret_t} 返回RET_OK表示成功，否则表示失败。
 */
ret_t widget_off_by_func(widget_t* widget, uint32_t type, event_func_t on_event, void* ctx);

/**
 * @method widget_off_by_ctx
 * 注销指定ctx的事件处理函数。
 * @param {widget_t*} widget 控件对象。
 * @param {void*} ctx 事件处理函数上下文。
 *
 * @return {ret_t} 返回RET_OK表示成功，否则表示失败。
 */
ret_t widget_off_by_ctx(widget_t* widget, void* ctx);

/**
 * @method widget_off_by_tag
 * 注销指定tag的事件处理函数。
 * @param {widget_t*} widget 控件对象。
 * @param {uint32_t} tag tag。
 *
 * @return {ret_t} 返回RET_OK表示成功，否则表示失败。
 */
ret_t widget_off_by_tag(widget_t* widget, uint32_t tag);

/**
 * @method widget_invalidate
 * 请求重绘指定的区域
 * 
 * 备注：
 * 1，函数执行成功后，会把 widget->dirty 修改为 TRUE，如果 widget->dirty 已经为 TRUE，则直接返回 RET_OK，不再增加重绘区。
 * 2，当控件执行 widget_paint 后会把 widget->dirty 修改为 FALSE。
 * 3，如果同一个控件在同一帧内多次请求重绘不同区域的话，请使用 widget_invalidate_force。
 * 
 * @param {widget_t*} widget 控件对象。
 * @param {const rect_t*} r 矩形对象(widget本地坐标)。
 *
 * @return {ret_t} 返回RET_OK表示成功，否则表示失败。
 */
ret_t widget_invalidate(widget_t* widget, const rect_t* r);

/**
 * @method widget_invalidate_force
 * 请求强制重绘控件。
 * @annotation ["scriptable"]
 * @param {widget_t*} widget 控件对象。
 * @param {const rect_t*} r 矩形对象(widget本地坐标)。
 *
 * @return {ret_t} 返回RET_OK表示成功，否则表示失败。
 */
ret_t widget_invalidate_force(widget_t* widget, const rect_t* r);

/**
 * @method widget_paint
 * 绘制控件到一个canvas上。
 * @param {widget_t*} widget 控件对象。
 * @param {canvas_t*} c 画布对象。
 *
 * @return {ret_t} 返回RET_OK表示成功，否则表示失败。
 */
ret_t widget_paint(widget_t* widget, canvas_t* c);

/**
 * @method widget_draw_text_in_rect
 * 在canvas绘制一行文本。
 * @param {widget_t*} widget 控件对象。
 * @param {canvas_t*} c 画布对象。
 * @param {const wchar_t*} str 文本。
 * @param {uint32_t} size 文本长度。
 * @param {const rect_t*} r 矩形区域。
 * @param {bool_t} ellipses 宽度不够时是否显示省略号。
 *
 * @return {ret_t} 返回RET_OK表示成功，否则表示失败。
*/
ret_t widget_draw_text_in_rect(widget_t* widget, canvas_t* c, const wchar_t* str, uint32_t size,
                               const rect_t* r, bool_t ellipses);

/**
 * @method widget_draw_text_in_rect_with_glyphs
 * 根据 glyphs 对象在canvas绘制一行文本。
 * @param {widget_t*} widget 控件对象。
 * @param {canvas_t*} c 画布对象。
 * @param {glyphs_t*} glyphs 字模列表对象。
 * @param {uint32_t} start 起始位置。
 * @param {uint32_t} size 文本长度。
 * @param {const rect_t*} r 矩形区域。
 * @param {bool_t} ellipses 宽度不够时是否显示省略号。
 *
 * @return {ret_t} 返回RET_OK表示成功，否则表示失败。
 */
ret_t widget_draw_text_in_rect_with_glyphs(widget_t* widget, canvas_t* c, glyphs_t* glyphs,
                                           uint32_t start, uint32_t size, const rect_t* r,
                                           bool_t ellipses);
/**
 * @method widget_create_glyphs
 * 创建字模列表对象。
 * 备注：
 * 返回的 glyphs_t 对象，需要用户调用 glyphs_destroy 函数释放。
 * @param {widget_t*} widget 控件对象。
 * @param {canvas_t*} c 画布对象。
 * @param {const wchar_t*} str 文本。
 * @param {uint32_t} size 文本长度。
 *
 * @return {glyphs_t*} 成功返回 glyphs 对象，失败返回NULL。
*/
glyphs_t* widget_create_glyphs(widget_t* widget, canvas_t* c, const wchar_t* str, uint32_t size);

/**
 * @method widget_init_glyphs
 * 初始化字模列表对象，结果写入调用方提供的 glyphs 对象。
 * 备注：
 * 1.该函数会按控件的 shaping/bidi 属性设置字体的光栅参数。
 * 2.返回 RET_OK 后，需要用户调用 glyphs_deinit 函数释放。
 * @param {widget_t*} widget 控件对象。
 * @param {canvas_t*} c 画布对象。
 * @param {glyphs_t*} glyphs 返回的字模列表对象。
 * @param {const wchar_t*} str 文本。
 * @param {uint32_t} size 文本长度。
 *
 * @return {ret_t} 返回RET_OK表示成功，否则表示失败。
 */
ret_t widget_init_glyphs(widget_t* widget, canvas_t* c, glyphs_t* glyphs, const wchar_t* str,
                         uint32_t size);

/**
 * @method widget_dispatch
 * 分发一个事件。
 * @param {widget_t*} widget 控件对象。
 * @param {event_t*} e 事件。
 *
 * @return {ret_t} 返回RET_OK表示成功，否则表示失败。
 */
ret_t widget_dispatch(widget_t* widget, event_t* e);

/**
 * @method widget_dispatch_async
 * 异步分发一个事件。
 * @param {widget_t*} widget 控件对象。
 * @param {event_t*} e 事件。
 *
 * @return {ret_t} 返回RET_OK表示成功，否则表示失败。
 */
ret_t widget_dispatch_async(widget_t* widget, event_t* e);

/**
 * @method widget_dispatch_simple_event
 * 分发一个简单事件。
 * @param {widget_t*} widget 控件对象。
 * @param {uint32_t} type 事件类型。
 *
 * @return {ret_t} 返回RET_OK表示成功，否则表示失败。
 */
ret_t widget_dispatch_simple_event(widget_t* widget, uint32_t type);

/**
 * @method widget_dispatch_model_event
 * 分发model事件(分发到各个窗口)。
 * @param {widget_t*} widget 控件对象。
 * @param {const char*} name 名称。
 * @param {const char*} change_type 变化类型。
 * @param {tk_object_t*} model 模型。
 *
 * @return {ret_t} 返回RET_OK表示成功，否则表示失败。
 */
ret_t widget_dispatch_model_event(widget_t* widget, const char* name, const char* change_type,
                                  tk_object_t* model);

/**
 * @method widget_dispatch_recursive
 * 分发一个事件控件本身及所有子控件。
 * @param {widget_t*} widget 控件对象。
 * @param {event_t*} e 事件。
 *
 * @return {ret_t} 返回RET_OK表示成功，否则表示失败。
 */
ret_t widget_dispatch_recursive(widget_t* widget, event_t* e);

/**
 * @method widget_get_prop
 * 获取控件指定属性的值。
 * @annotation ["scriptable"]
 * @param {widget_t*} widget 控件对象。
 * @param {const char*} name 属性的名称。
 * @param {value_t*} v 返回属性的值。
 *
 * @return {ret_t} 返回RET_OK表示成功，否则表示失败。
 */
ret_t widget_get_prop(widget_t* widget, const char* name, value_t* v);

/**
 * @method widget_get_prop_default_value
 * 获取控件指定属性的缺省值(在持久化控件时，无需保存缺省值)。
 * @param {widget_t*} widget 控件对象。
 * @param {const char*} name 属性的名称。
 * @param {value_t*} v 返回属性的缺省值。
 *
 * @return {ret_t} 返回RET_OK表示成功，否则表示失败。
 */
ret_t widget_get_prop_default_value(widget_t* widget, const char* name, value_t* v);

/**
 * @method widget_set_prop
 * 设置控件指定属性的值。
 * @annotation ["scriptable"]
 * @param {widget_t*} widget 控件对象。
 * @param {const char*} name 属性的名称。
 * @param {const value_t*} v 属性的值。
 *
 * @return {ret_t} 返回RET_OK表示成功，否则表示失败。
 */
ret_t widget_set_prop(widget_t* widget, const char* name, const value_t* v);

/**
 * @method widget_set_props
 * 设置多个参数。
 * >参数之间用&分隔，名称和值之间用=分隔。如: name=awtk&min=10&max=100
 * @annotation ["scriptable"]
 * @param {widget_t*} widget 控件对象。
 * @param {const char*} params 参数列表。
 *
 * @return {ret_t} 返回RET_OK表示成功，否则表示失败。
 */
ret_t widget_set_props(widget_t* widget, const char* params);

/**
 * @method widget_set_prop_str
 * 设置字符串格式的属性。
 * @annotation ["scriptable"]
 * @param {widget_t*} widget 控件对象。
 * @param {const char*} name 属性的名称。
 * @param {const char*} v 属性的值。
 *
 * @return {ret_t} 返回RET_OK表示成功，否则表示失败。
 */
ret_t widget_set_prop_str(widget_t* widget, const char* name, const char* v);

/**
 * @method widget_get_prop_str
 * 获取字符串格式的属性。
 * @annotation ["scriptable"]
 * @param {widget_t*} widget 控件对象。
 * @param {const char*} name 属性的名称。
 * @param {const char*} defval 缺省值。
 *
 * @return {const char*} 返回属性的值。
 */
const char* widget_get_prop_str(widget_t* widget, const char* name, const char* defval);

/**
 * @method widget_set_prop_pointer
 * 设置指针格式的属性。
 * @annotation ["scriptable"]
 * @param {widget_t*} widget 控件对象。
 * @param {const char*} name 属性的名称。
 * @param {void*} v 属性的值。
 *
 * @return {ret_t} 返回RET_OK表示成功，否则表示失败。
 */
ret_t widget_set_prop_pointer(widget_t* widget, const char* name, void* v);

/**
 * @method widget_set_prop_pointer_ex
 * 设置指针格式的属性。
 * @param {widget_t*} widget 控件对象。
 * @param {const char*} name 属性的名称。
 * @param {void*} v 属性的值。
 * @param {tk_destroy_t} destroy  销毁函数。
 * @return {ret_t} 返回RET_OK表示成功，否则表示失败。
 */
ret_t widget_set_prop_pointer_ex(widget_t* widget, const char* name, void* v, tk_destroy_t destroy);

/**
 * @method widget_get_prop_pointer
 * 获取指针格式的属性。
 * @annotation ["scriptable"]
 * @param {widget_t*} widget 控件对象。
 * @param {const char*} name 属性的名称。
 *
 * @return {void*} 返回属性的值。
 */
void* widget_get_prop_pointer(widget_t* widget, const char* name);

/**
 * @method widget_set_prop_float
 * 设置浮点数格式的属性。
 * @annotation ["scriptable"]
 * @param {widget_t*} widget 控件对象。
 * @param {const char*} name 属性的名称。
 * @param {float_t} v 属性的值。
 *
 * @return {ret_t} 返回RET_OK表示成功，否则表示失败。
 */
ret_t widget_set_prop_float(widget_t* widget, const char* name, float_t v);

/**
 * @method widget_get_prop_float
 * 获取浮点数格式的属性。
 * @annotation ["scriptable"]
 * @param {widget_t*} widget 控件对象。
 * @param {const char*} name 属性的名称。
 * @param {float_t} defval 缺省值。
 *
 * @return {float_t} 返回属性的值。
 */
float_t widget_get_prop_float(widget_t* widget, const char* name, float_t defval);

/**
 * @method widget_set_prop_int
 * 设置整数格式的属性。
 * @annotation ["scriptable"]
 * @param {widget_t*} widget 控件对象。
 * @param {const char*} name 属性的名称。
 * @param {int32_t} v 属性的值。
 *
 * @return {ret_t} 返回RET_OK表示成功，否则表示失败。
 */
ret_t widget_set_prop_int(widget_t* widget, const char* name, int32_t v);

/**
 * @method widget_get_prop_int
 * 获取整数格式的属性。
 * @annotation ["scriptable"]
 * @param {widget_t*} widget 控件对象。
 * @param {const char*} name 属性的名称。
 * @param {int32_t} defval 缺省值。
 *
 * @return {int32_t} 返回属性的值。
 */
int32_t widget_get_prop_int(widget_t* widget, const char* name, int32_t defval);

/**
 * @method widget_set_prop_bool
 * 设置布尔格式的属性。
 * @annotation ["scriptable"]
 * @param {widget_t*} widget 控件对象。
 * @param {const char*} name 属性的名称。
 * @param {bool_t} v 属性的值。
 *
 * @return {ret_t} 返回RET_OK表示成功，否则表示失败。
 */
ret_t widget_set_prop_bool(widget_t* widget, const char* name, bool_t v);

/**
 * @method widget_get_prop_bool
 * 获取布尔格式的属性。
 * @annotation ["scriptable"]
 * @param {widget_t*} widget 控件对象。
 * @param {const char*} name 属性的名称。
 * @param {bool_t} defval 缺省值。
 *
 * @return {bool_t} 返回属性的值。
 */
bool_t widget_get_prop_bool(widget_t* widget, const char* name, bool_t defval);

/**
 * @method widget_is_window_opened
 * 判断当前控件所在的窗口是否已经打开。
 * @annotation ["scriptable"]
 * @param {widget_t*} widget 控件对象。
 *
 * @return {bool_t} 返回当前控件所在的窗口是否已经打开。
 */
bool_t widget_is_window_opened(widget_t* widget);

/**
 * @method widget_is_window_created
 * 判断窗口及子控件创建或加载是否完成。
 * @annotation ["scriptable"]
 * @param {widget_t*} widget 控件对象。
 *
 * @return {bool_t} 返回创建或加载是否完成。
 */
bool_t widget_is_window_created(widget_t* widget);

/**
 * @method widget_is_parent_of
 * 判断当前控件是否是指定控件的父控件(包括非直系)。
 * @annotation ["scriptable"]
 * @param {const widget_t*} widget 控件对象。
 * @param {const widget_t*} child 控件对象。
 *
 * @return {bool_t} 返回TRUE表示是，否则表示不是。
 */
bool_t widget_is_parent_of(const widget_t* widget, const widget_t* child);

/**
 * @method widget_is_direct_parent_of
 * 判断当前控件是否是指定控件的直系父控件。
 * @annotation ["scriptable"]
 * @param {const widget_t*} widget 控件对象。
 * @param {const widget_t*} child 控件对象。
 *
 * @return {bool_t} 返回TRUE表示是，否则表示不是。
 */
bool_t widget_is_direct_parent_of(const widget_t* widget, const widget_t* child);

/**
 * @method widget_is_window
 * 判断当前控件是否是窗口。
 * @annotation ["scriptable"]
 * @param {widget_t*} widget 控件对象。
 *
 * @return {bool_t} 返回当前控件是否是窗口。
 */
bool_t widget_is_window(widget_t* widget);

/**
 * @method widget_is_system_bar
 * 检查控件是否是system bar类型。
 *
 * @annotation ["scriptable"]
 * @param {widget_t*} widget widget对象。
 * @return {bool_t} 返回FALSE表示不是，否则表示是。
 */
bool_t widget_is_system_bar(widget_t* widget);

/**
 * @method widget_is_normal_window
 * 检查控件是否是普通窗口类型。
 *
 * @annotation ["scriptable"]
 * @param {widget_t*} widget widget对象。
 * @return {bool_t} 返回FALSE表示不是，否则表示是。
 */
bool_t widget_is_normal_window(widget_t* widget);

/**
 * @method widget_is_fullscreen_window
 * 检查控件是否是全屏窗口。
 *
 * @annotation ["scriptable"]
 * @param {widget_t*} widget widget对象。
 * @return {bool_t} 返回FALSE表示不是，否则表示是。
 */
bool_t widget_is_fullscreen_window(widget_t* widget);

/**
 * @method widget_is_dialog
 * 检查控件是否是对话框类型。
 *
 * @annotation ["scriptable"]
 * @param {widget_t*} widget widget对象。
 * @return {bool_t} 返回FALSE表示不是，否则表示是。
 */
bool_t widget_is_dialog(widget_t* widget);

/**
 * @method widget_is_toast_dialog
 * 检查控件是否是 toast 对话框（由 dialog_toast 创建）。
 *
 * @param {widget_t*} widget widget对象。
 * @return {bool_t} 返回 TRUE 表示是 toast 对话框，否则表示不是。
 */
bool_t widget_is_toast_dialog(widget_t* widget);

/**
 * @method widget_can_receive_window_foreground_event
 * 检查控件作为接收方时，是否可收到 EVT_WINDOW_TO_FOREGROUND/EVT_WINDOW_TO_BACKGROUND。
 * 仅 normal_window 和普通 dialog 可接收（popup、overlay、toast dialog 等不接收）。
 *
 * @param {widget_t*} widget widget对象。
 * @return {bool_t} 返回 TRUE 表示可接收，否则表示不接收。
 */
bool_t widget_can_receive_window_foreground_event(widget_t* widget);

/**
 * @method widget_should_dispatch_window_foreground_event
 * 检查控件作为触发方时，是否应派发 EVT_WINDOW_TO_FOREGROUND/EVT_WINDOW_TO_BACKGROUND。
 * 仅 normal_window 和普通 dialog 会触发（popup、overlay、toast dialog 等不触发）。
 *
 * @param {widget_t*} widget widget对象。
 * @return {bool_t} 返回 TRUE 表示应派发，否则表示不派发。
 */
bool_t widget_should_dispatch_window_foreground_event(widget_t* widget);

/**
 * @method widget_is_popup
 * 检查控件是否是弹出窗口类型。
 *
 * @annotation ["scriptable"]
 * @param {widget_t*} widget widget对象。
 * @return {bool_t} 返回FALSE表示不是，否则表示是。
 */
bool_t widget_is_popup(widget_t* widget);

/**
 * @method widget_is_overlay
 * 检查控件是否是overlay窗口类型。
 *
 * @annotation ["scriptable"]
 * @param {widget_t*} widget widget对象。
 * @return {bool_t} 返回FALSE表示不是，否则表示是。
 */
bool_t widget_is_overlay(widget_t* widget);

/**
 * @method widget_is_always_on_top
 * 检查控件是否总在最上层。
 *
 * @annotation ["scriptable"]
 * @param {widget_t*} widget widget对象。
 * @return {bool_t} 返回FALSE表示不是，否则表示是。
 */
bool_t widget_is_always_on_top(widget_t* widget);

/**
 * @method widget_is_suspend_dialog
 * 检查控件弹出对话框控件是否是挂起状态。
 *
 * @annotation ["scriptable"]
 * @param {widget_t*} widget widget对象。
 * @return {bool_t} 返回FALSE表示不是，否则表示是。
 */
bool_t widget_is_suspend_dialog(widget_t* widget);

/**
 * @method widget_is_suspend_popup
 * 检查控件弹出窗口控件是否是挂起状态。
 *
 * @annotation ["scriptable"]
 * @param {widget_t*} widget widget对象。
 * @return {bool_t} 返回FALSE表示不是，否则表示是。
 */
bool_t widget_is_suspend_popup(widget_t* widget);

/**
 * @method widget_is_opened_dialog
 * 检查控件弹出对话框控件是否已经打开了（而非挂起状态）。
 *
 * @annotation ["scriptable"]
 * @param {widget_t*} widget widget对象。
 * @return {bool_t} 返回FALSE表示不是，否则表示是。
 */
bool_t widget_is_opened_dialog(widget_t* widget);

/**
 * @method widget_is_opened_popup
 * 检查控件弹出窗口控件是否已经打开了（而非挂起状态）。
 *
 * @annotation ["scriptable"]
 * @param {widget_t*} widget widget对象。
 * @return {bool_t} 返回FALSE表示不是，否则表示是。
 */
bool_t widget_is_opened_popup(widget_t* widget);

/**
 * @method widget_is_keyboard
 * 判断当前控件是否是keyboard。
 *
 *> keyboard收到pointer事件时，不会让当前控件失去焦点。
 *
 * 在自定义软键盘时，将所有按钮放到一个容器当中，并设置为is_keyboard。
 *
 * ```c
 * widget_set_prop_bool(group, WIDGET_PROP_IS_KEYBOARD, TRUE);
 * ```
 *
 * @annotation ["scriptable"]
 * @param {widget_t*} widget 控件对象。
 *
 * @return {bool_t} 返回FALSE表示不是，否则表示是。
 */
bool_t widget_is_keyboard(widget_t* widget);

/**
 * @method widget_is_noactivate
 * 判断当前控件是否不获得焦点。
 *
 * 如果不想让某控件获得焦点，可以设置这个属性
 * ```c
 * widget_set_prop_bool(group, WIDGET_PROP_IS_NOACTIVATE, TRUE);
 * ```
 *
 * @annotation ["scriptable"]
 * @param {widget_t*} widget 控件对象。
 *
 * @return {bool_t} 返回FALSE表示不是，否则表示是。
  */
bool_t widget_is_noactivate(widget_t* widget);

/**
 * @method widget_is_designing_window
 * 判断当前控件是否是设计窗口。
 * @annotation ["scriptable"]
 * @param {widget_t*} widget 控件对象。
 *
 * @return {bool_t} 返回当前控件是否是设计窗口。
 */
bool_t widget_is_designing_window(widget_t* widget);

/**
 * @method widget_is_window_manager
 * 判断当前控件是否是窗口管理器。
 * @annotation ["scriptable"]
 * @param {widget_t*} widget 控件对象。
 *
 * @return {bool_t} 返回当前控件是否是窗口管理器。
 */
bool_t widget_is_window_manager(widget_t* widget);

/**
 * @method widget_grab
 * 让指定子控件抓住事件。
 * 控件抓住之后，事件直接分发给该控件。
 * @param {widget_t*} widget 控件对象。
 * @param {widget_t*} child 子控件对象。
 *
 * @return {ret_t} 返回RET_OK表示成功，否则表示失败。
 */
ret_t widget_grab(widget_t* widget, widget_t* child);

/**
 * @method widget_ungrab
 * 让指定子控件放弃抓住事件。
 * @param {widget_t*} widget 控件对象。
 * @param {widget_t*} child 子控件对象。
 *
 * @return {ret_t} 返回RET_OK表示成功，否则表示失败。
 */
ret_t widget_ungrab(widget_t* widget, widget_t* child);

/**
 * @method widget_foreach
 * 遍历当前控件及子控件。
 * @annotation ["scriptable:custom"]
 * @param {widget_t*} widget 控件对象。
 * @param {tk_visit_t} visit 遍历的回调函数。
 * @param {void*} ctx 回调函数的上下文。
 *
 * @return {ret_t} 返回RET_OK表示成功，否则表示失败。
 */
ret_t widget_foreach(widget_t* widget, tk_visit_t visit, void* ctx);

/**
 * @method widget_get_window
 * 获取当前控件所在的窗口。
 * @annotation ["scriptable"]
 * @param {widget_t*} widget 控件对象。
 *
 * @return {widget_t*} 窗口对象。
 */
widget_t* widget_get_window(widget_t* widget);

/**
 * @method widget_get_window_manager
 * 获取当前的窗口管理器。
 * @annotation ["scriptable"]
 * @param {widget_t*} widget 控件对象。
 *
 * @return {widget_t*} 窗口管理器对象。
 */
widget_t* widget_get_window_manager(widget_t* widget);

/**
 * @method widget_get_type
 * 获取当前控件的类型名称。
 * @annotation ["scriptable"]
 * @param {widget_t*} widget 控件对象。
 *
 * @return {const char*} 返回类型名。
 */
const char* widget_get_type(widget_t* widget);

/**
 * @method widget_clone
 * clone。
 * @annotation ["scriptable"]
 * @param {widget_t*} widget 控件对象。
 * @param {widget_t*} parent clone新控件的parent对象。
 *
 * @return {widget_t*} 返回clone的对象。
 */
widget_t* widget_clone(widget_t* widget, widget_t* parent);

/**
 * @method widget_equal
 * 判断两个widget是否相同。
 * @annotation ["scriptable"]
 * @param {widget_t*} widget 控件对象。
 * @param {widget_t*} other 要比较的控件对象。
 *
 * @return {bool_t} 返回TRUE表示相同，否则表示不同。
 */
bool_t widget_equal(widget_t* widget, widget_t* other);

/**
 * @method widget_add_timer
 * 创建定时器。
 * 该定时器在控件销毁时自动销毁，**timer\_info\_t**的ctx为widget。
 * 如果定时器的生命周期与控件无关，请直接调用**timer_add**，以避免不必要的内存开销。
 * @param {widget_t*} widget 控件对象。
 * @param {timer_func_t} on_timer timer回调函数。
 * @param {uint32_t} duration 时间(毫秒)。
 *
 * 使用示例：
 *
 * ```c
 * static ret_t digit_clock_on_timer(const timer_info_t* info) {
 *  widget_t* widget = WIDGET(info->ctx);
 *
 *  return RET_REPEAT;
 * }
 * ...
 * widget_add_timer(widget, digit_clock_on_timer, 1000);
 *
 * ```
 *
 * @return {uint32_t} 返回timer的ID，TK_INVALID_ID表示失败。
 */
uint32_t widget_add_timer(widget_t* widget, timer_func_t on_timer, uint32_t duration);

/**
 * @method widget_remove_timer
 * 删除指定的timer。
 * @param {widget_t*} widget 控件对象。
 * @param {uint32_t} timer_id timerID。
 *
 * @return {ret_t} 返回RET_OK表示成功，否则表示失败。
 */
ret_t widget_remove_timer(widget_t* widget, uint32_t timer_id);

/**
 * @method widget_add_idle
 * 创建idle。
 * 该idle在控件销毁时自动销毁，**idle\_info\_t**的ctx为widget。
 * 如果idle的生命周期与控件无关，请直接调用**idle_add**，以避免不必要的内存开销。
 * @param {widget_t*} widget 控件对象。
 * @param {idle_func_t} on_idle idle回调函数。
 *
 * @return {uint32_t} 返回idle的ID，TK_INVALID_ID表示失败。
 */
uint32_t widget_add_idle(widget_t* widget, idle_func_t on_idle);

/**
 * @method widget_remove_idle
 * 删除指定的idle。
 * @param {widget_t*} widget 控件对象。
 * @param {uint32_t} idle_id idleID。
 *
 * @return {ret_t} 返回RET_OK表示成功，否则表示失败。
 */
ret_t widget_remove_idle(widget_t* widget, uint32_t idle_id);

/**
 * @method widget_load_image
 * 加载图片。
 * 返回的bitmap对象只在当前调用有效，请不保存对bitmap对象的引用。
 *
 * @param {widget_t*} widget 控件对象。
 * @param {const char*}  name 图片名(不带扩展名)。
 * @param {bitmap_t*} bitmap 返回图片对象。
 *
 * 使用示例：
 *
 * ```c
 * bitmap_t bitmap;
 * widget_load_image(widget, "myimage", &bitmap);
 *
 * ```
 *
 * @return {ret_t} 返回RET_OK表示成功，否则表示失败。
 */
ret_t widget_load_image(widget_t* widget, const char* name, bitmap_t* bitmap);

/**
 * @method widget_unload_image
 * 卸载图片。
 *
 *> 一般不需要调用，只有确认在图片不再需要时才调用本函数卸载。
 *
 * @param {widget_t*} widget 控件对象。
 * @param {bitmap_t*} bitmap 图片对象。
 *
 * @return {ret_t} 返回RET_OK表示成功，否则表示失败。
 */
ret_t widget_unload_image(widget_t* widget, bitmap_t* bitmap);

/**
 * @method widget_load_asset
 * 加载资源。
 * @param {widget_t*} widget 控件对象。
 * @param {asset_type_t} type 资源类型。
 * @param {const char*}  name 资源名。
 *
 * 使用示例：
 *
 * ```c
 * const asset_info_t* asset = widget_load_asset(widget, ASSET_TYPE_IMAGE, "mysvg");
 * ...
 * widget_unload_asset(widget, asset);
 * ```
 *
 * @return {const asset_info_t*} 返回资源句柄。
 */
const asset_info_t* widget_load_asset(widget_t* widget, asset_type_t type, const char* name);

/**
 * @method widget_load_asset_ex
 * 加载资源。
 * @param {widget_t*} widget 控件对象。
 * @param {asset_type_t} type 资源类型。
 * @param {uint16_t} subtype 资源子类型。
 * @param {const char*}  name 资源名。
 *
 * 使用示例：
 *
 * ```c
 * const asset_info_t* asset = widget_load_asset_ex(widget, ASSET_TYPE_IMAGE, ASSET_TYPE_IMAGE_BSVG, "mysvg");
 * ...
 * widget_unload_asset(widget, asset);
 * ```
 *
 * @return {const asset_info_t*} 返回资源句柄。
 */
const asset_info_t* widget_load_asset_ex(widget_t* widget, asset_type_t type, uint16_t subtype,
                                         const char* name);

/**
 * @method widget_unload_asset
 * 卸载资源。
 * @param {widget_t*} widget 控件对象。
 * @param {const asset_info_t*}  asset 资源句柄。
 *
 * 使用示例：
 *
 * ```c
 * const asset_info_t* asset = widget_load_asset(widget, ASSET_TYPE_IMAGE, "mysvg");
 * ...
 * widget_unload_asset(widget, asset);
 * ```
 *
 * @return {ret_t} 返回RET_OK表示成功，否则表示失败。
 */
ret_t widget_unload_asset(widget_t* widget, const asset_info_t* asset);

/**
 * @method widget_cast
 * 转换为widget对象(供脚本语言使用)。
 * @annotation ["cast", "scriptable"]
 * @param {widget_t*} widget widget对象。
 *
 * @return {widget_t*} widget对象。
 */
widget_t* widget_cast(widget_t* widget);

/**
 * @method widget_destroy
 * 从父控件中移除控件，并调用unref函数销毁控件。
 * 
 * > 一般无需直接调用，关闭窗口时，自动销毁相关控件。
 * 
 * @annotation ["scriptable"]
 * @param {widget_t*} widget 控件对象。
 *
 * @return {ret_t} 返回RET_OK表示成功，否则表示失败。
 */
ret_t widget_destroy(widget_t* widget);

/**
 * @method widget_destroy_async
 * 从父控件中移除控件，并调用unref函数销毁控件。
 * 
 * > 一般无需直接调用，关闭窗口时，自动销毁相关控件。
 * 
 * @annotation ["scriptable"]
 * @param {widget_t*} widget 控件对象。
 *
 * @return {ret_t} 返回RET_OK表示成功，否则表示失败。
 */
ret_t widget_destroy_async(widget_t* widget);

/**
 * @method widget_ref
 * 增加控件的引用计数。
 * @annotation ["scriptable"]
 * @param {widget_t*} widget 控件对象。
 *
 * @return {widget_t*} 返回控件对象。
 */
widget_t* widget_ref(widget_t* widget);

/**
 * @method widget_unref
 * 减少控件的引用计数。引用计数为0时销毁控件。
 * @annotation ["scriptable"]
 * @param {widget_t*} widget 控件对象。
 *
 * @return {ret_t} 返回RET_OK表示成功，否则表示失败。
 */
ret_t widget_unref(widget_t* widget);

#define WIDGET_FOR_EACH_CHILD_BEGIN(twidget, iter, i)             \
  if (twidget->children != NULL && twidget->children->size > 0) { \
    int32_t i = 0;                                                \
    widget_t** children = (widget_t**)(twidget->children->elms);  \
    for (i = 0; i < twidget->children->size; i++) {               \
      widget_t* iter = children[i];

#define WIDGET_FOR_EACH_CHILD_BEGIN_R(twidget, iter, i)           \
  if (twidget->children != NULL && twidget->children->size > 0) { \
    int32_t i = 0;                                                \
    widget_t** children = (widget_t**)(twidget->children->elms);  \
    for (i = twidget->children->size - 1; i >= 0; i--) {          \
      widget_t* iter = children[i];

#define WIDGET_FOR_EACH_CHILD_END() \
  }                                 \
  }

/*简化控件实现的函数*/

/**
 * @method widget_paint_helper
 * 帮助子控件实现自己的绘制函数。
 * @param {widget_t*} widget 控件对象。
 * @param {canvas_t*} c 画布对象。
 * @param {const char*} icon 图标的名称。
 * @param {wstr_t*} text 文字。
 *
 * @return {ret_t} 返回RET_OK表示成功，否则表示失败。
 */
ret_t widget_paint_helper(widget_t* widget, canvas_t* c, const char* icon, wstr_t* text);

/**
 * @method widget_draw_background
 * 根据控件的style绘制背景矩形。
 * @param {widget_t*} widget 控件对象。
 * @param {canvas_t*} c 画布对象。
 *
 * @return {ret_t} 返回RET_OK表示成功，否则表示失败。
 */
ret_t widget_draw_background(widget_t* widget, canvas_t* c);

/**
 * @method widget_stroke_border_rect
 * 根据控件的style绘制边框矩形。
 * @annotation ["scriptable"]
 * @param {widget_t*} widget 控件对象。
 * @param {canvas_t*} c 画布对象。
 * @param {const rect_t*} r 矩形区域。
 *
 * @return {ret_t} 返回RET_OK表示成功，否则表示失败。
 */
ret_t widget_stroke_border_rect(widget_t* widget, canvas_t* c, const rect_t* r);

/**
 * @method widget_fill_bg_rect
 * 根据控件的style绘制背景矩形。
 * @annotation ["scriptable"]
 * @param {widget_t*} widget 控件对象。
 * @param {canvas_t*} c 画布对象。
 * @param {const rect_t*} r 矩形区域。
 * @param {image_draw_type_t} draw_type 图片缺省绘制方式。
 *
 * @return {ret_t} 返回RET_OK表示成功，否则表示失败。
 */
ret_t widget_fill_bg_rect(widget_t* widget, canvas_t* c, const rect_t* r,
                          image_draw_type_t draw_type);

/**
 * @method widget_fill_fg_rect
 * 根据控件的style绘制前景矩形。
 * @annotation ["scriptable"]
 * @param {widget_t*} widget 控件对象。
 * @param {canvas_t*} c 画布对象。
 * @param {const rect_t*} r 矩形区域。
 * @param {image_draw_type_t} draw_type 图片缺省绘制方式。
 *
 * @return {ret_t} 返回RET_OK表示成功，否则表示失败。
 */
ret_t widget_fill_fg_rect(widget_t* widget, canvas_t* c, const rect_t* r,
                          image_draw_type_t draw_type);

/**
 * @method widget_prepare_text_style
 * 从widget的style中取出字体名称、大小和颜色数据，设置到canvas中。
 *
 * @param {widget_t*} widget 控件对象。
 * @param {canvas_t*} c 画布对象。
 *
 * @return {ret_t} 返回RET_OK表示成功，否则表示失败。
 */
ret_t widget_prepare_text_style(widget_t* widget, canvas_t* c);

/**
 * @method widget_prepare_text_style_ex
 * 从widget的style中取出字体名称、大小和颜色数据，设置到canvas中。
 * 备注：如果在风格中找不到才会使用默认的设置。
 *
 * @param {widget_t*} widget 控件对象。
 * @param {canvas_t*} c 画布对象。
 * @param {color_t} default_trans 默认文字颜色。
 * @param {const char*} default_font 默认字库名字。
 * @param {uint16_t} default_font_size 默认字体大小。
 * @param {align_h_t} default_align_h 默认文字水平方向对齐。
 * @param {align_v_t} default_align_v 默认文字垂直方向对齐。
 *
 * @return {ret_t} 返回RET_OK表示成功，否则表示失败。
 */
ret_t widget_prepare_text_style_ex(widget_t* widget, canvas_t* c, color_t default_trans,
                                   const char* default_font, uint16_t default_font_size,
                                   align_h_t default_align_h, align_v_t default_align_v);

/**
 * @method widget_measure_text
 * 计算文本的宽度。
 * 字体由控件当前的状态和style决定。
 *
 * @param {widget_t*} widget 控件对象。
 * @param {const wchar_t*} text 文本。
 *
 * @return {float_t} 返回文本的宽度。
 */
float_t widget_measure_text(widget_t* widget, const wchar_t* text);

/**
 * @method widget_dispatch_event_to_target_recursive
 * 递归分发事件到targe控件。
 *
 * @param {widget_t*} widget 控件对象。
 * @param {event_t*}  e 事件对象。
 *
 * @return {ret_t} 返回RET_OK表示成功，否则表示失败。
 */
ret_t widget_dispatch_event_to_target_recursive(widget_t* widget, event_t* e);

/**
 * @method widget_is_point_in
 * 判断一个点是否在控件内。
 * @param {widget_t*} widget 控件对象。
 * @param {xy_t} x x坐标
 * @param {xy_t} y y坐标
 * @param {bool_t} is_local TRUE表示是相对与控件左上角的坐标，否则表示全局坐标。
 *
 * @return {bool_t} 返回RET_OK表示成功，否则表示失败。
 */
bool_t widget_is_point_in(widget_t* widget, xy_t x, xy_t y, bool_t is_local);

/**
 * @method widget_dispatch_to_target
 * 递归的分发一个事件到所有target子控件。
 * @annotation ["scriptable"]
 * @param {widget_t*} widget 控件对象。
 * @param {event_t*} e 事件。
 *
 * @return {ret_t} 返回RET_OK表示成功，否则表示失败。
 */
ret_t widget_dispatch_to_target(widget_t* widget, event_t* e);

/**
 * @method widget_dispatch_to_key_target
 * 递归的分发一个事件到所有key_target子控件。
 * @annotation ["scriptable"]
 * @param {widget_t*} widget 控件对象。
 * @param {event_t*} e 事件。
 *
 * @return {ret_t} 返回RET_OK表示成功，否则表示失败。
 */
ret_t widget_dispatch_to_key_target(widget_t* widget, event_t* e);

/**
 * @method widget_find_target
 * 查找x/y坐标对应的子控件。
 * @param {widget_t*} widget 控件对象。
 * @param {xy_t} x x坐标。
 * @param {xy_t} y y坐标。
 *
 * @return {widget_t*} 子控件或NULL。
 */
widget_t* widget_find_target(widget_t* widget, xy_t x, xy_t y);

/**
 * @method widget_re_translate_text
 * 语言改变后，重新翻译控件上的文本(包括子控件)。
 * @param {widget_t*} widget 控件对象。
 *
 * @return {ret_t} 返回RET_OK表示成功，否则表示失败。
 */
ret_t widget_re_translate_text(widget_t* widget);

/**
 * @method widget_create
 * 创建控件。仅在子类控件构造函数中使用。
 * @param {widget_t*} parent widget的父控件。
 * @param {const widget_vtable_t*} vt 虚表。
 * @param {xy_t}   x x坐标
 * @param {xy_t}   y y坐标
 * @param {wh_t}   w 宽度
 * @param {wh_t}   h 高度
 *
 * @return {widget_t*} widget对象本身。
 */
widget_t* widget_create(widget_t* parent, const widget_vtable_t* vt, xy_t x, xy_t y, wh_t w,
                        wh_t h);

/**
 * @method widget_get_style_type
 * 获取 widget 对应风格类型
 * @annotation ["scriptable"]
 * @param {widget_t*} widget widget对象。
 *
 * @return {const char*} 返回 widget 的对应风格类型。
 */
const char* widget_get_style_type(widget_t* widget);

/**
 * @method widget_update_style
 * 让控件根据自己当前状态更新style。
 * @annotation ["scriptable"]
 * @param {widget_t*} widget widget对象。
 *
 * @return {ret_t} 返回RET_OK表示成功，否则表示失败。
 */
ret_t widget_update_style(widget_t* widget);

/**
 * @method widget_update_style_recursive
 * 让控件及子控件根据自己当前状态更新style。
 * @annotation ["scriptable"]
 * @param {widget_t*} widget widget对象。
 *
 * @return {ret_t} 返回RET_OK表示成功，否则表示失败。
 */
ret_t widget_update_style_recursive(widget_t* widget);

/**
 * @method widget_set_as_key_target
 * 递归的把父控件的key_target设置为自己。
 *
 * @annotation ["scriptable"]
 * @param {widget_t*} widget widget对象。
 *
 * @return {ret_t} 返回RET_OK表示成功，否则表示失败。
 */
ret_t widget_set_as_key_target(widget_t* widget);

/**
 * @method widget_focus_next
 * 把焦点移动下一个控件。
 *
 *>widget必须是当前焦点控件。
 * @annotation ["scriptable"]
 * @param {widget_t*} widget widget对象。
 *
 * @return {ret_t} 返回RET_OK表示成功，否则表示失败。
 */
ret_t widget_focus_next(widget_t* widget);

/**
 * @method widget_focus_prev
 * 把焦点移动前一个控件。
 *
 *>widget必须是当前焦点控件。
 * @annotation ["scriptable"]
 * @param {widget_t*} widget widget对象。
 *
 * @return {ret_t} 返回RET_OK表示成功，否则表示失败。
 */
ret_t widget_focus_prev(widget_t* widget);

/**
 * @method widget_get_state_for_style
 * 把控件的状态转成获取style选要的状态，一般只在子类中使用。
 * @annotation ["scriptable"]
 * @param {widget_t*} widget widget对象。
 * @param {bool_t} active 控件是否为当前项。
 * @param {bool_t} checked 控件是否为选中项。
 *
 * @return {const char*} 返回状态值。
 */
const char* widget_get_state_for_style(widget_t* widget, bool_t active, bool_t checked);

/**
 * @method widget_layout
 * 布局当前控件及子控件。
 * @annotation ["scriptable"]
 * @param {widget_t*} widget widget对象。
 *
 * @return {ret_t} 返回RET_OK表示成功，否则表示失败。
 */
ret_t widget_layout(widget_t* widget);

/**
 * @method widget_layout_children
 * layout子控件。
 * @param {widget_t*} widget 控件对象。
 *
 * @return {ret_t} 返回RET_OK表示成功，否则表示失败。
 */
ret_t widget_layout_children(widget_t* widget);

/**
 * @method widget_set_self_layout
 * 设置控件自己的布局参数。
 * 备注：下一帧才会生效数据
 * @annotation ["scriptable"]
 * @param {widget_t*} widget 控件对象。
 * @param {const char*} params 布局参数。
 *
 * @return {ret_t} 返回RET_OK表示成功，否则表示失败。
 */
ret_t widget_set_self_layout(widget_t* widget, const char* params);

/**
 * @method widget_set_children_layout
 * 设置子控件的布局参数。
 * 备注：下一帧才会生效数据
 * @annotation ["scriptable"]
 * @param {widget_t*} widget 控件对象。
 * @param {const char*} params 布局参数。
 *
 * @return {ret_t} 返回RET_OK表示成功，否则表示失败。
 */
ret_t widget_set_children_layout(widget_t* widget, const char* params);

/**
 * @method widget_set_self_layout_params
 * 设置控件自己的布局(缺省布局器)参数(建议用widget\_set\_self\_layout)。
 * 备注：下一帧才会生效数据
 * @annotation ["scriptable"]
 * @param {widget_t*} widget 控件对象。
 * @param {const char*} x x参数。
 * @param {const char*} y y参数。
 * @param {const char*} w w参数。
 * @param {const char*} h h参数。
 *
 * @return {ret_t} 返回RET_OK表示成功，否则表示失败。
 */
ret_t widget_set_self_layout_params(widget_t* widget, const char* x, const char* y, const char* w,
                                    const char* h);

/**
 * @method widget_set_style_int
 * 设置整数类型的style。
 *
 * > * [state 的取值](https://github.com/zlgopen/awtk/blob/master/docs/manual/widget_state_t.md)
 * > * [name 的取值](https://github.com/zlgopen/awtk/blob/master/docs/theme.md)
 *
 * @annotation ["scriptable"]
 * @param {widget_t*} widget 控件对象。
 * @param {const char*} state_and_name 状态和名字，用英文的冒号分隔。
 * @param {int32_t} value 值。
 *
 * @return {ret_t} 返回RET_OK表示成功，否则表示失败。
 */
ret_t widget_set_style_int(widget_t* widget, const char* state_and_name, int32_t value);

/**
 * @method widget_set_style_str
 * 设置字符串类型的style。
 *
 * > * [state 的取值](https://github.com/zlgopen/awtk/blob/master/docs/manual/widget_state_t.md)
 * > * [name 的取值](https://github.com/zlgopen/awtk/blob/master/docs/theme.md)
 *
 * @annotation ["scriptable"]
 * @param {widget_t*} widget 控件对象。
 * @param {const char*} state_and_name 状态和名字，用英文的冒号分隔。
 * @param {const char*} value 值。
 *
 * @return {ret_t} 返回RET_OK表示成功，否则表示失败。
 */
ret_t widget_set_style_str(widget_t* widget, const char* state_and_name, const char* value);

/**
 * @method widget_set_style_color
 * 设置颜色类型的style。
 *
 * > * [state 的取值](https://github.com/zlgopen/awtk/blob/master/docs/manual/widget_state_t.md)
 * > * [name 的取值](https://github.com/zlgopen/awtk/blob/master/docs/theme.md)
 *
 * @annotation ["scriptable"]
 * @param {widget_t*} widget 控件对象。
 * @param {const char*} state_and_name 状态和名字，用英文的冒号分隔。
 * @param {uint32_t} value 值。颜色值一般用十六进制表示，每两个数字表示一个颜色通道，从高位到低位，依次是ABGR。
 * 
 * 在下面这个例子中，R=0x11 G=0x22 B=0x33 A=0xFF
 * 
 * ```c
 *  widget_set_style_color(label, "normal:bg_color", 0xFF332211);
 * ```
 *
 * @return {ret_t} 返回RET_OK表示成功，否则表示失败。
 */
ret_t widget_set_style_color(widget_t* widget, const char* state_and_name, uint32_t value);

/**
 * @method widget_take_snapshot
 * 创建一个bitmap对象，将控件绘制到bitmap上，并返回bitmap对象。
 *
 * 调用者需要调用bitmap_destroy销毁返回的bitmap对象。
 *
 *```c
 * bitmap_t* bitmap = widget_take_snapshot(window_manager());
 * bitmap_save_png(bitmap, "test.png");
 * bitmap_destroy(bitmap);
 *``` 
 *
 * @param {widget_t*} widget 控件对象。
 *
 * @return {bitmap_t*} 返回位图对象。
 */
bitmap_t* widget_take_snapshot(widget_t* widget);

/**
 * @method widget_take_snapshot_rect
 * 创建一个bitmap对象，将控件绘制到bitmap上并且可以设置该控件的截屏区域，返回bitmap对象。
 *
 * 调用者需要调用bitmap_destroy销毁返回的bitmap对象。
 *
 *```c
 * bitmap_t* bitmap = widget_take_snapshot_rect(window_manager(), NULL);
 * bitmap_save_png(bitmap, "test.png");
 * bitmap_destroy(bitmap);
 *``` 
 *
 * @param {widget_t*} widget 控件对象。
 * @param {const rect_t*} r 截屏区域（输入NULL，则为控件全区域截屏）。
 *
 * @return {bitmap_t*} 返回位图对象。
 */
bitmap_t* widget_take_snapshot_rect(widget_t* widget, const rect_t* r);

/**
 * @method widget_get_canvas
 * 获取canvas对象。
 * @param {widget_t*} widget 控件对象。
 * 
 * @return {canvas_t*} 返回canvas对象。
 */
canvas_t* widget_get_canvas(widget_t* widget);

/**
 * @method widget_reset_canvas
 * 重置canvas对象。for designer only,调用者需要unload全部图片
 * @param {widget_t*} widget 控件对象。
 *
 * @return {ret_t} 返回RET_OK表示成功，否则表示失败。
 */
ret_t widget_reset_canvas(widget_t* widget);

/**
 * @method widget_on_paint_background
 * 绘制背景。
 * @param {widget_t*} widget 控件对象。
 * @param {canvas_t*} c canvas对象。
 *
 * @return {ret_t} 返回。
 */
ret_t widget_on_paint_background(widget_t* widget, canvas_t* c);
/**
 * @method widget_on_paint_self
 * 绘制自身。
 * @param {widget_t*} widget 控件对象。
 * @param {canvas_t*} c canvas对象。
 *
 * @return {ret_t} 返回。
 */
ret_t widget_on_paint_self(widget_t* widget, canvas_t* c);
/**
 * @method widget_on_paint_children
 * 绘制子控件。
 * @param {widget_t*} widget 控件对象。
 * @param {canvas_t*} c canvas对象。
 *
 * @return {ret_t} 返回。
 */
ret_t widget_on_paint_children(widget_t* widget, canvas_t* c);
/**
 * @method widget_on_paint_border
 * 绘制边框。
 * @param {widget_t*} widget 控件对象。
 * @param {canvas_t*} c canvas对象。
 *
 * @return {ret_t} 返回。
 */
ret_t widget_on_paint_border(widget_t* widget, canvas_t* c);

/**
 * @method widget_is_instance_of
 * 检查控件是否是指定的类型。
 * @param {const widget_t*} widget 控件对象。
 * @param {const widget_vtable_t*} vt 虚表。
 *
 *  @return {bool_t} 返回TRUE表示是，FALSE表示否。
 */
bool_t widget_is_instance_of(const widget_t* widget, const widget_vtable_t* vt);

/**
 * @method widget_set_need_relayout_children
 * 设置控件需要relayout标识。
 * @param {widget_t*} widget 控件对象。
 *
 *  @return {ret_t} 返回。
 */
ret_t widget_set_need_relayout_children(widget_t* widget);

/**
 * @method widget_set_need_relayout
 * 设置控件需要relayout标识。
 * @param {widget_t*} widget 控件对象。
 *
 *  @return {ret_t} 返回。
 */
ret_t widget_set_need_relayout(widget_t* widget);

/**
 * @method widget_ensure_visible_in_viewport
 * 使控件滚动到可见区域。
 * @param {widget_t*} widget 控件对象。
 *
 *  @return {ret_t} 返回。
 */
ret_t widget_ensure_visible_in_viewport(widget_t* widget);

/**
 * @method widget_focus_first
 * 置焦点于第一个控件。
 * @param {widget_t*} widget 控件对象。
 *
 *  @return {ret_t} 返回RET_OK表示成功，否则表示失败。
 */
ret_t widget_focus_first(widget_t* widget);

/**
 * @method widget_get_locale_info
 * 获取locale_info对象。
 * @param {widget_t*} widget 控件对象。
 *
 * @return {locale_info_t*} 返回locale_info对象。
 */
locale_info_t* widget_get_locale_info(widget_t* widget);

/**
 * @method widget_get_image_manager
 * 获取image_manager对象。
 * @param {widget_t*} widget 控件对象。
 *
 * @return {image_manager_t*} 返回image_manager对象。
 */
image_manager_t* widget_get_image_manager(widget_t* widget);

/**
 * @method widget_get_assets_manager
 * 获取assets_manager对象。
 * @param {widget_t*} widget 控件对象。
 *
 * @return {assets_manager_t*} 返回assets_manager对象。
 */
assets_manager_t* widget_get_assets_manager(widget_t* widget);

/**
 * @method widget_get_font_manager
 * 获取font_manager对象。
 * @param {widget_t*} widget 控件对象。
 *
 * @return {font_manager_t*} 返回font_manager对象。
 */
font_manager_t* widget_get_font_manager(widget_t* widget);

/**
 * @method widget_update_pointer_cursor
 * 更新鼠标指针。
 * @param {widget_t*} widget 控件对象。
 *
 * @return {ret_t} 返回RET_OK表示成功，否则表示失败。
 */
ret_t widget_update_pointer_cursor(widget_t* widget);

/**
 * @method widget_begin_wait_pointer_cursor
 * 开始等待鼠标指针。
 * @param {widget_t*} widget 控件对象。
 * @param {bool_t} ignore_user_input 是否忽略用户输入。
 *
 * @return {ret_t} 返回RET_OK表示成功，否则表示失败。
 */
ret_t widget_begin_wait_pointer_cursor(widget_t* widget, bool_t ignore_user_input);

/**
 * @method widget_end_wait_pointer_cursor
 * 结束等待鼠标指针。
 * @param {widget_t*} widget 控件对象。
 *
 * @return {ret_t} 返回RET_OK表示成功，否则表示失败。
 */
ret_t widget_end_wait_pointer_cursor(widget_t* widget);

/**
 * @method widget_set_style
 * 设置widget私有样式。
 * @param {widget_t*} widget 控件对象。
 * @param {const char*} state_and_name 样式对应类型与名字。
 * @param {const value_t*} value 值。
 *
 * @return {ret_t} 返回RET_OK表示成功，否则表示失败。
 */
ret_t widget_set_style(widget_t* widget, const char* state_and_name, const value_t* value);

/**
 * @method widget_get_style
 * 获取widget样式。
 * @param {widget_t*} widget 控件对象。
 * @param {const char*} state_and_name 样式对应类型与名字。
 * @param {value_t*} value 返回样式数据值。
 *
 * @return {ret_t} 返回RET_OK表示成功，否则表示失败。
 */
ret_t widget_get_style(widget_t* widget, const char* state_and_name, value_t* value);

/**
 * @method widget_get_content_area
 * 获取widget去掉margin之外的区域。
 * @param {widget_t*} widget 控件对象。
 *
 * @return {rect_t} 返回去掉margin之外的区域。
 */
rect_t widget_get_content_area(widget_t* widget);

/**
 * @method widget_calc_icon_text_rect
 * 计算icon text的位置。
 * @param {const rect_t*} ir ir。
 * @param {int32_t} font_size 字体大小。
 * @param {float_t} text_size 文本大小。
 * @param {int32_t} icon_at icon的位置。
 * @param {uint32_t} img_w 图像宽度。
 * @param {uint32_t} img_h 图像高度。
 * @param {int32_t} spacer 间距。
 * @param {rect_t*} r_text 返回文本的矩形区域。
 * @param {rect_t*} r_icon 返回icon的矩形区域。
 * 
 * @return {ret_t} 返回RET_OK表示成功，否则表示失败。
 */
ret_t widget_calc_icon_text_rect(const rect_t* ir, int32_t font_size, float_t text_size,
                                 int32_t icon_at, uint32_t img_w, uint32_t img_h, int32_t spacer,
                                 rect_t* r_text, rect_t* r_icon);

/**
 * @method widget_auto_scale_children
 * 根据缩放子控件的位置和大小。
 * @param {widget_t*} widget 控件对象。
 * @param {int32_t} design_w 设置时的宽度。
 * @param {int32_t} design_h 设置时的高度。
 * @param {bool_t} auto_scale_children_x 缩放子控件的x坐标。
 * @param {bool_t} auto_scale_children_y 缩放子控件的y坐标。
 * @param {bool_t} auto_scale_children_w 缩放子控件的宽度。
 * @param {bool_t} auto_scale_children_h 缩放子控件的高度。
 *
 * @return {ret_t} 返回RET_OK表示成功，否则表示失败。
 */
ret_t widget_auto_scale_children(widget_t* widget, int32_t design_w, int32_t design_h,
                                 bool_t auto_scale_children_x, bool_t auto_scale_children_y,
                                 bool_t auto_scale_children_w, bool_t auto_scale_children_h);

/**
 * @method widget_set_need_update_style
 * 设置需要更新Style。
 * @param {widget_t*} widget 控件对象。
 * 
 * @return {ret_t} 返回RET_OK表示成功，否则表示失败。
 */
ret_t widget_set_need_update_style(widget_t* widget);

/**
 * @method widget_set_need_update_style_recursive
 * 让控件及子控件设置需要更新Style。
 * @param {widget_t*} widget 控件对象。
 *
 * @return {ret_t} 返回RET_OK表示成功，否则表示失败。
 */
ret_t widget_set_need_update_style_recursive(widget_t* widget);

/**
 * @method widget_on_pointer_down_children
 * 处理子控件的pointer down事件。
 * @param {widget_t*} widget 控件对象。
 * @param {pointer_event_t*} e 事件对象。
 *
 * @return {ret_t} 返回RET_OK表示成功，否则表示失败。
 */
ret_t widget_on_pointer_down_children(widget_t* widget, pointer_event_t* e);

/**
 * @method widget_on_pointer_move_children
 * 处理子控件的pointer move事件。
 * @param {widget_t*} widget 控件对象。
 * @param {pointer_event_t*} e 事件对象。
 *
 * @return {ret_t} 返回RET_OK表示成功，否则表示失败。
 */
ret_t widget_on_pointer_move_children(widget_t* widget, pointer_event_t* e);

/**
 * @method widget_on_pointer_up_children
 * 处理子控件的pointer up事件。
 * @param {widget_t*} widget 控件对象。
 * @param {pointer_event_t*} e 事件对象。
 *
 * @return {ret_t} 返回RET_OK表示成功，否则表示失败。
 */
ret_t widget_on_pointer_up_children(widget_t* widget, pointer_event_t* e);

/**
 * @method widget_is_change_focus_key
 * 是否是切换焦点的键。
 * @param {widget_t*} widget 控件对象。
 * @param {key_event_t*} e 事件对象。
 *
 * @return {bool_t} 返回TRUE表示是，否则表示否。
 */
bool_t widget_is_change_focus_key(widget_t* widget, key_event_t* e);

/*public for subclass*/

/**
 * @method widget_add_child_default
 * 加入一个子控件默认实现(供子类调用)。
 *
 * @annotation ["scriptable"]
 * @param {widget_t*} widget 控件对象。
 * @param {widget_t*} child 子控件对象。
 *
 * @return {ret_t} 返回RET_OK表示成功，否则表示失败。
 */
ret_t widget_add_child_default(widget_t* widget, widget_t* child);

TK_EXTERN_VTABLE(widget);
const char* const* widget_get_persistent_props(void);

#define WIDGET(w) ((widget_t*)(w))
#define WIDGET_IS_INSTANCE_OF(widget, name) widget_is_instance_of(widget, TK_REF_VTABLE(name))

/*public for test*/
ret_t widget_focus_up(widget_t* widget);
ret_t widget_focus_down(widget_t* widget);
ret_t widget_focus_left(widget_t* widget);
ret_t widget_focus_right(widget_t* widget);
bool_t widget_has_focused_widget_in_window(widget_t* widget);
bool_t widget_is_activate_key(widget_t* widget, key_event_t* e);
ret_t widget_set_focused_internal(widget_t* widget, bool_t focused);
ret_t widget_remove_child_prepare(widget_t* widget, widget_t* child);

ret_t widget_set_text_impl(widget_t* widget, const wchar_t* text, bool_t check_diff);
ret_t widget_set_text_utf8_impl(widget_t* widget, const char* text, bool_t check_diff);

ret_t widget_set_accept_button_widget_state(widget_t* widget, bool_t accept_state);
ret_t widget_on_visit_focusable(void* ctx, const void* data);

/*public for input_device_status*/
/**
 * @method widget_on_keydown
 * 处理key down事件。
 * @param {widget_t*} widget 控件对象。
 * @param {key_event_t*} e 事件对象。
 *
 * @return {ret_t} 返回RET_OK表示成功，否则表示失败。
 */
ret_t widget_on_keydown(widget_t* widget, key_event_t* e);

/**
 * @method widget_on_keyup
 * 处理key up事件。
 * @param {widget_t*} widget 控件对象。
 * @param {key_event_t*} e 事件对象。
 *
 * @return {ret_t} 返回RET_OK表示成功，否则表示失败。
 */
ret_t widget_on_keyup(widget_t* widget, key_event_t* e);

/**
 * @method widget_set_text_with_double
 * 设置控件的文本。
 * @param {widget_t*} widget 控件对象。
 * @param {const char*} format 格式。
 * @param {double} value 值。
 * 
 * @return {ret_t} 返回RET_OK表示成功，否则表示失败。
 */
ret_t widget_set_text_with_double(widget_t* widget, const char* format, double value);

/**
 * @method widget_draw_arc_at_center
 * 以控件中心为中心绘制圆弧。
 * 
 * @param {widget_t*} widget 控件对象。
 * @param {canvas_t*} c 画布对象。
 * @param {bool_t} bg 是否是背景。
 * @param {double} line_width 线宽。
 * @param {double} start_angle 开始角度。
 * @param {double} end_angle 结束角度。
 * @param {bool_t} counter_clock_wise 是否是逆时针。
 * @param {const char*} line_cap 线帽。
 * @param {double} r 半径。
 * 
 * @return {ret_t} 返回RET_OK表示成功，否则表示失败。
 */
ret_t widget_draw_arc_at_center(widget_t* widget, canvas_t* c, bool_t bg, double line_width,
                                double start_angle, double end_angle, bool_t counter_clock_wise,
                                const char* line_cap, double r);

const char* widget_get_bidi(widget_t* widget);
bool_t widget_get_shaping(widget_t* widget);
ret_t widget_get_offset(widget_t* widget, xy_t* out_x, xy_t* out_y);
ret_t widget_on_wheel(widget_t* widget, wheel_event_t* e);
ret_t widget_on_multi_gesture(widget_t* widget, multi_gesture_event_t* e);
ret_t widget_on_pointer_down(widget_t* widget, pointer_event_t* e);
ret_t widget_on_pointer_move(widget_t* widget, pointer_event_t* e);
ret_t widget_on_pointer_up(widget_t* widget, pointer_event_t* e);
ret_t widget_on_context_menu(widget_t* widget, pointer_event_t* e);
bool_t widget_is_focusable(widget_t* widget);
ret_t widget_destroy_sync(widget_t* widget);
ret_t widget_dispatch_leave_event(widget_t* widget, pointer_event_t* e);
ret_t widget_dispatch_enter_event(widget_t* widget, pointer_event_t* e);
widget_t* widget_get_real_window_or_keyboard(widget_t* widget);

/* 调用这个函数，需要注意因为风格不同导致的脏矩形不同的问题 */
ret_t widget_reload_style_recursive(widget_t* widget);

#define WIDGET_EXEC_START_ANIMATOR "start_animator"
#define WIDGET_EXEC_STOP_ANIMATOR "stop_animator"
#define WIDGET_EXEC_PAUSE_ANIMATOR "pause_animator"
#define WIDGET_EXEC_DESTROY_ANIMATOR "destroy_animator"

#ifdef AW_VISPRO
#define WIDGET_CMD_SET_TEXT "set-text"
#define WIDGET_CMD_CLICK "click"
#define WIDGET_CMD_HIGHLIGHT "highlight"
#define WIDGET_CMD_CHECK "check"
#define WIDGET_CMD_SAVE_DATA "save-data"
#define WIDGET_CMD_LOAD_DATA "load-data"
#define WIDGET_CMD_SAVE_TO_FILE "save-to-file"
#define WIDGET_CMD_LOAD_FROM_FILE "load-from-file"
#define WIDGET_CMD_OPEN_WINDOW "open-window"
#define WIDGET_CMD_CLOSE_WINDOW "close-window"
#define WIDGET_CMD_CLEAR "clear"
#define WIDGET_CMD_APPEND "append"
#define WIDGET_CMD_BACKSPACE "backspace"
#define WIDGET_CMD_COPY "copy"
#define WIDGET_CMD_CUT "cut"
#define WIDGET_CMD_PASTE "paste"
#define WIDGET_CMD_SELECT_ALL "select-all"
#define WIDGET_PROP_ID "id"

/**
 * @method widget_can_exec
 * 判断控件是否可执行指定命令。
 * @annotation ["scriptable"]
 * @param {widget_t*} widget 控件对象。
 * @param {const char*} name 命令名。
 * @param {const char*} args 命令参数（独立字符串，可为 NULL）。
 *
 * @return {bool_t} 可执行返回 TRUE，否则返回 FALSE。
 */
bool_t widget_can_exec(widget_t* widget, const char* name, const char* args);

/**
 * @method widget_exec
 * 执行控件命令（丢弃结果）。
 * @annotation ["scriptable"]
 * @param {widget_t*} widget 控件对象。
 * @param {const char*} name 命令名。
 * @param {const char*} args 命令参数（独立字符串，可为 NULL）。
 *
 * @return {ret_t} 返回 RET_OK 表示成功，否则表示失败。
 */
ret_t widget_exec(widget_t* widget, const char* name, const char* args);

/**
 * @method widget_exec_ex
 * 执行控件命令并可写出结果。
 * @annotation ["scriptable"]
 * @param {widget_t*} widget 控件对象。
 * @param {const char*} name 命令名。
 * @param {const char*} args 命令参数（独立字符串，可为 NULL）。
 * @param {value_t*} result 结果；不可为 NULL。是否写入由注册的处理函数决定。
 *
 * @return {ret_t} 返回 RET_OK 表示成功，否则表示失败。
 */
ret_t widget_exec_ex(widget_t* widget, const char* name, const char* args, value_t* result);

/**
 * @method widget_register_cmds
 * 为某个控件类型注册命令处理函数对（aw-vispro）。
 *
 * 命令分发按 widget->vt 到父虚表的顺序，依据 vt->type 在注册表中查找处理函数；
 * 某层返回 FALSE / RET_NOT_IMPL 时继续查父类型。对同一 type 再次注册会整体替换。
 * can_exec 与 exec_ex 同时为 NULL 时，注销该 type 的注册。
 * type 指针须在注册有效期内保持有效（通常传 WIDGET_TYPE_* 常量，不拷贝）。
 * 应在初始化阶段调用；注册表无锁。
 *
 * @param {const char*} type 控件类型（如 WIDGET_TYPE_LABEL）。
 * @param {widget_can_exec_t} can_exec 判断命令是否可执行的函数，可为 NULL。
 * @param {widget_exec_ex_t} exec_ex 执行命令的函数，可为 NULL。
 *
 * @return {ret_t} 返回 RET_OK 表示成功，否则表示失败。
 */
ret_t widget_register_cmds(const char* type, widget_can_exec_t can_exec,
                           widget_exec_ex_t exec_ex);
#endif /*AW_VISPRO*/

/* private */
ret_t widget_stroke_border_rect_for_border_type(canvas_t* c, const rect_t* r, color_t bd,
                                                int32_t border, uint32_t border_width);
/* internal use */
/**
 * @method widget_init
 * 初始化控件。仅在子类控件构造函数中使用。
 *
 * > 请用widget\_create代替本函数。
 *
 * @param {widget_t*} widget widget对象。
 * @param {widget_t*} parent widget的父控件。
 * @param {const widget_vtable_t*} vt 虚表。
 * @param {xy_t}   x x坐标
 * @param {xy_t}   y y坐标
 * @param {wh_t}   w 宽度
 * @param {wh_t}   h 高度
 *
 * @return {widget_t*} widget对象本身。
 */
widget_t* widget_init(widget_t* widget, widget_t* parent, const widget_vtable_t* vt, xy_t x, xy_t y,
                      wh_t w, wh_t h);

ret_t widget_on_wheel_children(widget_t* widget, wheel_event_t* e);
rect_t widget_get_content_area_ex(widget_t* widget, int32_t default_margin);
ret_t widget_draw_image_with_region(widget_t* widget, canvas_t* c, bitmap_t* img,
                                    const char* region, const rect_t* dst,
                                    image_draw_type_t draw_type);

widget_t* widget_find_by_path(widget_t* widget, const char* path, bool_t recursive);

END_C_DECLS

#endif /*TK_WIDGET_H*/
