/**
 * @file fortran_serde_struct_json.c
 * @brief Pillar 2 — Bidirectional Struct / Class / Record & AOS/SOA Array <->
 * JSON DOM/string serialization, deserialization, `@serde` directives, and
 * field constraint validation.
 */

/* clang-format off */
#include "fortran_serde_struct_internal.h"
#include <stdio.h>
#include <string.h>
/* clang-format on */

FORTRAN_SERDE_NO_DISCARD fortran_serde_error_t
fs_decimal_to_cstr(const fortran_serde_decimal_t *dec, char out_buf[48]) {
  int prec;
  int scale;
  int pos = 0;
  int int_digits;
  int i;
  if (!dec || dec->precision < 1u ||
      dec->precision > FORTRAN_SERDE_DECIMAL_MAX_DIGITS ||
      dec->scale > dec->precision) {
    return FORTRAN_SERDE_ERROR_DECIMAL_OVERFLOW;
  }
  prec = (int)dec->precision;
  scale = (int)dec->scale;
  if (dec->sign != 0u) {
    out_buf[pos++] = '-';
  }
  int_digits = prec - scale;
  if (int_digits <= 0) {
    out_buf[pos++] = '0';
  } else {
    for (i = prec - 1; i >= scale; i--) {
      if (dec->digits[i] > 9u) {
        return FORTRAN_SERDE_ERROR_DECIMAL_OVERFLOW;
      }
      out_buf[pos++] = (char)('0' + (int)dec->digits[i]);
    }
  }
  if (scale > 0) {
    out_buf[pos++] = '.';
    for (i = scale - 1; i >= 0; i--) {
      if (dec->digits[i] > 9u) {
        return FORTRAN_SERDE_ERROR_DECIMAL_OVERFLOW;
      }
      out_buf[pos++] = (char)('0' + (int)dec->digits[i]);
    }
  }
  out_buf[pos] = '\0';
  return FORTRAN_SERDE_OK;
}

FORTRAN_SERDE_NO_DISCARD fortran_serde_error_t
fs_decimal_from_cstr(const char *s, fortran_serde_decimal_t *out_dec) {
  fortran_serde_u8_t rev_digits[FORTRAN_SERDE_DECIMAL_MAX_DIGITS];
  int nd = 0;
  int scale = 0;
  int seen_dot = 0;
  int sign = 0;
  int i;

  if (!s || !out_dec) {
    return FORTRAN_SERDE_ERROR_NULL_POINTER;
  }
  while (*s == ' ') {
    s++;
  }
  if (*s == '-') {
    sign = 1;
    s++;
  } else if (*s == '+') {
    s++;
  }
  while (*s && *s != ' ') {
    if (*s == '.') {
      if (seen_dot) {
        return FORTRAN_SERDE_ERROR_DECIMAL_OVERFLOW;
      }
      seen_dot = 1;
    } else if (*s >= '0' && *s <= '9') {
      if (nd >= FORTRAN_SERDE_DECIMAL_MAX_DIGITS) {
        return FORTRAN_SERDE_ERROR_DECIMAL_OVERFLOW;
      }
      rev_digits[nd++] = (fortran_serde_u8_t)(*s - '0');
      if (seen_dot) {
        scale++;
      }
    } else {
      return FORTRAN_SERDE_ERROR_DECIMAL_OVERFLOW;
    }
    s++;
  }
  if (nd == 0) {
    return FORTRAN_SERDE_ERROR_DECIMAL_OVERFLOW;
  }
  memset(out_dec, 0, sizeof(*out_dec));
  out_dec->precision = (fortran_serde_u8_t)nd;
  out_dec->scale = (fortran_serde_u8_t)scale;
  for (i = 0; i < nd; i++) {
    out_dec->digits[i] = rev_digits[nd - 1 - i];
    if (out_dec->digits[i] != 0u && sign) {
      out_dec->sign = 1u;
    }
  }
  return FORTRAN_SERDE_OK;
}

/**
 * @brief Extracts a string field's trimmed C string copy for validation/skip.
 *
 * @param[in] f Field descriptor.
 * @param[in] dptr Field memory address.
 * @param[in] cap Byte size or element capacity.
 * @param[out] out_str Receives heap-allocated NUL-terminated string.
 * @return `FORTRAN_SERDE_OK` or error code.
 */
static FORTRAN_SERDE_NO_DISCARD fortran_serde_error_t
fs_extract_field_cstr(const struct fs_field_meta *f, const void *dptr,
                      size_t cap, char **out_str) {
  if (f->kind == FORTRAN_SERDE_FKIND_FSTR) {
    return fortran_serde_fstr_to_cstr((const char *)dptr,
                                      (fortran_serde_u32_t)cap, out_str);
  }
  if (f->kind == FORTRAN_SERDE_FKIND_CSTR) {
    size_t n = 0u;
    const char *cs = (const char *)dptr;
    while (n < cap && cs[n] != '\0') {
      n++;
    }
    return fortran_serde_strndup(cs, n, out_str);
  }
  if (f->kind == FORTRAN_SERDE_FKIND_A1) {
    return fortran_serde_a1_to_cstr((const fortran_serde_i32_t *)dptr,
                                    (fortran_serde_u32_t)cap, out_str);
  }
  return fortran_serde_a4_to_cstr((const fortran_serde_i32_t *)dptr,
                                  (fortran_serde_u32_t)cap, out_str);
}

/**
 * @brief Validates `str_val` against an I-Regexp `pattern` via `cdd_json`.
 *
 * @param[in] pattern I-Regexp pattern string.
 * @param[in] str_val String value to test.
 * @return `FORTRAN_SERDE_OK`, `FORTRAN_SERDE_ERROR_VALIDATION_FAILED`, or OOM.
 */
static FORTRAN_SERDE_NO_DISCARD fortran_serde_error_t
fs_check_pattern(const char *pattern, const char *str_val) {
  JSON_Value *sch = NULL;
  JSON_Value *inst = NULL;
  cdd_c_error_t crc = cdd_json_value_init_object(&sch);
  fortran_serde_error_t rc = FORTRAN_SERDE_OK;
  fortran_serde_error_t d1;
  fortran_serde_error_t d2;

  if (crc == CDD_C_SUCCESS) {
    crc = cdd_json_object_set_string(sch->object_val, "type", "string");
  }
  if (crc == CDD_C_SUCCESS) {
    crc = cdd_json_object_set_string(sch->object_val, "pattern", pattern);
  }
  if (crc == CDD_C_SUCCESS) {
    crc = cdd_json_value_init_string(str_val, &inst);
  }
  if (crc != CDD_C_SUCCESS) {
    rc = fortran_serde_error_from_cdd((fortran_serde_i32_t)crc);
  } else if (cdd_json_schema_validate(sch, inst) != CDD_C_SUCCESS) {
    rc = FORTRAN_SERDE_ERROR_VALIDATION_FAILED;
  }
  d1 = fs_json_val_dtor(inst);
  d2 = fs_json_val_dtor(sch);
  return fortran_serde_error_keep(rc, fortran_serde_error_keep(d1, d2));
}

