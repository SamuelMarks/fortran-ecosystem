/**
 * @file fortran_serde_cfi.c
 * @brief Tier 5 TS-29113 (`<ISO_Fortran_binding.h>`) C89 bridge for Fortran
 * 2018 & Fortran 2023: native `CHARACTER(LEN=*)`, assumed-rank `DIMENSION(..)`
 * strided slices, and direct `CFI_allocate` hydration of `ALLOCATABLE` scalar
 * and derived-type struct arrays from SQL and JSON.
 */

/* clang-format off */
#include "fortran_serde_sql_internal.h"
#include "fortran_serde_ffi.h"
#if defined(FORTRAN_SERDE_HAS_CFI_HEADER)
#include <ISO_Fortran_binding.h>
#endif
#include <string.h>
/* clang-format on */

/**
 * @brief Allocates (or re-allocates) a validated non-NULL rank-1 `ALLOCATABLE`
 * CFI descriptor (`elem_len > 0`) to `1..count` elements via TS 29113
 * `CFI_allocate` (or heap fallback when built without
 * `<ISO_Fortran_binding.h>`).
 *
 * @param[in,out] desc Validated rank-1 CFI descriptor (`elem_len > 0`).
 * @param[in] count Number of elements (`>= 0`).
 * @return `FORTRAN_SERDE_OK` or error code.
 */
static FORTRAN_SERDE_NO_DISCARD fortran_serde_error_t
fs_cfi_alloc_1d(fortran_serde_cfi_cdesc_t *desc, size_t count) {
  if (desc->attribute != FORTRAN_SERDE_CFI_ATTR_ALLOCATABLE) {
    return FORTRAN_SERDE_ERROR_DESCRIPTOR_TYPE;
  }
#if defined(FORTRAN_SERDE_HAS_CFI_HEADER)
  {
    void *oom_probe = NULL;
    fortran_serde_error_t rc = fortran_serde_malloc(1u, &oom_probe);
    CFI_cdesc_t *native = (CFI_cdesc_t *)(void *)desc;
    CFI_index_t lb[1];
    CFI_index_t ub[1];
    int cfi_rc;
    if (rc != FORTRAN_SERDE_OK) {
      return rc;
    }
    rc = fortran_serde_free(oom_probe);
    cfi_rc = native->base_addr ? CFI_deallocate(native) : CFI_SUCCESS;
    lb[0] = 1;
    ub[0] = (count == 0u) ? 0 : (CFI_index_t)count;
    cfi_rc |= CFI_allocate(native, lb, ub, native->elem_len);
    return fortran_serde_error_keep(
        rc, fortran_serde_error_from_cdd(
                (fortran_serde_i32_t)(cfi_rc != CFI_SUCCESS)));
  }
#else
  {
    void *p = NULL;
    fortran_serde_error_t rc;
    if (desc->base_addr) {
      rc = fortran_serde_free(desc->base_addr);
      desc->base_addr = NULL;
      if (rc != FORTRAN_SERDE_OK) {
        return rc;
      }
    }
    if (count > 0u) {
      rc = fortran_serde_calloc(count, desc->elem_len, &p);
      if (rc != FORTRAN_SERDE_OK) {
        return rc;
      }
    }
    desc->base_addr = p;
    desc->dim[0].lower_bound = 1;
    desc->dim[0].extent = (ptrdiff_t)count;
    desc->dim[0].sm = (ptrdiff_t)desc->elem_len;
    return FORTRAN_SERDE_OK;
  }
#endif
}

FORTRAN_SERDE_EXPORT FORTRAN_SERDE_NO_DISCARD fortran_serde_error_t
fortran_serde_cfi_json_parse(const fortran_serde_cfi_cdesc_t *json_desc,
                             fortran_serde_i32_t *out_hval) {
  fortran_serde_error_t rc = fortran_serde_cfi_validate_char0(json_desc);
  if (rc != FORTRAN_SERDE_OK) {
    return rc;
  }
  return fortran_serde_json_parse_str((const char *)json_desc->base_addr,
                                      (fortran_serde_u32_t)json_desc->elem_len,
                                      out_hval);
}

FORTRAN_SERDE_EXPORT FORTRAN_SERDE_NO_DISCARD fortran_serde_error_t
fortran_serde_cfi_json_serialize(fortran_serde_i32_t hval,
                                 fortran_serde_i32_t mode,
                                 fortran_serde_cfi_cdesc_t *out_desc,
                                 fortran_serde_u32_t *out_len) {
  fortran_serde_error_t rc = fortran_serde_cfi_validate_char0(out_desc);
  if (rc != FORTRAN_SERDE_OK) {
    return rc;
  }
  return fortran_serde_json_serialize(hval, mode, (char *)out_desc->base_addr,
                                      (fortran_serde_u32_t)out_desc->elem_len,
                                      out_len);
}

