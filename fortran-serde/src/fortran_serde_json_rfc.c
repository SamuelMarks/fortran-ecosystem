/**
 * @file fortran_serde_json_rfc.c
 * @brief Pillar 1 — JSON serializers (compact, pretty, RFC 8785 JCS, file),
 * RFC 6901 Pointer, RFC 9535 JSONPath, RFC 7396 Merge Patch, RFC 6902 JSON
 * Patch & Diff, Draft 2020-12 Schema validation, and column-major 1D/2D/N-D
 * scientific array JSON codecs.
 */

/* clang-format off */
#include "fortran_serde_internal.h"
#include <stdio.h>
#include <string.h>
/* clang-format on */

/**
 * @brief Serializes a `JSON_Value *` into a heap string owned by `cdd_json`
 * according to `mode` (`0` compact, `1` pretty, `2` canonical JCS).
 *
 * @param[in] val Root `JSON_Value *`.
 * @param[in] mode Serialization mode (`0`, `1`, or `2`).
 * @param[out] out_ser Receives `cdd_json` serialized heap string.
 * @return `FORTRAN_SERDE_OK` or error code.
 */
static FORTRAN_SERDE_NO_DISCARD fortran_serde_error_t fs_serialize_mode(
    const JSON_Value *val, fortran_serde_i32_t mode, char **out_ser) {
  cdd_c_error_t cdd_rc;
  if (mode == 0) {
    cdd_rc = cdd_json_serialize_to_string(val, out_ser);
  } else if (mode == 1) {
    cdd_rc = cdd_json_serialize_to_string_pretty(val, out_ser);
  } else if (mode == 2) {
    cdd_rc = cdd_json_serialize_to_string_canonical(val, out_ser);
  } else {
    return FORTRAN_SERDE_ERROR_INVALID_ARGUMENT;
  }
  return fortran_serde_error_from_cdd((fortran_serde_i32_t)cdd_rc);
}

FORTRAN_SERDE_EXPORT FORTRAN_SERDE_NO_DISCARD fortran_serde_error_t
fortran_serde_json_serialized_len(fortran_serde_i32_t hval,
                                  fortran_serde_i32_t mode,
                                  fortran_serde_u32_t *out_len) {
  JSON_Value *val = NULL;
  char *ser = NULL;
  fortran_serde_error_t rc;
  cdd_c_error_t fc;
  if (!out_len) {
    return FORTRAN_SERDE_ERROR_NULL_POINTER;
  }
  rc = fs_get_json_val(hval, &val);
  if (rc != FORTRAN_SERDE_OK) {
    return rc;
  }
  rc = fs_serialize_mode(val, mode, &ser);
  if (rc != FORTRAN_SERDE_OK) {
    return rc;
  }
  *out_len = (fortran_serde_u32_t)strlen(ser);
  fc = cdd_json_free_serialized_string(ser);
  return fortran_serde_error_from_cdd((fortran_serde_i32_t)fc);
}

FORTRAN_SERDE_EXPORT FORTRAN_SERDE_NO_DISCARD fortran_serde_error_t
fortran_serde_json_serialize(fortran_serde_i32_t hval, fortran_serde_i32_t mode,
                             char *out_fstr, fortran_serde_u32_t fcap,
                             fortran_serde_u32_t *out_len) {
  JSON_Value *val = NULL;
  char *ser = NULL;
  fortran_serde_error_t rc = fs_get_json_val(hval, &val);
  cdd_c_error_t fc;
  if (rc != FORTRAN_SERDE_OK) {
    return rc;
  }
  rc = fs_serialize_mode(val, mode, &ser);
  if (rc != FORTRAN_SERDE_OK) {
    return rc;
  }
  rc = fortran_serde_cstr_to_fstr(ser, out_fstr, fcap, out_len);
  fc = cdd_json_free_serialized_string(ser);
  return fortran_serde_error_keep(
      rc, fortran_serde_error_from_cdd((fortran_serde_i32_t)fc));
}

FORTRAN_SERDE_EXPORT FORTRAN_SERDE_NO_DISCARD fortran_serde_error_t
fortran_serde_json_serialize_cstr(fortran_serde_i32_t hval,
                                  fortran_serde_i32_t mode, char **out_cstr,
                                  fortran_serde_u32_t *out_len) {
  JSON_Value *val = NULL;
  char *ser = NULL;
  fortran_serde_error_t rc;
  if (!out_cstr) {
    return FORTRAN_SERDE_ERROR_NULL_POINTER;
  }
  *out_cstr = NULL;
  rc = fs_get_json_val(hval, &val);
  if (rc != FORTRAN_SERDE_OK) {
    return rc;
  }
  rc = fs_serialize_mode(val, mode, &ser);
  if (rc != FORTRAN_SERDE_OK) {
    return rc;
  }
  if (out_len) {
    *out_len = (fortran_serde_u32_t)strlen(ser);
  }
  *out_cstr = ser;
  return FORTRAN_SERDE_OK;
}