FORTRAN_SERDE_NO_DISCARD fortran_serde_error_t fs_validate_single_field(
    const struct fs_struct_meta *smeta, size_t field_idx0, const void *base_ptr,
    const struct fs_record_binding *rec, size_t row_idx) {
  const struct fs_field_meta *f = &smeta->fields[field_idx0];
  void *dptr = NULL;
  size_t cap = 0u;
  fortran_serde_i32_t *null_ptr = NULL;
  fortran_serde_i32_t *cnt_ptr = NULL;
  double num_v = 0.0;
  int is_num = 0;
  fortran_serde_error_t rc;

  rc = fs_resolve_field_ptrs(smeta, field_idx0, base_ptr, rec, row_idx, &dptr,
                             &cap, &null_ptr, &cnt_ptr);
  if (rc != FORTRAN_SERDE_OK) {
    return rc;
  }
  if (null_ptr && *null_ptr != 0) {
    return f->is_nullable ? FORTRAN_SERDE_OK
                          : FORTRAN_SERDE_ERROR_VALIDATION_FAILED;
  }
  switch (f->kind) {
  case FORTRAN_SERDE_FKIND_I8:
    num_v = (double)(*(const fortran_serde_i8_t *)dptr);
    is_num = 1;
    break;
  case FORTRAN_SERDE_FKIND_I16:
    num_v = (double)(*(const fortran_serde_i16_t *)dptr);
    is_num = 1;
    break;
  case FORTRAN_SERDE_FKIND_I32:
    num_v = (double)(*(const fortran_serde_i32_t *)dptr);
    is_num = 1;
    break;
  case FORTRAN_SERDE_FKIND_I64:
    num_v = (double)(*(const fortran_serde_i64_t *)dptr);
    is_num = 1;
    break;
  case FORTRAN_SERDE_FKIND_F32:
    num_v = (double)(*(const float *)dptr);
    is_num = 1;
    break;
  case FORTRAN_SERDE_FKIND_F64:
    num_v = *(const double *)dptr;
    is_num = 1;
    break;
  case FORTRAN_SERDE_FKIND_FSTR:
  case FORTRAN_SERDE_FKIND_CSTR:
  case FORTRAN_SERDE_FKIND_A1:
  case FORTRAN_SERDE_FKIND_A4: {
    char *s = NULL;
    size_t slen;
    fortran_serde_error_t f_rc;
    rc = fs_extract_field_cstr(f, dptr, cap, &s);
    if (rc != FORTRAN_SERDE_OK) {
      return rc;
    }
    slen = strlen(s);
    if ((f->has_min_len && slen < f->min_len) ||
        (f->has_max_len && slen > f->max_len)) {
      rc = FORTRAN_SERDE_ERROR_VALIDATION_FAILED;
    } else if (f->pattern) {
      rc = fs_check_pattern(f->pattern, s);
    }
    f_rc = fortran_serde_free(s);
    return fortran_serde_error_keep(rc, f_rc);
  }
  case FORTRAN_SERDE_FKIND_VEC_I32:
  case FORTRAN_SERDE_FKIND_VEC_F64: {
    size_t n;
    size_t i;
    size_t j;
    if (cnt_ptr && (*cnt_ptr < 0 || (size_t)*cnt_ptr > cap)) {
      return FORTRAN_SERDE_ERROR_VALIDATION_FAILED;
    }
    n = cnt_ptr ? (size_t)(*cnt_ptr) : cap;
    if ((f->has_min_len && n < f->min_len) ||
        (f->has_max_len && n > f->max_len)) {
      return FORTRAN_SERDE_ERROR_VALIDATION_FAILED;
    }
    if (f->unique_items) {
      for (i = 0u; i < n; i++) {
        for (j = i + 1u; j < n; j++) {
          if (f->kind == FORTRAN_SERDE_FKIND_VEC_I32) {
            const fortran_serde_i32_t *vi = (const fortran_serde_i32_t *)dptr;
            if (vi[i] == vi[j]) {
              return FORTRAN_SERDE_ERROR_VALIDATION_FAILED;
            }
          } else {
            const double *vd = (const double *)dptr;
            if (vd[i] == vd[j]) {
              return FORTRAN_SERDE_ERROR_VALIDATION_FAILED;
            }
          }
        }
      }
    }
    return FORTRAN_SERDE_OK;
  }
  case FORTRAN_SERDE_FKIND_STRUCT: {
    struct fs_struct_meta *child_meta = NULL;
    rc = fs_get_struct_meta(f->ref_handle, &child_meta);
    if (rc != FORTRAN_SERDE_OK) {
      return rc;
    }
    if (rec) {
      fortran_serde_i32_t ch_rec = *(const fortran_serde_i32_t *)dptr;
      return fortran_serde_struct_validate(f->ref_handle, NULL, ch_rec);
    }
    return fortran_serde_struct_validate(f->ref_handle, dptr, 0);
  }
  default:
    break;
  }
  if (is_num) {
    if (f->has_min &&
        (f->excl_min ? (num_v <= f->min_val) : (num_v < f->min_val))) {
      return FORTRAN_SERDE_ERROR_VALIDATION_FAILED;
    }
    if (f->has_max &&
        (f->excl_max ? (num_v >= f->max_val) : (num_v > f->max_val))) {
      return FORTRAN_SERDE_ERROR_VALIDATION_FAILED;
    }
  }
  return FORTRAN_SERDE_OK;
}

/**
 * @brief Evaluates `skip_serializing_if` predicate for a resolved field.
 *
 * @param[in] f Field descriptor.
 * @param[in] dptr Field memory address.
 * @param[in] cap Capacity/size.
 * @param[in] null_ptr Optional null flag pointer.
 * @param[in] cnt_ptr Optional count pointer.
 * @param[out] out_skip Receives `1` if field should be omitted, else `0`.
 * @return `FORTRAN_SERDE_OK` or error code.
 */
