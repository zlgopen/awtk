#include "debugger/debugger_fscript.h"
#include "debugger/debugger_global.h"
#include "debugger/debugger_server.h"
#include "debugger/debugger_message.h"
#include "debugger/debugger_server_tcp.h"
#include "debugger/debugger_client_tcp.h"

#include "tkc/fscript.h"
#include "tkc/thread.h"
#include "tkc/async.h"
#include "tkc/object_default.h"
#include "gtest/gtest.h"

#define DEBUGGER_TEST_WAIT_TIMEOUT_MS 5000
#define DEBUGGER_TEST_WAIT_SLICE_MS 20

static void* fscript_thread_entry(void* args) {
  value_t v;
  fscript_t* fscript = (fscript_t*)args;
  fscript_exec(fscript, &v);
  fscript_destroy(fscript);

  return NULL;
}

typedef struct _debugger_test_events_t {
  str_t str;
  uint32_t breaked_count;
  bool_t completed;
} debugger_test_events_t;

static void debugger_test_events_init(debugger_test_events_t* events) {
  memset(events, 0x00, sizeof(*events));
  str_init(&(events->str), 100);
}

static void debugger_test_events_reset(debugger_test_events_t* events) {
  str_reset(&(events->str));
}

static ret_t on_debugger_client_event(void* ctx, event_t* e) {
  debugger_test_events_t* events = (debugger_test_events_t*)ctx;
  str_t* str = &(events->str);
  switch (e->type) {
    case DEBUGGER_RESP_MSG_BREAKED: {
      debugger_breaked_event_t* event = debugger_breaked_event_cast(e);
      events->breaked_count++;
      str_append(str, "breaked");
      str_append(str, "(");
      str_append_int(str, event->line);
      str_append(str, ")");
      break;
    }
    case DEBUGGER_RESP_MSG_LOG: {
      debugger_log_event_t* event = debugger_log_event_cast(e);
      if (event->line >= 0) {
        str_append(str, "log");
        str_append(str, "(");
        str_append_int(str, event->line);
        str_append(str, ",\"");
        str_append(str, event->message);
        str_append(str, "\")");
      }
      break;
    }
    case DEBUGGER_RESP_MSG_ERROR: {
      debugger_error_event_t* event = debugger_error_event_cast(e);
      str_append(str, "error");
      str_append(str, "(");
      str_append_int(str, event->line);
      str_append(str, ",\"");
      str_append(str, event->message);
      str_append(str, "\")");
      break;
    }
    case DEBUGGER_RESP_MSG_COMPLETED: {
      events->completed = TRUE;
      str_append(str, "completed()");
    }
    default:
      break;
  }

  return RET_OK;
}

static bool_t debugger_test_client_completed(debugger_t* client, debugger_test_events_t* events) {
  debugger_client_t* c = NULL;
  if (events != NULL && events->completed) {
    return TRUE;
  }
  return_value_if_fail(client != NULL, FALSE);

  if (debugger_get_state(client) == DEBUGGER_PROGRAM_STATE_TERMINATED) {
    return TRUE;
  }

  c = debugger_client_cast(client);
  return c != NULL && c->program_completed;
}

static bool_t debugger_test_wait_until_paused(debugger_t* client, debugger_test_events_t* events,
                                              uint32_t prev_breaked_count, uint32_t timeout_ms) {
  uint32_t waited = 0;
  return_value_if_fail(client != NULL && events != NULL, FALSE);

  while (waited <= timeout_ms) {
    uint32_t num = 0;
    if (events->breaked_count > prev_breaked_count) {
      return TRUE;
    }
    if (debugger_test_client_completed(client, events)) {
      return FALSE;
    }
    debugger_dispatch_messages(client, DEBUGGER_TEST_WAIT_SLICE_MS, &num);
    waited += DEBUGGER_TEST_WAIT_SLICE_MS;
  }

  return events->breaked_count > prev_breaked_count;
}

static bool_t debugger_test_wait_until_completed(debugger_t* client, debugger_test_events_t* events,
                                                 uint32_t timeout_ms) {
  uint32_t waited = 0;
  return_value_if_fail(client != NULL, FALSE);

  while (waited <= timeout_ms) {
    uint32_t num = 0;
    if (debugger_test_client_completed(client, events)) {
      return TRUE;
    }
    debugger_dispatch_messages(client, DEBUGGER_TEST_WAIT_SLICE_MS, &num);
    waited += DEBUGGER_TEST_WAIT_SLICE_MS;
  }

  return debugger_test_client_completed(client, events);
}

#define DEBUGGER_TEST_WAIT_PAUSED(guard, events, prev_breaked_count)                         \
  ASSERT_EQ(debugger_test_wait_until_paused((guard).client, &(events), (prev_breaked_count), \
                                            DEBUGGER_TEST_WAIT_TIMEOUT_MS),                \
            TRUE)

#define DEBUGGER_TEST_STEP_AND_WAIT(guard, events, expr)                  \
  do {                                                                    \
    uint32_t prev_breaked_count = (events).breaked_count;                 \
    ASSERT_EQ((expr), RET_OK);                                            \
    DEBUGGER_TEST_WAIT_PAUSED(guard, events, prev_breaked_count);         \
  } while (0)

struct DebuggerRuntimeGuard {
  bool_t global_inited;
  bool_t async_inited;
  bool_t server_inited;
  debugger_t* client;
  tk_thread_t* thread;
  tk_object_t* obj;
  fscript_t* fscript;
  bool_t thread_started;

  DebuggerRuntimeGuard()
      : global_inited(FALSE),
        async_inited(FALSE),
        server_inited(FALSE),
        client(NULL),
        thread(NULL),
        obj(NULL),
        fscript(NULL),
        thread_started(FALSE) {
  }

  void init_global() {
    debugger_global_init();
    global_inited = TRUE;
  }

  void init_async() {
    async_call_init();
    async_inited = TRUE;
  }

  void init_server() {
    debugger_server_tcp_init(DEBUGGER_TCP_PORT);
    server_inited = TRUE;
  }

