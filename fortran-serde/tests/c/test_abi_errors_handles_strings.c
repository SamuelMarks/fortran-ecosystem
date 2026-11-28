/**
 * @file test_abi_errors_handles_strings.c
 * @brief Phase 9.1 ISO C89 unit suite testing POD ABI layouts,
 * `<ISO_Fortran_binding.h>` CFI layout parity, 100% of `fortran_serde_error_t`
 * mappings, 31-bit tagged handle registry branches, allocators, `CHARACTER` /
 * `A1` / `A4` Hollerith shims, and `CddSerdeCaseRule` rewrites.
 */

/* clang-format off */
#ifndef C_ORM_TEST_ALLOCATOR
#define C_ORM_TEST_ALLOCATOR 1
#endif
#include "fortran_serde_ffi.h"
#include "cdd_c_error.h"
#include "c_orm_api.h"
#if defined(FORTRAN_SERDE_HAS_CFI_HEADER)
#include <ISO_Fortran_binding.h>
#endif
#include "greatest.h"
#include <stddef.h>
#include <string.h>
/* clang-format on */

/** @brief Dummy destructor counting invocations for handle tests. */
static int g_dtor_calls = 0;
static fortran_serde_error_t g_dtor_rc = FORTRAN_SERDE_OK;

static fortran_serde_error_t dummy_dtor(void *ptr) {
  (void)ptr;
  g_dtor_calls++;
  return g_dtor_rc;
}