static FORTRAN_SERDE_NO_DISCARD fortran_serde_error_t
fs_should_skip_field(const struct fs_field_meta *f, const void *dptr,
                     size_t cap, const fortran_serde_i32_t *null_ptr,
                     const fortran_serde_i32_t *cnt_ptr, int *out_skip) {
  *out_skip = 0;
  if (f->skip_ser) {
    *out_skip = 1;
    return FORTRAN_SERDE_OK;
  }
  if (f->skip_if == FORTRAN_SERDE_SKIP_IF_NULL) {
    *out_skip = (null_ptr && *null_ptr != 0) ? 1 : 0;
    return FORTRAN_SERDE_OK;
  }
  if (f->skip_if == FORTRAN_SERDE_SKIP_IF_EMPTY) {
    if (null_ptr && *null_ptr != 0) {
      *out_skip = 1;
      return FORTRAN_SERDE_OK;
    }
    if (f->kind == FORTRAN_SERDE_FKIND_VEC_I32 ||
        f->kind == FORTRAN_SERDE_FKIND_VEC_F64) {
      size_t n = cnt_ptr ? (size_t)(*cnt_ptr > 0 ? *cnt_ptr : 0) : cap;
      *out_skip = (n == 0u) ? 1 : 0;
      return FORTRAN_SERDE_OK;
    }
    if (f->kind == FORTRAN_SERDE_FKIND_FSTR ||
        f->kind == FORTRAN_SERDE_FKIND_CSTR ||
        f->kind == FORTRAN_SERDE_FKIND_A1 ||
        f->kind == FORTRAN_SERDE_FKIND_A4) {
      char *s = NULL;
      fortran_serde_error_t rc = fs_extract_field_cstr(f, dptr, cap, &s);
      if (rc != FORTRAN_SERDE_OK) {
        return rc;
      }
      *out_skip = (s[0] == '\0') ? 1 : 0;
      return fortran_serde_free(s);
    }
  }
  if (f->skip_if == FORTRAN_SERDE_SKIP_IF_ZERO) {
    if (f->kind == FORTRAN_SERDE_FKIND_I8) {
      *out_skip = (*(const fortran_serde_i8_t *)dptr == 0) ? 1 : 0;
    } else if (f->kind == FORTRAN_SERDE_FKIND_I16) {
      *out_skip = (*(const fortran_serde_i16_t *)dptr == 0) ? 1 : 0;
    } else if (f->kind == FORTRAN_SERDE_FKIND_I32 ||
               f->kind == FORTRAN_SERDE_FKIND_ENUM) {
      *out_skip = (*(const fortran_serde_i32_t *)dptr == 0) ? 1 : 0;
    } else if (f->kind == FORTRAN_SERDE_FKIND_I64) {
      *out_skip = (*(const fortran_serde_i64_t *)dptr == 0) ? 1 : 0;
    } else if (f->kind == FORTRAN_SERDE_FKIND_F32) {
      *out_skip = (*(const float *)dptr == 0.0f) ? 1 : 0;
    } else if (f->kind == FORTRAN_SERDE_FKIND_F64) {
      *out_skip = (*(const double *)dptr == 0.0) ? 1 : 0;
    } else if (f->kind == FORTRAN_SERDE_FKIND_BOOL) {
      int b = (f->byte_size == 1u) ? (*(const unsigned char *)dptr != 0)
                                   : (*(const fortran_serde_i32_t *)dptr != 0);
      *out_skip = (b == 0) ? 1 : 0;
    }
  }
  return FORTRAN_SERDE_OK;
}

/**
 * @brief Converts a single resolved field value into a newly allocated
 * `JSON_Value *`.
 *
 * @param[in] f Field descriptor.
 * @param[in] rec Active parent record binding (or NULL if offset-based).
 * @param[in] dptr Resolved field address.
 * @param[in] cap Byte size / capacity.
 * @param[in] null_ptr Optional null flag pointer.
 * @param[in] cnt_ptr Optional array count pointer.
 * @param[out] out_val Receives newly allocated `JSON_Value *`.
 * @return `FORTRAN_SERDE_OK` or error code.
 */
static FORTRAN_SERDE_NO_DISCARD fortran_serde_error_t fs_field_to_jval(
    const struct fs_field_meta *f, const struct fs_record_binding *rec,
    const void *dptr, size_t cap, const fortran_serde_i32_t *null_ptr,
    const fortran_serde_i32_t *cnt_ptr, JSON_Value **out_val) {
  cdd_c_error_t crc = CDD_C_SUCCESS;
  fortran_serde_error_t rc = FORTRAN_SERDE_OK;

  if (null_ptr && *null_ptr != 0) {
    crc = cdd_json_value_init_null(out_val);
    return fortran_serde_error_from_cdd((fortran_serde_i32_t)crc);
  }
  switch (f->kind) {
  case FORTRAN_SERDE_FKIND_I8:
    crc = cdd_json_value_init_int64(
        (int64_t)(*(const fortran_serde_i8_t *)dptr), out_val);
    break;
  case FORTRAN_SERDE_FKIND_I16:
    crc = cdd_json_value_init_int64(
        (int64_t)(*(const fortran_serde_i16_t *)dptr), out_val);
    break;
  case FORTRAN_SERDE_FKIND_I32:
    crc = cdd_json_value_init_int64(
        (int64_t)(*(const fortran_serde_i32_t *)dptr), out_val);
    break;
  case FORTRAN_SERDE_FKIND_I64:
    crc = cdd_json_value_init_int64(
        (int64_t)(*(const fortran_serde_i64_t *)dptr), out_val);
    break;
  case FORTRAN_SERDE_FKIND_I128: {
    const fortran_serde_i128_t *v = (const fortran_serde_i128_t *)dptr;
    cdd_int128_t cv;
    cv.low = (uint64_t)v->low;
    cv.high = (int64_t)v->high;
    crc = cdd_json_value_init_int128(cv, out_val);
    break;
  }
  case FORTRAN_SERDE_FKIND_F32:
    crc = cdd_json_value_init_number((double)(*(const float *)dptr), out_val);
    break;
  case FORTRAN_SERDE_FKIND_F64:
    crc = cdd_json_value_init_number(*(const double *)dptr, out_val);
    break;
  case FORTRAN_SERDE_FKIND_BOOL: {
    int b = (f->byte_size == 1u) ? (*(const unsigned char *)dptr != 0)
                                 : (*(const fortran_serde_i32_t *)dptr != 0);
    crc = cdd_json_value_init_boolean(b, out_val);
    break;
  }
  case FORTRAN_SERDE_FKIND_FSTR:
  case FORTRAN_SERDE_FKIND_CSTR:
  case FORTRAN_SERDE_FKIND_A1:
  case FORTRAN_SERDE_FKIND_A4: {
    char *s = NULL;
    fortran_serde_error_t f_rc;
    rc = fs_extract_field_cstr(f, dptr, cap, &s);
    if (rc != FORTRAN_SERDE_OK) {
      return rc;
    }
    crc = cdd_json_value_init_string(s, out_val);
    f_rc = fortran_serde_free(s);
    return fortran_serde_error_keep(
        fortran_serde_error_from_cdd((fortran_serde_i32_t)crc), f_rc);
  }
  case FORTRAN_SERDE_FKIND_COMPLEX128: {
    fortran_serde_i32_t hv = 0;
    rc = fortran_serde_json_new_complex128(
        (const fortran_serde_complex128_t *)dptr, 0, &hv);
    if (rc != FORTRAN_SERDE_OK) {
      return rc;
    }
    return fortran_serde_json_detach_raw(hv, (void **)out_val);
  }
  case FORTRAN_SERDE_FKIND_DECIMAL: {
    char dbuf[48];
    rc = fs_decimal_to_cstr((const fortran_serde_decimal_t *)dptr, dbuf);
    if (rc != FORTRAN_SERDE_OK) {
      return rc;
    }
    crc = cdd_json_value_init_string(dbuf, out_val);
    break;
  }
  case FORTRAN_SERDE_FKIND_ENUM: {
    fortran_serde_i32_t hv = 0;
    rc = fortran_serde_enum_to_json_val(
        f->ref_handle, *(const fortran_serde_i32_t *)dptr, f->enum_as_int, &hv);
    if (rc != FORTRAN_SERDE_OK) {
      return rc;
    }
    return fortran_serde_json_detach_raw(hv, (void **)out_val);
  }
  case FORTRAN_SERDE_FKIND_STRUCT: {
    struct fs_struct_meta *child_meta = NULL;
    rc = fs_get_struct_meta(f->ref_handle, &child_meta);
    if (rec) {
      struct fs_record_binding *child_rec = NULL;
      rc = fortran_serde_error_keep(
          rc, fs_get_record_binding(*(const fortran_serde_i32_t *)dptr,
                                    &child_rec));
      return fortran_serde_error_keep(
          rc, fs_struct_row_to_jval(child_meta, NULL, child_rec, 0u, out_val));
    }
    return fortran_serde_error_keep(
        rc, fs_struct_row_to_jval(child_meta, dptr, NULL, 0u, out_val));
  }
  case FORTRAN_SERDE_FKIND_VEC_I32:
  default: {
    size_t n = cnt_ptr ? (size_t)(*cnt_ptr) : cap;
    size_t i;
    crc = cdd_json_value_init_array(out_val);
    for (i = 0u; i < n && crc == CDD_C_SUCCESS; i++) {
      if (f->kind == FORTRAN_SERDE_FKIND_VEC_I32) {
        crc = cdd_json_array_append_int64(
            (*out_val)->array_val,
            (int64_t)((const fortran_serde_i32_t *)dptr)[i]);
      } else {
        crc = cdd_json_array_append_number((*out_val)->array_val,
                                           ((const double *)dptr)[i]);
      }
    }
    if (crc != CDD_C_SUCCESS) {
      fortran_serde_error_t d_rc = fs_json_val_dtor(*out_val);
      *out_val = NULL;
      return fortran_serde_error_keep(
          fortran_serde_error_from_cdd((fortran_serde_i32_t)crc), d_rc);
    }
    break;
  }
  }
  return fortran_serde_error_from_cdd((fortran_serde_i32_t)crc);
}