  debugger_t* connect_client() {
    client = debugger_client_tcp_create("localhost", DEBUGGER_TCP_PORT);
    return client;
  }

  void listen_events(debugger_test_events_t* events) {
    emitter_on(EMITTER(client), DEBUGGER_RESP_MSG_BREAKED, on_debugger_client_event, events);
    emitter_on(EMITTER(client), DEBUGGER_RESP_MSG_LOG, on_debugger_client_event, events);
    emitter_on(EMITTER(client), DEBUGGER_RESP_MSG_ERROR, on_debugger_client_event, events);
    emitter_on(EMITTER(client), DEBUGGER_RESP_MSG_COMPLETED, on_debugger_client_event, events);
  }

  void start_server() {
    debugger_server_tcp_start();
  }

  void start_thread() {
    if (thread != NULL) {
      tk_thread_start(thread);
      thread_started = TRUE;
    }
  }

  ~DebuggerRuntimeGuard() {
    if (client != NULL) {
      uint32_t num = 0;
      debugger_dispatch_messages(client, 10, &num);
      if (!debugger_test_client_completed(client, NULL)) {
        /* 清除断点会唤醒仍处于暂停的脚本，避免 join 一直等待。 */
        debugger_clear_break_points(client);
        debugger_test_wait_until_completed(client, NULL, 1000);
        if (!debugger_test_client_completed(client, NULL) &&
            debugger_is_paused_or_running(client)) {
          debugger_stop(client);
          debugger_test_wait_until_completed(client, NULL, 1000);
        }
      }
      TK_OBJECT_UNREF(client);
      client = NULL;
    }

    if (thread != NULL) {
      if (thread_started) {
        tk_thread_join(thread);
      }
      tk_thread_destroy(thread);
      thread = NULL;
      fscript = NULL;
    } else if (fscript != NULL) {
      fscript_destroy(fscript);
      fscript = NULL;
    }

    if (obj != NULL) {
      TK_OBJECT_UNREF(obj);
    }

    if (server_inited) {
      debugger_server_tcp_deinit();
    }
    if (async_inited) {
      async_call_deinit();
    }
    if (global_inited) {
      debugger_global_deinit();
    }
  }
};

TEST(Debugger, start_line1) {
  const char* code =
      "//hello\n"
      "function foo(a, b) {\n"
      " return a + b;\n"
      "}\n"
      "print(foo(1, 2))\n"
      "//code_id(\"85e86311e2d595c65b745d8143b6085efe819c354584742f72aeacd3336a0a5e\")";
  tk_object_t* obj = object_default_create();
  fscript_t* fscript = fscript_create(obj, code);
  ASSERT_EQ(debugger_fscript_get_start_line(fscript), 4);
  fscript_destroy(fscript);

  TK_OBJECT_UNREF(obj);
}

TEST(Debugger, start_line2) {
  const char* code =
      "\n"
      "function foo(a, b) {\n"
      " return a + b;\n"
      "}\n"
      "print(foo(1, 2))\n"
      "//code_id(\"85e86311e2d595c65b745d8143b6085efe819c354584742f72aeacd3336a0a5e\")";
  tk_object_t* obj = object_default_create();
  fscript_t* fscript = fscript_create(obj, code);
  ASSERT_EQ(debugger_fscript_get_start_line(fscript), 4);
  fscript_destroy(fscript);

  TK_OBJECT_UNREF(obj);
}

TEST(Debugger, launch) {
  const char* code =
      "var i = 0\n"
      "for(i = 0; i < 10; i=i+1) {\n"
      "  print(i)\n"
      "}\n"
      "print(i)\n"
      "//code_id(\"85e86311e2d595c65b745d8143b6085efe819c354584742f72aeacd3336a0a5e\")";
  debugger_test_events_t events;
  DebuggerRuntimeGuard guard;
  debugger_test_events_init(&events);
  guard.init_global();
  guard.init_async();
  guard.init_server();
  ASSERT_EQ(guard.connect_client() != NULL, TRUE);
  guard.listen_events(&events);
  guard.start_server();

  binary_data_t code_data;
  code_data.data = (uint8_t*)code;
  code_data.size = strlen(code) + 1;
  ASSERT_EQ(debugger_launch(guard.client, DEBUGGER_LANG_FSCRIPT, &code_data), RET_OK);
  ASSERT_EQ(debugger_set_break_point(guard.client, 0), RET_OK);
  DEBUGGER_TEST_WAIT_PAUSED(guard, events, 0);

  tk_object_t* ret_obj = debugger_get_callstack(guard.client);
  ASSERT_EQ(ret_obj != NULL, true);
  ASSERT_EQ(tk_object_get_prop_uint32(ret_obj, DEBUGGER_CALLSTACK_NODE_NAME ".#size", 0), 1u);
  ASSERT_STREQ(tk_object_get_prop_str(ret_obj, DEBUGGER_CALLSTACK_NODE_NAME ".[0].name"), "<root>");
  TK_OBJECT_UNREF(ret_obj);

  DEBUGGER_TEST_STEP_AND_WAIT(guard, events, debugger_step_over(guard.client));

  DEBUGGER_TEST_STEP_AND_WAIT(guard, events, debugger_step_over(guard.client));

  DEBUGGER_TEST_STEP_AND_WAIT(guard, events, debugger_step_over(guard.client));

  DEBUGGER_TEST_STEP_AND_WAIT(guard, events, debugger_step_over(guard.client));

  DEBUGGER_TEST_STEP_AND_WAIT(guard, events, debugger_step_over(guard.client));

  ASSERT_EQ(debugger_continue(guard.client), RET_OK);

  debugger_client_wait_for_completed(guard.client);
  ASSERT_STREQ(events.str.str,
               "breaked(0)breaked(1)breaked(2)log(2,\"0\")breaked(1)breaked(2)log(2,\"1\")breaked("
               "1)log(2,\"2\")log(2,\"3\")log(2,\"4\")log(2,\"5\")log(2,\"6\")log(2,\"7\")log(2,"
               "\"8\")log(2,\"9\")log(4,\"10\")completed()");
  debugger_test_events_reset(&events);
}