TEST test_abi_pod_and_cfi_layout(void) {
  fortran_serde_cfi_cdesc_t cd;
  fortran_serde_cfi_cdesc_t arr2d;
  size_t total = 0u;
  int is_contig = 0;
  void *ep = NULL;
  double mat[6] = {1.0, 2.0, 3.0, 4.0, 5.0, 6.0};
  char chbuf[8];
  memcpy(chbuf, "HELLO   ", 8u);

  ASSERT_EQ(16u, (unsigned)sizeof(fortran_serde_i128_t));
  ASSERT_EQ(16u, (unsigned)sizeof(fortran_serde_u128_t));
  ASSERT_EQ(8u, (unsigned)sizeof(fortran_serde_complex64_t));
  ASSERT_EQ(16u, (unsigned)sizeof(fortran_serde_complex128_t));
  ASSERT_EQ(44u, (unsigned)sizeof(fortran_serde_decimal_t));
  ASSERT_EQ(24u, (unsigned)sizeof(fortran_serde_json_parse_err_t));
  ASSERT_EQ(16u, (unsigned)sizeof(fortran_serde_json_parse_opts_t));

#if defined(FORTRAN_SERDE_HAS_CFI_HEADER)
  ASSERT_EQ(offsetof(CFI_cdesc_t, base_addr),
            offsetof(fortran_serde_cfi_cdesc_t, base_addr));
  ASSERT_EQ(offsetof(CFI_cdesc_t, elem_len),
            offsetof(fortran_serde_cfi_cdesc_t, elem_len));
  ASSERT_EQ(offsetof(CFI_cdesc_t, version),
            offsetof(fortran_serde_cfi_cdesc_t, version));
  ASSERT_EQ(offsetof(CFI_cdesc_t, rank),
            offsetof(fortran_serde_cfi_cdesc_t, rank));
  ASSERT_EQ(offsetof(CFI_cdesc_t, attribute),
            offsetof(fortran_serde_cfi_cdesc_t, attribute));
  ASSERT_EQ(offsetof(CFI_cdesc_t, type),
            offsetof(fortran_serde_cfi_cdesc_t, type));
  ASSERT_EQ(offsetof(CFI_cdesc_t, dim),
            offsetof(fortran_serde_cfi_cdesc_t, dim));
#endif
  ASSERT_EQ(FORTRAN_SERDE_OK, fortran_serde_cfi_abi_verify());

  /* char0 validation branches */
  ASSERT_EQ(FORTRAN_SERDE_ERROR_NULL_POINTER,
            fortran_serde_cfi_validate_char0(NULL));
  memset(&cd, 0, sizeof(cd));
  cd.rank = 1;
  ASSERT_EQ(FORTRAN_SERDE_ERROR_DESCRIPTOR_RANK,
            fortran_serde_cfi_validate_char0(&cd));
  cd.rank = 0;
  cd.elem_len = 8u;
  cd.base_addr = NULL;
  ASSERT_EQ(FORTRAN_SERDE_ERROR_DESCRIPTOR_TYPE,
            fortran_serde_cfi_validate_char0(&cd));
  cd.elem_len = 0u;
  ASSERT_EQ(FORTRAN_SERDE_OK, fortran_serde_cfi_validate_char0(&cd));
  cd.elem_len = 8u;
  cd.base_addr = chbuf;
  ASSERT_EQ(FORTRAN_SERDE_OK, fortran_serde_cfi_validate_char0(&cd));

  /* array validation + stride walker (including negative & strided slices!) */
  ASSERT_EQ(FORTRAN_SERDE_ERROR_NULL_POINTER,
            fortran_serde_cfi_validate_array(NULL, 1, 8u, 1));
  memset(&arr2d, 0, sizeof(arr2d));
  arr2d.rank = 0;
  ASSERT_EQ(FORTRAN_SERDE_ERROR_DESCRIPTOR_RANK,
            fortran_serde_cfi_validate_array(&arr2d, 0, 8u, 1));
  arr2d.rank = 16;
  ASSERT_EQ(FORTRAN_SERDE_ERROR_DESCRIPTOR_RANK,
            fortran_serde_cfi_validate_array(&arr2d, 0, 8u, 1));

  arr2d.rank = 2;
  arr2d.elem_len = 0u;
  ASSERT_EQ(FORTRAN_SERDE_ERROR_DESCRIPTOR_TYPE,
            fortran_serde_cfi_validate_array(&arr2d, 0, 0u, 0));

  arr2d.elem_len = 8u;
  arr2d.base_addr = mat;
  arr2d.dim[0].lower_bound = 1;
  arr2d.dim[0].extent = -1;
  arr2d.dim[0].sm = (ptrdiff_t)sizeof(double);
  arr2d.dim[1].lower_bound = 1;
  arr2d.dim[1].extent = 3;
  arr2d.dim[1].sm = (ptrdiff_t)(2u * sizeof(double));
  ASSERT_EQ(FORTRAN_SERDE_ERROR_DESCRIPTOR_TYPE,
            fortran_serde_cfi_validate_array(&arr2d, 0, 0u, 0));

  arr2d.dim[0].extent = 0;
  arr2d.base_addr = NULL;
  ASSERT_EQ(FORTRAN_SERDE_OK,
            fortran_serde_cfi_validate_array(&arr2d, 2, 8u, 1));

  arr2d.dim[0].extent = 2;
  ASSERT_EQ(FORTRAN_SERDE_OK,
            fortran_serde_cfi_validate_array(&arr2d, 2, 8u, 0));
  ASSERT_EQ(FORTRAN_SERDE_ERROR_NULL_POINTER,
            fortran_serde_cfi_validate_array(&arr2d, 2, 8u, 1));

  arr2d.base_addr = mat;
  ASSERT_EQ(FORTRAN_SERDE_ERROR_DESCRIPTOR_RANK,
            fortran_serde_cfi_validate_array(&arr2d, 1, 8u, 1));
  ASSERT_EQ(FORTRAN_SERDE_ERROR_DESCRIPTOR_TYPE,
            fortran_serde_cfi_validate_array(&arr2d, 2, 4u, 1));
  ASSERT_EQ(FORTRAN_SERDE_OK,
            fortran_serde_cfi_validate_array(&arr2d, 2, 8u, 1));

  /* total_elems branches */
  ASSERT_EQ(FORTRAN_SERDE_ERROR_NULL_POINTER,
            fortran_serde_cfi_total_elems(NULL, &total, &is_contig));
  ASSERT_EQ(FORTRAN_SERDE_ERROR_NULL_POINTER,
            fortran_serde_cfi_total_elems(&arr2d, NULL, &is_contig));
  arr2d.rank = 0;
  ASSERT_EQ(FORTRAN_SERDE_ERROR_DESCRIPTOR_RANK,
            fortran_serde_cfi_total_elems(&arr2d, &total, &is_contig));
  arr2d.rank = 16;
  ASSERT_EQ(FORTRAN_SERDE_ERROR_DESCRIPTOR_RANK,
            fortran_serde_cfi_total_elems(&arr2d, &total, &is_contig));
  arr2d.rank = 2;
  arr2d.dim[0].extent = -1;
  ASSERT_EQ(FORTRAN_SERDE_ERROR_DESCRIPTOR_TYPE,
            fortran_serde_cfi_total_elems(&arr2d, &total, &is_contig));
  arr2d.dim[0].extent = 0;
  ASSERT_EQ(FORTRAN_SERDE_OK,
            fortran_serde_cfi_total_elems(&arr2d, &total, &is_contig));
  ASSERT_EQ(0u, (unsigned)total);

  arr2d.dim[0].extent = (ptrdiff_t)(((size_t)-1) >> 1);
  arr2d.dim[1].extent = 4;
  ASSERT_EQ(FORTRAN_SERDE_ERROR_OVERFLOW,
            fortran_serde_cfi_total_elems(&arr2d, &total, &is_contig));

  arr2d.dim[0].extent = 2;
  arr2d.dim[1].extent = 3;
  ASSERT_EQ(FORTRAN_SERDE_OK,
            fortran_serde_cfi_total_elems(&arr2d, &total, &is_contig));
  ASSERT_EQ(6u, (unsigned)total);
  ASSERT_EQ(1, is_contig);

  /* Non-contiguous slice sm[0] = 2 * sizeof(double) */
  arr2d.dim[0].extent = 2;
  arr2d.dim[0].sm = (ptrdiff_t)(2u * sizeof(double));
  arr2d.dim[1].extent = 1;
  arr2d.dim[1].sm = (ptrdiff_t)(4u * sizeof(double));
  ASSERT_EQ(FORTRAN_SERDE_OK,
            fortran_serde_cfi_total_elems(&arr2d, &total, &is_contig));
  ASSERT_EQ(2u, (unsigned)total);
  ASSERT_EQ(0, is_contig);
  ASSERT_EQ(FORTRAN_SERDE_OK, fortran_serde_cfi_elem_ptr(&arr2d, 1u, &ep));
  ASSERT_EQ(3.0, *(double *)ep);
  ASSERT_EQ(FORTRAN_SERDE_ERROR_OUT_OF_RANGE,
            fortran_serde_cfi_elem_ptr(&arr2d, 5u, &ep));
  arr2d.base_addr = NULL;
  ASSERT_EQ(FORTRAN_SERDE_ERROR_OUT_OF_RANGE,
            fortran_serde_cfi_elem_ptr(&arr2d, 0u, &ep));
  arr2d.rank = 0;
  ASSERT_EQ(FORTRAN_SERDE_ERROR_DESCRIPTOR_RANK,
            fortran_serde_cfi_elem_ptr(&arr2d, 0u, &ep));
  ASSERT_EQ(FORTRAN_SERDE_ERROR_NULL_POINTER,
            fortran_serde_cfi_elem_ptr(NULL, 0u, &ep));
  ASSERT_EQ(FORTRAN_SERDE_ERROR_NULL_POINTER,
            fortran_serde_cfi_elem_ptr(&arr2d, 0u, NULL));
  PASS();
}

