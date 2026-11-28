!> @file fortran_serde_f2023.f90
!> @module fortran_serde_f2023
!> @brief ISO/IEC 1539-1:2023 Fortran 2023 SDK featuring `F_C_STRING` (`ASIS`),
!> zero-copy C character pointer views (`C_F_STRPOINTER` / `C_F_POINTER`),
!> strongly-typed Fortran 2023 `ENUMERATION TYPE` <-> `CHARACTER` / JSON / SQL
!> serde, feature-probed `SIMPLE` procedures, RFC 6902 JSON Patch on structs,
!> and Canonical RFC 8785 JCS.
#if defined(FORTRAN_SERDE_HAS_F2023_SIMPLE)
#define FSERDE_SIMPLE SIMPLE
#else
#define FSERDE_SIMPLE PURE
#endif

MODULE fortran_serde_f2023
  USE, INTRINSIC :: ISO_C_BINDING
  USE fortran_serde_f2018
  USE fortran_serde_c, ONLY: fortran_serde_json_parse_buf, &
      fortran_serde_json_get_str_ptr, fortran_serde_enum_to_str_ptr, &
      fortran_serde_json_patch_diff, fortran_serde_json_patch_apply, &
      fortran_serde_json_schema_validate, fortran_serde_struct_apply_patch, &
      fortran_serde_struct_diff_merge_patch, &
      fortran_serde_struct_to_form_urlencoded, &
      fortran_serde_struct_from_form_urlencoded, &
      fortran_serde_sql_struct_render_dml, fortran_serde_sql_ddl_to_struct, &
      fortran_serde_error_null_pointer, fortran_serde_error_schema_invalid
  IMPLICIT NONE (TYPE, EXTERNAL)
  PRIVATE

  PUBLIC :: INT8, INT16, INT32, INT64, REAL32, REAL64
  PUBLIC :: fortran_serde_ok, fortran_serde_error_not_found
  PUBLIC :: fortran_serde_error_validation_failed
  PUBLIC :: fortran_serde_error_unknown_enum_variant
  PUBLIC :: fortran_serde_error_schema_invalid
  PUBLIC :: fortran_serde_case_none, fortran_serde_case_camelcase
  PUBLIC :: fortran_serde_case_snakecase, fortran_serde_case_kebabcase
  PUBLIC :: fortran_serde_dialect_sqlite, fortran_serde_dialect_postgres
  PUBLIC :: fortran_serde_dialect_mysql, fortran_serde_dialect_db2
  PUBLIC :: fortran_serde_dialect_odbc
  PUBLIC :: fortran_serde_fkind_i32, fortran_serde_fkind_i64
  PUBLIC :: fortran_serde_fkind_f64, fortran_serde_fkind_bool
  PUBLIC :: fortran_serde_fkind_fstr, fortran_serde_fkind_enum
  PUBLIC :: fortran_serde_sql_dml_insert, fortran_serde_sql_dml_upsert
  PUBLIC :: fortran_serde_sql_dml_update, fortran_serde_sql_dml_delete
  PUBLIC :: fortran_serde_order_col_major, fortran_serde_order_row_major
  PUBLIC :: fserde_json, fserde_enum_meta, fserde_struct_meta
  PUBLIC :: fserde_sql_session, fserde_byte_offset
  PUBLIC :: fserde2008_mat_to_json, fserde2008_mat_from_json
  PUBLIC :: fserde2008_sql_insert_mat, fserde2008_sql_query_mat
  PUBLIC :: fserde2008_vec_to_json, fserde2008_vec_from_json
  PUBLIC :: fserde2008_enum_vec_to_str, fserde2008_enum_vec_from_str
  PUBLIC :: fserde2018_kv_row_t
  PUBLIC :: fserde2018_json_parse, fserde2018_json_serialize
  PUBLIC :: fserde2018_array_to_json, fserde2018_array_from_json_slice
  PUBLIC :: fserde2018_vec_from_json_alloc, fserde2018_sql_insert_slice
  PUBLIC :: fserde2018_sql_query_vec_f64_alloc
  PUBLIC :: fserde2018_sql_query_vec_i32_alloc
  PUBLIC :: fserde2018_sql_insert_structs, fserde2018_kv_row_meta_init
  PUBLIC :: fserde2018_hydrate_kv_rows_sql, fserde2018_hydrate_kv_rows_json