#if 1
TEST(Debugger, step_over) {
  const char* code =
      "var i = 0\n"
      "for(i = 0; i < 10; i=i+1) {\n"
      "  print(i)\n"
      "}\n"
      "print(i)\n"
      "//code_id(\"85e86311e2d595c65b745d8143b6085efe819c354584742f72aeacd3336a0a5e\")";
  debugger_test_events_t events;
  DebuggerRuntimeGuard guard;
  debugger_test_events_init(&events);
  guard.init_global();

  guard.obj = object_default_create();
  guard.fscript = fscript_create(guard.obj, code);
  guard.thread = tk_thread_create(fscript_thread_entry, guard.fscript);

  guard.init_server();
  ASSERT_EQ(guard.connect_client() != NULL, TRUE);
  guard.listen_events(&events);
  guard.start_server();
  ASSERT_EQ(debugger_attach(guard.client, DEBUGGER_LANG_FSCRIPT, guard.fscript->code_id), RET_OK);
  ASSERT_EQ(debugger_set_break_point(guard.client, 0), RET_OK);

  guard.start_thread();
  DEBUGGER_TEST_WAIT_PAUSED(guard, events, 0);

  tk_object_t* ret_obj = debugger_get_callstack(guard.client);
  ASSERT_EQ(ret_obj != NULL, true);
  ASSERT_EQ(tk_object_get_prop_uint32(ret_obj, DEBUGGER_CALLSTACK_NODE_NAME ".#size", 0), 1u);
  ASSERT_STREQ(tk_object_get_prop_str(ret_obj, DEBUGGER_CALLSTACK_NODE_NAME ".[0].name"), "<root>");
  TK_OBJECT_UNREF(ret_obj);

  DEBUGGER_TEST_STEP_AND_WAIT(guard, events, debugger_step_over(guard.client));

  DEBUGGER_TEST_STEP_AND_WAIT(guard, events, debugger_step_over(guard.client));

  DEBUGGER_TEST_STEP_AND_WAIT(guard, events, debugger_step_over(guard.client));

  DEBUGGER_TEST_STEP_AND_WAIT(guard, events, debugger_step_over(guard.client));

  DEBUGGER_TEST_STEP_AND_WAIT(guard, events, debugger_step_over(guard.client));

  ASSERT_EQ(debugger_continue(guard.client), RET_OK);

  debugger_client_wait_for_completed(guard.client);
  ASSERT_STREQ(events.str.str,
               "breaked(0)breaked(1)breaked(2)log(2,\"0\")breaked(1)breaked(2)log(2,\"1\")breaked("
               "1)log(2,\"2\")log(2,\"3\")log(2,\"4\")log(2,\"5\")log(2,\"6\")log(2,\"7\")log(2,"
               "\"8\")log(2,\"9\")log(4,\"10\")completed()");
  debugger_test_events_reset(&events);
}

TEST(Debugger, get_debuggers) {
  const char* code =
      "function foo(a, b) {\nreturn a + b;\n}\nc=foo(1, 2)\nprint(c)\n//"
      "code_id(\"85e86311e2d595c65b745d8143b6085efe819c354584742f72aeacd3336a0a5e\")";
  debugger_test_events_t events;
  DebuggerRuntimeGuard guard;
  debugger_test_events_init(&events);
  guard.init_global();

  guard.obj = object_default_create();
  guard.fscript = fscript_create(guard.obj, code);
  guard.thread = tk_thread_create(fscript_thread_entry, guard.fscript);

  guard.init_server();
  ASSERT_EQ(guard.connect_client() != NULL, TRUE);
  guard.listen_events(&events);
  guard.start_server();
  ASSERT_EQ(debugger_attach(guard.client, DEBUGGER_LANG_FSCRIPT, guard.fscript->code_id), RET_OK);
  ASSERT_EQ(debugger_set_break_point(guard.client, 1), RET_OK);
  ASSERT_EQ(debugger_set_break_point(guard.client, 2), RET_OK);
  ASSERT_EQ(debugger_set_break_point(guard.client, 3), RET_OK);

  guard.start_thread();
  DEBUGGER_TEST_WAIT_PAUSED(guard, events, 0);

  binary_data_t data = {0, NULL};
  ASSERT_EQ(debugger_get_debuggers(guard.client, &data), RET_OK);
  ASSERT_STREQ((char*)(data.data),
               "85e86311e2d595c65b745d8143b6085efe819c354584742f72aeacd3336a0a5e\n");
  ASSERT_EQ(debugger_get_break_points(guard.client, &data), RET_OK);
  ASSERT_STREQ((char*)(data.data), "1\n2\n3\n");

  ASSERT_EQ(debugger_clear_break_points(guard.client), RET_OK);
  debugger_client_wait_for_completed(guard.client);
  debugger_test_events_reset(&events);
}

