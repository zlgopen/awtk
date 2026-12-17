#include "tkc/utf8.h"
#include "tkc/fscript.h"
#include "tkc/object_default.h"
#include "gtest/gtest.h"

TEST(FScript, eval) {
  value_t v;
  tk_object_t* obj = object_default_create();
  ASSERT_EQ(fscript_eval(obj, "print('fscript?target=' + AAA.BBB + '&var=item.CC')", &v), RET_OK);
  TK_OBJECT_UNREF(obj);
}

TEST(FScript, args) {
  value_t v;
  tk_object_t* obj = object_default_create();
  fscript_eval(obj, "sum(1,2)", &v);
  ASSERT_EQ(3, value_int(&v));

  fscript_eval(obj, "sum(1,2,3)", &v);
  ASSERT_EQ(6, value_int(&v));

  fscript_eval(obj, "sum(1,2,3,4,5,6,7,8,9,10,11)", &v);
  ASSERT_EQ(66, value_int(&v));
  value_reset(&v);
  TK_OBJECT_UNREF(obj);
}

TEST(FScript, basic0) {
  value_t v;
  tk_object_t* obj = object_default_create();
  fscript_eval(obj, "1", &v);
  ASSERT_EQ(1, value_int(&v));
  value_reset(&v);

  fscript_eval(obj, "-1", &v);
  ASSERT_EQ(-1, value_int(&v));
  value_reset(&v);

  fscript_eval(obj, "+1", &v);
  ASSERT_EQ(1, value_int(&v));
  value_reset(&v);

  fscript_eval(obj, "true", &v);
  ASSERT_EQ(TRUE, value_bool(&v));
  value_reset(&v);

  fscript_eval(obj, "false", &v);
  ASSERT_EQ(FALSE, value_bool(&v));
  value_reset(&v);

  TK_OBJECT_UNREF(obj);
}

TEST(FScript, basic1) {
  value_t v;
  tk_object_t* obj = object_default_create();
  fscript_eval(obj, "sum(1, 2)", &v);
  ASSERT_EQ(3, value_int(&v));
  value_reset(&v);
  TK_OBJECT_UNREF(obj);
}

TEST(FScript, basic2) {
  value_t v;
  tk_object_t* obj = object_default_create();
  fscript_eval(obj, "sum(1, 2);sum(1, 2, 3, 4)", &v);
  ASSERT_EQ(10, value_int(&v));
  value_reset(&v);
  TK_OBJECT_UNREF(obj);
}

TEST(FScript, basic3) {
  value_t v;
  tk_object_t* obj = object_default_create();
  fscript_eval(obj, "sum(1, 2)\nsum(1, 2, 3, 4)\nsum(123, 321)", &v);
  ASSERT_EQ(444, value_int(&v));
  value_reset(&v);
  TK_OBJECT_UNREF(obj);
}

TEST(FScript, basic4) {
  value_t v;
  tk_object_t* obj = object_default_create();
  fscript_eval(obj, "print(sum(1, 2))", &v);
  ASSERT_EQ(true, value_bool(&v));
  value_reset(&v);
  TK_OBJECT_UNREF(obj);
}

TEST(FScript, basic5) {
  value_t v;
  tk_object_t* obj = object_default_create();
  fscript_eval(obj, "sum \n(1, 2)", &v);
  ASSERT_EQ(3, value_int(&v));
  value_reset(&v);
  TK_OBJECT_UNREF(obj);
}

TEST(FScript, basic6) {
  value_t v;
  tk_object_t* obj = object_default_create();

  fscript_eval(obj, "unset(a)", &v);
  ASSERT_EQ(TRUE, value_bool(&v));
  value_reset(&v);

  fscript_eval(obj, "unset(abc)", &v);
  ASSERT_EQ(TRUE, value_bool(&v));
  value_reset(&v);

  TK_OBJECT_UNREF(obj);
}

TEST(FScript, basic7) {
  value_t v;
  tk_object_t* obj = object_default_create();

  fscript_eval(obj, "sum(1, 2)//line comments\n", &v);
  ASSERT_EQ(value_int(&v), 3);
  value_reset(&v);

  fscript_eval(obj, "//comment\r\nsum(1, 2)//line comments\n", &v);
  ASSERT_EQ(value_int(&v), 3);
  value_reset(&v);

  fscript_eval(obj, "/*comment*//**/\r\nsum(1, 2)//line comments\n", &v);
  ASSERT_EQ(value_int(&v), 3);
  value_reset(&v);

  TK_OBJECT_UNREF(obj);
}

TEST(FScript, basic8) {
  value_t v;
  tk_object_t* obj = object_default_create();

  fscript_eval(obj, "\"hello\"", &v);
  ASSERT_STREQ(value_str(&v), "hello");
  value_reset(&v);

  fscript_eval(obj, "\"he\\\"llo\"", &v);
  ASSERT_STREQ(value_str(&v), "he\"llo");
  value_reset(&v);

  fscript_eval(obj, "'he\\\"llo'", &v);
  ASSERT_STREQ(value_str(&v), "he\"llo");
  value_reset(&v);

  TK_OBJECT_UNREF(obj);
}

TEST(FScript, basic9) {
  value_t v;
  tk_object_t* obj = object_default_create();

  fscript_eval(obj, "0xf0112233", &v);
  ASSERT_EQ(value_uint32(&v), 0xf0112233u);
  value_reset(&v);

  fscript_eval(obj, "0b1100", &v);
  ASSERT_EQ(value_uint32(&v), 0b1100u);
  value_reset(&v);

  TK_OBJECT_UNREF(obj);
}

TEST(FScript, number) {
  value_t v;
  tk_object_t* obj = object_default_create();
  fscript_eval(obj, "0x1122334455667788", &v);
  ASSERT_EQ(value_int64(&v), 0x1122334455667788);
  value_reset(&v);

  fscript_eval(obj, "-0x1122334455667788", &v);
  ASSERT_EQ(value_int64(&v), -0x1122334455667788);
  value_reset(&v);

  fscript_eval(obj, "0x8822334455667788", &v);
  ASSERT_EQ(value_uint64(&v), 0x8822334455667788u);
  value_reset(&v);

  TK_OBJECT_UNREF(obj);
}

TEST(FScript, one_of) {
  value_t v;
  tk_object_t* obj = object_default_create();

  fscript_eval(obj, "one_of(\"aa;bb;cc\", 0)", &v);
  ASSERT_STREQ("aa", value_str(&v));
  value_reset(&v);

  fscript_eval(obj, "one_of(\"aa;bb;cc\", 1)", &v);
  ASSERT_STREQ("bb", value_str(&v));
  value_reset(&v);

  fscript_eval(obj, "one_of(\"aa;bb;cc\", 2)", &v);
  ASSERT_STREQ("cc", value_str(&v));
  value_reset(&v);

  fscript_eval(obj, "one_of(\"aa;bb;cc\", 3)", &v);
  ASSERT_STREQ("", value_str(&v));
  value_reset(&v);

  fscript_eval(obj, "one_of(\"aa.bb.cc\", 0,\".\")", &v);
  ASSERT_STREQ("aa", value_str(&v));
  value_reset(&v);

  fscript_eval(obj, "one_of(\"aa.bb.cc\", 1,\".\")", &v);
  ASSERT_STREQ("bb", value_str(&v));
  value_reset(&v);

  fscript_eval(obj, "one_of(\"aa.bb.cc\", 2,\".\")", &v);
  ASSERT_STREQ("cc", value_str(&v));
  value_reset(&v);

  fscript_eval(obj, "one_of(\"aa.bb.cc\", 3,\".\")", &v);
  ASSERT_STREQ("", value_str(&v));
  value_reset(&v);

  TK_OBJECT_UNREF(obj);
}

TEST(FScript, if1) {
  value_t v;
  tk_object_t* obj = object_default_create();
  fscript_eval(obj, "if(1, \"hello\", \"world\")", &v);
  ASSERT_STREQ(value_str(&v), "hello");
  value_reset(&v);

  fscript_eval(obj, "if(0, \"hello\", \"world\")", &v);
  ASSERT_STREQ(value_str(&v), "world");
  value_reset(&v);
  TK_OBJECT_UNREF(obj);
}

TEST(FScript, while1) {
  value_t v;
  tk_object_t* obj = object_default_create();
  fscript_eval(obj, "set(a,0);set(b,0);while(<=(a,100), set(b, +(b, a)),set(a, +(a,1)));int(b)",
               &v);
  ASSERT_EQ(value_int(&v), 5050);
  value_reset(&v);
  TK_OBJECT_UNREF(obj);
}

TEST(FScript, until) {
  value_t v;
  tk_object_t* obj = object_default_create();
  fscript_eval(obj, "set(a,0);set(b,0);until(>(a,100), set(b, +(b, a)),set(a, +(a,1)));int(b)", &v);
  ASSERT_EQ(value_int(&v), 5050);
  value_reset(&v);
  TK_OBJECT_UNREF(obj);
}

TEST(FScript, if2) {
  value_t v;
  tk_object_t* obj = object_default_create();
  fscript_eval(obj, "if(true, \"hello\", \"world\")", &v);
  ASSERT_STREQ(value_str(&v), "hello");
  value_reset(&v);

  fscript_eval(obj, "if(false, \"hello\", \"world\")", &v);
  ASSERT_STREQ(value_str(&v), "world");
  value_reset(&v);
  TK_OBJECT_UNREF(obj);
}

TEST(FScript, if3) {
  value_t v;
  tk_object_t* obj = object_default_create();
  fscript_eval(obj, "if(true, sum(1, 2), sum(1, 2, 3))", &v);
  ASSERT_EQ(value_int(&v), 3);
  value_reset(&v);

  fscript_eval(obj, "if(false, sum(1, 2), sum(1, 2, 3))", &v);
  ASSERT_EQ(value_int(&v), 6);
  value_reset(&v);
  TK_OBJECT_UNREF(obj);
}

TEST(FScript, convert) {
  value_t v;
  tk_object_t* obj = object_default_create();
  fscript_eval(obj, "int(\"3\")", &v);
  ASSERT_EQ(value_int(&v), 3);
  value_reset(&v);

  fscript_eval(obj, "float(\"3.5\")", &v);
  ASSERT_EQ(value_float(&v), 3.5);
  value_reset(&v);

  fscript_eval(obj, "str(123)", &v);
  ASSERT_STREQ(value_str(&v), "123");
  value_reset(&v);

  fscript_eval(obj, "str(int(123))", &v);
  ASSERT_STREQ(value_str(&v), "123");
  value_reset(&v);

  const char* str = "abc123";
  tk_object_set_prop_pointer(obj, "abc", (void*)str);

  fscript_eval(obj, "str(abc,true)", &v);
  ASSERT_STREQ(value_str(&v), "abc123");
  value_reset(&v);

  TK_OBJECT_UNREF(obj);
}

TEST(FScript, join) {
  value_t v;
  tk_object_t* obj = object_default_create();
  fscript_eval(obj, "join(\",\",\"a\", \"b\", \"c\")", &v);
  ASSERT_STREQ(value_str(&v), "a,b,c");
  value_reset(&v);

  fscript_eval(obj, "join(\",\", str(123), str(456), str(789), \"abc\")", &v);
  ASSERT_STREQ(value_str(&v), "123,456,789,abc");
  value_reset(&v);

  TK_OBJECT_UNREF(obj);
}

TEST(FScript, set) {
  value_t v;
  tk_object_t* obj = object_default_create();
  fscript_eval(obj, "set(a, 123)sum(a, 321)", &v);
  ASSERT_EQ(value_int(&v), 444);
  value_reset(&v);

  TK_OBJECT_UNREF(obj);
}

TEST(FScript, iformat) {
  value_t v;
  tk_object_t* obj = object_default_create();
  fscript_eval(obj, "iformat(\"hello:%d\", 123)", &v);
  ASSERT_STREQ(value_str(&v), "hello:123");
  value_reset(&v);

  fscript_eval(obj, "iformat(\"hello:%d\", 123) + str(456)", &v);
  ASSERT_STREQ(value_str(&v), "hello:123456");
  value_reset(&v);

  fscript_eval(obj,
               "iformat(\"aaaaabbbhello1234567890hello1234567890hello1234567890123456789012345:%"
               "d\",2147483647)",
               &v);
  ASSERT_STREQ(value_str(&v), "aaaaabbbhello1234567890hello1234567890hello1234567890123456789");
  value_reset(&v);

  TK_OBJECT_UNREF(obj);
}

TEST(FScript, fformat) {
  value_t v;
  tk_object_t* obj = object_default_create();
  fscript_eval(obj, "fformat(\"hello:%lf\", 123)", &v);
  ASSERT_STREQ(value_str(&v), "hello:123.000000");
  value_reset(&v);

  fscript_eval(obj, "fformat(\"hello:%f\", 123) + str(456)", &v);
  ASSERT_STREQ(value_str(&v), "hello:123.000000456");
  value_reset(&v);

  TK_OBJECT_UNREF(obj);
}

TEST(FScript, mod) {
  value_t v;
  tk_object_t* obj = object_default_create();
  fscript_eval(obj, "%(23, 7)", &v);
  ASSERT_EQ(value_int(&v), 2);
  value_reset(&v);

  fscript_eval(obj, "23 % 7", &v);
  ASSERT_EQ(value_int(&v), 2);
  value_reset(&v);

  fscript_eval(obj, "23 % 7 + 2", &v);
  ASSERT_EQ(value_int(&v), 4);
  value_reset(&v);

  fscript_eval(obj, "(23 % 7) + 2", &v);
  ASSERT_EQ(value_int(&v), 4);
  value_reset(&v);

  fscript_eval(obj, "23 % (1 + 2)", &v);
  ASSERT_EQ(value_int(&v), 2);
  value_reset(&v);

  TK_OBJECT_UNREF(obj);
}

TEST(FScript, and) {
  value_t v;
  tk_object_t* obj = object_default_create();

  fscript_eval(obj, "and(true, true)", &v);
  ASSERT_EQ(value_bool(&v), true);
  value_reset(&v);

  fscript_eval(obj, "and(true, false)", &v);
  ASSERT_EQ(value_bool(&v), false);
  value_reset(&v);

  fscript_eval(obj, "and(false, false)", &v);
  ASSERT_EQ(value_bool(&v), false);
  value_reset(&v);
  TK_OBJECT_UNREF(obj);
}

TEST(FScript, or) {
  value_t v;
  tk_object_t* obj = object_default_create();

  fscript_eval(obj, "or(true, true)", &v);
  ASSERT_EQ(value_bool(&v), true);
  value_reset(&v);

  fscript_eval(obj, "||(true, false)", &v);
  ASSERT_EQ(value_bool(&v), true);
  value_reset(&v);

  fscript_eval(obj, "||(false, false)", &v);
  ASSERT_EQ(value_bool(&v), false);
  value_reset(&v);
  TK_OBJECT_UNREF(obj);
}

TEST(FScript, not) {
  value_t v;
  tk_object_t* obj = object_default_create();

  fscript_eval(obj, "not(true)", &v);
  ASSERT_EQ(value_bool(&v), false);
  value_reset(&v);

  fscript_eval(obj, "!(false)", &v);
  ASSERT_EQ(value_bool(&v), true);
  value_reset(&v);

  TK_OBJECT_UNREF(obj);
}

TEST(FScript, bit_and) {
  value_t v;
  tk_object_t* obj = object_default_create();

  fscript_eval(obj, "&(1, 1)", &v);
  ASSERT_EQ(value_int(&v), 1);
  value_reset(&v);

  fscript_eval(obj, "&(1, 2)", &v);
  ASSERT_EQ(value_int(&v), 0);
  value_reset(&v);

  TK_OBJECT_UNREF(obj);
}

TEST(FScript, bit_xor) {
  value_t v;
  tk_object_t* obj = object_default_create();

  fscript_eval(obj, "^(1, 1)", &v);
  ASSERT_EQ(value_int(&v), 0);
  value_reset(&v);

  fscript_eval(obj, "^(1, 0)", &v);
  ASSERT_EQ(value_int(&v), 1);
  value_reset(&v);

  fscript_eval(obj, "^(0, 1)", &v);
  ASSERT_EQ(value_int(&v), 1);
  value_reset(&v);

  fscript_eval(obj, "^(1, 2)", &v);
  ASSERT_EQ(value_int(&v), 3);
  value_reset(&v);

  TK_OBJECT_UNREF(obj);
}

TEST(FScript, bit_or) {
  value_t v;
  tk_object_t* obj = object_default_create();

  fscript_eval(obj, "|(1, 1)", &v);
  ASSERT_EQ(value_int(&v), 1);
  value_reset(&v);

  fscript_eval(obj, "|(1, 2)", &v);
  ASSERT_EQ(value_int(&v), 3);
  value_reset(&v);

  TK_OBJECT_UNREF(obj);
}

TEST(FScript, bit_not) {
  value_t v;
  tk_object_t* obj = object_default_create();

  fscript_eval(obj, "~(1)", &v);
  ASSERT_EQ(value_int(&v), ~1);
  value_reset(&v);

  fscript_eval(obj, "~(u8(1))", &v);
  ASSERT_EQ(value_uint8(&v), UINT8_MAX - 1);
  value_reset(&v);

  fscript_eval(obj, "~(u16(1))", &v);
  ASSERT_EQ(value_uint16(&v), UINT16_MAX - 1);
  value_reset(&v);

  fscript_eval(obj, "~(u32(1))", &v);
  ASSERT_EQ(value_uint32(&v), UINT32_MAX - 1);
  value_reset(&v);

  fscript_eval(obj, "~(u64(1))", &v);
  ASSERT_EQ(value_uint64(&v), UINT64_MAX - 1);
  value_reset(&v);

  TK_OBJECT_UNREF(obj);
}

TEST(FScript, less) {
  value_t v;
  tk_object_t* obj = object_default_create();

  fscript_eval(obj, "<(1, 2)", &v);
  ASSERT_EQ(value_bool(&v), true);
  value_reset(&v);

  fscript_eval(obj, "<(2, 1)", &v);
  ASSERT_EQ(value_bool(&v), false);
  value_reset(&v);

  TK_OBJECT_UNREF(obj);
}

TEST(FScript, le) {
  value_t v;
  tk_object_t* obj = object_default_create();

  fscript_eval(obj, "<=(1, 2)", &v);
  ASSERT_EQ(value_bool(&v), true);
  value_reset(&v);

  fscript_eval(obj, "<=(2, 1)", &v);
  ASSERT_EQ(value_bool(&v), false);
  value_reset(&v);

  TK_OBJECT_UNREF(obj);
}

TEST(FScript, great) {
  value_t v;
  tk_object_t* obj = object_default_create();

  fscript_eval(obj, ">(1, 2)", &v);
  ASSERT_EQ(value_bool(&v), false);
  value_reset(&v);

  fscript_eval(obj, ">(2, 1)", &v);
  ASSERT_EQ(value_bool(&v), true);
  value_reset(&v);

  TK_OBJECT_UNREF(obj);
}

TEST(FScript, ge) {
  value_t v;
  tk_object_t* obj = object_default_create();

  fscript_eval(obj, "ge(1, 2)", &v);
  ASSERT_EQ(value_bool(&v), false);
  value_reset(&v);

  fscript_eval(obj, "ge(2, 1)", &v);
  ASSERT_EQ(value_bool(&v), true);
  value_reset(&v);

  TK_OBJECT_UNREF(obj);
}

TEST(FScript, eq) {
  value_t v;
  tk_object_t* obj = object_default_create();

  fscript_eval(obj, "eq(1, 2)", &v);
  ASSERT_EQ(value_bool(&v), false);
  value_reset(&v);

  fscript_eval(obj, "eq(2, 2)", &v);
  ASSERT_EQ(value_bool(&v), true);
  value_reset(&v);

  fscript_eval(obj, "eq(\"2\", \"2\")", &v);
  ASSERT_EQ(value_bool(&v), true);
  value_reset(&v);
  TK_OBJECT_UNREF(obj);
}

TEST(FScript, trim) {
  value_t v;
  tk_object_t* obj = object_default_create();

  fscript_eval(obj, "trim(\" aaa \")", &v);
  ASSERT_STREQ(value_str(&v), "aaa");
  value_reset(&v);

  fscript_eval(obj, "trim(\"aaa \")", &v);
  ASSERT_STREQ(value_str(&v), "aaa");
  value_reset(&v);

  fscript_eval(obj, "trim(\"aaa \") + str(123)", &v);
  ASSERT_STREQ(value_str(&v), "aaa123");
  value_reset(&v);

  TK_OBJECT_UNREF(obj);
}

