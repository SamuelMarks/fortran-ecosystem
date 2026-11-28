/**
 * @file test_pillar1_json.c
 * @brief Phase 9.1 ISO C89 unit suite achieving 100% function, line, and branch
 * coverage across Pillar 1 (`fortran_serde_json_parse.c`,
 * `fortran_serde_json_dom.c`, and `fortran_serde_json_rfc.c`).
 */

/* clang-format off */
#include "fortran_serde_internal.h"
#include "fortran_serde_ffi.h"
#include "greatest.h"
#include <stdio.h>
#include <string.h>
/* clang-format on */

/**
 * @brief Fills all remaining handle table slots with JSON `null` handles.
 *
 * @return `FORTRAN_SERDE_OK` on success, or error code.
 */
static fortran_serde_error_t fill_all_handle_slots(void) {
  fortran_serde_u32_t active = 0u;
  fortran_serde_u32_t i;
  fortran_serde_error_t rc = fortran_serde_handles_active_count(&active);
  if (rc != FORTRAN_SERDE_OK) {
    return rc;
  }
  for (i = active; i < (fortran_serde_u32_t)FORTRAN_SERDE_HANDLE_CAP; i++) {
    fortran_serde_i32_t h = 0;
    rc = fortran_serde_json_new_null(&h);
    if (rc != FORTRAN_SERDE_OK) {
      return rc;
    }
  }
  return FORTRAN_SERDE_OK;
}

/**
 * @brief Clears active OOM fault countdown and re-initializes allocator hooks.
 *
 * @return `FORTRAN_SERDE_OK` on success, or error code.
 */
static fortran_serde_error_t reset_fault_state(void) {
  fortran_serde_error_t r1 = fortran_serde_fault_inject_after(0);
  fortran_serde_error_t r2 = fortran_serde_alloc_init();
  return fortran_serde_error_keep(r1, r2);
}

/**
 * @brief Tests strict/relaxed JSON parsing, push parser, NDJSON, file I/O, and
 * OOM paths.
 *
 * @return Greatest test result code.
 */
TEST test_json_parse_all_paths_and_oom(void) {
  fortran_serde_i32_t hj = 0;
  fortran_serde_i32_t hpush = 0;
  fortran_serde_i32_t hnd = 0;
  fortran_serde_i32_t hnull = 0;
  fortran_serde_i32_t cnt = 0;
  fortran_serde_i32_t k;
  fortran_serde_json_parse_err_t perr;
  fortran_serde_json_parse_opts_t opts;
  char fbuf[256];
  fortran_serde_u32_t olen = 0u;
  JSON_Value *raw_val = NULL;
  const char *tmp_path = ".tmp_pillar1_json.json";
  const char *bad_path = "/nonexistent_fortran_serde_dir_xyz/missing.json";

  ASSERT_EQ(FORTRAN_SERDE_OK, fortran_serde_alloc_init());
  ASSERT_EQ(FORTRAN_SERDE_OK, fortran_serde_handles_reset_all());

  /* Direct internal wrapper edge cases (`fs_wrap_owned_json`,
   * `fs_get_json_val`) */
  ASSERT_EQ(FORTRAN_SERDE_ERROR_NULL_POINTER, fs_wrap_owned_json(NULL, &hj));
  ASSERT_EQ(CDD_C_SUCCESS, cdd_json_value_init_null(&raw_val));
  ASSERT_EQ(FORTRAN_SERDE_ERROR_NULL_POINTER,
            fs_wrap_owned_json(raw_val, NULL));

  ASSERT_EQ(FORTRAN_SERDE_OK, fill_all_handle_slots());
  ASSERT_EQ(FORTRAN_SERDE_ERROR_HANDLE_TABLE_FULL,
            fortran_serde_json_new_null(&hj));
  ASSERT_EQ(FORTRAN_SERDE_ERROR_HANDLE_TABLE_FULL,
            fortran_serde_json_push_create(&hpush));
  ASSERT_EQ(FORTRAN_SERDE_OK, fortran_serde_handles_reset_all());

  /* `fortran_serde_json_parse_str` */
  ASSERT_EQ(FORTRAN_SERDE_ERROR_NULL_POINTER,
            fortran_serde_json_parse_str("{}", 2u, NULL));
  ASSERT_EQ(FORTRAN_SERDE_ERROR_NULL_POINTER,
            fortran_serde_json_parse_str(NULL, 2u, &hj));
  ASSERT_EQ(FORTRAN_SERDE_ERROR_PARSE,
            fortran_serde_json_parse_str("{bad", 4u, &hj));
  for (k = 1; k <= 6; k++) {
    fortran_serde_error_t rc;
    ASSERT_EQ(FORTRAN_SERDE_OK, fortran_serde_fault_inject_after(k));
    rc = fortran_serde_json_parse_str("{\"a\":1}", 7u, &hj);
    ASSERT_EQ(FORTRAN_SERDE_OK, reset_fault_state());
    if (rc == FORTRAN_SERDE_OK) {
      ASSERT_EQ(FORTRAN_SERDE_OK, fortran_serde_json_free(hj));
      break;
    }
    ASSERT_EQ(FORTRAN_SERDE_ERROR_MEMORY, rc);
  }

  /* `fortran_serde_json_parse_buf` */
  ASSERT_EQ(FORTRAN_SERDE_ERROR_NULL_POINTER,
            fortran_serde_json_parse_buf("{}", 2u, NULL));
  ASSERT_EQ(FORTRAN_SERDE_ERROR_NULL_POINTER,
            fortran_serde_json_parse_buf(NULL, 2u, &hj));
  ASSERT_EQ(FORTRAN_SERDE_ERROR_PARSE,
            fortran_serde_json_parse_buf("{bad", 4u, &hj));
  ASSERT_EQ(FORTRAN_SERDE_OK, fortran_serde_json_parse_buf("[1,2]", 5u, &hj));
  ASSERT_EQ(FORTRAN_SERDE_OK, fortran_serde_json_free(hj));

  /* `fortran_serde_json_parse_ex` */
  ASSERT_EQ(FORTRAN_SERDE_ERROR_NULL_POINTER,
            fortran_serde_json_parse_ex("{}", 2u, NULL, &perr));
  ASSERT_EQ(FORTRAN_SERDE_ERROR_NULL_POINTER,
            fortran_serde_json_parse_ex(NULL, 2u, &hj, &perr));
  memset(&perr, 0, sizeof(perr));
  ASSERT_EQ(FORTRAN_SERDE_ERROR_PARSE,
            fortran_serde_json_parse_ex("{\n  \"a\": ]\n}", 12u, &hj, &perr));
  ASSERT(perr.line >= 2);
  ASSERT_EQ(FORTRAN_SERDE_ERROR_PARSE,
            fortran_serde_json_parse_ex("{bad", 4u, &hj, NULL));
  ASSERT_EQ(FORTRAN_SERDE_OK,
            fortran_serde_json_parse_ex("{\"ok\":true}", 11u, &hj, &perr));
  ASSERT_EQ(FORTRAN_SERDE_OK, fortran_serde_json_free(hj));
  ASSERT_EQ(FORTRAN_SERDE_OK,
            fortran_serde_json_parse_ex("{\"ok\":true}", 11u, &hj, NULL));
  ASSERT_EQ(FORTRAN_SERDE_OK, fortran_serde_json_free(hj));

  /* `fortran_serde_json_parse_with_comments` */
  ASSERT_EQ(FORTRAN_SERDE_ERROR_NULL_POINTER,
            fortran_serde_json_parse_with_comments("{}", 2u, NULL));
  ASSERT_EQ(FORTRAN_SERDE_ERROR_NULL_POINTER,
            fortran_serde_json_parse_with_comments(NULL, 2u, &hj));
  ASSERT_EQ(FORTRAN_SERDE_ERROR_PARSE,
            fortran_serde_json_parse_with_comments("// c\n{bad", 9u, &hj));
  ASSERT_EQ(FORTRAN_SERDE_OK, fortran_serde_json_parse_with_comments(
                                  "// hdr\n{\"x\":9}", 14u, &hj));
  ASSERT_EQ(FORTRAN_SERDE_OK, fortran_serde_json_free(hj));

  /* `fortran_serde_json_parse_with_opts` */
  ASSERT_EQ(FORTRAN_SERDE_ERROR_NULL_POINTER,
            fortran_serde_json_parse_with_opts("{}", 2u, NULL, NULL));
  ASSERT_EQ(FORTRAN_SERDE_OK,
            fortran_serde_json_parse_with_opts("{\"k\":7}", 7u, NULL, &hj));
  ASSERT_EQ(FORTRAN_SERDE_OK, fortran_serde_json_free(hj));

  opts.allow_comments = 1;
  opts.allow_trailing_commas = 1;
  opts.reject_duplicate_keys = 1;
  opts.max_depth = -1;
  ASSERT_EQ(FORTRAN_SERDE_ERROR_INVALID_ARGUMENT,
            fortran_serde_json_parse_with_opts("{}", 2u, &opts, &hj));
  opts.max_depth = 32;
  ASSERT_EQ(FORTRAN_SERDE_ERROR_NULL_POINTER,
            fortran_serde_json_parse_with_opts(NULL, 2u, &opts, &hj));
  ASSERT_EQ(
      FORTRAN_SERDE_ERROR_PARSE,
      fortran_serde_json_parse_with_opts("{\"a\":1,\"a\":2}", 13u, &opts, &hj));
  ASSERT_EQ(FORTRAN_SERDE_OK,
            fortran_serde_json_parse_with_opts("{ /* comment */ \"k\": 7, }",
                                               25u, &opts, &hj));

  /* File serialize + parse */
  ASSERT_EQ(FORTRAN_SERDE_OK,
            fortran_serde_json_serialize_file(
                hj, tmp_path, (fortran_serde_u32_t)strlen(tmp_path), 1));
  ASSERT_EQ(FORTRAN_SERDE_OK, fortran_serde_json_free(hj));

  ASSERT_EQ(FORTRAN_SERDE_ERROR_NULL_POINTER,
            fortran_serde_json_parse_file(
                tmp_path, (fortran_serde_u32_t)strlen(tmp_path), NULL));
  ASSERT_EQ(FORTRAN_SERDE_ERROR_NULL_POINTER,
            fortran_serde_json_parse_file(NULL, 4u, &hj));
  ASSERT_NEQ(FORTRAN_SERDE_OK,
             fortran_serde_json_parse_file(
                 bad_path, (fortran_serde_u32_t)strlen(bad_path), &hj));
  ASSERT_EQ(FORTRAN_SERDE_OK,
            fortran_serde_json_parse_file(
                tmp_path, (fortran_serde_u32_t)strlen(tmp_path), &hj));
  ASSERT_EQ(0, remove(tmp_path));
  ASSERT_EQ(FORTRAN_SERDE_OK, fortran_serde_json_free(hj));

  /* Push parser error, OOM, empty-chunk, and streaming paths */
  ASSERT_EQ(FORTRAN_SERDE_ERROR_NULL_POINTER,
            fortran_serde_json_push_create(NULL));
  ASSERT_EQ(FORTRAN_SERDE_OK, fortran_serde_fault_inject_after(1));
  ASSERT_EQ(FORTRAN_SERDE_ERROR_MEMORY, fortran_serde_json_push_create(&hpush));
  ASSERT_EQ(FORTRAN_SERDE_OK, reset_fault_state());

  ASSERT_EQ(FORTRAN_SERDE_ERROR_NULL_POINTER,
            fortran_serde_json_push_feed(0, NULL, 3u));
  ASSERT_EQ(FORTRAN_SERDE_ERROR_INVALID_HANDLE,
            fortran_serde_json_push_feed(0, "{}", 2u));
  ASSERT_EQ(FORTRAN_SERDE_ERROR_NULL_POINTER,
            fortran_serde_json_push_finish(0, NULL));
  ASSERT_EQ(FORTRAN_SERDE_ERROR_INVALID_HANDLE,
            fortran_serde_json_push_finish(0, &hj));
  ASSERT_EQ(FORTRAN_SERDE_ERROR_INVALID_HANDLE,
            fortran_serde_json_push_destroy(0));

  ASSERT_EQ(FORTRAN_SERDE_OK, fortran_serde_json_push_create(&hpush));
  ASSERT_EQ(FORTRAN_SERDE_OK, fortran_serde_json_push_feed(hpush, NULL, 0u));
  ASSERT_EQ(FORTRAN_SERDE_OK, fortran_serde_json_push_feed(hpush, "", 0u));
  ASSERT_EQ(FORTRAN_SERDE_ERROR_PARSE,
            fortran_serde_json_push_finish(hpush, &hj));
  ASSERT_EQ(FORTRAN_SERDE_OK,
            fortran_serde_json_push_feed(hpush, "{\"msg\":\"hel", 11u));
  ASSERT_EQ(FORTRAN_SERDE_OK,
            fortran_serde_json_push_feed(hpush, "lo world\"}", 10u));
  ASSERT_EQ(FORTRAN_SERDE_OK, fortran_serde_json_push_finish(hpush, &hj));
  ASSERT_EQ(FORTRAN_SERDE_OK, fortran_serde_json_push_destroy(hpush));
  ASSERT_EQ(FORTRAN_SERDE_OK, fortran_serde_json_free(hj));

  /* NDJSON line, multi-line, and array serialization */
  ASSERT_EQ(FORTRAN_SERDE_ERROR_NULL_POINTER,
            fortran_serde_ndjson_parse_line("{}", 2u, NULL));
  ASSERT_EQ(FORTRAN_SERDE_ERROR_NULL_POINTER,
            fortran_serde_ndjson_parse_line(NULL, 2u, &hj));
  ASSERT_NEQ(FORTRAN_SERDE_OK,
             fortran_serde_ndjson_parse_line("{bad", 4u, &hj));
  ASSERT_EQ(FORTRAN_SERDE_OK,
            fortran_serde_ndjson_parse_line("{\"id\":1}\n", 9u, &hj));
  ASSERT_EQ(FORTRAN_SERDE_OK, fortran_serde_json_free(hj));

  ASSERT_EQ(FORTRAN_SERDE_ERROR_NULL_POINTER,
            fortran_serde_ndjson_parse_str("{}", 2u, NULL));
  ASSERT_EQ(FORTRAN_SERDE_ERROR_NULL_POINTER,
            fortran_serde_ndjson_parse_str(NULL, 2u, &hnd));
  ASSERT_EQ(FORTRAN_SERDE_ERROR_PARSE,
            fortran_serde_ndjson_parse_str("{bad}\n", 6u, &hnd));
  ASSERT_EQ(FORTRAN_SERDE_OK, fortran_serde_ndjson_parse_str(
                                  "{\"id\":1}\n\n{\"id\":2}\n", 19u, &hnd));
  ASSERT_EQ(FORTRAN_SERDE_OK, fortran_serde_json_arr_count(hnd, &cnt));
  ASSERT_EQ(2, cnt);

  ASSERT_EQ(FORTRAN_SERDE_ERROR_INVALID_HANDLE,
            fortran_serde_ndjson_serialize_arr(0, fbuf, sizeof(fbuf), &olen));
  ASSERT_EQ(FORTRAN_SERDE_OK, fortran_serde_json_new_null(&hnull));
  ASSERT_EQ(
      FORTRAN_SERDE_ERROR_TYPE_MISMATCH,
      fortran_serde_ndjson_serialize_arr(hnull, fbuf, sizeof(fbuf), &olen));
  ASSERT_EQ(FORTRAN_SERDE_OK, fortran_serde_json_free(hnull));

  ASSERT_EQ(FORTRAN_SERDE_OK, fortran_serde_fault_inject_after(1));
  ASSERT_EQ(FORTRAN_SERDE_ERROR_MEMORY,
            fortran_serde_ndjson_serialize_arr(hnd, fbuf, sizeof(fbuf), &olen));
  ASSERT_EQ(FORTRAN_SERDE_OK, reset_fault_state());

  ASSERT_EQ(FORTRAN_SERDE_OK,
            fortran_serde_ndjson_serialize_arr(hnd, fbuf, sizeof(fbuf), &olen));
  ASSERT(olen >= 16u);
  ASSERT_EQ(FORTRAN_SERDE_ERROR_TRUNCATION,
            fortran_serde_ndjson_serialize_arr(hnd, fbuf, 4u, &olen));
  ASSERT_EQ(FORTRAN_SERDE_OK, fortran_serde_json_free(hnd));
  PASS();
}