FORTRAN_SERDE_NO_DISCARD fortran_serde_error_t
fs_struct_row_to_jval(const struct fs_struct_meta *smeta, const void *base_ptr,
                      const struct fs_record_binding *rec, size_t row_idx,
                      JSON_Value **out_jobj_val) {
  JSON_Value *root = NULL;
  JSON_Object *obj = NULL;
  size_t i;
  cdd_c_error_t crc;
  fortran_serde_error_t rc = FORTRAN_SERDE_OK;

  crc = cdd_json_value_init_object(&root);
  if (crc != CDD_C_SUCCESS) {
    return fortran_serde_error_from_cdd((fortran_serde_i32_t)crc);
  }
  obj = root->object_val;
  if (smeta->tag_field) {
    crc = cdd_json_object_set_string(obj, smeta->tag_field, smeta->name);
    if (crc != CDD_C_SUCCESS) {
      fortran_serde_error_t d_rc = fs_json_val_dtor(root);
      return fortran_serde_error_keep(
          fortran_serde_error_from_cdd((fortran_serde_i32_t)crc), d_rc);
    }
  }
  for (i = 0u; i < smeta->n_fields; i++) {
    const struct fs_field_meta *f = &smeta->fields[i];
    void *dptr = NULL;
    size_t cap = 0u;
    fortran_serde_i32_t *null_ptr = NULL;
    fortran_serde_i32_t *cnt_ptr = NULL;
    JSON_Value *fval = NULL;

    int do_skip = 0;

    rc = fs_resolve_field_ptrs(smeta, i, base_ptr, rec, row_idx, &dptr, &cap,
                               &null_ptr, &cnt_ptr);
    if (rc == FORTRAN_SERDE_OK) {
      rc = fs_should_skip_field(f, dptr, cap, null_ptr, cnt_ptr, &do_skip);
    }
    if (rc != FORTRAN_SERDE_OK) {
      break;
    }
    if (do_skip) {
      continue;
    }
    rc = fs_validate_single_field(smeta, i, base_ptr, rec, row_idx);
    if (rc != FORTRAN_SERDE_OK) {
      break;
    }
    rc = fs_field_to_jval(f, rec, dptr, cap, null_ptr, cnt_ptr, &fval);
    if (rc != FORTRAN_SERDE_OK) {
      break;
    }
    if (f->flatten && f->kind == FORTRAN_SERDE_FKIND_STRUCT) {
      if (fval->type == JSONObject) {
        JSON_Object *cobj = fval->object_val;
        size_t k;
        for (k = 0u; k < cobj->count && rc == FORTRAN_SERDE_OK; k++) {
          JSON_Value *cv_copy = NULL;
          if (cdd_json_value_deep_copy(cobj->values[k], &cv_copy) !=
              CDD_C_SUCCESS) {
            rc = FORTRAN_SERDE_ERROR_MEMORY;
          } else if (cdd_json_object_set_value(obj, cobj->names[k], cv_copy) !=
                     CDD_C_SUCCESS) {
            rc = fortran_serde_error_keep(FORTRAN_SERDE_ERROR_MEMORY,
                                          fs_json_val_dtor(cv_copy));
          }
        }
      }
      rc = fortran_serde_error_keep(rc, fs_json_val_dtor(fval));
    } else if (cdd_json_object_set_value(obj, f->ser_wire, fval) !=
               CDD_C_SUCCESS) {
      rc = fortran_serde_error_keep(FORTRAN_SERDE_ERROR_MEMORY,
                                    fs_json_val_dtor(fval));
    }
    if (rc != FORTRAN_SERDE_OK) {
      break;
    }
  }
  if (rc != FORTRAN_SERDE_OK) {
    fortran_serde_error_t d_rc = fs_json_val_dtor(root);
    return fortran_serde_error_keep(rc, d_rc);
  }
  *out_jobj_val = root;
  return FORTRAN_SERDE_OK;
}