FORTRAN_SERDE_EXPORT FORTRAN_SERDE_NO_DISCARD fortran_serde_error_t
fortran_serde_json_free_cstr(char *cstr) {
  cdd_c_error_t fc = cdd_json_free_serialized_string(cstr);
  return fortran_serde_error_from_cdd((fortran_serde_i32_t)fc);
}

FORTRAN_SERDE_EXPORT FORTRAN_SERDE_NO_DISCARD fortran_serde_error_t
fortran_serde_json_serialize_file(fortran_serde_i32_t hval,
                                  const char *path_str,
                                  fortran_serde_u32_t path_len,
                                  fortran_serde_i32_t pretty) {
  JSON_Value *val = NULL;
  char *cpath = NULL;
  FILE *fp = NULL;
  fortran_serde_error_t rc = fs_get_json_val(hval, &val);
  fortran_serde_error_t f_rc;
  cdd_c_error_t cdd_rc;
  if (rc != FORTRAN_SERDE_OK) {
    return rc;
  }
  rc = fortran_serde_fstr_to_cstr(path_str, path_len, &cpath);
  if (rc != FORTRAN_SERDE_OK) {
    return rc;
  }
  fp = fopen(cpath, "wb");
  f_rc = fortran_serde_free(cpath);
  if (!fp) {
    return fortran_serde_error_keep(FORTRAN_SERDE_ERROR_IO, f_rc);
  }
  cdd_rc = cdd_json_serialize_to_fp(val, fp, pretty != 0 ? 1 : 0);
  fclose(fp);
  return fortran_serde_error_keep(
      fortran_serde_error_from_cdd((fortran_serde_i32_t)cdd_rc), f_rc);
}

/* --- RFC 6901 JSON Pointer & RFC 9535 JSONPath --- */

FORTRAN_SERDE_EXPORT FORTRAN_SERDE_NO_DISCARD fortran_serde_error_t
fortran_serde_json_pointer_codec(const char *token_str,
                                 fortran_serde_u32_t token_len,
                                 fortran_serde_i32_t unescape, char *out_fstr,
                                 fortran_serde_u32_t fcap,
                                 fortran_serde_u32_t *out_len) {
  char *ctok = NULL;
  fortran_serde_error_t rc =
      fortran_serde_fstr_to_cstr(token_str, token_len, &ctok);
  fortran_serde_error_t f_rc;
  if (rc != FORTRAN_SERDE_OK) {
    return rc;
  }
  if (unescape != 0) {
    char *unesc = NULL;
    cdd_c_error_t cdd_rc =
        cdd_json_pointer_unescape(ctok, strlen(ctok), &unesc);
    if (cdd_rc != CDD_C_SUCCESS) {
      rc = fortran_serde_error_from_cdd((fortran_serde_i32_t)cdd_rc);
    } else {
      rc = fortran_serde_cstr_to_fstr(unesc, out_fstr, fcap, out_len);
      cdd_rc = cdd_json_free_serialized_string(unesc);
      rc = fortran_serde_error_keep(
          rc, fortran_serde_error_from_cdd((fortran_serde_i32_t)cdd_rc));
    }
  } else {
    void *tmp = NULL;
    size_t cap = strlen(ctok) * 2u + 8u;
    rc = fortran_serde_malloc(cap, &tmp);
    if (rc == FORTRAN_SERDE_OK) {
      cdd_c_error_t cdd_rc = cdd_json_pointer_escape(ctok, (char *)tmp, cap);
      rc = fortran_serde_error_keep(
          fortran_serde_error_from_cdd((fortran_serde_i32_t)cdd_rc),
          fortran_serde_cstr_to_fstr((char *)tmp, out_fstr, fcap, out_len));
      rc = fortran_serde_error_keep(rc, fortran_serde_free(tmp));
    }
  }
  f_rc = fortran_serde_free(ctok);
  return fortran_serde_error_keep(rc, f_rc);
}

