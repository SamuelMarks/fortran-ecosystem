/**
 * @file fortran_serde_cfi_c89.c
 * @brief Strict ISO C89 `CFI_cdesc_t` descriptor validation, ABI layout check,
 * contiguity detection, and arbitrary-stride column-major element addressing.
 */

/* clang-format off */
#include "fortran_serde_cfi_c89.h"
#if defined(FORTRAN_SERDE_HAS_CFI_HEADER)
#include <ISO_Fortran_binding.h>
#endif
/* clang-format on */

FORTRAN_SERDE_EXPORT FORTRAN_SERDE_NO_DISCARD fortran_serde_error_t
fortran_serde_cfi_abi_verify(void) {
#if defined(FORTRAN_SERDE_HAS_CFI_HEADER)
  int mismatch =
      (offsetof(fortran_serde_cfi_cdesc_t, base_addr) !=
       offsetof(CFI_cdesc_t, base_addr)) ||
      (offsetof(fortran_serde_cfi_cdesc_t, elem_len) !=
       offsetof(CFI_cdesc_t, elem_len)) ||
      (offsetof(fortran_serde_cfi_cdesc_t, version) !=
       offsetof(CFI_cdesc_t, version)) ||
      (offsetof(fortran_serde_cfi_cdesc_t, rank) !=
       offsetof(CFI_cdesc_t, rank)) ||
      (offsetof(fortran_serde_cfi_cdesc_t, attribute) !=
       offsetof(CFI_cdesc_t, attribute)) ||
      (offsetof(fortran_serde_cfi_cdesc_t, type) !=
       offsetof(CFI_cdesc_t, type)) ||
      (offsetof(fortran_serde_cfi_cdesc_t, dim) !=
       offsetof(CFI_cdesc_t, dim)) ||
      (sizeof(fortran_serde_cfi_dim_t) != sizeof(CFI_dim_t)) ||
      (FORTRAN_SERDE_CFI_ATTR_POINTER != CFI_attribute_pointer) ||
      (FORTRAN_SERDE_CFI_ATTR_ALLOCATABLE != CFI_attribute_allocatable) ||
      (FORTRAN_SERDE_CFI_ATTR_OTHER != CFI_attribute_other);
  return (fortran_serde_error_t)(mismatch * (int)FORTRAN_SERDE_ERROR_SYSTEM);
#else
  return FORTRAN_SERDE_OK;
#endif
}

FORTRAN_SERDE_EXPORT FORTRAN_SERDE_NO_DISCARD fortran_serde_error_t
fortran_serde_cfi_validate_char0(const fortran_serde_cfi_cdesc_t *desc) {
  if (!desc) {
    return FORTRAN_SERDE_ERROR_NULL_POINTER;
  }
  if (desc->rank != 0) {
    return FORTRAN_SERDE_ERROR_DESCRIPTOR_RANK;
  }
  if (desc->elem_len > 0u && !desc->base_addr) {
    return FORTRAN_SERDE_ERROR_DESCRIPTOR_TYPE;
  }
  return FORTRAN_SERDE_OK;
}

FORTRAN_SERDE_EXPORT FORTRAN_SERDE_NO_DISCARD fortran_serde_error_t
fortran_serde_cfi_validate_array(const fortran_serde_cfi_cdesc_t *desc,
                                 int expected_rank, size_t expected_elem_len,
                                 int require_allocated) {
  int r;
  int d;
  int has_zero_extent = 0;

  if (!desc) {
    return FORTRAN_SERDE_ERROR_NULL_POINTER;
  }
  r = (int)desc->rank;
  if (r < 1 || r > FORTRAN_SERDE_CFI_MAX_RANK) {
    return FORTRAN_SERDE_ERROR_DESCRIPTOR_RANK;
  }
  if (expected_rank != 0 && r != expected_rank) {
    return FORTRAN_SERDE_ERROR_DESCRIPTOR_RANK;
  }
  if (desc->elem_len == 0u ||
      (expected_elem_len != 0u && desc->elem_len != expected_elem_len)) {
    return FORTRAN_SERDE_ERROR_DESCRIPTOR_TYPE;
  }
  for (d = 0; d < r; d++) {
    if (desc->dim[d].extent < 0) {
      return FORTRAN_SERDE_ERROR_DESCRIPTOR_TYPE;
    }
    if (desc->dim[d].extent == 0) {
      has_zero_extent = 1;
    }
  }
  if (require_allocated && !has_zero_extent && !desc->base_addr) {
    return FORTRAN_SERDE_ERROR_NULL_POINTER;
  }
  return FORTRAN_SERDE_OK;
}

FORTRAN_SERDE_EXPORT FORTRAN_SERDE_NO_DISCARD fortran_serde_error_t
fortran_serde_cfi_total_elems(const fortran_serde_cfi_cdesc_t *desc,
                              size_t *out_total, int *out_is_contiguous) {
  size_t total = 1u;
  ptrdiff_t expected_sm;
  int contig = 1;
  int d;
  int r;

  if (!desc || !out_total) {
    return FORTRAN_SERDE_ERROR_NULL_POINTER;
  }
  r = (int)desc->rank;
  if (r < 1 || r > FORTRAN_SERDE_CFI_MAX_RANK) {
    return FORTRAN_SERDE_ERROR_DESCRIPTOR_RANK;
  }
  expected_sm = (ptrdiff_t)desc->elem_len;
  for (d = 0; d < r; d++) {
    size_t ext;
    if (desc->dim[d].extent < 0) {
      return FORTRAN_SERDE_ERROR_DESCRIPTOR_TYPE;
    }
    ext = (size_t)desc->dim[d].extent;
    if (ext > 1u && desc->dim[d].sm != expected_sm) {
      contig = 0;
    }
    if (ext > 0u && total > (((size_t)-1) / ext)) {
      return FORTRAN_SERDE_ERROR_OVERFLOW;
    }
    total *= ext;
    expected_sm = (ptrdiff_t)((size_t)expected_sm * ext);
  }
  *out_total = total;
  if (out_is_contiguous) {
    *out_is_contiguous = contig;
  }
  return FORTRAN_SERDE_OK;
}

FORTRAN_SERDE_EXPORT FORTRAN_SERDE_NO_DISCARD fortran_serde_error_t
fortran_serde_cfi_elem_ptr(const fortran_serde_cfi_cdesc_t *desc,
                           size_t linear_idx, void **out_elem_ptr) {
  size_t total = 0u;
  size_t rem = linear_idx;
  ptrdiff_t byte_off = 0;
  int d;
  fortran_serde_error_t rc;

  if (!desc || !out_elem_ptr) {
    return FORTRAN_SERDE_ERROR_NULL_POINTER;
  }
  rc = fortran_serde_cfi_total_elems(desc, &total, NULL);
  if (rc != FORTRAN_SERDE_OK) {
    *out_elem_ptr = NULL;
    return rc;
  }
  if (linear_idx >= total || !desc->base_addr) {
    *out_elem_ptr = NULL;
    return FORTRAN_SERDE_ERROR_OUT_OF_RANGE;
  }
  for (d = 0; d < (int)desc->rank; d++) {
    size_t ext = (size_t)desc->dim[d].extent;
    size_t coord = rem % ext;
    rem /= ext;
    byte_off += (ptrdiff_t)coord * desc->dim[d].sm;
  }
  *out_elem_ptr = (void *)((char *)desc->base_addr + byte_off);
  return FORTRAN_SERDE_OK;
}
