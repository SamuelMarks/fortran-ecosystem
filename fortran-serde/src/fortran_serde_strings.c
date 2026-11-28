/**
 * @file fortran_serde_strings.c
 * @brief Implementation of Fortran CHARACTER, unpacked A1, packed A4 Hollerith,
 * and `../cdd-c` `CddSerdeCaseRule` identifier rewriting shims.
 */

/* clang-format off */
#include "fortran_serde_internal.h"
#include <string.h>
/* clang-format on */

FORTRAN_SERDE_EXPORT FORTRAN_SERDE_NO_DISCARD fortran_serde_error_t
fortran_serde_fstr_to_cstr(const char *fstr, fortran_serde_u32_t flen,
                           char **out_cstr) {
  fortran_serde_u32_t n = flen;
  if (!out_cstr || (flen > 0u && !fstr)) {
    return FORTRAN_SERDE_ERROR_NULL_POINTER;
  }
  while (n > 0u && fstr[n - 1u] == ' ') {
    n--;
  }
  return fortran_serde_strndup(fstr, (size_t)n, out_cstr);
}

FORTRAN_SERDE_EXPORT FORTRAN_SERDE_NO_DISCARD fortran_serde_error_t
fortran_serde_fstr_to_cstr_asis(const char *fstr, fortran_serde_u32_t flen,
                                char **out_cstr) {
  if (!out_cstr || (flen > 0u && !fstr)) {
    return FORTRAN_SERDE_ERROR_NULL_POINTER;
  }
  return fortran_serde_strndup(fstr, (size_t)flen, out_cstr);
}

FORTRAN_SERDE_EXPORT FORTRAN_SERDE_NO_DISCARD fortran_serde_error_t
fortran_serde_bytes_to_fstr(const char *src, fortran_serde_u32_t src_len,
                            char *out_fstr, fortran_serde_u32_t fcap,
                            fortran_serde_u32_t *out_len) {
  fortran_serde_u32_t copy_n;
  if ((src_len > 0u && !src) || (fcap > 0u && !out_fstr)) {
    return FORTRAN_SERDE_ERROR_NULL_POINTER;
  }
  if (out_len) {
    *out_len = src_len;
  }
  copy_n = (src_len < fcap) ? src_len : fcap;
  if (copy_n > 0u) {
    memcpy(out_fstr, src, (size_t)copy_n);
  }
  if (fcap > copy_n) {
    memset(out_fstr + copy_n, ' ', (size_t)(fcap - copy_n));
  }
  return (src_len > fcap) ? FORTRAN_SERDE_ERROR_TRUNCATION : FORTRAN_SERDE_OK;
}

FORTRAN_SERDE_EXPORT FORTRAN_SERDE_NO_DISCARD fortran_serde_error_t
fortran_serde_cstr_to_fstr(const char *cstr, char *out_fstr,
                           fortran_serde_u32_t fcap,
                           fortran_serde_u32_t *out_len) {
  const char *s = cstr ? cstr : "";
  size_t slen = strlen(s);
  return fortran_serde_bytes_to_fstr(s, (fortran_serde_u32_t)slen, out_fstr,
                                     fcap, out_len);
}

FORTRAN_SERDE_EXPORT FORTRAN_SERDE_NO_DISCARD fortran_serde_error_t
fortran_serde_a1_to_cstr(const fortran_serde_i32_t *a1_codes,
                         fortran_serde_u32_t count, char **out_cstr) {
  void *raw = NULL;
  char *buf = NULL;
  fortran_serde_u32_t i;
  fortran_serde_u32_t trim_n = count;
  fortran_serde_error_t rc;

  if (!out_cstr || (count > 0u && !a1_codes)) {
    return FORTRAN_SERDE_ERROR_NULL_POINTER;
  }
  for (i = 0u; i < count; i++) {
    if (a1_codes[i] < 0 || a1_codes[i] > 255) {
      *out_cstr = NULL;
      return FORTRAN_SERDE_ERROR_HOLLERITH_DECODE;
    }
  }
  while (trim_n > 0u &&
         (a1_codes[trim_n - 1u] == 32 || a1_codes[trim_n - 1u] == 0)) {
    trim_n--;
  }
  rc = fortran_serde_malloc((size_t)trim_n + 1u, &raw);
  if (rc != FORTRAN_SERDE_OK) {
    *out_cstr = NULL;
    return rc;
  }
  buf = (char *)raw;
  for (i = 0u; i < trim_n; i++) {
    buf[i] = (char)(unsigned char)a1_codes[i];
  }
  buf[trim_n] = '\0';
  *out_cstr = buf;
  return FORTRAN_SERDE_OK;
}

