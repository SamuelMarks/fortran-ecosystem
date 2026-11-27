/**
 * @file test_pillar3_enum_str.c
 * @brief Phase 9.1 ISO C89 unit suite for Pillar 3 (To/Fro Enum & Str):
 * `rename_all` case rules, explicit wire overrides, multiple aliases,
 * case-insensitive matching, `skip`, `@serde(other)` fallback, `A1` & `A4`
 * Hollerith codecs, vectorized array conversion, JSON string/int modes,
 * OpenAPI `enum` schema generation, negative boundaries, and OOM sweeps.
 */

/* clang-format off */
#include "fortran_serde_ffi.h"
#include "c_cdd/memory.h"
#include "c89stringutils_string_extras.h"
#include "greatest.h"
#include <stdio.h>
#include <string.h>
/* clang-format on */

TEST test_enum_reflect_oom_first(void) {
  fortran_serde_i32_t henum = 0;

  ASSERT_EQ(FORTRAN_SERDE_OK, fortran_serde_alloc_init());
  ASSERT_EQ(FORTRAN_SERDE_OK, fortran_serde_handles_reset_all());
  ASSERT_EQ(FORTRAN_SERDE_OK, fortran_serde_enum_registry_clear());

  /* Trigger cdd_reflect_register_enum OOM when registry capacity is 0 */
  ASSERT_EQ(FORTRAN_SERDE_OK,
            fortran_serde_enum_create("EmptyEnum", 9u, FORTRAN_SERDE_CASE_NONE,
                                      0, &henum));
  g_cdd_alloc_fail = 1;
  ASSERT_EQ(FORTRAN_SERDE_ERROR_MEMORY, fortran_serde_enum_register(henum));
  g_cdd_alloc_fail = 0;

  /* Register 0-variant enum, then free without wire_cache */
  ASSERT_EQ(FORTRAN_SERDE_OK, fortran_serde_enum_register(henum));
  ASSERT_EQ(FORTRAN_SERDE_OK, fortran_serde_enum_free(henum));
  PASS();
}

