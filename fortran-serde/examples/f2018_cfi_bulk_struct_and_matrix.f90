!> @file f2018_cfi_bulk_struct_and_matrix.f90
!> @brief Fortran 2018 TS-29113 `CFI_cdesc_t` runnable example demonstrating
!> automatic `CFI_allocate` `ALLOCATABLE` struct-array SQL hydration and
!> non-contiguous strided 2D matrix slice `grid(1:6:2, :)` <-> JSON/SQL roundtrip.
PROGRAM f2018_cfi_bulk_struct_and_matrix
  USE, INTRINSIC :: ISO_C_BINDING
  USE fortran_serde_f2018
  IMPLICIT NONE (TYPE, EXTERNAL)

  TYPE(fserde_sql_session) :: sess
  TYPE(fserde_struct_meta) :: smeta
  TYPE(fserde_json) :: jmat
  TYPE(fserde2018_kv_row_t), DIMENSION(4) :: batch
  TYPE(fserde2018_kv_row_t), DIMENSION(:), ALLOCATABLE :: hydrated
  REAL(REAL64), DIMENSION(6, 2) :: grid, grid_out
  INTEGER(INT32) :: rc, n_rows, i

  rc = sess%open(':memory:')
  IF (rc /= fortran_serde_ok) STOP 1

  ! 1. Strided struct slice -> SQLite -> automatic CFI_allocate struct hydration
  rc = fserde2018_kv_row_meta_init('sensor_kv', smeta)
  rc = sess%exec_ddl(smeta)
  batch(1) = fserde2018_kv_row_t(1, 1, 11.5_C_DOUBLE)
  batch(2) = fserde2018_kv_row_t(2, 0, 22.5_C_DOUBLE)
  batch(3) = fserde2018_kv_row_t(3, 1, 33.5_C_DOUBLE)
  batch(4) = fserde2018_kv_row_t(4, 0, 44.5_C_DOUBLE)

  rc = fserde2018_sql_insert_structs(sess, smeta, batch(1:4:2))
  IF (rc /= fortran_serde_ok) STOP 2

  rc = fserde2018_hydrate_kv_rows_sql(sess, &
      'SELECT * FROM sensor_kv ORDER BY id', smeta, hydrated, n_rows)
  IF (rc /= fortran_serde_ok .OR. n_rows /= 2 .OR. hydrated(2)%id /= 3) STOP 3

  ! 2. Non-contiguous strided 2D matrix slice grid(1:6:2, :) <-> JSON & SQL
  DO i = 1, 6
    grid(i, 1) = REAL(i, REAL64)
    grid(i, 2) = REAL(i * 100, REAL64)
  END DO
  rc = fserde2018_array_to_json(grid(1:6:2, :), jmat)
  IF (rc /= fortran_serde_ok) STOP 4

  grid_out = 0.0_REAL64
  rc = fserde2018_array_from_json_slice(jmat, grid_out(2:6:2, :))
  IF (rc /= fortran_serde_ok .OR. &
      ABS(grid_out(6, 2) - 500.0_REAL64) > 1.0E-9_REAL64) STOP 5

  rc = sess%close()
  IF (rc /= fortran_serde_ok) STOP 6
END PROGRAM f2018_cfi_bulk_struct_and_matrix
