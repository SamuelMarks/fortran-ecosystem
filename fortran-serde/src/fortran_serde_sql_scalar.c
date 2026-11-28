/**
 * @file fortran_serde_sql_scalar.c
 * @brief Pillar 4.1 — Scalar <-> SQL conversion, dialect literal escaping,
 * bound-parameter marshalling, single-cell query hydration with strict
 * narrowing/type checks, and Db2 EBCDIC `CHARACTER` transcoding.
 */

/* clang-format off */
#include "fortran_serde_sql_internal.h"
#include "c_orm_ebcdic.h"
#include <errno.h>
#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
/* clang-format on */

FORTRAN_SERDE_NO_DISCARD fortran_serde_error_t
fs_sb_put_sql_str(struct fs_sql_buf *sb, const char *s) {
  fortran_serde_error_t rc = fs_sb_puts(sb, "'");
  while (*s) {
    char ch[3];
    if (*s == '\'') {
      ch[0] = '\'';
      ch[1] = '\'';
      ch[2] = '\0';
    } else {
      ch[0] = *s;
      ch[1] = '\0';
    }
    rc = fortran_serde_error_keep(rc, fs_sb_puts(sb, ch));
    s++;
  }
  return fortran_serde_error_keep(rc, fs_sb_puts(sb, "'"));
}

/**
 * @brief Checks whether `s` is a valid base-10 signed integer lexeme and parses
 * it into `*out_i64`.
 *
 * @param[in] s Candidate C string.
 * @param[out] out_i64 Parsed 64-bit signed integer.
 * @return `FORTRAN_SERDE_OK`, `FORTRAN_SERDE_ERROR_OVERFLOW`, or
 * `FORTRAN_SERDE_ERROR_TYPE_MISMATCH`.
 */
static FORTRAN_SERDE_NO_DISCARD fortran_serde_error_t
fs_parse_strict_i64(const char *s, fortran_serde_i64_t *out_i64) {
  JSON_Value *jv = NULL;
  int64_t iv = 0;
  cdd_c_error_t crc;
  fortran_serde_error_t d_rc;
  const char *p = s;
  const char *num_start;

  if (*s == '\0') {
    return FORTRAN_SERDE_ERROR_TYPE_MISMATCH;
  }
  while (*p == ' ') {
    p++;
  }
  num_start = (*p == '+') ? (p + 1) : p;
  if (*p == '+' || *p == '-') {
    p++;
  }
  if (*p < '0' || *p > '9') {
    return FORTRAN_SERDE_ERROR_TYPE_MISMATCH;
  }
  while (*p >= '0' && *p <= '9') {
    p++;
  }
  while (*p == ' ') {
    p++;
  }
  if (*p != '\0') {
    return FORTRAN_SERDE_ERROR_TYPE_MISMATCH;
  }
  crc = cdd_json_parse_string(num_start, &jv);
  if (crc != CDD_C_SUCCESS) {
    return FORTRAN_SERDE_ERROR_TYPE_MISMATCH;
  }
  crc = cdd_json_value_get_int64(jv, &iv);
  d_rc = fs_json_val_dtor(jv);
  if (crc != CDD_C_SUCCESS) {
    return fortran_serde_error_keep(FORTRAN_SERDE_ERROR_OVERFLOW, d_rc);
  }
  *out_i64 = (fortran_serde_i64_t)iv;
  return d_rc;
}

/**
 * @brief Checks whether `s` is a valid floating-point lexeme and parses it into
 * `*out_f64`.
 *
 * @param[in] s Candidate C string.
 * @param[out] out_f64 Parsed `double` value.
 * @return `FORTRAN_SERDE_OK` or `FORTRAN_SERDE_ERROR_TYPE_MISMATCH`.
 */