/**
 * @brief Tests scalar, exact 64/128-bit integer, float, complex, string, copy,
 * equality, and location DOM APIs with bounds and OOM sweeps.
 *
 * @return Greatest test result code.
 */
TEST test_json_dom_scalars_bounds_and_oom(void) {
  fortran_serde_i32_t hv = 0;
  fortran_serde_i32_t hb = 0;
  fortran_serde_i32_t hnull = 0;
  fortran_serde_i32_t hclone = 0;
  fortran_serde_i32_t k;
  fortran_serde_i32_t bval = 0;
  fortran_serde_i8_t v8 = 0;
  fortran_serde_i16_t v16 = 0;
  fortran_serde_i32_t v32 = 0;
  fortran_serde_i64_t v64 = 0;
  fortran_serde_u64_t vu64 = 0u;
  float vf32 = 0.0f;
  double vf64 = 0.0;
  fortran_serde_i128_t i128_in, i128_out;
  fortran_serde_u128_t u128_in, u128_out;
  fortran_serde_complex64_t c64_in, c64_out;
  fortran_serde_complex128_t c128_in, c128_out;
  fortran_serde_json_type_t jtype = FORTRAN_SERDE_JSON_NULL;
  fortran_serde_json_parse_err_t loc;
  const char *sptr = NULL;
  fortran_serde_u32_t slen = 0u;
  char fbuf[128];
  fortran_serde_i32_t eq = 0;

  ASSERT_EQ(FORTRAN_SERDE_OK, fortran_serde_alloc_init());
  ASSERT_EQ(FORTRAN_SERDE_OK, fortran_serde_handles_reset_all());

  /* `free` + `get_type` */
  ASSERT_EQ(FORTRAN_SERDE_ERROR_INVALID_HANDLE, fortran_serde_json_free(0));
  ASSERT_EQ(FORTRAN_SERDE_ERROR_NULL_POINTER,
            fortran_serde_json_get_type(0, NULL));
  ASSERT_EQ(FORTRAN_SERDE_ERROR_INVALID_HANDLE,
            fortran_serde_json_get_type(0, &jtype));
  ASSERT_EQ(FORTRAN_SERDE_JSON_ERROR, jtype);

  /* `new_null` & `new_bool` & `get_bool` */
  ASSERT_EQ(FORTRAN_SERDE_ERROR_NULL_POINTER,
            fortran_serde_json_new_null(NULL));
  ASSERT_EQ(FORTRAN_SERDE_OK, fortran_serde_fault_inject_after(1));
  ASSERT_EQ(FORTRAN_SERDE_ERROR_MEMORY, fortran_serde_json_new_null(&hnull));
  ASSERT_EQ(FORTRAN_SERDE_OK, reset_fault_state());
  ASSERT_EQ(FORTRAN_SERDE_OK, fortran_serde_json_new_null(&hnull));

  ASSERT_EQ(FORTRAN_SERDE_ERROR_NULL_POINTER,
            fortran_serde_json_new_bool(1, NULL));
  ASSERT_EQ(FORTRAN_SERDE_OK, fortran_serde_fault_inject_after(1));
  ASSERT_EQ(FORTRAN_SERDE_ERROR_MEMORY, fortran_serde_json_new_bool(1, &hb));
  ASSERT_EQ(FORTRAN_SERDE_OK, reset_fault_state());

  ASSERT_EQ(FORTRAN_SERDE_ERROR_NULL_POINTER,
            fortran_serde_json_get_bool(hnull, NULL));
  ASSERT_EQ(FORTRAN_SERDE_ERROR_INVALID_HANDLE,
            fortran_serde_json_get_bool(0, &bval));
  ASSERT_EQ(FORTRAN_SERDE_ERROR_TYPE_MISMATCH,
            fortran_serde_json_get_bool(hnull, &bval));

  ASSERT_EQ(FORTRAN_SERDE_OK, fortran_serde_json_new_bool(1, &hb));
  ASSERT_EQ(FORTRAN_SERDE_OK, fortran_serde_json_get_bool(hb, &bval));
  ASSERT_EQ(1, bval);
  ASSERT_EQ(FORTRAN_SERDE_OK, fortran_serde_json_free(hb));

  ASSERT_EQ(FORTRAN_SERDE_OK, fortran_serde_json_new_bool(0, &hb));
  ASSERT_EQ(FORTRAN_SERDE_OK, fortran_serde_json_get_bool(hb, &bval));
  ASSERT_EQ(0, bval);
  ASSERT_EQ(FORTRAN_SERDE_OK, fortran_serde_json_free(hb));

  /* `new_i32`, `new_i64`, `get_i8`, `get_i16`, `get_i32`, `get_i64` */
  ASSERT_EQ(FORTRAN_SERDE_ERROR_NULL_POINTER,
            fortran_serde_json_new_i32(5, NULL));
  ASSERT_EQ(FORTRAN_SERDE_ERROR_NULL_POINTER,
            fortran_serde_json_new_i64(5, NULL));
  ASSERT_EQ(FORTRAN_SERDE_OK, fortran_serde_fault_inject_after(1));
  ASSERT_EQ(FORTRAN_SERDE_ERROR_MEMORY, fortran_serde_json_new_i64(5, &hv));
  ASSERT_EQ(FORTRAN_SERDE_OK, reset_fault_state());

  ASSERT_EQ(FORTRAN_SERDE_OK, fortran_serde_json_new_i32(42, &hv));
  ASSERT_EQ(FORTRAN_SERDE_OK, fortran_serde_json_get_i8(hv, &v8));
  ASSERT_EQ(42, (int)v8);
  ASSERT_EQ(FORTRAN_SERDE_OK, fortran_serde_json_get_i16(hv, &v16));
  ASSERT_EQ(42, (int)v16);
  ASSERT_EQ(FORTRAN_SERDE_OK, fortran_serde_json_get_i32(hv, &v32));
  ASSERT_EQ(42, v32);
  ASSERT_EQ(FORTRAN_SERDE_OK, fortran_serde_json_free(hv));

  ASSERT_EQ(FORTRAN_SERDE_ERROR_NULL_POINTER,
            fortran_serde_json_get_i64(hnull, NULL));
  ASSERT_EQ(FORTRAN_SERDE_ERROR_INVALID_HANDLE,
            fortran_serde_json_get_i64(0, &v64));
  ASSERT_EQ(FORTRAN_SERDE_ERROR_TYPE_MISMATCH,
            fortran_serde_json_get_i64(hnull, &v64));

  ASSERT_EQ(FORTRAN_SERDE_ERROR_NULL_POINTER,
            fortran_serde_json_get_i8(hnull, NULL));
  ASSERT_EQ(FORTRAN_SERDE_ERROR_INVALID_HANDLE,
            fortran_serde_json_get_i8(0, &v8));
  ASSERT_EQ(FORTRAN_SERDE_ERROR_NULL_POINTER,
            fortran_serde_json_get_i16(hnull, NULL));
  ASSERT_EQ(FORTRAN_SERDE_ERROR_INVALID_HANDLE,
            fortran_serde_json_get_i16(0, &v16));
  ASSERT_EQ(FORTRAN_SERDE_ERROR_NULL_POINTER,
            fortran_serde_json_get_i32(hnull, NULL));
  ASSERT_EQ(FORTRAN_SERDE_ERROR_INVALID_HANDLE,
            fortran_serde_json_get_i32(0, &v32));

  /* Negative & positive narrowing overflow checks for i8 / i16 / i32 */
  {
    fortran_serde_i64_t too_low =
        -(((fortran_serde_i64_t)1) << 31) - (fortran_serde_i64_t)5;
    fortran_serde_i64_t too_high =
        (((fortran_serde_i64_t)1) << 31) + (fortran_serde_i64_t)5;
    ASSERT_EQ(FORTRAN_SERDE_OK, fortran_serde_json_new_i64(too_low, &hv));
    ASSERT_EQ(FORTRAN_SERDE_ERROR_OVERFLOW, fortran_serde_json_get_i8(hv, &v8));
    ASSERT_EQ(FORTRAN_SERDE_ERROR_OVERFLOW,
              fortran_serde_json_get_i16(hv, &v16));
    ASSERT_EQ(FORTRAN_SERDE_ERROR_OVERFLOW,
              fortran_serde_json_get_i32(hv, &v32));
    ASSERT_EQ(FORTRAN_SERDE_OK, fortran_serde_json_free(hv));

    ASSERT_EQ(FORTRAN_SERDE_OK, fortran_serde_json_new_i64(too_high, &hv));
    ASSERT_EQ(FORTRAN_SERDE_ERROR_OVERFLOW, fortran_serde_json_get_i8(hv, &v8));
    ASSERT_EQ(FORTRAN_SERDE_ERROR_OVERFLOW,
              fortran_serde_json_get_i16(hv, &v16));
    ASSERT_EQ(FORTRAN_SERDE_ERROR_OVERFLOW,
              fortran_serde_json_get_i32(hv, &v32));
    ASSERT_EQ(FORTRAN_SERDE_OK, fortran_serde_json_free(hv));
  }

  /* `new_u64` & `get_u64` */
  ASSERT_EQ(FORTRAN_SERDE_ERROR_NULL_POINTER,
            fortran_serde_json_new_u64(5u, NULL));
  ASSERT_EQ(FORTRAN_SERDE_OK, fortran_serde_fault_inject_after(1));
  ASSERT_EQ(FORTRAN_SERDE_ERROR_MEMORY, fortran_serde_json_new_u64(5u, &hv));
  ASSERT_EQ(FORTRAN_SERDE_OK, reset_fault_state());

  ASSERT_EQ(FORTRAN_SERDE_ERROR_NULL_POINTER,
            fortran_serde_json_get_u64(hnull, NULL));
  ASSERT_EQ(FORTRAN_SERDE_ERROR_INVALID_HANDLE,
            fortran_serde_json_get_u64(0, &vu64));
  ASSERT_EQ(FORTRAN_SERDE_ERROR_TYPE_MISMATCH,
            fortran_serde_json_get_u64(hnull, &vu64));

  {
    fortran_serde_u64_t big_u64 = (((fortran_serde_u64_t)0xFFFFFFFFUL) << 32) |
                                  (fortran_serde_u64_t)0xFFFFFFFAUL;
    ASSERT_EQ(FORTRAN_SERDE_OK, fortran_serde_json_new_u64(big_u64, &hv));
    ASSERT_EQ(FORTRAN_SERDE_OK, fortran_serde_json_get_u64(hv, &vu64));
    ASSERT_EQ(big_u64, vu64);
    ASSERT_EQ(FORTRAN_SERDE_ERROR_OVERFLOW,
              fortran_serde_json_get_i64(hv, &v64));
    ASSERT_EQ(FORTRAN_SERDE_OK, fortran_serde_json_free(hv));
  }

  ASSERT_EQ(FORTRAN_SERDE_OK, fortran_serde_json_new_i64(-1, &hv));
  ASSERT_EQ(FORTRAN_SERDE_ERROR_OVERFLOW,
            fortran_serde_json_get_u64(hv, &vu64));
  ASSERT_EQ(FORTRAN_SERDE_ERROR_OVERFLOW,
            fortran_serde_json_get_u128(hv, &u128_out));
  ASSERT_EQ(FORTRAN_SERDE_OK, fortran_serde_json_free(hv));

  /* `new_i128`, `new_u128`, `get_i128`, `get_u128` */
  i128_in.high = -1;
  i128_in.low = ((fortran_serde_u64_t)0u) - (fortran_serde_u64_t)42u;
  ASSERT_EQ(FORTRAN_SERDE_ERROR_NULL_POINTER,
            fortran_serde_json_new_i128(NULL, &hv));
  ASSERT_EQ(FORTRAN_SERDE_ERROR_NULL_POINTER,
            fortran_serde_json_new_i128(&i128_in, NULL));
  ASSERT_EQ(FORTRAN_SERDE_OK, fortran_serde_fault_inject_after(1));
  ASSERT_EQ(FORTRAN_SERDE_ERROR_MEMORY,
            fortran_serde_json_new_i128(&i128_in, &hv));
  ASSERT_EQ(FORTRAN_SERDE_OK, reset_fault_state());

  ASSERT_EQ(FORTRAN_SERDE_ERROR_NULL_POINTER,
            fortran_serde_json_get_i128(hnull, NULL));
  ASSERT_EQ(FORTRAN_SERDE_ERROR_INVALID_HANDLE,
            fortran_serde_json_get_i128(0, &i128_out));
  ASSERT_EQ(FORTRAN_SERDE_ERROR_TYPE_MISMATCH,
            fortran_serde_json_get_i128(hnull, &i128_out));

  ASSERT_EQ(FORTRAN_SERDE_OK, fortran_serde_json_new_i128(&i128_in, &hv));
  ASSERT_EQ(FORTRAN_SERDE_OK, fortran_serde_json_get_i128(hv, &i128_out));
  ASSERT_EQ(i128_in.high, i128_out.high);
  ASSERT_EQ(i128_in.low, i128_out.low);
  ASSERT_EQ(FORTRAN_SERDE_OK, fortran_serde_json_free(hv));

  u128_in.high = (((fortran_serde_u64_t)0xFFFFFFFFUL) << 32) |
                 (fortran_serde_u64_t)0xFFFFFFFFUL;
  u128_in.low = 5u;
  ASSERT_EQ(FORTRAN_SERDE_ERROR_NULL_POINTER,
            fortran_serde_json_new_u128(NULL, &hv));
  ASSERT_EQ(FORTRAN_SERDE_ERROR_NULL_POINTER,
            fortran_serde_json_new_u128(&u128_in, NULL));
  ASSERT_EQ(FORTRAN_SERDE_OK, fortran_serde_fault_inject_after(1));
  ASSERT_EQ(FORTRAN_SERDE_ERROR_MEMORY,
            fortran_serde_json_new_u128(&u128_in, &hv));
  ASSERT_EQ(FORTRAN_SERDE_OK, reset_fault_state());

  ASSERT_EQ(FORTRAN_SERDE_ERROR_NULL_POINTER,
            fortran_serde_json_get_u128(hnull, NULL));
  ASSERT_EQ(FORTRAN_SERDE_ERROR_INVALID_HANDLE,
            fortran_serde_json_get_u128(0, &u128_out));
  ASSERT_EQ(FORTRAN_SERDE_ERROR_TYPE_MISMATCH,
            fortran_serde_json_get_u128(hnull, &u128_out));

  ASSERT_EQ(FORTRAN_SERDE_OK, fortran_serde_json_new_u128(&u128_in, &hv));
  ASSERT_EQ(FORTRAN_SERDE_OK, fortran_serde_json_get_u128(hv, &u128_out));
  ASSERT_EQ(u128_in.high, u128_out.high);
  ASSERT_EQ(u128_in.low, u128_out.low);
  ASSERT_EQ(FORTRAN_SERDE_ERROR_OVERFLOW,
            fortran_serde_json_get_i128(hv, &i128_out));
  ASSERT_EQ(FORTRAN_SERDE_OK,
            fortran_serde_json_get_raw_num(hv, fbuf, sizeof(fbuf), &slen));
  ASSERT(slen > 10u);
  ASSERT_EQ(FORTRAN_SERDE_OK, fortran_serde_json_free(hv));

  /* `new_f32`, `new_f64`, `get_f32`, `get_f64`, `get_raw_num` */
  ASSERT_EQ(FORTRAN_SERDE_ERROR_NULL_POINTER,
            fortran_serde_json_new_f64(1.5, NULL));
  ASSERT_EQ(FORTRAN_SERDE_OK, fortran_serde_fault_inject_after(1));
  ASSERT_EQ(FORTRAN_SERDE_ERROR_MEMORY, fortran_serde_json_new_f64(1.5, &hv));
  ASSERT_EQ(FORTRAN_SERDE_OK, reset_fault_state());

  ASSERT_EQ(FORTRAN_SERDE_OK, fortran_serde_json_new_f32(2.25f, &hv));
  ASSERT_EQ(FORTRAN_SERDE_OK, fortran_serde_json_get_f32(hv, &vf32));
  ASSERT_EQ(2.25f, vf32);
  ASSERT_EQ(FORTRAN_SERDE_OK, fortran_serde_json_get_f64(hv, &vf64));
  ASSERT_EQ(2.25, vf64);
  /* `new_f64` leaves `raw_num_str == NULL`, covering fallback `"0"` */
  ASSERT_EQ(FORTRAN_SERDE_OK,
            fortran_serde_json_get_raw_num(hv, fbuf, sizeof(fbuf), &slen));
  ASSERT_EQ(1u, (unsigned)slen);
  ASSERT_EQ('0', fbuf[0]);
  ASSERT_EQ(FORTRAN_SERDE_OK, fortran_serde_json_free(hv));

  ASSERT_EQ(FORTRAN_SERDE_ERROR_NULL_POINTER,
            fortran_serde_json_get_f64(hnull, NULL));
  ASSERT_EQ(FORTRAN_SERDE_ERROR_INVALID_HANDLE,
            fortran_serde_json_get_f64(0, &vf64));
  ASSERT_EQ(FORTRAN_SERDE_ERROR_TYPE_MISMATCH,
            fortran_serde_json_get_f64(hnull, &vf64));

  ASSERT_EQ(FORTRAN_SERDE_ERROR_NULL_POINTER,
            fortran_serde_json_get_f32(hnull, NULL));
  ASSERT_EQ(FORTRAN_SERDE_ERROR_INVALID_HANDLE,
            fortran_serde_json_get_f32(0, &vf32));

  ASSERT_EQ(FORTRAN_SERDE_OK, fortran_serde_json_new_f64(-1.0e300, &hv));
  ASSERT_EQ(FORTRAN_SERDE_ERROR_OVERFLOW,
            fortran_serde_json_get_f32(hv, &vf32));
  ASSERT_EQ(FORTRAN_SERDE_OK, fortran_serde_json_free(hv));

  ASSERT_EQ(FORTRAN_SERDE_OK, fortran_serde_json_new_f64(1.0e300, &hv));
  ASSERT_EQ(FORTRAN_SERDE_ERROR_OVERFLOW,
            fortran_serde_json_get_f32(hv, &vf32));
  ASSERT_EQ(FORTRAN_SERDE_OK, fortran_serde_json_free(hv));

  ASSERT_EQ(FORTRAN_SERDE_ERROR_INVALID_HANDLE,
            fortran_serde_json_get_raw_num(0, fbuf, sizeof(fbuf), &slen));
  ASSERT_EQ(FORTRAN_SERDE_ERROR_TYPE_MISMATCH,
            fortran_serde_json_get_raw_num(hnull, fbuf, sizeof(fbuf), &slen));

  /* `complex64` & `complex128` constructors, OOM sweeps, and getters */
  c64_in.re = 1.5f;
  c64_in.im = -2.5f;
  ASSERT_EQ(FORTRAN_SERDE_ERROR_NULL_POINTER,
            fortran_serde_json_new_complex64(NULL, 0, &hv));
  ASSERT_EQ(FORTRAN_SERDE_ERROR_NULL_POINTER,
            fortran_serde_json_new_complex64(&c64_in, 0, NULL));
  ASSERT_EQ(FORTRAN_SERDE_ERROR_NULL_POINTER,
            fortran_serde_json_get_complex64(hnull, NULL));
  ASSERT_EQ(FORTRAN_SERDE_ERROR_INVALID_HANDLE,
            fortran_serde_json_get_complex64(0, &c64_out));
  ASSERT_EQ(FORTRAN_SERDE_OK,
            fortran_serde_json_new_complex64(&c64_in, 0, &hv));
  ASSERT_EQ(FORTRAN_SERDE_OK, fortran_serde_json_get_complex64(hv, &c64_out));
  ASSERT_EQ(1.5f, c64_out.re);
  ASSERT_EQ(-2.5f, c64_out.im);
  ASSERT_EQ(FORTRAN_SERDE_OK, fortran_serde_json_free(hv));

  c128_in.re = 3.25;
  c128_in.im = 4.75;
  ASSERT_EQ(FORTRAN_SERDE_ERROR_NULL_POINTER,
            fortran_serde_json_new_complex128(NULL, 0, &hv));
  ASSERT_EQ(FORTRAN_SERDE_ERROR_NULL_POINTER,
            fortran_serde_json_new_complex128(&c128_in, 0, NULL));
  for (k = 1; k <= 12; k++) {
    fortran_serde_error_t rc;
    ASSERT_EQ(FORTRAN_SERDE_OK, fortran_serde_fault_inject_after(k));
    rc = fortran_serde_json_new_complex128(&c128_in, 1, &hv);
    ASSERT_EQ(FORTRAN_SERDE_OK, reset_fault_state());
    if (rc == FORTRAN_SERDE_OK) {
      ASSERT_EQ(FORTRAN_SERDE_OK, fortran_serde_json_free(hv));
      break;
    }
    ASSERT_EQ(FORTRAN_SERDE_ERROR_MEMORY, rc);
  }
  for (k = 1; k <= 14; k++) {
    fortran_serde_error_t rc;
    ASSERT_EQ(FORTRAN_SERDE_OK, fortran_serde_fault_inject_after(k));
    rc = fortran_serde_json_new_complex128(&c128_in, 0, &hv);
    ASSERT_EQ(FORTRAN_SERDE_OK, reset_fault_state());
    if (rc == FORTRAN_SERDE_OK) {
      ASSERT_EQ(FORTRAN_SERDE_OK, fortran_serde_json_free(hv));
      break;
    }
    ASSERT_EQ(FORTRAN_SERDE_ERROR_MEMORY, rc);
  }

  ASSERT_EQ(FORTRAN_SERDE_ERROR_NULL_POINTER,
            fortran_serde_json_get_complex128(hnull, NULL));
  ASSERT_EQ(FORTRAN_SERDE_ERROR_INVALID_HANDLE,
            fortran_serde_json_get_complex128(0, &c128_out));
  ASSERT_EQ(FORTRAN_SERDE_ERROR_TYPE_MISMATCH,
            fortran_serde_json_get_complex128(hnull, &c128_out));

  ASSERT_EQ(FORTRAN_SERDE_OK, fortran_serde_json_parse_str("{}", 2u, &hv));
  ASSERT_EQ(FORTRAN_SERDE_ERROR_TYPE_MISMATCH,
            fortran_serde_json_get_complex128(hv, &c128_out));
  ASSERT_EQ(FORTRAN_SERDE_OK, fortran_serde_json_free(hv));

  ASSERT_EQ(FORTRAN_SERDE_OK,
            fortran_serde_json_parse_str("{\"re\":1.0}", 10u, &hv));
  ASSERT_EQ(FORTRAN_SERDE_ERROR_TYPE_MISMATCH,
            fortran_serde_json_get_complex128(hv, &c128_out));
  ASSERT_EQ(FORTRAN_SERDE_OK, fortran_serde_json_free(hv));

  ASSERT_EQ(FORTRAN_SERDE_OK, fortran_serde_json_parse_str("[1.0]", 5u, &hv));
  ASSERT_EQ(FORTRAN_SERDE_ERROR_TYPE_MISMATCH,
            fortran_serde_json_get_complex128(hv, &c128_out));
  ASSERT_EQ(FORTRAN_SERDE_OK, fortran_serde_json_free(hv));

  ASSERT_EQ(FORTRAN_SERDE_OK,
            fortran_serde_json_parse_str("[\"x\",1.0]", 9u, &hv));
  ASSERT_EQ(FORTRAN_SERDE_ERROR_TYPE_MISMATCH,
            fortran_serde_json_get_complex128(hv, &c128_out));
  ASSERT_EQ(FORTRAN_SERDE_OK, fortran_serde_json_free(hv));

  ASSERT_EQ(FORTRAN_SERDE_OK,
            fortran_serde_json_parse_str("[1.0,\"x\"]", 9u, &hv));
  ASSERT_EQ(FORTRAN_SERDE_ERROR_TYPE_MISMATCH,
            fortran_serde_json_get_complex128(hv, &c128_out));
  ASSERT_EQ(FORTRAN_SERDE_OK, fortran_serde_json_free(hv));

  ASSERT_EQ(FORTRAN_SERDE_OK,
            fortran_serde_json_new_complex128(&c128_in, 1, &hv));
  ASSERT_EQ(FORTRAN_SERDE_OK, fortran_serde_json_get_complex128(hv, &c128_out));
  ASSERT_EQ(3.25, c128_out.re);
  ASSERT_EQ(4.75, c128_out.im);
  ASSERT_EQ(FORTRAN_SERDE_OK, fortran_serde_json_free(hv));

  /* `new_str`, `get_str`, `get_str_ptr` */
  ASSERT_EQ(FORTRAN_SERDE_ERROR_NULL_POINTER,
            fortran_serde_json_new_str("a", 1u, 0, NULL));
  ASSERT_EQ(FORTRAN_SERDE_ERROR_NULL_POINTER,
            fortran_serde_json_new_str(NULL, 2u, 0, &hv));
  ASSERT_EQ(FORTRAN_SERDE_OK, fortran_serde_fault_inject_after(1));
  ASSERT_EQ(FORTRAN_SERDE_ERROR_MEMORY,
            fortran_serde_json_new_str("a", 1u, 0, &hv));
  ASSERT_EQ(FORTRAN_SERDE_OK, reset_fault_state());

  ASSERT_EQ(FORTRAN_SERDE_OK, fortran_serde_json_new_str(NULL, 0u, 0, &hv));
  ASSERT_EQ(FORTRAN_SERDE_OK, fortran_serde_json_free(hv));
  ASSERT_EQ(FORTRAN_SERDE_OK, fortran_serde_json_new_str("   ", 3u, 0, &hv));
  ASSERT_EQ(FORTRAN_SERDE_OK,
            fortran_serde_json_get_str(hv, fbuf, sizeof(fbuf), &slen));
  ASSERT_EQ(0u, (unsigned)slen);
  ASSERT_EQ(FORTRAN_SERDE_OK, fortran_serde_json_free(hv));

  ASSERT_EQ(FORTRAN_SERDE_OK, fortran_serde_json_new_str("x\0y", 3u, 1, &hv));
  ASSERT_EQ(FORTRAN_SERDE_OK, fortran_serde_json_get_type(hv, &jtype));
  ASSERT_EQ(FORTRAN_SERDE_JSON_STRING, jtype);
  ASSERT_EQ(FORTRAN_SERDE_ERROR_NULL_POINTER,
            fortran_serde_json_get_str_ptr(hv, NULL, &slen));
  ASSERT_EQ(FORTRAN_SERDE_ERROR_NULL_POINTER,
            fortran_serde_json_get_str_ptr(hv, &sptr, NULL));
  ASSERT_EQ(FORTRAN_SERDE_ERROR_INVALID_HANDLE,
            fortran_serde_json_get_str_ptr(0, &sptr, &slen));
  ASSERT_EQ(FORTRAN_SERDE_ERROR_TYPE_MISMATCH,
            fortran_serde_json_get_str_ptr(hnull, &sptr, &slen));
  ASSERT_EQ(FORTRAN_SERDE_ERROR_TYPE_MISMATCH,
            fortran_serde_json_get_str(hnull, fbuf, sizeof(fbuf), &slen));
  ASSERT_EQ(FORTRAN_SERDE_OK, fortran_serde_json_get_str_ptr(hv, &sptr, &slen));
  ASSERT_EQ(3u, (unsigned)slen);
  ASSERT_EQ(0, memcmp(sptr, "x\0y", 3u));
  ASSERT_EQ(FORTRAN_SERDE_OK,
            fortran_serde_json_get_str(hv, fbuf, sizeof(fbuf), &slen));
  ASSERT_EQ(3u, (unsigned)slen);

  /* `deep_copy`, `equals`, `location` */
  ASSERT_EQ(FORTRAN_SERDE_ERROR_NULL_POINTER,
            fortran_serde_json_deep_copy(hv, NULL));
  ASSERT_EQ(FORTRAN_SERDE_ERROR_INVALID_HANDLE,
            fortran_serde_json_deep_copy(0, &hclone));
  ASSERT_EQ(FORTRAN_SERDE_OK, fortran_serde_fault_inject_after(1));
  ASSERT_EQ(FORTRAN_SERDE_ERROR_MEMORY,
            fortran_serde_json_deep_copy(hv, &hclone));
  ASSERT_EQ(FORTRAN_SERDE_OK, reset_fault_state());
  ASSERT_EQ(FORTRAN_SERDE_OK, fortran_serde_json_deep_copy(hv, &hclone));

  ASSERT_EQ(FORTRAN_SERDE_ERROR_NULL_POINTER,
            fortran_serde_json_equals(hv, hclone, NULL));
  ASSERT_EQ(FORTRAN_SERDE_ERROR_INVALID_HANDLE,
            fortran_serde_json_equals(0, hclone, &eq));
  ASSERT_EQ(FORTRAN_SERDE_ERROR_INVALID_HANDLE,
            fortran_serde_json_equals(hv, 0, &eq));
  ASSERT_EQ(FORTRAN_SERDE_OK, fortran_serde_json_equals(hv, hclone, &eq));
  ASSERT_EQ(1, eq);

  ASSERT_EQ(FORTRAN_SERDE_ERROR_NULL_POINTER,
            fortran_serde_json_location(hv, NULL));
  ASSERT_EQ(FORTRAN_SERDE_ERROR_INVALID_HANDLE,
            fortran_serde_json_location(0, &loc));
  ASSERT_EQ(FORTRAN_SERDE_OK, fortran_serde_json_location(hv, &loc));

  ASSERT_EQ(FORTRAN_SERDE_OK, fortran_serde_json_free(hclone));
  ASSERT_EQ(FORTRAN_SERDE_OK, fortran_serde_json_free(hv));
  ASSERT_EQ(FORTRAN_SERDE_OK, fortran_serde_json_free(hnull));
  PASS();
}