/**
 * @brief Assigns a `JSON_Value *` into a resolved Fortran field memory slot.
 *
 * @param[in] f Field descriptor.
 * @param[in] rec Parent record binding (or NULL).
 * @param[in] jval Source `JSON_Value *`.
 * @param[in,out] dptr Resolved field address.
 * @param[in] cap Byte size or element capacity.
 * @param[out] null_ptr Optional null flag pointer.
 * @param[out] cnt_ptr Optional count pointer.
 * @return `FORTRAN_SERDE_OK` or error code.
 */
static FORTRAN_SERDE_NO_DISCARD fortran_serde_error_t fs_field_from_jval(
    const struct fs_field_meta *f, const struct fs_record_binding *rec,
    const JSON_Value *jval, void *dptr, size_t cap,
    fortran_serde_i32_t *null_ptr, fortran_serde_i32_t *cnt_ptr) {
  JSON_Value_Type jtype = json_value_get_type(jval);
  fortran_serde_error_t rc = FORTRAN_SERDE_OK;

  if (jtype == JSONNull) {
    if (!f->is_nullable) {
      return FORTRAN_SERDE_ERROR_TYPE_MISMATCH;
    }
    if (null_ptr) {
      *null_ptr = 1;
    }
    return FORTRAN_SERDE_OK;
  }
  if (null_ptr) {
    *null_ptr = 0;
  }
  switch (f->kind) {
  case FORTRAN_SERDE_FKIND_I8:
  case FORTRAN_SERDE_FKIND_I16:
  case FORTRAN_SERDE_FKIND_I32:
  case FORTRAN_SERDE_FKIND_I64: {
    int64_t iv = 0;
    if (jtype != JSONNumber) {
      return FORTRAN_SERDE_ERROR_TYPE_MISMATCH;
    }
    if (cdd_json_value_get_int64(jval, &iv) != CDD_C_SUCCESS) {
      return FORTRAN_SERDE_ERROR_OVERFLOW;
    }
    if (f->kind == FORTRAN_SERDE_FKIND_I8) {
      if (iv < -128 || iv > 127) {
        return FORTRAN_SERDE_ERROR_OVERFLOW;
      }
      *(fortran_serde_i8_t *)dptr = (fortran_serde_i8_t)iv;
    } else if (f->kind == FORTRAN_SERDE_FKIND_I16) {
      if (iv < -32768 || iv > 32767) {
        return FORTRAN_SERDE_ERROR_OVERFLOW;
      }
      *(fortran_serde_i16_t *)dptr = (fortran_serde_i16_t)iv;
    } else if (f->kind == FORTRAN_SERDE_FKIND_I32) {
      if (iv < -((int64_t)2147483647) - 1 || iv > (int64_t)2147483647) {
        return FORTRAN_SERDE_ERROR_OVERFLOW;
      }
      *(fortran_serde_i32_t *)dptr = (fortran_serde_i32_t)iv;
    } else {
      *(fortran_serde_i64_t *)dptr = (fortran_serde_i64_t)iv;
    }
    return FORTRAN_SERDE_OK;
  }
  case FORTRAN_SERDE_FKIND_I128: {
    cdd_int128_t cv;
    fortran_serde_i128_t *dst = (fortran_serde_i128_t *)dptr;
    if (jtype != JSONNumber) {
      return FORTRAN_SERDE_ERROR_TYPE_MISMATCH;
    }
    if (cdd_json_value_get_int128(jval, &cv) != CDD_C_SUCCESS) {
      return FORTRAN_SERDE_ERROR_OVERFLOW;
    }
    dst->low = (fortran_serde_u64_t)cv.low;
    dst->high = (fortran_serde_i64_t)cv.high;
    return FORTRAN_SERDE_OK;
  }
  case FORTRAN_SERDE_FKIND_F32:
  case FORTRAN_SERDE_FKIND_F64: {
    double dv = 0.0;
    if (cdd_json_value_get_number(jval, &dv) != CDD_C_SUCCESS) {
      return FORTRAN_SERDE_ERROR_TYPE_MISMATCH;
    }
    if (f->kind == FORTRAN_SERDE_FKIND_F32) {
      *(float *)dptr = (float)dv;
    } else {
      *(double *)dptr = dv;
    }
    return FORTRAN_SERDE_OK;
  }
  case FORTRAN_SERDE_FKIND_BOOL: {
    int b = 0;
    if (cdd_json_value_get_boolean(jval, &b) != CDD_C_SUCCESS) {
      return FORTRAN_SERDE_ERROR_TYPE_MISMATCH;
    }
    if (f->byte_size == 1u) {
      *(unsigned char *)dptr = (unsigned char)(b != 0 ? 1u : 0u);
    } else {
      *(fortran_serde_i32_t *)dptr = (fortran_serde_i32_t)(b != 0 ? 1 : 0);
    }
    return FORTRAN_SERDE_OK;
  }
  case FORTRAN_SERDE_FKIND_FSTR:
  case FORTRAN_SERDE_FKIND_CSTR:
  case FORTRAN_SERDE_FKIND_A1:
  case FORTRAN_SERDE_FKIND_A4: {
    const char *s;
    size_t slen;
    if (jtype != JSONString) {
      return FORTRAN_SERDE_ERROR_TYPE_MISMATCH;
    }
    s = jval->string_val;
    slen = jval->string_len;
    if (f->kind == FORTRAN_SERDE_FKIND_FSTR) {
      return fortran_serde_bytes_to_fstr(s, (fortran_serde_u32_t)slen,
                                         (char *)dptr, (fortran_serde_u32_t)cap,
                                         NULL);
    }
    if (f->kind == FORTRAN_SERDE_FKIND_CSTR) {
      if (slen + 1u > cap) {
        return FORTRAN_SERDE_ERROR_TRUNCATION;
      }
      memcpy(dptr, s, slen);
      ((char *)dptr)[slen] = '\0';
      return FORTRAN_SERDE_OK;
    }
    if (f->kind == FORTRAN_SERDE_FKIND_A1) {
      return fortran_serde_cstr_to_a1(s, (fortran_serde_i32_t *)dptr,
                                      (fortran_serde_u32_t)cap, NULL);
    }
    return fortran_serde_cstr_to_a4(s, (fortran_serde_i32_t *)dptr,
                                    (fortran_serde_u32_t)cap, NULL);
  }
  case FORTRAN_SERDE_FKIND_COMPLEX128: {
    fortran_serde_i32_t hb = 0;
    fortran_serde_error_t rel_rc;
    rc = fortran_serde_json_borrow_raw(jval, &hb);
    if (rc != FORTRAN_SERDE_OK) {
      return rc;
    }
    rc = fortran_serde_json_get_complex128(hb,
                                           (fortran_serde_complex128_t *)dptr);
    rel_rc = fortran_serde_json_free(hb);
    return fortran_serde_error_keep(rc, rel_rc);
  }
  case FORTRAN_SERDE_FKIND_DECIMAL: {
    char num_buf[64];
    if (jtype == JSONString) {
      return fs_decimal_from_cstr(jval->string_val,
                                  (fortran_serde_decimal_t *)dptr);
    }
    if (jtype == JSONNumber) {
      if (jval->raw_num_str) {
        return fs_decimal_from_cstr(jval->raw_num_str,
                                    (fortran_serde_decimal_t *)dptr);
      }
      c89stringutils_snprintf(num_buf, sizeof(num_buf), "%.15g",
                              jval->number_val);
      return fs_decimal_from_cstr(num_buf, (fortran_serde_decimal_t *)dptr);
    }
    return FORTRAN_SERDE_ERROR_TYPE_MISMATCH;
  }
  case FORTRAN_SERDE_FKIND_ENUM: {
    fortran_serde_i32_t hb = 0;
    fortran_serde_error_t rel_rc;
    rc = fortran_serde_json_borrow_raw(jval, &hb);
    if (rc != FORTRAN_SERDE_OK) {
      return rc;
    }
    rc = fortran_serde_enum_from_json_val(f->ref_handle, hb, 1,
                                          (fortran_serde_i32_t *)dptr);
    rel_rc = fortran_serde_json_free(hb);
    return fortran_serde_error_keep(rc, rel_rc);
  }
  case FORTRAN_SERDE_FKIND_STRUCT: {
    struct fs_struct_meta *child_meta = NULL;
    JSON_Object *cobj = NULL;
    if (cdd_json_value_get_object(jval, &cobj) != CDD_C_SUCCESS) {
      return FORTRAN_SERDE_ERROR_TYPE_MISMATCH;
    }
    rc = fs_get_struct_meta(f->ref_handle, &child_meta);
    if (rc != FORTRAN_SERDE_OK) {
      return rc;
    }
    if (rec) {
      struct fs_record_binding *child_rec = NULL;
      rc =
          fs_get_record_binding(*(const fortran_serde_i32_t *)dptr, &child_rec);
      if (rc != FORTRAN_SERDE_OK) {
        return rc;
      }
      return fs_struct_row_from_jobj(child_meta, cobj, NULL, child_rec, 0u);
    }
    return fs_struct_row_from_jobj(child_meta, cobj, dptr, NULL, 0u);
  }
  case FORTRAN_SERDE_FKIND_VEC_I32:
  default: {
    JSON_Array *arr = NULL;
    size_t n;
    size_t i;
    if (cdd_json_value_get_array(jval, &arr) != CDD_C_SUCCESS) {
      return FORTRAN_SERDE_ERROR_TYPE_MISMATCH;
    }
    n = arr->count;
    if (n > cap) {
      return FORTRAN_SERDE_ERROR_BUFFER_TOO_SMALL;
    }
    for (i = 0u; i < n; i++) {
      if (f->kind == FORTRAN_SERDE_FKIND_VEC_I32) {
        int64_t iv = 0;
        if (cdd_json_array_get_int64(arr, i, &iv) != CDD_C_SUCCESS) {
          return FORTRAN_SERDE_ERROR_TYPE_MISMATCH;
        }
        ((fortran_serde_i32_t *)dptr)[i] = (fortran_serde_i32_t)iv;
      } else {
        double dv = 0.0;
        if (cdd_json_array_get_number(arr, i, &dv) != CDD_C_SUCCESS) {
          return FORTRAN_SERDE_ERROR_TYPE_MISMATCH;
        }
        ((double *)dptr)[i] = dv;
      }
    }
    if (cnt_ptr) {
      *cnt_ptr = (fortran_serde_i32_t)n;
    }
    return FORTRAN_SERDE_OK;
  }
  }
}

