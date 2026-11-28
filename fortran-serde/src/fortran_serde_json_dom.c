/**
 * @file fortran_serde_json_dom.c
 * @brief Pillar 1 — JSON DOM value constructors/getters, exact 64/128-bit &
 * complex numerics, NUL-safe & zero-copy strings, 1-based Object/Array
 * containers, dot-paths, and raw `JSON_Value *` interop.
 */

/* clang-format off */
#include "fortran_serde_internal.h"
#include <float.h>
#include <limits.h>
#include <string.h>
/* clang-format on */

/**
 * @brief Wraps a borrowed `const JSON_Value *` into a non-owning 31-bit
 * `JSON_VAL` handle without `-Wcast-qual` warnings.
 *
 * @param[in] cval Non-NULL borrowed `JSON_Value *`.
 * @param[out] out_hval Receives positive 31-bit borrowed handle.
 * @return `FORTRAN_SERDE_OK` or error code.
 */
FORTRAN_SERDE_NO_DISCARD fortran_serde_error_t
fs_wrap_borrowed_json(const JSON_Value *cval, fortran_serde_i32_t *out_hval) {
  union {
    const JSON_Value *c;
    void *m;
  } u;
  if (!cval || !out_hval) {
    return FORTRAN_SERDE_ERROR_NULL_POINTER;
  }
  u.c = cval;
  return fortran_serde_handle_register(u.m, FORTRAN_SERDE_HTAG_JSON_VAL, 0,
                                       NULL, out_hval);
}

/**
 * @brief Resolves `hobj` into a `JSON_Object *`.
 *
 * @param[in] hobj `JSON_VAL` handle of type `JSONObject`.
 * @param[out] out_obj Receives `JSON_Object *`.
 * @return `FORTRAN_SERDE_OK` or `FORTRAN_SERDE_ERROR_TYPE_MISMATCH` / error.
 */
static FORTRAN_SERDE_NO_DISCARD fortran_serde_error_t
fs_get_obj(fortran_serde_i32_t hobj, JSON_Object **out_obj) {
  JSON_Value *val = NULL;
  fortran_serde_error_t rc = fs_get_json_val(hobj, &val);
  if (rc != FORTRAN_SERDE_OK) {
    return rc;
  }
  if (cdd_json_value_get_object(val, out_obj) != CDD_C_SUCCESS) {
    return FORTRAN_SERDE_ERROR_TYPE_MISMATCH;
  }
  return FORTRAN_SERDE_OK;
}

/**
 * @brief Resolves `harr` into a `JSON_Array *`.
 *
 * @param[in] harr `JSON_VAL` handle of type `JSONArray`.
 * @param[out] out_arr Receives `JSON_Array *`.
 * @return `FORTRAN_SERDE_OK` or `FORTRAN_SERDE_ERROR_TYPE_MISMATCH` / error.
 */
static FORTRAN_SERDE_NO_DISCARD fortran_serde_error_t
fs_get_arr(fortran_serde_i32_t harr, JSON_Array **out_arr) {
  JSON_Value *val = NULL;
  fortran_serde_error_t rc = fs_get_json_val(harr, &val);
  if (rc != FORTRAN_SERDE_OK) {
    return rc;
  }
  if (cdd_json_value_get_array(val, out_arr) != CDD_C_SUCCESS) {
    return FORTRAN_SERDE_ERROR_TYPE_MISMATCH;
  }
  return FORTRAN_SERDE_OK;
}

FORTRAN_SERDE_EXPORT FORTRAN_SERDE_NO_DISCARD fortran_serde_error_t
fortran_serde_json_free(fortran_serde_i32_t hval) {
  JSON_Value *val = NULL;
  fortran_serde_error_t rc = fs_get_json_val(hval, &val);
  if (rc != FORTRAN_SERDE_OK) {
    return rc;
  }
  return fortran_serde_handle_release(hval);
}

FORTRAN_SERDE_EXPORT FORTRAN_SERDE_NO_DISCARD fortran_serde_error_t
fortran_serde_json_get_type(fortran_serde_i32_t hval,
                            fortran_serde_json_type_t *out_type) {
  JSON_Value *val = NULL;
  JSON_Value_Type jtype = JSONError;
  fortran_serde_error_t rc;
  if (!out_type) {
    return FORTRAN_SERDE_ERROR_NULL_POINTER;
  }
  rc = fs_get_json_val(hval, &val);
  if (rc != FORTRAN_SERDE_OK) {
    *out_type = FORTRAN_SERDE_JSON_ERROR;
    return rc;
  }
  rc = fortran_serde_error_from_cdd(
      (fortran_serde_i32_t)cdd_json_value_get_type(val, &jtype));
  *out_type = (fortran_serde_json_type_t)jtype;
  return rc;
}

FORTRAN_SERDE_EXPORT FORTRAN_SERDE_NO_DISCARD fortran_serde_error_t
fortran_serde_json_new_null(fortran_serde_i32_t *out_hval) {
  JSON_Value *val = NULL;
  cdd_c_error_t cdd_rc;
  if (!out_hval) {
    return FORTRAN_SERDE_ERROR_NULL_POINTER;
  }
  cdd_rc = cdd_json_value_init_null(&val);
  if (cdd_rc != CDD_C_SUCCESS) {
    return fortran_serde_error_from_cdd((fortran_serde_i32_t)cdd_rc);
  }
  return fs_wrap_owned_json(val, out_hval);
}

FORTRAN_SERDE_EXPORT FORTRAN_SERDE_NO_DISCARD fortran_serde_error_t
fortran_serde_json_new_bool(fortran_serde_i32_t bval,
                            fortran_serde_i32_t *out_hval) {
  JSON_Value *val = NULL;
  cdd_c_error_t cdd_rc;
  if (!out_hval) {
    return FORTRAN_SERDE_ERROR_NULL_POINTER;
  }
  cdd_rc = cdd_json_value_init_boolean(bval != 0 ? 1 : 0, &val);
  if (cdd_rc != CDD_C_SUCCESS) {
    return fortran_serde_error_from_cdd((fortran_serde_i32_t)cdd_rc);
  }
  return fs_wrap_owned_json(val, out_hval);
}

FORTRAN_SERDE_EXPORT FORTRAN_SERDE_NO_DISCARD fortran_serde_error_t
fortran_serde_json_new_i32(fortran_serde_i32_t val,
                           fortran_serde_i32_t *out_hval) {
  return fortran_serde_json_new_i64((fortran_serde_i64_t)val, out_hval);
}

