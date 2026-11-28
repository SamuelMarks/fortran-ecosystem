/**
 * @file fortran_serde_strings.h
 * @brief Multi-era Fortran CHARACTER, unpacked A1 ASCII array, packed A4
 * Hollerith, and Serde case-rule identifier rewriting APIs.
 */

#ifndef FORTRAN_SERDE_STRINGS_H
/** @brief Header guard for fortran_serde_strings.h. */
#define FORTRAN_SERDE_STRINGS_H

/* clang-format off */
#include "fortran_serde_error.h"
/* clang-format on */

#ifdef __cplusplus
extern "C" {
#endif /* __cplusplus */

/**
 * @brief Serde identifier case transformation rules matching `CddSerdeCaseRule`
 * in `../cdd-c` (`0..9`).
 */
typedef enum fortran_serde_case_rule {
  /** @brief Preserve original identifier verbatim (`0`). */
  FORTRAN_SERDE_CASE_NONE = 0,
  /** @brief `lowercase` (`1`). */
  FORTRAN_SERDE_CASE_LOWERCASE = 1,
  /** @brief `UPPERCASE` (`2`). */
  FORTRAN_SERDE_CASE_UPPERCASE = 2,
  /** @brief `PascalCase` (`3`). */
  FORTRAN_SERDE_CASE_PASCALCASE = 3,
  /** @brief `camelCase` (`4`). */
  FORTRAN_SERDE_CASE_CAMELCASE = 4,
  /** @brief `snake_case` (`5`). */
  FORTRAN_SERDE_CASE_SNAKECASE = 5,
  /** @brief `SCREAMING_SNAKE_CASE` (`6`). */
  FORTRAN_SERDE_CASE_SCREAMING_SNAKECASE = 6,
  /** @brief `kebab-case` (`7`). */
  FORTRAN_SERDE_CASE_KEBABCASE = 7,
  /** @brief `SCREAMING-KEBAB-CASE` (`8`). */
  FORTRAN_SERDE_CASE_SCREAMING_KEBABCASE = 8,
  /** @brief `Train-Case` (`9`). */
  FORTRAN_SERDE_CASE_TRAINCASE = 9
} fortran_serde_case_rule_t;

/**
 * @brief Converts a blank-padded Fortran `CHARACTER` buffer into a newly
 * allocated NUL-terminated C string (stripping trailing `' '` spaces).
 *
 * @param[in] fstr Source Fortran character buffer (may be NULL if `flen == 0`).
 * @param[in] flen Length of `fstr` in bytes.
 * @param[out] out_cstr Receives heap-allocated NUL-terminated C string.
 * @return `FORTRAN_SERDE_OK`, `FORTRAN_SERDE_ERROR_NULL_POINTER`, or
 * `FORTRAN_SERDE_ERROR_MEMORY`.
 */
FORTRAN_SERDE_EXPORT FORTRAN_SERDE_NO_DISCARD fortran_serde_error_t
fortran_serde_fstr_to_cstr(const char *fstr, fortran_serde_u32_t flen,
                           char **out_cstr);

/**
 * @brief Converts a Fortran `CHARACTER` buffer into a newly allocated
 * NUL-terminated C string **without** stripping trailing spaces (`ASIS`).
 *
 * @param[in] fstr Source Fortran character buffer (may be NULL if `flen == 0`).
 * @param[in] flen Exact byte length to preserve.
 * @param[out] out_cstr Receives heap-allocated NUL-terminated C string.
 * @return `FORTRAN_SERDE_OK`, `FORTRAN_SERDE_ERROR_NULL_POINTER`, or
 * `FORTRAN_SERDE_ERROR_MEMORY`.
 */
FORTRAN_SERDE_EXPORT FORTRAN_SERDE_NO_DISCARD fortran_serde_error_t
fortran_serde_fstr_to_cstr_asis(const char *fstr, fortran_serde_u32_t flen,
                                char **out_cstr);

/**
 * @brief Copies `src_len` raw bytes (embedded-`NUL` safe) into a blank-padded
 * Fortran `CHARACTER` buffer.
 *
 * @param[in] src Source byte slice (`NULL` treated as empty when `src_len==0`).
 * @param[in] src_len Logical byte length of `src`.
 * @param[out] out_fstr Destination Fortran character buffer (may be NULL only
 * when `fcap == 0` and `src_len == 0` is queried via `out_len`).
 * @param[in] fcap Capacity of `out_fstr` in bytes.
 * @param[out] out_len Optional pointer receiving exact `src_len`.
 * @return `FORTRAN_SERDE_OK`, `FORTRAN_SERDE_ERROR_NULL_POINTER`, or
 * `FORTRAN_SERDE_ERROR_TRUNCATION` when `src_len > fcap`.
 */
FORTRAN_SERDE_EXPORT FORTRAN_SERDE_NO_DISCARD fortran_serde_error_t
fortran_serde_bytes_to_fstr(const char *src, fortran_serde_u32_t src_len,
                            char *out_fstr, fortran_serde_u32_t fcap,
                            fortran_serde_u32_t *out_len);

/**
 * @brief Copies a NUL-terminated C string into a blank-padded Fortran
 * `CHARACTER` buffer.
 *
 * @param[in] cstr Source NUL-terminated C string (`NULL` treated as `""`).
 * @param[out] out_fstr Destination Fortran character buffer.
 * @param[in] fcap Capacity of `out_fstr` in bytes.
 * @param[out] out_len Optional pointer receiving `strlen(cstr)`.
 * @return `FORTRAN_SERDE_OK`, `FORTRAN_SERDE_ERROR_NULL_POINTER`, or
 * `FORTRAN_SERDE_ERROR_TRUNCATION` when `strlen(cstr) > fcap`.
 */
FORTRAN_SERDE_EXPORT FORTRAN_SERDE_NO_DISCARD fortran_serde_error_t
fortran_serde_cstr_to_fstr(const char *cstr, char *out_fstr,
                           fortran_serde_u32_t fcap,
                           fortran_serde_u32_t *out_len);

/**
 * @brief Decodes an unpacked `A1` `INTEGER*4` ASCII character-code array
 * (`FORTRAN I` & `FORTRAN II`, `0..255` range-checked, trailing blanks trimmed)
 * into a NUL-terminated C string.
 *
 * @param[in] a1_codes Source `INTEGER*4` array (`1` ASCII code per element).
 * @param[in] count Number of integer elements in `a1_codes`.
 * @param[out] out_cstr Receives heap-allocated NUL-terminated C string.
 * @return `FORTRAN_SERDE_OK`, `FORTRAN_SERDE_ERROR_NULL_POINTER`,
 * `FORTRAN_SERDE_ERROR_HOLLERITH_DECODE`, or `FORTRAN_SERDE_ERROR_MEMORY`.
 */
FORTRAN_SERDE_EXPORT FORTRAN_SERDE_NO_DISCARD fortran_serde_error_t
fortran_serde_a1_to_cstr(const fortran_serde_i32_t *a1_codes,
                         fortran_serde_u32_t count, char **out_cstr);

/**
 * @brief Encodes a NUL-terminated C string into an unpacked `A1` `INTEGER*4`
 * ASCII array (blank-padded with `32` up to `cap`).
 *
 * @param[in] cstr Source NUL-terminated C string (`NULL` treated as `""`).
 * @param[out] out_a1 Destination `INTEGER*4` array.
 * @param[in] cap Element capacity of `out_a1`.
 * @param[out] out_len Optional pointer receiving logical string length.
 * @return `FORTRAN_SERDE_OK`, `FORTRAN_SERDE_ERROR_NULL_POINTER`, or
 * `FORTRAN_SERDE_ERROR_TRUNCATION` when `strlen(cstr) > cap`.
 */
FORTRAN_SERDE_EXPORT FORTRAN_SERDE_NO_DISCARD fortran_serde_error_t
fortran_serde_cstr_to_a1(const char *cstr, fortran_serde_i32_t *out_a1,
                         fortran_serde_u32_t cap, fortran_serde_u32_t *out_len);

/**
 * @brief Decodes a packed 4-character-per-`INTEGER*4` `A4` Hollerith buffer
 * (`FORTRAN III`, `IV` & `66`, trailing blanks trimmed) into a C string.
 *
 * Supports both native `4HABCD` memory byte order and big-endian packed words:
 * because Fortran `DATA K /4HABCD/` stores `'A','B','C','D'` at consecutive
 * memory bytes `(const unsigned char *)a4_words`, reading sequentially across
 * bytes is 100% portable across little- and big-endian hosts.
 *
 * @param[in] a4_words Source `INTEGER*4` Hollerith word array.
 * @param[in] byte_len Number of character bytes in `a4_words`.
 * @param[out] out_cstr Receives heap-allocated NUL-terminated C string.
 * @return `FORTRAN_SERDE_OK`, `FORTRAN_SERDE_ERROR_NULL_POINTER`, or
 * `FORTRAN_SERDE_ERROR_MEMORY`.
 */
FORTRAN_SERDE_EXPORT FORTRAN_SERDE_NO_DISCARD fortran_serde_error_t
fortran_serde_a4_to_cstr(const fortran_serde_i32_t *a4_words,
                         fortran_serde_u32_t byte_len, char **out_cstr);

/**
 * @brief Encodes a NUL-terminated C string into a packed `A4` Hollerith
 * `INTEGER*4` buffer (blank-padded with `' '` up to `byte_cap`, rounded to
 * whole 4-byte words).
 *
 * @param[in] cstr Source NUL-terminated C string (`NULL` treated as `""`).
 * @param[out] out_words Destination `INTEGER*4` word buffer (`>=
 * (byte_cap+3)/4` elements).
 * @param[in] byte_cap Character byte capacity of `out_words`.
 * @param[out] out_len Optional pointer receiving logical string length.
 * @return `FORTRAN_SERDE_OK`, `FORTRAN_SERDE_ERROR_NULL_POINTER`, or
 * `FORTRAN_SERDE_ERROR_TRUNCATION` when `strlen(cstr) > byte_cap`.
 */
FORTRAN_SERDE_EXPORT FORTRAN_SERDE_NO_DISCARD fortran_serde_error_t
fortran_serde_cstr_to_a4(const char *cstr, fortran_serde_i32_t *out_words,
                         fortran_serde_u32_t byte_cap,
                         fortran_serde_u32_t *out_len);

/**
 * @brief Parses a case-rule name (`"camelCase"`, `"snake_case"`, etc.) via
 * `../cdd-c`'s `cdd_serde_parse_case_rule`.
 *
 * @param[in] rule_str Blank-padded or NUL-terminated case rule string.
 * @param[in] rule_len Byte length of `rule_str`.
 * @param[out] out_rule Receives parsed `fortran_serde_case_rule_t`.
 * @return `FORTRAN_SERDE_OK`, `FORTRAN_SERDE_ERROR_NULL_POINTER`,
 * `FORTRAN_SERDE_ERROR_INVALID_ARGUMENT`, or `FORTRAN_SERDE_ERROR_MEMORY`.
 */
FORTRAN_SERDE_EXPORT FORTRAN_SERDE_NO_DISCARD fortran_serde_error_t
fortran_serde_parse_case_rule(const char *rule_str,
                              fortran_serde_u32_t rule_len,
                              fortran_serde_case_rule_t *out_rule);

/**
 * @brief Formats a `fortran_serde_case_rule_t` into its canonical string name
 * via `../cdd-c`'s `cdd_serde_case_rule_to_str`.
 *
 * @param[in] rule Case rule enum value.
 * @param[out] out_fstr Destination blank-padded Fortran buffer.
 * @param[in] fcap Capacity of `out_fstr` in bytes.
 * @param[out] out_len Optional pointer receiving canonical string length.
 * @return `FORTRAN_SERDE_OK`, `FORTRAN_SERDE_ERROR_NULL_POINTER`,
 * `FORTRAN_SERDE_ERROR_INVALID_ARGUMENT`, or `FORTRAN_SERDE_ERROR_TRUNCATION`.
 */
FORTRAN_SERDE_EXPORT FORTRAN_SERDE_NO_DISCARD fortran_serde_error_t
fortran_serde_case_rule_name(fortran_serde_case_rule_t rule, char *out_fstr,
                             fortran_serde_u32_t fcap,
                             fortran_serde_u32_t *out_len);

/**
 * @brief Rewrites a Fortran identifier according to `rule` using `../cdd-c`'s
 * `cdd_serde_transform_case`.
 *
 * @param[in] input Source Fortran identifier buffer.
 * @param[in] input_len Byte length of `input`.
 * @param[in] rule Case transformation rule (`0..9`).
 * @param[out] out_fstr Destination blank-padded Fortran buffer.
 * @param[in] fcap Capacity of `out_fstr` in bytes.
 * @param[out] out_len Optional pointer receiving transformed string length.
 * @return `FORTRAN_SERDE_OK`, `FORTRAN_SERDE_ERROR_NULL_POINTER`,
 * `FORTRAN_SERDE_ERROR_INVALID_ARGUMENT`, `FORTRAN_SERDE_ERROR_TRUNCATION`, or
 * `FORTRAN_SERDE_ERROR_MEMORY`.
 */
FORTRAN_SERDE_EXPORT FORTRAN_SERDE_NO_DISCARD fortran_serde_error_t
fortran_serde_transform_case(const char *input, fortran_serde_u32_t input_len,
                             fortran_serde_case_rule_t rule, char *out_fstr,
                             fortran_serde_u32_t fcap,
                             fortran_serde_u32_t *out_len);

/**
 * @brief Replaces all occurrences of `from_pat` with `to_pat` in `input` using
 * `../cdd-c`'s `cdd_serde_replace_str`.
 *
 * @param[in] input Source Fortran string buffer.
 * @param[in] input_len Byte length of `input`.
 * @param[in] from_pat Substring pattern to match.
 * @param[in] from_len Byte length of `from_pat`.
 * @param[in] to_pat Replacement substring.
 * @param[in] to_len Byte length of `to_pat`.
 * @param[out] out_fstr Destination blank-padded Fortran buffer.
 * @param[in] fcap Capacity of `out_fstr` in bytes.
 * @param[out] out_len Optional pointer receiving rewritten string length.
 * @return `FORTRAN_SERDE_OK` or error code.
 */
FORTRAN_SERDE_EXPORT FORTRAN_SERDE_NO_DISCARD fortran_serde_error_t
fortran_serde_replace_str(const char *input, fortran_serde_u32_t input_len,
                          const char *from_pat, fortran_serde_u32_t from_len,
                          const char *to_pat, fortran_serde_u32_t to_len,
                          char *out_fstr, fortran_serde_u32_t fcap,
                          fortran_serde_u32_t *out_len);

#ifdef __cplusplus
}
#endif /* __cplusplus */

#endif /* FORTRAN_SERDE_STRINGS_H */
