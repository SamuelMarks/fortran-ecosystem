/**
 * @file fortran_serde_cfi_c89.h
 * @brief Strict ISO C89 `CFI_cdesc_t` descriptor layout shim and byte-stride
 * walker supporting TS 29113 / Fortran 2018 & Fortran 2023 `CHARACTER(LEN=*)`,
 * assumed-rank `DIMENSION(..)`, strided slices, and derived-type arrays.
 */

#ifndef FORTRAN_SERDE_CFI_C89_H
/** @brief Header guard for fortran_serde_cfi_c89.h. */
#define FORTRAN_SERDE_CFI_C89_H

/* clang-format off */
#include "fortran_serde_error.h"
/* clang-format on */

#ifdef __cplusplus
extern "C" {
#endif /* __cplusplus */

/** @brief Maximum Fortran array rank in ISO/IEC TS 29113 (`15`). */
#define FORTRAN_SERDE_CFI_MAX_RANK 15

/** @brief `CFI_attribute_pointer` (`POINTER`). */
#define FORTRAN_SERDE_CFI_ATTR_POINTER 0
/** @brief `CFI_attribute_allocatable` (`ALLOCATABLE`). */
#define FORTRAN_SERDE_CFI_ATTR_ALLOCATABLE 1
/** @brief `CFI_attribute_other` (non-pointer, non-allocatable). */
#define FORTRAN_SERDE_CFI_ATTR_OTHER 2

/**
 * @brief Strict ISO C89 dimension triple matching TS 29113 `CFI_dim_t`.
 */
typedef struct fortran_serde_cfi_dim {
  /** @brief Lower bound of dimension (`lower_bound`). */
  ptrdiff_t lower_bound;
  /** @brief Number of elements along dimension (`extent`). */
  ptrdiff_t extent;
  /** @brief Signed byte stride (`sm`) between consecutive elements. */
  ptrdiff_t sm;
} fortran_serde_cfi_dim_t;

/**
 * @brief Strict ISO C89 C descriptor layout matching TS 29113 `CFI_cdesc_t`
 * (verified byte-for-byte against `<ISO_Fortran_binding.h>` at test time).
 *
 * Note: `CFI_type_t` in GCC/GFortran and Flang `<ISO_Fortran_binding.h>` is
 * `int16_t` (`fortran_serde_i16_t`), placed immediately after `rank` (`int8_t`)
 * and `attribute` (`int8_t`), giving exact 24-byte header size on LP64/LLP64
 * before `dim[]`.
 */
typedef struct fortran_serde_cfi_cdesc {
  /** @brief Base address of Fortran object data (`NULL` if unallocated). */
  void *base_addr;
  /** @brief Storage size in bytes of a single scalar/array element. */
  size_t elem_len;
  /** @brief ABI version (`CFI_VERSION`). */
  int version;
  /** @brief Array rank (`0..15`). */
  fortran_serde_i8_t rank;
  /** @brief Pointer/allocatable attribute (`0`, `1`, or `2`). */
  fortran_serde_i8_t attribute;
  /** @brief Interoperable type specifier (`CFI_type_t`, 16-bit signed). */
  fortran_serde_i16_t type;
  /** @brief Dimension triples (`dim[0..rank-1]`). */
  fortran_serde_cfi_dim_t dim[FORTRAN_SERDE_CFI_MAX_RANK];
} fortran_serde_cfi_cdesc_t;

/**
 * @brief Verifies at runtime that `fortran_serde_cfi_cdesc_t` matches host
 * `<ISO_Fortran_binding.h>` `CFI_cdesc_t` field offsets and sizes
 * byte-for-byte.
 *
 * @return `FORTRAN_SERDE_OK` when ABI layout matches, or
 * `FORTRAN_SERDE_ERROR_SYSTEM` on mismatch.
 */
FORTRAN_SERDE_EXPORT FORTRAN_SERDE_NO_DISCARD fortran_serde_error_t
fortran_serde_cfi_abi_verify(void);

/**
 * @brief Validates a rank-0 scalar `CHARACTER(LEN=*)` descriptor.
 *
 * @param[in] desc Candidate CFI descriptor pointer.
 * @return `FORTRAN_SERDE_OK`, `FORTRAN_SERDE_ERROR_NULL_POINTER`,
 * `FORTRAN_SERDE_ERROR_DESCRIPTOR_RANK`, or
 * `FORTRAN_SERDE_ERROR_DESCRIPTOR_TYPE`.
 */
FORTRAN_SERDE_EXPORT FORTRAN_SERDE_NO_DISCARD fortran_serde_error_t
fortran_serde_cfi_validate_char0(const fortran_serde_cfi_cdesc_t *desc);

/**
 * @brief Validates an array descriptor against expected rank and element size.
 *
 * @param[in] desc Candidate CFI descriptor pointer.
 * @param[in] expected_rank Expected rank (`1..15`), or `0` to accept `1..15`.
 * @param[in] expected_elem_len Expected `elem_len` in bytes, or `0` for any
 * `>= 1`.
 * @param[in] require_allocated Non-zero if `base_addr` must be non-NULL when
 * total element count is non-zero.
 * @return `FORTRAN_SERDE_OK` or descriptor/NULL error code.
 */
FORTRAN_SERDE_EXPORT FORTRAN_SERDE_NO_DISCARD fortran_serde_error_t
fortran_serde_cfi_validate_array(const fortran_serde_cfi_cdesc_t *desc,
                                 int expected_rank, size_t expected_elem_len,
                                 int require_allocated);

/**
 * @brief Computes the total element count and checks contiguity of an array
 * descriptor.
 *
 * @param[in] desc Validated array CFI descriptor (`rank >= 1`).
 * @param[out] out_total Receives product of `dim[0..rank-1].extent`.
 * @param[out] out_is_contiguous Optional pointer receiving `1` if column-major
 * contiguous (`sm[0] == elem_len`, `sm[d] == sm[d-1]*extent[d-1]`), else `0`.
 * @return `FORTRAN_SERDE_OK`, `FORTRAN_SERDE_ERROR_NULL_POINTER`,
 * `FORTRAN_SERDE_ERROR_DESCRIPTOR_RANK`, or `FORTRAN_SERDE_ERROR_OVERFLOW`.
 */
FORTRAN_SERDE_EXPORT FORTRAN_SERDE_NO_DISCARD fortran_serde_error_t
fortran_serde_cfi_total_elems(const fortran_serde_cfi_cdesc_t *desc,
                              size_t *out_total, int *out_is_contiguous);

/**
 * @brief Computes the byte address of flat column-major element `linear_idx`
 * (`0 <= linear_idx < total_elems`) across arbitrary positive or negative
 * byte strides `sm` (supporting slices such as `A(1:N:2, :)` and `A(N:1:-1)`).
 *
 * @param[in] desc Validated allocated CFI array descriptor.
 * @param[in] linear_idx 0-based column-major element index.
 * @param[out] out_elem_ptr Receives mutable element byte address.
 * @return `FORTRAN_SERDE_OK`, `FORTRAN_SERDE_ERROR_NULL_POINTER`,
 * `FORTRAN_SERDE_ERROR_DESCRIPTOR_RANK`, or `FORTRAN_SERDE_ERROR_OUT_OF_RANGE`.
 */
FORTRAN_SERDE_EXPORT FORTRAN_SERDE_NO_DISCARD fortran_serde_error_t
fortran_serde_cfi_elem_ptr(const fortran_serde_cfi_cdesc_t *desc,
                           size_t linear_idx, void **out_elem_ptr);

#ifdef __cplusplus
}
#endif /* __cplusplus */

#endif /* FORTRAN_SERDE_CFI_C89_H */
