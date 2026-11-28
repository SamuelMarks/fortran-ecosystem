/**
 * @file test_legacy_f77_cfi_entries.c
 * @brief Comprehensive ISO C89 unit suite verifying 100% function, line, and
 * branch coverage across Tier-1 (`IFSRDF`, `IFSRDB`, `FSR*`), Tier-2 (`FS7*`),
 * Tier-3 (`fserde_f90_*`), and Tier-5 (`fortran_serde_cfi_*`) C89 bridges.
 */

/* clang-format off */
#include "fortran_serde_bridges.h"
#if defined(FORTRAN_SERDE_HAS_CFI_HEADER)
#include <ISO_Fortran_binding.h>
#endif
#include "greatest.h"
#include <stddef.h>
#include <string.h>
/* clang-format on */

/**
 * @brief Plain-old-data row used to verify DEC `RECORD`, AOS, and CFI struct
 * persistence and hydration.
 */
typedef struct cfi_row_pod {
  /** @brief Primary key identifier. */
  fortran_serde_i32_t id;
  /** @brief Floating-point payload value. */
  double val;
} cfi_row_pod_t;

/**
 * @brief Invokes all three mangled symbol aliases (`name_`, `name`, `NAME`)
 * expecting `FORTRAN_SERDE_ERROR_NULL_POINTER`.
 *
 * @param s_und Trailing-underscore symbol (`name_`).
 * @param s_low Lowercase symbol (`name`).
 * @param s_up Uppercase symbol (`NAME`).
 * @param args Parenthesized argument list with a NULL pointer.
 */
#define CHECK_SYM3_NULL(s_und, s_low, s_up, args)                              \
  do {                                                                         \
    ASSERT_EQ(FORTRAN_SERDE_ERROR_NULL_POINTER, s_und args);                   \
    ASSERT_EQ(FORTRAN_SERDE_ERROR_NULL_POINTER, s_low args);                   \
    ASSERT_EQ(FORTRAN_SERDE_ERROR_NULL_POINTER, s_up args);                    \
  } while (0)

/**
 * @brief Helper freeing a CFI `ALLOCATABLE` descriptor allocated via
 * `CFI_allocate` (or internal heap fallback).
 *
 * @param[in,out] desc CFI descriptor to release.
 * @return `FORTRAN_SERDE_OK` on success.
 */
static fortran_serde_error_t
free_cfi_alloc_desc(fortran_serde_cfi_cdesc_t *desc) {
  if (!desc || !desc->base_addr) {
    return FORTRAN_SERDE_OK;
  }
#if defined(FORTRAN_SERDE_HAS_CFI_HEADER)
  {
    int rc = CFI_deallocate((CFI_cdesc_t *)(void *)desc);
    return (rc == CFI_SUCCESS) ? FORTRAN_SERDE_OK : FORTRAN_SERDE_ERROR_MEMORY;
  }
#else
  {
    fortran_serde_error_t rc = fortran_serde_free(desc->base_addr);
    desc->base_addr = NULL;
    return rc;
  }
#endif
}

/**
 * @brief Initializes a rank-0 `CHARACTER(LEN=*)` CFI descriptor around a C
 * buffer.
 *
 * @param[out] desc Destination rank-0 CFI descriptor.
 * @param[in] buf Character buffer address.
 * @param[in] len Character byte length.
 * @return `FORTRAN_SERDE_OK`.
 */
static fortran_serde_error_t init_cfi_char0(fortran_serde_cfi_cdesc_t *desc,
                                            void *buf, size_t len) {
  memset(desc, 0, sizeof(*desc));
  desc->base_addr = buf;
  desc->elem_len = len;
#if defined(FORTRAN_SERDE_HAS_CFI_HEADER)
  desc->version = CFI_VERSION;
  desc->type = CFI_type_char;
#endif
  desc->rank = 0;
  desc->attribute = FORTRAN_SERDE_CFI_ATTR_OTHER;
  return FORTRAN_SERDE_OK;
}

/**
 * @brief Initializes an unallocated rank-1 `ALLOCATABLE` CFI descriptor.
 *
 * @param[out] desc Destination rank-1 `ALLOCATABLE` CFI descriptor.
 * @param[in] elem_len Element byte width (`4`, `8`, or `sizeof(struct)`).
 * @return `FORTRAN_SERDE_OK`.
 */
static fortran_serde_error_t init_cfi_alloc1d(fortran_serde_cfi_cdesc_t *desc,
                                              size_t elem_len) {
  memset(desc, 0, sizeof(*desc));
  desc->base_addr = NULL;
  desc->elem_len = elem_len;
#if defined(FORTRAN_SERDE_HAS_CFI_HEADER)
  desc->version = CFI_VERSION;
  if (elem_len == sizeof(double)) {
    desc->type = CFI_type_double;
  } else if (elem_len == sizeof(fortran_serde_i32_t)) {
    desc->type = CFI_type_int32_t;
  } else {
    desc->type = CFI_type_struct;
  }
#endif
  desc->rank = 1;
  desc->attribute = FORTRAN_SERDE_CFI_ATTR_ALLOCATABLE;
  return FORTRAN_SERDE_OK;
}

/**
 * @brief Exercises all three mangled linker aliases (`name_`, `name`, `NAME`)
 * for every Tier-1, Tier-2, and Tier-3 bridge function.
 *
 * @return Greatest test result status.
 */
TEST test_all_symbol_triplets(void) {
  fortran_serde_i32_t a = 0;
  double d = 0.0;
  char c[9] = "        ";
  fortran_charlen_t cl = (fortran_charlen_t)8;

  /* Tier 1: IFSRDF & IFSRDB return negative `-FORTRAN_SERDE_ERROR_NULL_POINTER`
   */
  ASSERT((int)ifsrdf_(NULL, &a, &a, &a, &d, &a, &a) < 0);
  ASSERT((int)ifsrdf(NULL, &a, &a, &a, &d, &a, &a) < 0);
  ASSERT((int)IFSRDF(NULL, &a, &a, &a, &d, &a, &a) < 0);

  ASSERT((int)ifsrdb_(NULL, &a, &a) < 0);
  ASSERT((int)ifsrdb(NULL, &a, &a) < 0);
  ASSERT((int)IFSRDB(NULL, &a, &a) < 0);

  /* Tier 1: All 25 `FSR*` subroutines */
  CHECK_SYM3_NULL(fsrini_, fsrini, FSRINI, (NULL));
  CHECK_SYM3_NULL(fsrcln_, fsrcln, FSRCLN, (NULL));
  CHECK_SYM3_NULL(fsrjpr_, fsrjpr, FSRJPR, (NULL, &a, &a, &a, &a));
  CHECK_SYM3_NULL(fsrjsr_, fsrjsr, FSRJSR, (NULL, &a, &a, &a, &a, &a, &a));
  CHECK_SYM3_NULL(fsrjgt_, fsrjgt, FSRJGT, (NULL, &a, &a, &a, &a, &a, &d, &a));
  CHECK_SYM3_NULL(fsrjst_, fsrjst, FSRJST, (NULL, &a, &a, &a, &a, &a, &d, &a));
  CHECK_SYM3_NULL(fsrptr_, fsrptr, FSRPTR, (NULL, &a, &a, &a, &a, &a));
  CHECK_SYM3_NULL(fsrsch_, fsrsch, FSRSCH, (NULL, &a, &a));
  CHECK_SYM3_NULL(fsrrcr_, fsrrcr, FSRRCR, (NULL, &a, &a, &a, &a, &a, &a));
  CHECK_SYM3_NULL(fsrrbd_, fsrrbd, FSRRBD,
                  (NULL, &a, &a, &a, &a, &a, &a, &a, &a, &a, &a));
  CHECK_SYM3_NULL(fsrrbf_, fsrrbf, FSRRBF,
                  (NULL, &a, &a, &a, &a, &a, &d, &a, &a, &a, &a));
  CHECK_SYM3_NULL(fsrr2j_, fsrr2j, FSRR2J, (NULL, &a, &a, &a, &a, &a, &a));
  CHECK_SYM3_NULL(fsrj2r_, fsrj2r, FSRJ2R, (NULL, &a, &a, &a, &a, &a));
  CHECK_SYM3_NULL(fsrecr_, fsrecr, FSRECR, (NULL, &a, &a, &a, &a, &a, &a));
  CHECK_SYM3_NULL(fsrevr_, fsrevr, FSREVR, (NULL, &a, &a, &a, &a, &a, &a));
  CHECK_SYM3_NULL(fsre2s_, fsre2s, FSRE2S, (NULL, &a, &a, &a, &a, &a, &a));
  CHECK_SYM3_NULL(fsrs2e_, fsrs2e, FSRS2E, (NULL, &a, &a, &a, &a, &a));
  CHECK_SYM3_NULL(fsrqex_, fsrqex, FSRQEX, (NULL, &a, &a, &a, &a, &a));
  CHECK_SYM3_NULL(fsrqsc_, fsrqsc, FSRQSC,
                  (NULL, &a, &a, &a, &a, &a, &d, &a, &a));
  CHECK_SYM3_NULL(fsrqvc_, fsrqvc, FSRQVC,
                  (NULL, &a, &a, &a, &a, &d, &a, &a, &a, &a, &a));
  CHECK_SYM3_NULL(fsrqrc_, fsrqrc, FSRQRC, (NULL, &a, &a, &a, &a));
  CHECK_SYM3_NULL(fsrqra_, fsrqra, FSRQRA, (NULL, &a, &a, &a, &a, &a));
  CHECK_SYM3_NULL(fsrqhy_, fsrqhy, FSRQHY,
                  (NULL, &a, &a, &a, &a, &a, &a, &a, &a));
  CHECK_SYM3_NULL(fsrfre_, fsrfre, FSRFRE, (NULL, &a));
  CHECK_SYM3_NULL(fsrerr_, fsrerr, FSRERR, (NULL, &a, &a, &a, &a, &a));

  /* Tier 2: All 25 `FS7*` subroutines */
  CHECK_SYM3_NULL(fs7ini_, fs7ini, FS7INI, (NULL));
  CHECK_SYM3_NULL(fs7cln_, fs7cln, FS7CLN, (NULL));
  CHECK_SYM3_NULL(fs7off_, fs7off, FS7OFF, (NULL, &a, &a, &a));
  CHECK_SYM3_NULL(fs7jpr_, fs7jpr, FS7JPR, (NULL, c, &a, &a, cl));
  CHECK_SYM3_NULL(fs7jsr_, fs7jsr, FS7JSR, (NULL, &a, c, &a, &a, cl));
  CHECK_SYM3_NULL(fs7jgt_, fs7jgt, FS7JGT,
                  (NULL, c, &a, &a, &d, c, &a, &a, cl, cl));
  CHECK_SYM3_NULL(fs7jst_, fs7jst, FS7JST,
                  (NULL, c, &a, &a, &d, c, &a, cl, cl));
  CHECK_SYM3_NULL(fs7ptr_, fs7ptr, FS7PTR, (NULL, &a, c, &a, &a, cl));
  CHECK_SYM3_NULL(fs7rcr_, fs7rcr, FS7RCR, (NULL, &a, &a, &a, &a, &a, cl));
  CHECK_SYM3_NULL(fs7rfd_, fs7rfd, FS7RFD,
                  (NULL, &a, c, &a, &a, &a, &a, &a, &a, &a, cl));
  CHECK_SYM3_NULL(fs7rch_, fs7rch, FS7RCH,
                  (NULL, &a, c, &a, &a, c, &a, cl, cl));
  CHECK_SYM3_NULL(fs7r2j_, fs7r2j, FS7R2J, (NULL, &a, &a, &a, c, &a, &a, cl));
  CHECK_SYM3_NULL(fs7j2r_, fs7j2r, FS7J2R, (NULL, &a, &a, c, &a, cl));
  CHECK_SYM3_NULL(fs7ecr_, fs7ecr, FS7ECR, (NULL, &a, &a, &a, &a, cl));
  CHECK_SYM3_NULL(fs7evr_, fs7evr, FS7EVR, (NULL, c, c, &a, &a, &a, cl, cl));
  CHECK_SYM3_NULL(fs7e2s_, fs7e2s, FS7E2S, (NULL, &a, c, &a, &a, cl));
  CHECK_SYM3_NULL(fs7s2e_, fs7s2e, FS7S2E, (NULL, c, &a, &a, cl));
  CHECK_SYM3_NULL(fs7qop_, fs7qop, FS7QOP, (NULL, &a, c, &a, cl));
  CHECK_SYM3_NULL(fs7qsc_, fs7qsc, FS7QSC,
                  (NULL, c, &a, &a, &a, &d, c, &a, &a, cl, cl));
  CHECK_SYM3_NULL(fs7qvc_, fs7qvc, FS7QVC,
                  (NULL, &a, c, &d, &a, &a, &a, &a, &a, cl));
  CHECK_SYM3_NULL(fs7qrc_, fs7qrc, FS7QRC,
                  (NULL, &a, &a, &a, &a, &a, c, &a, &a, cl));
  CHECK_SYM3_NULL(fs7qra_, fs7qra, FS7QRA,
                  (NULL, &a, &a, &a, &a, &a, &a, &a, &a));
  CHECK_SYM3_NULL(fs7qhy_, fs7qhy, FS7QHY,
                  (NULL, &a, &a, &a, &a, c, &a, &a, &a, cl));
  CHECK_SYM3_NULL(fs7fre_, fs7fre, FS7FRE, (NULL, &a));
  CHECK_SYM3_NULL(fs7err_, fs7err, FS7ERR, (NULL, c, &a, &a, cl));

  /* Tier 3: All 32 `fserde_f90_*` subroutines */
  CHECK_SYM3_NULL(fserde_f90_init_, fserde_f90_init, FSERDE_F90_INIT, (NULL));
  CHECK_SYM3_NULL(fserde_f90_cleanup_, fserde_f90_cleanup, FSERDE_F90_CLEANUP,
                  (NULL));
  CHECK_SYM3_NULL(fserde_f90_free_, fserde_f90_free, FSERDE_F90_FREE,
                  (NULL, &a));
  CHECK_SYM3_NULL(fserde_f90_error_, fserde_f90_error, FSERDE_F90_ERROR,
                  (NULL, c, &a, &a, cl));
  CHECK_SYM3_NULL(fserde_f90_json_parse_, fserde_f90_json_parse,
                  FSERDE_F90_JSON_PARSE, (NULL, c, &a, &a, cl));
  CHECK_SYM3_NULL(fserde_f90_json_ser_, fserde_f90_json_ser,
                  FSERDE_F90_JSON_SER, (NULL, &a, c, &a, &a, cl));
  CHECK_SYM3_NULL(fserde_f90_json_get_, fserde_f90_json_get,
                  FSERDE_F90_JSON_GET,
                  (NULL, c, &a, &a, &d, c, &a, &a, cl, cl));
  CHECK_SYM3_NULL(fserde_f90_json_set_, fserde_f90_json_set,
                  FSERDE_F90_JSON_SET, (NULL, c, &a, &a, &d, c, &a, cl, cl));
  CHECK_SYM3_NULL(fserde_f90_json_ptr_, fserde_f90_json_ptr,
                  FSERDE_F90_JSON_PTR, (NULL, &a, c, &a, &a, cl));
  CHECK_SYM3_NULL(fserde_f90_vec_to_json_, fserde_f90_vec_to_json,
                  FSERDE_F90_VEC_TO_JSON, (&d, NULL, &a, &a));
  CHECK_SYM3_NULL(fserde_f90_vec_from_json_, fserde_f90_vec_from_json,
                  FSERDE_F90_VEC_FROM_JSON, (NULL, &d, &a, &a, &a));
  CHECK_SYM3_NULL(fserde_f90_rec_create_, fserde_f90_rec_create,
                  FSERDE_F90_REC_CREATE, (NULL, &a, &a, &a, &a, &a, cl));
  CHECK_SYM3_NULL(fserde_f90_rec_field_, fserde_f90_rec_field,
                  FSERDE_F90_REC_FIELD,
                  (NULL, &a, c, &a, &a, &a, &a, &a, &a, &a, cl));
  CHECK_SYM3_NULL(fserde_f90_rec_field_d_, fserde_f90_rec_field_d,
                  FSERDE_F90_REC_FIELD_D,
                  (NULL, &a, c, &a, &a, &a, &a, &a, &d, &a, cl));
  CHECK_SYM3_NULL(fserde_f90_rec_char_, fserde_f90_rec_char,
                  FSERDE_F90_REC_CHAR, (NULL, &a, c, &a, &a, c, &a, cl, cl));
  CHECK_SYM3_NULL(fserde_f90_rec_to_json_, fserde_f90_rec_to_json,
                  FSERDE_F90_REC_TO_JSON, (NULL, &a, &a, &a, c, &a, &a, cl));
  CHECK_SYM3_NULL(fserde_f90_rec_from_json_, fserde_f90_rec_from_json,
                  FSERDE_F90_REC_FROM_JSON, (NULL, &a, &a, c, &a, cl));
  CHECK_SYM3_NULL(fserde_f90_rec_arr2j_, fserde_f90_rec_arr2j,
                  FSERDE_F90_REC_ARR2J, (NULL, &a, &a, &a, &a));
  CHECK_SYM3_NULL(fserde_f90_rec_j2arr_, fserde_f90_rec_j2arr,
                  FSERDE_F90_REC_J2ARR, (NULL, &a, &a, &a, &a, &a));
  CHECK_SYM3_NULL(fserde_f90_enum_create_, fserde_f90_enum_create,
                  FSERDE_F90_ENUM_CREATE, (NULL, &a, &a, &a, &a, cl));
  CHECK_SYM3_NULL(fserde_f90_enum_var_, fserde_f90_enum_var,
                  FSERDE_F90_ENUM_VAR, (NULL, c, c, &a, &a, &a, cl, cl));
  CHECK_SYM3_NULL(fserde_f90_enum_to_str_, fserde_f90_enum_to_str,
                  FSERDE_F90_ENUM_TO_STR, (NULL, &a, c, &a, &a, cl));
  CHECK_SYM3_NULL(fserde_f90_enum_from_str_, fserde_f90_enum_from_str,
                  FSERDE_F90_ENUM_FROM_STR, (NULL, c, &a, &a, cl));
  CHECK_SYM3_NULL(fserde_f90_enum_vec2s_, fserde_f90_enum_vec2s,
                  FSERDE_F90_ENUM_VEC2S, (NULL, &a, &a, c, &a, cl));
  CHECK_SYM3_NULL(fserde_f90_enum_s2vec_, fserde_f90_enum_s2vec,
                  FSERDE_F90_ENUM_S2VEC, (NULL, c, &a, &a, &a, cl));
  CHECK_SYM3_NULL(fserde_f90_sql_op_, fserde_f90_sql_op, FSERDE_F90_SQL_OP,
                  (NULL, &a, c, &a, cl));
  CHECK_SYM3_NULL(fserde_f90_sql_sfmt_, fserde_f90_sql_sfmt,
                  FSERDE_F90_SQL_SFMT,
                  (NULL, &a, &a, &a, &a, &d, c, c, &a, &a, cl, cl));
  CHECK_SYM3_NULL(fserde_f90_sql_qsc_, fserde_f90_sql_qsc, FSERDE_F90_SQL_QSC,
                  (NULL, c, &a, &a, &a, &d, c, &a, &a, cl, cl));
  CHECK_SYM3_NULL(fserde_f90_sql_mat_, fserde_f90_sql_mat, FSERDE_F90_SQL_MAT,
                  (NULL, &a, c, &d, &a, &a, &a, &a, &a, cl));
  CHECK_SYM3_NULL(fserde_f90_sql_rec_, fserde_f90_sql_rec, FSERDE_F90_SQL_REC,
                  (NULL, &a, &a, &a, &a, &a, c, &a, &a, cl));
  CHECK_SYM3_NULL(fserde_f90_sql_bulk_, fserde_f90_sql_bulk,
                  FSERDE_F90_SQL_BULK, (NULL, &a, &a, &a, &a, &a, &a, &a, &a));
  CHECK_SYM3_NULL(fserde_f90_sql_hyd_, fserde_f90_sql_hyd, FSERDE_F90_SQL_HYD,
                  (NULL, &a, &a, &a, &a, c, &a, &a, &a, cl));
  PASS();
}

/**
 * @brief Exercises every individual NULL-pointer parameter guard across Tier-1
 * (`fortran_serde_legacy.c`) and Tier-2/3 (`fortran_serde_f77_bridge.c`).
 *
 * @return Greatest test result status.
 */
