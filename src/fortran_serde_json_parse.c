/**
 * @file fortran_serde_json_parse.c
 * @brief Pillar 1 — JSON parsing (strict, diagnostics, comments, options,
 * file), incremental push parser, and NDJSON / JSON Lines implementation.
 */

/* clang-format off */
#include "fortran_serde_internal.h"
#include <string.h>
/* clang-format on */

/**
 * @brief Destructor freeing an owned `struct cdd_json_push_parser *`.
 *
 * @param[in] ptr Push parser pointer to clean up and free.
 * @return `FORTRAN_SERDE_OK`.
 */
static FORTRAN_SERDE_NO_DISCARD fortran_serde_error_t
fs_push_parser_dtor(void *ptr) {
  struct cdd_json_push_parser *pp = (struct cdd_json_push_parser *)ptr;
  cdd_c_error_t cdd_rc = cdd_json_push_parser_free(pp);
  fortran_serde_error_t free_rc = fortran_serde_free(pp);
  return fortran_serde_error_keep(
      fortran_serde_error_from_cdd((fortran_serde_i32_t)cdd_rc), free_rc);
}

FORTRAN_SERDE_NO_DISCARD fortran_serde_error_t fs_json_val_dtor(void *ptr) {
  cdd_c_error_t cdd_rc = cdd_json_value_free((JSON_Value *)ptr);
  return fortran_serde_error_from_cdd((fortran_serde_i32_t)cdd_rc);
}

FORTRAN_SERDE_NO_DISCARD fortran_serde_error_t
fs_wrap_owned_json(JSON_Value *val, fortran_serde_i32_t *out_hval) {
  fortran_serde_error_t rc;
  if (!val || !out_hval) {
    if (val) {
      fortran_serde_error_t d_rc = fs_json_val_dtor(val);
      return fortran_serde_error_keep(FORTRAN_SERDE_ERROR_NULL_POINTER, d_rc);
    }
    return FORTRAN_SERDE_ERROR_NULL_POINTER;
  }
  rc = fortran_serde_handle_register(val, FORTRAN_SERDE_HTAG_JSON_VAL, 1,
                                     fs_json_val_dtor, out_hval);
  if (rc != FORTRAN_SERDE_OK) {
    fortran_serde_error_t d_rc = fs_json_val_dtor(val);
    return fortran_serde_error_keep(rc, d_rc);
  }
  return FORTRAN_SERDE_OK;
}

FORTRAN_SERDE_NO_DISCARD fortran_serde_error_t
fs_get_json_val(fortran_serde_i32_t hval, JSON_Value **out_val) {
  void *raw = NULL;
  fortran_serde_error_t rc =
      fortran_serde_handle_resolve(hval, FORTRAN_SERDE_HTAG_JSON_VAL, &raw);
  if (rc != FORTRAN_SERDE_OK) {
    return rc;
  }
  *out_val = (JSON_Value *)raw;
  return FORTRAN_SERDE_OK;
}

FORTRAN_SERDE_EXPORT FORTRAN_SERDE_NO_DISCARD fortran_serde_error_t
fortran_serde_json_parse_str(const char *json_str, fortran_serde_u32_t json_len,
                             fortran_serde_i32_t *out_hval) {
  char *cstr = NULL;
  JSON_Value *val = NULL;
  fortran_serde_error_t rc;
  fortran_serde_error_t free_rc;
  cdd_c_error_t cdd_rc;

  if (!out_hval) {
    return FORTRAN_SERDE_ERROR_NULL_POINTER;
  }
  *out_hval = 0;
  rc = fortran_serde_fstr_to_cstr(json_str, json_len, &cstr);
  if (rc != FORTRAN_SERDE_OK) {
    return rc;
  }
  cdd_rc = cdd_json_parse_string(cstr, &val);
  free_rc = fortran_serde_free(cstr);
  if (cdd_rc != CDD_C_SUCCESS) {
    return fortran_serde_error_keep(
        fortran_serde_error_from_cdd((fortran_serde_i32_t)cdd_rc), free_rc);
  }
  return fortran_serde_error_keep(fs_wrap_owned_json(val, out_hval), free_rc);
}

FORTRAN_SERDE_EXPORT FORTRAN_SERDE_NO_DISCARD fortran_serde_error_t
fortran_serde_json_parse_buf(const char *buf, fortran_serde_u32_t len,
                             fortran_serde_i32_t *out_hval) {
  JSON_Value *val = NULL;
  cdd_c_error_t cdd_rc;
  if (!out_hval || !buf) {
    return FORTRAN_SERDE_ERROR_NULL_POINTER;
  }
  *out_hval = 0;
  cdd_rc = cdd_json_parse_buffer(buf, (size_t)len, &val);
  if (cdd_rc != CDD_C_SUCCESS) {
    return fortran_serde_error_from_cdd((fortran_serde_i32_t)cdd_rc);
  }
  return fs_wrap_owned_json(val, out_hval);
}

