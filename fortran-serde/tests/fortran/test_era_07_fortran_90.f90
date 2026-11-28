!> @file test_era_07_fortran_90.f90
!> @brief End-to-end Fortran 90 (ISO/IEC 1539:1991) verification exercising
!> `MODULE fortran_serde_f90` generic interfaces (`fserde90_to_json`,
!> `from_json`, `enum_to_str`, `enum_from_str`, `to_sql`, `from_sql`),
!> dynamic `ALLOCATABLE` SOA hydration, and negative branches.
PROGRAM test_era_07_fortran_90
  USE fortran_serde_f90
  IMPLICIT NONE

  TYPE(fserde90_err_t) :: err
  TYPE(fserde90_json_t) :: jdoc, jarr
  TYPE(fserde90_enum_t) :: enm, enm2
  TYPE(fserde90_record_t) :: rec_s, rec_m, rec_c
  TYPE(fserde90_sql_t) :: sess, sess2
  INTEGER :: ival, olen, ocnt, nrows, idx_val
  INTEGER, DIMENSION(1), TARGET :: rid, rst
  INTEGER, DIMENSION(2) :: ev_in, ev_out
  INTEGER, DIMENSION(3) :: ev_strided, ev_strided_out
  INTEGER, DIMENSION(:), ALLOCATABLE, TARGET :: aid, ast
  DOUBLE PRECISION, DIMENSION(3) :: vec_in, vec_out
  DOUBLE PRECISION, DIMENSION(0) :: vec_zero
  DOUBLE PRECISION, DIMENSION(2, 2) :: mat_in, mat_out
  DOUBLE PRECISION, DIMENSION(4, 2) :: mat_strided, mat_strided_out
  CHARACTER(LEN=16), TARGET :: rnam
  CHARACTER(LEN=16) :: wir_s, lit_s
  CHARACTER(LEN=16), DIMENSION(2) :: ew_arr
  CHARACTER(LEN=16), DIMENSION(3) :: ew_strided
  CHARACTER(LEN=16), DIMENSION(:), ALLOCATABLE, TARGET :: anam
  CHARACTER(LEN=64) :: emsg
  CHARACTER(LEN=256) :: jbuf
  LOGICAL :: is_nul

  CALL fserde90_init(err)
  IF (err%code /= fserde90_ok) STOP 1

  ! Pillar 1: JSON DOM (strict + comments + mode) + 1D vector (incl 0-cap query)
  CALL fserde90_from_json('{"k":123}', jdoc, err)
  IF (err%code /= fserde90_ok) STOP 2
  CALL fserde90_json_get_i32(jdoc, 'k', ival, err)
  IF (err%code /= fserde90_ok .OR. ival /= 123) STOP 3
  CALL fserde90_to_json(jdoc, jbuf, olen, err)
  IF (err%code /= fserde90_ok .OR. olen <= 5) STOP 4
  CALL fserde90_to_json(jdoc, jbuf, olen, err, mode=2)
  IF (err%code /= fserde90_ok) STOP 5
  CALL fserde90_free_json(jdoc, err)

  CALL fserde90_from_json('{"c":7 /*ok*/}', jdoc, err, allow_comments=.TRUE.)
  IF (err%code /= fserde90_ok) STOP 6
  CALL fserde90_free_json(jdoc, err)
  CALL fserde90_from_json('{"c":7}', jdoc, err, allow_comments=.FALSE.)
  IF (err%code /= fserde90_ok) STOP 7
  CALL fserde90_free_json(jdoc, err)

  vec_in(1) = 1.25D0
  vec_in(2) = 2.50D0
  vec_in(3) = 3.75D0
  CALL fserde90_to_json(vec_in, jarr, err)
  IF (err%code /= fserde90_ok) STOP 8
  CALL fserde90_from_json(jarr, vec_zero, ocnt, err)
  IF (err%code /= fserde90_ok .OR. ocnt /= 3) STOP 9
  CALL fserde90_from_json(jarr, vec_out, ocnt, err)
  IF (err%code /= fserde90_ok .OR. ABS(vec_out(3) - 3.75D0) > 1.0D-6) STOP 10
  CALL fserde90_free_json(jarr, err)
  CALL fserde90_to_json(vec_in(1:3:2), jarr, err)
  IF (err%code /= fserde90_ok) STOP 10
  CALL fserde90_from_json(jarr, vec_out(1:3:2), ocnt, err)
  IF (err%code /= fserde90_ok .OR. ocnt /= 2) STOP 10
  CALL fserde90_free_json(jarr, err)

  ! Pillar 3: Enum (with/without case_rule, wire, is_other) scalar & vector
  CALL fserde90_enum_new('Kind2', enm2, err, case_rule=fserde90_case_camel)
  IF (err%code /= fserde90_ok) STOP 11
  CALL fserde90_enum_new('JobState', enm, err)
  IF (err%code /= fserde90_ok) STOP 12
  CALL fserde90_enum_add(enm, 'QueuedJob', 1, err)
  CALL fserde90_enum_add(enm, 'DoneJob', 2, err, wire='done', is_other=.FALSE.)
  CALL fserde90_enum_add(enm, 'OtherJob', 9, err, is_other=.TRUE.)
  CALL fserde90_enum_to_str(enm, 1, wir_s, olen, err)
  IF (err%code /= fserde90_ok .OR. wir_s(1:olen) /= 'queued_job') STOP 13
  CALL fserde90_enum_from_str(enm, 'mystery_val', ival, err)
  IF (err%code /= fserde90_ok .OR. ival /= 9) STOP 14
  ev_in(1) = 1
  ev_in(2) = 2
  CALL fserde90_enum_to_str(enm, ev_in, ew_arr, err)
  IF (err%code /= fserde90_ok .OR. TRIM(ew_arr(2)) /= 'done') STOP 15
  CALL fserde90_enum_from_str(enm, ew_arr, ev_out, err)
  IF (err%code /= fserde90_ok .OR. ev_out(1) /= 1 .OR. ev_out(2) /= 2) STOP 16
  ev_strided = (/ 1, 2, 2 /)
  CALL fserde90_enum_to_str(enm, ev_strided(1:3:2), ew_strided(1:3:2), err)
  IF (err%code /= fserde90_ok) STOP 16
  CALL fserde90_enum_from_str(enm, ew_strided(1:3:2), ev_strided_out(1:3:2), err)
  IF (err%code /= fserde90_ok .OR. ev_strided_out(3) /= 2) STOP 16

  ! Pillar 2 & 4: Single record + ALLOCATABLE SOA <-> JSON & SQL + 2D matrix
  CALL fserde90_rec_new('f90_custom', rec_c, err, case_rule=fserde90_case_camel)
  CALL fserde90_rec_new('f90_jobs', rec_s, err)
  CALL fserde90_rec_add_i32(rec_s, 'id', rid, err, is_pk=.TRUE., is_soa=.FALSE.)
  CALL fserde90_rec_add_i32(rec_s, 'state', rst, err, enum_meta=enm)
  CALL fserde90_rec_add_i32(rec_c, 'extra', rid, err, is_pk=.FALSE.)
  CALL fserde90_rec_add_char(rec_s, 'label', rnam, err, is_soa=.FALSE.)
  rid(1) = 101
  rst(1) = 2
  rnam = 'BATCH_A'
  CALL fserde90_to_json(rec_s, jbuf, olen, err)
  IF (err%code /= fserde90_ok) STOP 17
  rid(1) = 0
  rnam = ' '
  CALL fserde90_from_json(jbuf(1:olen), rec_s, err)
  IF (err%code /= fserde90_ok .OR. rid(1) /= 101) STOP 18

  CALL fserde90_sql_open(':memory:', sess2, err, &
      dialect=fserde90_dialect_sqlite)
  CALL fserde90_sql_close(sess2, err)

  CALL fserde90_sql_open(':memory:', sess, err)
  IF (err%code /= fserde90_ok) STOP 19
  CALL fserde90_to_sql(42, lit_s, olen, err)
  IF (err%code /= fserde90_ok .OR. lit_s(1:olen) /= '42') STOP 20
  CALL fserde90_to_sql(42, lit_s, olen, err, &
      dialect=fserde90_dialect_postgres, is_null=.TRUE.)
  IF (err%code /= fserde90_ok .OR. lit_s(1:olen) /= 'NULL') STOP 21
  CALL fserde90_to_sql(42, lit_s, olen, err, is_null=.FALSE.)

  CALL fserde90_to_sql(sess, rec_s, 0, err)
  CALL fserde90_to_sql(sess, rec_s, 1, err)
  IF (err%code /= fserde90_ok) STOP 22
  CALL fserde90_from_sql(sess, 'SELECT id FROM f90_jobs WHERE id=101', &
      idx_val, is_nul, err)
  IF (err%code /= fserde90_ok .OR. is_nul .OR. idx_val /= 101) STOP 23

  ! Count rows -> ALLOCATE exact SOA columns -> bulk insert/upsert -> hydrate
  CALL fserde90_sql_count_rows(sess, rec_s, 'SELECT * FROM f90_jobs', nrows, &
      err)
  IF (err%code /= fserde90_ok .OR. nrows /= 1) STOP 24
  ALLOCATE(aid(2), ast(2), anam(2))
  aid(1) = 102
  aid(2) = 103
  ast(1) = 1
  ast(2) = 2
  anam(1) = 'BATCH_B'
  anam(2) = 'BATCH_C'
  CALL fserde90_rec_new('f90_jobs', rec_m, err)
  CALL fserde90_rec_add_i32(rec_m, 'id', aid, err, is_pk=.TRUE., is_soa=.TRUE.)
  CALL fserde90_rec_add_i32(rec_m, 'state', ast, err, enum_meta=enm, &
      is_soa=.TRUE.)
  CALL fserde90_rec_add_char(rec_m, 'label', anam(1), err, is_soa=.TRUE.)
  CALL fserde90_to_sql(sess, rec_m, 2, .FALSE., err)
  IF (err%code /= fserde90_ok) STOP 25
  ast(1) = 2
  CALL fserde90_to_sql(sess, rec_m, 2, .TRUE., err)
  IF (err%code /= fserde90_ok) STOP 26
  CALL fserde90_to_json(rec_m, 2, jarr, err)
  IF (err%code /= fserde90_ok) STOP 27
  aid(1) = 0
  CALL fserde90_from_json(jarr, rec_m, 2, ocnt, err)
  IF (err%code /= fserde90_ok .OR. ocnt /= 2 .OR. aid(1) /= 102) STOP 28
  CALL fserde90_free_json(jarr, err)

  aid(1) = 0
  aid(2) = 0
  CALL fserde90_from_sql(sess, &
      'SELECT id, state, label FROM f90_jobs WHERE id >= 102 ORDER BY id', &
      rec_m, 2, ocnt, err)
  IF (err%code /= fserde90_ok .OR. ocnt /= 2 .OR. aid(2) /= 103) STOP 29
  DEALLOCATE(aid, ast, anam)

  ! 2D matrix SQL roundtrip
  CALL fserde90_sql_exec(sess, 'CREATE TABLE m90 (x REAL, y REAL)', err)
  mat_in(1, 1) = 10.0D0
  mat_in(2, 1) = 20.0D0
  mat_in(1, 2) = 30.0D0
  mat_in(2, 2) = 40.0D0
  CALL fserde90_to_sql(sess, 'INSERT INTO m90 VALUES (?, ?)', mat_in, err)
  IF (err%code /= fserde90_ok) STOP 30
  CALL fserde90_from_sql(sess, 'SELECT x, y FROM m90', mat_out, ocnt, err)
  IF (err%code /= fserde90_ok .OR. ocnt /= 2) STOP 31
  mat_strided = 1.0D0
  CALL fserde90_to_sql(sess, 'INSERT INTO m90 VALUES (?, ?)', &
      mat_strided(1:3:2, :), err)
  IF (err%code /= fserde90_ok) STOP 31
  CALL fserde90_from_sql(sess, 'SELECT x, y FROM m90 LIMIT 2', &
      mat_strided_out(1:3:2, :), ocnt, err)
  IF (err%code /= fserde90_ok .OR. ocnt /= 2) STOP 31

  ! Negative branch + error formatting
  CALL fserde90_from_json('{bad', jdoc, err)
  IF (err%code == fserde90_ok) STOP 32
  CALL fserde90_error_msg(err, emsg, olen)
  IF (olen <= 0) STOP 33

  CALL fserde90_sql_close(sess, err)
  CALL fserde90_cleanup(err)
  IF (err%code /= fserde90_ok) STOP 34
END PROGRAM test_era_07_fortran_90
