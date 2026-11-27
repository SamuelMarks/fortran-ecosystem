!> @file test_era_12_fortran_2023.f90
!> @brief End-to-end Fortran 2023 (ISO/IEC 1539-1:2023) & Umbrella
!> (`MODULE fortran_serde`) test suite exercising `F_C_STRING` (`ASIS`),
!> zero-copy `C_F_STRPOINTER` / `C_F_POINTER` views, `fserde2023_http_method_t`
!> enumeration <-> string, Canonical RFC 8785 JCS, OpenAPI 3.2 validation,
!> RFC 6902 JSON Patch diff & struct apply, and 5-dialect SQL DML rendering.
PROGRAM test_era_12_fortran_2023
  USE, INTRINSIC :: ISO_C_BINDING
  USE fortran_serde
  IMPLICIT NONE (TYPE, EXTERNAL)

  TYPE(fserde_enum_meta) :: http_meta
  TYPE(fserde_struct_meta) :: smeta
  TYPE(fserde_json) :: j_a, j_b, j_patch, j_schema, j_str, j_bad
  TYPE(fserde2018_kv_row_t), TARGET :: row_a, row_b
  TYPE(fserde2023_http_method_t) :: m_out
  CHARACTER(KIND=C_CHAR, LEN=:), ALLOCATABLE :: c_trim, c_asis, c_def
  CHARACTER(LEN=:), ALLOCATABLE :: verb_str, jcs_str, sql_str
  CHARACTER(KIND=C_CHAR), DIMENSION(:), POINTER :: view_ptr
  INTEGER(INT32) :: rc, vlen, d

  ! 1. SIMPLE/PURE status predicate & F_C_STRING (default, ASIS=.FALSE., ASIS=.TRUE.)
  IF (.NOT. fserde2023_is_success(fortran_serde_ok)) STOP 1
  IF (fserde2023_is_success(fortran_serde_error_not_found)) STOP 2

  c_def = fserde2023_f_c_string('hello   ')
  c_trim = fserde2023_f_c_string('hello   ', asis=.FALSE.)
  c_asis = fserde2023_f_c_string('hello   ', asis=.TRUE.)
  IF (LEN(c_def) /= 6 .OR. LEN(c_trim) /= 6 .OR. LEN(c_asis) /= 9) STOP 3

  ! 2. Fortran 2023 HTTP Enumeration <-> str & zero-copy enum_str_view
  rc = fserde2023_http_enum_init(http_meta)
  IF (.NOT. fserde2023_is_success(rc)) STOP 4

  rc = fserde2023_http_to_str(http_meta, FSERDE_HTTP_PATCH, verb_str)
  IF (rc /= fortran_serde_ok .OR. verb_str /= 'PATCH') STOP 5

  rc = fserde2023_http_from_str(http_meta, 'GET', m_out)
  IF (rc /= fortran_serde_ok .OR. fserde2023_http_ordinal(m_out) /= 0) STOP 6
  rc = fserde2023_http_from_str(http_meta, 'post', m_out)
  IF (rc /= fortran_serde_ok .OR. fserde2023_http_ordinal(m_out) /= 1) STOP 7
  rc = fserde2023_http_from_str(http_meta, 'PUT', m_out)
  IF (rc /= fortran_serde_ok .OR. fserde2023_http_ordinal(m_out) /= 2) STOP 8
  rc = fserde2023_http_from_str(http_meta, 'patch', m_out)
  IF (rc /= fortran_serde_ok .OR. fserde2023_http_ordinal(m_out) /= 3) STOP 9
  rc = fserde2023_http_from_str(http_meta, 'DEL', m_out)
  IF (rc /= fortran_serde_ok .OR. fserde2023_http_ordinal(m_out) /= 4) STOP 10
  rc = fserde2023_http_from_str(http_meta, 'PROPFIND', m_out)
  IF (rc /= fortran_serde_ok .OR. fserde2023_http_ordinal(m_out) /= 5) STOP 11

  rc = fserde2023_enum_str_view(http_meta, 4_INT32, view_ptr, vlen)
  IF (rc /= fortran_serde_ok .OR. vlen /= 6 .OR. (.NOT. ASSOCIATED(view_ptr))) &
      STOP 12
  IF (view_ptr(1) /= 'D' .OR. view_ptr(6) /= 'E') STOP 13
  IF (fserde2023_enum_str_view(http_meta, 999_INT32, view_ptr, vlen) /= &
      fortran_serde_error_unknown_enum_variant) STOP 14

  ! 3. Zero-copy json_str_view (valid string node + non-string negative branch)
  rc = j_str%parse('"zero-copy-payload"')
  IF (rc /= fortran_serde_ok) STOP 15
  rc = fserde2023_json_str_view(j_str, view_ptr, vlen)
  IF (rc /= fortran_serde_ok .OR. vlen /= 17 .OR. view_ptr(1) /= 'z') STOP 16
  rc = j_bad%parse('12345')
  IF (rc /= fortran_serde_ok) STOP 17
  IF (fserde2023_json_str_view(j_bad, view_ptr, vlen) == fortran_serde_ok) &
      STOP 18

  ! 4. Canonical RFC 8785 JCS + OpenAPI 3.2 Schema validation
  rc = j_a%parse('{"z":1,"a":2}')
  IF (rc /= fortran_serde_ok) STOP 19
  rc = fserde2023_canonical_jcs(j_a, jcs_str)
  IF (rc /= fortran_serde_ok .OR. jcs_str /= '{"a":2,"z":1}') STOP 20

  rc = fserde2018_kv_row_meta_init('kv_items', smeta)
  IF (rc /= fortran_serde_ok) STOP 21
  rc = smeta%to_schema(j_schema)
  IF (rc /= fortran_serde_ok) STOP 22

  row_a = fserde2018_kv_row_t(1, 2, 10.5_C_DOUBLE)
  row_b = fserde2018_kv_row_t(1, 3, 42.0_C_DOUBLE)
  rc = smeta%to_json_val(C_LOC(row_a), j_a)
  IF (rc /= fortran_serde_ok) STOP 23
  rc = smeta%to_json_val(C_LOC(row_b), j_b)
  IF (rc /= fortran_serde_ok) STOP 24

  IF (fserde2023_schema_validate(j_schema, j_a) /= fortran_serde_ok) STOP 25
  IF (fserde2023_schema_validate(j_schema, j_bad) /= &
      fortran_serde_error_schema_invalid) STOP 26

  ! 5. RFC 6902 JSON Patch diff & live struct patch apply
  rc = fserde2023_json_diff_rfc6902(j_a, j_b, j_patch)
  IF (rc /= fortran_serde_ok) STOP 27
  rc = fserde2023_struct_apply_rfc6902(smeta, C_LOC(row_a), j_patch)
  IF (rc /= fortran_serde_ok) STOP 28
  IF (row_a%status /= 3 .OR. ABS(row_a%metric - 42.0_C_DOUBLE) > 1.0E-12_C_DOUBLE) &
      STOP 29

  ! 6. 5-dialect SQL DML rendering + invalid dialect negative branch
  DO d = fortran_serde_dialect_sqlite, fortran_serde_dialect_odbc
    rc = fserde2023_render_sql_dml(d, fortran_serde_sql_dml_upsert, smeta, &
        C_LOC(row_a), sql_str)
    IF (rc /= fortran_serde_ok .OR. LEN(sql_str) < 10) STOP 30
  END DO
  IF (fserde2023_render_sql_dml(99_INT32, fortran_serde_sql_dml_insert, smeta, &
      C_LOC(row_a), sql_str) == fortran_serde_ok) STOP 31

  ! 7. Scoped RAII FINAL destructors across all 4 OOP wrapper classes
  CALL exercise_raii_scope_destructors(rc)
  IF (rc /= fortran_serde_ok) STOP 32