TEST(FScript, str_start_with) {
  value_t v;
  tk_object_t* obj = object_default_create();

  fscript_eval(obj, "str_start_with('AWTK', 'AW')", &v);
  ASSERT_EQ(value_bool(&v), TRUE);
  value_reset(&v);

  fscript_eval(obj, "str_start_with('AWTK', 'ABC')", &v);
  ASSERT_EQ(value_bool(&v), FALSE);
  value_reset(&v);

  TK_OBJECT_UNREF(obj);
}

TEST(FScript, str_end_with) {
  value_t v;
  tk_object_t* obj = object_default_create();

  fscript_eval(obj, "str_end_with('AWTK', 'TK')", &v);
  ASSERT_EQ(value_bool(&v), TRUE);
  value_reset(&v);

  fscript_eval(obj, "str_end_with('AWTK', 'WT')", &v);
  ASSERT_EQ(value_bool(&v), FALSE);
  value_reset(&v);

  TK_OBJECT_UNREF(obj);
}

TEST(FScript, strcasecmp) {
  value_t v;
  tk_object_t* obj = object_default_create();

  fscript_eval(obj, "strcasecmp('AbC', 'abc')", &v);
  ASSERT_EQ(value_int(&v), 0);
  value_reset(&v);

  fscript_eval(obj, "strcasecmp('a', 'b')", &v);
  ASSERT_LT(value_int(&v), 0);
  value_reset(&v);

  fscript_eval(obj, "strncasecmp('AbC', 'ab', 2)", &v);
  ASSERT_EQ(value_int(&v), 0);
  value_reset(&v);

  fscript_eval(obj, "strncasecmp('AbC', 'ab', 3)", &v);
  ASSERT_NE(value_int(&v), 0);
  value_reset(&v);

  TK_OBJECT_UNREF(obj);
}

TEST(FScript, len) {
  value_t v;
  tk_object_t* obj = object_default_create();

  fscript_eval(obj, "len(\"aaa\")", &v);
  ASSERT_EQ(value_int(&v), 3);
  value_reset(&v);

  fscript_eval(obj, "len(\"\")", &v);
  ASSERT_EQ(value_int(&v), 0);
  value_reset(&v);

  TK_OBJECT_UNREF(obj);
}

TEST(FScript, toupper) {
  value_t v;
  tk_object_t* obj = object_default_create();

  fscript_eval(obj, "toupper(\"aaa\")", &v);
  ASSERT_STREQ(value_str(&v), "AAA");
  value_reset(&v);

  fscript_eval(obj, "trim(\"AAA\")", &v);
  ASSERT_STREQ(value_str(&v), "AAA");
  value_reset(&v);

  fscript_eval(obj, "toupper(\"aaa\") + str(123)", &v);
  ASSERT_STREQ(value_str(&v), "AAA123");
  value_reset(&v);

  TK_OBJECT_UNREF(obj);
}

TEST(FScript, tolower) {
  value_t v;
  tk_object_t* obj = object_default_create();

  fscript_eval(obj, "tolower(\"aaa\")", &v);
  ASSERT_STREQ(value_str(&v), "aaa");
  value_reset(&v);

  fscript_eval(obj, "tolower(\"AAA\")", &v);
  ASSERT_STREQ(value_str(&v), "aaa");
  value_reset(&v);

  fscript_eval(obj, "tolower(\"AAA\") + str(123)", &v);
  ASSERT_STREQ(value_str(&v), "aaa123");
  value_reset(&v);

  TK_OBJECT_UNREF(obj);
}

TEST(FScript, replace) {
  value_t v;
  tk_object_t* obj = object_default_create();

  fscript_eval(obj, "replace(\"aaa\", \"a\", \"B\")", &v);
  ASSERT_STREQ(value_str(&v), "BBB");
  value_reset(&v);

  fscript_eval(obj, "replace(\"aaa123\", \"a\", \"\")", &v);
  ASSERT_STREQ(value_str(&v), "123");
  value_reset(&v);

  fscript_eval(obj, "replace(\"aaa123\", \"a\", \"\") + str(456)", &v);
  ASSERT_STREQ(value_str(&v), "123456");
  value_reset(&v);

  TK_OBJECT_UNREF(obj);
}

TEST(FScript, contains) {
  value_t v;
  tk_object_t* obj = object_default_create();

  fscript_eval(obj, "contains(\"aaa\", \"a\")", &v);
  ASSERT_EQ(value_bool(&v), true);
  value_reset(&v);

  fscript_eval(obj, "contains(\"aaa\", \"A\")", &v);
  ASSERT_EQ(value_bool(&v), false);
  value_reset(&v);

  TK_OBJECT_UNREF(obj);
}

TEST(FScript, substr) {
  value_t v;
  tk_object_t* obj = object_default_create();

  fscript_eval(obj, "substr(\"1234567\", 1, 3)", &v);
  ASSERT_STREQ(value_str(&v), "234");
  value_reset(&v);

  fscript_eval(obj, "substr(\"1234567\", 0, 3)", &v);
  ASSERT_STREQ(value_str(&v), "123");
  value_reset(&v);

  fscript_eval(obj, "substr(\"1234567\", 0, 300)", &v);
  ASSERT_STREQ(value_str(&v), "1234567");
  value_reset(&v);

  fscript_eval(obj, "substr(\"1234567\", 1, 3) + str(123)", &v);
  ASSERT_STREQ(value_str(&v), "234123");
  value_reset(&v);

  TK_OBJECT_UNREF(obj);
}

TEST(FScript, min) {
  value_t v;
  tk_object_t* obj = object_default_create();

  fscript_eval(obj, "min(100, 50)", &v);
  ASSERT_EQ(value_int(&v), 50);
  value_reset(&v);

  fscript_eval(obj, "min(50, 100)", &v);
  ASSERT_EQ(value_int(&v), 50);
  value_reset(&v);

  TK_OBJECT_UNREF(obj);
}

TEST(FScript, max) {
  value_t v;
  tk_object_t* obj = object_default_create();

  fscript_eval(obj, "max(100, 50)", &v);
  ASSERT_EQ(value_int(&v), 100);
  value_reset(&v);

  fscript_eval(obj, "max(50, 100)", &v);
  ASSERT_EQ(value_int(&v), 100);
  value_reset(&v);

  TK_OBJECT_UNREF(obj);
}

TEST(FScript, clamp) {
  value_t v;
  tk_object_t* obj = object_default_create();

  fscript_eval(obj, "clamp(100, 50, 200)", &v);
  ASSERT_EQ(value_int(&v), 100);
  value_reset(&v);

  fscript_eval(obj, "clamp(10, 50, 200)", &v);
  ASSERT_EQ(value_int(&v), 50);
  value_reset(&v);

  fscript_eval(obj, "clamp(1000, 50, 200)", &v);
  ASSERT_EQ(value_int(&v), 200);
  value_reset(&v);

  TK_OBJECT_UNREF(obj);
}

TEST(FScript, pow) {
  value_t v;
  tk_object_t* obj = object_default_create();

  fscript_eval(obj, "pow(3, 2)", &v);
  ASSERT_EQ(value_int(&v), 9);
  value_reset(&v);

  fscript_eval(obj, "pow(3, 0)", &v);
  ASSERT_EQ(value_int(&v), 1);
  value_reset(&v);

  TK_OBJECT_UNREF(obj);
}

TEST(FScript, pow10) {
  value_t v;
  tk_object_t* obj = object_default_create();

  fscript_eval(obj, "pow10(2)", &v);
  ASSERT_EQ(value_int(&v), 100);
  value_reset(&v);

  fscript_eval(obj, "pow10(1)", &v);
  ASSERT_EQ(value_int(&v), 10);
  value_reset(&v);

  TK_OBJECT_UNREF(obj);
}

TEST(FScript, log10) {
  value_t v;
  tk_object_t* obj = object_default_create();

  fscript_eval(obj, "log10(100)", &v);
  ASSERT_EQ(value_int(&v), 2);
  value_reset(&v);

  fscript_eval(obj, "log10(10)", &v);
  ASSERT_EQ(value_int(&v), 1);
  value_reset(&v);

  TK_OBJECT_UNREF(obj);
}

TEST(FScript, member_var) {
  value_t v;
  tk_object_t* obj = object_default_create();

  fscript_eval(obj, "member_var(aaa)", &v);
  ASSERT_EQ(value_bool(&v), TRUE);
  value_reset(&v);

  TK_OBJECT_UNREF(obj);
}

TEST(FScript, global_var) {
  value_t v;
  tk_object_t* obj = object_default_create();

  fscript_eval(obj, "global_var(aaa)", &v);
  ASSERT_EQ(value_bool(&v), TRUE);
  value_reset(&v);

  TK_OBJECT_UNREF(obj);
}

TEST(FScript, define_param) {
  value_t v;
  tk_object_t* obj = object_default_create();

  fscript_eval(obj, "define_param(aaa)", &v);
  value_reset(&v);

  TK_OBJECT_UNREF(obj);
}

TEST(FScript, sqrt) {
  value_t v;
  tk_object_t* obj = object_default_create();

  fscript_eval(obj, "sqrt(4)", &v);
  ASSERT_EQ(value_int(&v), 2);
  value_reset(&v);

  TK_OBJECT_UNREF(obj);
}

TEST(FScript, complex) {
  value_t v;
  tk_object_t* obj = object_default_create();

  fscript_eval(obj, "sub(sum(sqrt(4), sqrt(9)), 1)", &v);
  ASSERT_EQ(value_int(&v), 4);
  value_reset(&v);

  fscript_eval(obj, "if(true, 123, sub(sum(sqrt(4), sqrt(9)), 1))", &v);
  ASSERT_EQ(value_int(&v), 123);
  value_reset(&v);

  fscript_eval(obj, "if(false, 123, sub(sum(sqrt(4), sqrt(9)), 1))", &v);
  ASSERT_EQ(value_int(&v), 4);
  value_reset(&v);

  fscript_eval(obj, "sqrt(if(<(3, 1), 123, sub(sum(sqrt(4), sqrt(9)), 1)))", &v);
  ASSERT_EQ(value_int(&v), 2);
  value_reset(&v);

  TK_OBJECT_UNREF(obj);
}

static ret_t func_foo(fscript_t* fscript, fscript_args_t* args, value_t* v) {
  value_set_int(v, 123);

  return RET_OK;
}

TEST(FScript, func) {
  value_t v;
  tk_object_t* obj = object_default_create();
  tk_object_set_prop_pointer(obj, "function.foo", (void*)func_foo);

  fscript_eval(obj, "foo()", &v);
  ASSERT_EQ(value_int(&v), 123);
  value_reset(&v);

  TK_OBJECT_UNREF(obj);
}

TEST(FExr, term1) {
  value_t v;
  tk_object_t* obj = object_default_create();

  fscript_eval(obj, "2", &v);
  ASSERT_EQ(value_int(&v), 2);
  value_reset(&v);

  TK_OBJECT_UNREF(obj);
}

TEST(FExr, term2) {
  value_t v;
  tk_object_t* obj = object_default_create();

  fscript_eval(obj, "(2)", &v);
  ASSERT_EQ(value_int(&v), 2);
  value_reset(&v);

  fscript_eval(obj, "( 2 + 2 )", &v);
  ASSERT_EQ(value_int(&v), 4);
  value_reset(&v);

  fscript_eval(obj, "( 2+2 )", &v);
  ASSERT_EQ(value_int(&v), 4);
  value_reset(&v);

  TK_OBJECT_UNREF(obj);
}

TEST(FExr, term3) {
  value_t v;
  tk_object_t* obj = object_default_create();

  fscript_eval(obj, "sqrt(4)", &v);
  ASSERT_EQ(value_int(&v), 2);
  value_reset(&v);

  fscript_eval(obj, "sum(4,4)", &v);
  ASSERT_EQ(value_int(&v), 8);
  value_reset(&v);

  fscript_eval(obj, "sum( 4 , 2, 2)", &v);
  ASSERT_EQ(value_int(&v), 8);
  value_reset(&v);

  TK_OBJECT_UNREF(obj);
}

TEST(FExr, sum) {
  value_t v;
  tk_object_t* obj = object_default_create();

  fscript_eval(obj, "1+1", &v);
  ASSERT_EQ(value_int(&v), 2);
  value_reset(&v);

  fscript_eval(obj, "1+(1)", &v);
  ASSERT_EQ(value_int(&v), 2);
  value_reset(&v);

  fscript_eval(obj, "(1)+(1)", &v);
  ASSERT_EQ(value_int(&v), 2);
  value_reset(&v);

  fscript_eval(obj, "(1+1)+(1+1)", &v);
  ASSERT_EQ(value_int(&v), 4);
  value_reset(&v);

  fscript_eval(obj, "sum(1+1)+sum(1+1)", &v);
  ASSERT_EQ(value_int(&v), 4);
  value_reset(&v);

  fscript_eval(obj, "1-1", &v);
  ASSERT_EQ(value_int(&v), 0);
  value_reset(&v);

  fscript_eval(obj, "1-(1)", &v);
  ASSERT_EQ(value_int(&v), 0);
  value_reset(&v);

  fscript_eval(obj, "(1)-(1)", &v);
  ASSERT_EQ(value_int(&v), 0);
  value_reset(&v);

  fscript_eval(obj, "(1+1)-(1+1)", &v);
  ASSERT_EQ(value_int(&v), 0);
  value_reset(&v);

  fscript_eval(obj, "sum(1+1)-sum(1+1)", &v);
  ASSERT_EQ(value_int(&v), 0);
  value_reset(&v);

  fscript_eval(obj, "str(123) + str(456)", &v);
  ASSERT_STREQ(value_str(&v), "123456");
  value_reset(&v);

  TK_OBJECT_UNREF(obj);
}

TEST(FExr, product) {
  value_t v;
  tk_object_t* obj = object_default_create();

  fscript_eval(obj, "1*1", &v);
  ASSERT_EQ(value_int(&v), 1);
  value_reset(&v);

  fscript_eval(obj, "1*(1)", &v);
  ASSERT_EQ(value_int(&v), 1);
  value_reset(&v);

  fscript_eval(obj, "(1)*(1)", &v);
  ASSERT_EQ(value_int(&v), 1);
  value_reset(&v);

  fscript_eval(obj, "(1+1)*(1+1)", &v);
  ASSERT_EQ(value_int(&v), 4);
  value_reset(&v);

  fscript_eval(obj, "sum(1+1)*sum(1+1)", &v);
  ASSERT_EQ(value_int(&v), 4);
  value_reset(&v);

  fscript_eval(obj, "1/1", &v);
  ASSERT_EQ(value_int(&v), 1);
  value_reset(&v);

  fscript_eval(obj, "1/(1)", &v);
  ASSERT_EQ(value_int(&v), 1);
  value_reset(&v);

  fscript_eval(obj, "(1)/(1)", &v);
  ASSERT_EQ(value_int(&v), 1);
  value_reset(&v);

  fscript_eval(obj, "(1+1)/(1+1)", &v);
  ASSERT_EQ(value_int(&v), 1);
  value_reset(&v);

  fscript_eval(obj, "sum(1+1)/sum(1+1)", &v);
  ASSERT_EQ(value_int(&v), 1);
  value_reset(&v);

  TK_OBJECT_UNREF(obj);
}

TEST(FExr, or) {
  value_t v;
  tk_object_t* obj = object_default_create();

  fscript_eval(obj, "true||true", &v);
  ASSERT_EQ(value_bool(&v), true);
  value_reset(&v);

  fscript_eval(obj, "true||false", &v);
  ASSERT_EQ(value_bool(&v), true);
  value_reset(&v);

  fscript_eval(obj, "true||0", &v);
  ASSERT_EQ(value_bool(&v), true);
  value_reset(&v);

  fscript_eval(obj, "false||false", &v);
  ASSERT_EQ(value_bool(&v), false);
  value_reset(&v);

  TK_OBJECT_UNREF(obj);
}

TEST(FExr, and) {
  value_t v;
  tk_object_t* obj = object_default_create();

  fscript_eval(obj, "true && true", &v);
  ASSERT_EQ(value_bool(&v), true);
  value_reset(&v);

  fscript_eval(obj, "true&&false", &v);
  ASSERT_EQ(value_bool(&v), false);
  value_reset(&v);

  fscript_eval(obj, "true && 0", &v);
  ASSERT_EQ(value_bool(&v), false);
  value_reset(&v);

  fscript_eval(obj, "false && false", &v);
  ASSERT_EQ(value_bool(&v), false);
  value_reset(&v);

  TK_OBJECT_UNREF(obj);
}

TEST(FExr, bit_or) {
  value_t v;
  tk_object_t* obj = object_default_create();

  fscript_eval(obj, "1|2", &v);
  ASSERT_EQ(value_int(&v), 3);
  value_reset(&v);

  fscript_eval(obj, "1|1", &v);
  ASSERT_EQ(value_int(&v), 1);
  value_reset(&v);

  fscript_eval(obj, "1|0", &v);
  ASSERT_EQ(value_int(&v), 1);
  value_reset(&v);

  fscript_eval(obj, "3|0", &v);
  ASSERT_EQ(value_int(&v), 3);
  value_reset(&v);

  TK_OBJECT_UNREF(obj);
}

TEST(FExr, bit_and) {
  value_t v;
  tk_object_t* obj = object_default_create();

  fscript_eval(obj, "1&2", &v);
  ASSERT_EQ(value_int(&v), 0);
  value_reset(&v);

  fscript_eval(obj, "1&1", &v);
  ASSERT_EQ(value_int(&v), 1);
  value_reset(&v);

  fscript_eval(obj, "1&0", &v);
  ASSERT_EQ(value_int(&v), 0);
  value_reset(&v);

  fscript_eval(obj, "3 & 0", &v);
  ASSERT_EQ(value_int(&v), 0);
  value_reset(&v);

  TK_OBJECT_UNREF(obj);
}

TEST(FExr, if) {
  value_t v;
  tk_object_t* obj = object_default_create();

  fscript_eval(obj, "1<2?1:2", &v);
  ASSERT_EQ(value_int(&v), 1);
  value_reset(&v);

  fscript_eval(obj, "1>2?1:2", &v);
  ASSERT_EQ(value_int(&v), 2);
  value_reset(&v);

  fscript_eval(obj, "(1<2)?1:2", &v);
  ASSERT_EQ(value_int(&v), 1);
  value_reset(&v);

  fscript_eval(obj, "(1>2)?(1):(2)", &v);
  ASSERT_EQ(value_int(&v), 2);
  value_reset(&v);

  TK_OBJECT_UNREF(obj);
}

TEST(FExr, unary) {
  value_t v;
  tk_object_t* obj = object_default_create();

  fscript_eval(obj, "!true", &v);
  ASSERT_EQ(value_bool(&v), FALSE);
  value_reset(&v);

  fscript_eval(obj, "!!true", &v);
  ASSERT_EQ(value_bool(&v), TRUE);
  value_reset(&v);

  fscript_eval(obj, "!!!true", &v);
  ASSERT_EQ(value_bool(&v), FALSE);
  value_reset(&v);

  fscript_eval(obj, "~1", &v);
  ASSERT_EQ(value_int32(&v), -2);
  value_reset(&v);

  fscript_eval(obj, "~~1", &v);
  ASSERT_EQ(value_uint32(&v), 1u);
  value_reset(&v);

  fscript_eval(obj, "~~~1", &v);
  ASSERT_EQ(value_uint32(&v), (uint32_t)-2);
  value_reset(&v);

  TK_OBJECT_UNREF(obj);
}

TEST(FExr, var) {
  value_t v;
  tk_object_t* obj = object_default_create();

  fscript_eval(obj, "set(a,100);(a+100)*2", &v);
  ASSERT_EQ(value_int(&v), 400);
  value_reset(&v);

  fscript_eval(obj, "set(a,100);set(a, (a+100)*2);a+100", &v);
  ASSERT_EQ(value_int(&v), 500);
  value_reset(&v);

  TK_OBJECT_UNREF(obj);
}

TEST(FExr, var_name) {
  value_t v;
  tk_object_t* obj = object_default_create();

  fscript_eval(obj, "set(a.b.c,100);(a.b.c+100)*2", &v);
  ASSERT_EQ(value_int(&v), 400);
  value_reset(&v);

  fscript_eval(obj, "set(a.b.c#size,100);(a.b.c#size+100)*2", &v);
  ASSERT_EQ(value_int(&v), 400);
  value_reset(&v);

  fscript_eval(obj, "set(a.b.c[0]#size,100);(a.b.c[0]#size+100)*2", &v);
  ASSERT_EQ(value_int(&v), 400);
  value_reset(&v);

  TK_OBJECT_UNREF(obj);
}