static FORTRAN_SERDE_NO_DISCARD fortran_serde_error_t
fs_parse_strict_f64(const char *s, double *out_f64) {
  char *endp = NULL;
  double v;
  if (*s == '\0') {
    return FORTRAN_SERDE_ERROR_TYPE_MISMATCH;
  }
  errno = 0;
  v = strtod(s, &endp);
  if (endp == s) {
    return FORTRAN_SERDE_ERROR_TYPE_MISMATCH;
  }
  while (*endp == ' ') {
    endp++;
  }
  if (*endp != '\0') {
    return FORTRAN_SERDE_ERROR_TYPE_MISMATCH;
  }
  if (errno == ERANGE) {
    return FORTRAN_SERDE_ERROR_OVERFLOW;
  }
  *out_f64 = v;
  return FORTRAN_SERDE_OK;
}

FORTRAN_SERDE_EXPORT FORTRAN_SERDE_NO_DISCARD fortran_serde_error_t
fortran_serde_sql_scalar_to_sql(
    fortran_serde_sql_dialect_t dialect, fortran_serde_field_kind_t kind,
    const void *val_ptr, fortran_serde_u32_t byte_or_elem_size,
    fortran_serde_i32_t ref_henum, fortran_serde_i32_t enum_as_int,
    fortran_serde_i32_t is_null, fortran_serde_i32_t hparams, char *out_literal,
    fortran_serde_u32_t lit_cap, fortran_serde_u32_t *out_lit_len) {
  struct fs_sql_params *plist = NULL;
  struct fs_sql_buf sb;
  fs_sql_param_kind_t pkind = FS_SQLP_NULL;
  fortran_serde_i64_t iv = 0;
  double fv = 0.0;
  char *sv_heap = NULL;
  const char *sv_ptr = NULL;
  char num_buf[96];
  fortran_serde_error_t rc = FORTRAN_SERDE_OK;
  fortran_serde_error_t f1;
  fortran_serde_error_t f2;

  if ((int)dialect < 0 || (int)dialect > (int)FORTRAN_SERDE_DIALECT_ODBC) {
    return FORTRAN_SERDE_ERROR_INVALID_ARGUMENT;
  }
  if (hparams > 0) {
    rc = fs_get_sql_params(hparams, &plist);
    if (rc != FORTRAN_SERDE_OK) {
      return rc;
    }
  }
  if (!is_null && !val_ptr) {
    return FORTRAN_SERDE_ERROR_NULL_POINTER;
  }
  memset(&sb, 0, sizeof(sb));

  if (is_null) {
    pkind = FS_SQLP_NULL;
    rc = fs_sb_puts(&sb, "NULL");
  } else {
    switch (kind) {
    case FORTRAN_SERDE_FKIND_I8:
    case FORTRAN_SERDE_FKIND_I16:
    case FORTRAN_SERDE_FKIND_I32:
    case FORTRAN_SERDE_FKIND_I64: {
      JSON_Value *jv = NULL;
      char *raw_s = NULL;
      if (kind == FORTRAN_SERDE_FKIND_I8) {
        iv = (fortran_serde_i64_t)(*(const fortran_serde_i8_t *)val_ptr);
      } else if (kind == FORTRAN_SERDE_FKIND_I16) {
        iv = (fortran_serde_i64_t)(*(const fortran_serde_i16_t *)val_ptr);
      } else if (kind == FORTRAN_SERDE_FKIND_I32) {
        iv = (fortran_serde_i64_t)(*(const fortran_serde_i32_t *)val_ptr);
      } else {
        iv = *(const fortran_serde_i64_t *)val_ptr;
      }
      pkind = FS_SQLP_I64;
      if (cdd_json_value_init_int64((int64_t)iv, &jv) != CDD_C_SUCCESS ||
          cdd_json_serialize_to_string(jv, &raw_s) != CDD_C_SUCCESS) {
        rc = fortran_serde_error_keep(FORTRAN_SERDE_ERROR_MEMORY,
                                      fs_json_val_dtor(jv));
      } else {
        rc = fs_sb_puts(&sb, raw_s);
        rc = fortran_serde_error_keep(rc, fortran_serde_json_free_cstr(raw_s));
        rc = fortran_serde_error_keep(rc, fs_json_val_dtor(jv));
      }
      break;
    }
    case FORTRAN_SERDE_FKIND_I128: {
      const fortran_serde_i128_t *v128 = (const fortran_serde_i128_t *)val_ptr;
      cdd_int128_t cv;
      JSON_Value *jv = NULL;
      char *raw_s = NULL;
      cv.low = (uint64_t)v128->low;
      cv.high = (int64_t)v128->high;
      if (cdd_json_value_init_int128(cv, &jv) != CDD_C_SUCCESS ||
          cdd_json_serialize_to_string(jv, &raw_s) != CDD_C_SUCCESS) {
        rc = fortran_serde_error_keep(FORTRAN_SERDE_ERROR_MEMORY,
                                      fs_json_val_dtor(jv));
      } else {
        pkind = FS_SQLP_STR;
        rc = fortran_serde_strdup(raw_s, &sv_heap);
        sv_ptr = sv_heap;
        if (rc == FORTRAN_SERDE_OK) {
          rc = fs_sb_puts(&sb, raw_s);
        }
        rc = fortran_serde_error_keep(rc, fortran_serde_json_free_cstr(raw_s));
        rc = fortran_serde_error_keep(rc, fs_json_val_dtor(jv));
      }
      break;
    }
    case FORTRAN_SERDE_FKIND_F32:
    case FORTRAN_SERDE_FKIND_F64: {
      double diff;
      fv = (kind == FORTRAN_SERDE_FKIND_F32) ? (double)(*(const float *)val_ptr)
                                             : (*(const double *)val_ptr);
      diff = fv - fv;
      if (fv != fv || diff != 0.0) {
        rc = FORTRAN_SERDE_ERROR_OVERFLOW;
      } else {
        pkind = FS_SQLP_F64;
        c89stringutils_snprintf(num_buf, sizeof(num_buf), "%.15g", fv);
        rc = fs_sb_puts(&sb, num_buf);
      }
      break;
    }
    case FORTRAN_SERDE_FKIND_BOOL: {
      int b = (byte_or_elem_size == 1u)
                  ? (*(const unsigned char *)val_ptr != 0)
                  : (*(const fortran_serde_i32_t *)val_ptr != 0);
      pkind = FS_SQLP_I64;
      iv = b ? 1 : 0;
      rc = fs_sb_puts(&sb, (dialect == FORTRAN_SERDE_DIALECT_POSTGRES)
                               ? (b ? "TRUE" : "FALSE")
                               : (b ? "1" : "0"));
      break;
    }
    case FORTRAN_SERDE_FKIND_FSTR:
      rc = fortran_serde_fstr_to_cstr((const char *)val_ptr, byte_or_elem_size,
                                      &sv_heap);
      if (rc == FORTRAN_SERDE_OK) {
        pkind = FS_SQLP_STR;
        sv_ptr = sv_heap;
        rc = fs_sb_put_sql_str(&sb, sv_ptr);
      }
      break;
    case FORTRAN_SERDE_FKIND_CSTR: {
      size_t n = 0u;
      const char *cs = (const char *)val_ptr;
      while (n < (size_t)byte_or_elem_size && cs[n] != '\0') {
        n++;
      }
      rc = fortran_serde_strndup(cs, n, &sv_heap);
      if (rc == FORTRAN_SERDE_OK) {
        pkind = FS_SQLP_STR;
        sv_ptr = sv_heap;
        rc = fs_sb_put_sql_str(&sb, sv_ptr);
      }
      break;
    }
    case FORTRAN_SERDE_FKIND_A1:
      rc = fortran_serde_a1_to_cstr((const fortran_serde_i32_t *)val_ptr,
                                    byte_or_elem_size, &sv_heap);
      if (rc == FORTRAN_SERDE_OK) {
        pkind = FS_SQLP_STR;
        sv_ptr = sv_heap;
        rc = fs_sb_put_sql_str(&sb, sv_ptr);
      }
      break;
    case FORTRAN_SERDE_FKIND_A4:
      rc = fortran_serde_a4_to_cstr((const fortran_serde_i32_t *)val_ptr,
                                    byte_or_elem_size, &sv_heap);
      if (rc == FORTRAN_SERDE_OK) {
        pkind = FS_SQLP_STR;
        sv_ptr = sv_heap;
        rc = fs_sb_put_sql_str(&sb, sv_ptr);
      }
      break;
    case FORTRAN_SERDE_FKIND_COMPLEX128: {
      const fortran_serde_complex128_t *z =
          (const fortran_serde_complex128_t *)val_ptr;
      c89stringutils_snprintf(num_buf, sizeof(num_buf),
                              "{\"re\":%.15g,\"im\":%.15g}", z->re, z->im);
      pkind = FS_SQLP_STR;
      sv_ptr = num_buf;
      rc = fs_sb_put_sql_str(&sb, num_buf);
      break;
    }
    case FORTRAN_SERDE_FKIND_DECIMAL: {
      char dbuf[48];
      rc = fs_decimal_to_cstr((const fortran_serde_decimal_t *)val_ptr, dbuf);
      if (rc == FORTRAN_SERDE_OK) {
        strcpy(num_buf, dbuf);
        pkind = FS_SQLP_STR;
        sv_ptr = num_buf;
        rc = fs_sb_put_sql_str(&sb, num_buf);
      }
      break;
    }
    case FORTRAN_SERDE_FKIND_ENUM: {
      const char *wptr = NULL;
      fortran_serde_u32_t wlen = 0u;
      fortran_serde_i32_t ev = *(const fortran_serde_i32_t *)val_ptr;
      rc = fortran_serde_enum_to_str_ptr(ref_henum, ev, &wptr, &wlen);
      if (rc == FORTRAN_SERDE_OK) {
        if (enum_as_int != 0) {
          pkind = FS_SQLP_I64;
          iv = (fortran_serde_i64_t)ev;
          c89stringutils_snprintf(num_buf, sizeof(num_buf), "%ld", (long)ev);
          rc = fs_sb_puts(&sb, num_buf);
        } else {
          pkind = FS_SQLP_STR;
          sv_ptr = wptr;
          rc = fs_sb_put_sql_str(&sb, wptr);
        }
      }
      break;
    }
    default:
      rc = FORTRAN_SERDE_ERROR_INVALID_ARGUMENT;
      break;
    }
  }

  if (rc == FORTRAN_SERDE_OK && plist) {
    rc = fs_sql_params_push(plist, pkind, iv, fv, sv_ptr);
  }
  if (rc == FORTRAN_SERDE_OK && out_literal && lit_cap > 0u) {
    rc = fortran_serde_cstr_to_fstr(sb.data, out_literal, lit_cap, out_lit_len);
  } else if (rc == FORTRAN_SERDE_OK && out_lit_len) {
    *out_lit_len = (fortran_serde_u32_t)sb.len;
  }
  f1 = fortran_serde_free(sv_heap);
  f2 = fs_sb_free(&sb);
  return fortran_serde_error_keep(rc, fortran_serde_error_keep(f1, f2));
}