TEST test_all_parameter_null_guards(void) {
  fortran_serde_i32_t a = 0, e = 0;
  double d = 0.0;
  char c[9] = "        ";
  fortran_charlen_t cl = (fortran_charlen_t)8;

  /* Tier 1 parameter-by-parameter NULL sweeps */
  ASSERT((int)IFSRDF(&a, NULL, &a, &a, &d, &a, &a) < 0);
  ASSERT((int)IFSRDF(&a, &a, NULL, &a, &d, &a, &a) < 0);
  ASSERT((int)IFSRDF(&a, &a, &a, NULL, &d, &a, &a) < 0);
  ASSERT((int)IFSRDF(&a, &a, &a, &a, NULL, &a, &a) < 0);
  ASSERT((int)IFSRDF(&a, &a, &a, &a, &d, NULL, &a) < 0);
  ASSERT((int)IFSRDF(&a, &a, &a, &a, &d, &a, NULL) < 0);
  ASSERT((int)IFSRDF(&a, &a, &a, &a, &d, &a, &a) < 0);

  ASSERT_EQ(FORTRAN_SERDE_OK, FS7JPR(&a, "{}", &e, &a, (fortran_charlen_t)2));
  ASSERT_EQ(FORTRAN_SERDE_OK, FS7FRE(&e, &a));

  ASSERT((int)IFSRDB(&a, NULL, &a) < 0);
  ASSERT((int)IFSRDB(&a, &a, NULL) < 0);

  ASSERT_EQ(FORTRAN_SERDE_ERROR_NULL_POINTER, FSRJPR(&a, NULL, &a, &a, &e));
  ASSERT_EQ(FORTRAN_SERDE_ERROR_NULL_POINTER, FSRJPR(&a, &a, NULL, &a, &e));
  ASSERT_EQ(FORTRAN_SERDE_ERROR_NULL_POINTER, FSRJPR(&a, &a, &a, NULL, &e));
  ASSERT_EQ(FORTRAN_SERDE_ERROR_NULL_POINTER, FSRJPR(&a, &a, &a, &a, NULL));

  ASSERT_EQ(FORTRAN_SERDE_ERROR_NULL_POINTER,
            FSRJSR(&a, NULL, &a, &a, &a, &a, &e));
  ASSERT_EQ(FORTRAN_SERDE_ERROR_NULL_POINTER,
            FSRJSR(&a, &a, NULL, &a, &a, &a, &e));
  ASSERT_EQ(FORTRAN_SERDE_ERROR_NULL_POINTER,
            FSRJSR(&a, &a, &a, NULL, &a, &a, &e));
  ASSERT_EQ(FORTRAN_SERDE_ERROR_NULL_POINTER,
            FSRJSR(&a, &a, &a, &a, NULL, &a, &e));
  ASSERT_EQ(FORTRAN_SERDE_ERROR_NULL_POINTER,
            FSRJSR(&a, &a, &a, &a, &a, NULL, &e));

  ASSERT_EQ(FORTRAN_SERDE_ERROR_NULL_POINTER,
            FSRJGT(&a, NULL, &a, &a, &a, &a, &d, &e));
  ASSERT_EQ(FORTRAN_SERDE_ERROR_NULL_POINTER,
            FSRJGT(&a, &a, NULL, &a, &a, &a, &d, &e));
  ASSERT_EQ(FORTRAN_SERDE_ERROR_NULL_POINTER,
            FSRJGT(&a, &a, &a, NULL, &a, &a, &d, &e));
  ASSERT_EQ(FORTRAN_SERDE_ERROR_NULL_POINTER,
            FSRJGT(&a, &a, &a, &a, NULL, &a, &d, &e));
  ASSERT_EQ(FORTRAN_SERDE_ERROR_NULL_POINTER,
            FSRJGT(&a, &a, &a, &a, &a, NULL, &d, &e));
  ASSERT_EQ(FORTRAN_SERDE_ERROR_NULL_POINTER,
            FSRJGT(&a, &a, &a, &a, &a, &a, NULL, &e));

  ASSERT_EQ(FORTRAN_SERDE_ERROR_NULL_POINTER,
            FSRJST(&a, NULL, &a, &a, &a, &a, &d, &e));
  ASSERT_EQ(FORTRAN_SERDE_ERROR_NULL_POINTER,
            FSRJST(&a, &a, NULL, &a, &a, &a, &d, &e));
  ASSERT_EQ(FORTRAN_SERDE_ERROR_NULL_POINTER,
            FSRJST(&a, &a, &a, NULL, &a, &a, &d, &e));
  ASSERT_EQ(FORTRAN_SERDE_ERROR_NULL_POINTER,
            FSRJST(&a, &a, &a, &a, NULL, &a, &d, &e));
  ASSERT_EQ(FORTRAN_SERDE_ERROR_NULL_POINTER,
            FSRJST(&a, &a, &a, &a, &a, NULL, &d, &e));
  ASSERT_EQ(FORTRAN_SERDE_ERROR_NULL_POINTER,
            FSRJST(&a, &a, &a, &a, &a, &a, NULL, &e));

  ASSERT_EQ(FORTRAN_SERDE_ERROR_NULL_POINTER, FSRPTR(&a, NULL, &a, &a, &a, &e));
  ASSERT_EQ(FORTRAN_SERDE_ERROR_NULL_POINTER, FSRPTR(&a, &a, NULL, &a, &a, &e));
  ASSERT_EQ(FORTRAN_SERDE_ERROR_NULL_POINTER, FSRPTR(&a, &a, &a, NULL, &a, &e));
  ASSERT_EQ(FORTRAN_SERDE_ERROR_NULL_POINTER, FSRPTR(&a, &a, &a, &a, NULL, &e));

  ASSERT_EQ(FORTRAN_SERDE_ERROR_NULL_POINTER, FSRSCH(&a, NULL, &e));

  ASSERT_EQ(FORTRAN_SERDE_ERROR_NULL_POINTER,
            FSRRCR(&a, NULL, &a, &a, &a, &a, &e));
  ASSERT_EQ(FORTRAN_SERDE_ERROR_NULL_POINTER,
            FSRRCR(&a, &a, NULL, &a, &a, &a, &e));
  ASSERT_EQ(FORTRAN_SERDE_ERROR_NULL_POINTER,
            FSRRCR(&a, &a, &a, NULL, &a, &a, &e));
  ASSERT_EQ(FORTRAN_SERDE_ERROR_NULL_POINTER,
            FSRRCR(&a, &a, &a, &a, NULL, &a, &e));
  ASSERT_EQ(FORTRAN_SERDE_ERROR_NULL_POINTER,
            FSRRCR(&a, &a, &a, &a, &a, NULL, &e));

  ASSERT_EQ(FORTRAN_SERDE_ERROR_NULL_POINTER,
            FSRRBD(&a, NULL, &a, &a, &a, &a, &a, &a, &a, &a, &e));
  ASSERT_EQ(FORTRAN_SERDE_ERROR_NULL_POINTER,
            FSRRBD(&a, &a, NULL, &a, &a, &a, &a, &a, &a, &a, &e));
  ASSERT_EQ(FORTRAN_SERDE_ERROR_NULL_POINTER,
            FSRRBD(&a, &a, &a, NULL, &a, &a, &a, &a, &a, &a, &e));
  ASSERT_EQ(FORTRAN_SERDE_ERROR_NULL_POINTER,
            FSRRBD(&a, &a, &a, &a, NULL, &a, &a, &a, &a, &a, &e));
  ASSERT_EQ(FORTRAN_SERDE_ERROR_NULL_POINTER,
            FSRRBD(&a, &a, &a, &a, &a, NULL, &a, &a, &a, &a, &e));
  ASSERT_EQ(FORTRAN_SERDE_ERROR_NULL_POINTER,
            FSRRBD(&a, &a, &a, &a, &a, &a, NULL, &a, &a, &a, &e));
  ASSERT_EQ(FORTRAN_SERDE_ERROR_NULL_POINTER,
            FSRRBD(&a, &a, &a, &a, &a, &a, &a, NULL, &a, &a, &e));
  ASSERT_EQ(FORTRAN_SERDE_ERROR_NULL_POINTER,
            FSRRBD(&a, &a, &a, &a, &a, &a, &a, &a, NULL, &a, &e));
  ASSERT_EQ(FORTRAN_SERDE_ERROR_NULL_POINTER,
            FSRRBD(&a, &a, &a, &a, &a, &a, &a, &a, &a, NULL, &e));

  ASSERT_EQ(FORTRAN_SERDE_ERROR_NULL_POINTER,
            FSRR2J(&a, NULL, &a, &a, &a, &a, &e));

  ASSERT_EQ(FORTRAN_SERDE_ERROR_NULL_POINTER, FSRJ2R(&a, NULL, &a, &a, &a, &e));
  ASSERT_EQ(FORTRAN_SERDE_ERROR_NULL_POINTER, FSRJ2R(&a, &a, NULL, &a, &a, &e));
  ASSERT_EQ(FORTRAN_SERDE_ERROR_NULL_POINTER, FSRJ2R(&a, &a, &a, NULL, &a, &e));
  ASSERT_EQ(FORTRAN_SERDE_ERROR_NULL_POINTER, FSRJ2R(&a, &a, &a, &a, NULL, &e));

  ASSERT_EQ(FORTRAN_SERDE_ERROR_NULL_POINTER,
            FSRECR(&a, NULL, &a, &a, &a, &a, &e));
  ASSERT_EQ(FORTRAN_SERDE_ERROR_NULL_POINTER,
            FSRECR(&a, &a, NULL, &a, &a, &a, &e));
  ASSERT_EQ(FORTRAN_SERDE_ERROR_NULL_POINTER,
            FSRECR(&a, &a, &a, NULL, &a, &a, &e));
  ASSERT_EQ(FORTRAN_SERDE_ERROR_NULL_POINTER,
            FSRECR(&a, &a, &a, &a, NULL, &a, &e));
  ASSERT_EQ(FORTRAN_SERDE_ERROR_NULL_POINTER,
            FSRECR(&a, &a, &a, &a, &a, NULL, &e));

  ASSERT_EQ(FORTRAN_SERDE_ERROR_NULL_POINTER,
            FSREVR(&a, NULL, &a, &a, &a, &a, &e));
  ASSERT_EQ(FORTRAN_SERDE_ERROR_NULL_POINTER,
            FSREVR(&a, &a, NULL, &a, &a, &a, &e));
  ASSERT_EQ(FORTRAN_SERDE_ERROR_NULL_POINTER,
            FSREVR(&a, &a, &a, NULL, &a, &a, &e));
  ASSERT_EQ(FORTRAN_SERDE_ERROR_NULL_POINTER,
            FSREVR(&a, &a, &a, &a, NULL, &a, &e));
  ASSERT_EQ(FORTRAN_SERDE_ERROR_NULL_POINTER,
            FSREVR(&a, &a, &a, &a, &a, NULL, &e));

  ASSERT_EQ(FORTRAN_SERDE_ERROR_NULL_POINTER,
            FSRE2S(&a, NULL, &a, &a, &a, &a, &e));
  ASSERT_EQ(FORTRAN_SERDE_ERROR_NULL_POINTER,
            FSRE2S(&a, &a, NULL, &a, &a, &a, &e));
  ASSERT_EQ(FORTRAN_SERDE_ERROR_NULL_POINTER,
            FSRE2S(&a, &a, &a, NULL, &a, &a, &e));
  ASSERT_EQ(FORTRAN_SERDE_ERROR_NULL_POINTER,
            FSRE2S(&a, &a, &a, &a, NULL, &a, &e));
  ASSERT_EQ(FORTRAN_SERDE_ERROR_NULL_POINTER,
            FSRE2S(&a, &a, &a, &a, &a, NULL, &e));

  ASSERT_EQ(FORTRAN_SERDE_ERROR_NULL_POINTER, FSRS2E(&a, NULL, &a, &a, &a, &e));
  ASSERT_EQ(FORTRAN_SERDE_ERROR_NULL_POINTER, FSRS2E(&a, &a, NULL, &a, &a, &e));
  ASSERT_EQ(FORTRAN_SERDE_ERROR_NULL_POINTER, FSRS2E(&a, &a, &a, NULL, &a, &e));
  ASSERT_EQ(FORTRAN_SERDE_ERROR_NULL_POINTER, FSRS2E(&a, &a, &a, &a, NULL, &e));

  ASSERT_EQ(FORTRAN_SERDE_ERROR_NULL_POINTER, FSRQEX(&a, NULL, &a, &a, &a, &e));
  ASSERT_EQ(FORTRAN_SERDE_ERROR_NULL_POINTER, FSRQEX(&a, &a, NULL, &a, &a, &e));
  ASSERT_EQ(FORTRAN_SERDE_ERROR_NULL_POINTER, FSRQEX(&a, &a, &a, NULL, &a, &e));
  ASSERT_EQ(FORTRAN_SERDE_ERROR_NULL_POINTER, FSRQEX(&a, &a, &a, &a, NULL, &e));

  ASSERT_EQ(FORTRAN_SERDE_ERROR_NULL_POINTER,
            FSRQSC(&a, NULL, &a, &a, &a, &a, &d, &a, &e));
  ASSERT_EQ(FORTRAN_SERDE_ERROR_NULL_POINTER,
            FSRQSC(&a, &a, NULL, &a, &a, &a, &d, &a, &e));
  ASSERT_EQ(FORTRAN_SERDE_ERROR_NULL_POINTER,
            FSRQSC(&a, &a, &a, NULL, &a, &a, &d, &a, &e));
  ASSERT_EQ(FORTRAN_SERDE_ERROR_NULL_POINTER,
            FSRQSC(&a, &a, &a, &a, NULL, &a, &d, &a, &e));
  ASSERT_EQ(FORTRAN_SERDE_ERROR_NULL_POINTER,
            FSRQSC(&a, &a, &a, &a, &a, NULL, &d, &a, &e));
  ASSERT_EQ(FORTRAN_SERDE_ERROR_NULL_POINTER,
            FSRQSC(&a, &a, &a, &a, &a, &a, NULL, &a, &e));
  ASSERT_EQ(FORTRAN_SERDE_ERROR_NULL_POINTER,
            FSRQSC(&a, &a, &a, &a, &a, &a, &d, NULL, &e));

  ASSERT_EQ(FORTRAN_SERDE_ERROR_NULL_POINTER,
            FSRQVC(&a, NULL, &a, &a, &a, &d, &a, &a, &a, &a, &e));
  ASSERT_EQ(FORTRAN_SERDE_ERROR_NULL_POINTER,
            FSRQVC(&a, &a, NULL, &a, &a, &d, &a, &a, &a, &a, &e));
  ASSERT_EQ(FORTRAN_SERDE_ERROR_NULL_POINTER,
            FSRQVC(&a, &a, &a, NULL, &a, &d, &a, &a, &a, &a, &e));
  ASSERT_EQ(FORTRAN_SERDE_ERROR_NULL_POINTER,
            FSRQVC(&a, &a, &a, &a, NULL, &d, &a, &a, &a, &a, &e));
  ASSERT_EQ(FORTRAN_SERDE_ERROR_NULL_POINTER,
            FSRQVC(&a, &a, &a, &a, &a, NULL, &a, &a, &a, &a, &e));
  ASSERT_EQ(FORTRAN_SERDE_ERROR_NULL_POINTER,
            FSRQVC(&a, &a, &a, &a, &a, &d, NULL, &a, &a, &a, &e));
  ASSERT_EQ(FORTRAN_SERDE_ERROR_NULL_POINTER,
            FSRQVC(&a, &a, &a, &a, &a, &d, &a, NULL, &a, &a, &e));
  ASSERT_EQ(FORTRAN_SERDE_ERROR_NULL_POINTER,
            FSRQVC(&a, &a, &a, &a, &a, &d, &a, &a, NULL, &a, &e));
  ASSERT_EQ(FORTRAN_SERDE_ERROR_NULL_POINTER,
            FSRQVC(&a, &a, &a, &a, &a, &d, &a, &a, &a, NULL, &e));

  ASSERT_EQ(FORTRAN_SERDE_ERROR_NULL_POINTER, FSRQRC(&a, NULL, &a, &a, &e));
  ASSERT_EQ(FORTRAN_SERDE_ERROR_NULL_POINTER, FSRQRC(&a, &a, NULL, &a, &e));
  ASSERT_EQ(FORTRAN_SERDE_ERROR_NULL_POINTER, FSRQRC(&a, &a, &a, NULL, &e));

  ASSERT_EQ(FORTRAN_SERDE_ERROR_NULL_POINTER, FSRQRA(&a, NULL, &a, &a, &a, &e));
  ASSERT_EQ(FORTRAN_SERDE_ERROR_NULL_POINTER, FSRQRA(&a, &a, NULL, &a, &a, &e));
  ASSERT_EQ(FORTRAN_SERDE_ERROR_NULL_POINTER, FSRQRA(&a, &a, &a, NULL, &a, &e));
  ASSERT_EQ(FORTRAN_SERDE_ERROR_NULL_POINTER, FSRQRA(&a, &a, &a, &a, NULL, &e));

  ASSERT_EQ(FORTRAN_SERDE_ERROR_NULL_POINTER,
            FSRQHY(&a, NULL, &a, &a, &a, &a, &a, &a, &e));
  ASSERT_EQ(FORTRAN_SERDE_ERROR_NULL_POINTER,
            FSRQHY(&a, &a, NULL, &a, &a, &a, &a, &a, &e));
  ASSERT_EQ(FORTRAN_SERDE_ERROR_NULL_POINTER,
            FSRQHY(&a, &a, &a, NULL, &a, &a, &a, &a, &e));
  ASSERT_EQ(FORTRAN_SERDE_ERROR_NULL_POINTER,
            FSRQHY(&a, &a, &a, &a, NULL, &a, &a, &a, &e));
  ASSERT_EQ(FORTRAN_SERDE_ERROR_NULL_POINTER,
            FSRQHY(&a, &a, &a, &a, &a, NULL, &a, &a, &e));
  ASSERT_EQ(FORTRAN_SERDE_ERROR_NULL_POINTER,
            FSRQHY(&a, &a, &a, &a, &a, &a, NULL, &a, &e));
  ASSERT_EQ(FORTRAN_SERDE_ERROR_NULL_POINTER,
            FSRQHY(&a, &a, &a, &a, &a, &a, &a, NULL, &e));

  ASSERT_EQ(FORTRAN_SERDE_ERROR_NULL_POINTER, FSRERR(&a, NULL, &a, &a, &a, &e));
  ASSERT_EQ(FORTRAN_SERDE_ERROR_NULL_POINTER, FSRERR(&a, &a, NULL, &a, &a, &e));
  ASSERT_EQ(FORTRAN_SERDE_ERROR_NULL_POINTER, FSRERR(&a, &a, &a, NULL, &a, &e));
  ASSERT_EQ(FORTRAN_SERDE_ERROR_NULL_POINTER, FSRERR(&a, &a, &a, &a, NULL, &e));

  /* Tier 2 & Tier 3 parameter-by-parameter NULL sweeps */
  ASSERT_EQ(FORTRAN_SERDE_ERROR_NULL_POINTER, FS7OFF(&a, NULL, &a, &e));
  ASSERT_EQ(FORTRAN_SERDE_ERROR_NULL_POINTER, FS7OFF(&a, &a, NULL, &e));
  ASSERT_EQ(FORTRAN_SERDE_ERROR_NULL_POINTER, FS7OFF(&a, &a, &a, NULL));

  ASSERT_EQ(FORTRAN_SERDE_ERROR_NULL_POINTER, FS7JPR(&a, NULL, &a, &e, cl));
  ASSERT_EQ(FORTRAN_SERDE_ERROR_NULL_POINTER, FS7JPR(&a, c, NULL, &e, cl));

  ASSERT_EQ(FORTRAN_SERDE_ERROR_NULL_POINTER, FS7JSR(&a, NULL, c, &a, &e, cl));
  ASSERT_EQ(FORTRAN_SERDE_ERROR_NULL_POINTER, FS7JSR(&a, &a, NULL, &a, &e, cl));
  ASSERT_EQ(FORTRAN_SERDE_ERROR_NULL_POINTER, FS7JSR(&a, &a, c, NULL, &e, cl));

  ASSERT_EQ(FORTRAN_SERDE_ERROR_NULL_POINTER,
            FS7JGT(&a, NULL, &a, &a, &d, c, &a, &e, cl, cl));
  ASSERT_EQ(FORTRAN_SERDE_ERROR_NULL_POINTER,
            FS7JGT(&a, c, NULL, &a, &d, c, &a, &e, cl, cl));
  ASSERT_EQ(FORTRAN_SERDE_ERROR_NULL_POINTER,
            FS7JGT(&a, c, &a, NULL, &d, c, &a, &e, cl, cl));
  ASSERT_EQ(FORTRAN_SERDE_ERROR_NULL_POINTER,
            FS7JGT(&a, c, &a, &a, NULL, c, &a, &e, cl, cl));
  ASSERT_EQ(FORTRAN_SERDE_ERROR_NULL_POINTER,
            FS7JGT(&a, c, &a, &a, &d, NULL, &a, &e, cl, cl));
  ASSERT_EQ(FORTRAN_SERDE_ERROR_NULL_POINTER,
            FS7JGT(&a, c, &a, &a, &d, c, NULL, &e, cl, cl));

  ASSERT_EQ(FORTRAN_SERDE_ERROR_NULL_POINTER,
            FS7JST(&a, NULL, &a, &a, &d, c, &e, cl, cl));
  ASSERT_EQ(FORTRAN_SERDE_ERROR_NULL_POINTER,
            FS7JST(&a, c, NULL, &a, &d, c, &e, cl, cl));
  ASSERT_EQ(FORTRAN_SERDE_ERROR_NULL_POINTER,
            FS7JST(&a, c, &a, NULL, &d, c, &e, cl, cl));
  ASSERT_EQ(FORTRAN_SERDE_ERROR_NULL_POINTER,
            FS7JST(&a, c, &a, &a, NULL, c, &e, cl, cl));
  ASSERT_EQ(FORTRAN_SERDE_ERROR_NULL_POINTER,
            FS7JST(&a, c, &a, &a, &d, NULL, &e, cl, cl));

  ASSERT_EQ(FORTRAN_SERDE_ERROR_NULL_POINTER, FS7PTR(&a, NULL, c, &a, &e, cl));
  ASSERT_EQ(FORTRAN_SERDE_ERROR_NULL_POINTER, FS7PTR(&a, &a, NULL, &a, &e, cl));
  ASSERT_EQ(FORTRAN_SERDE_ERROR_NULL_POINTER, FS7PTR(&a, &a, c, NULL, &e, cl));

  ASSERT_EQ(FORTRAN_SERDE_ERROR_NULL_POINTER,
            fserde_f90_vec_to_json(&d, &a, NULL, &e));
  ASSERT_EQ(FORTRAN_SERDE_ERROR_NULL_POINTER,
            fserde_f90_vec_from_json(&a, &d, NULL, &a, &e));
  ASSERT_EQ(FORTRAN_SERDE_ERROR_NULL_POINTER,
            fserde_f90_vec_from_json(&a, &d, &a, NULL, &e));

  ASSERT_EQ(FORTRAN_SERDE_ERROR_NULL_POINTER,
            FS7RCR(c, NULL, &a, &a, &a, &e, cl));
  ASSERT_EQ(FORTRAN_SERDE_ERROR_NULL_POINTER,
            FS7RCR(c, &a, NULL, &a, &a, &e, cl));
  ASSERT_EQ(FORTRAN_SERDE_ERROR_NULL_POINTER,
            FS7RCR(c, &a, &a, NULL, &a, &e, cl));
  ASSERT_EQ(FORTRAN_SERDE_ERROR_NULL_POINTER,
            FS7RCR(c, &a, &a, &a, NULL, &e, cl));

  ASSERT_EQ(FORTRAN_SERDE_ERROR_NULL_POINTER,
            FS7RFD(&a, NULL, c, &a, &a, &a, &a, &a, &a, &e, cl));
  ASSERT_EQ(FORTRAN_SERDE_ERROR_NULL_POINTER,
            FS7RFD(&a, &a, NULL, &a, &a, &a, &a, &a, &a, &e, cl));
  ASSERT_EQ(FORTRAN_SERDE_ERROR_NULL_POINTER,
            FS7RFD(&a, &a, c, NULL, &a, &a, &a, &a, &a, &e, cl));
  ASSERT_EQ(FORTRAN_SERDE_ERROR_NULL_POINTER,
            FS7RFD(&a, &a, c, &a, NULL, &a, &a, &a, &a, &e, cl));
  ASSERT_EQ(FORTRAN_SERDE_ERROR_NULL_POINTER,
            FS7RFD(&a, &a, c, &a, &a, NULL, &a, &a, &a, &e, cl));
  ASSERT_EQ(FORTRAN_SERDE_ERROR_NULL_POINTER,
            FS7RFD(&a, &a, c, &a, &a, &a, NULL, &a, &a, &e, cl));
  ASSERT_EQ(FORTRAN_SERDE_ERROR_NULL_POINTER,
            FS7RFD(&a, &a, c, &a, &a, &a, &a, NULL, &a, &e, cl));

  ASSERT_EQ(FORTRAN_SERDE_ERROR_NULL_POINTER,
            FS7RCH(&a, NULL, c, &a, &a, c, &e, cl, cl));
  ASSERT_EQ(FORTRAN_SERDE_ERROR_NULL_POINTER,
            FS7RCH(&a, &a, NULL, &a, &a, c, &e, cl, cl));
  ASSERT_EQ(FORTRAN_SERDE_ERROR_NULL_POINTER,
            FS7RCH(&a, &a, c, NULL, &a, c, &e, cl, cl));
  ASSERT_EQ(FORTRAN_SERDE_ERROR_NULL_POINTER,
            FS7RCH(&a, &a, c, &a, NULL, c, &e, cl, cl));
  ASSERT_EQ(FORTRAN_SERDE_ERROR_NULL_POINTER,
            FS7RCH(&a, &a, c, &a, &a, NULL, &e, cl, cl));

  ASSERT_EQ(FORTRAN_SERDE_ERROR_NULL_POINTER,
            FS7R2J(&a, NULL, &a, &a, c, &a, &e, cl));
  ASSERT_EQ(FORTRAN_SERDE_ERROR_NULL_POINTER,
            FS7R2J(&a, &a, &a, NULL, c, &a, &e, cl));
  ASSERT_EQ(FORTRAN_SERDE_ERROR_NULL_POINTER,
            FS7R2J(&a, &a, &a, &a, NULL, &a, &e, cl));
  ASSERT_EQ(FORTRAN_SERDE_ERROR_NULL_POINTER,
            FS7R2J(&a, &a, &a, &a, c, NULL, &e, cl));

  ASSERT_EQ(FORTRAN_SERDE_ERROR_NULL_POINTER, FS7J2R(&a, NULL, &a, c, &e, cl));
  ASSERT_EQ(FORTRAN_SERDE_ERROR_NULL_POINTER, FS7J2R(&a, &a, &a, NULL, &e, cl));

  ASSERT_EQ(FORTRAN_SERDE_ERROR_NULL_POINTER,
            fserde_f90_rec_arr2j(&a, NULL, &a, &a, &e));
  ASSERT_EQ(FORTRAN_SERDE_ERROR_NULL_POINTER,
            fserde_f90_rec_arr2j(&a, &a, NULL, &a, &e));
  ASSERT_EQ(FORTRAN_SERDE_ERROR_NULL_POINTER,
            fserde_f90_rec_arr2j(&a, &a, &a, NULL, &e));

  ASSERT_EQ(FORTRAN_SERDE_ERROR_NULL_POINTER,
            fserde_f90_rec_j2arr(&a, NULL, &a, &a, &a, &e));
  ASSERT_EQ(FORTRAN_SERDE_ERROR_NULL_POINTER,
            fserde_f90_rec_j2arr(&a, &a, NULL, &a, &a, &e));
  ASSERT_EQ(FORTRAN_SERDE_ERROR_NULL_POINTER,
            fserde_f90_rec_j2arr(&a, &a, &a, NULL, &a, &e));
  ASSERT_EQ(FORTRAN_SERDE_ERROR_NULL_POINTER,
            fserde_f90_rec_j2arr(&a, &a, &a, &a, NULL, &e));

  ASSERT_EQ(FORTRAN_SERDE_ERROR_NULL_POINTER, FS7ECR(c, NULL, &a, &a, &e, cl));
  ASSERT_EQ(FORTRAN_SERDE_ERROR_NULL_POINTER, FS7ECR(c, &a, NULL, &a, &e, cl));
  ASSERT_EQ(FORTRAN_SERDE_ERROR_NULL_POINTER, FS7ECR(c, &a, &a, NULL, &e, cl));

  ASSERT_EQ(FORTRAN_SERDE_ERROR_NULL_POINTER,
            FS7EVR(&a, NULL, c, &a, &a, &e, cl, cl));
  ASSERT_EQ(FORTRAN_SERDE_ERROR_NULL_POINTER,
            FS7EVR(&a, c, NULL, &a, &a, &e, cl, cl));
  ASSERT_EQ(FORTRAN_SERDE_ERROR_NULL_POINTER,
            FS7EVR(&a, c, c, NULL, &a, &e, cl, cl));
  ASSERT_EQ(FORTRAN_SERDE_ERROR_NULL_POINTER,
            FS7EVR(&a, c, c, &a, NULL, &e, cl, cl));

  ASSERT_EQ(FORTRAN_SERDE_ERROR_NULL_POINTER, FS7E2S(&a, NULL, c, &a, &e, cl));
  ASSERT_EQ(FORTRAN_SERDE_ERROR_NULL_POINTER, FS7E2S(&a, &a, NULL, &a, &e, cl));
  ASSERT_EQ(FORTRAN_SERDE_ERROR_NULL_POINTER, FS7E2S(&a, &a, c, NULL, &e, cl));

  ASSERT_EQ(FORTRAN_SERDE_ERROR_NULL_POINTER, FS7S2E(&a, NULL, &a, &e, cl));
  ASSERT_EQ(FORTRAN_SERDE_ERROR_NULL_POINTER, FS7S2E(&a, c, NULL, &e, cl));

  ASSERT_EQ(FORTRAN_SERDE_ERROR_NULL_POINTER,
            fserde_f90_enum_vec2s(&a, NULL, &a, c, &e, cl));
  ASSERT_EQ(FORTRAN_SERDE_ERROR_NULL_POINTER,
            fserde_f90_enum_vec2s(&a, &a, NULL, c, &e, cl));
  ASSERT_EQ(FORTRAN_SERDE_ERROR_NULL_POINTER,
            fserde_f90_enum_vec2s(&a, &a, &a, NULL, &e, cl));

  ASSERT_EQ(FORTRAN_SERDE_ERROR_NULL_POINTER,
            fserde_f90_enum_s2vec(&a, NULL, &a, &a, &e, cl));
  ASSERT_EQ(FORTRAN_SERDE_ERROR_NULL_POINTER,
            fserde_f90_enum_s2vec(&a, c, NULL, &a, &e, cl));
  ASSERT_EQ(FORTRAN_SERDE_ERROR_NULL_POINTER,
            fserde_f90_enum_s2vec(&a, c, &a, NULL, &e, cl));

  ASSERT_EQ(FORTRAN_SERDE_ERROR_NULL_POINTER, FS7QOP(&a, NULL, c, &e, cl));
  ASSERT_EQ(FORTRAN_SERDE_ERROR_NULL_POINTER, FS7QOP(&a, &a, NULL, &e, cl));

  ASSERT_EQ(
      FORTRAN_SERDE_ERROR_NULL_POINTER,
      fserde_f90_sql_sfmt(&a, NULL, &a, &a, &a, &d, c, c, &a, &e, cl, cl));
  ASSERT_EQ(
      FORTRAN_SERDE_ERROR_NULL_POINTER,
      fserde_f90_sql_sfmt(&a, &a, NULL, &a, &a, &d, c, c, &a, &e, cl, cl));
  ASSERT_EQ(
      FORTRAN_SERDE_ERROR_NULL_POINTER,
      fserde_f90_sql_sfmt(&a, &a, &a, NULL, &a, &d, c, c, &a, &e, cl, cl));
  ASSERT_EQ(
      FORTRAN_SERDE_ERROR_NULL_POINTER,
      fserde_f90_sql_sfmt(&a, &a, &a, &a, NULL, &d, c, c, &a, &e, cl, cl));
  ASSERT_EQ(
      FORTRAN_SERDE_ERROR_NULL_POINTER,
      fserde_f90_sql_sfmt(&a, &a, &a, &a, &a, NULL, c, c, &a, &e, cl, cl));
  ASSERT_EQ(
      FORTRAN_SERDE_ERROR_NULL_POINTER,
      fserde_f90_sql_sfmt(&a, &a, &a, &a, &a, &d, NULL, c, &a, &e, cl, cl));
  ASSERT_EQ(
      FORTRAN_SERDE_ERROR_NULL_POINTER,
      fserde_f90_sql_sfmt(&a, &a, &a, &a, &a, &d, c, NULL, &a, &e, cl, cl));
  ASSERT_EQ(
      FORTRAN_SERDE_ERROR_NULL_POINTER,
      fserde_f90_sql_sfmt(&a, &a, &a, &a, &a, &d, c, c, NULL, &e, cl, cl));

  ASSERT_EQ(FORTRAN_SERDE_ERROR_NULL_POINTER,
            FS7QSC(&a, NULL, &a, &a, &a, &d, c, &a, &e, cl, cl));
  ASSERT_EQ(FORTRAN_SERDE_ERROR_NULL_POINTER,
            FS7QSC(&a, c, NULL, &a, &a, &d, c, &a, &e, cl, cl));
  ASSERT_EQ(FORTRAN_SERDE_ERROR_NULL_POINTER,
            FS7QSC(&a, c, &a, NULL, &a, &d, c, &a, &e, cl, cl));
  ASSERT_EQ(FORTRAN_SERDE_ERROR_NULL_POINTER,
            FS7QSC(&a, c, &a, &a, NULL, &d, c, &a, &e, cl, cl));
  ASSERT_EQ(FORTRAN_SERDE_ERROR_NULL_POINTER,
            FS7QSC(&a, c, &a, &a, &a, NULL, c, &a, &e, cl, cl));
  ASSERT_EQ(FORTRAN_SERDE_ERROR_NULL_POINTER,
            FS7QSC(&a, c, &a, &a, &a, &d, NULL, &a, &e, cl, cl));
  ASSERT_EQ(FORTRAN_SERDE_ERROR_NULL_POINTER,
            FS7QSC(&a, c, &a, &a, &a, &d, c, NULL, &e, cl, cl));

  ASSERT_EQ(FORTRAN_SERDE_ERROR_NULL_POINTER,
            FS7QVC(&a, NULL, c, &d, &a, &a, &a, &a, &e, cl));
  ASSERT_EQ(FORTRAN_SERDE_ERROR_NULL_POINTER,
            FS7QVC(&a, &a, NULL, &d, &a, &a, &a, &a, &e, cl));
  ASSERT_EQ(FORTRAN_SERDE_ERROR_NULL_POINTER,
            FS7QVC(&a, &a, c, NULL, &a, &a, &a, &a, &e, cl));
  ASSERT_EQ(FORTRAN_SERDE_ERROR_NULL_POINTER,
            FS7QVC(&a, &a, c, &d, NULL, &a, &a, &a, &e, cl));
  ASSERT_EQ(FORTRAN_SERDE_ERROR_NULL_POINTER,
            FS7QVC(&a, &a, c, &d, &a, NULL, &a, &a, &e, cl));
  ASSERT_EQ(FORTRAN_SERDE_ERROR_NULL_POINTER,
            FS7QVC(&a, &a, c, &d, &a, &a, NULL, &a, &e, cl));
  ASSERT_EQ(FORTRAN_SERDE_ERROR_NULL_POINTER,
            FS7QVC(&a, &a, c, &d, &a, &a, &a, NULL, &e, cl));

  ASSERT_EQ(FORTRAN_SERDE_ERROR_NULL_POINTER,
            FS7QRC(&a, NULL, &a, &a, &a, &a, c, &a, &e, cl));
  ASSERT_EQ(FORTRAN_SERDE_ERROR_NULL_POINTER,
            FS7QRC(&a, &a, NULL, &a, &a, &a, c, &a, &e, cl));
  ASSERT_EQ(FORTRAN_SERDE_ERROR_NULL_POINTER,
            FS7QRC(&a, &a, &a, NULL, &a, &a, c, &a, &e, cl));
  ASSERT_EQ(FORTRAN_SERDE_ERROR_NULL_POINTER,
            FS7QRC(&a, &a, &a, &a, NULL, &a, c, &a, &e, cl));
  ASSERT_EQ(FORTRAN_SERDE_ERROR_NULL_POINTER,
            FS7QRC(&a, &a, &a, &a, &a, &a, NULL, &a, &e, cl));
  ASSERT_EQ(FORTRAN_SERDE_ERROR_NULL_POINTER,
            FS7QRC(&a, &a, &a, &a, &a, &a, c, NULL, &e, cl));

  ASSERT_EQ(FORTRAN_SERDE_ERROR_NULL_POINTER,
            FS7QRA(&a, NULL, &a, &a, &a, &a, &a, &a, &e));
  ASSERT_EQ(FORTRAN_SERDE_ERROR_NULL_POINTER,
            FS7QRA(&a, &a, NULL, &a, &a, &a, &a, &a, &e));
  ASSERT_EQ(FORTRAN_SERDE_ERROR_NULL_POINTER,
            FS7QRA(&a, &a, &a, NULL, &a, &a, &a, &a, &e));
  ASSERT_EQ(FORTRAN_SERDE_ERROR_NULL_POINTER,
            FS7QRA(&a, &a, &a, &a, NULL, &a, &a, &a, &e));
  ASSERT_EQ(FORTRAN_SERDE_ERROR_NULL_POINTER,
            FS7QRA(&a, &a, &a, &a, &a, &a, NULL, &a, &e));
  ASSERT_EQ(FORTRAN_SERDE_ERROR_NULL_POINTER,
            FS7QRA(&a, &a, &a, &a, &a, &a, &a, NULL, &e));

  ASSERT_EQ(FORTRAN_SERDE_ERROR_NULL_POINTER,
            FS7QHY(&a, NULL, &a, &a, &a, c, &a, &a, &e, cl));
  ASSERT_EQ(FORTRAN_SERDE_ERROR_NULL_POINTER,
            FS7QHY(&a, &a, NULL, &a, &a, c, &a, &a, &e, cl));
  ASSERT_EQ(FORTRAN_SERDE_ERROR_NULL_POINTER,
            FS7QHY(&a, &a, &a, &a, NULL, c, &a, &a, &e, cl));
  ASSERT_EQ(FORTRAN_SERDE_ERROR_NULL_POINTER,
            FS7QHY(&a, &a, &a, &a, &a, NULL, &a, &a, &e, cl));
  ASSERT_EQ(FORTRAN_SERDE_ERROR_NULL_POINTER,
            FS7QHY(&a, &a, &a, &a, &a, c, NULL, &a, &e, cl));
  ASSERT_EQ(FORTRAN_SERDE_ERROR_NULL_POINTER,
            FS7QHY(&a, &a, &a, &a, &a, c, &a, NULL, &e, cl));

  ASSERT_EQ(FORTRAN_SERDE_ERROR_NULL_POINTER, FS7ERR(&a, NULL, &a, &e, cl));
  ASSERT_EQ(FORTRAN_SERDE_ERROR_NULL_POINTER, FS7ERR(&a, c, NULL, &e, cl));
  PASS();
}

