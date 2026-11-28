!> @file fortran_serde_f2008_smod.f90
!> @module fortran_serde_f2008_smod
!> @brief ISO/IEC 1539-1:2010 Fortran 2008 `SUBMODULE` implementing zero-copy
!> `CONTIGUOUS` matrix, vector, and enum-array JSON/SQL procedures declared in
!> `fortran_serde_f2008`.
SUBMODULE (fortran_serde_f2008) fortran_serde_f2008_smod
  IMPLICIT NONE

CONTAINS

  !> @brief Implements `fserde2008_mat_to_json`.
  !> @param[in] mat `CONTIGUOUS` 2D `REAL(REAL64)` buffer.
  !> @param[in] n_rows Active row count (`<= SIZE(mat, 1)`).
  !> @param[in] n_cols Active column count (`<= SIZE(mat, 2)`).
  !> @param[in] order Wire ordering (`fortran_serde_order_col_major` or `row_major`).
  !> @param[inout] out_jmat Receives 2D `fserde_json` array handle.
  !> @return `fortran_serde_ok` or error code.
  MODULE PROCEDURE fserde2008_mat_to_json
    INTEGER(C_INT32_T) :: ldr, rel_rc
    ldr = INT(SIZE(mat, 1), KIND=C_INT32_T)
    IF (n_rows < 0_INT32 .OR. n_cols < 0_INT32 .OR. n_rows > ldr .OR. &
        n_cols > INT(SIZE(mat, 2), KIND=INT32)) THEN
      rc = fortran_serde_error_invalid_argument
      RETURN
    END IF
    rel_rc = out_jmat%release()
    rc = fortran_serde_json_from_matrix_f64(C_LOC(mat(1, 1)), ldr, n_rows, &
        n_cols, order, out_jmat%handle)
    rc = fortran_serde_error_keep(rc, rel_rc)
  END PROCEDURE fserde2008_mat_to_json

  !> @brief Implements `fserde2008_mat_from_json`.
  !> @param[in] jmat Source 2D `fserde_json` array handle.
  !> @param[in] order Wire ordering (`col_major` or `row_major`).
  !> @param[inout] out_mat `CONTIGUOUS` destination 2D `REAL(REAL64)` buffer.
  !> @param[out] out_rows Receives hydrated row count.
  !> @param[out] out_cols Receives hydrated column count.
  !> @return `fortran_serde_ok` or error code.
  MODULE PROCEDURE fserde2008_mat_from_json
    INTEGER(C_INT32_T) :: ldr, max_c
    ldr = INT(SIZE(out_mat, 1), KIND=C_INT32_T)
    max_c = INT(SIZE(out_mat, 2), KIND=C_INT32_T)
    rc = fortran_serde_json_to_matrix_f64(jmat%handle, order, &
        C_LOC(out_mat(1, 1)), ldr, ldr, max_c, out_rows, out_cols)
  END PROCEDURE fserde2008_mat_from_json

  !> @brief Implements `fserde2008_sql_insert_mat`.
  !> @param[in] sess Active `fserde_sql_session`.
  !> @param[in] sql_ins Parameterized `INSERT` SQL.
  !> @param[in] mat `CONTIGUOUS` 2D `REAL(REAL64)` buffer.
  !> @param[in] n_rows Active row count (`<= SIZE(mat, 1)`).
  !> @param[in] n_cols Active column count (`<= SIZE(mat, 2)`).
  !> @return `fortran_serde_ok` or error code.
  MODULE PROCEDURE fserde2008_sql_insert_mat
    INTEGER(C_INT32_T) :: ldr, dummy_rows
    ldr = INT(SIZE(mat, 1), KIND=C_INT32_T)
    IF (n_rows < 0_INT32 .OR. n_cols < 1_INT32 .OR. n_rows > ldr .OR. &
        n_cols > INT(SIZE(mat, 2), KIND=INT32)) THEN
      rc = fortran_serde_error_invalid_argument
      RETURN
    END IF
    dummy_rows = 0_C_INT32_T
    rc = fortran_serde_sql_matrix_f64(sess%db_ptr, 1_C_INT32_T, sql_ins, &
        INT(LEN(sql_ins), C_INT32_T), C_LOC(mat(1, 1)), ldr, n_rows, n_cols, &
        dummy_rows)
  END PROCEDURE fserde2008_sql_insert_mat

  !> @brief Implements `fserde2008_sql_query_mat`.
  !> @param[in] sess Active `fserde_sql_session`.
  !> @param[in] sql_sel Multi-column `SELECT` SQL.
  !> @param[inout] out_mat `CONTIGUOUS` destination 2D `REAL(REAL64)` buffer.
  !> @param[in] max_rows Maximum rows to hydrate (`<= SIZE(out_mat, 1)`).
  !> @param[in] n_cols Expected column count (`<= SIZE(out_mat, 2)`).
  !> @param[out] out_rows Receives hydrated row count.
  !> @return `fortran_serde_ok` or error code.
  MODULE PROCEDURE fserde2008_sql_query_mat
    INTEGER(C_INT32_T) :: ldr
    ldr = INT(SIZE(out_mat, 1), KIND=C_INT32_T)
    IF (max_rows < 0_INT32 .OR. n_cols < 1_INT32 .OR. max_rows > ldr .OR. &
        n_cols > INT(SIZE(out_mat, 2), KIND=INT32)) THEN
      out_rows = 0_INT32
      rc = fortran_serde_error_invalid_argument
      RETURN
    END IF
    rc = fortran_serde_sql_matrix_f64(sess%db_ptr, 0_C_INT32_T, sql_sel, &
        INT(LEN(sql_sel), C_INT32_T), C_LOC(out_mat(1, 1)), ldr, max_rows, &
        n_cols, out_rows)
  END PROCEDURE fserde2008_sql_query_mat

  !> @brief Implements `fserde2008_vec_to_json`.
  !> @param[in] vec `CONTIGUOUS` 1D `REAL(REAL64)` vector.
  !> @param[inout] out_jarr Receives `fserde_json` array.
  !> @return `fortran_serde_ok` or error code.
  MODULE PROCEDURE fserde2008_vec_to_json
    TYPE(C_PTR) :: vptr
    INTEGER(C_INT32_T) :: n, rel_rc
    n = INT(SIZE(vec), KIND=C_INT32_T)
    IF (n > 0_C_INT32_T) THEN
      vptr = C_LOC(vec(1))
    ELSE
      vptr = C_NULL_PTR
    END IF
    rel_rc = out_jarr%release()
    rc = fortran_serde_json_from_vec_f64(vptr, n, out_jarr%handle)
    rc = fortran_serde_error_keep(rc, rel_rc)
  END PROCEDURE fserde2008_vec_to_json

  !> @brief Implements `fserde2008_vec_from_json`.
  !> @param[in] jarr Source `fserde_json` array.
  !> @param[inout] out_vec `CONTIGUOUS` destination 1D `REAL(REAL64)` vector.
  !> @param[out] out_count Receives hydrated element count.
  !> @return `fortran_serde_ok` or error code.
  MODULE PROCEDURE fserde2008_vec_from_json
    TYPE(C_PTR) :: vptr
    INTEGER(C_INT32_T) :: cap
    cap = INT(SIZE(out_vec), KIND=C_INT32_T)
    IF (cap > 0_C_INT32_T) THEN
      vptr = C_LOC(out_vec(1))
    ELSE
      vptr = C_NULL_PTR
    END IF
    rc = fortran_serde_json_to_vec_f64(jarr%handle, vptr, cap, out_count)
  END PROCEDURE fserde2008_vec_from_json

  !> @brief Implements `fserde2008_enum_vec_to_str`.
  !> @param[in] emeta Active `fserde_enum_meta`.
  !> @param[in] codes `CONTIGUOUS` 1D `INTEGER(INT32)` enum array.
  !> @param[out] out_strs `CONTIGUOUS` 1D `CHARACTER(LEN=*)` output array.
  !> @return `fortran_serde_ok` or error code.
  MODULE PROCEDURE fserde2008_enum_vec_to_str
    INTEGER(C_INT32_T) :: n, stride
    n = INT(MIN(SIZE(codes), SIZE(out_strs)), KIND=C_INT32_T)
    IF (n <= 0_C_INT32_T) THEN
      rc = fortran_serde_ok
      RETURN
    END IF
    stride = INT(LEN(out_strs(1)), KIND=C_INT32_T)
    rc = fortran_serde_enum_vec_to_str_arr(emeta%handle, C_LOC(codes(1)), n, &
        out_strs(1), stride)
  END PROCEDURE fserde2008_enum_vec_to_str

  !> @brief Implements `fserde2008_enum_vec_from_str`.
  !> @param[in] emeta Active `fserde_enum_meta`.
  !> @param[in] strs `CONTIGUOUS` 1D `CHARACTER(LEN=*)` input array.
  !> @param[out] out_codes `CONTIGUOUS` 1D `INTEGER(INT32)` output enum array.
  !> @return `fortran_serde_ok` or error code.
  MODULE PROCEDURE fserde2008_enum_vec_from_str
    INTEGER(C_INT32_T) :: n, stride
    n = INT(MIN(SIZE(strs), SIZE(out_codes)), KIND=C_INT32_T)
    IF (n <= 0_C_INT32_T) THEN
      rc = fortran_serde_ok
      RETURN
    END IF
    stride = INT(LEN(strs(1)), KIND=C_INT32_T)
    rc = fortran_serde_enum_vec_from_str_arr(emeta%handle, strs(1), stride, &
        n, C_LOC(out_codes(1)))
  END PROCEDURE fserde2008_enum_vec_from_str

END SUBMODULE fortran_serde_f2008_smod