/**
 * @brief Checks if `key` matches any field inside a flattened child struct.
 *
 * @param[in] smeta Parent struct metadata.
 * @param[in] key Candidate JSON key.
 * @return `FORTRAN_SERDE_OK` if matched by a flattened child field, else
 * `FORTRAN_SERDE_ERROR_NOT_FOUND`.
 */
static FORTRAN_SERDE_NO_DISCARD fortran_serde_error_t
fs_key_in_flattened_children(const struct fs_struct_meta *smeta,
                             const char *key) {
  size_t i;
  for (i = 0u; i < smeta->n_fields; i++) {
    const struct fs_field_meta *f = &smeta->fields[i];
    if (f->flatten && f->kind == FORTRAN_SERDE_FKIND_STRUCT) {
      struct fs_struct_meta *cm = NULL;
      size_t dummy = 0u;
      if (fs_get_struct_meta(f->ref_handle, &cm) == FORTRAN_SERDE_OK &&
          fs_find_field_by_wire(cm, key, 0, &dummy) == FORTRAN_SERDE_OK) {
        return FORTRAN_SERDE_OK;
      }
    }
  }
  return FORTRAN_SERDE_ERROR_NOT_FOUND;
}

FORTRAN_SERDE_NO_DISCARD fortran_serde_error_t fs_struct_row_from_jobj(
    const struct fs_struct_meta *smeta, const JSON_Object *jobj, void *out_base,
    const struct fs_record_binding *rec, size_t row_idx) {
  size_t obj_cnt = 0u;
  size_t k;
  size_t i;
  fortran_serde_error_t rc;

  if (cdd_json_object_get_count(jobj, &obj_cnt) != CDD_C_SUCCESS) {
    return FORTRAN_SERDE_ERROR_TYPE_MISMATCH;
  }
  if (smeta->deny_unknown) {
    for (k = 0u; k < obj_cnt; k++) {
      const char *kname = jobj->names[k];
      size_t fidx = 0u;
      if (smeta->tag_field && strcmp(kname, smeta->tag_field) == 0) {
        continue;
      }
      if (fs_find_field_by_wire(smeta, kname, 0, &fidx) != FORTRAN_SERDE_OK &&
          fs_key_in_flattened_children(smeta, kname) != FORTRAN_SERDE_OK) {
        return FORTRAN_SERDE_ERROR_MISSING_REQUIRED_FIELD;
      }
    }
  }
  for (i = 0u; i < smeta->n_fields; i++) {
    const struct fs_field_meta *f = &smeta->fields[i];
    void *dptr = NULL;
    size_t cap = 0u;
    fortran_serde_i32_t *null_ptr = NULL;
    fortran_serde_i32_t *cnt_ptr = NULL;
    JSON_Value *matched_val = NULL;
    size_t a;

    if (f->skip_de) {
      continue;
    }
    rc = fs_resolve_field_ptrs(smeta, i, out_base, rec, row_idx, &dptr, &cap,
                               &null_ptr, &cnt_ptr);
    if (rc != FORTRAN_SERDE_OK) {
      return rc;
    }
    if (f->flatten && f->kind == FORTRAN_SERDE_FKIND_STRUCT) {
      struct fs_struct_meta *cm = NULL;
      int saved_deny;
      rc = fs_get_struct_meta(f->ref_handle, &cm);
      if (rc != FORTRAN_SERDE_OK) {
        return rc;
      }
      saved_deny = cm->deny_unknown;
      cm->deny_unknown = 0;
      if (rec) {
        struct fs_record_binding *crec = NULL;
        rc = fs_get_record_binding(*(const fortran_serde_i32_t *)dptr, &crec);
        if (rc == FORTRAN_SERDE_OK) {
          rc = fs_struct_row_from_jobj(cm, jobj, NULL, crec, 0u);
        }
      } else {
        rc = fs_struct_row_from_jobj(cm, jobj, dptr, NULL, 0u);
      }
      cm->deny_unknown = saved_deny;
      if (rc != FORTRAN_SERDE_OK) {
        return rc;
      }
      continue;
    }
    if (cdd_json_object_get_value(jobj, f->de_wire, &matched_val) !=
            CDD_C_SUCCESS &&
        cdd_json_object_get_value(jobj, f->ser_wire, &matched_val) !=
            CDD_C_SUCCESS) {
      for (a = 0u; a < f->n_aliases; a++) {
        if (cdd_json_object_get_value(jobj, f->aliases[a], &matched_val) ==
            CDD_C_SUCCESS) {
          break;
        }
      }
    }
    if (matched_val) {
      rc =
          fs_field_from_jval(f, rec, matched_val, dptr, cap, null_ptr, cnt_ptr);
      if (rc != FORTRAN_SERDE_OK) {
        return rc;
      }
    } else if (f->default_json) {
      JSON_Value *def_v = NULL;
      fortran_serde_error_t d_rc;
      if (cdd_json_parse_string(f->default_json, &def_v) != CDD_C_SUCCESS) {
        return FORTRAN_SERDE_ERROR_PARSE;
      }
      rc = fs_field_from_jval(f, rec, def_v, dptr, cap, null_ptr, cnt_ptr);
      d_rc = fs_json_val_dtor(def_v);
      rc = fortran_serde_error_keep(rc, d_rc);
      if (rc != FORTRAN_SERDE_OK) {
        return rc;
      }
    } else if (f->is_nullable && null_ptr) {
      *null_ptr = 1;
    } else if (f->required) {
      return FORTRAN_SERDE_ERROR_MISSING_REQUIRED_FIELD;
    }
    rc = fs_validate_single_field(smeta, i, out_base, rec, row_idx);
    if (rc != FORTRAN_SERDE_OK) {
      return rc;
    }
  }
  return FORTRAN_SERDE_OK;
}