FORTRAN_SERDE_EXPORT FORTRAN_SERDE_NO_DISCARD fortran_serde_error_t
fortran_serde_cstr_to_a1(const char *cstr, fortran_serde_i32_t *out_a1,
                         fortran_serde_u32_t cap,
                         fortran_serde_u32_t *out_len) {
  const char *s = cstr ? cstr : "";
  fortran_serde_u32_t slen = (fortran_serde_u32_t)strlen(s);
  fortran_serde_u32_t copy_n = (slen < cap) ? slen : cap;
  fortran_serde_u32_t i;

  if (cap > 0u && !out_a1) {
    return FORTRAN_SERDE_ERROR_NULL_POINTER;
  }
  if (out_len) {
    *out_len = slen;
  }
  for (i = 0u; i < copy_n; i++) {
    out_a1[i] = (fortran_serde_i32_t)(unsigned char)s[i];
  }
  for (i = copy_n; i < cap; i++) {
    out_a1[i] = 32;
  }
  return (slen > cap) ? FORTRAN_SERDE_ERROR_TRUNCATION : FORTRAN_SERDE_OK;
}

FORTRAN_SERDE_EXPORT FORTRAN_SERDE_NO_DISCARD fortran_serde_error_t
fortran_serde_a4_to_cstr(const fortran_serde_i32_t *a4_words,
                         fortran_serde_u32_t byte_len, char **out_cstr) {
  const char *raw_bytes = (const char *)a4_words;
  fortran_serde_u32_t n = byte_len;
  if (!out_cstr || (byte_len > 0u && !a4_words)) {
    return FORTRAN_SERDE_ERROR_NULL_POINTER;
  }
  while (n > 0u && (raw_bytes[n - 1u] == ' ' || raw_bytes[n - 1u] == '\0')) {
    n--;
  }
  return fortran_serde_strndup(raw_bytes, (size_t)n, out_cstr);
}

FORTRAN_SERDE_EXPORT FORTRAN_SERDE_NO_DISCARD fortran_serde_error_t
fortran_serde_cstr_to_a4(const char *cstr, fortran_serde_i32_t *out_words,
                         fortran_serde_u32_t byte_cap,
                         fortran_serde_u32_t *out_len) {
  const char *s = cstr ? cstr : "";
  fortran_serde_u32_t slen = (fortran_serde_u32_t)strlen(s);
  fortran_serde_u32_t word_bytes = ((byte_cap + 3u) / 4u) * 4u;
  fortran_serde_u32_t copy_n = (slen < byte_cap) ? slen : byte_cap;
  char *dst = (char *)out_words;

  if (byte_cap > 0u && !out_words) {
    return FORTRAN_SERDE_ERROR_NULL_POINTER;
  }
  if (out_len) {
    *out_len = slen;
  }
  if (word_bytes > 0u) {
    memset(dst, ' ', (size_t)word_bytes);
  }
  if (copy_n > 0u) {
    memcpy(dst, s, (size_t)copy_n);
  }
  return (slen > byte_cap) ? FORTRAN_SERDE_ERROR_TRUNCATION : FORTRAN_SERDE_OK;
}

FORTRAN_SERDE_EXPORT FORTRAN_SERDE_NO_DISCARD fortran_serde_error_t
fortran_serde_parse_case_rule(const char *rule_str,
                              fortran_serde_u32_t rule_len,
                              fortran_serde_case_rule_t *out_rule) {
  char *cstr = NULL;
  enum CddSerdeCaseRule cdd_rule = CDD_SERDE_CASE_NONE;
  fortran_serde_error_t rc;
  cdd_c_error_t cdd_rc;
  fortran_serde_error_t free_rc;

  if (!out_rule) {
    return FORTRAN_SERDE_ERROR_NULL_POINTER;
  }
  rc = fortran_serde_fstr_to_cstr(rule_str, rule_len, &cstr);
  if (rc != FORTRAN_SERDE_OK) {
    return rc;
  }
  cdd_rc = cdd_serde_parse_case_rule(cstr, &cdd_rule);
  free_rc = fortran_serde_free(cstr);
  if (cdd_rc != CDD_C_SUCCESS) {
    return fortran_serde_error_keep(
        fortran_serde_error_from_cdd((fortran_serde_i32_t)cdd_rc), free_rc);
  }
  *out_rule = (fortran_serde_case_rule_t)cdd_rule;
  return free_rc;
}

FORTRAN_SERDE_EXPORT FORTRAN_SERDE_NO_DISCARD fortran_serde_error_t
fortran_serde_case_rule_name(fortran_serde_case_rule_t rule, char *out_fstr,
                             fortran_serde_u32_t fcap,
                             fortran_serde_u32_t *out_len) {
  const char *canon = NULL;
  cdd_c_error_t cdd_rc;
  if ((int)rule < (int)FORTRAN_SERDE_CASE_NONE ||
      (int)rule > (int)FORTRAN_SERDE_CASE_TRAINCASE) {
    return FORTRAN_SERDE_ERROR_INVALID_ARGUMENT;
  }
  cdd_rc = cdd_serde_case_rule_to_str((enum CddSerdeCaseRule)rule, &canon);
  return fortran_serde_error_keep(
      fortran_serde_error_from_cdd((fortran_serde_i32_t)cdd_rc),
      fortran_serde_cstr_to_fstr(canon, out_fstr, fcap, out_len));
}

