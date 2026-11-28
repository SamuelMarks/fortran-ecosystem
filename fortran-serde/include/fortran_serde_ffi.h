/**
 * @file fortran_serde_ffi.h
 * @brief Umbrella ISO C89 FFI header for `fortran-serde` (`../cdd-c` FFI IR
 * extraction source and TS 29113 `CFI_cdesc_t` enhanced interoperability entry
 * points).
 */

#ifndef FORTRAN_SERDE_FFI_H
/** @brief Header guard for fortran_serde_ffi.h. */
#define FORTRAN_SERDE_FFI_H

/* clang-format off */
#include "fortran_serde_export.h"
#include "fortran_serde_error.h"
#include "fortran_serde_alloc.h"
#include "fortran_serde_handles.h"
#include "fortran_serde_strings.h"
#include "fortran_serde_cfi_c89.h"
#include "fortran_serde_json.h"
#include "fortran_serde_enum.h"
#include "fortran_serde_struct.h"
#include "fortran_serde_sql.h"
/* clang-format on */

#ifdef __cplusplus
extern "C" {
#endif /* __cplusplus */

/* --- Tier 5 TS-29113 `CFI_cdesc_t` Bridge (`Fortran 2018` & `Fortran 2023`)
 * --- */

/**
 * @brief Parses JSON directly from a Fortran 2018/2023 `CHARACTER(LEN=*)`
 * `CFI_cdesc_t` descriptor.
 *
 * @param[in] json_desc Rank-0 `CHARACTER(LEN=*)` descriptor.
 * @param[out] out_hval Receives positive 31-bit `JSON_VAL` handle.
 * @return `FORTRAN_SERDE_OK` or error code.
 */
FORTRAN_SERDE_EXPORT FORTRAN_SERDE_NO_DISCARD fortran_serde_error_t
fortran_serde_cfi_json_parse(const fortran_serde_cfi_cdesc_t *json_desc,
                             fortran_serde_i32_t *out_hval);

/**
 * @brief Serializes `hval` directly into a caller `CHARACTER(LEN=*)`
 * `CFI_cdesc_t` descriptor (`mode`: `0` compact, `1` pretty, `2` JCS).
 *
 * @param[in] hval `JSON_VAL` handle.
 * @param[in] mode Serialization mode (`0..2`).
 * @param[out] out_desc Rank-0 `CHARACTER(LEN=*)` descriptor.
 * @param[out] out_len Optional pointer receiving exact JSON byte length.
 * @return `FORTRAN_SERDE_OK` or error code.
 */
FORTRAN_SERDE_EXPORT FORTRAN_SERDE_NO_DISCARD fortran_serde_error_t
fortran_serde_cfi_json_serialize(fortran_serde_i32_t hval,
                                 fortran_serde_i32_t mode,
                                 fortran_serde_cfi_cdesc_t *out_desc,
                                 fortran_serde_u32_t *out_len);

/**
 * @brief Serializes an assumed-rank `DIMENSION(..)` numeric (`REAL64` or
 * `INT32`) `CFI_cdesc_t` descriptor—including non-contiguous strided slices
 * `A(1:N:2, :)`—into a `JSON_VAL` handle (1D `JSONArray`, 2D nested
 * `JSONArray`, or N-D `{"shape","order":"F","data"}` tensor).
 *
 * @param[in] arr_desc Assumed-rank (`1..15`) numeric CFI descriptor.
 * @param[out] out_hval Receives owned `JSON_VAL` handle.
 * @return `FORTRAN_SERDE_OK` or error code.
 */
FORTRAN_SERDE_EXPORT FORTRAN_SERDE_NO_DISCARD fortran_serde_error_t
fortran_serde_cfi_array_to_json(const fortran_serde_cfi_cdesc_t *arr_desc,
                                fortran_serde_i32_t *out_hval);

/**
 * @brief Hydrates a 1D or 2D `REAL64` / `INT32` `CFI_cdesc_t` descriptor
 * (including strided slices, OR unallocated `ALLOCATABLE` rank-1 descriptors
 * allocated automatically via `CFI_allocate`!) from `hval`.
 *
 * @param[in] hval Source `JSON_VAL` array handle.
 * @param[in,out] io_arr_desc Target CFI array descriptor.
 * @return `FORTRAN_SERDE_OK` or error code.
 */
FORTRAN_SERDE_EXPORT FORTRAN_SERDE_NO_DISCARD fortran_serde_error_t
fortran_serde_cfi_array_from_json(fortran_serde_i32_t hval,
                                  fortran_serde_cfi_cdesc_t *io_arr_desc);

/**
 * @brief Persists an assumed-rank (`rank == 1` or `rank == 2`) strided `REAL64`
 * or `INT32` `CFI_cdesc_t` slice (`A(1:10:2, :)`) into `db_ptr`.
 *
 * @param[in] db_ptr Active `c_orm_db_t *` connection.
 * @param[in] sql_desc Rank-0 `CHARACTER(LEN=*)` `INSERT` SQL descriptor.
 * @param[in] arr_desc Rank-1 or Rank-2 numeric CFI descriptor.
 * @return `FORTRAN_SERDE_OK` or error code.
 */
FORTRAN_SERDE_EXPORT FORTRAN_SERDE_NO_DISCARD fortran_serde_error_t
fortran_serde_cfi_sql_insert_numeric(void *db_ptr,
                                     const fortran_serde_cfi_cdesc_t *sql_desc,
                                     const fortran_serde_cfi_cdesc_t *arr_desc);

/**
 * @brief Executes a single-column SQL query and allocates/hydrates a 1D
 * `ALLOCATABLE` `REAL64` or `INT32` `CFI_cdesc_t` descriptor directly from C
 * via `CFI_allocate`!
 *
 * @param[in] db_ptr Active `c_orm_db_t *` connection.
 * @param[in] sql_desc Rank-0 `CHARACTER(LEN=*)` `SELECT` SQL descriptor.
 * @param[in,out] out_alloc_desc Rank-1 `ALLOCATABLE` CFI descriptor.
 * @param[out] out_count Optional pointer receiving hydrated element count.
 * @return `FORTRAN_SERDE_OK` or error code.
 */
FORTRAN_SERDE_EXPORT FORTRAN_SERDE_NO_DISCARD fortran_serde_error_t
fortran_serde_cfi_sql_query_vec_alloc(void *db_ptr,
                                      const fortran_serde_cfi_cdesc_t *sql_desc,
                                      fortran_serde_cfi_cdesc_t *out_alloc_desc,
                                      fortran_serde_i32_t *out_count);

/**
 * @brief Bulk-persists a contiguous or strided rank-1 `CFI_cdesc_t` array slice
 * of derived-type structs (`structs(1:N:2)`) into `db_ptr`.
 *
 * @param[in] db_ptr Active `c_orm_db_t *` connection.
 * @param[in] dialect Target `fortran_serde_sql_dialect_t`.
 * @param[in] is_upsert Non-zero for dialect `UPSERT`, `0` for `INSERT`.
 * @param[in] hmeta `STRUCT_META` handle.
 * @param[in] arr_desc Rank-1 derived-type CFI descriptor.
 * @return `FORTRAN_SERDE_OK` or error code.
 */
FORTRAN_SERDE_EXPORT FORTRAN_SERDE_NO_DISCARD fortran_serde_error_t
fortran_serde_cfi_sql_insert_structs(void *db_ptr,
                                     fortran_serde_sql_dialect_t dialect,
                                     fortran_serde_i32_t is_upsert,
                                     fortran_serde_i32_t hmeta,
                                     const fortran_serde_cfi_cdesc_t *arr_desc);

/**
 * @brief Hydrates a rank-1 `ALLOCATABLE` derived-type struct array descriptor
 * directly from a SQL `SELECT` query (`db_ptr != NULL`) OR from a `JSONArray`
 * handle (`db_ptr == NULL`, `harr_if_json > 0`) via `CFI_allocate`!
 *
 * @param[in] db_ptr Active `c_orm_db_t *` (or `NULL` when hydrating from JSON).
 * @param[in] sql_desc Rank-0 `CHARACTER(LEN=*)` SQL query (`NULL` if JSON).
 * @param[in] harr_if_json `JSON_VAL` array handle when `db_ptr == NULL`.
 * @param[in] hmeta `STRUCT_META` handle.
 * @param[in,out] out_alloc_desc Rank-1 `ALLOCATABLE` derived-type CFI
 * descriptor.
 * @param[out] out_count Optional pointer receiving allocated element count.
 * @return `FORTRAN_SERDE_OK` or error code.
 */
FORTRAN_SERDE_EXPORT FORTRAN_SERDE_NO_DISCARD fortran_serde_error_t
fortran_serde_cfi_hydrate_structs_alloc(
    void *db_ptr, const fortran_serde_cfi_cdesc_t *sql_desc,
    fortran_serde_i32_t harr_if_json, fortran_serde_i32_t hmeta,
    fortran_serde_cfi_cdesc_t *out_alloc_desc, fortran_serde_i32_t *out_count);

#ifdef __cplusplus
}
#endif /* __cplusplus */

#endif /* FORTRAN_SERDE_FFI_H */