FORTRAN_SERDE_EXPORT FORTRAN_SERDE_NO_DISCARD fortran_serde_error_t
fortran_serde_json_pointer_get(fortran_serde_i32_t hroot, const char *ptr_str,
                               fortran_serde_u32_t ptr_len,
                               fortran_serde_i32_t *out_hval) {
  JSON_Value *root = NULL;
  const JSON_Value *found = NULL;
  char *cptr = NULL;
  fortran_serde_error_t rc;
  fortran_serde_error_t f_rc;
  cdd_c_error_t cdd_rc;
  if (!out_hval) {
    return FORTRAN_SERDE_ERROR_NULL_POINTER;
  }
  rc = fs_get_json_val(hroot, &root);
  if (rc != FORTRAN_SERDE_OK) {
    return rc;
  }
  rc = fortran_serde_fstr_to_cstr(ptr_str, ptr_len, &cptr);
  if (rc != FORTRAN_SERDE_OK) {
    return rc;
  }
  cdd_rc = cdd_json_pointer_get(root, cptr, &found);
  f_rc = fortran_serde_free(cptr);
  if (cdd_rc != CDD_C_SUCCESS) {
    return fortran_serde_error_keep(
        fortran_serde_error_from_cdd((fortran_serde_i32_t)cdd_rc), f_rc);
  }
  return fortran_serde_error_keep(fs_wrap_borrowed_json(found, out_hval), f_rc);
}

FORTRAN_SERDE_EXPORT FORTRAN_SERDE_NO_DISCARD fortran_serde_error_t
fortran_serde_json_pointer_mutate(fortran_serde_i32_t hroot,
                                  const char *ptr_str,
                                  fortran_serde_u32_t ptr_len,
                                  fortran_serde_i32_t remove_mode,
                                  fortran_serde_i32_t hval) {
  JSON_Value *root = NULL;
  char *cptr = NULL;
  fortran_serde_error_t rc = fs_get_json_val(hroot, &root);
  fortran_serde_error_t f_rc;
  cdd_c_error_t cdd_rc;
  if (rc != FORTRAN_SERDE_OK) {
    return rc;
  }
  if (remove_mode != 0) {
    rc = fortran_serde_fstr_to_cstr(ptr_str, ptr_len, &cptr);
    if (rc != FORTRAN_SERDE_OK) {
      return rc;
    }
    cdd_rc = cdd_json_pointer_remove(root, cptr);
    f_rc = fortran_serde_free(cptr);
    return fortran_serde_error_keep(
        fortran_serde_error_from_cdd((fortran_serde_i32_t)cdd_rc), f_rc);
  } else {
    JSON_Value *src = NULL;
    JSON_Value *cp = NULL;
    rc = fs_get_json_val(hval, &src);
    if (rc != FORTRAN_SERDE_OK) {
      return rc;
    }
    rc = fortran_serde_fstr_to_cstr(ptr_str, ptr_len, &cptr);
    if (rc != FORTRAN_SERDE_OK) {
      return rc;
    }
    cdd_rc = cdd_json_value_deep_copy(src, &cp);
    if (cdd_rc == CDD_C_SUCCESS) {
      cdd_rc = cdd_json_pointer_set(root, cptr, cp);
      if (cdd_rc != CDD_C_SUCCESS) {
        cdd_c_error_t fc = cdd_json_value_free(cp);
        f_rc = fortran_serde_free(cptr);
        return fortran_serde_error_keep(
            fortran_serde_error_from_cdd((fortran_serde_i32_t)cdd_rc),
            fortran_serde_error_keep(
                f_rc, fortran_serde_error_from_cdd((fortran_serde_i32_t)fc)));
      }
    }
    f_rc = fortran_serde_free(cptr);
    return fortran_serde_error_keep(
        fortran_serde_error_from_cdd((fortran_serde_i32_t)cdd_rc), f_rc);
  }
}