FORTRAN_SERDE_EXPORT FORTRAN_SERDE_NO_DISCARD fortran_serde_error_t
fortran_serde_struct_validate(fortran_serde_i32_t hmeta, const void *base_ptr,
                              fortran_serde_i32_t hrec) {
  struct fs_struct_meta *smeta = NULL;
  struct fs_record_binding *rec = NULL;
  size_t i;
  fortran_serde_error_t rc = fs_get_struct_meta(hmeta, &smeta);
  if (rc != FORTRAN_SERDE_OK) {
    return rc;
  }
  if (hrec > 0) {
    rc = fs_get_record_binding(hrec, &rec);
    if (rc != FORTRAN_SERDE_OK) {
      return rc;
    }
  } else if (!base_ptr) {
    return FORTRAN_SERDE_ERROR_NULL_POINTER;
  }
  for (i = 0u; i < smeta->n_fields; i++) {
    if (!smeta->fields[i].skip_ser || !smeta->fields[i].skip_de) {
      rc = fs_validate_single_field(smeta, i, base_ptr, rec, 0u);
      if (rc != FORTRAN_SERDE_OK) {
        return rc;
      }
    }
  }
  return FORTRAN_SERDE_OK;
}

FORTRAN_SERDE_EXPORT FORTRAN_SERDE_NO_DISCARD fortran_serde_error_t
fortran_serde_struct_to_json_val(fortran_serde_i32_t hmeta,
                                 const void *base_ptr, fortran_serde_i32_t hrec,
                                 fortran_serde_i32_t *out_hval) {
  struct fs_struct_meta *smeta = NULL;
  struct fs_record_binding *rec = NULL;
  JSON_Value *jval = NULL;
  fortran_serde_error_t rc;
  if (!out_hval) {
    return FORTRAN_SERDE_ERROR_NULL_POINTER;
  }
  *out_hval = 0;
  rc = fs_get_struct_meta(hmeta, &smeta);
  if (rc != FORTRAN_SERDE_OK) {
    return rc;
  }
  if (hrec > 0) {
    rc = fs_get_record_binding(hrec, &rec);
    if (rc != FORTRAN_SERDE_OK) {
      return rc;
    }
  } else if (!base_ptr) {
    return FORTRAN_SERDE_ERROR_NULL_POINTER;
  }
  rc = fs_struct_row_to_jval(smeta, base_ptr, rec, 0u, &jval);
  if (rc != FORTRAN_SERDE_OK) {
    return rc;
  }
  return fs_wrap_owned_json(jval, out_hval);
}

FORTRAN_SERDE_EXPORT FORTRAN_SERDE_NO_DISCARD fortran_serde_error_t
fortran_serde_struct_to_json_str(fortran_serde_i32_t hmeta,
                                 const void *base_ptr, fortran_serde_i32_t hrec,
                                 fortran_serde_i32_t mode, char *out_fstr,
                                 fortran_serde_u32_t fcap,
                                 fortran_serde_u32_t *out_len) {
  fortran_serde_i32_t hv = 0;
  fortran_serde_error_t rc =
      fortran_serde_struct_to_json_val(hmeta, base_ptr, hrec, &hv);
  fortran_serde_error_t rel_rc;
  if (rc != FORTRAN_SERDE_OK) {
    return rc;
  }
  rc = fortran_serde_json_serialize(hv, mode, out_fstr, fcap, out_len);
  rel_rc = fortran_serde_json_free(hv);
  return fortran_serde_error_keep(rc, rel_rc);
}

FORTRAN_SERDE_EXPORT FORTRAN_SERDE_NO_DISCARD fortran_serde_error_t
fortran_serde_struct_from_json_val(fortran_serde_i32_t hmeta,
                                   fortran_serde_i32_t hval, void *out_base,
                                   fortran_serde_i32_t hrec) {
  struct fs_struct_meta *smeta = NULL;
  struct fs_record_binding *rec = NULL;
  JSON_Value *jval = NULL;
  JSON_Object *jobj = NULL;
  fortran_serde_error_t rc = fs_get_struct_meta(hmeta, &smeta);
  if (rc == FORTRAN_SERDE_OK) {
    rc = fs_get_json_val(hval, &jval);
  }
  if (rc != FORTRAN_SERDE_OK) {
    return rc;
  }
  if (hrec > 0) {
    rc = fs_get_record_binding(hrec, &rec);
    if (rc != FORTRAN_SERDE_OK) {
      return rc;
    }
  } else if (!out_base) {
    return FORTRAN_SERDE_ERROR_NULL_POINTER;
  }
  if (cdd_json_value_get_object(jval, &jobj) != CDD_C_SUCCESS) {
    return FORTRAN_SERDE_ERROR_TYPE_MISMATCH;
  }
  return fs_struct_row_from_jobj(smeta, jobj, out_base, rec, 0u);
}