/**
 * @brief Exercises every opcode and branch inside `ifsrdf_impl` and
 * `ifsrdb_impl`.
 *
 * @return Greatest test result status.
 */
TEST test_ifsrdf_and_ifsrdb_all_branches(void) {
  fortran_serde_i32_t op = 0, ih = 0, ia = 0, iv = 0, il = 0, ierr = 0;
  fortran_serde_i32_t hj = 0, hmeta = 0, hrec = 0, henum = 0, hdb = 0, hp = 0;
  fortran_serde_i32_t mask = 0, bit = 2, bop = 1;
  fortran_serde_i32_t ibuf[64];
  fortran_serde_i32_t soa_ids[2] = {10, 20};
  double soa_vals[2] = {1.5, 2.5};
  double dv = 0.0;
  fortran_serde_u32_t ulen = 0u;

  ASSERT_EQ(FORTRAN_SERDE_OK, FSRINI(&ierr));
  ASSERT_EQ(FORTRAN_SERDE_OK, FSRCLN(&ierr));

  /* IFSRDB: bit < 0, bit > 30, ops 1..4 (bit tested 1 and 0), unknown op */
  bit = -1;
  ASSERT((int)IFSRDB(&mask, &bit, &bop) < 0);
  bit = 31;
  ASSERT((int)IFSRDB(&mask, &bit, &bop) < 0);
  bit = 2;
  bop = 3;
  ASSERT_EQ(0, (int)IFSRDB(&mask, &bit, &bop));
  bop = 1;
  mask = (fortran_serde_i32_t)IFSRDB(&mask, &bit, &bop);
  ASSERT_EQ(4, mask);
  bop = 3;
  ASSERT_EQ(1, (int)IFSRDB(&mask, &bit, &bop));
  bop = 4;
  ASSERT_EQ(0, (int)IFSRDB(&mask, &bit, &bop));
  bop = 2;
  ASSERT_EQ(0, (int)IFSRDB(&mask, &bit, &bop));
  bop = 99;
  ASSERT((int)IFSRDB(&mask, &bit, &bop) < 0);

  /* Op 1: Parse JSON (negative len, bad JSON, A4 ok, A1 ok) */
  op = 1;
  ia = 0;
  il = -1;
  ASSERT((int)IFSRDF(&op, &ih, &ia, &iv, &dv, ibuf, &il) < 0);
  ASSERT_EQ(FORTRAN_SERDE_OK,
            fortran_serde_cstr_to_a1("{bad", ibuf, 16u, &ulen));
  il = (fortran_serde_i32_t)ulen;
  ASSERT((int)IFSRDF(&op, &ih, &ia, &iv, &dv, ibuf, &il) < 0);

  ia = 1;
  ASSERT_EQ(FORTRAN_SERDE_OK,
            fortran_serde_cstr_to_a4("{\"i\":7,\"f\":3.5,\"s\":\"x\"}", ibuf,
                                     64u, &ulen));
  il = (fortran_serde_i32_t)ulen;
  hj = (fortran_serde_i32_t)IFSRDF(&op, &ih, &ia, &iv, &dv, ibuf, &il);
  ASSERT(hj > 0);

  /* Op 2: Serialize JSON (bad handle, negative cap, A1 ok, A4 ok) */
  op = 2;
  ih = 0;
  iv = 64;
  ASSERT((int)IFSRDF(&op, &ih, &ia, &iv, &dv, ibuf, &il) < 0);
  ih = hj;
  iv = -1;
  ASSERT((int)IFSRDF(&op, &ih, &ia, &iv, &dv, ibuf, &il) < 0);
  ia = 0;
  iv = 64;
  ASSERT_EQ(0, (int)IFSRDF(&op, &ih, &ia, &iv, &dv, ibuf, &il));
  ia = 1;
  iv = 64;
  ASSERT_EQ(0, (int)IFSRDF(&op, &ih, &ia, &iv, &dv, ibuf, &il));

  /* Op 3: JSON get i32/f64 in A1 & A4 + error branches */
  op = 3;
  ia = 0;
  il = -1;
  ASSERT((int)IFSRDF(&op, &hj, &ia, &iv, &dv, ibuf, &il) < 0);
  ASSERT_EQ(FORTRAN_SERDE_OK,
            fortran_serde_cstr_to_a1("missing", ibuf, 16u, &ulen));
  il = (fortran_serde_i32_t)ulen;
  ASSERT((int)IFSRDF(&op, &hj, &ia, &iv, &dv, ibuf, &il) < 0);
  ASSERT_EQ(FORTRAN_SERDE_OK, fortran_serde_cstr_to_a1("s", ibuf, 16u, &ulen));
  il = (fortran_serde_i32_t)ulen;
  ASSERT((int)IFSRDF(&op, &hj, &ia, &iv, &dv, ibuf, &il) < 0);

  ASSERT_EQ(FORTRAN_SERDE_OK, fortran_serde_cstr_to_a1("i", ibuf, 16u, &ulen));
  il = (fortran_serde_i32_t)ulen;
  ia = 0;
  ASSERT_EQ(0, (int)IFSRDF(&op, &hj, &ia, &iv, &dv, ibuf, &il));
  ASSERT_EQ(7, iv);

  ASSERT_EQ(FORTRAN_SERDE_OK, fortran_serde_cstr_to_a1("f", ibuf, 16u, &ulen));
  il = (fortran_serde_i32_t)ulen;
  ia = 1;
  ASSERT_EQ(0, (int)IFSRDF(&op, &hj, &ia, &iv, &dv, ibuf, &il));
  ASSERT_EQ(3.5, dv);

  ASSERT_EQ(FORTRAN_SERDE_OK, fortran_serde_cstr_to_a4("i", ibuf, 16u, &ulen));
  il = (fortran_serde_i32_t)ulen;
  ia = 2;
  ASSERT_EQ(0, (int)IFSRDF(&op, &hj, &ia, &iv, &dv, ibuf, &il));
  ASSERT_EQ(FORTRAN_SERDE_OK, fortran_serde_cstr_to_a4("f", ibuf, 16u, &ulen));
  il = (fortran_serde_i32_t)ulen;
  ia = 3;
  ASSERT_EQ(0, (int)IFSRDF(&op, &hj, &ia, &iv, &dv, ibuf, &il));

  /* Op 4: Release handle (valid & invalid) */
  op = 4;
  ASSERT_EQ(0, (int)IFSRDF(&op, &hj, &ia, &iv, &dv, ibuf, &il));
  ih = 0;
  ASSERT((int)IFSRDF(&op, &ih, &ia, &iv, &dv, ibuf, &il) < 0);

  /* Op 20..23: Enum create, variant, enum->A1, A1->enum */
  op = 20;
  il = -1;
  ASSERT((int)IFSRDF(&op, &ih, &ia, &iv, &dv, ibuf, &il) < 0);
  ASSERT_EQ(FORTRAN_SERDE_OK,
            fortran_serde_cstr_to_a1("Color", ibuf, 16u, &ulen));
  il = (fortran_serde_i32_t)ulen;
  ia = 99;
  ASSERT((int)IFSRDF(&op, &ih, &ia, &iv, &dv, ibuf, &il) < 0);
  ia = (fortran_serde_i32_t)FORTRAN_SERDE_CASE_UPPERCASE;
  henum = (fortran_serde_i32_t)IFSRDF(&op, &ih, &ia, &iv, &dv, ibuf, &il);
  ASSERT(henum > 0);

  op = 21;
  il = -1;
  ASSERT((int)IFSRDF(&op, &henum, &ia, &iv, &dv, ibuf, &il) < 0);
  ASSERT_EQ(FORTRAN_SERDE_OK,
            fortran_serde_cstr_to_a1("RED", ibuf, 16u, &ulen));
  il = (fortran_serde_i32_t)ulen;
  ih = 0;
  ASSERT((int)IFSRDF(&op, &ih, &ia, &iv, &dv, ibuf, &il) < 0);
  ia = 5;
  ASSERT_EQ(0, (int)IFSRDF(&op, &henum, &ia, &iv, &dv, ibuf, &il));

  op = 22;
  ia = 5;
  iv = 0;
  ASSERT((int)IFSRDF(&op, &henum, &ia, &iv, &dv, ibuf, &il) < 0);
  iv = 8;
  ASSERT_EQ(0, (int)IFSRDF(&op, &henum, &ia, &iv, &dv, ibuf, &il));
  ASSERT_EQ(3, il);

  op = 23;
  il = 0;
  ASSERT((int)IFSRDF(&op, &henum, &ia, &iv, &dv, ibuf, &il) < 0);
  il = 3;
  iv = 0;
  ASSERT_EQ(0, (int)IFSRDF(&op, &henum, &ia, &iv, &dv, ibuf, &il));
  ASSERT_EQ(5, iv);

  /* Op 10..15: Struct meta, fields (I32, F64, A1, ENUM), record, JSON */
  op = 10;
  ia = 0;
  il = -1;
  ASSERT((int)IFSRDF(&op, &ih, &ia, &iv, &dv, ibuf, &il) < 0);
  ASSERT_EQ(FORTRAN_SERDE_OK,
            fortran_serde_cstr_to_a1("   ", ibuf, 16u, &ulen));
  il = (fortran_serde_i32_t)ulen;
  ASSERT((int)IFSRDF(&op, &ih, &ia, &iv, &dv, ibuf, &il) < 0);
  ASSERT_EQ(FORTRAN_SERDE_OK,
            fortran_serde_cstr_to_a1("leg_tbl", ibuf, 16u, &ulen));
  il = (fortran_serde_i32_t)ulen;
  hmeta = (fortran_serde_i32_t)IFSRDF(&op, &ih, &ia, &iv, &dv, ibuf, &il);
  ASSERT(hmeta > 0);

  op = 11;
  il = -1;
  ASSERT((int)IFSRDF(&op, &hmeta, &ia, &iv, &dv, ibuf, &il) < 0);
  ASSERT_EQ(FORTRAN_SERDE_OK, fortran_serde_cstr_to_a1("id", ibuf, 16u, &ulen));
  il = (fortran_serde_i32_t)ulen;
  ih = 0;
  ia = (fortran_serde_i32_t)FORTRAN_SERDE_FKIND_I32;
  iv = 0;
  ASSERT((int)IFSRDF(&op, &ih, &ia, &iv, &dv, ibuf, &il) < 0);
  /* Field 1: I32 PK (`cap_in == 0`) */
  ASSERT_EQ(0, (int)IFSRDF(&op, &hmeta, &ia, &iv, &dv, ibuf, &il));
  ASSERT_EQ(1, iv);
  /* Field 2: F64 (`cap_in == 8`) */
  ASSERT_EQ(FORTRAN_SERDE_OK,
            fortran_serde_cstr_to_a1("val", ibuf, 16u, &ulen));
  il = (fortran_serde_i32_t)ulen;
  ia = (fortran_serde_i32_t)FORTRAN_SERDE_FKIND_F64;
  iv = 8;
  ASSERT_EQ(0, (int)IFSRDF(&op, &hmeta, &ia, &iv, &dv, ibuf, &il));

  /* Separate meta to cover A1 & ENUM branches in case 11 */
  {
    fortran_serde_i32_t hm2 = 0;
    op = 10;
    ia = 0;
    ASSERT_EQ(FORTRAN_SERDE_OK,
              fortran_serde_cstr_to_a1("m2", ibuf, 16u, &ulen));
    il = (fortran_serde_i32_t)ulen;
    hm2 = (fortran_serde_i32_t)IFSRDF(&op, &ih, &ia, &iv, &dv, ibuf, &il);
    op = 11;
    ASSERT_EQ(FORTRAN_SERDE_OK,
              fortran_serde_cstr_to_a1("tag", ibuf, 16u, &ulen));
    il = (fortran_serde_i32_t)ulen;
    ia = (fortran_serde_i32_t)FORTRAN_SERDE_FKIND_A1;
    iv = 4;
    ASSERT_EQ(0, (int)IFSRDF(&op, &hm2, &ia, &iv, &dv, ibuf, &il));
    ASSERT_EQ(FORTRAN_SERDE_OK,
              fortran_serde_cstr_to_a1("en", ibuf, 16u, &ulen));
    il = (fortran_serde_i32_t)ulen;
    ia = (fortran_serde_i32_t)FORTRAN_SERDE_FKIND_ENUM;
    iv = henum;
    ASSERT_EQ(0, (int)IFSRDF(&op, &hm2, &ia, &iv, &dv, ibuf, &il));
  }

  /* Op 12 & 13: Create record binding & bind SOA slots */
  op = 12;
  ih = 0;
  ASSERT((int)IFSRDF(&op, &ih, &ia, &iv, &dv, ibuf, &il) < 0);
  hrec = (fortran_serde_i32_t)IFSRDF(&op, &hmeta, &ia, &iv, &dv, ibuf, &il);
  ASSERT(hrec > 0);

  op = 13;
  ih = 0;
  ia = 1;
  iv = 1;
  il = 0;
  ASSERT((int)IFSRDF(&op, &ih, &ia, &iv, &dv, soa_ids, &il) < 0);
  /* Bind field 1 (`soa_ids`, stride 4 => `iv = 5`, `il = 4`) */
  ia = 1;
  iv = 5;
  il = 4;
  ASSERT_EQ(0, (int)IFSRDF(&op, &hrec, &ia, &iv, &dv, soa_ids, &il));
  /* Bind field 2 (`soa_vals`, `use_dval` => `iv = -1` first, then `-9`) */
  ia = 2;
  iv = -1;
  il = 0;
  ASSERT_EQ(0, (int)IFSRDF(&op, &hrec, &ia, &iv, &soa_vals[0], soa_ids, &il));
  iv = -9;
  il = 8;
  ASSERT_EQ(0, (int)IFSRDF(&op, &hrec, &ia, &iv, &soa_vals[0], soa_ids, &il));

  /* Op 14 & 15: Record <-> JSON */
  op = 14;
  ih = 0;
  ia = hrec;
  iv = 64;
  ASSERT((int)IFSRDF(&op, &ih, &ia, &iv, &dv, ibuf, &il) < 0);
  iv = -1;
  ASSERT((int)IFSRDF(&op, &hmeta, &ia, &iv, &dv, ibuf, &il) < 0);
  iv = 64;
  ASSERT_EQ(0, (int)IFSRDF(&op, &hmeta, &ia, &iv, &dv, ibuf, &il));

  op = 15;
  ih = 0;
  ASSERT((int)IFSRDF(&op, &ih, &ia, &iv, &dv, ibuf, &il) < 0);
  ASSERT_EQ(0, (int)IFSRDF(&op, &hmeta, &ia, &iv, &dv, ibuf, &il));
  il = -1;
  ASSERT((int)IFSRDF(&op, &hmeta, &ia, &iv, &dv, ibuf, &il) < 0);

  /* Op 30..37: SQLite via IFSRDF */
  op = 30;
  il = -1;
  ASSERT((int)IFSRDF(&op, &ih, &ia, &iv, &dv, ibuf, &il) < 0);
  ASSERT_EQ(
      FORTRAN_SERDE_OK,
      fortran_serde_cstr_to_a1("/nonexistent_zz99/bad.db", ibuf, 32u, &ulen));
  il = (fortran_serde_i32_t)ulen;
  ASSERT((int)IFSRDF(&op, &ih, &ia, &iv, &dv, ibuf, &il) < 0);
  ASSERT_EQ(FORTRAN_SERDE_OK,
            fortran_serde_cstr_to_a1(":memory:", ibuf, 16u, &ulen));
  il = (fortran_serde_i32_t)ulen;
  hdb = (fortran_serde_i32_t)IFSRDF(&op, &ih, &ia, &iv, &dv, ibuf, &il);
  ASSERT(hdb > 0);

  /* Op 32: Exec raw SQL */
  op = 32;
  ih = 99;
  ASSERT((int)IFSRDF(&op, &ih, &ia, &iv, &dv, ibuf, &il) < 0);
  il = -1;
  ASSERT((int)IFSRDF(&op, &hdb, &ia, &iv, &dv, ibuf, &il) < 0);
  ia = 0;
  ASSERT_EQ(FORTRAN_SERDE_OK,
            fortran_serde_cstr_to_a1("BAD SQL", ibuf, 16u, &ulen));
  il = (fortran_serde_i32_t)ulen;
  ASSERT((int)IFSRDF(&op, &hdb, &ia, &iv, &dv, ibuf, &il) < 0);
  ASSERT_EQ(FORTRAN_SERDE_OK, fortran_serde_cstr_to_a1(
                                  "CREATE TABLE t1 (x INT)", ibuf, 32u, &ulen));
  il = (fortran_serde_i32_t)ulen;
  ASSERT_EQ(0, (int)IFSRDF(&op, &hdb, &ia, &iv, &dv, ibuf, &il));

  /* Op 33: Query scalar (i32 & f64 + error paths) */
  op = 33;
  ih = 99;
  ASSERT((int)IFSRDF(&op, &ih, &ia, &iv, &dv, ibuf, &il) < 0);
  il = -1;
  ASSERT((int)IFSRDF(&op, &hdb, &ia, &iv, &dv, ibuf, &il) < 0);
  ASSERT_EQ(FORTRAN_SERDE_OK,
            fortran_serde_cstr_to_a1("SELECT 42", ibuf, 16u, &ulen));
  il = (fortran_serde_i32_t)ulen;
  ia = 1;
  ASSERT_EQ(0, (int)IFSRDF(&op, &hdb, &ia, &iv, &dv, ibuf, &il));
  ASSERT_EQ(42, iv);
  ASSERT_EQ(FORTRAN_SERDE_OK,
            fortran_serde_cstr_to_a1("SELECT 6.25", ibuf, 16u, &ulen));
  il = (fortran_serde_i32_t)ulen;
  ia = 2;
  ASSERT_EQ(0, (int)IFSRDF(&op, &hdb, &ia, &iv, &dv, ibuf, &il));
  ASSERT_EQ(6.25, dv);
  ASSERT_EQ(FORTRAN_SERDE_OK,
            fortran_serde_cstr_to_a1("SELECT bad", ibuf, 16u, &ulen));
  il = (fortran_serde_i32_t)ulen;
  ASSERT((int)IFSRDF(&op, &hdb, &ia, &iv, &dv, ibuf, &il) < 0);

  /* Op 34 & 35: Vector insert & query */
  op = 34;
  ih = 99;
  ia = 2;
  ASSERT((int)IFSRDF(&op, &ih, &ia, &iv, &dv, soa_ids, &il) < 0);
  ia = -1;
  ASSERT((int)IFSRDF(&op, &hdb, &ia, &iv, &dv, soa_ids, &il) < 0);
  ia = 2;
  ASSERT_EQ(0, (int)IFSRDF(&op, &hdb, &ia, &iv, &dv, soa_ids, &il));

  op = 35;
  ih = 99;
  ia = 4;
  ASSERT((int)IFSRDF(&op, &ih, &ia, &iv, &dv, ibuf, &il) < 0);
  ia = -1;
  ASSERT((int)IFSRDF(&op, &hdb, &ia, &iv, &dv, ibuf, &il) < 0);
  ia = 4;
  ASSERT_EQ(0, (int)IFSRDF(&op, &hdb, &ia, &iv, &dv, ibuf, &il));
  ASSERT_EQ(2, iv);

  /* Op 36 & 37: Struct DDL (`0`), single DML (`1`), bulk (`2`), hydrate */
  op = 36;
  ih = 99;
  ASSERT((int)IFSRDF(&op, &ih, &hmeta, &hrec, &dv, ibuf, &il) < 0);
  ia = 0;
  il = 0;
  ASSERT((int)IFSRDF(&op, &hdb, &ia, &hrec, &dv, ibuf, &il) < 0);
  ASSERT_EQ(0, (int)IFSRDF(&op, &hdb, &hmeta, &hrec, &dv, ibuf, &il));
  il = 1;
  ASSERT_EQ(0, (int)IFSRDF(&op, &hdb, &hmeta, &hrec, &dv, ibuf, &il));
  il = 2;
  ASSERT_EQ(0, (int)IFSRDF(&op, &hdb, &hmeta, &hrec, &dv, ibuf, &il));

  op = 37;
  ih = 99;
  il = 5;
  ASSERT((int)IFSRDF(&op, &ih, &hmeta, &hrec, &dv, ibuf, &il) < 0);
  il = -1;
  iv = hrec;
  ASSERT((int)IFSRDF(&op, &hdb, &hmeta, &iv, &dv, ibuf, &il) < 0);
  ASSERT_EQ(FORTRAN_SERDE_OK, fortran_serde_cstr_to_a1("SELECT * FROM leg_tbl",
                                                       ibuf, 32u, &ulen));
  il = (fortran_serde_i32_t)ulen;
  dv = 0.0;
  iv = hrec;
  ASSERT_EQ(0, (int)IFSRDF(&op, &hdb, &hmeta, &iv, &dv, ibuf, &il));
  ASSERT_EQ(2, iv);
  dv = 4.0;
  iv = hrec;
  ASSERT_EQ(0, (int)IFSRDF(&op, &hdb, &hmeta, &iv, &dv, ibuf, &il));
  il = 4 * 1024 + (fortran_serde_i32_t)ulen;
  iv = hrec;
  ASSERT_EQ(0, (int)IFSRDF(&op, &hdb, &hmeta, &iv, &dv, ibuf, &il));

  /* Op 31: Close DB (valid & invalid) */
  op = 31;
  ASSERT_EQ(0, (int)IFSRDF(&op, &hdb, &ia, &iv, &dv, ibuf, &il));
  ASSERT((int)IFSRDF(&op, &hdb, &ia, &iv, &dv, ibuf, &il) < 0);

  /* Op 40: Push parser (normal + OOM) & unknown default opcode (`999`) */
  op = 999;
  ASSERT((int)IFSRDF(&op, &ih, &ia, &iv, &dv, ibuf, &il) < 0);
  op = 40;
  ASSERT_EQ(FORTRAN_SERDE_OK, fortran_serde_fault_inject_after(1));
  ASSERT((int)IFSRDF(&op, &ih, &ia, &iv, &dv, ibuf, &il) < 0);
  ASSERT_EQ(FORTRAN_SERDE_OK, fortran_serde_alloc_reset());
  hp = (fortran_serde_i32_t)IFSRDF(&op, &ih, &ia, &iv, &dv, ibuf, &il);
  ASSERT(hp > 0);

  ASSERT_EQ(FORTRAN_SERDE_OK, FSRCLN(&ierr));
  PASS();
}