FORTRAN_SERDE_EXPORT FORTRAN_SERDE_NO_DISCARD fortran_serde_error_t
fortran_serde_cfi_array_to_json(const fortran_serde_cfi_cdesc_t *arr_desc,
                                fortran_serde_i32_t *out_hval) {
  size_t total = 0u;
  void *flat_raw = NULL;
  double *flat = NULL;
  size_t i;
  fortran_serde_error_t rc =
      fortran_serde_cfi_validate_array(arr_desc, 0, 0u, 1);
  fortran_serde_error_t f_rc;

  if (!out_hval) {
    return FORTRAN_SERDE_ERROR_NULL_POINTER;
  }
  if (rc == FORTRAN_SERDE_OK) {
    rc = fortran_serde_cfi_total_elems(arr_desc, &total, NULL);
  }
  if (rc != FORTRAN_SERDE_OK) {
    return rc;
  }
  if (arr_desc->elem_len != sizeof(double) &&
      arr_desc->elem_len != sizeof(fortran_serde_i32_t)) {
    return FORTRAN_SERDE_ERROR_DESCRIPTOR_TYPE;
  }
  rc = fortran_serde_calloc(total > 0u ? total : 1u, sizeof(double), &flat_raw);
  if (rc != FORTRAN_SERDE_OK) {
    return rc;
  }
  flat = (double *)flat_raw;
  for (i = 0u; i < total; i++) {
    void *ep = NULL;
    rc = fortran_serde_error_keep(rc,
                                  fortran_serde_cfi_elem_ptr(arr_desc, i, &ep));
    flat[i] = (arr_desc->elem_len == sizeof(double))
                  ? (*(const double *)ep)
                  : (double)(*(const fortran_serde_i32_t *)ep);
  }
  if (arr_desc->rank == 1) {
    rc = fortran_serde_error_keep(
        rc, fortran_serde_json_from_vec_f64(flat, (fortran_serde_i32_t)total,
                                            out_hval));
  } else if (arr_desc->rank == 2) {
    fortran_serde_i32_t nr = (fortran_serde_i32_t)arr_desc->dim[0].extent;
    fortran_serde_i32_t nc = (fortran_serde_i32_t)arr_desc->dim[1].extent;
    rc = fortran_serde_error_keep(
        rc, fortran_serde_json_from_matrix_f64(
                flat, nr, nr, nc, FORTRAN_SERDE_ORDER_COL_MAJOR, out_hval));
  } else {
    fortran_serde_i32_t shp[FORTRAN_SERDE_CFI_MAX_RANK];
    int d;
    memset(shp, 0, sizeof(shp));
    for (d = 0; d < (int)arr_desc->rank; d++) {
      shp[d] = (fortran_serde_i32_t)arr_desc->dim[d].extent;
    }
    rc = fortran_serde_error_keep(
        rc, fortran_serde_json_from_tensor_f64(
                flat, shp, (fortran_serde_i32_t)arr_desc->rank, out_hval));
  }
  f_rc = fortran_serde_free(flat);
  return fortran_serde_error_keep(rc, f_rc);
}