FORTRAN_SERDE_EXPORT FORTRAN_SERDE_NO_DISCARD fortran_serde_error_t
fortran_serde_jsonpath_eval(fortran_serde_i32_t hroot, const char *path_str,
                            fortran_serde_u32_t path_len,
                            fortran_serde_i32_t query_all,
                            fortran_serde_i32_t *out_hval) {
  JSON_Value *root = NULL;
  char *cpath = NULL;
  fortran_serde_error_t rc;
  fortran_serde_error_t f_rc;
  if (!out_hval) {
    return FORTRAN_SERDE_ERROR_NULL_POINTER;
  }
  rc = fs_get_json_val(hroot, &root);
  if (rc != FORTRAN_SERDE_OK) {
    return rc;
  }
  rc = fortran_serde_fstr_to_cstr(path_str, path_len, &cpath);
  if (rc != FORTRAN_SERDE_OK) {
    return rc;
  }
  if (query_all != 0) {
    JSON_Value *arr_v = NULL;
    cdd_c_error_t cdd_rc = cdd_json_jsonpath_query(root, cpath, &arr_v);
    f_rc = fortran_serde_free(cpath);
    if (cdd_rc != CDD_C_SUCCESS) {
      return fortran_serde_error_keep(
          fortran_serde_error_from_cdd((fortran_serde_i32_t)cdd_rc), f_rc);
    }
    return fortran_serde_error_keep(fs_wrap_owned_json(arr_v, out_hval), f_rc);
  } else {
    const JSON_Value *found = NULL;
    cdd_c_error_t cdd_rc = cdd_json_jsonpath_get(root, cpath, &found);
    f_rc = fortran_serde_free(cpath);
    if (cdd_rc != CDD_C_SUCCESS) {
      return fortran_serde_error_keep(
          fortran_serde_error_from_cdd((fortran_serde_i32_t)cdd_rc), f_rc);
    }
    return fortran_serde_error_keep(fs_wrap_borrowed_json(found, out_hval),
                                    f_rc);
  }
}

/* --- Merge Patch, JSON Patch & Diff, Draft 2020-12 Schema Validation --- */

FORTRAN_SERDE_EXPORT FORTRAN_SERDE_NO_DISCARD fortran_serde_error_t
fortran_serde_json_merge_patch(fortran_serde_i32_t htarget,
                               fortran_serde_i32_t hpatch,
                               fortran_serde_i32_t *out_hpatched) {
  JSON_Value *tgt = NULL;
  JSON_Value *pat = NULL;
  JSON_Value *res = NULL;
  fortran_serde_error_t rc;
  cdd_c_error_t cdd_rc;
  if (!out_hpatched) {
    return FORTRAN_SERDE_ERROR_NULL_POINTER;
  }
  rc = fs_get_json_val(htarget, &tgt);
  if (rc != FORTRAN_SERDE_OK) {
    return rc;
  }
  rc = fs_get_json_val(hpatch, &pat);
  if (rc != FORTRAN_SERDE_OK) {
    return rc;
  }
  cdd_rc = cdd_json_merge_patch(tgt, pat, &res);
  if (cdd_rc != CDD_C_SUCCESS) {
    return fortran_serde_error_from_cdd((fortran_serde_i32_t)cdd_rc);
  }
  return fs_wrap_owned_json(res, out_hpatched);
}

/**
 * @brief Checks if `patch_arr` contains an RFC 6902 `"op":"test"` instruction.
 *
 * @param[in] patch_arr Patch array value.
 * @param[out] out_has_test Receives `1` if a `"test"` op exists, `0` otherwise.
 * @return `FORTRAN_SERDE_OK`.
 */
static FORTRAN_SERDE_NO_DISCARD fortran_serde_error_t
fs_patch_has_test_op(const JSON_Value *patch_arr, int *out_has_test) {
  size_t i;
  *out_has_test = 0;
  if (patch_arr->type == JSONArray) {
    for (i = 0u; i < patch_arr->array_val->count; i++) {
      const JSON_Value *item = patch_arr->array_val->items[i];
      const char *op = NULL;
      if (item->type == JSONObject &&
          cdd_json_object_get_string(item->object_val, "op", &op) ==
              CDD_C_SUCCESS &&
          strcmp(op, "test") == 0) {
        *out_has_test = 1;
        return FORTRAN_SERDE_OK;
      }
    }
  }
  return FORTRAN_SERDE_OK;
}

FORTRAN_SERDE_EXPORT FORTRAN_SERDE_NO_DISCARD fortran_serde_error_t
fortran_serde_json_patch_apply(fortran_serde_i32_t hdoc,
                               fortran_serde_i32_t hpatch_arr,
                               fortran_serde_i32_t *out_hpatched) {
  JSON_Value *doc = NULL;
  JSON_Value *pat = NULL;
  JSON_Value *res = NULL;
  fortran_serde_error_t rc;
  cdd_c_error_t cdd_rc;
  if (!out_hpatched) {
    return FORTRAN_SERDE_ERROR_NULL_POINTER;
  }
  rc = fs_get_json_val(hdoc, &doc);
  if (rc != FORTRAN_SERDE_OK) {
    return rc;
  }
  rc = fs_get_json_val(hpatch_arr, &pat);
  if (rc != FORTRAN_SERDE_OK) {
    return rc;
  }
  cdd_rc = cdd_json_apply_patch(doc, pat, &res);
  if (cdd_rc != CDD_C_SUCCESS) {
    int has_test = 0;
    fortran_serde_error_t t_rc = fs_patch_has_test_op(pat, &has_test);
    if (cdd_rc == CDD_C_ERROR_INVALID_ARGUMENT && has_test) {
      return fortran_serde_error_keep(FORTRAN_SERDE_ERROR_PATCH_TEST_FAILED,
                                      t_rc);
    }
    return fortran_serde_error_keep(
        fortran_serde_error_from_cdd((fortran_serde_i32_t)cdd_rc), t_rc);
  }
  return fs_wrap_owned_json(res, out_hpatched);
}

