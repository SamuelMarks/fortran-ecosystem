/**
 * @file fortran_serde_export.h
 * @brief Symbol visibility, no-discard attributes, and ABI-stable ISO C89 POD
 * numeric and string length types for fortran-serde.
 */

#ifndef FORTRAN_SERDE_EXPORT_H
/** @brief Header guard for fortran_serde_export.h. */
#define FORTRAN_SERDE_EXPORT_H

/* clang-format off */
#include <stddef.h>
#if defined(_MSC_VER) && _MSC_VER < 1600
typedef signed __int8 fortran_serde_i8_t;
typedef unsigned __int8 fortran_serde_u8_t;
typedef signed __int16 fortran_serde_i16_t;
typedef unsigned __int16 fortran_serde_u16_t;
typedef signed __int32 fortran_serde_i32_t;
typedef unsigned __int32 fortran_serde_u32_t;
typedef signed __int64 fortran_serde_i64_t;
typedef unsigned __int64 fortran_serde_u64_t;
#else
#include <stdint.h>
/** @brief Signed 8-bit integer (`INTEGER(C_INT8_T)`). */
typedef int8_t fortran_serde_i8_t;
/** @brief Unsigned 8-bit integer (`INTEGER(C_INT8_T)` unsigned). */
typedef uint8_t fortran_serde_u8_t;
/** @brief Signed 16-bit integer (`INTEGER*2` / `INTEGER(C_INT16_T)`). */
typedef int16_t fortran_serde_i16_t;
/** @brief Unsigned 16-bit integer. */
typedef uint16_t fortran_serde_u16_t;
/** @brief Signed 32-bit integer (`INTEGER*4` / `INTEGER(C_INT32_T)`). */
typedef int32_t fortran_serde_i32_t;
/** @brief Unsigned 32-bit integer. */
typedef uint32_t fortran_serde_u32_t;
/** @brief Signed 64-bit integer (`INTEGER*8` / `INTEGER(C_INT64_T)`). */
typedef int64_t fortran_serde_i64_t;
/** @brief Unsigned 64-bit integer. */
typedef uint64_t fortran_serde_u64_t;
#endif
/* clang-format on */

#ifdef __cplusplus
extern "C" {
#endif /* __cplusplus */

#ifndef FORTRAN_SERDE_EXPORT
#if defined(_WIN32) || defined(__CYGWIN__)
#if defined(FORTRAN_SERDE_SHARED)
#if defined(fortran_serde_c_EXPORTS)
/** @brief Shared library export attribute on Windows. */
#define FORTRAN_SERDE_EXPORT __declspec(dllexport)
#else
/** @brief Shared library import attribute on Windows. */
#define FORTRAN_SERDE_EXPORT __declspec(dllimport)
#endif
#else
/** @brief Static library visibility macro on Windows. */
#define FORTRAN_SERDE_EXPORT
#endif
#elif defined(__GNUC__) && __GNUC__ >= 4
/** @brief Default ELF/Mach-O symbol visibility attribute. */
#define FORTRAN_SERDE_EXPORT __attribute__((visibility("default")))
#else
/** @brief Fallback empty symbol visibility macro. */
#define FORTRAN_SERDE_EXPORT
#endif
#endif /* FORTRAN_SERDE_EXPORT */

#ifndef FORTRAN_SERDE_NO_DISCARD
#if defined(__clang__) || (defined(__GNUC__) && __GNUC__ >= 4)
/** @brief Compiler attribute warning when an error return is discarded. */
#define FORTRAN_SERDE_NO_DISCARD __attribute__((warn_unused_result))
#elif defined(_MSC_VER) && _MSC_VER >= 1700
/** @brief SAL annotation warning when an error return is discarded. */
#define FORTRAN_SERDE_NO_DISCARD _Check_return_
#else
/** @brief Fallback no-discard annotation on legacy C89 compilers. */
#define FORTRAN_SERDE_NO_DISCARD
#endif
#endif /* FORTRAN_SERDE_NO_DISCARD */

/** @brief Semantic version string of `fortran-serde`. */
#define FORTRAN_SERDE_VERSION_STR "0.1.0"

/** @brief Maximum base-10 digits in `fortran_serde_decimal_t`. */
#define FORTRAN_SERDE_DECIMAL_MAX_DIGITS 38

/** @brief Fixed slot capacity of the 31-bit tagged handle registry. */
#define FORTRAN_SERDE_HANDLE_CAP 256

#if defined(FORTRAN_SERDE_LEGACY_INT_CHARLEN)
/** @brief Hidden Fortran CHARACTER length type under legacy/f2c ABIs. */
typedef int fortran_charlen_t;
#else
/** @brief Hidden Fortran CHARACTER length type on gfortran >= 8 and Flang. */
typedef size_t fortran_charlen_t;
#endif

/**
 * @brief ABI-stable 128-bit signed integer POD structure (`BIND(C)`).
 */
typedef struct fortran_serde_i128 {
  /** @brief Lower 64 bits (unsigned). */
  fortran_serde_u64_t low;
  /** @brief Upper 64 bits (signed two's complement). */
  fortran_serde_i64_t high;
} fortran_serde_i128_t;

/**
 * @brief ABI-stable 128-bit unsigned integer POD structure (`BIND(C)`).
 */
typedef struct fortran_serde_u128 {
  /** @brief Lower 64 bits. */
  fortran_serde_u64_t low;
  /** @brief Upper 64 bits. */
  fortran_serde_u64_t high;
} fortran_serde_u128_t;

/**
 * @brief ABI-stable single-precision complex number POD structure (`BIND(C)`).
 */
typedef struct fortran_serde_complex64 {
  /** @brief Real part (`REAL*4` / `C_FLOAT`). */
  float re;
  /** @brief Imaginary part (`REAL*4` / `C_FLOAT`). */
  float im;
} fortran_serde_complex64_t;

/**
 * @brief ABI-stable double-precision complex number POD structure (`BIND(C)`).
 */
typedef struct fortran_serde_complex128 {
  /** @brief Real part (`DOUBLE PRECISION` / `C_DOUBLE`). */
  double re;
  /** @brief Imaginary part (`DOUBLE PRECISION` / `C_DOUBLE`). */
  double im;
} fortran_serde_complex128_t;

/**
 * @brief ABI-stable exact 38-digit base-10 fixed-point decimal POD (`BIND(C)`
 * layout matching `fortran_orm_decimal_t`: 44 bytes).
 */
typedef struct fortran_serde_decimal {
  /** @brief `0` for non-negative, `1` for negative (`0` is always `0`). */
  fortran_serde_u8_t sign;
  /** @brief Active precision in digits (`1..38`). */
  fortran_serde_u8_t precision;
  /** @brief Fractional digits after radix point (`0..38`). */
  fortran_serde_u8_t scale;
  /** @brief Unpacked base-10 digits (`0..9`), least-significant at index 0. */
  fortran_serde_u8_t digits[FORTRAN_SERDE_DECIMAL_MAX_DIGITS];
  /** @brief Explicit reserved padding bytes (`0`) for 4-byte alignment. */
  fortran_serde_u8_t reserved[3];
} fortran_serde_decimal_t;

#ifdef __cplusplus
}
#endif /* __cplusplus */

#endif /* FORTRAN_SERDE_EXPORT_H */