FORTRAN_SERDE_EXPORT FORTRAN_SERDE_NO_DISCARD fortran_serde_error_t
fortran_serde_cfi_array_from_json(fortran_serde_i32_t hval,
                                  fortran_serde_cfi_cdesc_t *io_arr_desc) {
  JSON_Value *jv = NULL;
  size_t total = 0u;
  void *flat_raw = NULL;
  double *flat = NULL;
  size_t i;
  fortran_serde_error_t rc;
  fortran_serde_error_t f_rc;

  if (!io_arr_desc) {
    return FORTRAN_SERDE_ERROR_NULL_POINTER;
  }
  if (io_arr_desc->rank != 1 && io_arr_desc->rank != 2) {
    return FORTRAN_SERDE_ERROR_DESCRIPTOR_RANK;
  }
  if (io_arr_desc->elem_len != sizeof(double) &&
      io_arr_desc->elem_len != sizeof(fortran_serde_i32_t)) {
    return FORTRAN_SERDE_ERROR_DESCRIPTOR_TYPE;
  }
  rc = fs_get_json_val(hval, &jv);
  if (rc != FORTRAN_SERDE_OK) {
    return rc;
  }
  if (io_arr_desc->rank == 1 &&
      io_arr_desc->attribute == FORTRAN_SERDE_CFI_ATTR_ALLOCATABLE &&
      !io_arr_desc->base_addr) {
    fortran_serde_i32_t jcnt = 0;
    rc = fortran_serde_json_arr_count(hval, &jcnt);
    if (rc != FORTRAN_SERDE_OK) {
      return rc;
    }
    rc = fs_cfi_alloc_1d(io_arr_desc, (size_t)jcnt);
    if (rc != FORTRAN_SERDE_OK) {
      return rc;
    }
  }
  rc = fortran_serde_cfi_validate_array(io_arr_desc, 0, 0u, 1);
  if (rc == FORTRAN_SERDE_OK) {
    rc = fortran_serde_cfi_total_elems(io_arr_desc, &total, NULL);
  }
  if (rc != FORTRAN_SERDE_OK) {
    return rc;
  }
  rc = fortran_serde_calloc(total > 0u ? total : 1u, sizeof(double), &flat_raw);
  if (rc != FORTRAN_SERDE_OK) {
    return rc;
  }
  flat = (double *)flat_raw;
  if (io_arr_desc->rank == 1) {
    fortran_serde_i32_t cnt = 0;
    rc = fortran_serde_json_to_vec_f64(hval, flat, (fortran_serde_i32_t)total,
                                       &cnt);
    if (rc == FORTRAN_SERDE_OK && (size_t)cnt != total) {
      rc = FORTRAN_SERDE_ERROR_COLUMN_MISMATCH;
    }
  } else {
    fortran_serde_i32_t nr = (fortran_serde_i32_t)io_arr_desc->dim[0].extent;
    fortran_serde_i32_t nc = (fortran_serde_i32_t)io_arr_desc->dim[1].extent;
    fortran_serde_i32_t orows = 0;
    fortran_serde_i32_t ocols = 0;
    rc = fortran_serde_json_to_matrix_f64(hval, FORTRAN_SERDE_ORDER_COL_MAJOR,
                                          flat, nr, nr, nc, &orows, &ocols);
    if (rc == FORTRAN_SERDE_OK && (orows != nr || ocols != nc)) {
      rc = FORTRAN_SERDE_ERROR_COLUMN_MISMATCH;
    }
  }
  if (rc == FORTRAN_SERDE_OK) {
    for (i = 0u; i < total; i++) {
      void *ep = NULL;
      rc = fortran_serde_error_keep(
          rc, fortran_serde_cfi_elem_ptr(io_arr_desc, i, &ep));
      if (io_arr_desc->elem_len == sizeof(double)) {
        *(double *)ep = flat[i];
      } else {
        *(fortran_serde_i32_t *)ep = (fortran_serde_i32_t)flat[i];
      }
    }
  }
  f_rc = fortran_serde_free(flat);
  return fortran_serde_error_keep(rc, f_rc);
}

FORTRAN_SERDE_EXPORT FORTRAN_SERDE_NO_DISCARD fortran_serde_error_t
fortran_serde_cfi_sql_insert_numeric(
    void *db_ptr, const fortran_serde_cfi_cdesc_t *sql_desc,
    const fortran_serde_cfi_cdesc_t *arr_desc) {
  size_t total = 0u;
  void *flat_raw = NULL;
  double *flat = NULL;
  size_t i;
  fortran_serde_i32_t nr;
  fortran_serde_i32_t nc;
  fortran_serde_error_t rc = fortran_serde_cfi_validate_char0(sql_desc);
  fortran_serde_error_t f_rc;

  if (rc == FORTRAN_SERDE_OK) {
    rc = fortran_serde_cfi_validate_array(arr_desc, 0, 0u, 1);
  }
  if (rc == FORTRAN_SERDE_OK) {
    rc = fortran_serde_cfi_total_elems(arr_desc, &total, NULL);
  }
  if (rc != FORTRAN_SERDE_OK) {
    return rc;
  }
  if (arr_desc->rank != 1 && arr_desc->rank != 2) {
    return FORTRAN_SERDE_ERROR_DESCRIPTOR_RANK;
  }
  if (arr_desc->elem_len != sizeof(double) &&
      arr_desc->elem_len != sizeof(fortran_serde_i32_t)) {
    return FORTRAN_SERDE_ERROR_DESCRIPTOR_TYPE;
  }
  rc = fortran_serde_calloc(total > 0u ? total : 1u, sizeof(double), &flat_raw);
  if (rc != FORTRAN_SERDE_OK) {
    return rc;
  }
  flat = (double *)flat_raw;
  for (i = 0u; i < total; i++) {
    void *ep = NULL;
    rc = fortran_serde_error_keep(rc,
                                  fortran_serde_cfi_elem_ptr(arr_desc, i, &ep));
    flat[i] = (arr_desc->elem_len == sizeof(double))
                  ? (*(const double *)ep)
                  : (double)(*(const fortran_serde_i32_t *)ep);
  }
  nr = (fortran_serde_i32_t)arr_desc->dim[0].extent;
  nc = (arr_desc->rank == 2) ? (fortran_serde_i32_t)arr_desc->dim[1].extent : 1;
  rc = fortran_serde_error_keep(
      rc, fortran_serde_sql_matrix_f64(
              db_ptr, 1, (const char *)sql_desc->base_addr,
              (fortran_serde_u32_t)sql_desc->elem_len, flat, nr, nr, nc, NULL));
  f_rc = fortran_serde_free(flat);
  return fortran_serde_error_keep(rc, f_rc);
}

