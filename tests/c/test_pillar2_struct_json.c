/**
 * @file test_pillar2_struct_json.c
 * @brief Exhaustive ISO C89 unit and fault-injection suite for Pillar 2
 * (`fortran_serde_struct_meta.c`, `fortran_serde_struct_json.c`, and
 * `fortran_serde_struct_patch_form.c`): offset-based `BIND(C)` reflection,
 * slot-bound legacy/SOA records, `@serde` container & field directives,
 * `flatten`, validation constraints, Merge/JSON Patch, OpenAPI schema,
 * `x-www-form-urlencoded`, `abstract_struct` fallback, boundary guards, and
 * deterministic OOM sweeps.
 */

/* clang-format off */
#include "fortran_serde_struct_internal.h"
#include "fortran_serde_ffi.h"
#include "greatest.h"
#include <stddef.h>
#include <string.h>
/* clang-format on */

/**
 * @brief Child POD structure used for nested and flattened struct tests.
 */
typedef struct test_child_pod {
  /** @brief Numeric region code. */
  fortran_serde_i32_t region_code;
  /** @brief Fixed-length Fortran tag buffer. */
  char tag[8];
} test_child_pod_t;

/**
 * @brief Parent POD structure exercising `@serde` directives and flatten.
 */
typedef struct test_user_pod {
  /** @brief Primary user identifier. */
  fortran_serde_i32_t user_id;
  /** @brief Floating-point score. */
  double account_score;
  /** @brief 4-byte logical flag. */
  fortran_serde_i32_t is_active;
  /** @brief Enumerated role code. */
  fortran_serde_i32_t role_enum;
  /** @brief Blank-padded Fortran string. */
  char user_name[16];
  /** @brief NUL-terminated C string. */
  char c_nick[12];
  /** @brief Companion null flag for `c_nick`. */
  fortran_serde_i32_t nick_is_null;
  /** @brief Count-bounded integer array. */
  fortran_serde_i32_t scores[4];
  /** @brief Active count for `scores`. */
  fortran_serde_i32_t scores_cnt;
  /** @brief Flattened nested child struct. */
  test_child_pod_t meta_child;
} test_user_pod_t;

/**
 * @brief All-kinds POD structure exercising every `fortran_serde_field_kind_t`.
 */
typedef struct test_all_kinds_pod {
  /** @brief Signed 8-bit integer. */
  fortran_serde_i8_t v_i8;
  /** @brief Signed 16-bit integer. */
  fortran_serde_i16_t v_i16;
  /** @brief Signed 32-bit integer. */
  fortran_serde_i32_t v_i32;
  /** @brief Signed 64-bit integer. */
  fortran_serde_i64_t v_i64;
  /** @brief Signed 128-bit integer. */
  fortran_serde_i128_t v_i128;
  /** @brief 32-bit float. */
  float v_f32;
  /** @brief 64-bit double. */
  double v_f64;
  /** @brief 1-byte logical flag. */
  unsigned char v_bool1;
  /** @brief 4-byte logical flag. */
  fortran_serde_i32_t v_bool4;
  /** @brief Fixed-length Fortran string. */
  char v_fstr[8];
  /** @brief NUL-terminated C string. */
  char v_cstr[8];
  /** @brief Unpacked `A1` character array. */
  fortran_serde_i32_t v_a1[4];
  /** @brief Packed `A4` Hollerith word array. */
  fortran_serde_i32_t v_a4[2];
  /** @brief Complex128 scalar. */
  fortran_serde_complex128_t v_cplx;
  /** @brief Exact 38-digit decimal. */
  fortran_serde_decimal_t v_dec;
  /** @brief Enumerated integer value. */
  fortran_serde_i32_t v_enum;
  /** @brief Inline non-flattened child struct. */
  test_child_pod_t v_child;
  /** @brief Fixed 1D integer vector. */
  fortran_serde_i32_t v_vi32[3];
  /** @brief Fixed 1D double vector. */
  double v_vf64[3];
  /** @brief Active count for `v_vf64`. */
  fortran_serde_i32_t v_vf64_cnt;
  /** @brief Companion null flag for nullable tests. */
  fortran_serde_i32_t v_null_flag;
} test_all_kinds_pod_t;

/**
 * @brief POD structure dedicated to `skip_if`, nullable, constraint, and
 * flatten edge-case tests.
 */
typedef struct test_skip_val_pod {
  /** @brief Signed 8-bit integer. */
  fortran_serde_i8_t i8_v;
  /** @brief Signed 16-bit integer. */
  fortran_serde_i16_t i16_v;
  /** @brief Signed 32-bit integer. */
  fortran_serde_i32_t i32_v;
  /** @brief Signed 64-bit integer. */
  fortran_serde_i64_t i64_v;
  /** @brief 32-bit float. */
  float f32_v;
  /** @brief 64-bit double. */
  double f64_v;
  /** @brief 1-byte boolean. */
  unsigned char b1_v;
  /** @brief 4-byte boolean. */
  fortran_serde_i32_t b4_v;
  /** @brief Fixed Fortran string. */
  char fstr_v[8];
  /** @brief Unpacked `A1` array. */
  fortran_serde_i32_t a1_v[4];
  /** @brief Integer vector. */
  fortran_serde_i32_t vi_v[4];
  /** @brief Integer vector count. */
  fortran_serde_i32_t vi_cnt;
  /** @brief Double vector. */
  double vd_v[4];
  /** @brief Double vector count. */
  fortran_serde_i32_t vd_cnt;
  /** @brief Companion null flag. */
  fortran_serde_i32_t is_null_flag;
  /** @brief Child struct. */
  test_child_pod_t child_v;
} test_skip_val_pod_t;

/**
 * @brief Flat struct POD used for form-urlencoded and patch tests.
 */
typedef struct test_form_pod {
  /** @brief Integer ID. */
  fortran_serde_i32_t id;
  /** @brief Boolean flag. */
  fortran_serde_i32_t flag;
  /** @brief Integer-mode enum. */
  fortran_serde_i32_t e_int;
  /** @brief String-mode enum. */
  fortran_serde_i32_t e_str;
  /** @brief Companion null flag. */
  fortran_serde_i32_t opt_null;
  /** @brief Nullable string buffer. */
  char opt_str[16];
  /** @brief Long C string buffer for URL-encoding expansion. */
  char big_str[120];
} test_form_pod_t;

/**
 * @brief Resets allocator fault injection and re-arms custom allocators.
 *
 * @return `FORTRAN_SERDE_OK` on success.
 */
static FORTRAN_SERDE_NO_DISCARD fortran_serde_error_t fs_p2_reset_alloc(void) {
  fortran_serde_error_t r1 = fortran_serde_fault_inject_after(0);
  fortran_serde_error_t r2 = fortran_serde_alloc_init();
  return fortran_serde_error_keep(r1, r2);
}

/**
 * @brief Exhausts all remaining slots in the global 31-bit handle table.
 *
 * @param[out] slots Caller array storing allocated dummy handles.
 * @param[in] max_slots Capacity of `slots`.
 * @return Number of dummy handles allocated.
 */
static int fs_p2_fill_handles(fortran_serde_i32_t *slots, int max_slots) {
  int n = 0;
  while (n < max_slots) {
    fortran_serde_i32_t h = 0;
    if (fortran_serde_json_new_null(&h) != FORTRAN_SERDE_OK) {
      break;
    }
    slots[n++] = h;
  }
  return n;
}

/**
 * @brief Releases dummy handles previously allocated by `fs_p2_fill_handles`.
 *
 * @param[in] slots Array of dummy handles.
 * @param[in] n Number of handles to release.
 * @return `FORTRAN_SERDE_OK` or first error code.
 */
static FORTRAN_SERDE_NO_DISCARD fortran_serde_error_t
fs_p2_drain_handles(const fortran_serde_i32_t *slots, int n) {
  int i;
  fortran_serde_error_t rc = FORTRAN_SERDE_OK;
  for (i = 0; i < n; i++) {
    rc = fortran_serde_error_keep(rc, fortran_serde_json_free(slots[i]));
  }
  return rc;
}

/**
 * @brief Baseline end-to-end test for offset structs, flatten, validation,
 * merge patch, AOS array, OpenAPI schema, and form-urlencoded codecs.
 *
 * @return `greatest_test_res` status.
 */
TEST test_offset_struct_flatten_serde_and_validation(void) {
  fortran_serde_i32_t henum = 0, hchild = 0, hmeta = 0, hj = 0, hsch = 0;
  fortran_serde_i32_t harr = 0, hpatch = 0, fidx = 0, found = 0;
  test_user_pod_t u_in, u_out, arr_in[2], arr_out[2];
  fortran_serde_i32_t cnt = 0;
  char jbuf[512];
  char form_buf[256];
  fortran_serde_u32_t olen = 0u;

  ASSERT_EQ(FORTRAN_SERDE_OK, fs_p2_reset_alloc());

  ASSERT_EQ(FORTRAN_SERDE_OK,
            fortran_serde_enum_create("UserRole", 8u,
                                      FORTRAN_SERDE_CASE_KEBABCASE, 1, &henum));
  ASSERT_EQ(FORTRAN_SERDE_OK,
            fortran_serde_enum_add_variant(henum, "SUPER_ADMIN", 11u, 10, NULL,
                                           0u, 0, NULL));
  ASSERT_EQ(FORTRAN_SERDE_OK,
            fortran_serde_enum_add_variant(henum, "READ_ONLY", 9u, 20, NULL, 0u,
                                           0, NULL));

  ASSERT_EQ(FORTRAN_SERDE_OK,
            fortran_serde_struct_create(
                "ChildMeta", 9u, (fortran_serde_u32_t)sizeof(test_child_pod_t),
                FORTRAN_SERDE_CASE_CAMELCASE, 0, &hchild));
  ASSERT_EQ(FORTRAN_SERDE_OK,
            fortran_serde_struct_add_field(
                hchild, "region_code", 11u, FORTRAN_SERDE_FKIND_I32,
                (fortran_serde_u32_t)offsetof(test_child_pod_t, region_code),
                4u, 1, NULL));
  ASSERT_EQ(FORTRAN_SERDE_OK,
            fortran_serde_struct_add_field(
                hchild, "tag", 3u, FORTRAN_SERDE_FKIND_FSTR,
                (fortran_serde_u32_t)offsetof(test_child_pod_t, tag), 8u, 0,
                NULL));

  ASSERT_EQ(FORTRAN_SERDE_OK, fortran_serde_struct_create(
                                  "UserAccount", 11u,
                                  (fortran_serde_u32_t)sizeof(test_user_pod_t),
                                  FORTRAN_SERDE_CASE_CAMELCASE, 1, &hmeta));
  ASSERT_EQ(FORTRAN_SERDE_OK,
            fortran_serde_struct_set_container_opts(hmeta, -1, -1, NULL, 0u,
                                                    NULL, 0u, "kind", 4u));

  ASSERT_EQ(FORTRAN_SERDE_OK,
            fortran_serde_struct_add_field(
                hmeta, "user_id", 7u, FORTRAN_SERDE_FKIND_I32,
                (fortran_serde_u32_t)offsetof(test_user_pod_t, user_id), 4u, 1,
                &fidx));
  ASSERT_EQ(FORTRAN_SERDE_OK,
            fortran_serde_struct_field_add_alias(hmeta, fidx, "uid", 3u));
  ASSERT_EQ(FORTRAN_SERDE_OK, fortran_serde_struct_field_set_constraints(
                                  hmeta, fidx, 1, 1.0, 0, 1, 10000.0, 0, 0, 0u,
                                  0, 0u, 0, NULL, 0u));

  ASSERT_EQ(FORTRAN_SERDE_OK,
            fortran_serde_struct_add_field(
                hmeta, "account_score", 13u, FORTRAN_SERDE_FKIND_F64,
                (fortran_serde_u32_t)offsetof(test_user_pod_t, account_score),
                8u, 1, NULL));

  ASSERT_EQ(FORTRAN_SERDE_OK,
            fortran_serde_struct_add_field(
                hmeta, "is_active", 9u, FORTRAN_SERDE_FKIND_BOOL,
                (fortran_serde_u32_t)offsetof(test_user_pod_t, is_active), 4u,
                0, &fidx));
  ASSERT_EQ(FORTRAN_SERDE_OK,
            fortran_serde_struct_field_set_serde(
                hmeta, fidx, NULL, 0u, NULL, 0u, 0, 0,
                FORTRAN_SERDE_SKIP_IF_NONE, 0, 0, -1, "true", 4u));

  ASSERT_EQ(FORTRAN_SERDE_OK,
            fortran_serde_struct_add_field(
                hmeta, "role_enum", 9u, FORTRAN_SERDE_FKIND_ENUM,
                (fortran_serde_u32_t)offsetof(test_user_pod_t, role_enum), 4u,
                1, &fidx));
  ASSERT_EQ(FORTRAN_SERDE_OK,
            fortran_serde_struct_field_set_ref(hmeta, fidx, henum, 0, 0, -1));

  ASSERT_EQ(FORTRAN_SERDE_OK,
            fortran_serde_struct_add_field(
                hmeta, "user_name", 9u, FORTRAN_SERDE_FKIND_FSTR,
                (fortran_serde_u32_t)offsetof(test_user_pod_t, user_name), 16u,
                1, &fidx));
  ASSERT_EQ(FORTRAN_SERDE_OK,
            fortran_serde_struct_field_set_constraints(
                hmeta, fidx, 0, 0.0, 0, 0, 0.0, 0, 1, 2u, 1, 12u, 0, "AL", 2u));

  ASSERT_EQ(FORTRAN_SERDE_OK,
            fortran_serde_struct_add_field(
                hmeta, "c_nick", 6u, FORTRAN_SERDE_FKIND_CSTR,
                (fortran_serde_u32_t)offsetof(test_user_pod_t, c_nick), 12u, 0,
                &fidx));
  ASSERT_EQ(FORTRAN_SERDE_OK,
            fortran_serde_struct_field_set_serde(
                hmeta, fidx, "nickname", 8u, "nickname", 8u, 0, 0,
                FORTRAN_SERDE_SKIP_IF_NULL, 0, 1,
                (fortran_serde_i32_t)offsetof(test_user_pod_t, nick_is_null),
                NULL, 0u));

  ASSERT_EQ(FORTRAN_SERDE_OK,
            fortran_serde_struct_add_field(
                hmeta, "scores", 6u, FORTRAN_SERDE_FKIND_VEC_I32,
                (fortran_serde_u32_t)offsetof(test_user_pod_t, scores), 16u, 0,
                &fidx));
  ASSERT_EQ(FORTRAN_SERDE_OK,
            fortran_serde_struct_field_set_ref(
                hmeta, fidx, 0, 0, 4,
                (fortran_serde_i32_t)offsetof(test_user_pod_t, scores_cnt)));
  ASSERT_EQ(FORTRAN_SERDE_OK,
            fortran_serde_struct_field_set_constraints(
                hmeta, fidx, 0, 0.0, 0, 0, 0.0, 0, 0, 0u, 0, 0u, 1, NULL, 0u));

  ASSERT_EQ(FORTRAN_SERDE_OK,
            fortran_serde_struct_add_field(
                hmeta, "meta_child", 10u, FORTRAN_SERDE_FKIND_STRUCT,
                (fortran_serde_u32_t)offsetof(test_user_pod_t, meta_child),
                (fortran_serde_u32_t)sizeof(test_child_pod_t), 1, &fidx));
  ASSERT_EQ(FORTRAN_SERDE_OK,
            fortran_serde_struct_field_set_ref(hmeta, fidx, hchild, 0, 0, -1));
  ASSERT_EQ(FORTRAN_SERDE_OK,
            fortran_serde_struct_field_set_serde(
                hmeta, fidx, NULL, 0u, NULL, 0u, 0, 0,
                FORTRAN_SERDE_SKIP_IF_NONE, 1, 0, -1, NULL, 0u));

  ASSERT_EQ(FORTRAN_SERDE_OK, fortran_serde_struct_register(hmeta));
  ASSERT_EQ(FORTRAN_SERDE_OK,
            fortran_serde_struct_find_by_name("UserAccount", 11u, &found));
  ASSERT_EQ(FORTRAN_SERDE_OK, fortran_serde_handle_release(found));

  memset(&u_in, 0, sizeof(u_in));
  u_in.user_id = 7;
  u_in.account_score = 98.5;
  u_in.is_active = 1;
  u_in.role_enum = 10;
  memset(u_in.user_name, ' ', sizeof(u_in.user_name));
  memcpy(u_in.user_name, "ALICE", 5u);
  strcpy(u_in.c_nick, "ali");
  u_in.nick_is_null = 1;
  u_in.scores[0] = 10;
  u_in.scores[1] = 20;
  u_in.scores_cnt = 2;
  u_in.meta_child.region_code = 64;
  memset(u_in.meta_child.tag, ' ', sizeof(u_in.meta_child.tag));
  memcpy(u_in.meta_child.tag, "NZ", 2u);

  ASSERT_EQ(FORTRAN_SERDE_OK,
            fortran_serde_struct_to_json_str(hmeta, &u_in, 0, 0, jbuf,
                                             sizeof(jbuf), &olen));
  ASSERT(olen > 40u);
  memset(&u_out, 0, sizeof(u_out));
  ASSERT_EQ(FORTRAN_SERDE_OK,
            fortran_serde_struct_from_json_str(hmeta, jbuf, olen, &u_out, 0));
  ASSERT_EQ(7, u_out.user_id);
  ASSERT_EQ(10, u_out.role_enum);
  ASSERT_EQ(64, u_out.meta_child.region_code);
  ASSERT_EQ(0, memcmp(u_out.user_name, "ALICE           ", 16u));

  u_out.user_id = 0;
  ASSERT_EQ(FORTRAN_SERDE_ERROR_VALIDATION_FAILED,
            fortran_serde_struct_validate(hmeta, &u_out, 0));
  u_out.user_id = 9;

  ASSERT_EQ(FORTRAN_SERDE_OK, fortran_serde_struct_diff_merge_patch(
                                  hmeta, &u_in, 0, &u_out, 0, &hpatch));
  ASSERT_EQ(FORTRAN_SERDE_OK,
            fortran_serde_struct_apply_patch(hmeta, &u_in, 0, hpatch, 0));
  ASSERT_EQ(9, u_in.user_id);
  ASSERT_EQ(FORTRAN_SERDE_OK, fortran_serde_json_free(hpatch));

  arr_in[0] = u_in;
  arr_in[1] = u_in;
  arr_in[1].user_id = 12;
  ASSERT_EQ(FORTRAN_SERDE_OK,
            fortran_serde_struct_array_to_json(
                hmeta, arr_in, (fortran_serde_u32_t)sizeof(test_user_pod_t), 0,
                2, &harr));
  ASSERT_EQ(FORTRAN_SERDE_OK,
            fortran_serde_struct_array_from_json(
                hmeta, harr, arr_out,
                (fortran_serde_u32_t)sizeof(test_user_pod_t), 0, 2, &cnt));
  ASSERT_EQ(2, cnt);
  ASSERT_EQ(12, arr_out[1].user_id);
  ASSERT_EQ(FORTRAN_SERDE_ERROR_ROW_COUNT_EXCEEDED,
            fortran_serde_struct_array_from_json(
                hmeta, harr, arr_out,
                (fortran_serde_u32_t)sizeof(test_user_pod_t), 0, 1, &cnt));
  ASSERT_EQ(FORTRAN_SERDE_OK, fortran_serde_json_free(harr));

  ASSERT_EQ(FORTRAN_SERDE_OK,
            fortran_serde_struct_to_json_schema(hmeta, &hsch));
  ASSERT_EQ(FORTRAN_SERDE_OK,
            fortran_serde_struct_to_json_val(hmeta, &u_in, 0, &hj));
  ASSERT_EQ(FORTRAN_SERDE_OK, fortran_serde_json_free(hj));
  ASSERT_EQ(FORTRAN_SERDE_OK, fortran_serde_json_free(hsch));

  ASSERT_EQ(FORTRAN_SERDE_OK, fortran_serde_struct_to_form_urlencoded(
                                  hchild, &u_in.meta_child, 0, form_buf,
                                  sizeof(form_buf), &olen));
  memset(&u_out.meta_child, 0, sizeof(u_out.meta_child));
  ASSERT_EQ(FORTRAN_SERDE_OK,
            fortran_serde_struct_from_form_urlencoded(hchild, form_buf, olen,
                                                      &u_out.meta_child, 0));
  ASSERT_EQ(64, u_out.meta_child.region_code);

  ASSERT_EQ(FORTRAN_SERDE_OK, fortran_serde_struct_registry_clear());
  ASSERT_EQ(FORTRAN_SERDE_OK, fortran_serde_struct_free(hmeta));
  ASSERT_EQ(FORTRAN_SERDE_OK, fortran_serde_struct_free(hchild));
  ASSERT_EQ(FORTRAN_SERDE_OK, fortran_serde_enum_free(henum));
  PASS();
}

/**
 * @brief Baseline SOA slot-bound record and `abstract_struct` dynamic tests.
 *
 * @return `greatest_test_res` status.
 */