FORTRAN_SERDE_NO_DISCARD fortran_serde_error_t fs_sql_read_col_into_slot(
    c_orm_db_t *db, c_orm_query_t *q, int col_idx0,
    fortran_serde_field_kind_t kind, void *out_val_ptr,
    size_t byte_or_elem_size, fortran_serde_i32_t ref_henum, int is_nullable,
    fortran_serde_i32_t *out_is_null) {
  int is_n = 0;
  c_orm_error_t orc;
  orc = db->vtable->is_null(q, col_idx0, &is_n);
  if (orc != C_ORM_OK) {
    return fortran_serde_error_from_c_orm((fortran_serde_i32_t)orc);
  }
  if (out_is_null) {
    *out_is_null = is_n ? 1 : 0;
  }
  if (is_n) {
    return (is_nullable || out_is_null != NULL)
               ? FORTRAN_SERDE_OK
               : FORTRAN_SERDE_ERROR_TYPE_MISMATCH;
  }
  if (!out_val_ptr) {
    return FORTRAN_SERDE_ERROR_NULL_POINTER;
  }

  switch (kind) {
  case FORTRAN_SERDE_FKIND_I8:
  case FORTRAN_SERDE_FKIND_I16:
  case FORTRAN_SERDE_FKIND_I32:
  case FORTRAN_SERDE_FKIND_I64: {
    const char *sv = NULL;
    fortran_serde_i64_t iv = 0;
    if (db->vtable->get_string(q, col_idx0, &sv) == C_ORM_OK && sv) {
      fortran_serde_error_t prc = fs_parse_strict_i64(sv, &iv);
      if (prc != FORTRAN_SERDE_OK) {
        return prc;
      }
    } else {
      int64_t raw_i64 = 0;
      orc = db->vtable->get_int64(q, col_idx0, &raw_i64);
      if (orc != C_ORM_OK) {
        return fortran_serde_error_from_c_orm((fortran_serde_i32_t)orc);
      }
      iv = (fortran_serde_i64_t)raw_i64;
    }
    if (kind == FORTRAN_SERDE_FKIND_I8) {
      if (iv < -128 || iv > 127) {
        return FORTRAN_SERDE_ERROR_OVERFLOW;
      }
      *(fortran_serde_i8_t *)out_val_ptr = (fortran_serde_i8_t)iv;
    } else if (kind == FORTRAN_SERDE_FKIND_I16) {
      if (iv < -32768 || iv > 32767) {
        return FORTRAN_SERDE_ERROR_OVERFLOW;
      }
      *(fortran_serde_i16_t *)out_val_ptr = (fortran_serde_i16_t)iv;
    } else if (kind == FORTRAN_SERDE_FKIND_I32) {
      if (iv < (-2147483647 - 1) || iv > 2147483647) {
        return FORTRAN_SERDE_ERROR_OVERFLOW;
      }
      *(fortran_serde_i32_t *)out_val_ptr = (fortran_serde_i32_t)iv;
    } else {
      *(fortran_serde_i64_t *)out_val_ptr = iv;
    }
    return FORTRAN_SERDE_OK;
  }
  case FORTRAN_SERDE_FKIND_I128: {
    const char *sv = NULL;
    JSON_Value *jv = NULL;
    cdd_int128_t cv;
    fortran_serde_i128_t *dst = (fortran_serde_i128_t *)out_val_ptr;
    fortran_serde_error_t d_rc;
    orc = db->vtable->get_string(q, col_idx0, &sv);
    if (orc != C_ORM_OK || !sv) {
      return FORTRAN_SERDE_ERROR_TYPE_MISMATCH;
    }
    if (cdd_json_parse_string(sv, &jv) != CDD_C_SUCCESS) {
      return FORTRAN_SERDE_ERROR_TYPE_MISMATCH;
    }
    if (cdd_json_value_get_int128(jv, &cv) != CDD_C_SUCCESS) {
      d_rc = fs_json_val_dtor(jv);
      return fortran_serde_error_keep(FORTRAN_SERDE_ERROR_OVERFLOW, d_rc);
    }
    dst->low = (fortran_serde_u64_t)cv.low;
    dst->high = (fortran_serde_i64_t)cv.high;
    return fs_json_val_dtor(jv);
  }
  case FORTRAN_SERDE_FKIND_F32:
  case FORTRAN_SERDE_FKIND_F64: {
    const char *sv = NULL;
    double dv = 0.0;
    if (db->vtable->get_string(q, col_idx0, &sv) == C_ORM_OK && sv) {
      fortran_serde_error_t prc = fs_parse_strict_f64(sv, &dv);
      if (prc != FORTRAN_SERDE_OK) {
        return prc;
      }
    } else {
      orc = db->vtable->get_double(q, col_idx0, &dv);
      if (orc != C_ORM_OK) {
        return fortran_serde_error_from_c_orm((fortran_serde_i32_t)orc);
      }
    }
    if (kind == FORTRAN_SERDE_FKIND_F32) {
      *(float *)out_val_ptr = (float)dv;
    } else {
      *(double *)out_val_ptr = dv;
    }
    return FORTRAN_SERDE_OK;
  }
  case FORTRAN_SERDE_FKIND_BOOL: {
    const char *sv = NULL;
    int b = 0;
    if (db->vtable->get_string(q, col_idx0, &sv) == C_ORM_OK && sv) {
      if (fs_ci_equal(sv, "1") == FORTRAN_SERDE_OK ||
          fs_ci_equal(sv, "true") == FORTRAN_SERDE_OK ||
          fs_ci_equal(sv, "t") == FORTRAN_SERDE_OK) {
        b = 1;
      } else if (fs_ci_equal(sv, "0") == FORTRAN_SERDE_OK ||
                 fs_ci_equal(sv, "false") == FORTRAN_SERDE_OK ||
                 fs_ci_equal(sv, "f") == FORTRAN_SERDE_OK) {
        b = 0;
      } else {
        return FORTRAN_SERDE_ERROR_TYPE_MISMATCH;
      }
    } else {
      int64_t raw_i64 = 0;
      orc = db->vtable->get_int64(q, col_idx0, &raw_i64);
      if (orc != C_ORM_OK) {
        return fortran_serde_error_from_c_orm((fortran_serde_i32_t)orc);
      }
      b = (raw_i64 != 0) ? 1 : 0;
    }
    if (byte_or_elem_size == 1u) {
      *(unsigned char *)out_val_ptr = (unsigned char)b;
    } else {
      *(fortran_serde_i32_t *)out_val_ptr = b;
    }
    return FORTRAN_SERDE_OK;
  }
  case FORTRAN_SERDE_FKIND_FSTR:
  case FORTRAN_SERDE_FKIND_CSTR:
  case FORTRAN_SERDE_FKIND_A1:
  case FORTRAN_SERDE_FKIND_A4: {
    const char *sv = NULL;
    orc = db->vtable->get_string(q, col_idx0, &sv);
    if (orc != C_ORM_OK || !sv) {
      return FORTRAN_SERDE_ERROR_TYPE_MISMATCH;
    }
    if (kind == FORTRAN_SERDE_FKIND_FSTR) {
      return fortran_serde_cstr_to_fstr(sv, (char *)out_val_ptr,
                                        (fortran_serde_u32_t)byte_or_elem_size,
                                        NULL);
    }
    if (kind == FORTRAN_SERDE_FKIND_CSTR) {
      size_t slen = strlen(sv);
      if (byte_or_elem_size == 0u) {
        return FORTRAN_SERDE_ERROR_BUFFER_TOO_SMALL;
      }
      if (slen >= byte_or_elem_size) {
        memcpy(out_val_ptr, sv, byte_or_elem_size - 1u);
        ((char *)out_val_ptr)[byte_or_elem_size - 1u] = '\0';
        return FORTRAN_SERDE_ERROR_TRUNCATION;
      }
      memcpy(out_val_ptr, sv, slen + 1u);
      return FORTRAN_SERDE_OK;
    }
    if (kind == FORTRAN_SERDE_FKIND_A1) {
      return fortran_serde_cstr_to_a1(sv, (fortran_serde_i32_t *)out_val_ptr,
                                      (fortran_serde_u32_t)byte_or_elem_size,
                                      NULL);
    }
    return fortran_serde_cstr_to_a4(sv, (fortran_serde_i32_t *)out_val_ptr,
                                    (fortran_serde_u32_t)byte_or_elem_size,
                                    NULL);
  }
  case FORTRAN_SERDE_FKIND_COMPLEX128: {
    const char *sv = NULL;
    fortran_serde_i32_t hv = 0;
    fortran_serde_error_t rc;
    fortran_serde_error_t rel_rc;
    orc = db->vtable->get_string(q, col_idx0, &sv);
    if (orc != C_ORM_OK || !sv) {
      return FORTRAN_SERDE_ERROR_TYPE_MISMATCH;
    }
    rc = fortran_serde_json_parse_str(sv, (fortran_serde_u32_t)strlen(sv), &hv);
    if (rc != FORTRAN_SERDE_OK) {
      return rc;
    }
    rc = fortran_serde_json_get_complex128(
        hv, (fortran_serde_complex128_t *)out_val_ptr);
    rel_rc = fortran_serde_json_free(hv);
    return fortran_serde_error_keep(rc, rel_rc);
  }
  case FORTRAN_SERDE_FKIND_DECIMAL: {
    const char *sv = NULL;
    orc = db->vtable->get_string(q, col_idx0, &sv);
    if (orc != C_ORM_OK || !sv) {
      return FORTRAN_SERDE_ERROR_TYPE_MISMATCH;
    }
    return fs_decimal_from_cstr(sv, (fortran_serde_decimal_t *)out_val_ptr);
  }
  case FORTRAN_SERDE_FKIND_ENUM: {
    const char *sv = NULL;
    if (db->vtable->get_string(q, col_idx0, &sv) == C_ORM_OK && sv) {
      fortran_serde_i64_t maybe_i64 = 0;
      fortran_serde_error_t rc = fortran_serde_enum_from_str(
          ref_henum, sv, (fortran_serde_u32_t)strlen(sv),
          (fortran_serde_i32_t *)out_val_ptr);
      if (rc == FORTRAN_SERDE_OK) {
        return FORTRAN_SERDE_OK;
      }
      if (fs_parse_strict_i64(sv, &maybe_i64) == FORTRAN_SERDE_OK &&
          maybe_i64 >= (-2147483647 - 1) && maybe_i64 <= 2147483647) {
        const char *wptr = NULL;
        fortran_serde_u32_t wlen = 0u;
        fortran_serde_error_t vrc = fortran_serde_enum_to_str_ptr(
            ref_henum, (fortran_serde_i32_t)maybe_i64, &wptr, &wlen);
        if (vrc == FORTRAN_SERDE_OK) {
          *(fortran_serde_i32_t *)out_val_ptr = (fortran_serde_i32_t)maybe_i64;
          return FORTRAN_SERDE_OK;
        }
      }
      return rc;
    }
    return FORTRAN_SERDE_ERROR_TYPE_MISMATCH;
  }
  default:
    return FORTRAN_SERDE_ERROR_INVALID_ARGUMENT;
  }
}