TEST(FExpr, not_eq) {
  value_t v;
  tk_object_t* obj = object_default_create();

  fscript_eval(obj, "1 != 2", &v);
  ASSERT_EQ(value_bool(&v), true);
  value_reset(&v);

  fscript_eval(obj, "2!=2", &v);
  ASSERT_EQ(value_bool(&v), false);
  value_reset(&v);

  fscript_eval(obj, "1.0 != 2.0", &v);
  ASSERT_EQ(value_bool(&v), true);
  value_reset(&v);

  fscript_eval(obj, "2.0!=2.0", &v);
  ASSERT_EQ(value_bool(&v), false);
  value_reset(&v);

  fscript_eval(obj, "\"a\" != \"a\"", &v);
  ASSERT_EQ(value_bool(&v), false);
  value_reset(&v);

  fscript_eval(obj, "\"a\" != \"b\"", &v);
  ASSERT_EQ(value_bool(&v), true);
  value_reset(&v);

  TK_OBJECT_UNREF(obj);
}

TEST(FScript, global_func) {
  value_t v;
  tk_object_t* obj = object_default_create();
  fscript_register_func("foobar", func_foo);

  fscript_eval(obj, "foobar()", &v);
  ASSERT_EQ(value_int(&v), 123);
  value_reset(&v);

  TK_OBJECT_UNREF(obj);
}

TEST(FExr, var_dollar) {
  value_t v;
  tk_object_t* obj = object_default_create();

  fscript_eval(obj, "aaa+\"b\"", &v);
  ASSERT_STREQ(value_str(&v), "aaab");
  value_reset(&v);

  fscript_eval(obj, "$aaa+\"b\"", &v);
  ASSERT_STREQ(value_str(&v), TK_VALUE_UNDEFINED "b");
  value_reset(&v);

  TK_OBJECT_UNREF(obj);
}

TEST(FExr, error) {
  value_t v;
  tk_object_t* obj = object_default_create();

  fscript_eval(obj, "sin();has_error()", &v);
  ASSERT_EQ(value_bool(&v), TRUE);
  value_reset(&v);

  fscript_eval(obj, "sin(1);has_error()", &v);
  ASSERT_EQ(value_bool(&v), FALSE);
  value_reset(&v);

  TK_OBJECT_UNREF(obj);
}

TEST(FExr, clear_error) {
  value_t v;
  tk_object_t* obj = object_default_create();

  fscript_eval(obj, "sin();clear_error();has_error()", &v);
  ASSERT_EQ(value_bool(&v), FALSE);
  value_reset(&v);

  TK_OBJECT_UNREF(obj);
}

TEST(FExr, if_statement1) {
  value_t v;
  tk_object_t* obj = object_default_create();

  fscript_eval(obj, "if(1) {1} else {2}", &v);
  ASSERT_EQ(value_int(&v), 1);
  value_reset(&v);

  TK_OBJECT_UNREF(obj);
}

TEST(FExr, if_statement2) {
  value_t v;
  tk_object_t* obj = object_default_create();

  fscript_eval(obj, "if(false) {1} else {2}", &v);
  ASSERT_EQ(value_int(&v), 2);
  value_reset(&v);

  TK_OBJECT_UNREF(obj);
}

TEST(FExr, while_statement1) {
  value_t v;
  tk_object_t* obj = object_default_create();

  fscript_eval(obj, "abc=0;while(abc<100) {abc = abc+1};abc", &v);
  ASSERT_EQ(value_int(&v), 100);
  value_reset(&v);

  TK_OBJECT_UNREF(obj);
}

TEST(FExr, for_statement1) {
  value_t v;
  tk_object_t* obj = object_default_create();

  fscript_eval(obj, "abc=0;for(a=0;a < 100; a=a+1) {abc = abc+1};abc", &v);
  ASSERT_EQ(value_int(&v), 100);
  value_reset(&v);

  TK_OBJECT_UNREF(obj);
}

TEST(FExr, until_statement1) {
  value_t v;
  tk_object_t* obj = object_default_create();

  fscript_eval(obj, "abc=0;until(abc>=100) {abc = abc+1};abc", &v);
  ASSERT_EQ(value_int(&v), 100);
  value_reset(&v);

  TK_OBJECT_UNREF(obj);
}

TEST(FExr, repeat_times_statement1) {
  value_t v;
  tk_object_t* obj = object_default_create();

  fscript_eval(obj, "abc=0;repeat_times(100) {abc = abc+1};abc", &v);
  ASSERT_EQ(value_int(&v), 100);
  value_reset(&v);

  TK_OBJECT_UNREF(obj);
}

TEST(FExr, repeat_statement1) {
  value_t v;
  tk_object_t* obj = object_default_create();

  fscript_eval(obj, "abc=0;repeat(i, 0, 100, 1) {abc = abc+1};abc", &v);
  ASSERT_EQ(value_int(&v), 100);
  value_reset(&v);

  TK_OBJECT_UNREF(obj);
}

TEST(FExr, repeat_statement11) {
  value_t v;
  tk_object_t* obj = object_default_create();

  fscript_eval(obj, "abc=0;repeat(i, 10, 100, 1) {abc = abc+1};abc", &v);
  ASSERT_EQ(value_int(&v), 90);
  value_reset(&v);

  TK_OBJECT_UNREF(obj);
}

TEST(FExr, repeat_statement12) {
  value_t v;
  tk_object_t* obj = object_default_create();

  fscript_eval(obj, "abc=0;repeat(i, 100, 0, -1) {abc = abc+1};abc", &v);
  ASSERT_EQ(value_int(&v), 100);
  value_reset(&v);

  TK_OBJECT_UNREF(obj);
}

TEST(FExr, repeat_statement13) {
  value_t v;
  tk_object_t* obj = object_default_create();

  fscript_eval(obj, "abc=0;repeat(i, 0, 10, 1) {abc = abc+i};abc", &v);
  ASSERT_EQ(value_int(&v), 45);
  value_reset(&v);

  TK_OBJECT_UNREF(obj);
}

TEST(FExr, repeat_statement14) {
  value_t v;
  tk_object_t* obj = object_default_create();

  fscript_eval(obj,
               "var s = 0;\
var i = 0;\
repeat(i, 0, 100, 1) {;\
  s = s + i;\
}\
repeat(a, 0, 100, 1) {\
  s = s + a;\
}\
print(s)\
s",
               &v);
  ASSERT_EQ(value_int(&v), 9900);
  value_reset(&v);

  TK_OBJECT_UNREF(obj);
}

TEST(FExr, while_statement2) {
  value_t v;
  tk_object_t* obj = object_default_create();

  fscript_eval(obj, "abc=0;while(abc<100) {abc = abc+1;if(abc > 50) {break}};abc", &v);
  ASSERT_EQ(value_int(&v), 51);
  value_reset(&v);

  TK_OBJECT_UNREF(obj);
}

TEST(FExr, for_statement2) {
  value_t v;
  tk_object_t* obj = object_default_create();

  fscript_eval(obj, "abc=0;for(a=0;a < 100; a=a+1) {abc = abc+1;if(abc > 50) {break}};abc", &v);
  ASSERT_EQ(value_int(&v), 51);
  value_reset(&v);

  TK_OBJECT_UNREF(obj);
}

TEST(FExr, until_statement2) {
  value_t v;
  tk_object_t* obj = object_default_create();

  fscript_eval(obj, "abc=0;until(abc>=100) {abc = abc+1;if(abc > 50) {break}};abc", &v);
  ASSERT_EQ(value_int(&v), 51);
  value_reset(&v);

  TK_OBJECT_UNREF(obj);
}

TEST(FExr, repeat_times_statement2) {
  value_t v;
  tk_object_t* obj = object_default_create();

  fscript_eval(obj, "abc=0;repeat_times(100) {abc = abc+1;if(abc > 50) {break}};abc", &v);
  ASSERT_EQ(value_int(&v), 51);
  value_reset(&v);

  TK_OBJECT_UNREF(obj);
}

TEST(FExr, repeat_statement2) {
  value_t v;
  tk_object_t* obj = object_default_create();

  fscript_eval(obj, "abc=0;repeat(a, 0, 100, 1) {abc = abc+1;if(abc > 50) {break}};abc", &v);
  ASSERT_EQ(value_int(&v), 51);
  value_reset(&v);

  TK_OBJECT_UNREF(obj);
}

TEST(FExr, repeat_statement21) {
  value_t v;
  tk_object_t* obj = object_default_create();

  fscript_eval(obj, "abc=0;repeat(a, 100, 0, -1) {abc = abc+1;if(abc > 50) {break}};abc", &v);
  ASSERT_EQ(value_int(&v), 51);
  value_reset(&v);

  TK_OBJECT_UNREF(obj);
}

TEST(FExr, while_statement3) {
  value_t v;
  tk_object_t* obj = object_default_create();

  fscript_eval(obj, "a=0;b=0;while(a<100) {a=a+1;if((a > 20) && (a<=50)) {continue};b=b+1};b", &v);
  ASSERT_EQ(value_int(&v), 70);
  value_reset(&v);

  TK_OBJECT_UNREF(obj);
}

TEST(FExr, for_statement3) {
  value_t v;
  tk_object_t* obj = object_default_create();

  fscript_eval(
      obj, "a=0;b=0;for(aa=0;aa < 100; aa=aa+1) {a=a+1;if((a > 20) && (a<=50)) {continue};b=b+1};b",
      &v);
  ASSERT_EQ(value_int(&v), 70);
  value_reset(&v);

  TK_OBJECT_UNREF(obj);
}

TEST(FExr, until_statement3) {
  value_t v;
  tk_object_t* obj = object_default_create();

  fscript_eval(obj, "a=0;b=0;until(a>=100) {a=a+1;if((a > 20) && (a<=50)) {continue};b=b+1};b", &v);
  ASSERT_EQ(value_int(&v), 70);
  value_reset(&v);

  TK_OBJECT_UNREF(obj);
}

TEST(FExr, repeat_times_statement3) {
  value_t v;
  tk_object_t* obj = object_default_create();

  fscript_eval(obj, "a=0;b=0;repeat_times(100) {a=a+1;if((a > 20) && (a<=50)) {continue};b=b+1};b",
               &v);
  ASSERT_EQ(value_int(&v), 70);
  value_reset(&v);

  TK_OBJECT_UNREF(obj);
}

TEST(FExr, repeat_statement3) {
  value_t v;
  tk_object_t* obj = object_default_create();

  fscript_eval(
      obj, "a=0;b=0;repeat(aaa, 0, 100, 1) {a=a+1;if((a > 20) && (a<=50)) {continue};b=b+1};b", &v);
  ASSERT_EQ(value_int(&v), 70);
  value_reset(&v);

  TK_OBJECT_UNREF(obj);
}

TEST(FExr, syntax_check) {
  tk_object_t* obj = object_default_create();
  fscript_parser_error_t error;
  fscript_syntax_check(obj, "1", &error);
  ASSERT_EQ(error.message, (const char*)NULL);
  fscript_parser_error_deinit(&error);

  fscript_syntax_check(obj, "1 <", &error);
  ASSERT_STREQ(error.message, "expect an expression");
  fscript_parser_error_deinit(&error);

  fscript_syntax_check(obj, "1 +", &error);
  ASSERT_STREQ(error.message, "expect an expression");
  fscript_parser_error_deinit(&error);

  fscript_syntax_check(obj, "1 /", &error);
  ASSERT_STREQ(error.message, "expect an expression");
  fscript_parser_error_deinit(&error);

  fscript_syntax_check(obj, "1 -", &error);
  ASSERT_STREQ(error.message, "expect an expression");
  fscript_parser_error_deinit(&error);

  fscript_syntax_check(obj, "(1+1", &error);
  ASSERT_STREQ(error.message, "expect )");
  ASSERT_EQ(error.row, 0);
  ASSERT_EQ(error.col, 4);
  ASSERT_EQ(error.offset, 4);
  fscript_parser_error_deinit(&error);

  fscript_syntax_check(obj, "1+1)", &error);
  ASSERT_STREQ(error.token, ")");
  ASSERT_STREQ(error.message, "unexpected token\n");
  ASSERT_EQ(error.row, 0);
  ASSERT_EQ(error.col, 4);
  ASSERT_EQ(error.offset, 4);

  fscript_parser_error_deinit(&error);

  fscript_syntax_check(obj, "create_array().size", &error);
  ASSERT_STREQ(error.message, "var can't begin with '.'");

  fscript_parser_error_deinit(&error);

  TK_OBJECT_UNREF(obj);
}

TEST(FExr, syntax_check_function) {
  tk_object_t* obj = object_default_create();
  fscript_parser_error_t error;

  fscript_syntax_check(obj, "function a() {} function a() {}", &error);

  ASSERT_STREQ(error.message, "duplicate function\n");
  fscript_parser_error_deinit(&error);
  TK_OBJECT_UNREF(obj);
}

#ifdef FSCRIPT_WITH_WIDGET
#include "widgets/button.h"
TEST(FExr, widget) {
  value_t v;
  tk_object_t* obj = object_default_create();
  widget_t* button = button_create(NULL, 10, 20, 80, 30);
  tk_object_set_prop_pointer(obj, STR_PROP_SELF, button);
  widget_set_text_utf8(button, "hello");

  fscript_eval(obj, "widget_get(\"text\")==\"hello\"", &v);
  ASSERT_EQ(value_bool(&v), TRUE);
  value_reset(&v);

  fscript_eval(obj, "widget_get(\"text\")==\"Hello\"", &v);
  ASSERT_EQ(value_bool(&v), FALSE);
  value_reset(&v);

  fscript_eval(obj, "widget_get(\"x\")==10", &v);
  ASSERT_EQ(value_bool(&v), TRUE);
  value_reset(&v);

  fscript_eval(obj, "widget_get(\"y\")==20", &v);
  ASSERT_EQ(value_bool(&v), TRUE);
  value_reset(&v);

  widget_destroy(button);
  TK_OBJECT_UNREF(obj);
}
#endif /*FSCRIPT_WITH_WIDGET*/

TEST(FExr, minus) {
  value_t v;
  tk_object_t* obj = object_default_create();

  fscript_eval(obj, "a=100;a=-a;a", &v);
  ASSERT_EQ(value_int(&v), -100);
  value_reset(&v);

  fscript_eval(obj, "a=100;a=-  a;a", &v);
  ASSERT_EQ(value_int(&v), -100);
  value_reset(&v);

  fscript_eval(obj, "a=100;a=- /*hello*/ a;a", &v);
  ASSERT_EQ(value_int(&v), -100);
  value_reset(&v);

  fscript_eval(obj, "a=100;a=0-a;a", &v);
  ASSERT_EQ(value_int(&v), -100);
  value_reset(&v);

  fscript_eval(obj, "a=100;a=---a;a", &v);
  ASSERT_EQ(value_int(&v), -100);
  value_reset(&v);

  fscript_eval(obj, "a=100;a=--a;a", &v);
  ASSERT_EQ(value_int(&v), 100);
  value_reset(&v);

  fscript_eval(obj, "a=-(100-300);a", &v);
  ASSERT_EQ(value_int(&v), 200);
  value_reset(&v);

  TK_OBJECT_UNREF(obj);
}

TEST(FExr, get) {
  value_t v;
  tk_object_t* obj = object_default_create();

  fscript_eval(obj, "value_is_valid(get(abc))", &v);
  ASSERT_EQ(value_bool(&v), FALSE);
  value_reset(&v);

  fscript_eval(obj, "abc=123;value_is_valid(get(abc))", &v);
  ASSERT_EQ(value_bool(&v), TRUE);
  value_reset(&v);

  TK_OBJECT_UNREF(obj);
}

TEST(FExr, dollar) {
  value_t v;
  tk_object_t* obj = object_default_create();

  fscript_eval(obj, "value_is_valid($abc)", &v);
  ASSERT_EQ(value_bool(&v), FALSE);
  value_reset(&v);

  fscript_eval(obj, "abc=123;value_is_valid(abc)", &v);
  ASSERT_EQ(value_bool(&v), TRUE);
  value_reset(&v);

  TK_OBJECT_UNREF(obj);
}

TEST(FExr, get_last_error) {
  value_t v;
  tk_object_t* obj = object_default_create();
  tk_object_t* error = NULL;
  fscript_eval(obj, "print(123);\nprint(len());\nget_last_error()", &v);
  error = value_object(&v);
  ASSERT_EQ(tk_object_get_prop_int(error, "code", 0), 16);
  ASSERT_EQ(tk_object_get_prop_int(error, "line", 0), 1);
  ASSERT_EQ(tk_object_get_prop_int(error, "col", 0), 10);
  ASSERT_STREQ(tk_object_get_prop_str(error, "message"), "args->size == 1 not satisfied.");
  value_reset(&v);

  TK_OBJECT_UNREF(obj);
}

TEST(FExr, chinese_var) {
  value_t v;
  char code[128];
  const wchar_t* wcode = L"set(变量,100);(变量+100)*2";
  tk_object_t* obj = object_default_create();

  tk_utf8_from_utf16(wcode, code, sizeof(code));
  fscript_eval(obj, code, &v);

  ASSERT_EQ(value_int(&v), 400);
  value_reset(&v);

  TK_OBJECT_UNREF(obj);
}

TEST(FScript, chinese_func) {
  value_t v;
  char code[128];
  tk_object_t* obj = object_default_create();
  const wchar_t* wcode = L"function 求和(数1,数2) {return 数1+数2;}; 求和(100, 23)";

  tk_utf8_from_utf16(wcode, code, sizeof(code));
  fscript_eval(obj, code, &v);

  ASSERT_EQ(value_int(&v), 123);
  value_reset(&v);

  TK_OBJECT_UNREF(obj);
}

TEST(FExr, global) {
  value_t v;
  tk_object_t* obj = object_default_create();

  fscript_eval(obj, "global.count=400;global.count", &v);
  ASSERT_EQ(value_int(&v), 400);
  fscript_eval(obj, "global.count=global.count+400;global.count", &v);
  ASSERT_EQ(value_int(&v), 800);
  fscript_eval(obj, "global.count=global.count+400;global.count", &v);
  ASSERT_EQ(value_int(&v), 1200);
  value_reset(&v);

  TK_OBJECT_UNREF(obj);
}

TEST(FExr, totitle) {
  value_t v;
  tk_object_t* obj = object_default_create();

  fscript_eval(obj, "totitle(\"it is ok!\")", &v);
  ASSERT_STREQ(value_str(&v), "It Is Ok!");
  value_reset(&v);

  fscript_eval(obj, "totitle(\"it is ok!\") + str(123)", &v);
  ASSERT_STREQ(value_str(&v), "It Is Ok!123");
  value_reset(&v);

  TK_OBJECT_UNREF(obj);
}

TEST(FExr, text_count) {
  value_t v;
  tk_object_t* obj = object_default_create();

  fscript_eval(obj, "text_count(\"abc abc\", \"abc\")", &v);
  ASSERT_EQ(value_int(&v), 2);
  fscript_eval(obj, "text_count(\"abc abc abc\", \"abc\")", &v);
  ASSERT_EQ(value_int(&v), 3);
  value_reset(&v);

  TK_OBJECT_UNREF(obj);
}

TEST(FExr, text_reverse) {
  value_t v;
  tk_object_t* obj = object_default_create();

  fscript_eval(obj, "text_reverse(\"abc\")", &v);
  ASSERT_STREQ(value_str(&v), "cba");
  value_reset(&v);

  fscript_eval(obj, "text_reverse(\"abc\") + str(123)", &v);
  ASSERT_STREQ(value_str(&v), "cba123");
  value_reset(&v);

  TK_OBJECT_UNREF(obj);
}

TEST(FExr, usubstr) {
  value_t v;
  tk_object_t* obj = object_default_create();

  fscript_eval(obj, "usubstr('致远电子', 0, 1)", &v);
  ASSERT_STREQ(value_str(&v), "致");
  value_reset(&v);

  fscript_eval(obj, "usubstr('致远电子', 0, -1)", &v);
  ASSERT_STREQ(value_str(&v), "致远电");
  value_reset(&v);

  fscript_eval(obj, "usubstr('致远电子', -2, -1)", &v);
  ASSERT_STREQ(value_str(&v), "电");
  value_reset(&v);

  fscript_eval(obj, "usubstr('致远电子', -3)", &v);
  ASSERT_STREQ(value_str(&v), "远电子");
  value_reset(&v);

  fscript_eval(obj, "usubstr('致远电子', -3) + str(123)", &v);
  ASSERT_STREQ(value_str(&v), "远电子123");
  value_reset(&v);

  TK_OBJECT_UNREF(obj);
}