/**
 * @brief Tests 1-based JSON Object/Array container operations, dot-paths, OOM
 * sweeps, and raw `JSON_Value *` handoff APIs.
 *
 * @return Greatest test result code.
 */
TEST test_json_dom_containers_and_raw_handoff(void) {
  fortran_serde_i32_t hobj = 0;
  fortran_serde_i32_t harr = 0;
  fortran_serde_i32_t hnull = 0;
  fortran_serde_i32_t hv = 0;
  fortran_serde_i32_t hchild = 0;
  fortran_serde_i32_t cnt = 0;
  fortran_serde_i32_t has = 0;
  fortran_serde_i32_t k;
  fortran_serde_u32_t klen = 0u;
  char kbuf[64];
  void *raw = NULL;

  ASSERT_EQ(FORTRAN_SERDE_OK, fortran_serde_alloc_init());
  ASSERT_EQ(FORTRAN_SERDE_OK, fortran_serde_handles_reset_all());

  ASSERT_EQ(FORTRAN_SERDE_OK, fortran_serde_json_new_null(&hnull));

  /* `new_object` + `new_array` error & OOM */
  ASSERT_EQ(FORTRAN_SERDE_ERROR_NULL_POINTER,
            fortran_serde_json_new_object(NULL));
  ASSERT_EQ(FORTRAN_SERDE_OK, fortran_serde_fault_inject_after(1));
  ASSERT_EQ(FORTRAN_SERDE_ERROR_MEMORY, fortran_serde_json_new_object(&hobj));
  ASSERT_EQ(FORTRAN_SERDE_OK, reset_fault_state());

  ASSERT_EQ(FORTRAN_SERDE_ERROR_NULL_POINTER,
            fortran_serde_json_new_array(NULL));
  ASSERT_EQ(FORTRAN_SERDE_OK, fortran_serde_fault_inject_after(1));
  ASSERT_EQ(FORTRAN_SERDE_ERROR_MEMORY, fortran_serde_json_new_array(&harr));
  ASSERT_EQ(FORTRAN_SERDE_OK, reset_fault_state());

  ASSERT_EQ(FORTRAN_SERDE_OK, fortran_serde_json_new_object(&hobj));
  ASSERT_EQ(FORTRAN_SERDE_OK, fortran_serde_json_new_array(&harr));

  /* Object count & entry_at */
  ASSERT_EQ(FORTRAN_SERDE_ERROR_NULL_POINTER,
            fortran_serde_json_obj_count(hobj, NULL));
  ASSERT_EQ(FORTRAN_SERDE_ERROR_INVALID_HANDLE,
            fortran_serde_json_obj_count(0, &cnt));
  ASSERT_EQ(FORTRAN_SERDE_ERROR_TYPE_MISMATCH,
            fortran_serde_json_obj_count(hnull, &cnt));

  ASSERT_EQ(FORTRAN_SERDE_OK,
            fortran_serde_json_obj_set_i64(hobj, "a.b", 3u, 1, 77));
  ASSERT_EQ(FORTRAN_SERDE_OK,
            fortran_serde_json_obj_set_f64(hobj, "pi", 2u, 0, 3.5));
  ASSERT_EQ(FORTRAN_SERDE_OK,
            fortran_serde_json_obj_set_str(hobj, "nm", 2u, 0, "ok  ", 4u));
  ASSERT_EQ(FORTRAN_SERDE_OK, fortran_serde_json_obj_count(hobj, &cnt));
  ASSERT_EQ(3, cnt);

  ASSERT_EQ(FORTRAN_SERDE_ERROR_INVALID_HANDLE,
            fortran_serde_json_obj_entry_at(0, 1, kbuf, sizeof(kbuf), &klen,
                                            &hchild));
  ASSERT_EQ(FORTRAN_SERDE_ERROR_OUT_OF_RANGE,
            fortran_serde_json_obj_entry_at(hobj, 0, kbuf, sizeof(kbuf), &klen,
                                            &hchild));
  ASSERT_EQ(FORTRAN_SERDE_ERROR_OUT_OF_RANGE,
            fortran_serde_json_obj_entry_at(hobj, 9, kbuf, sizeof(kbuf), &klen,
                                            &hchild));
  ASSERT_EQ(FORTRAN_SERDE_OK,
            fortran_serde_json_obj_entry_at(hobj, 1, NULL, 0u, NULL, &hchild));
  ASSERT_EQ(FORTRAN_SERDE_OK, fortran_serde_json_free(hchild));
  ASSERT_EQ(FORTRAN_SERDE_OK, fortran_serde_json_obj_entry_at(
                                  hobj, 1, kbuf, sizeof(kbuf), &klen, NULL));
  ASSERT_EQ(FORTRAN_SERDE_ERROR_NULL_POINTER,
            fortran_serde_json_obj_entry_at(hobj, 1, NULL, 4u, NULL, &hchild));
  ASSERT_EQ(FORTRAN_SERDE_ERROR_TRUNCATION,
            fortran_serde_json_obj_entry_at(hobj, 2, NULL, 0u, &klen, &hchild));

  /* `obj_has`, `obj_get_val`, `obj_set_val`, `obj_set_i64/f64/str`,
   * `obj_remove`
   */
  ASSERT_EQ(FORTRAN_SERDE_ERROR_NULL_POINTER,
            fortran_serde_json_obj_has(hobj, "pi", 2u, 0, NULL));
  ASSERT_EQ(FORTRAN_SERDE_ERROR_INVALID_HANDLE,
            fortran_serde_json_obj_has(0, "pi", 2u, 0, &has));
  ASSERT_EQ(FORTRAN_SERDE_ERROR_NULL_POINTER,
            fortran_serde_json_obj_has(hobj, NULL, 2u, 0, &has));
  ASSERT_EQ(FORTRAN_SERDE_OK,
            fortran_serde_json_obj_has(hobj, "pi", 2u, 0, &has));
  ASSERT_EQ(1, has);
  ASSERT_EQ(FORTRAN_SERDE_OK,
            fortran_serde_json_obj_has(hobj, "a.b", 3u, 1, &has));
  ASSERT_EQ(1, has);

  ASSERT_EQ(FORTRAN_SERDE_ERROR_NULL_POINTER,
            fortran_serde_json_obj_get_val(hobj, "pi", 2u, 0, NULL));
  ASSERT_EQ(FORTRAN_SERDE_ERROR_INVALID_HANDLE,
            fortran_serde_json_obj_get_val(0, "pi", 2u, 0, &hchild));
  ASSERT_EQ(FORTRAN_SERDE_ERROR_NULL_POINTER,
            fortran_serde_json_obj_get_val(hobj, NULL, 2u, 0, &hchild));
  ASSERT_EQ(FORTRAN_SERDE_ERROR_NOT_FOUND,
            fortran_serde_json_obj_get_val(hobj, "missing", 7u, 0, &hchild));
  ASSERT_EQ(FORTRAN_SERDE_OK,
            fortran_serde_json_obj_get_val(hobj, "pi", 2u, 0, &hchild));
  ASSERT_EQ(FORTRAN_SERDE_OK, fortran_serde_json_free(hchild));
  ASSERT_EQ(FORTRAN_SERDE_OK,
            fortran_serde_json_obj_get_val(hobj, "a.b", 3u, 1, &hchild));
  ASSERT_EQ(FORTRAN_SERDE_OK, fortran_serde_json_free(hchild));

  ASSERT_EQ(FORTRAN_SERDE_ERROR_INVALID_HANDLE,
            fortran_serde_json_obj_set_val(0, "k", 1u, 0, hnull));
  ASSERT_EQ(FORTRAN_SERDE_ERROR_INVALID_HANDLE,
            fortran_serde_json_obj_set_val(hobj, "k", 1u, 0, 0));
  ASSERT_EQ(FORTRAN_SERDE_ERROR_NULL_POINTER,
            fortran_serde_json_obj_set_val(hobj, NULL, 2u, 0, hnull));

  for (k = 1; k <= 12; k++) {
    fortran_serde_error_t rc;
    ASSERT_EQ(FORTRAN_SERDE_OK, fortran_serde_fault_inject_after(k));
    rc = fortran_serde_json_obj_set_val(hobj, "d.e", 3u, 1, hnull);
    ASSERT_EQ(FORTRAN_SERDE_OK, reset_fault_state());
    if (rc == FORTRAN_SERDE_OK) {
      break;
    }
    ASSERT_EQ(FORTRAN_SERDE_ERROR_MEMORY, rc);
  }

  ASSERT_EQ(FORTRAN_SERDE_OK, fortran_serde_fault_inject_after(1));
  ASSERT_EQ(FORTRAN_SERDE_ERROR_MEMORY,
            fortran_serde_json_obj_set_i64(hobj, "k", 1u, 0, 1));
  ASSERT_EQ(FORTRAN_SERDE_OK, reset_fault_state());

  ASSERT_EQ(FORTRAN_SERDE_OK, fortran_serde_fault_inject_after(1));
  ASSERT_EQ(FORTRAN_SERDE_ERROR_MEMORY,
            fortran_serde_json_obj_set_f64(hobj, "k", 1u, 0, 1.0));
  ASSERT_EQ(FORTRAN_SERDE_OK, reset_fault_state());

  ASSERT_EQ(FORTRAN_SERDE_ERROR_NULL_POINTER,
            fortran_serde_json_obj_set_str(hobj, "k", 1u, 0, NULL, 2u));

  ASSERT_EQ(FORTRAN_SERDE_ERROR_INVALID_HANDLE,
            fortran_serde_json_obj_remove(0, "pi", 2u, 0, 0));
  ASSERT_EQ(FORTRAN_SERDE_ERROR_NULL_POINTER,
            fortran_serde_json_obj_remove(hobj, NULL, 2u, 0, 0));
  ASSERT_EQ(FORTRAN_SERDE_OK,
            fortran_serde_json_obj_remove(hobj, "a.b", 3u, 1, 0));
  ASSERT_EQ(FORTRAN_SERDE_OK,
            fortran_serde_json_obj_remove(hobj, "pi", 2u, 0, 0));
  ASSERT_EQ(FORTRAN_SERDE_OK,
            fortran_serde_json_obj_remove(hobj, "", 0u, 0, 1));

  /* Array operations & OOM */
  ASSERT_EQ(FORTRAN_SERDE_ERROR_NULL_POINTER,
            fortran_serde_json_arr_count(harr, NULL));
  ASSERT_EQ(FORTRAN_SERDE_ERROR_INVALID_HANDLE,
            fortran_serde_json_arr_count(0, &cnt));
  ASSERT_EQ(FORTRAN_SERDE_ERROR_TYPE_MISMATCH,
            fortran_serde_json_arr_count(hnull, &cnt));

  ASSERT_EQ(FORTRAN_SERDE_ERROR_INVALID_HANDLE,
            fortran_serde_json_arr_append_val(0, hnull));
  ASSERT_EQ(FORTRAN_SERDE_ERROR_INVALID_HANDLE,
            fortran_serde_json_arr_append_val(harr, 0));

  for (k = 1; k <= 6; k++) {
    fortran_serde_error_t rc;
    ASSERT_EQ(FORTRAN_SERDE_OK, fortran_serde_fault_inject_after(k));
    rc = fortran_serde_json_arr_append_val(harr, hnull);
    ASSERT_EQ(FORTRAN_SERDE_OK, reset_fault_state());
    if (rc == FORTRAN_SERDE_OK) {
      break;
    }
    ASSERT_EQ(FORTRAN_SERDE_ERROR_MEMORY, rc);
  }

  ASSERT_EQ(FORTRAN_SERDE_ERROR_NULL_POINTER,
            fortran_serde_json_arr_get_val(harr, 1, NULL));
  ASSERT_EQ(FORTRAN_SERDE_ERROR_INVALID_HANDLE,
            fortran_serde_json_arr_get_val(0, 1, &hchild));
  ASSERT_EQ(FORTRAN_SERDE_ERROR_OUT_OF_RANGE,
            fortran_serde_json_arr_get_val(harr, 0, &hchild));
  ASSERT_EQ(FORTRAN_SERDE_ERROR_OUT_OF_RANGE,
            fortran_serde_json_arr_get_val(harr, 9, &hchild));
  ASSERT_EQ(FORTRAN_SERDE_OK, fortran_serde_json_arr_get_val(harr, 1, &hchild));
  ASSERT_EQ(FORTRAN_SERDE_OK, fortran_serde_json_free(hchild));

  ASSERT_EQ(FORTRAN_SERDE_ERROR_INVALID_HANDLE,
            fortran_serde_json_arr_put_val(0, 1, 0, hnull));
  ASSERT_EQ(FORTRAN_SERDE_ERROR_INVALID_HANDLE,
            fortran_serde_json_arr_put_val(harr, 1, 0, 0));
  ASSERT_EQ(FORTRAN_SERDE_ERROR_OUT_OF_RANGE,
            fortran_serde_json_arr_put_val(harr, 0, 0, hnull));
  ASSERT_EQ(FORTRAN_SERDE_ERROR_OUT_OF_RANGE,
            fortran_serde_json_arr_put_val(harr, 5, 0, hnull));
  ASSERT_EQ(FORTRAN_SERDE_OK,
            fortran_serde_json_arr_put_val(harr, 1, 0, hnull));

  ASSERT_EQ(FORTRAN_SERDE_OK, fortran_serde_json_free(harr));
  ASSERT_EQ(FORTRAN_SERDE_OK, fortran_serde_json_new_array(&harr));
  for (k = 1; k <= 6; k++) {
    fortran_serde_error_t rc;
    ASSERT_EQ(FORTRAN_SERDE_OK, fortran_serde_fault_inject_after(k));
    rc = fortran_serde_json_arr_put_val(harr, 1, 1, hnull);
    ASSERT_EQ(FORTRAN_SERDE_OK, reset_fault_state());
    if (rc == FORTRAN_SERDE_OK) {
      break;
    }
    ASSERT_EQ(FORTRAN_SERDE_ERROR_MEMORY, rc);
  }

  ASSERT_EQ(FORTRAN_SERDE_ERROR_INVALID_HANDLE,
            fortran_serde_json_arr_remove(0, 1, 0));
  ASSERT_EQ(FORTRAN_SERDE_ERROR_OUT_OF_RANGE,
            fortran_serde_json_arr_remove(harr, 0, 0));
  ASSERT_EQ(FORTRAN_SERDE_ERROR_OUT_OF_RANGE,
            fortran_serde_json_arr_remove(harr, 9, 0));
  ASSERT_EQ(FORTRAN_SERDE_OK, fortran_serde_json_arr_remove(harr, 1, 0));
  ASSERT_EQ(FORTRAN_SERDE_OK, fortran_serde_json_arr_remove(harr, 1, 1));

  /* Raw `JSON_Value *` handoff */
  ASSERT_EQ(FORTRAN_SERDE_OK, fortran_serde_json_to_raw(hobj, &raw));
  ASSERT_EQ(FORTRAN_SERDE_ERROR_NULL_POINTER,
            fortran_serde_json_borrow_raw(NULL, &hv));
  ASSERT_EQ(FORTRAN_SERDE_ERROR_NULL_POINTER,
            fortran_serde_json_borrow_raw(raw, NULL));
  ASSERT_EQ(FORTRAN_SERDE_OK, fortran_serde_json_borrow_raw(raw, &hv));
  ASSERT_EQ(FORTRAN_SERDE_ERROR_OWNERSHIP_VIOLATION,
            fortran_serde_json_detach_raw(hv, &raw));
  ASSERT_EQ(FORTRAN_SERDE_OK, fortran_serde_json_free(hv));

  ASSERT_EQ(FORTRAN_SERDE_OK, fortran_serde_json_detach_raw(hobj, &raw));
  ASSERT_EQ(FORTRAN_SERDE_ERROR_NULL_POINTER,
            fortran_serde_json_adopt_raw(NULL, &hobj));
  ASSERT_EQ(FORTRAN_SERDE_ERROR_NULL_POINTER,
            fortran_serde_json_adopt_raw(raw, NULL));
  ASSERT_EQ(FORTRAN_SERDE_OK, fortran_serde_json_adopt_raw(raw, &hobj));

  ASSERT_EQ(FORTRAN_SERDE_OK, fortran_serde_json_free(harr));
  ASSERT_EQ(FORTRAN_SERDE_OK, fortran_serde_json_free(hobj));
  ASSERT_EQ(FORTRAN_SERDE_OK, fortran_serde_json_free(hnull));
  PASS();
}