CONTAINS

  !> @brief Exercises automatic `FINAL` destructors on scoped `fserde_json`,
  !> `fserde_enum_meta`, `fserde_struct_meta`, and `fserde_sql_session`
  !> instances (covering active, idle, and borrowed states).
  !> @param out_rc Receives `0` on success.
  SUBROUTINE exercise_raii_scope_destructors(out_rc)
    INTEGER(INT32), INTENT(OUT) :: out_rc
    TYPE(fserde_json) :: j_live, j_idle
    TYPE(fserde_enum_meta) :: e_live, e_idle
    TYPE(fserde_struct_meta) :: s_live, s_idle
    TYPE(fserde_sql_session) :: db_live, db_idle, db_borrowed

    IF (j_idle%handle /= 0_INT32 .OR. e_idle%handle /= 0_INT32 .OR. &
        s_idle%handle /= 0_INT32 .OR. C_ASSOCIATED(db_idle%db_ptr)) THEN
      out_rc = fortran_serde_error_validation_failed
      RETURN
    END IF
    out_rc = j_live%parse('{"final":true}')
    IF (out_rc /= fortran_serde_ok) RETURN
    out_rc = e_live%create('FinalEnum', fortran_serde_case_none, .FALSE.)
    IF (out_rc /= fortran_serde_ok) RETURN
    out_rc = s_live%create('FinalStruct', 16_INT32, fortran_serde_case_none)
    IF (out_rc /= fortran_serde_ok) RETURN
    out_rc = db_live%open(':memory:')
    IF (out_rc /= fortran_serde_ok) RETURN
    out_rc = db_borrowed%borrow_orm_db(db_live%db_ptr)
  END SUBROUTINE exercise_raii_scope_destructors

END PROGRAM test_era_12_fortran_2023