TEST(FExr, list_reverse) {
  value_t v;
  tk_object_t* obj = object_default_create();

  fscript_eval(
      obj, "a=array_create_with_str(\"1,2,3\", \",\", \"i\");array_reverse(a);array_join(a,\",\")",
      &v);
  ASSERT_STREQ(value_str(&v), "3,2,1");
  value_reset(&v);

  TK_OBJECT_UNREF(obj);
}

TEST(FExr, unset) {
  value_t v;
  tk_object_t* obj = object_default_create();

  fscript_eval(obj, "a=\"abc\";aaa=123;unset(aaa);a", &v);
  ASSERT_STREQ(value_str(&v), "abc");
  value_reset(&v);

  fscript_eval(obj, "a=\"abc\";aaa=123;unset(a);aaa", &v);
  ASSERT_EQ(value_int(&v), 123);
  value_reset(&v);

  TK_OBJECT_UNREF(obj);
}

TEST(FScript, convert1) {
  value_t v;
  tk_object_t* obj = object_default_create();

  fscript_eval(obj, "i8(\"123\")", &v);
  ASSERT_EQ(v.type == VALUE_TYPE_INT8, true);
  ASSERT_EQ(123, value_int8(&v));

  fscript_eval(obj, "u8(\"123\")", &v);
  ASSERT_EQ(v.type == VALUE_TYPE_UINT8, true);
  ASSERT_EQ(123, value_uint8(&v));

  fscript_eval(obj, "i16(\"123\")", &v);
  ASSERT_EQ(v.type == VALUE_TYPE_INT16, true);
  ASSERT_EQ(123, value_int16(&v));

  fscript_eval(obj, "u16(\"123\")", &v);
  ASSERT_EQ(v.type == VALUE_TYPE_UINT16, true);
  ASSERT_EQ(123u, value_uint16(&v));

  fscript_eval(obj, "i32(\"123\")", &v);
  ASSERT_EQ(v.type == VALUE_TYPE_INT32, true);
  ASSERT_EQ(123, value_int32(&v));

  fscript_eval(obj, "u32(\"123\")", &v);
  ASSERT_EQ(v.type == VALUE_TYPE_UINT32, true);
  ASSERT_EQ(123u, value_uint32(&v));

  fscript_eval(obj, "i64(\"123\")", &v);
  ASSERT_EQ(v.type == VALUE_TYPE_INT64, true);
  ASSERT_EQ(123, value_int64(&v));

  fscript_eval(obj, "u64(\"123\")", &v);
  ASSERT_EQ(v.type == VALUE_TYPE_UINT64, true);
  ASSERT_EQ(123u, value_uint64(&v));

  fscript_eval(obj, "f32(\"123\")", &v);
  ASSERT_EQ(v.type == VALUE_TYPE_FLOAT32, true);
  ASSERT_EQ(123, value_float32(&v));

  fscript_eval(obj, "float(\"123\")", &v);
  ASSERT_EQ(v.type == VALUE_TYPE_FLOAT32, true);
  ASSERT_EQ(123, value_float32(&v));

  fscript_eval(obj, "f64(\"123\")", &v);
  ASSERT_EQ(v.type == VALUE_TYPE_DOUBLE, true);
  ASSERT_EQ(123, value_double(&v));

  fscript_eval(obj, "double(\"123\")", &v);
  ASSERT_EQ(v.type == VALUE_TYPE_DOUBLE, true);
  ASSERT_EQ(123, value_double(&v));

  TK_OBJECT_UNREF(obj);
  value_reset(&v);
}

static ret_t my_print(fscript_t* fscript, fscript_args_t* args, value_t* result) {
  uint32_t i = 0;
  char buff[64];
  value_set_bool(result, TRUE);
  str_t* str = (str_t*)tk_object_get_prop_pointer(fscript->obj, "str");

  for (i = 0; i < args->size; i++) {
    str_append(str, value_str_ex(args->args + i, buff, sizeof(buff) - 1));
  }

  return RET_OK;
}

TEST(FScript, print) {
  value_t v;
  str_t str;
  tk_object_t* obj = object_default_create();

  str_init(&str, 10);

  tk_object_set_prop_pointer(obj, "str", &str);
  fscript_t* fscript = fscript_create(obj, "print(\"hello\")");
  fscript_set_print_func(fscript, my_print);
  fscript_exec(fscript, &v);
  ASSERT_STREQ(str.str, "hello");
  str_reset(&str);
  fscript_destroy(fscript);

  value_reset(&v);
  TK_OBJECT_UNREF(obj);
}

TEST(FScript, print_undefined1) {
  value_t v;
  str_t str;
  tk_object_t* obj = object_default_create();

  str_init(&str, 10);

  tk_object_set_prop_pointer(obj, "str", &str);
  fscript_t* fscript = fscript_create(obj, "print(1,,2)");
  fscript_set_print_func(fscript, my_print);
  fscript_exec(fscript, &v);
  ASSERT_STREQ(str.str, "1undefined2");
  str_reset(&str);
  fscript_destroy(fscript);

  value_reset(&v);
  TK_OBJECT_UNREF(obj);
}

TEST(FScript, print_undefined2) {
  value_t v;
  str_t str;
  tk_object_t* obj = object_default_create();

  str_init(&str, 10);

  tk_object_set_prop_pointer(obj, "str", &str);
  fscript_t* fscript = fscript_create(obj, "print(1,,2,)");
  fscript_set_print_func(fscript, my_print);
  fscript_exec(fscript, &v);
  ASSERT_STREQ(str.str, "1undefined2undefined");
  str_reset(&str);
  fscript_destroy(fscript);

  value_reset(&v);
  TK_OBJECT_UNREF(obj);
}

static ret_t my_on_error(void* ctx, fscript_t* fscript) {
  str_t* str = (str_t*)ctx;
  str_set(str, fscript->error_message);

  return RET_OK;
}

TEST(FScript, on_error) {
  value_t v;
  str_t str;
  tk_object_t* obj = object_default_create();

  str_init(&str, 10);
  fscript_t* fscript = fscript_create(obj, "len(1,2,3)");
  fscript_set_on_error(fscript, my_on_error, &str);
  fscript_exec(fscript, &v);

  ASSERT_STREQ(str.str, "args->size == 1 not satisfied.");
  str_reset(&str);

  value_reset(&v);
  TK_OBJECT_UNREF(obj);
  fscript_destroy(fscript);
}

TEST(FScript, while_return) {
  value_t v;
  tk_object_t* obj = object_default_create();

  fscript_eval(obj, "while(true){return}", &v);
  value_reset(&v);

  TK_OBJECT_UNREF(obj);
}

#define FUNC_CALL_NAME(func) ((char*)(func) + sizeof(fscript_func_call_t))

TEST(FScript, create_ex1) {
  tk_object_t* obj = object_default_create();
  fscript_t* fscript = fscript_create_ex(obj, "print(123)", TRUE);
  char* p = FUNC_CALL_NAME(fscript->first);
  ASSERT_STREQ(p, "expr");
  p = FUNC_CALL_NAME((fscript_func_call_t*)(value_func(fscript->first->args.args)));
  ASSERT_STREQ(p, "print");

  fscript_destroy(fscript);
  TK_OBJECT_UNREF(obj);
}

TEST(FScript, create_ex2) {
  tk_object_t* obj = object_default_create();
  fscript_t* fscript = fscript_create_ex(obj, "1+2", TRUE);
  char* p = FUNC_CALL_NAME(fscript->first);
  ASSERT_STREQ(p, "expr");
  p = FUNC_CALL_NAME((fscript_func_call_t*)(value_func(fscript->first->args.args)));
  ASSERT_STREQ(p, "+");

  fscript_destroy(fscript);
  TK_OBJECT_UNREF(obj);
}

TEST(FExr, sin) {
  value_t v1;
  value_t v2;
  tk_object_t* obj = object_default_create();

  fscript_eval(obj, "sin(3.1415926/4)", &v1);
  fscript_eval(obj, "sin_deg(45)", &v2);
  ASSERT_EQ(abs(value_double(&v1) - value_double(&v2)) < 0.001, true);

  TK_OBJECT_UNREF(obj);
}

TEST(FExr, asin) {
  value_t v1;
  value_t v2;
  tk_object_t* obj = object_default_create();

  fscript_eval(obj, "r2d(asin(sin(3.1415926/4)))", &v1);
  fscript_eval(obj, "asin_deg(sin_deg(45))", &v2);
  ASSERT_EQ(abs(value_double(&v1) - value_double(&v2)) < 0.001, true);

  TK_OBJECT_UNREF(obj);
}

TEST(FExr, cos) {
  value_t v1;
  value_t v2;
  tk_object_t* obj = object_default_create();

  fscript_eval(obj, "cos(3.1415926/4)", &v1);
  fscript_eval(obj, "cos_deg(45)", &v2);
  ASSERT_EQ(abs(value_double(&v1) - value_double(&v2)) < 0.001, true);

  TK_OBJECT_UNREF(obj);
}

TEST(FExr, acos) {
  value_t v1;
  value_t v2;
  tk_object_t* obj = object_default_create();

  fscript_eval(obj, "r2d(acos(cos(3.1415926/4)))", &v1);
  fscript_eval(obj, "acos_deg(cos_deg(45))", &v2);
  ASSERT_EQ(abs(value_double(&v1) - value_double(&v2)) < 0.001, true);

  TK_OBJECT_UNREF(obj);
}

TEST(FExr, atan) {
  value_t v1;
  value_t v2;
  tk_object_t* obj = object_default_create();

  fscript_eval(obj, "r2d(atan(tan(3.1415926/4)))", &v1);
  fscript_eval(obj, "atan_deg(tan_deg(45))", &v2);
  ASSERT_EQ(abs(value_double(&v1) - value_double(&v2)) < 0.001, true);

  TK_OBJECT_UNREF(obj);
}

TEST(FExr, atan2) {
  value_t v1;
  value_t v2;
  tk_object_t* obj = object_default_create();

  fscript_eval(obj, "r2d(atan2(1,1))", &v1);
  fscript_eval(obj, "atan2_deg(1, 1)", &v2);
  ASSERT_EQ(abs(value_double(&v1) - value_double(&v2)) < 0.001, true);

  TK_OBJECT_UNREF(obj);
}

TEST(FExr, is_xxx) {
  value_t v1;
  tk_object_t* obj = object_default_create();

  fscript_eval(obj, "is_int(1)", &v1);
  ASSERT_EQ(value_bool(&v1), TRUE);
  fscript_eval(obj, "is_int(1.5)", &v1);
  ASSERT_EQ(value_bool(&v1), FALSE);

  fscript_eval(obj, "is_odd(1)", &v1);
  ASSERT_EQ(value_bool(&v1), TRUE);
  fscript_eval(obj, "is_odd(2)", &v1);
  ASSERT_EQ(value_bool(&v1), FALSE);

  fscript_eval(obj, "is_even(2)", &v1);
  ASSERT_EQ(value_bool(&v1), TRUE);
  fscript_eval(obj, "is_even(1)", &v1);
  ASSERT_EQ(value_bool(&v1), FALSE);

  fscript_eval(obj, "is_positive(2)", &v1);
  ASSERT_EQ(value_bool(&v1), TRUE);
  fscript_eval(obj, "is_positive(-1)", &v1);
  ASSERT_EQ(value_bool(&v1), FALSE);

  fscript_eval(obj, "is_negative(-2)", &v1);
  ASSERT_EQ(value_bool(&v1), TRUE);
  fscript_eval(obj, "is_negative(1)", &v1);
  ASSERT_EQ(value_bool(&v1), FALSE);
  TK_OBJECT_UNREF(obj);
}

TEST(FExr, random0to1) {
  value_t v1;
  tk_object_t* obj = object_default_create();

  fscript_eval(obj, "random0to1()", &v1);
  ASSERT_EQ(value_double(&v1) <= 1 && value_double(&v1) >= 0, true);

  TK_OBJECT_UNREF(obj);
}

TEST(FExr, str_append) {
  value_t v1;
  tk_object_t* obj = object_default_create();

  fscript_eval(obj, "aa=\"hello \";bb=str_append(aa, \"world\");bb", &v1);
  ASSERT_STREQ(value_str(&v1), "hello world");
  value_reset(&v1);

  TK_OBJECT_UNREF(obj);
}

TEST(FExr, str_is_empty) {
  value_t v1;
  tk_object_t* obj = object_default_create();

  fscript_eval(obj, "aa=\"hello \";bb=str_is_empty(aa);bb", &v1);
  ASSERT_EQ(value_bool(&v1), FALSE);

  fscript_eval(obj, "aa=\"\";bb=str_is_empty(aa);bb", &v1);
  ASSERT_EQ(value_bool(&v1), TRUE);

  TK_OBJECT_UNREF(obj);
}

TEST(FExr, str_len) {
  value_t v1;
  tk_object_t* obj = object_default_create();

  fscript_eval(obj, "aa=\"hello \";bb=str_len(aa);bb", &v1);
  ASSERT_EQ(value_int(&v1), 6);

  fscript_eval(obj, "aa=\"\";bb=str_len(aa);bb", &v1);
  ASSERT_EQ(value_int(&v1), 0);

  TK_OBJECT_UNREF(obj);
}

TEST(FExr, char_at) {
  value_t v1;
  tk_object_t* obj = object_default_create();

  fscript_eval(obj, "char_at(\"hello\", 0)", &v1);
  ASSERT_STREQ(value_str(&v1), "h");
  value_reset(&v1);

  fscript_eval(obj, "char_at(\"hello\", 1)", &v1);
  ASSERT_STREQ(value_str(&v1), "e");
  value_reset(&v1);

  fscript_eval(obj, "char_at(\"hello\", -1)", &v1);
  ASSERT_STREQ(value_str(&v1), "o");
  value_reset(&v1);

  fscript_eval(obj, "char_at(\"hello\", -2)", &v1);
  ASSERT_STREQ(value_str(&v1), "l");
  value_reset(&v1);

  fscript_eval(obj, "char_at_first(\"hello\")", &v1);
  ASSERT_STREQ(value_str(&v1), "h");
  value_reset(&v1);

  fscript_eval(obj, "char_at_last(\"hello\")", &v1);
  ASSERT_STREQ(value_str(&v1), "o");
  value_reset(&v1);

  fscript_eval(obj, "char_at_random(\"hhh\")", &v1);
  ASSERT_STREQ(value_str(&v1), "h");
  value_reset(&v1);

  fscript_eval(obj, "char_at(\"hello\", 2) + str(123)", &v1);
  ASSERT_STREQ(value_str(&v1), "l123");
  value_reset(&v1);

  TK_OBJECT_UNREF(obj);
}

TEST(FExr, for_in1) {
  const char* str =
      "\
  var b = 0;\
  var a = array_create(1, 2, 3, 4, 5,6)\
  for_in(i, a) {\
    b = b + i;\
  }\
  b";

  value_t v1;
  tk_object_t* obj = object_default_create();
  fscript_eval(obj, str, &v1);
  ASSERT_EQ(value_int(&v1), 21);

  TK_OBJECT_UNREF(obj);
}

TEST(FExr, for_in11) {
  const char* str =
      "\
  var i = 0;\
  var b = 0;\
  var a = array_create(1, 2, 3, 4, 5,6)\
  for_in(i, a) {\
    b = b + i;\
  }\
  b";

  value_t v1;
  tk_object_t* obj = object_default_create();
  fscript_eval(obj, str, &v1);
  ASSERT_EQ(value_int(&v1), 21);

  TK_OBJECT_UNREF(obj);
}

TEST(FExr, for_in2) {
  const char* str =
      "\
  var b = 0;\
  var a = array_create(1, 2, 3, 4, 5,6)\
  for_in(i, a) {\
    if(i < 3) {\
      continue\
    }\
    b = b + i;\
  }\
  b";

  value_t v1;
  tk_object_t* obj = object_default_create();
  fscript_eval(obj, str, &v1);
  ASSERT_EQ(value_int(&v1), 18);

  TK_OBJECT_UNREF(obj);
}

TEST(FExr, for_in5) {
  const char* str =
      "\
  var b = 0;\
  var a = array_create(1, 2, 3, 4, 5,6)\
  for_in(i, a) {\
    if(i > 3) {\
      break\
    }\
    b = b + i;\
  }\
  b";

  value_t v1;
  tk_object_t* obj = object_default_create();
  fscript_eval(obj, str, &v1);
  ASSERT_EQ(value_int(&v1), 6);

  TK_OBJECT_UNREF(obj);
}

TEST(FExr, for_in6) {
  const char* str =
      "var b = 0;\
var a = typed_array_create(\"i8\", 100);\
typed_array_push(a, 1)\
typed_array_push(a, 2)\
typed_array_push(a, 3)\
for_in(i, a) {\
  b = b + i;\
}\
  b";

  value_t v1;
  tk_object_t* obj = object_default_create();
  fscript_eval(obj, str, &v1);
  ASSERT_EQ(value_int(&v1), 6);

  TK_OBJECT_UNREF(obj);
}

TEST(FExr, typed_array_bool) {
  const char* str =
      "var b = 0;\
var a = typed_array_create(\"bool\", 100);\
typed_array_push(a, true)\
typed_array_push(a, false)\
typed_array_push(a, true)\
a.size; \
  ";

  value_t v1;
  tk_object_t* obj = object_default_create();
  fscript_eval(obj, str, &v1);
  ASSERT_EQ(value_int(&v1), 3);

  TK_OBJECT_UNREF(obj);
}
TEST(FScript, flow) {
  value_t v;
  tk_object_t* obj = object_default_create();
  fscript_eval(obj, "flow_set('global', 'value',3);flow_get('global', 'value')", &v);
  ASSERT_EQ(3, value_int(&v));
  value_reset(&v);
  TK_OBJECT_UNREF(obj);
}

TEST(FScript, flow1) {
  value_t v;
  tk_object_t* obj = object_default_create();
  fscript_eval(obj, "flow_set('global', 'value',3);flow_get('global', 'age', 100)", &v);
  ASSERT_EQ(100, value_int(&v));
  value_reset(&v);
  TK_OBJECT_UNREF(obj);
}

TEST(FExr, if1) {
  const char* str =
      "if(true) { \
123 \
} \
";

  value_t v1;
  tk_object_t* obj = object_default_create();
  fscript_eval(obj, str, &v1);
  ASSERT_EQ(value_int(&v1), 123);

  TK_OBJECT_UNREF(obj);
}

TEST(FExr, if2) {
  const char* str =
      "if(true) { \
123 \
} else {\
234\
}\
";

  value_t v1;
  tk_object_t* obj = object_default_create();
  fscript_eval(obj, str, &v1);
  ASSERT_EQ(value_int(&v1), 123);

  TK_OBJECT_UNREF(obj);
}

TEST(FExr, if3) {
  const char* str =
      "if(false) { \
234 \
} else {\
123\
}\
";

  value_t v1;
  tk_object_t* obj = object_default_create();
  fscript_eval(obj, str, &v1);
  ASSERT_EQ(value_int(&v1), 123);

  TK_OBJECT_UNREF(obj);
}

TEST(FExr, if4) {
  const char* str =
      "if(false) { \
234 \
} else if(false){\
111\
} else {\
123\
}\
";

  value_t v1;
  tk_object_t* obj = object_default_create();
  fscript_eval(obj, str, &v1);
  ASSERT_EQ(value_int(&v1), 123);

  TK_OBJECT_UNREF(obj);
}

TEST(FExr, if5) {
  const char* str =
      "if(false) { \
234 \
} else if(false){\
111\
} else if(false){\
111\
} else {\
123\
}\
";

  value_t v1;
  tk_object_t* obj = object_default_create();
  fscript_eval(obj, str, &v1);
  ASSERT_EQ(value_int(&v1), 123);

  TK_OBJECT_UNREF(obj);
}

TEST(FExr, if6) {
  const char* str =
      "if(false) { \
234 \
} else if(false){\
111\
} else if(false){\
111\
} else if(false){\
111\
} else {\
123\
}\
";

  value_t v1;
  tk_object_t* obj = object_default_create();
  fscript_eval(obj, str, &v1);
  ASSERT_EQ(value_int(&v1), 123);

  TK_OBJECT_UNREF(obj);
}

TEST(FExr, if7) {
  const char* str =
      "if(false) { \
234 \
} else if(true){\
123\
} else if(false){\
111\
} else if(false){\
111\
} else {\
222\
}\
";

  value_t v1;
  tk_object_t* obj = object_default_create();
  fscript_eval(obj, str, &v1);
  ASSERT_EQ(value_int(&v1), 123);

  TK_OBJECT_UNREF(obj);
}