/**
 * @brief Tests compact/pretty/JCS serialization, RFC 6901 JSON Pointer, RFC
 * 9535 JSONPath, RFC 7396 Merge Patch, RFC 6902 JSON Patch/Diff, and Draft
 * 2020-12 Schema validation.
 *
 * @return Greatest test result code.
 */
TEST test_json_rfc_serializers_pointers_patches_and_schema(void) {
  fortran_serde_i32_t ha = 0;
  fortran_serde_i32_t hb = 0;
  fortran_serde_i32_t hpat = 0;
  fortran_serde_i32_t hres = 0;
  fortran_serde_i32_t hsch = 0;
  fortran_serde_i32_t hv = 0;
  char fbuf[256];
  char *cstr = NULL;
  fortran_serde_u32_t olen = 0u;
  const char *tmp_path = ".tmp_pillar1_json_rfc.json";
  const char *bad_path = "/nonexistent_fortran_serde_dir_xyz/out.json";

  ASSERT_EQ(FORTRAN_SERDE_OK, fortran_serde_alloc_init());
  ASSERT_EQ(FORTRAN_SERDE_OK, fortran_serde_handles_reset_all());

  ASSERT_EQ(FORTRAN_SERDE_OK,
            fortran_serde_json_parse_str("{\"z\":2,\"a\":1,\"arr\":[10,20,30]}",
                                         30u, &ha));

  /* `serialized_len`, `serialize`, `serialize_cstr`, `free_cstr`,
   * `serialize_file` */
  ASSERT_EQ(FORTRAN_SERDE_ERROR_NULL_POINTER,
            fortran_serde_json_serialized_len(ha, 0, NULL));
  ASSERT_EQ(FORTRAN_SERDE_ERROR_INVALID_HANDLE,
            fortran_serde_json_serialized_len(0, 0, &olen));
  ASSERT_EQ(FORTRAN_SERDE_ERROR_INVALID_ARGUMENT,
            fortran_serde_json_serialized_len(ha, 99, &olen));
  ASSERT_EQ(FORTRAN_SERDE_OK, fortran_serde_json_serialized_len(ha, 0, &olen));
  ASSERT_EQ(30u, (unsigned)olen);
  ASSERT_EQ(FORTRAN_SERDE_OK, fortran_serde_json_serialized_len(ha, 1, &olen));
  ASSERT(olen > 30u);
  ASSERT_EQ(FORTRAN_SERDE_OK, fortran_serde_json_serialized_len(ha, 2, &olen));
  ASSERT_EQ(30u, (unsigned)olen);

  ASSERT_EQ(FORTRAN_SERDE_ERROR_INVALID_HANDLE,
            fortran_serde_json_serialize(0, 0, fbuf, sizeof(fbuf), &olen));
  ASSERT_EQ(FORTRAN_SERDE_ERROR_INVALID_ARGUMENT,
            fortran_serde_json_serialize(ha, 99, fbuf, sizeof(fbuf), &olen));
  ASSERT_EQ(FORTRAN_SERDE_OK,
            fortran_serde_json_serialize(ha, 2, fbuf, sizeof(fbuf), &olen));
  ASSERT_EQ(0, memcmp(fbuf, "{\"a\":1,\"arr\":[10,20,30],\"z\":2}", 30u));
  ASSERT_EQ(FORTRAN_SERDE_ERROR_TRUNCATION,
            fortran_serde_json_serialize(ha, 0, fbuf, 4u, &olen));
  ASSERT_EQ(FORTRAN_SERDE_ERROR_TRUNCATION,
            fortran_serde_json_serialize(ha, 1, fbuf, 4u, &olen));
  ASSERT_EQ(FORTRAN_SERDE_ERROR_TRUNCATION,
            fortran_serde_json_serialize(ha, 2, fbuf, 4u, &olen));

  ASSERT_EQ(FORTRAN_SERDE_ERROR_NULL_POINTER,
            fortran_serde_json_serialize_cstr(ha, 0, NULL, &olen));
  ASSERT_EQ(FORTRAN_SERDE_ERROR_INVALID_HANDLE,
            fortran_serde_json_serialize_cstr(0, 0, &cstr, &olen));
  ASSERT_EQ(FORTRAN_SERDE_ERROR_INVALID_ARGUMENT,
            fortran_serde_json_serialize_cstr(ha, 99, &cstr, &olen));
  ASSERT_EQ(FORTRAN_SERDE_OK,
            fortran_serde_json_serialize_cstr(ha, 0, &cstr, &olen));
  ASSERT_EQ(30u, (unsigned)olen);
  ASSERT_EQ(FORTRAN_SERDE_OK, fortran_serde_json_free_cstr(cstr));
  ASSERT_EQ(FORTRAN_SERDE_OK,
            fortran_serde_json_serialize_cstr(ha, 1, &cstr, NULL));
  ASSERT_EQ(FORTRAN_SERDE_OK, fortran_serde_json_free_cstr(cstr));
  ASSERT_EQ(FORTRAN_SERDE_OK, fortran_serde_json_free_cstr(NULL));

  ASSERT_EQ(FORTRAN_SERDE_ERROR_INVALID_HANDLE,
            fortran_serde_json_serialize_file(
                0, tmp_path, (fortran_serde_u32_t)strlen(tmp_path), 0));
  ASSERT_EQ(FORTRAN_SERDE_ERROR_NULL_POINTER,
            fortran_serde_json_serialize_file(ha, NULL, 4u, 0));
  ASSERT_EQ(FORTRAN_SERDE_ERROR_IO,
            fortran_serde_json_serialize_file(
                ha, bad_path, (fortran_serde_u32_t)strlen(bad_path), 0));
  ASSERT_EQ(FORTRAN_SERDE_OK,
            fortran_serde_json_serialize_file(
                ha, tmp_path, (fortran_serde_u32_t)strlen(tmp_path), 0));
  ASSERT_EQ(0, remove(tmp_path));

  /* RFC 6901 Pointer codec, get, and mutate */
  ASSERT_EQ(
      FORTRAN_SERDE_ERROR_NULL_POINTER,
      fortran_serde_json_pointer_codec(NULL, 2u, 0, fbuf, sizeof(fbuf), &olen));
  ASSERT_EQ(FORTRAN_SERDE_OK, fortran_serde_fault_inject_after(2));
  ASSERT_EQ(FORTRAN_SERDE_ERROR_MEMORY,
            fortran_serde_json_pointer_codec("a/b", 3u, 0, fbuf, sizeof(fbuf),
                                             &olen));
  ASSERT_EQ(FORTRAN_SERDE_OK, reset_fault_state());

  ASSERT_EQ(FORTRAN_SERDE_OK, fortran_serde_json_pointer_codec(
                                  "a/b~c", 5u, 0, fbuf, sizeof(fbuf), &olen));
  ASSERT_EQ(0, memcmp(fbuf, "a~1b~0c", 7u));
  ASSERT_EQ(FORTRAN_SERDE_ERROR_TRUNCATION,
            fortran_serde_json_pointer_codec("a/b~c", 5u, 0, fbuf, 3u, &olen));
  ASSERT_EQ(FORTRAN_SERDE_OK, fortran_serde_json_pointer_codec(
                                  "a~1b~0c", 7u, 1, fbuf, sizeof(fbuf), &olen));
  ASSERT_EQ(0, memcmp(fbuf, "a/b~c", 5u));
  ASSERT_EQ(
      FORTRAN_SERDE_ERROR_TRUNCATION,
      fortran_serde_json_pointer_codec("a~1b~0c", 7u, 1, fbuf, 2u, &olen));
  ASSERT_EQ(FORTRAN_SERDE_OK, fortran_serde_fault_inject_after(2));
  ASSERT_EQ(FORTRAN_SERDE_ERROR_MEMORY,
            fortran_serde_json_pointer_codec("a~1b", 4u, 1, fbuf, sizeof(fbuf),
                                             &olen));
  ASSERT_EQ(FORTRAN_SERDE_OK, reset_fault_state());

  ASSERT_EQ(FORTRAN_SERDE_ERROR_NULL_POINTER,
            fortran_serde_json_pointer_get(ha, "/a", 2u, NULL));
  ASSERT_EQ(FORTRAN_SERDE_ERROR_INVALID_HANDLE,
            fortran_serde_json_pointer_get(0, "/a", 2u, &hres));
  ASSERT_EQ(FORTRAN_SERDE_ERROR_NULL_POINTER,
            fortran_serde_json_pointer_get(ha, NULL, 2u, &hres));
  ASSERT_EQ(FORTRAN_SERDE_ERROR_NOT_FOUND,
            fortran_serde_json_pointer_get(ha, "/missing", 8u, &hres));
  ASSERT_EQ(FORTRAN_SERDE_OK,
            fortran_serde_json_pointer_get(ha, "/arr/1", 6u, &hres));
  ASSERT_EQ(FORTRAN_SERDE_OK, fortran_serde_json_free(hres));

  ASSERT_EQ(FORTRAN_SERDE_OK, fortran_serde_json_new_i32(99, &hv));
  ASSERT_EQ(FORTRAN_SERDE_ERROR_INVALID_HANDLE,
            fortran_serde_json_pointer_mutate(0, "/x", 2u, 0, hv));
  ASSERT_EQ(FORTRAN_SERDE_ERROR_NULL_POINTER,
            fortran_serde_json_pointer_mutate(ha, NULL, 2u, 1, 0));
  ASSERT_EQ(FORTRAN_SERDE_ERROR_INVALID_HANDLE,
            fortran_serde_json_pointer_mutate(ha, "/x", 2u, 0, 0));
  ASSERT_EQ(FORTRAN_SERDE_ERROR_NULL_POINTER,
            fortran_serde_json_pointer_mutate(ha, NULL, 2u, 0, hv));
  ASSERT_EQ(FORTRAN_SERDE_OK, fortran_serde_fault_inject_after(2));
  ASSERT_EQ(FORTRAN_SERDE_ERROR_MEMORY,
            fortran_serde_json_pointer_mutate(ha, "/x", 2u, 0, hv));
  ASSERT_EQ(FORTRAN_SERDE_OK, reset_fault_state());
  ASSERT_NEQ(FORTRAN_SERDE_OK,
             fortran_serde_json_pointer_mutate(ha, "noslash", 7u, 0, hv));
  ASSERT_EQ(FORTRAN_SERDE_OK,
            fortran_serde_json_pointer_mutate(ha, "/x", 2u, 0, hv));
  ASSERT_EQ(FORTRAN_SERDE_OK,
            fortran_serde_json_pointer_mutate(ha, "/x", 2u, 1, 0));
  ASSERT_EQ(FORTRAN_SERDE_OK, fortran_serde_json_free(hv));

  /* RFC 9535 JSONPath */
  ASSERT_EQ(FORTRAN_SERDE_ERROR_NULL_POINTER,
            fortran_serde_jsonpath_eval(ha, "$.a", 3u, 0, NULL));
  ASSERT_EQ(FORTRAN_SERDE_ERROR_INVALID_HANDLE,
            fortran_serde_jsonpath_eval(0, "$.a", 3u, 0, &hres));
  ASSERT_EQ(FORTRAN_SERDE_ERROR_NULL_POINTER,
            fortran_serde_jsonpath_eval(ha, NULL, 3u, 0, &hres));
  ASSERT_NEQ(FORTRAN_SERDE_OK,
             fortran_serde_jsonpath_eval(ha, "bad", 3u, 1, &hres));
  ASSERT_NEQ(FORTRAN_SERDE_OK,
             fortran_serde_jsonpath_eval(ha, "$.missing", 9u, 0, &hres));
  ASSERT_EQ(FORTRAN_SERDE_OK,
            fortran_serde_jsonpath_eval(ha, "$.a", 3u, 0, &hres));
  ASSERT_EQ(FORTRAN_SERDE_OK, fortran_serde_json_free(hres));
  ASSERT_EQ(FORTRAN_SERDE_OK,
            fortran_serde_jsonpath_eval(ha, "$.arr[*]", 8u, 1, &hres));
  ASSERT_EQ(FORTRAN_SERDE_OK, fortran_serde_json_free(hres));

  /* RFC 7396 Merge Patch + RFC 6902 Patch Diff & Apply */
  ASSERT_EQ(FORTRAN_SERDE_OK,
            fortran_serde_json_parse_str("{\"a\":5,\"z\":null}", 16u, &hpat));
  ASSERT_EQ(FORTRAN_SERDE_ERROR_NULL_POINTER,
            fortran_serde_json_merge_patch(ha, hpat, NULL));
  ASSERT_EQ(FORTRAN_SERDE_ERROR_INVALID_HANDLE,
            fortran_serde_json_merge_patch(0, hpat, &hb));
  ASSERT_EQ(FORTRAN_SERDE_ERROR_INVALID_HANDLE,
            fortran_serde_json_merge_patch(ha, 0, &hb));
  ASSERT_EQ(FORTRAN_SERDE_OK, fortran_serde_fault_inject_after(1));
  ASSERT_EQ(FORTRAN_SERDE_ERROR_MEMORY,
            fortran_serde_json_merge_patch(ha, hpat, &hb));
  ASSERT_EQ(FORTRAN_SERDE_OK, reset_fault_state());
  ASSERT_EQ(FORTRAN_SERDE_OK, fortran_serde_json_merge_patch(ha, hpat, &hb));
  ASSERT_EQ(FORTRAN_SERDE_OK, fortran_serde_json_free(hpat));

  ASSERT_EQ(FORTRAN_SERDE_ERROR_NULL_POINTER,
            fortran_serde_json_patch_diff(ha, hb, NULL));
  ASSERT_EQ(FORTRAN_SERDE_ERROR_INVALID_HANDLE,
            fortran_serde_json_patch_diff(0, hb, &hpat));
  ASSERT_EQ(FORTRAN_SERDE_ERROR_INVALID_HANDLE,
            fortran_serde_json_patch_diff(ha, 0, &hpat));
  ASSERT_EQ(FORTRAN_SERDE_OK, fortran_serde_fault_inject_after(1));
  ASSERT_EQ(FORTRAN_SERDE_ERROR_MEMORY,
            fortran_serde_json_patch_diff(ha, hb, &hpat));
  ASSERT_EQ(FORTRAN_SERDE_OK, reset_fault_state());
  ASSERT_EQ(FORTRAN_SERDE_OK, fortran_serde_json_patch_diff(ha, hb, &hpat));

  ASSERT_EQ(FORTRAN_SERDE_ERROR_NULL_POINTER,
            fortran_serde_json_patch_apply(ha, hpat, NULL));
  ASSERT_EQ(FORTRAN_SERDE_ERROR_INVALID_HANDLE,
            fortran_serde_json_patch_apply(0, hpat, &hres));
  ASSERT_EQ(FORTRAN_SERDE_ERROR_INVALID_HANDLE,
            fortran_serde_json_patch_apply(ha, 0, &hres));
  ASSERT_EQ(FORTRAN_SERDE_OK, fortran_serde_fault_inject_after(1));
  ASSERT_EQ(FORTRAN_SERDE_ERROR_MEMORY,
            fortran_serde_json_patch_apply(ha, hpat, &hres));
  ASSERT_EQ(FORTRAN_SERDE_OK, reset_fault_state());
  ASSERT_EQ(FORTRAN_SERDE_OK, fortran_serde_json_patch_apply(ha, hpat, &hres));
  ASSERT_EQ(FORTRAN_SERDE_OK, fortran_serde_json_free(hres));
  ASSERT_EQ(FORTRAN_SERDE_OK, fortran_serde_json_free(hpat));

  /* Non-array patch + malformed array items without `"op":"test"` */
  ASSERT_EQ(FORTRAN_SERDE_ERROR_INVALID_ARGUMENT,
            fortran_serde_json_patch_apply(ha, ha, &hres));
  ASSERT_EQ(FORTRAN_SERDE_OK, fortran_serde_json_parse_str(
                                  "[123,{},{\"op\":\"add\"}]", 21u, &hpat));
  ASSERT_EQ(FORTRAN_SERDE_ERROR_INVALID_ARGUMENT,
            fortran_serde_json_patch_apply(ha, hpat, &hres));
  ASSERT_EQ(FORTRAN_SERDE_OK, fortran_serde_json_free(hpat));

  ASSERT_EQ(
      FORTRAN_SERDE_OK,
      fortran_serde_json_parse_str(
          "[{\"op\":\"test\",\"path\":\"/a\",\"value\":999}]", 39u, &hpat));
  ASSERT_EQ(FORTRAN_SERDE_ERROR_PATCH_TEST_FAILED,
            fortran_serde_json_patch_apply(ha, hpat, &hres));
  ASSERT_EQ(FORTRAN_SERDE_OK, fortran_serde_json_free(hpat));

  /* Schema validation */
  ASSERT_EQ(FORTRAN_SERDE_ERROR_INVALID_HANDLE,
            fortran_serde_json_schema_validate(0, ha));
  ASSERT_EQ(FORTRAN_SERDE_ERROR_INVALID_HANDLE,
            fortran_serde_json_schema_validate(ha, 0));
  ASSERT_EQ(FORTRAN_SERDE_OK,
            fortran_serde_json_parse_str(
                "{\"type\":\"object\",\"required\":[\"a\"],\"properties\":{"
                "\"a\":{\"type\":\"integer\",\"maximum\":3}}}",
                84u, &hsch));
  ASSERT_EQ(FORTRAN_SERDE_OK, fortran_serde_json_schema_validate(hsch, ha));
  ASSERT_EQ(FORTRAN_SERDE_ERROR_SCHEMA_INVALID,
            fortran_serde_json_schema_validate(hsch, hb));
  ASSERT_EQ(FORTRAN_SERDE_OK, fortran_serde_json_free(hsch));
  ASSERT_EQ(FORTRAN_SERDE_OK, fortran_serde_json_free(hb));
  ASSERT_EQ(FORTRAN_SERDE_OK, fortran_serde_json_free(ha));
  PASS();
}

