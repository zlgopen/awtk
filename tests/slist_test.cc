#include "tkc/utils.h"
#include "tkc/slist.h"
#include "tkc/mem.h"
#include "tkc/mem_allocator_fixed_block.h"
#include "gtest/gtest.h"

#include <string>

#define TO_POINTER(n) (((char*)NULL) + (n))
#define TO_INT(p) (((char*)(p)) - ((char*)NULL))

using std::string;

static ret_t visit_dump(void* ctx, const void* data) {
  char text[32];
  string& str = *(string*)ctx;
  int32_t n = (const char*)data - (const char*)NULL;
  tk_snprintf(text, sizeof(text), "%d:", n);

  str += text;

  return RET_OK;
}

TEST(SList, basic) {
  slist_t slist;
  slist_t* s = &slist;

  slist_init(s, NULL, NULL);

  ASSERT_EQ(slist_size(s), 0);
  ASSERT_EQ(slist_append(s, TO_POINTER(1)), RET_OK);

  ASSERT_EQ(slist_size(s), 1);

  ASSERT_EQ(slist_append(s, TO_POINTER(2)), RET_OK);

  ASSERT_EQ(slist_size(s), 2);

  ASSERT_EQ(slist_append(s, TO_POINTER(3)), RET_OK);

  ASSERT_EQ(slist_size(s), 3);

  ASSERT_EQ(slist_prepend(s, TO_POINTER(4)), RET_OK);

  ASSERT_EQ(slist_size(s), 4);

  ASSERT_EQ(slist_prepend(s, TO_POINTER(5)), RET_OK);

  ASSERT_EQ(slist_size(s), 5);

  slist_deinit(s);
}

TEST(SList, node_allocator) {
  slist_t slist;
  slist_t* s = &slist;

  slist_init(s, NULL, NULL);

  ASSERT_EQ(slist_set_node_allocator(s, mem_allocator_fixed_block_create(sizeof(slist_node_t), 2)),
            RET_OK);

  ASSERT_EQ(slist_size(s), 0);
  ASSERT_EQ(slist_append(s, TO_POINTER(1)), RET_OK);

  ASSERT_EQ(slist_size(s), 1);

  ASSERT_EQ(slist_append(s, TO_POINTER(2)), RET_OK);

  ASSERT_EQ(slist_size(s), 2);

  ASSERT_EQ(slist_append(s, TO_POINTER(3)), RET_OK);

  ASSERT_EQ(slist_size(s), 3);

  ASSERT_EQ(slist_prepend(s, TO_POINTER(4)), RET_OK);

  ASSERT_EQ(slist_size(s), 4);

  ASSERT_EQ(slist_prepend(s, TO_POINTER(5)), RET_OK);

  ASSERT_EQ(slist_size(s), 5);

  slist_deinit(s);
}

TEST(SList, find) {
  slist_t slist;
  slist_t* s = &slist;

  slist_init(s, NULL, NULL);

  ASSERT_EQ(slist_size(s), 0);

  ASSERT_EQ(slist_append(s, TO_POINTER(1)), RET_OK);

  ASSERT_EQ(TO_INT(slist_find(s, TO_POINTER(1))), 1);

  ASSERT_EQ(slist_append(s, TO_POINTER(2)), RET_OK);

  ASSERT_EQ(TO_INT(slist_find(s, TO_POINTER(2))), 2);

  slist_deinit(s);
}

TEST(SList, find_ex) {
  slist_t slist;
  slist_t* s = &slist;

  slist_init(s, NULL, NULL);

  ASSERT_EQ(slist_size(s), 0);

  ASSERT_EQ(slist_append(s, TO_POINTER(1)), RET_OK);

  ASSERT_EQ(TO_INT(slist_find_ex(s, pointer_compare, TO_POINTER(1))), 1);

  ASSERT_EQ(slist_append(s, TO_POINTER(2)), RET_OK);

  ASSERT_EQ(TO_INT(slist_find_ex(s, pointer_compare, TO_POINTER(2))), 2);

  ASSERT_EQ(TO_INT(slist_find_ex(s, compare_always_equal, TO_POINTER(2))), 1);

  slist_deinit(s);
}