FORTRAN_SERDE_EXPORT FORTRAN_SERDE_NO_DISCARD fortran_serde_error_t
fortran_serde_json_parse_ex(const char *json_str, fortran_serde_u32_t json_len,
                            fortran_serde_i32_t *out_hval,
                            fortran_serde_json_parse_err_t *out_err) {
  char *cstr = NULL;
  JSON_Value *val = NULL;
  struct cdd_json_parse_error perr;
  fortran_serde_error_t rc;
  fortran_serde_error_t free_rc;
  cdd_c_error_t cdd_rc;

  if (!out_hval) {
    return FORTRAN_SERDE_ERROR_NULL_POINTER;
  }
  *out_hval = 0;
  memset(&perr, 0, sizeof(perr));
  rc = fortran_serde_fstr_to_cstr(json_str, json_len, &cstr);
  if (rc != FORTRAN_SERDE_OK) {
    return rc;
  }
  cdd_rc = cdd_json_parse_string_ex(cstr, &val, &perr);
  free_rc = fortran_serde_free(cstr);
  if (out_err) {
    out_err->line = (fortran_serde_i64_t)perr.line;
    out_err->column = (fortran_serde_i64_t)perr.column;
    out_err->byte_offset = (fortran_serde_i64_t)perr.byte_offset;
  }
  if (cdd_rc != CDD_C_SUCCESS) {
    return fortran_serde_error_keep(
        fortran_serde_error_from_cdd((fortran_serde_i32_t)cdd_rc), free_rc);
  }
  return fortran_serde_error_keep(fs_wrap_owned_json(val, out_hval), free_rc);
}

FORTRAN_SERDE_EXPORT FORTRAN_SERDE_NO_DISCARD fortran_serde_error_t
fortran_serde_json_parse_with_comments(const char *json_str,
                                       fortran_serde_u32_t json_len,
                                       fortran_serde_i32_t *out_hval) {
  char *cstr = NULL;
  JSON_Value *val = NULL;
  fortran_serde_error_t rc;
  fortran_serde_error_t free_rc;
  cdd_c_error_t cdd_rc;

  if (!out_hval) {
    return FORTRAN_SERDE_ERROR_NULL_POINTER;
  }
  *out_hval = 0;
  rc = fortran_serde_fstr_to_cstr(json_str, json_len, &cstr);
  if (rc != FORTRAN_SERDE_OK) {
    return rc;
  }
  cdd_rc = cdd_json_parse_string_with_comments(cstr, &val);
  free_rc = fortran_serde_free(cstr);
  if (cdd_rc != CDD_C_SUCCESS) {
    return fortran_serde_error_keep(
        fortran_serde_error_from_cdd((fortran_serde_i32_t)cdd_rc), free_rc);
  }
  return fortran_serde_error_keep(fs_wrap_owned_json(val, out_hval), free_rc);
}

FORTRAN_SERDE_EXPORT FORTRAN_SERDE_NO_DISCARD fortran_serde_error_t
fortran_serde_json_parse_with_opts(const char *json_str,
                                   fortran_serde_u32_t json_len,
                                   const fortran_serde_json_parse_opts_t *opts,
                                   fortran_serde_i32_t *out_hval) {
  char *cstr = NULL;
  JSON_Value *val = NULL;
  struct cdd_json_parse_options copts;
  const struct cdd_json_parse_options *copts_ptr = NULL;
  fortran_serde_error_t rc;
  fortran_serde_error_t free_rc;
  cdd_c_error_t cdd_rc;

  if (!out_hval) {
    return FORTRAN_SERDE_ERROR_NULL_POINTER;
  }
  *out_hval = 0;
  if (opts) {
    if (opts->max_depth < 0) {
      return FORTRAN_SERDE_ERROR_INVALID_ARGUMENT;
    }
    copts.allow_comments = (int)opts->allow_comments;
    copts.allow_trailing_commas = (int)opts->allow_trailing_commas;
    copts.reject_duplicate_keys = (int)opts->reject_duplicate_keys;
    copts.max_depth = (size_t)opts->max_depth;
    copts_ptr = &copts;
  }
  rc = fortran_serde_fstr_to_cstr(json_str, json_len, &cstr);
  if (rc != FORTRAN_SERDE_OK) {
    return rc;
  }
  cdd_rc = cdd_json_parse_string_with_options(cstr, copts_ptr, &val);
  free_rc = fortran_serde_free(cstr);
  if (cdd_rc != CDD_C_SUCCESS) {
    return fortran_serde_error_keep(
        fortran_serde_error_from_cdd((fortran_serde_i32_t)cdd_rc), free_rc);
  }
  return fortran_serde_error_keep(fs_wrap_owned_json(val, out_hval), free_rc);
}