/**
 * @brief Exercises all remaining branches across Tier-1 `FSR*` subroutines in
 * `src/fortran_serde_legacy.c`.
 *
 * @return Greatest test result status.
 */
TEST test_legacy_subroutines_all_branches(void) {
  fortran_serde_i32_t ierr = 0, ihol = 0, imod = 0, ilen = 0, icap = 64;
  fortran_serde_i32_t olen = 0, hj = 0, hpush = 0, hsch = 0, oh = 0;
  fortran_serde_i32_t hmet = 0, hrec = 0, henm = 0, idb = 0;
  fortran_serde_i32_t ityp = 1, ival = 0, irul = 0, ici = 1, ioth = 0;
  fortran_serde_i32_t iknd = 0, istr = 0, iref = 0, inul = 0, nout = 0;
  fortran_serde_i32_t ibuf[64], ikey[16];
  fortran_serde_i32_t dbs[32];
  fortran_serde_i32_t rec_ids[2] = {1, 2};
  double rec_vals[2] = {10.5, 20.5};
  double dvec[4] = {1.25, 2.5, 3.75, 5.0};
  double dval = 0.0;
  fortran_serde_u32_t ulen = 0u;
  int i;

  ASSERT_EQ(FORTRAN_SERDE_OK, FSRINI(&ierr));
  ASSERT_EQ(FORTRAN_SERDE_OK, FSRCLN(&ierr));

  /* FSRJPR: A1, A4, negative len, bad JSON, push feed (`2`) & finish (`3`) */
  ihol = 0;
  ilen = -1;
  ASSERT_NEQ(FORTRAN_SERDE_OK, FSRJPR(&ihol, ibuf, &ilen, &hj, &ierr));
  ASSERT_EQ(FORTRAN_SERDE_OK,
            fortran_serde_cstr_to_a1("{bad", ibuf, 16u, &ulen));
  ilen = (fortran_serde_i32_t)ulen;
  ASSERT_NEQ(FORTRAN_SERDE_OK, FSRJPR(&ihol, ibuf, &ilen, &hj, &ierr));

  ASSERT_EQ(FORTRAN_SERDE_OK,
            fortran_serde_cstr_to_a1("{\"a\":1,\"b\":2.5,\"c\":true}", ibuf,
                                     64u, &ulen));
  ilen = (fortran_serde_i32_t)ulen;
  ASSERT_EQ(FORTRAN_SERDE_OK, FSRJPR(&ihol, ibuf, &ilen, &hj, &ierr));

  ASSERT_EQ(FORTRAN_SERDE_OK, fortran_serde_json_push_create(&hpush));
  ihol = 2;
  ilen = -1;
  ibuf[0] = -5;
  ASSERT_NEQ(FORTRAN_SERDE_OK, FSRJPR(&ihol, ibuf, &ilen, &hpush, &ierr));
  ASSERT_EQ(FORTRAN_SERDE_OK,
            fortran_serde_cstr_to_a4("{\"p\":9}", ibuf, 32u, &ulen));
  ilen = (fortran_serde_i32_t)ulen;
  ASSERT_EQ(FORTRAN_SERDE_OK, FSRJPR(&ihol, ibuf, &ilen, &hpush, &ierr));
  ihol = 3;
  ASSERT_EQ(FORTRAN_SERDE_OK, FSRJPR(&ihol, ibuf, &oh, &hpush, &ierr));
  ASSERT_EQ(FORTRAN_SERDE_OK, FSRFRE(&oh, &ierr));
  ASSERT_EQ(FORTRAN_SERDE_OK, FSRFRE(&hpush, &ierr));

  /* FSRJSR: valid & invalid handle */
  ihol = 0;
  imod = 0;
  icap = 64;
  oh = 0;
  ASSERT_NEQ(FORTRAN_SERDE_OK,
             FSRJSR(&oh, &ihol, &imod, ibuf, &icap, &olen, &ierr));
  ASSERT_EQ(FORTRAN_SERDE_OK,
            FSRJSR(&hj, &ihol, &imod, ibuf, &icap, &olen, &ierr));

  /* FSRJGT: negative len, missing key, types 1, 2, 3 */
  ilen = -1;
  ASSERT_NEQ(FORTRAN_SERDE_OK,
             FSRJGT(&hj, &ihol, ikey, &ilen, &ityp, &ival, &dval, &ierr));
  ASSERT_EQ(FORTRAN_SERDE_OK,
            fortran_serde_cstr_to_a1("nope", ikey, 16u, &ulen));
  ilen = (fortran_serde_i32_t)ulen;
  ASSERT_NEQ(FORTRAN_SERDE_OK,
             FSRJGT(&hj, &ihol, ikey, &ilen, &ityp, &ival, &dval, &ierr));

  ASSERT_EQ(FORTRAN_SERDE_OK, fortran_serde_cstr_to_a1("a", ikey, 16u, &ulen));
  ilen = (fortran_serde_i32_t)ulen;
  ityp = 1;
  ASSERT_EQ(FORTRAN_SERDE_OK,
            FSRJGT(&hj, &ihol, ikey, &ilen, &ityp, &ival, &dval, &ierr));
  ASSERT_EQ(1, ival);

  ASSERT_EQ(FORTRAN_SERDE_OK, fortran_serde_cstr_to_a1("b", ikey, 16u, &ulen));
  ilen = (fortran_serde_i32_t)ulen;
  ityp = 2;
  ASSERT_EQ(FORTRAN_SERDE_OK,
            FSRJGT(&hj, &ihol, ikey, &ilen, &ityp, &ival, &dval, &ierr));
  ASSERT_EQ(2.5, dval);

  ASSERT_EQ(FORTRAN_SERDE_OK, fortran_serde_cstr_to_a1("c", ikey, 16u, &ulen));
  ilen = (fortran_serde_i32_t)ulen;
  ityp = 3;
  ASSERT_EQ(FORTRAN_SERDE_OK,
            FSRJGT(&hj, &ihol, ikey, &ilen, &ityp, &ival, &dval, &ierr));
  ASSERT_EQ(1, ival);

  /* FSRJST: negative len, OOM on json_new_i32, types 1, 2, 3 */
  ilen = -1;
  ASSERT_NEQ(FORTRAN_SERDE_OK,
             FSRJST(&hj, &ihol, ikey, &ilen, &ityp, &ival, &dval, &ierr));
  ASSERT_EQ(FORTRAN_SERDE_OK, fortran_serde_cstr_to_a1("k", ikey, 16u, &ulen));
  ilen = (fortran_serde_i32_t)ulen;
  ityp = 1;
  ival = 11;
  ASSERT_EQ(FORTRAN_SERDE_OK, fortran_serde_fault_inject_after(2));
  ASSERT_NEQ(FORTRAN_SERDE_OK,
             FSRJST(&hj, &ihol, ikey, &ilen, &ityp, &ival, &dval, &ierr));
  ASSERT_EQ(FORTRAN_SERDE_OK, fortran_serde_alloc_reset());
  ASSERT_EQ(FORTRAN_SERDE_OK,
            FSRJST(&hj, &ihol, ikey, &ilen, &ityp, &ival, &dval, &ierr));
  ityp = 2;
  dval = 4.5;
  ASSERT_EQ(FORTRAN_SERDE_OK,
            FSRJST(&hj, &ihol, ikey, &ilen, &ityp, &ival, &dval, &ierr));
  ityp = 3;
  ival = 0;
  ASSERT_EQ(FORTRAN_SERDE_OK,
            FSRJST(&hj, &ihol, ikey, &ilen, &ityp, &ival, &dval, &ierr));

  /* FSRPTR & FSRSCH */
  ilen = -1;
  ASSERT_NEQ(FORTRAN_SERDE_OK, FSRPTR(&hj, &ihol, ikey, &ilen, &oh, &ierr));
  ASSERT_EQ(FORTRAN_SERDE_OK, fortran_serde_cstr_to_a1("/a", ikey, 16u, &ulen));
  ilen = (fortran_serde_i32_t)ulen;
  ASSERT_EQ(FORTRAN_SERDE_OK, FSRPTR(&hj, &ihol, ikey, &ilen, &oh, &ierr));
  ASSERT_EQ(FORTRAN_SERDE_OK, FSRFRE(&oh, &ierr));

  ASSERT_EQ(FORTRAN_SERDE_OK,
            fortran_serde_json_parse_str("{\"type\":\"object\"}", 17u, &hsch));
  ASSERT_EQ(FORTRAN_SERDE_OK, FSRSCH(&hsch, &hj, &ierr));
  ASSERT_EQ(FORTRAN_SERDE_OK, FSRFRE(&hsch, &ierr));
  ASSERT_EQ(FORTRAN_SERDE_OK, FSRFRE(&hj, &ierr));

  /* FSRECR, FSREVR, FSRE2S, FSRS2E */
  ilen = -1;
  ASSERT_NEQ(FORTRAN_SERDE_OK,
             FSRECR(&ihol, ikey, &ilen, &irul, &ici, &henm, &ierr));
  ASSERT_EQ(FORTRAN_SERDE_OK,
            fortran_serde_cstr_to_a1("Mode", ikey, 16u, &ulen));
  ilen = (fortran_serde_i32_t)ulen;
  irul = (fortran_serde_i32_t)FORTRAN_SERDE_CASE_LOWERCASE;
  ASSERT_EQ(FORTRAN_SERDE_OK,
            FSRECR(&ihol, ikey, &ilen, &irul, &ici, &henm, &ierr));

  ilen = -1;
  ASSERT_NEQ(FORTRAN_SERDE_OK,
             FSREVR(&henm, &ihol, ikey, &ilen, &ival, &ioth, &ierr));
  ASSERT_EQ(FORTRAN_SERDE_OK, fortran_serde_cstr_to_a1("ON", ikey, 16u, &ulen));
  ilen = (fortran_serde_i32_t)ulen;
  oh = 0;
  ASSERT_NEQ(FORTRAN_SERDE_OK,
             FSREVR(&oh, &ihol, ikey, &ilen, &ival, &ioth, &ierr));
  ival = 1;
  ioth = 0;
  ASSERT_EQ(FORTRAN_SERDE_OK,
            FSREVR(&henm, &ihol, ikey, &ilen, &ival, &ioth, &ierr));
  ASSERT_EQ(FORTRAN_SERDE_OK,
            fortran_serde_cstr_to_a1("OTHER", ikey, 16u, &ulen));
  ilen = (fortran_serde_i32_t)ulen;
  ival = 9;
  ioth = 1;
  ASSERT_EQ(FORTRAN_SERDE_OK,
            FSREVR(&henm, &ihol, ikey, &ilen, &ival, &ioth, &ierr));

  icap = -1;
  ASSERT_NEQ(FORTRAN_SERDE_OK,
             FSRE2S(&henm, &ival, &ihol, ibuf, &icap, &olen, &ierr));
  icap = 16;
  ival = 1;
  ihol = 0;
  ASSERT_EQ(FORTRAN_SERDE_OK,
            FSRE2S(&henm, &ival, &ihol, ibuf, &icap, &olen, &ierr));
  ilen = -1;
  ASSERT_NEQ(FORTRAN_SERDE_OK, FSRS2E(&henm, &ihol, ibuf, &ilen, &ival, &ierr));
  ASSERT_EQ(FORTRAN_SERDE_OK, FSRS2E(&henm, &ihol, ibuf, &olen, &ival, &ierr));
  ihol = 1;
  ASSERT_EQ(FORTRAN_SERDE_OK,
            FSRE2S(&henm, &ival, &ihol, ibuf, &icap, &olen, &ierr));
  ASSERT_EQ(FORTRAN_SERDE_OK, FSRS2E(&henm, &ihol, ibuf, &olen, &ival, &ierr));

  /* FSRRCR, FSRRBD, FSRRBF, FSRR2J, FSRJ2R */
  ihol = 0;
  ilen = -1;
  ASSERT_NEQ(FORTRAN_SERDE_OK,
             FSRRCR(&ihol, ikey, &ilen, &irul, &hmet, &hrec, &ierr));
  ASSERT_EQ(FORTRAN_SERDE_OK,
            fortran_serde_cstr_to_a1("items", ikey, 16u, &ulen));
  ilen = (fortran_serde_i32_t)ulen;
  irul = 99;
  ASSERT_NEQ(FORTRAN_SERDE_OK,
             FSRRCR(&ihol, ikey, &ilen, &irul, &hmet, &hrec, &ierr));
  irul = (fortran_serde_i32_t)FORTRAN_SERDE_CASE_SNAKECASE;
  ASSERT_EQ(FORTRAN_SERDE_OK,
            FSRRCR(&ihol, ikey, &ilen, &irul, &hmet, &hrec, &ierr));

  /* FSRRBD error & branch combinations */
  ilen = -1;
  ASSERT_NEQ(FORTRAN_SERDE_OK, FSRRBD(&hmet, &hrec, &ihol, ikey, &ilen, &iknd,
                                      rec_ids, &icap, &istr, &iref, &ierr));
  ASSERT_EQ(FORTRAN_SERDE_OK, fortran_serde_cstr_to_a1("id", ikey, 16u, &ulen));
  ilen = (fortran_serde_i32_t)ulen;
  oh = 0;
  iknd = (fortran_serde_i32_t)FORTRAN_SERDE_FKIND_I32;
  ASSERT_NEQ(FORTRAN_SERDE_OK, FSRRBD(&oh, &hrec, &ihol, ikey, &ilen, &iknd,
                                      rec_ids, &icap, &istr, &iref, &ierr));
  /* Field 1: PK (`iref = -1`, `icap = 0`, `istr = 4`) */
  icap = 0;
  istr = 4;
  iref = -1;
  ASSERT_EQ(FORTRAN_SERDE_OK, FSRRBD(&hmet, &hrec, &ihol, ikey, &ilen, &iknd,
                                     rec_ids, &icap, &istr, &iref, &ierr));
  /* Field 2: F64 (`iref = 0`, `icap = 8`, `istr = 8`) via FSRRBF */
  ASSERT_EQ(FORTRAN_SERDE_OK,
            fortran_serde_cstr_to_a1("val", ikey, 16u, &ulen));
  ilen = (fortran_serde_i32_t)ulen;
  iknd = (fortran_serde_i32_t)FORTRAN_SERDE_FKIND_F64;
  icap = 8;
  istr = 8;
  iref = 0;
  ASSERT_EQ(FORTRAN_SERDE_OK, FSRRBF(&hmet, &hrec, &ihol, ikey, &ilen, &iknd,
                                     rec_vals, &icap, &istr, &iref, &ierr));

  /* Extra dummy struct to cover `(iref > 0, icap = 0)` and `(iref = 0, icap =
   * 0, istr = 0)` */
  {
    fortran_serde_i32_t hm2 = 0, hr2 = 0;
    ASSERT_EQ(FORTRAN_SERDE_OK,
              fortran_serde_cstr_to_a1("aux", ikey, 16u, &ulen));
    ilen = (fortran_serde_i32_t)ulen;
    ASSERT_EQ(FORTRAN_SERDE_OK,
              FSRRCR(&ihol, ikey, &ilen, &irul, &hm2, &hr2, &ierr));
    iknd = (fortran_serde_i32_t)FORTRAN_SERDE_FKIND_ENUM;
    icap = 0;
    istr = 0;
    iref = henm;
    ASSERT_EQ(FORTRAN_SERDE_OK, FSRRBD(&hm2, &hr2, &ihol, ikey, &ilen, &iknd,
                                       rec_ids, &icap, &istr, &iref, &ierr));
    ASSERT_EQ(FORTRAN_SERDE_OK,
              fortran_serde_cstr_to_a1("plain", ikey, 16u, &ulen));
    ilen = (fortran_serde_i32_t)ulen;
    iknd = (fortran_serde_i32_t)FORTRAN_SERDE_FKIND_I32;
    icap = 0;
    istr = 0;
    iref = 0;
    ASSERT_EQ(FORTRAN_SERDE_OK, FSRRBD(&hm2, &hr2, &ihol, ikey, &ilen, &iknd,
                                       rec_ids, &icap, &istr, &iref, &ierr));
  }

  icap = 64;
  oh = 0;
  ASSERT_NEQ(FORTRAN_SERDE_OK,
             FSRR2J(&oh, &hrec, &ihol, ibuf, &icap, &olen, &ierr));
  ASSERT_EQ(FORTRAN_SERDE_OK,
            FSRR2J(&hmet, &hrec, &ihol, ibuf, &icap, &olen, &ierr));

  ilen = -1;
  ASSERT_NEQ(FORTRAN_SERDE_OK, FSRJ2R(&hmet, &hrec, &ihol, ibuf, &ilen, &ierr));
  ASSERT_EQ(FORTRAN_SERDE_OK, FSRJ2R(&hmet, &hrec, &ihol, ibuf, &olen, &ierr));

  /* FSRQEX: fill 32 DB slots -> HANDLE_TABLE_FULL, close 1..31, test SQL ops */
  ASSERT_EQ(FORTRAN_SERDE_OK,
            fortran_serde_cstr_to_a1(":memory:", ikey, 16u, &ulen));
  ilen = (fortran_serde_i32_t)ulen;
  imod = 1;
  for (i = 0; i < 32; i++) {
    ASSERT_EQ(FORTRAN_SERDE_OK,
              FSRQEX(&imod, &dbs[i], &ihol, ikey, &ilen, &ierr));
  }
  ASSERT_EQ(FORTRAN_SERDE_ERROR_HANDLE_TABLE_FULL,
            FSRQEX(&imod, &oh, &ihol, ikey, &ilen, &ierr));
  imod = 2;
  for (i = 1; i < 32; i++) {
    ASSERT_EQ(FORTRAN_SERDE_OK,
              FSRQEX(&imod, &dbs[i], &ihol, ikey, &ilen, &ierr));
  }
  idb = dbs[0];

  /* Invalid DB slot bounds: `0`, `33`, closed `2` */
  oh = 0;
  ASSERT_EQ(FORTRAN_SERDE_ERROR_INVALID_HANDLE,
            FSRQEX(&imod, &oh, &ihol, ikey, &ilen, &ierr));
  oh = 33;
  ASSERT_EQ(FORTRAN_SERDE_ERROR_INVALID_HANDLE,
            FSRQEX(&imod, &oh, &ihol, ikey, &ilen, &ierr));
  oh = 2;
  ASSERT_EQ(FORTRAN_SERDE_ERROR_INVALID_HANDLE,
            FSRQEX(&imod, &oh, &ihol, ikey, &ilen, &ierr));

  /* FSRQEX negative len, unknown op, exec on bad & valid DB */
  imod = 3;
  ilen = -1;
  ASSERT_NEQ(FORTRAN_SERDE_OK, FSRQEX(&imod, &idb, &ihol, ikey, &ilen, &ierr));
  ASSERT_EQ(
      FORTRAN_SERDE_OK,
      fortran_serde_cstr_to_a1("CREATE TABLE vtbl (v REAL)", ibuf, 64u, &ulen));
  ilen = (fortran_serde_i32_t)ulen;
  imod = 99;
  ASSERT_EQ(FORTRAN_SERDE_ERROR_INVALID_ARGUMENT,
            FSRQEX(&imod, &idb, &ihol, ibuf, &ilen, &ierr));
  imod = 3;
  oh = 2;
  ASSERT_EQ(FORTRAN_SERDE_ERROR_INVALID_HANDLE,
            FSRQEX(&imod, &oh, &ihol, ibuf, &ilen, &ierr));
  ASSERT_EQ(FORTRAN_SERDE_OK, FSRQEX(&imod, &idb, &ihol, ibuf, &ilen, &ierr));

  /* FSRQSC */
  oh = 2;
  ASSERT_NEQ(FORTRAN_SERDE_OK, FSRQSC(&oh, &ihol, ibuf, &ilen, &ityp, &ival,
                                      &dval, &inul, &ierr));
  ilen = -1;
  ASSERT_NEQ(FORTRAN_SERDE_OK, FSRQSC(&idb, &ihol, ibuf, &ilen, &ityp, &ival,
                                      &dval, &inul, &ierr));
  ASSERT_EQ(FORTRAN_SERDE_OK,
            fortran_serde_cstr_to_a1("SELECT 99", ibuf, 32u, &ulen));
  ilen = (fortran_serde_i32_t)ulen;
  ityp = 1;
  ASSERT_EQ(FORTRAN_SERDE_OK, FSRQSC(&idb, &ihol, ibuf, &ilen, &ityp, &ival,
                                     &dval, &inul, &ierr));
  ASSERT_EQ(99, ival);
  ityp = 2;
  ASSERT_EQ(FORTRAN_SERDE_OK, FSRQSC(&idb, &ihol, ibuf, &ilen, &ityp, &ival,
                                     &dval, &inul, &ierr));

  /* FSRQVC */
  {
    fortran_serde_i32_t ldr = 4, nr = 4, nc = 1;
    oh = 2;
    imod = 1;
    ASSERT_NEQ(FORTRAN_SERDE_OK, FSRQVC(&oh, &imod, &ihol, ibuf, &ilen, dvec,
                                        &ldr, &nr, &nc, &nout, &ierr));
    ilen = -1;
    ASSERT_NEQ(FORTRAN_SERDE_OK, FSRQVC(&idb, &imod, &ihol, ibuf, &ilen, dvec,
                                        &ldr, &nr, &nc, &nout, &ierr));
    ASSERT_EQ(FORTRAN_SERDE_OK,
              fortran_serde_cstr_to_a1("INSERT INTO vtbl VALUES (?)", ibuf, 64u,
                                       &ulen));
    ilen = (fortran_serde_i32_t)ulen;
    ASSERT_EQ(FORTRAN_SERDE_OK, FSRQVC(&idb, &imod, &ihol, ibuf, &ilen, dvec,
                                       &ldr, &nr, &nc, &nout, &ierr));
    ASSERT_EQ(FORTRAN_SERDE_OK,
              fortran_serde_cstr_to_a1("SELECT v FROM vtbl", ibuf, 64u, &ulen));
    ilen = (fortran_serde_i32_t)ulen;
    imod = 2;
    ASSERT_EQ(FORTRAN_SERDE_OK, FSRQVC(&idb, &imod, &ihol, ibuf, &ilen, dvec,
                                       &ldr, &nr, &nc, &nout, &ierr));
    ASSERT_EQ(4, nout);
  }

  /* FSRQRC, FSRQRA, FSRQHY */
  oh = 2;
  imod = 0;
  ASSERT_NEQ(FORTRAN_SERDE_OK, FSRQRC(&oh, &imod, &hmet, &hrec, &ierr));
  ASSERT_NEQ(FORTRAN_SERDE_OK, FSRQRC(&idb, &imod, &oh, &hrec, &ierr));
  ASSERT_EQ(FORTRAN_SERDE_OK, FSRQRC(&idb, &imod, &hmet, &hrec, &ierr));
  imod = 1;
  ASSERT_EQ(FORTRAN_SERDE_OK, FSRQRC(&idb, &imod, &hmet, &hrec, &ierr));
  imod = -1;
  ASSERT_EQ(FORTRAN_SERDE_ERROR_INVALID_ARGUMENT,
            FSRQRC(&idb, &imod, &hmet, &hrec, &ierr));
  imod = 5;
  ASSERT_EQ(FORTRAN_SERDE_ERROR_INVALID_ARGUMENT,
            FSRQRC(&idb, &imod, &hmet, &hrec, &ierr));

  oh = 2;
  ilen = 2;
  ival = 1;
  ASSERT_NEQ(FORTRAN_SERDE_OK, FSRQRA(&oh, &hmet, &hrec, &ilen, &ival, &ierr));
  ASSERT_EQ(FORTRAN_SERDE_OK, FSRQRA(&idb, &hmet, &hrec, &ilen, &ival, &ierr));

  oh = 2;
  ASSERT_NEQ(FORTRAN_SERDE_OK, FSRQHY(&oh, &hmet, &hrec, &ihol, ibuf, &ilen,
                                      &ival, &nout, &ierr));
  ilen = -1;
  ASSERT_NEQ(FORTRAN_SERDE_OK, FSRQHY(&idb, &hmet, &hrec, &ihol, ibuf, &ilen,
                                      &ival, &nout, &ierr));
  ASSERT_EQ(FORTRAN_SERDE_OK,
            fortran_serde_cstr_to_a1("SELECT * FROM items WHERE id = 1", ibuf,
                                     64u, &ulen));
  ilen = (fortran_serde_i32_t)ulen;
  ival = 0;
  ASSERT_EQ(FORTRAN_SERDE_OK, FSRQHY(&idb, &hmet, &hrec, &ihol, ibuf, &ilen,
                                     &ival, &nout, &ierr));
  ASSERT_EQ(1, nout);
  ASSERT_EQ(FORTRAN_SERDE_OK,
            fortran_serde_cstr_to_a1("SELECT * FROM items WHERE 1=0", ibuf, 64u,
                                     &ulen));
  ilen = (fortran_serde_i32_t)ulen;
  ASSERT_NEQ(FORTRAN_SERDE_OK, FSRQHY(&idb, &hmet, &hrec, &ihol, ibuf, &ilen,
                                      &ival, &nout, &ierr));
  ASSERT_EQ(0, nout);
  ASSERT_EQ(FORTRAN_SERDE_OK,
            fortran_serde_cstr_to_a1("SELECT * FROM items", ibuf, 64u, &ulen));
  ilen = (fortran_serde_i32_t)ulen;
  ival = 4;
  ASSERT_EQ(FORTRAN_SERDE_OK, FSRQHY(&idb, &hmet, &hrec, &ihol, ibuf, &ilen,
                                     &ival, &nout, &ierr));
  ASSERT_EQ(2, nout);

  /* FSRERR: known & unknown codes */
  icap = 64;
  ival = 0;
  ASSERT_EQ(FORTRAN_SERDE_OK, FSRERR(&ival, &ihol, ibuf, &icap, &olen, &ierr));
  ival = 9999;
  ASSERT_EQ(FORTRAN_SERDE_OK, FSRERR(&ival, &ihol, ibuf, &icap, &olen, &ierr));

  /* Leave `idb` open so `FSRCLN` exercises active DB slot cleanup! */
  ASSERT_EQ(FORTRAN_SERDE_OK, FSRCLN(&ierr));
  PASS();
}

