/**
 * @file fortran_serde_handles.h
 * @brief Positive 31-bit tagged generation-counted handle registry (`handle >
 * 0`) supporting owned roots and borrowed views across FORTRAN I through
 * Fortran 2023.
 */

#ifndef FORTRAN_SERDE_HANDLES_H
/** @brief Header guard for fortran_serde_handles.h. */
#define FORTRAN_SERDE_HANDLES_H

/* clang-format off */
#include "fortran_serde_error.h"
/* clang-format on */

#ifdef __cplusplus
extern "C" {
#endif /* __cplusplus */

/**
 * @brief Resource tag discriminators encoded into bits `16..20` of every
 * 31-bit `fortran-serde` handle.
 */
typedef enum fortran_serde_handle_tag {
  /** @brief Wildcard tag (`0`) matching any active handle during inspection. */
  FORTRAN_SERDE_HTAG_ANY = 0,
  /** @brief `JSON_Value *` DOM value (`1`). */
  FORTRAN_SERDE_HTAG_JSON_VAL = 1,
  /** @brief `JSON_Object *` DOM object view (`2`). */
  FORTRAN_SERDE_HTAG_JSON_OBJ = 2,
  /** @brief `JSON_Array *` DOM array view (`3`). */
  FORTRAN_SERDE_HTAG_JSON_ARR = 3,
  /** @brief `struct cdd_json_push_parser *` streaming parser (`4`). */
  FORTRAN_SERDE_HTAG_PUSH_PARSER = 4,
  /** @brief `fortran_serde_struct_meta_t *` reflection descriptor (`5`). */
  FORTRAN_SERDE_HTAG_STRUCT_META = 5,
  /** @brief `fortran_serde_record_t *` slot-bound legacy record (`6`). */
  FORTRAN_SERDE_HTAG_RECORD_BINDING = 6,
  /** @brief `fortran_serde_enum_meta_t *` enum reflection descriptor (`7`). */
  FORTRAN_SERDE_HTAG_ENUM_META = 7,
  /** @brief `cdd_c_abstract_struct_t *` dynamic dictionary (`8`). */
  FORTRAN_SERDE_HTAG_ABSTRACT_STRUCT = 8,
  /** @brief `cdd_c_abstract_struct_array_t *` dynamic row array (`9`). */
  FORTRAN_SERDE_HTAG_ABSTRACT_ARRAY = 9,
  /** @brief `struct sql_table_t *` parsed SQL DDL table AST (`10`). */
  FORTRAN_SERDE_HTAG_SQL_TABLE_AST = 10,
  /** @brief `struct CddCQueryProjection *` parsed SQL projection (`11`). */
  FORTRAN_SERDE_HTAG_SQL_PROJECTION = 11,
  /** @brief `fortran_serde_sql_params_t *` bound SQL parameter list (`12`). */
  FORTRAN_SERDE_HTAG_SQL_BATCH_BIND = 12,
  /** @brief `cdd_c_hydrate_router_t *` query-hash hydration router (`13`). */
  FORTRAN_SERDE_HTAG_HYDRATE_ROUTER = 13
} fortran_serde_handle_tag_t;

/**
 * @brief Destructor callback invoked when an owned (`owns_ptr != 0`) handle is
 * released.
 *
 * @param[in] ptr Underlying C object pointer to destroy.
 * @return `FORTRAN_SERDE_OK` on success, or cleanup error code.
 */
typedef fortran_serde_error_t (*fortran_serde_handle_dtor_fn)(void *ptr);

/**
 * @brief Registers a C resource pointer in the 31-bit tagged handle table.
 *
 * All returned handles satisfy `out_handle > 0` so 1957 `FORTRAN (I)` 3-way
 * arithmetic `IF (IHND) neg, zero, pos` always takes the positive branch.
 *
 * @param[in] ptr Non-NULL resource pointer.
 * @param[in] tag Resource tag (`FORTRAN_SERDE_HTAG_JSON_VAL..HYDRATE_ROUTER`).
 * @param[in] owns_ptr Non-zero if releasing the handle destroys `ptr`.
 * @param[in] dtor Optional destructor callback invoked when `owns_ptr != 0`.
 * @param[out] out_handle Receives positive 31-bit encoded handle.
 * @return `FORTRAN_SERDE_OK`, `FORTRAN_SERDE_ERROR_NULL_POINTER`,
 * `FORTRAN_SERDE_ERROR_INVALID_ARGUMENT`, or
 * `FORTRAN_SERDE_ERROR_HANDLE_TABLE_FULL`.
 */
FORTRAN_SERDE_EXPORT FORTRAN_SERDE_NO_DISCARD fortran_serde_error_t
fortran_serde_handle_register(void *ptr, fortran_serde_handle_tag_t tag,
                              int owns_ptr, fortran_serde_handle_dtor_fn dtor,
                              fortran_serde_i32_t *out_handle);

/**
 * @brief Registers a borrowed `const void *` resource (`owns_ptr = 0`) in the
 * 31-bit tagged handle table without casting away `const`.
 *
 * @param[in] ptr Non-NULL borrowed const pointer.
 * @param[in] tag Resource tag (`FORTRAN_SERDE_HTAG_JSON_VAL..HYDRATE_ROUTER`).
 * @param[out] out_handle Receives positive 31-bit borrowed handle.
 * @return `FORTRAN_SERDE_OK`, `NULL_POINTER`, `INVALID_ARGUMENT`, or
 * `HANDLE_TABLE_FULL`.
 */
FORTRAN_SERDE_EXPORT FORTRAN_SERDE_NO_DISCARD fortran_serde_error_t
fortran_serde_handle_register_const(const void *ptr,
                                    fortran_serde_handle_tag_t tag,
                                    fortran_serde_i32_t *out_handle);

/**
 * @brief Resolves and validates a 31-bit handle against `expected_tag`.
 *
 * @param[in] handle Encoded 31-bit handle (`> 0`).
 * @param[in] expected_tag Expected resource tag (or `FORTRAN_SERDE_HTAG_ANY`).
 * @param[out] out_ptr Receives underlying C resource pointer.
 * @return `FORTRAN_SERDE_OK`, `FORTRAN_SERDE_ERROR_NULL_POINTER`,
 * `FORTRAN_SERDE_ERROR_INVALID_HANDLE`, `FORTRAN_SERDE_ERROR_STALE_HANDLE`, or
 * `FORTRAN_SERDE_ERROR_BAD_HANDLE_TAG`.
 */
FORTRAN_SERDE_EXPORT FORTRAN_SERDE_NO_DISCARD fortran_serde_error_t
fortran_serde_handle_resolve(fortran_serde_i32_t handle,
                             fortran_serde_handle_tag_t expected_tag,
                             void **out_ptr);

/**
 * @brief Inspects metadata encoded in an active 31-bit handle.
 *
 * @param[in] handle Encoded 31-bit handle.
 * @param[out] out_tag Optional pointer receiving `fortran_serde_handle_tag_t`.
 * @param[out] out_gen Optional pointer receiving 9-bit generation (`1..511`).
 * @param[out] out_owns Optional pointer receiving `1` if owned, `0` borrowed.
 * @return `FORTRAN_SERDE_OK`, `FORTRAN_SERDE_ERROR_INVALID_HANDLE`, or
 * `FORTRAN_SERDE_ERROR_STALE_HANDLE`.
 */
FORTRAN_SERDE_EXPORT FORTRAN_SERDE_NO_DISCARD fortran_serde_error_t
fortran_serde_handle_inspect(fortran_serde_i32_t handle,
                             fortran_serde_handle_tag_t *out_tag,
                             fortran_serde_i32_t *out_gen,
                             fortran_serde_i32_t *out_owns);

/**
 * @brief Detaches an owned pointer from `handle` without invoking its
 * destructor, retiring the handle slot and advancing its generation counter.
 *
 * Fails with `FORTRAN_SERDE_ERROR_OWNERSHIP_VIOLATION` if `handle` is borrowed.
 *
 * @param[in] handle Encoded 31-bit owned handle.
 * @param[in] expected_tag Expected resource tag (or `FORTRAN_SERDE_HTAG_ANY`).
 * @param[out] out_ptr Receives detached C pointer (caller assumes ownership).
 * @return `FORTRAN_SERDE_OK`, `FORTRAN_SERDE_ERROR_NULL_POINTER`,
 * `FORTRAN_SERDE_ERROR_INVALID_HANDLE`, `FORTRAN_SERDE_ERROR_STALE_HANDLE`,
 * `FORTRAN_SERDE_ERROR_BAD_HANDLE_TAG`, or
 * `FORTRAN_SERDE_ERROR_OWNERSHIP_VIOLATION`.
 */
FORTRAN_SERDE_EXPORT FORTRAN_SERDE_NO_DISCARD fortran_serde_error_t
fortran_serde_handle_detach(fortran_serde_i32_t handle,
                            fortran_serde_handle_tag_t expected_tag,
                            void **out_ptr);

/**
 * @brief Releases `handle`, invoking its destructor when `owns_ptr != 0` and
 * advancing the slot's 9-bit generation counter (`1..511`).
 *
 * @param[in] handle Encoded 31-bit handle.
 * @return `FORTRAN_SERDE_OK`, `FORTRAN_SERDE_ERROR_INVALID_HANDLE`, or
 * `FORTRAN_SERDE_ERROR_STALE_HANDLE`.
 */
FORTRAN_SERDE_EXPORT FORTRAN_SERDE_NO_DISCARD fortran_serde_error_t
fortran_serde_handle_release(fortran_serde_i32_t handle);

/**
 * @brief Releases all currently active handles in the registry.
 *
 * @return First destructor error encountered, or `FORTRAN_SERDE_OK`.
 */
FORTRAN_SERDE_EXPORT FORTRAN_SERDE_NO_DISCARD fortran_serde_error_t
fortran_serde_handles_reset_all(void);

/**
 * @brief Returns the number of currently active handle slots.
 *
 * @param[out] out_count Receives count of active handles (`0..256`).
 * @return `FORTRAN_SERDE_OK`, or `FORTRAN_SERDE_ERROR_NULL_POINTER`.
 */
FORTRAN_SERDE_EXPORT FORTRAN_SERDE_NO_DISCARD fortran_serde_error_t
fortran_serde_handles_active_count(fortran_serde_u32_t *out_count);

#ifdef __cplusplus
}
#endif /* __cplusplus */

#endif /* FORTRAN_SERDE_HANDLES_H */