FORTRAN_SERDE_EXPORT FORTRAN_SERDE_NO_DISCARD fortran_serde_error_t
fortran_serde_json_parse_file(const char *path_str,
                              fortran_serde_u32_t path_len,
                              fortran_serde_i32_t *out_hval) {
  char *cpath = NULL;
  JSON_Value *val = NULL;
  fortran_serde_error_t rc;
  fortran_serde_error_t free_rc;
  cdd_c_error_t cdd_rc;

  if (!out_hval) {
    return FORTRAN_SERDE_ERROR_NULL_POINTER;
  }
  *out_hval = 0;
  rc = fortran_serde_fstr_to_cstr(path_str, path_len, &cpath);
  if (rc != FORTRAN_SERDE_OK) {
    return rc;
  }
  cdd_rc = cdd_json_parse_file(cpath, &val);
  free_rc = fortran_serde_free(cpath);
  if (cdd_rc != CDD_C_SUCCESS) {
    return fortran_serde_error_keep(
        fortran_serde_error_from_cdd((fortran_serde_i32_t)cdd_rc), free_rc);
  }
  return fortran_serde_error_keep(fs_wrap_owned_json(val, out_hval), free_rc);
}

FORTRAN_SERDE_EXPORT FORTRAN_SERDE_NO_DISCARD fortran_serde_error_t
fortran_serde_json_push_create(fortran_serde_i32_t *out_hpush) {
  void *raw = NULL;
  struct cdd_json_push_parser *pp = NULL;
  fortran_serde_error_t rc;
  cdd_c_error_t cdd_rc;

  if (!out_hpush) {
    return FORTRAN_SERDE_ERROR_NULL_POINTER;
  }
  *out_hpush = 0;
  rc = fortran_serde_calloc(1u, sizeof(*pp), &raw);
  if (rc != FORTRAN_SERDE_OK) {
    return rc;
  }
  pp = (struct cdd_json_push_parser *)raw;
  cdd_rc = cdd_json_push_parser_init(pp);
  rc = fortran_serde_error_keep(
      fortran_serde_error_from_cdd((fortran_serde_i32_t)cdd_rc),
      fortran_serde_handle_register(pp, FORTRAN_SERDE_HTAG_PUSH_PARSER, 1,
                                    fs_push_parser_dtor, out_hpush));
  if (rc != FORTRAN_SERDE_OK) {
    fortran_serde_error_t d_rc = fs_push_parser_dtor(pp);
    return fortran_serde_error_keep(rc, d_rc);
  }
  return FORTRAN_SERDE_OK;
}

FORTRAN_SERDE_EXPORT FORTRAN_SERDE_NO_DISCARD fortran_serde_error_t
fortran_serde_json_push_feed(fortran_serde_i32_t hpush, const char *chunk,
                             fortran_serde_u32_t chunk_len) {
  void *raw = NULL;
  struct cdd_json_push_parser *pp = NULL;
  fortran_serde_error_t rc;
  cdd_c_error_t cdd_rc;

  if (chunk_len > 0u && !chunk) {
    return FORTRAN_SERDE_ERROR_NULL_POINTER;
  }
  rc =
      fortran_serde_handle_resolve(hpush, FORTRAN_SERDE_HTAG_PUSH_PARSER, &raw);
  if (rc != FORTRAN_SERDE_OK) {
    return rc;
  }
  pp = (struct cdd_json_push_parser *)raw;
  cdd_rc = cdd_json_push_parser_feed(pp, chunk ? chunk : "", (size_t)chunk_len);
  return fortran_serde_error_from_cdd((fortran_serde_i32_t)cdd_rc);
}

FORTRAN_SERDE_EXPORT FORTRAN_SERDE_NO_DISCARD fortran_serde_error_t
fortran_serde_json_push_finish(fortran_serde_i32_t hpush,
                               fortran_serde_i32_t *out_hval) {
  void *raw = NULL;
  struct cdd_json_push_parser *pp = NULL;
  JSON_Value *val = NULL;
  fortran_serde_error_t rc;
  cdd_c_error_t cdd_rc;

  if (!out_hval) {
    return FORTRAN_SERDE_ERROR_NULL_POINTER;
  }
  *out_hval = 0;
  rc =
      fortran_serde_handle_resolve(hpush, FORTRAN_SERDE_HTAG_PUSH_PARSER, &raw);
  if (rc != FORTRAN_SERDE_OK) {
    return rc;
  }
  pp = (struct cdd_json_push_parser *)raw;
  cdd_rc = cdd_json_push_parser_finish(pp, &val);
  if (cdd_rc != CDD_C_SUCCESS) {
    return fortran_serde_error_from_cdd((fortran_serde_i32_t)cdd_rc);
  }
  return fs_wrap_owned_json(val, out_hval);
}