FORTRAN_SERDE_EXPORT FORTRAN_SERDE_NO_DISCARD fortran_serde_error_t
fortran_serde_json_patch_diff(fortran_serde_i32_t hsrc,
                              fortran_serde_i32_t hdst,
                              fortran_serde_i32_t *out_hpatch_arr) {
  JSON_Value *src = NULL;
  JSON_Value *dst = NULL;
  JSON_Value *pat = NULL;
  fortran_serde_error_t rc;
  cdd_c_error_t cdd_rc;
  if (!out_hpatch_arr) {
    return FORTRAN_SERDE_ERROR_NULL_POINTER;
  }
  rc = fs_get_json_val(hsrc, &src);
  if (rc != FORTRAN_SERDE_OK) {
    return rc;
  }
  rc = fs_get_json_val(hdst, &dst);
  if (rc != FORTRAN_SERDE_OK) {
    return rc;
  }
  cdd_rc = cdd_json_diff_patch(src, dst, &pat);
  if (cdd_rc != CDD_C_SUCCESS) {
    return fortran_serde_error_from_cdd((fortran_serde_i32_t)cdd_rc);
  }
  return fs_wrap_owned_json(pat, out_hpatch_arr);
}

FORTRAN_SERDE_EXPORT FORTRAN_SERDE_NO_DISCARD fortran_serde_error_t
fortran_serde_json_schema_validate(fortran_serde_i32_t hschema,
                                   fortran_serde_i32_t hinstance) {
  JSON_Value *sch = NULL;
  JSON_Value *inst = NULL;
  fortran_serde_error_t rc = fs_get_json_val(hschema, &sch);
  if (rc != FORTRAN_SERDE_OK) {
    return rc;
  }
  rc = fs_get_json_val(hinstance, &inst);
  if (rc != FORTRAN_SERDE_OK) {
    return rc;
  }
  return (cdd_json_schema_validate(sch, inst) == CDD_C_SUCCESS)
             ? FORTRAN_SERDE_OK
             : FORTRAN_SERDE_ERROR_SCHEMA_INVALID;
}

/* --- Scientific 1D Vector, 2D Column-Major Matrix & N-D Tensor Codecs --- */

FORTRAN_SERDE_EXPORT FORTRAN_SERDE_NO_DISCARD fortran_serde_error_t
fortran_serde_json_from_vec_f64(const double *vec, fortran_serde_i32_t count,
                                fortran_serde_i32_t *out_harr) {
  JSON_Value *v = NULL;
  fortran_serde_i32_t i;
  cdd_c_error_t cdd_rc;
  if (!out_harr || (count > 0 && !vec)) {
    return FORTRAN_SERDE_ERROR_NULL_POINTER;
  }
  if (count < 0) {
    return FORTRAN_SERDE_ERROR_INVALID_ARGUMENT;
  }
  cdd_rc = cdd_json_value_init_array(&v);
  for (i = 0; i < count && cdd_rc == CDD_C_SUCCESS; i++) {
    cdd_rc = cdd_json_array_append_number(v->array_val, vec[i]);
  }
  if (cdd_rc != CDD_C_SUCCESS) {
    cdd_c_error_t fc = cdd_json_value_free(v);
    return fortran_serde_error_keep(
        fortran_serde_error_from_cdd((fortran_serde_i32_t)cdd_rc),
        fortran_serde_error_from_cdd((fortran_serde_i32_t)fc));
  }
  return fs_wrap_owned_json(v, out_harr);
}

