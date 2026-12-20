/* Copyright 2026 ALTESSA SOLUTIONS INC.
 * Use of this source code is governed by an MIT-style license that can be
 * found in the LICENSE file. */

#include "sn_internal.h"
#include "sn_test.h"

/* Checks the JSON reader on valid input, surrogate pairs, malformed documents,
 * wide encodings, trailing commas and nesting depth. */
static void json(void) {
  sn_arena arena = {0};
  const char* yes =
      "{\"s\":\"\\ud83d\\ude00\",\"array\":[null,true,false,-1.25e2]}";
  sn_json* root =
      sn_json_read(&arena, (sn_bytes){(const uint8_t*)yes, strlen(yes)});
  SN_CHECK(root && sn_json_get(root, "s")->string.length == 4,
           "surrogate pair");
  const char* no[] = {"[1,,]",        "{\"x\":01}", "{\"x\":1.}", "\"\\ud800\"",
                      "[true false]", "{} garbage", "[NaN]"};

  for (size_t i = 0; i < sizeof no / sizeof *no; i++)
    SN_CHECK(
        !sn_json_read(&arena, (sn_bytes){(const uint8_t*)no[i], strlen(no[i])}),
        "invalid JSON %zu", i);

  const uint8_t wide[] = {'{', 0, '}', 0};
  SN_CHECK(sn_json_read(&arena, (sn_bytes){wide, sizeof wide}) != nullptr,
           "wide Unicode JSON");
  const uint8_t trailing[] = "[1,]";
  SN_CHECK(sn_json_read(&arena, (sn_bytes){trailing, sizeof trailing - 1}) !=
               nullptr,
           "trailing comma");
  uint8_t deep[132];
  memset(deep, '[', 66);
  memset(deep + 66, ']', 66);
  SN_CHECK(!sn_json_read(&arena, (sn_bytes){deep, sizeof deep}),
           "bounded nesting");
  sn_page page = {0};
  const char* table =
      "[{\"layerId\"#1,\"name\"#\"ink#hash\",\"isVisible\"#false}]";
  sn_layer_table(&arena, (sn_string){table, strlen(table)}, &page);
  SN_CHECK(page.layer_info_count == 1 && !page.layer_info[0].is_visible &&
               sn_equal(page.layer_info[0].name, "ink#hash"),
           "escaped layer table");
  const char* names[] = {"[{\"name\":\"#first\\\"#second\"}]",
                         "[{\"name\"#\"#first\\\"#second\"}]"};

  for (size_t i = 0; i < sizeof names / sizeof *names; i++) {
    page = (sn_page){0};
    sn_layer_table(&arena, (sn_string){names[i], strlen(names[i])}, &page);
    SN_CHECK(page.layer_info_count == 1 &&
                 sn_equal(page.layer_info[0].name, "#first\"#second"),
             "literal hashes in layer name %zu", i);
  }

  const uint8_t hash_object[] = "{\"name\"#\"layer\"}";
  SN_CHECK(
      !sn_json_read(&arena, (sn_bytes){hash_object, sizeof hash_object - 1}),
      "hash separators are specific to layer metadata");
  page = (sn_page){0};
  table = "[{\"layerId\":\"1\"}]";
  sn_layer_table(&arena, (sn_string){table, strlen(table)}, &page);
  SN_CHECK(!page.layer_info_count, "strict typed field");
  sn_arena_free(&arena);
}

/* Checks that a UTF-16 layer table with a byte-order mark keeps its non-ASCII
 * layer name. */
static void wide_layer_table(void) {
  /* Base64 of [{"name":"café"}] in UTF-16LE with a byte-order mark. */
  const char table[] = "//5bAHsAIgBuAGEAbQBlACIAOgAiAGMAYQBmAOkAIgB9AF0A";
  sn_arena arena = {0};
  sn_page page = {0};

  sn_layer_table(&arena, (sn_string){table, sizeof table - 1}, &page);
  SN_CHECK(page.layer_info_count == 1 &&
               sn_equal(page.layer_info[0].name, "caf\xc3\xa9"),
           "wide layer table preserves its non-ASCII name");
  sn_arena_free(&arena);
}

/* Checks that JSON escapes, UTF-16 and UTF-32 inputs decode to the same UTF-8
 * string. */
static void unicode_strings(void) {
  const uint8_t escapes[] = "\"A\\u00a2\\u20ac\\ud83d\\ude00\"";
  const uint8_t utf16[] = {0xff, 0xfe, '"',  0,    'A', 0,    0xa2, 0,
                           0xac, 0x20, 0x3d, 0xd8, 0,   0xde, '"',  0};
  const uint8_t utf32[] = {0, 0,   0xfe, 0xff, 0, 0,    0, '"', 0,    0,
                           0, 'A', 0,    0,    0, 0xa2, 0, 0,   0x20, 0xac,
                           0, 1,   0xf6, 0,    0, 0,    0, '"'};
  const sn_bytes inputs[] = {{escapes, sizeof escapes - 1},
                             {utf16, sizeof utf16},
                             {utf32, sizeof utf32}};
  sn_arena arena = {0};

  for (size_t i = 0; i < sizeof inputs / sizeof *inputs; i++) {
    sn_json* value = sn_json_read(&arena, inputs[i]);
    SN_CHECK(value && sn_equal(value->string,
                               "A\xc2\xa2\xe2\x82\xac\xf0\x9f\x98\x80"),
             "identical UTF-8 from JSON escapes and wide strings %zu", i);
  }

  sn_arena_free(&arena);
}

/* Runs the JSON tests. */
int main(void) {
  json();
  wide_layer_table();
  unicode_strings();
  return sn_test_report("json");
}