TEST test_slot_soa_record_and_abstract_struct(void) {
  fortran_serde_i32_t hmeta = 0, hrec = 0, harr = 0, habst = 0, hab_arr = 0;
  fortran_serde_i32_t ids[3] = {101, 102, 103};
  double vals[3] = {1.5, 2.5, 3.5};
  fortran_serde_i32_t ids_out[3] = {0, 0, 0};
  double vals_out[3] = {0.0, 0.0, 0.0};
  fortran_serde_i32_t cnt = 0, vt = 0, vout = 0;
  fortran_serde_i64_t iv = 55;
  double fv = 0.0;
  char sbuf[128];
  fortran_serde_u32_t slen = 0u;

  ASSERT_EQ(FORTRAN_SERDE_OK, fs_p2_reset_alloc());

  ASSERT_EQ(FORTRAN_SERDE_OK,
            fortran_serde_struct_create(
                "SoaRec", 6u, 0u, FORTRAN_SERDE_CASE_SNAKECASE, 0, &hmeta));
  ASSERT_EQ(FORTRAN_SERDE_OK,
            fortran_serde_struct_add_field(
                hmeta, "id", 2u, FORTRAN_SERDE_FKIND_I32, 0u, 4u, 1, NULL));
  ASSERT_EQ(FORTRAN_SERDE_OK,
            fortran_serde_struct_add_field(
                hmeta, "val", 3u, FORTRAN_SERDE_FKIND_F64, 0u, 8u, 1, NULL));
  ASSERT_EQ(FORTRAN_SERDE_OK, fortran_serde_record_create(hmeta, &hrec));
  ASSERT_EQ(FORTRAN_SERDE_OK,
            fortran_serde_record_bind_slot(hrec, 1, ids, 4u, 4u, NULL, NULL));
  ASSERT_EQ(FORTRAN_SERDE_OK,
            fortran_serde_record_bind_slot(hrec, 2, vals, 8u, 8u, NULL, NULL));

  ASSERT_EQ(FORTRAN_SERDE_OK, fortran_serde_struct_array_to_json(
                                  hmeta, NULL, 0u, hrec, 3, &harr));
  ASSERT_EQ(FORTRAN_SERDE_OK, fortran_serde_record_bind_slot(
                                  hrec, 1, ids_out, 4u, 4u, NULL, NULL));
  ASSERT_EQ(FORTRAN_SERDE_OK, fortran_serde_record_bind_slot(
                                  hrec, 2, vals_out, 8u, 8u, NULL, NULL));
  ASSERT_EQ(FORTRAN_SERDE_OK, fortran_serde_struct_array_from_json(
                                  hmeta, harr, NULL, 0u, hrec, 3, &cnt));
  ASSERT_EQ(3, cnt);
  ASSERT_EQ(103, ids_out[2]);
  ASSERT_EQ(3.5, vals_out[2]);
  ASSERT_EQ(FORTRAN_SERDE_OK, fortran_serde_json_free(harr));
  ASSERT_EQ(FORTRAN_SERDE_OK, fortran_serde_record_free(hrec));
  ASSERT_EQ(FORTRAN_SERDE_OK, fortran_serde_struct_free(hmeta));

  ASSERT_EQ(FORTRAN_SERDE_OK, fortran_serde_abstract_create(0, &habst));
  vt = 1;
  ASSERT_EQ(FORTRAN_SERDE_OK,
            fortran_serde_abstract_kv(habst, 1, "k_int", 5u, &vt, &iv, &fv,
                                      sbuf, sizeof(sbuf), &slen));
  vt = 3;
  strcpy(sbuf, "hello");
  ASSERT_EQ(FORTRAN_SERDE_OK,
            fortran_serde_abstract_kv(habst, 1, "k_str", 5u, &vt, &iv, &fv,
                                      sbuf, 5u, &slen));
  ASSERT_EQ(FORTRAN_SERDE_OK,
            fortran_serde_abstract_kv(habst, 0, "k_str", 5u, &vt, &iv, &fv,
                                      sbuf, sizeof(sbuf), &slen));
  ASSERT_EQ(3, vt);
  ASSERT_EQ(5u, (unsigned)slen);

  ASSERT_EQ(FORTRAN_SERDE_OK, fortran_serde_abstract_create(1, &hab_arr));
  ASSERT_EQ(FORTRAN_SERDE_OK,
            fortran_serde_abstract_array_op(hab_arr, 0, habst, &vout));
  ASSERT_EQ(FORTRAN_SERDE_OK,
            fortran_serde_abstract_array_op(hab_arr, 1, 0, &vout));
  ASSERT_EQ(1, vout);
  ASSERT_EQ(FORTRAN_SERDE_OK,
            fortran_serde_abstract_json(&habst, 1, sbuf, sizeof(sbuf), &slen));
  ASSERT_EQ(FORTRAN_SERDE_OK, fortran_serde_abstract_free(hab_arr));
  ASSERT_EQ(FORTRAN_SERDE_OK, fortran_serde_abstract_free(habst));
  habst = 0;
  ASSERT_EQ(FORTRAN_SERDE_OK,
            fortran_serde_abstract_json(&habst, 0, sbuf, slen, NULL));
  ASSERT_EQ(FORTRAN_SERDE_OK, fortran_serde_abstract_free(habst));
  PASS();
}

/**
 * @brief Exhaustively exercises `fortran_serde_struct_meta.c`: container/field
 * metadata, wire-name recomputation, registry saturation/unregistration,
 * case-insensitive matching, slot-bound record growth, handle exhaustion, and
 * OOM sweeps.
 *
 * @return `greatest_test_res` status.
 */
TEST test_struct_meta_and_registry_exhaustive(void) {
  fortran_serde_i32_t hm = 0, hm2 = 0, hm3 = 0, hrec = 0, fidx = 0, found = 0;
  fortran_serde_i32_t reg_handles[66];
  fortran_serde_i32_t fill[300];
  int nfill = 0;
  int i;
  int step;
  char long_pre[220];
  char rname[16];
  struct fs_struct_meta *smeta = NULL;
  struct fs_record_binding *rec_raw = NULL;
  void *dptr = NULL;
  size_t cap = 0u;
  size_t matched_idx = 0u;
  fortran_serde_i32_t *nptr = NULL;
  fortran_serde_i32_t *cptr = NULL;
  fortran_serde_i32_t slot_val = 42;
  fortran_serde_i32_t slot_nulls[2] = {0, 1};
  fortran_serde_i32_t slot_cnt = 1;
  fortran_serde_error_t rc;

  ASSERT_EQ(FORTRAN_SERDE_OK, fs_p2_reset_alloc());
  ASSERT_EQ(FORTRAN_SERDE_OK, fortran_serde_handles_reset_all());
  ASSERT_EQ(FORTRAN_SERDE_OK, fortran_serde_struct_registry_clear());

  /* Direct fs_ci_equal boundary coverage */
  ASSERT_EQ(FORTRAN_SERDE_OK, fs_ci_equal("", ""));
  ASSERT_EQ(FORTRAN_SERDE_OK, fs_ci_equal("1A_z", "1a_Z"));
  ASSERT_EQ(FORTRAN_SERDE_ERROR_NOT_FOUND, fs_ci_equal("abc", "abd"));
  ASSERT_EQ(FORTRAN_SERDE_ERROR_NOT_FOUND, fs_ci_equal("ab", "abc"));
  ASSERT_EQ(FORTRAN_SERDE_ERROR_NOT_FOUND, fs_ci_equal("abc", "ab"));

  /* Invalid handles on fs_get_struct_meta / fs_get_record_binding / free */
  ASSERT_EQ(FORTRAN_SERDE_ERROR_INVALID_HANDLE, fs_get_struct_meta(0, &smeta));
  ASSERT_EQ(FORTRAN_SERDE_ERROR_INVALID_HANDLE,
            fs_get_record_binding(0, &rec_raw));
  ASSERT_EQ(FORTRAN_SERDE_ERROR_INVALID_HANDLE, fortran_serde_struct_free(0));
  ASSERT_EQ(FORTRAN_SERDE_ERROR_INVALID_HANDLE, fortran_serde_record_free(0));

  /* struct_create validation & OOM & handle table full */
  ASSERT_EQ(FORTRAN_SERDE_ERROR_NULL_POINTER,
            fortran_serde_struct_create("A", 1u, 4u, FORTRAN_SERDE_CASE_NONE, 0,
                                        NULL));
  ASSERT_EQ(FORTRAN_SERDE_ERROR_NULL_POINTER,
            fortran_serde_struct_create(NULL, 3u, 4u, FORTRAN_SERDE_CASE_NONE,
                                        0, &hm));
  ASSERT_EQ(FORTRAN_SERDE_ERROR_INVALID_ARGUMENT,
            fortran_serde_struct_create(NULL, 0u, 4u, FORTRAN_SERDE_CASE_NONE,
                                        0, &hm));
  ASSERT_EQ(FORTRAN_SERDE_ERROR_INVALID_ARGUMENT,
            fortran_serde_struct_create("   ", 3u, 4u, FORTRAN_SERDE_CASE_NONE,
                                        0, &hm));
  ASSERT_EQ(FORTRAN_SERDE_ERROR_INVALID_ARGUMENT,
            fortran_serde_struct_create(
                "A", 1u, 4u, (fortran_serde_case_rule_t)(-1), 0, &hm));
  ASSERT_EQ(FORTRAN_SERDE_ERROR_INVALID_ARGUMENT,
            fortran_serde_struct_create("A", 1u, 4u,
                                        (fortran_serde_case_rule_t)99, 0, &hm));

  for (step = 1; step <= 4; step++) {
    ASSERT_EQ(FORTRAN_SERDE_OK, fortran_serde_fault_inject_after(step));
    rc = fortran_serde_struct_create("OomS", 4u, 8u, FORTRAN_SERDE_CASE_NONE, 0,
                                     &hm);
    ASSERT_EQ(FORTRAN_SERDE_OK, fs_p2_reset_alloc());
    if (rc == FORTRAN_SERDE_OK) {
      ASSERT_EQ(FORTRAN_SERDE_OK, fortran_serde_struct_free(hm));
      break;
    }
    ASSERT_EQ(FORTRAN_SERDE_ERROR_MEMORY, rc);
  }

  nfill = fs_p2_fill_handles(fill, 300);
  ASSERT_EQ(FORTRAN_SERDE_ERROR_HANDLE_TABLE_FULL,
            fortran_serde_struct_create("FullS", 5u, 8u,
                                        FORTRAN_SERDE_CASE_NONE, 0, &hm));
  ASSERT_EQ(FORTRAN_SERDE_OK, fs_p2_drain_handles(fill, nfill));

  /* Container options, wire recompute, >8 fields growth, aliases, SQL, refs */
  ASSERT_EQ(FORTRAN_SERDE_OK,
            fortran_serde_struct_create("MetaFull", 8u, 64u,
                                        FORTRAN_SERDE_CASE_CAMELCASE, 0, &hm));
  ASSERT_EQ(FORTRAN_SERDE_ERROR_INVALID_HANDLE,
            fortran_serde_struct_set_container_opts(0, -1, -1, NULL, 0u, NULL,
                                                    0u, NULL, 0u));
  ASSERT_EQ(FORTRAN_SERDE_ERROR_INVALID_ARGUMENT,
            fortran_serde_struct_set_container_opts(hm, -2, -1, NULL, 0u, NULL,
                                                    0u, NULL, 0u));
  ASSERT_EQ(FORTRAN_SERDE_ERROR_INVALID_ARGUMENT,
            fortran_serde_struct_set_container_opts(hm, 99, -1, NULL, 0u, NULL,
                                                    0u, NULL, 0u));
  ASSERT_EQ(FORTRAN_SERDE_ERROR_INVALID_ARGUMENT,
            fortran_serde_struct_set_container_opts(hm, -1, -2, NULL, 0u, NULL,
                                                    0u, NULL, 0u));
  ASSERT_EQ(FORTRAN_SERDE_ERROR_INVALID_ARGUMENT,
            fortran_serde_struct_set_container_opts(hm, -1, 99, NULL, 0u, NULL,
                                                    0u, NULL, 0u));

  ASSERT_EQ(FORTRAN_SERDE_OK, fortran_serde_struct_set_container_opts(
                                  hm, -1, -1, "p", 0u, "s", 0u, "t", 0u));
  ASSERT_EQ(FORTRAN_SERDE_OK,
            fortran_serde_struct_set_container_opts(
                hm, (fortran_serde_i32_t)FORTRAN_SERDE_CASE_SNAKECASE,
                (fortran_serde_i32_t)FORTRAN_SERDE_CASE_KEBABCASE, "pre_", 4u,
                "_suf", 4u, "type_tag", 8u));

  /* add_field errors and growth past 8 fields */
  ASSERT_EQ(FORTRAN_SERDE_ERROR_INVALID_HANDLE,
            fortran_serde_struct_add_field(0, "x", 1u, FORTRAN_SERDE_FKIND_I32,
                                           0u, 4u, 0, NULL));
  ASSERT_EQ(FORTRAN_SERDE_ERROR_INVALID_ARGUMENT,
            fortran_serde_struct_add_field(
                hm, "x", 1u, (fortran_serde_field_kind_t)0, 0u, 4u, 0, NULL));
  ASSERT_EQ(FORTRAN_SERDE_ERROR_INVALID_ARGUMENT,
            fortran_serde_struct_add_field(
                hm, "x", 1u, (fortran_serde_field_kind_t)99, 0u, 4u, 0, NULL));
  ASSERT_EQ(FORTRAN_SERDE_ERROR_NULL_POINTER,
            fortran_serde_struct_add_field(
                hm, NULL, 3u, FORTRAN_SERDE_FKIND_I32, 0u, 4u, 0, NULL));
  ASSERT_EQ(FORTRAN_SERDE_ERROR_INVALID_ARGUMENT,
            fortran_serde_struct_add_field(
                hm, "   ", 3u, FORTRAN_SERDE_FKIND_I32, 0u, 4u, 0, NULL));

  /* OOM sweep on first add_field (hits field_cap 0 -> 8 realloc failure!) */
  for (step = 1; step <= 8; step++) {
    ASSERT_EQ(FORTRAN_SERDE_OK, fortran_serde_fault_inject_after(step));
    rc = fortran_serde_struct_add_field(
        hm, "f_init", 6u, FORTRAN_SERDE_FKIND_I32, 0u, 4u, 0, NULL);
    ASSERT_EQ(FORTRAN_SERDE_OK, fs_p2_reset_alloc());
    if (rc == FORTRAN_SERDE_OK) {
      break;
    }
    ASSERT_EQ(FORTRAN_SERDE_ERROR_MEMORY, rc);
  }

  for (i = 0; i < 9; i++) {
    rname[0] = 'f';
    rname[1] = '_';
    rname[2] = (char)('a' + i);
    rname[3] = '\0';
    ASSERT_EQ(FORTRAN_SERDE_OK,
              fortran_serde_struct_add_field(
                  hm, rname, 3u, FORTRAN_SERDE_FKIND_I32,
                  (fortran_serde_u32_t)(i * 4), 4u, 0, &fidx));
  }
  ASSERT_EQ(10, fidx);

  /* Overflow in fs_recompute_field_wires via long prefix + field name */
  memset(long_pre, 'p', sizeof(long_pre) - 1u);
  long_pre[sizeof(long_pre) - 1u] = '\0';
  ASSERT_EQ(FORTRAN_SERDE_OK,
            fortran_serde_struct_set_container_opts(hm, -1, -1, long_pre, 210u,
                                                    "_suf", 4u, NULL, 0u));
  ASSERT_EQ(FORTRAN_SERDE_ERROR_OVERFLOW,
            fortran_serde_struct_add_field(
                hm, "very_long_field_identifier_exceeding_buffer_limit", 49u,
                FORTRAN_SERDE_FKIND_I32, 0u, 4u, 0, NULL));
  ASSERT_EQ(FORTRAN_SERDE_OK, fortran_serde_struct_set_container_opts(
                                  hm, -1, -1, NULL, 0u, NULL, 0u, NULL, 0u));
  ASSERT_EQ(FORTRAN_SERDE_ERROR_OVERFLOW,
            fortran_serde_struct_set_container_opts(hm, -1, -1, long_pre, 219u,
                                                    long_pre, 40u, NULL, 0u));
  ASSERT_EQ(FORTRAN_SERDE_OK, fortran_serde_struct_set_container_opts(
                                  hm, -1, -1, NULL, 0u, NULL, 0u, NULL, 0u));
  ASSERT_EQ(FORTRAN_SERDE_OK, fortran_serde_struct_set_container_opts(
                                  hm, -1, -1, NULL, 0u, NULL, 0u, NULL, 0u));
  ASSERT_EQ(FORTRAN_SERDE_OK, fortran_serde_struct_set_container_opts(
                                  hm, -1, -1, NULL, 0u, NULL, 0u, NULL, 0u));

  /* OOM sweep on add_field */
  for (step = 1; step <= 8; step++) {
    ASSERT_EQ(FORTRAN_SERDE_OK, fortran_serde_fault_inject_after(step));
    rc = fortran_serde_struct_add_field(
        hm, "oom_fld", 7u, FORTRAN_SERDE_FKIND_I32, 0u, 4u, 0, NULL);
    ASSERT_EQ(FORTRAN_SERDE_OK, fs_p2_reset_alloc());
    if (rc == FORTRAN_SERDE_OK) {
      break;
    }
    ASSERT_EQ(FORTRAN_SERDE_ERROR_MEMORY, rc);
  }

  /* OOM sweep on set_container_opts with prefix, suffix, tag, and fields */
  for (step = 1; step <= 32; step++) {
    ASSERT_EQ(FORTRAN_SERDE_OK, fortran_serde_fault_inject_after(step));
    rc = fortran_serde_struct_set_container_opts(
        hm, (fortran_serde_i32_t)FORTRAN_SERDE_CASE_SNAKECASE,
        (fortran_serde_i32_t)FORTRAN_SERDE_CASE_KEBABCASE, "pr_", 3u, "_sf", 3u,
        "tg", 2u);
    ASSERT_EQ(FORTRAN_SERDE_OK, fs_p2_reset_alloc());
    if (rc == FORTRAN_SERDE_OK) {
      break;
    }
    ASSERT_EQ(FORTRAN_SERDE_ERROR_MEMORY, rc);
  }

  /* field_set_serde: errors, explicit_ser w/ rename_all_de < 0 vs >= 0, OOM */
  ASSERT_EQ(FORTRAN_SERDE_ERROR_INVALID_HANDLE,
            fortran_serde_struct_field_set_serde(0, 1, NULL, 0u, NULL, 0u, 0, 0,
                                                 FORTRAN_SERDE_SKIP_IF_NONE, 0,
                                                 0, -1, NULL, 0u));
  ASSERT_EQ(FORTRAN_SERDE_ERROR_OUT_OF_RANGE,
            fortran_serde_struct_field_set_serde(hm, 0, NULL, 0u, NULL, 0u, 0,
                                                 0, FORTRAN_SERDE_SKIP_IF_NONE,
                                                 0, 0, -1, NULL, 0u));
  ASSERT_EQ(FORTRAN_SERDE_ERROR_OUT_OF_RANGE,
            fortran_serde_struct_field_set_serde(hm, 99, NULL, 0u, NULL, 0u, 0,
                                                 0, FORTRAN_SERDE_SKIP_IF_NONE,
                                                 0, 0, -1, NULL, 0u));
  ASSERT_EQ(FORTRAN_SERDE_ERROR_INVALID_ARGUMENT,
            fortran_serde_struct_field_set_serde(
                hm, 1, NULL, 0u, NULL, 0u, 0, 0, (fortran_serde_skip_if_t)(-1),
                0, 0, -1, NULL, 0u));
  ASSERT_EQ(FORTRAN_SERDE_ERROR_INVALID_ARGUMENT,
            fortran_serde_struct_field_set_serde(hm, 1, NULL, 0u, NULL, 0u, 0,
                                                 0, (fortran_serde_skip_if_t)99,
                                                 0, 0, -1, NULL, 0u));

  ASSERT_EQ(FORTRAN_SERDE_OK,
            fortran_serde_struct_field_set_serde(hm, 1, "s", 0u, "d", 0u, 1, 1,
                                                 FORTRAN_SERDE_SKIP_IF_ZERO, 0,
                                                 1, -1, "0", 0u));
  ASSERT_EQ(FORTRAN_SERDE_OK,
            fortran_serde_struct_field_set_serde(
                hm, 1, "serOnly", 7u, NULL, 0u, 0, 0,
                FORTRAN_SERDE_SKIP_IF_NONE, 0, 0, -1, "0", 1u));
  ASSERT_EQ(FORTRAN_SERDE_OK, fortran_serde_struct_set_container_opts(
                                  hm, -1, -1, NULL, 0u, NULL, 0u, NULL, 0u));
  ASSERT_EQ(FORTRAN_SERDE_OK,
            fortran_serde_struct_field_set_serde(
                hm, 1, "wireSer", 7u, "wireDe", 6u, 0, 0,
                FORTRAN_SERDE_SKIP_IF_NONE, 0, 0, -1, "0", 1u));

  for (step = 1; step <= 12; step++) {
    ASSERT_EQ(FORTRAN_SERDE_OK, fortran_serde_fault_inject_after(step));
    rc = fortran_serde_struct_field_set_serde(hm, 1, "sRen", 4u, "dRen", 4u, 0,
                                              0, FORTRAN_SERDE_SKIP_IF_NONE, 0,
                                              0, -1, "1", 1u);
    ASSERT_EQ(FORTRAN_SERDE_OK, fs_p2_reset_alloc());
    if (rc == FORTRAN_SERDE_OK) {
      break;
    }
    ASSERT_EQ(FORTRAN_SERDE_ERROR_MEMORY, rc);
  }

  /* field_add_alias: errors, multiple aliases, fs_find_field_by_wire */
  ASSERT_EQ(FORTRAN_SERDE_ERROR_INVALID_HANDLE,
            fortran_serde_struct_field_add_alias(0, 1, "al", 2u));
  ASSERT_EQ(FORTRAN_SERDE_ERROR_OUT_OF_RANGE,
            fortran_serde_struct_field_add_alias(hm, 0, "al", 2u));
  ASSERT_EQ(FORTRAN_SERDE_ERROR_OUT_OF_RANGE,
            fortran_serde_struct_field_add_alias(hm, 99, "al", 2u));
  ASSERT_EQ(FORTRAN_SERDE_ERROR_NULL_POINTER,
            fortran_serde_struct_field_add_alias(hm, 1, NULL, 2u));
  ASSERT_EQ(FORTRAN_SERDE_ERROR_INVALID_ARGUMENT,
            fortran_serde_struct_field_add_alias(hm, 1, "  ", 2u));
  ASSERT_EQ(FORTRAN_SERDE_OK,
            fortran_serde_struct_field_add_alias(hm, 1, "al_one", 6u));
  ASSERT_EQ(FORTRAN_SERDE_OK,
            fortran_serde_struct_field_add_alias(hm, 1, "al_two", 6u));

  for (step = 1; step <= 6; step++) {
    ASSERT_EQ(FORTRAN_SERDE_OK, fortran_serde_fault_inject_after(step));
    rc = fortran_serde_struct_field_add_alias(hm, 1, "al_oom", 6u);
    ASSERT_EQ(FORTRAN_SERDE_OK, fs_p2_reset_alloc());
    if (rc == FORTRAN_SERDE_OK) {
      break;
    }
    ASSERT_EQ(FORTRAN_SERDE_ERROR_MEMORY, rc);
  }

  ASSERT_EQ(FORTRAN_SERDE_OK, fs_get_struct_meta(hm, &smeta));
  ASSERT_EQ(FORTRAN_SERDE_OK,
            fs_find_field_by_wire(smeta, "dRen", 0, &matched_idx));
  ASSERT_EQ(0u, (unsigned)matched_idx);
  ASSERT_EQ(FORTRAN_SERDE_OK,
            fs_find_field_by_wire(smeta, "sRen", 0, &matched_idx));
  ASSERT_EQ(0u, (unsigned)matched_idx);
  ASSERT_EQ(FORTRAN_SERDE_OK,
            fs_find_field_by_wire(smeta, "f_init", 0, &matched_idx));
  ASSERT_EQ(0u, (unsigned)matched_idx);
  ASSERT_EQ(FORTRAN_SERDE_OK,
            fs_find_field_by_wire(smeta, "al_two", 0, &matched_idx));
  ASSERT_EQ(0u, (unsigned)matched_idx);
  ASSERT_EQ(FORTRAN_SERDE_ERROR_NOT_FOUND,
            fs_find_field_by_wire(smeta, "no_such", 0, &matched_idx));
  ASSERT_EQ(FORTRAN_SERDE_OK,
            fs_find_field_by_wire(smeta, "DREN", 1, &matched_idx));
  ASSERT_EQ(FORTRAN_SERDE_OK,
            fs_find_field_by_wire(smeta, "SREN", 1, &matched_idx));
  ASSERT_EQ(FORTRAN_SERDE_OK,
            fs_find_field_by_wire(smeta, "F_INIT", 1, &matched_idx));
  ASSERT_EQ(FORTRAN_SERDE_OK,
            fs_find_field_by_wire(smeta, "AL_TWO", 1, &matched_idx));
  ASSERT_EQ(FORTRAN_SERDE_ERROR_NOT_FOUND,
            fs_find_field_by_wire(smeta, "NO_SUCH", 1, &matched_idx));

  /* field_set_ref, field_set_constraints, field_set_sql */
  ASSERT_EQ(FORTRAN_SERDE_ERROR_INVALID_HANDLE,
            fortran_serde_struct_field_set_ref(0, 1, 0, 0, 0, -1));
  ASSERT_EQ(FORTRAN_SERDE_ERROR_OUT_OF_RANGE,
            fortran_serde_struct_field_set_ref(hm, 0, 0, 0, 0, -1));
  ASSERT_EQ(FORTRAN_SERDE_ERROR_OUT_OF_RANGE,
            fortran_serde_struct_field_set_ref(hm, 99, 0, 0, 0, -1));
  ASSERT_EQ(FORTRAN_SERDE_ERROR_INVALID_ARGUMENT,
            fortran_serde_struct_field_set_ref(hm, 1, 0, 1, -1, -1));
  ASSERT_EQ(FORTRAN_SERDE_OK,
            fortran_serde_struct_field_set_ref(hm, 1, 0, 1, 0, -1));

  ASSERT_EQ(FORTRAN_SERDE_ERROR_INVALID_HANDLE,
            fortran_serde_struct_field_set_constraints(
                0, 1, 0, 0.0, 0, 0, 0.0, 0, 0, 0u, 0, 0u, 0, NULL, 0u));
  ASSERT_EQ(FORTRAN_SERDE_ERROR_OUT_OF_RANGE,
            fortran_serde_struct_field_set_constraints(
                hm, 0, 0, 0.0, 0, 0, 0.0, 0, 0, 0u, 0, 0u, 0, NULL, 0u));
  ASSERT_EQ(FORTRAN_SERDE_ERROR_OUT_OF_RANGE,
            fortran_serde_struct_field_set_constraints(
                hm, 99, 0, 0.0, 0, 0, 0.0, 0, 0, 0u, 0, 0u, 0, NULL, 0u));
  ASSERT_EQ(FORTRAN_SERDE_OK,
            fortran_serde_struct_field_set_constraints(
                hm, 1, 1, 0.0, 1, 1, 10.0, 1, 1, 1u, 1, 5u, 1, "p", 0u));
  ASSERT_EQ(FORTRAN_SERDE_ERROR_MEMORY,
            fortran_serde_error_keep(
                fortran_serde_fault_inject_after(1),
                fortran_serde_struct_field_set_constraints(
                    hm, 1, 0, 0.0, 0, 0, 0.0, 0, 0, 0u, 0, 0u, 0, "^a", 2u)));
  ASSERT_EQ(FORTRAN_SERDE_OK, fs_p2_reset_alloc());

  ASSERT_EQ(FORTRAN_SERDE_ERROR_INVALID_HANDLE,
            fortran_serde_struct_field_set_sql(0, 1, 1, 1, NULL, 0u, NULL, 0u));
  ASSERT_EQ(
      FORTRAN_SERDE_ERROR_OUT_OF_RANGE,
      fortran_serde_struct_field_set_sql(hm, 0, 1, 1, NULL, 0u, NULL, 0u));
  ASSERT_EQ(
      FORTRAN_SERDE_ERROR_OUT_OF_RANGE,
      fortran_serde_struct_field_set_sql(hm, 99, 1, 1, NULL, 0u, NULL, 0u));
  ASSERT_EQ(FORTRAN_SERDE_OK,
            fortran_serde_struct_field_set_sql(hm, 1, 0, 0, "t", 0u, "c", 0u));
  ASSERT_EQ(FORTRAN_SERDE_OK, fortran_serde_struct_field_set_sql(
                                  hm, 1, 1, 1, NULL, 0u, NULL, 0u));
  for (step = 1; step <= 6; step++) {
    ASSERT_EQ(FORTRAN_SERDE_OK, fortran_serde_fault_inject_after(step));
    rc = fortran_serde_struct_field_set_sql(hm, 1, 1, 1, "users", 5u, "id", 2u);
    ASSERT_EQ(FORTRAN_SERDE_OK, fs_p2_reset_alloc());
    if (rc == FORTRAN_SERDE_OK) {
      break;
    }
    ASSERT_EQ(FORTRAN_SERDE_ERROR_MEMORY, rc);
  }

  /* Registry: invalid, idempotent, duplicate-name replace, handle dtor unreg,
   * 64-cap full, find_by_name edge cases */
  ASSERT_EQ(FORTRAN_SERDE_ERROR_INVALID_HANDLE,
            fortran_serde_struct_register(0));
  ASSERT_EQ(FORTRAN_SERDE_OK, fortran_serde_struct_register(hm));
  ASSERT_EQ(FORTRAN_SERDE_OK, fortran_serde_struct_register(hm));

  ASSERT_EQ(FORTRAN_SERDE_OK,
            fortran_serde_struct_create("MetaFull", 8u, 8u,
                                        FORTRAN_SERDE_CASE_NONE, 0, &hm2));
  ASSERT_EQ(FORTRAN_SERDE_OK, fortran_serde_struct_register(hm2));

  ASSERT_EQ(FORTRAN_SERDE_OK,
            fortran_serde_struct_create("SecondReg", 9u, 8u,
                                        FORTRAN_SERDE_CASE_NONE, 0, &hm3));
  ASSERT_EQ(FORTRAN_SERDE_OK, fortran_serde_struct_register(hm3));
  ASSERT_EQ(FORTRAN_SERDE_OK, fortran_serde_struct_free(hm));

  ASSERT_EQ(FORTRAN_SERDE_ERROR_NULL_POINTER,
            fortran_serde_struct_find_by_name("SecondReg", 9u, NULL));
  ASSERT_EQ(FORTRAN_SERDE_ERROR_NULL_POINTER,
            fortran_serde_struct_find_by_name(NULL, 3u, &found));
  ASSERT_EQ(FORTRAN_SERDE_OK,
            fortran_serde_struct_find_by_name("SecondReg", 9u, &found));
  ASSERT_EQ(FORTRAN_SERDE_OK, fortran_serde_handle_release(found));
  ASSERT_EQ(FORTRAN_SERDE_ERROR_NOT_FOUND,
            fortran_serde_struct_find_by_name("MissingName", 11u, &found));

  ASSERT_EQ(FORTRAN_SERDE_OK, fortran_serde_struct_free(hm3));
  ASSERT_EQ(FORTRAN_SERDE_OK, fortran_serde_struct_free(hm2));

  for (i = 0; i < 65; i++) {
    rname[0] = 'R';
    rname[1] = (char)('A' + (i / 26));
    rname[2] = (char)('A' + (i % 26));
    rname[3] = '\0';
    ASSERT_EQ(FORTRAN_SERDE_OK,
              fortran_serde_struct_create(
                  rname, 3u, 4u, FORTRAN_SERDE_CASE_NONE, 0, &reg_handles[i]));
    if (i < 64) {
      ASSERT_EQ(FORTRAN_SERDE_OK,
                fortran_serde_struct_register(reg_handles[i]));
    } else {
      ASSERT_EQ(FORTRAN_SERDE_ERROR_HANDLE_TABLE_FULL,
                fortran_serde_struct_register(reg_handles[i]));
    }
  }
  for (i = 0; i < 65; i++) {
    ASSERT_EQ(FORTRAN_SERDE_OK, fortran_serde_struct_free(reg_handles[i]));
  }

  /* Record binding & fs_resolve_field_ptrs exhaustive branches */
  ASSERT_EQ(FORTRAN_SERDE_ERROR_NULL_POINTER,
            fortran_serde_record_create(0, NULL));
  ASSERT_EQ(FORTRAN_SERDE_ERROR_INVALID_HANDLE,
            fortran_serde_record_create(0, &hrec));

  ASSERT_EQ(FORTRAN_SERDE_OK,
            fortran_serde_struct_create("ZeroInit", 8u, 8u,
                                        FORTRAN_SERDE_CASE_NONE, 0, &hm));
  ASSERT_EQ(FORTRAN_SERDE_OK, fortran_serde_record_create(hm, &hrec));
  ASSERT_EQ(FORTRAN_SERDE_OK,
            fortran_serde_struct_add_field(hm, "a", 1u, FORTRAN_SERDE_FKIND_I32,
                                           0u, 4u, 1, NULL));
  ASSERT_EQ(FORTRAN_SERDE_OK,
            fortran_serde_struct_add_field(
                hm, "v", 1u, FORTRAN_SERDE_FKIND_VEC_I32, 4u, 12u, 0, NULL));
  ASSERT_EQ(FORTRAN_SERDE_OK,
            fortran_serde_struct_field_set_ref(hm, 2, 0, 0, 3, -1));

  ASSERT_EQ(FORTRAN_SERDE_OK, fs_get_struct_meta(hm, &smeta));
  ASSERT_EQ(FORTRAN_SERDE_OK, fs_get_record_binding(hrec, &rec_raw));
  ASSERT_EQ(FORTRAN_SERDE_ERROR_NULL_POINTER,
            fs_resolve_field_ptrs(smeta, 0u, NULL, rec_raw, 0u, &dptr, &cap,
                                  &nptr, &cptr));
  ASSERT_EQ(FORTRAN_SERDE_ERROR_NULL_POINTER,
            fs_resolve_field_ptrs(smeta, 0u, NULL, NULL, 0u, &dptr, &cap, &nptr,
                                  &cptr));

  ASSERT_EQ(FORTRAN_SERDE_ERROR_NULL_POINTER,
            fortran_serde_record_bind_slot(hrec, 1, NULL, 0u, 0u, NULL, NULL));
  ASSERT_EQ(
      FORTRAN_SERDE_ERROR_INVALID_HANDLE,
      fortran_serde_record_bind_slot(0, 1, &slot_val, 0u, 0u, NULL, NULL));
  ASSERT_EQ(
      FORTRAN_SERDE_ERROR_OUT_OF_RANGE,
      fortran_serde_record_bind_slot(hrec, 0, &slot_val, 0u, 0u, NULL, NULL));
  ASSERT_EQ(
      FORTRAN_SERDE_ERROR_OUT_OF_RANGE,
      fortran_serde_record_bind_slot(hrec, 99, &slot_val, 0u, 0u, NULL, NULL));
  ASSERT_EQ(FORTRAN_SERDE_OK, fortran_serde_fault_inject_after(1));
  ASSERT_EQ(
      FORTRAN_SERDE_ERROR_MEMORY,
      fortran_serde_record_bind_slot(hrec, 1, &slot_val, 0u, 0u, NULL, NULL));
  ASSERT_EQ(FORTRAN_SERDE_OK, fs_p2_reset_alloc());

  ASSERT_EQ(FORTRAN_SERDE_OK,
            fortran_serde_record_bind_slot(hrec, 1, &slot_val, 0u, 0u,
                                           &slot_nulls[0], NULL));
  ASSERT_EQ(FORTRAN_SERDE_OK,
            fs_resolve_field_ptrs(smeta, 0u, NULL, rec_raw, 1u, &dptr, &cap,
                                  &nptr, &cptr));
  ASSERT_EQ(4u, (unsigned)cap);
  ASSERT_EQ(&slot_nulls[0], nptr);
  ASSERT_EQ(FORTRAN_SERDE_ERROR_NULL_POINTER,
            fs_resolve_field_ptrs(smeta, 1u, NULL, rec_raw, 0u, &dptr, &cap,
                                  &nptr, &cptr));

  ASSERT_EQ(FORTRAN_SERDE_OK,
            fortran_serde_record_bind_slot(hrec, 2, &slot_val, 0u, 4u,
                                           slot_nulls, &slot_cnt));
  ASSERT_EQ(FORTRAN_SERDE_OK,
            fs_resolve_field_ptrs(smeta, 1u, NULL, rec_raw, 1u, &dptr, &cap,
                                  &nptr, &cptr));
  ASSERT_EQ(3u, (unsigned)cap);
  ASSERT_EQ(&slot_nulls[1], nptr);
  ASSERT_EQ(&slot_cnt, cptr);

  for (step = 1; step <= 4; step++) {
    fortran_serde_i32_t hr2 = 0;
    ASSERT_EQ(FORTRAN_SERDE_OK, fortran_serde_fault_inject_after(step));
    rc = fortran_serde_record_create(hm, &hr2);
    ASSERT_EQ(FORTRAN_SERDE_OK, fs_p2_reset_alloc());
    if (rc == FORTRAN_SERDE_OK) {
      ASSERT_EQ(FORTRAN_SERDE_OK, fortran_serde_record_free(hr2));
      break;
    }
    ASSERT_EQ(FORTRAN_SERDE_ERROR_MEMORY, rc);
  }
  nfill = fs_p2_fill_handles(fill, 300);
  {
    fortran_serde_i32_t hr_full = 0;
    ASSERT_EQ(FORTRAN_SERDE_ERROR_HANDLE_TABLE_FULL,
              fortran_serde_record_create(hm, &hr_full));
  }
  ASSERT_EQ(FORTRAN_SERDE_OK, fs_p2_drain_handles(fill, nfill));

  ASSERT_EQ(FORTRAN_SERDE_OK, fortran_serde_struct_free(hm));
  ASSERT_EQ(
      FORTRAN_SERDE_ERROR_STALE_HANDLE,
      fortran_serde_record_bind_slot(hrec, 1, &slot_val, 4u, 0u, NULL, NULL));
  ASSERT_EQ(FORTRAN_SERDE_OK, fortran_serde_record_free(hrec));
  PASS();
}