TEST test_enum_str_aliases_fallback_hollerith_vec_json_schema(void) {
  fortran_serde_i32_t henum = 0, found = 0, hj = 0, hsch = 0;
  fortran_serde_i32_t v1 = 0, v2 = 0, v3 = 0, v4 = 0, parsed = 0;
  fortran_serde_i32_t vcnt = 0, skipped = 0;
  const char *wptr = NULL;
  fortran_serde_u32_t wlen = 0u, olen = 0u;
  char fbuf[32];
  char tiny[2];
  fortran_serde_i32_t a1[16];
  fortran_serde_i32_t a4[8];
  fortran_serde_i32_t codes_in[3] = {1, 2, 1};
  fortran_serde_i32_t codes_out[3] = {0, 0, 0};
  char str_arr[3 * 16];

  ASSERT_EQ(FORTRAN_SERDE_OK, fortran_serde_alloc_init());

  ASSERT_EQ(FORTRAN_SERDE_OK,
            fortran_serde_enum_create("OrderState", 10u,
                                      FORTRAN_SERDE_CASE_SCREAMING_SNAKECASE, 1,
                                      &henum));
  /* 1: awaiting_payment -> AWAITING_PAYMENT */
  ASSERT_EQ(FORTRAN_SERDE_OK,
            fortran_serde_enum_add_variant(henum, "awaiting_payment", 16u, 1,
                                           NULL, 0u, 0, &v1));
  ASSERT_EQ(FORTRAN_SERDE_OK,
            fortran_serde_enum_add_alias(henum, v1, "pending", 7u));
  ASSERT_EQ(FORTRAN_SERDE_OK,
            fortran_serde_enum_add_alias(henum, v1, "unpaid", 6u));

  /* 2: explicit wire override "shipped-now" */
  ASSERT_EQ(FORTRAN_SERDE_OK,
            fortran_serde_enum_add_variant(henum, "in_transit", 10u, 2,
                                           "shipped-now", 11u, 0, &v2));

  /* 3: skipped internal variant */
  ASSERT_EQ(FORTRAN_SERDE_OK,
            fortran_serde_enum_add_variant(henum, "internal_debug", 14u, 99,
                                           NULL, 0u, 1, &v3));

  /* 4: @serde(other) catch-all variant */
  ASSERT_EQ(FORTRAN_SERDE_OK,
            fortran_serde_enum_add_variant(henum, "unknown_state", 13u, -1,
                                           NULL, 0u, 0, &v4));

  /* Registry + variant_info */
  ASSERT_EQ(FORTRAN_SERDE_OK, fortran_serde_enum_register(henum));
  ASSERT_EQ(FORTRAN_SERDE_OK,
            fortran_serde_enum_find_by_name("OrderState", 10u, &found));
  ASSERT_EQ(FORTRAN_SERDE_OK, fortran_serde_handle_release(found));
  ASSERT_EQ(FORTRAN_SERDE_OK,
            fortran_serde_enum_variant_info(henum, v3, &vcnt, &parsed, &wptr,
                                            &wlen, &skipped));
  ASSERT_EQ(4, vcnt);
  ASSERT_EQ(99, parsed);
  ASSERT_EQ(1, skipped);

  /* Exact wire, alias, case-insensitive wire/member/alias, prefix mismatches */
  ASSERT_EQ(FORTRAN_SERDE_OK,
            fortran_serde_enum_to_str(henum, 1, fbuf, sizeof(fbuf), &olen));
  ASSERT_EQ(16u, (unsigned)olen);
  ASSERT_EQ(0, memcmp(fbuf, "AWAITING_PAYMENT", 16u));
  ASSERT_EQ(FORTRAN_SERDE_ERROR_TRUNCATION,
            fortran_serde_enum_to_str(henum, 1, tiny, sizeof(tiny), &olen));
  ASSERT_EQ(FORTRAN_SERDE_ERROR_UNKNOWN_ENUM_VARIANT,
            fortran_serde_enum_to_str(henum, 99, fbuf, sizeof(fbuf), &olen));

  ASSERT_EQ(FORTRAN_SERDE_OK,
            fortran_serde_enum_from_str(henum, "unpaid   ", 9u, &parsed));
  ASSERT_EQ(1, parsed);
  ASSERT_EQ(FORTRAN_SERDE_OK,
            fortran_serde_enum_from_str(henum, "UNPAID", 6u, &parsed));
  ASSERT_EQ(1, parsed);
  ASSERT_EQ(FORTRAN_SERDE_OK,
            fortran_serde_enum_from_str(henum, "SHIPPED-NOW", 11u, &parsed));
  ASSERT_EQ(2, parsed);
  ASSERT_EQ(FORTRAN_SERDE_OK,
            fortran_serde_enum_from_str(henum, "IN_TRANSIT", 10u, &parsed));
  ASSERT_EQ(2, parsed);
  ASSERT_EQ(FORTRAN_SERDE_ERROR_UNKNOWN_ENUM_VARIANT,
            fortran_serde_enum_from_str(henum, "ship", 4u, &parsed));
  ASSERT_EQ(
      FORTRAN_SERDE_ERROR_UNKNOWN_ENUM_VARIANT,
      fortran_serde_enum_from_str(henum, "shipped-now-extra", 17u, &parsed));

  /* Without fallback -> UNKNOWN_ENUM_VARIANT; skipped fallback -> UNKNOWN;
   * valid -> -1 */
  ASSERT_EQ(FORTRAN_SERDE_ERROR_UNKNOWN_ENUM_VARIANT,
            fortran_serde_enum_from_str(henum, "future_v2", 9u, &parsed));
  ASSERT_EQ(FORTRAN_SERDE_OK, fortran_serde_enum_set_other_fallback(henum, v3));
  ASSERT_EQ(FORTRAN_SERDE_ERROR_UNKNOWN_ENUM_VARIANT,
            fortran_serde_enum_from_str(henum, "future_v2", 9u, &parsed));
  ASSERT_EQ(FORTRAN_SERDE_OK, fortran_serde_enum_set_other_fallback(henum, 0));
  ASSERT_EQ(FORTRAN_SERDE_ERROR_UNKNOWN_ENUM_VARIANT,
            fortran_serde_enum_from_str(henum, "future_v2", 9u, &parsed));
  ASSERT_EQ(FORTRAN_SERDE_OK, fortran_serde_enum_set_other_fallback(henum, v4));
  ASSERT_EQ(FORTRAN_SERDE_OK,
            fortran_serde_enum_from_str(henum, "future_v2", 9u, &parsed));
  ASSERT_EQ(-1, parsed);

  /* Unpacked A1 & packed A4 Hollerith roundtrips */
  ASSERT_EQ(FORTRAN_SERDE_OK,
            fortran_serde_enum_to_a1(henum, 2, a1, 16u, &olen));
  ASSERT_EQ(11u, (unsigned)olen);
  ASSERT_EQ(FORTRAN_SERDE_OK,
            fortran_serde_enum_from_a1(henum, a1, 16u, &parsed));
  ASSERT_EQ(2, parsed);

  ASSERT_EQ(FORTRAN_SERDE_OK,
            fortran_serde_enum_to_a4(henum, 2, a4, 16u, &olen));
  ASSERT_EQ(FORTRAN_SERDE_OK,
            fortran_serde_enum_from_a4(henum, a4, 16u, &parsed));
  ASSERT_EQ(2, parsed);

  /* Vectorized batch conversion */
  ASSERT_EQ(FORTRAN_SERDE_OK, fortran_serde_enum_vec_to_str_arr(
                                  henum, codes_in, 3, str_arr, 16u));
  ASSERT_EQ(FORTRAN_SERDE_OK, fortran_serde_enum_vec_from_str_arr(
                                  henum, str_arr, 16u, 3, codes_out));
  ASSERT_EQ(1, codes_out[0]);
  ASSERT_EQ(2, codes_out[1]);
  ASSERT_EQ(1, codes_out[2]);

  /* JSON string & integer modes + OpenAPI schema */
  ASSERT_EQ(FORTRAN_SERDE_OK, fortran_serde_enum_to_json_val(henum, 2, 0, &hj));
  ASSERT_EQ(FORTRAN_SERDE_OK,
            fortran_serde_enum_from_json_val(henum, hj, 0, &parsed));
  ASSERT_EQ(2, parsed);
  ASSERT_EQ(FORTRAN_SERDE_OK, fortran_serde_json_free(hj));

  ASSERT_EQ(FORTRAN_SERDE_OK, fortran_serde_enum_to_json_val(henum, 2, 1, &hj));
  ASSERT_EQ(FORTRAN_SERDE_ERROR_TYPE_MISMATCH,
            fortran_serde_enum_from_json_val(henum, hj, 0, &parsed));
  ASSERT_EQ(FORTRAN_SERDE_OK,
            fortran_serde_enum_from_json_val(henum, hj, 1, &parsed));
  ASSERT_EQ(2, parsed);
  ASSERT_EQ(FORTRAN_SERDE_OK, fortran_serde_json_free(hj));

  ASSERT_EQ(FORTRAN_SERDE_OK,
            fortran_serde_enum_to_json_schema(henum, 0, &hsch));
  ASSERT_EQ(FORTRAN_SERDE_OK, fortran_serde_enum_to_json_val(henum, 1, 0, &hj));
  ASSERT_EQ(FORTRAN_SERDE_OK, fortran_serde_json_schema_validate(hsch, hj));
  ASSERT_EQ(FORTRAN_SERDE_OK, fortran_serde_json_free(hj));
  ASSERT_EQ(FORTRAN_SERDE_OK, fortran_serde_json_free(hsch));

  ASSERT_EQ(FORTRAN_SERDE_OK,
            fortran_serde_enum_to_json_schema(henum, 1, &hsch));
  ASSERT_EQ(FORTRAN_SERDE_OK, fortran_serde_json_free(hsch));

  ASSERT_EQ(FORTRAN_SERDE_OK, fortran_serde_enum_registry_clear());
  ASSERT_EQ(FORTRAN_SERDE_OK, fortran_serde_enum_free(henum));
  PASS();
}

