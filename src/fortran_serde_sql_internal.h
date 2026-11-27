/**
 * @file fortran_serde_sql_internal.h
 * @brief Internal ISO C89 structures, dynamic SQL buffer builder, typed
 * bound-parameter list, and `c-orm` vtable binding/hydration helpers shared
 * across `src/fortran_serde_sql_*.c`.
 */

#ifndef FORTRAN_SERDE_SQL_INTERNAL_H
/** @brief Header guard for fortran_serde_sql_internal.h. */
#define FORTRAN_SERDE_SQL_INTERNAL_H

/* clang-format off */
#include "fortran_serde_struct_internal.h"
#include "fortran_serde_sql.h"
#include "c_orm_api.h"
#include "c_orm_sqlite.h"
#include "c_orm_memory.h"
#include "c_orm_sql.h"
#include "query_projection.h"
#include "hydrate_router.h"
/* clang-format on */

#ifdef __cplusplus
extern "C" {
#endif /* __cplusplus */

/**
 * @brief Discriminator for a bound SQL parameter entry in `fs_sql_params`.
 */
typedef enum fs_sql_param_kind {
  /** @brief SQL `NULL` parameter (`0`). */
  FS_SQLP_NULL = 0,
  /** @brief 64-bit signed integer parameter (`1`). */
  FS_SQLP_I64 = 1,
  /** @brief IEEE-754 double parameter (`2`). */
  FS_SQLP_F64 = 2,
  /** @brief NUL-terminated UTF-8 string parameter (`3`). */
  FS_SQLP_STR = 3
} fs_sql_param_kind_t;

/**
 * @brief Single typed SQL parameter stored inside `fs_sql_params`.
 */
struct fs_sql_param_item {
  /** @brief Active parameter value kind. */
  fs_sql_param_kind_t pkind;
  /** @brief 64-bit integer value (`FS_SQLP_I64`). */
  fortran_serde_i64_t i_val;
  /** @brief Floating-point value (`FS_SQLP_F64`). */
  double f_val;
  /** @brief Heap-allocated string (`FS_SQLP_STR`). */
  char *s_val;
};

/**
 * @brief Bound SQL parameter list (`HTAG_SQL_BATCH_BIND`).
 */
struct fs_sql_params {
  /** @brief Dynamic array of parameter items. */
  struct fs_sql_param_item *items;
  /** @brief Active parameter count. */
  size_t count;
  /** @brief Allocated capacity of `items`. */
  size_t cap;
};

/**
 * @brief Growable SQL string builder.
 */
struct fs_sql_buf {
  /** @brief Heap character buffer. */
  char *data;
  /** @brief Active byte length (excluding NUL). */
  size_t len;
  /** @brief Allocated byte capacity. */
  size_t cap;
};

/**
 * @brief Appends a NUL-terminated C string onto `sb`.
 *
 * @param[in,out] sb Growable SQL buffer.
 * @param[in] s NUL-terminated string to append.
 * @return `FORTRAN_SERDE_OK` or `FORTRAN_SERDE_ERROR_MEMORY`.
 */
FORTRAN_SERDE_NO_DISCARD fortran_serde_error_t fs_sb_puts(struct fs_sql_buf *sb,
                                                          const char *s);

/**
 * @brief Appends a dialect-quoted SQL identifier (`"id"` or `` `id` ``).
 *
 * @param[in,out] sb Growable SQL buffer.
 * @param[in] dialect Target SQL dialect.
 * @param[in] ident Identifier string.
 * @return `FORTRAN_SERDE_OK` or `FORTRAN_SERDE_ERROR_MEMORY`.
 */
FORTRAN_SERDE_NO_DISCARD fortran_serde_error_t
fs_sb_put_ident(struct fs_sql_buf *sb, fortran_serde_sql_dialect_t dialect,
                const char *ident);

/**
 * @brief Appends a 1-based dialect parameter placeholder (`?` or `$N`).
 *
 * @param[in,out] sb Growable SQL buffer.
 * @param[in] dialect Target SQL dialect.
 * @param[in] param_idx_1b 1-based parameter ordinal.
 * @return `FORTRAN_SERDE_OK` or `FORTRAN_SERDE_ERROR_MEMORY`.
 */
FORTRAN_SERDE_NO_DISCARD fortran_serde_error_t
fs_sb_put_placeholder(struct fs_sql_buf *sb,
                      fortran_serde_sql_dialect_t dialect, size_t param_idx_1b);

/**
 * @brief Frees `sb->data` and resets `sb`.
 *
 * @param[in,out] sb Growable SQL buffer.
 * @return `FORTRAN_SERDE_OK`.
 */
FORTRAN_SERDE_NO_DISCARD fortran_serde_error_t
fs_sb_free(struct fs_sql_buf *sb);

/**
 * @brief Resolves `hparams` into `struct fs_sql_params *`.
 *
 * @param[in] hparams `SQL_BATCH_BIND` handle.
 * @param[out] out_p Receives `struct fs_sql_params *`.
 * @return `FORTRAN_SERDE_OK` or handle error code.
 */
FORTRAN_SERDE_NO_DISCARD fortran_serde_error_t
fs_get_sql_params(fortran_serde_i32_t hparams, struct fs_sql_params **out_p);

/**
 * @brief Appends a parameter entry onto `p`.
 *
 * @param[in,out] p Parameter list.
 * @param[in] pkind Parameter value kind.
 * @param[in] iv Integer value (`FS_SQLP_I64`).
 * @param[in] fv Double value (`FS_SQLP_F64`).
 * @param[in] sv String value (`FS_SQLP_STR`, duplicated).
 * @return `FORTRAN_SERDE_OK` or error code.
 */
FORTRAN_SERDE_NO_DISCARD fortran_serde_error_t
fs_sql_params_push(struct fs_sql_params *p, fs_sql_param_kind_t pkind,
                   fortran_serde_i64_t iv, double fv, const char *sv);

/**
 * @brief Binds all parameters in `hparams` (`> 0`) onto a prepared
 * `c_orm_query_t *` via `db->vtable`.
 *
 * @param[in] db Active `c_orm_db_t *`.
 * @param[in] q Prepared `c_orm_query_t *`.
 * @param[in] hparams `SQL_BATCH_BIND` handle (`0` = no-op).
 * @return `FORTRAN_SERDE_OK` or error code.
 */
FORTRAN_SERDE_NO_DISCARD fortran_serde_error_t fs_sql_bind_all_params(
    c_orm_db_t *db, c_orm_query_t *q, fortran_serde_i32_t hparams);

/**
 * @brief Executes a raw C SQL string (`BEGIN`, `COMMIT`, `CREATE TABLE`, etc.)
 * on `db`.
 *
 * @param[in] db Active `c_orm_db_t *`.
 * @param[in] csql NUL-terminated SQL statement.
 * @return `FORTRAN_SERDE_OK` or error code.
 */
FORTRAN_SERDE_NO_DISCARD fortran_serde_error_t
fs_sql_exec_cstr(c_orm_db_t *db, const char *csql);

/**
 * @brief Hydrates a single 0-based `col_idx0` from an active `c_orm_query_t *`
 * row into `(kind, out_val_ptr, byte_or_elem_size, ref_henum, out_is_null)`.
 *
 * @param[in] db Active `c_orm_db_t *`.
 * @param[in] q Stepped `c_orm_query_t *` positioned on a row.
 * @param[in] col_idx0 0-based column index.
 * @param[in] kind Target `fortran_serde_field_kind_t`.
 * @param[out] out_val_ptr Target Fortran memory slot.
 * @param[in] byte_or_elem_size String/A1/A4 capacity or `BOOL` width.
 * @param[in] ref_henum `ENUM_META` handle for `FKIND_ENUM`.
 * @param[in] is_nullable Non-zero if SQL `NULL` is allowed when `out_is_null`
 * is NULL.
 * @param[out] out_is_null Optional pointer receiving `1` if NULL, `0` else.
 * @return `FORTRAN_SERDE_OK` or error code.
 */
FORTRAN_SERDE_NO_DISCARD fortran_serde_error_t fs_sql_read_col_into_slot(
    c_orm_db_t *db, c_orm_query_t *q, int col_idx0,
    fortran_serde_field_kind_t kind, void *out_val_ptr,
    size_t byte_or_elem_size, fortran_serde_i32_t ref_henum, int is_nullable,
    fortran_serde_i32_t *out_is_null);

/**
 * @brief Appends a single-quoted SQL string literal (`'...'`, escaping `'` as
 * `''`) onto `sb`.
 *
 * @param[in,out] sb Growable SQL buffer.
 * @param[in] s Raw NUL-terminated string.
 * @return `FORTRAN_SERDE_OK` or `FORTRAN_SERDE_ERROR_MEMORY`.
 */
FORTRAN_SERDE_NO_DISCARD fortran_serde_error_t
fs_sb_put_sql_str(struct fs_sql_buf *sb, const char *s);

/**
 * @brief Binds a single reflected struct/record field (`field_idx0` at
 * `row_idx`) onto `hparams`.
 *
 * @param[in] dialect Target SQL dialect.
 * @param[in] smeta Struct metadata.
 * @param[in] field_idx0 0-based field index.
 * @param[in] base_ptr Offset-based struct pointer (or NULL for `rec`).
 * @param[in] rec Slot-bound record (or NULL for `base_ptr`).
 * @param[in] row_idx 0-based SOA row index.
 * @param[in] hparams Optional `SQL_BATCH_BIND` handle (`> 0` appends param).
 * @return `FORTRAN_SERDE_OK` or error code.
 */
FORTRAN_SERDE_NO_DISCARD fortran_serde_error_t fs_sql_bind_struct_field(
    fortran_serde_sql_dialect_t dialect, const struct fs_struct_meta *smeta,
    size_t field_idx0, const void *base_ptr,
    const struct fs_record_binding *rec, size_t row_idx,
    fortran_serde_i32_t hparams);

/**
 * @brief Hydrates an active `c_orm_query_t *` row by column name/alias into
 * `(out_base | rec)` at `row_idx` and validates all populated fields.
 *
 * @param[in] db Active `c_orm_db_t *`.
 * @param[in] q Stepped `c_orm_query_t *` positioned on a row.
 * @param[in] smeta Target struct metadata.
 * @param[in,out] out_base Target struct pointer (or NULL for `rec`).
 * @param[in] rec Target slot/SOA record binding (or NULL for `out_base`).
 * @param[in] row_idx 0-based SOA row index.
 * @return `FORTRAN_SERDE_OK` or error code.
 */
FORTRAN_SERDE_NO_DISCARD fortran_serde_error_t fs_sql_hydrate_row_to_struct(
    c_orm_db_t *db, c_orm_query_t *q, const struct fs_struct_meta *smeta,
    void *out_base, const struct fs_record_binding *rec, size_t row_idx);

/**
 * @brief Finds the 0-based primary-key field index in `smeta` (falling back to
 * `0`).
 *
 * @param[in] smeta Struct metadata.
 * @param[out] out_pk_idx Receives 0-based PK field index.
 * @return `FORTRAN_SERDE_OK`.
 */
FORTRAN_SERDE_NO_DISCARD fortran_serde_error_t
fs_sql_find_pk_idx(const struct fs_struct_meta *smeta, size_t *out_pk_idx);

#ifdef __cplusplus
}
#endif /* __cplusplus */

#endif /* FORTRAN_SERDE_SQL_INTERNAL_H */