/**
 * @brief Tests scientific 1D vector, 2D column/row-major matrix, and N-D tensor
 * JSON codecs including bounds, mismatches, and OOM sweeps.
 *
 * @return Greatest test result code.
 */
TEST test_json_scientific_vec_matrix_and_tensor(void) {
  fortran_serde_i32_t harr = 0;
  fortran_serde_i32_t hmat = 0;
  fortran_serde_i32_t hten = 0;
  fortran_serde_i32_t hobj = 0;
  fortran_serde_i32_t k;
  fortran_serde_i32_t cnt = 0;
  fortran_serde_i32_t orows = 0;
  fortran_serde_i32_t ocols = 0;
  fortran_serde_i32_t orank = 0;
  fortran_serde_i32_t otot = 0;
  double vec_in[3] = {1.5, 2.5, 3.5};
  double vec_out[3] = {0.0, 0.0, 0.0};
  double mat_in[6] = {1.0, 2.0, 99.0, 3.0, 4.0, 88.0};
  double mat_out[6] = {0.0, 0.0, 0.0, 0.0, 0.0, 0.0};
  double ten_in[8] = {1.0, 2.0, 3.0, 4.0, 5.0, 6.0, 7.0, 8.0};
  double ten_out[8];
  fortran_serde_i32_t shp_in[3] = {2, 2, 2};
  fortran_serde_i32_t shp_zero[2] = {0, 2};
  fortran_serde_i32_t shp_neg[2] = {2, -1};
  fortran_serde_i32_t shp_out[20];

  ASSERT_EQ(FORTRAN_SERDE_OK, fortran_serde_alloc_init());
  ASSERT_EQ(FORTRAN_SERDE_OK, fortran_serde_handles_reset_all());
  ASSERT_EQ(FORTRAN_SERDE_OK, fortran_serde_json_new_object(&hobj));

  /* 1D Vector codec */
  ASSERT_EQ(FORTRAN_SERDE_ERROR_NULL_POINTER,
            fortran_serde_json_from_vec_f64(vec_in, 3, NULL));
  ASSERT_EQ(FORTRAN_SERDE_ERROR_NULL_POINTER,
            fortran_serde_json_from_vec_f64(NULL, 3, &harr));
  ASSERT_EQ(FORTRAN_SERDE_ERROR_INVALID_ARGUMENT,
            fortran_serde_json_from_vec_f64(vec_in, -1, &harr));
  ASSERT_EQ(FORTRAN_SERDE_OK, fortran_serde_json_from_vec_f64(NULL, 0, &harr));
  ASSERT_EQ(FORTRAN_SERDE_OK,
            fortran_serde_json_to_vec_f64(harr, NULL, 0, &cnt));
  ASSERT_EQ(0, cnt);
  ASSERT_EQ(FORTRAN_SERDE_OK, fortran_serde_json_free(harr));

  for (k = 1; k <= 8; k++) {
    fortran_serde_error_t rc;
    ASSERT_EQ(FORTRAN_SERDE_OK, fortran_serde_fault_inject_after(k));
    rc = fortran_serde_json_from_vec_f64(vec_in, 3, &harr);
    ASSERT_EQ(FORTRAN_SERDE_OK, reset_fault_state());
    if (rc == FORTRAN_SERDE_OK) {
      break;
    }
    ASSERT_EQ(FORTRAN_SERDE_ERROR_MEMORY, rc);
  }

  ASSERT_EQ(FORTRAN_SERDE_ERROR_NULL_POINTER,
            fortran_serde_json_to_vec_f64(harr, vec_out, 3, NULL));
  ASSERT_EQ(FORTRAN_SERDE_ERROR_NULL_POINTER,
            fortran_serde_json_to_vec_f64(harr, NULL, 3, &cnt));
  ASSERT_EQ(FORTRAN_SERDE_ERROR_INVALID_ARGUMENT,
            fortran_serde_json_to_vec_f64(harr, vec_out, -1, &cnt));
  ASSERT_EQ(FORTRAN_SERDE_ERROR_INVALID_HANDLE,
            fortran_serde_json_to_vec_f64(0, vec_out, 3, &cnt));
  ASSERT_EQ(FORTRAN_SERDE_ERROR_TYPE_MISMATCH,
            fortran_serde_json_to_vec_f64(hobj, vec_out, 3, &cnt));
  ASSERT_EQ(FORTRAN_SERDE_ERROR_BUFFER_TOO_SMALL,
            fortran_serde_json_to_vec_f64(harr, vec_out, 2, &cnt));
  ASSERT_EQ(FORTRAN_SERDE_OK,
            fortran_serde_json_to_vec_f64(harr, vec_out, 3, &cnt));
  ASSERT_EQ(3, cnt);
  ASSERT_EQ(2.5, vec_out[1]);
  ASSERT_EQ(FORTRAN_SERDE_OK, fortran_serde_json_free(harr));

  ASSERT_EQ(FORTRAN_SERDE_OK,
            fortran_serde_json_parse_str("[1.0,\"bad\"]", 11u, &harr));
  ASSERT_EQ(FORTRAN_SERDE_ERROR_TYPE_MISMATCH,
            fortran_serde_json_to_vec_f64(harr, vec_out, 3, &cnt));
  ASSERT_EQ(FORTRAN_SERDE_OK, fortran_serde_json_free(harr));

  /* 2D Matrix codec (`COL_MAJOR`, `ROW_MAJOR`, empty, ragged, OOM) */
  ASSERT_EQ(FORTRAN_SERDE_ERROR_NULL_POINTER,
            fortran_serde_json_from_matrix_f64(
                mat_in, 3, 2, 2, FORTRAN_SERDE_ORDER_COL_MAJOR, NULL));
  ASSERT_EQ(FORTRAN_SERDE_ERROR_NULL_POINTER,
            fortran_serde_json_from_matrix_f64(
                NULL, 3, 2, 2, FORTRAN_SERDE_ORDER_COL_MAJOR, &hmat));
  ASSERT_EQ(FORTRAN_SERDE_OK,
            fortran_serde_json_from_matrix_f64(
                NULL, 0, 0, 0, FORTRAN_SERDE_ORDER_COL_MAJOR, &hmat));
  ASSERT_EQ(FORTRAN_SERDE_OK, fortran_serde_json_to_matrix_f64(
                                  hmat, FORTRAN_SERDE_ORDER_ROW_MAJOR, mat_out,
                                  3, 2, 2, &orows, &ocols));
  ASSERT_EQ(0, orows);
  ASSERT_EQ(FORTRAN_SERDE_OK, fortran_serde_json_free(hmat));

  ASSERT_EQ(FORTRAN_SERDE_OK,
            fortran_serde_json_from_matrix_f64(
                NULL, 2, 2, 0, FORTRAN_SERDE_ORDER_COL_MAJOR, &hmat));
  ASSERT_EQ(FORTRAN_SERDE_OK, fortran_serde_json_free(hmat));

  ASSERT_EQ(FORTRAN_SERDE_ERROR_INVALID_ARGUMENT,
            fortran_serde_json_from_matrix_f64(
                mat_in, 3, -1, 2, FORTRAN_SERDE_ORDER_COL_MAJOR, &hmat));
  ASSERT_EQ(FORTRAN_SERDE_ERROR_INVALID_ARGUMENT,
            fortran_serde_json_from_matrix_f64(
                mat_in, 3, 2, -1, FORTRAN_SERDE_ORDER_COL_MAJOR, &hmat));
  ASSERT_EQ(FORTRAN_SERDE_ERROR_INVALID_ARGUMENT,
            fortran_serde_json_from_matrix_f64(
                mat_in, 1, 2, 2, FORTRAN_SERDE_ORDER_COL_MAJOR, &hmat));
  ASSERT_EQ(FORTRAN_SERDE_ERROR_INVALID_ARGUMENT,
            fortran_serde_json_from_matrix_f64(
                mat_in, 3, 2, 2, (fortran_serde_array_order_t)99, &hmat));

  for (k = 1; k <= 16; k++) {
    fortran_serde_error_t rc;
    ASSERT_EQ(FORTRAN_SERDE_OK, fortran_serde_fault_inject_after(k));
    rc = fortran_serde_json_from_matrix_f64(
        mat_in, 3, 2, 2, FORTRAN_SERDE_ORDER_COL_MAJOR, &hmat);
    ASSERT_EQ(FORTRAN_SERDE_OK, reset_fault_state());
    if (rc == FORTRAN_SERDE_OK) {
      break;
    }
    ASSERT_EQ(FORTRAN_SERDE_ERROR_MEMORY, rc);
  }

  ASSERT_EQ(FORTRAN_SERDE_ERROR_NULL_POINTER,
            fortran_serde_json_to_matrix_f64(hmat,
                                             FORTRAN_SERDE_ORDER_COL_MAJOR,
                                             mat_out, 3, 2, 2, NULL, &ocols));
  ASSERT_EQ(FORTRAN_SERDE_ERROR_NULL_POINTER,
            fortran_serde_json_to_matrix_f64(hmat,
                                             FORTRAN_SERDE_ORDER_COL_MAJOR,
                                             mat_out, 3, 2, 2, &orows, NULL));
  ASSERT_EQ(FORTRAN_SERDE_ERROR_NULL_POINTER,
            fortran_serde_json_to_matrix_f64(hmat,
                                             FORTRAN_SERDE_ORDER_COL_MAJOR,
                                             NULL, 3, 2, 2, &orows, &ocols));
  ASSERT_EQ(
      FORTRAN_SERDE_ERROR_INVALID_ARGUMENT,
      fortran_serde_json_to_matrix_f64(hmat, FORTRAN_SERDE_ORDER_COL_MAJOR,
                                       mat_out, 3, -1, 2, &orows, &ocols));
  ASSERT_EQ(
      FORTRAN_SERDE_ERROR_INVALID_ARGUMENT,
      fortran_serde_json_to_matrix_f64(hmat, FORTRAN_SERDE_ORDER_COL_MAJOR,
                                       mat_out, 3, 2, -1, &orows, &ocols));
  ASSERT_EQ(FORTRAN_SERDE_ERROR_INVALID_ARGUMENT,
            fortran_serde_json_to_matrix_f64(hmat,
                                             FORTRAN_SERDE_ORDER_COL_MAJOR,
                                             mat_out, 1, 2, 2, &orows, &ocols));
  ASSERT_EQ(FORTRAN_SERDE_ERROR_INVALID_ARGUMENT,
            fortran_serde_json_to_matrix_f64(hmat,
                                             (fortran_serde_array_order_t)99,
                                             mat_out, 3, 2, 2, &orows, &ocols));
  ASSERT_EQ(FORTRAN_SERDE_ERROR_INVALID_HANDLE,
            fortran_serde_json_to_matrix_f64(0, FORTRAN_SERDE_ORDER_COL_MAJOR,
                                             mat_out, 3, 2, 2, &orows, &ocols));
  ASSERT_EQ(FORTRAN_SERDE_ERROR_TYPE_MISMATCH,
            fortran_serde_json_to_matrix_f64(hobj,
                                             FORTRAN_SERDE_ORDER_COL_MAJOR,
                                             mat_out, 3, 2, 2, &orows, &ocols));
  ASSERT_EQ(FORTRAN_SERDE_ERROR_BUFFER_TOO_SMALL,
            fortran_serde_json_to_matrix_f64(hmat,
                                             FORTRAN_SERDE_ORDER_COL_MAJOR,
                                             mat_out, 3, 1, 2, &orows, &ocols));
  ASSERT_EQ(FORTRAN_SERDE_ERROR_BUFFER_TOO_SMALL,
            fortran_serde_json_to_matrix_f64(hmat,
                                             FORTRAN_SERDE_ORDER_COL_MAJOR,
                                             mat_out, 3, 2, 1, &orows, &ocols));

  ASSERT_EQ(FORTRAN_SERDE_OK, fortran_serde_json_to_matrix_f64(
                                  hmat, FORTRAN_SERDE_ORDER_COL_MAJOR, mat_out,
                                  3, 2, 2, &orows, &ocols));
  ASSERT_EQ(2, orows);
  ASSERT_EQ(2, ocols);
  ASSERT_EQ(4.0, mat_out[4]);
  ASSERT_EQ(FORTRAN_SERDE_OK, fortran_serde_json_free(hmat));

  ASSERT_EQ(FORTRAN_SERDE_OK,
            fortran_serde_json_from_matrix_f64(
                mat_in, 3, 2, 2, FORTRAN_SERDE_ORDER_ROW_MAJOR, &hmat));
  ASSERT_EQ(FORTRAN_SERDE_OK, fortran_serde_json_to_matrix_f64(
                                  hmat, FORTRAN_SERDE_ORDER_ROW_MAJOR, mat_out,
                                  3, 2, 2, &orows, &ocols));
  ASSERT_EQ(FORTRAN_SERDE_OK, fortran_serde_json_free(hmat));

  ASSERT_EQ(FORTRAN_SERDE_OK, fortran_serde_json_parse_str("[123]", 5u, &hmat));
  ASSERT_EQ(FORTRAN_SERDE_ERROR_TYPE_MISMATCH,
            fortran_serde_json_to_matrix_f64(hmat,
                                             FORTRAN_SERDE_ORDER_ROW_MAJOR,
                                             mat_out, 3, 2, 2, &orows, &ocols));
  ASSERT_EQ(FORTRAN_SERDE_OK, fortran_serde_json_free(hmat));

  ASSERT_EQ(FORTRAN_SERDE_OK,
            fortran_serde_json_parse_str("[[1,2],123]", 11u, &hmat));
  ASSERT_EQ(FORTRAN_SERDE_ERROR_COLUMN_MISMATCH,
            fortran_serde_json_to_matrix_f64(hmat,
                                             FORTRAN_SERDE_ORDER_ROW_MAJOR,
                                             mat_out, 3, 2, 2, &orows, &ocols));
  ASSERT_EQ(FORTRAN_SERDE_OK, fortran_serde_json_free(hmat));

  ASSERT_EQ(FORTRAN_SERDE_OK,
            fortran_serde_json_parse_str("[[1,2],[3]]", 11u, &hmat));
  ASSERT_EQ(FORTRAN_SERDE_ERROR_COLUMN_MISMATCH,
            fortran_serde_json_to_matrix_f64(hmat,
                                             FORTRAN_SERDE_ORDER_ROW_MAJOR,
                                             mat_out, 3, 2, 2, &orows, &ocols));
  ASSERT_EQ(FORTRAN_SERDE_OK, fortran_serde_json_free(hmat));

  ASSERT_EQ(FORTRAN_SERDE_OK,
            fortran_serde_json_parse_str("[[1,\"bad\"],[3,4]]", 17u, &hmat));
  ASSERT_EQ(FORTRAN_SERDE_ERROR_TYPE_MISMATCH,
            fortran_serde_json_to_matrix_f64(hmat,
                                             FORTRAN_SERDE_ORDER_ROW_MAJOR,
                                             mat_out, 3, 2, 2, &orows, &ocols));
  ASSERT_EQ(FORTRAN_SERDE_OK, fortran_serde_json_free(hmat));

  /* N-D Tensor codec */
  ASSERT_EQ(FORTRAN_SERDE_ERROR_NULL_POINTER,
            fortran_serde_json_from_tensor_f64(ten_in, NULL, 3, &hten));
  ASSERT_EQ(FORTRAN_SERDE_ERROR_NULL_POINTER,
            fortran_serde_json_from_tensor_f64(ten_in, shp_in, 3, NULL));
  ASSERT_EQ(FORTRAN_SERDE_ERROR_DESCRIPTOR_RANK,
            fortran_serde_json_from_tensor_f64(ten_in, shp_in, 0, &hten));
  ASSERT_EQ(FORTRAN_SERDE_ERROR_DESCRIPTOR_RANK,
            fortran_serde_json_from_tensor_f64(ten_in, shp_in, 16, &hten));
  ASSERT_EQ(FORTRAN_SERDE_ERROR_INVALID_ARGUMENT,
            fortran_serde_json_from_tensor_f64(ten_in, shp_neg, 2, &hten));
  ASSERT_EQ(FORTRAN_SERDE_ERROR_NULL_POINTER,
            fortran_serde_json_from_tensor_f64(NULL, shp_in, 3, &hten));
  ASSERT_EQ(FORTRAN_SERDE_OK,
            fortran_serde_json_from_tensor_f64(NULL, shp_zero, 2, &hten));
  ASSERT_EQ(FORTRAN_SERDE_OK, fortran_serde_json_free(hten));

  for (k = 1; k <= 60; k++) {
    fortran_serde_error_t rc;
    ASSERT_EQ(FORTRAN_SERDE_OK, fortran_serde_fault_inject_after(k));
    rc = fortran_serde_json_from_tensor_f64(ten_in, shp_in, 3, &hten);
    ASSERT_EQ(FORTRAN_SERDE_OK, reset_fault_state());
    if (rc == FORTRAN_SERDE_OK) {
      break;
    }
    ASSERT_EQ(FORTRAN_SERDE_ERROR_MEMORY, rc);
  }
  ASSERT(hten > 0);

  ASSERT_EQ(FORTRAN_SERDE_ERROR_NULL_POINTER,
            fortran_serde_json_to_tensor_f64(hten, NULL, 8, shp_out, 3, &orank,
                                             &otot));
  ASSERT_EQ(FORTRAN_SERDE_ERROR_NULL_POINTER,
            fortran_serde_json_to_tensor_f64(hten, ten_out, 8, NULL, 3, &orank,
                                             &otot));
  ASSERT_EQ(FORTRAN_SERDE_ERROR_NULL_POINTER,
            fortran_serde_json_to_tensor_f64(hten, ten_out, 8, shp_out, 3, NULL,
                                             &otot));
  ASSERT_EQ(FORTRAN_SERDE_ERROR_NULL_POINTER,
            fortran_serde_json_to_tensor_f64(hten, ten_out, 8, shp_out, 3,
                                             &orank, NULL));
  ASSERT_EQ(FORTRAN_SERDE_ERROR_INVALID_ARGUMENT,
            fortran_serde_json_to_tensor_f64(hten, ten_out, -1, shp_out, 3,
                                             &orank, &otot));
  ASSERT_EQ(FORTRAN_SERDE_ERROR_INVALID_ARGUMENT,
            fortran_serde_json_to_tensor_f64(hten, ten_out, 8, shp_out, 0,
                                             &orank, &otot));
  ASSERT_EQ(FORTRAN_SERDE_ERROR_INVALID_HANDLE,
            fortran_serde_json_to_tensor_f64(0, ten_out, 8, shp_out, 3, &orank,
                                             &otot));
  ASSERT_EQ(FORTRAN_SERDE_ERROR_DESCRIPTOR_RANK,
            fortran_serde_json_to_tensor_f64(hten, ten_out, 8, shp_out, 2,
                                             &orank, &otot));
  ASSERT_EQ(FORTRAN_SERDE_ERROR_BUFFER_TOO_SMALL,
            fortran_serde_json_to_tensor_f64(hten, ten_out, 4, shp_out, 3,
                                             &orank, &otot));
  ASSERT_EQ(FORTRAN_SERDE_OK, fortran_serde_json_to_tensor_f64(
                                  hten, ten_out, 8, shp_out, 3, &orank, &otot));
  ASSERT_EQ(3, orank);
  ASSERT_EQ(8, otot);
  ASSERT_EQ(8.0, ten_out[7]);
  ASSERT_EQ(FORTRAN_SERDE_OK, fortran_serde_json_free(hten));

  ASSERT_EQ(FORTRAN_SERDE_OK, fortran_serde_json_new_array(&harr));
  ASSERT_EQ(FORTRAN_SERDE_ERROR_TYPE_MISMATCH,
            fortran_serde_json_to_tensor_f64(harr, ten_out, 8, shp_out, 3,
                                             &orank, &otot));
  ASSERT_EQ(FORTRAN_SERDE_OK, fortran_serde_json_free(harr));

  ASSERT_EQ(FORTRAN_SERDE_ERROR_TYPE_MISMATCH,
            fortran_serde_json_to_tensor_f64(hobj, ten_out, 8, shp_out, 3,
                                             &orank, &otot));

  ASSERT_EQ(FORTRAN_SERDE_OK,
            fortran_serde_json_parse_str("{\"shape\":[2]}", 13u, &hten));
  ASSERT_EQ(FORTRAN_SERDE_ERROR_TYPE_MISMATCH,
            fortran_serde_json_to_tensor_f64(hten, ten_out, 8, shp_out, 3,
                                             &orank, &otot));
  ASSERT_EQ(FORTRAN_SERDE_OK, fortran_serde_json_free(hten));

  ASSERT_EQ(FORTRAN_SERDE_OK, fortran_serde_json_parse_str(
                                  "{\"shape\":[],\"data\":[]}", 22u, &hten));
  ASSERT_EQ(FORTRAN_SERDE_ERROR_DESCRIPTOR_RANK,
            fortran_serde_json_to_tensor_f64(hten, ten_out, 8, shp_out, 3,
                                             &orank, &otot));
  ASSERT_EQ(FORTRAN_SERDE_OK, fortran_serde_json_free(hten));

  ASSERT_EQ(FORTRAN_SERDE_OK,
            fortran_serde_json_parse_str(
                "{\"shape\":[1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1],\"data\":[1]}",
                54u, &hten));
  ASSERT_EQ(FORTRAN_SERDE_ERROR_DESCRIPTOR_RANK,
            fortran_serde_json_to_tensor_f64(hten, ten_out, 8, shp_out, 20,
                                             &orank, &otot));
  ASSERT_EQ(FORTRAN_SERDE_OK, fortran_serde_json_free(hten));

  ASSERT_EQ(FORTRAN_SERDE_OK,
            fortran_serde_json_parse_str("{\"shape\":[\"x\"],\"data\":[]}", 25u,
                                         &hten));
  ASSERT_EQ(FORTRAN_SERDE_ERROR_TYPE_MISMATCH,
            fortran_serde_json_to_tensor_f64(hten, ten_out, 8, shp_out, 3,
                                             &orank, &otot));
  ASSERT_EQ(FORTRAN_SERDE_OK, fortran_serde_json_free(hten));

  ASSERT_EQ(FORTRAN_SERDE_OK, fortran_serde_json_parse_str(
                                  "{\"shape\":[-1],\"data\":[]}", 24u, &hten));
  ASSERT_EQ(FORTRAN_SERDE_ERROR_TYPE_MISMATCH,
            fortran_serde_json_to_tensor_f64(hten, ten_out, 8, shp_out, 3,
                                             &orank, &otot));
  ASSERT_EQ(FORTRAN_SERDE_OK, fortran_serde_json_free(hten));

  ASSERT_EQ(FORTRAN_SERDE_OK,
            fortran_serde_json_parse_str("{\"shape\":[2],\"data\":[1.0]}", 26u,
                                         &hten));
  ASSERT_EQ(FORTRAN_SERDE_ERROR_COLUMN_MISMATCH,
            fortran_serde_json_to_tensor_f64(hten, ten_out, 8, shp_out, 3,
                                             &orank, &otot));
  ASSERT_EQ(FORTRAN_SERDE_OK, fortran_serde_json_free(hten));

  ASSERT_EQ(FORTRAN_SERDE_OK,
            fortran_serde_json_parse_str(
                "{\"shape\":[2],\"data\":[1.0,\"bad\"]}", 33u, &hten));
  ASSERT_EQ(FORTRAN_SERDE_ERROR_TYPE_MISMATCH,
            fortran_serde_json_to_tensor_f64(hten, ten_out, 8, shp_out, 3,
                                             &orank, &otot));
  ASSERT_EQ(FORTRAN_SERDE_OK, fortran_serde_json_free(hten));

  ASSERT_EQ(FORTRAN_SERDE_OK, fortran_serde_json_free(hobj));
  PASS();
}

/**
 * @brief Pillar 1 JSON test suite registration.
 */
SUITE(pillar1_json_suite) {
  RUN_TEST(test_json_parse_all_paths_and_oom);
  RUN_TEST(test_json_dom_scalars_bounds_and_oom);
  RUN_TEST(test_json_dom_containers_and_raw_handoff);
  RUN_TEST(test_json_rfc_serializers_pointers_patches_and_schema);
  RUN_TEST(test_json_scientific_vec_matrix_and_tensor);
}

/** @brief Instantiates Greatest test runner global state definitions. */
GREATEST_MAIN_DEFS();

/**
 * @brief Entry point for Pillar 1 JSON unit test executable.
 *
 * @param[in] argc Command-line argument count.
 * @param[in] argv Command-line argument vector.
 * @return `0` when all tests pass, non-zero otherwise.
 */
int main(int argc, char **argv) {
  GREATEST_MAIN_BEGIN();
  RUN_SUITE(pillar1_json_suite);
  GREATEST_MAIN_END();
}