TEST test_all_errors_and_version(void) {
  int code;
  const char *nm = NULL;
  const char *cat = NULL;
  char fbuf[128];
  char tiny[4];
  fortran_serde_u32_t olen = 0u;

  ASSERT_EQ(FORTRAN_SERDE_OK,
            fortran_serde_error_keep(FORTRAN_SERDE_OK, FORTRAN_SERDE_OK));
  ASSERT_EQ(FORTRAN_SERDE_ERROR_PARSE,
            fortran_serde_error_keep(FORTRAN_SERDE_ERROR_PARSE,
                                     FORTRAN_SERDE_ERROR_IO));
  ASSERT_EQ(FORTRAN_SERDE_ERROR_IO,
            fortran_serde_error_keep(FORTRAN_SERDE_OK, FORTRAN_SERDE_ERROR_IO));

  for (code = 0; code <= (int)FORTRAN_SERDE_ERROR_OWNERSHIP_VIOLATION; code++) {
    ASSERT_EQ(FORTRAN_SERDE_OK,
              fortran_serde_error_name((fortran_serde_error_t)code, &nm));
    ASSERT(nm != NULL && strlen(nm) > 0u);
    ASSERT_EQ(FORTRAN_SERDE_OK,
              fortran_serde_error_category((fortran_serde_error_t)code, &cat));
    ASSERT(cat != NULL && strlen(cat) > 0u);
  }
  ASSERT_EQ(FORTRAN_SERDE_ERROR_NULL_POINTER,
            fortran_serde_error_name(FORTRAN_SERDE_OK, NULL));
  ASSERT_EQ(FORTRAN_SERDE_ERROR_NULL_POINTER,
            fortran_serde_error_category(FORTRAN_SERDE_OK, NULL));
  ASSERT_EQ(FORTRAN_SERDE_ERROR_INVALID_ARGUMENT,
            fortran_serde_error_name((fortran_serde_error_t)(-1), &nm));
  ASSERT_EQ(FORTRAN_SERDE_ERROR_INVALID_ARGUMENT,
            fortran_serde_error_category((fortran_serde_error_t)(-1), &cat));
  ASSERT_EQ(FORTRAN_SERDE_ERROR_INVALID_ARGUMENT,
            fortran_serde_error_name((fortran_serde_error_t)999, &nm));
  ASSERT_EQ(FORTRAN_SERDE_ERROR_INVALID_ARGUMENT,
            fortran_serde_error_category((fortran_serde_error_t)999, &cat));

  /* cdd-c & c-orm error translation */
  for (code = -1; code <= 12; code++) {
    fortran_serde_error_t m = fortran_serde_error_from_cdd(code);
    ASSERT((int)m >= 0);
  }
  for (code = -1; code <= 35; code++) {
    fortran_serde_error_t m = fortran_serde_error_from_c_orm(code);
    ASSERT((int)m >= 0);
  }

  ASSERT_EQ(FORTRAN_SERDE_OK,
            fortran_serde_error_format(FORTRAN_SERDE_ERROR_PARSE, "line 3",
                                       fbuf, sizeof(fbuf), &olen));
  ASSERT(olen > 8u);
  ASSERT_EQ(FORTRAN_SERDE_OK,
            fortran_serde_error_format(FORTRAN_SERDE_OK, "", fbuf, sizeof(fbuf),
                                       &olen));
  ASSERT_EQ(FORTRAN_SERDE_OK,
            fortran_serde_error_format(FORTRAN_SERDE_OK, NULL, fbuf,
                                       sizeof(fbuf), NULL));
  ASSERT_EQ(FORTRAN_SERDE_OK,
            fortran_serde_error_format((fortran_serde_error_t)(-1), NULL, fbuf,
                                       sizeof(fbuf), &olen));
  ASSERT_EQ(FORTRAN_SERDE_OK,
            fortran_serde_error_format((fortran_serde_error_t)999, "info", fbuf,
                                       sizeof(fbuf), &olen));
  ASSERT_EQ(FORTRAN_SERDE_ERROR_TRUNCATION,
            fortran_serde_error_format(FORTRAN_SERDE_ERROR_PARSE, "too long",
                                       tiny, sizeof(tiny), &olen));
  ASSERT_EQ(
      FORTRAN_SERDE_ERROR_NULL_POINTER,
      fortran_serde_error_format(FORTRAN_SERDE_OK, NULL, NULL, 10u, NULL));

  ASSERT_EQ(FORTRAN_SERDE_OK, fortran_serde_version(fbuf, sizeof(fbuf), &olen));
  ASSERT_EQ(5u, (unsigned)olen);
  ASSERT_EQ(0, memcmp(fbuf, "0.1.0", 5u));
  ASSERT_EQ(FORTRAN_SERDE_ERROR_TRUNCATION,
            fortran_serde_version(tiny, 2u, &olen));
  PASS();
}