TEST(SList, tail_pop) {
  slist_t slist;
  slist_t* s = &slist;

  slist_init(s, NULL, NULL);

  ASSERT_EQ(slist_size(s), 0);

  ASSERT_EQ(slist_append(s, TO_POINTER(1)), RET_OK);
  ASSERT_EQ(slist_append(s, TO_POINTER(2)), RET_OK);
  ASSERT_EQ(slist_append(s, TO_POINTER(3)), RET_OK);
  ASSERT_EQ(slist_append(s, TO_POINTER(4)), RET_OK);
  ASSERT_EQ(slist_append(s, TO_POINTER(5)), RET_OK);

  ASSERT_EQ(TO_INT(slist_tail(s)), 5);
  ASSERT_EQ(TO_INT(slist_tail(s)), 5);
  ASSERT_EQ(TO_INT(slist_tail(s)), 5);
  ASSERT_EQ(slist_size(s), 5);

  ASSERT_EQ(TO_INT(slist_head(s)), 1);
  ASSERT_EQ(TO_INT(slist_head(s)), 1);
  ASSERT_EQ(TO_INT(slist_head(s)), 1);
  ASSERT_EQ(slist_size(s), 5);

  ASSERT_EQ(TO_INT(slist_tail_pop(s)), 5);
  ASSERT_EQ(TO_INT(slist_tail(s)), 4);

  ASSERT_EQ(TO_INT(slist_head_pop(s)), 1);
  ASSERT_EQ(TO_INT(slist_head(s)), 2);

  ASSERT_EQ(slist_size(s), 3);

  ASSERT_EQ(TO_INT(slist_tail_pop(s)), 4);
  ASSERT_EQ(TO_INT(slist_head_pop(s)), 2);

  ASSERT_EQ(slist_size(s), 1);

  ASSERT_EQ(slist_append(s, TO_POINTER(10)), RET_OK);
  ASSERT_EQ(slist_prepend(s, TO_POINTER(0)), RET_OK);

  ASSERT_EQ(slist_size(s), 3);

  ASSERT_EQ(TO_INT(slist_tail_pop(s)), 10);
  ASSERT_EQ(TO_INT(slist_head_pop(s)), 0);

  ASSERT_EQ(TO_INT(slist_tail_pop(s)), 3);
  ASSERT_EQ(slist_head_pop(s) == NULL, true);
  ASSERT_EQ(slist_tail_pop(s) == NULL, true);

  slist_deinit(s);
}

TEST(SList, remove) {
  slist_t slist;
  slist_t* s = &slist;

  slist_init(s, NULL, NULL);

  ASSERT_EQ(slist_is_empty(s), TRUE);
  ASSERT_EQ(slist_size(s), 0);

  ASSERT_EQ(slist_append(s, TO_POINTER(1)), RET_OK);
  ASSERT_EQ(slist_is_empty(s), FALSE);

  ASSERT_EQ(TO_INT(slist_find(s, TO_POINTER(1))), 1);

  ASSERT_EQ(slist_remove(s, TO_POINTER(1)), RET_OK);
  ASSERT_EQ(slist_count(s, TO_POINTER(1)), 0);
  ASSERT_EQ(slist_is_empty(s), TRUE);

  ASSERT_EQ(slist_append(s, TO_POINTER(2)), RET_OK);
  ASSERT_EQ(TO_INT(slist_find(s, TO_POINTER(2))), 2);
  ASSERT_EQ(slist_is_empty(s), FALSE);

  ASSERT_EQ(slist_remove(s, TO_POINTER(2)), RET_OK);
  ASSERT_EQ(slist_count(s, TO_POINTER(2)), 0);
  ASSERT_EQ(slist_is_empty(s), TRUE);

  slist_deinit(s);
}