FORTRAN_SERDE_EXPORT FORTRAN_SERDE_NO_DISCARD fortran_serde_error_t
fortran_serde_json_new_i64(fortran_serde_i64_t val,
                           fortran_serde_i32_t *out_hval) {
  JSON_Value *jval = NULL;
  cdd_c_error_t cdd_rc;
  if (!out_hval) {
    return FORTRAN_SERDE_ERROR_NULL_POINTER;
  }
  cdd_rc = cdd_json_value_init_int64((int64_t)val, &jval);
  if (cdd_rc != CDD_C_SUCCESS) {
    return fortran_serde_error_from_cdd((fortran_serde_i32_t)cdd_rc);
  }
  return fs_wrap_owned_json(jval, out_hval);
}

FORTRAN_SERDE_EXPORT FORTRAN_SERDE_NO_DISCARD fortran_serde_error_t
fortran_serde_json_new_u64(fortran_serde_u64_t val,
                           fortran_serde_i32_t *out_hval) {
  JSON_Value *jval = NULL;
  cdd_c_error_t cdd_rc;
  if (!out_hval) {
    return FORTRAN_SERDE_ERROR_NULL_POINTER;
  }
  cdd_rc = cdd_json_value_init_uint64((uint64_t)val, &jval);
  if (cdd_rc != CDD_C_SUCCESS) {
    return fortran_serde_error_from_cdd((fortran_serde_i32_t)cdd_rc);
  }
  return fs_wrap_owned_json(jval, out_hval);
}

FORTRAN_SERDE_EXPORT FORTRAN_SERDE_NO_DISCARD fortran_serde_error_t
fortran_serde_json_new_i128(const fortran_serde_i128_t *val,
                            fortran_serde_i32_t *out_hval) {
  JSON_Value *jval = NULL;
  cdd_int128_t v128;
  cdd_c_error_t cdd_rc;
  if (!val || !out_hval) {
    return FORTRAN_SERDE_ERROR_NULL_POINTER;
  }
  v128.low = (uint64_t)val->low;
  v128.high = (int64_t)val->high;
  cdd_rc = cdd_json_value_init_int128(v128, &jval);
  if (cdd_rc != CDD_C_SUCCESS) {
    return fortran_serde_error_from_cdd((fortran_serde_i32_t)cdd_rc);
  }
  return fs_wrap_owned_json(jval, out_hval);
}

FORTRAN_SERDE_EXPORT FORTRAN_SERDE_NO_DISCARD fortran_serde_error_t
fortran_serde_json_new_u128(const fortran_serde_u128_t *val,
                            fortran_serde_i32_t *out_hval) {
  JSON_Value *jval = NULL;
  cdd_uint128_t v128;
  cdd_c_error_t cdd_rc;
  if (!val || !out_hval) {
    return FORTRAN_SERDE_ERROR_NULL_POINTER;
  }
  v128.low = (uint64_t)val->low;
  v128.high = (uint64_t)val->high;
  cdd_rc = cdd_json_value_init_uint128(v128, &jval);
  if (cdd_rc != CDD_C_SUCCESS) {
    return fortran_serde_error_from_cdd((fortran_serde_i32_t)cdd_rc);
  }
  return fs_wrap_owned_json(jval, out_hval);
}

FORTRAN_SERDE_EXPORT FORTRAN_SERDE_NO_DISCARD fortran_serde_error_t
fortran_serde_json_new_f32(float val, fortran_serde_i32_t *out_hval) {
  return fortran_serde_json_new_f64((double)val, out_hval);
}

FORTRAN_SERDE_EXPORT FORTRAN_SERDE_NO_DISCARD fortran_serde_error_t
fortran_serde_json_new_f64(double val, fortran_serde_i32_t *out_hval) {
  JSON_Value *jval = NULL;
  cdd_c_error_t cdd_rc;
  if (!out_hval) {
    return FORTRAN_SERDE_ERROR_NULL_POINTER;
  }
  cdd_rc = cdd_json_value_init_number(val, &jval);
  if (cdd_rc != CDD_C_SUCCESS) {
    return fortran_serde_error_from_cdd((fortran_serde_i32_t)cdd_rc);
  }
  return fs_wrap_owned_json(jval, out_hval);
}

FORTRAN_SERDE_EXPORT FORTRAN_SERDE_NO_DISCARD fortran_serde_error_t
fortran_serde_json_new_complex64(const fortran_serde_complex64_t *val,
                                 fortran_serde_i32_t as_tuple,
                                 fortran_serde_i32_t *out_hval) {
  fortran_serde_complex128_t z;
  if (!val) {
    return FORTRAN_SERDE_ERROR_NULL_POINTER;
  }
  z.re = (double)val->re;
  z.im = (double)val->im;
  return fortran_serde_json_new_complex128(&z, as_tuple, out_hval);
}

FORTRAN_SERDE_EXPORT FORTRAN_SERDE_NO_DISCARD fortran_serde_error_t
fortran_serde_json_get_complex64(fortran_serde_i32_t hval,
                                 fortran_serde_complex64_t *out_val) {
  fortran_serde_complex128_t z;
  fortran_serde_error_t rc;
  if (!out_val) {
    return FORTRAN_SERDE_ERROR_NULL_POINTER;
  }
  rc = fortran_serde_json_get_complex128(hval, &z);
  if (rc != FORTRAN_SERDE_OK) {
    return rc;
  }
  out_val->re = (float)z.re;
  out_val->im = (float)z.im;
  return FORTRAN_SERDE_OK;
}