TEST(Debugger, callstack1) {
  const char* code =
      "function foo(a, b) {\nreturn a + b;\n}\nc=foo(1, 2)\nprint(c)\n//"
      "code_id(\"85e86311e2d595c65b745d8143b6085efe819c354584742f72aeacd3336a0a5e\")";
  debugger_test_events_t events;
  DebuggerRuntimeGuard guard;
  debugger_test_events_init(&events);
  guard.init_global();

  guard.obj = object_default_create();
  guard.fscript = fscript_create(guard.obj, code);
  guard.thread = tk_thread_create(fscript_thread_entry, guard.fscript);

  guard.init_server();
  ASSERT_EQ(guard.connect_client() != NULL, TRUE);
  guard.listen_events(&events);
  guard.start_server();
  ASSERT_EQ(debugger_attach(guard.client, DEBUGGER_LANG_FSCRIPT, guard.fscript->code_id), RET_OK);
  ASSERT_EQ(debugger_set_break_point(guard.client, 1), RET_OK);

  guard.start_thread();
  DEBUGGER_TEST_WAIT_PAUSED(guard, events, 0);

  tk_object_t* ret_obj = debugger_get_callstack(guard.client);
  ASSERT_EQ(ret_obj != NULL, true);
  ASSERT_EQ(tk_object_get_prop_uint32(ret_obj, DEBUGGER_CALLSTACK_NODE_NAME ".#size", 0), 2u);
  ASSERT_STREQ(tk_object_get_prop_str(ret_obj, DEBUGGER_CALLSTACK_NODE_NAME ".[0].name"), "foo");
  ASSERT_STREQ(tk_object_get_prop_str(ret_obj, DEBUGGER_CALLSTACK_NODE_NAME ".[1].name"), "<root>");
  TK_OBJECT_UNREF(ret_obj);

  tk_object_t* local = debugger_get_local(guard.client, 0);
  ASSERT_EQ(tk_object_get_prop_int(local, "body.variables.[0].value", 0), 1);
  ASSERT_EQ(tk_object_get_prop_int(local, "body.variables.[1].value", 0), 2);
  TK_OBJECT_UNREF(local);

  local = debugger_get_local(guard.client, 1);
  ASSERT_EQ(local != NULL, true);
  TK_OBJECT_UNREF(local);

  ASSERT_EQ(debugger_clear_break_points(guard.client), RET_OK);

  debugger_client_wait_for_completed(guard.client);
  ASSERT_STREQ(events.str.str, "breaked(1)log(4,\"3\")completed()");
  debugger_test_events_reset(&events);
}

TEST(Debugger, callstack2) {
  const char* code =
      "var c = 123\n"
      "function bar(a, b) {\n"
      "  var c = a + b\n"
      "  return c\n"
      "}\n"
      "function foo(a, b) {\n"
      "  return bar(2*a, 2*b)\n"
      "}\n"
      "c = foo(100, 200)\n"
      "print(c)\n"
      "//code_id(\"85e86311e2d595c65b745d8143b6085efe819c354584742f72aeacd3336a0a5e\")";
  debugger_test_events_t events;
  DebuggerRuntimeGuard guard;
  debugger_test_events_init(&events);
  guard.init_global();

  guard.obj = object_default_create();
  guard.fscript = fscript_create(guard.obj, code);
  guard.thread = tk_thread_create(fscript_thread_entry, guard.fscript);

  guard.init_server();
  ASSERT_EQ(guard.connect_client() != NULL, TRUE);
  guard.listen_events(&events);
  guard.start_server();
  ASSERT_EQ(debugger_attach(guard.client, DEBUGGER_LANG_FSCRIPT, guard.fscript->code_id), RET_OK);
  ASSERT_EQ(debugger_set_break_point(guard.client, 2), RET_OK);

  guard.start_thread();
  DEBUGGER_TEST_WAIT_PAUSED(guard, events, 0);

  tk_object_t* ret_obj = debugger_get_callstack(guard.client);
  ASSERT_EQ(ret_obj != NULL, true);
  ASSERT_EQ(tk_object_get_prop_uint32(ret_obj, DEBUGGER_CALLSTACK_NODE_NAME ".#size", 0), 3u);
  ASSERT_STREQ(tk_object_get_prop_str(ret_obj, DEBUGGER_CALLSTACK_NODE_NAME ".[0].name"), "bar");
  ASSERT_STREQ(tk_object_get_prop_str(ret_obj, DEBUGGER_CALLSTACK_NODE_NAME ".[1].name"), "foo");
  ASSERT_STREQ(tk_object_get_prop_str(ret_obj, DEBUGGER_CALLSTACK_NODE_NAME ".[2].name"), "<root>");
  TK_OBJECT_UNREF(ret_obj);

  tk_object_t* local = debugger_get_local(guard.client, 0);
  ASSERT_EQ(tk_object_get_prop_int(local, "body.variables.[0].value", 0), 200);
  ASSERT_EQ(tk_object_get_prop_int(local, "body.variables.[1].value", 0), 400);
  TK_OBJECT_UNREF(local);

  local = debugger_get_local(guard.client, 1);
  ASSERT_EQ(tk_object_get_prop_int(local, "body.variables.[0].value", 0), 100);
  ASSERT_EQ(tk_object_get_prop_int(local, "body.variables.[1].value", 0), 200);
  TK_OBJECT_UNREF(local);

  local = debugger_get_local(guard.client, 2);
  //ASSERT_EQ(tk_object_get_prop_int(local, "body.variables.[2].value", 0), 123);
  TK_OBJECT_UNREF(local);

  ASSERT_EQ(debugger_continue(guard.client), RET_OK);

  debugger_client_wait_for_completed(guard.client);
  ASSERT_STREQ(events.str.str, "breaked(2)log(9,\"600.000000\")completed()");
  debugger_test_events_reset(&events);
}

TEST(Debugger, break_point) {
  const char* code =
      "function foo(a, b){\n"
      "define_param(\"a\")\n"
      "define_param(\"b\")\n"
      "return ((a + b))\n"
      "}\n"
      "foo(123, 456)\n"
      "foo(123, 456)\n"
      "foo(123, 456)\n"
      "//code_id(\"944676fc958f236e51adb1f1ae1b799350201b00b7e81219e7a41b5fae5f8aa8\")";
  debugger_test_events_t events;
  DebuggerRuntimeGuard guard;
  debugger_test_events_init(&events);
  guard.init_global();

  guard.obj = object_default_create();
  guard.fscript = fscript_create(guard.obj, code);
  guard.thread = tk_thread_create(fscript_thread_entry, guard.fscript);

  guard.init_server();
  ASSERT_EQ(guard.connect_client() != NULL, TRUE);
  guard.listen_events(&events);
  guard.start_server();
  ASSERT_EQ(debugger_attach(guard.client, DEBUGGER_LANG_FSCRIPT, guard.fscript->code_id), RET_OK);
  ASSERT_EQ(debugger_set_break_point(guard.client, 3), RET_OK);

  guard.start_thread();
  DEBUGGER_TEST_WAIT_PAUSED(guard, events, 0);

  DEBUGGER_TEST_STEP_AND_WAIT(guard, events, debugger_continue(guard.client));
  DEBUGGER_TEST_STEP_AND_WAIT(guard, events, debugger_continue(guard.client));
  ASSERT_EQ(debugger_continue(guard.client), RET_OK);
  ASSERT_EQ(debugger_test_wait_until_completed(guard.client, &events, DEBUGGER_TEST_WAIT_TIMEOUT_MS),
            TRUE);

  ASSERT_NE(debugger_continue(guard.client), RET_OK);

  debugger_client_wait_for_completed(guard.client);
  ASSERT_STREQ(events.str.str, "breaked(3)breaked(3)breaked(3)completed()");
  debugger_test_events_reset(&events);
}