TEST test_enum_errors_boundaries_and_oom(void) {
  fortran_serde_i32_t henum = 0, henum2 = 0, found = 0, hj = 0, hsch = 0;
  fortran_serde_i32_t reg_handles[66];
  fortran_serde_i32_t slot_fill[FORTRAN_SERDE_HANDLE_CAP];
  int dummy_slots[FORTRAN_SERDE_HANDLE_CAP];
  fortran_serde_i32_t v1 = 0, v2 = 0, parsed = 0, vcnt = 0;
  const char *wptr = NULL;
  fortran_serde_u32_t wlen = 0u, olen = 0u;
  fortran_serde_i32_t a1[8];
  fortran_serde_i32_t a4[4];
  fortran_serde_i32_t bad_codes[2] = {1, 999};
  fortran_serde_i32_t out_codes[2] = {0, 0};
  char str_arr[2 * 8];
  char name_buf[32];
  int i;
  int k;

  ASSERT_EQ(FORTRAN_SERDE_OK, fortran_serde_alloc_init());
  ASSERT_EQ(FORTRAN_SERDE_OK, fortran_serde_handles_reset_all());
  ASSERT_EQ(FORTRAN_SERDE_OK, fortran_serde_enum_registry_clear());

  /* enum_create validation & OOM & handle table exhaustion */
  ASSERT_EQ(
      FORTRAN_SERDE_ERROR_NULL_POINTER,
      fortran_serde_enum_create("E", 1u, FORTRAN_SERDE_CASE_NONE, 0, NULL));
  ASSERT_EQ(
      FORTRAN_SERDE_ERROR_NULL_POINTER,
      fortran_serde_enum_create(NULL, 3u, FORTRAN_SERDE_CASE_NONE, 0, &henum));
  ASSERT_EQ(
      FORTRAN_SERDE_ERROR_INVALID_ARGUMENT,
      fortran_serde_enum_create(NULL, 0u, FORTRAN_SERDE_CASE_NONE, 0, &henum));
  ASSERT_EQ(
      FORTRAN_SERDE_ERROR_INVALID_ARGUMENT,
      fortran_serde_enum_create("   ", 3u, FORTRAN_SERDE_CASE_NONE, 0, &henum));
  ASSERT_EQ(FORTRAN_SERDE_ERROR_INVALID_ARGUMENT,
            fortran_serde_enum_create("E", 1u, (fortran_serde_case_rule_t)(-1),
                                      0, &henum));
  ASSERT_EQ(FORTRAN_SERDE_ERROR_INVALID_ARGUMENT,
            fortran_serde_enum_create("E", 1u, (fortran_serde_case_rule_t)99, 0,
                                      &henum));

  g_cdd_alloc_fail = 1;
  ASSERT_EQ(
      FORTRAN_SERDE_ERROR_MEMORY,
      fortran_serde_enum_create("E", 1u, FORTRAN_SERDE_CASE_NONE, 0, &henum));
  g_cdd_alloc_fail = 0;

  for (k = 1; k <= 2; k++) {
    ASSERT_EQ(FORTRAN_SERDE_OK, fortran_serde_fault_inject_after(k));
    ASSERT_EQ(FORTRAN_SERDE_ERROR_MEMORY,
              fortran_serde_enum_create("EnumOom", 7u, FORTRAN_SERDE_CASE_NONE,
                                        0, &henum));
    ASSERT_EQ(FORTRAN_SERDE_OK, fortran_serde_fault_inject_after(-1));
  }
  ASSERT_EQ(FORTRAN_SERDE_OK, fortran_serde_alloc_init());

  for (i = 0; i < FORTRAN_SERDE_HANDLE_CAP; i++) {
    dummy_slots[i] = i;
    ASSERT_EQ(FORTRAN_SERDE_OK,
              fortran_serde_handle_register(&dummy_slots[i],
                                            FORTRAN_SERDE_HTAG_JSON_VAL, 0,
                                            NULL, &slot_fill[i]));
  }
  ASSERT_EQ(FORTRAN_SERDE_ERROR_HANDLE_TABLE_FULL,
            fortran_serde_enum_create("FullTbl", 7u, FORTRAN_SERDE_CASE_NONE, 0,
                                      &henum));
  ASSERT_EQ(FORTRAN_SERDE_OK, fortran_serde_handles_reset_all());

  ASSERT_EQ(FORTRAN_SERDE_ERROR_INVALID_HANDLE, fortran_serde_enum_free(0));

  /* Case-sensitive enum (case_insensitive = 0) with no aliases initially */
  ASSERT_EQ(FORTRAN_SERDE_OK,
            fortran_serde_enum_create("StrictColor", 11u,
                                      FORTRAN_SERDE_CASE_LOWERCASE, 0, &henum));
  ASSERT_EQ(FORTRAN_SERDE_ERROR_INVALID_HANDLE,
            fortran_serde_enum_add_variant(0, "Red", 3u, 1, NULL, 0u, 0, &v1));
  ASSERT_EQ(
      FORTRAN_SERDE_ERROR_NULL_POINTER,
      fortran_serde_enum_add_variant(henum, NULL, 3u, 1, NULL, 0u, 0, &v1));
  ASSERT_EQ(
      FORTRAN_SERDE_ERROR_INVALID_ARGUMENT,
      fortran_serde_enum_add_variant(henum, "   ", 3u, 1, NULL, 0u, 0, &v1));

  /* add_variant OOM sweep on initial capacity (k = 1..5 with explicit wire) */
  for (k = 1; k <= 5; k++) {
    ASSERT_EQ(FORTRAN_SERDE_OK, fortran_serde_fault_inject_after(k));
    ASSERT_EQ(FORTRAN_SERDE_ERROR_MEMORY,
              fortran_serde_enum_add_variant(henum, "Red", 3u, 1, "red_wire",
                                             8u, 0, &v1));
    ASSERT_EQ(FORTRAN_SERDE_OK, fortran_serde_fault_inject_after(-1));
  }
  ASSERT_EQ(FORTRAN_SERDE_OK, fortran_serde_alloc_init());

  g_cdd_strdup_fail = 1;
  ASSERT_EQ(
      FORTRAN_SERDE_ERROR_MEMORY,
      fortran_serde_enum_add_variant(henum, "Red", 3u, 1, NULL, 0u, 0, &v1));
  g_cdd_strdup_fail = 0;

  /* Explicit wire NULL with wire_len > 0, and blank explicit wire "   " */
  ASSERT_EQ(FORTRAN_SERDE_OK, fortran_serde_enum_add_variant(
                                  henum, "Red", 3u, 1, NULL, 4u, 0, NULL));
  ASSERT_EQ(FORTRAN_SERDE_OK, fortran_serde_enum_add_variant(
                                  henum, "Green", 5u, 2, "   ", 3u, 1, &v2));
  /* Grow past 8 variants to cover val_cap * 2u doubling */
  for (i = 3; i <= 10; i++) {
    c89stringutils_snprintf(name_buf, sizeof(name_buf), "Var%d", i);
    ASSERT_EQ(FORTRAN_SERDE_OK,
              fortran_serde_enum_add_variant(
                  henum, name_buf, (fortran_serde_u32_t)strlen(name_buf), i,
                  NULL, 0u, 0, NULL));
  }

  /* Register enum with no aliases (serde_aliases == NULL, n_serde_aliases ==
   * NULL) */
  ASSERT_EQ(FORTRAN_SERDE_ERROR_INVALID_HANDLE, fortran_serde_enum_register(0));
  ASSERT_EQ(FORTRAN_SERDE_OK, fortran_serde_fault_inject_after(1));
  ASSERT_EQ(FORTRAN_SERDE_ERROR_MEMORY, fortran_serde_enum_register(henum));
  ASSERT_EQ(FORTRAN_SERDE_OK, fortran_serde_fault_inject_after(-1));
  ASSERT_EQ(FORTRAN_SERDE_OK, fortran_serde_alloc_init());
  ASSERT_EQ(FORTRAN_SERDE_OK, fortran_serde_enum_register(henum));
  /* Re-register existing name in g_enum_reg */
  ASSERT_EQ(FORTRAN_SERDE_OK, fortran_serde_enum_register(henum));

  /* Case-sensitive mismatch + partial alias allocation failure */
  ASSERT_EQ(FORTRAN_SERDE_ERROR_UNKNOWN_ENUM_VARIANT,
            fortran_serde_enum_from_str(henum, "RED", 3u, &parsed));
  g_cdd_alloc_fail = 2;
  ASSERT_EQ(FORTRAN_SERDE_ERROR_MEMORY,
            fortran_serde_enum_add_alias(henum, 1, " crimson ", 9u));
  g_cdd_alloc_fail = 0;
  ASSERT_EQ(FORTRAN_SERDE_ERROR_UNKNOWN_ENUM_VARIANT,
            fortran_serde_enum_from_str(henum, "RED", 3u, &parsed));

  /* Second CI enum with no aliases to hit CI path when serde_aliases == NULL */
  ASSERT_EQ(FORTRAN_SERDE_OK,
            fortran_serde_enum_create("CiNoAlias", 9u, FORTRAN_SERDE_CASE_NONE,
                                      1, &henum2));
  ASSERT_EQ(FORTRAN_SERDE_OK, fortran_serde_enum_add_variant(
                                  henum2, "Alpha", 5u, 10, NULL, 0u, 0, &v1));
  ASSERT_EQ(FORTRAN_SERDE_OK, fortran_serde_enum_register(henum2));
  ASSERT_EQ(FORTRAN_SERDE_ERROR_UNKNOWN_ENUM_VARIANT,
            fortran_serde_enum_from_str(henum2, "Beta", 4u, &parsed));

  /* find_by_name errors, second-slot lookup, and active registry dtor removal
   */
  ASSERT_EQ(FORTRAN_SERDE_ERROR_NULL_POINTER,
            fortran_serde_enum_find_by_name("CiNoAlias", 9u, NULL));
  ASSERT_EQ(FORTRAN_SERDE_ERROR_NULL_POINTER,
            fortran_serde_enum_find_by_name(NULL, 4u, &found));
  ASSERT_EQ(FORTRAN_SERDE_OK,
            fortran_serde_enum_find_by_name("CiNoAlias", 9u, &found));
  ASSERT_EQ(FORTRAN_SERDE_OK, fortran_serde_handle_release(found));
  ASSERT_EQ(FORTRAN_SERDE_ERROR_NOT_FOUND,
            fortran_serde_enum_find_by_name("DoesNotExist", 12u, &found));
  /* Free henum2 while registered (index 1 in g_enum_reg -> exercises loop &
   * swap) */
  ASSERT_EQ(FORTRAN_SERDE_OK, fortran_serde_enum_free(henum2));

  /* add_alias & set_other_fallback & variant_info validation */
  ASSERT_EQ(FORTRAN_SERDE_ERROR_INVALID_HANDLE,
            fortran_serde_enum_add_alias(0, 1, "x", 1u));
  ASSERT_EQ(FORTRAN_SERDE_ERROR_OUT_OF_RANGE,
            fortran_serde_enum_add_alias(henum, 0, "x", 1u));
  ASSERT_EQ(FORTRAN_SERDE_ERROR_OUT_OF_RANGE,
            fortran_serde_enum_add_alias(henum, 99, "x", 1u));
  ASSERT_EQ(FORTRAN_SERDE_ERROR_NULL_POINTER,
            fortran_serde_enum_add_alias(henum, 1, NULL, 2u));
  ASSERT_EQ(FORTRAN_SERDE_ERROR_INVALID_ARGUMENT,
            fortran_serde_enum_add_alias(henum, 1, "   ", 3u));

  ASSERT_EQ(FORTRAN_SERDE_ERROR_INVALID_HANDLE,
            fortran_serde_enum_set_other_fallback(0, 1));
  ASSERT_EQ(FORTRAN_SERDE_ERROR_OUT_OF_RANGE,
            fortran_serde_enum_set_other_fallback(henum, -1));
  ASSERT_EQ(FORTRAN_SERDE_ERROR_OUT_OF_RANGE,
            fortran_serde_enum_set_other_fallback(henum, 99));

  ASSERT_EQ(
      FORTRAN_SERDE_ERROR_INVALID_HANDLE,
      fortran_serde_enum_variant_info(0, 0, &vcnt, NULL, NULL, NULL, NULL));
  ASSERT_EQ(FORTRAN_SERDE_OK, fortran_serde_enum_variant_info(
                                  henum, 0, &vcnt, NULL, NULL, NULL, NULL));
  ASSERT_EQ(10, vcnt);
  ASSERT_EQ(FORTRAN_SERDE_OK, fortran_serde_enum_variant_info(
                                  henum, 0, NULL, NULL, NULL, NULL, NULL));
  ASSERT_EQ(
      FORTRAN_SERDE_ERROR_OUT_OF_RANGE,
      fortran_serde_enum_variant_info(henum, -1, NULL, NULL, NULL, NULL, NULL));
  ASSERT_EQ(
      FORTRAN_SERDE_ERROR_OUT_OF_RANGE,
      fortran_serde_enum_variant_info(henum, 99, NULL, NULL, NULL, NULL, NULL));
  ASSERT_EQ(FORTRAN_SERDE_OK, fortran_serde_enum_variant_info(
                                  henum, 1, NULL, NULL, NULL, NULL, NULL));

  /* Codec negative & error branches */
  ASSERT_EQ(FORTRAN_SERDE_ERROR_NULL_POINTER,
            fortran_serde_enum_to_str_ptr(henum, 1, NULL, &wlen));
  ASSERT_EQ(FORTRAN_SERDE_ERROR_NULL_POINTER,
            fortran_serde_enum_to_str_ptr(henum, 1, &wptr, NULL));
  ASSERT_EQ(FORTRAN_SERDE_ERROR_INVALID_HANDLE,
            fortran_serde_enum_to_str_ptr(0, 1, &wptr, &wlen));

  ASSERT_EQ(FORTRAN_SERDE_ERROR_NULL_POINTER,
            fortran_serde_enum_from_str(henum, "red", 3u, NULL));
  ASSERT_EQ(FORTRAN_SERDE_ERROR_INVALID_HANDLE,
            fortran_serde_enum_from_str(0, "red", 3u, &parsed));
  ASSERT_EQ(FORTRAN_SERDE_ERROR_NULL_POINTER,
            fortran_serde_enum_from_str(henum, NULL, 3u, &parsed));

  ASSERT_EQ(FORTRAN_SERDE_ERROR_INVALID_HANDLE,
            fortran_serde_enum_to_a1(0, 1, a1, 8u, &olen));
  ASSERT_EQ(FORTRAN_SERDE_ERROR_NULL_POINTER,
            fortran_serde_enum_from_a1(henum, a1, 4u, NULL));
  ASSERT_EQ(FORTRAN_SERDE_ERROR_INVALID_HANDLE,
            fortran_serde_enum_from_a1(0, a1, 4u, &parsed));
  a1[0] = 999;
  ASSERT_EQ(FORTRAN_SERDE_ERROR_HOLLERITH_DECODE,
            fortran_serde_enum_from_a1(henum, a1, 1u, &parsed));

  ASSERT_EQ(FORTRAN_SERDE_ERROR_INVALID_HANDLE,
            fortran_serde_enum_to_a4(0, 1, a4, 8u, &olen));
  ASSERT_EQ(FORTRAN_SERDE_ERROR_NULL_POINTER,
            fortran_serde_enum_from_a4(henum, a4, 4u, NULL));
  ASSERT_EQ(FORTRAN_SERDE_ERROR_INVALID_HANDLE,
            fortran_serde_enum_from_a4(0, a4, 4u, &parsed));
  ASSERT_EQ(FORTRAN_SERDE_ERROR_NULL_POINTER,
            fortran_serde_enum_from_a4(henum, NULL, 4u, &parsed));

  /* Vectorized batch validation & mid-array errors */
  ASSERT_EQ(
      FORTRAN_SERDE_ERROR_INVALID_ARGUMENT,
      fortran_serde_enum_vec_to_str_arr(henum, bad_codes, -1, str_arr, 8u));
  ASSERT_EQ(
      FORTRAN_SERDE_ERROR_INVALID_ARGUMENT,
      fortran_serde_enum_vec_to_str_arr(henum, bad_codes, 1, str_arr, 0u));
  ASSERT_EQ(FORTRAN_SERDE_OK,
            fortran_serde_enum_vec_to_str_arr(henum, NULL, 0, NULL, 8u));
  ASSERT_EQ(FORTRAN_SERDE_ERROR_NULL_POINTER,
            fortran_serde_enum_vec_to_str_arr(henum, NULL, 1, str_arr, 8u));
  ASSERT_EQ(FORTRAN_SERDE_ERROR_NULL_POINTER,
            fortran_serde_enum_vec_to_str_arr(henum, bad_codes, 1, NULL, 8u));
  ASSERT_EQ(
      FORTRAN_SERDE_ERROR_UNKNOWN_ENUM_VARIANT,
      fortran_serde_enum_vec_to_str_arr(henum, bad_codes, 2, str_arr, 8u));

  ASSERT_EQ(
      FORTRAN_SERDE_ERROR_INVALID_ARGUMENT,
      fortran_serde_enum_vec_from_str_arr(henum, str_arr, 8u, -1, out_codes));
  ASSERT_EQ(
      FORTRAN_SERDE_ERROR_INVALID_ARGUMENT,
      fortran_serde_enum_vec_from_str_arr(henum, str_arr, 0u, 1, out_codes));
  ASSERT_EQ(FORTRAN_SERDE_OK,
            fortran_serde_enum_vec_from_str_arr(henum, NULL, 8u, 0, NULL));
  ASSERT_EQ(FORTRAN_SERDE_ERROR_NULL_POINTER,
            fortran_serde_enum_vec_from_str_arr(henum, NULL, 8u, 1, out_codes));
  ASSERT_EQ(FORTRAN_SERDE_ERROR_NULL_POINTER,
            fortran_serde_enum_vec_from_str_arr(henum, str_arr, 8u, 1, NULL));
  memcpy(str_arr, "red     bad_val ", 16u);
  ASSERT_EQ(
      FORTRAN_SERDE_ERROR_UNKNOWN_ENUM_VARIANT,
      fortran_serde_enum_vec_from_str_arr(henum, str_arr, 8u, 2, out_codes));

  /* JSON value & schema negative + OOM sweep */
  ASSERT_EQ(FORTRAN_SERDE_ERROR_NULL_POINTER,
            fortran_serde_enum_to_json_val(henum, 1, 0, NULL));
  ASSERT_EQ(FORTRAN_SERDE_ERROR_INVALID_HANDLE,
            fortran_serde_enum_to_json_val(0, 1, 0, &hj));

  ASSERT_EQ(FORTRAN_SERDE_ERROR_NULL_POINTER,
            fortran_serde_enum_from_json_val(henum, 1, 1, NULL));
  ASSERT_EQ(FORTRAN_SERDE_ERROR_INVALID_HANDLE,
            fortran_serde_enum_from_json_val(0, 1, 1, &parsed));
  ASSERT_EQ(FORTRAN_SERDE_ERROR_INVALID_HANDLE,
            fortran_serde_enum_from_json_val(henum, 0, 1, &parsed));

  ASSERT_EQ(FORTRAN_SERDE_OK, fortran_serde_json_new_null(&hj));
  ASSERT_EQ(FORTRAN_SERDE_ERROR_TYPE_MISMATCH,
            fortran_serde_enum_from_json_val(henum, hj, 1, &parsed));
  ASSERT_EQ(FORTRAN_SERDE_OK, fortran_serde_json_free(hj));

  ASSERT_EQ(FORTRAN_SERDE_OK, fortran_serde_json_new_f64(1.0e30, &hj));
  ASSERT(fortran_serde_enum_from_json_val(henum, hj, 1, &parsed) !=
         FORTRAN_SERDE_OK);
  ASSERT_EQ(FORTRAN_SERDE_OK, fortran_serde_json_free(hj));

  /* Unmatched integer in JSONNumber: no fallback, skipped fallback (v2=2),
   * valid fallback */
  ASSERT_EQ(FORTRAN_SERDE_OK, fortran_serde_json_new_i32(777, &hj));
  ASSERT_EQ(FORTRAN_SERDE_ERROR_UNKNOWN_ENUM_VARIANT,
            fortran_serde_enum_from_json_val(henum, hj, 1, &parsed));
  ASSERT_EQ(FORTRAN_SERDE_OK, fortran_serde_enum_set_other_fallback(henum, v2));
  ASSERT_EQ(FORTRAN_SERDE_ERROR_UNKNOWN_ENUM_VARIANT,
            fortran_serde_enum_from_json_val(henum, hj, 1, &parsed));
  ASSERT_EQ(FORTRAN_SERDE_OK, fortran_serde_enum_set_other_fallback(henum, 1));
  ASSERT_EQ(FORTRAN_SERDE_OK,
            fortran_serde_enum_from_json_val(henum, hj, 1, &parsed));
  ASSERT_EQ(1, parsed);
  ASSERT_EQ(FORTRAN_SERDE_OK, fortran_serde_json_free(hj));

  ASSERT_EQ(FORTRAN_SERDE_ERROR_NULL_POINTER,
            fortran_serde_enum_to_json_schema(henum, 0, NULL));
  ASSERT_EQ(FORTRAN_SERDE_ERROR_INVALID_HANDLE,
            fortran_serde_enum_to_json_schema(0, 0, &hsch));

  for (k = 1; k <= 30; k++) {
    fortran_serde_error_t s_rc;
    ASSERT_EQ(FORTRAN_SERDE_OK, fortran_serde_fault_inject_after(k));
    s_rc = fortran_serde_enum_to_json_schema(henum, 0, &hsch);
    ASSERT_EQ(FORTRAN_SERDE_OK, fortran_serde_fault_inject_after(-1));
    if (s_rc == FORTRAN_SERDE_OK) {
      ASSERT_EQ(FORTRAN_SERDE_OK, fortran_serde_json_free(hsch));
      break;
    }
    ASSERT_EQ(FORTRAN_SERDE_ERROR_MEMORY, s_rc);
  }
  for (k = 1; k <= 30; k++) {
    fortran_serde_error_t s_rc;
    ASSERT_EQ(FORTRAN_SERDE_OK, fortran_serde_fault_inject_after(k));
    s_rc = fortran_serde_enum_to_json_schema(henum, 1, &hsch);
    ASSERT_EQ(FORTRAN_SERDE_OK, fortran_serde_fault_inject_after(-1));
    if (s_rc == FORTRAN_SERDE_OK) {
      ASSERT_EQ(FORTRAN_SERDE_OK, fortran_serde_json_free(hsch));
      break;
    }
    ASSERT_EQ(FORTRAN_SERDE_ERROR_MEMORY, s_rc);
  }
  ASSERT_EQ(FORTRAN_SERDE_OK, fortran_serde_alloc_init());
  ASSERT_EQ(FORTRAN_SERDE_OK, fortran_serde_enum_free(henum));

  /* Exhaust FS_MAX_ENUM_REGISTRY (64 entries) */
  ASSERT_EQ(FORTRAN_SERDE_ERROR_INVALID_HANDLE, fortran_serde_enum_register(0));
  ASSERT_EQ(FORTRAN_SERDE_OK, fortran_serde_enum_registry_clear());
  for (i = 0; i < 65; i++) {
    c89stringutils_snprintf(name_buf, sizeof(name_buf), "RegEnum_%02d", i);
    ASSERT_EQ(FORTRAN_SERDE_OK,
              fortran_serde_enum_create(
                  name_buf, (fortran_serde_u32_t)strlen(name_buf),
                  FORTRAN_SERDE_CASE_NONE, 0, &reg_handles[i]));
    if (i < 64) {
      ASSERT_EQ(FORTRAN_SERDE_OK, fortran_serde_enum_register(reg_handles[i]));
    } else {
      ASSERT_EQ(FORTRAN_SERDE_ERROR_HANDLE_TABLE_FULL,
                fortran_serde_enum_register(reg_handles[i]));
    }
  }
  for (i = 0; i < 65; i++) {
    ASSERT_EQ(FORTRAN_SERDE_OK, fortran_serde_enum_free(reg_handles[i]));
  }
  PASS();
}