#if defined(FORTRAN_SERDE_HAS_F2023_ENUMERATION_TYPE)
  !> @type fserde2023_http_method_t
  !> @brief Native Fortran 2023 strongly-typed `ENUMERATION TYPE` for HTTP/REST
  !> verb serde (`GET`, `POST`, `PUT`, `PATCH`, `DELETE`, `OTHER`).
  ENUMERATION TYPE, PUBLIC :: fserde2023_http_method_t
    !> @brief HTTP `GET` verb (`0`).
    ENUMERATOR :: FSERDE_HTTP_GET
    !> @brief HTTP `POST` verb (`1`).
    ENUMERATOR :: FSERDE_HTTP_POST
    !> @brief HTTP `PUT` verb (`2`).
    ENUMERATOR :: FSERDE_HTTP_PUT
    !> @brief HTTP `PATCH` verb (`3`).
    ENUMERATOR :: FSERDE_HTTP_PATCH
    !> @brief HTTP `DELETE` verb (`4`).
    ENUMERATOR :: FSERDE_HTTP_DELETE
    !> @brief Fallback `@serde(other)` HTTP verb (`5`).
    ENUMERATOR :: FSERDE_HTTP_OTHER
  END ENUMERATION TYPE fserde2023_http_method_t
#else
  !> @type fserde2023_http_method_t
  !> @brief Strongly-typed `BIND(C)` enumeration wrapper matching Fortran 2023
  !> `ENUMERATION TYPE` semantics when host compiler lacks native syntax.
  TYPE, BIND(C), PUBLIC :: fserde2023_http_method_t
    !> @brief Underlying strongly-typed ordinal (`0..5`).
    INTEGER(C_INT32_T) :: ordinal = 0_C_INT32_T
  END TYPE fserde2023_http_method_t

  !> @brief HTTP `GET` verb (`0`).
  TYPE(fserde2023_http_method_t), PARAMETER, PUBLIC :: FSERDE_HTTP_GET = &
      fserde2023_http_method_t(0_C_INT32_T)
  !> @brief HTTP `POST` verb (`1`).
  TYPE(fserde2023_http_method_t), PARAMETER, PUBLIC :: FSERDE_HTTP_POST = &
      fserde2023_http_method_t(1_C_INT32_T)
  !> @brief HTTP `PUT` verb (`2`).
  TYPE(fserde2023_http_method_t), PARAMETER, PUBLIC :: FSERDE_HTTP_PUT = &
      fserde2023_http_method_t(2_C_INT32_T)
  !> @brief HTTP `PATCH` verb (`3`).
  TYPE(fserde2023_http_method_t), PARAMETER, PUBLIC :: FSERDE_HTTP_PATCH = &
      fserde2023_http_method_t(3_C_INT32_T)
  !> @brief HTTP `DELETE` verb (`4`).
  TYPE(fserde2023_http_method_t), PARAMETER, PUBLIC :: FSERDE_HTTP_DELETE = &
      fserde2023_http_method_t(4_C_INT32_T)
  !> @brief Fallback `@serde(other)` HTTP verb (`5`).
  TYPE(fserde2023_http_method_t), PARAMETER, PUBLIC :: FSERDE_HTTP_OTHER = &
      fserde2023_http_method_t(5_C_INT32_T)
