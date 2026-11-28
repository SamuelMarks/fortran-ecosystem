/**
 * @file fortran_serde_json.h
 * @brief Pillar 1 — To/Fro JSON FFI API: RFC 8259 DOM, incremental push
 * parser, NDJSON, exact 64/128-bit & complex numerics, zero-copy `JSON_Value *`
 * handoff, RFC 6901 Pointer, RFC 9535 JSONPath, RFC 7396 Merge Patch, RFC 6902
 * JSON Patch/Diff, RFC 8785 Canonical JCS, Draft 2020-12 Schema validation,
 * and column-major scientific array JSON codecs.
 */

#ifndef FORTRAN_SERDE_JSON_H
/** @brief Header guard for fortran_serde_json.h. */
#define FORTRAN_SERDE_JSON_H

/* clang-format off */
#include "fortran_serde_handles.h"
#include "fortran_serde_strings.h"
/* clang-format on */

#ifdef __cplusplus
extern "C" {
#endif /* __cplusplus */

/**
 * @brief JSON DOM value kind discriminator matching `JSON_Value_Type`.
 */
typedef enum fortran_serde_json_type {
  /** @brief Invalid / error JSON node (`-1`). */
  FORTRAN_SERDE_JSON_ERROR = -1,
  /** @brief JSON `null` (`1`). */
  FORTRAN_SERDE_JSON_NULL = 1,
  /** @brief JSON UTF-8 string (`2`). */
  FORTRAN_SERDE_JSON_STRING = 2,
  /** @brief JSON numeric scalar (`3`). */
  FORTRAN_SERDE_JSON_NUMBER = 3,
  /** @brief JSON key-value object (`4`). */
  FORTRAN_SERDE_JSON_OBJECT = 4,
  /** @brief JSON ordered array (`5`). */
  FORTRAN_SERDE_JSON_ARRAY = 5,
  /** @brief JSON boolean (`true`/`false`, `6`). */
  FORTRAN_SERDE_JSON_BOOL = 6
} fortran_serde_json_type_t;

/**
 * @brief Wire element ordering for 2D matrices serialized to/from JSON arrays.
 */
typedef enum fortran_serde_array_order {
  /** @brief Fortran column-major (`[[A(1,1)..A(M,1)], ...]`). */
  FORTRAN_SERDE_ORDER_COL_MAJOR = 0,
  /** @brief C/JSON row-major (`[[A(1,1)..A(1,N)], ...]`). */
  FORTRAN_SERDE_ORDER_ROW_MAJOR = 1
} fortran_serde_array_order_t;

/**
 * @brief Structured 1-based JSON syntax error location (`BIND(C)` POD).
 */
typedef struct fortran_serde_json_parse_err {
  /** @brief 1-based line number of offending token. */
  fortran_serde_i64_t line;
  /** @brief 1-based column number of offending token. */
  fortran_serde_i64_t column;
  /** @brief 0-based byte offset into input buffer. */
  fortran_serde_i64_t byte_offset;
} fortran_serde_json_parse_err_t;

/**
 * @brief Configurable JSON parser options (`BIND(C)` POD).
 */
typedef struct fortran_serde_json_parse_opts {
  /** @brief Non-zero to permit `//` and block comments. */
  fortran_serde_i32_t allow_comments;
  /** @brief Non-zero to permit trailing commas in objects/arrays. */
  fortran_serde_i32_t allow_trailing_commas;
  /** @brief Non-zero to reject duplicate object keys. */
  fortran_serde_i32_t reject_duplicate_keys;
  /** @brief Maximum nesting depth (`0` uses RFC/cdd-c default). */
  fortran_serde_i32_t max_depth;
} fortran_serde_json_parse_opts_t;

/* --- Parsing, Streaming Push Parser & NDJSON --- */

/**
 * @brief Parses a blank-padded Fortran `CHARACTER` JSON string into a 31-bit
 * owned `JSON_VAL` handle.
 *
 * @param[in] json_str Fortran JSON text buffer.
 * @param[in] json_len Byte length of `json_str`.
 * @param[out] out_hval Receives positive 31-bit `JSON_VAL` handle.
 * @return `FORTRAN_SERDE_OK` or error code.
 */
FORTRAN_SERDE_EXPORT FORTRAN_SERDE_NO_DISCARD fortran_serde_error_t
fortran_serde_json_parse_str(const char *json_str, fortran_serde_u32_t json_len,
                             fortran_serde_i32_t *out_hval);

/**
 * @brief Parses an exact-length UTF-8 JSON byte buffer without trimming blanks.
 *
 * @param[in] buf UTF-8 JSON byte buffer.
 * @param[in] len Exact byte count in `buf`.
 * @param[out] out_hval Receives positive 31-bit `JSON_VAL` handle.
 * @return `FORTRAN_SERDE_OK` or error code.
 */
FORTRAN_SERDE_EXPORT FORTRAN_SERDE_NO_DISCARD fortran_serde_error_t
fortran_serde_json_parse_buf(const char *buf, fortran_serde_u32_t len,
                             fortran_serde_i32_t *out_hval);

/**
 * @brief Parses JSON text and populates 1-based line/column diagnostics on
 * syntax failure.
 *
 * @param[in] json_str Fortran JSON text buffer.
 * @param[in] json_len Byte length of `json_str`.
 * @param[out] out_hval Receives positive 31-bit `JSON_VAL` handle (`0` on err).
 * @param[out] out_err Optional pointer receiving line, column, and byte offset.
 * @return `FORTRAN_SERDE_OK` or `FORTRAN_SERDE_ERROR_PARSE` / error code.
 */
FORTRAN_SERDE_EXPORT FORTRAN_SERDE_NO_DISCARD fortran_serde_error_t
fortran_serde_json_parse_ex(const char *json_str, fortran_serde_u32_t json_len,
                            fortran_serde_i32_t *out_hval,
                            fortran_serde_json_parse_err_t *out_err);

/**
 * @brief Parses JSON text containing C/C++ line and block comments.
 *
 * @param[in] json_str Commented JSON text buffer.
 * @param[in] json_len Byte length of `json_str`.
 * @param[out] out_hval Receives positive 31-bit `JSON_VAL` handle.
 * @return `FORTRAN_SERDE_OK` or error code.
 */
FORTRAN_SERDE_EXPORT FORTRAN_SERDE_NO_DISCARD fortran_serde_error_t
fortran_serde_json_parse_with_comments(const char *json_str,
                                       fortran_serde_u32_t json_len,
                                       fortran_serde_i32_t *out_hval);

/**
 * @brief Parses JSON text using explicit `fortran_serde_json_parse_opts_t`.
 *
 * @param[in] json_str JSON text buffer.
 * @param[in] json_len Byte length of `json_str`.
 * @param[in] opts Optional parser options (`NULL` uses strict defaults).
 * @param[out] out_hval Receives positive 31-bit `JSON_VAL` handle.
 * @return `FORTRAN_SERDE_OK` or error code.
 */
FORTRAN_SERDE_EXPORT FORTRAN_SERDE_NO_DISCARD fortran_serde_error_t
fortran_serde_json_parse_with_opts(const char *json_str,
                                   fortran_serde_u32_t json_len,
                                   const fortran_serde_json_parse_opts_t *opts,
                                   fortran_serde_i32_t *out_hval);

/**
 * @brief Parses a JSON file from disk into an owned `JSON_VAL` handle.
 *
 * @param[in] path_str Fortran file path buffer (trailing spaces trimmed).
 * @param[in] path_len Byte length of `path_str`.
 * @param[out] out_hval Receives positive 31-bit `JSON_VAL` handle.
 * @return `FORTRAN_SERDE_OK` or error code.
 */
FORTRAN_SERDE_EXPORT FORTRAN_SERDE_NO_DISCARD fortran_serde_error_t
fortran_serde_json_parse_file(const char *path_str,
                              fortran_serde_u32_t path_len,
                              fortran_serde_i32_t *out_hval);

/**
 * @brief Creates an incremental streaming push JSON parser handle.
 *
 * @param[out] out_hpush Receives positive 31-bit `PUSH_PARSER` handle.
 * @return `FORTRAN_SERDE_OK` or error code.
 */
FORTRAN_SERDE_EXPORT FORTRAN_SERDE_NO_DISCARD fortran_serde_error_t
fortran_serde_json_push_create(fortran_serde_i32_t *out_hpush);

/**
 * @brief Feeds a raw UTF-8 chunk (`ASIS`, blanks preserved!) into a push
 * parser.
 *
 * @param[in] hpush Active `PUSH_PARSER` handle.
 * @param[in] chunk Chunk byte buffer.
 * @param[in] chunk_len Exact number of bytes in `chunk`.
 * @return `FORTRAN_SERDE_OK` or error code.
 */
FORTRAN_SERDE_EXPORT FORTRAN_SERDE_NO_DISCARD fortran_serde_error_t
fortran_serde_json_push_feed(fortran_serde_i32_t hpush, const char *chunk,
                             fortran_serde_u32_t chunk_len);

/**
 * @brief Finalizes an incremental push parser and produces a `JSON_VAL` handle.
 *
 * @param[in] hpush Active `PUSH_PARSER` handle.
 * @param[out] out_hval Receives positive 31-bit `JSON_VAL` handle.
 * @return `FORTRAN_SERDE_OK` or `FORTRAN_SERDE_ERROR_PARSE` / error code.
 */
FORTRAN_SERDE_EXPORT FORTRAN_SERDE_NO_DISCARD fortran_serde_error_t
fortran_serde_json_push_finish(fortran_serde_i32_t hpush,
                               fortran_serde_i32_t *out_hval);

/**
 * @brief Destroys an incremental push parser handle.
 *
 * @param[in] hpush Active `PUSH_PARSER` handle.
 * @return `FORTRAN_SERDE_OK` or handle error code.
 */
FORTRAN_SERDE_EXPORT FORTRAN_SERDE_NO_DISCARD fortran_serde_error_t
fortran_serde_json_push_destroy(fortran_serde_i32_t hpush);

/**
 * @brief Parses a single NDJSON (JSON Lines) record into a `JSON_VAL` handle.
 *
 * @param[in] line_str Single NDJSON line buffer.
 * @param[in] line_len Byte length of `line_str`.
 * @param[out] out_hval Receives positive 31-bit `JSON_VAL` handle.
 * @return `FORTRAN_SERDE_OK` or error code.
 */
FORTRAN_SERDE_EXPORT FORTRAN_SERDE_NO_DISCARD fortran_serde_error_t
fortran_serde_ndjson_parse_line(const char *line_str,
                                fortran_serde_u32_t line_len,
                                fortran_serde_i32_t *out_hval);

/**
 * @brief Parses a multi-line NDJSON document into a `JSON_VAL` (`JSONArray`)
 * handle.
 *
 * @param[in] ndjson_str Multi-line NDJSON text buffer.
 * @param[in] ndjson_len Byte length of `ndjson_str`.
 * @param[out] out_harr_val Receives positive 31-bit `JSON_VAL` array handle.
 * @return `FORTRAN_SERDE_OK` or error code.
 */
FORTRAN_SERDE_EXPORT FORTRAN_SERDE_NO_DISCARD fortran_serde_error_t
fortran_serde_ndjson_parse_str(const char *ndjson_str,
                               fortran_serde_u32_t ndjson_len,
                               fortran_serde_i32_t *out_harr_val);

/**
 * @brief Serializes a `JSON_VAL` (`JSONArray`) handle into an NDJSON Fortran
 * buffer.
 *
 * @param[in] harr_val `JSON_VAL` handle of type `FORTRAN_SERDE_JSON_ARRAY`.
 * @param[out] out_fstr Destination blank-padded Fortran buffer.
 * @param[in] fcap Capacity of `out_fstr` in bytes.
 * @param[out] out_len Optional pointer receiving exact NDJSON byte length.
 * @return `FORTRAN_SERDE_OK` or error code.
 */
FORTRAN_SERDE_EXPORT FORTRAN_SERDE_NO_DISCARD fortran_serde_error_t
fortran_serde_ndjson_serialize_arr(fortran_serde_i32_t harr_val, char *out_fstr,
                                   fortran_serde_u32_t fcap,
                                   fortran_serde_u32_t *out_len);

/* --- JSON DOM Values, Containers, Dot-Paths & Exact Numerics --- */

/**
 * @brief Releases an owned or borrowed `JSON_VAL` handle.
 *
 * @param[in] hval `JSON_VAL` handle.
 * @return `FORTRAN_SERDE_OK` or handle error code.
 */
FORTRAN_SERDE_EXPORT FORTRAN_SERDE_NO_DISCARD fortran_serde_error_t
fortran_serde_json_free(fortran_serde_i32_t hval);

/**
 * @brief Queries the `fortran_serde_json_type_t` tag of a `JSON_VAL` handle.
 *
 * @param[in] hval `JSON_VAL` handle.
 * @param[out] out_type Receives `fortran_serde_json_type_t`.
 * @return `FORTRAN_SERDE_OK` or error code.
 */
FORTRAN_SERDE_EXPORT FORTRAN_SERDE_NO_DISCARD fortran_serde_error_t
fortran_serde_json_get_type(fortran_serde_i32_t hval,
                            fortran_serde_json_type_t *out_type);

/**
 * @brief Constructs a JSON `null` value handle.
 *
 * @param[out] out_hval Receives positive 31-bit `JSON_VAL` handle.
 * @return `FORTRAN_SERDE_OK` or error code.
 */
FORTRAN_SERDE_EXPORT FORTRAN_SERDE_NO_DISCARD fortran_serde_error_t
fortran_serde_json_new_null(fortran_serde_i32_t *out_hval);

/**
 * @brief Constructs a JSON boolean value handle.
 *
 * @param[in] bval Boolean flag (`0` = `false`, non-zero = `true`).
 * @param[out] out_hval Receives positive 31-bit `JSON_VAL` handle.
 * @return `FORTRAN_SERDE_OK` or error code.
 */
FORTRAN_SERDE_EXPORT FORTRAN_SERDE_NO_DISCARD fortran_serde_error_t
fortran_serde_json_new_bool(fortran_serde_i32_t bval,
                            fortran_serde_i32_t *out_hval);

/**
 * @brief Constructs an exact signed 8-bit integer JSON number handle.
 *
 * @param[in] val Signed 8-bit integer.
 * @param[out] out_hval Receives positive 31-bit `JSON_VAL` handle.
 * @return `FORTRAN_SERDE_OK` or error code.
 */
FORTRAN_SERDE_EXPORT FORTRAN_SERDE_NO_DISCARD fortran_serde_error_t
fortran_serde_json_new_i8(fortran_serde_i8_t val,
                          fortran_serde_i32_t *out_hval);

/**
 * @brief Constructs an exact signed 16-bit integer JSON number handle.
 *
 * @param[in] val Signed 16-bit integer.
 * @param[out] out_hval Receives positive 31-bit `JSON_VAL` handle.
 * @return `FORTRAN_SERDE_OK` or error code.
 */
FORTRAN_SERDE_EXPORT FORTRAN_SERDE_NO_DISCARD fortran_serde_error_t
fortran_serde_json_new_i16(fortran_serde_i16_t val,
                           fortran_serde_i32_t *out_hval);

/**
 * @brief Constructs an exact signed 32-bit integer JSON number handle.
 *
 * @param[in] val Signed 32-bit integer.
 * @param[out] out_hval Receives positive 31-bit `JSON_VAL` handle.
 * @return `FORTRAN_SERDE_OK` or error code.
 */
FORTRAN_SERDE_EXPORT FORTRAN_SERDE_NO_DISCARD fortran_serde_error_t
fortran_serde_json_new_i32(fortran_serde_i32_t val,
                           fortran_serde_i32_t *out_hval);

/**
 * @brief Constructs an exact signed 64-bit integer JSON number handle.
 *
 * @param[in] val Signed 64-bit integer.
 * @param[out] out_hval Receives positive 31-bit `JSON_VAL` handle.
 * @return `FORTRAN_SERDE_OK` or error code.
 */
FORTRAN_SERDE_EXPORT FORTRAN_SERDE_NO_DISCARD fortran_serde_error_t
fortran_serde_json_new_i64(fortran_serde_i64_t val,
                           fortran_serde_i32_t *out_hval);

/**
 * @brief Constructs an exact unsigned 64-bit integer JSON number handle.
 *
 * @param[in] val Unsigned 64-bit integer.
 * @param[out] out_hval Receives positive 31-bit `JSON_VAL` handle.
 * @return `FORTRAN_SERDE_OK` or error code.
 */
FORTRAN_SERDE_EXPORT FORTRAN_SERDE_NO_DISCARD fortran_serde_error_t
fortran_serde_json_new_u64(fortran_serde_u64_t val,
                           fortran_serde_i32_t *out_hval);

/**
 * @brief Constructs an exact signed 128-bit integer JSON number handle.
 *
 * @param[in] val Pointer to 128-bit signed integer POD.
 * @param[out] out_hval Receives positive 31-bit `JSON_VAL` handle.
 * @return `FORTRAN_SERDE_OK` or error code.
 */
FORTRAN_SERDE_EXPORT FORTRAN_SERDE_NO_DISCARD fortran_serde_error_t
fortran_serde_json_new_i128(const fortran_serde_i128_t *val,
                            fortran_serde_i32_t *out_hval);

/**
 * @brief Constructs an exact unsigned 128-bit integer JSON number handle.
 *
 * @param[in] val Pointer to 128-bit unsigned integer POD.
 * @param[out] out_hval Receives positive 31-bit `JSON_VAL` handle.
 * @return `FORTRAN_SERDE_OK` or error code.
 */
FORTRAN_SERDE_EXPORT FORTRAN_SERDE_NO_DISCARD fortran_serde_error_t
fortran_serde_json_new_u128(const fortran_serde_u128_t *val,
                            fortran_serde_i32_t *out_hval);

/**
 * @brief Constructs an IEEE-754 single-precision JSON number handle.
 *
 * @param[in] val Single-precision value.
 * @param[out] out_hval Receives positive 31-bit `JSON_VAL` handle.
 * @return `FORTRAN_SERDE_OK` or error code.
 */
FORTRAN_SERDE_EXPORT FORTRAN_SERDE_NO_DISCARD fortran_serde_error_t
fortran_serde_json_new_f32(float val, fortran_serde_i32_t *out_hval);

/**
 * @brief Constructs an IEEE-754 double-precision JSON number handle.
 *
 * @param[in] val Double-precision value.
 * @param[out] out_hval Receives positive 31-bit `JSON_VAL` handle.
 * @return `FORTRAN_SERDE_OK` or error code.
 */
FORTRAN_SERDE_EXPORT FORTRAN_SERDE_NO_DISCARD fortran_serde_error_t
fortran_serde_json_new_f64(double val, fortran_serde_i32_t *out_hval);

/**
 * @brief Constructs a complex64 JSON value (`{"re":re,"im":im}` or `[re,im]`).
 *
 * @param[in] val Pointer to `fortran_serde_complex64_t`.
 * @param[in] as_tuple `0` for `{"re","im"}` object, non-zero for `[re, im]`.
 * @param[out] out_hval Receives positive 31-bit `JSON_VAL` handle.
 * @return `FORTRAN_SERDE_OK` or error code.
 */
FORTRAN_SERDE_EXPORT FORTRAN_SERDE_NO_DISCARD fortran_serde_error_t
fortran_serde_json_new_complex64(const fortran_serde_complex64_t *val,
                                 fortran_serde_i32_t as_tuple,
                                 fortran_serde_i32_t *out_hval);

/**
 * @brief Constructs a complex128 JSON value (`{"re":re,"im":im}` when
 * `as_tuple == 0`, or `[re, im]` when `as_tuple != 0`).
 *
 * @param[in] val Pointer to `fortran_serde_complex128_t`.
 * @param[in] as_tuple `0` for `{"re","im"}` object, non-zero for `[re, im]`.
 * @param[out] out_hval Receives positive 31-bit `JSON_VAL` handle.
 * @return `FORTRAN_SERDE_OK` or error code.
 */
FORTRAN_SERDE_EXPORT FORTRAN_SERDE_NO_DISCARD fortran_serde_error_t
fortran_serde_json_new_complex128(const fortran_serde_complex128_t *val,
                                  fortran_serde_i32_t as_tuple,
                                  fortran_serde_i32_t *out_hval);

/**
 * @brief Constructs a JSON string handle (blank-trimmed when `asis == 0`, or
 * exact `len` bytes including embedded `NUL`s/blanks when `asis != 0`).
 *
 * @param[in] str Source character/byte buffer.
 * @param[in] len Byte length of `str`.
 * @param[in] asis `0` to trim trailing spaces, non-zero to preserve exact
 * `len`.
 * @param[out] out_hval Receives positive 31-bit `JSON_VAL` handle.
 * @return `FORTRAN_SERDE_OK` or error code.
 */
FORTRAN_SERDE_EXPORT FORTRAN_SERDE_NO_DISCARD fortran_serde_error_t
fortran_serde_json_new_str(const char *str, fortran_serde_u32_t len,
                           fortran_serde_i32_t asis,
                           fortran_serde_i32_t *out_hval);

/**
 * @brief Constructs an empty JSON object (`{}`) handle.
 *
 * @param[out] out_hval Receives positive 31-bit `JSON_VAL` handle.
 * @return `FORTRAN_SERDE_OK` or error code.
 */
FORTRAN_SERDE_EXPORT FORTRAN_SERDE_NO_DISCARD fortran_serde_error_t
fortran_serde_json_new_object(fortran_serde_i32_t *out_hval);

/**
 * @brief Constructs an empty JSON array (`[]`) handle.
 *
 * @param[out] out_hval Receives positive 31-bit `JSON_VAL` handle.
 * @return `FORTRAN_SERDE_OK` or error code.
 */
FORTRAN_SERDE_EXPORT FORTRAN_SERDE_NO_DISCARD fortran_serde_error_t
fortran_serde_json_new_array(fortran_serde_i32_t *out_hval);

/**
 * @brief Reads a boolean (`0` or `1`) from a `JSON_VAL` handle.
 *
 * @param[in] hval `JSON_VAL` handle.
 * @param[out] out_bval Receives `1` (`true`) or `0` (`false`).
 * @return `FORTRAN_SERDE_OK` or `FORTRAN_SERDE_ERROR_TYPE_MISMATCH` / error.
 */
FORTRAN_SERDE_EXPORT FORTRAN_SERDE_NO_DISCARD fortran_serde_error_t
fortran_serde_json_get_bool(fortran_serde_i32_t hval,
                            fortran_serde_i32_t *out_bval);

/**
 * @brief Reads a range-checked signed 8-bit integer from a `JSON_VAL` handle.
 *
 * @param[in] hval `JSON_VAL` handle.
 * @param[out] out_val Receives signed 8-bit integer (`-128..127`).
 * @return `FORTRAN_SERDE_OK`, `FORTRAN_SERDE_ERROR_TYPE_MISMATCH`, or
 * `FORTRAN_SERDE_ERROR_OVERFLOW`.
 */
FORTRAN_SERDE_EXPORT FORTRAN_SERDE_NO_DISCARD fortran_serde_error_t
fortran_serde_json_get_i8(fortran_serde_i32_t hval,
                          fortran_serde_i8_t *out_val);

/**
 * @brief Reads a range-checked signed 16-bit integer from a `JSON_VAL` handle.
 *
 * @param[in] hval `JSON_VAL` handle.
 * @param[out] out_val Receives signed 16-bit integer (`-32768..32767`).
 * @return `FORTRAN_SERDE_OK`, `FORTRAN_SERDE_ERROR_TYPE_MISMATCH`, or
 * `FORTRAN_SERDE_ERROR_OVERFLOW`.
 */
FORTRAN_SERDE_EXPORT FORTRAN_SERDE_NO_DISCARD fortran_serde_error_t
fortran_serde_json_get_i16(fortran_serde_i32_t hval,
                           fortran_serde_i16_t *out_val);

/**
 * @brief Reads a range-checked signed 32-bit integer from a `JSON_VAL` handle.
 *
 * @param[in] hval `JSON_VAL` handle.
 * @param[out] out_val Receives signed 32-bit integer.
 * @return `FORTRAN_SERDE_OK`, `FORTRAN_SERDE_ERROR_TYPE_MISMATCH`, or
 * `FORTRAN_SERDE_ERROR_OVERFLOW`.
 */
FORTRAN_SERDE_EXPORT FORTRAN_SERDE_NO_DISCARD fortran_serde_error_t
fortran_serde_json_get_i32(fortran_serde_i32_t hval,
                           fortran_serde_i32_t *out_val);

/**
 * @brief Reads an exact signed 64-bit integer from a `JSON_VAL` handle.
 *
 * @param[in] hval `JSON_VAL` handle.
 * @param[out] out_val Receives signed 64-bit integer.
 * @return `FORTRAN_SERDE_OK` or error code.
 */
FORTRAN_SERDE_EXPORT FORTRAN_SERDE_NO_DISCARD fortran_serde_error_t
fortran_serde_json_get_i64(fortran_serde_i32_t hval,
                           fortran_serde_i64_t *out_val);

/**
 * @brief Reads an exact unsigned 64-bit integer from a `JSON_VAL` handle.
 *
 * @param[in] hval `JSON_VAL` handle.
 * @param[out] out_val Receives unsigned 64-bit integer.
 * @return `FORTRAN_SERDE_OK` or error code.
 */
FORTRAN_SERDE_EXPORT FORTRAN_SERDE_NO_DISCARD fortran_serde_error_t
fortran_serde_json_get_u64(fortran_serde_i32_t hval,
                           fortran_serde_u64_t *out_val);

/**
 * @brief Reads an exact signed 128-bit integer from a `JSON_VAL` handle.
 *
 * @param[in] hval `JSON_VAL` handle.
 * @param[out] out_val Receives signed 128-bit integer POD.
 * @return `FORTRAN_SERDE_OK` or error code.
 */
FORTRAN_SERDE_EXPORT FORTRAN_SERDE_NO_DISCARD fortran_serde_error_t
fortran_serde_json_get_i128(fortran_serde_i32_t hval,
                            fortran_serde_i128_t *out_val);

/**
 * @brief Reads an exact unsigned 128-bit integer from a `JSON_VAL` handle.
 *
 * @param[in] hval `JSON_VAL` handle.
 * @param[out] out_val Receives unsigned 128-bit integer POD.
 * @return `FORTRAN_SERDE_OK` or error code.
 */
FORTRAN_SERDE_EXPORT FORTRAN_SERDE_NO_DISCARD fortran_serde_error_t
fortran_serde_json_get_u128(fortran_serde_i32_t hval,
                            fortran_serde_u128_t *out_val);

/**
 * @brief Reads a single-precision `float` from a `JSON_VAL` handle.
 *
 * @param[in] hval `JSON_VAL` handle.
 * @param[out] out_val Receives `float` value.
 * @return `FORTRAN_SERDE_OK` or error code.
 */
FORTRAN_SERDE_EXPORT FORTRAN_SERDE_NO_DISCARD fortran_serde_error_t
fortran_serde_json_get_f32(fortran_serde_i32_t hval, float *out_val);

/**
 * @brief Reads a double-precision `double` from a `JSON_VAL` handle.
 *
 * @param[in] hval `JSON_VAL` handle.
 * @param[out] out_val Receives `double` value.
 * @return `FORTRAN_SERDE_OK` or error code.
 */
FORTRAN_SERDE_EXPORT FORTRAN_SERDE_NO_DISCARD fortran_serde_error_t
fortran_serde_json_get_f64(fortran_serde_i32_t hval, double *out_val);

/**
 * @brief Reads the exact unparsed numeric lexeme of a `JSONNumber` node.
 *
 * @param[in] hval `JSON_VAL` handle of type `FORTRAN_SERDE_JSON_NUMBER`.
 * @param[out] out_fstr Destination blank-padded Fortran buffer.
 * @param[in] fcap Capacity of `out_fstr` in bytes.
 * @param[out] out_len Optional pointer receiving lexeme length.
 * @return `FORTRAN_SERDE_OK` or error code.
 */
FORTRAN_SERDE_EXPORT FORTRAN_SERDE_NO_DISCARD fortran_serde_error_t
fortran_serde_json_get_raw_num(fortran_serde_i32_t hval, char *out_fstr,
                               fortran_serde_u32_t fcap,
                               fortran_serde_u32_t *out_len);

/**
 * @brief Reads a complex64 value from either `{"re":..,"im":..}` or `[re,im]`.
 *
 * @param[in] hval `JSON_VAL` handle.
 * @param[out] out_val Receives `fortran_serde_complex64_t`.
 * @return `FORTRAN_SERDE_OK` or error code.
 */
FORTRAN_SERDE_EXPORT FORTRAN_SERDE_NO_DISCARD fortran_serde_error_t
fortran_serde_json_get_complex64(fortran_serde_i32_t hval,
                                 fortran_serde_complex64_t *out_val);

/**
 * @brief Reads a complex128 value from either `{"re":..,"im":..}` or `[re,im]`.
 *
 * @param[in] hval `JSON_VAL` handle.
 * @param[out] out_val Receives `fortran_serde_complex128_t`.
 * @return `FORTRAN_SERDE_OK` or error code.
 */
FORTRAN_SERDE_EXPORT FORTRAN_SERDE_NO_DISCARD fortran_serde_error_t
fortran_serde_json_get_complex128(fortran_serde_i32_t hval,
                                  fortran_serde_complex128_t *out_val);

/**
 * @brief Queries the exact byte length (including embedded `NUL`s) of a
 * `JSONString` node.
 *
 * @param[in] hval `JSON_VAL` handle of type `FORTRAN_SERDE_JSON_STRING`.
 * @param[out] out_len Receives exact string byte length.
 * @return `FORTRAN_SERDE_OK` or error code.
 */
FORTRAN_SERDE_EXPORT FORTRAN_SERDE_NO_DISCARD fortran_serde_error_t
fortran_serde_json_get_str_len(fortran_serde_i32_t hval,
                               fortran_serde_u32_t *out_len);

/**
 * @brief Copies a `JSONString` (preserving embedded `NUL` bytes) into a
 * blank-padded Fortran `CHARACTER` buffer.
 *
 * @param[in] hval `JSON_VAL` handle of type `FORTRAN_SERDE_JSON_STRING`.
 * @param[out] out_fstr Destination Fortran buffer.
 * @param[in] fcap Capacity of `out_fstr` in bytes.
 * @param[out] out_len Optional pointer receiving exact string byte length.
 * @return `FORTRAN_SERDE_OK` or error code.
 */
FORTRAN_SERDE_EXPORT FORTRAN_SERDE_NO_DISCARD fortran_serde_error_t
fortran_serde_json_get_str(fortran_serde_i32_t hval, char *out_fstr,
                           fortran_serde_u32_t fcap,
                           fortran_serde_u32_t *out_len);

/**
 * @brief Returns a zero-copy borrowed pointer and byte length to the internal
 * UTF-8 buffer of a `JSONString` node (for `C_F_STRPOINTER` / `C_F_POINTER`).
 *
 * @param[in] hval `JSON_VAL` handle of type `FORTRAN_SERDE_JSON_STRING`.
 * @param[out] out_ptr Receives `const char *` pointer owned by `hval`.
 * @param[out] out_len Receives exact byte length excluding trailing NUL.
 * @return `FORTRAN_SERDE_OK` or error code.
 */
FORTRAN_SERDE_EXPORT FORTRAN_SERDE_NO_DISCARD fortran_serde_error_t
fortran_serde_json_get_str_ptr(fortran_serde_i32_t hval, const char **out_ptr,
                               fortran_serde_u32_t *out_len);

/**
 * @brief Deep-clones a `JSON_VAL` tree into a new owned `JSON_VAL` handle.
 *
 * @param[in] hval Source `JSON_VAL` handle.
 * @param[out] out_clone Receives newly allocated `JSON_VAL` handle.
 * @return `FORTRAN_SERDE_OK` or error code.
 */
FORTRAN_SERDE_EXPORT FORTRAN_SERDE_NO_DISCARD fortran_serde_error_t
fortran_serde_json_deep_copy(fortran_serde_i32_t hval,
                             fortran_serde_i32_t *out_clone);

/**
 * @brief Tests structural equality of two `JSON_VAL` handles.
 *
 * @param[in] ha First `JSON_VAL` handle.
 * @param[in] hb Second `JSON_VAL` handle.
 * @param[out] out_eq Receives `1` if structurally equal, `0` otherwise.
 * @return `FORTRAN_SERDE_OK` or error code.
 */
FORTRAN_SERDE_EXPORT FORTRAN_SERDE_NO_DISCARD fortran_serde_error_t
fortran_serde_json_equals(fortran_serde_i32_t ha, fortran_serde_i32_t hb,
                          fortran_serde_i32_t *out_eq);

/**
 * @brief Queries the 1-based source line, column, and byte offset of a parsed
 * `JSON_VAL` node.
 *
 * @param[in] hval `JSON_VAL` handle.
 * @param[out] out_loc Receives source location POD.
 * @return `FORTRAN_SERDE_OK` or error code.
 */
FORTRAN_SERDE_EXPORT FORTRAN_SERDE_NO_DISCARD fortran_serde_error_t
fortran_serde_json_location(fortran_serde_i32_t hval,
                            fortran_serde_json_parse_err_t *out_loc);

/* --- JSON_Object (1-based entry iteration + O(1) lookup + dot-paths) --- */

/**
 * @brief Returns the key-value entry count of a `JSONObject` handle.
 *
 * @param[in] hobj `JSON_VAL` handle of type `FORTRAN_SERDE_JSON_OBJECT`.
 * @param[out] out_count Receives number of entries.
 * @return `FORTRAN_SERDE_OK` or error code.
 */
FORTRAN_SERDE_EXPORT FORTRAN_SERDE_NO_DISCARD fortran_serde_error_t
fortran_serde_json_obj_count(fortran_serde_i32_t hobj,
                             fortran_serde_i32_t *out_count);

/**
 * @brief Retrieves the key and borrowed child `JSON_VAL` handle at 1-based
 * `entry_idx` inside a `JSONObject`.
 *
 * @param[in] hobj `JSON_VAL` object handle.
 * @param[in] entry_idx 1-based entry index (`1..count`).
 * @param[out] out_key Destination blank-padded Fortran key buffer.
 * @param[in] key_cap Capacity of `out_key` in bytes.
 * @param[out] out_key_len Optional pointer receiving key length.
 * @param[out] out_child_hval Optional pointer receiving borrowed `JSON_VAL`.
 * @return `FORTRAN_SERDE_OK` or error code.
 */
FORTRAN_SERDE_EXPORT FORTRAN_SERDE_NO_DISCARD fortran_serde_error_t
fortran_serde_json_obj_entry_at(fortran_serde_i32_t hobj,
                                fortran_serde_i32_t entry_idx, char *out_key,
                                fortran_serde_u32_t key_cap,
                                fortran_serde_u32_t *out_key_len,
                                fortran_serde_i32_t *out_child_hval);

/**
 * @brief Checks whether `key` (or dot-path when `use_dot != 0`) exists in
 * `hobj`.
 *
 * @param[in] hobj `JSON_VAL` object handle.
 * @param[in] key Key or dot-separated path string.
 * @param[in] key_len Byte length of `key`.
 * @param[in] use_dot `0` for direct O(1) key, non-zero for dot-separated path.
 * @param[out] out_has Receives `1` if present, `0` otherwise.
 * @return `FORTRAN_SERDE_OK` or error code.
 */
FORTRAN_SERDE_EXPORT FORTRAN_SERDE_NO_DISCARD fortran_serde_error_t
fortran_serde_json_obj_has(fortran_serde_i32_t hobj, const char *key,
                           fortran_serde_u32_t key_len,
                           fortran_serde_i32_t use_dot,
                           fortran_serde_i32_t *out_has);

/**
 * @brief Retrieves a borrowed child `JSON_VAL` handle by key or dot-path.
 *
 * @param[in] hobj `JSON_VAL` object handle.
 * @param[in] key Key or dot-separated path string.
 * @param[in] key_len Byte length of `key`.
 * @param[in] use_dot `0` for direct key, non-zero for dot-separated path.
 * @param[out] out_child_hval Receives borrowed `JSON_VAL` handle.
 * @return `FORTRAN_SERDE_OK` or `FORTRAN_SERDE_ERROR_NOT_FOUND` / error code.
 */
FORTRAN_SERDE_EXPORT FORTRAN_SERDE_NO_DISCARD fortran_serde_error_t
fortran_serde_json_obj_get_val(fortran_serde_i32_t hobj, const char *key,
                               fortran_serde_u32_t key_len,
                               fortran_serde_i32_t use_dot,
                               fortran_serde_i32_t *out_child_hval);

/**
 * @brief Sets a deep copy of `hval` onto `hobj` by key or dot-path (`use_dot`).
 *
 * @param[in] hobj `JSON_VAL` object handle.
 * @param[in] key Key or dot-separated path string.
 * @param[in] key_len Byte length of `key`.
 * @param[in] use_dot `0` for direct key, non-zero for dot-separated path.
 * @param[in] hval Value handle to copy and attach.
 * @return `FORTRAN_SERDE_OK` or error code.
 */
FORTRAN_SERDE_EXPORT FORTRAN_SERDE_NO_DISCARD fortran_serde_error_t
fortran_serde_json_obj_set_val(fortran_serde_i32_t hobj, const char *key,
                               fortran_serde_u32_t key_len,
                               fortran_serde_i32_t use_dot,
                               fortran_serde_i32_t hval);

/**
 * @brief Convenience setter storing a signed 64-bit integer on `hobj` by key or
 * dot-path.
 *
 * @param[in] hobj `JSON_VAL` object handle.
 * @param[in] key Key or dot-separated path string.
 * @param[in] key_len Byte length of `key`.
 * @param[in] use_dot `0` for direct key, non-zero for dot-separated path.
 * @param[in] val Signed 64-bit integer value.
 * @return `FORTRAN_SERDE_OK` or error code.
 */
FORTRAN_SERDE_EXPORT FORTRAN_SERDE_NO_DISCARD fortran_serde_error_t
fortran_serde_json_obj_set_i64(fortran_serde_i32_t hobj, const char *key,
                               fortran_serde_u32_t key_len,
                               fortran_serde_i32_t use_dot,
                               fortran_serde_i64_t val);

/**
 * @brief Convenience setter storing a `double` on `hobj` by key or dot-path.
 *
 * @param[in] hobj `JSON_VAL` object handle.
 * @param[in] key Key or dot-separated path string.
 * @param[in] key_len Byte length of `key`.
 * @param[in] use_dot `0` for direct key, non-zero for dot-separated path.
 * @param[in] val Double-precision floating-point value.
 * @return `FORTRAN_SERDE_OK` or error code.
 */
FORTRAN_SERDE_EXPORT FORTRAN_SERDE_NO_DISCARD fortran_serde_error_t
fortran_serde_json_obj_set_f64(fortran_serde_i32_t hobj, const char *key,
                               fortran_serde_u32_t key_len,
                               fortran_serde_i32_t use_dot, double val);

/**
 * @brief Convenience setter storing a string on `hobj` by key or dot-path.
 *
 * @param[in] hobj `JSON_VAL` object handle.
 * @param[in] key Key or dot-separated path string.
 * @param[in] key_len Byte length of `key`.
 * @param[in] use_dot `0` for direct key, non-zero for dot-separated path.
 * @param[in] val_str Fortran string value (trailing spaces trimmed).
 * @param[in] val_len Byte length of `val_str`.
 * @return `FORTRAN_SERDE_OK` or error code.
 */
FORTRAN_SERDE_EXPORT FORTRAN_SERDE_NO_DISCARD fortran_serde_error_t
fortran_serde_json_obj_set_str(fortran_serde_i32_t hobj, const char *key,
                               fortran_serde_u32_t key_len,
                               fortran_serde_i32_t use_dot, const char *val_str,
                               fortran_serde_u32_t val_len);

/**
 * @brief Removes a key or dot-path (`use_dot != 0`) from `hobj`, or clears all
 * keys when `clear_all != 0`.
 *
 * @param[in] hobj `JSON_VAL` object handle.
 * @param[in] key Key or dot-separated path (ignored when `clear_all != 0`).
 * @param[in] key_len Byte length of `key`.
 * @param[in] use_dot `0` for direct key, non-zero for dot-separated path.
 * @param[in] clear_all Non-zero to clear every entry in `hobj`.
 * @return `FORTRAN_SERDE_OK` or error code.
 */
FORTRAN_SERDE_EXPORT FORTRAN_SERDE_NO_DISCARD fortran_serde_error_t
fortran_serde_json_obj_remove(fortran_serde_i32_t hobj, const char *key,
                              fortran_serde_u32_t key_len,
                              fortran_serde_i32_t use_dot,
                              fortran_serde_i32_t clear_all);

/* --- JSON_Array (1-based element access & mutation) --- */

/**
 * @brief Returns the element count of a `JSONArray` handle.
 *
 * @param[in] harr `JSON_VAL` handle of type `FORTRAN_SERDE_JSON_ARRAY`.
 * @param[out] out_count Receives number of elements.
 * @return `FORTRAN_SERDE_OK` or error code.
 */
FORTRAN_SERDE_EXPORT FORTRAN_SERDE_NO_DISCARD fortran_serde_error_t
fortran_serde_json_arr_count(fortran_serde_i32_t harr,
                             fortran_serde_i32_t *out_count);

/**
 * @brief Retrieves a borrowed element `JSON_VAL` handle at 1-based `elem_idx`.
 *
 * @param[in] harr `JSON_VAL` array handle.
 * @param[in] elem_idx 1-based element index (`1..count`).
 * @param[out] out_elem_hval Receives borrowed `JSON_VAL` handle.
 * @return `FORTRAN_SERDE_OK` or `FORTRAN_SERDE_ERROR_OUT_OF_RANGE` / error.
 */
FORTRAN_SERDE_EXPORT FORTRAN_SERDE_NO_DISCARD fortran_serde_error_t
fortran_serde_json_arr_get_val(fortran_serde_i32_t harr,
                               fortran_serde_i32_t elem_idx,
                               fortran_serde_i32_t *out_elem_hval);

/**
 * @brief Appends a deep copy of `hval` to the end of `harr`.
 *
 * @param[in] harr `JSON_VAL` array handle.
 * @param[in] hval Element `JSON_VAL` handle to clone and append.
 * @return `FORTRAN_SERDE_OK` or error code.
 */
FORTRAN_SERDE_EXPORT FORTRAN_SERDE_NO_DISCARD fortran_serde_error_t
fortran_serde_json_arr_append_val(fortran_serde_i32_t harr,
                                  fortran_serde_i32_t hval);

/**
 * @brief Replaces (`insert_mode == 0`) or inserts (`insert_mode != 0`) a deep
 * copy of `hval` at 1-based `elem_idx` in `harr`.
 *
 * @param[in] harr `JSON_VAL` array handle.
 * @param[in] elem_idx 1-based index (`1..count`, or `1..count+1` on insert).
 * @param[in] insert_mode `0` to replace in-place, non-zero to insert & shift.
 * @param[in] hval Element `JSON_VAL` handle to clone.
 * @return `FORTRAN_SERDE_OK` or error code.
 */
FORTRAN_SERDE_EXPORT FORTRAN_SERDE_NO_DISCARD fortran_serde_error_t
fortran_serde_json_arr_put_val(fortran_serde_i32_t harr,
                               fortran_serde_i32_t elem_idx,
                               fortran_serde_i32_t insert_mode,
                               fortran_serde_i32_t hval);

/**
 * @brief Removes 1-based `elem_idx` from `harr` (`clear_all == 0`) or clears
 * the entire array (`clear_all != 0`).
 *
 * @param[in] harr `JSON_VAL` array handle.
 * @param[in] elem_idx 1-based element index (`1..count`).
 * @param[in] clear_all Non-zero to remove all elements.
 * @return `FORTRAN_SERDE_OK` or error code.
 */
FORTRAN_SERDE_EXPORT FORTRAN_SERDE_NO_DISCARD fortran_serde_error_t
fortran_serde_json_arr_remove(fortran_serde_i32_t harr,
                              fortran_serde_i32_t elem_idx,
                              fortran_serde_i32_t clear_all);

/* --- Zero-Copy Raw `JSON_Value *` Handoff (`c-rest-framework` Interop) --- */

/**
 * @brief Adopts an external `JSON_Value *` (`void *`) as an owned 31-bit
 * `JSON_VAL` handle.
 *
 * @param[in] raw_json_val Non-NULL `JSON_Value *` pointer to take ownership of.
 * @param[out] out_hval Receives owned 31-bit `JSON_VAL` handle.
 * @return `FORTRAN_SERDE_OK` or error code.
 */
FORTRAN_SERDE_EXPORT FORTRAN_SERDE_NO_DISCARD fortran_serde_error_t
fortran_serde_json_adopt_raw(void *raw_json_val, fortran_serde_i32_t *out_hval);

/**
 * @brief Wraps an external `JSON_Value *` (`void *`) as a borrowed non-owning
 * 31-bit `JSON_VAL` handle.
 *
 * @param[in] raw_json_val Non-NULL borrowed `JSON_Value *` pointer.
 * @param[out] out_hval Receives borrowed 31-bit `JSON_VAL` handle.
 * @return `FORTRAN_SERDE_OK` or error code.
 */
FORTRAN_SERDE_EXPORT FORTRAN_SERDE_NO_DISCARD fortran_serde_error_t
fortran_serde_json_borrow_raw(const void *raw_json_val,
                              fortran_serde_i32_t *out_hval);

/**
 * @brief Borrows the underlying `JSON_Value *` (`void **`) from `hval` without
 * releasing or detaching `hval`.
 *
 * @param[in] hval Active `JSON_VAL` handle.
 * @param[out] out_raw_json_val Receives `JSON_Value *` pointer.
 * @return `FORTRAN_SERDE_OK` or error code.
 */
FORTRAN_SERDE_EXPORT FORTRAN_SERDE_NO_DISCARD fortran_serde_error_t
fortran_serde_json_to_raw(fortran_serde_i32_t hval, void **out_raw_json_val);

/**
 * @brief Detaches the owned `JSON_Value *` (`void **`) from `hval` for
 * zero-copy handoff to `c-rest-framework` (`c_rest_response_json_obj`).
 *
 * @param[in] hval Owned `JSON_VAL` handle (retired on success).
 * @param[out] out_raw_json_val Receives detached `JSON_Value *` pointer.
 * @return `FORTRAN_SERDE_OK` or `FORTRAN_SERDE_ERROR_OWNERSHIP_VIOLATION` /
 * error code.
 */
FORTRAN_SERDE_EXPORT FORTRAN_SERDE_NO_DISCARD fortran_serde_error_t
fortran_serde_json_detach_raw(fortran_serde_i32_t hval,
                              void **out_raw_json_val);

/* --- Serialization, RFC Standards & Scientific Array Codecs --- */

/**
 * @brief Computes the serialized byte length (excluding NUL) of `hval`.
 *
 * @param[in] hval `JSON_VAL` handle.
 * @param[in] mode `0` = compact, `1` = pretty, `2` = RFC 8785 canonical JCS.
 * @param[out] out_len Receives exact serialized byte length.
 * @return `FORTRAN_SERDE_OK` or error code.
 */
FORTRAN_SERDE_EXPORT FORTRAN_SERDE_NO_DISCARD fortran_serde_error_t
fortran_serde_json_serialized_len(fortran_serde_i32_t hval,
                                  fortran_serde_i32_t mode,
                                  fortran_serde_u32_t *out_len);

/**
 * @brief Serializes `hval` into a blank-padded Fortran `CHARACTER` buffer.
 *
 * @param[in] hval `JSON_VAL` handle.
 * @param[in] mode `0` = compact, `1` = pretty, `2` = RFC 8785 canonical JCS.
 * @param[out] out_fstr Destination Fortran buffer.
 * @param[in] fcap Capacity of `out_fstr` in bytes.
 * @param[out] out_len Optional pointer receiving exact JSON byte length.
 * @return `FORTRAN_SERDE_OK` or `FORTRAN_SERDE_ERROR_TRUNCATION` / error code.
 */
FORTRAN_SERDE_EXPORT FORTRAN_SERDE_NO_DISCARD fortran_serde_error_t
fortran_serde_json_serialize(fortran_serde_i32_t hval, fortran_serde_i32_t mode,
                             char *out_fstr, fortran_serde_u32_t fcap,
                             fortran_serde_u32_t *out_len);

/**
 * @brief Serializes `hval` to a heap-allocated NUL-terminated C string for
 * zero-extra-copy F2003/F2023 consumption (`free` via
 * `fortran_serde_json_free_cstr`).
 *
 * @param[in] hval `JSON_VAL` handle.
 * @param[in] mode `0` = compact, `1` = pretty, `2` = RFC 8785 canonical JCS.
 * @param[out] out_cstr Receives heap-allocated `char *`.
 * @param[out] out_len Optional pointer receiving string byte length.
 * @return `FORTRAN_SERDE_OK` or error code.
 */
FORTRAN_SERDE_EXPORT FORTRAN_SERDE_NO_DISCARD fortran_serde_error_t
fortran_serde_json_serialize_cstr(fortran_serde_i32_t hval,
                                  fortran_serde_i32_t mode, char **out_cstr,
                                  fortran_serde_u32_t *out_len);

/**
 * @brief Frees a C string allocated by `fortran_serde_json_serialize_cstr`.
 *
 * @param[in] cstr Heap string pointer (safe on NULL).
 * @return `FORTRAN_SERDE_OK`.
 */
FORTRAN_SERDE_EXPORT FORTRAN_SERDE_NO_DISCARD fortran_serde_error_t
fortran_serde_json_free_cstr(char *cstr);

/**
 * @brief Serializes `hval` directly to a file on disk.
 *
 * @param[in] hval `JSON_VAL` handle.
 * @param[in] path_str Destination file path (trailing blanks trimmed).
 * @param[in] path_len Byte length of `path_str`.
 * @param[in] pretty Non-zero for pretty-printed output, `0` for compact.
 * @return `FORTRAN_SERDE_OK` or error code.
 */
FORTRAN_SERDE_EXPORT FORTRAN_SERDE_NO_DISCARD fortran_serde_error_t
fortran_serde_json_serialize_file(fortran_serde_i32_t hval,
                                  const char *path_str,
                                  fortran_serde_u32_t path_len,
                                  fortran_serde_i32_t pretty);

/**
 * @brief Escapes (`unescape == 0`) or unescapes (`unescape != 0`) a single
 * RFC 6901 JSON Pointer reference token (`~` <-> `~0`, `/` <-> `~1`).
 *
 * @param[in] token_str Input token string.
 * @param[in] token_len Byte length of `token_str`.
 * @param[in] unescape `0` to escape, non-zero to unescape.
 * @param[out] out_fstr Destination blank-padded Fortran buffer.
 * @param[in] fcap Capacity of `out_fstr` in bytes.
 * @param[out] out_len Optional pointer receiving output length.
 * @return `FORTRAN_SERDE_OK` or error code.
 */
FORTRAN_SERDE_EXPORT FORTRAN_SERDE_NO_DISCARD fortran_serde_error_t
fortran_serde_json_pointer_codec(const char *token_str,
                                 fortran_serde_u32_t token_len,
                                 fortran_serde_i32_t unescape, char *out_fstr,
                                 fortran_serde_u32_t fcap,
                                 fortran_serde_u32_t *out_len);

/**
 * @brief Evaluates an RFC 6901 JSON Pointer (`"/a/b/0"`) against `hroot` and
 * returns a borrowed `JSON_VAL` handle.
 *
 * @param[in] hroot Root `JSON_VAL` handle.
 * @param[in] ptr_str RFC 6901 JSON Pointer string.
 * @param[in] ptr_len Byte length of `ptr_str`.
 * @param[out] out_hval Receives borrowed `JSON_VAL` handle.
 * @return `FORTRAN_SERDE_OK` or `FORTRAN_SERDE_ERROR_NOT_FOUND` / error code.
 */
FORTRAN_SERDE_EXPORT FORTRAN_SERDE_NO_DISCARD fortran_serde_error_t
fortran_serde_json_pointer_get(fortran_serde_i32_t hroot, const char *ptr_str,
                               fortran_serde_u32_t ptr_len,
                               fortran_serde_i32_t *out_hval);

/**
 * @brief Sets (`remove_mode == 0`) or removes (`remove_mode != 0`) a node at an
 * RFC 6901 JSON Pointer path within `hroot`.
 *
 * @param[in] hroot Mutable root `JSON_VAL` container handle.
 * @param[in] ptr_str Non-empty RFC 6901 JSON Pointer string.
 * @param[in] ptr_len Byte length of `ptr_str`.
 * @param[in] remove_mode `0` to set deep copy of `hval`, non-zero to remove.
 * @param[in] hval Value handle to set when `remove_mode == 0`.
 * @return `FORTRAN_SERDE_OK` or error code.
 */
FORTRAN_SERDE_EXPORT FORTRAN_SERDE_NO_DISCARD fortran_serde_error_t
fortran_serde_json_pointer_mutate(fortran_serde_i32_t hroot,
                                  const char *ptr_str,
                                  fortran_serde_u32_t ptr_len,
                                  fortran_serde_i32_t remove_mode,
                                  fortran_serde_i32_t hval);

/**
 * @brief Evaluates an RFC 9535 JSONPath (`"$.store.book[0].title"`) returning
 * either the first matched node (`query_all == 0`, borrowed) or a newly
 * allocated `JSONArray` of all matched nodes (`query_all != 0`, owned).
 *
 * @param[in] hroot Root `JSON_VAL` handle.
 * @param[in] path_str JSONPath query starting with `$`.
 * @param[in] path_len Byte length of `path_str`.
 * @param[in] query_all `0` for single-node `get`, non-zero for `query` array.
 * @param[out] out_hval Receives matched `JSON_VAL` handle.
 * @return `FORTRAN_SERDE_OK` or error code.
 */
FORTRAN_SERDE_EXPORT FORTRAN_SERDE_NO_DISCARD fortran_serde_error_t
fortran_serde_jsonpath_eval(fortran_serde_i32_t hroot, const char *path_str,
                            fortran_serde_u32_t path_len,
                            fortran_serde_i32_t query_all,
                            fortran_serde_i32_t *out_hval);

/**
 * @brief Applies an RFC 7396 JSON Merge Patch to `htarget`, returning a newly
 * allocated patched `JSON_VAL` handle.
 *
 * @param[in] htarget Original `JSON_VAL` handle.
 * @param[in] hpatch Merge patch `JSON_VAL` handle.
 * @param[out] out_hpatched Receives newly allocated patched `JSON_VAL` handle.
 * @return `FORTRAN_SERDE_OK` or error code.
 */
FORTRAN_SERDE_EXPORT FORTRAN_SERDE_NO_DISCARD fortran_serde_error_t
fortran_serde_json_merge_patch(fortran_serde_i32_t htarget,
                               fortran_serde_i32_t hpatch,
                               fortran_serde_i32_t *out_hpatched);

/**
 * @brief Applies an RFC 6902 JSON Patch (`add`/`remove`/`replace`/`move`/
 * `copy`/`test`) array to `hdoc`, returning
 * `FORTRAN_SERDE_ERROR_PATCH_TEST_FAILED` when a `test` assertion fails.
 *
 * @param[in] hdoc Source document `JSON_VAL` handle.
 * @param[in] hpatch_arr Patch operations `JSON_VAL` array handle.
 * @param[out] out_hpatched Receives newly allocated patched `JSON_VAL` handle.
 * @return `FORTRAN_SERDE_OK`, `FORTRAN_SERDE_ERROR_PATCH_TEST_FAILED`, or
 * error code.
 */
FORTRAN_SERDE_EXPORT FORTRAN_SERDE_NO_DISCARD fortran_serde_error_t
fortran_serde_json_patch_apply(fortran_serde_i32_t hdoc,
                               fortran_serde_i32_t hpatch_arr,
                               fortran_serde_i32_t *out_hpatched);

/**
 * @brief Computes an RFC 6902 JSON Patch diff transforming `hsrc` into `hdst`.
 *
 * @param[in] hsrc Source `JSON_VAL` handle.
 * @param[in] hdst Destination `JSON_VAL` handle.
 * @param[out] out_hpatch_arr Receives owned `JSON_VAL` array of patch ops.
 * @return `FORTRAN_SERDE_OK` or error code.
 */
FORTRAN_SERDE_EXPORT FORTRAN_SERDE_NO_DISCARD fortran_serde_error_t
fortran_serde_json_patch_diff(fortran_serde_i32_t hsrc,
                              fortran_serde_i32_t hdst,
                              fortran_serde_i32_t *out_hpatch_arr);

/**
 * @brief Validates `hinstance` against a JSON Schema Draft 2020-12 / OpenAPI
 * 3.2 `hschema` DOM handle.
 *
 * @param[in] hschema Schema `JSON_VAL` handle (`JSONObject` or `JSONBoolean`).
 * @param[in] hinstance Instance `JSON_VAL` handle to validate.
 * @return `FORTRAN_SERDE_OK`, `FORTRAN_SERDE_ERROR_SCHEMA_INVALID`, or handle
 * error code.
 */
FORTRAN_SERDE_EXPORT FORTRAN_SERDE_NO_DISCARD fortran_serde_error_t
fortran_serde_json_schema_validate(fortran_serde_i32_t hschema,
                                   fortran_serde_i32_t hinstance);

/* --- Scientific 1D Vector, 2D Column-Major Matrix & N-D Tensor Codecs --- */

/**
 * @brief Serializes a contiguous 1D `DOUBLE PRECISION` vector into a
 * `JSONArray` handle.
 *
 * @param[in] vec Contiguous `double` array (`NULL` allowed when `count == 0`).
 * @param[in] count Number of elements (`>= 0`).
 * @param[out] out_harr Receives owned `JSON_VAL` array handle.
 * @return `FORTRAN_SERDE_OK` or error code.
 */
FORTRAN_SERDE_EXPORT FORTRAN_SERDE_NO_DISCARD fortran_serde_error_t
fortran_serde_json_from_vec_f64(const double *vec, fortran_serde_i32_t count,
                                fortran_serde_i32_t *out_harr);

/**
 * @brief Deserializes a `JSONArray` handle into a Fortran `DOUBLE PRECISION`
 * vector buffer.
 *
 * @param[in] harr `JSON_VAL` array handle.
 * @param[out] out_vec Destination `double` buffer.
 * @param[in] cap Element capacity of `out_vec`.
 * @param[out] out_count Receives number of elements hydrated.
 * @return `FORTRAN_SERDE_OK`, `FORTRAN_SERDE_ERROR_BUFFER_TOO_SMALL`,
 * `FORTRAN_SERDE_ERROR_TYPE_MISMATCH`, or error code.
 */
FORTRAN_SERDE_EXPORT FORTRAN_SERDE_NO_DISCARD fortran_serde_error_t
fortran_serde_json_to_vec_f64(fortran_serde_i32_t harr, double *out_vec,
                              fortran_serde_i32_t cap,
                              fortran_serde_i32_t *out_count);

/**
 * @brief Serializes a Fortran column-major 2D `DOUBLE PRECISION` submatrix
 * `A(ld_rows, n_cols)` (`ld_rows >= n_rows`) into a nested 2D `JSONArray`
 * handle in `COL_MAJOR` or `ROW_MAJOR` wire order.
 *
 * @param[in] mat Column-major `double` buffer `A(ld_rows, n_cols)`.
 * @param[in] ld_rows Leading column stride in elements (`>= n_rows`).
 * @param[in] n_rows Active row count (`>= 0`).
 * @param[in] n_cols Active column count (`>= 0`).
 * @param[in] order `FORTRAN_SERDE_ORDER_COL_MAJOR` or `ROW_MAJOR`.
 * @param[out] out_hmat Receives owned 2D `JSON_VAL` array handle.
 * @return `FORTRAN_SERDE_OK` or error code.
 */
FORTRAN_SERDE_EXPORT FORTRAN_SERDE_NO_DISCARD fortran_serde_error_t
fortran_serde_json_from_matrix_f64(const double *mat,
                                   fortran_serde_i32_t ld_rows,
                                   fortran_serde_i32_t n_rows,
                                   fortran_serde_i32_t n_cols,
                                   fortran_serde_array_order_t order,
                                   fortran_serde_i32_t *out_hmat);

/**
 * @brief Deserializes a nested 2D `JSONArray` handle into a Fortran
 * column-major 2D `DOUBLE PRECISION` buffer `A(ld_rows, max_cols)`.
 *
 * @param[in] hmat Nested 2D `JSON_VAL` array handle.
 * @param[in] order Wire layout (`COL_MAJOR` or `ROW_MAJOR`).
 * @param[out] out_mat Destination column-major `double` buffer.
 * @param[in] ld_rows Leading column stride of `out_mat` (`>= n_rows`).
 * @param[in] max_rows Maximum rows supported (`<= ld_rows`).
 * @param[in] max_cols Maximum columns supported.
 * @param[out] out_rows Receives hydrated row count.
 * @param[out] out_cols Receives hydrated column count.
 * @return `FORTRAN_SERDE_OK` or error code.
 */
FORTRAN_SERDE_EXPORT FORTRAN_SERDE_NO_DISCARD fortran_serde_error_t
fortran_serde_json_to_matrix_f64(fortran_serde_i32_t hmat,
                                 fortran_serde_array_order_t order,
                                 double *out_mat, fortran_serde_i32_t ld_rows,
                                 fortran_serde_i32_t max_rows,
                                 fortran_serde_i32_t max_cols,
                                 fortran_serde_i32_t *out_rows,
                                 fortran_serde_i32_t *out_cols);

/**
 * @brief Serializes an N-D Fortran column-major `DOUBLE PRECISION` tensor into
 * `{"shape":[...],"order":"F","data":[...]}`.
 *
 * @param[in] data Contiguous column-major `double` tensor elements.
 * @param[in] shape Array of `rank` dimension extents (`>= 0`).
 * @param[in] rank Tensor rank (`1..15`).
 * @param[out] out_htensor Receives owned `JSON_VAL` object handle.
 * @return `FORTRAN_SERDE_OK` or error code.
 */
FORTRAN_SERDE_EXPORT FORTRAN_SERDE_NO_DISCARD fortran_serde_error_t
fortran_serde_json_from_tensor_f64(const double *data,
                                   const fortran_serde_i32_t *shape,
                                   fortran_serde_i32_t rank,
                                   fortran_serde_i32_t *out_htensor);

/**
 * @brief Deserializes a `{"shape":[...],"order":"F"|"C","data":[...]}` tensor
 * object into a contiguous Fortran column-major `DOUBLE PRECISION` buffer.
 *
 * @param[in] htensor Tensor `JSON_VAL` object handle.
 * @param[out] out_data Destination column-major `double` buffer.
 * @param[in] data_cap Element capacity of `out_data`.
 * @param[out] out_shape Destination shape array.
 * @param[in] max_rank Element capacity of `out_shape` (`1..15`).
 * @param[out] out_rank Receives tensor rank.
 * @param[out] out_total Receives total element count.
 * @return `FORTRAN_SERDE_OK` or error code.
 */
FORTRAN_SERDE_EXPORT FORTRAN_SERDE_NO_DISCARD fortran_serde_error_t
fortran_serde_json_to_tensor_f64(fortran_serde_i32_t htensor, double *out_data,
                                 fortran_serde_i32_t data_cap,
                                 fortran_serde_i32_t *out_shape,
                                 fortran_serde_i32_t max_rank,
                                 fortran_serde_i32_t *out_rank,
                                 fortran_serde_i32_t *out_total);

#ifdef __cplusplus
}
#endif /* __cplusplus */

#endif /* FORTRAN_SERDE_JSON_H */