FORTRAN_SERDE_EXPORT FORTRAN_SERDE_NO_DISCARD fortran_serde_error_t
fortran_serde_json_to_vec_f64(fortran_serde_i32_t harr, double *out_vec,
                              fortran_serde_i32_t cap,
                              fortran_serde_i32_t *out_count) {
  JSON_Value *v = NULL;
  size_t i;
  size_t cnt;
  fortran_serde_error_t rc;
  if (!out_count || (cap > 0 && !out_vec)) {
    return FORTRAN_SERDE_ERROR_NULL_POINTER;
  }
  if (cap < 0) {
    return FORTRAN_SERDE_ERROR_INVALID_ARGUMENT;
  }
  rc = fs_get_json_val(harr, &v);
  if (rc != FORTRAN_SERDE_OK) {
    return rc;
  }
  if (v->type != JSONArray) {
    return FORTRAN_SERDE_ERROR_TYPE_MISMATCH;
  }
  cnt = v->array_val->count;
  *out_count = (fortran_serde_i32_t)cnt;
  if (cnt > (size_t)cap) {
    return FORTRAN_SERDE_ERROR_BUFFER_TOO_SMALL;
  }
  for (i = 0u; i < cnt; i++) {
    if (cdd_json_array_get_number(v->array_val, i, &out_vec[i]) !=
        CDD_C_SUCCESS) {
      return FORTRAN_SERDE_ERROR_TYPE_MISMATCH;
    }
  }
  return FORTRAN_SERDE_OK;
}

FORTRAN_SERDE_EXPORT FORTRAN_SERDE_NO_DISCARD fortran_serde_error_t
fortran_serde_json_from_matrix_f64(const double *mat,
                                   fortran_serde_i32_t ld_rows,
                                   fortran_serde_i32_t n_rows,
                                   fortran_serde_i32_t n_cols,
                                   fortran_serde_array_order_t order,
                                   fortran_serde_i32_t *out_hmat) {
  JSON_Value *outer_v = NULL;
  fortran_serde_i32_t n_outer;
  fortran_serde_i32_t n_inner;
  fortran_serde_i32_t o;
  cdd_c_error_t cdd_rc;
  if (!out_hmat || (n_rows > 0 && n_cols > 0 && !mat)) {
    return FORTRAN_SERDE_ERROR_NULL_POINTER;
  }
  if (n_rows < 0 || n_cols < 0 || ld_rows < n_rows ||
      (order != FORTRAN_SERDE_ORDER_COL_MAJOR &&
       order != FORTRAN_SERDE_ORDER_ROW_MAJOR)) {
    return FORTRAN_SERDE_ERROR_INVALID_ARGUMENT;
  }
  n_outer = (order == FORTRAN_SERDE_ORDER_COL_MAJOR) ? n_cols : n_rows;
  n_inner = (order == FORTRAN_SERDE_ORDER_COL_MAJOR) ? n_rows : n_cols;
  cdd_rc = cdd_json_value_init_array(&outer_v);
  for (o = 0; o < n_outer && cdd_rc == CDD_C_SUCCESS; o++) {
    JSON_Value *inner_v = NULL;
    fortran_serde_i32_t k;
    cdd_rc = cdd_json_value_init_array(&inner_v);
    for (k = 0; k < n_inner && cdd_rc == CDD_C_SUCCESS; k++) {
      fortran_serde_i32_t r = (order == FORTRAN_SERDE_ORDER_COL_MAJOR) ? k : o;
      fortran_serde_i32_t c = (order == FORTRAN_SERDE_ORDER_COL_MAJOR) ? o : k;
      double elem = mat[(size_t)c * (size_t)ld_rows + (size_t)r];
      cdd_rc = cdd_json_array_append_number(inner_v->array_val, elem);
    }
    if (cdd_rc == CDD_C_SUCCESS) {
      cdd_rc = cdd_json_array_append_value(outer_v->array_val, inner_v);
    }
    if (cdd_rc != CDD_C_SUCCESS) {
      cdd_rc = cdd_c_keep_err(cdd_rc, cdd_json_value_free(inner_v));
    }
  }
  if (cdd_rc != CDD_C_SUCCESS) {
    cdd_c_error_t fc = cdd_json_value_free(outer_v);
    return fortran_serde_error_keep(
        fortran_serde_error_from_cdd((fortran_serde_i32_t)cdd_rc),
        fortran_serde_error_from_cdd((fortran_serde_i32_t)fc));
  }
  return fs_wrap_owned_json(outer_v, out_hmat);
}