TEST(SList, remove_ex) {
  slist_t slist;
  slist_t* s = &slist;

  slist_init(s, NULL, NULL);

  ASSERT_EQ(slist_is_empty(s), TRUE);
  ASSERT_EQ(slist_size(s), 0);

  ASSERT_EQ(slist_append(s, TO_POINTER(1)), RET_OK);
  ASSERT_EQ(slist_append(s, TO_POINTER(2)), RET_OK);
  ASSERT_EQ(slist_append(s, TO_POINTER(1)), RET_OK);
  ASSERT_EQ(slist_append(s, TO_POINTER(1)), RET_OK);
  ASSERT_EQ(slist_append(s, TO_POINTER(3)), RET_OK);
  ASSERT_EQ(slist_is_empty(s), FALSE);

  ASSERT_EQ(slist_remove_ex(s, pointer_compare, TO_POINTER(1), 1), RET_OK);
  ASSERT_EQ(slist_size(s), 4);

  ASSERT_EQ(slist_remove_ex(s, pointer_compare, TO_POINTER(1), 2), RET_OK);
  ASSERT_EQ(slist_size(s), 2);

  ASSERT_EQ(slist_remove_ex(s, compare_always_equal, TO_POINTER(1), 2), RET_OK);
  ASSERT_EQ(slist_size(s), 0);

  slist_deinit(s);
}

TEST(SList, foreach) {
  string log;
  slist_t slist;
  slist_t* s = &slist;
  slist_init(s, NULL, NULL);

  ASSERT_EQ(slist_size(s), 0);

  ASSERT_EQ(slist_append(s, TO_POINTER(1)), RET_OK);
  ASSERT_EQ(slist_append(s, TO_POINTER(2)), RET_OK);
  log = "";
  slist_foreach(s, visit_dump, &log);
  ASSERT_EQ(log, "1:2:");

  ASSERT_EQ(slist_append(s, TO_POINTER(1)), RET_OK);
  ASSERT_EQ(slist_append(s, TO_POINTER(2)), RET_OK);
  log = "";
  slist_foreach(s, visit_dump, &log);
  ASSERT_EQ(log, "1:2:1:2:");

  ASSERT_EQ(slist_append(s, TO_POINTER(3)), RET_OK);
  ASSERT_EQ(slist_append(s, TO_POINTER(4)), RET_OK);
  log = "";
  slist_foreach(s, visit_dump, &log);
  ASSERT_EQ(log, "1:2:1:2:3:4:");

  slist_deinit(s);
}

static ret_t remove_data(void* ctx, const void* data) {
  char text[32];
  string& str = *(string*)ctx;
  int32_t n = (const char*)data - (const char*)NULL;
  tk_snprintf(text, sizeof(text), "%d:", n);

  str += text;
  if (n % 2 == 0) {
    return RET_OK;
  } else {
    return RET_REMOVE;
  }
}

TEST(SList, foreach_ex) {
  string log;
  slist_t slist;
  slist_t* s = &slist;
  slist_init(s, NULL, NULL);

  ASSERT_EQ(slist_size(s), 0);
  ASSERT_EQ(slist_append(s, TO_POINTER(1)), RET_OK);
  ASSERT_EQ(slist_append(s, TO_POINTER(2)), RET_OK);
  ASSERT_EQ(slist_append(s, TO_POINTER(3)), RET_OK);
  ASSERT_EQ(slist_append(s, TO_POINTER(4)), RET_OK);

  log = "";
  slist_foreach(s, remove_data, &log);
  ASSERT_EQ(log, "1:2:3:4:");

  log = "";
  slist_foreach(s, visit_dump, &log);
  ASSERT_EQ(log, "2:4:");
  slist_deinit(s);
}

TEST(SList, insert) {
  string log;
  slist_t slist;
  slist_t* s = &slist;

  slist_init(s, NULL, NULL);

  ASSERT_EQ(slist_size(s), 0);
  ASSERT_EQ(slist_insert(s, 0, TO_POINTER(0)), RET_OK);
  ASSERT_EQ(slist_insert(s, 1, TO_POINTER(2)), RET_OK);
  ASSERT_EQ(slist_insert(s, 1, TO_POINTER(1)), RET_OK);
  log = "";
  slist_foreach(s, visit_dump, &log);
  ASSERT_EQ(log, "0:1:2:");

  ASSERT_EQ(slist_insert(s, 0, TO_POINTER(5)), RET_OK);
  log = "";
  slist_foreach(s, visit_dump, &log);
  ASSERT_EQ(log, "5:0:1:2:");

  ASSERT_EQ(slist_insert(s, 3, TO_POINTER(6)), RET_OK);
  log = "";
  slist_foreach(s, visit_dump, &log);
  ASSERT_EQ(log, "5:0:1:6:2:");

  ASSERT_EQ(slist_insert(s, 10, TO_POINTER(10)), RET_OK);
  log = "";
  slist_foreach(s, visit_dump, &log);
  ASSERT_EQ(log, "5:0:1:6:2:10:");

  slist_deinit(s);
}