FORTRAN_SERDE_EXPORT FORTRAN_SERDE_NO_DISCARD fortran_serde_error_t
fortran_serde_sql_query_scalar(
    void *db_ptr, const char *sql_str, fortran_serde_u32_t sql_len,
    fortran_serde_i32_t hparams, fortran_serde_i32_t col_idx,
    fortran_serde_field_kind_t kind, void *out_val_ptr,
    fortran_serde_u32_t byte_or_elem_size, fortran_serde_i32_t ref_henum,
    fortran_serde_i32_t *out_is_null) {
  c_orm_db_t *db = (c_orm_db_t *)db_ptr;
  char *csql = NULL;
  c_orm_query_t *q = NULL;
  int has_row = 0;
  int ncols = 0;
  fortran_serde_error_t rc;
  fortran_serde_error_t f_rc;
  c_orm_error_t orc;

  if (!db || !db->vtable || (!out_val_ptr && !out_is_null)) {
    return FORTRAN_SERDE_ERROR_NULL_POINTER;
  }
  if (col_idx < 1) {
    return FORTRAN_SERDE_ERROR_OUT_OF_RANGE;
  }
  rc = fortran_serde_fstr_to_cstr(sql_str, sql_len, &csql);
  if (rc != FORTRAN_SERDE_OK) {
    return rc;
  }
  orc = db->vtable->prepare(db, csql, &q);
  f_rc = fortran_serde_free(csql);
  if (orc != C_ORM_OK) {
    return fortran_serde_error_keep(
        fortran_serde_error_from_c_orm((fortran_serde_i32_t)orc), f_rc);
  }
  rc = fs_sql_bind_all_params(db, q, hparams);
  if (rc == FORTRAN_SERDE_OK) {
    orc = db->vtable->step(q, &has_row);
    if (orc != C_ORM_OK) {
      rc = fortran_serde_error_from_c_orm((fortran_serde_i32_t)orc);
    } else if (!has_row) {
      rc = FORTRAN_SERDE_ERROR_NOT_FOUND;
    } else if (db->vtable->get_column_count(q, &ncols) == C_ORM_OK &&
               col_idx > ncols) {
      rc = FORTRAN_SERDE_ERROR_COLUMN_MISMATCH;
    } else {
      rc = fs_sql_read_col_into_slot(db, q, (int)(col_idx - 1), kind,
                                     out_val_ptr, (size_t)byte_or_elem_size,
                                     ref_henum, 0, out_is_null);
    }
  }
  orc = db->vtable->finalize(q);
  return fortran_serde_error_keep(
      rc, fortran_serde_error_keep(
              fortran_serde_error_from_c_orm((fortran_serde_i32_t)orc), f_rc));
}

