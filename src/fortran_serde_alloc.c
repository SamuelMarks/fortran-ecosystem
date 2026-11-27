/**
 * @file fortran_serde_alloc.c
 * @brief Unified OOM-injectable allocator implementation coordinating
 * `fortran-serde`, `cdd-c` JSON DOM, and `c-orm` under a single countdown.
 */

/* clang-format off */
#ifndef C_ORM_TEST_ALLOCATOR
/** @brief Enable c-orm custom allocator hooks when building allocator bridge. */
#define C_ORM_TEST_ALLOCATOR 1
#endif
#include "fortran_serde_alloc.h"
#include "c_cdd/json_dom.h"
#include "c_orm_meta.h"
#include <stdlib.h>
#include <string.h>
/* clang-format on */

/** @brief Active deterministic OOM countdown (`<= 0` means disabled). */
static fortran_serde_i32_t g_fault_steps = 0;

/**
 * @brief Consumes one allocation step and checks whether to inject OOM.
 *
 * @return `FORTRAN_SERDE_ERROR_MEMORY` when the countdown hits zero, else
 * `FORTRAN_SERDE_OK`.
 */
static FORTRAN_SERDE_NO_DISCARD fortran_serde_error_t fs_consume_step(void) {
  if (g_fault_steps > 0) {
    g_fault_steps--;
    if (g_fault_steps == 0) {
      return FORTRAN_SERDE_ERROR_MEMORY;
    }
  }
  return FORTRAN_SERDE_OK;
}

/**
 * @brief Upstream `JSON_Malloc_Function` adapter wired into `cdd-c`.
 *
 * @param[in] sz Requested byte size.
 * @return Allocated heap block, or `NULL` on injected OOM.
 */
static void *fs_cdd_json_malloc_cb(size_t sz) {
  if (fs_consume_step() != FORTRAN_SERDE_OK) {
    return NULL;
  }
  return malloc(sz);
}

/**
 * @brief Upstream `JSON_Free_Function` adapter wired into `cdd-c`.
 *
 * @param[in] ptr Heap block to release.
 */
static void fs_cdd_json_free_cb(void *ptr) { free(ptr); }

/**
 * @brief Upstream `c_orm_malloc_fn_t` adapter wired into `c-orm`.
 *
 * @param[in] sz Requested byte size.
 * @param[out] out_ptr Receives allocated pointer or `NULL`.
 * @return `C_ORM_OK` or `C_ORM_ERROR_MEMORY`.
 */
static c_orm_error_t fs_corm_malloc_cb(size_t sz, void **out_ptr) {
  void *p = NULL;
  if (fs_consume_step() != FORTRAN_SERDE_OK) {
    *out_ptr = NULL;
    return C_ORM_ERROR_MEMORY;
  }
  p = malloc(sz == 0u ? 1u : sz);
  *out_ptr = p;
  return p ? C_ORM_OK : C_ORM_ERROR_MEMORY;
}

/**
 * @brief Upstream `c_orm_realloc_fn_t` adapter wired into `c-orm`.
 *
 * @param[in] ptr Existing block or `NULL`.
 * @param[in] sz New byte size.
 * @param[out] out_ptr Receives reallocated pointer or `NULL`.
 * @return `C_ORM_OK` or `C_ORM_ERROR_MEMORY`.
 */
static c_orm_error_t fs_corm_realloc_cb(void *ptr, size_t sz, void **out_ptr) {
  void *p = NULL;
  if (fs_consume_step() != FORTRAN_SERDE_OK) {
    *out_ptr = NULL;
    return C_ORM_ERROR_MEMORY;
  }
  p = realloc(ptr, sz == 0u ? 1u : sz);
  *out_ptr = p;
  return p ? C_ORM_OK : C_ORM_ERROR_MEMORY;
}

/**
 * @brief Upstream `c_orm_free_fn_t` adapter wired into `c-orm`.
 *
 * @param[in] ptr Heap block to release.
 * @return `C_ORM_OK`.
 */
static c_orm_error_t fs_corm_free_cb(void *ptr) {
  free(ptr);
  return C_ORM_OK;
}

FORTRAN_SERDE_EXPORT FORTRAN_SERDE_NO_DISCARD fortran_serde_error_t
fortran_serde_alloc_init(void) {
  cdd_c_error_t cdd_rc = cdd_json_set_allocation_functions(
      fs_cdd_json_malloc_cb, fs_cdd_json_free_cb);
  c_orm_error_t orm_rc = c_orm_set_allocators(
      fs_corm_malloc_cb, fs_corm_realloc_cb, fs_corm_free_cb);
  return fortran_serde_error_keep(
      fortran_serde_error_from_cdd((fortran_serde_i32_t)cdd_rc),
      fortran_serde_error_from_c_orm((fortran_serde_i32_t)orm_rc));
}

