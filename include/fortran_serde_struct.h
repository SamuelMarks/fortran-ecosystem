/**
 * @file fortran_serde_struct.h
 * @brief Pillar 2 — To/Fro Struct / Class / Record & JSON FFI API: runtime
 * offset-based (`TYPE, BIND(C)`, OOP `CLASS`, DEC `RECORD`) and slot-bound
 * (`FORTRAN I–95` `COMMON` / `EQUIVALENCE` / SOA) reflection descriptors,
 * `@serde` container & field attributes, JSON / Merge-Patch / JSON-Patch /
 * OpenAPI-Schema / `x-www-form-urlencoded` codecs, and `abstract_struct`
 * dynamic dictionary fallback.
 */

#ifndef FORTRAN_SERDE_STRUCT_H
/** @brief Header guard for fortran_serde_struct.h. */
#define FORTRAN_SERDE_STRUCT_H

/* clang-format off */
#include "fortran_serde_enum.h"
/* clang-format on */

#ifdef __cplusplus
extern "C" {
#endif /* __cplusplus */

/**
 * @brief Reflected Fortran struct/record field type discriminator.
 */
typedef enum fortran_serde_field_kind {
  /** @brief Signed 8-bit integer (`INTEGER(INT8)`). */
  FORTRAN_SERDE_FKIND_I8 = 1,
  /** @brief Signed 16-bit integer (`INTEGER*2` / `INT16`). */
  FORTRAN_SERDE_FKIND_I16 = 2,
  /** @brief Signed 32-bit integer (`INTEGER` / `INTEGER*4` / `INT32`). */
  FORTRAN_SERDE_FKIND_I32 = 3,
  /** @brief Signed 64-bit integer (`INTEGER*8` / `INT64`). */
  FORTRAN_SERDE_FKIND_I64 = 4,
  /** @brief Signed 128-bit integer (`fortran_serde_i128_t`). */
  FORTRAN_SERDE_FKIND_I128 = 5,
  /** @brief 32-bit IEEE float (`REAL` / `REAL*4` / `REAL32`). */
  FORTRAN_SERDE_FKIND_F32 = 6,
  /** @brief 64-bit IEEE double (`DOUBLE PRECISION` / `REAL*8` / `REAL64`). */
  FORTRAN_SERDE_FKIND_F64 = 7,
  /** @brief Logical boolean (`LOGICAL`, 1-byte or 4-byte width). */
  FORTRAN_SERDE_FKIND_BOOL = 8,
  /** @brief Blank-padded fixed-length Fortran `CHARACTER(LEN=N)` buffer. */
  FORTRAN_SERDE_FKIND_FSTR = 9,
  /** @brief NUL-terminated inline `char[N]` buffer. */
  FORTRAN_SERDE_FKIND_CSTR = 10,
  /** @brief Unpacked `A1` `INTEGER*4` ASCII array (`FORTRAN I & II`). */
  FORTRAN_SERDE_FKIND_A1 = 11,
  /** @brief Packed `A4` Hollerith `INTEGER*4` buffer (`FORTRAN III–66`). */
  FORTRAN_SERDE_FKIND_A4 = 12,
  /** @brief Double-precision complex (`fortran_serde_complex128_t`). */
  FORTRAN_SERDE_FKIND_COMPLEX128 = 13,
  /** @brief Exact 38-digit decimal (`fortran_serde_decimal_t`). */
  FORTRAN_SERDE_FKIND_DECIMAL = 14,
  /** @brief Enumerated `INTEGER*4` field linked to an `ENUM_META` handle. */
  FORTRAN_SERDE_FKIND_ENUM = 15,
  /** @brief Nested inline struct or bound child `RECORD_BINDING` handle. */
  FORTRAN_SERDE_FKIND_STRUCT = 16,
  /** @brief Fixed or count-bounded 1D `INTEGER*4` array. */
  FORTRAN_SERDE_FKIND_VEC_I32 = 17,
  /** @brief Fixed or count-bounded 1D `DOUBLE PRECISION` array. */
  FORTRAN_SERDE_FKIND_VEC_F64 = 18
} fortran_serde_field_kind_t;

/**
 * @brief Conditional field serialization predicate (`skip_serializing_if`).
 */
typedef enum fortran_serde_skip_if {
  /** @brief Always serialize unless `skip_ser != 0` (`0`). */
  FORTRAN_SERDE_SKIP_IF_NONE = 0,
  /** @brief Omit field when companion `is_null` flag is non-zero (`1`). */
  FORTRAN_SERDE_SKIP_IF_NULL = 1,
  /** @brief Omit field when trimmed string or array count is zero (`2`). */
  FORTRAN_SERDE_SKIP_IF_EMPTY = 2,
  /** @brief Omit field when numeric/logical value equals zero (`3`). */
  FORTRAN_SERDE_SKIP_IF_ZERO = 3
} fortran_serde_skip_if_t;

/* --- Runtime Struct / Class / Record Metadata (`HTAG_STRUCT_META`) --- */

/**
 * @brief Creates a runtime struct/record reflection descriptor.
 *
 * @param[in] name Struct/table/type identifier.
 * @param[in] name_len Byte length of `name`.
 * @param[in] byte_size Total `sizeof(struct)` for offset-based `BIND(C)` types
 * (`0` allowed for pure slot-bound legacy records).
 * @param[in] rename_all Container-level `fortran_serde_case_rule_t`.
 * @param[in] deny_unknown Non-zero to reject unknown JSON/SQL fields.
 * @param[out] out_hmeta Receives positive 31-bit `STRUCT_META` handle.
 * @return `FORTRAN_SERDE_OK` or error code.
 */
FORTRAN_SERDE_EXPORT FORTRAN_SERDE_NO_DISCARD fortran_serde_error_t
fortran_serde_struct_create(const char *name, fortran_serde_u32_t name_len,
                            fortran_serde_u32_t byte_size,
                            fortran_serde_case_rule_t rename_all,
                            fortran_serde_i32_t deny_unknown,
                            fortran_serde_i32_t *out_hmeta);

/**
 * @brief Releases a `STRUCT_META` handle.
 *
 * @param[in] hmeta `STRUCT_META` handle.
 * @return `FORTRAN_SERDE_OK` or handle error code.
 */
FORTRAN_SERDE_EXPORT FORTRAN_SERDE_NO_DISCARD fortran_serde_error_t
fortran_serde_struct_free(fortran_serde_i32_t hmeta);

/**
 * @brief Configures extended container-level `@serde` rules (`rename_all_ser`,
 * `rename_all_de`, `prefix`, `suffix`, and union `tag` field).
 *
 * @param[in] hmeta Active `STRUCT_META` handle.
 * @param[in] rename_all_ser Serialization case rule (`-1` inherits container).
 * @param[in] rename_all_de Deserialization case rule (`-1` inherits container).
 * @param[in] prefix Optional identifier prefix added before case rewrite.
 * @param[in] prefix_len Byte length of `prefix`.
 * @param[in] suffix Optional identifier suffix added before case rewrite.
 * @param[in] suffix_len Byte length of `suffix`.
 * @param[in] tag_field Optional tagged-union discriminator key.
 * @param[in] tag_len Byte length of `tag_field`.
 * @return `FORTRAN_SERDE_OK` or error code.
 */
FORTRAN_SERDE_EXPORT FORTRAN_SERDE_NO_DISCARD fortran_serde_error_t
fortran_serde_struct_set_container_opts(
    fortran_serde_i32_t hmeta, fortran_serde_i32_t rename_all_ser,
    fortran_serde_i32_t rename_all_de, const char *prefix,
    fortran_serde_u32_t prefix_len, const char *suffix,
    fortran_serde_u32_t suffix_len, const char *tag_field,
    fortran_serde_u32_t tag_len);

/**
 * @brief Appends a reflected field to `hmeta` and returns its 1-based index.
 *
 * @param[in] hmeta Active `STRUCT_META` handle.
 * @param[in] name Fortran component / variable name.
 * @param[in] name_len Byte length of `name`.
 * @param[in] kind `fortran_serde_field_kind_t` discriminator.
 * @param[in] byte_offset Field byte offset inside `TYPE, BIND(C)` (`0` if
 * slot-bound).
 * @param[in] byte_size Field storage size in bytes (`LEN` for `FSTR`, byte cap
 * for `A4`).
 * @param[in] required Non-zero if field is required during deserialization.
 * @param[out] out_field_idx Optional pointer receiving 1-based field index.
 * @return `FORTRAN_SERDE_OK` or error code.
 */
FORTRAN_SERDE_EXPORT FORTRAN_SERDE_NO_DISCARD fortran_serde_error_t
fortran_serde_struct_add_field(fortran_serde_i32_t hmeta, const char *name,
                               fortran_serde_u32_t name_len,
                               fortran_serde_field_kind_t kind,
                               fortran_serde_u32_t byte_offset,
                               fortran_serde_u32_t byte_size,
                               fortran_serde_i32_t required,
                               fortran_serde_i32_t *out_field_idx);

/**
 * @brief Configures per-field `@serde` wire names, skip rules, `flatten`,
 * companion `is_null` offset, and default JSON literal.
 *
 * @param[in] hmeta Active `STRUCT_META` handle.
 * @param[in] field_idx 1-based field index.
 * @param[in] ser_rename Optional explicit serialization wire name.
 * @param[in] ser_len Byte length of `ser_rename`.
 * @param[in] de_rename Optional explicit deserialization wire name.
 * @param[in] de_len Byte length of `de_rename`.
 * @param[in] skip_ser Non-zero to omit during serialization.
 * @param[in] skip_de Non-zero to ignore during deserialization.
 * @param[in] skip_if `fortran_serde_skip_if_t` conditional skip rule.
 * @param[in] flatten Non-zero to inline nested `FKIND_STRUCT` keys into parent.
 * @param[in] is_nullable Non-zero if JSON/SQL `null` is permitted.
 * @param[in] null_flag_offset Byte offset of `INTEGER*4` `is_null` flag inside
 * struct (`< 0` if none).
 * @param[in] default_json Optional JSON literal applied when field is absent.
 * @param[in] def_len Byte length of `default_json`.
 * @return `FORTRAN_SERDE_OK` or error code.
 */
FORTRAN_SERDE_EXPORT FORTRAN_SERDE_NO_DISCARD fortran_serde_error_t
fortran_serde_struct_field_set_serde(
    fortran_serde_i32_t hmeta, fortran_serde_i32_t field_idx,
    const char *ser_rename, fortran_serde_u32_t ser_len, const char *de_rename,
    fortran_serde_u32_t de_len, fortran_serde_i32_t skip_ser,
    fortran_serde_i32_t skip_de, fortran_serde_skip_if_t skip_if,
    fortran_serde_i32_t flatten, fortran_serde_i32_t is_nullable,
    fortran_serde_i32_t null_flag_offset, const char *default_json,
    fortran_serde_u32_t def_len);

/**
 * @brief Appends a deserialization / SQL column alias to 1-based `field_idx`.
 *
 * @param[in] hmeta Active `STRUCT_META` handle.
 * @param[in] field_idx 1-based field index.
 * @param[in] alias_str Alternative field/column name.
 * @param[in] alias_len Byte length of `alias_str`.
 * @return `FORTRAN_SERDE_OK` or error code.
 */
FORTRAN_SERDE_EXPORT FORTRAN_SERDE_NO_DISCARD fortran_serde_error_t
fortran_serde_struct_field_add_alias(fortran_serde_i32_t hmeta,
                                     fortran_serde_i32_t field_idx,
                                     const char *alias_str,
                                     fortran_serde_u32_t alias_len);

/**
 * @brief Links an `ENUM_META` or nested `STRUCT_META` handle and array bounds
 * onto 1-based `field_idx`.
 *
 * @param[in] hmeta Active `STRUCT_META` handle.
 * @param[in] field_idx 1-based field index.
 * @param[in] ref_handle `ENUM_META` (`FKIND_ENUM`) or child `STRUCT_META`
 * (`FKIND_STRUCT`) handle (`0` if none).
 * @param[in] enum_as_int Non-zero to serialize/bind `FKIND_ENUM` as integer.
 * @param[in] fixed_count Element capacity for `A1`, `VEC_I32`, or `VEC_F64`.
 * @param[in] count_offset Byte offset of `INTEGER*4` active count inside struct
 * (`< 0` uses `fixed_count`).
 * @return `FORTRAN_SERDE_OK` or error code.
 */
FORTRAN_SERDE_EXPORT FORTRAN_SERDE_NO_DISCARD fortran_serde_error_t
fortran_serde_struct_field_set_ref(fortran_serde_i32_t hmeta,
                                   fortran_serde_i32_t field_idx,
                                   fortran_serde_i32_t ref_handle,
                                   fortran_serde_i32_t enum_as_int,
                                   fortran_serde_i32_t fixed_count,
                                   fortran_serde_i32_t count_offset);

/**
 * @brief Configures numeric, length, uniqueness, and regex validation bounds
 * on 1-based `field_idx`.
 *
 * @param[in] hmeta Active `STRUCT_META` handle.
 * @param[in] field_idx 1-based field index.
 * @param[in] has_min Non-zero to enforce `min_val`.
 * @param[in] min_val Minimum numeric bound.
 * @param[in] excl_min Non-zero for strict `>` (`exclusiveMinimum`).
 * @param[in] has_max Non-zero to enforce `max_val`.
 * @param[in] max_val Maximum numeric bound.
 * @param[in] excl_max Non-zero for strict `<` (`exclusiveMaximum`).
 * @param[in] has_min_len Non-zero to enforce `min_len`.
 * @param[in] min_len Minimum string/array length.
 * @param[in] has_max_len Non-zero to enforce `max_len`.
 * @param[in] max_len Maximum string/array length.
 * @param[in] unique_items Non-zero to require unique array elements.
 * @param[in] pattern Optional substring/regex pattern (`NULL` or `0` if none).
 * @param[in] pat_len Byte length of `pattern`.
 * @return `FORTRAN_SERDE_OK` or error code.
 */
FORTRAN_SERDE_EXPORT FORTRAN_SERDE_NO_DISCARD fortran_serde_error_t
fortran_serde_struct_field_set_constraints(
    fortran_serde_i32_t hmeta, fortran_serde_i32_t field_idx,
    fortran_serde_i32_t has_min, double min_val, fortran_serde_i32_t excl_min,
    fortran_serde_i32_t has_max, double max_val, fortran_serde_i32_t excl_max,
    fortran_serde_i32_t has_min_len, fortran_serde_u32_t min_len,
    fortran_serde_i32_t has_max_len, fortran_serde_u32_t max_len,
    fortran_serde_i32_t unique_items, const char *pattern,
    fortran_serde_u32_t pat_len);

/**
 * @brief Configures SQL primary-key, uniqueness, and foreign-key metadata on
 * 1-based `field_idx` for Pillar 4 DDL/DML generation.
 *
 * @param[in] hmeta Active `STRUCT_META` handle.
 * @param[in] field_idx 1-based field index.
 * @param[in] is_pk Non-zero if column is `PRIMARY KEY`.
 * @param[in] is_unique Non-zero if column has `UNIQUE` constraint.
 * @param[in] fk_table Optional referenced parent table name.
 * @param[in] fk_tbl_len Byte length of `fk_table`.
 * @param[in] fk_col Optional referenced parent column name.
 * @param[in] fk_col_len Byte length of `fk_col`.
 * @return `FORTRAN_SERDE_OK` or error code.
 */
FORTRAN_SERDE_EXPORT FORTRAN_SERDE_NO_DISCARD fortran_serde_error_t
fortran_serde_struct_field_set_sql(
    fortran_serde_i32_t hmeta, fortran_serde_i32_t field_idx,
    fortran_serde_i32_t is_pk, fortran_serde_i32_t is_unique,
    const char *fk_table, fortran_serde_u32_t fk_tbl_len, const char *fk_col,
    fortran_serde_u32_t fk_col_len);

/**
 * @brief Registers `hmeta` in the global named struct registry.
 *
 * @param[in] hmeta Active `STRUCT_META` handle.
 * @return `FORTRAN_SERDE_OK` or error code.
 */
FORTRAN_SERDE_EXPORT FORTRAN_SERDE_NO_DISCARD fortran_serde_error_t
fortran_serde_struct_register(fortran_serde_i32_t hmeta);

/**
 * @brief Looks up a registered `STRUCT_META` handle by struct/table name.
 *
 * @param[in] name Struct/table name.
 * @param[in] name_len Byte length of `name`.
 * @param[out] out_hmeta Receives borrowed `STRUCT_META` handle.
 * @return `FORTRAN_SERDE_OK` or `FORTRAN_SERDE_ERROR_NOT_FOUND` / error code.
 */
FORTRAN_SERDE_EXPORT FORTRAN_SERDE_NO_DISCARD fortran_serde_error_t
fortran_serde_struct_find_by_name(const char *name,
                                  fortran_serde_u32_t name_len,
                                  fortran_serde_i32_t *out_hmeta);

/**
 * @brief Clears the global named struct registry.
 *
 * @return `FORTRAN_SERDE_OK`.
 */
FORTRAN_SERDE_EXPORT FORTRAN_SERDE_NO_DISCARD fortran_serde_error_t
fortran_serde_struct_registry_clear(void);

/* --- Slot-Bound Record (`HTAG_RECORD_BINDING`) for `FORTRAN I–95` & SOA --- */

/**
 * @brief Creates a slot-bound record handle (`RECORD_BINDING`) associated with
 * `hmeta` so pre-`ISO_C_BINDING` `COMMON`, `EQUIVALENCE`, local variables, or
 * SOA parallel column arrays participate in full Struct<->JSON and Struct<->SQL
 * serde.
 *
 * @param[in] hmeta Associated `STRUCT_META` handle.
 * @param[out] out_hrec Receives positive 31-bit `RECORD_BINDING` handle.
 * @return `FORTRAN_SERDE_OK` or error code.
 */
FORTRAN_SERDE_EXPORT FORTRAN_SERDE_NO_DISCARD fortran_serde_error_t
fortran_serde_record_create(fortran_serde_i32_t hmeta,
                            fortran_serde_i32_t *out_hrec);

/**
 * @brief Releases a `RECORD_BINDING` handle.
 *
 * @param[in] hrec `RECORD_BINDING` handle.
 * @return `FORTRAN_SERDE_OK` or handle error code.
 */
FORTRAN_SERDE_EXPORT FORTRAN_SERDE_NO_DISCARD fortran_serde_error_t
fortran_serde_record_free(fortran_serde_i32_t hrec);

/**
 * @brief Binds a single-record variable/slot (or SOA column buffer when
 * `soa_elem_stride > 0`) onto 1-based `field_idx` of `hrec`.
 *
 * @param[in] hrec Active `RECORD_BINDING` handle.
 * @param[in] field_idx 1-based field index in `hrec`'s `STRUCT_META`.
 * @param[in,out] data_ptr Address of Fortran variable, `COMMON` member,
 * `EQUIVALENCE` slot, or SOA column array base.
 * @param[in] cap_or_len Character byte length (`FSTR`/`A4`) or element capacity
 * (`A1`/`VEC_*`; `0` inherits field `byte_size`/`fixed_count`).
 * @param[in] soa_elem_stride Byte stride between consecutive rows when `hrec`
 * binds a Structure-of-Arrays (SOA) column (`0` for scalar single-record slot).
 * @param[in,out] null_flag_ptr Optional `INTEGER*4` `is_null` flag (or SOA
 * `is_null(1:N)` array).
 * @param[in,out] count_ptr Optional `INTEGER*4` active array length slot for
 * `VEC_I32`/`VEC_F64`.
 * @return `FORTRAN_SERDE_OK` or error code.
 */
FORTRAN_SERDE_EXPORT FORTRAN_SERDE_NO_DISCARD fortran_serde_error_t
fortran_serde_record_bind_slot(fortran_serde_i32_t hrec,
                               fortran_serde_i32_t field_idx, void *data_ptr,
                               fortran_serde_u32_t cap_or_len,
                               fortran_serde_u32_t soa_elem_stride,
                               fortran_serde_i32_t *null_flag_ptr,
                               fortran_serde_i32_t *count_ptr);

/* --- Bidirectional Struct / Class / Record <-> JSON Operations --- */

/**
 * @brief Serializes a single struct (`base_ptr != NULL`) or slot-bound record
 * (`hrec > 0`) into an owned `JSON_VAL` (`JSONObject`) handle.
 *
 * @param[in] hmeta `STRUCT_META` handle.
 * @param[in] base_ptr Pointer to `TYPE, BIND(C)` / `RECORD` instance (or NULL
 * when `hrec > 0`).
 * @param[in] hrec `RECORD_BINDING` handle (`0` when using `base_ptr`).
 * @param[out] out_hval Receives owned `JSON_VAL` object handle.
 * @return `FORTRAN_SERDE_OK` or error code.
 */
FORTRAN_SERDE_EXPORT FORTRAN_SERDE_NO_DISCARD fortran_serde_error_t
fortran_serde_struct_to_json_val(fortran_serde_i32_t hmeta,
                                 const void *base_ptr, fortran_serde_i32_t hrec,
                                 fortran_serde_i32_t *out_hval);

/**
 * @brief Serializes a single struct or slot-bound record directly into a
 * blank-padded Fortran JSON string (`mode`: `0` compact, `1` pretty, `2` JCS).
 *
 * @param[in] hmeta `STRUCT_META` handle.
 * @param[in] base_ptr Pointer to `TYPE, BIND(C)` instance (or NULL if
 * `hrec>0`).
 * @param[in] hrec `RECORD_BINDING` handle (`0` when using `base_ptr`).
 * @param[in] mode `0` compact, `1` pretty, `2` canonical RFC 8785 JCS.
 * @param[out] out_fstr Destination Fortran buffer.
 * @param[in] fcap Capacity of `out_fstr` in bytes.
 * @param[out] out_len Optional pointer receiving JSON byte length.
 * @return `FORTRAN_SERDE_OK` or error code.
 */
FORTRAN_SERDE_EXPORT FORTRAN_SERDE_NO_DISCARD fortran_serde_error_t
fortran_serde_struct_to_json_str(fortran_serde_i32_t hmeta,
                                 const void *base_ptr, fortran_serde_i32_t hrec,
                                 fortran_serde_i32_t mode, char *out_fstr,
                                 fortran_serde_u32_t fcap,
                                 fortran_serde_u32_t *out_len);

/**
 * @brief Deserializes and validates a `JSON_VAL` (`JSONObject`) handle into a
 * struct (`out_base != NULL`) or slot-bound record (`hrec > 0`).
 *
 * @param[in] hmeta `STRUCT_META` handle.
 * @param[in] hval Source `JSON_VAL` object handle.
 * @param[in,out] out_base Target `TYPE, BIND(C)` pointer (or NULL if `hrec>0`).
 * @param[in] hrec Target `RECORD_BINDING` handle (`0` when using `out_base`).
 * @return `FORTRAN_SERDE_OK` or error code.
 */
FORTRAN_SERDE_EXPORT FORTRAN_SERDE_NO_DISCARD fortran_serde_error_t
fortran_serde_struct_from_json_val(fortran_serde_i32_t hmeta,
                                   fortran_serde_i32_t hval, void *out_base,
                                   fortran_serde_i32_t hrec);

/**
 * @brief Parses JSON text and deserializes into a struct or slot-bound record.
 *
 * @param[in] hmeta `STRUCT_META` handle.
 * @param[in] json_str Fortran JSON text buffer.
 * @param[in] json_len Byte length of `json_str`.
 * @param[in,out] out_base Target `TYPE, BIND(C)` pointer (or NULL if `hrec>0`).
 * @param[in] hrec Target `RECORD_BINDING` handle (`0` when using `out_base`).
 * @return `FORTRAN_SERDE_OK` or error code.
 */
FORTRAN_SERDE_EXPORT FORTRAN_SERDE_NO_DISCARD fortran_serde_error_t
fortran_serde_struct_from_json_str(fortran_serde_i32_t hmeta,
                                   const char *json_str,
                                   fortran_serde_u32_t json_len, void *out_base,
                                   fortran_serde_i32_t hrec);

/**
 * @brief Serializes an AOS struct array (`aos_base` + `elem_stride`) OR an SOA
 * column record (`hrec_soa`) into a `JSONArray` handle.
 *
 * @param[in] hmeta `STRUCT_META` handle.
 * @param[in] aos_base Contiguous AOS struct array base (or NULL for SOA).
 * @param[in] elem_stride Byte stride per AOS struct (`0` uses `meta.size`).
 * @param[in] hrec_soa SOA `RECORD_BINDING` handle (`0` for AOS).
 * @param[in] count Number of records (`>= 0`).
 * @param[out] out_harr Receives owned `JSON_VAL` array handle.
 * @return `FORTRAN_SERDE_OK` or error code.
 */
FORTRAN_SERDE_EXPORT FORTRAN_SERDE_NO_DISCARD fortran_serde_error_t
fortran_serde_struct_array_to_json(fortran_serde_i32_t hmeta,
                                   const void *aos_base,
                                   fortran_serde_u32_t elem_stride,
                                   fortran_serde_i32_t hrec_soa,
                                   fortran_serde_i32_t count,
                                   fortran_serde_i32_t *out_harr);

/**
 * @brief Deserializes a `JSONArray` handle into an AOS struct array or SOA
 * parallel column record binding.
 *
 * @param[in] hmeta `STRUCT_META` handle.
 * @param[in] harr Source `JSON_VAL` array handle.
 * @param[out] out_aos_base Target AOS struct array base (or NULL for SOA).
 * @param[in] elem_stride Byte stride per AOS struct (`0` uses `meta.size`).
 * @param[in] hrec_soa Target SOA `RECORD_BINDING` handle (`0` for AOS).
 * @param[in] max_elems Maximum element capacity.
 * @param[out] out_count Receives number of records deserialized.
 * @return `FORTRAN_SERDE_OK`, `FORTRAN_SERDE_ERROR_ROW_COUNT_EXCEEDED`, or
 * error code.
 */
FORTRAN_SERDE_EXPORT FORTRAN_SERDE_NO_DISCARD fortran_serde_error_t
fortran_serde_struct_array_from_json(
    fortran_serde_i32_t hmeta, fortran_serde_i32_t harr, void *out_aos_base,
    fortran_serde_u32_t elem_stride, fortran_serde_i32_t hrec_soa,
    fortran_serde_i32_t max_elems, fortran_serde_i32_t *out_count);

/**
 * @brief Validates all non-skipped field constraints on a struct or record.
 *
 * @param[in] hmeta `STRUCT_META` handle.
 * @param[in] base_ptr Struct pointer (or NULL when `hrec > 0`).
 * @param[in] hrec `RECORD_BINDING` handle (`0` when using `base_ptr`).
 * @return `FORTRAN_SERDE_OK` or `FORTRAN_SERDE_ERROR_VALIDATION_FAILED`.
 */
FORTRAN_SERDE_EXPORT FORTRAN_SERDE_NO_DISCARD fortran_serde_error_t
fortran_serde_struct_validate(fortran_serde_i32_t hmeta, const void *base_ptr,
                              fortran_serde_i32_t hrec);

/**
 * @brief Computes an RFC 7396 JSON Merge Patch transforming record `A` into
 * record `B`.
 *
 * @param[in] hmeta `STRUCT_META` handle.
 * @param[in] base_a Source struct pointer `A` (or NULL when `hrec_a > 0`).
 * @param[in] hrec_a Source `RECORD_BINDING` `A` (`0` when using `base_a`).
 * @param[in] base_b Target struct pointer `B` (or NULL when `hrec_b > 0`).
 * @param[in] hrec_b Target `RECORD_BINDING` `B` (`0` when using `base_b`).
 * @param[out] out_hpatch Receives owned `JSON_VAL` merge-patch object handle.
 * @return `FORTRAN_SERDE_OK` or error code.
 */
FORTRAN_SERDE_EXPORT FORTRAN_SERDE_NO_DISCARD fortran_serde_error_t
fortran_serde_struct_diff_merge_patch(fortran_serde_i32_t hmeta,
                                      const void *base_a,
                                      fortran_serde_i32_t hrec_a,
                                      const void *base_b,
                                      fortran_serde_i32_t hrec_b,
                                      fortran_serde_i32_t *out_hpatch);

/**
 * @brief Applies an RFC 7396 Merge Patch (`is_rfc6902 == 0`) or RFC 6902 JSON
 * Patch array (`is_rfc6902 != 0`) directly onto a live Fortran struct/record.
 *
 * @param[in] hmeta `STRUCT_META` handle.
 * @param[in,out] io_base Mutable struct pointer (or NULL when `hrec > 0`).
 * @param[in] hrec Mutable `RECORD_BINDING` handle (`0` when using `io_base`).
 * @param[in] hpatch Merge-patch object or RFC 6902 patch-op array `JSON_VAL`.
 * @param[in] is_rfc6902 `0` for RFC 7396 Merge Patch, non-zero for RFC 6902.
 * @return `FORTRAN_SERDE_OK` or error code.
 */
FORTRAN_SERDE_EXPORT FORTRAN_SERDE_NO_DISCARD fortran_serde_error_t
fortran_serde_struct_apply_patch(fortran_serde_i32_t hmeta, void *io_base,
                                 fortran_serde_i32_t hrec,
                                 fortran_serde_i32_t hpatch,
                                 fortran_serde_i32_t is_rfc6902);

/**
 * @brief Generates a Draft 2020-12 / OpenAPI 3.2 `JSONObject` schema from
 * `hmeta`.
 *
 * @param[in] hmeta `STRUCT_META` handle.
 * @param[out] out_hschema Receives owned `JSON_VAL` schema object handle.
 * @return `FORTRAN_SERDE_OK` or error code.
 */
FORTRAN_SERDE_EXPORT FORTRAN_SERDE_NO_DISCARD fortran_serde_error_t
fortran_serde_struct_to_json_schema(fortran_serde_i32_t hmeta,
                                    fortran_serde_i32_t *out_hschema);

/**
 * @brief Serializes a flat/scalar struct or record into an RFC 3986
 * `application/x-www-form-urlencoded` string (`key1=val1&key2=val2`).
 *
 * @param[in] hmeta `STRUCT_META` handle.
 * @param[in] base_ptr Struct pointer (or NULL when `hrec > 0`).
 * @param[in] hrec `RECORD_BINDING` handle (`0` when using `base_ptr`).
 * @param[out] out_fstr Destination Fortran buffer.
 * @param[in] fcap Capacity of `out_fstr` in bytes.
 * @param[out] out_len Optional pointer receiving encoded string length.
 * @return `FORTRAN_SERDE_OK` or error code.
 */
FORTRAN_SERDE_EXPORT FORTRAN_SERDE_NO_DISCARD fortran_serde_error_t
fortran_serde_struct_to_form_urlencoded(
    fortran_serde_i32_t hmeta, const void *base_ptr, fortran_serde_i32_t hrec,
    char *out_fstr, fortran_serde_u32_t fcap, fortran_serde_u32_t *out_len);

/**
 * @brief Deserializes an `application/x-www-form-urlencoded` query/body string
 * into a Fortran struct or slot-bound record.
 *
 * @param[in] hmeta `STRUCT_META` handle.
 * @param[in] form_str URL-encoded query/form string.
 * @param[in] form_len Byte length of `form_str`.
 * @param[in,out] out_base Target struct pointer (or NULL when `hrec > 0`).
 * @param[in] hrec Target `RECORD_BINDING` handle (`0` when using `out_base`).
 * @return `FORTRAN_SERDE_OK` or error code.
 */
FORTRAN_SERDE_EXPORT FORTRAN_SERDE_NO_DISCARD fortran_serde_error_t
fortran_serde_struct_from_form_urlencoded(fortran_serde_i32_t hmeta,
                                          const char *form_str,
                                          fortran_serde_u32_t form_len,
                                          void *out_base,
                                          fortran_serde_i32_t hrec);

/* --- Schema-Less Dynamic Record (`cdd_c_abstract_struct_t` Fallback) --- */

/**
 * @brief Creates a dynamic key-value `ABSTRACT_STRUCT` handle (`is_array == 0`)
 * or `ABSTRACT_ARRAY` row collection handle (`is_array != 0`).
 *
 * @param[in] is_array `0` for `cdd_c_abstract_struct_t`, non-zero for array.
 * @param[out] out_habst Receives positive 31-bit handle.
 * @return `FORTRAN_SERDE_OK` or error code.
 */
FORTRAN_SERDE_EXPORT FORTRAN_SERDE_NO_DISCARD fortran_serde_error_t
fortran_serde_abstract_create(fortran_serde_i32_t is_array,
                              fortran_serde_i32_t *out_habst);

/**
 * @brief Releases an `ABSTRACT_STRUCT` or `ABSTRACT_ARRAY` handle.
 *
 * @param[in] habst Handle to release.
 * @return `FORTRAN_SERDE_OK` or handle error code.
 */
FORTRAN_SERDE_EXPORT FORTRAN_SERDE_NO_DISCARD fortran_serde_error_t
fortran_serde_abstract_free(fortran_serde_i32_t habst);

/**
 * @brief Sets (`is_set != 0`) or gets (`is_set == 0`) a typed property on an
 * `ABSTRACT_STRUCT` handle (`vtype`: `0` NULL, `1` i64, `2` f64, `3` string).
 *
 * @param[in] habst Active `ABSTRACT_STRUCT` handle.
 * @param[in] is_set Non-zero to set, `0` to get.
 * @param[in] key Property name.
 * @param[in] key_len Byte length of `key`.
 * @param[in,out] io_vtype Input variant kind when setting; receives actual
 * variant kind (`0..3`) when getting.
 * @param[in,out] io_i64 Input/output 64-bit integer value.
 * @param[in,out] io_f64 Input/output double value.
 * @param[in,out] io_str Input/output Fortran string buffer.
 * @param[in] str_cap_or_len Byte length (`is_set != 0`) or capacity (`0`).
 * @param[out] out_str_len Optional pointer receiving string length on get.
 * @return `FORTRAN_SERDE_OK` or error code.
 */
FORTRAN_SERDE_EXPORT FORTRAN_SERDE_NO_DISCARD fortran_serde_error_t
fortran_serde_abstract_kv(fortran_serde_i32_t habst, fortran_serde_i32_t is_set,
                          const char *key, fortran_serde_u32_t key_len,
                          fortran_serde_i32_t *io_vtype,
                          fortran_serde_i64_t *io_i64, double *io_f64,
                          char *io_str, fortran_serde_u32_t str_cap_or_len,
                          fortran_serde_u32_t *out_str_len);

/**
 * @brief Appends a deep copy of `habst_item` to `habst_arr` (`mode == 0`),
 * queries row count (`mode == 1`), or borrows 1-based row `idx_1b` (`mode==2`).
 *
 * @param[in] habst_arr Active `ABSTRACT_ARRAY` handle.
 * @param[in] mode `0` append, `1` count, `2` borrow row at `idx_1b`.
 * @param[in] idx_or_item `habst_item` (`mode==0`) or 1-based row (`mode==2`).
 * @param[out] out_val Receives row count (`mode==1`) or borrowed handle (`2`).
 * @return `FORTRAN_SERDE_OK` or error code.
 */
FORTRAN_SERDE_EXPORT FORTRAN_SERDE_NO_DISCARD fortran_serde_error_t
fortran_serde_abstract_array_op(fortran_serde_i32_t habst_arr,
                                fortran_serde_i32_t mode,
                                fortran_serde_i32_t idx_or_item,
                                fortran_serde_i32_t *out_val);

/**
 * @brief Serializes an `ABSTRACT_STRUCT` or `ABSTRACT_ARRAY` handle to JSON
 * (`to_json != 0`) or parses JSON into a new `ABSTRACT_STRUCT` (`to_json==0`).
 *
 * @param[in,out] io_habst Input handle (`to_json!=0`) or output handle (`0`).
 * @param[in] to_json Non-zero to serialize to `io_json`, `0` to parse.
 * @param[in,out] io_json Input JSON buffer (`0`) or output buffer (`!=0`).
 * @param[in] json_cap_or_len Capacity (`!=0`) or input length (`0`).
 * @param[out] out_len Optional pointer receiving serialized JSON length.
 * @return `FORTRAN_SERDE_OK` or error code.
 */
FORTRAN_SERDE_EXPORT FORTRAN_SERDE_NO_DISCARD fortran_serde_error_t
fortran_serde_abstract_json(fortran_serde_i32_t *io_habst,
                            fortran_serde_i32_t to_json, char *io_json,
                            fortran_serde_u32_t json_cap_or_len,
                            fortran_serde_u32_t *out_len);

#ifdef __cplusplus
}
#endif /* __cplusplus */

#endif /* FORTRAN_SERDE_STRUCT_H */