FORTRAN_SERDE_EXPORT FORTRAN_SERDE_NO_DISCARD fortran_serde_error_t
fortran_serde_json_new_complex128(const fortran_serde_complex128_t *val,
                                  fortran_serde_i32_t as_tuple,
                                  fortran_serde_i32_t *out_hval) {
  JSON_Value *root = NULL;
  cdd_c_error_t cdd_rc;
  if (!val || !out_hval) {
    return FORTRAN_SERDE_ERROR_NULL_POINTER;
  }
  if (as_tuple != 0) {
    JSON_Array *arr = NULL;
    cdd_rc = cdd_json_value_init_array(&root);
    if (cdd_rc == CDD_C_SUCCESS) {
      cdd_rc = cdd_json_value_get_array(root, &arr);
    }
    if (cdd_rc == CDD_C_SUCCESS) {
      cdd_rc = cdd_json_array_append_number(arr, val->re);
    }
    if (cdd_rc == CDD_C_SUCCESS) {
      cdd_rc = cdd_json_array_append_number(arr, val->im);
    }
  } else {
    JSON_Object *obj = NULL;
    cdd_rc = cdd_json_value_init_object(&root);
    if (cdd_rc == CDD_C_SUCCESS) {
      cdd_rc = cdd_json_value_get_object(root, &obj);
    }
    if (cdd_rc == CDD_C_SUCCESS) {
      cdd_rc = cdd_json_object_set_number(obj, "re", val->re);
    }
    if (cdd_rc == CDD_C_SUCCESS) {
      cdd_rc = cdd_json_object_set_number(obj, "im", val->im);
    }
  }
  if (cdd_rc != CDD_C_SUCCESS) {
    fortran_serde_error_t f_rc = fs_json_val_dtor(root);
    return fortran_serde_error_keep(
        fortran_serde_error_from_cdd((fortran_serde_i32_t)cdd_rc), f_rc);
  }
  return fs_wrap_owned_json(root, out_hval);
}

FORTRAN_SERDE_EXPORT FORTRAN_SERDE_NO_DISCARD fortran_serde_error_t
fortran_serde_json_new_str(const char *str, fortran_serde_u32_t len,
                           fortran_serde_i32_t asis,
                           fortran_serde_i32_t *out_hval) {
  JSON_Value *jval = NULL;
  fortran_serde_u32_t n = len;
  cdd_c_error_t cdd_rc;
  if (!out_hval || (len > 0u && !str)) {
    return FORTRAN_SERDE_ERROR_NULL_POINTER;
  }
  if (asis == 0) {
    while (n > 0u && str[n - 1u] == ' ') {
      n--;
    }
  }
  cdd_rc =
      cdd_json_value_init_string_with_len(str ? str : "", (size_t)n, &jval);
  if (cdd_rc != CDD_C_SUCCESS) {
    return fortran_serde_error_from_cdd((fortran_serde_i32_t)cdd_rc);
  }
  return fs_wrap_owned_json(jval, out_hval);
}

FORTRAN_SERDE_EXPORT FORTRAN_SERDE_NO_DISCARD fortran_serde_error_t
fortran_serde_json_new_object(fortran_serde_i32_t *out_hval) {
  JSON_Value *jval = NULL;
  cdd_c_error_t cdd_rc;
  if (!out_hval) {
    return FORTRAN_SERDE_ERROR_NULL_POINTER;
  }
  cdd_rc = cdd_json_value_init_object(&jval);
  if (cdd_rc != CDD_C_SUCCESS) {
    return fortran_serde_error_from_cdd((fortran_serde_i32_t)cdd_rc);
  }
  return fs_wrap_owned_json(jval, out_hval);
}

FORTRAN_SERDE_EXPORT FORTRAN_SERDE_NO_DISCARD fortran_serde_error_t
fortran_serde_json_new_array(fortran_serde_i32_t *out_hval) {
  JSON_Value *jval = NULL;
  cdd_c_error_t cdd_rc;
  if (!out_hval) {
    return FORTRAN_SERDE_ERROR_NULL_POINTER;
  }
  cdd_rc = cdd_json_value_init_array(&jval);
  if (cdd_rc != CDD_C_SUCCESS) {
    return fortran_serde_error_from_cdd((fortran_serde_i32_t)cdd_rc);
  }
  return fs_wrap_owned_json(jval, out_hval);
}

FORTRAN_SERDE_EXPORT FORTRAN_SERDE_NO_DISCARD fortran_serde_error_t
fortran_serde_json_get_bool(fortran_serde_i32_t hval,
                            fortran_serde_i32_t *out_bval) {
  JSON_Value *val = NULL;
  int b = 0;
  fortran_serde_error_t rc;
  if (!out_bval) {
    return FORTRAN_SERDE_ERROR_NULL_POINTER;
  }
  rc = fs_get_json_val(hval, &val);
  if (rc != FORTRAN_SERDE_OK) {
    return rc;
  }
  if (cdd_json_value_get_boolean(val, &b) != CDD_C_SUCCESS) {
    return FORTRAN_SERDE_ERROR_TYPE_MISMATCH;
  }
  *out_bval = (fortran_serde_i32_t)(b != 0 ? 1 : 0);
  return FORTRAN_SERDE_OK;
}

FORTRAN_SERDE_EXPORT FORTRAN_SERDE_NO_DISCARD fortran_serde_error_t
fortran_serde_json_get_i64(fortran_serde_i32_t hval,
                           fortran_serde_i64_t *out_val) {
  JSON_Value *val = NULL;
  int64_t v = 0;
  fortran_serde_error_t rc;
  if (!out_val) {
    return FORTRAN_SERDE_ERROR_NULL_POINTER;
  }
  rc = fs_get_json_val(hval, &val);
  if (rc != FORTRAN_SERDE_OK) {
    return rc;
  }
  if (val->type != JSONNumber) {
    return FORTRAN_SERDE_ERROR_TYPE_MISMATCH;
  }
  if (cdd_json_value_get_int64(val, &v) != CDD_C_SUCCESS) {
    return FORTRAN_SERDE_ERROR_OVERFLOW;
  }
  *out_val = (fortran_serde_i64_t)v;
  return FORTRAN_SERDE_OK;
}

FORTRAN_SERDE_EXPORT FORTRAN_SERDE_NO_DISCARD fortran_serde_error_t
fortran_serde_json_get_i8(fortran_serde_i32_t hval,
                          fortran_serde_i8_t *out_val) {
  fortran_serde_i64_t v = 0;
  fortran_serde_error_t rc;
  if (!out_val) {
    return FORTRAN_SERDE_ERROR_NULL_POINTER;
  }
  rc = fortran_serde_json_get_i64(hval, &v);
  if (rc != FORTRAN_SERDE_OK) {
    return rc;
  }
  if (v < -128 || v > 127) {
    return FORTRAN_SERDE_ERROR_OVERFLOW;
  }
  *out_val = (fortran_serde_i8_t)v;
  return FORTRAN_SERDE_OK;
}