FORTRAN_SERDE_EXPORT FORTRAN_SERDE_NO_DISCARD fortran_serde_error_t
fortran_serde_json_push_destroy(fortran_serde_i32_t hpush) {
  void *raw = NULL;
  fortran_serde_error_t rc =
      fortran_serde_handle_resolve(hpush, FORTRAN_SERDE_HTAG_PUSH_PARSER, &raw);
  if (rc != FORTRAN_SERDE_OK) {
    return rc;
  }
  return fortran_serde_handle_release(hpush);
}

FORTRAN_SERDE_EXPORT FORTRAN_SERDE_NO_DISCARD fortran_serde_error_t
fortran_serde_ndjson_parse_line(const char *line_str,
                                fortran_serde_u32_t line_len,
                                fortran_serde_i32_t *out_hval) {
  char *cline = NULL;
  JSON_Value *val = NULL;
  fortran_serde_error_t rc;
  fortran_serde_error_t free_rc;
  cdd_c_error_t cdd_rc;

  if (!out_hval) {
    return FORTRAN_SERDE_ERROR_NULL_POINTER;
  }
  *out_hval = 0;
  rc = fortran_serde_fstr_to_cstr(line_str, line_len, &cline);
  if (rc != FORTRAN_SERDE_OK) {
    return rc;
  }
  cdd_rc = cdd_json_ndjson_parse_line(cline, &val);
  free_rc = fortran_serde_free(cline);
  if (cdd_rc != CDD_C_SUCCESS) {
    return fortran_serde_error_keep(
        fortran_serde_error_from_cdd((fortran_serde_i32_t)cdd_rc), free_rc);
  }
  return fortran_serde_error_keep(fs_wrap_owned_json(val, out_hval), free_rc);
}

FORTRAN_SERDE_EXPORT FORTRAN_SERDE_NO_DISCARD fortran_serde_error_t
fortran_serde_ndjson_parse_str(const char *ndjson_str,
                               fortran_serde_u32_t ndjson_len,
                               fortran_serde_i32_t *out_harr_val) {
  char *cstr = NULL;
  JSON_Value *val = NULL;
  fortran_serde_error_t rc;
  fortran_serde_error_t free_rc;
  cdd_c_error_t cdd_rc;

  if (!out_harr_val) {
    return FORTRAN_SERDE_ERROR_NULL_POINTER;
  }
  *out_harr_val = 0;
  rc = fortran_serde_fstr_to_cstr(ndjson_str, ndjson_len, &cstr);
  if (rc != FORTRAN_SERDE_OK) {
    return rc;
  }
  cdd_rc = cdd_json_ndjson_parse_string(cstr, &val);
  free_rc = fortran_serde_free(cstr);
  if (cdd_rc != CDD_C_SUCCESS) {
    return fortran_serde_error_keep(
        fortran_serde_error_from_cdd((fortran_serde_i32_t)cdd_rc), free_rc);
  }
  return fortran_serde_error_keep(fs_wrap_owned_json(val, out_harr_val),
                                  free_rc);
}

FORTRAN_SERDE_EXPORT FORTRAN_SERDE_NO_DISCARD fortran_serde_error_t
fortran_serde_ndjson_serialize_arr(fortran_serde_i32_t harr_val, char *out_fstr,
                                   fortran_serde_u32_t fcap,
                                   fortran_serde_u32_t *out_len) {
  JSON_Value *val = NULL;
  JSON_Array *arr = NULL;
  char *ndjson = NULL;
  fortran_serde_error_t rc;
  fortran_serde_error_t free_rc;
  cdd_c_error_t cdd_rc;

  rc = fs_get_json_val(harr_val, &val);
  if (rc != FORTRAN_SERDE_OK) {
    return rc;
  }
  if (cdd_json_value_get_array(val, &arr) != CDD_C_SUCCESS) {
    return FORTRAN_SERDE_ERROR_TYPE_MISMATCH;
  }
  cdd_rc = cdd_json_ndjson_serialize_array(arr, &ndjson);
  if (cdd_rc != CDD_C_SUCCESS) {
    return fortran_serde_error_from_cdd((fortran_serde_i32_t)cdd_rc);
  }
  rc = fortran_serde_cstr_to_fstr(ndjson, out_fstr, fcap, out_len);
  free_rc = fortran_serde_error_from_cdd(
      (fortran_serde_i32_t)cdd_json_free_serialized_string(ndjson));
  return fortran_serde_error_keep(rc, free_rc);
}