#endif

  PUBLIC :: fserde2023_f_c_string, fserde2023_is_success
  PUBLIC :: fserde2023_enum_str_view, fserde2023_json_str_view
  PUBLIC :: fserde2023_http_enum_init
  PUBLIC :: fserde2023_http_to_str, fserde2023_http_from_str
  PUBLIC :: fserde2023_http_ordinal
  PUBLIC :: fserde2023_canonical_jcs, fserde2023_schema_validate
  PUBLIC :: fserde2023_json_diff_rfc6902, fserde2023_struct_apply_rfc6902
  PUBLIC :: fserde2023_render_sql_dml

CONTAINS

  !> @brief Feature-probed `SIMPLE`/`PURE` status check (`rc == 0`).
  !> @param rc Error code to inspect.
  !> @return `.TRUE.` if `rc == fortran_serde_ok`, else `.FALSE.`.
  FSERDE_SIMPLE ELEMENTAL FUNCTION fserde2023_is_success(rc) RESULT(ok)
    INTEGER(C_INT), INTENT(IN) :: rc
    LOGICAL :: ok
    ok = (rc == fortran_serde_ok)
  END FUNCTION fserde2023_is_success

  !> @brief Converts a Fortran character string to a NUL-terminated C string
  !> using Fortran 2023 intrinsic `F_C_STRING(..., ASIS=...)`.
  !> @param fstr Input Fortran string.
  !> @param asis Optional `.TRUE.` to preserve trailing blanks (`ASIS`).
  !> @return NUL-terminated `CHARACTER(KIND=C_CHAR, LEN=:), ALLOCATABLE`.
  PURE FUNCTION fserde2023_f_c_string(fstr, asis) RESULT(cstr)
    CHARACTER(LEN=*), INTENT(IN) :: fstr
    LOGICAL, INTENT(IN), OPTIONAL :: asis
    CHARACTER(KIND=C_CHAR, LEN=:), ALLOCATABLE :: cstr
    LOGICAL :: keep_blanks
    keep_blanks = .FALSE.
    IF (PRESENT(asis)) keep_blanks = asis
#if defined(FORTRAN_SERDE_HAS_F2023_F_C_STRING)
    cstr = F_C_STRING(fstr, ASIS=keep_blanks)
#else
    IF (keep_blanks) THEN
      cstr = fstr // C_NULL_CHAR
    ELSE
      cstr = TRIM(fstr) // C_NULL_CHAR
    END IF
#endif
  END FUNCTION fserde2023_f_c_string

  !> @brief Extracts the underlying `INTEGER(C_INT32_T)` ordinal of a
  !> `fserde2023_http_method_t` enumeration value.
  !> @param method Input enumeration value.
  !> @return Integer ordinal (`0..5`).
  FSERDE_SIMPLE ELEMENTAL FUNCTION fserde2023_http_ordinal(method) RESULT(ord)
    TYPE(fserde2023_http_method_t), INTENT(IN) :: method
    INTEGER(C_INT32_T) :: ord
#if defined(FORTRAN_SERDE_HAS_F2023_ENUMERATION_TYPE)
    ord = INT(method, KIND=C_INT32_T)
#else
    ord = method%ordinal