FORTRAN_SERDE_EXPORT FORTRAN_SERDE_NO_DISCARD fortran_serde_error_t
fortran_serde_json_get_i16(fortran_serde_i32_t hval,
                           fortran_serde_i16_t *out_val) {
  fortran_serde_i64_t v = 0;
  fortran_serde_error_t rc;
  if (!out_val) {
    return FORTRAN_SERDE_ERROR_NULL_POINTER;
  }
  rc = fortran_serde_json_get_i64(hval, &v);
  if (rc != FORTRAN_SERDE_OK) {
    return rc;
  }
  if (v < -32768 || v > 32767) {
    return FORTRAN_SERDE_ERROR_OVERFLOW;
  }
  *out_val = (fortran_serde_i16_t)v;
  return FORTRAN_SERDE_OK;
}

FORTRAN_SERDE_EXPORT FORTRAN_SERDE_NO_DISCARD fortran_serde_error_t
fortran_serde_json_get_i32(fortran_serde_i32_t hval,
                           fortran_serde_i32_t *out_val) {
  fortran_serde_i64_t v = 0;
  fortran_serde_error_t rc;
  if (!out_val) {
    return FORTRAN_SERDE_ERROR_NULL_POINTER;
  }
  rc = fortran_serde_json_get_i64(hval, &v);
  if (rc != FORTRAN_SERDE_OK) {
    return rc;
  }
  if (v < (-2147483647 - 1) || v > 2147483647) {
    return FORTRAN_SERDE_ERROR_OVERFLOW;
  }
  *out_val = (fortran_serde_i32_t)v;
  return FORTRAN_SERDE_OK;
}

FORTRAN_SERDE_EXPORT FORTRAN_SERDE_NO_DISCARD fortran_serde_error_t
fortran_serde_json_get_u64(fortran_serde_i32_t hval,
                           fortran_serde_u64_t *out_val) {
  JSON_Value *val = NULL;
  uint64_t v = 0u;
  fortran_serde_error_t rc;
  if (!out_val) {
    return FORTRAN_SERDE_ERROR_NULL_POINTER;
  }
  rc = fs_get_json_val(hval, &val);
  if (rc != FORTRAN_SERDE_OK) {
    return rc;
  }
  if (val->type != JSONNumber) {
    return FORTRAN_SERDE_ERROR_TYPE_MISMATCH;
  }
  if (cdd_json_value_get_uint64(val, &v) != CDD_C_SUCCESS) {
    return FORTRAN_SERDE_ERROR_OVERFLOW;
  }
  *out_val = (fortran_serde_u64_t)v;
  return FORTRAN_SERDE_OK;
}

FORTRAN_SERDE_EXPORT FORTRAN_SERDE_NO_DISCARD fortran_serde_error_t
fortran_serde_json_get_i128(fortran_serde_i32_t hval,
                            fortran_serde_i128_t *out_val) {
  JSON_Value *val = NULL;
  cdd_int128_t v;
  fortran_serde_error_t rc;
  if (!out_val) {
    return FORTRAN_SERDE_ERROR_NULL_POINTER;
  }
  rc = fs_get_json_val(hval, &val);
  if (rc != FORTRAN_SERDE_OK) {
    return rc;
  }
  if (val->type != JSONNumber) {
    return FORTRAN_SERDE_ERROR_TYPE_MISMATCH;
  }
  if (cdd_json_value_get_int128(val, &v) != CDD_C_SUCCESS) {
    return FORTRAN_SERDE_ERROR_OVERFLOW;
  }
  out_val->low = (fortran_serde_u64_t)v.low;
  out_val->high = (fortran_serde_i64_t)v.high;
  return FORTRAN_SERDE_OK;
}

FORTRAN_SERDE_EXPORT FORTRAN_SERDE_NO_DISCARD fortran_serde_error_t
fortran_serde_json_get_u128(fortran_serde_i32_t hval,
                            fortran_serde_u128_t *out_val) {
  JSON_Value *val = NULL;
  cdd_uint128_t v;
  fortran_serde_error_t rc;
  if (!out_val) {
    return FORTRAN_SERDE_ERROR_NULL_POINTER;
  }
  rc = fs_get_json_val(hval, &val);
  if (rc != FORTRAN_SERDE_OK) {
    return rc;
  }
  if (val->type != JSONNumber) {
    return FORTRAN_SERDE_ERROR_TYPE_MISMATCH;
  }
  if (cdd_json_value_get_uint128(val, &v) != CDD_C_SUCCESS) {
    return FORTRAN_SERDE_ERROR_OVERFLOW;
  }
  out_val->low = (fortran_serde_u64_t)v.low;
  out_val->high = (fortran_serde_u64_t)v.high;
  return FORTRAN_SERDE_OK;
}

FORTRAN_SERDE_EXPORT FORTRAN_SERDE_NO_DISCARD fortran_serde_error_t
fortran_serde_json_get_f64(fortran_serde_i32_t hval, double *out_val) {
  JSON_Value *val = NULL;
  fortran_serde_error_t rc;
  if (!out_val) {
    return FORTRAN_SERDE_ERROR_NULL_POINTER;
  }
  rc = fs_get_json_val(hval, &val);
  if (rc != FORTRAN_SERDE_OK) {
    return rc;
  }
  if (cdd_json_value_get_number(val, out_val) != CDD_C_SUCCESS) {
    return FORTRAN_SERDE_ERROR_TYPE_MISMATCH;
  }
  return FORTRAN_SERDE_OK;
}

FORTRAN_SERDE_EXPORT FORTRAN_SERDE_NO_DISCARD fortran_serde_error_t
fortran_serde_json_get_f32(fortran_serde_i32_t hval, float *out_val) {
  double d = 0.0;
  fortran_serde_error_t rc;
  if (!out_val) {
    return FORTRAN_SERDE_ERROR_NULL_POINTER;
  }
  rc = fortran_serde_json_get_f64(hval, &d);
  if (rc != FORTRAN_SERDE_OK) {
    return rc;
  }
  if (d < -(double)FLT_MAX || d > (double)FLT_MAX) {
    return FORTRAN_SERDE_ERROR_OVERFLOW;
  }
  *out_val = (float)d;
  return FORTRAN_SERDE_OK;
}

FORTRAN_SERDE_EXPORT FORTRAN_SERDE_NO_DISCARD fortran_serde_error_t
fortran_serde_json_get_raw_num(fortran_serde_i32_t hval, char *out_fstr,
                               fortran_serde_u32_t fcap,
                               fortran_serde_u32_t *out_len) {
  JSON_Value *val = NULL;
  fortran_serde_error_t rc = fs_get_json_val(hval, &val);
  if (rc != FORTRAN_SERDE_OK) {
    return rc;
  }
  if (val->type != JSONNumber) {
    return FORTRAN_SERDE_ERROR_TYPE_MISMATCH;
  }
  return fortran_serde_cstr_to_fstr(val->raw_num_str ? val->raw_num_str : "0",
                                    out_fstr, fcap, out_len);
}

