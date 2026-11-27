/**
 * @file fortran_serde_alloc.h
 * @brief OOM-injectable ISO C89 heap allocator bridge coordinating
 * `cdd_json_set_allocation_functions`, `c_orm_set_allocators`, and internal
 * `fortran-serde` allocations under a deterministic step-countdown injector.
 */

#ifndef FORTRAN_SERDE_ALLOC_H
/** @brief Header guard for fortran_serde_alloc.h. */
#define FORTRAN_SERDE_ALLOC_H

/* clang-format off */
#include "fortran_serde_error.h"
/* clang-format on */

#ifdef __cplusplus
extern "C" {
#endif /* __cplusplus */

/**
 * @brief Initializes allocator bridges across `fortran-serde`, `cdd-c`, and
 * `c-orm`.
 *
 * @return `FORTRAN_SERDE_OK` on success.
 */
FORTRAN_SERDE_EXPORT FORTRAN_SERDE_NO_DISCARD fortran_serde_error_t
fortran_serde_alloc_init(void);

/**
 * @brief Clears any active OOM countdown and restores default allocators.
 *
 * @return `FORTRAN_SERDE_OK` on success.
 */
FORTRAN_SERDE_EXPORT FORTRAN_SERDE_NO_DISCARD fortran_serde_error_t
fortran_serde_alloc_reset(void);

/**
 * @brief Arms deterministic OOM fault injection to fail on the `steps`-th
 * allocation (`steps >= 1`; `steps <= 0` disables fault injection).
 *
 * @param[in] steps 1-based allocation step at which to return OOM, or `<= 0`
 * to disable.
 * @return `FORTRAN_SERDE_OK` on success.
 */
FORTRAN_SERDE_EXPORT FORTRAN_SERDE_NO_DISCARD fortran_serde_error_t
fortran_serde_fault_inject_after(fortran_serde_i32_t steps);

/**
 * @brief Queries remaining allocation steps before an injected OOM fault.
 *
 * @param[out] out_steps Receives current countdown value (`0` if inactive).
 * @return `FORTRAN_SERDE_OK`, or `FORTRAN_SERDE_ERROR_NULL_POINTER`.
 */
FORTRAN_SERDE_EXPORT FORTRAN_SERDE_NO_DISCARD fortran_serde_error_t
fortran_serde_fault_remaining(fortran_serde_i32_t *out_steps);

/**
 * @brief Allocates an uninitialized heap block of `sz` bytes (`>= 1` padded).
 *
 * @param[in] sz Number of bytes requested.
 * @param[out] out_ptr Receives allocated pointer, or `NULL` on error.
 * @return `FORTRAN_SERDE_OK`, `FORTRAN_SERDE_ERROR_NULL_POINTER`, or
 * `FORTRAN_SERDE_ERROR_MEMORY`.
 */
FORTRAN_SERDE_EXPORT FORTRAN_SERDE_NO_DISCARD fortran_serde_error_t
fortran_serde_malloc(size_t sz, void **out_ptr);

/**
 * @brief Allocates a zero-initialized heap block of `count * elem_sz` bytes.
 *
 * @param[in] count Number of elements.
 * @param[in] elem_sz Byte size per element.
 * @param[out] out_ptr Receives zeroed pointer, or `NULL` on error.
 * @return `FORTRAN_SERDE_OK`, `FORTRAN_SERDE_ERROR_NULL_POINTER`,
 * `FORTRAN_SERDE_ERROR_OVERFLOW`, or `FORTRAN_SERDE_ERROR_MEMORY`.
 */
FORTRAN_SERDE_EXPORT FORTRAN_SERDE_NO_DISCARD fortran_serde_error_t
fortran_serde_calloc(size_t count, size_t elem_sz, void **out_ptr);

/**
 * @brief Resizes an existing heap block to `new_sz` bytes.
 *
 * @param[in] ptr Existing allocation (or `NULL` to allocate fresh).
 * @param[in] new_sz Desired byte size.
 * @param[out] out_ptr Receives reallocated pointer (`ptr` unchanged on OOM).
 * @return `FORTRAN_SERDE_OK`, `FORTRAN_SERDE_ERROR_NULL_POINTER`, or
 * `FORTRAN_SERDE_ERROR_MEMORY`.
 */
FORTRAN_SERDE_EXPORT FORTRAN_SERDE_NO_DISCARD fortran_serde_error_t
fortran_serde_realloc(void *ptr, size_t new_sz, void **out_ptr);

/**
 * @brief Releases a heap block allocated via `fortran_serde_*` (safe on NULL).
 *
 * @param[in] ptr Heap block to free (may be `NULL`).
 * @return `FORTRAN_SERDE_OK`.
 */
FORTRAN_SERDE_EXPORT FORTRAN_SERDE_NO_DISCARD fortran_serde_error_t
fortran_serde_free(void *ptr);

/**
 * @brief Duplicates a NUL-terminated C string via `fortran_serde_malloc`.
 *
 * @param[in] src Source NUL-terminated string.
 * @param[out] out_str Receives newly allocated copy.
 * @return `FORTRAN_SERDE_OK`, `FORTRAN_SERDE_ERROR_NULL_POINTER`, or
 * `FORTRAN_SERDE_ERROR_MEMORY`.
 */
FORTRAN_SERDE_EXPORT FORTRAN_SERDE_NO_DISCARD fortran_serde_error_t
fortran_serde_strdup(const char *src, char **out_str);

/**
 * @brief Duplicates `len` bytes into a NUL-terminated heap string.
 *
 * @param[in] src Source byte buffer (may be NULL when `len == 0`).
 * @param[in] len Number of bytes to copy.
 * @param[out] out_str Receives newly allocated `len + 1` byte string.
 * @return `FORTRAN_SERDE_OK`, `FORTRAN_SERDE_ERROR_NULL_POINTER`, or
 * `FORTRAN_SERDE_ERROR_MEMORY`.
 */
FORTRAN_SERDE_EXPORT FORTRAN_SERDE_NO_DISCARD fortran_serde_error_t
fortran_serde_strndup(const char *src, size_t len, char **out_str);

#ifdef __cplusplus
}
#endif /* __cplusplus */

#endif /* FORTRAN_SERDE_ALLOC_H */