/**
 * @brief Exhaustively tests `fs_decimal_to_cstr`, `fs_decimal_from_cstr`, and
 * all 18 `fortran_serde_field_kind_t` serialize/deserialize/error paths in
 * `fortran_serde_struct_json.c`.
 *
 * @return `greatest_test_res` status.
 */
TEST test_decimal_and_all_scalar_vector_nested_kinds(void) {
  fortran_serde_decimal_t dec;
  char dbuf[48];
  fortran_serde_i32_t henum = 0, hchild = 0, hall = 0, hj = 0;
  fortran_serde_i32_t fidx = 0;
  fortran_serde_i32_t hrec_parent = 0, hrec_child = 0;
  test_all_kinds_pod_t in_pod, out_pod;
  fortran_serde_i64_t big_i64 =
      (fortran_serde_i64_t)500000 * (fortran_serde_i64_t)10000;
  char jbuf[1024];
  fortran_serde_u32_t olen = 0u;
  fortran_serde_i32_t fill[300];
  int nfill = 0;
  int step;
  fortran_serde_error_t rc;

  ASSERT_EQ(FORTRAN_SERDE_OK, fs_p2_reset_alloc());

  /* 1. fs_decimal_to_cstr & fs_decimal_from_cstr exhaustive coverage */
  ASSERT_EQ(FORTRAN_SERDE_ERROR_DECIMAL_OVERFLOW,
            fs_decimal_to_cstr(NULL, dbuf));
  memset(&dec, 0, sizeof(dec));
  ASSERT_EQ(FORTRAN_SERDE_ERROR_DECIMAL_OVERFLOW,
            fs_decimal_to_cstr(&dec, dbuf));
  dec.precision = 39u;
  ASSERT_EQ(FORTRAN_SERDE_ERROR_DECIMAL_OVERFLOW,
            fs_decimal_to_cstr(&dec, dbuf));
  dec.precision = 2u;
  dec.scale = 3u;
  ASSERT_EQ(FORTRAN_SERDE_ERROR_DECIMAL_OVERFLOW,
            fs_decimal_to_cstr(&dec, dbuf));

  memset(&dec, 0, sizeof(dec));
  dec.sign = 1u;
  dec.precision = 2u;
  dec.scale = 2u;
  dec.digits[0] = 5u;
  dec.digits[1] = 2u;
  ASSERT_EQ(FORTRAN_SERDE_OK, fs_decimal_to_cstr(&dec, dbuf));
  ASSERT_STR_EQ("-0.25", dbuf);

  dec.digits[0] = 10u;
  ASSERT_EQ(FORTRAN_SERDE_ERROR_DECIMAL_OVERFLOW,
            fs_decimal_to_cstr(&dec, dbuf));

  memset(&dec, 0, sizeof(dec));
  dec.precision = 2u;
  dec.scale = 0u;
  dec.digits[0] = 2u;
  dec.digits[1] = 4u;
  ASSERT_EQ(FORTRAN_SERDE_OK, fs_decimal_to_cstr(&dec, dbuf));
  ASSERT_STR_EQ("42", dbuf);
  dec.digits[1] = 12u;
  ASSERT_EQ(FORTRAN_SERDE_ERROR_DECIMAL_OVERFLOW,
            fs_decimal_to_cstr(&dec, dbuf));

  ASSERT_EQ(FORTRAN_SERDE_ERROR_NULL_POINTER, fs_decimal_from_cstr(NULL, &dec));
  ASSERT_EQ(FORTRAN_SERDE_ERROR_NULL_POINTER,
            fs_decimal_from_cstr("1.0", NULL));
  ASSERT_EQ(FORTRAN_SERDE_OK, fs_decimal_from_cstr("  -12.34  ", &dec));
  ASSERT_EQ(1u, (unsigned)dec.sign);
  ASSERT_EQ(4u, (unsigned)dec.precision);
  ASSERT_EQ(2u, (unsigned)dec.scale);
  ASSERT_EQ(FORTRAN_SERDE_OK, fs_decimal_from_cstr("+0.00", &dec));
  ASSERT_EQ(0u, (unsigned)dec.sign);
  ASSERT_EQ(FORTRAN_SERDE_OK, fs_decimal_from_cstr("-0.0", &dec));
  ASSERT_EQ(0u, (unsigned)dec.sign);
  ASSERT_EQ(FORTRAN_SERDE_ERROR_DECIMAL_OVERFLOW,
            fs_decimal_from_cstr("1.2.3", &dec));
  ASSERT_EQ(
      FORTRAN_SERDE_ERROR_DECIMAL_OVERFLOW,
      fs_decimal_from_cstr("123456789012345678901234567890123456789", &dec));
  ASSERT_EQ(FORTRAN_SERDE_ERROR_DECIMAL_OVERFLOW,
            fs_decimal_from_cstr("12/", &dec));
  ASSERT_EQ(FORTRAN_SERDE_ERROR_DECIMAL_OVERFLOW,
            fs_decimal_from_cstr("12a", &dec));
  ASSERT_EQ(FORTRAN_SERDE_ERROR_DECIMAL_OVERFLOW,
            fs_decimal_from_cstr("   ", &dec));
  ASSERT_EQ(FORTRAN_SERDE_ERROR_DECIMAL_OVERFLOW,
            fs_decimal_from_cstr(".", &dec));

  /* 2. Build enum + child + all-18-kinds struct */
  ASSERT_EQ(FORTRAN_SERDE_OK,
            fortran_serde_enum_create("KindEnum", 8u, FORTRAN_SERDE_CASE_NONE,
                                      0, &henum));
  ASSERT_EQ(FORTRAN_SERDE_OK, fortran_serde_enum_add_variant(
                                  henum, "K_ONE", 5u, 1, NULL, 0u, 0, NULL));

  ASSERT_EQ(FORTRAN_SERDE_OK,
            fortran_serde_struct_create(
                "ChildPod", 8u, (fortran_serde_u32_t)sizeof(test_child_pod_t),
                FORTRAN_SERDE_CASE_NONE, 0, &hchild));
  ASSERT_EQ(FORTRAN_SERDE_OK,
            fortran_serde_struct_add_field(
                hchild, "region_code", 11u, FORTRAN_SERDE_FKIND_I32,
                (fortran_serde_u32_t)offsetof(test_child_pod_t, region_code),
                4u, 1, NULL));
  ASSERT_EQ(FORTRAN_SERDE_OK,
            fortran_serde_struct_add_field(
                hchild, "tag", 3u, FORTRAN_SERDE_FKIND_FSTR,
                (fortran_serde_u32_t)offsetof(test_child_pod_t, tag), 8u, 0,
                NULL));

  ASSERT_EQ(FORTRAN_SERDE_OK,
            fortran_serde_struct_create(
                "AllKinds", 8u,
                (fortran_serde_u32_t)sizeof(test_all_kinds_pod_t),
                FORTRAN_SERDE_CASE_NONE, 0, &hall));
  ASSERT_EQ(FORTRAN_SERDE_OK,
            fortran_serde_struct_add_field(
                hall, "v_i8", 4u, FORTRAN_SERDE_FKIND_I8,
                (fortran_serde_u32_t)offsetof(test_all_kinds_pod_t, v_i8), 1u,
                0, NULL));
  ASSERT_EQ(FORTRAN_SERDE_OK,
            fortran_serde_struct_add_field(
                hall, "v_i16", 5u, FORTRAN_SERDE_FKIND_I16,
                (fortran_serde_u32_t)offsetof(test_all_kinds_pod_t, v_i16), 2u,
                0, NULL));
  ASSERT_EQ(FORTRAN_SERDE_OK,
            fortran_serde_struct_add_field(
                hall, "v_i32", 5u, FORTRAN_SERDE_FKIND_I32,
                (fortran_serde_u32_t)offsetof(test_all_kinds_pod_t, v_i32), 4u,
                0, NULL));
  ASSERT_EQ(FORTRAN_SERDE_OK,
            fortran_serde_struct_add_field(
                hall, "v_i64", 5u, FORTRAN_SERDE_FKIND_I64,
                (fortran_serde_u32_t)offsetof(test_all_kinds_pod_t, v_i64), 8u,
                0, NULL));
  ASSERT_EQ(FORTRAN_SERDE_OK,
            fortran_serde_struct_add_field(
                hall, "v_i128", 6u, FORTRAN_SERDE_FKIND_I128,
                (fortran_serde_u32_t)offsetof(test_all_kinds_pod_t, v_i128),
                16u, 0, NULL));
  ASSERT_EQ(FORTRAN_SERDE_OK,
            fortran_serde_struct_add_field(
                hall, "v_f32", 5u, FORTRAN_SERDE_FKIND_F32,
                (fortran_serde_u32_t)offsetof(test_all_kinds_pod_t, v_f32), 4u,
                0, NULL));
  ASSERT_EQ(FORTRAN_SERDE_OK,
            fortran_serde_struct_add_field(
                hall, "v_f64", 5u, FORTRAN_SERDE_FKIND_F64,
                (fortran_serde_u32_t)offsetof(test_all_kinds_pod_t, v_f64), 8u,
                0, NULL));
  ASSERT_EQ(FORTRAN_SERDE_OK,
            fortran_serde_struct_add_field(
                hall, "v_bool1", 7u, FORTRAN_SERDE_FKIND_BOOL,
                (fortran_serde_u32_t)offsetof(test_all_kinds_pod_t, v_bool1),
                1u, 0, NULL));
  ASSERT_EQ(FORTRAN_SERDE_OK,
            fortran_serde_struct_add_field(
                hall, "v_bool4", 7u, FORTRAN_SERDE_FKIND_BOOL,
                (fortran_serde_u32_t)offsetof(test_all_kinds_pod_t, v_bool4),
                4u, 0, NULL));
  ASSERT_EQ(FORTRAN_SERDE_OK,
            fortran_serde_struct_add_field(
                hall, "v_fstr", 6u, FORTRAN_SERDE_FKIND_FSTR,
                (fortran_serde_u32_t)offsetof(test_all_kinds_pod_t, v_fstr), 8u,
                0, NULL));
  ASSERT_EQ(FORTRAN_SERDE_OK,
            fortran_serde_struct_add_field(
                hall, "v_cstr", 6u, FORTRAN_SERDE_FKIND_CSTR,
                (fortran_serde_u32_t)offsetof(test_all_kinds_pod_t, v_cstr), 8u,
                0, NULL));
  ASSERT_EQ(FORTRAN_SERDE_OK,
            fortran_serde_struct_add_field(
                hall, "v_a1", 4u, FORTRAN_SERDE_FKIND_A1,
                (fortran_serde_u32_t)offsetof(test_all_kinds_pod_t, v_a1), 16u,
                0, &fidx));
  ASSERT_EQ(FORTRAN_SERDE_OK,
            fortran_serde_struct_field_set_ref(hall, fidx, 0, 0, 4, -1));
  ASSERT_EQ(FORTRAN_SERDE_OK,
            fortran_serde_struct_add_field(
                hall, "v_a4", 4u, FORTRAN_SERDE_FKIND_A4,
                (fortran_serde_u32_t)offsetof(test_all_kinds_pod_t, v_a4), 8u,
                0, NULL));
  ASSERT_EQ(FORTRAN_SERDE_OK,
            fortran_serde_struct_add_field(
                hall, "v_cplx", 6u, FORTRAN_SERDE_FKIND_COMPLEX128,
                (fortran_serde_u32_t)offsetof(test_all_kinds_pod_t, v_cplx),
                16u, 0, NULL));
  ASSERT_EQ(FORTRAN_SERDE_OK,
            fortran_serde_struct_add_field(
                hall, "v_dec", 5u, FORTRAN_SERDE_FKIND_DECIMAL,
                (fortran_serde_u32_t)offsetof(test_all_kinds_pod_t, v_dec),
                (fortran_serde_u32_t)sizeof(fortran_serde_decimal_t), 0, NULL));
  ASSERT_EQ(FORTRAN_SERDE_OK,
            fortran_serde_struct_add_field(
                hall, "v_enum", 6u, FORTRAN_SERDE_FKIND_ENUM,
                (fortran_serde_u32_t)offsetof(test_all_kinds_pod_t, v_enum), 4u,
                0, &fidx));
  ASSERT_EQ(FORTRAN_SERDE_OK,
            fortran_serde_struct_field_set_ref(hall, fidx, henum, 0, 0, -1));
  ASSERT_EQ(FORTRAN_SERDE_OK,
            fortran_serde_struct_add_field(
                hall, "v_child", 7u, FORTRAN_SERDE_FKIND_STRUCT,
                (fortran_serde_u32_t)offsetof(test_all_kinds_pod_t, v_child),
                (fortran_serde_u32_t)sizeof(test_child_pod_t), 0, &fidx));
  ASSERT_EQ(FORTRAN_SERDE_OK,
            fortran_serde_struct_field_set_ref(hall, fidx, hchild, 0, 0, -1));
  ASSERT_EQ(FORTRAN_SERDE_OK,
            fortran_serde_struct_add_field(
                hall, "v_vi32", 6u, FORTRAN_SERDE_FKIND_VEC_I32,
                (fortran_serde_u32_t)offsetof(test_all_kinds_pod_t, v_vi32),
                12u, 0, &fidx));
  ASSERT_EQ(FORTRAN_SERDE_OK,
            fortran_serde_struct_field_set_ref(hall, fidx, 0, 0, 3, -1));
  ASSERT_EQ(FORTRAN_SERDE_OK,
            fortran_serde_struct_add_field(
                hall, "v_vf64", 6u, FORTRAN_SERDE_FKIND_VEC_F64,
                (fortran_serde_u32_t)offsetof(test_all_kinds_pod_t, v_vf64),
                24u, 0, &fidx));
  ASSERT_EQ(FORTRAN_SERDE_OK, fortran_serde_struct_field_set_ref(
                                  hall, fidx, 0, 0, 3,
                                  (fortran_serde_i32_t)offsetof(
                                      test_all_kinds_pod_t, v_vf64_cnt)));

  memset(&in_pod, 0, sizeof(in_pod));
  in_pod.v_i8 = -12;
  in_pod.v_i16 = 3200;
  in_pod.v_i32 = -100000;
  in_pod.v_i64 = big_i64;
  in_pod.v_i128.low = 123456789u;
  in_pod.v_i128.high = 0;
  in_pod.v_f32 = 2.5f;
  in_pod.v_f64 = -6.25;
  in_pod.v_bool1 = 1u;
  in_pod.v_bool4 = 0;
  memcpy(in_pod.v_fstr, "HI      ", 8u);
  strcpy(in_pod.v_cstr, "cstr");
  ASSERT_EQ(FORTRAN_SERDE_OK,
            fortran_serde_cstr_to_a1("AB", in_pod.v_a1, 4u, NULL));
  ASSERT_EQ(FORTRAN_SERDE_OK,
            fortran_serde_cstr_to_a4("HOLL", in_pod.v_a4, 8u, NULL));
  in_pod.v_cplx.re = 1.25;
  in_pod.v_cplx.im = -3.75;
  ASSERT_EQ(FORTRAN_SERDE_OK, fs_decimal_from_cstr("987.65", &in_pod.v_dec));
  in_pod.v_enum = 1;
  in_pod.v_child.region_code = 77;
  memcpy(in_pod.v_child.tag, "SUB     ", 8u);
  in_pod.v_vi32[0] = 1;
  in_pod.v_vi32[1] = 2;
  in_pod.v_vi32[2] = 3;
  in_pod.v_vf64[0] = 0.5;
  in_pod.v_vf64[1] = 1.5;
  in_pod.v_vf64_cnt = 2;

  /* Roundtrip all 18 kinds */
  ASSERT_EQ(FORTRAN_SERDE_OK,
            fortran_serde_struct_to_json_str(hall, &in_pod, 0, 0, jbuf,
                                             sizeof(jbuf), &olen));
  memset(&out_pod, 0, sizeof(out_pod));
  ASSERT_EQ(FORTRAN_SERDE_OK,
            fortran_serde_struct_from_json_str(hall, jbuf, olen, &out_pod, 0));
  ASSERT_EQ(-12, (int)out_pod.v_i8);
  ASSERT_EQ(3200, (int)out_pod.v_i16);
  ASSERT_EQ(-100000, out_pod.v_i32);
  ASSERT_EQ(big_i64, out_pod.v_i64);
  ASSERT_EQ(123456789u, (unsigned)out_pod.v_i128.low);
  ASSERT_EQ(1u, (unsigned)out_pod.v_bool1);
  ASSERT_EQ(0, out_pod.v_bool4);
  ASSERT_STR_EQ("cstr", out_pod.v_cstr);
  ASSERT_EQ(77, out_pod.v_child.region_code);
  ASSERT_EQ(2, out_pod.v_vf64_cnt);

  /* Also test bool1 = false and bool4 = true + full 8-byte CSTR without NUL */
  in_pod.v_bool1 = 0u;
  in_pod.v_bool4 = 1;
  memcpy(in_pod.v_cstr, "ABCDEFGH", 8u);
  ASSERT_EQ(FORTRAN_SERDE_OK,
            fortran_serde_struct_to_json_val(hall, &in_pod, 0, &hj));
  ASSERT_EQ(FORTRAN_SERDE_OK, fortran_serde_json_free(hj));
  strcpy(in_pod.v_cstr, "ok");

  /* OOM sweep across struct_to_json_val for all 18 kinds */
  for (step = 1; step <= 60; step++) {
    ASSERT_EQ(FORTRAN_SERDE_OK, fortran_serde_fault_inject_after(step));
    rc = fortran_serde_struct_to_json_val(hall, &in_pod, 0, &hj);
    ASSERT_EQ(FORTRAN_SERDE_OK, fs_p2_reset_alloc());
    if (rc == FORTRAN_SERDE_OK) {
      ASSERT_EQ(FORTRAN_SERDE_OK, fortran_serde_json_free(hj));
      break;
    }
    ASSERT_EQ(FORTRAN_SERDE_ERROR_MEMORY, rc);
  }

  /* Serialize errors on DECIMAL (bad precision) and ENUM (unmapped code) */
  in_pod.v_dec.precision = 0u;
  ASSERT_EQ(FORTRAN_SERDE_ERROR_DECIMAL_OVERFLOW,
            fortran_serde_struct_to_json_val(hall, &in_pod, 0, &hj));
  ASSERT_EQ(FORTRAN_SERDE_OK, fs_decimal_from_cstr("1.5", &in_pod.v_dec));
  in_pod.v_enum = 999;
  ASSERT_EQ(FORTRAN_SERDE_ERROR_UNKNOWN_ENUM_VARIANT,
            fortran_serde_struct_to_json_val(hall, &in_pod, 0, &hj));
  in_pod.v_enum = 1;

  /* Deserialize error & edge branches for every kind in fs_field_from_jval */
  ASSERT_EQ(FORTRAN_SERDE_OK, fortran_serde_struct_from_json_str(
                                  hall, "{\"v_bool1\":false,\"v_bool4\":true}",
                                  32u, &out_pod, 0));
  ASSERT_EQ(0u, (unsigned)out_pod.v_bool1);
  ASSERT_EQ(1, out_pod.v_bool4);

  ASSERT_EQ(FORTRAN_SERDE_ERROR_TYPE_MISMATCH,
            fortran_serde_struct_from_json_str(hall, "{\"v_i8\":\"x\"}", 12u,
                                               &out_pod, 0));
  ASSERT_EQ(FORTRAN_SERDE_ERROR_OVERFLOW,
            fortran_serde_struct_from_json_str(
                hall, "{\"v_i8\":18446744073709551615}", 29u, &out_pod, 0));
  ASSERT_EQ(FORTRAN_SERDE_ERROR_OVERFLOW,
            fortran_serde_struct_from_json_str(hall, "{\"v_i8\":-129}", 13u,
                                               &out_pod, 0));
  ASSERT_EQ(FORTRAN_SERDE_ERROR_OVERFLOW,
            fortran_serde_struct_from_json_str(hall, "{\"v_i8\":128}", 12u,
                                               &out_pod, 0));
  ASSERT_EQ(FORTRAN_SERDE_ERROR_OVERFLOW,
            fortran_serde_struct_from_json_str(hall, "{\"v_i16\":-32769}", 16u,
                                               &out_pod, 0));
  ASSERT_EQ(FORTRAN_SERDE_ERROR_OVERFLOW,
            fortran_serde_struct_from_json_str(hall, "{\"v_i16\":32768}", 15u,
                                               &out_pod, 0));
  ASSERT_EQ(FORTRAN_SERDE_ERROR_OVERFLOW,
            fortran_serde_struct_from_json_str(hall, "{\"v_i32\":-3000000000}",
                                               21u, &out_pod, 0));
  ASSERT_EQ(FORTRAN_SERDE_ERROR_OVERFLOW,
            fortran_serde_struct_from_json_str(hall, "{\"v_i32\":3000000000}",
                                               20u, &out_pod, 0));
  ASSERT_EQ(FORTRAN_SERDE_ERROR_TYPE_MISMATCH,
            fortran_serde_struct_from_json_str(hall, "{\"v_i128\":\"x\"}", 14u,
                                               &out_pod, 0));
  ASSERT_EQ(FORTRAN_SERDE_ERROR_OVERFLOW,
            fortran_serde_struct_from_json_str(
                hall, "{\"v_i128\":340282366920938463463374607431768211455}",
                50u, &out_pod, 0));
  ASSERT_EQ(FORTRAN_SERDE_ERROR_TYPE_MISMATCH,
            fortran_serde_struct_from_json_str(hall, "{\"v_f32\":\"x\"}", 13u,
                                               &out_pod, 0));
  ASSERT_EQ(FORTRAN_SERDE_ERROR_TYPE_MISMATCH,
            fortran_serde_struct_from_json_str(hall, "{\"v_bool1\":12}", 14u,
                                               &out_pod, 0));
  ASSERT_EQ(FORTRAN_SERDE_ERROR_TYPE_MISMATCH,
            fortran_serde_struct_from_json_str(hall, "{\"v_fstr\":12}", 13u,
                                               &out_pod, 0));
  ASSERT_EQ(FORTRAN_SERDE_ERROR_TRUNCATION,
            fortran_serde_struct_from_json_str(
                hall, "{\"v_cstr\":\"12345678\"}", 21u, &out_pod, 0));

  ASSERT_EQ(FORTRAN_SERDE_OK, fortran_serde_struct_from_json_str(
                                  hall, "{\"v_dec\":42.25}", 15u, &out_pod, 0));
  {
    JSON_Value *robj_v = NULL;
    JSON_Value *num_v = NULL;
    fortran_serde_i32_t hdom = 0;
    ASSERT_EQ(CDD_C_SUCCESS, cdd_json_value_init_object(&robj_v));
    ASSERT_EQ(CDD_C_SUCCESS, cdd_json_value_init_number(12.5, &num_v));
    ASSERT_EQ(NULL, num_v->raw_num_str);
    ASSERT_EQ(CDD_C_SUCCESS,
              cdd_json_object_set_value(robj_v->object_val, "v_dec", num_v));
    ASSERT_EQ(FORTRAN_SERDE_OK, fs_wrap_owned_json(robj_v, &hdom));
    ASSERT_EQ(FORTRAN_SERDE_OK,
              fortran_serde_struct_from_json_val(hall, hdom, &out_pod, 0));
    ASSERT_EQ(FORTRAN_SERDE_OK, fortran_serde_json_free(hdom));
  }
  ASSERT_EQ(FORTRAN_SERDE_ERROR_TYPE_MISMATCH,
            fortran_serde_struct_from_json_str(hall, "{\"v_dec\":true}", 14u,
                                               &out_pod, 0));
  ASSERT_EQ(FORTRAN_SERDE_ERROR_TYPE_MISMATCH,
            fortran_serde_struct_from_json_str(hall, "{\"v_child\":12}", 14u,
                                               &out_pod, 0));
  ASSERT_EQ(FORTRAN_SERDE_ERROR_TYPE_MISMATCH,
            fortran_serde_struct_from_json_str(hall, "{\"v_vi32\":12}", 14u,
                                               &out_pod, 0));
  ASSERT_EQ(FORTRAN_SERDE_ERROR_BUFFER_TOO_SMALL,
            fortran_serde_struct_from_json_str(hall, "{\"v_vi32\":[1,2,3,4]}",
                                               20u, &out_pod, 0));
  ASSERT_EQ(FORTRAN_SERDE_ERROR_TYPE_MISMATCH,
            fortran_serde_struct_from_json_str(hall, "{\"v_vi32\":[\"x\"]}",
                                               16u, &out_pod, 0));
  ASSERT_EQ(FORTRAN_SERDE_ERROR_TYPE_MISMATCH,
            fortran_serde_struct_from_json_str(hall, "{\"v_vf64\":[\"x\"]}",
                                               16u, &out_pod, 0));

  /* Handle-table-full on COMPLEX128 and ENUM borrow in fs_field_from_jval */
  {
    fortran_serde_i32_t h_cplx_j = 0, h_enum_j = 0;
    ASSERT_EQ(FORTRAN_SERDE_OK,
              fortran_serde_json_parse_str(
                  "{\"v_cplx\":{\"re\":1.0,\"im\":2.0}}", 30u, &h_cplx_j));
    ASSERT_EQ(FORTRAN_SERDE_OK, fortran_serde_json_parse_str(
                                    "{\"v_enum\":\"K_ONE\"}", 18u, &h_enum_j));
    nfill = fs_p2_fill_handles(fill, 300);
    ASSERT_EQ(FORTRAN_SERDE_ERROR_HANDLE_TABLE_FULL,
              fortran_serde_struct_from_json_val(hall, h_cplx_j, &out_pod, 0));
    ASSERT_EQ(FORTRAN_SERDE_ERROR_HANDLE_TABLE_FULL,
              fortran_serde_struct_from_json_val(hall, h_enum_j, &out_pod, 0));
    ASSERT_EQ(FORTRAN_SERDE_ERROR_HANDLE_TABLE_FULL,
              fortran_serde_struct_to_json_val(hall, &in_pod, 0, &hj));
    ASSERT_EQ(FORTRAN_SERDE_OK, fs_p2_drain_handles(fill, nfill));
    ASSERT_EQ(FORTRAN_SERDE_OK, fortran_serde_json_free(h_cplx_j));
    ASSERT_EQ(FORTRAN_SERDE_OK, fortran_serde_json_free(h_enum_j));
  }

  /* 3. Nested FKIND_STRUCT inside RECORD_BINDING (both normal and flattened) */
  {
    fortran_serde_i32_t hp = 0;
    fortran_serde_i32_t parent_id = 55;
    fortran_serde_i32_t child_rc = 88;
    char child_tag[8];
    fortran_serde_i32_t bad_rec_handle = 0;

    memcpy(child_tag, "REC     ", 8u);
    ASSERT_EQ(FORTRAN_SERDE_OK,
              fortran_serde_struct_create("RecParent", 9u, 0u,
                                          FORTRAN_SERDE_CASE_NONE, 0, &hp));
    ASSERT_EQ(FORTRAN_SERDE_OK,
              fortran_serde_struct_add_field(
                  hp, "pid", 3u, FORTRAN_SERDE_FKIND_I32, 0u, 4u, 1, NULL));
    ASSERT_EQ(FORTRAN_SERDE_OK,
              fortran_serde_struct_add_field(
                  hp, "sub", 3u, FORTRAN_SERDE_FKIND_STRUCT, 0u, 4u, 1, &fidx));
    ASSERT_EQ(FORTRAN_SERDE_OK,
              fortran_serde_struct_field_set_ref(hp, fidx, hchild, 0, 0, -1));

    ASSERT_EQ(FORTRAN_SERDE_OK,
              fortran_serde_record_create(hchild, &hrec_child));
    ASSERT_EQ(FORTRAN_SERDE_OK,
              fortran_serde_record_bind_slot(hrec_child, 1, &child_rc, 4u, 0u,
                                             NULL, NULL));
    ASSERT_EQ(FORTRAN_SERDE_OK,
              fortran_serde_record_bind_slot(hrec_child, 2, child_tag, 8u, 0u,
                                             NULL, NULL));

    ASSERT_EQ(FORTRAN_SERDE_OK, fortran_serde_record_create(hp, &hrec_parent));
    ASSERT_EQ(FORTRAN_SERDE_OK,
              fortran_serde_record_bind_slot(hrec_parent, 1, &parent_id, 4u, 0u,
                                             NULL, NULL));
    ASSERT_EQ(FORTRAN_SERDE_OK,
              fortran_serde_record_bind_slot(hrec_parent, 2, &hrec_child, 4u,
                                             0u, NULL, NULL));

    ASSERT_EQ(FORTRAN_SERDE_OK,
              fortran_serde_struct_validate(hp, NULL, hrec_parent));
    ASSERT_EQ(FORTRAN_SERDE_OK,
              fortran_serde_struct_to_json_val(hp, NULL, hrec_parent, &hj));
    child_rc = 0;
    ASSERT_EQ(FORTRAN_SERDE_OK,
              fortran_serde_struct_from_json_val(hp, hj, NULL, hrec_parent));
    ASSERT_EQ(88, child_rc);

    ASSERT_EQ(FORTRAN_SERDE_OK,
              fortran_serde_record_bind_slot(hrec_parent, 2, &bad_rec_handle,
                                             4u, 0u, NULL, NULL));
    ASSERT_EQ(FORTRAN_SERDE_ERROR_INVALID_HANDLE,
              fortran_serde_struct_from_json_val(hp, hj, NULL, hrec_parent));
    ASSERT_EQ(FORTRAN_SERDE_OK, fortran_serde_json_free(hj));

    ASSERT_EQ(FORTRAN_SERDE_OK,
              fortran_serde_struct_field_set_ref(hp, 2, 0, 0, 0, -1));
    ASSERT_EQ(FORTRAN_SERDE_ERROR_INVALID_HANDLE,
              fortran_serde_struct_validate(hp, NULL, hrec_parent));
    ASSERT_EQ(FORTRAN_SERDE_ERROR_INVALID_HANDLE,
              fortran_serde_struct_from_json_str(hp, "{\"pid\":1,\"sub\":{}}",
                                                 18u, NULL, hrec_parent));

    ASSERT_EQ(FORTRAN_SERDE_OK,
              fortran_serde_struct_field_set_ref(hp, 2, hchild, 0, 0, -1));
    ASSERT_EQ(FORTRAN_SERDE_OK,
              fortran_serde_struct_field_set_serde(
                  hp, 2, NULL, 0u, NULL, 0u, 0, 0, FORTRAN_SERDE_SKIP_IF_NONE,
                  1, 0, -1, NULL, 0u));
    ASSERT_EQ(FORTRAN_SERDE_ERROR_INVALID_HANDLE,
              fortran_serde_struct_from_json_str(
                  hp, "{\"pid\":5,\"region_code\":99,\"tag\":\"OK\"}", 37u,
                  NULL, hrec_parent));
    ASSERT_EQ(FORTRAN_SERDE_OK,
              fortran_serde_record_bind_slot(hrec_parent, 2, &hrec_child, 4u,
                                             0u, NULL, NULL));
    ASSERT_EQ(FORTRAN_SERDE_OK,
              fortran_serde_struct_from_json_str(
                  hp, "{\"pid\":5,\"region_code\":99,\"tag\":\"OK\"}", 37u,
                  NULL, hrec_parent));
    ASSERT_EQ(99, child_rc);

    ASSERT_EQ(FORTRAN_SERDE_OK, fortran_serde_record_free(hrec_parent));
    ASSERT_EQ(FORTRAN_SERDE_OK, fortran_serde_record_free(hrec_child));
    ASSERT_EQ(FORTRAN_SERDE_OK, fortran_serde_struct_free(hp));
  }

  ASSERT_EQ(FORTRAN_SERDE_OK, fortran_serde_struct_free(hall));
  ASSERT_EQ(FORTRAN_SERDE_OK, fortran_serde_struct_free(hchild));
  ASSERT_EQ(FORTRAN_SERDE_OK, fortran_serde_enum_free(henum));
  PASS();
}

