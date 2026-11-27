/**
 * @file fortran_serde_error.h
 * @brief Single unified strongly-typed error enumeration and introspection API
 * for fortran-serde across all C89 FFI and 12 Fortran standard layers.
 */

#ifndef FORTRAN_SERDE_ERROR_H
/** @brief Header guard for fortran_serde_error.h. */
#define FORTRAN_SERDE_ERROR_H

/* clang-format off */
#include "fortran_serde_export.h"
/* clang-format on */

#ifdef __cplusplus
extern "C" {
#endif /* __cplusplus */

/**
 * @brief Canonical error enumeration unifying `cdd_c_error_t`, `c_orm_error_t`,
 * JSON/Struct/Enum/SQL serde errors, and Fortran FFI / handle diagnostics.
 */
typedef enum fortran_serde_error {
  /** @brief Sentinel ensuring signed underlying C integer ABI. */
  FORTRAN_SERDE_ERROR_FORCE_SIGNED = -1,
  /** @brief Operation succeeded (`0`). */
  FORTRAN_SERDE_OK = 0,
  /** @brief Out-of-memory heap allocation failure. */
  FORTRAN_SERDE_ERROR_MEMORY = 1,
  /** @brief Invalid argument value or malformed option. */
  FORTRAN_SERDE_ERROR_INVALID_ARGUMENT = 2,
  /** @brief Filesystem or stream input/output error. */
  FORTRAN_SERDE_ERROR_IO = 3,
  /** @brief Host OS or driver system error. */
  FORTRAN_SERDE_ERROR_SYSTEM = 4,
  /** @brief Requested key, path, variant, type, or SQL row not found. */
  FORTRAN_SERDE_ERROR_NOT_FOUND = 5,
  /** @brief JSON, NDJSON, Pointer, JSONPath, form, or SQL syntax parse error.
   */
  FORTRAN_SERDE_ERROR_PARSE = 6,
  /** @brief Database SQL preparation or DDL/DML compilation failure. */
  FORTRAN_SERDE_ERROR_SQL = 7,
  /** @brief Prepared statement parameter binding failure. */
  FORTRAN_SERDE_ERROR_BIND = 8,
  /** @brief Prepared statement step or execution failure. */
  FORTRAN_SERDE_ERROR_STEP = 9,
  /** @brief Primary-key, unique, foreign-key, or CHECK constraint violation. */
  FORTRAN_SERDE_ERROR_CONSTRAINT = 10,
  /** @brief Database transaction begin/commit/rollback/deadlock failure. */
  FORTRAN_SERDE_ERROR_TRANSACTION = 11,
  /** @brief Exact 38-digit decimal overflow, syntax, or inexact loss. */
  FORTRAN_SERDE_ERROR_DECIMAL_OVERFLOW = 12,
  /** @brief EBCDIC / codepage transcoding failure. */
  FORTRAN_SERDE_ERROR_EBCDIC = 13,
  /** @brief Unsupported dialect, selector, or feature combination. */
  FORTRAN_SERDE_ERROR_NOT_SUPPORTED = 14,
  /** @brief JSON, struct field, or SQL column runtime type mismatch. */
  FORTRAN_SERDE_ERROR_TYPE_MISMATCH = 15,
  /** @brief 1-based Fortran index or numeric value out of valid bounds. */
  FORTRAN_SERDE_ERROR_OUT_OF_RANGE = 16,
  /** @brief Numeric narrowing or buffer size arithmetic overflow. */
  FORTRAN_SERDE_ERROR_OVERFLOW = 17,
  /** @brief Unrecognized enum wire string or integer code without `other`. */
  FORTRAN_SERDE_ERROR_UNKNOWN_ENUM_VARIANT = 18,
  /** @brief Required non-nullable struct field missing or unknown field denied.
   */
  FORTRAN_SERDE_ERROR_MISSING_REQUIRED_FIELD = 19,
  /** @brief Field constraint validation failure (min/max/length/pattern). */
  FORTRAN_SERDE_ERROR_VALIDATION_FAILED = 20,
  /** @brief JSON Schema Draft 2020-12 / OpenAPI 3.2 validation failure. */
  FORTRAN_SERDE_ERROR_SCHEMA_INVALID = 21,
  /** @brief RFC 6902 JSON Patch `test` operation assertion failed. */
  FORTRAN_SERDE_ERROR_PATCH_TEST_FAILED = 22,
  /** @brief SQL result-set or matrix column count/name mismatch. */
  FORTRAN_SERDE_ERROR_COLUMN_MISMATCH = 23,
  /** @brief Query row count exceeded caller fixed-capacity Fortran array. */
  FORTRAN_SERDE_ERROR_ROW_COUNT_EXCEEDED = 24,
  /** @brief Caller byte/element buffer capacity too small. */
  FORTRAN_SERDE_ERROR_BUFFER_TOO_SMALL = 25,
  /** @brief Fixed-length Fortran CHARACTER or Hollerith output truncated. */
  FORTRAN_SERDE_ERROR_TRUNCATION = 26,
  /** @brief Unexpected NULL pointer passed to C89 FFI entry point. */
  FORTRAN_SERDE_ERROR_NULL_POINTER = 27,
  /** @brief Zero, negative, or out-of-range integer/opaque handle. */
  FORTRAN_SERDE_ERROR_INVALID_HANDLE = 28,
  /** @brief Use-after-free or double-free detected via handle generation. */
  FORTRAN_SERDE_ERROR_STALE_HANDLE = 29,
  /** @brief Handle tag does not match expected resource kind. */
  FORTRAN_SERDE_ERROR_BAD_HANDLE_TAG = 30,
  /** @brief Tagged handle slot table exhausted (`FORTRAN_SERDE_HANDLE_CAP`). */
  FORTRAN_SERDE_ERROR_HANDLE_TABLE_FULL = 31,
  /** @brief Invalid character code (`< 0` or `> 255`) in A1/A4 Hollerith array.
   */
  FORTRAN_SERDE_ERROR_HOLLERITH_DECODE = 32,
  /** @brief TS 29113 `CFI_cdesc_t` rank does not match expected rank. */
  FORTRAN_SERDE_ERROR_DESCRIPTOR_RANK = 33,
  /** @brief TS 29113 `CFI_cdesc_t` type/elem_len/attribute invalid. */
  FORTRAN_SERDE_ERROR_DESCRIPTOR_TYPE = 34,
  /** @brief Illegal detach or mutation of a borrowed non-owning handle. */
  FORTRAN_SERDE_ERROR_OWNERSHIP_VIOLATION = 35
} fortran_serde_error_t;

/**
 * @brief Preserves `primary` when non-OK, otherwise returns `secondary`.
 *
 * @param[in] primary Primary status code.
 * @param[in] secondary Cleanup or secondary status code.
 * @return First non-OK `fortran_serde_error_t` code, or `FORTRAN_SERDE_OK`.
 */
FORTRAN_SERDE_EXPORT FORTRAN_SERDE_NO_DISCARD fortran_serde_error_t
fortran_serde_error_keep(fortran_serde_error_t primary,
                         fortran_serde_error_t secondary);

/**
 * @brief Translates a `cdd_c_error_t` status code into `fortran_serde_error_t`.
 *
 * @param[in] cdd_err Raw `cdd_c_error_t` status value.
 * @return Mapped `fortran_serde_error_t` status value.
 */
FORTRAN_SERDE_EXPORT FORTRAN_SERDE_NO_DISCARD fortran_serde_error_t
fortran_serde_error_from_cdd(fortran_serde_i32_t cdd_err);

/**
 * @brief Translates a `c_orm_error_t` status code into `fortran_serde_error_t`.
 *
 * @param[in] corm_err Raw `c_orm_error_t` status value.
 * @return Mapped `fortran_serde_error_t` status value.
 */
FORTRAN_SERDE_EXPORT FORTRAN_SERDE_NO_DISCARD fortran_serde_error_t
fortran_serde_error_from_c_orm(fortran_serde_i32_t corm_err);

/**
 * @brief Retrieves the canonical symbolic name of a `fortran_serde_error_t`.
 *
 * @param[in] err Error code to inspect.
 * @param[out] out_name Receives static NUL-terminated symbolic identifier.
 * @return `FORTRAN_SERDE_OK` on known code, `FORTRAN_SERDE_ERROR_NULL_POINTER`
 * if `out_name` is NULL, or `FORTRAN_SERDE_ERROR_INVALID_ARGUMENT` if unknown.
 */
FORTRAN_SERDE_EXPORT FORTRAN_SERDE_NO_DISCARD fortran_serde_error_t
fortran_serde_error_name(fortran_serde_error_t err, const char **out_name);

/**
 * @brief Retrieves the high-level domain category of a `fortran_serde_error_t`.
 *
 * Categories: `"ok"`, `"system"`, `"parse"`, `"sql"`, `"serde"`, `"ffi"`, or
 * `"unknown"`.
 *
 * @param[in] err Error code to classify.
 * @param[out] out_category Receives static NUL-terminated category name.
 * @return `FORTRAN_SERDE_OK` on known code, `FORTRAN_SERDE_ERROR_NULL_POINTER`
 * if `out_category` is NULL, or `FORTRAN_SERDE_ERROR_INVALID_ARGUMENT`.
 */
FORTRAN_SERDE_EXPORT FORTRAN_SERDE_NO_DISCARD fortran_serde_error_t
fortran_serde_error_category(fortran_serde_error_t err,
                             const char **out_category);

/**
 * @brief Formats a human-readable diagnostic into a blank-padded Fortran buffer
 * (`[CATEGORY] NAME: detail` or `[CATEGORY] NAME`).
 *
 * @param[in] err Error code to format.
 * @param[in] detail Optional NUL-terminated context string (may be NULL/empty).
 * @param[out] out_buf Destination character buffer (blank-padded).
 * @param[in] buf_cap Capacity of `out_buf` in bytes.
 * @param[out] out_len Optional pointer receiving logical message length.
 * @return `FORTRAN_SERDE_OK`, `FORTRAN_SERDE_ERROR_NULL_POINTER`, or
 * `FORTRAN_SERDE_ERROR_TRUNCATION` when formatted text exceeds `buf_cap`.
 */
FORTRAN_SERDE_EXPORT FORTRAN_SERDE_NO_DISCARD fortran_serde_error_t
fortran_serde_error_format(fortran_serde_error_t err, const char *detail,
                           char *out_buf, fortran_serde_u32_t buf_cap,
                           fortran_serde_u32_t *out_len);

/**
 * @brief Copies the library semantic version string into a Fortran buffer.
 *
 * @param[out] out_buf Destination character buffer (blank-padded).
 * @param[in] buf_cap Capacity of `out_buf` in bytes.
 * @param[out] out_len Optional pointer receiving logical version length.
 * @return `FORTRAN_SERDE_OK`, `FORTRAN_SERDE_ERROR_NULL_POINTER`, or
 * `FORTRAN_SERDE_ERROR_TRUNCATION`.
 */
FORTRAN_SERDE_EXPORT FORTRAN_SERDE_NO_DISCARD fortran_serde_error_t
fortran_serde_version(char *out_buf, fortran_serde_u32_t buf_cap,
                      fortran_serde_u32_t *out_len);

#ifdef __cplusplus
}
#endif /* __cplusplus */

#endif /* FORTRAN_SERDE_ERROR_H */