FORTRAN_SERDE_EXPORT FORTRAN_SERDE_NO_DISCARD fortran_serde_error_t
fortran_serde_transform_case(const char *input, fortran_serde_u32_t input_len,
                             fortran_serde_case_rule_t rule, char *out_fstr,
                             fortran_serde_u32_t fcap,
                             fortran_serde_u32_t *out_len) {
  char *in_cstr = NULL;
  void *tmp_raw = NULL;
  char *tmp_buf = NULL;
  size_t tmp_cap;
  fortran_serde_error_t rc;
  fortran_serde_error_t free_rc;
  cdd_c_error_t cdd_rc;

  if ((int)rule < (int)FORTRAN_SERDE_CASE_NONE ||
      (int)rule > (int)FORTRAN_SERDE_CASE_TRAINCASE) {
    return FORTRAN_SERDE_ERROR_INVALID_ARGUMENT;
  }
  rc = fortran_serde_fstr_to_cstr(input, input_len, &in_cstr);
  if (rc != FORTRAN_SERDE_OK) {
    return rc;
  }
  tmp_cap = (size_t)input_len * 2u + 32u;
  rc = fortran_serde_malloc(tmp_cap, &tmp_raw);
  if (rc != FORTRAN_SERDE_OK) {
    free_rc = fortran_serde_free(in_cstr);
    return fortran_serde_error_keep(rc, free_rc);
  }
  tmp_buf = (char *)tmp_raw;
  cdd_rc = cdd_serde_transform_case(in_cstr, (enum CddSerdeCaseRule)rule,
                                    tmp_buf, tmp_cap);
  rc = fortran_serde_error_keep(
      fortran_serde_error_from_cdd((fortran_serde_i32_t)cdd_rc),
      fortran_serde_cstr_to_fstr(tmp_buf, out_fstr, fcap, out_len));
  free_rc = fortran_serde_error_keep(fortran_serde_free(tmp_buf),
                                     fortran_serde_free(in_cstr));
  return fortran_serde_error_keep(rc, free_rc);
}

FORTRAN_SERDE_EXPORT FORTRAN_SERDE_NO_DISCARD fortran_serde_error_t
fortran_serde_replace_str(const char *input, fortran_serde_u32_t input_len,
                          const char *from_pat, fortran_serde_u32_t from_len,
                          const char *to_pat, fortran_serde_u32_t to_len,
                          char *out_fstr, fortran_serde_u32_t fcap,
                          fortran_serde_u32_t *out_len) {
  char *s_in = NULL;
  char *s_from = NULL;
  char *s_to = NULL;
  void *tmp_raw = NULL;
  size_t tmp_cap;
  fortran_serde_error_t rc;
  fortran_serde_error_t c1;
  fortran_serde_error_t c2;
  fortran_serde_error_t c3;
  fortran_serde_error_t c4;
  cdd_c_error_t cdd_rc;

  rc = fortran_serde_fstr_to_cstr(input, input_len, &s_in);
  if (rc != FORTRAN_SERDE_OK) {
    return rc;
  }
  rc = fortran_serde_fstr_to_cstr_asis(from_pat, from_len, &s_from);
  if (rc != FORTRAN_SERDE_OK) {
    c1 = fortran_serde_free(s_in);
    return fortran_serde_error_keep(rc, c1);
  }
  rc = fortran_serde_fstr_to_cstr_asis(to_pat, to_len, &s_to);
  if (rc != FORTRAN_SERDE_OK) {
    c1 = fortran_serde_error_keep(fortran_serde_free(s_from),
                                  fortran_serde_free(s_in));
    return fortran_serde_error_keep(rc, c1);
  }
  tmp_cap = ((size_t)input_len + 1u) * ((size_t)to_len + 1u) + 32u;
  rc = fortran_serde_malloc(tmp_cap, &tmp_raw);
  if (rc == FORTRAN_SERDE_OK) {
    char *tmp_buf = (char *)tmp_raw;
    cdd_rc = cdd_serde_replace_str(s_in, s_from, s_to, tmp_buf, tmp_cap);
    rc = fortran_serde_error_keep(
        fortran_serde_error_from_cdd((fortran_serde_i32_t)cdd_rc),
        fortran_serde_cstr_to_fstr(tmp_buf, out_fstr, fcap, out_len));
  }
  c1 = fortran_serde_free(tmp_raw);
  c2 = fortran_serde_free(s_to);
  c3 = fortran_serde_free(s_from);
  c4 = fortran_serde_free(s_in);
  return fortran_serde_error_keep(
      rc,
      fortran_serde_error_keep(
          c1, fortran_serde_error_keep(c2, fortran_serde_error_keep(c3, c4))));
}
