!> @file test_era_11_fortran_2018.f90
!> @brief End-to-end Fortran 2018 (ISO/IEC 1539-1:2018) TS-29113 `CFI_cdesc_t`
!> test suite exercising `IMPLICIT NONE (TYPE, EXTERNAL)`, direct
!> `CHARACTER(LEN=*)` JSON parse/serialize, assumed-rank `DIMENSION(..)` strided
!> 1D/2D slices <-> JSON & SQL, and automatic `CFI_allocate` `ALLOCATABLE`
!> scalar & `fserde2018_kv_row_t` struct-array hydration from SQL and JSON.
PROGRAM test_era_11_fortran_2018
  USE, INTRINSIC :: ISO_C_BINDING
  USE fortran_serde_f2018
  USE fortran_serde_c, ONLY: fortran_serde_fault_inject_after
  IMPLICIT NONE (TYPE, EXTERNAL)

  TYPE(fserde_json) :: jdoc, jslice, jrows
  TYPE(fserde_enum_meta) :: emeta
  TYPE(fserde_struct_meta) :: smeta_enum, smeta_plain, smeta_bad
  TYPE(fserde_sql_session) :: sess
  REAL(REAL64), DIMENSION(6, 2) :: mat_full, mat_dst
  REAL(REAL64), DIMENSION(:), ALLOCATABLE :: alloc_f64
  INTEGER(INT32), DIMENSION(:), ALLOCATABLE :: alloc_i32
  TYPE(fserde2018_kv_row_t), DIMENSION(4), TARGET :: rows_src
  TYPE(fserde2018_kv_row_t), DIMENSION(:), ALLOCATABLE :: rows_sql, rows_json
  CHARACTER(LEN=256) :: sbuf
  INTEGER(INT32) :: rc, slen, cnt, i

  ! 1. Direct CFI CHARACTER(LEN=*) JSON parse & serialize (default + explicit mode)
  rc = fserde2018_json_parse('{"sensor":"T1","vals":[1.25,2.5,3.75]}', jdoc)
  IF (rc /= fortran_serde_ok) STOP 1
  rc = fserde2018_json_serialize(jdoc, sbuf, slen)
  IF (rc /= fortran_serde_ok .OR. slen <= 10) STOP 2
  rc = fserde2018_json_serialize(jdoc, sbuf, slen, 2_INT32)
  IF (rc /= fortran_serde_ok .OR. INDEX(sbuf(1:slen), '"sensor":"T1"') == 0) &
      STOP 3

  ! 2. Assumed-rank DIMENSION(..) non-contiguous strided 2D slice A(1:6:2, :)
  DO i = 1, 6
    mat_full(i, 1) = REAL(i, REAL64)
    mat_full(i, 2) = REAL(i * 10, REAL64)
  END DO
  rc = fserde2018_array_to_json(mat_full(1:6:2, :), jslice)
  IF (rc /= fortran_serde_ok) STOP 4

  mat_dst = 0.0_REAL64
  rc = fserde2018_array_from_json_slice(jslice, mat_dst(2:6:2, :))
  IF (rc /= fortran_serde_ok) STOP 5
  IF (ABS(mat_dst(2, 1) - 1.0_REAL64) > 1.0E-12_REAL64 .OR. &
      ABS(mat_dst(6, 2) - 50.0_REAL64) > 1.0E-12_REAL64) STOP 6

  ! 3. CFI_allocate hydration of REAL64(:), ALLOCATABLE from JSON (unallocated + pre-allocated)
  rc = fserde2018_array_to_json(mat_full(1:5:2, 1), jslice)
  IF (rc /= fortran_serde_ok) STOP 7
  rc = fserde2018_vec_from_json_alloc(jslice, alloc_f64)
  IF (rc /= fortran_serde_ok .OR. (.NOT. ALLOCATED(alloc_f64)) .OR. &
      SIZE(alloc_f64) /= 3) STOP 8
  IF (ABS(alloc_f64(3) - 5.0_REAL64) > 1.0E-12_REAL64) STOP 9
  ! Second call exercises `IF (ALLOCATED(out_vec)) DEALLOCATE(out_vec)`
  rc = fserde2018_vec_from_json_alloc(jslice, alloc_f64)
  IF (rc /= fortran_serde_ok .OR. SIZE(alloc_f64) /= 3) STOP 10

  ! 4. Strided numeric slice -> SQL & CFI_allocate scalar vectors from SQL
  rc = sess%open(':memory:')
  IF (rc /= fortran_serde_ok) STOP 11
  rc = sess%exec('CREATE TABLE samples(v1 REAL, v2 REAL)')
  IF (rc /= fortran_serde_ok) STOP 12
  rc = fserde2018_sql_insert_slice(sess, &
      'INSERT INTO samples(v1, v2) VALUES (?, ?)', mat_full(1:6:2, :))
  IF (rc /= fortran_serde_ok) STOP 13

  DEALLOCATE(alloc_f64)
  rc = fserde2018_sql_query_vec_f64_alloc(sess, &
      'SELECT v2 FROM samples ORDER BY v1', alloc_f64, cnt)
  IF (rc /= fortran_serde_ok .OR. cnt /= 3 .OR. SIZE(alloc_f64) /= 3) STOP 14
  IF (ABS(alloc_f64(2) - 30.0_REAL64) > 1.0E-12_REAL64) STOP 15
  rc = fserde2018_sql_query_vec_f64_alloc(sess, &
      'SELECT v1 FROM samples ORDER BY v1', alloc_f64)
  IF (rc /= fortran_serde_ok .OR. SIZE(alloc_f64) /= 3) STOP 16

  rc = sess%exec('CREATE TABLE ids(k INTEGER)')
  IF (rc /= fortran_serde_ok) STOP 17
  rc = sess%exec('INSERT INTO ids(k) VALUES (11), (22), (33)')
  IF (rc /= fortran_serde_ok) STOP 18
  rc = fserde2018_sql_query_vec_i32_alloc(sess, &
      'SELECT k FROM ids ORDER BY k', alloc_i32, cnt)
  IF (rc /= fortran_serde_ok .OR. cnt /= 3 .OR. alloc_i32(3) /= 33) STOP 19
  rc = fserde2018_sql_query_vec_i32_alloc(sess, &
      'SELECT k FROM ids ORDER BY k', alloc_i32)
  IF (rc /= fortran_serde_ok .OR. SIZE(alloc_i32) /= 3) STOP 20

  ! 5. Strided struct slice -> SQL + CFI_allocate struct array hydration from SQL & JSON
  IF (fserde2018_kv_row_meta_init('', smeta_bad) == fortran_serde_ok) STOP 21

  rc = emeta%create('KvState', fortran_serde_case_snakecase, .TRUE.)
  IF (rc /= fortran_serde_ok) STOP 22
  rc = emeta%add_variant('OK', 1_INT32)
  IF (rc /= fortran_serde_ok) STOP 23
  rc = emeta%add_variant('WARN', 2_INT32)
  IF (rc /= fortran_serde_ok) STOP 24

  rc = fserde2018_kv_row_meta_init('kv_enum', smeta_enum, emeta)
  IF (rc /= fortran_serde_ok) STOP 25
  rc = fserde2018_kv_row_meta_init('kv_plain', smeta_plain)
  IF (rc /= fortran_serde_ok) STOP 26
  DO i = 1, 14
    rc = fortran_serde_fault_inject_after(i)
    rc = fserde2018_kv_row_meta_init('kv_oom', smeta_bad, emeta)
    rc = fortran_serde_fault_inject_after(-1_INT32)
    rc = fortran_serde_fault_inject_after(i)
    rc = fserde2018_kv_row_meta_init('kv_oom_plain', smeta_bad)
    rc = fortran_serde_fault_inject_after(-1_INT32)
  END DO

  rc = sess%exec_ddl(smeta_enum)
  IF (rc /= fortran_serde_ok) STOP 27
  rows_src(1) = fserde2018_kv_row_t(10, 1, 1.5_C_DOUBLE)
  rows_src(2) = fserde2018_kv_row_t(20, 2, 2.5_C_DOUBLE)
  rows_src(3) = fserde2018_kv_row_t(30, 2, 3.5_C_DOUBLE)
  rows_src(4) = fserde2018_kv_row_t(40, 1, 4.5_C_DOUBLE)

  ! Insert odd-indexed strided slice (upsert=.FALSE.), then even-indexed (default + .TRUE.)
  rc = fserde2018_sql_insert_structs(sess, smeta_enum, rows_src(1:4:2), &
      upsert=.FALSE.)
  IF (rc /= fortran_serde_ok) STOP 28
  rc = fserde2018_sql_insert_structs(sess, smeta_enum, rows_src(2:4:2))
  IF (rc /= fortran_serde_ok) STOP 29
  rc = fserde2018_sql_insert_structs(sess, smeta_enum, rows_src(1:2), &
      upsert=.TRUE.)
  IF (rc /= fortran_serde_ok) STOP 30

  rc = fserde2018_hydrate_kv_rows_sql(sess, &
      'SELECT * FROM kv_enum ORDER BY id', smeta_enum, rows_sql, cnt)
  IF (rc /= fortran_serde_ok .OR. cnt /= 4 .OR. SIZE(rows_sql) /= 4) STOP 31
  IF (rows_sql(3)%id /= 30 .OR. rows_sql(3)%status /= 2) STOP 32
  rc = fserde2018_hydrate_kv_rows_sql(sess, &
      'SELECT * FROM kv_enum WHERE id <= 20 ORDER BY id', smeta_enum, rows_sql)
  IF (rc /= fortran_serde_ok .OR. SIZE(rows_sql) /= 2) STOP 33

  ! Hydrate ALLOCATABLE struct array directly from JSONArray via CFI_allocate
  rc = smeta_plain%array_to_json(C_LOC(rows_src(1)), 16_INT32, 4_INT32, jrows)
  IF (rc /= fortran_serde_ok) STOP 34
  rc = fserde2018_hydrate_kv_rows_json(jrows, smeta_plain, rows_json, cnt)
  IF (rc /= fortran_serde_ok .OR. cnt /= 4 .OR. rows_json(4)%id /= 40) STOP 35
  rc = fserde2018_hydrate_kv_rows_json(jrows, smeta_plain, rows_json)
  IF (rc /= fortran_serde_ok .OR. SIZE(rows_json) /= 4) STOP 36

  rc = sess%close()
  IF (rc /= fortran_serde_ok) STOP 37
END PROGRAM test_era_11_fortran_2018