/**
 * @brief Exhaustively covers `fs_should_skip_field`,
 * `fs_validate_single_field`, `fs_check_pattern` (including OOM),
 * `fs_struct_row_to_jval`, `fs_struct_row_from_jobj`, and all public JSON/array
 * entry-point guards.
 *
 * @return `greatest_test_res` status.
 */
TEST test_skip_rules_validation_and_row_errors(void) {
  fortran_serde_i32_t hchild = 0, hm = 0, hj = 0, harr = 0, fidx = 0;
  test_skip_val_pod_t pod;
  struct fs_struct_meta *smeta = NULL;
  char jbuf[512];
  fortran_serde_u32_t olen = 0u;
  fortran_serde_i32_t cnt = 0;
  int step;
  fortran_serde_error_t rc;

  ASSERT_EQ(FORTRAN_SERDE_OK, fs_p2_reset_alloc());

  ASSERT_EQ(FORTRAN_SERDE_OK,
            fortran_serde_struct_create(
                "ChildSV", 7u, (fortran_serde_u32_t)sizeof(test_child_pod_t),
                FORTRAN_SERDE_CASE_NONE, 0, &hchild));
  ASSERT_EQ(FORTRAN_SERDE_OK,
            fortran_serde_struct_add_field(
                hchild, "region_code", 11u, FORTRAN_SERDE_FKIND_I32,
                (fortran_serde_u32_t)offsetof(test_child_pod_t, region_code),
                4u, 1, NULL));
  ASSERT_EQ(FORTRAN_SERDE_OK,
            fortran_serde_struct_add_field(
                hchild, "tag", 3u, FORTRAN_SERDE_FKIND_FSTR,
                (fortran_serde_u32_t)offsetof(test_child_pod_t, tag), 8u, 0,
                NULL));

  /* 1. SKIP_IF_ZERO across all numeric/bool/fallthrough kinds */
  ASSERT_EQ(FORTRAN_SERDE_OK,
            fortran_serde_struct_create(
                "SkipZero", 8u,
                (fortran_serde_u32_t)sizeof(test_skip_val_pod_t),
                FORTRAN_SERDE_CASE_NONE, 0, &hm));
  ASSERT_EQ(FORTRAN_SERDE_OK,
            fortran_serde_struct_add_field(
                hm, "i8_v", 4u, FORTRAN_SERDE_FKIND_I8,
                (fortran_serde_u32_t)offsetof(test_skip_val_pod_t, i8_v), 1u, 0,
                &fidx));
  ASSERT_EQ(FORTRAN_SERDE_OK,
            fortran_serde_struct_field_set_serde(
                hm, fidx, NULL, 0u, NULL, 0u, 0, 0, FORTRAN_SERDE_SKIP_IF_ZERO,
                0, 0, -1, NULL, 0u));
  ASSERT_EQ(FORTRAN_SERDE_OK,
            fortran_serde_struct_add_field(
                hm, "i16_v", 5u, FORTRAN_SERDE_FKIND_I16,
                (fortran_serde_u32_t)offsetof(test_skip_val_pod_t, i16_v), 2u,
                0, &fidx));
  ASSERT_EQ(FORTRAN_SERDE_OK,
            fortran_serde_struct_field_set_serde(
                hm, fidx, NULL, 0u, NULL, 0u, 0, 0, FORTRAN_SERDE_SKIP_IF_ZERO,
                0, 0, -1, NULL, 0u));
  ASSERT_EQ(FORTRAN_SERDE_OK,
            fortran_serde_struct_add_field(
                hm, "i32_v", 5u, FORTRAN_SERDE_FKIND_I32,
                (fortran_serde_u32_t)offsetof(test_skip_val_pod_t, i32_v), 4u,
                0, &fidx));
  ASSERT_EQ(FORTRAN_SERDE_OK,
            fortran_serde_struct_field_set_serde(
                hm, fidx, NULL, 0u, NULL, 0u, 0, 0, FORTRAN_SERDE_SKIP_IF_ZERO,
                0, 0, -1, NULL, 0u));
  ASSERT_EQ(FORTRAN_SERDE_OK,
            fortran_serde_struct_add_field(
                hm, "i64_v", 5u, FORTRAN_SERDE_FKIND_I64,
                (fortran_serde_u32_t)offsetof(test_skip_val_pod_t, i64_v), 8u,
                0, &fidx));
  ASSERT_EQ(FORTRAN_SERDE_OK,
            fortran_serde_struct_field_set_serde(
                hm, fidx, NULL, 0u, NULL, 0u, 0, 0, FORTRAN_SERDE_SKIP_IF_ZERO,
                0, 0, -1, NULL, 0u));
  ASSERT_EQ(FORTRAN_SERDE_OK,
            fortran_serde_struct_add_field(
                hm, "f32_v", 5u, FORTRAN_SERDE_FKIND_F32,
                (fortran_serde_u32_t)offsetof(test_skip_val_pod_t, f32_v), 4u,
                0, &fidx));
  ASSERT_EQ(FORTRAN_SERDE_OK,
            fortran_serde_struct_field_set_serde(
                hm, fidx, NULL, 0u, NULL, 0u, 0, 0, FORTRAN_SERDE_SKIP_IF_ZERO,
                0, 0, -1, NULL, 0u));
  ASSERT_EQ(FORTRAN_SERDE_OK,
            fortran_serde_struct_add_field(
                hm, "f64_v", 5u, FORTRAN_SERDE_FKIND_F64,
                (fortran_serde_u32_t)offsetof(test_skip_val_pod_t, f64_v), 8u,
                0, &fidx));
  ASSERT_EQ(FORTRAN_SERDE_OK,
            fortran_serde_struct_field_set_serde(
                hm, fidx, NULL, 0u, NULL, 0u, 0, 0, FORTRAN_SERDE_SKIP_IF_ZERO,
                0, 0, -1, NULL, 0u));
  ASSERT_EQ(FORTRAN_SERDE_OK,
            fortran_serde_struct_add_field(
                hm, "b1_v", 4u, FORTRAN_SERDE_FKIND_BOOL,
                (fortran_serde_u32_t)offsetof(test_skip_val_pod_t, b1_v), 1u, 0,
                &fidx));
  ASSERT_EQ(FORTRAN_SERDE_OK,
            fortran_serde_struct_field_set_serde(
                hm, fidx, NULL, 0u, NULL, 0u, 0, 0, FORTRAN_SERDE_SKIP_IF_ZERO,
                0, 0, -1, NULL, 0u));
  ASSERT_EQ(FORTRAN_SERDE_OK,
            fortran_serde_struct_add_field(
                hm, "b4_v", 4u, FORTRAN_SERDE_FKIND_BOOL,
                (fortran_serde_u32_t)offsetof(test_skip_val_pod_t, b4_v), 4u, 0,
                &fidx));
  ASSERT_EQ(FORTRAN_SERDE_OK,
            fortran_serde_struct_field_set_serde(
                hm, fidx, NULL, 0u, NULL, 0u, 0, 0, FORTRAN_SERDE_SKIP_IF_ZERO,
                0, 0, -1, NULL, 0u));
  ASSERT_EQ(FORTRAN_SERDE_OK,
            fortran_serde_struct_add_field(
                hm, "fstr_v", 6u, FORTRAN_SERDE_FKIND_FSTR,
                (fortran_serde_u32_t)offsetof(test_skip_val_pod_t, fstr_v), 8u,
                0, &fidx));
  ASSERT_EQ(FORTRAN_SERDE_OK,
            fortran_serde_struct_field_set_serde(
                hm, fidx, NULL, 0u, NULL, 0u, 0, 0, FORTRAN_SERDE_SKIP_IF_ZERO,
                0, 0, -1, NULL, 0u));

  memset(&pod, 0, sizeof(pod));
  memcpy(pod.fstr_v, "        ", 8u);
  ASSERT_EQ(FORTRAN_SERDE_OK,
            fortran_serde_struct_to_json_val(hm, &pod, 0, &hj));
  ASSERT_EQ(FORTRAN_SERDE_OK, fortran_serde_json_free(hj));

  pod.i8_v = 1;
  pod.i16_v = 1;
  pod.i32_v = 1;
  pod.i64_v = 1;
  pod.f32_v = 1.0f;
  pod.f64_v = 1.0;
  pod.b1_v = 1u;
  pod.b4_v = 1;
  ASSERT_EQ(FORTRAN_SERDE_OK,
            fortran_serde_struct_to_json_val(hm, &pod, 0, &hj));
  ASSERT_EQ(FORTRAN_SERDE_OK, fortran_serde_json_free(hj));
  ASSERT_EQ(FORTRAN_SERDE_OK, fortran_serde_struct_free(hm));

  /* 2. SKIP_IF_EMPTY, SKIP_IF_NULL, skip_ser, skip_de, nullable JSON null,
   * nullable flattened struct, and validation constraints */
  ASSERT_EQ(FORTRAN_SERDE_OK,
            fortran_serde_struct_create(
                "SkipEmptyVal", 12u,
                (fortran_serde_u32_t)sizeof(test_skip_val_pod_t),
                FORTRAN_SERDE_CASE_NONE, 1, &hm));
  ASSERT_EQ(FORTRAN_SERDE_OK,
            fortran_serde_struct_add_field(
                hm, "i32_v", 5u, FORTRAN_SERDE_FKIND_I32,
                (fortran_serde_u32_t)offsetof(test_skip_val_pod_t, i32_v), 4u,
                0, &fidx));
  ASSERT_EQ(FORTRAN_SERDE_OK,
            fortran_serde_struct_field_set_serde(
                hm, fidx, NULL, 0u, NULL, 0u, 0, 0, FORTRAN_SERDE_SKIP_IF_EMPTY,
                1, 0, -1, NULL, 0u));
  ASSERT_EQ(FORTRAN_SERDE_OK,
            fortran_serde_struct_field_set_constraints(
                hm, fidx, 1, 0.0, 1, 1, 100.0, 1, 0, 0u, 0, 0u, 0, NULL, 0u));

  ASSERT_EQ(FORTRAN_SERDE_OK,
            fortran_serde_struct_add_field(
                hm, "fstr_v", 6u, FORTRAN_SERDE_FKIND_FSTR,
                (fortran_serde_u32_t)offsetof(test_skip_val_pod_t, fstr_v), 8u,
                0, &fidx));
  ASSERT_EQ(
      FORTRAN_SERDE_OK,
      fortran_serde_struct_field_set_serde(
          hm, fidx, NULL, 0u, NULL, 0u, 0, 0, FORTRAN_SERDE_SKIP_IF_EMPTY, 0, 1,
          (fortran_serde_i32_t)offsetof(test_skip_val_pod_t, is_null_flag),
          NULL, 0u));
  ASSERT_EQ(FORTRAN_SERDE_OK,
            fortran_serde_struct_field_set_constraints(
                hm, fidx, 0, 0.0, 0, 0, 0.0, 0, 1, 2u, 1, 6u, 0, "^AB", 3u));

  ASSERT_EQ(FORTRAN_SERDE_OK,
            fortran_serde_struct_add_field(
                hm, "a1_v", 4u, FORTRAN_SERDE_FKIND_A1,
                (fortran_serde_u32_t)offsetof(test_skip_val_pod_t, a1_v), 16u,
                0, &fidx));
  ASSERT_EQ(FORTRAN_SERDE_OK,
            fortran_serde_struct_field_set_ref(hm, fidx, 0, 0, 4, -1));
  ASSERT_EQ(FORTRAN_SERDE_OK,
            fortran_serde_struct_field_set_serde(
                hm, fidx, NULL, 0u, NULL, 0u, 0, 0, FORTRAN_SERDE_SKIP_IF_EMPTY,
                0, 0, -1, NULL, 0u));

  ASSERT_EQ(FORTRAN_SERDE_OK,
            fortran_serde_struct_add_field(
                hm, "vi_v", 4u, FORTRAN_SERDE_FKIND_VEC_I32,
                (fortran_serde_u32_t)offsetof(test_skip_val_pod_t, vi_v), 16u,
                0, &fidx));
  ASSERT_EQ(FORTRAN_SERDE_OK,
            fortran_serde_struct_field_set_ref(
                hm, fidx, 0, 0, 4,
                (fortran_serde_i32_t)offsetof(test_skip_val_pod_t, vi_cnt)));
  ASSERT_EQ(FORTRAN_SERDE_OK,
            fortran_serde_struct_field_set_serde(
                hm, fidx, NULL, 0u, NULL, 0u, 0, 0, FORTRAN_SERDE_SKIP_IF_EMPTY,
                0, 0, -1, NULL, 0u));
  ASSERT_EQ(FORTRAN_SERDE_OK,
            fortran_serde_struct_field_set_constraints(
                hm, fidx, 0, 0.0, 0, 0, 0.0, 0, 1, 2u, 1, 3u, 1, NULL, 0u));

  ASSERT_EQ(FORTRAN_SERDE_OK,
            fortran_serde_struct_add_field(
                hm, "vd_v", 4u, FORTRAN_SERDE_FKIND_VEC_F64,
                (fortran_serde_u32_t)offsetof(test_skip_val_pod_t, vd_v), 24u,
                0, &fidx));
  ASSERT_EQ(FORTRAN_SERDE_OK,
            fortran_serde_struct_field_set_ref(hm, fidx, 0, 0, 3, -1));
  ASSERT_EQ(FORTRAN_SERDE_OK,
            fortran_serde_struct_field_set_serde(
                hm, fidx, NULL, 0u, NULL, 0u, 0, 0, FORTRAN_SERDE_SKIP_IF_EMPTY,
                0, 0, -1, NULL, 0u));
  ASSERT_EQ(FORTRAN_SERDE_OK,
            fortran_serde_struct_field_set_constraints(
                hm, fidx, 0, 0.0, 0, 0, 0.0, 0, 0, 0u, 0, 0u, 1, NULL, 0u));

  ASSERT_EQ(FORTRAN_SERDE_OK,
            fortran_serde_struct_add_field(
                hm, "i64_v", 5u, FORTRAN_SERDE_FKIND_I64,
                (fortran_serde_u32_t)offsetof(test_skip_val_pod_t, i64_v), 8u,
                0, &fidx));
  ASSERT_EQ(FORTRAN_SERDE_OK,
            fortran_serde_struct_field_set_serde(
                hm, fidx, NULL, 0u, NULL, 0u, 1, 0, FORTRAN_SERDE_SKIP_IF_NONE,
                0, 0, -1, NULL, 0u));
  ASSERT_EQ(FORTRAN_SERDE_OK,
            fortran_serde_struct_add_field(
                hm, "i16_v", 5u, FORTRAN_SERDE_FKIND_I16,
                (fortran_serde_u32_t)offsetof(test_skip_val_pod_t, i16_v), 2u,
                0, &fidx));
  ASSERT_EQ(FORTRAN_SERDE_OK,
            fortran_serde_struct_field_set_serde(
                hm, fidx, NULL, 0u, NULL, 0u, 1, 1, FORTRAN_SERDE_SKIP_IF_NONE,
                0, 0, -1, NULL, 0u));

  ASSERT_EQ(FORTRAN_SERDE_OK,
            fortran_serde_struct_add_field(
                hm, "f32_v", 5u, FORTRAN_SERDE_FKIND_F32,
                (fortran_serde_u32_t)offsetof(test_skip_val_pod_t, f32_v), 4u,
                0, &fidx));
  ASSERT_EQ(FORTRAN_SERDE_OK,
            fortran_serde_struct_field_set_serde(
                hm, fidx, NULL, 0u, NULL, 0u, 0, 1, FORTRAN_SERDE_SKIP_IF_NULL,
                0, 1, -1, NULL, 0u));

  ASSERT_EQ(FORTRAN_SERDE_OK,
            fortran_serde_struct_add_field(
                hm, "child_v", 7u, FORTRAN_SERDE_FKIND_STRUCT,
                (fortran_serde_u32_t)offsetof(test_skip_val_pod_t, child_v),
                (fortran_serde_u32_t)sizeof(test_child_pod_t), 0, &fidx));
  ASSERT_EQ(FORTRAN_SERDE_OK,
            fortran_serde_struct_field_set_ref(hm, fidx, hchild, 0, 0, -1));
  ASSERT_EQ(
      FORTRAN_SERDE_OK,
      fortran_serde_struct_field_set_serde(
          hm, fidx, NULL, 0u, NULL, 0u, 0, 0, FORTRAN_SERDE_SKIP_IF_NONE, 1, 1,
          (fortran_serde_i32_t)offsetof(test_skip_val_pod_t, is_null_flag),
          NULL, 0u));

  memset(&pod, 0, sizeof(pod));
  pod.i32_v = 50;
  memcpy(pod.fstr_v, "ABCD    ", 8u);
  ASSERT_EQ(FORTRAN_SERDE_OK, fortran_serde_cstr_to_a1("", pod.a1_v, 4u, NULL));
  pod.vi_cnt = 0;
  pod.vd_v[0] = 1.0;
  pod.vd_v[1] = 2.0;
  pod.vd_v[2] = 3.0;
  pod.is_null_flag = 1;

  ASSERT_EQ(FORTRAN_SERDE_OK,
            fortran_serde_struct_to_json_val(hm, &pod, 0, &hj));
  ASSERT_EQ(FORTRAN_SERDE_OK, fortran_serde_json_free(hj));

  pod.is_null_flag = 0;
  pod.child_v.region_code = 10;
  memcpy(pod.child_v.tag, "T       ", 8u);
  memcpy(pod.fstr_v, "        ", 8u);
  ASSERT_EQ(FORTRAN_SERDE_OK,
            fortran_serde_struct_to_json_val(hm, &pod, 0, &hj));
  ASSERT_EQ(FORTRAN_SERDE_OK, fortran_serde_json_free(hj));

  memcpy(pod.fstr_v, "ABCD    ", 8u);
  ASSERT_EQ(FORTRAN_SERDE_OK,
            fortran_serde_cstr_to_a1("XY", pod.a1_v, 4u, NULL));
  pod.vi_v[0] = 10;
  pod.vi_v[1] = 20;
  pod.vi_cnt = 2;
  ASSERT_EQ(FORTRAN_SERDE_OK,
            fortran_serde_struct_to_json_val(hm, &pod, 0, &hj));
  ASSERT_EQ(FORTRAN_SERDE_OK, fortran_serde_json_free(hj));

  pod.a1_v[0] = -5;
  ASSERT_EQ(FORTRAN_SERDE_ERROR_HOLLERITH_DECODE,
            fortran_serde_struct_to_json_val(hm, &pod, 0, &hj));
  ASSERT_EQ(FORTRAN_SERDE_OK,
            fortran_serde_cstr_to_a1("XY", pod.a1_v, 4u, NULL));

  pod.i32_v = 0;
  ASSERT_EQ(FORTRAN_SERDE_ERROR_VALIDATION_FAILED,
            fortran_serde_struct_validate(hm, &pod, 0));
  pod.i32_v = 100;
  ASSERT_EQ(FORTRAN_SERDE_ERROR_VALIDATION_FAILED,
            fortran_serde_struct_validate(hm, &pod, 0));
  pod.i32_v = 50;

  ASSERT_EQ(FORTRAN_SERDE_OK,
            fortran_serde_struct_field_set_constraints(
                hm, 1, 1, 0.0, 0, 1, 100.0, 0, 0, 0u, 0, 0u, 0, NULL, 0u));
  pod.i32_v = 101;
  ASSERT_EQ(FORTRAN_SERDE_ERROR_VALIDATION_FAILED,
            fortran_serde_struct_validate(hm, &pod, 0));
  pod.i32_v = 50;

  memcpy(pod.fstr_v, "A       ", 8u);
  ASSERT_EQ(FORTRAN_SERDE_ERROR_VALIDATION_FAILED,
            fortran_serde_struct_validate(hm, &pod, 0));
  memcpy(pod.fstr_v, "ABCDEFG ", 8u);
  ASSERT_EQ(FORTRAN_SERDE_ERROR_VALIDATION_FAILED,
            fortran_serde_struct_validate(hm, &pod, 0));
  memcpy(pod.fstr_v, "ZZZZ    ", 8u);
  ASSERT_EQ(FORTRAN_SERDE_ERROR_VALIDATION_FAILED,
            fortran_serde_struct_validate(hm, &pod, 0));
  memcpy(pod.fstr_v, "ABCD    ", 8u);

  for (step = 1; step <= 20; step++) {
    ASSERT_EQ(FORTRAN_SERDE_OK, fortran_serde_fault_inject_after(step));
    rc = fortran_serde_struct_validate(hm, &pod, 0);
    ASSERT_EQ(FORTRAN_SERDE_OK, fs_p2_reset_alloc());
    if (rc == FORTRAN_SERDE_OK) {
      break;
    }
    ASSERT_EQ(FORTRAN_SERDE_ERROR_MEMORY, rc);
  }

  pod.a1_v[0] = -1;
  ASSERT_EQ(FORTRAN_SERDE_ERROR_HOLLERITH_DECODE,
            fortran_serde_struct_validate(hm, &pod, 0));
  ASSERT_EQ(FORTRAN_SERDE_OK,
            fortran_serde_cstr_to_a1("XY", pod.a1_v, 4u, NULL));

  pod.vi_cnt = -1;
  ASSERT_EQ(FORTRAN_SERDE_ERROR_VALIDATION_FAILED,
            fortran_serde_struct_validate(hm, &pod, 0));
  pod.vi_cnt = 5;
  ASSERT_EQ(FORTRAN_SERDE_ERROR_VALIDATION_FAILED,
            fortran_serde_struct_validate(hm, &pod, 0));
  pod.vi_cnt = 1;
  ASSERT_EQ(FORTRAN_SERDE_ERROR_VALIDATION_FAILED,
            fortran_serde_struct_validate(hm, &pod, 0));
  pod.vi_cnt = 4;
  ASSERT_EQ(FORTRAN_SERDE_ERROR_VALIDATION_FAILED,
            fortran_serde_struct_validate(hm, &pod, 0));
  pod.vi_cnt = 2;
  pod.vi_v[0] = 7;
  pod.vi_v[1] = 7;
  ASSERT_EQ(FORTRAN_SERDE_ERROR_VALIDATION_FAILED,
            fortran_serde_struct_validate(hm, &pod, 0));
  pod.vi_v[1] = 8;

  pod.vd_v[0] = 2.0;
  pod.vd_v[1] = 2.0;
  ASSERT_EQ(FORTRAN_SERDE_ERROR_VALIDATION_FAILED,
            fortran_serde_struct_validate(hm, &pod, 0));
  pod.vd_v[1] = 4.0;

  ASSERT_EQ(
      FORTRAN_SERDE_OK,
      fortran_serde_struct_field_set_serde(
          hm, 2, NULL, 0u, NULL, 0u, 0, 0, FORTRAN_SERDE_SKIP_IF_NONE, 0, 0,
          (fortran_serde_i32_t)offsetof(test_skip_val_pod_t, is_null_flag),
          NULL, 0u));
  pod.is_null_flag = 1;
  ASSERT_EQ(FORTRAN_SERDE_ERROR_VALIDATION_FAILED,
            fortran_serde_struct_validate(hm, &pod, 0));
  ASSERT_EQ(
      FORTRAN_SERDE_OK,
      fortran_serde_struct_field_set_serde(
          hm, 2, NULL, 0u, NULL, 0u, 0, 0, FORTRAN_SERDE_SKIP_IF_NONE, 0, 1,
          (fortran_serde_i32_t)offsetof(test_skip_val_pod_t, is_null_flag),
          NULL, 0u));
  ASSERT_EQ(FORTRAN_SERDE_OK,
            fortran_serde_struct_to_json_val(hm, &pod, 0, &hj));
  ASSERT_EQ(FORTRAN_SERDE_OK, fortran_serde_json_free(hj));
  pod.is_null_flag = 0;

  /* 3. fs_struct_row_from_jobj: NULL jobj, deny_unknown, aliases, default_json,
   * JSON null into nullable/non-nullable, missing required, child errors */
  ASSERT_EQ(FORTRAN_SERDE_OK, fs_get_struct_meta(hm, &smeta));
  ASSERT_EQ(FORTRAN_SERDE_ERROR_TYPE_MISMATCH,
            fs_struct_row_from_jobj(smeta, NULL, &pod, NULL, 0u));

  ASSERT_EQ(FORTRAN_SERDE_ERROR_MISSING_REQUIRED_FIELD,
            fortran_serde_struct_from_json_str(hm, "{\"unknown_key\":1}", 17u,
                                               &pod, 0));
  ASSERT_EQ(
      FORTRAN_SERDE_ERROR_MISSING_REQUIRED_FIELD,
      fortran_serde_struct_from_json_str(hm, "{\"i32_v\":10}", 12u, &pod, 0));
  ASSERT_EQ(FORTRAN_SERDE_ERROR_TYPE_MISMATCH,
            fortran_serde_struct_from_json_str(
                hm, "{\"i32_v\":null,\"region_code\":1}", 30u, &pod, 0));
  ASSERT_EQ(FORTRAN_SERDE_OK,
            fortran_serde_struct_from_json_str(
                hm, "{\"fstr_v\":null,\"region_code\":1}", 31u, &pod, 0));
  ASSERT_EQ(1, pod.is_null_flag);

  ASSERT_EQ(FORTRAN_SERDE_OK,
            fortran_serde_struct_field_set_serde(
                hm, 2, "serF", 4u, "deF", 3u, 0, 0, FORTRAN_SERDE_SKIP_IF_NONE,
                0, 1, -1, NULL, 0u));
  ASSERT_EQ(FORTRAN_SERDE_OK,
            fortran_serde_struct_field_add_alias(hm, 2, "al1", 3u));
  ASSERT_EQ(FORTRAN_SERDE_OK,
            fortran_serde_struct_field_add_alias(hm, 2, "al2", 3u));
  ASSERT_EQ(FORTRAN_SERDE_OK,
            fortran_serde_struct_from_json_str(
                hm, "{\"deF\":null,\"region_code\":1}", 28u, &pod, 0));
  ASSERT_EQ(FORTRAN_SERDE_OK,
            fortran_serde_struct_from_json_str(
                hm, "{\"serF\":\"ABCD\",\"region_code\":1}", 31u, &pod, 0));
  ASSERT_EQ(FORTRAN_SERDE_OK,
            fortran_serde_struct_from_json_str(
                hm, "{\"al2\":\"ABCD\",\"region_code\":1}", 30u, &pod, 0));

  ASSERT_EQ(FORTRAN_SERDE_OK,
            fortran_serde_struct_field_set_serde(hm, 1, NULL, 0u, NULL, 0u, 0,
                                                 0, FORTRAN_SERDE_SKIP_IF_NONE,
                                                 0, 0, -1, "{bad", 4u));
  ASSERT_EQ(FORTRAN_SERDE_ERROR_PARSE,
            fortran_serde_struct_from_json_str(
                hm, "{\"deF\":\"ABCD\",\"region_code\":1}", 30u, &pod, 0));
  ASSERT_EQ(FORTRAN_SERDE_OK,
            fortran_serde_struct_field_set_serde(hm, 1, NULL, 0u, NULL, 0u, 0,
                                                 0, FORTRAN_SERDE_SKIP_IF_NONE,
                                                 0, 0, -1, "\"wrong\"", 7u));
  ASSERT_EQ(FORTRAN_SERDE_ERROR_TYPE_MISMATCH,
            fortran_serde_struct_from_json_str(
                hm, "{\"deF\":\"ABCD\",\"region_code\":1}", 30u, &pod, 0));
  ASSERT_EQ(FORTRAN_SERDE_OK,
            fortran_serde_struct_field_set_serde(hm, 1, NULL, 0u, NULL, 0u, 0,
                                                 0, FORTRAN_SERDE_SKIP_IF_NONE,
                                                 0, 0, -1, "-5", 2u));
  ASSERT_EQ(FORTRAN_SERDE_ERROR_VALIDATION_FAILED,
            fortran_serde_struct_from_json_str(
                hm, "{\"deF\":\"ABCD\",\"region_code\":1}", 30u, &pod, 0));

  ASSERT_EQ(FORTRAN_SERDE_OK,
            fortran_serde_struct_field_set_ref(hm, 9, 0, 0, 0, -1));
  ASSERT_EQ(FORTRAN_SERDE_ERROR_MISSING_REQUIRED_FIELD,
            fortran_serde_struct_from_json_str(hm, "{\"zzz\":1}", 9u, &pod, 0));
  ASSERT_EQ(
      FORTRAN_SERDE_ERROR_INVALID_HANDLE,
      fortran_serde_struct_from_json_str(hm, "{\"i32_v\":5}", 11u, &pod, 0));
  ASSERT_EQ(FORTRAN_SERDE_OK,
            fortran_serde_struct_field_set_ref(hm, 9, hchild, 0, 0, -1));

  ASSERT_EQ(FORTRAN_SERDE_OK,
            fortran_serde_struct_field_set_serde(hm, 1, NULL, 0u, NULL, 0u, 0,
                                                 0, FORTRAN_SERDE_SKIP_IF_NONE,
                                                 0, 0, -1, "10", 2u));
  pod.i32_v = 10;
  memcpy(pod.fstr_v, "ABCD    ", 8u);
  pod.vi_cnt = 2;
  pod.vi_v[0] = 1;
  pod.vi_v[1] = 2;
  pod.vd_v[0] = 1.0;
  pod.vd_v[1] = 2.0;
  pod.vd_v[2] = 3.0;
  pod.child_v.region_code = 7;
  memcpy(pod.child_v.tag, "TG      ", 8u);
  ASSERT_EQ(FORTRAN_SERDE_OK, fortran_serde_struct_set_container_opts(
                                  hm, -1, -1, NULL, 0u, NULL, 0u, "ktag", 4u));
  for (step = 1; step <= 45; step++) {
    ASSERT_EQ(FORTRAN_SERDE_OK, fortran_serde_fault_inject_after(step));
    rc = fortran_serde_struct_to_json_val(hm, &pod, 0, &hj);
    ASSERT_EQ(FORTRAN_SERDE_OK, fs_p2_reset_alloc());
    if (rc == FORTRAN_SERDE_OK) {
      ASSERT_EQ(FORTRAN_SERDE_OK, fortran_serde_json_free(hj));
      break;
    }
    ASSERT_EQ(FORTRAN_SERDE_ERROR_MEMORY, rc);
  }

  /* 4. Public entry-point guards & AOS/SOA array edge cases */
  ASSERT_EQ(FORTRAN_SERDE_ERROR_INVALID_HANDLE,
            fortran_serde_struct_validate(0, &pod, 0));
  ASSERT_EQ(FORTRAN_SERDE_ERROR_BAD_HANDLE_TAG,
            fortran_serde_struct_validate(hm, NULL, hm));
  ASSERT_EQ(FORTRAN_SERDE_ERROR_NULL_POINTER,
            fortran_serde_struct_validate(hm, NULL, 0));

  ASSERT_EQ(FORTRAN_SERDE_ERROR_NULL_POINTER,
            fortran_serde_struct_to_json_val(hm, &pod, 0, NULL));
  ASSERT_EQ(FORTRAN_SERDE_ERROR_INVALID_HANDLE,
            fortran_serde_struct_to_json_val(0, &pod, 0, &hj));
  ASSERT_EQ(FORTRAN_SERDE_ERROR_BAD_HANDLE_TAG,
            fortran_serde_struct_to_json_val(hm, NULL, hm, &hj));
  ASSERT_EQ(FORTRAN_SERDE_ERROR_NULL_POINTER,
            fortran_serde_struct_to_json_val(hm, NULL, 0, &hj));

  ASSERT_EQ(FORTRAN_SERDE_ERROR_INVALID_HANDLE,
            fortran_serde_struct_to_json_str(0, &pod, 0, 0, jbuf, sizeof(jbuf),
                                             &olen));

  ASSERT_EQ(FORTRAN_SERDE_OK, fortran_serde_json_parse_str("[]", 2u, &harr));
  ASSERT_EQ(FORTRAN_SERDE_ERROR_INVALID_HANDLE,
            fortran_serde_struct_from_json_val(0, harr, &pod, 0));
  ASSERT_EQ(FORTRAN_SERDE_ERROR_INVALID_HANDLE,
            fortran_serde_struct_from_json_val(hm, 0, &pod, 0));
  ASSERT_EQ(FORTRAN_SERDE_ERROR_BAD_HANDLE_TAG,
            fortran_serde_struct_from_json_val(hm, harr, NULL, hm));
  ASSERT_EQ(FORTRAN_SERDE_ERROR_NULL_POINTER,
            fortran_serde_struct_from_json_val(hm, harr, NULL, 0));
  ASSERT_EQ(FORTRAN_SERDE_ERROR_TYPE_MISMATCH,
            fortran_serde_struct_from_json_val(hm, harr, &pod, 0));
  ASSERT_EQ(FORTRAN_SERDE_ERROR_PARSE,
            fortran_serde_struct_from_json_str(hm, "{bad", 4u, &pod, 0));

  ASSERT_EQ(FORTRAN_SERDE_ERROR_NULL_POINTER,
            fortran_serde_struct_array_to_json(hm, &pod, 0u, 0, 1, NULL));
  ASSERT_EQ(FORTRAN_SERDE_ERROR_INVALID_ARGUMENT,
            fortran_serde_struct_array_to_json(hm, &pod, 0u, 0, -1, &hj));
  ASSERT_EQ(FORTRAN_SERDE_ERROR_INVALID_HANDLE,
            fortran_serde_struct_array_to_json(0, &pod, 0u, 0, 1, &hj));
  ASSERT_EQ(FORTRAN_SERDE_ERROR_BAD_HANDLE_TAG,
            fortran_serde_struct_array_to_json(hm, NULL, 0u, hm, 1, &hj));
  ASSERT_EQ(FORTRAN_SERDE_ERROR_NULL_POINTER,
            fortran_serde_struct_array_to_json(hm, NULL, 0u, 0, 1, &hj));
  ASSERT_EQ(FORTRAN_SERDE_OK,
            fortran_serde_struct_array_to_json(hm, NULL, 0u, 0, 0, &hj));
  ASSERT_EQ(FORTRAN_SERDE_OK, fortran_serde_json_free(hj));

  {
    fortran_serde_i32_t hzero = 0;
    ASSERT_EQ(FORTRAN_SERDE_OK,
              fortran_serde_struct_create("ZeroSz", 6u, 0u,
                                          FORTRAN_SERDE_CASE_NONE, 0, &hzero));
    ASSERT_EQ(FORTRAN_SERDE_ERROR_NULL_POINTER,
              fortran_serde_struct_array_to_json(hzero, &pod, 0u, 0, 1, &hj));
    ASSERT_EQ(FORTRAN_SERDE_ERROR_NULL_POINTER,
              fortran_serde_struct_array_from_json(hzero, harr, &pod, 0u, 0, 1,
                                                   &cnt));
    ASSERT_EQ(FORTRAN_SERDE_OK, fortran_serde_struct_free(hzero));
  }

  {
    test_child_pod_t child_pair[2];
    child_pair[0] = pod.child_v;
    child_pair[1] = pod.child_v;
    for (step = 1; step <= 45; step++) {
      ASSERT_EQ(FORTRAN_SERDE_OK, fortran_serde_fault_inject_after(step));
      rc =
          fortran_serde_struct_array_to_json(hchild, child_pair, 0u, 0, 2, &hj);
      ASSERT_EQ(FORTRAN_SERDE_OK, fs_p2_reset_alloc());
      if (rc == FORTRAN_SERDE_OK) {
        ASSERT_EQ(FORTRAN_SERDE_OK, fortran_serde_json_free(hj));
        break;
      }
      ASSERT_EQ(FORTRAN_SERDE_ERROR_MEMORY, rc);
    }
  }
  pod.i32_v = -999;
  ASSERT_EQ(FORTRAN_SERDE_ERROR_VALIDATION_FAILED,
            fortran_serde_struct_array_to_json(hm, &pod, 0u, 0, 1, &hj));
  pod.i32_v = 10;

  ASSERT_EQ(
      FORTRAN_SERDE_ERROR_NULL_POINTER,
      fortran_serde_struct_array_from_json(hm, harr, &pod, 0u, 0, 1, NULL));
  ASSERT_EQ(
      FORTRAN_SERDE_ERROR_INVALID_ARGUMENT,
      fortran_serde_struct_array_from_json(hm, harr, &pod, 0u, 0, -1, &cnt));
  ASSERT_EQ(
      FORTRAN_SERDE_ERROR_INVALID_HANDLE,
      fortran_serde_struct_array_from_json(0, harr, &pod, 0u, 0, 1, &cnt));
  ASSERT_EQ(FORTRAN_SERDE_ERROR_INVALID_HANDLE,
            fortran_serde_struct_array_from_json(hm, 0, &pod, 0u, 0, 1, &cnt));
  ASSERT_EQ(
      FORTRAN_SERDE_ERROR_BAD_HANDLE_TAG,
      fortran_serde_struct_array_from_json(hm, harr, NULL, 0u, hm, 1, &cnt));
  ASSERT_EQ(
      FORTRAN_SERDE_ERROR_NULL_POINTER,
      fortran_serde_struct_array_from_json(hm, harr, NULL, 0u, 0, 1, &cnt));
  ASSERT_EQ(FORTRAN_SERDE_OK, fortran_serde_struct_array_from_json(
                                  hm, harr, NULL, 0u, 0, 0, &cnt));
  ASSERT_EQ(0, cnt);
  ASSERT_EQ(FORTRAN_SERDE_OK, fortran_serde_json_free(harr));

  ASSERT_EQ(FORTRAN_SERDE_OK, fortran_serde_json_parse_str("{}", 2u, &hj));
  ASSERT_EQ(FORTRAN_SERDE_ERROR_TYPE_MISMATCH,
            fortran_serde_struct_array_from_json(hchild, hj, &pod.child_v, 0u,
                                                 0, 1, &cnt));
  ASSERT_EQ(FORTRAN_SERDE_OK, fortran_serde_json_free(hj));

  ASSERT_EQ(FORTRAN_SERDE_OK, fortran_serde_json_parse_str("[123]", 5u, &harr));
  ASSERT_EQ(FORTRAN_SERDE_ERROR_TYPE_MISMATCH,
            fortran_serde_struct_array_from_json(hchild, harr, &pod.child_v, 0u,
                                                 0, 1, &cnt));
  ASSERT_EQ(FORTRAN_SERDE_OK, fortran_serde_json_free(harr));

  ASSERT_EQ(FORTRAN_SERDE_OK, fortran_serde_json_parse_str("[{}]", 4u, &harr));
  ASSERT_EQ(FORTRAN_SERDE_ERROR_MISSING_REQUIRED_FIELD,
            fortran_serde_struct_array_from_json(hchild, harr, &pod.child_v, 0u,
                                                 0, 1, &cnt));
  ASSERT_EQ(FORTRAN_SERDE_OK, fortran_serde_json_free(harr));

  {
    fortran_serde_i32_t hrec_unb = 0;
    ASSERT_EQ(FORTRAN_SERDE_OK, fortran_serde_record_create(hchild, &hrec_unb));
    ASSERT_EQ(FORTRAN_SERDE_ERROR_NULL_POINTER,
              fortran_serde_struct_to_json_val(hchild, NULL, hrec_unb, &hj));
    ASSERT_EQ(FORTRAN_SERDE_ERROR_NULL_POINTER,
              fortran_serde_struct_from_json_str(hchild, "{\"region_code\":1}",
                                                 17u, NULL, hrec_unb));
    ASSERT_EQ(FORTRAN_SERDE_OK, fortran_serde_record_free(hrec_unb));
  }

  ASSERT_EQ(FORTRAN_SERDE_OK, fortran_serde_struct_free(hm));
  ASSERT_EQ(FORTRAN_SERDE_OK, fortran_serde_struct_free(hchild));
  PASS();
}