TEST(Debugger, step_in) {
  const char* code =
      "var c = 123\n"
      "function bar(a, b) {\n"
      "  var c = a + b\n"
      "  return c\n"
      "}\n"
      "function foo(a, b) {\n"
      "  return bar(2*a, 2*b)\n"
      "}\n"
      "c = foo(100, 200)\n"
      "print(c)\n"
      "//code_id(\"85e86311e2d595c65b745d8143b6085efe819c354584742f72aeacd3336a0a5e\")";
  debugger_test_events_t events;
  DebuggerRuntimeGuard guard;
  debugger_test_events_init(&events);
  guard.init_global();

  guard.obj = object_default_create();
  guard.fscript = fscript_create(guard.obj, code);
  guard.thread = tk_thread_create(fscript_thread_entry, guard.fscript);

  guard.init_server();
  ASSERT_EQ(guard.connect_client() != NULL, TRUE);
  guard.listen_events(&events);
  guard.start_server();
  ASSERT_EQ(debugger_attach(guard.client, DEBUGGER_LANG_FSCRIPT, guard.fscript->code_id), RET_OK);
  ASSERT_EQ(debugger_set_break_point(guard.client, 8), RET_OK);

  guard.start_thread();
  DEBUGGER_TEST_WAIT_PAUSED(guard, events, 0);

  tk_object_t* ret_obj = debugger_get_callstack(guard.client);
  ASSERT_EQ(ret_obj != NULL, true);
  ASSERT_EQ(tk_object_get_prop_uint32(ret_obj, DEBUGGER_CALLSTACK_NODE_NAME ".#size", 0), 1u);
  ASSERT_STREQ(tk_object_get_prop_str(ret_obj, DEBUGGER_CALLSTACK_NODE_NAME ".[0].name"), "<root>");

  tk_object_t* local = NULL;

  DEBUGGER_TEST_STEP_AND_WAIT(guard, events, debugger_step_in(guard.client));

  ret_obj = debugger_get_callstack(guard.client);
  ASSERT_EQ(ret_obj != NULL, true);
  ASSERT_EQ(tk_object_get_prop_uint32(ret_obj, DEBUGGER_CALLSTACK_NODE_NAME ".#size", 0), 2u);
  ASSERT_STREQ(tk_object_get_prop_str(ret_obj, DEBUGGER_CALLSTACK_NODE_NAME ".[0].name"), "foo");
  ASSERT_STREQ(tk_object_get_prop_str(ret_obj, DEBUGGER_CALLSTACK_NODE_NAME ".[1].name"), "<root>");
  TK_OBJECT_UNREF(ret_obj);

  local = debugger_get_local(guard.client, 0);
  ASSERT_EQ(tk_object_get_prop_int(local, "body.variables.[0].value", 0), 100);
  ASSERT_EQ(tk_object_get_prop_int(local, "body.variables.[1].value", 0), 200);
  TK_OBJECT_UNREF(local);

  DEBUGGER_TEST_STEP_AND_WAIT(guard, events, debugger_step_in(guard.client));
  ret_obj = debugger_get_callstack(guard.client);
  ASSERT_EQ(ret_obj != NULL, true);
  ASSERT_EQ(tk_object_get_prop_uint32(ret_obj, DEBUGGER_CALLSTACK_NODE_NAME ".#size", 0), 3u);
  ASSERT_STREQ(tk_object_get_prop_str(ret_obj, DEBUGGER_CALLSTACK_NODE_NAME ".[0].name"), "bar");
  ASSERT_STREQ(tk_object_get_prop_str(ret_obj, DEBUGGER_CALLSTACK_NODE_NAME ".[1].name"), "foo");
  ASSERT_STREQ(tk_object_get_prop_str(ret_obj, DEBUGGER_CALLSTACK_NODE_NAME ".[2].name"), "<root>");
  TK_OBJECT_UNREF(ret_obj);

  local = debugger_get_local(guard.client, 0);
  ASSERT_EQ(tk_object_get_prop_int(local, "body.variables.[0].value", 0), 200);
  ASSERT_EQ(tk_object_get_prop_int(local, "body.variables.[1].value", 0), 400);
  TK_OBJECT_UNREF(local);

  DEBUGGER_TEST_STEP_AND_WAIT(guard, events, debugger_step_out(guard.client));

  ret_obj = debugger_get_callstack(guard.client);
  ASSERT_EQ(ret_obj != NULL, true);
  ASSERT_EQ(tk_object_get_prop_uint32(ret_obj, DEBUGGER_CALLSTACK_NODE_NAME ".#size", 0), 2u);
  ASSERT_STREQ(tk_object_get_prop_str(ret_obj, DEBUGGER_CALLSTACK_NODE_NAME ".[0].name"), "foo");
  ASSERT_STREQ(tk_object_get_prop_str(ret_obj, DEBUGGER_CALLSTACK_NODE_NAME ".[1].name"), "<root>");
  TK_OBJECT_UNREF(ret_obj);

  DEBUGGER_TEST_STEP_AND_WAIT(guard, events, debugger_step_out(guard.client));
  ret_obj = debugger_get_callstack(guard.client);
  ASSERT_EQ(ret_obj != NULL, true);
  ASSERT_EQ(tk_object_get_prop_uint32(ret_obj, DEBUGGER_CALLSTACK_NODE_NAME ".#size", 0), 1u);
  ASSERT_STREQ(tk_object_get_prop_str(ret_obj, DEBUGGER_CALLSTACK_NODE_NAME ".[0].name"), "<root>");
  TK_OBJECT_UNREF(ret_obj);

  ASSERT_EQ(debugger_continue(guard.client), RET_OK);

  debugger_client_wait_for_completed(guard.client);
  ASSERT_STREQ(
      events.str.str,
      "breaked(8)breaked(6)breaked(2)breaked(6)breaked(8)log(9,\"600.000000\")completed()");
  debugger_test_events_reset(&events);
}