TEST test_enum_all_case_rules_and_truncations(void) {
  static const struct {
    fortran_serde_case_rule_t rule;
    const char *expected;
  } cases[10] = {{FORTRAN_SERDE_CASE_NONE, "Order_Item"},
                 {FORTRAN_SERDE_CASE_LOWERCASE, "order_item"},
                 {FORTRAN_SERDE_CASE_UPPERCASE, "ORDER_ITEM"},
                 {FORTRAN_SERDE_CASE_PASCALCASE, "OrderItem"},
                 {FORTRAN_SERDE_CASE_CAMELCASE, "orderItem"},
                 {FORTRAN_SERDE_CASE_SNAKECASE, "order_item"},
                 {FORTRAN_SERDE_CASE_SCREAMING_SNAKECASE, "ORDER_ITEM"},
                 {FORTRAN_SERDE_CASE_KEBABCASE, "order-item"},
                 {FORTRAN_SERDE_CASE_SCREAMING_KEBABCASE, "ORDER-ITEM"},
                 {FORTRAN_SERDE_CASE_TRAINCASE, "Order-Item"}};
  size_t i;
  fortran_serde_i32_t henum = 0;
  fortran_serde_i32_t v1 = 0;
  fortran_serde_i32_t parsed = 0;
  const char *wptr = NULL;
  fortran_serde_u32_t wlen = 0u;
  fortran_serde_u32_t olen = 0u;
  fortran_serde_i32_t tiny_a1[2];
  fortran_serde_i32_t tiny_a4[1];
  fortran_serde_i32_t vals[1] = {42};
  char tiny_arr[3];

  ASSERT_EQ(FORTRAN_SERDE_OK, fortran_serde_alloc_init());

  for (i = 0u; i < 10u; i++) {
    ASSERT_EQ(FORTRAN_SERDE_OK, fortran_serde_enum_create(
                                    "CaseEnum", 8u, cases[i].rule, 0, &henum));
    ASSERT_EQ(FORTRAN_SERDE_OK,
              fortran_serde_enum_add_variant(henum, "Order_Item", 10u, 42, NULL,
                                             0u, 0, &v1));
    ASSERT_EQ(FORTRAN_SERDE_OK,
              fortran_serde_enum_to_str_ptr(henum, 42, &wptr, &wlen));
    ASSERT_EQ(strlen(cases[i].expected), (size_t)wlen);
    ASSERT_STR_EQ(cases[i].expected, wptr);
    ASSERT_EQ(FORTRAN_SERDE_OK, fortran_serde_enum_from_str(
                                    henum, cases[i].expected, wlen, &parsed));
    ASSERT_EQ(42, parsed);
    if (i == 0u) {
      ASSERT_EQ(FORTRAN_SERDE_ERROR_TRUNCATION,
                fortran_serde_enum_to_a1(henum, 42, tiny_a1, 2u, &olen));
      ASSERT_EQ(FORTRAN_SERDE_ERROR_TRUNCATION,
                fortran_serde_enum_to_a4(henum, 42, tiny_a4, 4u, &olen));
      ASSERT_EQ(
          FORTRAN_SERDE_ERROR_TRUNCATION,
          fortran_serde_enum_vec_to_str_arr(henum, vals, 1, tiny_arr, 3u));
    }
    ASSERT_EQ(FORTRAN_SERDE_OK, fortran_serde_enum_free(henum));
  }
  PASS();
}

SUITE(pillar3_enum_str_suite) {
  RUN_TEST(test_enum_reflect_oom_first);
  RUN_TEST(test_enum_str_aliases_fallback_hollerith_vec_json_schema);
  RUN_TEST(test_enum_errors_boundaries_and_oom);
  RUN_TEST(test_enum_all_case_rules_and_truncations);
}

GREATEST_MAIN_DEFS();

int main(int argc, char **argv) {
  GREATEST_MAIN_BEGIN();
  RUN_SUITE(pillar3_enum_str_suite);
  GREATEST_MAIN_END();
}
