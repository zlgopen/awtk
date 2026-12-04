/**
 * File:   widget_cmd_ext.h
 * Author: aw-vispro
 * Brief:  Extended widget command registry + dispatch (AW_VISPRO).
 *
 * Copyright (c) 2026
 *
 */

#ifndef TK_WIDGET_CMD_EXT_H
#define TK_WIDGET_CMD_EXT_H

#include "base/widget.h"

#ifdef AW_VISPRO

BEGIN_C_DECLS

/*
 * The public registry/dispatch API (widget_register_cmds / widget_can_exec /
 * widget_exec / widget_exec_ex) is declared in base/widget.h. Command
 * implementations live outside AWTK and are injected via widget_register_cmds.
 *
 * The only command built into AWTK is the animator command table
 * (start/stop/pause/destroy animator), used as a dispatch fallback so that
 * PROP_EXEC keeps working when no registry handler claims the command.
 */

/**
 * @method widget_exec_builtin_can_exec
 * 判断 name 是否为 AWTK 内置命令（动画命令表）。
 * @param {const char*} name 命令名。
 * @return {bool_t} 是内置命令返回 TRUE，否则返回 FALSE。
 */
bool_t widget_exec_builtin_can_exec(const char* name);

/**
 * @method widget_exec_builtin
 * 执行 AWTK 内置命令（动画命令表）。
 * @param {widget_t*} widget 控件对象。
 * @param {const char*} name 命令名。
 * @param {const char*} args 命令参数。
 * @return {ret_t} 命中并执行返回其结果；非内置命令返回 RET_NOT_FOUND。
 */
ret_t widget_exec_builtin(widget_t* widget, const char* name, const char* args);

END_C_DECLS

#endif /*AW_VISPRO*/

#endif /*TK_WIDGET_CMD_EXT_H*/