FORTRAN_SERDE_EXPORT FORTRAN_SERDE_NO_DISCARD fortran_serde_error_t
fortran_serde_json_get_complex128(fortran_serde_i32_t hval,
                                  fortran_serde_complex128_t *out_val) {
  JSON_Value *val = NULL;
  fortran_serde_error_t rc;
  if (!out_val) {
    return FORTRAN_SERDE_ERROR_NULL_POINTER;
  }
  rc = fs_get_json_val(hval, &val);
  if (rc != FORTRAN_SERDE_OK) {
    return rc;
  }
  if (val->type == JSONObject) {
    double re = 0.0;
    double im = 0.0;
    if (cdd_json_object_get_number(val->object_val, "re", &re) !=
            CDD_C_SUCCESS ||
        cdd_json_object_get_number(val->object_val, "im", &im) !=
            CDD_C_SUCCESS) {
      return FORTRAN_SERDE_ERROR_TYPE_MISMATCH;
    }
    out_val->re = re;
    out_val->im = im;
    return FORTRAN_SERDE_OK;
  }
  if (val->type == JSONArray && val->array_val->count == 2u) {
    double re = 0.0;
    double im = 0.0;
    if (cdd_json_array_get_number(val->array_val, 0u, &re) != CDD_C_SUCCESS ||
        cdd_json_array_get_number(val->array_val, 1u, &im) != CDD_C_SUCCESS) {
      return FORTRAN_SERDE_ERROR_TYPE_MISMATCH;
    }
    out_val->re = re;
    out_val->im = im;
    return FORTRAN_SERDE_OK;
  }
  return FORTRAN_SERDE_ERROR_TYPE_MISMATCH;
}

FORTRAN_SERDE_EXPORT FORTRAN_SERDE_NO_DISCARD fortran_serde_error_t
fortran_serde_json_get_str(fortran_serde_i32_t hval, char *out_fstr,
                           fortran_serde_u32_t fcap,
                           fortran_serde_u32_t *out_len) {
  const char *s = NULL;
  fortran_serde_u32_t slen = 0u;
  fortran_serde_error_t rc = fortran_serde_json_get_str_ptr(hval, &s, &slen);
  if (rc != FORTRAN_SERDE_OK) {
    return rc;
  }
  return fortran_serde_bytes_to_fstr(s, slen, out_fstr, fcap, out_len);
}

FORTRAN_SERDE_EXPORT FORTRAN_SERDE_NO_DISCARD fortran_serde_error_t
fortran_serde_json_get_str_ptr(fortran_serde_i32_t hval, const char **out_ptr,
                               fortran_serde_u32_t *out_len) {
  JSON_Value *val = NULL;
  const char *s = NULL;
  size_t slen = 0u;
  fortran_serde_error_t rc;
  if (!out_ptr || !out_len) {
    return FORTRAN_SERDE_ERROR_NULL_POINTER;
  }
  rc = fs_get_json_val(hval, &val);
  if (rc != FORTRAN_SERDE_OK) {
    return rc;
  }
  if (cdd_json_value_get_string(val, &s) != CDD_C_SUCCESS) {
    return FORTRAN_SERDE_ERROR_TYPE_MISMATCH;
  }
  rc = fortran_serde_error_from_cdd(
      (fortran_serde_i32_t)cdd_json_value_get_string_len(val, &slen));
  *out_ptr = s;
  *out_len = (fortran_serde_u32_t)slen;
  return rc;
}

FORTRAN_SERDE_EXPORT FORTRAN_SERDE_NO_DISCARD fortran_serde_error_t
fortran_serde_json_deep_copy(fortran_serde_i32_t hval,
                             fortran_serde_i32_t *out_clone) {
  JSON_Value *val = NULL;
  JSON_Value *clone = NULL;
  fortran_serde_error_t rc;
  cdd_c_error_t cdd_rc;
  if (!out_clone) {
    return FORTRAN_SERDE_ERROR_NULL_POINTER;
  }
  rc = fs_get_json_val(hval, &val);
  if (rc != FORTRAN_SERDE_OK) {
    return rc;
  }
  cdd_rc = cdd_json_value_deep_copy(val, &clone);
  if (cdd_rc != CDD_C_SUCCESS) {
    return fortran_serde_error_from_cdd((fortran_serde_i32_t)cdd_rc);
  }
  return fs_wrap_owned_json(clone, out_clone);
}

FORTRAN_SERDE_EXPORT FORTRAN_SERDE_NO_DISCARD fortran_serde_error_t
fortran_serde_json_equals(fortran_serde_i32_t ha, fortran_serde_i32_t hb,
                          fortran_serde_i32_t *out_eq) {
  JSON_Value *va = NULL;
  JSON_Value *vb = NULL;
  int eq = 0;
  fortran_serde_error_t rc;
  if (!out_eq) {
    return FORTRAN_SERDE_ERROR_NULL_POINTER;
  }
  rc = fs_get_json_val(ha, &va);
  if (rc == FORTRAN_SERDE_OK) {
    rc = fs_get_json_val(hb, &vb);
  }
  if (rc != FORTRAN_SERDE_OK) {
    return rc;
  }
  rc = fortran_serde_error_from_cdd(
      (fortran_serde_i32_t)cdd_json_value_equals(va, vb, &eq));
  *out_eq = (fortran_serde_i32_t)eq;
  return rc;
}

FORTRAN_SERDE_EXPORT FORTRAN_SERDE_NO_DISCARD fortran_serde_error_t
fortran_serde_json_location(fortran_serde_i32_t hval,
                            fortran_serde_json_parse_err_t *out_loc) {
  JSON_Value *val = NULL;
  size_t ln = 0u;
  size_t col = 0u;
  size_t off = 0u;
  fortran_serde_error_t rc;
  if (!out_loc) {
    return FORTRAN_SERDE_ERROR_NULL_POINTER;
  }
  rc = fs_get_json_val(hval, &val);
  if (rc != FORTRAN_SERDE_OK) {
    return rc;
  }
  rc = fortran_serde_error_from_cdd(
      (fortran_serde_i32_t)cdd_json_value_get_location(val, &ln, &col, &off));
  out_loc->line = (fortran_serde_i64_t)ln;
  out_loc->column = (fortran_serde_i64_t)col;
  out_loc->byte_offset = (fortran_serde_i64_t)off;
  return rc;
}