/**
 * @brief Exercises all remaining branches across Tier-2 (`FS7*`) and Tier-3
 * (`fserde_f90_*`) entry points in `src/fortran_serde_f77_bridge.c`.
 *
 * @return Greatest test result status.
 */
TEST test_f77_and_f90_all_branches(void) {
  fortran_serde_i32_t ierr = 0, imod = 0, ih = 0, oh = 0, olen = 0;
  fortran_serde_i32_t ityp = 1, ival = 0, isz = 0, irul = 0, ici = 1, ioth = 0;
  fortran_serde_i32_t hmet = 0, hrec = 0, hp_met = 0, hp_rec = 0, henm = 0;
  fortran_serde_i32_t harr = 0, idb = 0, idia = 0, iknd = 0, ioff = 0, istr = 0;
  fortran_serde_i32_t iref = 0, inul = 0, nout = 0, zero = 0;
  fortran_serde_i32_t dbs[32];
  fortran_serde_i32_t soa_ids[2] = {1, 2};
  double soa_vals[2] = {2.5, 5.0};
  char soa_names[2][8];
  cfi_row_pod_t pods[2];
  double vec[3] = {1.0, 2.0, 3.0};
  double out_vec[3] = {0.0, 0.0, 0.0};
  double dval = 0.0;
  char buf[256];
  char sarr[24];
  fortran_serde_i32_t ev_in[2] = {1, 2};
  fortran_serde_i32_t ev_out[2] = {0, 0};
  int i;

  ASSERT_EQ(FORTRAN_SERDE_OK, FS7INI(&ierr));
  ASSERT_EQ(FORTRAN_SERDE_OK, FS7CLN(&ierr));

  /* FS7OFF: valid, negative diff, and > 2 GiB diff */
  ASSERT_EQ(FORTRAN_SERDE_OK, FS7OFF(&pods[0], &pods[0].val, &ioff, &ierr));
  ASSERT_EQ(FORTRAN_SERDE_ERROR_OUT_OF_RANGE,
            FS7OFF(&pods[0].val, &pods[0], &ioff, &ierr));
  if (sizeof(size_t) > 4u) {
    const void *p_lo = (const void *)(size_t)0x1000u;
    const void *p_hi = (const void *)((size_t)0x1000u + (size_t)0x80000000u);
    ASSERT_EQ(FORTRAN_SERDE_ERROR_OUT_OF_RANGE,
              FS7OFF(p_lo, p_hi, &ioff, &ierr));
  }

  /* FS7JPR modes 0, 1 (comments), 2 (NDJSON) & FS7JSR modes 0, 3 (NDJSON) */
  imod = 0;
  ASSERT_EQ(FORTRAN_SERDE_OK,
            FS7JPR(&imod, "{\"x\":1}", &ih, &ierr, (fortran_charlen_t)7));
  ASSERT_EQ(FORTRAN_SERDE_OK, FS7FRE(&ih, &ierr));
  imod = 1;
  ASSERT_EQ(FORTRAN_SERDE_OK,
            FS7JPR(&imod, "/*c*/{\"x\":1}", &ih, &ierr, (fortran_charlen_t)12));
  imod = 0;
  ASSERT_EQ(FORTRAN_SERDE_OK, FS7JSR(&ih, &imod, buf, &olen, &ierr,
                                     (fortran_charlen_t)sizeof(buf)));
  ASSERT_EQ(FORTRAN_SERDE_OK, FS7FRE(&ih, &ierr));

  imod = 2;
  ASSERT_EQ(FORTRAN_SERDE_OK, FS7JPR(&imod, "{\"a\":1}\n{\"a\":2}\n", &ih,
                                     &ierr, (fortran_charlen_t)16));
  imod = 3;
  ASSERT_EQ(FORTRAN_SERDE_OK, FS7JSR(&ih, &imod, buf, &olen, &ierr,
                                     (fortran_charlen_t)sizeof(buf)));
  ASSERT_EQ(FORTRAN_SERDE_OK, FS7FRE(&ih, &ierr));

  /* FS7JST (`ihnd == 0` OOM + ok, types 1..4, OOM on value) & FS7JGT (types
   * 1..4 + missing key) */
  ih = 0;
  ityp = 1;
  ival = 42;
  ASSERT_EQ(FORTRAN_SERDE_OK, fortran_serde_fault_inject_after(1));
  ASSERT_NEQ(FORTRAN_SERDE_OK,
             FS7JST(&ih, "i", &ityp, &ival, &dval, "v", &ierr,
                    (fortran_charlen_t)1, (fortran_charlen_t)1));
  ASSERT_EQ(FORTRAN_SERDE_OK, fortran_serde_alloc_reset());

  ASSERT_EQ(FORTRAN_SERDE_OK,
            FS7JST(&ih, "i", &ityp, &ival, &dval, "v", &ierr,
                   (fortran_charlen_t)1, (fortran_charlen_t)1));
  ASSERT(ih > 0);
  ASSERT_EQ(FORTRAN_SERDE_OK, fortran_serde_fault_inject_after(1));
  ASSERT_NEQ(FORTRAN_SERDE_OK,
             FS7JST(&ih, "i2", &ityp, &ival, &dval, "v", &ierr,
                    (fortran_charlen_t)2, (fortran_charlen_t)1));
  ASSERT_EQ(FORTRAN_SERDE_OK, fortran_serde_alloc_reset());

  ityp = 2;
  dval = 7.5;
  ASSERT_EQ(FORTRAN_SERDE_OK,
            FS7JST(&ih, "d", &ityp, &ival, &dval, "v", &ierr,
                   (fortran_charlen_t)1, (fortran_charlen_t)1));
  ityp = 3;
  ival = 1;
  ASSERT_EQ(FORTRAN_SERDE_OK,
            FS7JST(&ih, "b", &ityp, &ival, &dval, "v", &ierr,
                   (fortran_charlen_t)1, (fortran_charlen_t)1));
  ityp = 4;
  ASSERT_EQ(FORTRAN_SERDE_OK,
            FS7JST(&ih, "s", &ityp, &ival, &dval, "hi", &ierr,
                   (fortran_charlen_t)1, (fortran_charlen_t)2));

  ASSERT_NEQ(FORTRAN_SERDE_OK,
             FS7JGT(&ih, "nope", &ityp, &ival, &dval, buf, &olen, &ierr,
                    (fortran_charlen_t)4, (fortran_charlen_t)sizeof(buf)));
  ityp = 1;
  ASSERT_EQ(FORTRAN_SERDE_OK,
            FS7JGT(&ih, "i", &ityp, &ival, &dval, buf, &olen, &ierr,
                   (fortran_charlen_t)1, (fortran_charlen_t)sizeof(buf)));
  ASSERT_EQ(42, ival);
  ityp = 2;
  ASSERT_EQ(FORTRAN_SERDE_OK,
            FS7JGT(&ih, "d", &ityp, &ival, &dval, buf, &olen, &ierr,
                   (fortran_charlen_t)1, (fortran_charlen_t)sizeof(buf)));
  ityp = 3;
  ASSERT_EQ(FORTRAN_SERDE_OK,
            FS7JGT(&ih, "b", &ityp, &ival, &dval, buf, &olen, &ierr,
                   (fortran_charlen_t)1, (fortran_charlen_t)sizeof(buf)));
  ityp = 4;
  ASSERT_EQ(FORTRAN_SERDE_OK,
            FS7JGT(&ih, "s", &ityp, &ival, &dval, buf, &olen, &ierr,
                   (fortran_charlen_t)1, (fortran_charlen_t)sizeof(buf)));
  ASSERT_EQ(2, olen);

  /* FS7PTR: modes 0, 1, 2, 3 (err + ok), 4, 99 */
  imod = 0;
  ASSERT_EQ(FORTRAN_SERDE_OK,
            FS7PTR(&imod, &ih, "/i", &oh, &ierr, (fortran_charlen_t)2));
  ASSERT_EQ(FORTRAN_SERDE_OK, FS7FRE(&oh, &ierr));
  imod = 1;
  ASSERT_EQ(FORTRAN_SERDE_OK,
            FS7PTR(&imod, &ih, "$.i", &oh, &ierr, (fortran_charlen_t)3));
  ASSERT_EQ(FORTRAN_SERDE_OK, FS7FRE(&oh, &ierr));
  imod = 2;
  ASSERT_EQ(FORTRAN_SERDE_OK,
            FS7PTR(&imod, &ih, "$.i", &oh, &ierr, (fortran_charlen_t)3));
  ASSERT_EQ(FORTRAN_SERDE_OK, FS7FRE(&oh, &ierr));
  imod = 3;
  oh = 0;
  ASSERT_NEQ(FORTRAN_SERDE_OK,
             FS7PTR(&imod, &zero, " ", &oh, &ierr, (fortran_charlen_t)1));
  {
    fortran_serde_i32_t hpatch = 0, hsch = 0;
    ASSERT_EQ(FORTRAN_SERDE_OK,
              fortran_serde_json_parse_str("{\"i\":99}", 8u, &hpatch));
    oh = hpatch;
    ASSERT_EQ(FORTRAN_SERDE_OK,
              FS7PTR(&imod, &ih, " ", &oh, &ierr, (fortran_charlen_t)1));
    ASSERT_EQ(FORTRAN_SERDE_OK, FS7FRE(&oh, &ierr));
    ASSERT_EQ(FORTRAN_SERDE_OK, FS7FRE(&hpatch, &ierr));

    ASSERT_EQ(FORTRAN_SERDE_OK, fortran_serde_json_parse_str(
                                    "{\"type\":\"object\"}", 17u, &hsch));
    imod = 4;
    ASSERT_EQ(FORTRAN_SERDE_OK,
              FS7PTR(&imod, &hsch, " ", &ih, &ierr, (fortran_charlen_t)1));
    ASSERT_EQ(FORTRAN_SERDE_OK, FS7FRE(&hsch, &ierr));
  }
  imod = 99;
  ASSERT_EQ(FORTRAN_SERDE_ERROR_INVALID_ARGUMENT,
            FS7PTR(&imod, &ih, " ", &oh, &ierr, (fortran_charlen_t)1));
  ASSERT_EQ(FORTRAN_SERDE_OK, FS7FRE(&ih, &ierr));

  /* Tier-3 vector <-> JSON */
  ival = 3;
  ASSERT_EQ(FORTRAN_SERDE_OK, fserde_f90_vec_to_json(vec, &ival, &harr, &ierr));
  ASSERT_EQ(FORTRAN_SERDE_OK,
            fserde_f90_vec_from_json(&harr, out_vec, &zero, &nout, &ierr));
  ASSERT_EQ(3, nout);
  ASSERT_EQ(FORTRAN_SERDE_OK,
            fserde_f90_vec_from_json(&harr, out_vec, &ival, &nout, &ierr));
  ASSERT_EQ(2.0, out_vec[1]);
  ASSERT_EQ(FORTRAN_SERDE_OK, FS7FRE(&harr, &ierr));

  /* Enum: FS7ECR, FS7EVR (`0..3` + bad handle), FS7E2S, FS7S2E, vec2s, s2vec */
  irul = (fortran_serde_i32_t)FORTRAN_SERDE_CASE_UPPERCASE;
  ASSERT_EQ(FORTRAN_SERDE_OK,
            FS7ECR("State", &irul, &ici, &henm, &ierr, (fortran_charlen_t)5));
  ioth = 1;
  ASSERT_NEQ(FORTRAN_SERDE_OK,
             FS7EVR(&zero, "X", " ", &ival, &ioth, &ierr, (fortran_charlen_t)1,
                    (fortran_charlen_t)1));
  ival = 1;
  ioth = 0;
  ASSERT_EQ(FORTRAN_SERDE_OK,
            FS7EVR(&henm, "ONE", " ", &ival, &ioth, &ierr, (fortran_charlen_t)3,
                   (fortran_charlen_t)1));
  ival = 1;
  ioth = 2;
  ASSERT_EQ(FORTRAN_SERDE_OK,
            FS7EVR(&henm, "ONE", "UNO", &ival, &ioth, &ierr,
                   (fortran_charlen_t)3, (fortran_charlen_t)3));
  ival = 2;
  ioth = 1;
  ASSERT_EQ(FORTRAN_SERDE_OK,
            FS7EVR(&henm, "TWO", " ", &ival, &ioth, &ierr, (fortran_charlen_t)3,
                   (fortran_charlen_t)1));
  ival = 3;
  ioth = 3;
  ASSERT_EQ(FORTRAN_SERDE_OK,
            FS7EVR(&henm, "SKIP", " ", &ival, &ioth, &ierr,
                   (fortran_charlen_t)4, (fortran_charlen_t)1));

  ival = 1;
  ASSERT_EQ(FORTRAN_SERDE_OK, FS7E2S(&henm, &ival, buf, &olen, &ierr,
                                     (fortran_charlen_t)sizeof(buf)));
  ASSERT_EQ(FORTRAN_SERDE_OK,
            FS7S2E(&henm, "UNO", &oh, &ierr, (fortran_charlen_t)3));
  ASSERT_EQ(1, oh);

  ival = 2;
  ASSERT_EQ(FORTRAN_SERDE_OK,
            fserde_f90_enum_vec2s(&henm, ev_in, &ival, sarr, &ierr,
                                  (fortran_charlen_t)8));
  ASSERT_EQ(FORTRAN_SERDE_OK,
            fserde_f90_enum_s2vec(&henm, sarr, &ival, ev_out, &ierr,
                                  (fortran_charlen_t)8));
  ASSERT_EQ(2, ev_out[1]);

  /* Struct/Record: FS7RCR (`isz < 0`, bad rule, slot & offset), FS7RFD, FS7RCH
   */
  isz = -1;
  irul = (fortran_serde_i32_t)FORTRAN_SERDE_CASE_SNAKECASE;
  ASSERT_EQ(
      FORTRAN_SERDE_ERROR_INVALID_ARGUMENT,
      FS7RCR("bad", &isz, &irul, &hmet, &hrec, &ierr, (fortran_charlen_t)3));
  isz = 0;
  irul = 99;
  ASSERT_NEQ(FORTRAN_SERDE_OK, FS7RCR("bad", &isz, &irul, &hmet, &hrec, &ierr,
                                      (fortran_charlen_t)3));

  /* Slot-bound SOA record (`hmet`, `hrec`) */
  irul = (fortran_serde_i32_t)FORTRAN_SERDE_CASE_SNAKECASE;
  ASSERT_EQ(FORTRAN_SERDE_OK, FS7RCR("soa_rows", &isz, &irul, &hmet, &hrec,
                                     &ierr, (fortran_charlen_t)8));
  memset(soa_names, ' ', sizeof(soa_names));
  memcpy(soa_names[0], "ALPHA", 5u);
  memcpy(soa_names[1], "BETA", 4u);

  /* Bad `hmet = 0` on FS7RFD and FS7RCH */
  iknd = (fortran_serde_i32_t)FORTRAN_SERDE_FKIND_I32;
  ioff = -1;
  ASSERT_NEQ(FORTRAN_SERDE_OK,
             FS7RFD(&zero, &hrec, "id", &iknd, &ioff, &zero, &zero, &zero,
                    soa_ids, &ierr, (fortran_charlen_t)2));
  ASSERT_NEQ(FORTRAN_SERDE_OK,
             FS7RCH(&zero, &hrec, "nm", &ioff, &zero, soa_names[0], &ierr,
                    (fortran_charlen_t)2, (fortran_charlen_t)8));

  /* Bind PK (`iref = -1`, `isz = 0`, `istr = 4`), F64 (`iref = 0`, `isz = 8`,
   * `istr = 8`), CHAR (`istr = 8`) */
  istr = 4;
  iref = -1;
  ASSERT_EQ(FORTRAN_SERDE_OK,
            FS7RFD(&hmet, &hrec, "id", &iknd, &ioff, &zero, &istr, &iref,
                   soa_ids, &ierr, (fortran_charlen_t)2));
  iknd = (fortran_serde_i32_t)FORTRAN_SERDE_FKIND_F64;
  isz = 8;
  istr = 8;
  iref = 0;
  ASSERT_EQ(FORTRAN_SERDE_OK,
            FS7RFD(&hmet, &hrec, "val", &iknd, &ioff, &isz, &istr, &iref,
                   soa_vals, &ierr, (fortran_charlen_t)3));
  ASSERT_EQ(FORTRAN_SERDE_OK,
            FS7RCH(&hmet, &hrec, "nm", &ioff, &istr, soa_names[0], &ierr,
                   (fortran_charlen_t)2, (fortran_charlen_t)8));

  /* Offset-based AOS POD struct (`hp_met`, `hp_rec`) + `iref > 0` branches */
  isz = (fortran_serde_i32_t)sizeof(cfi_row_pod_t);
  ASSERT_EQ(FORTRAN_SERDE_OK, FS7RCR("pod_rows", &isz, &irul, &hp_met, &hp_rec,
                                     &ierr, (fortran_charlen_t)8));
  iknd = (fortran_serde_i32_t)FORTRAN_SERDE_FKIND_I32;
  ioff = (fortran_serde_i32_t)offsetof(cfi_row_pod_t, id);
  isz = 4;
  iref = -1;
  ASSERT_EQ(FORTRAN_SERDE_OK,
            FS7RFD(&hp_met, &zero, "id", &iknd, &ioff, &isz, &zero, &iref, NULL,
                   &ierr, (fortran_charlen_t)2));
  iknd = (fortran_serde_i32_t)FORTRAN_SERDE_FKIND_F64;
  ioff = (fortran_serde_i32_t)offsetof(cfi_row_pod_t, val);
  isz = 8;
  iref = 0;
  ASSERT_EQ(FORTRAN_SERDE_OK,
            FS7RFD(&hp_met, &zero, "val", &iknd, &ioff, &isz, &zero, &iref,
                   NULL, &ierr, (fortran_charlen_t)3));

  /* Auxiliary struct covering `iref > 0` (`isz == 0` & `isz > 0`), `ioff < 0 &&
   * hrec == 0`, and `FS7RCH` (`ioff >= 0` & `ioff < 0 && hrec == 0` & `istr ==
   * 0`) */
  {
    fortran_serde_i32_t hm3 = 0, hr3 = 0;
    isz = 16;
    ASSERT_EQ(FORTRAN_SERDE_OK, FS7RCR("aux3", &isz, &irul, &hm3, &hr3, &ierr,
                                       (fortran_charlen_t)4));
    iknd = (fortran_serde_i32_t)FORTRAN_SERDE_FKIND_ENUM;
    ioff = -1;
    ASSERT_EQ(FORTRAN_SERDE_OK,
              FS7RFD(&hm3, &zero, "e1", &iknd, &ioff, &zero, &zero, &henm,
                     soa_ids, &ierr, (fortran_charlen_t)2));
    isz = 4;
    ASSERT_EQ(FORTRAN_SERDE_OK,
              FS7RFD(&hm3, &hr3, "e2", &iknd, &ioff, &isz, &zero, &henm,
                     soa_ids, &ierr, (fortran_charlen_t)2));
    ASSERT_EQ(FORTRAN_SERDE_OK,
              FS7RCH(&hm3, &zero, "c1", &ioff, &zero, soa_names[0], &ierr,
                     (fortran_charlen_t)2, (fortran_charlen_t)8));
    ASSERT_EQ(FORTRAN_SERDE_OK,
              FS7RCH(&hm3, &hr3, "c2", &ioff, &zero, soa_names[0], &ierr,
                     (fortran_charlen_t)2, (fortran_charlen_t)8));
    ioff = 0;
    ASSERT_EQ(FORTRAN_SERDE_OK,
              FS7RCH(&hm3, &zero, "c3", &ioff, &zero, soa_names[0], &ierr,
                     (fortran_charlen_t)2, (fortran_charlen_t)8));
  }

  /* FS7R2J & FS7J2R in both slot-bound (`hrec > 0`) and offset (`hrec == 0`) */
  imod = 0;
  ASSERT_EQ(FORTRAN_SERDE_OK, FS7R2J(&hmet, &hrec, NULL, &imod, buf, &olen,
                                     &ierr, (fortran_charlen_t)sizeof(buf)));
  ASSERT_EQ(FORTRAN_SERDE_OK,
            FS7J2R(&hmet, &hrec, NULL, buf, &ierr, (fortran_charlen_t)olen));

  memset(pods, 0, sizeof(pods));
  pods[0].id = 10;
  pods[0].val = 3.25;
  pods[1].id = 20;
  pods[1].val = 6.5;
  ASSERT_EQ(FORTRAN_SERDE_OK,
            FS7R2J(&hp_met, &zero, &pods[0], &imod, buf, &olen, &ierr,
                   (fortran_charlen_t)sizeof(buf)));
  ASSERT_EQ(FORTRAN_SERDE_OK, FS7J2R(&hp_met, &zero, &pods[0], buf, &ierr,
                                     (fortran_charlen_t)olen));

  /* Tier-3 SOA record array <-> JSONArray */
  ival = 2;
  ASSERT_EQ(FORTRAN_SERDE_OK,
            fserde_f90_rec_arr2j(&hmet, &hrec, &ival, &harr, &ierr));
  ASSERT_EQ(FORTRAN_SERDE_OK,
            fserde_f90_rec_j2arr(&hmet, &harr, &hrec, &zero, &nout, &ierr));
  ASSERT_EQ(2, nout);
  ASSERT_EQ(FORTRAN_SERDE_OK,
            fserde_f90_rec_j2arr(&hmet, &harr, &hrec, &ival, &nout, &ierr));
  ASSERT_EQ(FORTRAN_SERDE_OK, FS7FRE(&harr, &ierr));

  /* FS7QOP: invalid URL, 32-slot exhaustion, bounds, exec, unknown op */
  imod = 1;
  ASSERT_NEQ(FORTRAN_SERDE_OK, FS7QOP(&imod, &idb, "/nonexistent_zz99/f77.db",
                                      &ierr, (fortran_charlen_t)24));
  for (i = 0; i < 32; i++) {
    ASSERT_EQ(FORTRAN_SERDE_OK,
              FS7QOP(&imod, &dbs[i], ":memory:", &ierr, (fortran_charlen_t)8));
  }
  ASSERT_EQ(FORTRAN_SERDE_ERROR_HANDLE_TABLE_FULL,
            FS7QOP(&imod, &oh, ":memory:", &ierr, (fortran_charlen_t)8));
  imod = 2;
  for (i = 1; i < 32; i++) {
    ASSERT_EQ(FORTRAN_SERDE_OK,
              FS7QOP(&imod, &dbs[i], " ", &ierr, (fortran_charlen_t)1));
  }
  idb = dbs[0];
  oh = 0;
  ASSERT_EQ(FORTRAN_SERDE_ERROR_INVALID_HANDLE,
            FS7QOP(&imod, &oh, " ", &ierr, (fortran_charlen_t)1));
  oh = 33;
  ASSERT_EQ(FORTRAN_SERDE_ERROR_INVALID_HANDLE,
            FS7QOP(&imod, &oh, " ", &ierr, (fortran_charlen_t)1));
  oh = 2;
  ASSERT_EQ(FORTRAN_SERDE_ERROR_INVALID_HANDLE,
            FS7QOP(&imod, &oh, " ", &ierr, (fortran_charlen_t)1));

  imod = 3;
  ASSERT_EQ(FORTRAN_SERDE_ERROR_INVALID_HANDLE,
            FS7QOP(&imod, &oh, "SELECT 1", &ierr, (fortran_charlen_t)8));
  ASSERT_EQ(FORTRAN_SERDE_OK, FS7QOP(&imod, &idb, "CREATE TABLE mv (v REAL)",
                                     &ierr, (fortran_charlen_t)24));
  imod = 99;
  ASSERT_EQ(FORTRAN_SERDE_ERROR_INVALID_ARGUMENT,
            FS7QOP(&imod, &idb, " ", &ierr, (fortran_charlen_t)1));

  /* fserde_f90_sql_sfmt & FS7QSC (`F64`, `FSTR`, `I32`, invalid DB) */
  idia = (fortran_serde_i32_t)FORTRAN_SERDE_DIALECT_SQLITE;
  iknd = (fortran_serde_i32_t)FORTRAN_SERDE_FKIND_F64;
  dval = 1.5;
  ASSERT_EQ(FORTRAN_SERDE_OK,
            fserde_f90_sql_sfmt(&idia, &iknd, &zero, &zero, &ival, &dval, "x",
                                buf, &olen, &ierr, (fortran_charlen_t)1,
                                (fortran_charlen_t)sizeof(buf)));
  iknd = (fortran_serde_i32_t)FORTRAN_SERDE_FKIND_FSTR;
  ASSERT_EQ(FORTRAN_SERDE_OK,
            fserde_f90_sql_sfmt(
                &idia, &iknd, &zero, &zero, &ival, &dval, "O'Brien", buf, &olen,
                &ierr, (fortran_charlen_t)7, (fortran_charlen_t)sizeof(buf)));
  iknd = (fortran_serde_i32_t)FORTRAN_SERDE_FKIND_I32;
  ival = 77;
  ASSERT_EQ(FORTRAN_SERDE_OK,
            fserde_f90_sql_sfmt(&idia, &iknd, &zero, &zero, &ival, &dval, "x",
                                buf, &olen, &ierr, (fortran_charlen_t)1,
                                (fortran_charlen_t)sizeof(buf)));

  oh = 2;
  ASSERT_EQ(FORTRAN_SERDE_ERROR_INVALID_HANDLE,
            FS7QSC(&oh, "SELECT 1", &iknd, &zero, &ival, &dval, buf, &inul,
                   &ierr, (fortran_charlen_t)8,
                   (fortran_charlen_t)sizeof(buf)));
  ASSERT_EQ(FORTRAN_SERDE_OK,
            FS7QSC(&idb, "SELECT 55", &iknd, &zero, &ival, &dval, buf, &inul,
                   &ierr, (fortran_charlen_t)9,
                   (fortran_charlen_t)sizeof(buf)));
  ASSERT_EQ(55, ival);
  iknd = (fortran_serde_i32_t)FORTRAN_SERDE_FKIND_F64;
  ASSERT_EQ(FORTRAN_SERDE_OK,
            FS7QSC(&idb, "SELECT 2.25", &iknd, &zero, &ival, &dval, buf, &inul,
                   &ierr, (fortran_charlen_t)11,
                   (fortran_charlen_t)sizeof(buf)));
  iknd = (fortran_serde_i32_t)FORTRAN_SERDE_FKIND_FSTR;
  ASSERT_EQ(FORTRAN_SERDE_OK,
            FS7QSC(&idb, "SELECT 'ok'", &iknd, &zero, &ival, &dval, buf, &inul,
                   &ierr, (fortran_charlen_t)11,
                   (fortran_charlen_t)sizeof(buf)));

  /* FS7QVC: modes 3 (IN list), 1 (insert), 2 (query) + invalid DB */
  {
    fortran_serde_i32_t ldr = 3, nr = 3, nc = 1;
    imod = 3;
    ASSERT_EQ(FORTRAN_SERDE_OK,
              FS7QVC(&idia, &imod, buf, vec, &ldr, &nr, &nc, &nout, &ierr,
                     (fortran_charlen_t)sizeof(buf)));
    imod = 1;
    oh = 2;
    ASSERT_EQ(FORTRAN_SERDE_ERROR_INVALID_HANDLE,
              FS7QVC(&oh, &imod, buf, vec, &ldr, &nr, &nc, &nout, &ierr,
                     (fortran_charlen_t)sizeof(buf)));
    memcpy(buf, "INSERT INTO mv VALUES (?)", 25u);
    ASSERT_EQ(FORTRAN_SERDE_OK, FS7QVC(&idb, &imod, buf, vec, &ldr, &nr, &nc,
                                       &nout, &ierr, (fortran_charlen_t)25));
    memcpy(buf, "SELECT v FROM mv", 16u);
    imod = 2;
    ASSERT_EQ(FORTRAN_SERDE_OK,
              FS7QVC(&idb, &imod, buf, out_vec, &ldr, &nr, &nc, &nout, &ierr,
                     (fortran_charlen_t)16));
    ASSERT_EQ(3, nout);
  }

  /* FS7QRC: pure render (`10`, `11`), invalid DB, exec (`0`, `1`), invalid ops
   * (`-1`, `5`, `17`) */
  imod = 10;
  ASSERT_EQ(FORTRAN_SERDE_OK,
            FS7QRC(&zero, &idia, &imod, &hmet, &hrec, NULL, buf, &olen, &ierr,
                   (fortran_charlen_t)sizeof(buf)));
  imod = 11;
  ASSERT_EQ(FORTRAN_SERDE_OK,
            FS7QRC(&zero, &idia, &imod, &hp_met, &zero, &pods[0], buf, &olen,
                   &ierr, (fortran_charlen_t)sizeof(buf)));
  oh = 2;
  imod = 0;
  ASSERT_EQ(FORTRAN_SERDE_ERROR_INVALID_HANDLE,
            FS7QRC(&oh, &idia, &imod, &hmet, &hrec, NULL, buf, &olen, &ierr,
                   (fortran_charlen_t)sizeof(buf)));
  ASSERT_NEQ(FORTRAN_SERDE_OK,
             FS7QRC(&idb, &idia, &imod, &zero, &hrec, NULL, buf, &olen, &ierr,
                    (fortran_charlen_t)sizeof(buf)));
  ASSERT_EQ(FORTRAN_SERDE_OK,
            FS7QRC(&idb, &idia, &imod, &hmet, &hrec, NULL, buf, &olen, &ierr,
                   (fortran_charlen_t)sizeof(buf)));
  ASSERT_EQ(FORTRAN_SERDE_OK,
            FS7QRC(&idb, &idia, &imod, &hp_met, &zero, &pods[0], buf, &olen,
                   &ierr, (fortran_charlen_t)sizeof(buf)));
  imod = 1;
  ASSERT_EQ(FORTRAN_SERDE_OK,
            FS7QRC(&idb, &idia, &imod, &hmet, &hrec, NULL, buf, &olen, &ierr,
                   (fortran_charlen_t)sizeof(buf)));
  imod = -1;
  ASSERT_EQ(FORTRAN_SERDE_ERROR_INVALID_ARGUMENT,
            FS7QRC(&idb, &idia, &imod, &hmet, &hrec, NULL, buf, &olen, &ierr,
                   (fortran_charlen_t)sizeof(buf)));
  imod = 5;
  ASSERT_EQ(FORTRAN_SERDE_ERROR_INVALID_ARGUMENT,
            FS7QRC(&idb, &idia, &imod, &hmet, &hrec, NULL, buf, &olen, &ierr,
                   (fortran_charlen_t)sizeof(buf)));
  imod = 17;
  ASSERT_EQ(FORTRAN_SERDE_ERROR_INVALID_ARGUMENT,
            FS7QRC(&idb, &idia, &imod, &hmet, &hrec, NULL, buf, &olen, &ierr,
                   (fortran_charlen_t)sizeof(buf)));

  /* FS7QRA: invalid DB, SOA (`hrec > 0`, `istr = 0`), AOS (`hrec == 0`, `istr >
   * 0`) */
  oh = 2;
  ival = 2;
  imod = 1;
  ASSERT_EQ(FORTRAN_SERDE_ERROR_INVALID_HANDLE,
            FS7QRA(&oh, &idia, &imod, &hmet, &hrec, NULL, &zero, &ival, &ierr));
  ASSERT_EQ(FORTRAN_SERDE_OK, FS7QRA(&idb, &idia, &imod, &hmet, &hrec, NULL,
                                     &zero, &ival, &ierr));
  istr = (fortran_serde_i32_t)sizeof(cfi_row_pod_t);
  ASSERT_EQ(FORTRAN_SERDE_OK, FS7QRA(&idb, &idia, &imod, &hp_met, &zero, pods,
                                     &istr, &ival, &ierr));

  /* FS7QHY: invalid DB, `maxr == -1`, `maxr == 0` (found & not found), `maxr >=
   * 1` (SOA & AOS) */
  oh = 2;
  ival = -1;
  ASSERT_EQ(FORTRAN_SERDE_ERROR_INVALID_HANDLE,
            FS7QHY(&oh, &hmet, &hrec, NULL, &zero, "SELECT * FROM soa_rows",
                   &ival, &nout, &ierr, (fortran_charlen_t)22));
  ASSERT_EQ(FORTRAN_SERDE_OK,
            FS7QHY(&idb, &hmet, &hrec, NULL, &zero, "SELECT * FROM soa_rows",
                   &ival, &nout, &ierr, (fortran_charlen_t)22));
  ASSERT_EQ(2, nout);

  ival = 0;
  ASSERT_EQ(FORTRAN_SERDE_OK,
            FS7QHY(&idb, &hmet, &hrec, NULL, &zero,
                   "SELECT * FROM soa_rows WHERE id = 1", &ival, &nout, &ierr,
                   (fortran_charlen_t)35));
  ASSERT_EQ(1, nout);
  ASSERT_NEQ(FORTRAN_SERDE_OK, FS7QHY(&idb, &hmet, &hrec, NULL, &zero,
                                      "SELECT * FROM soa_rows WHERE 1=0", &ival,
                                      &nout, &ierr, (fortran_charlen_t)32));
  ASSERT_EQ(0, nout);

  ival = 2;
  ASSERT_EQ(FORTRAN_SERDE_OK,
            FS7QHY(&idb, &hmet, &hrec, NULL, &zero, "SELECT * FROM soa_rows",
                   &ival, &nout, &ierr, (fortran_charlen_t)22));
  ASSERT_EQ(FORTRAN_SERDE_OK,
            FS7QHY(&idb, &hp_met, &zero, pods, &istr, "SELECT * FROM pod_rows",
                   &ival, &nout, &ierr, (fortran_charlen_t)22));
  ASSERT_EQ(2, nout);

  /* FS7ERR */
  ival = (fortran_serde_i32_t)FORTRAN_SERDE_ERROR_PARSE;
  ASSERT_EQ(FORTRAN_SERDE_OK,
            FS7ERR(&ival, buf, &olen, &ierr, (fortran_charlen_t)sizeof(buf)));
  ASSERT(olen > 0);

  /* Leave `idb` open so `FS7CLN` exercises active DB slot cleanup! */
  ASSERT_EQ(FORTRAN_SERDE_OK, FS7CLN(&ierr));
  PASS();
}