/**
 * @brief Exhaustively exercises `fortran_serde_struct_patch_form.c`: Merge/JSON
 * Patch diff & apply, Draft 2020-12 schema generation, RFC 3986 form-urlencoded
 * encode/decode, `abstract_struct` & `abstract_array` operations, handle-table
 * saturation, and OOM sweeps.
 *
 * @return `greatest_test_res` status.
 */
TEST test_patch_schema_form_and_abstract_exhaustive(void) {
  fortran_serde_i32_t henum = 0, hchild = 0, hm = 0, hpatch = 0, hsch = 0;
  fortran_serde_i32_t habst = 0, hab_arr = 0, fidx = 0, vout = 0;
  fortran_serde_i32_t fill[300];
  int nfill = 0;
  int step;
  test_form_pod_t fa, fb, fout;
  char fbuf[1024];
  char mut_buf[64];
  fortran_serde_u32_t olen = 0u;
  fortran_serde_i32_t vt = 0;
  fortran_serde_i64_t iv = 0;
  double fv = 0.0;
  fortran_serde_error_t rc;

  ASSERT_EQ(FORTRAN_SERDE_OK, fs_p2_reset_alloc());

  ASSERT_EQ(FORTRAN_SERDE_OK,
            fortran_serde_enum_create("FormEnum", 8u, FORTRAN_SERDE_CASE_NONE,
                                      0, &henum));
  ASSERT_EQ(FORTRAN_SERDE_OK, fortran_serde_enum_add_variant(
                                  henum, "ALPHA", 5u, 1, NULL, 0u, 0, NULL));
  ASSERT_EQ(FORTRAN_SERDE_OK, fortran_serde_enum_add_variant(
                                  henum, "BETA", 4u, 2, NULL, 0u, 0, NULL));

  /* 1. Merge Patch diff & RFC 6902 / Merge Patch apply */
  ASSERT_EQ(FORTRAN_SERDE_OK,
            fortran_serde_struct_create(
                "PatchPod", 8u, (fortran_serde_u32_t)sizeof(test_form_pod_t),
                FORTRAN_SERDE_CASE_NONE, 0, &hm));
  ASSERT_EQ(FORTRAN_SERDE_OK,
            fortran_serde_struct_add_field(
                hm, "id", 2u, FORTRAN_SERDE_FKIND_I32,
                (fortran_serde_u32_t)offsetof(test_form_pod_t, id), 4u, 1,
                &fidx));
  ASSERT_EQ(FORTRAN_SERDE_OK,
            fortran_serde_struct_field_set_constraints(
                hm, fidx, 1, 1.0, 0, 0, 0.0, 0, 0, 0u, 0, 0u, 0, NULL, 0u));
  ASSERT_EQ(FORTRAN_SERDE_OK,
            fortran_serde_struct_add_field(
                hm, "opt_str", 7u, FORTRAN_SERDE_FKIND_CSTR,
                (fortran_serde_u32_t)offsetof(test_form_pod_t, opt_str), 16u, 0,
                &fidx));
  ASSERT_EQ(FORTRAN_SERDE_OK,
            fortran_serde_struct_field_set_serde(
                hm, fidx, NULL, 0u, NULL, 0u, 0, 0, FORTRAN_SERDE_SKIP_IF_NULL,
                0, 1, (fortran_serde_i32_t)offsetof(test_form_pod_t, opt_null),
                NULL, 0u));

  memset(&fa, 0, sizeof(fa));
  memset(&fb, 0, sizeof(fb));
  fa.id = 10;
  strcpy(fa.opt_str, "present");
  fa.opt_null = 0;
  fb.id = 20;
  fb.opt_null = 1;

  ASSERT_EQ(FORTRAN_SERDE_ERROR_NULL_POINTER,
            fortran_serde_struct_diff_merge_patch(hm, &fa, 0, &fb, 0, NULL));
  ASSERT_EQ(
      FORTRAN_SERDE_ERROR_NULL_POINTER,
      fortran_serde_struct_diff_merge_patch(hm, NULL, 0, &fb, 0, &hpatch));
  ASSERT_EQ(
      FORTRAN_SERDE_ERROR_NULL_POINTER,
      fortran_serde_struct_diff_merge_patch(hm, &fa, 0, NULL, 0, &hpatch));

  ASSERT_EQ(FORTRAN_SERDE_OK,
            fortran_serde_struct_diff_merge_patch(hm, &fb, 0, &fa, 0, &hpatch));
  ASSERT_EQ(FORTRAN_SERDE_OK, fortran_serde_json_free(hpatch));

  for (step = 1; step <= 120; step++) {
    ASSERT_EQ(FORTRAN_SERDE_OK, fortran_serde_fault_inject_after(step));
    rc = fortran_serde_struct_diff_merge_patch(hm, &fa, 0, &fb, 0, &hpatch);
    ASSERT_EQ(FORTRAN_SERDE_OK, fs_p2_reset_alloc());
    if (rc == FORTRAN_SERDE_OK) {
      ASSERT_EQ(FORTRAN_SERDE_OK, fortran_serde_json_free(hpatch));
      break;
    }
    ASSERT_EQ(FORTRAN_SERDE_ERROR_MEMORY, rc);
  }

  ASSERT_EQ(FORTRAN_SERDE_ERROR_NULL_POINTER,
            fortran_serde_struct_apply_patch(hm, NULL, 0, 0, 1));
  ASSERT_EQ(FORTRAN_SERDE_OK,
            fortran_serde_json_parse_str(
                "[{\"op\":\"replace\",\"path\":\"/id\",\"value\":77}]", 42u,
                &hpatch));
  ASSERT_EQ(FORTRAN_SERDE_OK,
            fortran_serde_struct_apply_patch(hm, &fa, 0, hpatch, 1));
  ASSERT_EQ(77, fa.id);
  ASSERT_EQ(FORTRAN_SERDE_OK, fortran_serde_json_free(hpatch));

  ASSERT_EQ(
      FORTRAN_SERDE_OK,
      fortran_serde_json_parse_str(
          "[{\"op\":\"test\",\"path\":\"/id\",\"value\":999}]", 40u, &hpatch));
  ASSERT_EQ(FORTRAN_SERDE_ERROR_PATCH_TEST_FAILED,
            fortran_serde_struct_apply_patch(hm, &fa, 0, hpatch, 1));
  ASSERT_EQ(FORTRAN_SERDE_OK, fortran_serde_json_free(hpatch));

  ASSERT_EQ(FORTRAN_SERDE_OK,
            fortran_serde_json_parse_str("{\"id\":0}", 8u, &hpatch));
  ASSERT_EQ(FORTRAN_SERDE_ERROR_VALIDATION_FAILED,
            fortran_serde_struct_apply_patch(hm, &fa, 0, hpatch, 0));
  ASSERT_EQ(FORTRAN_SERDE_OK, fortran_serde_json_free(hpatch));
  ASSERT_EQ(FORTRAN_SERDE_OK, fortran_serde_struct_free(hm));

  /* 2. OpenAPI / Draft 2020-12 Schema generation across all types & OOM */
  ASSERT_EQ(FORTRAN_SERDE_ERROR_NULL_POINTER,
            fortran_serde_struct_to_json_schema(0, NULL));
  ASSERT_EQ(FORTRAN_SERDE_ERROR_INVALID_HANDLE,
            fortran_serde_struct_to_json_schema(0, &hsch));

  ASSERT_EQ(FORTRAN_SERDE_OK,
            fortran_serde_struct_create("SubSch", 6u, 4u,
                                        FORTRAN_SERDE_CASE_NONE, 0, &hchild));
  ASSERT_EQ(FORTRAN_SERDE_OK,
            fortran_serde_struct_add_field(
                hchild, "x", 1u, FORTRAN_SERDE_FKIND_I32, 0u, 4u, 1, NULL));

  ASSERT_EQ(FORTRAN_SERDE_OK,
            fortran_serde_struct_create("FullSch", 7u, 128u,
                                        FORTRAN_SERDE_CASE_NONE, 0, &hm));
  ASSERT_EQ(FORTRAN_SERDE_OK,
            fortran_serde_struct_add_field(
                hm, "f32_f", 5u, FORTRAN_SERDE_FKIND_F32, 0u, 4u, 1, &fidx));
  ASSERT_EQ(FORTRAN_SERDE_OK,
            fortran_serde_struct_field_set_constraints(
                hm, fidx, 1, 0.0, 1, 1, 10.0, 1, 0, 0u, 0, 0u, 0, NULL, 0u));
  ASSERT_EQ(FORTRAN_SERDE_OK,
            fortran_serde_struct_add_field(
                hm, "bool_f", 6u, FORTRAN_SERDE_FKIND_BOOL, 4u, 4u, 1, &fidx));
  ASSERT_EQ(FORTRAN_SERDE_OK,
            fortran_serde_struct_field_set_serde(
                hm, fidx, NULL, 0u, NULL, 0u, 0, 0, FORTRAN_SERDE_SKIP_IF_NONE,
                0, 1, -1, NULL, 0u));
  ASSERT_EQ(FORTRAN_SERDE_OK,
            fortran_serde_struct_add_field(hm, "cplx_f", 6u,
                                           FORTRAN_SERDE_FKIND_COMPLEX128, 8u,
                                           16u, 1, &fidx));
  ASSERT_EQ(FORTRAN_SERDE_OK,
            fortran_serde_struct_field_set_serde(
                hm, fidx, NULL, 0u, NULL, 0u, 0, 0, FORTRAN_SERDE_SKIP_IF_NONE,
                0, 0, -1, "{\"re\":0,\"im\":0}", 15u));
  ASSERT_EQ(FORTRAN_SERDE_OK, fortran_serde_struct_add_field(
                                  hm, "vf64_f", 6u, FORTRAN_SERDE_FKIND_VEC_F64,
                                  24u, 24u, 0, &fidx));
  ASSERT_EQ(FORTRAN_SERDE_OK,
            fortran_serde_struct_field_set_constraints(
                hm, fidx, 0, 0.0, 0, 0, 0.0, 0, 1, 1u, 1, 5u, 1, NULL, 0u));
  ASSERT_EQ(FORTRAN_SERDE_OK, fortran_serde_struct_add_field(
                                  hm, "str_all", 7u, FORTRAN_SERDE_FKIND_FSTR,
                                  48u, 8u, 1, &fidx));
  ASSERT_EQ(FORTRAN_SERDE_OK,
            fortran_serde_struct_field_set_constraints(
                hm, fidx, 1, 0.0, 0, 1, 9.0, 0, 1, 1u, 1, 8u, 1, "^A", 2u));
  ASSERT_EQ(FORTRAN_SERDE_OK, fortran_serde_struct_add_field(
                                  hm, "skip_both", 9u, FORTRAN_SERDE_FKIND_I32,
                                  56u, 4u, 0, &fidx));
  ASSERT_EQ(FORTRAN_SERDE_OK,
            fortran_serde_struct_field_set_serde(
                hm, fidx, NULL, 0u, NULL, 0u, 1, 1, FORTRAN_SERDE_SKIP_IF_NONE,
                0, 0, -1, NULL, 0u));
  ASSERT_EQ(FORTRAN_SERDE_OK, fortran_serde_struct_add_field(
                                  hm, "skip_one", 8u, FORTRAN_SERDE_FKIND_I32,
                                  60u, 4u, 0, &fidx));
  ASSERT_EQ(FORTRAN_SERDE_OK,
            fortran_serde_struct_field_set_serde(
                hm, fidx, NULL, 0u, NULL, 0u, 1, 0, FORTRAN_SERDE_SKIP_IF_NONE,
                0, 0, -1, NULL, 0u));
  ASSERT_EQ(FORTRAN_SERDE_OK,
            fortran_serde_struct_add_field(
                hm, "en_f", 4u, FORTRAN_SERDE_FKIND_ENUM, 64u, 4u, 0, &fidx));
  ASSERT_EQ(FORTRAN_SERDE_ERROR_INVALID_HANDLE,
            fortran_serde_struct_to_json_schema(hm, &hsch));
  ASSERT_EQ(FORTRAN_SERDE_OK,
            fortran_serde_struct_field_set_ref(hm, fidx, henum, 0, 0, -1));

  ASSERT_EQ(FORTRAN_SERDE_OK,
            fortran_serde_struct_add_field(
                hm, "st_f", 4u, FORTRAN_SERDE_FKIND_STRUCT, 68u, 4u, 0, &fidx));
  ASSERT_EQ(FORTRAN_SERDE_ERROR_INVALID_HANDLE,
            fortran_serde_struct_to_json_schema(hm, &hsch));
  ASSERT_EQ(FORTRAN_SERDE_OK,
            fortran_serde_struct_field_set_ref(hm, fidx, hchild, 0, 0, -1));

  for (step = 1; step <= 200; step++) {
    ASSERT_EQ(FORTRAN_SERDE_OK, fortran_serde_fault_inject_after(step));
    rc = fortran_serde_struct_to_json_schema(hm, &hsch);
    ASSERT_EQ(FORTRAN_SERDE_OK, fs_p2_reset_alloc());
    if (rc == FORTRAN_SERDE_OK) {
      ASSERT_EQ(FORTRAN_SERDE_OK, fortran_serde_json_free(hsch));
      break;
    }
    ASSERT_EQ(FORTRAN_SERDE_ERROR_MEMORY, rc);
  }
  ASSERT_EQ(FORTRAN_SERDE_OK, fortran_serde_struct_free(hm));
  ASSERT_EQ(FORTRAN_SERDE_OK, fortran_serde_struct_free(hchild));

  /* 3. x-www-form-urlencoded encode & decode exhaustive coverage */
  ASSERT_EQ(FORTRAN_SERDE_ERROR_INVALID_HANDLE,
            fortran_serde_struct_to_form_urlencoded(0, &fa, 0, fbuf,
                                                    sizeof(fbuf), &olen));
  ASSERT_EQ(FORTRAN_SERDE_ERROR_INVALID_HANDLE,
            fortran_serde_struct_from_form_urlencoded(0, "a=1", 3u, &fout, 0));

  ASSERT_EQ(FORTRAN_SERDE_OK,
            fortran_serde_struct_create(
                "EmptyForm", 9u, (fortran_serde_u32_t)sizeof(test_form_pod_t),
                FORTRAN_SERDE_CASE_NONE, 0, &hm));
  ASSERT_EQ(FORTRAN_SERDE_OK,
            fortran_serde_struct_add_field(
                hm, "opt_str", 7u, FORTRAN_SERDE_FKIND_CSTR,
                (fortran_serde_u32_t)offsetof(test_form_pod_t, opt_str), 16u, 0,
                &fidx));
  ASSERT_EQ(FORTRAN_SERDE_OK,
            fortran_serde_struct_field_set_serde(
                hm, fidx, NULL, 0u, NULL, 0u, 0, 0, FORTRAN_SERDE_SKIP_IF_NONE,
                0, 1, (fortran_serde_i32_t)offsetof(test_form_pod_t, opt_null),
                NULL, 0u));
  memset(&fa, 0, sizeof(fa));
  fa.opt_null = 1;
  ASSERT_EQ(FORTRAN_SERDE_OK, fortran_serde_struct_to_form_urlencoded(
                                  hm, &fa, 0, fbuf, sizeof(fbuf), &olen));
  ASSERT_EQ(0u, (unsigned)olen);
  ASSERT_EQ(FORTRAN_SERDE_OK, fortran_serde_struct_free(hm));

  ASSERT_EQ(FORTRAN_SERDE_OK,
            fortran_serde_struct_create(
                "RichForm", 8u, (fortran_serde_u32_t)sizeof(test_form_pod_t),
                FORTRAN_SERDE_CASE_NONE, 0, &hm));
  ASSERT_EQ(FORTRAN_SERDE_OK,
            fortran_serde_struct_add_field(
                hm, "big_str", 7u, FORTRAN_SERDE_FKIND_CSTR,
                (fortran_serde_u32_t)offsetof(test_form_pod_t, big_str), 120u,
                0, NULL));
  ASSERT_EQ(FORTRAN_SERDE_OK,
            fortran_serde_struct_add_field(
                hm, "id", 2u, FORTRAN_SERDE_FKIND_I32,
                (fortran_serde_u32_t)offsetof(test_form_pod_t, id), 4u, 0,
                NULL));
  ASSERT_EQ(FORTRAN_SERDE_OK,
            fortran_serde_struct_add_field(
                hm, "flag", 4u, FORTRAN_SERDE_FKIND_BOOL,
                (fortran_serde_u32_t)offsetof(test_form_pod_t, flag), 4u, 0,
                NULL));
  ASSERT_EQ(FORTRAN_SERDE_OK,
            fortran_serde_struct_add_field(
                hm, "e_int", 5u, FORTRAN_SERDE_FKIND_ENUM,
                (fortran_serde_u32_t)offsetof(test_form_pod_t, e_int), 4u, 0,
                &fidx));
  ASSERT_EQ(FORTRAN_SERDE_OK,
            fortran_serde_struct_field_set_ref(hm, fidx, henum, 1, 0, -1));
  ASSERT_EQ(FORTRAN_SERDE_OK,
            fortran_serde_struct_add_field(
                hm, "e_str", 5u, FORTRAN_SERDE_FKIND_ENUM,
                (fortran_serde_u32_t)offsetof(test_form_pod_t, e_str), 4u, 0,
                &fidx));
  ASSERT_EQ(FORTRAN_SERDE_OK,
            fortran_serde_struct_field_set_ref(hm, fidx, henum, 0, 0, -1));
  ASSERT_EQ(FORTRAN_SERDE_OK,
            fortran_serde_struct_add_field(
                hm, "opt_str", 7u, FORTRAN_SERDE_FKIND_CSTR,
                (fortran_serde_u32_t)offsetof(test_form_pod_t, opt_str), 16u, 0,
                NULL));

  memset(&fa, 0, sizeof(fa));
  memset(fa.big_str, '!', 95u);
  memcpy(fa.big_str, "Az0-_.~ [!{", 11u);
  fa.big_str[95] = '\0';
  fa.id = 42;
  fa.flag = 1;
  fa.e_int = 2;
  fa.e_str = 1;
  strcpy(fa.opt_str, "hi there");

  for (step = 1; step <= 35; step++) {
    ASSERT_EQ(FORTRAN_SERDE_OK, fortran_serde_fault_inject_after(step));
    rc = fortran_serde_struct_to_form_urlencoded(hm, &fa, 0, fbuf, sizeof(fbuf),
                                                 &olen);
    ASSERT_EQ(FORTRAN_SERDE_OK, fs_p2_reset_alloc());
    if (rc == FORTRAN_SERDE_OK) {
      break;
    }
    ASSERT_EQ(FORTRAN_SERDE_ERROR_MEMORY, rc);
  }

  {
    const char *qs =
        "?opt_str=a+b%20%3A%3a&&no_eq_key&id=77&flag=true&e_int=2&e_str=ALPHA";
    memset(&fout, 0, sizeof(fout));
    ASSERT_EQ(FORTRAN_SERDE_OK,
              fortran_serde_struct_from_form_urlencoded(
                  hm, qs, (fortran_serde_u32_t)strlen(qs), &fout, 0));
    ASSERT_EQ(77, fout.id);
    ASSERT_EQ(1, fout.flag);
    ASSERT_EQ(2, fout.e_int);
    ASSERT_EQ(1, fout.e_str);
    ASSERT_STR_EQ("a b ::", fout.opt_str);

    for (step = 1; step <= 35; step++) {
      ASSERT_EQ(FORTRAN_SERDE_OK, fortran_serde_fault_inject_after(step));
      rc = fortran_serde_struct_from_form_urlencoded(
          hm, qs, (fortran_serde_u32_t)strlen(qs), &fout, 0);
      ASSERT_EQ(FORTRAN_SERDE_OK, fs_p2_reset_alloc());
      if (rc == FORTRAN_SERDE_OK) {
        break;
      }
      ASSERT(rc == FORTRAN_SERDE_ERROR_MEMORY ||
             rc == FORTRAN_SERDE_ERROR_PARSE);
    }

    nfill = fs_p2_fill_handles(fill, 300);
    ASSERT_EQ(
        FORTRAN_SERDE_ERROR_HANDLE_TABLE_FULL,
        fortran_serde_struct_from_form_urlencoded(hm, "id=1", 4u, &fout, 0));
    ASSERT_EQ(FORTRAN_SERDE_OK, fs_p2_drain_handles(fill, nfill));
  }

  ASSERT_EQ(FORTRAN_SERDE_ERROR_NULL_POINTER,
            fortran_serde_struct_from_form_urlencoded(hm, NULL, 3u, &fout, 0));
  ASSERT_EQ(
      FORTRAN_SERDE_ERROR_PARSE,
      fortran_serde_struct_from_form_urlencoded(hm, "%2=1", 4u, &fout, 0));
  ASSERT_EQ(
      FORTRAN_SERDE_ERROR_PARSE,
      fortran_serde_struct_from_form_urlencoded(hm, "%/0=1", 5u, &fout, 0));
  ASSERT_EQ(
      FORTRAN_SERDE_ERROR_PARSE,
      fortran_serde_struct_from_form_urlencoded(hm, "%:0=1", 5u, &fout, 0));
  ASSERT_EQ(
      FORTRAN_SERDE_ERROR_PARSE,
      fortran_serde_struct_from_form_urlencoded(hm, "%G0=1", 5u, &fout, 0));
  ASSERT_EQ(
      FORTRAN_SERDE_ERROR_PARSE,
      fortran_serde_struct_from_form_urlencoded(hm, "%g0=1", 5u, &fout, 0));
  ASSERT_EQ(FORTRAN_SERDE_ERROR_PARSE,
            fortran_serde_struct_from_form_urlencoded(hm, "opt_str=%0/", 11u,
                                                      &fout, 0));
  ASSERT_EQ(FORTRAN_SERDE_ERROR_PARSE,
            fortran_serde_struct_from_form_urlencoded(hm, "opt_str=%0:", 11u,
                                                      &fout, 0));
  ASSERT_EQ(FORTRAN_SERDE_ERROR_PARSE,
            fortran_serde_struct_from_form_urlencoded(hm, "opt_str=%0G", 11u,
                                                      &fout, 0));
  ASSERT_EQ(FORTRAN_SERDE_ERROR_PARSE,
            fortran_serde_struct_from_form_urlencoded(hm, "opt_str=%0g", 11u,
                                                      &fout, 0));
  ASSERT_EQ(FORTRAN_SERDE_OK, fortran_serde_struct_from_form_urlencoded(
                                  hm, "opt_str=%41%AF%61%af", 20u, &fout, 0));
  ASSERT_EQ(
      FORTRAN_SERDE_ERROR_PARSE,
      fortran_serde_struct_from_form_urlencoded(hm, "id=abc", 6u, &fout, 0));

  /* 4. Abstract struct & abstract array exhaustive coverage */
  ASSERT_EQ(FORTRAN_SERDE_ERROR_NULL_POINTER,
            fortran_serde_abstract_create(0, NULL));
  ASSERT_EQ(FORTRAN_SERDE_ERROR_INVALID_HANDLE, fortran_serde_abstract_free(0));
  ASSERT_EQ(FORTRAN_SERDE_ERROR_BAD_HANDLE_TAG,
            fortran_serde_abstract_free(hm));

  for (step = 1; step <= 4; step++) {
    ASSERT_EQ(FORTRAN_SERDE_OK, fortran_serde_fault_inject_after(step));
    rc = fortran_serde_abstract_create(0, &habst);
    ASSERT_EQ(FORTRAN_SERDE_OK, fs_p2_reset_alloc());
    if (rc == FORTRAN_SERDE_OK) {
      ASSERT_EQ(FORTRAN_SERDE_OK, fortran_serde_abstract_free(habst));
      break;
    }
    ASSERT_EQ(FORTRAN_SERDE_ERROR_MEMORY, rc);
  }
  for (step = 1; step <= 4; step++) {
    ASSERT_EQ(FORTRAN_SERDE_OK, fortran_serde_fault_inject_after(step));
    rc = fortran_serde_abstract_create(1, &hab_arr);
    ASSERT_EQ(FORTRAN_SERDE_OK, fs_p2_reset_alloc());
    if (rc == FORTRAN_SERDE_OK) {
      ASSERT_EQ(FORTRAN_SERDE_OK, fortran_serde_abstract_free(hab_arr));
      break;
    }
    ASSERT_EQ(FORTRAN_SERDE_ERROR_MEMORY, rc);
  }

  nfill = fs_p2_fill_handles(fill, 300);
  ASSERT_EQ(FORTRAN_SERDE_ERROR_HANDLE_TABLE_FULL,
            fortran_serde_abstract_create(0, &habst));
  ASSERT_EQ(FORTRAN_SERDE_ERROR_HANDLE_TABLE_FULL,
            fortran_serde_abstract_create(1, &hab_arr));
  ASSERT_EQ(FORTRAN_SERDE_OK, fs_p2_drain_handles(fill, nfill));

  ASSERT_EQ(FORTRAN_SERDE_OK, fortran_serde_abstract_create(0, &habst));
  ASSERT_EQ(FORTRAN_SERDE_ERROR_NULL_POINTER,
            fortran_serde_abstract_kv(habst, 1, "k", 1u, NULL, &iv, &fv, fbuf,
                                      0u, NULL));
  ASSERT_EQ(
      FORTRAN_SERDE_ERROR_INVALID_HANDLE,
      fortran_serde_abstract_kv(0, 1, "k", 1u, &vt, &iv, &fv, fbuf, 0u, NULL));
  ASSERT_EQ(FORTRAN_SERDE_ERROR_NULL_POINTER,
            fortran_serde_abstract_kv(habst, 1, NULL, 2u, &vt, &iv, &fv, fbuf,
                                      0u, NULL));

  vt = 0;
  ASSERT_EQ(FORTRAN_SERDE_OK,
            fortran_serde_abstract_kv(habst, 1, "k_null", 6u, &vt, NULL, NULL,
                                      NULL, 0u, NULL));
  vt = 1;
  ASSERT_EQ(FORTRAN_SERDE_ERROR_NULL_POINTER,
            fortran_serde_abstract_kv(habst, 1, "k_i", 3u, &vt, NULL, NULL,
                                      NULL, 0u, NULL));
  iv = 99;
  ASSERT_EQ(FORTRAN_SERDE_OK,
            fortran_serde_abstract_kv(habst, 1, "k_i", 3u, &vt, &iv, NULL, NULL,
                                      0u, NULL));
  vt = 2;
  ASSERT_EQ(FORTRAN_SERDE_ERROR_NULL_POINTER,
            fortran_serde_abstract_kv(habst, 1, "k_f", 3u, &vt, NULL, NULL,
                                      NULL, 0u, NULL));
  fv = 3.25;
  ASSERT_EQ(FORTRAN_SERDE_OK,
            fortran_serde_abstract_kv(habst, 1, "k_f", 3u, &vt, NULL, &fv, NULL,
                                      0u, NULL));
  vt = 3;
  ASSERT_EQ(FORTRAN_SERDE_ERROR_NULL_POINTER,
            fortran_serde_abstract_kv(habst, 1, "k_s", 3u, &vt, NULL, NULL,
                                      NULL, 2u, NULL));
  strcpy(mut_buf, "val");
  for (step = 1; step <= 6; step++) {
    vt = 3;
    ASSERT_EQ(FORTRAN_SERDE_OK, fortran_serde_fault_inject_after(step));
    rc = fortran_serde_abstract_kv(habst, 1, "k_s", 3u, &vt, NULL, NULL,
                                   mut_buf, 3u, NULL);
    ASSERT_EQ(FORTRAN_SERDE_OK, fs_p2_reset_alloc());
    if (rc == FORTRAN_SERDE_OK) {
      break;
    }
    ASSERT_EQ(FORTRAN_SERDE_ERROR_MEMORY, rc);
  }
  vt = 99;
  ASSERT_EQ(FORTRAN_SERDE_ERROR_INVALID_ARGUMENT,
            fortran_serde_abstract_kv(habst, 1, "k_bad", 5u, &vt, NULL, NULL,
                                      NULL, 0u, NULL));

  ASSERT_EQ(FORTRAN_SERDE_ERROR_NOT_FOUND,
            fortran_serde_abstract_kv(habst, 0, "nope", 4u, &vt, &iv, &fv, fbuf,
                                      sizeof(fbuf), &olen));
  ASSERT_EQ(FORTRAN_SERDE_OK,
            fortran_serde_abstract_kv(habst, 0, "k_null", 6u, &vt, NULL, NULL,
                                      NULL, 0u, NULL));
  ASSERT_EQ(0, vt);
  iv = 0;
  ASSERT_EQ(FORTRAN_SERDE_OK,
            fortran_serde_abstract_kv(habst, 0, "k_i", 3u, &vt, &iv, NULL, NULL,
                                      0u, NULL));
  ASSERT_EQ(99, (int)iv);
  ASSERT_EQ(FORTRAN_SERDE_OK,
            fortran_serde_abstract_kv(habst, 0, "k_i", 3u, &vt, NULL, NULL,
                                      NULL, 0u, NULL));
  fv = 0.0;
  ASSERT_EQ(FORTRAN_SERDE_OK,
            fortran_serde_abstract_kv(habst, 0, "k_f", 3u, &vt, NULL, &fv, NULL,
                                      0u, NULL));
  ASSERT(fv > 3.2 && fv < 3.3);
  ASSERT_EQ(FORTRAN_SERDE_OK,
            fortran_serde_abstract_kv(habst, 0, "k_f", 3u, &vt, NULL, NULL,
                                      NULL, 0u, NULL));

  ASSERT_EQ(FORTRAN_SERDE_OK, fortran_serde_abstract_create(1, &hab_arr));
  ASSERT_EQ(FORTRAN_SERDE_ERROR_INVALID_HANDLE,
            fortran_serde_abstract_array_op(0, 1, 0, &vout));
  ASSERT_EQ(FORTRAN_SERDE_ERROR_INVALID_HANDLE,
            fortran_serde_abstract_array_op(hab_arr, 0, 0, NULL));
  ASSERT_EQ(FORTRAN_SERDE_ERROR_NULL_POINTER,
            fortran_serde_abstract_array_op(hab_arr, 1, 0, NULL));
  ASSERT_EQ(FORTRAN_SERDE_ERROR_INVALID_ARGUMENT,
            fortran_serde_abstract_array_op(hab_arr, 99, 0, &vout));

  ASSERT_EQ(FORTRAN_SERDE_OK,
            fortran_serde_abstract_array_op(hab_arr, 0, habst, NULL));
  ASSERT_EQ(FORTRAN_SERDE_OK,
            fortran_serde_abstract_array_op(hab_arr, 0, habst, NULL));
  ASSERT_EQ(FORTRAN_SERDE_OK,
            fortran_serde_abstract_array_op(hab_arr, 0, habst, NULL));
  ASSERT_EQ(FORTRAN_SERDE_OK,
            fortran_serde_abstract_array_op(hab_arr, 0, habst, NULL));
  for (step = 1; step <= 12; step++) {
    ASSERT_EQ(FORTRAN_SERDE_OK, fortran_serde_fault_inject_after(step));
    rc = fortran_serde_abstract_array_op(hab_arr, 0, habst, NULL);
    ASSERT_EQ(FORTRAN_SERDE_OK, fs_p2_reset_alloc());
    if (rc == FORTRAN_SERDE_OK) {
      break;
    }
    ASSERT_EQ(FORTRAN_SERDE_ERROR_MEMORY, rc);
  }

  ASSERT_EQ(FORTRAN_SERDE_ERROR_OUT_OF_RANGE,
            fortran_serde_abstract_array_op(hab_arr, 2, 0, &vout));
  ASSERT_EQ(FORTRAN_SERDE_ERROR_OUT_OF_RANGE,
            fortran_serde_abstract_array_op(hab_arr, 2, 99, &vout));
  ASSERT_EQ(FORTRAN_SERDE_OK,
            fortran_serde_abstract_array_op(hab_arr, 2, 1, &vout));
  ASSERT_EQ(FORTRAN_SERDE_OK, fortran_serde_handle_release(vout));

  ASSERT_EQ(FORTRAN_SERDE_ERROR_NULL_POINTER,
            fortran_serde_abstract_json(NULL, 1, fbuf, sizeof(fbuf), &olen));
  vout = 0;
  ASSERT_EQ(FORTRAN_SERDE_ERROR_INVALID_HANDLE,
            fortran_serde_abstract_json(&vout, 1, fbuf, sizeof(fbuf), &olen));
  ASSERT_EQ(FORTRAN_SERDE_ERROR_BAD_HANDLE_TAG,
            fortran_serde_abstract_json(&hm, 1, fbuf, sizeof(fbuf), &olen));

  for (step = 1; step <= 20; step++) {
    ASSERT_EQ(FORTRAN_SERDE_OK, fortran_serde_fault_inject_after(step));
    rc = fortran_serde_abstract_json(&hab_arr, 1, fbuf, sizeof(fbuf), &olen);
    ASSERT_EQ(FORTRAN_SERDE_OK, fs_p2_reset_alloc());
    if (rc == FORTRAN_SERDE_OK) {
      break;
    }
    ASSERT_EQ(FORTRAN_SERDE_ERROR_MEMORY, rc);
  }

  vout = 0;
  ASSERT_EQ(FORTRAN_SERDE_ERROR_NULL_POINTER,
            fortran_serde_abstract_json(&vout, 0, NULL, 3u, NULL));
  strcpy(mut_buf, "{bad");
  ASSERT_EQ(FORTRAN_SERDE_ERROR_PARSE,
            fortran_serde_abstract_json(&vout, 0, mut_buf, 4u, NULL));
  strcpy(mut_buf, "{\"a\":1,\"b\":\"s\"}");
  for (step = 1; step <= 12; step++) {
    vout = 0;
    ASSERT_EQ(FORTRAN_SERDE_OK, fortran_serde_fault_inject_after(step));
    rc = fortran_serde_abstract_json(&vout, 0, mut_buf, 15u, NULL);
    ASSERT_EQ(FORTRAN_SERDE_OK, fs_p2_reset_alloc());
    if (rc == FORTRAN_SERDE_OK) {
      ASSERT_EQ(FORTRAN_SERDE_OK, fortran_serde_abstract_free(vout));
      break;
    }
    ASSERT(rc == FORTRAN_SERDE_ERROR_MEMORY || rc == FORTRAN_SERDE_ERROR_PARSE);
  }
  nfill = fs_p2_fill_handles(fill, 300);
  vout = 0;
  strcpy(mut_buf, "{\"a\":1}");
  ASSERT_EQ(FORTRAN_SERDE_ERROR_HANDLE_TABLE_FULL,
            fortran_serde_abstract_json(&vout, 0, mut_buf, 7u, NULL));
  ASSERT_EQ(FORTRAN_SERDE_OK, fs_p2_drain_handles(fill, nfill));

  ASSERT_EQ(FORTRAN_SERDE_OK, fortran_serde_abstract_free(hab_arr));
  ASSERT_EQ(FORTRAN_SERDE_OK, fortran_serde_abstract_free(habst));
  ASSERT_EQ(FORTRAN_SERDE_OK, fortran_serde_struct_free(hm));
  ASSERT_EQ(FORTRAN_SERDE_OK, fortran_serde_enum_free(henum));
  PASS();
}