/* --- JSON_Object --- */

FORTRAN_SERDE_EXPORT FORTRAN_SERDE_NO_DISCARD fortran_serde_error_t
fortran_serde_json_obj_count(fortran_serde_i32_t hobj,
                             fortran_serde_i32_t *out_count) {
  JSON_Object *obj = NULL;
  size_t cnt = 0u;
  fortran_serde_error_t rc;
  if (!out_count) {
    return FORTRAN_SERDE_ERROR_NULL_POINTER;
  }
  rc = fs_get_obj(hobj, &obj);
  if (rc != FORTRAN_SERDE_OK) {
    return rc;
  }
  rc = fortran_serde_error_from_cdd(
      (fortran_serde_i32_t)cdd_json_object_get_count(obj, &cnt));
  *out_count = (fortran_serde_i32_t)cnt;
  return rc;
}

FORTRAN_SERDE_EXPORT FORTRAN_SERDE_NO_DISCARD fortran_serde_error_t
fortran_serde_json_obj_entry_at(fortran_serde_i32_t hobj,
                                fortran_serde_i32_t entry_idx, char *out_key,
                                fortran_serde_u32_t key_cap,
                                fortran_serde_u32_t *out_key_len,
                                fortran_serde_i32_t *out_child_hval) {
  JSON_Object *obj = NULL;
  const char *kname = NULL;
  JSON_Value *cval = NULL;
  fortran_serde_error_t rc = fs_get_obj(hobj, &obj);
  if (rc != FORTRAN_SERDE_OK) {
    return rc;
  }
  if (entry_idx < 1 || (size_t)entry_idx > obj->count) {
    return FORTRAN_SERDE_ERROR_OUT_OF_RANGE;
  }
  rc = fortran_serde_error_keep(
      fortran_serde_error_from_cdd(
          (fortran_serde_i32_t)cdd_json_object_get_name(
              obj, (size_t)(entry_idx - 1), &kname)),
      fortran_serde_error_from_cdd(
          (fortran_serde_i32_t)cdd_json_object_get_value_at(
              obj, (size_t)(entry_idx - 1), &cval)));
  if (out_key || key_cap > 0u || out_key_len) {
    rc = fortran_serde_error_keep(
        rc, fortran_serde_cstr_to_fstr(kname, out_key, key_cap, out_key_len));
  }
  if (rc == FORTRAN_SERDE_OK && out_child_hval) {
    rc = fs_wrap_borrowed_json(cval, out_child_hval);
  }
  return rc;
}

FORTRAN_SERDE_EXPORT FORTRAN_SERDE_NO_DISCARD fortran_serde_error_t
fortran_serde_json_obj_has(fortran_serde_i32_t hobj, const char *key,
                           fortran_serde_u32_t key_len,
                           fortran_serde_i32_t use_dot,
                           fortran_serde_i32_t *out_has) {
  JSON_Object *obj = NULL;
  char *ckey = NULL;
  int has = 0;
  fortran_serde_error_t rc;
  fortran_serde_error_t f_rc;
  cdd_c_error_t cdd_rc;
  if (!out_has) {
    return FORTRAN_SERDE_ERROR_NULL_POINTER;
  }
  rc = fs_get_obj(hobj, &obj);
  if (rc != FORTRAN_SERDE_OK) {
    return rc;
  }
  rc = fortran_serde_fstr_to_cstr(key, key_len, &ckey);
  if (rc != FORTRAN_SERDE_OK) {
    return rc;
  }
  cdd_rc = (use_dot != 0) ? cdd_json_object_dothas_value(obj, ckey, &has)
                          : cdd_json_object_has_value(obj, ckey, &has);
  f_rc = fortran_serde_free(ckey);
  *out_has = (fortran_serde_i32_t)has;
  return fortran_serde_error_keep(
      fortran_serde_error_from_cdd((fortran_serde_i32_t)cdd_rc), f_rc);
}

FORTRAN_SERDE_EXPORT FORTRAN_SERDE_NO_DISCARD fortran_serde_error_t
fortran_serde_json_obj_get_val(fortran_serde_i32_t hobj, const char *key,
                               fortran_serde_u32_t key_len,
                               fortran_serde_i32_t use_dot,
                               fortran_serde_i32_t *out_child_hval) {
  JSON_Object *obj = NULL;
  char *ckey = NULL;
  JSON_Value *cval = NULL;
  fortran_serde_error_t rc;
  fortran_serde_error_t f_rc;
  cdd_c_error_t cdd_rc;
  if (!out_child_hval) {
    return FORTRAN_SERDE_ERROR_NULL_POINTER;
  }
  rc = fs_get_obj(hobj, &obj);
  if (rc != FORTRAN_SERDE_OK) {
    return rc;
  }
  rc = fortran_serde_fstr_to_cstr(key, key_len, &ckey);
  if (rc != FORTRAN_SERDE_OK) {
    return rc;
  }
  cdd_rc = (use_dot != 0) ? cdd_json_object_dotget_value(obj, ckey, &cval)
                          : cdd_json_object_get_value(obj, ckey, &cval);
  f_rc = fortran_serde_free(ckey);
  if (cdd_rc != CDD_C_SUCCESS) {
    return fortran_serde_error_keep(
        fortran_serde_error_from_cdd((fortran_serde_i32_t)cdd_rc), f_rc);
  }
  return fortran_serde_error_keep(fs_wrap_borrowed_json(cval, out_child_hval),
                                  f_rc);
}