FORTRAN_SERDE_EXPORT FORTRAN_SERDE_NO_DISCARD fortran_serde_error_t
fortran_serde_cfi_sql_query_vec_alloc(void *db_ptr,
                                      const fortran_serde_cfi_cdesc_t *sql_desc,
                                      fortran_serde_cfi_cdesc_t *out_alloc_desc,
                                      fortran_serde_i32_t *out_count) {
  size_t cap = 64u;
  void *buf_raw = NULL;
  fortran_serde_i32_t cnt = 0;
  fortran_serde_field_kind_t fk;
  fortran_serde_error_t rc = fortran_serde_cfi_validate_char0(sql_desc);
  fortran_serde_error_t f_rc;

  if (rc != FORTRAN_SERDE_OK) {
    return rc;
  }
  if (!out_alloc_desc) {
    return FORTRAN_SERDE_ERROR_NULL_POINTER;
  }
  if (out_alloc_desc->rank != 1) {
    return FORTRAN_SERDE_ERROR_DESCRIPTOR_RANK;
  }
  if (out_alloc_desc->elem_len == sizeof(double)) {
    fk = FORTRAN_SERDE_FKIND_F64;
  } else if (out_alloc_desc->elem_len == sizeof(fortran_serde_i32_t)) {
    fk = FORTRAN_SERDE_FKIND_I32;
  } else {
    return FORTRAN_SERDE_ERROR_DESCRIPTOR_TYPE;
  }
  for (;;) {
    rc = fortran_serde_realloc(buf_raw, cap * out_alloc_desc->elem_len,
                               &buf_raw);
    if (rc != FORTRAN_SERDE_OK) {
      break;
    }
    rc = fortran_serde_sql_query_vec(
        db_ptr, (const char *)sql_desc->base_addr,
        (fortran_serde_u32_t)sql_desc->elem_len, 0, fk, buf_raw,
        (fortran_serde_u32_t)out_alloc_desc->elem_len, (fortran_serde_i32_t)cap,
        0, NULL, &cnt);
    if (rc == FORTRAN_SERDE_ERROR_ROW_COUNT_EXCEEDED) {
      cap *= 2u;
      continue;
    }
    break;
  }
  if (rc == FORTRAN_SERDE_OK) {
    rc = fs_cfi_alloc_1d(out_alloc_desc, (size_t)cnt);
    if (rc == FORTRAN_SERDE_OK && cnt > 0) {
      memcpy(out_alloc_desc->base_addr, buf_raw,
             (size_t)cnt * out_alloc_desc->elem_len);
    }
    if (out_count) {
      *out_count = cnt;
    }
  }
  f_rc = fortran_serde_free(buf_raw);
  return fortran_serde_error_keep(rc, f_rc);
}