TEST(Debugger, step_loop_over) {
  const char* code =
      "var i = 0\n"
      "for(i = 0; i < 10; i=i+1) {\n"
      "  print(i)\n"
      "}\n"
      "print(i)\n"
      "//code_id(\"85e86311e2d595c65b745d8143b6085efe819c354584742f72aeacd3336a0a5e\")";
  debugger_test_events_t events;
  DebuggerRuntimeGuard guard;
  debugger_test_events_init(&events);
  guard.init_global();

  guard.obj = object_default_create();
  guard.fscript = fscript_create(guard.obj, code);
  guard.thread = tk_thread_create(fscript_thread_entry, guard.fscript);

  guard.init_server();
  ASSERT_EQ(guard.connect_client() != NULL, TRUE);
  guard.listen_events(&events);
  guard.start_server();
  ASSERT_EQ(debugger_attach(guard.client, DEBUGGER_LANG_FSCRIPT, guard.fscript->code_id), RET_OK);
  ASSERT_EQ(debugger_set_break_point(guard.client, 0), RET_OK);

  guard.start_thread();
  DEBUGGER_TEST_WAIT_PAUSED(guard, events, 0);

  tk_object_t* ret_obj = debugger_get_callstack(guard.client);
  ASSERT_EQ(ret_obj != NULL, true);
  ASSERT_EQ(tk_object_get_prop_uint32(ret_obj, DEBUGGER_CALLSTACK_NODE_NAME ".#size", 0), 1u);
  ASSERT_STREQ(tk_object_get_prop_str(ret_obj, DEBUGGER_CALLSTACK_NODE_NAME ".[0].name"), "<root>");
  TK_OBJECT_UNREF(ret_obj);

  DEBUGGER_TEST_STEP_AND_WAIT(guard, events, debugger_step_loop_over(guard.client));

  DEBUGGER_TEST_STEP_AND_WAIT(guard, events, debugger_step_loop_over(guard.client));

  for (uint32_t i = 0; i < 10; i++) {
    DEBUGGER_TEST_STEP_AND_WAIT(guard, events, debugger_step_loop_over(guard.client));
  }

  ASSERT_EQ(debugger_step_loop_over(guard.client), RET_OK);
  ASSERT_EQ(debugger_test_wait_until_completed(guard.client, &events, DEBUGGER_TEST_WAIT_TIMEOUT_MS),
            TRUE);

  debugger_client_wait_for_completed(guard.client);
  ASSERT_STREQ(events.str.str,
               "breaked(0)breaked(1)breaked(2)log(2,\"0\")breaked(2)log(2,\"1\")breaked(2)log(2,"
               "\"2\")breaked(2)log(2,\"3\")breaked(2)log("
               "2,\"4\")breaked(2)log(2,\"5\")breaked(2)log(2,\"6\")breaked(2)log(2,\"7\")breaked("
               "2)log(2,\"8\")breaked(2)log(2,\"9\")breaked(4)log("
               "4,\"10\")completed()");
  debugger_test_events_reset(&events);
}

TEST(Debugger, event1) {
  const char* code =
      "print(1)\nprint(2)\nprint(3)\n//"
      "code_id(\"85e86311e2d595c65b745d8143b6085efe819c354584742f72aeacd3336a0a5e\")";
  debugger_test_events_t events;
  DebuggerRuntimeGuard guard;
  debugger_test_events_init(&events);
  guard.init_global();

  guard.obj = object_default_create();
  guard.fscript = fscript_create(guard.obj, code);
  guard.thread = tk_thread_create(fscript_thread_entry, guard.fscript);

  guard.init_server();
  ASSERT_EQ(guard.connect_client() != NULL, TRUE);
  guard.listen_events(&events);
  guard.start_server();
  ASSERT_EQ(debugger_attach(guard.client, DEBUGGER_LANG_FSCRIPT, guard.fscript->code_id), RET_OK);
  ASSERT_EQ(debugger_set_break_point(guard.client, 0), RET_OK);

  guard.start_thread();
  DEBUGGER_TEST_WAIT_PAUSED(guard, events, 0);

  debugger_t* debugger = debugger_server_find_debugger(guard.fscript->code_id);
  ASSERT_EQ(debugger_is_paused(debugger), TRUE);

  uint32_t num;
  debugger_dispatch_messages(guard.client, 1, &num);
  ASSERT_EQ(debugger_is_paused(guard.client), TRUE);

  ASSERT_EQ(debugger_continue(guard.client), RET_OK);

  debugger_client_wait_for_completed(guard.client);
  ASSERT_STREQ(events.str.str, "breaked(0)log(0,\"1\")log(1,\"2\")log(2,\"3\")completed()");
  debugger_test_events_reset(&events);
}

TEST(Debugger, event2) {
  const char* code =
      "print(1)\nprint(2)\nprint(3)\n//"
      "code_id(\"85e86311e2d595c65b745d8143b6085efe819c354584742f72aeacd3336a0a5e\")";
  debugger_test_events_t events;
  DebuggerRuntimeGuard guard;
  debugger_test_events_init(&events);
  guard.init_global();

  guard.obj = object_default_create();
  guard.fscript = fscript_create(guard.obj, code);
  guard.thread = tk_thread_create(fscript_thread_entry, guard.fscript);

  guard.init_server();
  ASSERT_EQ(guard.connect_client() != NULL, TRUE);
  guard.listen_events(&events);
  guard.start_server();
  ASSERT_EQ(debugger_attach(guard.client, DEBUGGER_LANG_FSCRIPT, guard.fscript->code_id), RET_OK);
  ASSERT_EQ(debugger_set_break_point(guard.client, 2), RET_OK);

  guard.start_thread();
  DEBUGGER_TEST_WAIT_PAUSED(guard, events, 0);

  debugger_t* debugger = debugger_server_find_debugger(guard.fscript->code_id);
  ASSERT_EQ(debugger_is_paused(debugger), TRUE);

  ASSERT_EQ(debugger_continue(guard.client), RET_OK);

  debugger_client_wait_for_completed(guard.client);

  ASSERT_STREQ(events.str.str, "log(0,\"1\")log(1,\"2\")breaked(2)log(2,\"3\")completed()");
  debugger_test_events_reset(&events);
}