FORTRAN_SERDE_EXPORT FORTRAN_SERDE_NO_DISCARD fortran_serde_error_t
fortran_serde_json_to_matrix_f64(fortran_serde_i32_t hmat,
                                 fortran_serde_array_order_t order,
                                 double *out_mat, fortran_serde_i32_t ld_rows,
                                 fortran_serde_i32_t max_rows,
                                 fortran_serde_i32_t max_cols,
                                 fortran_serde_i32_t *out_rows,
                                 fortran_serde_i32_t *out_cols) {
  JSON_Value *outer_v = NULL;
  size_t n_outer;
  size_t n_inner = 0u;
  size_t rows;
  size_t cols;
  size_t o;
  fortran_serde_error_t rc;
  if (!out_rows || !out_cols || !out_mat) {
    return FORTRAN_SERDE_ERROR_NULL_POINTER;
  }
  if (max_rows < 0 || max_cols < 0 || ld_rows < max_rows ||
      (order != FORTRAN_SERDE_ORDER_COL_MAJOR &&
       order != FORTRAN_SERDE_ORDER_ROW_MAJOR)) {
    return FORTRAN_SERDE_ERROR_INVALID_ARGUMENT;
  }
  rc = fs_get_json_val(hmat, &outer_v);
  if (rc != FORTRAN_SERDE_OK) {
    return rc;
  }
  if (outer_v->type != JSONArray) {
    return FORTRAN_SERDE_ERROR_TYPE_MISMATCH;
  }
  n_outer = outer_v->array_val->count;
  if (n_outer > 0u) {
    const JSON_Value *first = outer_v->array_val->items[0];
    if (first->type != JSONArray) {
      return FORTRAN_SERDE_ERROR_TYPE_MISMATCH;
    }
    n_inner = first->array_val->count;
  }
  rows = (order == FORTRAN_SERDE_ORDER_COL_MAJOR) ? n_inner : n_outer;
  cols = (order == FORTRAN_SERDE_ORDER_COL_MAJOR) ? n_outer : n_inner;
  *out_rows = (fortran_serde_i32_t)rows;
  *out_cols = (fortran_serde_i32_t)cols;
  if (rows > (size_t)max_rows || cols > (size_t)max_cols) {
    return FORTRAN_SERDE_ERROR_BUFFER_TOO_SMALL;
  }
  for (o = 0u; o < n_outer; o++) {
    const JSON_Value *sub = outer_v->array_val->items[o];
    size_t k;
    if (sub->type != JSONArray || sub->array_val->count != n_inner) {
      return FORTRAN_SERDE_ERROR_COLUMN_MISMATCH;
    }
    for (k = 0u; k < n_inner; k++) {
      double dv = 0.0;
      size_t r = (order == FORTRAN_SERDE_ORDER_COL_MAJOR) ? k : o;
      size_t c = (order == FORTRAN_SERDE_ORDER_COL_MAJOR) ? o : k;
      if (cdd_json_array_get_number(sub->array_val, k, &dv) != CDD_C_SUCCESS) {
        return FORTRAN_SERDE_ERROR_TYPE_MISMATCH;
      }
      out_mat[c * (size_t)ld_rows + r] = dv;
    }
  }
  return FORTRAN_SERDE_OK;
}

FORTRAN_SERDE_EXPORT FORTRAN_SERDE_NO_DISCARD fortran_serde_error_t
fortran_serde_json_from_tensor_f64(const double *data,
                                   const fortran_serde_i32_t *shape,
                                   fortran_serde_i32_t rank,
                                   fortran_serde_i32_t *out_htensor) {
  JSON_Value *obj_v = NULL;
  JSON_Value *sh_v = NULL;
  JSON_Value *dt_v = NULL;
  size_t total = 1u;
  fortran_serde_i32_t d;
  size_t i;
  cdd_c_error_t cdd_rc;
  if (!shape || !out_htensor) {
    return FORTRAN_SERDE_ERROR_NULL_POINTER;
  }
  if (rank < 1 || rank > FORTRAN_SERDE_CFI_MAX_RANK) {
    return FORTRAN_SERDE_ERROR_DESCRIPTOR_RANK;
  }
  for (d = 0; d < rank; d++) {
    if (shape[d] < 0) {
      return FORTRAN_SERDE_ERROR_INVALID_ARGUMENT;
    }
    total *= (size_t)shape[d];
  }
  if (total > 0u && !data) {
    return FORTRAN_SERDE_ERROR_NULL_POINTER;
  }
  cdd_rc = cdd_json_value_init_object(&obj_v);
  if (cdd_rc == CDD_C_SUCCESS) {
    cdd_rc = cdd_json_value_init_array(&sh_v);
  }
  for (d = 0; d < rank && cdd_rc == CDD_C_SUCCESS; d++) {
    cdd_rc = cdd_json_array_append_int64(sh_v->array_val, (int64_t)shape[d]);
  }
  if (cdd_rc == CDD_C_SUCCESS) {
    cdd_rc = cdd_json_object_set_value(obj_v->object_val, "shape", sh_v);
    if (cdd_rc == CDD_C_SUCCESS) {
      sh_v = NULL;
    }
  }
  if (cdd_rc == CDD_C_SUCCESS) {
    cdd_rc = cdd_json_object_set_string(obj_v->object_val, "order", "F");
  }
  if (cdd_rc == CDD_C_SUCCESS) {
    cdd_rc = cdd_json_value_init_array(&dt_v);
  }
  for (i = 0u; i < total && cdd_rc == CDD_C_SUCCESS; i++) {
    cdd_rc = cdd_json_array_append_number(dt_v->array_val, data[i]);
  }
  if (cdd_rc == CDD_C_SUCCESS) {
    cdd_rc = cdd_json_object_set_value(obj_v->object_val, "data", dt_v);
    if (cdd_rc == CDD_C_SUCCESS) {
      dt_v = NULL;
    }
  }
  if (cdd_rc != CDD_C_SUCCESS) {
    cdd_c_error_t f1 = cdd_json_value_free(sh_v);
    cdd_c_error_t f2 = cdd_json_value_free(dt_v);
    cdd_c_error_t f3 = cdd_json_value_free(obj_v);
    return fortran_serde_error_keep(
        fortran_serde_error_from_cdd((fortran_serde_i32_t)cdd_rc),
        fortran_serde_error_from_cdd(
            (fortran_serde_i32_t)cdd_c_keep_err(f1, cdd_c_keep_err(f2, f3))));
  }
  return fs_wrap_owned_json(obj_v, out_htensor);
}