TEST(SList, reverse) {
  string log;
  slist_t slist;

  slist_init(&slist, NULL, NULL);

  ASSERT_EQ(slist_append(&slist, TO_POINTER(1)), RET_OK);
  ASSERT_EQ(slist_append(&slist, TO_POINTER(2)), RET_OK);
  ASSERT_EQ(slist_append(&slist, TO_POINTER(3)), RET_OK);
  ASSERT_EQ(slist_append(&slist, TO_POINTER(4)), RET_OK);
  ASSERT_EQ(slist_append(&slist, TO_POINTER(5)), RET_OK);

  log = "";
  slist_foreach(&slist, visit_dump, &log);
  ASSERT_EQ(log, "1:2:3:4:5:");
  ASSERT_EQ(slist.first->data, TO_POINTER(1));
  ASSERT_EQ(slist.last->data, TO_POINTER(5));

  ASSERT_EQ(slist_reverse(&slist), RET_OK);

  log = "";
  slist_foreach(&slist, visit_dump, &log);
  ASSERT_EQ(log, "5:4:3:2:1:");
  ASSERT_EQ(slist.first->data, TO_POINTER(5));
  ASSERT_EQ(slist.last->data, TO_POINTER(1));

  slist_deinit(&slist);
}

typedef struct _slist_reentrant_item_t {
  slist_t* owner;
  int id;
} slist_reentrant_item_t;

static int32_t s_slist_reentrant_foreach_count[16];
static void* s_slist_reentrant_find_result[16];

static ret_t slist_reentrant_count_visit(void* ctx, const void* data) {
  int32_t* count = (int32_t*)ctx;
  (void)data;
  (*count)++;
  return RET_OK;
}

static ret_t slist_reentrant_destroy(void* data) {
  slist_reentrant_item_t* item = (slist_reentrant_item_t*)data;
  int32_t count = 0;

  slist_foreach(item->owner, slist_reentrant_count_visit, &count);
  s_slist_reentrant_foreach_count[item->id] = count;
  s_slist_reentrant_find_result[item->id] = slist_find(item->owner, data);
  TKMEM_FREE(item);

  return RET_OK;
}

TEST(SList, remove_all_reentrant) {
  slist_t slist;
  slist_reentrant_item_t* items[3];
  uint32_t i = 0;

  memset(s_slist_reentrant_foreach_count, 0x00, sizeof(s_slist_reentrant_foreach_count));
  memset(s_slist_reentrant_find_result, 0x00, sizeof(s_slist_reentrant_find_result));

  slist_init(&slist, slist_reentrant_destroy, NULL);
  for (i = 0; i < 3; i++) {
    items[i] = TKMEM_ZALLOC(slist_reentrant_item_t);
    items[i]->owner = &slist;
    items[i]->id = (int)i;
    slist_append(&slist, items[i]);
  }

  ASSERT_EQ(slist_remove_all(&slist), RET_OK);
  ASSERT_EQ(slist_size(&slist), 0u);
  ASSERT_EQ(slist.first, (slist_node_t*)NULL);
  ASSERT_EQ(slist.last, (slist_node_t*)NULL);

  for (i = 0; i < 3; i++) {
    ASSERT_EQ(s_slist_reentrant_foreach_count[i], 0);
    ASSERT_EQ(s_slist_reentrant_find_result[i], (void*)NULL);
  }
}

TEST(SList, get) {
  slist_t slist;
  slist_t* s = &slist;
  uint32_t i = 0;
  slist_init(s, NULL, NULL);

  for (i = 0; i < 1000; i++) {
    ASSERT_EQ(slist_append(s, TO_POINTER(i)), RET_OK);
    ASSERT_EQ(TO_INT(slist_get(s, i)), i);
  }
  ASSERT_EQ(TO_INT(slist_get(s, i)), 0);

  slist_deinit(s);
}