TEST(FExr, if8) {
  const char* str =
      "if(false) { \
234 \
} else if(false){\
111\
} else if(true){\
123\
} else if(false){\
111\
} else {\
222\
}\
";

  value_t v1;
  tk_object_t* obj = object_default_create();
  fscript_eval(obj, str, &v1);
  ASSERT_EQ(value_int(&v1), 123);

  TK_OBJECT_UNREF(obj);
}

TEST(FExr, if9) {
  const char* str =
      "if(false) { \
234 \
} else if(false){\
111\
} else if(true){\
123\
} else if(true){\
111\
} else {\
222\
}\
";

  value_t v1;
  tk_object_t* obj = object_default_create();
  fscript_eval(obj, str, &v1);
  ASSERT_EQ(value_int(&v1), 123);

  TK_OBJECT_UNREF(obj);
}

TEST(FExr, if10) {
  const char* str =
      "if(false) { \
234 \
} else if(true){\
123\
} else if(false){\
111\
} else if(true){\
111\
} else {\
222\
}\
";

  value_t v1;
  tk_object_t* obj = object_default_create();
  fscript_eval(obj, str, &v1);
  ASSERT_EQ(value_int(&v1), 123);

  TK_OBJECT_UNREF(obj);
}

TEST(FExr, if11) {
  const char* str =
      "if(true) { \
123 \
} else if(true){\
1123\
} else if(false){\
1111\
} else if(true){\
1111\
} else {\
1222\
}\
";

  value_t v1;
  tk_object_t* obj = object_default_create();
  fscript_eval(obj, str, &v1);
  ASSERT_EQ(value_int(&v1), 123);

  TK_OBJECT_UNREF(obj);
}

TEST(FExr, if12) {
  const char* str =
      "if(true) { \
123 \
} else {\
1222\
}\
if(true) {\
12345\
}\
";

  value_t v1;
  tk_object_t* obj = object_default_create();
  fscript_eval(obj, str, &v1);
  ASSERT_EQ(value_int(&v1), 12345);

  TK_OBJECT_UNREF(obj);
}

TEST(FExr, if13) {
  const char* str =
      "if(true) { \
123 \
} else if(true){\
1123\
} else if(false){\
1111\
} else if(true){\
1111\
} else {\
1222\
}\
if(true) {\
12345\
}\
";

  value_t v1;
  tk_object_t* obj = object_default_create();
  fscript_eval(obj, str, &v1);
  ASSERT_EQ(value_int(&v1), 12345);

  TK_OBJECT_UNREF(obj);
}

TEST(FExr, if14) {
  const char* str =
      "if(false) { \
123 \
}\
";

  value_t v1;
  tk_object_t* obj = object_default_create();
  fscript_eval(obj, str, &v1);
  ASSERT_EQ(value_int(&v1), 0);

  TK_OBJECT_UNREF(obj);
}

TEST(FExr, reload) {
  value_t v1;
  char buff[32];
  tk_object_t* obj = object_default_create();
  fscript_t* fscript = fscript_create(obj, "123");
  fscript_exec(fscript, &v1);
  ASSERT_EQ(value_int(&v1), 123);

  for (int32_t i = 0; i < 100; i++) {
    tk_snprintf(buff, sizeof(buff), "%d", i);
    fscript_reload(fscript, buff);
    fscript_exec(fscript, &v1);
    ASSERT_EQ(value_int(&v1), i);
  }

  fscript_destroy(fscript);
  TK_OBJECT_UNREF(obj);
}

TEST(FScript, crc32) {
  value_t v;
  tk_object_t* obj = object_default_create();
  tk_object_set_prop_str(obj, "a", "hello");

  fscript_eval(obj, "crc32(a)", &v);
  ASSERT_EQ(3387906425, value_uint32(&v));
  value_reset(&v);

  fscript_eval(obj, "crc32(a, 5)", &v);
  ASSERT_EQ(3387906425, value_uint32(&v));
  value_reset(&v);

  fscript_eval(obj, "crc32(a, -1)", &v);
  ASSERT_EQ(3387906425, value_uint32(&v));
  value_reset(&v);

  fscript_eval(obj, "crc32(a, 1)", &v);
  ASSERT_EQ(1855256856u, value_uint32(&v));
  value_reset(&v);

  tk_object_set_prop_pointer(obj, "a", (void*)"hello");
  fscript_eval(obj, "crc32(a, 5)", &v);
  ASSERT_EQ(3387906425, value_uint32(&v));
  value_reset(&v);

  fscript_eval(obj, "crc32(a, 1)", &v);
  ASSERT_EQ(1855256856u, value_uint32(&v));
  value_reset(&v);

  value_set_binary_data(&v, (void*)"hello", 5);
  tk_object_set_prop(obj, "a", &v);

  fscript_eval(obj, "crc32(a)", &v);
  ASSERT_EQ(3387906425u, value_uint32(&v));
  value_reset(&v);

  fscript_eval(obj, "crc32(a, 5)", &v);
  ASSERT_EQ(3387906425u, value_uint32(&v));
  value_reset(&v);

  fscript_eval(obj, "crc32(a, -1)", &v);
  ASSERT_EQ(3387906425u, value_uint32(&v));
  value_reset(&v);

  fscript_eval(obj, "crc32(a, 1)", &v);
  ASSERT_EQ(1855256856u, value_uint32(&v));
  value_reset(&v);

  TK_OBJECT_UNREF(obj);
}

TEST(FScript, binary_len) {
  value_t v;
  tk_object_t* obj = object_default_create();
  value_set_binary_data(&v, (void*)"hello", 5);
  tk_object_set_prop(obj, "a", &v);
  fscript_eval(obj, "len(a)", &v);
  ASSERT_EQ(5u, value_uint32(&v));
  value_reset(&v);

  TK_OBJECT_UNREF(obj);
}

TEST(FScript, local_vars) {
  value_t v;
  tk_object_t* obj = object_default_create();

  fscript_eval(obj, "var a = 1; var b =2; var c = a + b;c", &v);
  ASSERT_EQ(value_int(&v), 3);
  value_reset(&v);

  TK_OBJECT_UNREF(obj);
}

TEST(FScript, local_unset_vars) {
  value_t v;
  tk_object_t* obj = object_default_create();

  fscript_eval(obj, "var a = 1; var b =2; var c = a + b;unset(a); unset(b);c", &v);
  ASSERT_EQ(value_int(&v), 3);
  value_reset(&v);

  TK_OBJECT_UNREF(obj);
}

TEST(FScript, local_multi_level) {
  value_t v;
  tk_object_t* obj = object_default_create();

  fscript_eval(obj, "var obj=object_create();obj.name='hello';obj.age=100;obj.age", &v);
  ASSERT_EQ(value_int(&v), 100);
  value_reset(&v);

  TK_OBJECT_UNREF(obj);
}

TEST(FScript, local_multi_level2) {
  value_t v;
  tk_object_t* obj = object_default_create();

  fscript_eval(obj,
               "\
var a = object_create();\
a.age=100;\
a.name = 'hello';\
a.wife = object_create();\
a.wife.name = 'world';\
a.wife.age = 99;\
var b = a.age + a.wife.age;\
b\
",
               &v);
  ASSERT_EQ(value_int(&v), 199);
  value_reset(&v);

  TK_OBJECT_UNREF(obj);
}

TEST(FScript, func_call_multi) {
  value_t v;
  tk_object_t* obj = object_default_create();

  fscript_eval(obj,
               "function foo1(a) {return a};function bar(b) {return b;}; function hello(a, b) "
               "{return a + b;}; var c = hello(foo1(1)+foo1(2)+foo1(3), bar(2)*2+6);c",
               &v);
  ASSERT_EQ(value_int(&v), 16);
  value_reset(&v);

  TK_OBJECT_UNREF(obj);
}

TEST(FScript, func_no_args) {
  value_t v;
  tk_object_t* obj = object_default_create();

  fscript_eval(obj,
               "function foo1() {return 1};function bar() {return 2;}; function hello(a, b) "
               "{return a + b;}; var c = hello(foo1(), bar());c",
               &v);
  ASSERT_EQ(value_int(&v), 3);
  value_reset(&v);

  TK_OBJECT_UNREF(obj);
}

TEST(FScript, module_str) {
  value_t v;
  tk_object_t* obj = object_default_create();

  fscript_eval(obj,
               "\
var a = require_str('\
function foo(a, b) {\
  return a + b;\
}\
')\
var b = a.foo(100, 99);\
b\
",
               &v);
  ASSERT_EQ(value_int(&v), 199);
  value_reset(&v);

  TK_OBJECT_UNREF(obj);
}

TEST(FScript, module_file) {
  value_t v;
  tk_object_t* obj = object_default_create();

  fscript_eval(obj,
               "\
var a = require('./tests/fscripts/foo.fs')\
var b = a.foo(100, 99);\
var c = a.bar(100, 99);\
var d = b + c;\
d\
",
               &v);
  ASSERT_EQ(value_int(&v), 200);
  value_reset(&v);

  TK_OBJECT_UNREF(obj);
}

TEST(FScript, binary) {
  value_t v;
  tk_object_t* obj = object_default_create();

  fscript_eval(obj, "a=binary(i8(1));len(a)", &v);
  ASSERT_EQ(value_int(&v), 1);
  value_reset(&v);

  fscript_eval(obj, "a=binary(u8(1));len(a)", &v);
  ASSERT_EQ(value_int(&v), 1);
  value_reset(&v);

  fscript_eval(obj, "a=binary(i16(1));len(a)", &v);
  ASSERT_EQ(value_int(&v), 2);
  value_reset(&v);

  fscript_eval(obj, "a=binary(u16(1));len(a)", &v);
  ASSERT_EQ(value_int(&v), 2);
  value_reset(&v);

  fscript_eval(obj, "a=binary(i32(1));len(a)", &v);
  ASSERT_EQ(value_int(&v), 4);
  value_reset(&v);

  fscript_eval(obj, "a=binary(u32(1));len(a)", &v);
  ASSERT_EQ(value_int(&v), 4);
  value_reset(&v);

  fscript_eval(obj, "a=binary(i64(1));len(a)", &v);
  ASSERT_EQ(value_int(&v), 8);
  value_reset(&v);

  fscript_eval(obj, "a=binary(u64(1));len(a)", &v);
  ASSERT_EQ(value_int(&v), 8);
  value_reset(&v);

  fscript_eval(obj, "a=binary(f32(1));len(a)", &v);
  ASSERT_EQ(value_int(&v), 4);
  value_reset(&v);

  fscript_eval(obj, "a=binary(f64(1));len(a)", &v);
  ASSERT_EQ(value_int(&v), 8);
  value_reset(&v);

  fscript_eval(obj, "a=binary('abc');len(a)", &v);
  ASSERT_EQ(value_int(&v), 3);
  value_reset(&v);

  fscript_eval(obj, "a=binary('abc');str(value_get_binary_data(a), true)", &v);
  ASSERT_STREQ(value_str(&v), "abc");
  value_reset(&v);

  fscript_eval(obj, "a=binary('abc', 2);str(value_get_binary_data(a), true)", &v);
  ASSERT_STREQ(value_str(&v), "ab");
  value_reset(&v);

  fscript_eval(obj, "a=binary('abc', 2, true);str(value_get_binary_data(a), true)", &v);
  ASSERT_STREQ(value_str(&v), "ab");
  value_reset(&v);

  fscript_eval(obj, "a=binary('abcdef');b=binary(a, 4, true);str(value_get_binary_data(b), true)",
               &v);
  ASSERT_STREQ(value_str(&v), "abcd");
  value_reset(&v);

  fscript_eval(obj,
               "a=binary('abcdef');b=binary(value_get_binary_data(a), 2, "
               "true);str(value_get_binary_data(b), true)",
               &v);
  ASSERT_STREQ(value_str(&v), "ab");
  value_reset(&v);

  TK_OBJECT_UNREF(obj);
}

TEST(FScript, code_id) {
  char* code_id = fscript_get_code_id("//code_id(\"123\");");
  ASSERT_STREQ(code_id, "123");
  TKMEM_FREE(code_id);
}

TEST(FScript, rets) {
  value_t v;
  tk_object_t* obj = object_default_create();
  fscript_eval(obj, "RET_OK", &v);
  ASSERT_EQ((int)RET_OK, value_int(&v));

  fscript_eval(obj, "RET_FAIL", &v);
  ASSERT_EQ((int)RET_FAIL, value_int(&v));

  fscript_eval(obj, "RET_REMOVE", &v);
  ASSERT_EQ((int)RET_REMOVE, value_int(&v));

  fscript_eval(obj, "RET_REPEAT", &v);
  ASSERT_EQ((int)RET_REPEAT, value_int(&v));

  fscript_eval(obj, "return RET_REPEAT", &v);
  ASSERT_EQ((int)RET_REPEAT, value_int(&v));

  fscript_eval(obj, "return RET_NOT_FOUND", &v);
  ASSERT_EQ((int)RET_NOT_FOUND, value_int(&v));

  TK_OBJECT_UNREF(obj);
}

typedef struct _fscript_hooks_test_t {
  bool_t on_init;
  bool_t on_deinit;
  bool_t set_var;
  bool_t exec_func;
  bool_t before_exec;
  bool_t after_exec;
} fscript_hooks_test_t;

static fscript_hooks_test_t s_self_hooks_test;
static fscript_hooks_test_t s_global_hooks_test;

static ret_t fscript_self_hooks_on_fscript_before_exec(fscript_t* fscript) {
  s_self_hooks_test.before_exec = TRUE;
  return RET_OK;
}

static ret_t fscript_self_hooks_on_fscript_after_exec(fscript_t* fscript) {
  s_self_hooks_test.after_exec = TRUE;
  return RET_OK;
}

static ret_t fscript_self_hooks_on_fscript_deinit(fscript_t* fscript) {
  s_self_hooks_test.on_deinit = TRUE;
  return RET_OK;
}

static ret_t fscript_self_hooks_set_var(fscript_t* fscript, const char* name, const value_t* v) {
  s_self_hooks_test.set_var = TRUE;
  return fscript_set_var_default(fscript, name, v);
}

static ret_t fscript_self_hooks_exec_func(fscript_t* fscript, const char* name,
                                          fscript_func_call_t* iter, value_t* result) {
  s_self_hooks_test.exec_func = TRUE;
  return fscript_exec_func_default(fscript, iter, result);
}

static ret_t fscript_global_hooks_on_fscript_init(fscript_t* fscript, const char* code) {
  s_global_hooks_test.on_init = TRUE;
  return RET_OK;
}

static ret_t fscript_global_hooks_on_fscript_before_exec(fscript_t* fscript) {
  s_global_hooks_test.before_exec = TRUE;
  return RET_OK;
}

static ret_t fscript_global_hooks_on_fscript_after_exec(fscript_t* fscript) {
  s_global_hooks_test.after_exec = TRUE;
  return RET_OK;
}

static ret_t fscript_global_hooks_on_fscript_deinit(fscript_t* fscript) {
  s_global_hooks_test.on_deinit = TRUE;
  return RET_OK;
}

static ret_t fscript_global_hooks_set_var(fscript_t* fscript, const char* name, const value_t* v) {
  s_global_hooks_test.set_var = TRUE;
  return fscript_set_var_default(fscript, name, v);
}

static ret_t fscript_global_hooks_exec_func(fscript_t* fscript, const char* name,
                                            fscript_func_call_t* iter, value_t* result) {
  s_global_hooks_test.exec_func = TRUE;
  return fscript_exec_func_default(fscript, iter, result);
}

static const fscript_hooks_t s_fscript_self_hooks = {
    NULL,
    fscript_self_hooks_on_fscript_deinit,
    fscript_self_hooks_set_var,
    fscript_self_hooks_exec_func,
    fscript_self_hooks_on_fscript_before_exec,
    fscript_self_hooks_on_fscript_after_exec,
};

static const fscript_hooks_t s_fscript_global_hooks = {
    fscript_global_hooks_on_fscript_init,
    fscript_global_hooks_on_fscript_deinit,
    fscript_global_hooks_set_var,
    fscript_global_hooks_exec_func,
    fscript_global_hooks_on_fscript_before_exec,
    fscript_global_hooks_on_fscript_after_exec,
};

TEST(FScript, hooks) {
  value_t v;
  tk_object_t* obj = object_default_create();

  memset(&s_self_hooks_test, 0x0, sizeof(fscript_hooks_test_t));
  memset(&s_global_hooks_test, 0x0, sizeof(fscript_hooks_test_t));

  fscript_set_hooks(&s_fscript_global_hooks);
  fscript_t* fscript = fscript_create(obj, "mi=sum(1,2)");
  fscript_set_self_hooks(fscript, &s_fscript_self_hooks);
  fscript_exec(fscript, &v);
  fscript_destroy(fscript);

  ASSERT_EQ(s_self_hooks_test.on_init, FALSE);
  ASSERT_EQ(s_self_hooks_test.on_deinit, TRUE);
  ASSERT_EQ(s_self_hooks_test.after_exec, TRUE);
  ASSERT_EQ(s_self_hooks_test.before_exec, TRUE);
  ASSERT_EQ(s_self_hooks_test.exec_func, TRUE);
  ASSERT_EQ(s_self_hooks_test.set_var, TRUE);

  ASSERT_EQ(s_global_hooks_test.on_init, TRUE);
  ASSERT_EQ(s_global_hooks_test.on_deinit, FALSE);
  ASSERT_EQ(s_global_hooks_test.after_exec, FALSE);
  ASSERT_EQ(s_global_hooks_test.before_exec, FALSE);
  ASSERT_EQ(s_global_hooks_test.exec_func, FALSE);
  ASSERT_EQ(s_global_hooks_test.set_var, FALSE);

  memset(&s_self_hooks_test, 0x0, sizeof(fscript_hooks_test_t));
  memset(&s_global_hooks_test, 0x0, sizeof(fscript_hooks_test_t));
  fscript = fscript_create(obj, "mi=sum(1,2)");
  fscript_exec(fscript, &v);
  fscript_destroy(fscript);

  ASSERT_EQ(s_self_hooks_test.on_init, FALSE);
  ASSERT_EQ(s_self_hooks_test.on_deinit, FALSE);
  ASSERT_EQ(s_self_hooks_test.after_exec, FALSE);
  ASSERT_EQ(s_self_hooks_test.before_exec, FALSE);
  ASSERT_EQ(s_self_hooks_test.exec_func, FALSE);
  ASSERT_EQ(s_self_hooks_test.set_var, FALSE);

  ASSERT_EQ(s_global_hooks_test.on_init, TRUE);
  ASSERT_EQ(s_global_hooks_test.on_deinit, TRUE);
  ASSERT_EQ(s_global_hooks_test.after_exec, TRUE);
  ASSERT_EQ(s_global_hooks_test.before_exec, TRUE);
  ASSERT_EQ(s_global_hooks_test.exec_func, TRUE);
  ASSERT_EQ(s_global_hooks_test.set_var, TRUE);

  value_reset(&v);
  TK_OBJECT_UNREF(obj);
}

TEST(FScript, set_get_unset) {
  value_t v;
  tk_object_t* obj = object_default_create();
  fscript_eval(obj, "set('a',3);get('a')", &v);
  ASSERT_EQ(3, value_int(&v));
  value_reset(&v);

  fscript_eval(obj, "set(a,3);get(a)", &v);
  ASSERT_EQ(3, value_int(&v));
  value_reset(&v);

  fscript_eval(obj, "set(a,3);get(a);unset('a');get('a')", &v);
  ASSERT_EQ(0, value_int(&v));
  value_reset(&v);

  TK_OBJECT_UNREF(obj);
}

TEST(FScript, bit_get) {
  value_t v;
  tk_object_t* obj = object_default_create();

  fscript_eval(obj, "bit_get(1, 0)", &v);
  ASSERT_EQ(value_int(&v), 1);
  value_reset(&v);

  fscript_eval(obj, "bit_get(7, 2)", &v);
  ASSERT_EQ(value_int(&v), 1);
  value_reset(&v);

  fscript_eval(obj, "bit_get(7, 6)", &v);
  ASSERT_EQ(value_int(&v), 0);
  value_reset(&v);

  TK_OBJECT_UNREF(obj);
}

TEST(FScript, bit_set) {
  value_t v;
  tk_object_t* obj = object_default_create();

  fscript_eval(obj, "bit_set(0, 0)", &v);
  ASSERT_EQ(value_int(&v), 1);
  value_reset(&v);

  fscript_eval(obj, "bit_set(0, 3)", &v);
  ASSERT_EQ(value_int(&v), 8);
  value_reset(&v);

  TK_OBJECT_UNREF(obj);
}