TEST test_handles_and_allocators(void) {
  int dummy_obj = 42;
  int arr_objs[FORTRAN_SERDE_HANDLE_CAP + 2];
  fortran_serde_i32_t h_all[FORTRAN_SERDE_HANDLE_CAP];
  fortran_serde_i32_t h1 = 0;
  fortran_serde_i32_t h_const = 0;
  fortran_serde_i32_t hj = 0;
  fortran_serde_i32_t rem = 0;
  fortran_serde_handle_tag_t tag = FORTRAN_SERDE_HTAG_ANY;
  fortran_serde_i32_t gen = 0;
  fortran_serde_i32_t owns = 0;
  fortran_serde_u32_t active = 0u;
  void *resolved = NULL;
  void *p = NULL;
  char *dup = NULL;
  int i;

  ASSERT_EQ(FORTRAN_SERDE_OK, fortran_serde_alloc_init());
  ASSERT_EQ(FORTRAN_SERDE_OK, fortran_serde_handles_reset_all());
  g_dtor_calls = 0;
  g_dtor_rc = FORTRAN_SERDE_OK;

  /* Register argument validation */
  ASSERT_EQ(FORTRAN_SERDE_ERROR_NULL_POINTER,
            fortran_serde_handle_register(NULL, FORTRAN_SERDE_HTAG_JSON_VAL, 1,
                                          dummy_dtor, &h1));
  ASSERT_EQ(FORTRAN_SERDE_ERROR_NULL_POINTER,
            fortran_serde_handle_register(
                &dummy_obj, FORTRAN_SERDE_HTAG_JSON_VAL, 1, dummy_dtor, NULL));
  ASSERT_EQ(FORTRAN_SERDE_ERROR_INVALID_ARGUMENT,
            fortran_serde_handle_register(&dummy_obj, FORTRAN_SERDE_HTAG_ANY, 1,
                                          dummy_dtor, &h1));
  ASSERT_EQ(FORTRAN_SERDE_ERROR_INVALID_ARGUMENT,
            fortran_serde_handle_register(&dummy_obj,
                                          (fortran_serde_handle_tag_t)99, 1,
                                          dummy_dtor, &h1));

  /* Forged bit-pattern validation in fs_lookup_slot */
  ASSERT_EQ(FORTRAN_SERDE_ERROR_INVALID_HANDLE,
            fortran_serde_handle_release(0));
  ASSERT_EQ(FORTRAN_SERDE_ERROR_INVALID_HANDLE,
            fortran_serde_handle_release((1 << 21) | (1 << 16) | 0));
  ASSERT_EQ(FORTRAN_SERDE_ERROR_INVALID_HANDLE,
            fortran_serde_handle_release((1 << 21) | (1 << 16) |
                                         (FORTRAN_SERDE_HANDLE_CAP + 1)));
  ASSERT_EQ(FORTRAN_SERDE_ERROR_INVALID_HANDLE,
            fortran_serde_handle_release((0 << 21) | (1 << 16) | 1));
  ASSERT_EQ(FORTRAN_SERDE_ERROR_INVALID_HANDLE,
            fortran_serde_handle_release((1 << 21) | (0 << 16) | 1));
  ASSERT_EQ(FORTRAN_SERDE_ERROR_INVALID_HANDLE,
            fortran_serde_handle_release((1 << 21) | (31 << 16) | 1));

  /* Register, inspect, resolve, forged active mismatches, stale detection */
  ASSERT_EQ(FORTRAN_SERDE_OK,
            fortran_serde_handle_register(
                &dummy_obj, FORTRAN_SERDE_HTAG_JSON_VAL, 1, dummy_dtor, &h1));
  ASSERT(h1 > 0);
  ASSERT_EQ(FORTRAN_SERDE_ERROR_NULL_POINTER,
            fortran_serde_handle_resolve(h1, FORTRAN_SERDE_HTAG_ANY, NULL));
  ASSERT_EQ(FORTRAN_SERDE_OK, fortran_serde_handle_resolve(
                                  h1, FORTRAN_SERDE_HTAG_ANY, &resolved));
  ASSERT_EQ(&dummy_obj, resolved);

  /* Active slot with mismatched generation, tag, or owns bit */
  ASSERT_EQ(FORTRAN_SERDE_ERROR_STALE_HANDLE,
            fortran_serde_handle_resolve(h1 ^ (3 << 21), FORTRAN_SERDE_HTAG_ANY,
                                         &resolved));
  ASSERT_EQ(
      FORTRAN_SERDE_ERROR_BAD_HANDLE_TAG,
      fortran_serde_handle_resolve(
          (h1 & ~(0x1F << 16)) | ((int)FORTRAN_SERDE_HTAG_ENUM_META << 16),
          FORTRAN_SERDE_HTAG_ANY, &resolved));
  ASSERT_EQ(FORTRAN_SERDE_ERROR_BAD_HANDLE_TAG,
            fortran_serde_handle_resolve(h1 ^ (1 << 30), FORTRAN_SERDE_HTAG_ANY,
                                         &resolved));

  ASSERT_EQ(FORTRAN_SERDE_ERROR_INVALID_HANDLE,
            fortran_serde_handle_inspect(0, &tag, &gen, &owns));
  ASSERT_EQ(FORTRAN_SERDE_OK,
            fortran_serde_handle_inspect(h1, NULL, NULL, NULL));
  ASSERT_EQ(FORTRAN_SERDE_OK,
            fortran_serde_handle_inspect(h1, &tag, &gen, &owns));
  ASSERT_EQ(FORTRAN_SERDE_HTAG_JSON_VAL, tag);
  ASSERT_EQ(1, owns);
  ASSERT_EQ(FORTRAN_SERDE_ERROR_BAD_HANDLE_TAG,
            fortran_serde_handle_resolve(h1, FORTRAN_SERDE_HTAG_ENUM_META,
                                         &resolved));
  ASSERT_EQ(FORTRAN_SERDE_OK, fortran_serde_handle_resolve(
                                  h1, FORTRAN_SERDE_HTAG_JSON_VAL, &resolved));
  ASSERT_EQ(&dummy_obj, resolved);
  ASSERT_EQ(FORTRAN_SERDE_OK, fortran_serde_handle_release(h1));
  ASSERT_EQ(1, g_dtor_calls);
  ASSERT_EQ(FORTRAN_SERDE_ERROR_STALE_HANDLE, fortran_serde_handle_release(h1));

  /* Owned handle with NULL destructor + owned detach + dtor error */
  ASSERT_EQ(FORTRAN_SERDE_OK,
            fortran_serde_handle_register(
                &dummy_obj, FORTRAN_SERDE_HTAG_JSON_VAL, 1, NULL, &h1));
  ASSERT_EQ(FORTRAN_SERDE_OK, fortran_serde_handle_release(h1));

  ASSERT_EQ(FORTRAN_SERDE_OK,
            fortran_serde_handle_register(
                &dummy_obj, FORTRAN_SERDE_HTAG_JSON_VAL, 1, dummy_dtor, &h1));
  ASSERT_EQ(FORTRAN_SERDE_ERROR_NULL_POINTER,
            fortran_serde_handle_detach(h1, FORTRAN_SERDE_HTAG_JSON_VAL, NULL));
  ASSERT_EQ(
      FORTRAN_SERDE_ERROR_INVALID_HANDLE,
      fortran_serde_handle_detach(0, FORTRAN_SERDE_HTAG_JSON_VAL, &resolved));
  ASSERT_EQ(FORTRAN_SERDE_OK, fortran_serde_handle_detach(
                                  h1, FORTRAN_SERDE_HTAG_JSON_VAL, &resolved));
  ASSERT_EQ(&dummy_obj, resolved);
  ASSERT_EQ(1, g_dtor_calls);

  g_dtor_rc = FORTRAN_SERDE_ERROR_IO;
  ASSERT_EQ(FORTRAN_SERDE_OK,
            fortran_serde_handle_register(
                &dummy_obj, FORTRAN_SERDE_HTAG_JSON_VAL, 1, dummy_dtor, &h1));
  ASSERT_EQ(FORTRAN_SERDE_ERROR_IO, fortran_serde_handle_release(h1));
  g_dtor_rc = FORTRAN_SERDE_OK;

  /* 9-bit generation counter wraparound (511 -> 1) */
  for (i = 0; i < 515; i++) {
    ASSERT_EQ(FORTRAN_SERDE_OK,
              fortran_serde_handle_register(
                  &dummy_obj, FORTRAN_SERDE_HTAG_JSON_VAL, 0, NULL, &h1));
    ASSERT(h1 > 0);
    ASSERT_EQ(FORTRAN_SERDE_OK, fortran_serde_handle_release(h1));
  }

  /* Borrowed const handle cannot be detached */
  ASSERT_EQ(FORTRAN_SERDE_OK,
            fortran_serde_handle_register_const(
                &dummy_obj, FORTRAN_SERDE_HTAG_JSON_VAL, &h_const));
  ASSERT_EQ(FORTRAN_SERDE_ERROR_OWNERSHIP_VIOLATION,
            fortran_serde_handle_detach(h_const, FORTRAN_SERDE_HTAG_JSON_VAL,
                                        &resolved));
  ASSERT_EQ(FORTRAN_SERDE_OK, fortran_serde_handle_release(h_const));

  /* Exhaust handle table (256 slots) with mix of owned+dtor, owned+NULL,
   * borrowed */
  ASSERT_EQ(FORTRAN_SERDE_ERROR_NULL_POINTER,
            fortran_serde_handles_active_count(NULL));
  for (i = 0; i < FORTRAN_SERDE_HANDLE_CAP; i++) {
    arr_objs[i] = i;
    if (i == 0) {
      ASSERT_EQ(FORTRAN_SERDE_OK, fortran_serde_handle_register(
                                      &arr_objs[i], FORTRAN_SERDE_HTAG_JSON_VAL,
                                      1, dummy_dtor, &h_all[i]));
    } else if (i == 1) {
      ASSERT_EQ(FORTRAN_SERDE_OK, fortran_serde_handle_register(
                                      &arr_objs[i], FORTRAN_SERDE_HTAG_JSON_VAL,
                                      1, NULL, &h_all[i]));
    } else {
      ASSERT_EQ(FORTRAN_SERDE_OK, fortran_serde_handle_register(
                                      &arr_objs[i], FORTRAN_SERDE_HTAG_JSON_VAL,
                                      0, NULL, &h_all[i]));
    }
    ASSERT(h_all[i] > 0);
  }
  ASSERT_EQ(FORTRAN_SERDE_OK, fortran_serde_handles_active_count(&active));
  ASSERT_EQ((unsigned)FORTRAN_SERDE_HANDLE_CAP, (unsigned)active);
  ASSERT_EQ(FORTRAN_SERDE_ERROR_HANDLE_TABLE_FULL,
            fortran_serde_handle_register(
                &dummy_obj, FORTRAN_SERDE_HTAG_JSON_VAL, 0, NULL, &h1));
  ASSERT_EQ(FORTRAN_SERDE_OK, fortran_serde_handles_reset_all());
  ASSERT_EQ(FORTRAN_SERDE_OK, fortran_serde_handles_active_count(&active));
  ASSERT_EQ(0u, (unsigned)active);

  /* Allocator helpers, upstream cdd-c & c-orm bridges, and OOM injection */
  ASSERT_EQ(FORTRAN_SERDE_ERROR_NULL_POINTER,
            fortran_serde_fault_remaining(NULL));
  ASSERT_EQ(FORTRAN_SERDE_OK, fortran_serde_fault_inject_after(2));
  ASSERT_EQ(FORTRAN_SERDE_OK, fortran_serde_fault_remaining(&rem));
  ASSERT_EQ(2, rem);
  ASSERT_EQ(FORTRAN_SERDE_OK, fortran_serde_malloc(8u, &p));
  ASSERT_EQ(FORTRAN_SERDE_OK, fortran_serde_free(p));
  ASSERT_EQ(FORTRAN_SERDE_ERROR_MEMORY, fortran_serde_malloc(8u, &p));
  ASSERT_EQ(FORTRAN_SERDE_OK, fortran_serde_fault_remaining(&rem));
  ASSERT_EQ(0, rem);

  /* cdd-c JSON allocator bridge + OOM */
  ASSERT_EQ(FORTRAN_SERDE_OK, fortran_serde_fault_inject_after(1));
  ASSERT_EQ(FORTRAN_SERDE_ERROR_MEMORY,
            fortran_serde_json_new_str("x", 1u, 1, &hj));
  ASSERT_EQ(FORTRAN_SERDE_OK, fortran_serde_alloc_init());
  ASSERT_EQ(FORTRAN_SERDE_OK, fortran_serde_json_new_str("x", 1u, 1, &hj));
  ASSERT_EQ(FORTRAN_SERDE_OK, fortran_serde_json_free(hj));

  /* c-orm allocator bridge + OOM */
  ASSERT_EQ(C_ORM_OK, c_orm_malloc(0u, &p));
  ASSERT_EQ(C_ORM_OK, c_orm_realloc(p, 0u, &p));
  ASSERT_EQ(C_ORM_OK, c_orm_realloc(p, 32u, &p));
  ASSERT_EQ(C_ORM_OK, c_orm_free(p));
  ASSERT_EQ(C_ORM_OK, c_orm_malloc(16u, &p));
  ASSERT_EQ(C_ORM_OK, c_orm_free(p));
  ASSERT_EQ(FORTRAN_SERDE_OK, fortran_serde_fault_inject_after(1));
  ASSERT_EQ(C_ORM_ERROR_MEMORY, c_orm_malloc(16u, &p));
  ASSERT_EQ(FORTRAN_SERDE_OK, fortran_serde_fault_inject_after(1));
  ASSERT_EQ(C_ORM_ERROR_MEMORY, c_orm_realloc(NULL, 16u, &p));
  ASSERT_EQ(FORTRAN_SERDE_OK, fortran_serde_fault_inject_after(0));
  ASSERT_EQ(FORTRAN_SERDE_OK, fortran_serde_alloc_init());

  /* Direct allocator edge cases + OOM */
  ASSERT_EQ(FORTRAN_SERDE_ERROR_NULL_POINTER, fortran_serde_malloc(8u, NULL));
  ASSERT_EQ(FORTRAN_SERDE_OK, fortran_serde_malloc(0u, &p));
  ASSERT_EQ(FORTRAN_SERDE_ERROR_NULL_POINTER,
            fortran_serde_realloc(p, 16u, NULL));
  ASSERT_EQ(FORTRAN_SERDE_OK, fortran_serde_realloc(p, 0u, &p));
  ASSERT_EQ(FORTRAN_SERDE_OK, fortran_serde_realloc(p, 64u, &p));
  ASSERT_EQ(FORTRAN_SERDE_OK, fortran_serde_fault_inject_after(1));
  ASSERT_EQ(FORTRAN_SERDE_ERROR_MEMORY,
            fortran_serde_realloc(p, 128u, &resolved));
  ASSERT_EQ(FORTRAN_SERDE_OK, fortran_serde_free(p));
  ASSERT_EQ(FORTRAN_SERDE_OK, fortran_serde_free(NULL));

  ASSERT_EQ(FORTRAN_SERDE_ERROR_NULL_POINTER,
            fortran_serde_calloc(1u, 1u, NULL));
  ASSERT_EQ(FORTRAN_SERDE_OK, fortran_serde_calloc(0u, 0u, &p));
  ASSERT_EQ(FORTRAN_SERDE_OK, fortran_serde_free(p));
  ASSERT_EQ(FORTRAN_SERDE_OK, fortran_serde_calloc(4u, 8u, &p));
  ASSERT_EQ(FORTRAN_SERDE_OK, fortran_serde_free(p));
  ASSERT_EQ(FORTRAN_SERDE_ERROR_OVERFLOW,
            fortran_serde_calloc((size_t)-1, 8u, &p));
  ASSERT_EQ(FORTRAN_SERDE_OK, fortran_serde_fault_inject_after(1));
  ASSERT_EQ(FORTRAN_SERDE_ERROR_MEMORY, fortran_serde_calloc(2u, 4u, &p));
  ASSERT_EQ(FORTRAN_SERDE_OK, fortran_serde_alloc_init());

  ASSERT_EQ(FORTRAN_SERDE_ERROR_NULL_POINTER, fortran_serde_strdup(NULL, &dup));
  ASSERT_EQ(FORTRAN_SERDE_ERROR_NULL_POINTER,
            fortran_serde_strdup("abc", NULL));
  ASSERT_EQ(FORTRAN_SERDE_OK, fortran_serde_strdup("abc", &dup));
  ASSERT_STR_EQ("abc", dup);
  ASSERT_EQ(FORTRAN_SERDE_OK, fortran_serde_free(dup));

  ASSERT_EQ(FORTRAN_SERDE_ERROR_NULL_POINTER,
            fortran_serde_strndup("abc", 3u, NULL));
  ASSERT_EQ(FORTRAN_SERDE_ERROR_NULL_POINTER,
            fortran_serde_strndup(NULL, 3u, &dup));
  ASSERT_EQ(FORTRAN_SERDE_OK, fortran_serde_strndup(NULL, 0u, &dup));
  ASSERT_STR_EQ("", dup);
  ASSERT_EQ(FORTRAN_SERDE_OK, fortran_serde_free(dup));
  ASSERT_EQ(FORTRAN_SERDE_ERROR_OVERFLOW,
            fortran_serde_strndup("abc", (size_t)-1, &dup));
  ASSERT_EQ(FORTRAN_SERDE_OK, fortran_serde_fault_inject_after(1));
  ASSERT_EQ(FORTRAN_SERDE_ERROR_MEMORY, fortran_serde_strndup("abc", 3u, &dup));
  ASSERT_EQ(FORTRAN_SERDE_OK, fortran_serde_alloc_init());
  ASSERT_EQ(FORTRAN_SERDE_OK, fortran_serde_strndup("abcdef", 3u, &dup));
  ASSERT_STR_EQ("abc", dup);
  ASSERT_EQ(FORTRAN_SERDE_OK, fortran_serde_free(dup));
  PASS();
}

