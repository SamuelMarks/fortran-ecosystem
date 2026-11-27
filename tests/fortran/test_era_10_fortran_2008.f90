!> @file test_era_10_fortran_2008.f90
!> @brief End-to-end Fortran 2008 (ISO/IEC 1539-1:2010) test suite exercising
!> `SUBMODULE` procedures, `CONTIGUOUS` zero-copy 2D column-major submatrices
!> (`ld_rows > n_rows`), 1D vectors, batch enum<->string arrays, `INT64` SQL
!> scalars, and negative bounds/empty-slice branches.
PROGRAM test_era_10_fortran_2008
  USE, INTRINSIC :: ISO_C_BINDING
  USE fortran_serde_f2008
  IMPLICIT NONE

  TYPE(fserde_json) :: jmat, jvec
  TYPE(fserde_enum_meta) :: emeta
  TYPE(fserde_sql_session) :: sess
  REAL(REAL64), DIMENSION(5, 4) :: mat_in, mat_out
  REAL(REAL64), DIMENSION(4) :: vec_in, vec_out
  INTEGER(INT32), DIMENSION(3) :: ecodes_in, ecodes_out
  CHARACTER(LEN=16), DIMENSION(3) :: ewires
  INTEGER(INT32) :: rc, r_out, c_out, v_cnt
  INTEGER(INT64) :: total_rows
  LOGICAL :: is_null

  ! 1. CONTIGUOUS 2D submatrix (`ld_rows = 5 > n_rows = 2`, `n_cols = 3`) <-> JSON
  mat_in = -99.0_REAL64
  mat_in(1, 1) = 1.5_REAL64
  mat_in(2, 1) = 2.5_REAL64
  mat_in(1, 2) = 3.5_REAL64
  mat_in(2, 2) = 4.5_REAL64
  mat_in(1, 3) = 5.5_REAL64
  mat_in(2, 3) = 6.5_REAL64

  rc = fserde2008_mat_to_json(mat_in, 2_INT32, 3_INT32, &
      fortran_serde_order_col_major, jmat)
  IF (rc /= fortran_serde_ok) STOP 1

  mat_out = 0.0_REAL64
  rc = fserde2008_mat_from_json(jmat, fortran_serde_order_col_major, mat_out, &
      r_out, c_out)
  IF (rc /= fortran_serde_ok .OR. r_out /= 2_INT32 .OR. c_out /= 3_INT32) STOP 2
  IF (ABS(mat_out(2, 3) - 6.5_REAL64) > 1.0E-12_REAL64) STOP 3
  IF (ABS(mat_out(3, 1)) > 1.0E-12_REAL64) STOP 4

  ! Negative bounds branches for fserde2008_mat_to_json
  IF (fserde2008_mat_to_json(mat_in, -1_INT32, 2_INT32, &
      fortran_serde_order_col_major, jmat) /= &
      fortran_serde_error_invalid_argument) STOP 5
  IF (fserde2008_mat_to_json(mat_in, 2_INT32, -1_INT32, &
      fortran_serde_order_col_major, jmat) /= &
      fortran_serde_error_invalid_argument) STOP 6
  IF (fserde2008_mat_to_json(mat_in, 6_INT32, 2_INT32, &
      fortran_serde_order_col_major, jmat) /= &
      fortran_serde_error_invalid_argument) STOP 7
  IF (fserde2008_mat_to_json(mat_in, 2_INT32, 5_INT32, &
      fortran_serde_order_col_major, jmat) /= &
      fortran_serde_error_invalid_argument) STOP 8

  ! 2. CONTIGUOUS 2D submatrix <-> SQLite
  rc = sess%open(':memory:')
  IF (rc /= fortran_serde_ok) STOP 9
  rc = sess%exec('CREATE TABLE grid(c1 REAL, c2 REAL, c3 REAL)')
  IF (rc /= fortran_serde_ok) STOP 10

  rc = fserde2008_sql_insert_mat(sess, &
      'INSERT INTO grid(c1,c2,c3) VALUES (?,?,?)', mat_in, 2_INT32, 3_INT32)
  IF (rc /= fortran_serde_ok) STOP 11

  rc = sess%query_scalar_i64('SELECT COUNT(*) FROM grid', total_rows, is_null)
  IF (rc /= fortran_serde_ok .OR. is_null .OR. total_rows /= 2_INT64) STOP 12

  mat_out = 0.0_REAL64
  rc = fserde2008_sql_query_mat(sess, &
      'SELECT c1, c2, c3 FROM grid ORDER BY rowid', mat_out, 5_INT32, &
      3_INT32, r_out)
  IF (rc /= fortran_serde_ok .OR. r_out /= 2_INT32) STOP 13
  IF (ABS(mat_out(1, 2) - 3.5_REAL64) > 1.0E-12_REAL64) STOP 14

  ! Negative bounds branches for fserde2008_sql_insert_mat & query_mat
  IF (fserde2008_sql_insert_mat(sess, 'INSERT INTO grid VALUES(?,?,?)', &
      mat_in, -1_INT32, 3_INT32) /= fortran_serde_error_invalid_argument) &
      STOP 15
  IF (fserde2008_sql_insert_mat(sess, 'INSERT INTO grid VALUES(?,?,?)', &
      mat_in, 2_INT32, 0_INT32) /= fortran_serde_error_invalid_argument) &
      STOP 16
  IF (fserde2008_sql_insert_mat(sess, 'INSERT INTO grid VALUES(?,?,?)', &
      mat_in, 6_INT32, 3_INT32) /= fortran_serde_error_invalid_argument) &
      STOP 17
  IF (fserde2008_sql_insert_mat(sess, 'INSERT INTO grid VALUES(?,?,?)', &
      mat_in, 2_INT32, 5_INT32) /= fortran_serde_error_invalid_argument) &
      STOP 18

  IF (fserde2008_sql_query_mat(sess, 'SELECT c1 FROM grid', mat_out, &
      -1_INT32, 1_INT32, r_out) /= fortran_serde_error_invalid_argument) &
      STOP 19
  IF (fserde2008_sql_query_mat(sess, 'SELECT c1 FROM grid', mat_out, &
      2_INT32, 0_INT32, r_out) /= fortran_serde_error_invalid_argument) &
      STOP 20
  IF (fserde2008_sql_query_mat(sess, 'SELECT c1 FROM grid', mat_out, &
      6_INT32, 1_INT32, r_out) /= fortran_serde_error_invalid_argument) &
      STOP 21
  IF (fserde2008_sql_query_mat(sess, 'SELECT c1 FROM grid', mat_out, &
      2_INT32, 5_INT32, r_out) /= fortran_serde_error_invalid_argument) &
      STOP 22

  ! 3. CONTIGUOUS 1D vector <-> JSON (non-empty and empty slice)
  vec_in = [10.0_REAL64, 20.0_REAL64, 30.0_REAL64, 40.0_REAL64]
  rc = fserde2008_vec_to_json(vec_in, jvec)
  IF (rc /= fortran_serde_ok) STOP 23
  rc = fserde2008_vec_from_json(jvec, vec_out, v_cnt)
  IF (rc /= fortran_serde_ok .OR. v_cnt /= 4_INT32 .OR. &
      ABS(vec_out(4) - 40.0_REAL64) > 1.0E-12_REAL64) STOP 24

  rc = fserde2008_vec_to_json(vec_in(1:0), jvec)
  IF (rc /= fortran_serde_ok) STOP 25
  rc = fserde2008_vec_from_json(jvec, vec_out(1:0), v_cnt)
  IF (rc /= fortran_serde_ok .OR. v_cnt /= 0_INT32) STOP 26

  ! 4. CONTIGUOUS batch enum <-> string vector (non-empty and empty slice)
  rc = emeta%create('Stage', fortran_serde_case_kebabcase, .TRUE.)
  IF (rc /= fortran_serde_ok) STOP 27
  rc = emeta%add_variant('PRE_FLIGHT', 1_INT32)
  IF (rc /= fortran_serde_ok) STOP 28
  rc = emeta%add_variant('IN_ORBIT', 2_INT32)
  IF (rc /= fortran_serde_ok) STOP 29

  ecodes_in = [1_INT32, 2_INT32, 1_INT32]
  rc = fserde2008_enum_vec_to_str(emeta, ecodes_in, ewires)
  IF (rc /= fortran_serde_ok .OR. TRIM(ewires(1)) /= 'pre-flight' .OR. &
      TRIM(ewires(2)) /= 'in-orbit') STOP 30

  rc = fserde2008_enum_vec_from_str(emeta, ewires, ecodes_out)
  IF (rc /= fortran_serde_ok .OR. ecodes_out(2) /= 2_INT32) STOP 31

  IF (fserde2008_enum_vec_to_str(emeta, ecodes_in(1:0), ewires(1:0)) /= &
      fortran_serde_ok) STOP 32
  IF (fserde2008_enum_vec_from_str(emeta, ewires(1:0), ecodes_out(1:0)) /= &
      fortran_serde_ok) STOP 33

  rc = sess%close()
  IF (rc /= fortran_serde_ok) STOP 34
END PROGRAM test_era_10_fortran_2008