TEST(Debugger, basic) {
  const char* code =
      "print(1)\nprint(2)\nprint(3)\n//"
      "code_id(\"85e86311e2d595c65b745d8143b6085efe819c354584742f72aeacd3336a0a5e\")";
  debugger_test_events_t events;
  DebuggerRuntimeGuard guard;
  debugger_test_events_init(&events);
  guard.init_global();

  guard.obj = object_default_create();
  guard.fscript = fscript_create(guard.obj, code);
  guard.thread = tk_thread_create(fscript_thread_entry, guard.fscript);

  guard.init_server();
  ASSERT_EQ(guard.connect_client() != NULL, TRUE);
  guard.listen_events(&events);

  guard.start_server();
  ASSERT_EQ(debugger_attach(guard.client, DEBUGGER_LANG_FSCRIPT, guard.fscript->code_id), RET_OK);
  ASSERT_EQ(debugger_set_break_point(guard.client, 0), RET_OK);

  guard.start_thread();
  DEBUGGER_TEST_WAIT_PAUSED(guard, events, 0);

  debugger_t* debugger = debugger_server_find_debugger(guard.fscript->code_id);
  ASSERT_EQ(debugger_is_paused(debugger), TRUE);

  ASSERT_EQ(debugger_continue(guard.client), RET_OK);
  debugger_test_events_reset(&events);
}

TEST(Debugger, basic1) {
  const char* code =
      "print(1)\nprint(2)\nprint(3)\n//"
      "code_id(\"85e86311e2d595c65b745d8143b6085efe819c354584742f72aeacd3336a0a5e\")";
  debugger_test_events_t events;
  DebuggerRuntimeGuard guard;
  debugger_test_events_init(&events);
  guard.init_global();

  guard.obj = object_default_create();
  guard.fscript = fscript_create(guard.obj, code);
  guard.thread = tk_thread_create(fscript_thread_entry, guard.fscript);

  guard.init_server();
  ASSERT_EQ(guard.connect_client() != NULL, TRUE);
  guard.listen_events(&events);

  guard.start_server();
  ASSERT_EQ(debugger_attach(guard.client, DEBUGGER_LANG_FSCRIPT, guard.fscript->code_id), RET_OK);
  ASSERT_EQ(debugger_set_break_point(guard.client, 0), RET_OK);
  ASSERT_EQ(debugger_set_break_point(guard.client, 1), RET_OK);
  ASSERT_EQ(debugger_set_break_point(guard.client, 2), RET_OK);

  guard.start_thread();
  DEBUGGER_TEST_WAIT_PAUSED(guard, events, 0);

  DEBUGGER_TEST_STEP_AND_WAIT(guard, events, debugger_step_over(guard.client));
  DEBUGGER_TEST_STEP_AND_WAIT(guard, events, debugger_step_over(guard.client));
  ASSERT_EQ(debugger_remove_break_point(guard.client, 2), RET_OK);
  ASSERT_EQ(debugger_clear_break_points(guard.client), RET_OK);
  debugger_test_events_reset(&events);
}

TEST(Debugger, local) {
  const char* code =
      "var aaa=111\nvar bbb =222;\nvar "
      "ccc=\"abc\"\nprint(a);\n//"
      "code_id(\"85e86311e2d595c65b745d8143b6085efe819c354584742f72aeacd3336a0a5e\")";
  debugger_test_events_t events;
  DebuggerRuntimeGuard guard;
  debugger_test_events_init(&events);
  guard.init_global();

  guard.obj = object_default_create();
  guard.fscript = fscript_create(guard.obj, code);
  guard.thread = tk_thread_create(fscript_thread_entry, guard.fscript);

  guard.init_server();
  ASSERT_EQ(guard.connect_client() != NULL, TRUE);
  guard.listen_events(&events);

  guard.start_server();
  ASSERT_EQ(debugger_attach(guard.client, DEBUGGER_LANG_FSCRIPT, guard.fscript->code_id), RET_OK);
  ASSERT_EQ(debugger_set_break_point(guard.client, 3), RET_OK);

  guard.start_thread();
  DEBUGGER_TEST_WAIT_PAUSED(guard, events, 0);

  tk_object_t* local = debugger_get_local(guard.client, 0);
  ASSERT_EQ(tk_object_get_prop_int(local, "body.variables.[0].value", 0), 111);
  ASSERT_EQ(tk_object_get_prop_int(local, "body.variables.[1].value", 0), 222);
  ASSERT_STREQ(tk_object_get_prop_str(local, "body.variables.[2].value"), "abc");
  TK_OBJECT_UNREF(local);

  ASSERT_EQ(debugger_clear_break_points(guard.client), RET_OK);
  debugger_test_events_reset(&events);
}