FORTRAN_SERDE_EXPORT FORTRAN_SERDE_NO_DISCARD fortran_serde_error_t
fortran_serde_struct_from_json_str(fortran_serde_i32_t hmeta,
                                   const char *json_str,
                                   fortran_serde_u32_t json_len, void *out_base,
                                   fortran_serde_i32_t hrec) {
  fortran_serde_i32_t hv = 0;
  fortran_serde_error_t rc =
      fortran_serde_json_parse_str(json_str, json_len, &hv);
  fortran_serde_error_t rel_rc;
  if (rc != FORTRAN_SERDE_OK) {
    return rc;
  }
  rc = fortran_serde_struct_from_json_val(hmeta, hv, out_base, hrec);
  rel_rc = fortran_serde_json_free(hv);
  return fortran_serde_error_keep(rc, rel_rc);
}

FORTRAN_SERDE_EXPORT FORTRAN_SERDE_NO_DISCARD fortran_serde_error_t
fortran_serde_struct_array_to_json(fortran_serde_i32_t hmeta,
                                   const void *aos_base,
                                   fortran_serde_u32_t elem_stride,
                                   fortran_serde_i32_t hrec_soa,
                                   fortran_serde_i32_t count,
                                   fortran_serde_i32_t *out_harr) {
  struct fs_struct_meta *smeta = NULL;
  struct fs_record_binding *rec = NULL;
  JSON_Value *root = NULL;
  JSON_Array *arr = NULL;
  size_t stride;
  fortran_serde_i32_t r;
  cdd_c_error_t crc;
  fortran_serde_error_t rc = FORTRAN_SERDE_OK;

  if (!out_harr) {
    return FORTRAN_SERDE_ERROR_NULL_POINTER;
  }
  *out_harr = 0;
  if (count < 0) {
    return FORTRAN_SERDE_ERROR_INVALID_ARGUMENT;
  }
  rc = fs_get_struct_meta(hmeta, &smeta);
  if (rc != FORTRAN_SERDE_OK) {
    return rc;
  }
  stride = (elem_stride > 0u) ? (size_t)elem_stride : smeta->byte_size;
  if (hrec_soa > 0) {
    rc = fs_get_record_binding(hrec_soa, &rec);
    if (rc != FORTRAN_SERDE_OK) {
      return rc;
    }
  } else if (count > 0 && (!aos_base || stride == 0u)) {
    return FORTRAN_SERDE_ERROR_NULL_POINTER;
  }
  crc = cdd_json_value_init_array(&root);
  if (crc != CDD_C_SUCCESS) {
    return fortran_serde_error_from_cdd((fortran_serde_i32_t)crc);
  }
  arr = root->array_val;
  for (r = 0; r < count; r++) {
    JSON_Value *row_val = NULL;
    const void *elem_ptr =
        rec ? NULL
            : (const void *)((const char *)aos_base + (size_t)r * stride);
    rc = fs_struct_row_to_jval(smeta, elem_ptr, rec, (size_t)r, &row_val);
    if (rc != FORTRAN_SERDE_OK) {
      break;
    }
    if (cdd_json_array_append_value(arr, row_val) != CDD_C_SUCCESS) {
      rc = fortran_serde_error_keep(FORTRAN_SERDE_ERROR_MEMORY,
                                    fs_json_val_dtor(row_val));
      break;
    }
  }
  if (rc != FORTRAN_SERDE_OK) {
    fortran_serde_error_t d_rc = fs_json_val_dtor(root);
    return fortran_serde_error_keep(rc, d_rc);
  }
  return fs_wrap_owned_json(root, out_harr);
}

FORTRAN_SERDE_EXPORT FORTRAN_SERDE_NO_DISCARD fortran_serde_error_t
fortran_serde_struct_array_from_json(
    fortran_serde_i32_t hmeta, fortran_serde_i32_t harr, void *out_aos_base,
    fortran_serde_u32_t elem_stride, fortran_serde_i32_t hrec_soa,
    fortran_serde_i32_t max_elems, fortran_serde_i32_t *out_count) {
  struct fs_struct_meta *smeta = NULL;
  struct fs_record_binding *rec = NULL;
  JSON_Value *jval = NULL;
  JSON_Array *arr = NULL;
  size_t n = 0u;
  size_t stride;
  size_t r;
  fortran_serde_error_t rc;

  if (!out_count) {
    return FORTRAN_SERDE_ERROR_NULL_POINTER;
  }
  *out_count = 0;
  if (max_elems < 0) {
    return FORTRAN_SERDE_ERROR_INVALID_ARGUMENT;
  }
  rc = fs_get_struct_meta(hmeta, &smeta);
  if (rc == FORTRAN_SERDE_OK) {
    rc = fs_get_json_val(harr, &jval);
  }
  if (rc != FORTRAN_SERDE_OK) {
    return rc;
  }
  stride = (elem_stride > 0u) ? (size_t)elem_stride : smeta->byte_size;
  if (hrec_soa > 0) {
    rc = fs_get_record_binding(hrec_soa, &rec);
    if (rc != FORTRAN_SERDE_OK) {
      return rc;
    }
  } else if (max_elems > 0 && (!out_aos_base || stride == 0u)) {
    return FORTRAN_SERDE_ERROR_NULL_POINTER;
  }
  if (cdd_json_value_get_array(jval, &arr) != CDD_C_SUCCESS) {
    return FORTRAN_SERDE_ERROR_TYPE_MISMATCH;
  }
  n = arr->count;
  if (n > (size_t)max_elems) {
    *out_count = (fortran_serde_i32_t)n;
    return FORTRAN_SERDE_ERROR_ROW_COUNT_EXCEEDED;
  }
  for (r = 0u; r < n; r++) {
    JSON_Object *robj = NULL;
    void *elem_ptr = rec ? NULL : (void *)((char *)out_aos_base + r * stride);
    if (cdd_json_array_get_object(arr, r, &robj) != CDD_C_SUCCESS) {
      return FORTRAN_SERDE_ERROR_TYPE_MISMATCH;
    }
    rc = fs_struct_row_from_jobj(smeta, robj, elem_ptr, rec, r);
    if (rc != FORTRAN_SERDE_OK) {
      return rc;
    }
  }
  *out_count = (fortran_serde_i32_t)n;
  return FORTRAN_SERDE_OK;
}
