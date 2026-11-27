/**
 * @file fortran_serde_struct_internal.h
 * @brief Internal ISO C89 struct/record reflection structures and field
 * resolution prototypes shared between Pillar 2 (`fortran_serde_struct_*.c`)
 * and Pillar 4 (`fortran_serde_sql_*.c`).
 */

#ifndef FORTRAN_SERDE_STRUCT_INTERNAL_H
/** @brief Header guard for fortran_serde_struct_internal.h. */
#define FORTRAN_SERDE_STRUCT_INTERNAL_H

/* clang-format off */
#include "fortran_serde_internal.h"
#include "fortran_serde_struct.h"
/* clang-format on */

#ifdef __cplusplus
extern "C" {
#endif /* __cplusplus */

/**
 * @brief Internal per-field reflection and `@serde`/SQL constraint descriptor.
 */
struct fs_field_meta {
  /** @brief Fortran component / variable identifier. */
  char *name;
  /** @brief Optional explicit serialization wire name override. */
  char *explicit_ser;
  /** @brief Optional explicit deserialization wire name override. */
  char *explicit_de;
  /** @brief Effective serialization wire / SQL column name. */
  char *ser_wire;
  /** @brief Effective deserialization wire / SQL column name. */
  char *de_wire;
  /** @brief Array of alternative deserialization aliases. */
  char **aliases;
  /** @brief Count of strings in `aliases`. */
  size_t n_aliases;
  /** @brief Optional JSON literal string applied when key is absent. */
  char *default_json;
  /** @brief Optional substring / I-Regexp validation pattern. */
  char *pattern;
  /** @brief Optional SQL foreign-key target table name. */
  char *fk_table;
  /** @brief Optional SQL foreign-key target column name. */
  char *fk_col;
  /** @brief Field data type discriminator. */
  fortran_serde_field_kind_t kind;
  /** @brief Byte offset within `TYPE, BIND(C)` struct (`0` if slot-bound). */
  size_t byte_offset;
  /** @brief Storage size in bytes (`LEN` for `FSTR`, byte cap for `A4`). */
  size_t byte_size;
  /** @brief Linked `ENUM_META` or child `STRUCT_META` 31-bit handle (`0`=none).
   */
  fortran_serde_i32_t ref_handle;
  /** @brief Non-zero to encode `FKIND_ENUM` as integer instead of wire str. */
  int enum_as_int;
  /** @brief Fixed element capacity for `A1`, `VEC_I32`, or `VEC_F64`. */
  fortran_serde_i32_t fixed_count;
  /** @brief Byte offset of `INTEGER*4` active count (`< 0` uses `fixed_count`).
   */
  fortran_serde_i32_t count_offset;
  /** @brief Non-zero if required when absent and no `default_json`. */
  int required;
  /** @brief Non-zero to omit during serialization. */
  int skip_ser;
  /** @brief Non-zero to ignore during deserialization. */
  int skip_de;
  /** @brief Conditional `skip_serializing_if` predicate. */
  fortran_serde_skip_if_t skip_if;
  /** @brief Non-zero to flatten nested `FKIND_STRUCT` keys into parent. */
  int flatten;
  /** @brief Non-zero if JSON `null` / SQL `NULL` is allowed. */
  int is_nullable;
  /** @brief Byte offset of `INTEGER*4` `is_null` flag (`< 0` if none). */
  fortran_serde_i32_t null_flag_offset;
  /** @brief Non-zero if minimum numeric bound is active. */
  int has_min;
  /** @brief Non-zero for strict `>` (`exclusiveMinimum`). */
  int excl_min;
  /** @brief Minimum numeric bound. */
  double min_val;
  /** @brief Non-zero if maximum numeric bound is active. */
  int has_max;
  /** @brief Non-zero for strict `<` (`exclusiveMaximum`). */
  int excl_max;
  /** @brief Maximum numeric bound. */
  double max_val;
  /** @brief Non-zero if minimum string/array length is active. */
  int has_min_len;
  /** @brief Minimum string/array length. */
  size_t min_len;
  /** @brief Non-zero if maximum string/array length is active. */
  int has_max_len;
  /** @brief Maximum string/array length. */
  size_t max_len;
  /** @brief Non-zero if array elements must be pairwise distinct. */
  int unique_items;
  /** @brief Non-zero if SQL `PRIMARY KEY` column. */
  int is_pk;
  /** @brief Non-zero if SQL `UNIQUE` column. */
  int is_unique;
};

/**
 * @brief Internal container reflection descriptor (`HTAG_STRUCT_META`).
 */
struct fs_struct_meta {
  /** @brief Struct / derived-type / SQL table identifier. */
  char *name;
  /** @brief Optional identifier prefix before case transformation. */
  char *prefix;
  /** @brief Optional identifier suffix before case transformation. */
  char *suffix;
  /** @brief Optional tagged-union discriminator key name. */
  char *tag_field;
  /** @brief Total `sizeof(struct)` in bytes for `TYPE, BIND(C)` AOS arrays. */
  size_t byte_size;
  /** @brief Default container case transformation rule. */
  fortran_serde_case_rule_t rename_all;
  /** @brief Serialization case rule override (`-1` inherits `rename_all`). */
  fortran_serde_i32_t rename_all_ser;
  /** @brief Deserialization case rule override (`-1` inherits `rename_all`). */
  fortran_serde_i32_t rename_all_de;
  /** @brief Non-zero to reject unknown JSON keys during deserialization. */
  int deny_unknown;
  /** @brief Non-zero while stored in the global named struct registry. */
  int is_registered;
  /** @brief Dynamic array of reflected fields. */
  struct fs_field_meta *fields;
  /** @brief Active number of fields in `fields`. */
  size_t n_fields;
  /** @brief Allocated capacity of `fields`. */
  size_t field_cap;
};

/**
 * @brief Single bound variable or SOA column slot inside `fs_record_binding`.
 */
struct fs_slot_entry {
  /** @brief Pointer to Fortran scalar/buffer or SOA column base. */
  void *data_ptr;
  /** @brief Character byte length or element capacity override (`0`=default).
   */
  size_t cap_or_len;
  /** @brief Per-row byte stride for SOA columns (`0` for single-record slot).
   */
  size_t soa_elem_stride;
  /** @brief Optional companion `INTEGER*4` `is_null` flag (or SOA array). */
  fortran_serde_i32_t *null_flag_ptr;
  /** @brief Optional companion `INTEGER*4` active array count pointer. */
  fortran_serde_i32_t *count_ptr;
};

/**
 * @brief Slot-bound legacy / SOA record descriptor (`HTAG_RECORD_BINDING`).
 */
struct fs_record_binding {
  /** @brief Associated `STRUCT_META` 31-bit handle. */
  fortran_serde_i32_t hmeta;
  /** @brief Array of bound field slots indexed `0..n_slots-1`. */
  struct fs_slot_entry *slots;
  /** @brief Number of allocated slots in `slots`. */
  size_t n_slots;
};

/**
 * @brief Resolves a `STRUCT_META` 31-bit handle into `struct fs_struct_meta *`.
 *
 * @param[in] hmeta `STRUCT_META` handle.
 * @param[out] out_meta Receives `struct fs_struct_meta *`.
 * @return `FORTRAN_SERDE_OK` or handle error code.
 */
FORTRAN_SERDE_NO_DISCARD fortran_serde_error_t
fs_get_struct_meta(fortran_serde_i32_t hmeta, struct fs_struct_meta **out_meta);

/**
 * @brief Resolves a `RECORD_BINDING` handle into `struct fs_record_binding *`.
 *
 * @param[in] hrec `RECORD_BINDING` handle.
 * @param[out] out_rec Receives `struct fs_record_binding *`.
 * @return `FORTRAN_SERDE_OK` or handle error code.
 */
FORTRAN_SERDE_NO_DISCARD fortran_serde_error_t fs_get_record_binding(
    fortran_serde_i32_t hrec, struct fs_record_binding **out_rec);

/**
 * @brief Computes data, capacity, null-flag, and count pointers for 0-based
 * `field_idx0` at `row_idx` (supporting both offset-based `base_ptr` and
 * single/SOA `rec`).
 *
 * @param[in] smeta Struct metadata.
 * @param[in] field_idx0 0-based field index.
 * @param[in] base_ptr Offset-based struct pointer (when `rec == NULL`).
 * @param[in] rec Slot-bound record (when `rec != NULL`).
 * @param[in] row_idx 0-based SOA row index (`0` for single record).
 * @param[out] out_data_ptr Receives resolved field memory address.
 * @param[out] out_cap Receives byte size or element capacity.
 * @param[out] out_null_ptr Receives optional `INTEGER*4 *` null flag address.
 * @param[out] out_count_ptr Receives optional `INTEGER*4 *` array count addr.
 * @return `FORTRAN_SERDE_OK` or `FORTRAN_SERDE_ERROR_NULL_POINTER`.
 */
FORTRAN_SERDE_NO_DISCARD fortran_serde_error_t fs_resolve_field_ptrs(
    const struct fs_struct_meta *smeta, size_t field_idx0, const void *base_ptr,
    const struct fs_record_binding *rec, size_t row_idx, void **out_data_ptr,
    size_t *out_cap, fortran_serde_i32_t **out_null_ptr,
    fortran_serde_i32_t **out_count_ptr);

/**
 * @brief Finds 0-based field index matching `wire_key` (`de_wire`, `ser_wire`,
 * `name`, or `aliases`).
 *
 * @param[in] smeta Struct metadata.
 * @param[in] wire_key Candidate key/column name.
 * @param[in] case_insensitive Non-zero to fall back to ASCII CI match.
 * @param[out] out_idx0 Receives matched 0-based field index.
 * @return `FORTRAN_SERDE_OK` or `FORTRAN_SERDE_ERROR_NOT_FOUND`.
 */
FORTRAN_SERDE_NO_DISCARD fortran_serde_error_t
fs_find_field_by_wire(const struct fs_struct_meta *smeta, const char *wire_key,
                      int case_insensitive, size_t *out_idx0);

/**
 * @brief ASCII case-insensitive string equality check.
 *
 * @param[in] a First string.
 * @param[in] b Second string.
 * @return `FORTRAN_SERDE_OK` if equal ignoring ASCII case, else
 * `FORTRAN_SERDE_ERROR_NOT_FOUND`.
 */
FORTRAN_SERDE_NO_DISCARD fortran_serde_error_t fs_ci_equal(const char *a,
                                                           const char *b);

/**
 * @brief Validates a single resolved field value against its numeric, length,
 * uniqueness, and regex constraints.
 *
 * @param[in] smeta Parent struct metadata.
 * @param[in] field_idx0 0-based field index.
 * @param[in] base_ptr Offset-based struct pointer (or NULL).
 * @param[in] rec Slot-bound record (or NULL).
 * @param[in] row_idx 0-based SOA row index.
 * @return `FORTRAN_SERDE_OK` or `FORTRAN_SERDE_ERROR_VALIDATION_FAILED`.
 */
FORTRAN_SERDE_NO_DISCARD fortran_serde_error_t fs_validate_single_field(
    const struct fs_struct_meta *smeta, size_t field_idx0, const void *base_ptr,
    const struct fs_record_binding *rec, size_t row_idx);

/**
 * @brief Serializes row `row_idx` of `(base_ptr | rec)` into a newly allocated
 * `JSON_Value *` (`JSONObject`).
 *
 * @param[in] smeta Struct metadata.
 * @param[in] base_ptr Offset-based struct pointer (or NULL).
 * @param[in] rec Slot-bound record (or NULL).
 * @param[in] row_idx 0-based SOA row index.
 * @param[out] out_jobj_val Receives newly allocated `JSON_Value *` object.
 * @return `FORTRAN_SERDE_OK` or error code.
 */
FORTRAN_SERDE_NO_DISCARD fortran_serde_error_t
fs_struct_row_to_jval(const struct fs_struct_meta *smeta, const void *base_ptr,
                      const struct fs_record_binding *rec, size_t row_idx,
                      JSON_Value **out_jobj_val);

/**
 * @brief Deserializes a `JSON_Object *` into row `row_idx` of `(out_base|rec)`
 * and validates all populated fields.
 *
 * @param[in] smeta Struct metadata.
 * @param[in] jobj Source `JSON_Object *`.
 * @param[in,out] out_base Mutable struct pointer (or NULL).
 * @param[in] rec Mutable slot-bound record (or NULL).
 * @param[in] row_idx 0-based SOA row index.
 * @return `FORTRAN_SERDE_OK` or error code.
 */
FORTRAN_SERDE_NO_DISCARD fortran_serde_error_t fs_struct_row_from_jobj(
    const struct fs_struct_meta *smeta, const JSON_Object *jobj, void *out_base,
    const struct fs_record_binding *rec, size_t row_idx);

/**
 * @brief Formats exact 38-digit `fortran_serde_decimal_t` as canonical base-10
 * string (`"-123.45"`).
 *
 * @param[in] dec Source decimal POD.
 * @param[out] out_buf Destination char buffer (`>= 48` bytes).
 * @return `FORTRAN_SERDE_OK` or `FORTRAN_SERDE_ERROR_DECIMAL_OVERFLOW`.
 */
FORTRAN_SERDE_NO_DISCARD fortran_serde_error_t
fs_decimal_to_cstr(const fortran_serde_decimal_t *dec, char out_buf[48]);

/**
 * @brief Parses a base-10 string (`"-123.45"`) into `fortran_serde_decimal_t`.
 *
 * @param[in] s Source NUL-terminated numeric string.
 * @param[out] out_dec Destination decimal POD.
 * @return `FORTRAN_SERDE_OK` or `FORTRAN_SERDE_ERROR_DECIMAL_OVERFLOW`.
 */
FORTRAN_SERDE_NO_DISCARD fortran_serde_error_t
fs_decimal_from_cstr(const char *s, fortran_serde_decimal_t *out_dec);

#ifdef __cplusplus
}
#endif /* __cplusplus */

#endif /* FORTRAN_SERDE_STRUCT_INTERNAL_H */