FORTRAN_SERDE_EXPORT FORTRAN_SERDE_NO_DISCARD fortran_serde_error_t
fortran_serde_json_obj_set_val(fortran_serde_i32_t hobj, const char *key,
                               fortran_serde_u32_t key_len,
                               fortran_serde_i32_t use_dot,
                               fortran_serde_i32_t hval) {
  JSON_Object *obj = NULL;
  JSON_Value *src = NULL;
  JSON_Value *clone = NULL;
  char *ckey = NULL;
  fortran_serde_error_t rc;
  fortran_serde_error_t f_rc;
  cdd_c_error_t cdd_rc;

  rc = fs_get_obj(hobj, &obj);
  if (rc == FORTRAN_SERDE_OK) {
    rc = fs_get_json_val(hval, &src);
  }
  if (rc != FORTRAN_SERDE_OK) {
    return rc;
  }
  rc = fortran_serde_fstr_to_cstr(key, key_len, &ckey);
  if (rc != FORTRAN_SERDE_OK) {
    return rc;
  }
  cdd_rc = cdd_json_value_deep_copy(src, &clone);
  if (cdd_rc == CDD_C_SUCCESS) {
    cdd_rc = (use_dot != 0) ? cdd_json_object_dotset_value(obj, ckey, clone)
                            : cdd_json_object_set_value(obj, ckey, clone);
    if (cdd_rc != CDD_C_SUCCESS) {
      fortran_serde_error_t d_rc = fs_json_val_dtor(clone);
      f_rc = fortran_serde_error_keep(fortran_serde_free(ckey), d_rc);
      return fortran_serde_error_keep(
          fortran_serde_error_from_cdd((fortran_serde_i32_t)cdd_rc), f_rc);
    }
  }
  f_rc = fortran_serde_free(ckey);
  return fortran_serde_error_keep(
      fortran_serde_error_from_cdd((fortran_serde_i32_t)cdd_rc), f_rc);
}

FORTRAN_SERDE_EXPORT FORTRAN_SERDE_NO_DISCARD fortran_serde_error_t
fortran_serde_json_obj_set_i64(fortran_serde_i32_t hobj, const char *key,
                               fortran_serde_u32_t key_len,
                               fortran_serde_i32_t use_dot,
                               fortran_serde_i64_t val) {
  fortran_serde_i32_t htmp = 0;
  fortran_serde_error_t rc = fortran_serde_json_new_i64(val, &htmp);
  fortran_serde_error_t rel_rc;
  if (rc != FORTRAN_SERDE_OK) {
    return rc;
  }
  rc = fortran_serde_json_obj_set_val(hobj, key, key_len, use_dot, htmp);
  rel_rc = fortran_serde_json_free(htmp);
  return fortran_serde_error_keep(rc, rel_rc);
}

FORTRAN_SERDE_EXPORT FORTRAN_SERDE_NO_DISCARD fortran_serde_error_t
fortran_serde_json_obj_set_f64(fortran_serde_i32_t hobj, const char *key,
                               fortran_serde_u32_t key_len,
                               fortran_serde_i32_t use_dot, double val) {
  fortran_serde_i32_t htmp = 0;
  fortran_serde_error_t rc = fortran_serde_json_new_f64(val, &htmp);
  fortran_serde_error_t rel_rc;
  if (rc != FORTRAN_SERDE_OK) {
    return rc;
  }
  rc = fortran_serde_json_obj_set_val(hobj, key, key_len, use_dot, htmp);
  rel_rc = fortran_serde_json_free(htmp);
  return fortran_serde_error_keep(rc, rel_rc);
}

FORTRAN_SERDE_EXPORT FORTRAN_SERDE_NO_DISCARD fortran_serde_error_t
fortran_serde_json_obj_set_str(fortran_serde_i32_t hobj, const char *key,
                               fortran_serde_u32_t key_len,
                               fortran_serde_i32_t use_dot, const char *val_str,
                               fortran_serde_u32_t val_len) {
  fortran_serde_i32_t htmp = 0;
  fortran_serde_error_t rc =
      fortran_serde_json_new_str(val_str, val_len, 0, &htmp);
  fortran_serde_error_t rel_rc;
  if (rc != FORTRAN_SERDE_OK) {
    return rc;
  }
  rc = fortran_serde_json_obj_set_val(hobj, key, key_len, use_dot, htmp);
  rel_rc = fortran_serde_json_free(htmp);
  return fortran_serde_error_keep(rc, rel_rc);
}

FORTRAN_SERDE_EXPORT FORTRAN_SERDE_NO_DISCARD fortran_serde_error_t
fortran_serde_json_obj_remove(fortran_serde_i32_t hobj, const char *key,
                              fortran_serde_u32_t key_len,
                              fortran_serde_i32_t use_dot,
                              fortran_serde_i32_t clear_all) {
  JSON_Object *obj = NULL;
  char *ckey = NULL;
  fortran_serde_error_t rc = fs_get_obj(hobj, &obj);
  fortran_serde_error_t f_rc;
  cdd_c_error_t cdd_rc;
  if (rc != FORTRAN_SERDE_OK) {
    return rc;
  }
  if (clear_all != 0) {
    return fortran_serde_error_from_cdd(
        (fortran_serde_i32_t)cdd_json_object_clear(obj));
  }
  rc = fortran_serde_fstr_to_cstr(key, key_len, &ckey);
  if (rc != FORTRAN_SERDE_OK) {
    return rc;
  }
  cdd_rc = (use_dot != 0) ? cdd_json_object_dotremove(obj, ckey)
                          : cdd_json_object_remove(obj, ckey);
  f_rc = fortran_serde_free(ckey);
  return fortran_serde_error_keep(
      fortran_serde_error_from_cdd((fortran_serde_i32_t)cdd_rc), f_rc);
}

/* --- JSON_Array --- */

FORTRAN_SERDE_EXPORT FORTRAN_SERDE_NO_DISCARD fortran_serde_error_t
fortran_serde_json_arr_count(fortran_serde_i32_t harr,
                             fortran_serde_i32_t *out_count) {
  JSON_Array *arr = NULL;
  size_t cnt = 0u;
  fortran_serde_error_t rc;
  if (!out_count) {
    return FORTRAN_SERDE_ERROR_NULL_POINTER;
  }
  rc = fs_get_arr(harr, &arr);
  if (rc != FORTRAN_SERDE_OK) {
    return rc;
  }
  rc = fortran_serde_error_from_cdd(
      (fortran_serde_i32_t)cdd_json_array_get_count(arr, &cnt));
  *out_count = (fortran_serde_i32_t)cnt;
  return rc;
}

FORTRAN_SERDE_EXPORT FORTRAN_SERDE_NO_DISCARD fortran_serde_error_t
fortran_serde_json_arr_get_val(fortran_serde_i32_t harr,
                               fortran_serde_i32_t elem_idx,
                               fortran_serde_i32_t *out_elem_hval) {
  JSON_Array *arr = NULL;
  JSON_Value *eval = NULL;
  fortran_serde_error_t rc;
  if (!out_elem_hval) {
    return FORTRAN_SERDE_ERROR_NULL_POINTER;
  }
  rc = fs_get_arr(harr, &arr);
  if (rc != FORTRAN_SERDE_OK) {
    return rc;
  }
  if (elem_idx < 1 || (size_t)elem_idx > arr->count) {
    return FORTRAN_SERDE_ERROR_OUT_OF_RANGE;
  }
  rc = fortran_serde_error_from_cdd(
      (fortran_serde_i32_t)cdd_json_array_get_value(arr, (size_t)(elem_idx - 1),
                                                    &eval));
  return fortran_serde_error_keep(rc,
                                  fs_wrap_borrowed_json(eval, out_elem_hval));
}