FORTRAN_SERDE_EXPORT FORTRAN_SERDE_NO_DISCARD fortran_serde_error_t
fortran_serde_json_to_tensor_f64(fortran_serde_i32_t htensor, double *out_data,
                                 fortran_serde_i32_t data_cap,
                                 fortran_serde_i32_t *out_shape,
                                 fortran_serde_i32_t max_rank,
                                 fortran_serde_i32_t *out_rank,
                                 fortran_serde_i32_t *out_total) {
  JSON_Value *obj_v = NULL;
  JSON_Array *sh_arr = NULL;
  JSON_Array *dt_arr = NULL;
  size_t r;
  size_t total = 1u;
  size_t i;
  fortran_serde_error_t rc;
  if (!out_data || !out_shape || !out_rank || !out_total) {
    return FORTRAN_SERDE_ERROR_NULL_POINTER;
  }
  if (data_cap < 0 || max_rank < 1) {
    return FORTRAN_SERDE_ERROR_INVALID_ARGUMENT;
  }
  rc = fs_get_json_val(htensor, &obj_v);
  if (rc != FORTRAN_SERDE_OK) {
    return rc;
  }
  if (obj_v->type != JSONObject ||
      cdd_json_object_get_array(obj_v->object_val, "shape", &sh_arr) !=
          CDD_C_SUCCESS ||
      cdd_json_object_get_array(obj_v->object_val, "data", &dt_arr) !=
          CDD_C_SUCCESS) {
    return FORTRAN_SERDE_ERROR_TYPE_MISMATCH;
  }
  r = sh_arr->count;
  if (r < 1u || r > (size_t)max_rank ||
      r > (size_t)FORTRAN_SERDE_CFI_MAX_RANK) {
    return FORTRAN_SERDE_ERROR_DESCRIPTOR_RANK;
  }
  for (i = 0u; i < r; i++) {
    int64_t ext = 0;
    if (cdd_json_array_get_int64(sh_arr, i, &ext) != CDD_C_SUCCESS || ext < 0) {
      return FORTRAN_SERDE_ERROR_TYPE_MISMATCH;
    }
    out_shape[i] = (fortran_serde_i32_t)ext;
    total *= (size_t)ext;
  }
  *out_rank = (fortran_serde_i32_t)r;
  *out_total = (fortran_serde_i32_t)total;
  if (dt_arr->count != total) {
    return FORTRAN_SERDE_ERROR_COLUMN_MISMATCH;
  }
  if (total > (size_t)data_cap) {
    return FORTRAN_SERDE_ERROR_BUFFER_TOO_SMALL;
  }
  for (i = 0u; i < total; i++) {
    if (cdd_json_array_get_number(dt_arr, i, &out_data[i]) != CDD_C_SUCCESS) {
      return FORTRAN_SERDE_ERROR_TYPE_MISMATCH;
    }
  }
  return FORTRAN_SERDE_OK;
}
