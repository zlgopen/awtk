/**
 * File:   widget_cmd_ext_test.cc
 * Author: aw-vispro
 * Brief:  Tests for the AW_VISPRO widget command registry and dispatch.
 *
 * Copyright (c) 2026
 *
 */

#include "awtk.h"
#include "base/window.h"
#include "ext_widgets/ext_widgets.h"
#include "gtest/gtest.h"
#include "widgets/button.h"
#include "widgets/label.h"

#ifndef AW_VISPRO
#error "AW_VISPRO must be enabled for this test"
#endif

namespace {

uint32_t s_pong_calls = 0;
uint32_t s_v1_calls = 0;
uint32_t s_v2_calls = 0;
uint32_t s_base_calls = 0;

bool_t fake_can_exec_ping(widget_t* widget, const char* name, const char* args) {
  (void)widget;
  (void)args;
  return name != NULL && tk_str_eq(name, "ping");
}

ret_t fake_exec_pong(widget_t* widget, const char* name, const char* args, value_t* result) {
  (void)widget;
  (void)args;
  if (name != NULL && tk_str_eq(name, "ping")) {
    s_pong_calls++;
    value_set_str(result, "pong");
    return RET_OK;
  }
  return RET_NOT_IMPL;
}

ret_t fake_exec_v1(widget_t* widget, const char* name, const char* args, value_t* result) {
  (void)widget;
  (void)args;
  (void)name;
  s_v1_calls++;
  value_set_str(result, "v1");
  return RET_OK;
}

ret_t fake_exec_v2(widget_t* widget, const char* name, const char* args, value_t* result) {
  (void)widget;
  (void)args;
  (void)name;
  s_v2_calls++;
  value_set_str(result, "v2");
  return RET_OK;
}

ret_t fake_exec_base(widget_t* widget, const char* name, const char* args, value_t* result) {
  (void)widget;
  (void)args;
  (void)name;
  s_base_calls++;
  value_set_str(result, "base");
  return RET_OK;
}

bool_t fake_can_exec_reject(widget_t* widget, const char* name, const char* args) {
  (void)widget;
  (void)name;
  (void)args;
  return FALSE;
}

ret_t fake_exec_reject(widget_t* widget, const char* name, const char* args, value_t* result) {
  (void)widget;
  (void)name;
  (void)args;
  (void)result;
  return RET_NOT_IMPL;
}

void clear_registry(const char* type) {
  widget_register_cmds(type, NULL, NULL);
}

}  // namespace

TEST(AwVisproWidgetCmd, register_and_dispatch) {
  s_pong_calls = 0;
  ASSERT_EQ(widget_register_cmds(WIDGET_TYPE_LABEL, fake_can_exec_ping, fake_exec_pong), RET_OK);

  widget_t* label = label_create(NULL, 0, 0, 40, 20);
  value_t result;
  value_set_str(&result, "init");

  ASSERT_TRUE(widget_can_exec(label, "ping", NULL));
  ASSERT_EQ(widget_exec_ex(label, "ping", NULL, &result), RET_OK);
  ASSERT_STREQ(value_str(&result), "pong");
  ASSERT_EQ(s_pong_calls, 1u);

  value_set_str(&result, "keep");
  ASSERT_FALSE(widget_can_exec(label, "no-such-cmd", NULL));
  ASSERT_EQ(widget_exec_ex(label, "no-such-cmd", NULL, &result), RET_NOT_IMPL);
  ASSERT_STREQ(value_str(&result), "keep");

  value_reset(&result);
  widget_destroy(label);
  clear_registry(WIDGET_TYPE_LABEL);
}

TEST(AwVisproWidgetCmd, later_register_overrides) {
  s_v1_calls = 0;
  s_v2_calls = 0;
  ASSERT_EQ(widget_register_cmds(WIDGET_TYPE_LABEL, fake_can_exec_ping, fake_exec_v1), RET_OK);
  ASSERT_EQ(widget_register_cmds(WIDGET_TYPE_LABEL, fake_can_exec_ping, fake_exec_v2), RET_OK);

  widget_t* label = label_create(NULL, 0, 0, 40, 20);
  value_t result;
  value_set_str(&result, "init");

  ASSERT_TRUE(widget_can_exec(label, "ping", NULL));
  ASSERT_EQ(widget_exec_ex(label, "ping", NULL, &result), RET_OK);
  ASSERT_STREQ(value_str(&result), "v2");
  ASSERT_EQ(s_v2_calls, 1u);
  ASSERT_EQ(s_v1_calls, 0u);

  value_reset(&result);
  widget_destroy(label);
  clear_registry(WIDGET_TYPE_LABEL);
}

