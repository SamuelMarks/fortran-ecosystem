/**
 * @file fortran_serde_enum.h
 * @brief Pillar 3 — To/Fro Enum & Str FFI API: runtime enum reflection
 * descriptors, `rename_all` case transforms, per-variant renames, aliases,
 * case-insensitive matching, `skip`, `@serde(other)` fallback, Hollerith
 * `A1`/`A4`, zero-copy string views, vectorized array conversion, JSON
 * string/int codecs, and OpenAPI 3.2 `enum` schema generation.
 */

#ifndef FORTRAN_SERDE_ENUM_H
/** @brief Header guard for fortran_serde_enum.h. */
#define FORTRAN_SERDE_ENUM_H

/* clang-format off */
#include "fortran_serde_json.h"
/* clang-format on */

#ifdef __cplusplus
extern "C" {
#endif /* __cplusplus */

/**
 * @brief Creates a runtime enum reflection descriptor (`HTAG_ENUM_META`).
 *
 * @param[in] name Fortran enum type name buffer.
 * @param[in] name_len Byte length of `name`.
 * @param[in] rename_all_rule Container-level `fortran_serde_case_rule_t`.
 * @param[in] case_insensitive Non-zero to permit ASCII case-insensitive
 * deserialization fallback.
 * @param[out] out_henum Receives positive 31-bit `ENUM_META` handle.
 * @return `FORTRAN_SERDE_OK` or error code.
 */
FORTRAN_SERDE_EXPORT FORTRAN_SERDE_NO_DISCARD fortran_serde_error_t
fortran_serde_enum_create(const char *name, fortran_serde_u32_t name_len,
                          fortran_serde_case_rule_t rename_all_rule,
                          fortran_serde_i32_t case_insensitive,
                          fortran_serde_i32_t *out_henum);

/**
 * @brief Releases an `ENUM_META` handle.
 *
 * @param[in] henum `ENUM_META` handle.
 * @return `FORTRAN_SERDE_OK` or handle error code.
 */
FORTRAN_SERDE_EXPORT FORTRAN_SERDE_NO_DISCARD fortran_serde_error_t
fortran_serde_enum_free(fortran_serde_i32_t henum);

/**
 * @brief Appends a variant to `henum` and returns its 1-based variant index.
 *
 * @param[in] henum Active `ENUM_META` handle.
 * @param[in] ident Variant source identifier (e.g. `"STATUS_ACTIVE"`).
 * @param[in] ident_len Byte length of `ident`.
 * @param[in] int_val Integer enumerator value (`INTEGER` / `ENUM, BIND(C)`).
 * @param[in] explicit_wire Optional explicit wire name (`NULL` or `wire_len==0`
 * to derive automatically via `rename_all_rule`).
 * @param[in] wire_len Byte length of `explicit_wire`.
 * @param[in] skip_flag Non-zero to omit this variant from
 * serialization/parsing.
 * @param[out] out_variant_idx Optional pointer receiving 1-based variant index.
 * @return `FORTRAN_SERDE_OK` or error code.
 */
FORTRAN_SERDE_EXPORT FORTRAN_SERDE_NO_DISCARD fortran_serde_error_t
fortran_serde_enum_add_variant(fortran_serde_i32_t henum, const char *ident,
                               fortran_serde_u32_t ident_len,
                               fortran_serde_i32_t int_val,
                               const char *explicit_wire,
                               fortran_serde_u32_t wire_len,
                               fortran_serde_i32_t skip_flag,
                               fortran_serde_i32_t *out_variant_idx);

/**
 * @brief Appends an alternative deserialization alias to 1-based `variant_idx`.
 *
 * @param[in] henum Active `ENUM_META` handle.
 * @param[in] variant_idx 1-based variant index returned by `add_variant`.
 * @param[in] alias_str Alternative wire string accepted by `enum_from_str`.
 * @param[in] alias_len Byte length of `alias_str`.
 * @return `FORTRAN_SERDE_OK` or error code.
 */
FORTRAN_SERDE_EXPORT FORTRAN_SERDE_NO_DISCARD fortran_serde_error_t
fortran_serde_enum_add_alias(fortran_serde_i32_t henum,
                             fortran_serde_i32_t variant_idx,
                             const char *alias_str,
                             fortran_serde_u32_t alias_len);

/**
 * @brief Marks 1-based `variant_idx` as the `@serde(other)` catch-all fallback
 * variant (`0` clears fallback).
 *
 * @param[in] henum Active `ENUM_META` handle.
 * @param[in] variant_idx 1-based variant index, or `0` to disable fallback.
 * @return `FORTRAN_SERDE_OK` or error code.
 */
FORTRAN_SERDE_EXPORT FORTRAN_SERDE_NO_DISCARD fortran_serde_error_t
fortran_serde_enum_set_other_fallback(fortran_serde_i32_t henum,
                                      fortran_serde_i32_t variant_idx);

/**
 * @brief Registers `henum` in the global runtime enum registry (and `cdd-c`'s
 * `cdd_reflect_register_enum` table) so struct/SQL codecs can look it up by
 * name.
 *
 * @param[in] henum Active `ENUM_META` handle.
 * @return `FORTRAN_SERDE_OK` or error code.
 */
FORTRAN_SERDE_EXPORT FORTRAN_SERDE_NO_DISCARD fortran_serde_error_t
fortran_serde_enum_register(fortran_serde_i32_t henum);

/**
 * @brief Looks up a registered enum descriptor by name and returns a borrowed
 * 31-bit `ENUM_META` handle.
 *
 * @param[in] name Enum name buffer.
 * @param[in] name_len Byte length of `name`.
 * @param[out] out_henum Receives borrowed 31-bit `ENUM_META` handle.
 * @return `FORTRAN_SERDE_OK` or `FORTRAN_SERDE_ERROR_NOT_FOUND` / error code.
 */
FORTRAN_SERDE_EXPORT FORTRAN_SERDE_NO_DISCARD fortran_serde_error_t
fortran_serde_enum_find_by_name(const char *name, fortran_serde_u32_t name_len,
                                fortran_serde_i32_t *out_henum);

/**
 * @brief Clears the global runtime enum registry.
 *
 * @return `FORTRAN_SERDE_OK`.
 */
FORTRAN_SERDE_EXPORT FORTRAN_SERDE_NO_DISCARD fortran_serde_error_t
fortran_serde_enum_registry_clear(void);

/**
 * @brief Queries variant count (`variant_idx_1b == 0`) or 1-based variant
 * metadata (`int_val`, `wire_ptr`, `wire_len`, `skipped`) on `henum`.
 *
 * @param[in] henum Active `ENUM_META` handle.
 * @param[in] variant_idx_1b `0` for count-only, or `1..count` for variant info.
 * @param[out] out_count Optional pointer receiving total variant count.
 * @param[out] out_int_val Optional pointer receiving variant integer value.
 * @param[out] out_wire_ptr Optional pointer receiving borrowed wire C string.
 * @param[out] out_wire_len Optional pointer receiving wire string byte length.
 * @param[out] out_skipped Optional pointer receiving `1` if skipped, `0` else.
 * @return `FORTRAN_SERDE_OK` or `FORTRAN_SERDE_ERROR_OUT_OF_RANGE`.
 */
FORTRAN_SERDE_EXPORT FORTRAN_SERDE_NO_DISCARD fortran_serde_error_t
fortran_serde_enum_variant_info(fortran_serde_i32_t henum,
                                fortran_serde_i32_t variant_idx_1b,
                                fortran_serde_i32_t *out_count,
                                fortran_serde_i32_t *out_int_val,
                                const char **out_wire_ptr,
                                fortran_serde_u32_t *out_wire_len,
                                fortran_serde_i32_t *out_skipped);

/* --- Bidirectional Enum <-> Str, Hollerith, Array & JSON Operations --- */

/**
 * @brief Returns a zero-copy `const char *` pointer and length to the resolved
 * wire name of `int_val` (owned by `henum`, valid until `henum` is freed).
 *
 * @param[in] henum Active `ENUM_META` handle.
 * @param[in] int_val Enumerator integer value.
 * @param[out] out_ptr Receives `const char *` wire string pointer.
 * @param[out] out_len Receives exact byte length excluding NUL.
 * @return `FORTRAN_SERDE_OK` or `FORTRAN_SERDE_ERROR_UNKNOWN_ENUM_VARIANT`.
 */
FORTRAN_SERDE_EXPORT FORTRAN_SERDE_NO_DISCARD fortran_serde_error_t
fortran_serde_enum_to_str_ptr(fortran_serde_i32_t henum,
                              fortran_serde_i32_t int_val, const char **out_ptr,
                              fortran_serde_u32_t *out_len);

/**
 * @brief Converts an enum integer code into its blank-padded Fortran wire
 * string.
 *
 * @param[in] henum Active `ENUM_META` handle.
 * @param[in] int_val Enumerator integer value.
 * @param[out] out_fstr Destination Fortran character buffer.
 * @param[in] fcap Capacity of `out_fstr` in bytes.
 * @param[out] out_len Optional pointer receiving wire string byte length.
 * @return `FORTRAN_SERDE_OK`, `FORTRAN_SERDE_ERROR_UNKNOWN_ENUM_VARIANT`, or
 * `FORTRAN_SERDE_ERROR_TRUNCATION`.
 */
FORTRAN_SERDE_EXPORT FORTRAN_SERDE_NO_DISCARD fortran_serde_error_t
fortran_serde_enum_to_str(fortran_serde_i32_t henum,
                          fortran_serde_i32_t int_val, char *out_fstr,
                          fortran_serde_u32_t fcap,
                          fortran_serde_u32_t *out_len);

/**
 * @brief Parses a Fortran wire string into its enum integer value (`exact wire`
 * -> `exact alias` -> `case-insensitive` -> `@serde(other)` ->
 * `UNKNOWN_ENUM_VARIANT`).
 *
 * @param[in] henum Active `ENUM_META` handle.
 * @param[in] str Input Fortran string (trailing spaces trimmed).
 * @param[in] str_len Byte length of `str`.
 * @param[out] out_int_val Receives matched enumerator integer value.
 * @return `FORTRAN_SERDE_OK` or `FORTRAN_SERDE_ERROR_UNKNOWN_ENUM_VARIANT`.
 */
FORTRAN_SERDE_EXPORT FORTRAN_SERDE_NO_DISCARD fortran_serde_error_t
fortran_serde_enum_from_str(fortran_serde_i32_t henum, const char *str,
                            fortran_serde_u32_t str_len,
                            fortran_serde_i32_t *out_int_val);

/**
 * @brief Converts an enum integer value into an unpacked `A1` `INTEGER*4`
 * ASCII array (`FORTRAN I & II`).
 *
 * @param[in] henum Active `ENUM_META` handle.
 * @param[in] int_val Enumerator integer value.
 * @param[out] out_a1 Destination `A1` `INTEGER*4` array.
 * @param[in] cap Element capacity of `out_a1`.
 * @param[out] out_len Optional pointer receiving wire length.
 * @return `FORTRAN_SERDE_OK` or error code.
 */
FORTRAN_SERDE_EXPORT FORTRAN_SERDE_NO_DISCARD fortran_serde_error_t
fortran_serde_enum_to_a1(fortran_serde_i32_t henum, fortran_serde_i32_t int_val,
                         fortran_serde_i32_t *out_a1, fortran_serde_u32_t cap,
                         fortran_serde_u32_t *out_len);

/**
 * @brief Parses an unpacked `A1` `INTEGER*4` ASCII array into an enum integer
 * value (`FORTRAN I & II`).
 *
 * @param[in] henum Active `ENUM_META` handle.
 * @param[in] a1_codes Source `A1` `INTEGER*4` array.
 * @param[in] count Element count in `a1_codes`.
 * @param[out] out_int_val Receives matched enumerator integer value.
 * @return `FORTRAN_SERDE_OK` or error code.
 */
FORTRAN_SERDE_EXPORT FORTRAN_SERDE_NO_DISCARD fortran_serde_error_t
fortran_serde_enum_from_a1(fortran_serde_i32_t henum,
                           const fortran_serde_i32_t *a1_codes,
                           fortran_serde_u32_t count,
                           fortran_serde_i32_t *out_int_val);

/**
 * @brief Converts an enum integer value into a packed `A4` Hollerith
 * `INTEGER*4` buffer (`FORTRAN III–66`).
 *
 * @param[in] henum Active `ENUM_META` handle.
 * @param[in] int_val Enumerator integer value.
 * @param[out] out_words Destination packed `A4` `INTEGER*4` word buffer.
 * @param[in] byte_cap Capacity of `out_words` in bytes (`words * 4`).
 * @param[out] out_len Optional pointer receiving wire length.
 * @return `FORTRAN_SERDE_OK` or error code.
 */
FORTRAN_SERDE_EXPORT FORTRAN_SERDE_NO_DISCARD fortran_serde_error_t
fortran_serde_enum_to_a4(fortran_serde_i32_t henum, fortran_serde_i32_t int_val,
                         fortran_serde_i32_t *out_words,
                         fortran_serde_u32_t byte_cap,
                         fortran_serde_u32_t *out_len);

/**
 * @brief Parses a packed `A4` Hollerith `INTEGER*4` buffer into an enum integer
 * value (`FORTRAN III–66`).
 *
 * @param[in] henum Active `ENUM_META` handle.
 * @param[in] a4_words Source packed `A4` `INTEGER*4` word buffer.
 * @param[in] byte_len Active byte count in `a4_words`.
 * @param[out] out_int_val Receives matched enumerator integer value.
 * @return `FORTRAN_SERDE_OK` or error code.
 */
FORTRAN_SERDE_EXPORT FORTRAN_SERDE_NO_DISCARD fortran_serde_error_t
fortran_serde_enum_from_a4(fortran_serde_i32_t henum,
                           const fortran_serde_i32_t *a4_words,
                           fortran_serde_u32_t byte_len,
                           fortran_serde_i32_t *out_int_val);

/**
 * @brief Vectorized batch conversion from a 1D Fortran enum `INTEGER*4` array
 * into a contiguous column-major Fortran `CHARACTER(LEN=elem_stride)` array.
 *
 * @param[in] henum Active `ENUM_META` handle.
 * @param[in] int_vals Source `INTEGER*4` enum array of length `count`.
 * @param[in] count Number of elements (`>= 0`).
 * @param[out] out_str_arr Contiguous character array (`count * elem_stride`).
 * @param[in] elem_stride Fixed character byte stride per element (`>= 1`).
 * @return `FORTRAN_SERDE_OK`, `FORTRAN_SERDE_ERROR_UNKNOWN_ENUM_VARIANT`, or
 * `FORTRAN_SERDE_ERROR_TRUNCATION`.
 */
FORTRAN_SERDE_EXPORT FORTRAN_SERDE_NO_DISCARD fortran_serde_error_t
fortran_serde_enum_vec_to_str_arr(fortran_serde_i32_t henum,
                                  const fortran_serde_i32_t *int_vals,
                                  fortran_serde_i32_t count, char *out_str_arr,
                                  fortran_serde_u32_t elem_stride);

/**
 * @brief Vectorized batch conversion from a contiguous Fortran
 * `CHARACTER(LEN=elem_stride)` array into a 1D Fortran enum `INTEGER*4` array.
 *
 * @param[in] henum Active `ENUM_META` handle.
 * @param[in] str_arr Source character array (`count * elem_stride` bytes).
 * @param[in] elem_stride Fixed character byte stride per element (`>= 1`).
 * @param[in] count Number of elements (`>= 0`).
 * @param[out] out_int_vals Destination `INTEGER*4` array of length `count`.
 * @return `FORTRAN_SERDE_OK` or `FORTRAN_SERDE_ERROR_UNKNOWN_ENUM_VARIANT`.
 */
FORTRAN_SERDE_EXPORT FORTRAN_SERDE_NO_DISCARD fortran_serde_error_t
fortran_serde_enum_vec_from_str_arr(fortran_serde_i32_t henum,
                                    const char *str_arr,
                                    fortran_serde_u32_t elem_stride,
                                    fortran_serde_i32_t count,
                                    fortran_serde_i32_t *out_int_vals);

/**
 * @brief Serializes an enum value into a `JSON_VAL` handle (`JSONString` wire
 * name when `as_int == 0`, or `JSONNumber` integer when `as_int != 0`).
 *
 * @param[in] henum Active `ENUM_META` handle.
 * @param[in] int_val Enumerator integer value.
 * @param[in] as_int `0` for JSON string wire name, non-zero for JSON integer.
 * @param[out] out_hval Receives owned `JSON_VAL` handle.
 * @return `FORTRAN_SERDE_OK` or error code.
 */
FORTRAN_SERDE_EXPORT FORTRAN_SERDE_NO_DISCARD fortran_serde_error_t
fortran_serde_enum_to_json_val(fortran_serde_i32_t henum,
                               fortran_serde_i32_t int_val,
                               fortran_serde_i32_t as_int,
                               fortran_serde_i32_t *out_hval);

/**
 * @brief Deserializes a `JSON_VAL` handle (`JSONString` or `JSONNumber` when
 * `allow_int != 0`) into an enum integer value.
 *
 * @param[in] henum Active `ENUM_META` handle.
 * @param[in] hval Source `JSON_VAL` handle.
 * @param[in] allow_int Non-zero to also accept `JSONNumber` integer codes.
 * @param[out] out_int_val Receives matched enumerator integer value.
 * @return `FORTRAN_SERDE_OK`, `FORTRAN_SERDE_ERROR_TYPE_MISMATCH`, or
 * `FORTRAN_SERDE_ERROR_UNKNOWN_ENUM_VARIANT`.
 */
FORTRAN_SERDE_EXPORT FORTRAN_SERDE_NO_DISCARD fortran_serde_error_t
fortran_serde_enum_from_json_val(fortran_serde_i32_t henum,
                                 fortran_serde_i32_t hval,
                                 fortran_serde_i32_t allow_int,
                                 fortran_serde_i32_t *out_int_val);

/**
 * @brief Generates a Draft 2020-12 / OpenAPI 3.2 JSON Schema object
 * (`{"type":"string"|"integer","enum":[...]}`) for `henum`.
 *
 * @param[in] henum Active `ENUM_META` handle.
 * @param[in] as_int Non-zero for integer `enum` array, `0` for wire strings.
 * @param[out] out_hschema Receives owned `JSON_VAL` schema object handle.
 * @return `FORTRAN_SERDE_OK` or error code.
 */
FORTRAN_SERDE_EXPORT FORTRAN_SERDE_NO_DISCARD fortran_serde_error_t
fortran_serde_enum_to_json_schema(fortran_serde_i32_t henum,
                                  fortran_serde_i32_t as_int,
                                  fortran_serde_i32_t *out_hschema);

#ifdef __cplusplus
}
#endif /* __cplusplus */

#endif /* FORTRAN_SERDE_ENUM_H */