TEST(FScript, bit_clear) {
  value_t v;
  tk_object_t* obj = object_default_create();

  fscript_eval(obj, "bit_clear(7, 0)", &v);
  ASSERT_EQ(value_int(&v), 6);
  value_reset(&v);

  fscript_eval(obj, "bit_clear(7, 2)", &v);
  ASSERT_EQ(value_int(&v), 3);
  value_reset(&v);

  TK_OBJECT_UNREF(obj);
}

TEST(FScript, bit_toggle) {
  value_t v;
  tk_object_t* obj = object_default_create();

  fscript_eval(obj, "bit_toggle(7, 0)", &v);
  ASSERT_EQ(value_int(&v), 6);
  value_reset(&v);

  fscript_eval(obj, "bit_toggle(7, 2)", &v);
  ASSERT_EQ(value_int(&v), 3);
  value_reset(&v);

  fscript_eval(obj, "bit_toggle(7, 3)", &v);
  ASSERT_EQ(value_int(&v), 15);
  value_reset(&v);

  TK_OBJECT_UNREF(obj);
}

TEST(FScript, id1) {
  value_t v;
  tk_object_t* obj = object_default_create();

  fscript_eval(obj, "var t = 1\n//aa\n//bb", &v);
  ASSERT_EQ(value_int(&v), 1);
  value_reset(&v);

  fscript_eval(obj, "var t = 2 \n//aa\n//bb\nt", &v);
  ASSERT_EQ(value_int(&v), 2);
  value_reset(&v);

  fscript_eval(obj, "var t = 3 \t//aa\n//bb\nt", &v);
  ASSERT_EQ(value_int(&v), 3);
  value_reset(&v);

  TK_OBJECT_UNREF(obj);
}

TEST(FScript, consts) {
  value_t v;
  value_t s;
  tk_object_t* obj = object_default_create();

  fscript_eval(obj, "var t = fconsts.PI; t", &v);
  ASSERT_EQ(value_int(&v), 3);
  value_reset(&v);

  value_set_str(&s, "hello world");
  fscript_register_const_value("HELLO", &s);
  fscript_register_const_double("E", 2.718);
  fscript_register_const_int("FAIL", RET_FAIL);
  fscript_register_const_int("BAD_PARAMS", RET_BAD_PARAMS);

  fscript_eval(obj, "var t = fconsts.E; t", &v);
  ASSERT_EQ(tk_fequal(value_double(&v), 2.718), TRUE);
  value_reset(&v);

  fscript_eval(obj, "var t = fconsts.FAIL; t", &v);
  ASSERT_EQ(value_int(&v), RET_FAIL);
  value_reset(&v);

  fscript_eval(obj, "var t = fconsts.BAD_PARAMS; t", &v);
  ASSERT_EQ(value_int(&v), RET_BAD_PARAMS);
  value_reset(&v);

  fscript_eval(obj, "var t = RET_BAD_PARAMS; t", &v);
  ASSERT_EQ(value_int(&v), RET_BAD_PARAMS);

  fscript_eval(obj, "var t = fconsts.HELLO; t", &v);
  ASSERT_STREQ(value_str(&v), "hello world");
  value_reset(&v);

  TK_OBJECT_UNREF(obj);
}

TEST(FScript, levelize) {
  value_t v;
  tk_object_t* obj = object_default_create();

  fscript_eval(obj, "var t = levelize('0-20;21-40;41-60;61-80;81-100', 10); t", &v);
  ASSERT_EQ(value_int(&v), 0);

  fscript_eval(obj, "var t = levelize('0-20;21-40;41-60;61-80;81-100', 30); t", &v);
  ASSERT_EQ(value_int(&v), 1);

  fscript_eval(obj, "var t = levelize('0-20;21-40;41-60;61-80;81-100', 200); t", &v);
  ASSERT_EQ(value_int(&v), 4);

  value_reset(&v);

  TK_OBJECT_UNREF(obj);
}

TEST(FExr, min) {
  value_t v;
  tk_object_t* obj = object_default_create();

  fscript_eval(obj, "min(1, 2)", &v);
  ASSERT_EQ(v.type, VALUE_TYPE_INT32);
  ASSERT_EQ(value_int32(&v), 1);

  fscript_eval(obj, "min(1, 2.1)", &v);
  ASSERT_EQ(v.type, VALUE_TYPE_INT32);
  ASSERT_EQ(value_int32(&v), 1);

  fscript_eval(obj, "min(i8(1), 2.1)", &v);
  ASSERT_EQ(v.type, VALUE_TYPE_INT8);
  ASSERT_EQ(value_int32(&v), 1);

  fscript_eval(obj, "min(1.0, 2)", &v);
  ASSERT_EQ(v.type, VALUE_TYPE_DOUBLE);
  ASSERT_EQ(value_int32(&v), 1);

  value_reset(&v);

  TK_OBJECT_UNREF(obj);
}

TEST(FExr, max) {
  value_t v;
  tk_object_t* obj = object_default_create();

  fscript_eval(obj, "max(1, 0)", &v);
  ASSERT_EQ(v.type, VALUE_TYPE_INT32);
  ASSERT_EQ(value_int32(&v), 1);

  fscript_eval(obj, "max(1, 0.1)", &v);
  ASSERT_EQ(v.type, VALUE_TYPE_INT32);
  ASSERT_EQ(value_int32(&v), 1);

  fscript_eval(obj, "max(i8(1), 0.1)", &v);
  ASSERT_EQ(v.type, VALUE_TYPE_INT8);
  ASSERT_EQ(value_int32(&v), 1);

  fscript_eval(obj, "max(1.0, 0.2)", &v);
  ASSERT_EQ(v.type, VALUE_TYPE_DOUBLE);
  ASSERT_EQ(value_int32(&v), 1);

  value_reset(&v);

  TK_OBJECT_UNREF(obj);
}

TEST(FExr, clamp) {
  value_t v;
  tk_object_t* obj = object_default_create();

  fscript_eval(obj, "clamp(1, 2, 5.0)", &v);
  ASSERT_EQ(v.type, VALUE_TYPE_INT32);
  ASSERT_EQ(value_int32(&v), 2);

  fscript_eval(obj, "clamp(1, 0.1, 5)", &v);
  ASSERT_EQ(v.type, VALUE_TYPE_INT32);
  ASSERT_EQ(value_int32(&v), 1);

  fscript_eval(obj, "clamp(i8(1), 0.1, 6)", &v);
  ASSERT_EQ(v.type, VALUE_TYPE_INT8);
  ASSERT_EQ(value_int32(&v), 1);

  fscript_eval(obj, "clamp(1.0, 0.1, 10)", &v);
  ASSERT_EQ(v.type, VALUE_TYPE_DOUBLE);
  ASSERT_EQ(value_int32(&v), 1);

  fscript_eval(obj, "clamp(1, i8(3), 6)", &v);
  ASSERT_EQ(v.type, VALUE_TYPE_INT8);
  ASSERT_EQ(value_int32(&v), 3);

  fscript_eval(obj, "clamp(10, i8(3), i8(6))", &v);
  ASSERT_EQ(v.type, VALUE_TYPE_INT8);
  ASSERT_EQ(value_int32(&v), 6);

  fscript_eval(obj, "clamp(10, i8(3), 6.0)", &v);
  ASSERT_EQ(v.type, VALUE_TYPE_DOUBLE);
  ASSERT_EQ(value_int32(&v), 6);

  value_reset(&v);

  TK_OBJECT_UNREF(obj);
}

TEST(FExr, round) {
  value_t v;
  tk_object_t* obj = object_default_create();

  fscript_eval(obj, "round(1)", &v);
  ASSERT_EQ(v.type, VALUE_TYPE_INT64);
  ASSERT_EQ(value_int32(&v), 1);
  value_reset(&v);

  fscript_eval(obj, "round(1.2)", &v);
  ASSERT_EQ(v.type, VALUE_TYPE_INT64);
  ASSERT_EQ(value_int32(&v), 1);

  fscript_eval(obj, "round(1.5)", &v);
  ASSERT_EQ(v.type, VALUE_TYPE_INT64);
  ASSERT_EQ(value_int32(&v), 2);
  value_reset(&v);

  TK_OBJECT_UNREF(obj);
}

TEST(FExr, floor) {
  value_t v;
  tk_object_t* obj = object_default_create();

  fscript_eval(obj, "floor(1)", &v);
  ASSERT_EQ(v.type, VALUE_TYPE_INT64);
  ASSERT_EQ(value_int32(&v), 1);
  value_reset(&v);

  fscript_eval(obj, "floor(1.2)", &v);
  ASSERT_EQ(v.type, VALUE_TYPE_INT64);
  ASSERT_EQ(value_int32(&v), 1);

  fscript_eval(obj, "floor(1.5)", &v);
  ASSERT_EQ(v.type, VALUE_TYPE_INT64);
  ASSERT_EQ(value_int32(&v), 1);
  value_reset(&v);

  TK_OBJECT_UNREF(obj);
}

TEST(FExr, ceil) {
  value_t v;
  tk_object_t* obj = object_default_create();

  fscript_eval(obj, "ceil(1)", &v);
  ASSERT_EQ(v.type, VALUE_TYPE_INT64);
  ASSERT_EQ(value_int32(&v), 1);
  value_reset(&v);

  fscript_eval(obj, "ceil(1.2)", &v);
  ASSERT_EQ(v.type, VALUE_TYPE_INT64);
  ASSERT_EQ(value_int32(&v), 2);

  fscript_eval(obj, "ceil(1.5)", &v);
  ASSERT_EQ(v.type, VALUE_TYPE_INT64);
  ASSERT_EQ(value_int32(&v), 2);
  value_reset(&v);

  TK_OBJECT_UNREF(obj);
}

TEST(FExr, abs) {
  value_t v;
  tk_object_t* obj = object_default_create();

  fscript_eval(obj, "abs(1)", &v);
  ASSERT_EQ(v.type, VALUE_TYPE_INT32);
  ASSERT_EQ(value_int32(&v), 1);
  value_reset(&v);

  fscript_eval(obj, "abs(1.0)", &v);
  ASSERT_EQ(v.type, VALUE_TYPE_DOUBLE);
  ASSERT_EQ(value_int32(&v), 1);
  value_reset(&v);

  fscript_eval(obj, "abs(i8(-1))", &v);
  ASSERT_EQ(v.type, VALUE_TYPE_INT8);
  ASSERT_EQ(value_int32(&v), 1);
  value_reset(&v);

  fscript_eval(obj, "abs(-1)", &v);
  ASSERT_EQ(v.type, VALUE_TYPE_INT32);
  ASSERT_EQ(value_int32(&v), 1);
  value_reset(&v);

  fscript_eval(obj, "abs(-1.0)", &v);
  ASSERT_EQ(v.type, VALUE_TYPE_DOUBLE);
  ASSERT_EQ(value_int32(&v), 1);
  value_reset(&v);

  TK_OBJECT_UNREF(obj);
}

TEST(FExr, ulen) {
  value_t v;
  tk_object_t* obj = object_default_create();

  fscript_eval(obj, "ulen(1)", &v);
  ASSERT_EQ(value_int32(&v), 1);
  value_reset(&v);

  fscript_eval(obj, "ulen('abc')", &v);
  ASSERT_EQ(value_int32(&v), 3);
  value_reset(&v);

  TK_OBJECT_UNREF(obj);
}

TEST(FExr, sha256) {
  value_t v;
  tk_object_t* obj = object_default_create();

  fscript_eval(obj, "sha256('abc')", &v);
  ASSERT_STREQ(value_str(&v), "ba7816bf8f01cfea414140de5dae2223b00361a396177a9cb410ff61f20015ad");
  value_reset(&v);

  fscript_eval(obj, "sha256(123)", &v);
  ASSERT_STREQ(value_str(&v), "");
  value_reset(&v);

  TK_OBJECT_UNREF(obj);
}

TEST(FExr, sum_bin1) {
  value_t v;
  tk_object_t* obj = object_default_create();

  value_set_binary_data(&v, (void*)"abc", 3);
  tk_object_set_prop(obj, "v1", &v);

  value_set_binary_data(&v, (void*)"123", 3);
  tk_object_set_prop(obj, "v2", &v);

  fscript_eval(obj, "v1+v2", &v);
  binary_data_t* b = value_binary_data(&v);
  ASSERT_STREQ((char*)(b->data), "abc123");
  ASSERT_EQ(b->size, 6u);
  value_reset(&v);

  TK_OBJECT_UNREF(obj);
}

TEST(FExr, sum_bin2) {
  value_t v;
  tk_object_t* obj = object_default_create();

  value_set_binary_data(&v, (void*)"abc", 3);
  tk_object_set_prop(obj, "v1", &v);

  value_set_int(&v, 123);
  tk_object_set_prop(obj, "v2", &v);

  fscript_eval(obj, "v1+v2", &v);
  binary_data_t* b = value_binary_data(&v);
  ASSERT_STREQ((char*)(b->data), "abc123");
  ASSERT_EQ(b->size, 7u);
  value_reset(&v);

  TK_OBJECT_UNREF(obj);
}

TEST(FExr, direct_var1) {
  value_t v;
  tk_object_t* obj = object_default_create();
  tk_object_set_prop_int(obj, "%iw1", 1);
  tk_object_set_prop_int(obj, "%iw1.1", 11);
  tk_object_set_prop_int(obj, "%iw2.2", 22);
  tk_object_set_prop_int(obj, "%iw3.3", 33);

  fscript_eval(obj, "5  % 3", &v);
  ASSERT_EQ(value_int32(&v), 2);
  value_reset(&v);

  fscript_eval(obj, "1 + %iw1", &v);
  ASSERT_EQ(value_int32(&v), 2);
  value_reset(&v);

  fscript_eval(obj, "1 + %iw1.1", &v);
  ASSERT_EQ(value_int32(&v), 12);
  value_reset(&v);

  fscript_eval(obj, "1 + %iw2.2", &v);
  ASSERT_EQ(value_int32(&v), 23);
  value_reset(&v);

  fscript_eval(obj, "1 + %iw3.3", &v);
  ASSERT_EQ(value_int32(&v), 34);
  value_reset(&v);

  fscript_eval(obj, "1 + (%iw3.3 % 10)", &v);
  ASSERT_EQ(value_int32(&v), 4);
  value_reset(&v);

  fscript_eval(obj, "1 + (%iw3.3 % %iw2.2)", &v);
  ASSERT_EQ(value_int32(&v), 12);
  value_reset(&v);

  ASSERT_EQ(fscript_eval(obj, "1 + (%iw3.3 + %iw2.2)", &v), RET_OK);
  ASSERT_EQ(value_int32(&v), 56);
  value_reset(&v);

  TK_OBJECT_UNREF(obj);
}

TEST(FExr, direct_var2) {
  value_t v;
  tk_object_t* obj = object_default_create();
  tk_object_set_prop_int(obj, "%iw1", 1);
  tk_object_set_prop_int(obj, "%iw1.1", 11);
  tk_object_set_prop_int(obj, "%iw2.2", 22);
  tk_object_set_prop_int(obj, "%iw3.3", 33);

  ASSERT_NE(fscript_eval(obj, "5%% iw2", &v), RET_OK);
  ASSERT_EQ(value_int32(&v), 0);
  value_reset(&v);
  TK_OBJECT_UNREF(obj);
}

TEST(FScript, create_ex2_1) {
  tk_object_t* obj = object_default_create();
  fscript_t* fscript = fscript_create_ex2(obj, "print(123)", FALSE, TK_OBJECT_LIFE_HOLD);
  ASSERT_EQ(obj->ref_count, 2);
  fscript_destroy(fscript);
  TK_OBJECT_UNREF(obj);
}

TEST(FScript, create_ex2_2) {
  tk_object_t* obj = object_default_create();
  fscript_t* fscript = fscript_create_ex2(obj, "print(123)", FALSE, TK_OBJECT_LIFE_NONE);
  ASSERT_EQ(obj->ref_count, 1);
  fscript_destroy(fscript);
  TK_OBJECT_UNREF(obj);
}

TEST(FScript, create_ex2_3) {
  tk_object_t* obj = object_default_create();
  fscript_t* fscript = fscript_create_ex2(obj, "print(123)", FALSE, TK_OBJECT_LIFE_OWN);
  ASSERT_EQ(obj->ref_count, 1);
  fscript_destroy(fscript);
}

TEST(FScript, prop_exist) {
  value_t v;
  tk_object_t* obj = object_default_create();

  tk_object_set_prop_str(obj, "str_a", "abc");
  tk_object_set_prop_str(obj, "str_b", "ABC");

  fscript_eval(obj, "str_b?str_b:str_a", &v);
  ASSERT_STREQ(value_str(&v), "ABC");
  value_reset(&v);

  fscript_eval(obj, "var_exists('str_b')?str_b:str_a", &v);
  ASSERT_STREQ(value_str(&v), "ABC");
  value_reset(&v);

  tk_object_remove_prop(obj, "str_b");
  fscript_eval(obj, "var_exists('str_b')?str_b:str_a", &v);
  ASSERT_STREQ(value_str(&v), "abc");
  value_reset(&v);

  TK_OBJECT_UNREF(obj);
}

static void assert_vars_contains(darray_t* vars, const char* name) {
  bool_t found = FALSE;
  uint32_t i = 0;
  for (i = 0; i < vars->size; i++) {
    if (tk_str_eq((const char*)(vars->elms[i]), name)) {
      found = TRUE;
      break;
    }
  }
  ASSERT_TRUE(found);
}

static void assert_vars_not_contains(darray_t* vars, const char* name) {
  bool_t found = FALSE;
  uint32_t i = 0;
  for (i = 0; i < vars->size; i++) {
    if (tk_str_eq((const char*)(vars->elms[i]), name)) {
      found = TRUE;
      break;
    }
  }
  ASSERT_FALSE(found);
}

static void assert_vars_size(darray_t* vars, uint32_t expected) {
  ASSERT_EQ(vars->size, expected);
}

/* 简单标识符变量 */
TEST(FScriptGetVars, simple_id) {
  darray_t vars;
  tk_object_t* obj = object_default_create();
  darray_init(&vars, 8, (tk_destroy_t)default_destroy, (tk_compare_t)tk_str_cmp);

  fscript_t* fscript = fscript_create(obj, "a + b");
  fscript_get_vars(fscript, FSCRIPT_VAR_FILTER_ALL, &vars);
  assert_vars_size(&vars, 2);
  assert_vars_contains(&vars, "a");
  assert_vars_contains(&vars, "b");
  darray_deinit(&vars);
  fscript_destroy(fscript);

  TK_OBJECT_UNREF(obj);
}

/* 点号分隔的属性路径 */
TEST(FScriptGetVars, dotted_path) {
  darray_t vars;
  tk_object_t* obj = object_default_create();
  darray_init(&vars, 8, (tk_destroy_t)default_destroy, (tk_compare_t)tk_str_cmp);

  fscript_t* fscript = fscript_create(obj, "a + b * obj.prop");
  fscript_get_vars(fscript, FSCRIPT_VAR_FILTER_ALL, &vars);
  assert_vars_size(&vars, 3);
  assert_vars_contains(&vars, "a");
  assert_vars_contains(&vars, "b");
  assert_vars_contains(&vars, "obj.prop");
  darray_deinit(&vars);
  fscript_destroy(fscript);

  TK_OBJECT_UNREF(obj);
}

/* 多层嵌套属性路径 */
TEST(FScriptGetVars, multi_level_path) {
  darray_t vars;
  tk_object_t* obj = object_default_create();
  darray_init(&vars, 8, (tk_destroy_t)default_destroy, (tk_compare_t)tk_str_cmp);

  fscript_t* fscript = fscript_create(obj, "AAA.BBB + item.CC");
  fscript_get_vars(fscript, FSCRIPT_VAR_FILTER_ALL, &vars);
  assert_vars_size(&vars, 2);
  assert_vars_contains(&vars, "AAA.BBB");
  assert_vars_contains(&vars, "item.CC");
  darray_deinit(&vars);
  fscript_destroy(fscript);

  TK_OBJECT_UNREF(obj);
}

/* 数字常量不应作为变量 */
TEST(FScriptGetVars, number_literal) {
  darray_t vars;
  tk_object_t* obj = object_default_create();
  darray_init(&vars, 8, (tk_destroy_t)default_destroy, (tk_compare_t)tk_str_cmp);

  fscript_t* fscript = fscript_create(obj, "1 + 2.5");
  fscript_get_vars(fscript, FSCRIPT_VAR_FILTER_ALL, &vars);
  assert_vars_size(&vars, 0);
  darray_deinit(&vars);
  fscript_destroy(fscript);

  TK_OBJECT_UNREF(obj);
}