#endif
  END FUNCTION fserde2023_http_ordinal

  !> @brief Returns a zero-copy character array pointer view (`1..out_len`) over
  !> the C wire string of an enum variant (`C_F_STRPOINTER` / `C_F_POINTER`).
  !> @param emeta Active `fserde_enum_meta` owner.
  !> @param int_val Enumerator integer code.
  !> @param out_chars Receives zero-copy pointer view (`1..out_len`).
  !> @param out_len Receives exact byte length.
  !> @return `fortran_serde_ok` or `UNKNOWN_ENUM_VARIANT`.
  FUNCTION fserde2023_enum_str_view(emeta, int_val, out_chars, out_len) &
      RESULT(rc)
    TYPE(fserde_enum_meta), INTENT(IN) :: emeta
    INTEGER(C_INT32_T), INTENT(IN) :: int_val
    CHARACTER(KIND=C_CHAR), DIMENSION(:), POINTER, INTENT(OUT) :: out_chars
    INTEGER(C_INT32_T), INTENT(OUT) :: out_len
    TYPE(C_PTR) :: cptr
    INTEGER(C_INT) :: rc
    NULLIFY(out_chars)
    out_len = 0_C_INT32_T
    rc = fortran_serde_enum_to_str_ptr(emeta%handle, int_val, cptr, out_len)
    IF (rc == fortran_serde_ok .AND. C_ASSOCIATED(cptr)) THEN
      CALL C_F_POINTER(cptr, out_chars, [INT(out_len)])
    END IF
  END FUNCTION fserde2023_enum_str_view

  !> @brief Returns a zero-copy character array pointer view (`1..out_len`) over
  !> the internal UTF-8 buffer of a `JSONString` node!
  !> @param jstr_node `fserde_json` string handle.
  !> @param out_chars Receives zero-copy pointer view (`1..out_len`).
  !> @param out_len Receives exact byte length (embedded-`NUL` safe!).
  !> @return `fortran_serde_ok` or error code.
  FUNCTION fserde2023_json_str_view(jstr_node, out_chars, out_len) RESULT(rc)
    TYPE(fserde_json), INTENT(IN) :: jstr_node
    CHARACTER(KIND=C_CHAR), DIMENSION(:), POINTER, INTENT(OUT) :: out_chars
    INTEGER(C_INT32_T), INTENT(OUT) :: out_len
    TYPE(C_PTR) :: cptr
    INTEGER(C_INT) :: rc
    NULLIFY(out_chars)
    out_len = 0_C_INT32_T
    rc = fortran_serde_json_get_str_ptr(jstr_node%handle, cptr, out_len)
    IF (rc == fortran_serde_ok .AND. C_ASSOCIATED(cptr)) THEN
      CALL C_F_POINTER(cptr, out_chars, [INT(out_len)])
    END IF
  END FUNCTION fserde2023_json_str_view

  !> @brief Registers the `fserde2023_http_method_t` enumeration descriptor
  !> (`UPPERCASE` wire names + lowercase aliases + `@serde(other)` fallback).
  !> @param out_emeta Receives configured `fserde_enum_meta`.
  !> @return `fortran_serde_ok` or error code.
  FUNCTION fserde2023_http_enum_init(out_emeta) RESULT(rc)
    TYPE(fserde_enum_meta), INTENT(INOUT) :: out_emeta
    INTEGER(C_INT) :: rc
    INTEGER(C_INT32_T) :: idx
    rc = out_emeta%create('HttpMethod', 2_C_INT, .TRUE.)
    IF (rc == fortran_serde_ok) THEN
      rc = out_emeta%add_variant('GET', fserde2023_http_ordinal(FSERDE_HTTP_GET), out_idx=idx)
    END IF
    IF (rc == fortran_serde_ok) THEN
      rc = out_emeta%add_variant('POST', fserde2023_http_ordinal(FSERDE_HTTP_POST), out_idx=idx)
    END IF
    IF (rc == fortran_serde_ok) THEN
      rc = out_emeta%add_variant('PUT', fserde2023_http_ordinal(FSERDE_HTTP_PUT), out_idx=idx)
    END IF
    IF (rc == fortran_serde_ok) THEN
      rc = out_emeta%add_variant('PATCH', fserde2023_http_ordinal(FSERDE_HTTP_PATCH), out_idx=idx)
    END IF
    IF (rc == fortran_serde_ok) THEN
      rc = out_emeta%add_variant('DELETE', fserde2023_http_ordinal(FSERDE_HTTP_DELETE), out_idx=idx)
      IF (rc == fortran_serde_ok) rc = out_emeta%add_alias(idx, 'DEL')
    END IF
    IF (rc == fortran_serde_ok) THEN
      rc = out_emeta%add_variant('OTHER', fserde2023_http_ordinal(FSERDE_HTTP_OTHER), out_idx=idx)
      IF (rc == fortran_serde_ok) rc = out_emeta%set_other(idx)
    END IF
  END FUNCTION fserde2023_http_enum_init

  !> @brief Converts `fserde2023_http_method_t` to `CHARACTER(LEN=:), ALLOCATABLE`.
  !> @param emeta Initialized `HttpMethod` `fserde_enum_meta`.
  !> @param method Input enumeration value.
  !> @param out_str Receives wire string (`"GET"`, `"POST"`, etc.).
  !> @return `fortran_serde_ok` or error code.
  FUNCTION fserde2023_http_to_str(emeta, method, out_str) RESULT(rc)
    TYPE(fserde_enum_meta), INTENT(IN) :: emeta
    TYPE(fserde2023_http_method_t), INTENT(IN) :: method
    CHARACTER(LEN=:), ALLOCATABLE, INTENT(OUT) :: out_str
    INTEGER(C_INT) :: rc
    rc = emeta%to_str(fserde2023_http_ordinal(method), out_str)
  END FUNCTION fserde2023_http_to_str

  !> @brief Parses a wire string into `fserde2023_http_method_t`.
  !> @param emeta Initialized `HttpMethod` `fserde_enum_meta`.
  !> @param wire_str Input HTTP verb string.
  !> @param out_method Receives matched `fserde2023_http_method_t`.
  !> @return `fortran_serde_ok` or error code.
  FUNCTION fserde2023_http_from_str(emeta, wire_str, out_method) RESULT(rc)
    TYPE(fserde_enum_meta), INTENT(IN) :: emeta
    CHARACTER(LEN=*), INTENT(IN) :: wire_str
    TYPE(fserde2023_http_method_t), INTENT(OUT) :: out_method
    INTEGER(C_INT) :: rc
    INTEGER(C_INT32_T) :: ord
    rc = emeta%from_str(wire_str, ord)