FORTRAN_SERDE_EXPORT FORTRAN_SERDE_NO_DISCARD fortran_serde_error_t
fortran_serde_json_arr_append_val(fortran_serde_i32_t harr,
                                  fortran_serde_i32_t hval) {
  JSON_Array *arr = NULL;
  JSON_Value *src = NULL;
  JSON_Value *clone = NULL;
  fortran_serde_error_t rc = fs_get_arr(harr, &arr);
  cdd_c_error_t cdd_rc;
  if (rc == FORTRAN_SERDE_OK) {
    rc = fs_get_json_val(hval, &src);
  }
  if (rc != FORTRAN_SERDE_OK) {
    return rc;
  }
  cdd_rc = cdd_json_value_deep_copy(src, &clone);
  if (cdd_rc != CDD_C_SUCCESS) {
    return fortran_serde_error_from_cdd((fortran_serde_i32_t)cdd_rc);
  }
  cdd_rc = cdd_json_array_append_value(arr, clone);
  if (cdd_rc != CDD_C_SUCCESS) {
    fortran_serde_error_t d_rc = fs_json_val_dtor(clone);
    return fortran_serde_error_keep(
        fortran_serde_error_from_cdd((fortran_serde_i32_t)cdd_rc), d_rc);
  }
  return FORTRAN_SERDE_OK;
}

FORTRAN_SERDE_EXPORT FORTRAN_SERDE_NO_DISCARD fortran_serde_error_t
fortran_serde_json_arr_put_val(fortran_serde_i32_t harr,
                               fortran_serde_i32_t elem_idx,
                               fortran_serde_i32_t insert_mode,
                               fortran_serde_i32_t hval) {
  JSON_Array *arr = NULL;
  JSON_Value *src = NULL;
  JSON_Value *clone = NULL;
  size_t max_idx;
  fortran_serde_error_t rc = fs_get_arr(harr, &arr);
  cdd_c_error_t cdd_rc;
  if (rc == FORTRAN_SERDE_OK) {
    rc = fs_get_json_val(hval, &src);
  }
  if (rc != FORTRAN_SERDE_OK) {
    return rc;
  }
  max_idx = (insert_mode != 0) ? (arr->count + 1u) : arr->count;
  if (elem_idx < 1 || (size_t)elem_idx > max_idx) {
    return FORTRAN_SERDE_ERROR_OUT_OF_RANGE;
  }
  cdd_rc = cdd_json_value_deep_copy(src, &clone);
  if (cdd_rc != CDD_C_SUCCESS) {
    return fortran_serde_error_from_cdd((fortran_serde_i32_t)cdd_rc);
  }
  cdd_rc =
      (insert_mode != 0)
          ? cdd_json_array_insert_value(arr, (size_t)(elem_idx - 1), clone)
          : cdd_json_array_replace_value(arr, (size_t)(elem_idx - 1), clone);
  if (cdd_rc != CDD_C_SUCCESS) {
    fortran_serde_error_t d_rc = fs_json_val_dtor(clone);
    return fortran_serde_error_keep(
        fortran_serde_error_from_cdd((fortran_serde_i32_t)cdd_rc), d_rc);
  }
  return FORTRAN_SERDE_OK;
}

FORTRAN_SERDE_EXPORT FORTRAN_SERDE_NO_DISCARD fortran_serde_error_t
fortran_serde_json_arr_remove(fortran_serde_i32_t harr,
                              fortran_serde_i32_t elem_idx,
                              fortran_serde_i32_t clear_all) {
  JSON_Array *arr = NULL;
  fortran_serde_error_t rc = fs_get_arr(harr, &arr);
  if (rc != FORTRAN_SERDE_OK) {
    return rc;
  }
  if (clear_all != 0) {
    return fortran_serde_error_from_cdd(
        (fortran_serde_i32_t)cdd_json_array_clear(arr));
  }
  if (elem_idx < 1 || (size_t)elem_idx > arr->count) {
    return FORTRAN_SERDE_ERROR_OUT_OF_RANGE;
  }
  return fortran_serde_error_from_cdd(
      (fortran_serde_i32_t)cdd_json_array_remove(arr, (size_t)(elem_idx - 1)));
}

/* --- Zero-Copy Raw `JSON_Value *` Handoff --- */

FORTRAN_SERDE_EXPORT FORTRAN_SERDE_NO_DISCARD fortran_serde_error_t
fortran_serde_json_adopt_raw(void *raw_json_val,
                             fortran_serde_i32_t *out_hval) {
  if (!raw_json_val || !out_hval) {
    return FORTRAN_SERDE_ERROR_NULL_POINTER;
  }
  return fortran_serde_handle_register(
      raw_json_val, FORTRAN_SERDE_HTAG_JSON_VAL, 1, fs_json_val_dtor, out_hval);
}

FORTRAN_SERDE_EXPORT FORTRAN_SERDE_NO_DISCARD fortran_serde_error_t
fortran_serde_json_borrow_raw(const void *raw_json_val,
                              fortran_serde_i32_t *out_hval) {
  return fs_wrap_borrowed_json((const JSON_Value *)raw_json_val, out_hval);
}

FORTRAN_SERDE_EXPORT FORTRAN_SERDE_NO_DISCARD fortran_serde_error_t
fortran_serde_json_to_raw(fortran_serde_i32_t hval, void **out_raw_json_val) {
  return fortran_serde_handle_resolve(hval, FORTRAN_SERDE_HTAG_JSON_VAL,
                                      out_raw_json_val);
}

FORTRAN_SERDE_EXPORT FORTRAN_SERDE_NO_DISCARD fortran_serde_error_t
fortran_serde_json_detach_raw(fortran_serde_i32_t hval,
                              void **out_raw_json_val) {
  return fortran_serde_handle_detach(hval, FORTRAN_SERDE_HTAG_JSON_VAL,
                                     out_raw_json_val);
}