/* 字符串常量不应作为变量 */
TEST(FScriptGetVars, string_literal) {
  darray_t vars;
  tk_object_t* obj = object_default_create();
  darray_init(&vars, 8, (tk_destroy_t)default_destroy, (tk_compare_t)tk_str_cmp);

  fscript_t* fscript = fscript_create(obj, "'hello' + \"world\"");
  fscript_get_vars(fscript, FSCRIPT_VAR_FILTER_ALL, &vars);
  assert_vars_size(&vars, 0);
  darray_deinit(&vars);
  fscript_destroy(fscript);

  TK_OBJECT_UNREF(obj);
}

/* true/false 不应作为变量 */
TEST(FScriptGetVars, bool_literal) {
  darray_t vars;
  tk_object_t* obj = object_default_create();
  darray_init(&vars, 8, (tk_destroy_t)default_destroy, (tk_compare_t)tk_str_cmp);

  fscript_t* fscript = fscript_create(obj, "true + false");
  fscript_get_vars(fscript, FSCRIPT_VAR_FILTER_ALL, &vars);
  assert_vars_size(&vars, 0);
  darray_deinit(&vars);
  fscript_destroy(fscript);

  TK_OBJECT_UNREF(obj);
}

/* 函数调用不应提取为变量（函数名不算变量） */
TEST(FScriptGetVars, func_call) {
  darray_t vars;
  tk_object_t* obj = object_default_create();
  darray_init(&vars, 8, (tk_destroy_t)default_destroy, (tk_compare_t)tk_str_cmp);

  fscript_t* fscript = fscript_create(obj, "sum(1, 2)");
  fscript_get_vars(fscript, FSCRIPT_VAR_FILTER_ALL, &vars);
  /* sum 是函数调用，不是变量；1,2 是数字也不是变量 */
  assert_vars_size(&vars, 0);
  darray_deinit(&vars);
  fscript_destroy(fscript);

  TK_OBJECT_UNREF(obj);
}

/* 函数参数中的变量 */
TEST(FScriptGetVars, func_call_with_vars) {
  darray_t vars;
  tk_object_t* obj = object_default_create();
  darray_init(&vars, 8, (tk_destroy_t)default_destroy, (tk_compare_t)tk_str_cmp);

  fscript_t* fscript = fscript_create(obj, "sum(a, b)");
  fscript_get_vars(fscript, FSCRIPT_VAR_FILTER_ALL, &vars);
  assert_vars_size(&vars, 2);
  assert_vars_contains(&vars, "a");
  assert_vars_contains(&vars, "b");
  darray_deinit(&vars);
  fscript_destroy(fscript);

  TK_OBJECT_UNREF(obj);
}

/* 嵌套函数调用 */
TEST(FScriptGetVars, nested_func_call) {
  darray_t vars;
  tk_object_t* obj = object_default_create();
  darray_init(&vars, 8, (tk_destroy_t)default_destroy, (tk_compare_t)tk_str_cmp);

  fscript_t* fscript = fscript_create(obj, "sub(sum(a, b), c)");
  fscript_get_vars(fscript, FSCRIPT_VAR_FILTER_ALL, &vars);
  assert_vars_size(&vars, 3);
  assert_vars_contains(&vars, "a");
  assert_vars_contains(&vars, "b");
  assert_vars_contains(&vars, "c");
  darray_deinit(&vars);
  fscript_destroy(fscript);

  TK_OBJECT_UNREF(obj);
}

/* 赋值表达式 */
TEST(FScriptGetVars, assign) {
  darray_t vars;
  tk_object_t* obj = object_default_create();
  darray_init(&vars, 8, (tk_destroy_t)default_destroy, (tk_compare_t)tk_str_cmp);

  fscript_t* fscript = fscript_create(obj, "a = b + 1");
  fscript_get_vars(fscript, FSCRIPT_VAR_FILTER_ALL, &vars);
  assert_vars_size(&vars, 2);
  assert_vars_contains(&vars, "a");
  assert_vars_contains(&vars, "b");
  darray_deinit(&vars);
  fscript_destroy(fscript);

  TK_OBJECT_UNREF(obj);
}

/* var 局部变量声明 */
TEST(FScriptGetVars, var_decl) {
  darray_t vars;
  tk_object_t* obj = object_default_create();
  darray_init(&vars, 8, (tk_destroy_t)default_destroy, (tk_compare_t)tk_str_cmp);

  fscript_t* fscript = fscript_create(obj, "var a = 1; var b = 2; var c = a + b; c");
  fscript_get_vars(fscript, FSCRIPT_VAR_FILTER_ALL, &vars);
  assert_vars_size(&vars, 3);
  assert_vars_contains(&vars, "a");
  assert_vars_contains(&vars, "b");
  assert_vars_contains(&vars, "c");
  darray_deinit(&vars);
  fscript_destroy(fscript);

  TK_OBJECT_UNREF(obj);
}

/* set/get/unset */
TEST(FScriptGetVars, set_get_unset) {
  darray_t vars;
  tk_object_t* obj = object_default_create();
  darray_init(&vars, 8, (tk_destroy_t)default_destroy, (tk_compare_t)tk_str_cmp);

  fscript_t* fscript = fscript_create(obj, "set(a, 3); get(a); unset(a)");
  fscript_get_vars(fscript, FSCRIPT_VAR_FILTER_ALL, &vars);
  assert_vars_size(&vars, 1);
  assert_vars_contains(&vars, "a");
  darray_deinit(&vars);
  fscript_destroy(fscript);

  TK_OBJECT_UNREF(obj);
}

/* 运算符表达式 */
TEST(FScriptGetVars, operators) {
  darray_t vars;
  tk_object_t* obj = object_default_create();
  darray_init(&vars, 8, (tk_destroy_t)default_destroy, (tk_compare_t)tk_str_cmp);

  fscript_t* fscript = fscript_create(obj, "a + b - c * d / e % f");
  fscript_get_vars(fscript, FSCRIPT_VAR_FILTER_ALL, &vars);
  assert_vars_size(&vars, 6);
  assert_vars_contains(&vars, "a");
  assert_vars_contains(&vars, "b");
  assert_vars_contains(&vars, "c");
  assert_vars_contains(&vars, "d");
  assert_vars_contains(&vars, "e");
  assert_vars_contains(&vars, "f");
  darray_deinit(&vars);
  fscript_destroy(fscript);

  TK_OBJECT_UNREF(obj);
}

/* 比较运算符 */
TEST(FScriptGetVars, compare) {
  darray_t vars;
  tk_object_t* obj = object_default_create();
  darray_init(&vars, 8, (tk_destroy_t)default_destroy, (tk_compare_t)tk_str_cmp);

  fscript_t* fscript = fscript_create(obj, "a < b && c > d || e == f");
  fscript_get_vars(fscript, FSCRIPT_VAR_FILTER_ALL, &vars);
  assert_vars_size(&vars, 6);
  assert_vars_contains(&vars, "a");
  assert_vars_contains(&vars, "b");
  assert_vars_contains(&vars, "c");
  assert_vars_contains(&vars, "d");
  assert_vars_contains(&vars, "e");
  assert_vars_contains(&vars, "f");
  darray_deinit(&vars);
  fscript_destroy(fscript);

  TK_OBJECT_UNREF(obj);
}

/* 三目运算符 */
TEST(FScriptGetVars, ternary) {
  darray_t vars;
  tk_object_t* obj = object_default_create();
  darray_init(&vars, 8, (tk_destroy_t)default_destroy, (tk_compare_t)tk_str_cmp);

  fscript_t* fscript = fscript_create(obj, "a ? b : c");
  fscript_get_vars(fscript, FSCRIPT_VAR_FILTER_ALL, &vars);
  assert_vars_size(&vars, 3);
  assert_vars_contains(&vars, "a");
  assert_vars_contains(&vars, "b");
  assert_vars_contains(&vars, "c");
  darray_deinit(&vars);
  fscript_destroy(fscript);

  TK_OBJECT_UNREF(obj);
}

/* if 语句 */
TEST(FScriptGetVars, if_statement) {
  darray_t vars;
  tk_object_t* obj = object_default_create();
  darray_init(&vars, 8, (tk_destroy_t)default_destroy, (tk_compare_t)tk_str_cmp);

  fscript_t* fscript = fscript_create(obj, "if(a > 0) { b } else { c }");
  fscript_get_vars(fscript, FSCRIPT_VAR_FILTER_ALL, &vars);
  assert_vars_size(&vars, 3);
  assert_vars_contains(&vars, "a");
  assert_vars_contains(&vars, "b");
  assert_vars_contains(&vars, "c");
  darray_deinit(&vars);
  fscript_destroy(fscript);

  TK_OBJECT_UNREF(obj);
}

/* if-elif-else 语句 */
TEST(FScriptGetVars, if_elif_else) {
  darray_t vars;
  tk_object_t* obj = object_default_create();
  darray_init(&vars, 8, (tk_destroy_t)default_destroy, (tk_compare_t)tk_str_cmp);

  fscript_t* fscript = fscript_create(obj, "if(a > 0) { b } else if(c > 0) { d } else { e }");
  fscript_get_vars(fscript, FSCRIPT_VAR_FILTER_ALL, &vars);
  assert_vars_contains(&vars, "a");
  assert_vars_contains(&vars, "b");
  assert_vars_contains(&vars, "c");
  assert_vars_contains(&vars, "d");
  assert_vars_contains(&vars, "e");
  darray_deinit(&vars);
  fscript_destroy(fscript);

  TK_OBJECT_UNREF(obj);
}

/* while 循环 */
TEST(FScriptGetVars, while_loop) {
  darray_t vars;
  tk_object_t* obj = object_default_create();
  darray_init(&vars, 8, (tk_destroy_t)default_destroy, (tk_compare_t)tk_str_cmp);

  fscript_t* fscript = fscript_create(obj, "while(a < 100) { a = a + 1 }; a");
  fscript_get_vars(fscript, FSCRIPT_VAR_FILTER_ALL, &vars);
  assert_vars_contains(&vars, "a");
  darray_deinit(&vars);
  fscript_destroy(fscript);

  TK_OBJECT_UNREF(obj);
}

/* until 循环 */
TEST(FScriptGetVars, until_loop) {
  darray_t vars;
  tk_object_t* obj = object_default_create();
  darray_init(&vars, 8, (tk_destroy_t)default_destroy, (tk_compare_t)tk_str_cmp);

  fscript_t* fscript = fscript_create(obj, "until(a >= 100) { a = a + 1 }; a");
  fscript_get_vars(fscript, FSCRIPT_VAR_FILTER_ALL, &vars);
  assert_vars_contains(&vars, "a");
  darray_deinit(&vars);
  fscript_destroy(fscript);

  TK_OBJECT_UNREF(obj);
}

/* repeat 循环 */
TEST(FScriptGetVars, repeat_loop) {
  darray_t vars;
  tk_object_t* obj = object_default_create();
  darray_init(&vars, 8, (tk_destroy_t)default_destroy, (tk_compare_t)tk_str_cmp);

  fscript_t* fscript = fscript_create(obj, "repeat(i, 0, 100, 1) { a = a + 1 }; a");
  fscript_get_vars(fscript, FSCRIPT_VAR_FILTER_ALL, &vars);
  assert_vars_contains(&vars, "i");
  assert_vars_contains(&vars, "a");
  darray_deinit(&vars);
  fscript_destroy(fscript);

  TK_OBJECT_UNREF(obj);
}

/* repeat_times 循环 */
TEST(FScriptGetVars, repeat_times_loop) {
  darray_t vars;
  tk_object_t* obj = object_default_create();
  darray_init(&vars, 8, (tk_destroy_t)default_destroy, (tk_compare_t)tk_str_cmp);

  fscript_t* fscript = fscript_create(obj, "repeat_times(100) { a = a + 1 }; a");
  fscript_get_vars(fscript, FSCRIPT_VAR_FILTER_ALL, &vars);
  assert_vars_contains(&vars, "a");
  darray_deinit(&vars);
  fscript_destroy(fscript);

  TK_OBJECT_UNREF(obj);
}

/* for_in 循环 */
TEST(FScriptGetVars, for_in_loop) {
  darray_t vars;
  tk_object_t* obj = object_default_create();
  darray_init(&vars, 8, (tk_destroy_t)default_destroy, (tk_compare_t)tk_str_cmp);

  fscript_t* fscript = fscript_create(obj, "for_in(i, arr) { a = a + i }; a");
  fscript_get_vars(fscript, FSCRIPT_VAR_FILTER_ALL, &vars);
  assert_vars_contains(&vars, "i");
  assert_vars_contains(&vars, "arr");
  assert_vars_contains(&vars, "a");
  darray_deinit(&vars);
  fscript_destroy(fscript);

  TK_OBJECT_UNREF(obj);
}

/* function 定义 */
TEST(FScriptGetVars, function_def) {
  darray_t vars;
  tk_object_t* obj = object_default_create();
  darray_init(&vars, 8, (tk_destroy_t)default_destroy, (tk_compare_t)tk_str_cmp);

  fscript_t* fscript = fscript_create(obj, "function add(x, y) { return x + y }; add(a, b)");
  fscript_get_vars(fscript, FSCRIPT_VAR_FILTER_ALL, &vars);
  assert_vars_contains(&vars, "x");
  assert_vars_contains(&vars, "y");
  assert_vars_contains(&vars, "a");
  assert_vars_contains(&vars, "b");
  darray_deinit(&vars);
  fscript_destroy(fscript);

  TK_OBJECT_UNREF(obj);
}

/* return 语句 */
TEST(FScriptGetVars, return_stmt) {
  darray_t vars;
  tk_object_t* obj = object_default_create();
  darray_init(&vars, 8, (tk_destroy_t)default_destroy, (tk_compare_t)tk_str_cmp);

  fscript_t* fscript = fscript_create(obj, "if(a > 0) { return a }; b");
  fscript_get_vars(fscript, FSCRIPT_VAR_FILTER_ALL, &vars);
  assert_vars_contains(&vars, "a");
  assert_vars_contains(&vars, "b");
  darray_deinit(&vars);
  fscript_destroy(fscript);

  TK_OBJECT_UNREF(obj);
}

/* global. 前缀的变量 */
TEST(FScriptGetVars, global_prefix) {
  darray_t vars;
  tk_object_t* obj = object_default_create();
  darray_init(&vars, 8, (tk_destroy_t)default_destroy, (tk_compare_t)tk_str_cmp);

  fscript_t* fscript = fscript_create(obj, "global.a + b");
  fscript_get_vars(fscript, FSCRIPT_VAR_FILTER_ALL, &vars);
  /* global.a 在解析时 value_id 存储的是 "global.a" */
  assert_vars_contains(&vars, "global.a");
  assert_vars_contains(&vars, "b");
  darray_deinit(&vars);
  fscript_destroy(fscript);

  TK_OBJECT_UNREF(obj);
}

/* $ 前缀变量 */
TEST(FScriptGetVars, dollar_prefix) {
  darray_t vars;
  tk_object_t* obj = object_default_create();
  darray_init(&vars, 8, (tk_destroy_t)default_destroy, (tk_compare_t)tk_str_cmp);

  fscript_t* fscript = fscript_create(obj, "$aaa + b");
  fscript_get_vars(fscript, FSCRIPT_VAR_FILTER_ALL, &vars);
  /* $aaa 在 token_to_value 中 value_id 存储时不包含 $（fscript_get_var 自动去掉 $） */
  assert_vars_size(&vars, 2);
  assert_vars_contains(&vars, "aaa");
  assert_vars_contains(&vars, "b");
  darray_deinit(&vars);
  fscript_destroy(fscript);

  TK_OBJECT_UNREF(obj);
}

/* 混合表达式：变量、函数、数字、字符串 */
TEST(FScriptGetVars, mixed) {
  darray_t vars;
  tk_object_t* obj = object_default_create();
  darray_init(&vars, 8, (tk_destroy_t)default_destroy, (tk_compare_t)tk_str_cmp);

  fscript_t* fscript = fscript_create(obj, "a + sum(b, c) * 2 - 'hello'");
  fscript_get_vars(fscript, FSCRIPT_VAR_FILTER_ALL, &vars);
  assert_vars_size(&vars, 3);
  assert_vars_contains(&vars, "a");
  assert_vars_contains(&vars, "b");
  assert_vars_contains(&vars, "c");
  assert_vars_not_contains(&vars, "sum");
  darray_deinit(&vars);
  fscript_destroy(fscript);

  TK_OBJECT_UNREF(obj);
}

/* print 函数中的变量 */
TEST(FScriptGetVars, print_func) {
  darray_t vars;
  tk_object_t* obj = object_default_create();
  darray_init(&vars, 8, (tk_destroy_t)default_destroy, (tk_compare_t)tk_str_cmp);

  fscript_t* fscript = fscript_create(obj, "print(a + b)");
  fscript_get_vars(fscript, FSCRIPT_VAR_FILTER_ALL, &vars);
  assert_vars_size(&vars, 2);
  assert_vars_contains(&vars, "a");
  assert_vars_contains(&vars, "b");
  darray_deinit(&vars);
  fscript_destroy(fscript);

  TK_OBJECT_UNREF(obj);
}

/* 重复变量只出现一次 */
TEST(FScriptGetVars, duplicate) {
  darray_t vars;
  tk_object_t* obj = object_default_create();
  darray_init(&vars, 8, (tk_destroy_t)default_destroy, (tk_compare_t)tk_str_cmp);

  fscript_t* fscript = fscript_create(obj, "a + a * a");
  fscript_get_vars(fscript, FSCRIPT_VAR_FILTER_ALL, &vars);
  assert_vars_size(&vars, 1);
  assert_vars_contains(&vars, "a");
  darray_deinit(&vars);
  fscript_destroy(fscript);

  TK_OBJECT_UNREF(obj);
}

/* 注释中的内容不影响变量提取 */
TEST(FScriptGetVars, comments) {
  darray_t vars;
  tk_object_t* obj = object_default_create();
  darray_init(&vars, 8, (tk_destroy_t)default_destroy, (tk_compare_t)tk_str_cmp);

  fscript_t* fscript = fscript_create(obj, "// this is comment\na + b /* block comment */");
  fscript_get_vars(fscript, FSCRIPT_VAR_FILTER_ALL, &vars);
  assert_vars_size(&vars, 2);
  assert_vars_contains(&vars, "a");
  assert_vars_contains(&vars, "b");
  darray_deinit(&vars);
  fscript_destroy(fscript);

  TK_OBJECT_UNREF(obj);
}

/* 仅数字和字符串，无变量 */
TEST(FScriptGetVars, no_vars) {
  darray_t vars;
  tk_object_t* obj = object_default_create();
  darray_init(&vars, 8, (tk_destroy_t)default_destroy, (tk_compare_t)tk_str_cmp);

  fscript_t* fscript = fscript_create(obj, "sum(1, 2) + 'hello'");
  fscript_get_vars(fscript, FSCRIPT_VAR_FILTER_ALL, &vars);
  assert_vars_size(&vars, 0);
  darray_deinit(&vars);
  fscript_destroy(fscript);

  TK_OBJECT_UNREF(obj);
}

/* 多语句 */
TEST(FScriptGetVars, multi_statement) {
  darray_t vars;
  tk_object_t* obj = object_default_create();
  darray_init(&vars, 8, (tk_destroy_t)default_destroy, (tk_compare_t)tk_str_cmp);

  fscript_t* fscript = fscript_create(obj, "set(a, 1); set(b, 2); a + b");
  fscript_get_vars(fscript, FSCRIPT_VAR_FILTER_ALL, &vars);
  assert_vars_size(&vars, 2);
  assert_vars_contains(&vars, "a");
  assert_vars_contains(&vars, "b");
  darray_deinit(&vars);
  fscript_destroy(fscript);

  TK_OBJECT_UNREF(obj);
}

/* 复合赋值 + 属性路径 */
TEST(FScriptGetVars, complex_assign) {
  darray_t vars;
  tk_object_t* obj = object_default_create();
  darray_init(&vars, 8, (tk_destroy_t)default_destroy, (tk_compare_t)tk_str_cmp);

  fscript_t* fscript = fscript_create(obj, "obj.value = a + obj.other");
  fscript_get_vars(fscript, FSCRIPT_VAR_FILTER_ALL, &vars);
  assert_vars_contains(&vars, "obj.value");
  assert_vars_contains(&vars, "a");
  assert_vars_contains(&vars, "obj.other");
  darray_deinit(&vars);
  fscript_destroy(fscript);

  TK_OBJECT_UNREF(obj);
}

