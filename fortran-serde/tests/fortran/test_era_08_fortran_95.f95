!> @file test_era_08_fortran_95.f95
!> @brief End-to-end Fortran 95 (ISO/IEC 1539-1:1997) verification exercising
!> `PURE`/`ELEMENTAL` enum<->string across 1D/2D arrays, status/container
!> predicates, `FORALL` matrix scaling, SOA SQLite/JSON roundtrip, and
!> overflow/negative branches.
PROGRAM test_era_08_fortran_95
  USE fortran_serde_f90
  USE fortran_serde_f95
  IMPLICIT NONE

  TYPE(fserde95_enum_table_t) :: tbl_oth, tbl_strict, tbl_full
  TYPE(fserde95_handle_t) :: st
  TYPE(fserde90_enum_t) :: enm, bad_enm, fill_enm
  TYPE(fserde90_sql_t), DIMENSION(64) :: fill_dbs
  TYPE(fserde90_err_t) :: err
  INTEGER :: rc, i, jlen
  INTEGER, DIMENSION(2, 2) :: codes_2d, parsed_2d
  CHARACTER(LEN=fserde95_wire_len), DIMENSION(2, 2) :: wires_2d
  INTEGER, DIMENSION(3) :: e_arr, jtypes
  INTEGER, DIMENSION(3), TARGET :: ids, sts
  LOGICAL, DIMENSION(3) :: ok_mask, cont_mask
  DOUBLE PRECISION, DIMENSION(2, 2) :: m_src, m_dst
  CHARACTER(LEN=16), DIMENSION(3), TARGET :: names
  CHARACTER(LEN=512) :: jout

  ! PURE ELEMENTAL status & JSON container predicates across arrays
  e_arr = (/ 0, 5, 0 /)
  ok_mask = fserde95_is_ok(e_arr)
  IF (.NOT. ok_mask(1) .OR. ok_mask(2) .OR. (.NOT. ok_mask(3))) STOP 1

  jtypes = (/ 2, 4, 5 /)
  cont_mask = fserde95_is_json_container(jtypes)
  IF (cont_mask(1) .OR. (.NOT. cont_mask(2)) .OR. (.NOT. cont_mask(3))) STOP 2

  ! PURE enum table with @serde(other) + strict table without fallback + full
  CALL fserde95_pure_enum_add(tbl_oth, 10, 'alpha', rc)
  IF (rc /= 0) STOP 3
  CALL fserde95_pure_enum_add(tbl_oth, 20, 'beta', rc, is_other=.FALSE.)
  IF (rc /= 0) STOP 4
  CALL fserde95_pure_enum_add(tbl_oth, 99, 'other', rc, is_other=.TRUE.)
  IF (rc /= 0) STOP 5

  codes_2d(1, 1) = 10
  codes_2d(2, 1) = 20
  codes_2d(1, 2) = 99
  codes_2d(2, 2) = 777
  wires_2d = fserde95_pure_enum_to_str(tbl_oth, codes_2d)
  IF (TRIM(wires_2d(1, 1)) /= 'alpha') STOP 6
  IF (TRIM(wires_2d(2, 2)) /= '<INVALID>') STOP 7

  wires_2d(2, 2) = 'unseen_token'
  parsed_2d = fserde95_pure_enum_from_str(tbl_oth, wires_2d)
  IF (parsed_2d(1, 1) /= 10 .OR. parsed_2d(2, 1) /= 20) STOP 8
  IF (parsed_2d(2, 2) /= 99) STOP 9

  CALL fserde95_pure_enum_add(tbl_strict, 1, 'one', rc)
  CALL fserde95_pure_enum_add(tbl_strict, 2, '123456789012345678901234', rc)
  CALL fserde95_pure_enum_add(tbl_strict, 3, '', rc)
  IF (fserde95_pure_enum_from_str(tbl_strict, '') /= 3) STOP 10
  IF (fserde95_pure_enum_from_str(tbl_strict, 'missing') /= -1) STOP 10

  DO i = 1, fserde95_max_variants
    CALL fserde95_pure_enum_add(tbl_full, i, 'v', rc)
    IF (rc /= 0) STOP 11
  END DO
  CALL fserde95_pure_enum_add(tbl_full, 999, 'overflow', rc)
  IF (rc /= 25) STOP 12

  ! PURE FORALL 2D matrix affine transform (non-empty and 0-sized)
  m_src(1, 1) = 1.0D0
  m_src(2, 1) = 2.0D0
  m_src(1, 2) = 3.0D0
  m_src(2, 2) = 4.0D0
  CALL fserde95_forall_scale_matrix(m_src, 2.0D0, 0.5D0, m_dst)
  IF (ABS(m_dst(2, 2) - 8.5D0) > 1.0D-9) STOP 13
  CALL fserde95_forall_scale_matrix(m_src(1:0, 1:0), 2.0D0, 0.5D0, &
      m_dst(1:0, 1:0))

  ! End-to-end SOA <-> SQLite <-> JSON roundtrip (contiguous + stride-2 slice)
  CALL fserde90_init(err)
  CALL fserde90_enum_new('F95St', enm, err)
  CALL fserde90_enum_add(enm, 'Ready', 1, err)
  CALL fserde90_enum_add(enm, 'Busy', 2, err)
  ids = (/ 1, 2, 3 /)
  sts = (/ 1, 2, 1 /)
  names(1) = 'NODE_1'
  names(2) = 'NODE_2'
  names(3) = 'NODE_3'
  CALL fserde95_roundtrip_soa_sql_json(ids, sts, names, enm, jout, jlen, st)
  IF (st%last_err /= 0 .OR. jlen <= 10 .OR. ids(3) /= 3) STOP 14

  ! Negative branch when DDL fails (`sqlite_master` reserved table name)
  CALL fserde95_roundtrip_soa_sql_json(ids, sts, names, enm, jout, jlen, st, &
      table_name='sqlite_master')
  IF (st%last_err == 0) STOP 14

  ! Negative branch when enum handle is invalid -> bulk insert fails
  bad_enm%handle = 999999
  CALL fserde95_roundtrip_soa_sql_json(ids, sts, names, bad_enm, jout, jlen, st)
  IF (st%last_err == 0) STOP 15

  ! Negative branch when F90 DB slot table is full (sql_open fails)
  DO i = 1, 64
    CALL fserde90_sql_open(':memory:', fill_dbs(i), err)
    IF (err%code /= 0) EXIT
  END DO
  CALL fserde95_roundtrip_soa_sql_json(ids, sts, names, enm, jout, jlen, st)
  IF (st%last_err == 0) STOP 16
  CALL fserde90_cleanup(err)
  IF (err%code /= 0) STOP 17

  ! Negative branch when 31-bit handle table is full -> rec_new (needs 2) fails
  CALL fserde90_enum_new('F95St', enm, err)
  IF (err%code /= 0) STOP 18
  DO i = 1, 254
    CALL fserde90_enum_new('Fill', fill_enm, err)
    IF (err%code /= 0) STOP 18
  END DO
  CALL fserde95_roundtrip_soa_sql_json(ids, sts, names, enm, jout, jlen, st)
  IF (st%last_err == 0) STOP 19

  CALL fserde90_cleanup(err)
  IF (err%code /= 0) STOP 20
END PROGRAM test_era_08_fortran_95