/**
 * @brief Covers unbound record validation, `skip_if` (`A1`/`A4`/`I32` empty,
 * `ENUM` zero), flattened-child OOM deep-copy/insert branches, and integer
 * literal `raw_num_str` decimal deserialization.
 *
 * @return `greatest_test_res` status.
 */
TEST test_final_struct_json_edge_branches(void) {
  fortran_serde_i32_t henum = 0, hchild = 0, hm = 0, hrec = 0, hj = 0, fidx = 0;
  test_all_kinds_pod_t pod, out_pod;
  char jbuf[512];
  fortran_serde_u32_t olen = 0u;
  fortran_serde_error_t rc;
  int step;

  ASSERT_EQ(FORTRAN_SERDE_OK, fs_p2_reset_alloc());

  ASSERT_EQ(FORTRAN_SERDE_OK,
            fortran_serde_enum_create("EdgeEnum", 8u, FORTRAN_SERDE_CASE_NONE,
                                      0, &henum));
  ASSERT_EQ(FORTRAN_SERDE_OK, fortran_serde_enum_add_variant(
                                  henum, "ZERO", 4u, 0, NULL, 0u, 0, NULL));
  ASSERT_EQ(FORTRAN_SERDE_OK, fortran_serde_enum_add_variant(
                                  henum, "TEN", 3u, 10, NULL, 0u, 0, NULL));

  ASSERT_EQ(FORTRAN_SERDE_OK,
            fortran_serde_struct_create(
                "FlatChild", 9u, (fortran_serde_u32_t)sizeof(test_child_pod_t),
                FORTRAN_SERDE_CASE_NONE, 0, &hchild));
  ASSERT_EQ(FORTRAN_SERDE_OK,
            fortran_serde_struct_add_field(
                hchild, "region_code", 11u, FORTRAN_SERDE_FKIND_I32,
                (fortran_serde_u32_t)offsetof(test_child_pod_t, region_code),
                4u, 0, NULL));
  ASSERT_EQ(FORTRAN_SERDE_OK,
            fortran_serde_struct_add_field(
                hchild, "tag", 3u, FORTRAN_SERDE_FKIND_FSTR,
                (fortran_serde_u32_t)offsetof(test_child_pod_t, tag), 8u, 0,
                NULL));

  ASSERT_EQ(FORTRAN_SERDE_OK,
            fortran_serde_struct_create(
                "EdgePod", 7u,
                (fortran_serde_u32_t)sizeof(test_all_kinds_pod_t),
                FORTRAN_SERDE_CASE_NONE, 0, &hm));

  /* Unbound slot record validation -> fs_validate_single_field line 192 */
  ASSERT_EQ(FORTRAN_SERDE_OK,
            fortran_serde_struct_add_field(
                hm, "v_i32", 5u, FORTRAN_SERDE_FKIND_I32,
                (fortran_serde_u32_t)offsetof(test_all_kinds_pod_t, v_i32), 4u,
                0, &fidx));
  ASSERT_EQ(FORTRAN_SERDE_OK,
            fortran_serde_struct_field_set_serde(
                hm, fidx, NULL, 0u, NULL, 0u, 0, 0, FORTRAN_SERDE_SKIP_IF_EMPTY,
                0, 0, -1, NULL, 0u));
  ASSERT_EQ(FORTRAN_SERDE_OK, fortran_serde_record_create(hm, &hrec));
  ASSERT_EQ(FORTRAN_SERDE_ERROR_NULL_POINTER,
            fortran_serde_struct_validate(hm, NULL, hrec));
  ASSERT_EQ(FORTRAN_SERDE_OK, fortran_serde_record_free(hrec));

  /* A1 + A4 + CSTR with SKIP_IF_EMPTY; ENUM with SKIP_IF_ZERO; DECIMAL; flatten
   */
  ASSERT_EQ(FORTRAN_SERDE_OK,
            fortran_serde_struct_add_field(
                hm, "v_cstr", 6u, FORTRAN_SERDE_FKIND_CSTR,
                (fortran_serde_u32_t)offsetof(test_all_kinds_pod_t, v_cstr), 8u,
                0, &fidx));
  ASSERT_EQ(FORTRAN_SERDE_OK,
            fortran_serde_struct_field_set_serde(
                hm, fidx, NULL, 0u, NULL, 0u, 0, 0, FORTRAN_SERDE_SKIP_IF_EMPTY,
                0, 0, -1, NULL, 0u));

  ASSERT_EQ(FORTRAN_SERDE_OK,
            fortran_serde_struct_add_field(
                hm, "v_a1", 4u, FORTRAN_SERDE_FKIND_A1,
                (fortran_serde_u32_t)offsetof(test_all_kinds_pod_t, v_a1), 4u,
                0, &fidx));
  ASSERT_EQ(FORTRAN_SERDE_OK,
            fortran_serde_struct_field_set_serde(
                hm, fidx, NULL, 0u, NULL, 0u, 0, 0, FORTRAN_SERDE_SKIP_IF_EMPTY,
                0, 0, -1, NULL, 0u));

  ASSERT_EQ(FORTRAN_SERDE_OK,
            fortran_serde_struct_add_field(
                hm, "v_a4", 4u, FORTRAN_SERDE_FKIND_A4,
                (fortran_serde_u32_t)offsetof(test_all_kinds_pod_t, v_a4), 8u,
                0, &fidx));
  ASSERT_EQ(FORTRAN_SERDE_OK,
            fortran_serde_struct_field_set_serde(
                hm, fidx, NULL, 0u, NULL, 0u, 0, 0, FORTRAN_SERDE_SKIP_IF_EMPTY,
                0, 0, -1, NULL, 0u));

  ASSERT_EQ(FORTRAN_SERDE_OK,
            fortran_serde_struct_add_field(
                hm, "v_enum", 6u, FORTRAN_SERDE_FKIND_ENUM,
                (fortran_serde_u32_t)offsetof(test_all_kinds_pod_t, v_enum), 4u,
                0, &fidx));
  ASSERT_EQ(FORTRAN_SERDE_OK,
            fortran_serde_struct_field_set_ref(hm, fidx, henum, 0, 0, -1));
  ASSERT_EQ(FORTRAN_SERDE_OK,
            fortran_serde_struct_field_set_serde(
                hm, fidx, NULL, 0u, NULL, 0u, 0, 0, FORTRAN_SERDE_SKIP_IF_ZERO,
                0, 0, -1, NULL, 0u));

  ASSERT_EQ(FORTRAN_SERDE_OK,
            fortran_serde_struct_add_field(
                hm, "v_dec", 5u, FORTRAN_SERDE_FKIND_DECIMAL,
                (fortran_serde_u32_t)offsetof(test_all_kinds_pod_t, v_dec),
                (fortran_serde_u32_t)sizeof(fortran_serde_decimal_t), 0,
                &fidx));

  ASSERT_EQ(FORTRAN_SERDE_OK,
            fortran_serde_struct_add_field(
                hm, "v_child", 7u, FORTRAN_SERDE_FKIND_STRUCT,
                (fortran_serde_u32_t)offsetof(test_all_kinds_pod_t, v_child),
                (fortran_serde_u32_t)sizeof(test_child_pod_t), 0, &fidx));
  ASSERT_EQ(FORTRAN_SERDE_OK,
            fortran_serde_struct_field_set_ref(hm, fidx, hchild, 0, 0, -1));
  ASSERT_EQ(FORTRAN_SERDE_OK,
            fortran_serde_struct_field_set_serde(
                hm, fidx, NULL, 0u, NULL, 0u, 0, 0, FORTRAN_SERDE_SKIP_IF_NONE,
                1, 0, -1, NULL, 0u));

  memset(&pod, 0, sizeof(pod));
  pod.v_dec.precision = 1u;
  pod.v_dec.scale = 0u;
  pod.v_dec.digits[0] = 0u;
  ASSERT_EQ(FORTRAN_SERDE_OK, fortran_serde_cstr_to_a1("", pod.v_a1, 4u, NULL));
  ASSERT_EQ(FORTRAN_SERDE_OK, fortran_serde_cstr_to_a4("", pod.v_a4, 8u, NULL));
  memset(pod.v_child.tag, ' ', sizeof(pod.v_child.tag));
  memcpy(pod.v_child.tag, "OK", 2u);
  pod.v_child.region_code = 7;
  pod.v_enum = 0;
  ASSERT_EQ(FORTRAN_SERDE_OK, fortran_serde_struct_to_json_str(
                                  hm, &pod, 0, 0, jbuf, sizeof(jbuf), &olen));

  ASSERT_EQ(FORTRAN_SERDE_OK,
            fortran_serde_cstr_to_a1("XY", pod.v_a1, 4u, NULL));
  ASSERT_EQ(FORTRAN_SERDE_OK,
            fortran_serde_cstr_to_a4("ABCD", pod.v_a4, 8u, NULL));
  memcpy(pod.v_cstr, "hi", 3u);
  pod.v_enum = 10;
  ASSERT_EQ(FORTRAN_SERDE_OK, fortran_serde_struct_to_json_str(
                                  hm, &pod, 0, 0, jbuf, sizeof(jbuf), &olen));

  /* OOM sweep across flattened child deep-copy & parent object insertion */
  for (step = 1; step <= 120; step++) {
    hj = 0;
    ASSERT_EQ(FORTRAN_SERDE_OK, fortran_serde_fault_inject_after(step));
    rc = fortran_serde_struct_to_json_val(hm, &pod, 0, &hj);
    ASSERT_EQ(FORTRAN_SERDE_OK, fs_p2_reset_alloc());
    if (rc == FORTRAN_SERDE_OK) {
      ASSERT_EQ(FORTRAN_SERDE_OK, fortran_serde_json_free(hj));
      break;
    }
    ASSERT_EQ(FORTRAN_SERDE_ERROR_MEMORY, rc);
  }
  ASSERT_EQ(FORTRAN_SERDE_OK, rc);

  /* Integer JSONNumber literal -> raw_num_str decimal path (lines 757-758) */
  memset(&out_pod, 0, sizeof(out_pod));
  ASSERT_EQ(FORTRAN_SERDE_OK, fortran_serde_struct_from_json_str(
                                  hm, "{\"v_dec\":42}", 12u, &out_pod, 0));
  ASSERT_EQ(0, (int)out_pod.v_dec.scale);

  ASSERT_EQ(FORTRAN_SERDE_OK, fortran_serde_struct_free(hm));
  ASSERT_EQ(FORTRAN_SERDE_OK, fortran_serde_struct_free(hchild));
  ASSERT_EQ(FORTRAN_SERDE_OK, fortran_serde_enum_free(henum));

  /* Fresh struct OOM on very first add_field (field_cap 0 -> 8 realloc) */
  ASSERT_EQ(FORTRAN_SERDE_OK,
            fortran_serde_struct_create("FreshOom", 8u, 4u,
                                        FORTRAN_SERDE_CASE_NONE, 0, &hm));
  ASSERT_EQ(FORTRAN_SERDE_OK, fortran_serde_fault_inject_after(1));
  ASSERT_EQ(FORTRAN_SERDE_ERROR_MEMORY,
            fortran_serde_struct_add_field(hm, "x", 1u, FORTRAN_SERDE_FKIND_I32,
                                           0u, 4u, 0, NULL));
  ASSERT_EQ(FORTRAN_SERDE_OK, fs_p2_reset_alloc());
  ASSERT_EQ(FORTRAN_SERDE_OK, fortran_serde_struct_free(hm));
  PASS();
}

/**
 * @brief Registers all Pillar 2 Struct/Record/JSON unit and OOM tests.
 */
SUITE(pillar2_struct_json_suite) {
  RUN_TEST(test_offset_struct_flatten_serde_and_validation);
  RUN_TEST(test_slot_soa_record_and_abstract_struct);
  RUN_TEST(test_struct_meta_and_registry_exhaustive);
  RUN_TEST(test_decimal_and_all_scalar_vector_nested_kinds);
  RUN_TEST(test_skip_rules_validation_and_row_errors);
  RUN_TEST(test_patch_schema_form_and_abstract_exhaustive);
  RUN_TEST(test_final_struct_json_edge_branches);
}

GREATEST_MAIN_DEFS();

/**
 * @brief Test runner entry point for Pillar 2 Struct/JSON suite.
 *
 * @param[in] argc Argument count.
 * @param[in] argv Argument vector.
 * @return Process exit status (`0` on success).
 */
int main(int argc, char **argv) {
  GREATEST_MAIN_BEGIN();
  RUN_SUITE(pillar2_struct_json_suite);
  GREATEST_MAIN_END();
}