#if defined(FORTRAN_SERDE_HAS_F2023_ENUMERATION_TYPE)
    SELECT CASE (ord)
    CASE (0)
      out_method = FSERDE_HTTP_GET
    CASE (1)
      out_method = FSERDE_HTTP_POST
    CASE (2)
      out_method = FSERDE_HTTP_PUT
    CASE (3)
      out_method = FSERDE_HTTP_PATCH
    CASE (4)
      out_method = FSERDE_HTTP_DELETE
    CASE DEFAULT
      out_method = FSERDE_HTTP_OTHER
    END SELECT
#else
    out_method%ordinal = ord
#endif
  END FUNCTION fserde2023_http_from_str

  !> @brief Serializes `jdoc` into Canonical JSON (RFC 8785 JCS).
  !> @param jdoc Source `fserde_json`.
  !> @param out_jcs Receives deterministic RFC 8785 JCS string.
  !> @return `fortran_serde_ok` or error code.
  FUNCTION fserde2023_canonical_jcs(jdoc, out_jcs) RESULT(rc)
    TYPE(fserde_json), INTENT(IN) :: jdoc
    CHARACTER(LEN=:), ALLOCATABLE, INTENT(OUT) :: out_jcs
    INTEGER(C_INT) :: rc
    rc = jdoc%serialize(out_jcs, 2_C_INT32_T)
  END FUNCTION fserde2023_canonical_jcs

  !> @brief Validates `jinstance` against OpenAPI 3.2 / Draft 2020-12 `jschema`.
  !> @param jschema Schema `fserde_json` object.
  !> @param jinstance Instance `fserde_json` value.
  !> @return `fortran_serde_ok` or `fortran_serde_error_schema_invalid`.
  FUNCTION fserde2023_schema_validate(jschema, jinstance) RESULT(rc)
    TYPE(fserde_json), INTENT(IN) :: jschema
    TYPE(fserde_json), INTENT(IN) :: jinstance
    INTEGER(C_INT) :: rc
    rc = fortran_serde_json_schema_validate(jschema%handle, jinstance%handle)
  END FUNCTION fserde2023_schema_validate

  !> @brief Computes an RFC 6902 JSON Patch array transforming `jsrc` -> `jdst`.
  !> @param jsrc Source `fserde_json`.
  !> @param jdst Target `fserde_json`.
  !> @param out_patch Receives `fserde_json` array of RFC 6902 patch ops.
  !> @return `fortran_serde_ok` or error code.
  FUNCTION fserde2023_json_diff_rfc6902(jsrc, jdst, out_patch) RESULT(rc)
    TYPE(fserde_json), INTENT(IN) :: jsrc
    TYPE(fserde_json), INTENT(IN) :: jdst
    TYPE(fserde_json), INTENT(OUT) :: out_patch
    INTEGER(C_INT) :: rc
    rc = fortran_serde_json_patch_diff(jsrc%handle, jdst%handle, &
        out_patch%handle)
  END FUNCTION fserde2023_json_diff_rfc6902

  !> @brief Applies an RFC 6902 JSON Patch (`jpatch`) directly onto a live
  !> `TYPE, BIND(C)` struct (`struct_ptr`)!
  !> @param smeta Struct reflection descriptor.
  !> @param struct_ptr `C_LOC(struct_instance)`.
  !> @param jpatch `fserde_json` array of RFC 6902 patch operations.
  !> @return `fortran_serde_ok`, `PATCH_TEST_FAILED`, or error code.
  FUNCTION fserde2023_struct_apply_rfc6902(smeta, struct_ptr, jpatch) &
      RESULT(rc)
    TYPE(fserde_struct_meta), INTENT(IN) :: smeta
    TYPE(C_PTR), INTENT(IN) :: struct_ptr
    TYPE(fserde_json), INTENT(IN) :: jpatch
    INTEGER(C_INT) :: rc
    rc = fortran_serde_struct_apply_patch(smeta%handle, struct_ptr, &
        0_C_INT32_T, jpatch%handle, 1_C_INT32_T)
  END FUNCTION fserde2023_struct_apply_rfc6902

  !> @brief Renders parameterized SQL (`INSERT`, `UPSERT`, `UPDATE`, `DELETE`,
  !> `SELECT_PK`, `SELECT_ALL`) for any of the 5 dialects (`SQLite`, `Postgres`,
  !> `MySQL`, `Db2`, `ODBC`) into `CHARACTER(LEN=:), ALLOCATABLE`.
  !> @param dialect Target SQL dialect (`0..4`).
  !> @param op DML operation (`fortran_serde_sql_dml_*`).
  !> @param smeta Struct reflection descriptor.
  !> @param struct_ptr `C_LOC(struct_instance)` (or `C_NULL_PTR` for `SELECT_ALL`).
  !> @param out_sql Receives rendered SQL statement.
  !> @return `fortran_serde_ok` or error code.
  FUNCTION fserde2023_render_sql_dml(dialect, op, smeta, struct_ptr, out_sql) &
      RESULT(rc)
    INTEGER(C_INT), INTENT(IN) :: dialect
    INTEGER(C_INT), INTENT(IN) :: op
    TYPE(fserde_struct_meta), INTENT(IN) :: smeta
    TYPE(C_PTR), INTENT(IN) :: struct_ptr
    CHARACTER(LEN=:), ALLOCATABLE, INTENT(OUT) :: out_sql
    CHARACTER(LEN=4096) :: buf
    INTEGER(C_INT32_T) :: slen
    INTEGER(C_INT) :: rc
    slen = 0_C_INT32_T
    rc = fortran_serde_sql_struct_render_dml(dialect, op, smeta%handle, &
        struct_ptr, 0_C_INT32_T, 0_C_INT32_T, buf, 4096_C_INT32_T, slen)
    IF (rc == fortran_serde_ok) THEN
      out_sql = buf(1:slen)
    ELSE
      ALLOCATE(CHARACTER(LEN=0) :: out_sql)
    END IF
  END FUNCTION fserde2023_render_sql_dml

END MODULE fortran_serde_f2023