FORTRAN_SERDE_EXPORT FORTRAN_SERDE_NO_DISCARD fortran_serde_error_t
fortran_serde_sql_ebcdic_fstr_codec(fortran_serde_i32_t to_ebcdic,
                                    fortran_serde_u16_t ccsid, char *io_fstr,
                                    fortran_serde_u32_t fstr_len,
                                    unsigned char *io_ebcdic,
                                    fortran_serde_u32_t ebcdic_len) {
  c_orm_codepage_t cp = C_ORM_CP_IBM037;
  c_orm_error_t orc;
  if (!io_fstr || !io_ebcdic) {
    return FORTRAN_SERDE_ERROR_NULL_POINTER;
  }
  if (fstr_len == 0u || ebcdic_len == 0u) {
    return FORTRAN_SERDE_ERROR_INVALID_ARGUMENT;
  }
  orc = c_orm_codepage_from_ccsid((unsigned short)ccsid, &cp);
  if (orc != C_ORM_OK) {
    return fortran_serde_error_from_c_orm((fortran_serde_i32_t)orc);
  }
  if (to_ebcdic) {
    char *cstr = NULL;
    fortran_serde_error_t rc =
        fortran_serde_fstr_to_cstr(io_fstr, fstr_len, &cstr);
    fortran_serde_error_t f_rc;
    if (rc != FORTRAN_SERDE_OK) {
      return rc;
    }
    orc = c_orm_cobol_format_alpha(cstr, (size_t)ebcdic_len, cp, 0, 0,
                                   io_ebcdic, (size_t)ebcdic_len);
    f_rc = fortran_serde_free(cstr);
    return fortran_serde_error_keep(
        fortran_serde_error_from_c_orm((fortran_serde_i32_t)orc), f_rc);
  }
  {
    void *uraw = NULL;
    char *ubuf = NULL;
    size_t ucap = (size_t)ebcdic_len * 3u + 4u;
    size_t ulen = 0u;
    fortran_serde_error_t rc = fortran_serde_malloc(ucap, &uraw);
    fortran_serde_error_t f_rc;
    if (rc != FORTRAN_SERDE_OK) {
      return rc;
    }
    ubuf = (char *)uraw;
    orc = c_orm_cobol_extract_alpha(io_ebcdic, (size_t)ebcdic_len, cp, 1, ubuf,
                                    ucap, &ulen);
    if (orc != C_ORM_OK) {
      f_rc = fortran_serde_free(ubuf);
      return fortran_serde_error_keep(
          fortran_serde_error_from_c_orm((fortran_serde_i32_t)orc), f_rc);
    }
    rc = fortran_serde_cstr_to_fstr(ubuf, io_fstr, fstr_len, NULL);
    f_rc = fortran_serde_free(ubuf);
    return fortran_serde_error_keep(rc, f_rc);
  }
}