TEST(AwVisproWidgetCmd, parent_type_fallback) {
  s_base_calls = 0;
  /* Register only for the base widget vtable type; a label has no own registration. */
  ASSERT_EQ(widget_register_cmds(WIDGET_TYPE_NONE, fake_can_exec_ping, fake_exec_base), RET_OK);

  widget_t* label = label_create(NULL, 0, 0, 40, 20);
  value_t result;
  value_set_str(&result, "init");

  ASSERT_TRUE(widget_can_exec(label, "ping", NULL));
  ASSERT_EQ(widget_exec_ex(label, "ping", NULL, &result), RET_OK);
  ASSERT_STREQ(value_str(&result), "base");
  ASSERT_EQ(s_base_calls, 1u);

  value_reset(&result);
  widget_destroy(label);
  clear_registry(WIDGET_TYPE_NONE);
}

TEST(AwVisproWidgetCmd, registered_child_rejects_falls_back_to_parent) {
  s_base_calls = 0;
  /* Child (label) IS registered but rejects "ping"; base accepts it. */
  ASSERT_EQ(widget_register_cmds(WIDGET_TYPE_LABEL, fake_can_exec_reject, fake_exec_reject), RET_OK);
  ASSERT_EQ(widget_register_cmds(WIDGET_TYPE_NONE, fake_can_exec_ping, fake_exec_base), RET_OK);

  widget_t* label = label_create(NULL, 0, 0, 40, 20);
  value_t result;
  value_set_str(&result, "init");

  ASSERT_TRUE(widget_can_exec(label, "ping", NULL));
  ASSERT_EQ(widget_exec_ex(label, "ping", NULL, &result), RET_OK);
  ASSERT_STREQ(value_str(&result), "base");
  ASSERT_EQ(s_base_calls, 1u);

  value_reset(&result);
  widget_destroy(label);
  clear_registry(WIDGET_TYPE_LABEL);
  clear_registry(WIDGET_TYPE_NONE);
}

TEST(AwVisproWidgetCmd, animator_builtins_available_without_registration) {
  widget_t* label = label_create(NULL, 0, 0, 40, 20);
  ASSERT_TRUE(widget_can_exec(label, WIDGET_EXEC_START_ANIMATOR, NULL));
  ASSERT_TRUE(widget_can_exec(label, WIDGET_EXEC_DESTROY_ANIMATOR, NULL));
  ret_t ret = widget_exec(label, WIDGET_EXEC_DESTROY_ANIMATOR, NULL);
  ASSERT_TRUE(ret == RET_OK || ret == RET_NOT_FOUND);
  widget_destroy(label);
}

TEST(AwVisproWidgetCmd, empty_registry_returns_not_impl) {
  widget_t* button = button_create(NULL, 0, 0, 40, 20);
  value_t result;
  value_set_str(&result, "keep");

  ASSERT_FALSE(widget_can_exec(button, "ping", NULL));
  ASSERT_EQ(widget_exec_ex(button, "ping", NULL, &result), RET_NOT_IMPL);
  ASSERT_STREQ(value_str(&result), "keep");

  value_reset(&result);
  widget_destroy(button);
}

TEST(AwVisproWidgetCmd, exec_ex_rejects_null_result) {
  widget_register_cmds(WIDGET_TYPE_LABEL, fake_can_exec_ping, fake_exec_pong);
  widget_t* label = label_create(NULL, 0, 0, 40, 20);
  ASSERT_EQ(widget_exec_ex(label, "ping", NULL, NULL), RET_BAD_PARAMS);
  widget_destroy(label);
  clear_registry(WIDGET_TYPE_LABEL);
}

TEST(AwVisproWidgetCmd, widget_exec_discards_result) {
  s_pong_calls = 0;
  widget_register_cmds(WIDGET_TYPE_LABEL, fake_can_exec_ping, fake_exec_pong);
  widget_t* label = label_create(NULL, 0, 0, 40, 20);
  ASSERT_EQ(widget_exec(label, "ping", NULL), RET_OK);
  ASSERT_EQ(s_pong_calls, 1u);
  widget_destroy(label);
  clear_registry(WIDGET_TYPE_LABEL);
}

GTEST_API_ int main(int argc, char** argv) {
  testing::InitGoogleTest(&argc, argv);
  if (tk_init(0, 0, APP_CONSOLE, NULL, "./") != RET_OK) {
    return 1;
  }
  tk_ext_widgets_init();
  widget_resize(window_manager(), 1024, 800);
  int ret = RUN_ALL_TESTS();
  tk_deinit_internal();
  return ret;
}