FORTRAN_SERDE_EXPORT FORTRAN_SERDE_NO_DISCARD fortran_serde_error_t
fortran_serde_cfi_sql_insert_structs(
    void *db_ptr, fortran_serde_sql_dialect_t dialect,
    fortran_serde_i32_t is_upsert, fortran_serde_i32_t hmeta,
    const fortran_serde_cfi_cdesc_t *arr_desc) {
  size_t total = 0u;
  int is_contig = 0;
  void *pack_raw = NULL;
  size_t i;
  fortran_serde_error_t rc =
      fortran_serde_cfi_validate_array(arr_desc, 1, 0u, 1);
  fortran_serde_error_t f_rc;

  if (rc != FORTRAN_SERDE_OK) {
    return rc;
  }
  rc = fortran_serde_cfi_total_elems(arr_desc, &total, &is_contig);
  if (is_contig) {
    return fortran_serde_error_keep(
        rc, fortran_serde_sql_struct_array_exec_bulk(
                db_ptr, dialect, is_upsert, 64, hmeta, arr_desc->base_addr,
                (fortran_serde_u32_t)arr_desc->elem_len, 0,
                (fortran_serde_i32_t)total));
  }
  rc = fortran_serde_malloc(total * arr_desc->elem_len, &pack_raw);
  if (rc != FORTRAN_SERDE_OK) {
    return rc;
  }
  for (i = 0u; i < total; i++) {
    void *ep = NULL;
    rc = fortran_serde_error_keep(rc,
                                  fortran_serde_cfi_elem_ptr(arr_desc, i, &ep));
    memcpy((char *)pack_raw + i * arr_desc->elem_len, ep, arr_desc->elem_len);
  }
  rc = fortran_serde_error_keep(rc, fortran_serde_sql_struct_array_exec_bulk(
                                        db_ptr, dialect, is_upsert, 64, hmeta,
                                        pack_raw,
                                        (fortran_serde_u32_t)arr_desc->elem_len,
                                        0, (fortran_serde_i32_t)total));
  f_rc = fortran_serde_free(pack_raw);
  return fortran_serde_error_keep(rc, f_rc);
}

FORTRAN_SERDE_EXPORT FORTRAN_SERDE_NO_DISCARD fortran_serde_error_t
fortran_serde_cfi_hydrate_structs_alloc(
    void *db_ptr, const fortran_serde_cfi_cdesc_t *sql_desc,
    fortran_serde_i32_t harr_if_json, fortran_serde_i32_t hmeta,
    fortran_serde_cfi_cdesc_t *out_alloc_desc, fortran_serde_i32_t *out_count) {
  struct fs_struct_meta *smeta = NULL;
  fortran_serde_error_t rc;

  if (!out_alloc_desc) {
    return FORTRAN_SERDE_ERROR_NULL_POINTER;
  }
  if (out_alloc_desc->rank != 1) {
    return FORTRAN_SERDE_ERROR_DESCRIPTOR_RANK;
  }
  rc = fs_get_struct_meta(hmeta, &smeta);
  if (rc != FORTRAN_SERDE_OK) {
    return rc;
  }
  if (out_alloc_desc->elem_len == 0u ||
      (smeta->byte_size > 0u && out_alloc_desc->elem_len < smeta->byte_size)) {
    return FORTRAN_SERDE_ERROR_DESCRIPTOR_TYPE;
  }
  if (!db_ptr) {
    fortran_serde_i32_t jcnt = 0;
    rc = fortran_serde_json_arr_count(harr_if_json, &jcnt);
    if (rc != FORTRAN_SERDE_OK) {
      return rc;
    }
    rc = fs_cfi_alloc_1d(out_alloc_desc, (size_t)jcnt);
    if (rc != FORTRAN_SERDE_OK) {
      return rc;
    }
    return fortran_serde_struct_array_from_json(
        hmeta, harr_if_json, out_alloc_desc->base_addr,
        (fortran_serde_u32_t)out_alloc_desc->elem_len, 0, jcnt,
        out_count ? out_count : &jcnt);
  }
  {
    size_t cap = 32u;
    void *buf_raw = NULL;
    fortran_serde_i32_t cnt = 0;
    fortran_serde_error_t f_rc;
    rc = fortran_serde_cfi_validate_char0(sql_desc);
    if (rc != FORTRAN_SERDE_OK) {
      return rc;
    }
    for (;;) {
      rc = fortran_serde_realloc(buf_raw, cap * out_alloc_desc->elem_len,
                                 &buf_raw);
      if (rc != FORTRAN_SERDE_OK) {
        break;
      }
      rc = fortran_serde_sql_query_struct_array(
          db_ptr, (const char *)sql_desc->base_addr,
          (fortran_serde_u32_t)sql_desc->elem_len, 0, hmeta, buf_raw,
          (fortran_serde_u32_t)out_alloc_desc->elem_len, 0,
          (fortran_serde_i32_t)cap, 1, &cnt);
      if (rc == FORTRAN_SERDE_ERROR_ROW_COUNT_EXCEEDED) {
        cap *= 2u;
        continue;
      }
      break;
    }
    if (rc == FORTRAN_SERDE_OK) {
      rc = fs_cfi_alloc_1d(out_alloc_desc, (size_t)cnt);
      if (rc == FORTRAN_SERDE_OK && cnt > 0) {
        memcpy(out_alloc_desc->base_addr, buf_raw,
               (size_t)cnt * out_alloc_desc->elem_len);
      }
      if (out_count) {
        *out_count = cnt;
      }
    }
    f_rc = fortran_serde_free(buf_raw);
    return fortran_serde_error_keep(rc, f_rc);
  }
}
