/**
 * @file fortran_serde_internal.h
 * @brief Shared private ISO C89 structures, JSON DOM handle helpers, and
 * upstream `cdd-c` includes across `src/fortran_serde_*.c`.
 */

#ifndef FORTRAN_SERDE_INTERNAL_H
/** @brief Header guard for fortran_serde_internal.h. */
#define FORTRAN_SERDE_INTERNAL_H

/* clang-format off */
#ifndef C_ORM_TEST_ALLOCATOR
/** @brief Enable c-orm custom allocator hooks across internal TUs. */
#define C_ORM_TEST_ALLOCATOR 1
#endif
#include "fortran_serde_export.h"
#include "fortran_serde_error.h"
#include "fortran_serde_alloc.h"
#include "fortran_serde_handles.h"
#include "fortran_serde_strings.h"
#include "fortran_serde_cfi_c89.h"
#include "fortran_serde_json.h"
#include "c_orm_meta.h"
#include "c_cdd/json_dom.h"
#include "c_cdd/reflect.h"
#include "classes/parse/cdd_serde.h"
#include "c89stringutils_string_extras.h"
/* clang-format on */

#ifdef __cplusplus
extern "C" {
#endif /* __cplusplus */

/**
 * @brief Destructor callback freeing an owned `JSON_Value *` tree.
 *
 * @param[in] ptr `JSON_Value *` pointer to free.
 * @return `FORTRAN_SERDE_OK`.
 */
FORTRAN_SERDE_NO_DISCARD fortran_serde_error_t fs_json_val_dtor(void *ptr);

/**
 * @brief Wraps a newly allocated `JSON_Value *` into an owned 31-bit handle,
 * freeing `val` automatically if handle registration fails.
 *
 * @param[in] val Newly allocated `JSON_Value *` pointer.
 * @param[out] out_hval Receives positive 31-bit `JSON_VAL` handle.
 * @return `FORTRAN_SERDE_OK` or error code.
 */
FORTRAN_SERDE_NO_DISCARD fortran_serde_error_t
fs_wrap_owned_json(JSON_Value *val, fortran_serde_i32_t *out_hval);

/**
 * @brief Wraps a borrowed `const JSON_Value *` into a non-owning 31-bit
 * `JSON_VAL` handle without `-Wcast-qual` warnings.
 *
 * @param[in] cval Non-NULL borrowed `JSON_Value *`.
 * @param[out] out_hval Receives positive 31-bit borrowed handle.
 * @return `FORTRAN_SERDE_OK` or error code.
 */
FORTRAN_SERDE_NO_DISCARD fortran_serde_error_t
fs_wrap_borrowed_json(const JSON_Value *cval, fortran_serde_i32_t *out_hval);

/**
 * @brief Resolves a `JSON_VAL` handle into its `JSON_Value *` pointer.
 *
 * @param[in] hval `JSON_VAL` handle.
 * @param[out] out_val Receives `JSON_Value *` pointer.
 * @return `FORTRAN_SERDE_OK` or handle error code.
 */
FORTRAN_SERDE_NO_DISCARD fortran_serde_error_t
fs_get_json_val(fortran_serde_i32_t hval, JSON_Value **out_val);

#ifdef __cplusplus
}
#endif /* __cplusplus */

#endif /* FORTRAN_SERDE_INTERNAL_H */
