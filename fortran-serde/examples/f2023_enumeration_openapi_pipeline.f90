!> @file f2023_enumeration_openapi_pipeline.f90
!> @brief Fortran 2023 runnable example (`MODULE fortran_serde`) demonstrating
!> strongly-typed `ENUMERATION TYPE` <-> string, zero-copy string views,
!> OpenAPI 3.2 validation, RFC 6902 JSON Patch on structs, and 5-dialect SQL.
PROGRAM f2023_enumeration_openapi_pipeline
  USE, INTRINSIC :: ISO_C_BINDING
  USE fortran_serde
  IMPLICIT NONE (TYPE, EXTERNAL)

  TYPE(fserde_enum_meta) :: http_meta
  TYPE(fserde_struct_meta) :: smeta
  TYPE(fserde_json) :: jschema, jbefore, jafter, jpatch
  TYPE(fserde2018_kv_row_t), TARGET :: live_dto, target_dto
  TYPE(fserde2023_http_method_t) :: method
  CHARACTER(KIND=C_CHAR), DIMENSION(:), POINTER :: view
  CHARACTER(LEN=:), ALLOCATABLE :: jcs_out, pg_sql, db2_sql
  INTEGER(INT32) :: rc, vlen

  rc = fserde2023_http_enum_init(http_meta)
  rc = fserde2023_http_from_str(http_meta, 'DEL', method)
  IF (.NOT. fserde2023_is_success(rc) .OR. &
      fserde2023_http_ordinal(method) /= 4) STOP 1

  rc = fserde2023_enum_str_view(http_meta, 4_INT32, view, vlen)
  IF (rc /= fortran_serde_ok .OR. vlen /= 6 .OR. view(1) /= 'D') STOP 2

  rc = fserde2018_kv_row_meta_init('metrics_v1', smeta)
  rc = smeta%to_schema(jschema)
  live_dto = fserde2018_kv_row_t(501, 1, 3.125_C_DOUBLE)
  target_dto = fserde2018_kv_row_t(501, 2, 6.250_C_DOUBLE)

  rc = smeta%to_json_val(C_LOC(live_dto), jbefore)
  rc = smeta%to_json_val(C_LOC(target_dto), jafter)
  IF (fserde2023_schema_validate(jschema, jbefore) /= fortran_serde_ok) STOP 3

  rc = fserde2023_json_diff_rfc6902(jbefore, jafter, jpatch)
  rc = fserde2023_struct_apply_rfc6902(smeta, C_LOC(live_dto), jpatch)
  IF (rc /= fortran_serde_ok .OR. live_dto%status /= 2) STOP 4

  rc = fserde2023_canonical_jcs(jafter, jcs_out)
  IF (rc /= fortran_serde_ok .OR. LEN(jcs_out) < 10) STOP 5

  rc = fserde2023_render_sql_dml(fortran_serde_dialect_postgres, &
      fortran_serde_sql_dml_upsert, smeta, C_LOC(live_dto), pg_sql)
  rc = fserde2023_render_sql_dml(fortran_serde_dialect_db2, &
      fortran_serde_sql_dml_upsert, smeta, C_LOC(live_dto), db2_sql)
  IF (rc /= fortran_serde_ok .OR. INDEX(pg_sql, 'ON CONFLICT') == 0 .OR. &
      INDEX(db2_sql, 'MERGE INTO') == 0) STOP 6
END PROGRAM f2023_enumeration_openapi_pipeline