/* 位运算中的变量 */
TEST(FScriptGetVars, bitwise) {
  darray_t vars;
  tk_object_t* obj = object_default_create();
  darray_init(&vars, 8, (tk_destroy_t)default_destroy, (tk_compare_t)tk_str_cmp);

  fscript_t* fscript = fscript_create(obj, "a & b | c ^ d");
  fscript_get_vars(fscript, FSCRIPT_VAR_FILTER_ALL, &vars);
  assert_vars_size(&vars, 4);
  assert_vars_contains(&vars, "a");
  assert_vars_contains(&vars, "b");
  assert_vars_contains(&vars, "c");
  assert_vars_contains(&vars, "d");
  darray_deinit(&vars);
  fscript_destroy(fscript);

  TK_OBJECT_UNREF(obj);
}

/* 逻辑运算 */
TEST(FScriptGetVars, logical) {
  darray_t vars;
  tk_object_t* obj = object_default_create();
  darray_init(&vars, 8, (tk_destroy_t)default_destroy, (tk_compare_t)tk_str_cmp);

  fscript_t* fscript = fscript_create(obj, "a && b || !c");
  fscript_get_vars(fscript, FSCRIPT_VAR_FILTER_ALL, &vars);
  assert_vars_contains(&vars, "a");
  assert_vars_contains(&vars, "b");
  assert_vars_contains(&vars, "c");
  darray_deinit(&vars);
  fscript_destroy(fscript);

  TK_OBJECT_UNREF(obj);
}

/* 条件表达式中的属性路径 */
TEST(FScriptGetVars, ternary_path) {
  darray_t vars;
  tk_object_t* obj = object_default_create();
  darray_init(&vars, 8, (tk_destroy_t)default_destroy, (tk_compare_t)tk_str_cmp);

  fscript_t* fscript = fscript_create(obj, "obj.enabled ? obj.name : 'default'");
  fscript_get_vars(fscript, FSCRIPT_VAR_FILTER_ALL, &vars);
  assert_vars_size(&vars, 2);
  assert_vars_contains(&vars, "obj.enabled");
  assert_vars_contains(&vars, "obj.name");
  darray_deinit(&vars);
  fscript_destroy(fscript);

  TK_OBJECT_UNREF(obj);
}

/* ===== fscript_get_vars filter 测试 ===== */

/* ---- SYSTEM filter ---- */

/* 简单系统变量 */
TEST(FScriptGetVarsFilter, system_simple) {
  darray_t vars;
  tk_object_t* obj = object_default_create();
  darray_init(&vars, 8, (tk_destroy_t)default_destroy, (tk_compare_t)tk_str_cmp);

  fscript_t* fscript = fscript_create(obj, "global.a + global.b");
  fscript_get_vars(fscript, FSCRIPT_VAR_FILTER_SYSTEM, &vars);
  assert_vars_size(&vars, 2);
  assert_vars_contains(&vars, "global.a");
  assert_vars_contains(&vars, "global.b");
  darray_deinit(&vars);
  fscript_destroy(fscript);

  TK_OBJECT_UNREF(obj);
}

/* 系统变量带属性路径，保留 global. 前缀 */
TEST(FScriptGetVarsFilter, system_dotted_path) {
  darray_t vars;
  tk_object_t* obj = object_default_create();
  darray_init(&vars, 8, (tk_destroy_t)default_destroy, (tk_compare_t)tk_str_cmp);

  fscript_t* fscript = fscript_create(obj, "global.obj.prop + global.config.database.host");
  fscript_get_vars(fscript, FSCRIPT_VAR_FILTER_SYSTEM, &vars);
  assert_vars_size(&vars, 2);
  assert_vars_contains(&vars, "global.obj.prop");
  assert_vars_contains(&vars, "global.config.database.host");
  darray_deinit(&vars);
  fscript_destroy(fscript);

  TK_OBJECT_UNREF(obj);
}

/* 系统变量与全局/局部变量混合，只提取系统变量 */
TEST(FScriptGetVarsFilter, system_mixed) {
  darray_t vars;
  tk_object_t* obj = object_default_create();
  darray_init(&vars, 8, (tk_destroy_t)default_destroy, (tk_compare_t)tk_str_cmp);

  fscript_t* fscript = fscript_create(obj, "global.a + b * obj.prop");
  fscript_get_vars(fscript, FSCRIPT_VAR_FILTER_SYSTEM, &vars);
  assert_vars_size(&vars, 1);
  assert_vars_contains(&vars, "global.a");
  assert_vars_not_contains(&vars, "b");
  assert_vars_not_contains(&vars, "obj.prop");
  darray_deinit(&vars);
  fscript_destroy(fscript);

  TK_OBJECT_UNREF(obj);
}

/* 无系统变量 */
TEST(FScriptGetVarsFilter, system_no_system_vars) {
  darray_t vars;
  tk_object_t* obj = object_default_create();
  darray_init(&vars, 8, (tk_destroy_t)default_destroy, (tk_compare_t)tk_str_cmp);

  fscript_t* fscript = fscript_create(obj, "a + b * 2");
  fscript_get_vars(fscript, FSCRIPT_VAR_FILTER_SYSTEM, &vars);
  assert_vars_size(&vars, 0);
  darray_deinit(&vars);
  fscript_destroy(fscript);

  TK_OBJECT_UNREF(obj);
}

/* 系统变量在函数调用参数中 */
TEST(FScriptGetVarsFilter, system_in_func_args) {
  darray_t vars;
  tk_object_t* obj = object_default_create();
  darray_init(&vars, 8, (tk_destroy_t)default_destroy, (tk_compare_t)tk_str_cmp);

  fscript_t* fscript = fscript_create(obj, "sum(global.x, global.y)");
  fscript_get_vars(fscript, FSCRIPT_VAR_FILTER_SYSTEM, &vars);
  assert_vars_size(&vars, 2);
  assert_vars_contains(&vars, "global.x");
  assert_vars_contains(&vars, "global.y");
  darray_deinit(&vars);
  fscript_destroy(fscript);

  TK_OBJECT_UNREF(obj);
}

/* 系统变量在 if 语句中 */
TEST(FScriptGetVarsFilter, system_in_if) {
  darray_t vars;
  tk_object_t* obj = object_default_create();
  darray_init(&vars, 8, (tk_destroy_t)default_destroy, (tk_compare_t)tk_str_cmp);

  fscript_t* fscript = fscript_create(obj, "if(global.flag) { global.result } else { c }");
  fscript_get_vars(fscript, FSCRIPT_VAR_FILTER_SYSTEM, &vars);
  assert_vars_size(&vars, 2);
  assert_vars_contains(&vars, "global.flag");
  assert_vars_contains(&vars, "global.result");
  assert_vars_not_contains(&vars, "c");
  darray_deinit(&vars);
  fscript_destroy(fscript);

  TK_OBJECT_UNREF(obj);
}

/* 系统变量在 function 定义中 */
TEST(FScriptGetVarsFilter, system_in_func_def) {
  darray_t vars;
  tk_object_t* obj = object_default_create();
  darray_init(&vars, 8, (tk_destroy_t)default_destroy, (tk_compare_t)tk_str_cmp);

  fscript_t* fscript =
      fscript_create(obj, "function add(x, y) { return global.base + x + y }; add(a, b)");
  fscript_get_vars(fscript, FSCRIPT_VAR_FILTER_SYSTEM, &vars);
  assert_vars_size(&vars, 1);
  assert_vars_contains(&vars, "global.base");
  assert_vars_not_contains(&vars, "x");
  assert_vars_not_contains(&vars, "y");
  assert_vars_not_contains(&vars, "a");
  assert_vars_not_contains(&vars, "b");
  darray_deinit(&vars);
  fscript_destroy(fscript);

  TK_OBJECT_UNREF(obj);
}

/* ---- LOCAL filter ---- */

/* 简单局部变量 */
TEST(FScriptGetVarsFilter, local_simple) {
  darray_t vars;
  tk_object_t* obj = object_default_create();
  darray_init(&vars, 8, (tk_destroy_t)default_destroy, (tk_compare_t)tk_str_cmp);

  fscript_t* fscript = fscript_create(obj, "var x = 1; var y = 2; x + y");
  fscript_get_vars(fscript, FSCRIPT_VAR_FILTER_LOCAL, &vars);
  assert_vars_size(&vars, 2);
  assert_vars_contains(&vars, "x");
  assert_vars_contains(&vars, "y");
  darray_deinit(&vars);
  fscript_destroy(fscript);

  TK_OBJECT_UNREF(obj);
}

/* 无局部变量 */
TEST(FScriptGetVarsFilter, local_no_local_vars) {
  darray_t vars;
  tk_object_t* obj = object_default_create();
  darray_init(&vars, 8, (tk_destroy_t)default_destroy, (tk_compare_t)tk_str_cmp);

  fscript_t* fscript = fscript_create(obj, "a + b * 2");
  fscript_get_vars(fscript, FSCRIPT_VAR_FILTER_LOCAL, &vars);
  assert_vars_size(&vars, 0);
  darray_deinit(&vars);
  fscript_destroy(fscript);

  TK_OBJECT_UNREF(obj);
}

/* 局部变量与全局变量混合 */
TEST(FScriptGetVarsFilter, local_mixed) {
  darray_t vars;
  tk_object_t* obj = object_default_create();
  darray_init(&vars, 8, (tk_destroy_t)default_destroy, (tk_compare_t)tk_str_cmp);

  fscript_t* fscript = fscript_create(obj, "var x = a + b; x * c");
  fscript_get_vars(fscript, FSCRIPT_VAR_FILTER_LOCAL, &vars);
  assert_vars_size(&vars, 1);
  assert_vars_contains(&vars, "x");
  assert_vars_not_contains(&vars, "a");
  assert_vars_not_contains(&vars, "b");
  assert_vars_not_contains(&vars, "c");
  darray_deinit(&vars);
  fscript_destroy(fscript);

  TK_OBJECT_UNREF(obj);
}

/* 局部变量带属性路径 */
TEST(FScriptGetVarsFilter, local_dotted_path) {
  darray_t vars;
  tk_object_t* obj = object_default_create();
  darray_init(&vars, 8, (tk_destroy_t)default_destroy, (tk_compare_t)tk_str_cmp);

  fscript_t* fscript = fscript_create(obj, "var item = obj.prop; item.name");
  fscript_get_vars(fscript, FSCRIPT_VAR_FILTER_LOCAL, &vars);
  assert_vars_size(&vars, 2);
  assert_vars_contains(&vars, "item");
  assert_vars_contains(&vars, "item.name");
  assert_vars_not_contains(&vars, "obj.prop");
  darray_deinit(&vars);
  fscript_destroy(fscript);

  TK_OBJECT_UNREF(obj);
}

/* ---- GLOBAL (上下文) filter ---- */

/* 简单全局(上下文)变量 */
TEST(FScriptGetVarsFilter, global_simple) {
  darray_t vars;
  tk_object_t* obj = object_default_create();
  darray_init(&vars, 8, (tk_destroy_t)default_destroy, (tk_compare_t)tk_str_cmp);

  fscript_t* fscript = fscript_create(obj, "a + b * 2");
  fscript_get_vars(fscript, FSCRIPT_VAR_FILTER_GLOBAL, &vars);
  assert_vars_size(&vars, 2);
  assert_vars_contains(&vars, "a");
  assert_vars_contains(&vars, "b");
  darray_deinit(&vars);
  fscript_destroy(fscript);

  TK_OBJECT_UNREF(obj);
}

/* 全局(上下文)变量带属性路径 */
TEST(FScriptGetVarsFilter, global_dotted_path) {
  darray_t vars;
  tk_object_t* obj = object_default_create();
  darray_init(&vars, 8, (tk_destroy_t)default_destroy, (tk_compare_t)tk_str_cmp);

  fscript_t* fscript = fscript_create(obj, "obj.prop + item.name");
  fscript_get_vars(fscript, FSCRIPT_VAR_FILTER_GLOBAL, &vars);
  assert_vars_size(&vars, 2);
  assert_vars_contains(&vars, "obj.prop");
  assert_vars_contains(&vars, "item.name");
  darray_deinit(&vars);
  fscript_destroy(fscript);

  TK_OBJECT_UNREF(obj);
}

/* 无全局(上下文)变量（只有系统变量和局部变量） */
TEST(FScriptGetVarsFilter, global_no_global_vars) {
  darray_t vars;
  tk_object_t* obj = object_default_create();
  darray_init(&vars, 8, (tk_destroy_t)default_destroy, (tk_compare_t)tk_str_cmp);

  fscript_t* fscript = fscript_create(obj, "var x = 1; global.a + x");
  fscript_get_vars(fscript, FSCRIPT_VAR_FILTER_GLOBAL, &vars);
  assert_vars_size(&vars, 0);
  darray_deinit(&vars);
  fscript_destroy(fscript);

  TK_OBJECT_UNREF(obj);
}

/* 全局(上下文)变量在 function 定义中 */
TEST(FScriptGetVarsFilter, global_in_func_def) {
  darray_t vars;
  tk_object_t* obj = object_default_create();
  darray_init(&vars, 8, (tk_destroy_t)default_destroy, (tk_compare_t)tk_str_cmp);

  fscript_t* fscript = fscript_create(obj, "function add(x, y) { return base + x + y }; add(a, b)");
  fscript_get_vars(fscript, FSCRIPT_VAR_FILTER_GLOBAL, &vars);
  assert_vars_size(&vars, 3);
  assert_vars_contains(&vars, "base");
  assert_vars_contains(&vars, "a");
  assert_vars_contains(&vars, "b");
  assert_vars_not_contains(&vars, "x");
  assert_vars_not_contains(&vars, "y");
  darray_deinit(&vars);
  fscript_destroy(fscript);

  TK_OBJECT_UNREF(obj);
}

/* 全局(上下文)对象赋值给局部变量后，解析局部变量的带属性路径，拼凑出对应的全局(上下文)对象 */
TEST(FScriptGetVarsFilter, global_dotted_path_from_local) {
  darray_t vars;
  tk_object_t* obj = object_default_create();
  darray_init(&vars, 8, (tk_destroy_t)default_destroy, (tk_compare_t)tk_str_cmp);

  fscript_t* fscript = fscript_create(obj, "var item = obj.prop; item.name");
  fscript_get_vars(fscript, FSCRIPT_VAR_FILTER_GLOBAL, &vars);
  assert_vars_size(&vars, 2);
  assert_vars_contains(&vars, "obj.prop");
  assert_vars_contains(&vars, "obj.prop.name");
  assert_vars_not_contains(&vars, "item");
  assert_vars_not_contains(&vars, "item.name");
  darray_deinit(&vars);
  fscript_destroy(fscript);

  TK_OBJECT_UNREF(obj);
}

/* ---- 组合 filter ---- */

/* SYSTEM | GLOBAL 组合 */
TEST(FScriptGetVarsFilter, system_and_global) {
  darray_t vars;
  tk_object_t* obj = object_default_create();
  darray_init(&vars, 8, (tk_destroy_t)default_destroy, (tk_compare_t)tk_str_cmp);

  fscript_t* fscript = fscript_create(obj, "global.a + b * global.c.name");
  fscript_get_vars(fscript, FSCRIPT_VAR_FILTER_SYSTEM | FSCRIPT_VAR_FILTER_GLOBAL, &vars);
  assert_vars_size(&vars, 3);
  assert_vars_contains(&vars, "global.a");
  assert_vars_contains(&vars, "global.c.name");
  assert_vars_contains(&vars, "b");
  darray_deinit(&vars);
  fscript_destroy(fscript);

  TK_OBJECT_UNREF(obj);
}

/* LOCAL | GLOBAL 组合 */
TEST(FScriptGetVarsFilter, local_and_global) {
  darray_t vars;
  tk_object_t* obj = object_default_create();
  darray_init(&vars, 8, (tk_destroy_t)default_destroy, (tk_compare_t)tk_str_cmp);

  fscript_t* fscript = fscript_create(obj, "var x = 1; a + b * x");
  fscript_get_vars(fscript, FSCRIPT_VAR_FILTER_LOCAL | FSCRIPT_VAR_FILTER_GLOBAL, &vars);
  assert_vars_size(&vars, 3);
  assert_vars_contains(&vars, "x");
  assert_vars_contains(&vars, "a");
  assert_vars_contains(&vars, "b");
  darray_deinit(&vars);
  fscript_destroy(fscript);

  TK_OBJECT_UNREF(obj);
}

/* FSCRIPT_VAR_FILTER_ALL 全部变量 */
TEST(FScriptGetVarsFilter, all_filter) {
  darray_t vars;
  tk_object_t* obj = object_default_create();
  darray_init(&vars, 8, (tk_destroy_t)default_destroy, (tk_compare_t)tk_str_cmp);

  fscript_t* fscript = fscript_create(obj, "var x = 1; global.a + b * obj.prop + x");
  fscript_get_vars(fscript, FSCRIPT_VAR_FILTER_ALL, &vars);
  assert_vars_size(&vars, 4);
  assert_vars_contains(&vars, "x");
  assert_vars_contains(&vars, "global.a");
  assert_vars_contains(&vars, "b");
  assert_vars_contains(&vars, "obj.prop");
  darray_deinit(&vars);
  fscript_destroy(fscript);

  TK_OBJECT_UNREF(obj);
}

/* ---- 特殊场景 ---- */

/* 同一表达式分别用不同 filter 查询，验证分离 */
TEST(FScriptGetVarsFilter, filter_separation) {
  darray_t sys_vars;
  darray_t local_vars;
  darray_t ctx_vars;
  darray_t all_vars;
  tk_object_t* obj = object_default_create();
  darray_init(&sys_vars, 8, (tk_destroy_t)default_destroy, (tk_compare_t)tk_str_cmp);
  darray_init(&local_vars, 8, (tk_destroy_t)default_destroy, (tk_compare_t)tk_str_cmp);
  darray_init(&ctx_vars, 8, (tk_destroy_t)default_destroy, (tk_compare_t)tk_str_cmp);
  darray_init(&all_vars, 8, (tk_destroy_t)default_destroy, (tk_compare_t)tk_str_cmp);

  fscript_t* fscript = fscript_create(obj, "var temp = global.base + ctx.data + temp");
  fscript_get_vars(fscript, FSCRIPT_VAR_FILTER_SYSTEM, &sys_vars);
  fscript_get_vars(fscript, FSCRIPT_VAR_FILTER_LOCAL, &local_vars);
  fscript_get_vars(fscript, FSCRIPT_VAR_FILTER_GLOBAL, &ctx_vars);
  fscript_get_vars(fscript, FSCRIPT_VAR_FILTER_ALL, &all_vars);

  assert_vars_size(&sys_vars, 1);
  assert_vars_contains(&sys_vars, "global.base");

  assert_vars_size(&local_vars, 1);
  assert_vars_contains(&local_vars, "temp");

  assert_vars_size(&ctx_vars, 1);
  assert_vars_contains(&ctx_vars, "ctx.data");

  assert_vars_size(&all_vars, 3);
  assert_vars_contains(&all_vars, "global.base");
  assert_vars_contains(&all_vars, "temp");
  assert_vars_contains(&all_vars, "ctx.data");

  darray_deinit(&sys_vars);
  darray_deinit(&local_vars);
  darray_deinit(&ctx_vars);
  darray_deinit(&all_vars);
  fscript_destroy(fscript);

  TK_OBJECT_UNREF(obj);
}

/* filter=0 默认返回全部变量 */
TEST(FScriptGetVarsFilter, filter_zero_default_all) {
  darray_t vars;
  tk_object_t* obj = object_default_create();
  darray_init(&vars, 8, (tk_destroy_t)default_destroy, (tk_compare_t)tk_str_cmp);

  fscript_t* fscript = fscript_create(obj, "var x = 1; global.a + b * obj.prop + x");
  fscript_get_vars(fscript, 0, &vars);
  assert_vars_size(&vars, 4);
  assert_vars_contains(&vars, "x");
  assert_vars_contains(&vars, "global.a");
  assert_vars_contains(&vars, "b");
  assert_vars_contains(&vars, "obj.prop");
  darray_deinit(&vars);
  fscript_destroy(fscript);

  TK_OBJECT_UNREF(obj);
}

/* 纯字面量表达式，任何 filter 都返回空 */
TEST(FScriptGetVarsFilter, no_vars_any_filter) {
  darray_t vars;
  tk_object_t* obj = object_default_create();
  darray_init(&vars, 8, (tk_destroy_t)default_destroy, (tk_compare_t)tk_str_cmp);

  fscript_t* fscript = fscript_create(obj, "1 + 2 + 'hello'");
  fscript_get_vars(fscript, FSCRIPT_VAR_FILTER_ALL, &vars);
  assert_vars_size(&vars, 0);
  darray_deinit(&vars);
  fscript_destroy(fscript);

  TK_OBJECT_UNREF(obj);
}
