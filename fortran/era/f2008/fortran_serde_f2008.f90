!> @file fortran_serde_f2008.f90
!> @module fortran_serde_f2008
!> @brief ISO/IEC 1539-1:2010 Fortran 2008 MODULE interface (`-std=f2008`) with
!> `SUBMODULE` implementation split, `ISO_FORTRAN_ENV` fixed-width kinds
!> (`INT8`..`INT64`, `REAL32`, `REAL64`), and `CONTIGUOUS` zero-copy 2D
!> column-major submatrices (`ld_rows >= n_rows`) & `TYPE, BIND(C)` struct
!> arrays <-> JSON and SQL.
MODULE fortran_serde_f2008
  USE, INTRINSIC :: ISO_C_BINDING
  USE, INTRINSIC :: ISO_FORTRAN_ENV, ONLY: INT8, INT16, INT32, INT64, &
      REAL32, REAL64
  USE fortran_serde_f2003
  IMPLICIT NONE
  PUBLIC

  INTERFACE
    !> @brief Zero-copy serializes an active `n_rows x n_cols` submatrix inside
    !> a `CONTIGUOUS` column-major `REAL(REAL64)` matrix (`SIZE(mat,1) >= n_rows`)
    !> into a 2D `fserde_json` array.
    !> @param mat `CONTIGUOUS` 2D `REAL(REAL64)` buffer.
    !> @param n_rows Active row count (`<= SIZE(mat, 1)`).
    !> @param n_cols Active column count (`<= SIZE(mat, 2)`).
    !> @param order Wire ordering (`fortran_serde_order_col_major` or `row_major`).
    !> @param out_jmat Receives 2D `fserde_json` array handle.
    !> @return `fortran_serde_ok` or error code.
    MODULE FUNCTION fserde2008_mat_to_json(mat, n_rows, n_cols, order, &
        out_jmat) RESULT(rc)
      REAL(REAL64), DIMENSION(:, :), CONTIGUOUS, TARGET, INTENT(IN) :: mat
      INTEGER(INT32), INTENT(IN) :: n_rows
      INTEGER(INT32), INTENT(IN) :: n_cols
      INTEGER(C_INT32_T), INTENT(IN) :: order
      TYPE(fserde_json), INTENT(INOUT) :: out_jmat
      INTEGER(C_INT32_T) :: rc
    END FUNCTION fserde2008_mat_to_json

    !> @brief Zero-copy hydrates a `CONTIGUOUS` column-major `REAL(REAL64)`
    !> submatrix from a 2D `fserde_json` array.
    !> @param jmat Source 2D `fserde_json` array handle.
    !> @param order Wire ordering (`col_major` or `row_major`).
    !> @param out_mat `CONTIGUOUS` destination 2D `REAL(REAL64)` buffer.
    !> @param out_rows Receives hydrated row count.
    !> @param out_cols Receives hydrated column count.
    !> @return `fortran_serde_ok` or error code.
    MODULE FUNCTION fserde2008_mat_from_json(jmat, order, out_mat, out_rows, &
        out_cols) RESULT(rc)
      TYPE(fserde_json), INTENT(IN) :: jmat
      INTEGER(C_INT32_T), INTENT(IN) :: order
      REAL(REAL64), DIMENSION(:, :), CONTIGUOUS, TARGET, INTENT(INOUT) :: &
          out_mat
      INTEGER(INT32), INTENT(OUT) :: out_rows
      INTEGER(INT32), INTENT(OUT) :: out_cols
      INTEGER(C_INT32_T) :: rc
    END FUNCTION fserde2008_mat_from_json

    !> @brief Zero-copy persists an active `n_rows x n_cols` submatrix inside a
    !> `CONTIGUOUS` column-major `REAL(REAL64)` matrix (`SIZE(mat,1) >= n_rows`)
    !> into `sess`.
    !> @param sess Active `fserde_sql_session`.
    !> @param sql_ins Parameterized `INSERT` SQL.
    !> @param mat `CONTIGUOUS` 2D `REAL(REAL64)` buffer.
    !> @param n_rows Active row count (`<= SIZE(mat, 1)`).
    !> @param n_cols Active column count (`<= SIZE(mat, 2)`).
    !> @return `fortran_serde_ok` or error code.
    MODULE FUNCTION fserde2008_sql_insert_mat(sess, sql_ins, mat, n_rows, &
        n_cols) RESULT(rc)
      TYPE(fserde_sql_session), INTENT(IN) :: sess
      CHARACTER(LEN=*), INTENT(IN) :: sql_ins
      REAL(REAL64), DIMENSION(:, :), CONTIGUOUS, TARGET, INTENT(IN) :: mat
      INTEGER(INT32), INTENT(IN) :: n_rows
      INTEGER(INT32), INTENT(IN) :: n_cols
      INTEGER(C_INT32_T) :: rc
    END FUNCTION fserde2008_sql_insert_mat

    !> @brief Zero-copy hydrates a `CONTIGUOUS` column-major `REAL(REAL64)`
    !> submatrix (`ld_rows = SIZE(out_mat,1) >= max_rows`) from `sql_sel`.
    !> @param sess Active `fserde_sql_session`.
    !> @param sql_sel Multi-column `SELECT` SQL.
    !> @param out_mat `CONTIGUOUS` destination 2D `REAL(REAL64)` buffer.
    !> @param max_rows Maximum rows to hydrate (`<= SIZE(out_mat, 1)`).
    !> @param n_cols Expected column count (`<= SIZE(out_mat, 2)`).
    !> @param out_rows Receives hydrated row count.
    !> @return `fortran_serde_ok` or error code.
    MODULE FUNCTION fserde2008_sql_query_mat(sess, sql_sel, out_mat, &
        max_rows, n_cols, out_rows) RESULT(rc)
      TYPE(fserde_sql_session), INTENT(IN) :: sess
      CHARACTER(LEN=*), INTENT(IN) :: sql_sel
      REAL(REAL64), DIMENSION(:, :), CONTIGUOUS, TARGET, INTENT(INOUT) :: &
          out_mat
      INTEGER(INT32), INTENT(IN) :: max_rows
      INTEGER(INT32), INTENT(IN) :: n_cols
      INTEGER(INT32), INTENT(OUT) :: out_rows
      INTEGER(C_INT32_T) :: rc
    END FUNCTION fserde2008_sql_query_mat

    !> @brief Zero-copy serializes a `CONTIGUOUS` 1D `REAL(REAL64)` vector into
    !> `out_jarr`.
    !> @param vec `CONTIGUOUS` 1D `REAL(REAL64)` vector.
    !> @param out_jarr Receives `fserde_json` array.
    !> @return `fortran_serde_ok` or error code.
    MODULE FUNCTION fserde2008_vec_to_json(vec, out_jarr) RESULT(rc)
      REAL(REAL64), DIMENSION(:), CONTIGUOUS, TARGET, INTENT(IN) :: vec
      TYPE(fserde_json), INTENT(INOUT) :: out_jarr
      INTEGER(C_INT32_T) :: rc
    END FUNCTION fserde2008_vec_to_json

    !> @brief Zero-copy hydrates a `CONTIGUOUS` 1D `REAL(REAL64)` vector from
    !> `jarr`.
    !> @param jarr Source `fserde_json` array.
    !> @param out_vec `CONTIGUOUS` destination 1D `REAL(REAL64)` vector.
    !> @param out_count Receives hydrated element count.
    !> @return `fortran_serde_ok` or error code.
    MODULE FUNCTION fserde2008_vec_from_json(jarr, out_vec, out_count) &
        RESULT(rc)
      TYPE(fserde_json), INTENT(IN) :: jarr
      REAL(REAL64), DIMENSION(:), CONTIGUOUS, TARGET, INTENT(INOUT) :: out_vec
      INTEGER(INT32), INTENT(OUT) :: out_count
      INTEGER(C_INT32_T) :: rc
    END FUNCTION fserde2008_vec_from_json

    !> @brief Zero-copy vectorized `CONTIGUOUS` enum `INTEGER(INT32)(:)` ->
    !> `CONTIGUOUS` `CHARACTER(LEN=*)(:)` conversion.
    !> @param emeta Active `fserde_enum_meta`.
    !> @param codes `CONTIGUOUS` 1D `INTEGER(INT32)` enum array.
    !> @param out_strs `CONTIGUOUS` 1D `CHARACTER(LEN=*)` output array.
    !> @return `fortran_serde_ok` or error code.
    MODULE FUNCTION fserde2008_enum_vec_to_str(emeta, codes, out_strs) &
        RESULT(rc)
      TYPE(fserde_enum_meta), INTENT(IN) :: emeta
      INTEGER(INT32), DIMENSION(:), CONTIGUOUS, TARGET, INTENT(IN) :: codes
      CHARACTER(LEN=*), DIMENSION(:), CONTIGUOUS, TARGET, INTENT(OUT) :: &
          out_strs
      INTEGER(C_INT32_T) :: rc
    END FUNCTION fserde2008_enum_vec_to_str

    !> @brief Zero-copy vectorized `CONTIGUOUS` `CHARACTER(LEN=*)(:)` ->
    !> `CONTIGUOUS` enum `INTEGER(INT32)(:)` conversion.
    !> @param emeta Active `fserde_enum_meta`.
    !> @param strs `CONTIGUOUS` 1D `CHARACTER(LEN=*)` input array.
    !> @param out_codes `CONTIGUOUS` 1D `INTEGER(INT32)` output enum array.
    !> @return `fortran_serde_ok` or error code.
    MODULE FUNCTION fserde2008_enum_vec_from_str(emeta, strs, out_codes) &
        RESULT(rc)
      TYPE(fserde_enum_meta), INTENT(IN) :: emeta
      CHARACTER(LEN=*), DIMENSION(:), CONTIGUOUS, TARGET, INTENT(IN) :: strs
      INTEGER(INT32), DIMENSION(:), CONTIGUOUS, TARGET, INTENT(OUT) :: &
          out_codes
      INTEGER(C_INT32_T) :: rc
    END FUNCTION fserde2008_enum_vec_from_str
  END INTERFACE

END MODULE fortran_serde_f2008