TEST test_strings_hollerith_and_case_rules(void) {
  char *cstr = NULL;
  char fbuf[32];
  fortran_serde_i32_t a1[16];
  fortran_serde_i32_t a4[8];
  fortran_serde_u32_t olen = 0u;
  fortran_serde_case_rule_t rule = FORTRAN_SERDE_CASE_NONE;
  int r;
  int k;

  ASSERT_EQ(FORTRAN_SERDE_OK, fortran_serde_alloc_init());

  /* fstr_to_cstr & fstr_to_cstr_asis */
  ASSERT_EQ(FORTRAN_SERDE_ERROR_NULL_POINTER,
            fortran_serde_fstr_to_cstr("hi", 2u, NULL));
  ASSERT_EQ(FORTRAN_SERDE_ERROR_NULL_POINTER,
            fortran_serde_fstr_to_cstr(NULL, 2u, &cstr));
  ASSERT_EQ(FORTRAN_SERDE_OK, fortran_serde_fstr_to_cstr(NULL, 0u, &cstr));
  ASSERT_STR_EQ("", cstr);
  ASSERT_EQ(FORTRAN_SERDE_OK, fortran_serde_free(cstr));
  ASSERT_EQ(FORTRAN_SERDE_OK, fortran_serde_fstr_to_cstr("   ", 3u, &cstr));
  ASSERT_STR_EQ("", cstr);
  ASSERT_EQ(FORTRAN_SERDE_OK, fortran_serde_free(cstr));
  ASSERT_EQ(FORTRAN_SERDE_OK, fortran_serde_fstr_to_cstr("hi   ", 5u, &cstr));
  ASSERT_STR_EQ("hi", cstr);
  ASSERT_EQ(FORTRAN_SERDE_OK, fortran_serde_free(cstr));

  ASSERT_EQ(FORTRAN_SERDE_ERROR_NULL_POINTER,
            fortran_serde_fstr_to_cstr_asis("hi", 2u, NULL));
  ASSERT_EQ(FORTRAN_SERDE_ERROR_NULL_POINTER,
            fortran_serde_fstr_to_cstr_asis(NULL, 2u, &cstr));
  ASSERT_EQ(FORTRAN_SERDE_OK, fortran_serde_fstr_to_cstr_asis(NULL, 0u, &cstr));
  ASSERT_STR_EQ("", cstr);
  ASSERT_EQ(FORTRAN_SERDE_OK, fortran_serde_free(cstr));
  ASSERT_EQ(FORTRAN_SERDE_OK,
            fortran_serde_fstr_to_cstr_asis("hi  ", 4u, &cstr));
  ASSERT_STR_EQ("hi  ", cstr);
  ASSERT_EQ(FORTRAN_SERDE_OK, fortran_serde_free(cstr));

  /* bytes_to_fstr & cstr_to_fstr */
  ASSERT_EQ(FORTRAN_SERDE_ERROR_NULL_POINTER,
            fortran_serde_bytes_to_fstr(NULL, 2u, fbuf, 4u, NULL));
  ASSERT_EQ(FORTRAN_SERDE_ERROR_NULL_POINTER,
            fortran_serde_bytes_to_fstr("ab", 2u, NULL, 4u, NULL));
  ASSERT_EQ(FORTRAN_SERDE_OK,
            fortran_serde_bytes_to_fstr(NULL, 0u, NULL, 0u, NULL));
  ASSERT_EQ(FORTRAN_SERDE_OK,
            fortran_serde_bytes_to_fstr("", 0u, fbuf, 4u, NULL));
  ASSERT_EQ(FORTRAN_SERDE_OK,
            fortran_serde_bytes_to_fstr("abcd", 4u, fbuf, 4u, &olen));
  ASSERT_EQ(4u, (unsigned)olen);
  ASSERT_EQ(FORTRAN_SERDE_OK,
            fortran_serde_bytes_to_fstr("a\0b", 3u, fbuf, 6u, &olen));
  ASSERT_EQ(3u, (unsigned)olen);
  ASSERT_EQ(0, memcmp(fbuf, "a\0b   ", 6u));
  ASSERT_EQ(FORTRAN_SERDE_OK,
            fortran_serde_cstr_to_fstr(NULL, fbuf, 4u, &olen));
  ASSERT_EQ(0u, (unsigned)olen);
  ASSERT_EQ(FORTRAN_SERDE_ERROR_TRUNCATION,
            fortran_serde_cstr_to_fstr("abcdef", fbuf, 3u, &olen));

  /* Unpacked A1 roundtrip + out-of-range + OOM */
  ASSERT_EQ(FORTRAN_SERDE_ERROR_NULL_POINTER,
            fortran_serde_a1_to_cstr(a1, 1u, NULL));
  ASSERT_EQ(FORTRAN_SERDE_ERROR_NULL_POINTER,
            fortran_serde_a1_to_cstr(NULL, 2u, &cstr));
  ASSERT_EQ(FORTRAN_SERDE_OK, fortran_serde_a1_to_cstr(NULL, 0u, &cstr));
  ASSERT_STR_EQ("", cstr);
  ASSERT_EQ(FORTRAN_SERDE_OK, fortran_serde_free(cstr));

  a1[0] = 0;
  a1[1] = 32;
  ASSERT_EQ(FORTRAN_SERDE_OK, fortran_serde_a1_to_cstr(a1, 2u, &cstr));
  ASSERT_STR_EQ("", cstr);
  ASSERT_EQ(FORTRAN_SERDE_OK, fortran_serde_free(cstr));

  ASSERT_EQ(FORTRAN_SERDE_OK,
            fortran_serde_cstr_to_a1("IBM704", a1, 10u, &olen));
  ASSERT_EQ(6u, (unsigned)olen);
  ASSERT_EQ(FORTRAN_SERDE_OK, fortran_serde_fault_inject_after(1));
  ASSERT_EQ(FORTRAN_SERDE_ERROR_MEMORY,
            fortran_serde_a1_to_cstr(a1, 10u, &cstr));
  ASSERT_EQ(FORTRAN_SERDE_OK, fortran_serde_alloc_init());
  ASSERT_EQ(FORTRAN_SERDE_OK, fortran_serde_a1_to_cstr(a1, 10u, &cstr));
  ASSERT_STR_EQ("IBM704", cstr);
  ASSERT_EQ(FORTRAN_SERDE_OK, fortran_serde_free(cstr));

  a1[0] = -1;
  ASSERT_EQ(FORTRAN_SERDE_ERROR_HOLLERITH_DECODE,
            fortran_serde_a1_to_cstr(a1, 1u, &cstr));
  a1[0] = 300;
  ASSERT_EQ(FORTRAN_SERDE_ERROR_HOLLERITH_DECODE,
            fortran_serde_a1_to_cstr(a1, 1u, &cstr));

  ASSERT_EQ(FORTRAN_SERDE_ERROR_NULL_POINTER,
            fortran_serde_cstr_to_a1("A", NULL, 2u, NULL));
  ASSERT_EQ(FORTRAN_SERDE_OK, fortran_serde_cstr_to_a1(NULL, NULL, 0u, NULL));
  ASSERT_EQ(FORTRAN_SERDE_OK, fortran_serde_cstr_to_a1(NULL, a1, 4u, NULL));
  ASSERT_EQ(FORTRAN_SERDE_ERROR_TRUNCATION,
            fortran_serde_cstr_to_a1("TOOLONG", a1, 3u, &olen));

  /* Packed A4 Hollerith roundtrip */
  ASSERT_EQ(FORTRAN_SERDE_ERROR_NULL_POINTER,
            fortran_serde_a4_to_cstr(a4, 4u, NULL));
  ASSERT_EQ(FORTRAN_SERDE_ERROR_NULL_POINTER,
            fortran_serde_a4_to_cstr(NULL, 4u, &cstr));
  ASSERT_EQ(FORTRAN_SERDE_OK, fortran_serde_a4_to_cstr(NULL, 0u, &cstr));
  ASSERT_STR_EQ("", cstr);
  ASSERT_EQ(FORTRAN_SERDE_OK, fortran_serde_free(cstr));

  memset(a4, 0, sizeof(a4));
  ASSERT_EQ(FORTRAN_SERDE_OK, fortran_serde_a4_to_cstr(a4, 4u, &cstr));
  ASSERT_STR_EQ("", cstr);
  ASSERT_EQ(FORTRAN_SERDE_OK, fortran_serde_free(cstr));

  ASSERT_EQ(FORTRAN_SERDE_ERROR_NULL_POINTER,
            fortran_serde_cstr_to_a4("A", NULL, 4u, NULL));
  ASSERT_EQ(FORTRAN_SERDE_OK, fortran_serde_cstr_to_a4(NULL, NULL, 0u, NULL));
  ASSERT_EQ(FORTRAN_SERDE_OK, fortran_serde_cstr_to_a4(NULL, a4, 4u, NULL));
  ASSERT_EQ(FORTRAN_SERDE_OK,
            fortran_serde_cstr_to_a4("FORTRAN66", a4, 12u, &olen));
  ASSERT_EQ(9u, (unsigned)olen);
  ASSERT_EQ(FORTRAN_SERDE_OK, fortran_serde_a4_to_cstr(a4, 12u, &cstr));
  ASSERT_STR_EQ("FORTRAN66", cstr);
  ASSERT_EQ(FORTRAN_SERDE_OK, fortran_serde_free(cstr));
  ASSERT_EQ(FORTRAN_SERDE_ERROR_TRUNCATION,
            fortran_serde_cstr_to_a4("FORTRAN66", a4, 4u, &olen));

  /* All 10 CddSerdeCaseRule transformations + error & OOM paths */
  ASSERT_EQ(FORTRAN_SERDE_ERROR_NULL_POINTER,
            fortran_serde_parse_case_rule("none", 4u, NULL));
  ASSERT_EQ(FORTRAN_SERDE_ERROR_NULL_POINTER,
            fortran_serde_parse_case_rule(NULL, 4u, &rule));
  ASSERT_EQ(FORTRAN_SERDE_ERROR_INVALID_ARGUMENT,
            fortran_serde_parse_case_rule("not_a_case_rule", 15u, &rule));
  ASSERT_EQ(FORTRAN_SERDE_ERROR_INVALID_ARGUMENT,
            fortran_serde_case_rule_name((fortran_serde_case_rule_t)(-1), fbuf,
                                         sizeof(fbuf), &olen));
  ASSERT_EQ(FORTRAN_SERDE_ERROR_INVALID_ARGUMENT,
            fortran_serde_case_rule_name((fortran_serde_case_rule_t)99, fbuf,
                                         sizeof(fbuf), &olen));

  for (r = 0; r <= 9; r++) {
    ASSERT_EQ(FORTRAN_SERDE_OK,
              fortran_serde_case_rule_name((fortran_serde_case_rule_t)r, fbuf,
                                           sizeof(fbuf), &olen));
    ASSERT_EQ(FORTRAN_SERDE_OK,
              fortran_serde_parse_case_rule(fbuf, olen, &rule));
    ASSERT_EQ(r, (int)rule);
    ASSERT_EQ(FORTRAN_SERDE_OK,
              fortran_serde_transform_case("USER_ACCOUNT_ID", 15u, rule, fbuf,
                                           sizeof(fbuf), &olen));
    ASSERT(olen > 0u);
  }
  ASSERT_EQ(FORTRAN_SERDE_ERROR_INVALID_ARGUMENT,
            fortran_serde_transform_case("abc", 3u,
                                         (fortran_serde_case_rule_t)(-1), fbuf,
                                         sizeof(fbuf), &olen));
  ASSERT_EQ(FORTRAN_SERDE_ERROR_INVALID_ARGUMENT,
            fortran_serde_transform_case("abc", 3u,
                                         (fortran_serde_case_rule_t)99, fbuf,
                                         sizeof(fbuf), &olen));
  ASSERT_EQ(FORTRAN_SERDE_ERROR_NULL_POINTER,
            fortran_serde_transform_case(NULL, 3u, FORTRAN_SERDE_CASE_CAMELCASE,
                                         fbuf, sizeof(fbuf), &olen));
  for (k = 1; k <= 2; k++) {
    ASSERT_EQ(FORTRAN_SERDE_OK, fortran_serde_fault_inject_after(k));
    ASSERT_EQ(FORTRAN_SERDE_ERROR_MEMORY,
              fortran_serde_transform_case("user_account_id", 15u,
                                           FORTRAN_SERDE_CASE_CAMELCASE, fbuf,
                                           sizeof(fbuf), &olen));
  }
  ASSERT_EQ(FORTRAN_SERDE_OK, fortran_serde_alloc_init());
  ASSERT_EQ(FORTRAN_SERDE_OK,
            fortran_serde_transform_case("user_account_id", 15u,
                                         FORTRAN_SERDE_CASE_CAMELCASE, fbuf,
                                         sizeof(fbuf), &olen));
  ASSERT_EQ(13u, (unsigned)olen);
  ASSERT_EQ(0, memcmp(fbuf, "userAccountId", 13u));

  /* replace_str error & OOM sweep */
  ASSERT_EQ(FORTRAN_SERDE_ERROR_NULL_POINTER,
            fortran_serde_replace_str(NULL, 3u, "_", 1u, "-", 1u, fbuf,
                                      sizeof(fbuf), &olen));
  ASSERT_EQ(FORTRAN_SERDE_ERROR_NULL_POINTER,
            fortran_serde_replace_str("a_b", 3u, NULL, 1u, "-", 1u, fbuf,
                                      sizeof(fbuf), &olen));
  ASSERT_EQ(FORTRAN_SERDE_ERROR_NULL_POINTER,
            fortran_serde_replace_str("a_b", 3u, "_", 1u, NULL, 1u, fbuf,
                                      sizeof(fbuf), &olen));
  for (k = 1; k <= 4; k++) {
    ASSERT_EQ(FORTRAN_SERDE_OK, fortran_serde_fault_inject_after(k));
    ASSERT_EQ(FORTRAN_SERDE_ERROR_MEMORY,
              fortran_serde_replace_str("a_b_c", 5u, "_", 1u, "-", 1u, fbuf,
                                        sizeof(fbuf), &olen));
  }
  ASSERT_EQ(FORTRAN_SERDE_OK, fortran_serde_alloc_init());
  ASSERT_EQ(FORTRAN_SERDE_OK,
            fortran_serde_replace_str("a_b_c", 5u, "_", 1u, "-", 1u, fbuf,
                                      sizeof(fbuf), &olen));
  ASSERT_EQ(0, memcmp(fbuf, "a-b-c", 5u));
  PASS();
}

SUITE(abi_errors_handles_strings_suite) {
  RUN_TEST(test_abi_pod_and_cfi_layout);
  RUN_TEST(test_all_errors_and_version);
  RUN_TEST(test_handles_and_allocators);
  RUN_TEST(test_strings_hollerith_and_case_rules);
}

GREATEST_MAIN_DEFS();

int main(int argc, char **argv) {
  GREATEST_MAIN_BEGIN();
  RUN_SUITE(abi_errors_handles_strings_suite);
  GREATEST_MAIN_END();
}