TEST(Debugger, self) {
  const char* code =
      "aaa=111\nbbb "
      "=222;\nccc=\"abc\"\nprint(a);\n//"
      "code_id(\"85e86311e2d595c65b745d8143b6085efe819c354584742f72aeacd3336a0a5e\")";
  debugger_test_events_t events;
  DebuggerRuntimeGuard guard;
  debugger_test_events_init(&events);
  guard.init_global();

  guard.obj = object_default_create();
  guard.fscript = fscript_create(guard.obj, code);
  guard.thread = tk_thread_create(fscript_thread_entry, guard.fscript);

  guard.init_server();
  ASSERT_EQ(guard.connect_client() != NULL, TRUE);
  guard.listen_events(&events);

  guard.start_server();
  ASSERT_EQ(debugger_attach(guard.client, DEBUGGER_LANG_FSCRIPT, guard.fscript->code_id), RET_OK);
  ASSERT_EQ(debugger_set_break_point(guard.client, 3), RET_OK);

  guard.start_thread();
  DEBUGGER_TEST_WAIT_PAUSED(guard, events, 0);

  tk_object_t* self = debugger_get_self(guard.client);
  ASSERT_EQ(tk_object_get_prop_int(self, "aaa", 0), 111);
  ASSERT_EQ(tk_object_get_prop_int(self, "bbb", 0), 222);
  ASSERT_STREQ(tk_object_get_prop_str(self, "ccc"), "abc");
  TK_OBJECT_UNREF(self);

  ASSERT_EQ(debugger_clear_break_points(guard.client), RET_OK);
  debugger_test_events_reset(&events);
}

TEST(Debugger, global) {
  const char* code =
      "global.aaa=111\nglobal.bbb "
      "=222;\nglobal.ccc=\"abc\"\nprint(a);\n//"
      "code_id(\"85e86311e2d595c65b745d8143b6085efe819c354584742f72aeacd3336a0a5e\")";
  debugger_test_events_t events;
  DebuggerRuntimeGuard guard;
  debugger_test_events_init(&events);
  guard.init_global();

  guard.obj = object_default_create();
  guard.fscript = fscript_create(guard.obj, code);
  guard.thread = tk_thread_create(fscript_thread_entry, guard.fscript);

  guard.init_server();
  ASSERT_EQ(guard.connect_client() != NULL, TRUE);
  guard.listen_events(&events);

  guard.start_server();
  ASSERT_EQ(debugger_attach(guard.client, DEBUGGER_LANG_FSCRIPT, guard.fscript->code_id), RET_OK);
  ASSERT_EQ(debugger_set_break_point(guard.client, 3), RET_OK);

  guard.start_thread();
  DEBUGGER_TEST_WAIT_PAUSED(guard, events, 0);

  tk_object_t* global = debugger_get_global(guard.client);
  ASSERT_EQ(tk_object_get_prop_int(global, "body.variables.[0].value", 0), 111);
  ASSERT_EQ(tk_object_get_prop_int(global, "body.variables.[1].value", 0), 222);
  ASSERT_STREQ(tk_object_get_prop_str(global, "body.variables.[2].value"), "abc");
  TK_OBJECT_UNREF(global);

  ASSERT_EQ(debugger_clear_break_points(guard.client), RET_OK);
  debugger_test_events_reset(&events);
}

TEST(Debugger, callstack) {
  const char* code =
      "global.aaa=111\nglobal.bbb "
      "=222;\nglobal.ccc=\"abc\"\nprint(a);\n//"
      "code_id(\"85e86311e2d595c65b745d8143b6085efe819c354584742f72aeacd3336a0a5e\")";
  debugger_test_events_t events;
  DebuggerRuntimeGuard guard;
  debugger_test_events_init(&events);
  guard.init_global();

  guard.obj = object_default_create();
  guard.fscript = fscript_create(guard.obj, code);
  guard.thread = tk_thread_create(fscript_thread_entry, guard.fscript);

  guard.init_server();
  ASSERT_EQ(guard.connect_client() != NULL, TRUE);
  guard.listen_events(&events);

  guard.start_server();
  ASSERT_EQ(debugger_attach(guard.client, DEBUGGER_LANG_FSCRIPT, guard.fscript->code_id), RET_OK);
  ASSERT_EQ(debugger_set_break_point(guard.client, 3), RET_OK);

  guard.start_thread();
  DEBUGGER_TEST_WAIT_PAUSED(guard, events, 0);

  tk_object_t* ret_obj = debugger_get_callstack(guard.client);
  ASSERT_EQ(ret_obj != NULL, true);
  ASSERT_EQ(tk_object_get_prop_uint32(ret_obj, DEBUGGER_CALLSTACK_NODE_NAME ".#size", 0), 1u);
  ASSERT_STREQ(tk_object_get_prop_str(ret_obj, DEBUGGER_CALLSTACK_NODE_NAME ".[0].name"), "<root>");
  TK_OBJECT_UNREF(ret_obj);

  ASSERT_EQ(debugger_clear_break_points(guard.client), RET_OK);
  debugger_test_events_reset(&events);
}

TEST(Debugger, code) {
  const char* code =
      "global.aaa=111\nglobal.bbb "
      "=222;\nglobal.ccc=\"abc\"\nprint(a);\n//"
      "code_id(\"85e86311e2d595c65b745d8143b6085efe819c354584742f72aeacd3336a0a5e\")";
  debugger_test_events_t events;
  DebuggerRuntimeGuard guard;
  debugger_test_events_init(&events);
  guard.init_global();

  guard.obj = object_default_create();
  guard.fscript = fscript_create(guard.obj, code);
  guard.thread = tk_thread_create(fscript_thread_entry, guard.fscript);

  guard.init_server();
  ASSERT_EQ(guard.connect_client() != NULL, TRUE);
  guard.listen_events(&events);

  guard.start_server();
  ASSERT_EQ(debugger_attach(guard.client, DEBUGGER_LANG_FSCRIPT, guard.fscript->code_id), RET_OK);
  ASSERT_EQ(debugger_set_break_point(guard.client, 3), RET_OK);

  guard.start_thread();
  DEBUGGER_TEST_WAIT_PAUSED(guard, events, 0);

  binary_data_t data;
  data.data = (void*)"print(1)";
  data.size = strlen((char*)data.data);
  ASSERT_EQ(debugger_update_code(guard.client, &data), RET_OK);

  data.data = NULL;
  ASSERT_EQ(debugger_get_code(guard.client, &data), RET_OK);
  ASSERT_STREQ((char*)data.data, "print(1)");

  ASSERT_EQ(debugger_clear_break_points(guard.client), RET_OK);
  debugger_test_events_reset(&events);
}
#endif