/**
 * @brief Exercises all functions, branches, auto-allocations, strided slices,
 * capacity doublings, and error guards in `src/fortran_serde_cfi.c`.
 *
 * @return Greatest test result status.
 */
TEST test_cfi_c89_bridge_all_branches(void) {
  void *db = NULL;
  fortran_serde_cfi_cdesc_t sdesc, out_sdesc, adesc, alloc_desc;
  char jbuf[128];
  double raw_f64[6] = {10.0, -1.0, 20.0, -1.0, 30.0, -1.0};
  double out_f64[6] = {0.0, 0.0, 0.0, 0.0, 0.0, 0.0};
  fortran_serde_i32_t raw_i32[4] = {11, 22, 33, 44};
  fortran_serde_i32_t out_i32[4] = {0, 0, 0, 0};
  double mat2d[4] = {1.0, 2.0, 3.0, 4.0};
  double ten3d[8] = {1.0, 2.0, 3.0, 4.0, 5.0, 6.0, 7.0, 8.0};
  cfi_row_pod_t strided_pods[4];
  fortran_serde_i32_t hj = 0, hmeta = 0, hslot_meta = 0, fidx = 0, cnt = 0;
  fortran_serde_u32_t olen = 0u;
  int r;

  ASSERT_EQ(FORTRAN_SERDE_OK, fortran_serde_alloc_init());
  ASSERT_EQ(FORTRAN_SERDE_OK, fortran_serde_handles_reset_all());

  /* 1. `fortran_serde_cfi_json_parse` & `fortran_serde_cfi_json_serialize` */
  ASSERT_EQ(FORTRAN_SERDE_ERROR_NULL_POINTER,
            fortran_serde_cfi_json_parse(NULL, &hj));
  ASSERT_EQ(FORTRAN_SERDE_ERROR_NULL_POINTER,
            fortran_serde_cfi_json_serialize(0, 0, NULL, &olen));

  memcpy(jbuf, "{\"cfi\":123}     ", 16u);
  ASSERT_EQ(FORTRAN_SERDE_OK, init_cfi_char0(&sdesc, jbuf, 16u));
  ASSERT_EQ(FORTRAN_SERDE_OK, fortran_serde_cfi_json_parse(&sdesc, &hj));
  ASSERT_EQ(FORTRAN_SERDE_OK, init_cfi_char0(&out_sdesc, jbuf, sizeof(jbuf)));
  ASSERT_EQ(FORTRAN_SERDE_OK,
            fortran_serde_cfi_json_serialize(hj, 0, &out_sdesc, &olen));
  ASSERT_EQ(11u, (unsigned)olen);
  ASSERT_EQ(FORTRAN_SERDE_OK, fortran_serde_json_free(hj));

  /* 2. `fortran_serde_cfi_array_to_json` */
  memset(&adesc, 0, sizeof(adesc));
  adesc.base_addr = raw_f64;
  adesc.elem_len = sizeof(double);
  adesc.rank = 1;
  adesc.dim[0].lower_bound = 1;
  adesc.dim[0].extent = 3;
  adesc.dim[0].sm = (ptrdiff_t)(2u * sizeof(double));
  ASSERT_EQ(FORTRAN_SERDE_ERROR_NULL_POINTER,
            fortran_serde_cfi_array_to_json(&adesc, NULL));
  ASSERT_EQ(FORTRAN_SERDE_ERROR_NULL_POINTER,
            fortran_serde_cfi_array_to_json(NULL, &hj));

  adesc.elem_len = 2u;
  ASSERT_EQ(FORTRAN_SERDE_ERROR_DESCRIPTOR_TYPE,
            fortran_serde_cfi_array_to_json(&adesc, &hj));

  /* Rank-2 extent product overflow */
  if (sizeof(size_t) > 4u) {
    adesc.elem_len = sizeof(double);
    adesc.rank = 2;
    adesc.dim[0].extent = (ptrdiff_t)(((size_t)-1) / 2u);
    adesc.dim[0].sm = (ptrdiff_t)sizeof(double);
    adesc.dim[1].extent = 4;
    adesc.dim[1].sm = (ptrdiff_t)sizeof(double);
    ASSERT_EQ(FORTRAN_SERDE_ERROR_OVERFLOW,
              fortran_serde_cfi_array_to_json(&adesc, &hj));
  }

  /* Zero-length rank-1 array (`total == 0`) + OOM fault on `flat_raw` */
  adesc.elem_len = sizeof(double);
  adesc.rank = 1;
  adesc.dim[0].extent = 0;
  adesc.dim[0].sm = (ptrdiff_t)sizeof(double);
  ASSERT_EQ(FORTRAN_SERDE_OK, fortran_serde_cfi_array_to_json(&adesc, &hj));
  ASSERT_EQ(FORTRAN_SERDE_OK, fortran_serde_json_free(hj));

  adesc.dim[0].extent = 3;
  adesc.dim[0].sm = (ptrdiff_t)(2u * sizeof(double));
  ASSERT_EQ(FORTRAN_SERDE_OK, fortran_serde_fault_inject_after(1));
  ASSERT_EQ(FORTRAN_SERDE_ERROR_MEMORY,
            fortran_serde_cfi_array_to_json(&adesc, &hj));
  ASSERT_EQ(FORTRAN_SERDE_OK, fortran_serde_alloc_reset());
  ASSERT_EQ(FORTRAN_SERDE_OK, fortran_serde_cfi_array_to_json(&adesc, &hj));
  ASSERT_EQ(FORTRAN_SERDE_OK, fortran_serde_json_free(hj));

  /* Rank-1 `i32`, Rank-2 `double`, Rank-3 `double` tensor */
  adesc.base_addr = raw_i32;
  adesc.elem_len = sizeof(fortran_serde_i32_t);
  adesc.rank = 1;
  adesc.dim[0].extent = 4;
  adesc.dim[0].sm = (ptrdiff_t)sizeof(fortran_serde_i32_t);
  ASSERT_EQ(FORTRAN_SERDE_OK, fortran_serde_cfi_array_to_json(&adesc, &hj));
  ASSERT_EQ(FORTRAN_SERDE_OK, fortran_serde_json_free(hj));

  adesc.base_addr = mat2d;
  adesc.elem_len = sizeof(double);
  adesc.rank = 2;
  adesc.dim[0].extent = 2;
  adesc.dim[0].sm = (ptrdiff_t)sizeof(double);
  adesc.dim[1].extent = 2;
  adesc.dim[1].sm = (ptrdiff_t)(2u * sizeof(double));
  ASSERT_EQ(FORTRAN_SERDE_OK, fortran_serde_cfi_array_to_json(&adesc, &hj));
  ASSERT_EQ(FORTRAN_SERDE_OK, fortran_serde_json_free(hj));

  adesc.base_addr = ten3d;
  adesc.rank = 3;
  adesc.dim[0].extent = 2;
  adesc.dim[0].sm = (ptrdiff_t)sizeof(double);
  adesc.dim[1].extent = 2;
  adesc.dim[1].sm = (ptrdiff_t)(2u * sizeof(double));
  adesc.dim[2].extent = 2;
  adesc.dim[2].sm = (ptrdiff_t)(4u * sizeof(double));
  ASSERT_EQ(FORTRAN_SERDE_OK, fortran_serde_cfi_array_to_json(&adesc, &hj));
  ASSERT_EQ(FORTRAN_SERDE_OK, fortran_serde_json_free(hj));

  /* 3. `fortran_serde_cfi_array_from_json` */
  ASSERT_EQ(FORTRAN_SERDE_ERROR_NULL_POINTER,
            fortran_serde_cfi_array_from_json(0, NULL));
  ASSERT_EQ(FORTRAN_SERDE_ERROR_DESCRIPTOR_RANK,
            fortran_serde_cfi_array_from_json(0, &adesc));
  adesc.rank = 1;
  adesc.elem_len = 2u;
  ASSERT_EQ(FORTRAN_SERDE_ERROR_DESCRIPTOR_TYPE,
            fortran_serde_cfi_array_from_json(0, &adesc));
  adesc.elem_len = sizeof(double);
  ASSERT_EQ(FORTRAN_SERDE_ERROR_INVALID_HANDLE,
            fortran_serde_cfi_array_from_json(0, &adesc));

  /* Unallocated rank-1 `ALLOCATABLE` hydration (object err, OOM, `[]`, `[1,2]`)
   */
  ASSERT_EQ(FORTRAN_SERDE_OK, fortran_serde_json_parse_str("{}", 2u, &hj));
  ASSERT_EQ(FORTRAN_SERDE_OK, init_cfi_alloc1d(&alloc_desc, sizeof(double)));
  ASSERT_EQ(FORTRAN_SERDE_ERROR_TYPE_MISMATCH,
            fortran_serde_cfi_array_from_json(hj, &alloc_desc));
  ASSERT_EQ(FORTRAN_SERDE_OK, fortran_serde_json_free(hj));

  ASSERT_EQ(FORTRAN_SERDE_OK, fortran_serde_json_parse_str("[]", 2u, &hj));
  ASSERT_EQ(FORTRAN_SERDE_OK, init_cfi_alloc1d(&alloc_desc, sizeof(double)));
  ASSERT_EQ(FORTRAN_SERDE_OK,
            fortran_serde_cfi_array_from_json(hj, &alloc_desc));
  ASSERT_EQ(FORTRAN_SERDE_OK, free_cfi_alloc_desc(&alloc_desc));
  ASSERT_EQ(FORTRAN_SERDE_OK, fortran_serde_json_free(hj));

  ASSERT_EQ(FORTRAN_SERDE_OK,
            fortran_serde_json_parse_str("[10,20,30]", 10u, &hj));
  ASSERT_EQ(FORTRAN_SERDE_OK, init_cfi_alloc1d(&alloc_desc, sizeof(double)));
  ASSERT_EQ(FORTRAN_SERDE_OK, fortran_serde_fault_inject_after(1));
  ASSERT_EQ(FORTRAN_SERDE_ERROR_MEMORY,
            fortran_serde_cfi_array_from_json(hj, &alloc_desc));
  ASSERT_EQ(FORTRAN_SERDE_OK, fortran_serde_alloc_reset());
  ASSERT_EQ(FORTRAN_SERDE_OK,
            fortran_serde_cfi_array_from_json(hj, &alloc_desc));
  ASSERT_EQ(20.0, ((const double *)alloc_desc.base_addr)[1]);
  /* Already-allocated `ALLOCATABLE` descriptor branch (`base_addr != NULL`) */
  ASSERT_EQ(FORTRAN_SERDE_OK,
            fortran_serde_cfi_array_from_json(hj, &alloc_desc));
  ASSERT_EQ(FORTRAN_SERDE_OK, free_cfi_alloc_desc(&alloc_desc));

  /* Non-allocatable NULL `base_addr`, OOM on `flat_raw`, `i32` elements, count
   * mismatch & overflow */
  memset(&adesc, 0, sizeof(adesc));
  adesc.elem_len = sizeof(double);
  adesc.rank = 1;
  adesc.attribute = FORTRAN_SERDE_CFI_ATTR_OTHER;
  adesc.dim[0].extent = 3;
  adesc.dim[0].sm = (ptrdiff_t)sizeof(double);
  ASSERT_EQ(FORTRAN_SERDE_ERROR_NULL_POINTER,
            fortran_serde_cfi_array_from_json(hj, &adesc));

  if (sizeof(size_t) > 4u) {
    adesc.base_addr = out_f64;
    adesc.rank = 2;
    adesc.dim[0].extent = (ptrdiff_t)(((size_t)-1) / 2u);
    adesc.dim[0].sm = (ptrdiff_t)sizeof(double);
    adesc.dim[1].extent = 4;
    adesc.dim[1].sm = (ptrdiff_t)sizeof(double);
    ASSERT_EQ(FORTRAN_SERDE_ERROR_OVERFLOW,
              fortran_serde_cfi_array_from_json(hj, &adesc));
  }

  adesc.base_addr = out_i32;
  adesc.elem_len = sizeof(fortran_serde_i32_t);
  adesc.rank = 1;
  adesc.dim[0].extent = 3;
  adesc.dim[0].sm = (ptrdiff_t)sizeof(fortran_serde_i32_t);
  ASSERT_EQ(FORTRAN_SERDE_OK, fortran_serde_fault_inject_after(1));
  ASSERT_EQ(FORTRAN_SERDE_ERROR_MEMORY,
            fortran_serde_cfi_array_from_json(hj, &adesc));
  ASSERT_EQ(FORTRAN_SERDE_OK, fortran_serde_alloc_reset());
  ASSERT_EQ(FORTRAN_SERDE_OK, fortran_serde_cfi_array_from_json(hj, &adesc));
  ASSERT_EQ(30, out_i32[2]);

  adesc.dim[0].extent = 4;
  ASSERT_EQ(FORTRAN_SERDE_ERROR_COLUMN_MISMATCH,
            fortran_serde_cfi_array_from_json(hj, &adesc));
  adesc.dim[0].extent = 2;
  ASSERT_EQ(FORTRAN_SERDE_ERROR_BUFFER_TOO_SMALL,
            fortran_serde_cfi_array_from_json(hj, &adesc));
  ASSERT_EQ(FORTRAN_SERDE_OK, fortran_serde_json_free(hj));

  /* Rank-2 `array_from_json`: valid 2x2, row mismatch, col mismatch, too big */
  adesc.base_addr = out_f64;
  adesc.elem_len = sizeof(double);
  adesc.rank = 2;
  adesc.dim[0].extent = 2;
  adesc.dim[0].sm = (ptrdiff_t)sizeof(double);
  adesc.dim[1].extent = 2;
  adesc.dim[1].sm = (ptrdiff_t)(2u * sizeof(double));

  ASSERT_EQ(FORTRAN_SERDE_OK,
            fortran_serde_json_parse_str("[[1,2],[3,4]]", 13u, &hj));
  ASSERT_EQ(FORTRAN_SERDE_OK, fortran_serde_cfi_array_from_json(hj, &adesc));
  ASSERT_EQ(4.0, out_f64[3]);
  ASSERT_EQ(FORTRAN_SERDE_OK, fortran_serde_json_free(hj));

  ASSERT_EQ(FORTRAN_SERDE_OK,
            fortran_serde_json_parse_str("[[1],[2]]", 9u, &hj));
  ASSERT_EQ(FORTRAN_SERDE_ERROR_COLUMN_MISMATCH,
            fortran_serde_cfi_array_from_json(hj, &adesc));
  ASSERT_EQ(FORTRAN_SERDE_OK, fortran_serde_json_free(hj));

  ASSERT_EQ(FORTRAN_SERDE_OK, fortran_serde_json_parse_str("[[1,2]]", 7u, &hj));
  ASSERT_EQ(FORTRAN_SERDE_ERROR_COLUMN_MISMATCH,
            fortran_serde_cfi_array_from_json(hj, &adesc));
  ASSERT_EQ(FORTRAN_SERDE_OK, fortran_serde_json_free(hj));

  ASSERT_EQ(FORTRAN_SERDE_OK,
            fortran_serde_json_parse_str("[[1,2,3],[4,5,6]]", 17u, &hj));
  ASSERT_EQ(FORTRAN_SERDE_ERROR_BUFFER_TOO_SMALL,
            fortran_serde_cfi_array_from_json(hj, &adesc));
  ASSERT_EQ(FORTRAN_SERDE_OK, fortran_serde_json_free(hj));

  /* 4. `fortran_serde_cfi_sql_insert_numeric` & `sql_query_vec_alloc` */
  ASSERT_EQ(FORTRAN_SERDE_OK, fortran_serde_sql_db_open(":memory:", 8u, &db));
  ASSERT_EQ(
      FORTRAN_SERDE_OK,
      fortran_serde_sql_exec(db, "CREATE TABLE t_num (a REAL, b REAL)", 35u));
  ASSERT_EQ(FORTRAN_SERDE_OK,
            fortran_serde_sql_exec(db, "CREATE TABLE t_vec (v INTEGER)", 30u));

  strcpy(jbuf, "INSERT INTO t_vec VALUES (?)");
  ASSERT_EQ(FORTRAN_SERDE_OK, init_cfi_char0(&sdesc, jbuf, strlen(jbuf)));

  ASSERT_EQ(FORTRAN_SERDE_ERROR_NULL_POINTER,
            fortran_serde_cfi_sql_insert_numeric(db, NULL, &adesc));
  ASSERT_EQ(FORTRAN_SERDE_ERROR_NULL_POINTER,
            fortran_serde_cfi_sql_insert_numeric(db, &sdesc, NULL));
  adesc.rank = 3;
  adesc.dim[2].extent = 1;
  adesc.dim[2].sm = (ptrdiff_t)sizeof(double);
  ASSERT_EQ(FORTRAN_SERDE_ERROR_DESCRIPTOR_RANK,
            fortran_serde_cfi_sql_insert_numeric(db, &sdesc, &adesc));
  adesc.rank = 1;
  adesc.elem_len = 2u;
  ASSERT_EQ(FORTRAN_SERDE_ERROR_DESCRIPTOR_TYPE,
            fortran_serde_cfi_sql_insert_numeric(db, &sdesc, &adesc));

  if (sizeof(size_t) > 4u) {
    adesc.elem_len = sizeof(double);
    adesc.rank = 2;
    adesc.dim[0].extent = (ptrdiff_t)(((size_t)-1) / 2u);
    adesc.dim[1].extent = 4;
    ASSERT_EQ(FORTRAN_SERDE_ERROR_OVERFLOW,
              fortran_serde_cfi_sql_insert_numeric(db, &sdesc, &adesc));
  }

  /* Zero-extent (`total == 0`), OOM, `i32` rank-1, and `double` rank-2 */
  adesc.base_addr = raw_i32;
  adesc.elem_len = sizeof(fortran_serde_i32_t);
  adesc.rank = 1;
  adesc.dim[0].extent = 0;
  adesc.dim[0].sm = (ptrdiff_t)sizeof(fortran_serde_i32_t);
  ASSERT_EQ(FORTRAN_SERDE_OK,
            fortran_serde_cfi_sql_insert_numeric(db, &sdesc, &adesc));

  adesc.dim[0].extent = 4;
  ASSERT_EQ(FORTRAN_SERDE_OK, fortran_serde_fault_inject_after(1));
  ASSERT_EQ(FORTRAN_SERDE_ERROR_MEMORY,
            fortran_serde_cfi_sql_insert_numeric(db, &sdesc, &adesc));
  ASSERT_EQ(FORTRAN_SERDE_OK, fortran_serde_alloc_reset());

  /* Insert 70 integers (18 batches * 4 = 72) to trigger `cap = 64u` doubling!
   */
  for (r = 0; r < 18; r++) {
    ASSERT_EQ(FORTRAN_SERDE_OK,
              fortran_serde_cfi_sql_insert_numeric(db, &sdesc, &adesc));
  }

  strcpy(jbuf, "INSERT INTO t_num VALUES (?, ?)");
  ASSERT_EQ(FORTRAN_SERDE_OK, init_cfi_char0(&sdesc, jbuf, strlen(jbuf)));
  adesc.base_addr = mat2d;
  adesc.elem_len = sizeof(double);
  adesc.rank = 2;
  adesc.dim[0].extent = 2;
  adesc.dim[0].sm = (ptrdiff_t)sizeof(double);
  adesc.dim[1].extent = 2;
  adesc.dim[1].sm = (ptrdiff_t)(2u * sizeof(double));
  ASSERT_EQ(FORTRAN_SERDE_OK,
            fortran_serde_cfi_sql_insert_numeric(db, &sdesc, &adesc));

  /* `fortran_serde_cfi_sql_query_vec_alloc` guards, OOM, >64 growth, realloc */
  strcpy(jbuf, "SELECT v FROM t_vec");
  ASSERT_EQ(FORTRAN_SERDE_OK, init_cfi_char0(&sdesc, jbuf, strlen(jbuf)));
  ASSERT_EQ(FORTRAN_SERDE_ERROR_NULL_POINTER,
            fortran_serde_cfi_sql_query_vec_alloc(db, NULL, &alloc_desc, &cnt));
  ASSERT_EQ(FORTRAN_SERDE_ERROR_NULL_POINTER,
            fortran_serde_cfi_sql_query_vec_alloc(db, &sdesc, NULL, &cnt));
  ASSERT_EQ(FORTRAN_SERDE_OK, init_cfi_alloc1d(&alloc_desc, sizeof(double)));
  alloc_desc.rank = 2;
  ASSERT_EQ(
      FORTRAN_SERDE_ERROR_DESCRIPTOR_RANK,
      fortran_serde_cfi_sql_query_vec_alloc(db, &sdesc, &alloc_desc, &cnt));
  alloc_desc.rank = 1;
  alloc_desc.elem_len = 2u;
  ASSERT_EQ(
      FORTRAN_SERDE_ERROR_DESCRIPTOR_TYPE,
      fortran_serde_cfi_sql_query_vec_alloc(db, &sdesc, &alloc_desc, &cnt));

  ASSERT_EQ(FORTRAN_SERDE_OK,
            init_cfi_alloc1d(&alloc_desc, sizeof(fortran_serde_i32_t)));
  ASSERT_EQ(FORTRAN_SERDE_OK, fortran_serde_fault_inject_after(1));
  ASSERT_EQ(FORTRAN_SERDE_ERROR_MEMORY, fortran_serde_cfi_sql_query_vec_alloc(
                                            db, &sdesc, &alloc_desc, &cnt));
  ASSERT_EQ(FORTRAN_SERDE_OK, fortran_serde_alloc_reset());

  /* Non-allocatable descriptor hits `fs_cfi_alloc_1d` error after query */
  alloc_desc.attribute = FORTRAN_SERDE_CFI_ATTR_OTHER;
  ASSERT_EQ(
      FORTRAN_SERDE_ERROR_DESCRIPTOR_TYPE,
      fortran_serde_cfi_sql_query_vec_alloc(db, &sdesc, &alloc_desc, &cnt));
  alloc_desc.attribute = FORTRAN_SERDE_CFI_ATTR_ALLOCATABLE;

  /* Query 72 rows into `i32` allocatable, then re-query into ALREADY allocated
   * `double` descriptor (`CFI_deallocate` path!) and 0-row query (`out_count ==
   * NULL`) */
  ASSERT_EQ(FORTRAN_SERDE_OK, fortran_serde_cfi_sql_query_vec_alloc(
                                  db, &sdesc, &alloc_desc, &cnt));
  ASSERT_EQ(72, cnt);
  ASSERT_EQ(FORTRAN_SERDE_OK, fortran_serde_cfi_sql_query_vec_alloc(
                                  db, &sdesc, &alloc_desc, NULL));
  ASSERT_EQ(FORTRAN_SERDE_OK, free_cfi_alloc_desc(&alloc_desc));

  strcpy(jbuf, "SELECT a FROM t_num WHERE 1=0");
  ASSERT_EQ(FORTRAN_SERDE_OK, init_cfi_char0(&sdesc, jbuf, strlen(jbuf)));
  ASSERT_EQ(FORTRAN_SERDE_OK, init_cfi_alloc1d(&alloc_desc, sizeof(double)));
  ASSERT_EQ(FORTRAN_SERDE_OK, fortran_serde_cfi_sql_query_vec_alloc(
                                  db, &sdesc, &alloc_desc, NULL));
  ASSERT_EQ(FORTRAN_SERDE_OK, free_cfi_alloc_desc(&alloc_desc));

  strcpy(jbuf, "SELECT bad_col FROM t_num");
  ASSERT_EQ(FORTRAN_SERDE_OK, init_cfi_char0(&sdesc, jbuf, strlen(jbuf)));
  ASSERT_NEQ(FORTRAN_SERDE_OK, fortran_serde_cfi_sql_query_vec_alloc(
                                   db, &sdesc, &alloc_desc, &cnt));

  /* 5. `fortran_serde_cfi_sql_insert_structs` & `hydrate_structs_alloc` */
  ASSERT_EQ(FORTRAN_SERDE_OK,
            fortran_serde_struct_create(
                "cfi_pods", 8u, (fortran_serde_u32_t)sizeof(cfi_row_pod_t),
                FORTRAN_SERDE_CASE_SNAKECASE, 0, &hmeta));
  ASSERT_EQ(FORTRAN_SERDE_OK,
            fortran_serde_struct_add_field(
                hmeta, "id", 2u, FORTRAN_SERDE_FKIND_I32,
                (fortran_serde_u32_t)offsetof(cfi_row_pod_t, id), 4u, 1,
                &fidx));
  ASSERT_EQ(FORTRAN_SERDE_OK, fortran_serde_struct_field_set_sql(
                                  hmeta, fidx, 1, 0, NULL, 0u, NULL, 0u));
  ASSERT_EQ(FORTRAN_SERDE_OK,
            fortran_serde_struct_add_field(
                hmeta, "val", 3u, FORTRAN_SERDE_FKIND_F64,
                (fortran_serde_u32_t)offsetof(cfi_row_pod_t, val), 8u, 1,
                &fidx));
  ASSERT_EQ(
      FORTRAN_SERDE_OK,
      fortran_serde_sql_exec(
          db, "CREATE TABLE cfi_pods (id INTEGER PRIMARY KEY, val REAL)", 56u));

  ASSERT_EQ(FORTRAN_SERDE_ERROR_NULL_POINTER,
            fortran_serde_cfi_sql_insert_structs(
                db, FORTRAN_SERDE_DIALECT_SQLITE, 1, hmeta, NULL));

  memset(strided_pods, 0, sizeof(strided_pods));
  for (r = 0; r < 4; r++) {
    strided_pods[r].id = r + 1;
    strided_pods[r].val = (double)(r + 1) * 1.5;
  }
  /* Strided slice (`is_contig == 0`) + OOM fault on `pack_raw` */
  memset(&adesc, 0, sizeof(adesc));
  adesc.base_addr = strided_pods;
  adesc.elem_len = sizeof(cfi_row_pod_t);
  adesc.rank = 1;
  adesc.dim[0].extent = 2;
  adesc.dim[0].sm = (ptrdiff_t)(2u * sizeof(cfi_row_pod_t));
  ASSERT_EQ(FORTRAN_SERDE_OK, fortran_serde_fault_inject_after(1));
  ASSERT_EQ(FORTRAN_SERDE_ERROR_MEMORY,
            fortran_serde_cfi_sql_insert_structs(
                db, FORTRAN_SERDE_DIALECT_SQLITE, 1, hmeta, &adesc));
  ASSERT_EQ(FORTRAN_SERDE_OK, fortran_serde_alloc_reset());
  ASSERT_EQ(FORTRAN_SERDE_OK,
            fortran_serde_cfi_sql_insert_structs(
                db, FORTRAN_SERDE_DIALECT_SQLITE, 1, hmeta, &adesc));

  /* Contiguous insert of 36 structs (`is_contig == 1`, > 32 to trigger `cap =
   * 32u` doubling in `hydrate_structs_alloc`!) */
  {
    cfi_row_pod_t bulk[36];
    for (r = 0; r < 36; r++) {
      bulk[r].id = 100 + r;
      bulk[r].val = (double)r;
    }
    adesc.base_addr = bulk;
    adesc.dim[0].extent = 36;
    adesc.dim[0].sm = (ptrdiff_t)sizeof(cfi_row_pod_t);
    ASSERT_EQ(FORTRAN_SERDE_OK,
              fortran_serde_cfi_sql_insert_structs(
                  db, FORTRAN_SERDE_DIALECT_SQLITE, 1, hmeta, &adesc));
  }

  /* `fortran_serde_cfi_hydrate_structs_alloc`: guards, JSON mode, SQL mode */
  ASSERT_EQ(FORTRAN_SERDE_ERROR_NULL_POINTER,
            fortran_serde_cfi_hydrate_structs_alloc(db, &sdesc, 0, hmeta, NULL,
                                                    &cnt));
  ASSERT_EQ(FORTRAN_SERDE_OK,
            init_cfi_alloc1d(&alloc_desc, sizeof(cfi_row_pod_t)));
  alloc_desc.rank = 2;
  ASSERT_EQ(FORTRAN_SERDE_ERROR_DESCRIPTOR_RANK,
            fortran_serde_cfi_hydrate_structs_alloc(db, &sdesc, 0, hmeta,
                                                    &alloc_desc, &cnt));
  alloc_desc.rank = 1;
  ASSERT_EQ(FORTRAN_SERDE_ERROR_INVALID_HANDLE,
            fortran_serde_cfi_hydrate_structs_alloc(db, &sdesc, 0, 0,
                                                    &alloc_desc, &cnt));
  alloc_desc.elem_len = 0u;
  ASSERT_EQ(FORTRAN_SERDE_ERROR_DESCRIPTOR_TYPE,
            fortran_serde_cfi_hydrate_structs_alloc(db, &sdesc, 0, hmeta,
                                                    &alloc_desc, &cnt));
  alloc_desc.elem_len = 4u;
  ASSERT_EQ(FORTRAN_SERDE_ERROR_DESCRIPTOR_TYPE,
            fortran_serde_cfi_hydrate_structs_alloc(db, &sdesc, 0, hmeta,
                                                    &alloc_desc, &cnt));

  /* Slot-bound `smeta->byte_size == 0` branch on `elem_len` check */
  ASSERT_EQ(FORTRAN_SERDE_OK,
            fortran_serde_struct_create("slot_m", 6u, 0u,
                                        FORTRAN_SERDE_CASE_SNAKECASE, 0,
                                        &hslot_meta));
  alloc_desc.elem_len = sizeof(cfi_row_pod_t);
  ASSERT_EQ(FORTRAN_SERDE_ERROR_INVALID_HANDLE,
            fortran_serde_cfi_hydrate_structs_alloc(NULL, NULL, 0, hslot_meta,
                                                    &alloc_desc, &cnt));

  /* JSON mode (`db_ptr == NULL`): invalid harr, non-allocatable, `out_count ==
   * NULL` & `!= NULL` */
  ASSERT_EQ(FORTRAN_SERDE_OK,
            fortran_serde_json_parse_str("[{\"id\":7,\"val\":8.5}]", 20u, &hj));
  alloc_desc.attribute = FORTRAN_SERDE_CFI_ATTR_OTHER;
  ASSERT_EQ(FORTRAN_SERDE_ERROR_DESCRIPTOR_TYPE,
            fortran_serde_cfi_hydrate_structs_alloc(NULL, NULL, hj, hmeta,
                                                    &alloc_desc, &cnt));
  alloc_desc.attribute = FORTRAN_SERDE_CFI_ATTR_ALLOCATABLE;
  ASSERT_EQ(FORTRAN_SERDE_OK, fortran_serde_cfi_hydrate_structs_alloc(
                                  NULL, NULL, hj, hmeta, &alloc_desc, NULL));
  ASSERT_EQ(FORTRAN_SERDE_OK, fortran_serde_cfi_hydrate_structs_alloc(
                                  NULL, NULL, hj, hmeta, &alloc_desc, &cnt));
  ASSERT_EQ(1, cnt);
  ASSERT_EQ(7, ((const cfi_row_pod_t *)alloc_desc.base_addr)[0].id);
  ASSERT_EQ(FORTRAN_SERDE_OK, free_cfi_alloc_desc(&alloc_desc));
  ASSERT_EQ(FORTRAN_SERDE_OK, fortran_serde_json_free(hj));

  /* SQL mode (`db_ptr != NULL`): NULL sql_desc, OOM, bad SQL, non-allocatable,
   * 0-row (`out_count == NULL`), and 38-row (`cap = 32u` doubling!) */
  ASSERT_EQ(FORTRAN_SERDE_ERROR_NULL_POINTER,
            fortran_serde_cfi_hydrate_structs_alloc(db, NULL, 0, hmeta,
                                                    &alloc_desc, &cnt));
  strcpy(jbuf, "SELECT * FROM cfi_pods");
  ASSERT_EQ(FORTRAN_SERDE_OK, init_cfi_char0(&sdesc, jbuf, strlen(jbuf)));
  ASSERT_EQ(FORTRAN_SERDE_OK, fortran_serde_fault_inject_after(1));
  ASSERT_EQ(FORTRAN_SERDE_ERROR_MEMORY,
            fortran_serde_cfi_hydrate_structs_alloc(db, &sdesc, 0, hmeta,
                                                    &alloc_desc, &cnt));
  ASSERT_EQ(FORTRAN_SERDE_OK, fortran_serde_alloc_reset());

  alloc_desc.attribute = FORTRAN_SERDE_CFI_ATTR_OTHER;
  ASSERT_EQ(FORTRAN_SERDE_ERROR_DESCRIPTOR_TYPE,
            fortran_serde_cfi_hydrate_structs_alloc(db, &sdesc, 0, hmeta,
                                                    &alloc_desc, &cnt));
  alloc_desc.attribute = FORTRAN_SERDE_CFI_ATTR_ALLOCATABLE;

  ASSERT_EQ(FORTRAN_SERDE_OK, fortran_serde_cfi_hydrate_structs_alloc(
                                  db, &sdesc, 0, hmeta, &alloc_desc, &cnt));
  ASSERT_EQ(38, cnt);
  ASSERT_EQ(FORTRAN_SERDE_OK, free_cfi_alloc_desc(&alloc_desc));

  strcpy(jbuf, "SELECT * FROM cfi_pods WHERE 1=0");
  ASSERT_EQ(FORTRAN_SERDE_OK, init_cfi_char0(&sdesc, jbuf, strlen(jbuf)));
  ASSERT_EQ(FORTRAN_SERDE_OK, fortran_serde_cfi_hydrate_structs_alloc(
                                  db, &sdesc, 0, hmeta, &alloc_desc, NULL));
  ASSERT_EQ(FORTRAN_SERDE_OK, free_cfi_alloc_desc(&alloc_desc));

  strcpy(jbuf, "SELECT bad_col FROM cfi_pods");
  ASSERT_EQ(FORTRAN_SERDE_OK, init_cfi_char0(&sdesc, jbuf, strlen(jbuf)));
  ASSERT_NEQ(FORTRAN_SERDE_OK, fortran_serde_cfi_hydrate_structs_alloc(
                                   db, &sdesc, 0, hmeta, &alloc_desc, &cnt));

  ASSERT_EQ(FORTRAN_SERDE_OK, fortran_serde_sql_db_close(db));
  ASSERT_EQ(FORTRAN_SERDE_OK, fortran_serde_handles_reset_all());
  ASSERT_EQ(FORTRAN_SERDE_OK, fortran_serde_struct_registry_clear());
  PASS();
}

/**
 * @brief Registers all Tier-1, Tier-2, Tier-3, and Tier-5 bridge unit tests.
 */
SUITE(legacy_f77_cfi_suite) {
  RUN_TEST(test_all_symbol_triplets);
  RUN_TEST(test_all_parameter_null_guards);
  RUN_TEST(test_ifsrdf_and_ifsrdb_all_branches);
  RUN_TEST(test_legacy_subroutines_all_branches);
  RUN_TEST(test_f77_and_f90_all_branches);
  RUN_TEST(test_cfi_c89_bridge_all_branches);
}

/**
 * @brief Emits Greatest test runner global state definitions.
 */
GREATEST_MAIN_DEFS();

/**
 * @brief Entry point executing the Legacy, F77, F90, and CFI test suite.
 *
 * @param[in] argc Command-line argument count.
 * @param[in] argv Command-line argument vector.
 * @return Process exit status (`0` on success).
 */
int main(int argc, char **argv) {
  GREATEST_MAIN_BEGIN();
  RUN_SUITE(legacy_f77_cfi_suite);
  GREATEST_MAIN_END();
}
