!> @file fortran_serde_f2008_smod.f90
!> @module fortran_serde_f2008_smod
!> @brief ISO/IEC 1539-1:2010 Fortran 2008 `SUBMODULE` implementing zero-copy
!> `CONTIGUOUS` matrix, vector, and enum-array JSON/SQL procedures declared in
!> `fortran_serde_f2008`.
SUBMODULE (fortran_serde_f2008) fortran_serde_f2008_smod
  IMPLICIT NONE

CONTAINS

  !> @brief Implements `fserde2008_mat_to_json`.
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
  MODULE PROCEDURE fserde2008_mat_from_json
    INTEGER(C_INT32_T) :: ldr, max_c
    ldr = INT(SIZE(out_mat, 1), KIND=C_INT32_T)
    max_c = INT(SIZE(out_mat, 2), KIND=C_INT32_T)
    rc = fortran_serde_json_to_matrix_f64(jmat%handle, order, &
        C_LOC(out_mat(1, 1)), ldr, ldr, max_c, out_rows, out_cols)
  END PROCEDURE fserde2008_mat_from_json

  !> @brief Implements `fserde2008_sql_insert_mat`.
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