FORTRAN_SERDE_EXPORT FORTRAN_SERDE_NO_DISCARD fortran_serde_error_t
fortran_serde_alloc_reset(void) {
  cdd_c_error_t cdd_rc;
  c_orm_error_t orm_rc;
  g_fault_steps = 0;
  cdd_rc = cdd_json_set_allocation_functions(NULL, NULL);
  orm_rc = c_orm_reset_allocators();
  return fortran_serde_error_keep(
      fortran_serde_error_from_cdd((fortran_serde_i32_t)cdd_rc),
      fortran_serde_error_from_c_orm((fortran_serde_i32_t)orm_rc));
}

FORTRAN_SERDE_EXPORT FORTRAN_SERDE_NO_DISCARD fortran_serde_error_t
fortran_serde_fault_inject_after(fortran_serde_i32_t steps) {
  if (steps <= 0) {
    return fortran_serde_alloc_reset();
  }
  g_fault_steps = steps;
  return fortran_serde_alloc_init();
}

FORTRAN_SERDE_EXPORT FORTRAN_SERDE_NO_DISCARD fortran_serde_error_t
fortran_serde_fault_remaining(fortran_serde_i32_t *out_steps) {
  if (!out_steps) {
    return FORTRAN_SERDE_ERROR_NULL_POINTER;
  }
  *out_steps = g_fault_steps;
  return FORTRAN_SERDE_OK;
}

FORTRAN_SERDE_EXPORT FORTRAN_SERDE_NO_DISCARD fortran_serde_error_t
fortran_serde_malloc(size_t sz, void **out_ptr) {
  void *p = NULL;
  if (!out_ptr) {
    return FORTRAN_SERDE_ERROR_NULL_POINTER;
  }
  if (fs_consume_step() != FORTRAN_SERDE_OK) {
    *out_ptr = NULL;
    return FORTRAN_SERDE_ERROR_MEMORY;
  }
  p = malloc(sz == 0u ? 1u : sz);
  *out_ptr = p;
  return p ? FORTRAN_SERDE_OK : FORTRAN_SERDE_ERROR_MEMORY;
}

FORTRAN_SERDE_EXPORT FORTRAN_SERDE_NO_DISCARD fortran_serde_error_t
fortran_serde_calloc(size_t count, size_t elem_sz, void **out_ptr) {
  void *p = NULL;
  size_t n_elems = (count == 0u) ? 1u : count;
  size_t e_sz = (elem_sz == 0u) ? 1u : elem_sz;
  if (!out_ptr) {
    return FORTRAN_SERDE_ERROR_NULL_POINTER;
  }
  if (n_elems > (((size_t)-1) / e_sz)) {
    *out_ptr = NULL;
    return FORTRAN_SERDE_ERROR_OVERFLOW;
  }
  if (fs_consume_step() != FORTRAN_SERDE_OK) {
    *out_ptr = NULL;
    return FORTRAN_SERDE_ERROR_MEMORY;
  }
  p = calloc(n_elems, e_sz);
  *out_ptr = p;
  return p ? FORTRAN_SERDE_OK : FORTRAN_SERDE_ERROR_MEMORY;
}

FORTRAN_SERDE_EXPORT FORTRAN_SERDE_NO_DISCARD fortran_serde_error_t
fortran_serde_realloc(void *ptr, size_t new_sz, void **out_ptr) {
  void *p = NULL;
  if (!out_ptr) {
    return FORTRAN_SERDE_ERROR_NULL_POINTER;
  }
  if (fs_consume_step() != FORTRAN_SERDE_OK) {
    *out_ptr = NULL;
    return FORTRAN_SERDE_ERROR_MEMORY;
  }
  p = realloc(ptr, new_sz == 0u ? 1u : new_sz);
  *out_ptr = p;
  return p ? FORTRAN_SERDE_OK : FORTRAN_SERDE_ERROR_MEMORY;
}

FORTRAN_SERDE_EXPORT FORTRAN_SERDE_NO_DISCARD fortran_serde_error_t
fortran_serde_free(void *ptr) {
  free(ptr);
  return FORTRAN_SERDE_OK;
}

FORTRAN_SERDE_EXPORT FORTRAN_SERDE_NO_DISCARD fortran_serde_error_t
fortran_serde_strdup(const char *src, char **out_str) {
  if (!src || !out_str) {
    return FORTRAN_SERDE_ERROR_NULL_POINTER;
  }
  return fortran_serde_strndup(src, strlen(src), out_str);
}

FORTRAN_SERDE_EXPORT FORTRAN_SERDE_NO_DISCARD fortran_serde_error_t
fortran_serde_strndup(const char *src, size_t len, char **out_str) {
  void *raw = NULL;
  char *buf = NULL;
  fortran_serde_error_t rc;
  if (!out_str || (len > 0u && !src)) {
    return FORTRAN_SERDE_ERROR_NULL_POINTER;
  }
  if (len == (size_t)-1) {
    *out_str = NULL;
    return FORTRAN_SERDE_ERROR_OVERFLOW;
  }
  rc = fortran_serde_malloc(len + 1u, &raw);
  if (rc != FORTRAN_SERDE_OK) {
    *out_str = NULL;
    return rc;
  }
  buf = (char *)raw;
  if (len > 0u) {
    memcpy(buf, src, len);
  }
  buf[len] = '\0';
  *out_str = buf;
  return FORTRAN_SERDE_OK;
}
