/**
 * @file fortran_serde_sql.h
 * @brief Pillar 4 — To/Fro SQL & `{Scalar | Scalar[] | Struct/Class/Record |
 * Struct/Class/Record[]}` FFI API across all 5 SQL dialects (`SQLite`,
 * `PostgreSQL`, `MySQL`, `IBM Db2`, `ODBC 3.52`) in both pure SQL + bound
 * parameter mode and live `c_orm_db_t *` / `fortran_orm_db_t *` execution and
 * hydration mode.
 */

#ifndef FORTRAN_SERDE_SQL_H
/** @brief Header guard for fortran_serde_sql.h. */
#define FORTRAN_SERDE_SQL_H

/* clang-format off */
#include "fortran_serde_struct.h"
/* clang-format on */

#ifdef __cplusplus
extern "C" {
#endif /* __cplusplus */

/**
 * @brief Supported SQL target dialects matching `fortran_orm_dialect_t`.
 */
typedef enum fortran_serde_sql_dialect {
  /** @brief SQLite 3 (`?` placeholders, `ON CONFLICT DO UPDATE`). */
  FORTRAN_SERDE_DIALECT_SQLITE = 0,
  /** @brief PostgreSQL (`$1..$N`, `ON CONFLICT DO UPDATE`, `= ANY($1)`). */
  FORTRAN_SERDE_DIALECT_POSTGRES = 1,
  /** @brief MySQL / MariaDB (`?`, backtick identifiers, `ON DUPLICATE KEY`). */
  FORTRAN_SERDE_DIALECT_MYSQL = 2,
  /** @brief IBM Db2 (`?`, `MERGE INTO ... USING`, `CCSID`, `WITH UR`). */
  FORTRAN_SERDE_DIALECT_DB2 = 3,
  /** @brief Generic ANSI/ISO ODBC 3.52 (`?`, `OFFSET .. FETCH NEXT`). */
  FORTRAN_SERDE_DIALECT_ODBC = 4
} fortran_serde_sql_dialect_t;

/**
 * @brief Single-column serialization format for 1D `DOUBLE PRECISION` vectors.
 */
typedef enum fortran_serde_sql_vec_col_mode {
  /** @brief RFC 8259 JSON array text (`"[1.0,2.5]"`). */
  FORTRAN_SERDE_VEC_COL_JSON = 0,
  /** @brief PostgreSQL native array literal (`"{1,2.5}"`). */
  FORTRAN_SERDE_VEC_COL_PG_ARRAY = 1,
  /** @brief Packed IEEE-754 binary hex string (`"000000000000F03F..."`). */
  FORTRAN_SERDE_VEC_COL_BLOB_HEX = 2
} fortran_serde_sql_vec_col_mode_t;

/**
 * @brief SQL statement kind for Struct/Class/Record DML rendering & execution.
 */
typedef enum fortran_serde_sql_dml_op {
  /** @brief `INSERT INTO tbl (...) VALUES (...)`. */
  FORTRAN_SERDE_SQL_DML_INSERT = 0,
  /** @brief Dialect-aware `UPSERT` (`ON CONFLICT` / `ON DUPLICATE` / `MERGE`).
   */
  FORTRAN_SERDE_SQL_DML_UPSERT = 1,
  /** @brief `UPDATE tbl SET ... WHERE pk = ?`. */
  FORTRAN_SERDE_SQL_DML_UPDATE = 2,
  /** @brief `DELETE FROM tbl WHERE pk = ?`. */
  FORTRAN_SERDE_SQL_DML_DELETE = 3,
  /** @brief `SELECT cols FROM tbl WHERE pk = ?`. */
  FORTRAN_SERDE_SQL_DML_SELECT_PK = 4,
  /** @brief `SELECT cols FROM tbl`. */
  FORTRAN_SERDE_SQL_DML_SELECT_ALL = 5
} fortran_serde_sql_dml_op_t;

/* --- Core Connection Bridge, Bound Params, Projection AST & Router --- */

/**
 * @brief Opens a live `c-orm` SQLite or in-memory database (`":memory:"`,
 * `"sqlite://..."`, `"memory://..."`, or file path) returning `c_orm_db_t *`.
 *
 * @param[in] url Connection URL or SQLite path.
 * @param[in] url_len Byte length of `url`.
 * @param[out] out_db_ptr Receives `c_orm_db_t *` (`void *`).
 * @return `FORTRAN_SERDE_OK` or error code.
 */
FORTRAN_SERDE_EXPORT FORTRAN_SERDE_NO_DISCARD fortran_serde_error_t
fortran_serde_sql_db_open(const char *url, fortran_serde_u32_t url_len,
                          void **out_db_ptr);

/**
 * @brief Disconnects a `c_orm_db_t *` opened via `fortran_serde_sql_db_open`.
 *
 * @param[in] db_ptr Active `c_orm_db_t *` connection pointer.
 * @return `FORTRAN_SERDE_OK` or error code.
 */
FORTRAN_SERDE_EXPORT FORTRAN_SERDE_NO_DISCARD fortran_serde_error_t
fortran_serde_sql_db_close(void *db_ptr);

/**
 * @brief Zero-copy unwraps a `fortran_orm_db_t *` (or passes through a direct
 * `c_orm_db_t *`) into its underlying `c_orm_db_t *` pointer.
 *
 * @param[in] fortran_orm_db_ptr Borrowed `fortran_orm_db_t *` or `c_orm_db_t
 * *`.
 * @param[out] out_c_orm_db_ptr Receives underlying `c_orm_db_t *`.
 * @return `FORTRAN_SERDE_OK` or error code.
 */
FORTRAN_SERDE_EXPORT FORTRAN_SERDE_NO_DISCARD fortran_serde_error_t
fortran_serde_sql_unwrap_fortran_orm_db(const void *fortran_orm_db_ptr,
                                        void **out_c_orm_db_ptr);

/**
 * @brief Executes DDL or unparameterized SQL text on `db_ptr`.
 *
 * @param[in] db_ptr Active `c_orm_db_t *` connection pointer.
 * @param[in] sql_str SQL statement buffer.
 * @param[in] sql_len Byte length of `sql_str`.
 * @return `FORTRAN_SERDE_OK` or error code.
 */
FORTRAN_SERDE_EXPORT FORTRAN_SERDE_NO_DISCARD fortran_serde_error_t
fortran_serde_sql_exec(void *db_ptr, const char *sql_str,
                       fortran_serde_u32_t sql_len);

/**
 * @brief Creates an empty bound SQL parameter list handle (`SQL_BATCH_BIND`).
 *
 * @param[out] out_hparams Receives positive 31-bit `SQL_BATCH_BIND` handle.
 * @return `FORTRAN_SERDE_OK` or error code.
 */
FORTRAN_SERDE_EXPORT FORTRAN_SERDE_NO_DISCARD fortran_serde_error_t
fortran_serde_sql_params_create(fortran_serde_i32_t *out_hparams);

/**
 * @brief Releases a `SQL_BATCH_BIND` handle.
 *
 * @param[in] hparams `SQL_BATCH_BIND` handle.
 * @return `FORTRAN_SERDE_OK` or handle error code.
 */
FORTRAN_SERDE_EXPORT FORTRAN_SERDE_NO_DISCARD fortran_serde_error_t
fortran_serde_sql_params_free(fortran_serde_i32_t hparams);

/**
 * @brief Queries the bound parameter count of `hparams`.
 *
 * @param[in] hparams Active `SQL_BATCH_BIND` handle.
 * @param[out] out_count Receives parameter count.
 * @return `FORTRAN_SERDE_OK` or error code.
 */
FORTRAN_SERDE_EXPORT FORTRAN_SERDE_NO_DISCARD fortran_serde_error_t
fortran_serde_sql_params_count(fortran_serde_i32_t hparams,
                               fortran_serde_i32_t *out_count);

/**
 * @brief Inspects 1-based bound parameter `param_idx` inside `hparams`.
 *
 * @param[in] hparams Active `SQL_BATCH_BIND` handle.
 * @param[in] param_idx 1-based parameter ordinal (`1..count`).
 * @param[out] out_is_null Receives `1` if SQL `NULL`, else `0`.
 * @param[out] out_i64 Optional pointer receiving integer value.
 * @param[out] out_f64 Optional pointer receiving double value.
 * @param[out] out_fstr Optional Fortran buffer receiving string value.
 * @param[in] fcap Capacity of `out_fstr` in bytes.
 * @param[out] out_str_len Optional pointer receiving string length.
 * @return `FORTRAN_SERDE_OK` or error code.
 */
FORTRAN_SERDE_EXPORT FORTRAN_SERDE_NO_DISCARD fortran_serde_error_t
fortran_serde_sql_params_get(fortran_serde_i32_t hparams,
                             fortran_serde_i32_t param_idx,
                             fortran_serde_i32_t *out_is_null,
                             fortran_serde_i64_t *out_i64, double *out_f64,
                             char *out_fstr, fortran_serde_u32_t fcap,
                             fortran_serde_u32_t *out_str_len);

/**
 * @brief Parses a SQL `SELECT` (`is_returning == 0`) or `RETURNING`
 * (`is_returning != 0`) clause via `../c-orm`'s `sql_lex` + `sql_parse_select`
 * / `sql_parse_returning` into a `SQL_PROJECTION` handle.
 *
 * @param[in] sql_str SQL `SELECT` or `RETURNING` clause text.
 * @param[in] sql_len Byte length of `sql_str`.
 * @param[in] is_returning `0` for `SELECT`, non-zero for `RETURNING`.
 * @param[out] out_hproj Receives positive 31-bit `SQL_PROJECTION` handle.
 * @param[out] out_col_count Optional pointer receiving projected field count.
 * @return `FORTRAN_SERDE_OK` or error code.
 */
FORTRAN_SERDE_EXPORT FORTRAN_SERDE_NO_DISCARD fortran_serde_error_t
fortran_serde_sql_parse_projection(const char *sql_str,
                                   fortran_serde_u32_t sql_len,
                                   fortran_serde_i32_t is_returning,
                                   fortran_serde_i32_t *out_hproj,
                                   fortran_serde_i32_t *out_col_count);

/**
 * @brief Releases a `SQL_PROJECTION` handle.
 *
 * @param[in] hproj `SQL_PROJECTION` handle.
 * @return `FORTRAN_SERDE_OK` or handle error code.
 */
FORTRAN_SERDE_EXPORT FORTRAN_SERDE_NO_DISCARD fortran_serde_error_t
fortran_serde_sql_projection_free(fortran_serde_i32_t hproj);

/**
 * @brief Creates (`op==0`), registers a query-hash route (`op==1`), dispatches
 * an `ABSTRACT_STRUCT` row (`op==2`), or frees (`op==3`) a `HYDRATE_ROUTER`
 * handle.
 *
 * @param[in] op `0` create, `1` register route, `2` dispatch row, `3` free.
 * @param[in,out] io_hrouter Receives handle (`op==0`) or active router handle.
 * @param[in] query_hash 64-bit SQL query signature hash (`op==1` or `2`).
 * @param[in] hmeta_or_habst `STRUCT_META` (`op==1`) or `ABSTRACT_STRUCT` (`2`).
 * @param[in,out] out_base Target `TYPE, BIND(C)` struct pointer (`op==2`).
 * @param[in] hrec Target `RECORD_BINDING` handle (`op==2`, `0` if `out_base`).
 * @return `FORTRAN_SERDE_OK` or error code.
 */
FORTRAN_SERDE_EXPORT FORTRAN_SERDE_NO_DISCARD fortran_serde_error_t
fortran_serde_sql_hydrate_router_op(fortran_serde_i32_t op,
                                    fortran_serde_i32_t *io_hrouter,
                                    fortran_serde_u64_t query_hash,
                                    fortran_serde_i32_t hmeta_or_habst,
                                    void *out_base, fortran_serde_i32_t hrec);

/* --- 4.1 Scalar <-> SQL (`src/fortran_serde_sql_scalar.c`) --- */

/**
 * @brief Formats a Fortran scalar (`I8..ENUM`) as a dialect-escaped SQL literal
 * into `out_literal` (when `out_literal != NULL && lit_cap > 0`) AND/OR appends
 * a typed bound parameter to `hparams` (when `hparams > 0`).
 *
 * @param[in] dialect Target `fortran_serde_sql_dialect_t`.
 * @param[in] kind Scalar `fortran_serde_field_kind_t` (`I8..ENUM`).
 * @param[in] val_ptr Pointer to Fortran scalar value (`NULL` allowed if null).
 * @param[in] byte_or_elem_size String/Hollerith/logical byte/element width.
 * @param[in] ref_henum `ENUM_META` handle when `kind == FKIND_ENUM` (`0` else).
 * @param[in] enum_as_int Non-zero to bind/format `FKIND_ENUM` as integer.
 * @param[in] is_null Non-zero to bind/format SQL `NULL`.
 * @param[in] hparams Optional `SQL_BATCH_BIND` handle (`0` for literal-only).
 * @param[out] out_literal Optional Fortran buffer receiving SQL literal text.
 * @param[in] lit_cap Capacity of `out_literal` in bytes (`0` skips copy).
 * @param[out] out_lit_len Optional pointer receiving literal byte length.
 * @return `FORTRAN_SERDE_OK` or error code.
 */
FORTRAN_SERDE_EXPORT FORTRAN_SERDE_NO_DISCARD fortran_serde_error_t
fortran_serde_sql_scalar_to_sql(
    fortran_serde_sql_dialect_t dialect, fortran_serde_field_kind_t kind,
    const void *val_ptr, fortran_serde_u32_t byte_or_elem_size,
    fortran_serde_i32_t ref_henum, fortran_serde_i32_t enum_as_int,
    fortran_serde_i32_t is_null, fortran_serde_i32_t hparams, char *out_literal,
    fortran_serde_u32_t lit_cap, fortran_serde_u32_t *out_lit_len);

/**
 * @brief Executes `sql_str` (with optional `hparams`) on `db_ptr` and hydrates
 * 1-based column `col_idx` of the first result row into `out_val_ptr` with
 * strict narrowing overflow and type checks (`NOT_FOUND` on 0 rows).
 *
 * @param[in] db_ptr Active `c_orm_db_t *`.
 * @param[in] sql_str SQL query text.
 * @param[in] sql_len Byte length of `sql_str`.
 * @param[in] hparams Optional `SQL_BATCH_BIND` handle (`0` if none).
 * @param[in] col_idx 1-based result column index (`>= 1`).
 * @param[in] kind Target `fortran_serde_field_kind_t`.
 * @param[out] out_val_ptr Destination Fortran scalar slot.
 * @param[in] byte_or_elem_size Capacity/width for `FSTR`/`CSTR`/`A1`/`A4`.
 * @param[in] ref_henum `ENUM_META` handle when `kind == FKIND_ENUM`.
 * @param[out] out_is_null Optional pointer receiving `1` if SQL `NULL`, else 0.
 * @return `FORTRAN_SERDE_OK`, `FORTRAN_SERDE_ERROR_NOT_FOUND`,
 * `FORTRAN_SERDE_ERROR_OVERFLOW`, `FORTRAN_SERDE_ERROR_TYPE_MISMATCH`, or err.
 */
FORTRAN_SERDE_EXPORT FORTRAN_SERDE_NO_DISCARD fortran_serde_error_t
fortran_serde_sql_query_scalar(
    void *db_ptr, const char *sql_str, fortran_serde_u32_t sql_len,
    fortran_serde_i32_t hparams, fortran_serde_i32_t col_idx,
    fortran_serde_field_kind_t kind, void *out_val_ptr,
    fortran_serde_u32_t byte_or_elem_size, fortran_serde_i32_t ref_henum,
    fortran_serde_i32_t *out_is_null);

/**
 * @brief Transcodes fixed-length Fortran `CHARACTER` buffers to/from IBM Db2
 * z/OS EBCDIC (`CCSID` 37, 500, 1047, 1140) via `../c-orm/c_orm_ebcdic.h`.
 *
 * @param[in] to_ebcdic Non-zero for `CHARACTER -> EBCDIC`, `0` for reverse.
 * @param[in] ccsid IBM CCSID (`37`, `500`, `1047`, `1140`, `367`, `1208`).
 * @param[in,out] io_fstr Blank-padded Fortran ASCII/UTF-8 `CHARACTER` buffer.
 * @param[in] fstr_len Fixed byte length of `io_fstr`.
 * @param[in,out] io_ebcdic Fixed-width EBCDIC (`0x40`-padded) byte buffer.
 * @param[in] ebcdic_len Fixed byte width of `io_ebcdic`.
 * @return `FORTRAN_SERDE_OK` or error code.
 */
FORTRAN_SERDE_EXPORT FORTRAN_SERDE_NO_DISCARD fortran_serde_error_t
fortran_serde_sql_ebcdic_fstr_codec(fortran_serde_i32_t to_ebcdic,
                                    fortran_serde_u16_t ccsid, char *io_fstr,
                                    fortran_serde_u32_t fstr_len,
                                    unsigned char *io_ebcdic,
                                    fortran_serde_u32_t ebcdic_len);

/* --- 4.2 Array of Scalar <-> SQL (`src/fortran_serde_sql_scalar_array.c`) ---
 */

/**
 * @brief Executes transactional multi-row single-column batch `INSERT` from a
 * 1D Fortran scalar/string/enum vector (`+` optional `null_flags`) into
 * `table_name(col_name)` on `db_ptr`.
 *
 * @param[in] db_ptr Active `c_orm_db_t *`.
 * @param[in] table_name Target SQL table name.
 * @param[in] tbl_len Byte length of `table_name`.
 * @param[in] col_name Target SQL column name.
 * @param[in] col_len Byte length of `col_name`.
 * @param[in] kind Element `fortran_serde_field_kind_t`.
 * @param[in] vec_ptr Contiguous 1D Fortran vector buffer.
 * @param[in] elem_stride Byte stride per element (`LEN` for `FSTR`, `4` `I32`).
 * @param[in] count Number of elements (`>= 0`).
 * @param[in] ref_henum `ENUM_META` handle when `kind == FKIND_ENUM`.
 * @param[in] enum_as_int Non-zero to store `FKIND_ENUM` as integer.
 * @param[in] null_flags Optional `INTEGER*4` array (`!=0` -> SQL `NULL`).
 * @return `FORTRAN_SERDE_OK` or error code.
 */
FORTRAN_SERDE_EXPORT FORTRAN_SERDE_NO_DISCARD fortran_serde_error_t
fortran_serde_sql_insert_vec(
    void *db_ptr, const char *table_name, fortran_serde_u32_t tbl_len,
    const char *col_name, fortran_serde_u32_t col_len,
    fortran_serde_field_kind_t kind, const void *vec_ptr,
    fortran_serde_u32_t elem_stride, fortran_serde_i32_t count,
    fortran_serde_i32_t ref_henum, fortran_serde_i32_t enum_as_int,
    const fortran_serde_i32_t *null_flags);

/**
 * @brief Hydrates a single-column multi-row SQL query (`SELECT val FROM ...`)
 * directly into a 1D Fortran scalar/string/enum vector + optional `out_nulls`.
 *
 * @param[in] db_ptr Active `c_orm_db_t *`.
 * @param[in] sql_str SQL query text.
 * @param[in] sql_len Byte length of `sql_str`.
 * @param[in] hparams Optional `SQL_BATCH_BIND` handle (`0` if none).
 * @param[in] kind Element `fortran_serde_field_kind_t`.
 * @param[out] out_vec Destination Fortran vector buffer.
 * @param[in] elem_stride Byte stride per element (`LEN` for `FSTR`).
 * @param[in] cap Element capacity of `out_vec`.
 * @param[in] ref_henum `ENUM_META` handle when `kind == FKIND_ENUM`.
 * @param[out] out_nulls Optional `INTEGER*4` null mask (`cap` elements).
 * @param[out] out_count Receives hydrated row count.
 * @return `FORTRAN_SERDE_OK`, `FORTRAN_SERDE_ERROR_ROW_COUNT_EXCEEDED`, or
 * error code.
 */
FORTRAN_SERDE_EXPORT FORTRAN_SERDE_NO_DISCARD fortran_serde_error_t
fortran_serde_sql_query_vec(
    void *db_ptr, const char *sql_str, fortran_serde_u32_t sql_len,
    fortran_serde_i32_t hparams, fortran_serde_field_kind_t kind, void *out_vec,
    fortran_serde_u32_t elem_stride, fortran_serde_i32_t cap,
    fortran_serde_i32_t ref_henum, fortran_serde_i32_t *out_nulls,
    fortran_serde_i32_t *out_count);

/**
 * @brief Renders parameterized `col IN (?, ?, ...)` (SQLite/MySQL/Db2/ODBC) or
 * PostgreSQL `col = ANY($1)` (`pg_any != 0`) and populates `hparams` from a 1D
 * Fortran scalar/enum/string array.
 *
 * @param[in] dialect Target `fortran_serde_sql_dialect_t`.
 * @param[in] pg_any Non-zero to emit `"col" = ANY($N)` when `POSTGRES`.
 * @param[in] col_expr Column identifier.
 * @param[in] col_len Byte length of `col_expr`.
 * @param[in] kind Element `fortran_serde_field_kind_t`.
 * @param[in] vec_ptr Contiguous 1D Fortran array buffer.
 * @param[in] elem_stride Byte stride per element.
 * @param[in] count Element count (`>= 1`).
 * @param[in] ref_henum `ENUM_META` handle when `kind == FKIND_ENUM`.
 * @param[in] enum_as_int Non-zero to bind `FKIND_ENUM` as integer.
 * @param[in] hparams Optional `SQL_BATCH_BIND` handle (`0` skips binding).
 * @param[out] out_sql Destination Fortran SQL predicate buffer.
 * @param[in] sql_cap Capacity of `out_sql` in bytes.
 * @param[out] out_sql_len Optional pointer receiving predicate length.
 * @return `FORTRAN_SERDE_OK` or error code.
 */
FORTRAN_SERDE_EXPORT FORTRAN_SERDE_NO_DISCARD fortran_serde_error_t
fortran_serde_sql_render_in_list(
    fortran_serde_sql_dialect_t dialect, fortran_serde_i32_t pg_any,
    const char *col_expr, fortran_serde_u32_t col_len,
    fortran_serde_field_kind_t kind, const void *vec_ptr,
    fortran_serde_u32_t elem_stride, fortran_serde_i32_t count,
    fortran_serde_i32_t ref_henum, fortran_serde_i32_t enum_as_int,
    fortran_serde_i32_t hparams, char *out_sql, fortran_serde_u32_t sql_cap,
    fortran_serde_u32_t *out_sql_len);

/**
 * @brief Encodes (`to_col != 0`) or decodes (`to_col == 0`) a 1D `DOUBLE
 * PRECISION` vector into/from a single SQL column representation (`JSON`,
 * `PG_ARRAY`, or `BLOB_HEX`).
 *
 * @param[in] mode `fortran_serde_sql_vec_col_mode_t` format.
 * @param[in] to_col Non-zero for `vec -> col_str`, `0` for `col_str -> vec`.
 * @param[in,out] io_vec Source (`to_col!=0`) or destination (`0`) `double` vec.
 * @param[in] count_or_cap Active count (`to_col!=0`) or capacity (`0`).
 * @param[out] out_count Receives decoded element count when `to_col == 0`.
 * @param[in,out] io_col_str Output (`to_col!=0`) or input (`0`) Fortran buffer.
 * @param[in] str_cap_or_len Capacity (`to_col!=0`) or length (`0`) in bytes.
 * @param[out] out_str_len Optional pointer receiving encoded string length.
 * @return `FORTRAN_SERDE_OK` or error code.
 */
FORTRAN_SERDE_EXPORT FORTRAN_SERDE_NO_DISCARD fortran_serde_error_t
fortran_serde_sql_vec_f64_column_codec(
    fortran_serde_sql_vec_col_mode_t mode, fortran_serde_i32_t to_col,
    double *io_vec, fortran_serde_i32_t count_or_cap,
    fortran_serde_i32_t *out_count, char *io_col_str,
    fortran_serde_u32_t str_cap_or_len, fortran_serde_u32_t *out_str_len);

/**
 * @brief Persists (`is_insert != 0`) or hydrates (`is_insert == 0`) a Fortran
 * 2D column-major `DOUBLE PRECISION` matrix `A(ld_rows, n_cols)` (`ld_rows >=
 * n_rows`, zero transpose overhead!) against a multi-column numeric SQL query.
 *
 * @param[in] db_ptr Active `c_orm_db_t *`.
 * @param[in] is_insert Non-zero to batch-insert `n_rows x n_cols`, `0` query.
 * @param[in] sql_str Parameterized `INSERT` (`!=0`) or `SELECT` (`0`) SQL.
 * @param[in] sql_len Byte length of `sql_str`.
 * @param[in,out] io_mat Column-major `double` buffer `A(ld_rows, n_cols)`.
 * @param[in] ld_rows Leading column stride (`>= n_rows_or_max`).
 * @param[in] n_rows_or_max Active rows (`!=0`) or max row capacity (`0`).
 * @param[in] n_cols Number of matrix columns (`>= 1`).
 * @param[out] out_rows Optional pointer receiving hydrated row count.
 * @return `FORTRAN_SERDE_OK` or error code.
 */
FORTRAN_SERDE_EXPORT FORTRAN_SERDE_NO_DISCARD fortran_serde_error_t
fortran_serde_sql_matrix_f64(void *db_ptr, fortran_serde_i32_t is_insert,
                             const char *sql_str, fortran_serde_u32_t sql_len,
                             double *io_mat, fortran_serde_i32_t ld_rows,
                             fortran_serde_i32_t n_rows_or_max,
                             fortran_serde_i32_t n_cols,
                             fortran_serde_i32_t *out_rows);

/* --- 4.3 Struct / Class / Record <-> SQL (`src/fortran_serde_sql_struct.c`)
 * --- */

/**
 * @brief Generates dialect-specific `CREATE TABLE` DDL from `hmeta` (mapping
 * PKs, `NOT NULL`, `UNIQUE`, `DEFAULT`, enum `CHECK (col IN (...))`, numeric
 * `CHECK` bounds, and `REFERENCES` foreign keys).
 *
 * @param[in] dialect Target `fortran_serde_sql_dialect_t`.
 * @param[in] hmeta `STRUCT_META` handle.
 * @param[out] out_ddl Destination blank-padded Fortran DDL buffer.
 * @param[in] ddl_cap Capacity of `out_ddl` in bytes.
 * @param[out] out_len Optional pointer receiving DDL byte length.
 * @return `FORTRAN_SERDE_OK` or error code.
 */
FORTRAN_SERDE_EXPORT FORTRAN_SERDE_NO_DISCARD fortran_serde_error_t
fortran_serde_sql_struct_to_ddl(fortran_serde_sql_dialect_t dialect,
                                fortran_serde_i32_t hmeta, char *out_ddl,
                                fortran_serde_u32_t ddl_cap,
                                fortran_serde_u32_t *out_len);

/**
 * @brief Reverse-parses a SQL `CREATE TABLE` DDL statement via `../c-orm`'s
 * `sql_lex` + `sql_parse_table` (`sql_table_t`) into a new `STRUCT_META`
 * handle.
 *
 * @param[in] ddl_str SQL `CREATE TABLE` DDL text.
 * @param[in] ddl_len Byte length of `ddl_str`.
 * @param[out] out_hmeta Receives positive 31-bit `STRUCT_META` handle.
 * @return `FORTRAN_SERDE_OK` or `FORTRAN_SERDE_ERROR_PARSE` / error code.
 */
FORTRAN_SERDE_EXPORT FORTRAN_SERDE_NO_DISCARD fortran_serde_error_t
fortran_serde_sql_ddl_to_struct(const char *ddl_str,
                                fortran_serde_u32_t ddl_len,
                                fortran_serde_i32_t *out_hmeta);

/**
 * @brief Renders parameterized dialect DML (`INSERT`, `UPSERT`, `UPDATE`,
 * `DELETE`, `SELECT_PK`, `SELECT_ALL`) and appends bound parameters to
 * `hparams` (`> 0`) from a single Fortran struct (`base_ptr`) or slot-bound
 * record (`hrec`).
 *
 * @param[in] dialect Target `fortran_serde_sql_dialect_t`.
 * @param[in] op `fortran_serde_sql_dml_op_t` operation.
 * @param[in] hmeta `STRUCT_META` handle.
 * @param[in] base_ptr Struct pointer (or NULL when `hrec > 0` or `SELECT_ALL`).
 * @param[in] hrec `RECORD_BINDING` handle (`0` when using `base_ptr`).
 * @param[in] hparams Optional `SQL_BATCH_BIND` handle (`0` skips binding).
 * @param[out] out_sql Destination Fortran SQL buffer.
 * @param[in] sql_cap Capacity of `out_sql` in bytes.
 * @param[out] out_sql_len Optional pointer receiving SQL byte length.
 * @return `FORTRAN_SERDE_OK` or error code.
 */
FORTRAN_SERDE_EXPORT FORTRAN_SERDE_NO_DISCARD fortran_serde_error_t
fortran_serde_sql_struct_render_dml(
    fortran_serde_sql_dialect_t dialect, fortran_serde_sql_dml_op_t op,
    fortran_serde_i32_t hmeta, const void *base_ptr, fortran_serde_i32_t hrec,
    fortran_serde_i32_t hparams, char *out_sql, fortran_serde_u32_t sql_cap,
    fortran_serde_u32_t *out_sql_len);

/**
 * @brief Renders, binds, and executes `INSERT`, `UPSERT`, `UPDATE`, or `DELETE`
 * for a single Fortran struct (`base_ptr`) or slot-bound record (`hrec`) on
 * `db_ptr`.
 *
 * @param[in] db_ptr Active `c_orm_db_t *`.
 * @param[in] dialect Target `fortran_serde_sql_dialect_t`.
 * @param[in] op `INSERT`, `UPSERT`, `UPDATE`, or `DELETE`.
 * @param[in] hmeta `STRUCT_META` handle.
 * @param[in] base_ptr Struct pointer (or NULL when `hrec > 0`).
 * @param[in] hrec `RECORD_BINDING` handle (`0` when using `base_ptr`).
 * @return `FORTRAN_SERDE_OK` or error code.
 */
FORTRAN_SERDE_EXPORT FORTRAN_SERDE_NO_DISCARD fortran_serde_error_t
fortran_serde_sql_struct_exec_dml(void *db_ptr,
                                  fortran_serde_sql_dialect_t dialect,
                                  fortran_serde_sql_dml_op_t op,
                                  fortran_serde_i32_t hmeta,
                                  const void *base_ptr,
                                  fortran_serde_i32_t hrec);

/**
 * @brief Executes `sql_str` (with optional `SQL_BATCH_BIND` `hparams_or_habst`)
 * on `db_ptr` — OR hydrates directly from an `ABSTRACT_STRUCT` handle when
 * `db_ptr == NULL` — mapping columns by wire name, Fortran name, or `@serde`
 * alias into `out_base` or `hrec` (`NOT_FOUND` on 0 rows).
 *
 * @param[in] db_ptr Active `c_orm_db_t *` (or NULL when hydrating `habst`).
 * @param[in] sql_str SQL `SELECT` / `RETURNING` query (ignored if `db_ptr==0`).
 * @param[in] sql_len Byte length of `sql_str`.
 * @param[in] hparams_or_habst `SQL_BATCH_BIND` (`0` if none) or
 * `ABSTRACT_STRUCT` handle when `db_ptr == NULL`.
 * @param[in] hmeta Target `STRUCT_META` handle.
 * @param[in,out] out_base Target `TYPE, BIND(C)` struct pointer (or NULL).
 * @param[in] hrec Target `RECORD_BINDING` handle (`0` when using `out_base`).
 * @return `FORTRAN_SERDE_OK`, `FORTRAN_SERDE_ERROR_NOT_FOUND`, or error code.
 */
FORTRAN_SERDE_EXPORT FORTRAN_SERDE_NO_DISCARD fortran_serde_error_t
fortran_serde_sql_query_struct(void *db_ptr, const char *sql_str,
                               fortran_serde_u32_t sql_len,
                               fortran_serde_i32_t hparams_or_habst,
                               fortran_serde_i32_t hmeta, void *out_base,
                               fortran_serde_i32_t hrec);

/* --- 4.4 Array of Struct / Record <-> SQL
 * (`src/fortran_serde_sql_struct_array.c`) --- */

/**
 * @brief Renders a multi-row bulk `INSERT INTO tbl (...) VALUES (...), ...` or
 * dialect-aware bulk `UPSERT` (`is_upsert != 0`) for slice `[start_row0 ..
 * start_row0 + row_count - 1]` of an AOS struct array (`aos_base` +
 * `elem_stride`), SOA record (`hrec_soa`), or `ABSTRACT_ARRAY` (`hrec_soa`),
 * appending all bound parameters onto `hparams` (`> 0`).
 *
 * @param[in] dialect Target `fortran_serde_sql_dialect_t`.
 * @param[in] is_upsert Non-zero for dialect `UPSERT`, `0` for `INSERT`.
 * @param[in] hmeta `STRUCT_META` handle.
 * @param[in] aos_base Contiguous AOS struct array base (or NULL for SOA/abst).
 * @param[in] elem_stride AOS element byte stride (`0` uses `meta.byte_size`).
 * @param[in] hrec_soa SOA `RECORD_BINDING` or `ABSTRACT_ARRAY` handle
 * (`0`=AOS).
 * @param[in] start_row0 0-based starting row index (`>= 0`).
 * @param[in] row_count Number of rows in this batch (`>= 1`).
 * @param[in] hparams Optional `SQL_BATCH_BIND` handle (`0` skips binding).
 * @param[out] out_sql Destination Fortran SQL buffer.
 * @param[in] sql_cap Capacity of `out_sql` in bytes.
 * @param[out] out_sql_len Optional pointer receiving SQL byte length.
 * @return `FORTRAN_SERDE_OK` or error code.
 */
FORTRAN_SERDE_EXPORT FORTRAN_SERDE_NO_DISCARD fortran_serde_error_t
fortran_serde_sql_struct_array_render_bulk(
    fortran_serde_sql_dialect_t dialect, fortran_serde_i32_t is_upsert,
    fortran_serde_i32_t hmeta, const void *aos_base,
    fortran_serde_u32_t elem_stride, fortran_serde_i32_t hrec_soa,
    fortran_serde_i32_t start_row0, fortran_serde_i32_t row_count,
    fortran_serde_i32_t hparams, char *out_sql, fortran_serde_u32_t sql_cap,
    fortran_serde_u32_t *out_sql_len);

/**
 * @brief Executes transactional chunked multi-row bulk `INSERT` or `UPSERT`
 * (`chunk_size` rows per statement) on `db_ptr` from an AOS struct array, SOA
 * parallel column record, or `ABSTRACT_ARRAY` collection.
 *
 * @param[in] db_ptr Active `c_orm_db_t *`.
 * @param[in] dialect Target `fortran_serde_sql_dialect_t`.
 * @param[in] is_upsert Non-zero for dialect `UPSERT`, `0` for `INSERT`.
 * @param[in] chunk_size Max rows per statement (`<= 0` defaults to `100`).
 * @param[in] hmeta `STRUCT_META` handle.
 * @param[in] aos_base Contiguous AOS struct array base (or NULL for SOA/abst).
 * @param[in] elem_stride AOS element byte stride (`0` uses `meta.byte_size`).
 * @param[in] hrec_soa SOA `RECORD_BINDING` or `ABSTRACT_ARRAY` handle.
 * @param[in] count Total number of rows to persist (`>= 0`).
 * @return `FORTRAN_SERDE_OK` or error code.
 */
FORTRAN_SERDE_EXPORT FORTRAN_SERDE_NO_DISCARD fortran_serde_error_t
fortran_serde_sql_struct_array_exec_bulk(
    void *db_ptr, fortran_serde_sql_dialect_t dialect,
    fortran_serde_i32_t is_upsert, fortran_serde_i32_t chunk_size,
    fortran_serde_i32_t hmeta, const void *aos_base,
    fortran_serde_u32_t elem_stride, fortran_serde_i32_t hrec_soa,
    fortran_serde_i32_t count);

/**
 * @brief Executes a multi-row `SELECT` or `RETURNING` query on `db_ptr` and
 * hydrates `0..N` rows into a fixed-capacity AOS struct array (`out_aos_base`),
 * SOA column binding (`hrec_soa`), or `ABSTRACT_ARRAY` handle (`hrec_soa`).
 *
 * When `out_aos_base == NULL && hrec_soa == 0 && max_elems == 0 &&
 * strict_cap == 0`, performs a count-only scan into `*out_count` so
 * `Fortran 90–2023` callers can `ALLOCATE` exact arrays before hydrating!
 *
 * @param[in] db_ptr Active `c_orm_db_t *`.
 * @param[in] sql_str SQL `SELECT` / `RETURNING` query text.
 * @param[in] sql_len Byte length of `sql_str`.
 * @param[in] hparams Optional `SQL_BATCH_BIND` handle (`0` if none).
 * @param[in] hmeta `STRUCT_META` handle (`0` allowed when hydrating into
 * `ABSTRACT_ARRAY` `hrec_soa`).
 * @param[out] out_aos_base Target AOS struct array base (or NULL).
 * @param[in] elem_stride AOS element byte stride (`0` uses `meta.byte_size`).
 * @param[in] hrec_soa Target SOA `RECORD_BINDING` or `ABSTRACT_ARRAY` handle.
 * @param[in] max_elems Maximum row capacity of `out_aos_base` / `hrec_soa`.
 * @param[in] strict_cap Non-zero to return `ROW_COUNT_EXCEEDED` if result rows
 * exceed `max_elems`; `0` truncates cleanly (or counts all rows when
 * `max_elems == 0 && out_aos_base == NULL && hrec_soa == 0`).
 * @param[out] out_count Receives hydrated row count (or total rows).
 * @return `FORTRAN_SERDE_OK`, `FORTRAN_SERDE_ERROR_ROW_COUNT_EXCEEDED`, or
 * error code.
 */
FORTRAN_SERDE_EXPORT FORTRAN_SERDE_NO_DISCARD fortran_serde_error_t
fortran_serde_sql_query_struct_array(
    void *db_ptr, const char *sql_str, fortran_serde_u32_t sql_len,
    fortran_serde_i32_t hparams, fortran_serde_i32_t hmeta, void *out_aos_base,
    fortran_serde_u32_t elem_stride, fortran_serde_i32_t hrec_soa,
    fortran_serde_i32_t max_elems, fortran_serde_i32_t strict_cap,
    fortran_serde_i32_t *out_count);

#ifdef __cplusplus
}
#endif /* __cplusplus */

#endif /* FORTRAN_SERDE_SQL_H */
