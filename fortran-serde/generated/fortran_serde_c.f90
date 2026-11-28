!> @file fortran_serde_c.f90
!> @module fortran_serde_c
!> @brief Auto-generated Fortran 2003+ (ISO_C_BINDING) bindings for fortran_serde.
MODULE fortran_serde_c
  USE, INTRINSIC :: ISO_C_BINDING
  IMPLICIT NONE

  ! Maximum base-10 digits in fortran_serde_decimal_t.
  INTEGER(C_INT64_T), PARAMETER :: fortran_serde_decimal_max_digits = 38_C_INT64_T

  ! Maximum active 31-bit tagged handle slots.
  INTEGER(C_INT64_T), PARAMETER :: fortran_serde_handle_cap = 256_C_INT64_T

  ! Maximum Fortran array rank in ISO/IEC TS 29113.
  INTEGER(C_INT64_T), PARAMETER :: fortran_serde_cfi_max_rank = 15_C_INT64_T

  ! Semantic version string of the fortran-serde library.
  CHARACTER(LEN=*), PARAMETER :: fortran_serde_version_str = "0.1.0"

  ! @brief ABI-stable 128-bit signed integer POD structure (`BIND(C)`).
  TYPE, BIND(C) :: fortran_serde_i128
    ! @brief Lower 64 bits (unsigned).
    INTEGER(C_INT64_T) :: low
    ! @brief Upper 64 bits (signed two's complement).
    INTEGER(C_INT64_T) :: high
  END TYPE fortran_serde_i128

  ! @brief ABI-stable 128-bit unsigned integer POD structure (`BIND(C)`).
  TYPE, BIND(C) :: fortran_serde_u128
    ! @brief Lower 64 bits.
    INTEGER(C_INT64_T) :: low
    ! @brief Upper 64 bits.
    INTEGER(C_INT64_T) :: high
  END TYPE fortran_serde_u128

  ! @brief ABI-stable single-precision complex number POD structure (`BIND(C)`).
  TYPE, BIND(C) :: fortran_serde_complex64
    ! @brief Real part (`REAL*4` / `C_FLOAT`).
    REAL(C_FLOAT) :: re
    ! @brief Imaginary part (`REAL*4` / `C_FLOAT`).
    REAL(C_FLOAT) :: im
  END TYPE fortran_serde_complex64

  ! @brief ABI-stable double-precision complex number POD structure (`BIND(C)`).
  TYPE, BIND(C) :: fortran_serde_complex128
    ! @brief Real part (`DOUBLE PRECISION` / `C_DOUBLE`).
    REAL(C_DOUBLE) :: re
    ! @brief Imaginary part (`DOUBLE PRECISION` / `C_DOUBLE`).
    REAL(C_DOUBLE) :: im
  END TYPE fortran_serde_complex128

  ! @brief ABI-stable exact 38-digit base-10 fixed-point decimal POD (`BIND(C)`
  ! layout matching `fortran_orm_decimal_t`: 44 bytes).
  TYPE, BIND(C) :: fortran_serde_decimal
    ! @brief `0` for non-negative, `1` for negative (`0` is always `0`).
    INTEGER(C_INT8_T) :: sign
    ! @brief Active precision in digits (`1..38`).
    INTEGER(C_INT8_T) :: precision
    ! @brief Fractional digits after radix point (`0..38`).
    INTEGER(C_INT8_T) :: scale
    ! @brief Unpacked base-10 digits (`0..9`), least-significant at index 0.
    INTEGER(C_INT8_T), DIMENSION(38) :: digits
    ! @brief Explicit reserved padding bytes (`0`) for 4-byte alignment.
    INTEGER(C_INT8_T), DIMENSION(3) :: reserved
  END TYPE fortran_serde_decimal

  ! @brief Canonical error enumeration unifying `cdd_c_error_t`, `c_orm_error_t`,
  ! JSON/Struct/Enum/SQL serde errors, and Fortran FFI / handle diagnostics.
  ENUM, BIND(C)
    ! @brief Operation succeeded (`0`).
    ENUMERATOR :: fortran_serde_ok = 0_C_INT
    ! @brief Out-of-memory heap allocation failure.
    ENUMERATOR :: fortran_serde_error_memory = 1_C_INT
    ! @brief Invalid argument value or malformed option.
    ENUMERATOR :: fortran_serde_error_invalid_argument = 2_C_INT
    ! @brief Filesystem or stream input/output error.
    ENUMERATOR :: fortran_serde_error_io = 3_C_INT
    ! @brief Host OS or driver system error.
    ENUMERATOR :: fortran_serde_error_system = 4_C_INT
    ! @brief Requested key, path, variant, type, or SQL row not found.
    ENUMERATOR :: fortran_serde_error_not_found = 5_C_INT
    ! @brief JSON, NDJSON, Pointer, JSONPath, form, or SQL syntax parse error.
    ENUMERATOR :: fortran_serde_error_parse = 6_C_INT
    ! @brief Database SQL preparation or DDL/DML compilation failure.
    ENUMERATOR :: fortran_serde_error_sql = 7_C_INT
    ! @brief Prepared statement parameter binding failure.
    ENUMERATOR :: fortran_serde_error_bind = 8_C_INT
    ! @brief Prepared statement step or execution failure.
    ENUMERATOR :: fortran_serde_error_step = 9_C_INT
    ! @brief Primary-key, unique, foreign-key, or CHECK constraint violation.
    ENUMERATOR :: fortran_serde_error_constraint = 10_C_INT
    ! @brief Database transaction begin/commit/rollback/deadlock failure.
    ENUMERATOR :: fortran_serde_error_transaction = 11_C_INT
    ! @brief Exact 38-digit decimal overflow, syntax, or inexact loss.
    ENUMERATOR :: fortran_serde_error_decimal_overflow = 12_C_INT
    ! @brief EBCDIC / codepage transcoding failure.
    ENUMERATOR :: fortran_serde_error_ebcdic = 13_C_INT
    ! @brief Unsupported dialect, selector, or feature combination.
    ENUMERATOR :: fortran_serde_error_not_supported = 14_C_INT
    ! @brief JSON, struct field, or SQL column runtime type mismatch.
    ENUMERATOR :: fortran_serde_error_type_mismatch = 15_C_INT
    ! @brief 1-based Fortran index or numeric value out of valid bounds.
    ENUMERATOR :: fortran_serde_error_out_of_range = 16_C_INT
    ! @brief Numeric narrowing or buffer size arithmetic overflow.
    ENUMERATOR :: fortran_serde_error_overflow = 17_C_INT
    ! @brief Unrecognized enum wire string or integer code without `other`.
    ENUMERATOR :: fortran_serde_error_unknown_enum_variant = 18_C_INT
    ! @brief Required non-nullable struct field missing or unknown field denied.
    ENUMERATOR :: fortran_serde_error_missing_required_field = 19_C_INT
    ! @brief Field constraint validation failure (min/max/length/pattern).
    ENUMERATOR :: fortran_serde_error_validation_failed = 20_C_INT
    ! @brief JSON Schema Draft 2020-12 / OpenAPI 3.2 validation failure.
    ENUMERATOR :: fortran_serde_error_schema_invalid = 21_C_INT
    ! @brief RFC 6902 JSON Patch `test` operation assertion failed.
    ENUMERATOR :: fortran_serde_error_patch_test_failed = 22_C_INT
    ! @brief SQL result-set or matrix column count/name mismatch.
    ENUMERATOR :: fortran_serde_error_column_mismatch = 23_C_INT
    ! @brief Query row count exceeded caller fixed-capacity Fortran array.
    ENUMERATOR :: fortran_serde_error_row_count_exceeded = 24_C_INT
    ! @brief Caller byte/element buffer capacity too small.
    ENUMERATOR :: fortran_serde_error_buffer_too_small = 25_C_INT
    ! @brief Fixed-length Fortran CHARACTER or Hollerith output truncated.
    ENUMERATOR :: fortran_serde_error_truncation = 26_C_INT
    ! @brief Unexpected NULL pointer passed to C89 FFI entry point.
    ENUMERATOR :: fortran_serde_error_null_pointer = 27_C_INT
    ! @brief Zero, negative, or out-of-range integer/opaque handle.
    ENUMERATOR :: fortran_serde_error_invalid_handle = 28_C_INT
    ! @brief Use-after-free or double-free detected via handle generation.
    ENUMERATOR :: fortran_serde_error_stale_handle = 29_C_INT
    ! @brief Handle tag does not match expected resource kind.
    ENUMERATOR :: fortran_serde_error_bad_handle_tag = 30_C_INT
    ! @brief Tagged handle slot table exhausted (`FORTRAN_SERDE_HANDLE_CAP`).
    ENUMERATOR :: fortran_serde_error_handle_table_full = 31_C_INT
    ! @brief Invalid character code (`< 0` or `> 255`) in A1/A4 Hollerith array.
    ENUMERATOR :: fortran_serde_error_hollerith_decode = 32_C_INT
    ! @brief TS 29113 `CFI_cdesc_t` rank does not match expected rank.
    ENUMERATOR :: fortran_serde_error_descriptor_rank = 33_C_INT
    ! @brief TS 29113 `CFI_cdesc_t` type/elem_len/attribute invalid.
    ENUMERATOR :: fortran_serde_error_descriptor_type = 34_C_INT
    ! @brief Illegal detach or mutation of a borrowed non-owning handle.
    ENUMERATOR :: fortran_serde_error_ownership_violation = 35_C_INT
  END ENUM

  ! @brief Resource tag discriminators encoded into bits `16..20` of every
  ! 31-bit `fortran-serde` handle.
  ENUM, BIND(C)
    ! @brief Wildcard tag (`0`) matching any active handle during inspection.
    ENUMERATOR :: fortran_serde_htag_any = 0_C_INT
    ! @brief `JSON_Value *` DOM value (`1`).
    ENUMERATOR :: fortran_serde_htag_json_val = 1_C_INT
    ! @brief `JSON_Object *` DOM object view (`2`).
    ENUMERATOR :: fortran_serde_htag_json_obj = 2_C_INT
    ! @brief `JSON_Array *` DOM array view (`3`).
    ENUMERATOR :: fortran_serde_htag_json_arr = 3_C_INT
    ! @brief `struct cdd_json_push_parser *` streaming parser (`4`).
    ENUMERATOR :: fortran_serde_htag_push_parser = 4_C_INT
    ! @brief `fortran_serde_struct_meta_t *` reflection descriptor (`5`).
    ENUMERATOR :: fortran_serde_htag_struct_meta = 5_C_INT
    ! @brief `fortran_serde_record_t *` slot-bound legacy record (`6`).
    ENUMERATOR :: fortran_serde_htag_record_binding = 6_C_INT
    ! @brief `fortran_serde_enum_meta_t *` enum reflection descriptor (`7`).
    ENUMERATOR :: fortran_serde_htag_enum_meta = 7_C_INT
    ! @brief `cdd_c_abstract_struct_t *` dynamic dictionary (`8`).
    ENUMERATOR :: fortran_serde_htag_abstract_struct = 8_C_INT
    ! @brief `cdd_c_abstract_struct_array_t *` dynamic row array (`9`).
    ENUMERATOR :: fortran_serde_htag_abstract_array = 9_C_INT
    ! @brief `struct sql_table_t *` parsed SQL DDL table AST (`10`).
    ENUMERATOR :: fortran_serde_htag_sql_table_ast = 10_C_INT
    ! @brief `struct CddCQueryProjection *` parsed SQL projection (`11`).
    ENUMERATOR :: fortran_serde_htag_sql_projection = 11_C_INT
    ! @brief `fortran_serde_sql_params_t *` bound SQL parameter list (`12`).
    ENUMERATOR :: fortran_serde_htag_sql_batch_bind = 12_C_INT
    ! @brief `cdd_c_hydrate_router_t *` query-hash hydration router (`13`).
    ENUMERATOR :: fortran_serde_htag_hydrate_router = 13_C_INT
  END ENUM

  ! @brief Serde identifier case transformation rules matching `CddSerdeCaseRule`
  ! in `../cdd-c` (`0..9`).
  ENUM, BIND(C)
    ! @brief Preserve original identifier verbatim (`0`).
    ENUMERATOR :: fortran_serde_case_none = 0_C_INT
    ! @brief `lowercase` (`1`).
    ENUMERATOR :: fortran_serde_case_lowercase = 1_C_INT
    ! @brief `UPPERCASE` (`2`).
    ENUMERATOR :: fortran_serde_case_uppercase = 2_C_INT
    ! @brief `PascalCase` (`3`).
    ENUMERATOR :: fortran_serde_case_pascalcase = 3_C_INT
    ! @brief `camelCase` (`4`).
    ENUMERATOR :: fortran_serde_case_camelcase = 4_C_INT
    ! @brief `snake_case` (`5`).
    ENUMERATOR :: fortran_serde_case_snakecase = 5_C_INT
    ! @brief `SCREAMING_SNAKE_CASE` (`6`).
    ENUMERATOR :: fortran_serde_case_screaming_snakecase = 6_C_INT
    ! @brief `kebab-case` (`7`).
    ENUMERATOR :: fortran_serde_case_kebabcase = 7_C_INT
    ! @brief `SCREAMING-KEBAB-CASE` (`8`).
    ENUMERATOR :: fortran_serde_case_screaming_kebabcase = 8_C_INT
    ! @brief `Train-Case` (`9`).
    ENUMERATOR :: fortran_serde_case_traincase = 9_C_INT
  END ENUM

  ! @brief JSON DOM value kind discriminator matching `JSON_Value_Type`.
  ENUM, BIND(C)
    ! @brief Invalid / error JSON node (`-1`).
    ENUMERATOR :: fortran_serde_json_error = -1_C_INT
    ! @brief JSON `null` (`1`).
    ENUMERATOR :: fortran_serde_json_null = 1_C_INT
    ! @brief JSON UTF-8 string (`2`).
    ENUMERATOR :: fortran_serde_json_string = 2_C_INT
    ! @brief JSON numeric scalar (`3`).
    ENUMERATOR :: fortran_serde_json_number = 3_C_INT
    ! @brief JSON key-value object (`4`).
    ENUMERATOR :: fortran_serde_json_object = 4_C_INT
    ! @brief JSON ordered array (`5`).
    ENUMERATOR :: fortran_serde_json_array = 5_C_INT
    ! @brief JSON boolean (`true`/`false`, `6`).
    ENUMERATOR :: fortran_serde_json_bool = 6_C_INT
  END ENUM

  ! @brief Wire element ordering for 2D matrices serialized to/from JSON arrays.
  ENUM, BIND(C)
    ! @brief Fortran column-major (`[[A(1,1)..A(M,1)], ...]`).
    ENUMERATOR :: fortran_serde_order_col_major = 0_C_INT
    ! @brief C/JSON row-major (`[[A(1,1)..A(1,N)], ...]`).
    ENUMERATOR :: fortran_serde_order_row_major = 1_C_INT
  END ENUM

  ! @brief Structured 1-based JSON syntax error location (`BIND(C)` POD).
  TYPE, BIND(C) :: fortran_serde_json_parse_err
    ! @brief 1-based line number of offending token.
    INTEGER(C_INT64_T) :: line
    ! @brief 1-based column number of offending token.
    INTEGER(C_INT64_T) :: column
    ! @brief 0-based byte offset into input buffer.
    INTEGER(C_INT64_T) :: byte_offset
  END TYPE fortran_serde_json_parse_err

  ! @brief Configurable JSON parser options (`BIND(C)` POD).
  TYPE, BIND(C) :: fortran_serde_json_parse_opts
    ! @brief Non-zero to permit `//` and block comments.
    INTEGER(C_INT32_T) :: allow_comments
    ! @brief Non-zero to permit trailing commas in objects/arrays.
    INTEGER(C_INT32_T) :: allow_trailing_commas
    ! @brief Non-zero to reject duplicate object keys.
    INTEGER(C_INT32_T) :: reject_duplicate_keys
    ! @brief Maximum nesting depth (`0` uses RFC/cdd-c default).
    INTEGER(C_INT32_T) :: max_depth
  END TYPE fortran_serde_json_parse_opts

  ! @brief Reflected Fortran struct/record field type discriminator.
  ENUM, BIND(C)
    ! @brief Signed 8-bit integer (`INTEGER(INT8)`).
    ENUMERATOR :: fortran_serde_fkind_i8 = 1_C_INT
    ! @brief Signed 16-bit integer (`INTEGER*2` / `INT16`).
    ENUMERATOR :: fortran_serde_fkind_i16 = 2_C_INT
    ! @brief Signed 32-bit integer (`INTEGER` / `INTEGER*4` / `INT32`).
    ENUMERATOR :: fortran_serde_fkind_i32 = 3_C_INT
    ! @brief Signed 64-bit integer (`INTEGER*8` / `INT64`).
    ENUMERATOR :: fortran_serde_fkind_i64 = 4_C_INT
    ! @brief Signed 128-bit integer (`fortran_serde_i128_t`).
    ENUMERATOR :: fortran_serde_fkind_i128 = 5_C_INT
    ! @brief 32-bit IEEE float (`REAL` / `REAL*4` / `REAL32`).
    ENUMERATOR :: fortran_serde_fkind_f32 = 6_C_INT
    ! @brief 64-bit IEEE double (`DOUBLE PRECISION` / `REAL*8` / `REAL64`).
    ENUMERATOR :: fortran_serde_fkind_f64 = 7_C_INT
    ! @brief Logical boolean (`LOGICAL`, 1-byte or 4-byte width).
    ENUMERATOR :: fortran_serde_fkind_bool = 8_C_INT
    ! @brief Blank-padded fixed-length Fortran `CHARACTER(LEN=N)` buffer.
    ENUMERATOR :: fortran_serde_fkind_fstr = 9_C_INT
    ! @brief NUL-terminated inline `char[N]` buffer.
    ENUMERATOR :: fortran_serde_fkind_cstr = 10_C_INT
    ! @brief Unpacked `A1` `INTEGER*4` ASCII array (`FORTRAN I & II`).
    ENUMERATOR :: fortran_serde_fkind_a1 = 11_C_INT
    ! @brief Packed `A4` Hollerith `INTEGER*4` buffer (`FORTRAN III–66`).
    ENUMERATOR :: fortran_serde_fkind_a4 = 12_C_INT
    ! @brief Double-precision complex (`fortran_serde_complex128_t`).
    ENUMERATOR :: fortran_serde_fkind_complex128 = 13_C_INT
    ! @brief Exact 38-digit decimal (`fortran_serde_decimal_t`).
    ENUMERATOR :: fortran_serde_fkind_decimal = 14_C_INT
    ! @brief Enumerated `INTEGER*4` field linked to an `ENUM_META` handle.
    ENUMERATOR :: fortran_serde_fkind_enum = 15_C_INT
    ! @brief Nested inline struct or bound child `RECORD_BINDING` handle.
    ENUMERATOR :: fortran_serde_fkind_struct = 16_C_INT
    ! @brief Fixed or count-bounded 1D `INTEGER*4` array.
    ENUMERATOR :: fortran_serde_fkind_vec_i32 = 17_C_INT
    ! @brief Fixed or count-bounded 1D `DOUBLE PRECISION` array.
    ENUMERATOR :: fortran_serde_fkind_vec_f64 = 18_C_INT
  END ENUM

  ! @brief Conditional field serialization predicate (`skip_serializing_if`).
  ENUM, BIND(C)
    ! @brief Always serialize unless `skip_ser != 0` (`0`).
    ENUMERATOR :: fortran_serde_skip_if_none = 0_C_INT
    ! @brief Omit field when companion `is_null` flag is non-zero (`1`).
    ENUMERATOR :: fortran_serde_skip_if_null = 1_C_INT
    ! @brief Omit field when trimmed string or array count is zero (`2`).
    ENUMERATOR :: fortran_serde_skip_if_empty = 2_C_INT
    ! @brief Omit field when numeric/logical value equals zero (`3`).
    ENUMERATOR :: fortran_serde_skip_if_zero = 3_C_INT
  END ENUM

  ! @brief Supported SQL target dialects matching `fortran_orm_dialect_t`.
  ENUM, BIND(C)
    ! @brief SQLite 3 (`?` placeholders, `ON CONFLICT DO UPDATE`).
    ENUMERATOR :: fortran_serde_dialect_sqlite = 0_C_INT
    ! @brief PostgreSQL (`$1..$N`, `ON CONFLICT DO UPDATE`, `= ANY($1)`).
    ENUMERATOR :: fortran_serde_dialect_postgres = 1_C_INT
    ! @brief MySQL / MariaDB (`?`, backtick identifiers, `ON DUPLICATE KEY`).
    ENUMERATOR :: fortran_serde_dialect_mysql = 2_C_INT
    ! @brief IBM Db2 (`?`, `MERGE INTO ... USING`, `CCSID`, `WITH UR`).
    ENUMERATOR :: fortran_serde_dialect_db2 = 3_C_INT
    ! @brief Generic ANSI/ISO ODBC 3.52 (`?`, `OFFSET .. FETCH NEXT`).
    ENUMERATOR :: fortran_serde_dialect_odbc = 4_C_INT
  END ENUM

  ! @brief Single-column serialization format for 1D `DOUBLE PRECISION` vectors.
  ENUM, BIND(C)
    ! @brief RFC 8259 JSON array text (`"[1.0,2.5]"`).
    ENUMERATOR :: fortran_serde_vec_col_json = 0_C_INT
    ! @brief PostgreSQL native array literal (`"{1,2.5}"`).
    ENUMERATOR :: fortran_serde_vec_col_pg_array = 1_C_INT
    ! @brief Packed IEEE-754 binary hex string (`"000000000000F03F..."`).
    ENUMERATOR :: fortran_serde_vec_col_blob_hex = 2_C_INT
  END ENUM

  ! @brief SQL statement kind for Struct/Class/Record DML rendering & execution.
  ENUM, BIND(C)
    ! @brief `INSERT INTO tbl (...) VALUES (...)`.
    ENUMERATOR :: fortran_serde_sql_dml_insert = 0_C_INT
    ! @brief Dialect-aware `UPSERT` (`ON CONFLICT` / `ON DUPLICATE` / `MERGE`).
    ENUMERATOR :: fortran_serde_sql_dml_upsert = 1_C_INT
    ! @brief `UPDATE tbl SET ... WHERE pk = ?`.
    ENUMERATOR :: fortran_serde_sql_dml_update = 2_C_INT
    ! @brief `DELETE FROM tbl WHERE pk = ?`.
    ENUMERATOR :: fortran_serde_sql_dml_delete = 3_C_INT
    ! @brief `SELECT cols FROM tbl WHERE pk = ?`.
    ENUMERATOR :: fortran_serde_sql_dml_select_pk = 4_C_INT
    ! @brief `SELECT cols FROM tbl`.
    ENUMERATOR :: fortran_serde_sql_dml_select_all = 5_C_INT
  END ENUM

  INTERFACE
    ! @brief Preserves `primary` when non-OK, otherwise returns `secondary`.
    ! @param[in] primary Primary status code.
    ! @param[in] secondary Cleanup or secondary status code.
    ! @return First non-OK `fortran_serde_error_t` code, or `FORTRAN_SERDE_OK`.
    FUNCTION fortran_serde_error_keep(primary, secondary) BIND(C, NAME="fortran_serde_error_keep") RESULT(cdd_ret_)
      IMPORT :: C_INT32_T
      IMPLICIT NONE
      INTEGER(C_INT32_T), VALUE :: primary
      INTEGER(C_INT32_T), VALUE :: secondary
      INTEGER(C_INT32_T) :: cdd_ret_
    END FUNCTION fortran_serde_error_keep

    ! @brief Translates a `cdd_c_error_t` status code into `fortran_serde_error_t`.
    ! @param[in] cdd_err Raw `cdd_c_error_t` status value.
    ! @return Mapped `fortran_serde_error_t` status value.
    FUNCTION fortran_serde_error_from_cdd(cdd_err) BIND(C, NAME="fortran_serde_error_from_cdd") RESULT(cdd_ret_)
      IMPORT :: C_INT32_T
      IMPLICIT NONE
      INTEGER(C_INT32_T), VALUE :: cdd_err
      INTEGER(C_INT32_T) :: cdd_ret_
    END FUNCTION fortran_serde_error_from_cdd

    ! @brief Translates a `c_orm_error_t` status code into `fortran_serde_error_t`.
    ! @param[in] corm_err Raw `c_orm_error_t` status value.
    ! @return Mapped `fortran_serde_error_t` status value.
    FUNCTION fortran_serde_error_from_c_orm(corm_err) BIND(C, NAME="fortran_serde_error_from_c_orm") RESULT(cdd_ret_)
      IMPORT :: C_INT32_T
      IMPLICIT NONE
      INTEGER(C_INT32_T), VALUE :: corm_err
      INTEGER(C_INT32_T) :: cdd_ret_
    END FUNCTION fortran_serde_error_from_c_orm

    ! @brief Retrieves the canonical symbolic name of a `fortran_serde_error_t`.
    ! @param[in] err Error code to inspect.
    ! @param[out] out_name Receives static NUL-terminated symbolic identifier.
    ! @return `FORTRAN_SERDE_OK` on known code, `FORTRAN_SERDE_ERROR_NULL_POINTER`
    ! if `out_name` is NULL, or `FORTRAN_SERDE_ERROR_INVALID_ARGUMENT` if unknown.
    FUNCTION fortran_serde_error_name(err, out_name) BIND(C, NAME="fortran_serde_error_name") RESULT(cdd_ret_)
      IMPORT :: C_INT32_T, C_PTR
      IMPLICIT NONE
      INTEGER(C_INT32_T), VALUE :: err
      TYPE(C_PTR), INTENT(OUT) :: out_name
      INTEGER(C_INT32_T) :: cdd_ret_
    END FUNCTION fortran_serde_error_name

    ! @brief Retrieves the high-level domain category of a `fortran_serde_error_t`.
    ! Categories: `"ok"`, `"system"`, `"parse"`, `"sql"`, `"serde"`, `"ffi"`, or
    ! `"unknown"`.
    ! @param[in] err Error code to classify.
    ! @param[out] out_category Receives static NUL-terminated category name.
    ! @return `FORTRAN_SERDE_OK` on known code, `FORTRAN_SERDE_ERROR_NULL_POINTER`
    ! if `out_category` is NULL, or `FORTRAN_SERDE_ERROR_INVALID_ARGUMENT`.
    FUNCTION fortran_serde_error_category(err, out_category) BIND(C, NAME="fortran_serde_error_category") RESULT( &
      &cdd_ret_)
      IMPORT :: C_INT32_T, C_PTR
      IMPLICIT NONE
      INTEGER(C_INT32_T), VALUE :: err
      TYPE(C_PTR), INTENT(OUT) :: out_category
      INTEGER(C_INT32_T) :: cdd_ret_
    END FUNCTION fortran_serde_error_category

    ! @brief Formats a human-readable diagnostic into a blank-padded Fortran buffer
    ! (`[CATEGORY] NAME: detail` or `[CATEGORY] NAME`).
    ! @param[in] err Error code to format.
    ! @param[in] detail Optional NUL-terminated context string (may be NULL/empty).
    ! @param[out] out_buf Destination character buffer (blank-padded).
    ! @param[in] buf_cap Capacity of `out_buf` in bytes.
    ! @param[out] out_len Optional pointer receiving logical message length.
    ! @return `FORTRAN_SERDE_OK`, `FORTRAN_SERDE_ERROR_NULL_POINTER`, or
    ! `FORTRAN_SERDE_ERROR_TRUNCATION` when formatted text exceeds `buf_cap`.
    FUNCTION fortran_serde_error_format(err, detail, out_buf, buf_cap, out_len) BIND(C,  &
      &NAME="fortran_serde_error_format") RESULT(cdd_ret_)
      IMPORT :: C_INT32_T, C_CHAR
      IMPLICIT NONE
      INTEGER(C_INT32_T), VALUE :: err
      CHARACTER(KIND=C_CHAR), DIMENSION(*), INTENT(IN) :: detail
      CHARACTER(KIND=C_CHAR), DIMENSION(*), INTENT(OUT) :: out_buf
      INTEGER(C_INT32_T), VALUE :: buf_cap
      INTEGER(C_INT32_T), INTENT(OUT) :: out_len
      INTEGER(C_INT32_T) :: cdd_ret_
    END FUNCTION fortran_serde_error_format

    ! @brief Copies the library semantic version string into a Fortran buffer.
    ! @param[out] out_buf Destination character buffer (blank-padded).
    ! @param[in] buf_cap Capacity of `out_buf` in bytes.
    ! @param[out] out_len Optional pointer receiving logical version length.
    ! @return `FORTRAN_SERDE_OK`, `FORTRAN_SERDE_ERROR_NULL_POINTER`, or
    ! `FORTRAN_SERDE_ERROR_TRUNCATION`.
    FUNCTION fortran_serde_version(out_buf, buf_cap, out_len) BIND(C, NAME="fortran_serde_version") RESULT(cdd_ret_)
      IMPORT :: C_CHAR, C_INT32_T
      IMPLICIT NONE
      CHARACTER(KIND=C_CHAR), DIMENSION(*), INTENT(OUT) :: out_buf
      INTEGER(C_INT32_T), VALUE :: buf_cap
      INTEGER(C_INT32_T), INTENT(OUT) :: out_len
      INTEGER(C_INT32_T) :: cdd_ret_
    END FUNCTION fortran_serde_version

    ! @brief Initializes allocator bridges across `fortran-serde`, `cdd-c`, and
    ! `c-orm`.
    ! @return `FORTRAN_SERDE_OK` on success.
    FUNCTION fortran_serde_alloc_init() BIND(C, NAME="fortran_serde_alloc_init") RESULT(cdd_ret_)
      IMPORT :: C_INT32_T
      IMPLICIT NONE
      INTEGER(C_INT32_T) :: cdd_ret_
    END FUNCTION fortran_serde_alloc_init

    ! @brief Clears any active OOM countdown and restores default allocators.
    ! @return `FORTRAN_SERDE_OK` on success.
    FUNCTION fortran_serde_alloc_reset() BIND(C, NAME="fortran_serde_alloc_reset") RESULT(cdd_ret_)
      IMPORT :: C_INT32_T
      IMPLICIT NONE
      INTEGER(C_INT32_T) :: cdd_ret_
    END FUNCTION fortran_serde_alloc_reset

    ! @brief Arms deterministic OOM fault injection to fail on the `steps`-th
    ! allocation (`steps >= 1`; `steps <= 0` disables fault injection).
    ! @param[in] steps 1-based allocation step at which to return OOM, or `<= 0`
    ! to disable.
    ! @return `FORTRAN_SERDE_OK` on success.
    FUNCTION fortran_serde_fault_inject_after(steps) BIND(C, NAME="fortran_serde_fault_inject_after") RESULT(cdd_ret_)
      IMPORT :: C_INT32_T
      IMPLICIT NONE
      INTEGER(C_INT32_T), VALUE :: steps
      INTEGER(C_INT32_T) :: cdd_ret_
    END FUNCTION fortran_serde_fault_inject_after

    ! @brief Queries remaining allocation steps before an injected OOM fault.
    ! @param[out] out_steps Receives current countdown value (`0` if inactive).
    ! @return `FORTRAN_SERDE_OK`, or `FORTRAN_SERDE_ERROR_NULL_POINTER`.
    FUNCTION fortran_serde_fault_remaining(out_steps) BIND(C, NAME="fortran_serde_fault_remaining") RESULT(cdd_ret_)
      IMPORT :: C_INT32_T
      IMPLICIT NONE
      INTEGER(C_INT32_T), INTENT(OUT) :: out_steps
      INTEGER(C_INT32_T) :: cdd_ret_
    END FUNCTION fortran_serde_fault_remaining

    ! @brief Allocates an uninitialized heap block of `sz` bytes (`>= 1` padded).
    ! @param[in] sz Number of bytes requested.
    ! @param[out] out_ptr Receives allocated pointer, or `NULL` on error.
    ! @return `FORTRAN_SERDE_OK`, `FORTRAN_SERDE_ERROR_NULL_POINTER`, or
    ! `FORTRAN_SERDE_ERROR_MEMORY`.
    FUNCTION fortran_serde_malloc(sz, out_ptr) BIND(C, NAME="fortran_serde_malloc") RESULT(cdd_ret_)
      IMPORT :: C_INT64_T, C_PTR, C_INT32_T
      IMPLICIT NONE
      INTEGER(C_INT64_T), VALUE :: sz
      TYPE(C_PTR), INTENT(OUT) :: out_ptr
      INTEGER(C_INT32_T) :: cdd_ret_
    END FUNCTION fortran_serde_malloc

    ! @brief Allocates a zero-initialized heap block of `count * elem_sz` bytes.
    ! @param[in] count Number of elements.
    ! @param[in] elem_sz Byte size per element.
    ! @param[out] out_ptr Receives zeroed pointer, or `NULL` on error.
    ! @return `FORTRAN_SERDE_OK`, `FORTRAN_SERDE_ERROR_NULL_POINTER`,
    ! `FORTRAN_SERDE_ERROR_OVERFLOW`, or `FORTRAN_SERDE_ERROR_MEMORY`.
    FUNCTION fortran_serde_calloc(count, elem_sz, out_ptr) BIND(C, NAME="fortran_serde_calloc") RESULT(cdd_ret_)
      IMPORT :: C_INT64_T, C_PTR, C_INT32_T
      IMPLICIT NONE
      INTEGER(C_INT64_T), VALUE :: count
      INTEGER(C_INT64_T), VALUE :: elem_sz
      TYPE(C_PTR), INTENT(OUT) :: out_ptr
      INTEGER(C_INT32_T) :: cdd_ret_
    END FUNCTION fortran_serde_calloc

    ! @brief Resizes an existing heap block to `new_sz` bytes.
    ! @param[in] ptr Existing allocation (or `NULL` to allocate fresh).
    ! @param[in] new_sz Desired byte size.
    ! @param[out] out_ptr Receives reallocated pointer (`ptr` unchanged on OOM).
    ! @return `FORTRAN_SERDE_OK`, `FORTRAN_SERDE_ERROR_NULL_POINTER`, or
    ! `FORTRAN_SERDE_ERROR_MEMORY`.
    FUNCTION fortran_serde_realloc(ptr, new_sz, out_ptr) BIND(C, NAME="fortran_serde_realloc") RESULT(cdd_ret_)
      IMPORT :: C_PTR, C_INT64_T, C_INT32_T
      IMPLICIT NONE
      TYPE(C_PTR), VALUE :: ptr
      INTEGER(C_INT64_T), VALUE :: new_sz
      TYPE(C_PTR), INTENT(OUT) :: out_ptr
      INTEGER(C_INT32_T) :: cdd_ret_
    END FUNCTION fortran_serde_realloc

    ! @brief Releases a heap block allocated via `fortran_serde_*` (safe on NULL).
    ! @param[in] ptr Heap block to free (may be `NULL`).
    ! @return `FORTRAN_SERDE_OK`.
    FUNCTION fortran_serde_free(ptr) BIND(C, NAME="fortran_serde_free") RESULT(cdd_ret_)
      IMPORT :: C_PTR, C_INT32_T
      IMPLICIT NONE
      TYPE(C_PTR), VALUE :: ptr
      INTEGER(C_INT32_T) :: cdd_ret_
    END FUNCTION fortran_serde_free

    ! @brief Duplicates a NUL-terminated C string via `fortran_serde_malloc`.
    ! @param[in] src Source NUL-terminated string.
    ! @param[out] out_str Receives newly allocated copy.
    ! @return `FORTRAN_SERDE_OK`, `FORTRAN_SERDE_ERROR_NULL_POINTER`, or
    ! `FORTRAN_SERDE_ERROR_MEMORY`.
    FUNCTION fortran_serde_strdup(src, out_str) BIND(C, NAME="fortran_serde_strdup") RESULT(cdd_ret_)
      IMPORT :: C_CHAR, C_PTR, C_INT32_T
      IMPLICIT NONE
      CHARACTER(KIND=C_CHAR), DIMENSION(*), INTENT(IN) :: src
      TYPE(C_PTR), INTENT(OUT) :: out_str
      INTEGER(C_INT32_T) :: cdd_ret_
    END FUNCTION fortran_serde_strdup

    ! @brief Duplicates `len` bytes into a NUL-terminated heap string.
    ! @param[in] src Source byte buffer (may be NULL when `len == 0`).
    ! @param[in] len Number of bytes to copy.
    ! @param[out] out_str Receives newly allocated `len + 1` byte string.
    ! @return `FORTRAN_SERDE_OK`, `FORTRAN_SERDE_ERROR_NULL_POINTER`, or
    ! `FORTRAN_SERDE_ERROR_MEMORY`.
    FUNCTION fortran_serde_strndup(src, len, out_str) BIND(C, NAME="fortran_serde_strndup") RESULT(cdd_ret_)
      IMPORT :: C_CHAR, C_INT64_T, C_PTR, C_INT32_T
      IMPLICIT NONE
      CHARACTER(KIND=C_CHAR), DIMENSION(*), INTENT(IN) :: src
      INTEGER(C_INT64_T), VALUE :: len
      TYPE(C_PTR), INTENT(OUT) :: out_str
      INTEGER(C_INT32_T) :: cdd_ret_
    END FUNCTION fortran_serde_strndup

    ! @brief Registers a C resource pointer in the 31-bit tagged handle table.
    ! All returned handles satisfy `out_handle > 0` so 1957 `FORTRAN (I)` 3-way
    ! arithmetic `IF (IHND) neg, zero, pos` always takes the positive branch.
    ! @param[in] ptr Non-NULL resource pointer.
    ! @param[in] tag Resource tag (`FORTRAN_SERDE_HTAG_JSON_VAL..HYDRATE_ROUTER`).
    ! @param[in] owns_ptr Non-zero if releasing the handle destroys `ptr`.
    ! @param[in] dtor Optional destructor callback invoked when `owns_ptr != 0`.
    ! @param[out] out_handle Receives positive 31-bit encoded handle.
    ! @return `FORTRAN_SERDE_OK`, `FORTRAN_SERDE_ERROR_NULL_POINTER`,
    ! `FORTRAN_SERDE_ERROR_INVALID_ARGUMENT`, or
    ! `FORTRAN_SERDE_ERROR_HANDLE_TABLE_FULL`.
    FUNCTION fortran_serde_handle_register(ptr, tag, owns_ptr, dtor, out_handle) BIND(C,  &
      &NAME="fortran_serde_handle_register") RESULT(cdd_ret_)
      IMPORT :: C_PTR, C_INT32_T
      IMPLICIT NONE
      TYPE(C_PTR), VALUE :: ptr
      INTEGER(C_INT32_T), VALUE :: tag
      INTEGER(C_INT32_T), VALUE :: owns_ptr
      TYPE(C_PTR), VALUE :: dtor
      INTEGER(C_INT32_T), INTENT(OUT) :: out_handle
      INTEGER(C_INT32_T) :: cdd_ret_
    END FUNCTION fortran_serde_handle_register

    ! @brief Registers a borrowed `const void *` resource (`owns_ptr = 0`) in the
    ! 31-bit tagged handle table without casting away `const`.
    ! @param[in] ptr Non-NULL borrowed const pointer.
    ! @param[in] tag Resource tag (`FORTRAN_SERDE_HTAG_JSON_VAL..HYDRATE_ROUTER`).
    ! @param[out] out_handle Receives positive 31-bit borrowed handle.
    ! @return `FORTRAN_SERDE_OK`, `NULL_POINTER`, `INVALID_ARGUMENT`, or
    ! `HANDLE_TABLE_FULL`.
    FUNCTION fortran_serde_handle_register_const(ptr, tag, out_handle) BIND(C,  &
      &NAME="fortran_serde_handle_register_const") RESULT(cdd_ret_)
      IMPORT :: C_PTR, C_INT32_T
      IMPLICIT NONE
      TYPE(C_PTR), VALUE :: ptr
      INTEGER(C_INT32_T), VALUE :: tag
      INTEGER(C_INT32_T), INTENT(OUT) :: out_handle
      INTEGER(C_INT32_T) :: cdd_ret_
    END FUNCTION fortran_serde_handle_register_const

    ! @brief Resolves and validates a 31-bit handle against `expected_tag`.
    ! @param[in] handle Encoded 31-bit handle (`> 0`).
    ! @param[in] expected_tag Expected resource tag (or `FORTRAN_SERDE_HTAG_ANY`).
    ! @param[out] out_ptr Receives underlying C resource pointer.
    ! @return `FORTRAN_SERDE_OK`, `FORTRAN_SERDE_ERROR_NULL_POINTER`,
    ! `FORTRAN_SERDE_ERROR_INVALID_HANDLE`, `FORTRAN_SERDE_ERROR_STALE_HANDLE`, or
    ! `FORTRAN_SERDE_ERROR_BAD_HANDLE_TAG`.
    FUNCTION fortran_serde_handle_resolve(handle, expected_tag, out_ptr) BIND(C, NAME="fortran_serde_handle_resolve")  &
      &RESULT(cdd_ret_)
      IMPORT :: C_INT32_T, C_PTR
      IMPLICIT NONE
      INTEGER(C_INT32_T), VALUE :: handle
      INTEGER(C_INT32_T), VALUE :: expected_tag
      TYPE(C_PTR), INTENT(OUT) :: out_ptr
      INTEGER(C_INT32_T) :: cdd_ret_
    END FUNCTION fortran_serde_handle_resolve

    ! @brief Inspects metadata encoded in an active 31-bit handle.
    ! @param[in] handle Encoded 31-bit handle.
    ! @param[out] out_tag Optional pointer receiving `fortran_serde_handle_tag_t`.
    ! @param[out] out_gen Optional pointer receiving 9-bit generation (`1..511`).
    ! @param[out] out_owns Optional pointer receiving `1` if owned, `0` borrowed.
    ! @return `FORTRAN_SERDE_OK`, `FORTRAN_SERDE_ERROR_INVALID_HANDLE`, or
    ! `FORTRAN_SERDE_ERROR_STALE_HANDLE`.
    FUNCTION fortran_serde_handle_inspect(handle, out_tag, out_gen, out_owns) BIND(C,  &
      &NAME="fortran_serde_handle_inspect") RESULT(cdd_ret_)
      IMPORT :: C_INT32_T
      IMPLICIT NONE
      INTEGER(C_INT32_T), VALUE :: handle
      INTEGER(C_INT32_T), INTENT(OUT) :: out_tag
      INTEGER(C_INT32_T), INTENT(OUT) :: out_gen
      INTEGER(C_INT32_T), INTENT(OUT) :: out_owns
      INTEGER(C_INT32_T) :: cdd_ret_
    END FUNCTION fortran_serde_handle_inspect

    ! @brief Detaches an owned pointer from `handle` without invoking its
    ! destructor, retiring the handle slot and advancing its generation counter.
    ! Fails with `FORTRAN_SERDE_ERROR_OWNERSHIP_VIOLATION` if `handle` is borrowed.
    ! @param[in] handle Encoded 31-bit owned handle.
    ! @param[in] expected_tag Expected resource tag (or `FORTRAN_SERDE_HTAG_ANY`).
    ! @param[out] out_ptr Receives detached C pointer (caller assumes ownership).
    ! @return `FORTRAN_SERDE_OK`, `FORTRAN_SERDE_ERROR_NULL_POINTER`,
    ! `FORTRAN_SERDE_ERROR_INVALID_HANDLE`, `FORTRAN_SERDE_ERROR_STALE_HANDLE`,
    ! `FORTRAN_SERDE_ERROR_BAD_HANDLE_TAG`, or
    ! `FORTRAN_SERDE_ERROR_OWNERSHIP_VIOLATION`.
    FUNCTION fortran_serde_handle_detach(handle, expected_tag, out_ptr) BIND(C, NAME="fortran_serde_handle_detach")  &
      &RESULT(cdd_ret_)
      IMPORT :: C_INT32_T, C_PTR
      IMPLICIT NONE
      INTEGER(C_INT32_T), VALUE :: handle
      INTEGER(C_INT32_T), VALUE :: expected_tag
      TYPE(C_PTR), INTENT(OUT) :: out_ptr
      INTEGER(C_INT32_T) :: cdd_ret_
    END FUNCTION fortran_serde_handle_detach

    ! @brief Releases `handle`, invoking its destructor when `owns_ptr != 0` and
    ! advancing the slot's 9-bit generation counter (`1..511`).
    ! @param[in] handle Encoded 31-bit handle.
    ! @return `FORTRAN_SERDE_OK`, `FORTRAN_SERDE_ERROR_INVALID_HANDLE`, or
    ! `FORTRAN_SERDE_ERROR_STALE_HANDLE`.
    FUNCTION fortran_serde_handle_release(handle) BIND(C, NAME="fortran_serde_handle_release") RESULT(cdd_ret_)
      IMPORT :: C_INT32_T
      IMPLICIT NONE
      INTEGER(C_INT32_T), VALUE :: handle
      INTEGER(C_INT32_T) :: cdd_ret_
    END FUNCTION fortran_serde_handle_release

    ! @brief Releases all currently active handles in the registry.
    ! @return First destructor error encountered, or `FORTRAN_SERDE_OK`.
    FUNCTION fortran_serde_handles_reset_all() BIND(C, NAME="fortran_serde_handles_reset_all") RESULT(cdd_ret_)
      IMPORT :: C_INT32_T
      IMPLICIT NONE
      INTEGER(C_INT32_T) :: cdd_ret_
    END FUNCTION fortran_serde_handles_reset_all

    ! @brief Returns the number of currently active handle slots.
    ! @param[out] out_count Receives count of active handles (`0..256`).
    ! @return `FORTRAN_SERDE_OK`, or `FORTRAN_SERDE_ERROR_NULL_POINTER`.
    FUNCTION fortran_serde_handles_active_count(out_count) BIND(C, NAME="fortran_serde_handles_active_count") RESULT( &
      &cdd_ret_)
      IMPORT :: C_INT32_T
      IMPLICIT NONE
      INTEGER(C_INT32_T), INTENT(OUT) :: out_count
      INTEGER(C_INT32_T) :: cdd_ret_
    END FUNCTION fortran_serde_handles_active_count

    ! @brief Converts a blank-padded Fortran `CHARACTER` buffer into a newly
    ! allocated NUL-terminated C string (stripping trailing `' '` spaces).
    ! @param[in] fstr Source Fortran character buffer (may be NULL if `flen == 0`).
    ! @param[in] flen Length of `fstr` in bytes.
    ! @param[out] out_cstr Receives heap-allocated NUL-terminated C string.
    ! @return `FORTRAN_SERDE_OK`, `FORTRAN_SERDE_ERROR_NULL_POINTER`, or
    ! `FORTRAN_SERDE_ERROR_MEMORY`.
    FUNCTION fortran_serde_fstr_to_cstr(fstr, flen, out_cstr) BIND(C, NAME="fortran_serde_fstr_to_cstr") RESULT( &
      &cdd_ret_)
      IMPORT :: C_CHAR, C_INT32_T, C_PTR
      IMPLICIT NONE
      CHARACTER(KIND=C_CHAR), DIMENSION(*), INTENT(IN) :: fstr
      INTEGER(C_INT32_T), VALUE :: flen
      TYPE(C_PTR), INTENT(OUT) :: out_cstr
      INTEGER(C_INT32_T) :: cdd_ret_
    END FUNCTION fortran_serde_fstr_to_cstr

    ! @brief Converts a Fortran `CHARACTER` buffer into a newly allocated
    ! NUL-terminated C string **without** stripping trailing spaces (`ASIS`).
    ! @param[in] fstr Source Fortran character buffer (may be NULL if `flen == 0`).
    ! @param[in] flen Exact byte length to preserve.
    ! @param[out] out_cstr Receives heap-allocated NUL-terminated C string.
    ! @return `FORTRAN_SERDE_OK`, `FORTRAN_SERDE_ERROR_NULL_POINTER`, or
    ! `FORTRAN_SERDE_ERROR_MEMORY`.
    FUNCTION fortran_serde_fstr_to_cstr_asis(fstr, flen, out_cstr) BIND(C, NAME="fortran_serde_fstr_to_cstr_asis")  &
      &RESULT(cdd_ret_)
      IMPORT :: C_CHAR, C_INT32_T, C_PTR
      IMPLICIT NONE
      CHARACTER(KIND=C_CHAR), DIMENSION(*), INTENT(IN) :: fstr
      INTEGER(C_INT32_T), VALUE :: flen
      TYPE(C_PTR), INTENT(OUT) :: out_cstr
      INTEGER(C_INT32_T) :: cdd_ret_
    END FUNCTION fortran_serde_fstr_to_cstr_asis

    ! @brief Copies `src_len` raw bytes (embedded-`NUL` safe) into a blank-padded
    ! Fortran `CHARACTER` buffer.
    ! @param[in] src Source byte slice (`NULL` treated as empty when `src_len==0`).
    ! @param[in] src_len Logical byte length of `src`.
    ! @param[out] out_fstr Destination Fortran character buffer (may be NULL only
    ! when `fcap == 0` and `src_len == 0` is queried via `out_len`).
    ! @param[in] fcap Capacity of `out_fstr` in bytes.
    ! @param[out] out_len Optional pointer receiving exact `src_len`.
    ! @return `FORTRAN_SERDE_OK`, `FORTRAN_SERDE_ERROR_NULL_POINTER`, or
    ! `FORTRAN_SERDE_ERROR_TRUNCATION` when `src_len > fcap`.
    FUNCTION fortran_serde_bytes_to_fstr(src, src_len, out_fstr, fcap, out_len) BIND(C,  &
      &NAME="fortran_serde_bytes_to_fstr") RESULT(cdd_ret_)
      IMPORT :: C_CHAR, C_INT32_T
      IMPLICIT NONE
      CHARACTER(KIND=C_CHAR), DIMENSION(*), INTENT(IN) :: src
      INTEGER(C_INT32_T), VALUE :: src_len
      CHARACTER(KIND=C_CHAR), DIMENSION(*), INTENT(OUT) :: out_fstr
      INTEGER(C_INT32_T), VALUE :: fcap
      INTEGER(C_INT32_T), INTENT(OUT) :: out_len
      INTEGER(C_INT32_T) :: cdd_ret_
    END FUNCTION fortran_serde_bytes_to_fstr

    ! @brief Copies a NUL-terminated C string into a blank-padded Fortran
    ! `CHARACTER` buffer.
    ! @param[in] cstr Source NUL-terminated C string (`NULL` treated as `""`).
    ! @param[out] out_fstr Destination Fortran character buffer.
    ! @param[in] fcap Capacity of `out_fstr` in bytes.
    ! @param[out] out_len Optional pointer receiving `strlen(cstr)`.
    ! @return `FORTRAN_SERDE_OK`, `FORTRAN_SERDE_ERROR_NULL_POINTER`, or
    ! `FORTRAN_SERDE_ERROR_TRUNCATION` when `strlen(cstr) > fcap`.
    FUNCTION fortran_serde_cstr_to_fstr(cstr, out_fstr, fcap, out_len) BIND(C, NAME="fortran_serde_cstr_to_fstr")  &
      &RESULT(cdd_ret_)
      IMPORT :: C_CHAR, C_INT32_T
      IMPLICIT NONE
      CHARACTER(KIND=C_CHAR), DIMENSION(*), INTENT(IN) :: cstr
      CHARACTER(KIND=C_CHAR), DIMENSION(*), INTENT(OUT) :: out_fstr
      INTEGER(C_INT32_T), VALUE :: fcap
      INTEGER(C_INT32_T), INTENT(OUT) :: out_len
      INTEGER(C_INT32_T) :: cdd_ret_
    END FUNCTION fortran_serde_cstr_to_fstr

    ! @brief Decodes an unpacked `A1` `INTEGER*4` ASCII character-code array
    ! (`FORTRAN I` & `FORTRAN II`, `0..255` range-checked, trailing blanks trimmed)
    ! into a NUL-terminated C string.
    ! @param[in] a1_codes Source `INTEGER*4` array (`1` ASCII code per element).
    ! @param[in] count Number of integer elements in `a1_codes`.
    ! @param[out] out_cstr Receives heap-allocated NUL-terminated C string.
    ! @return `FORTRAN_SERDE_OK`, `FORTRAN_SERDE_ERROR_NULL_POINTER`,
    ! `FORTRAN_SERDE_ERROR_HOLLERITH_DECODE`, or `FORTRAN_SERDE_ERROR_MEMORY`.
    FUNCTION fortran_serde_a1_to_cstr(a1_codes, count, out_cstr) BIND(C, NAME="fortran_serde_a1_to_cstr") RESULT( &
      &cdd_ret_)
      IMPORT :: C_PTR, C_INT32_T
      IMPLICIT NONE
      TYPE(C_PTR), VALUE :: a1_codes
      INTEGER(C_INT32_T), VALUE :: count
      TYPE(C_PTR), INTENT(OUT) :: out_cstr
      INTEGER(C_INT32_T) :: cdd_ret_
    END FUNCTION fortran_serde_a1_to_cstr

    ! @brief Encodes a NUL-terminated C string into an unpacked `A1` `INTEGER*4`
    ! ASCII array (blank-padded with `32` up to `cap`).
    ! @param[in] cstr Source NUL-terminated C string (`NULL` treated as `""`).
    ! @param[out] out_a1 Destination `INTEGER*4` array.
    ! @param[in] cap Element capacity of `out_a1`.
    ! @param[out] out_len Optional pointer receiving logical string length.
    ! @return `FORTRAN_SERDE_OK`, `FORTRAN_SERDE_ERROR_NULL_POINTER`, or
    ! `FORTRAN_SERDE_ERROR_TRUNCATION` when `strlen(cstr) > cap`.
    FUNCTION fortran_serde_cstr_to_a1(cstr, out_a1, cap, out_len) BIND(C, NAME="fortran_serde_cstr_to_a1") RESULT( &
      &cdd_ret_)
      IMPORT :: C_CHAR, C_PTR, C_INT32_T
      IMPLICIT NONE
      CHARACTER(KIND=C_CHAR), DIMENSION(*), INTENT(IN) :: cstr
      TYPE(C_PTR), VALUE :: out_a1
      INTEGER(C_INT32_T), VALUE :: cap
      INTEGER(C_INT32_T), INTENT(OUT) :: out_len
      INTEGER(C_INT32_T) :: cdd_ret_
    END FUNCTION fortran_serde_cstr_to_a1

    ! @brief Decodes a packed 4-character-per-`INTEGER*4` `A4` Hollerith buffer
    ! (`FORTRAN III`, `IV` & `66`, trailing blanks trimmed) into a C string.
    ! Supports both native `4HABCD` memory byte order and big-endian packed words:
    ! because Fortran `DATA K /4HABCD/` stores `'A','B','C','D'` at consecutive
    ! memory bytes `(const unsigned char *)a4_words`, reading sequentially across
    ! bytes is 100% portable across little- and big-endian hosts.
    ! @param[in] a4_words Source `INTEGER*4` Hollerith word array.
    ! @param[in] byte_len Number of character bytes in `a4_words`.
    ! @param[out] out_cstr Receives heap-allocated NUL-terminated C string.
    ! @return `FORTRAN_SERDE_OK`, `FORTRAN_SERDE_ERROR_NULL_POINTER`, or
    ! `FORTRAN_SERDE_ERROR_MEMORY`.
    FUNCTION fortran_serde_a4_to_cstr(a4_words, byte_len, out_cstr) BIND(C, NAME="fortran_serde_a4_to_cstr") RESULT( &
      &cdd_ret_)
      IMPORT :: C_PTR, C_INT32_T
      IMPLICIT NONE
      TYPE(C_PTR), VALUE :: a4_words
      INTEGER(C_INT32_T), VALUE :: byte_len
      TYPE(C_PTR), INTENT(OUT) :: out_cstr
      INTEGER(C_INT32_T) :: cdd_ret_
    END FUNCTION fortran_serde_a4_to_cstr

    ! @brief Encodes a NUL-terminated C string into a packed `A4` Hollerith
    ! `INTEGER*4` buffer (blank-padded with `' '` up to `byte_cap`, rounded to
    ! whole 4-byte words).
    ! @param[in] cstr Source NUL-terminated C string (`NULL` treated as `""`).
    ! @param[out] out_words Destination `INTEGER*4` word buffer (`>=
    ! (byte_cap+3)/4` elements).
    ! @param[in] byte_cap Character byte capacity of `out_words`.
    ! @param[out] out_len Optional pointer receiving logical string length.
    ! @return `FORTRAN_SERDE_OK`, `FORTRAN_SERDE_ERROR_NULL_POINTER`, or
    ! `FORTRAN_SERDE_ERROR_TRUNCATION` when `strlen(cstr) > byte_cap`.
    FUNCTION fortran_serde_cstr_to_a4(cstr, out_words, byte_cap, out_len) BIND(C, NAME="fortran_serde_cstr_to_a4")  &
      &RESULT(cdd_ret_)
      IMPORT :: C_CHAR, C_PTR, C_INT32_T
      IMPLICIT NONE
      CHARACTER(KIND=C_CHAR), DIMENSION(*), INTENT(IN) :: cstr
      TYPE(C_PTR), VALUE :: out_words
      INTEGER(C_INT32_T), VALUE :: byte_cap
      INTEGER(C_INT32_T), INTENT(OUT) :: out_len
      INTEGER(C_INT32_T) :: cdd_ret_
    END FUNCTION fortran_serde_cstr_to_a4

    ! @brief Parses a case-rule name (`"camelCase"`, `"snake_case"`, etc.) via
    ! `../cdd-c`'s `cdd_serde_parse_case_rule`.
    ! @param[in] rule_str Blank-padded or NUL-terminated case rule string.
    ! @param[in] rule_len Byte length of `rule_str`.
    ! @param[out] out_rule Receives parsed `fortran_serde_case_rule_t`.
    ! @return `FORTRAN_SERDE_OK`, `FORTRAN_SERDE_ERROR_NULL_POINTER`,
    ! `FORTRAN_SERDE_ERROR_INVALID_ARGUMENT`, or `FORTRAN_SERDE_ERROR_MEMORY`.
    FUNCTION fortran_serde_parse_case_rule(rule_str, rule_len, out_rule) BIND(C,  &
      &NAME="fortran_serde_parse_case_rule") RESULT(cdd_ret_)
      IMPORT :: C_CHAR, C_INT32_T
      IMPLICIT NONE
      CHARACTER(KIND=C_CHAR), DIMENSION(*), INTENT(IN) :: rule_str
      INTEGER(C_INT32_T), VALUE :: rule_len
      INTEGER(C_INT32_T), INTENT(OUT) :: out_rule
      INTEGER(C_INT32_T) :: cdd_ret_
    END FUNCTION fortran_serde_parse_case_rule

    ! @brief Formats a `fortran_serde_case_rule_t` into its canonical string name
    ! via `../cdd-c`'s `cdd_serde_case_rule_to_str`.
    ! @param[in] rule Case rule enum value.
    ! @param[out] out_fstr Destination blank-padded Fortran buffer.
    ! @param[in] fcap Capacity of `out_fstr` in bytes.
    ! @param[out] out_len Optional pointer receiving canonical string length.
    ! @return `FORTRAN_SERDE_OK`, `FORTRAN_SERDE_ERROR_NULL_POINTER`,
    ! `FORTRAN_SERDE_ERROR_INVALID_ARGUMENT`, or `FORTRAN_SERDE_ERROR_TRUNCATION`.
    FUNCTION fortran_serde_case_rule_name(rule, out_fstr, fcap, out_len) BIND(C, NAME="fortran_serde_case_rule_name")  &
      &RESULT(cdd_ret_)
      IMPORT :: C_INT32_T, C_CHAR
      IMPLICIT NONE
      INTEGER(C_INT32_T), VALUE :: rule
      CHARACTER(KIND=C_CHAR), DIMENSION(*), INTENT(OUT) :: out_fstr
      INTEGER(C_INT32_T), VALUE :: fcap
      INTEGER(C_INT32_T), INTENT(OUT) :: out_len
      INTEGER(C_INT32_T) :: cdd_ret_
    END FUNCTION fortran_serde_case_rule_name

    ! @brief Rewrites a Fortran identifier according to `rule` using `../cdd-c`'s
    ! `cdd_serde_transform_case`.
    ! @param[in] input Source Fortran identifier buffer.
    ! @param[in] input_len Byte length of `input`.
    ! @param[in] rule Case transformation rule (`0..9`).
    ! @param[out] out_fstr Destination blank-padded Fortran buffer.
    ! @param[in] fcap Capacity of `out_fstr` in bytes.
    ! @param[out] out_len Optional pointer receiving transformed string length.
    ! @return `FORTRAN_SERDE_OK`, `FORTRAN_SERDE_ERROR_NULL_POINTER`,
    ! `FORTRAN_SERDE_ERROR_INVALID_ARGUMENT`, `FORTRAN_SERDE_ERROR_TRUNCATION`, or
    ! `FORTRAN_SERDE_ERROR_MEMORY`.
    FUNCTION fortran_serde_transform_case(input, input_len, rule, out_fstr, fcap, out_len) BIND(C,  &
      &NAME="fortran_serde_transform_case") RESULT(cdd_ret_)
      IMPORT :: C_CHAR, C_INT32_T
      IMPLICIT NONE
      CHARACTER(KIND=C_CHAR), DIMENSION(*), INTENT(IN) :: input
      INTEGER(C_INT32_T), VALUE :: input_len
      INTEGER(C_INT32_T), VALUE :: rule
      CHARACTER(KIND=C_CHAR), DIMENSION(*), INTENT(OUT) :: out_fstr
      INTEGER(C_INT32_T), VALUE :: fcap
      INTEGER(C_INT32_T), INTENT(OUT) :: out_len
      INTEGER(C_INT32_T) :: cdd_ret_
    END FUNCTION fortran_serde_transform_case

    ! @brief Replaces all occurrences of `from_pat` with `to_pat` in `input` using
    ! `../cdd-c`'s `cdd_serde_replace_str`.
    ! @param[in] input Source Fortran string buffer.
    ! @param[in] input_len Byte length of `input`.
    ! @param[in] from_pat Substring pattern to match.
    ! @param[in] from_len Byte length of `from_pat`.
    ! @param[in] to_pat Replacement substring.
    ! @param[in] to_len Byte length of `to_pat`.
    ! @param[out] out_fstr Destination blank-padded Fortran buffer.
    ! @param[in] fcap Capacity of `out_fstr` in bytes.
    ! @param[out] out_len Optional pointer receiving rewritten string length.
    ! @return `FORTRAN_SERDE_OK` or error code.
    FUNCTION fortran_serde_replace_str(input, input_len, from_pat, from_len, to_pat, to_len, out_fstr, fcap, out_len)  &
      &BIND(C, NAME="fortran_serde_replace_str") RESULT(cdd_ret_)
      IMPORT :: C_CHAR, C_INT32_T
      IMPLICIT NONE
      CHARACTER(KIND=C_CHAR), DIMENSION(*), INTENT(IN) :: input
      INTEGER(C_INT32_T), VALUE :: input_len
      CHARACTER(KIND=C_CHAR), DIMENSION(*), INTENT(IN) :: from_pat
      INTEGER(C_INT32_T), VALUE :: from_len
      CHARACTER(KIND=C_CHAR), DIMENSION(*), INTENT(IN) :: to_pat
      INTEGER(C_INT32_T), VALUE :: to_len
      CHARACTER(KIND=C_CHAR), DIMENSION(*), INTENT(OUT) :: out_fstr
      INTEGER(C_INT32_T), VALUE :: fcap
      INTEGER(C_INT32_T), INTENT(OUT) :: out_len
      INTEGER(C_INT32_T) :: cdd_ret_
    END FUNCTION fortran_serde_replace_str

    ! @brief Verifies at runtime that `fortran_serde_cfi_cdesc_t` matches host
    ! `<ISO_Fortran_binding.h>` `CFI_cdesc_t` field offsets and sizes
    ! byte-for-byte.
    ! @return `FORTRAN_SERDE_OK` when ABI layout matches, or
    ! `FORTRAN_SERDE_ERROR_SYSTEM` on mismatch.
    FUNCTION fortran_serde_cfi_abi_verify() BIND(C, NAME="fortran_serde_cfi_abi_verify") RESULT(cdd_ret_)
      IMPORT :: C_INT32_T
      IMPLICIT NONE
      INTEGER(C_INT32_T) :: cdd_ret_
    END FUNCTION fortran_serde_cfi_abi_verify

    ! @brief Validates a rank-0 scalar `CHARACTER(LEN=*)` descriptor.
    ! @param[in] desc Candidate CFI descriptor pointer.
    ! @return `FORTRAN_SERDE_OK`, `FORTRAN_SERDE_ERROR_NULL_POINTER`,
    ! `FORTRAN_SERDE_ERROR_DESCRIPTOR_RANK`, or
    ! `FORTRAN_SERDE_ERROR_DESCRIPTOR_TYPE`.
    FUNCTION fortran_serde_cfi_validate_char0(desc) BIND(C, NAME="fortran_serde_cfi_validate_char0") RESULT(cdd_ret_)
      IMPORT :: C_PTR, C_INT32_T
      IMPLICIT NONE
      TYPE(C_PTR), VALUE :: desc
      INTEGER(C_INT32_T) :: cdd_ret_
    END FUNCTION fortran_serde_cfi_validate_char0

    ! @brief Validates an array descriptor against expected rank and element size.
    ! @param[in] desc Candidate CFI descriptor pointer.
    ! @param[in] expected_rank Expected rank (`1..15`), or `0` to accept `1..15`.
    ! @param[in] expected_elem_len Expected `elem_len` in bytes, or `0` for any
    ! `>= 1`.
    ! @param[in] require_allocated Non-zero if `base_addr` must be non-NULL when
    ! total element count is non-zero.
    ! @return `FORTRAN_SERDE_OK` or descriptor/NULL error code.
    FUNCTION fortran_serde_cfi_validate_array(desc, expected_rank, expected_elem_len, require_allocated) BIND(C,  &
      &NAME="fortran_serde_cfi_validate_array") RESULT(cdd_ret_)
      IMPORT :: C_PTR, C_INT32_T, C_INT64_T
      IMPLICIT NONE
      TYPE(C_PTR), VALUE :: desc
      INTEGER(C_INT32_T), VALUE :: expected_rank
      INTEGER(C_INT64_T), VALUE :: expected_elem_len
      INTEGER(C_INT32_T), VALUE :: require_allocated
      INTEGER(C_INT32_T) :: cdd_ret_
    END FUNCTION fortran_serde_cfi_validate_array

    ! @brief Computes the total element count and checks contiguity of an array
    ! descriptor.
    ! @param[in] desc Validated array CFI descriptor (`rank >= 1`).
    ! @param[out] out_total Receives product of `dim[0..rank-1].extent`.
    ! @param[out] out_is_contiguous Optional pointer receiving `1` if column-major
    ! contiguous (`sm[0] == elem_len`, `sm[d] == sm[d-1]*extent[d-1]`), else `0`.
    ! @return `FORTRAN_SERDE_OK`, `FORTRAN_SERDE_ERROR_NULL_POINTER`,
    ! `FORTRAN_SERDE_ERROR_DESCRIPTOR_RANK`, or `FORTRAN_SERDE_ERROR_OVERFLOW`.
    FUNCTION fortran_serde_cfi_total_elems(desc, out_total, out_is_contiguous) BIND(C,  &
      &NAME="fortran_serde_cfi_total_elems") RESULT(cdd_ret_)
      IMPORT :: C_PTR, C_INT64_T, C_INT32_T
      IMPLICIT NONE
      TYPE(C_PTR), VALUE :: desc
      INTEGER(C_INT64_T), INTENT(OUT) :: out_total
      INTEGER(C_INT32_T), INTENT(OUT) :: out_is_contiguous
      INTEGER(C_INT32_T) :: cdd_ret_
    END FUNCTION fortran_serde_cfi_total_elems

    ! @brief Computes the byte address of flat column-major element `linear_idx`
    ! (`0 <= linear_idx < total_elems`) across arbitrary positive or negative
    ! byte strides `sm` (supporting slices such as `A(1:N:2, :)` and `A(N:1:-1)`).
    ! @param[in] desc Validated allocated CFI array descriptor.
    ! @param[in] linear_idx 0-based column-major element index.
    ! @param[out] out_elem_ptr Receives mutable element byte address.
    ! @return `FORTRAN_SERDE_OK`, `FORTRAN_SERDE_ERROR_NULL_POINTER`,
    ! `FORTRAN_SERDE_ERROR_DESCRIPTOR_RANK`, or `FORTRAN_SERDE_ERROR_OUT_OF_RANGE`.
    FUNCTION fortran_serde_cfi_elem_ptr(desc, linear_idx, out_elem_ptr) BIND(C, NAME="fortran_serde_cfi_elem_ptr")  &
      &RESULT(cdd_ret_)
      IMPORT :: C_PTR, C_INT64_T, C_INT32_T
      IMPLICIT NONE
      TYPE(C_PTR), VALUE :: desc
      INTEGER(C_INT64_T), VALUE :: linear_idx
      TYPE(C_PTR), INTENT(OUT) :: out_elem_ptr
      INTEGER(C_INT32_T) :: cdd_ret_
    END FUNCTION fortran_serde_cfi_elem_ptr

    ! @brief Parses a blank-padded Fortran `CHARACTER` JSON string into a 31-bit
    ! owned `JSON_VAL` handle.
    ! @param[in] json_str Fortran JSON text buffer.
    ! @param[in] json_len Byte length of `json_str`.
    ! @param[out] out_hval Receives positive 31-bit `JSON_VAL` handle.
    ! @return `FORTRAN_SERDE_OK` or error code.
    FUNCTION fortran_serde_json_parse_str(json_str, json_len, out_hval) BIND(C, NAME="fortran_serde_json_parse_str")  &
      &RESULT(cdd_ret_)
      IMPORT :: C_CHAR, C_INT32_T
      IMPLICIT NONE
      CHARACTER(KIND=C_CHAR), DIMENSION(*), INTENT(IN) :: json_str
      INTEGER(C_INT32_T), VALUE :: json_len
      INTEGER(C_INT32_T), INTENT(OUT) :: out_hval
      INTEGER(C_INT32_T) :: cdd_ret_
    END FUNCTION fortran_serde_json_parse_str

    ! @brief Parses an exact-length UTF-8 JSON byte buffer without trimming blanks.
    ! @param[in] buf UTF-8 JSON byte buffer.
    ! @param[in] len Exact byte count in `buf`.
    ! @param[out] out_hval Receives positive 31-bit `JSON_VAL` handle.
    ! @return `FORTRAN_SERDE_OK` or error code.
    FUNCTION fortran_serde_json_parse_buf(buf, len, out_hval) BIND(C, NAME="fortran_serde_json_parse_buf") RESULT( &
      &cdd_ret_)
      IMPORT :: C_CHAR, C_INT32_T
      IMPLICIT NONE
      CHARACTER(KIND=C_CHAR), DIMENSION(*), INTENT(IN) :: buf
      INTEGER(C_INT32_T), VALUE :: len
      INTEGER(C_INT32_T), INTENT(OUT) :: out_hval
      INTEGER(C_INT32_T) :: cdd_ret_
    END FUNCTION fortran_serde_json_parse_buf

    ! @brief Parses JSON text and populates 1-based line/column diagnostics on
    ! syntax failure.
    ! @param[in] json_str Fortran JSON text buffer.
    ! @param[in] json_len Byte length of `json_str`.
    ! @param[out] out_hval Receives positive 31-bit `JSON_VAL` handle (`0` on err).
    ! @param[out] out_err Optional pointer receiving line, column, and byte offset.
    ! @return `FORTRAN_SERDE_OK` or `FORTRAN_SERDE_ERROR_PARSE` / error code.
    FUNCTION fortran_serde_json_parse_ex(json_str, json_len, out_hval, out_err) BIND(C,  &
      &NAME="fortran_serde_json_parse_ex") RESULT(cdd_ret_)
      IMPORT :: C_CHAR, C_INT32_T, fortran_serde_json_parse_err
      IMPLICIT NONE
      CHARACTER(KIND=C_CHAR), DIMENSION(*), INTENT(IN) :: json_str
      INTEGER(C_INT32_T), VALUE :: json_len
      INTEGER(C_INT32_T), INTENT(OUT) :: out_hval
      TYPE(fortran_serde_json_parse_err), INTENT(OUT) :: out_err
      INTEGER(C_INT32_T) :: cdd_ret_
    END FUNCTION fortran_serde_json_parse_ex

    ! @brief Parses JSON text containing C/C++ line and block comments.
    ! @param[in] json_str Commented JSON text buffer.
    ! @param[in] json_len Byte length of `json_str`.
    ! @param[out] out_hval Receives positive 31-bit `JSON_VAL` handle.
    ! @return `FORTRAN_SERDE_OK` or error code.
    FUNCTION fortran_serde_json_parse_with_comments(json_str, json_len, out_hval) BIND(C,  &
      &NAME="fortran_serde_json_parse_with_comments") RESULT(cdd_ret_)
      IMPORT :: C_CHAR, C_INT32_T
      IMPLICIT NONE
      CHARACTER(KIND=C_CHAR), DIMENSION(*), INTENT(IN) :: json_str
      INTEGER(C_INT32_T), VALUE :: json_len
      INTEGER(C_INT32_T), INTENT(OUT) :: out_hval
      INTEGER(C_INT32_T) :: cdd_ret_
    END FUNCTION fortran_serde_json_parse_with_comments

    ! @brief Parses JSON text using explicit `fortran_serde_json_parse_opts_t`.
    ! @param[in] json_str JSON text buffer.
    ! @param[in] json_len Byte length of `json_str`.
    ! @param[in] opts Optional parser options (`NULL` uses strict defaults).
    ! @param[out] out_hval Receives positive 31-bit `JSON_VAL` handle.
    ! @return `FORTRAN_SERDE_OK` or error code.
    FUNCTION fortran_serde_json_parse_with_opts(json_str, json_len, opts, out_hval) BIND(C,  &
      &NAME="fortran_serde_json_parse_with_opts") RESULT(cdd_ret_)
      IMPORT :: C_CHAR, C_INT32_T, fortran_serde_json_parse_opts
      IMPLICIT NONE
      CHARACTER(KIND=C_CHAR), DIMENSION(*), INTENT(IN) :: json_str
      INTEGER(C_INT32_T), VALUE :: json_len
      TYPE(fortran_serde_json_parse_opts), INTENT(IN) :: opts
      INTEGER(C_INT32_T), INTENT(OUT) :: out_hval
      INTEGER(C_INT32_T) :: cdd_ret_
    END FUNCTION fortran_serde_json_parse_with_opts

    ! @brief Parses a JSON file from disk into an owned `JSON_VAL` handle.
    ! @param[in] path_str Fortran file path buffer (trailing spaces trimmed).
    ! @param[in] path_len Byte length of `path_str`.
    ! @param[out] out_hval Receives positive 31-bit `JSON_VAL` handle.
    ! @return `FORTRAN_SERDE_OK` or error code.
    FUNCTION fortran_serde_json_parse_file(path_str, path_len, out_hval) BIND(C,  &
      &NAME="fortran_serde_json_parse_file") RESULT(cdd_ret_)
      IMPORT :: C_CHAR, C_INT32_T
      IMPLICIT NONE
      CHARACTER(KIND=C_CHAR), DIMENSION(*), INTENT(IN) :: path_str
      INTEGER(C_INT32_T), VALUE :: path_len
      INTEGER(C_INT32_T), INTENT(OUT) :: out_hval
      INTEGER(C_INT32_T) :: cdd_ret_
    END FUNCTION fortran_serde_json_parse_file

    ! @brief Creates an incremental streaming push JSON parser handle.
    ! @param[out] out_hpush Receives positive 31-bit `PUSH_PARSER` handle.
    ! @return `FORTRAN_SERDE_OK` or error code.
    FUNCTION fortran_serde_json_push_create(out_hpush) BIND(C, NAME="fortran_serde_json_push_create") RESULT(cdd_ret_)
      IMPORT :: C_INT32_T
      IMPLICIT NONE
      INTEGER(C_INT32_T), INTENT(OUT) :: out_hpush
      INTEGER(C_INT32_T) :: cdd_ret_
    END FUNCTION fortran_serde_json_push_create

    ! @brief Feeds a raw UTF-8 chunk (`ASIS`, blanks preserved!) into a push
    ! parser.
    ! @param[in] hpush Active `PUSH_PARSER` handle.
    ! @param[in] chunk Chunk byte buffer.
    ! @param[in] chunk_len Exact number of bytes in `chunk`.
    ! @return `FORTRAN_SERDE_OK` or error code.
    FUNCTION fortran_serde_json_push_feed(hpush, chunk, chunk_len) BIND(C, NAME="fortran_serde_json_push_feed")  &
      &RESULT(cdd_ret_)
      IMPORT :: C_INT32_T, C_CHAR
      IMPLICIT NONE
      INTEGER(C_INT32_T), VALUE :: hpush
      CHARACTER(KIND=C_CHAR), DIMENSION(*), INTENT(IN) :: chunk
      INTEGER(C_INT32_T), VALUE :: chunk_len
      INTEGER(C_INT32_T) :: cdd_ret_
    END FUNCTION fortran_serde_json_push_feed

    ! @brief Finalizes an incremental push parser and produces a `JSON_VAL` handle.
    ! @param[in] hpush Active `PUSH_PARSER` handle.
    ! @param[out] out_hval Receives positive 31-bit `JSON_VAL` handle.
    ! @return `FORTRAN_SERDE_OK` or `FORTRAN_SERDE_ERROR_PARSE` / error code.
    FUNCTION fortran_serde_json_push_finish(hpush, out_hval) BIND(C, NAME="fortran_serde_json_push_finish") RESULT( &
      &cdd_ret_)
      IMPORT :: C_INT32_T
      IMPLICIT NONE
      INTEGER(C_INT32_T), VALUE :: hpush
      INTEGER(C_INT32_T), INTENT(OUT) :: out_hval
      INTEGER(C_INT32_T) :: cdd_ret_
    END FUNCTION fortran_serde_json_push_finish

    ! @brief Destroys an incremental push parser handle.
    ! @param[in] hpush Active `PUSH_PARSER` handle.
    ! @return `FORTRAN_SERDE_OK` or handle error code.
    FUNCTION fortran_serde_json_push_destroy(hpush) BIND(C, NAME="fortran_serde_json_push_destroy") RESULT(cdd_ret_)
      IMPORT :: C_INT32_T
      IMPLICIT NONE
      INTEGER(C_INT32_T), VALUE :: hpush
      INTEGER(C_INT32_T) :: cdd_ret_
    END FUNCTION fortran_serde_json_push_destroy

    ! @brief Parses a single NDJSON (JSON Lines) record into a `JSON_VAL` handle.
    ! @param[in] line_str Single NDJSON line buffer.
    ! @param[in] line_len Byte length of `line_str`.
    ! @param[out] out_hval Receives positive 31-bit `JSON_VAL` handle.
    ! @return `FORTRAN_SERDE_OK` or error code.
    FUNCTION fortran_serde_ndjson_parse_line(line_str, line_len, out_hval) BIND(C,  &
      &NAME="fortran_serde_ndjson_parse_line") RESULT(cdd_ret_)
      IMPORT :: C_CHAR, C_INT32_T
      IMPLICIT NONE
      CHARACTER(KIND=C_CHAR), DIMENSION(*), INTENT(IN) :: line_str
      INTEGER(C_INT32_T), VALUE :: line_len
      INTEGER(C_INT32_T), INTENT(OUT) :: out_hval
      INTEGER(C_INT32_T) :: cdd_ret_
    END FUNCTION fortran_serde_ndjson_parse_line

    ! @brief Parses a multi-line NDJSON document into a `JSON_VAL` (`JSONArray`)
    ! handle.
    ! @param[in] ndjson_str Multi-line NDJSON text buffer.
    ! @param[in] ndjson_len Byte length of `ndjson_str`.
    ! @param[out] out_harr_val Receives positive 31-bit `JSON_VAL` array handle.
    ! @return `FORTRAN_SERDE_OK` or error code.
    FUNCTION fortran_serde_ndjson_parse_str(ndjson_str, ndjson_len, out_harr_val) BIND(C,  &
      &NAME="fortran_serde_ndjson_parse_str") RESULT(cdd_ret_)
      IMPORT :: C_CHAR, C_INT32_T
      IMPLICIT NONE
      CHARACTER(KIND=C_CHAR), DIMENSION(*), INTENT(IN) :: ndjson_str
      INTEGER(C_INT32_T), VALUE :: ndjson_len
      INTEGER(C_INT32_T), INTENT(OUT) :: out_harr_val
      INTEGER(C_INT32_T) :: cdd_ret_
    END FUNCTION fortran_serde_ndjson_parse_str

    ! @brief Serializes a `JSON_VAL` (`JSONArray`) handle into an NDJSON Fortran
    ! buffer.
    ! @param[in] harr_val `JSON_VAL` handle of type `FORTRAN_SERDE_JSON_ARRAY`.
    ! @param[out] out_fstr Destination blank-padded Fortran buffer.
    ! @param[in] fcap Capacity of `out_fstr` in bytes.
    ! @param[out] out_len Optional pointer receiving exact NDJSON byte length.
    ! @return `FORTRAN_SERDE_OK` or error code.
    FUNCTION fortran_serde_ndjson_serialize_arr(harr_val, out_fstr, fcap, out_len) BIND(C,  &
      &NAME="fortran_serde_ndjson_serialize_arr") RESULT(cdd_ret_)
      IMPORT :: C_INT32_T, C_CHAR
      IMPLICIT NONE
      INTEGER(C_INT32_T), VALUE :: harr_val
      CHARACTER(KIND=C_CHAR), DIMENSION(*), INTENT(OUT) :: out_fstr
      INTEGER(C_INT32_T), VALUE :: fcap
      INTEGER(C_INT32_T), INTENT(OUT) :: out_len
      INTEGER(C_INT32_T) :: cdd_ret_
    END FUNCTION fortran_serde_ndjson_serialize_arr

    ! @brief Releases an owned or borrowed `JSON_VAL` handle.
    ! @param[in] hval `JSON_VAL` handle.
    ! @return `FORTRAN_SERDE_OK` or handle error code.
    FUNCTION fortran_serde_json_free(hval) BIND(C, NAME="fortran_serde_json_free") RESULT(cdd_ret_)
      IMPORT :: C_INT32_T
      IMPLICIT NONE
      INTEGER(C_INT32_T), VALUE :: hval
      INTEGER(C_INT32_T) :: cdd_ret_
    END FUNCTION fortran_serde_json_free

    ! @brief Queries the `fortran_serde_json_type_t` tag of a `JSON_VAL` handle.
    ! @param[in] hval `JSON_VAL` handle.
    ! @param[out] out_type Receives `fortran_serde_json_type_t`.
    ! @return `FORTRAN_SERDE_OK` or error code.
    FUNCTION fortran_serde_json_get_type(hval, out_type) BIND(C, NAME="fortran_serde_json_get_type") RESULT(cdd_ret_)
      IMPORT :: C_INT32_T
      IMPLICIT NONE
      INTEGER(C_INT32_T), VALUE :: hval
      INTEGER(C_INT32_T), INTENT(OUT) :: out_type
      INTEGER(C_INT32_T) :: cdd_ret_
    END FUNCTION fortran_serde_json_get_type

    ! @brief Constructs a JSON `null` value handle.
    ! @param[out] out_hval Receives positive 31-bit `JSON_VAL` handle.
    ! @return `FORTRAN_SERDE_OK` or error code.
    FUNCTION fortran_serde_json_new_null(out_hval) BIND(C, NAME="fortran_serde_json_new_null") RESULT(cdd_ret_)
      IMPORT :: C_INT32_T
      IMPLICIT NONE
      INTEGER(C_INT32_T), INTENT(OUT) :: out_hval
      INTEGER(C_INT32_T) :: cdd_ret_
    END FUNCTION fortran_serde_json_new_null

    ! @brief Constructs a JSON boolean value handle.
    ! @param[in] bval Boolean flag (`0` = `false`, non-zero = `true`).
    ! @param[out] out_hval Receives positive 31-bit `JSON_VAL` handle.
    ! @return `FORTRAN_SERDE_OK` or error code.
    FUNCTION fortran_serde_json_new_bool(bval, out_hval) BIND(C, NAME="fortran_serde_json_new_bool") RESULT(cdd_ret_)
      IMPORT :: C_INT32_T
      IMPLICIT NONE
      INTEGER(C_INT32_T), VALUE :: bval
      INTEGER(C_INT32_T), INTENT(OUT) :: out_hval
      INTEGER(C_INT32_T) :: cdd_ret_
    END FUNCTION fortran_serde_json_new_bool

    ! @brief Constructs an exact signed 8-bit integer JSON number handle.
    ! @param[in] val Signed 8-bit integer.
    ! @param[out] out_hval Receives positive 31-bit `JSON_VAL` handle.
    ! @return `FORTRAN_SERDE_OK` or error code.
    FUNCTION fortran_serde_json_new_i8(val, out_hval) BIND(C, NAME="fortran_serde_json_new_i8") RESULT(cdd_ret_)
      IMPORT :: C_INT8_T, C_INT32_T
      IMPLICIT NONE
      INTEGER(C_INT8_T), VALUE :: val
      INTEGER(C_INT32_T), INTENT(OUT) :: out_hval
      INTEGER(C_INT32_T) :: cdd_ret_
    END FUNCTION fortran_serde_json_new_i8

    ! @brief Constructs an exact signed 16-bit integer JSON number handle.
    ! @param[in] val Signed 16-bit integer.
    ! @param[out] out_hval Receives positive 31-bit `JSON_VAL` handle.
    ! @return `FORTRAN_SERDE_OK` or error code.
    FUNCTION fortran_serde_json_new_i16(val, out_hval) BIND(C, NAME="fortran_serde_json_new_i16") RESULT(cdd_ret_)
      IMPORT :: C_INT16_T, C_INT32_T
      IMPLICIT NONE
      INTEGER(C_INT16_T), VALUE :: val
      INTEGER(C_INT32_T), INTENT(OUT) :: out_hval
      INTEGER(C_INT32_T) :: cdd_ret_
    END FUNCTION fortran_serde_json_new_i16

    ! @brief Constructs an exact signed 32-bit integer JSON number handle.
    ! @param[in] val Signed 32-bit integer.
    ! @param[out] out_hval Receives positive 31-bit `JSON_VAL` handle.
    ! @return `FORTRAN_SERDE_OK` or error code.
    FUNCTION fortran_serde_json_new_i32(val, out_hval) BIND(C, NAME="fortran_serde_json_new_i32") RESULT(cdd_ret_)
      IMPORT :: C_INT32_T
      IMPLICIT NONE
      INTEGER(C_INT32_T), VALUE :: val
      INTEGER(C_INT32_T), INTENT(OUT) :: out_hval
      INTEGER(C_INT32_T) :: cdd_ret_
    END FUNCTION fortran_serde_json_new_i32

    ! @brief Constructs an exact signed 64-bit integer JSON number handle.
    ! @param[in] val Signed 64-bit integer.
    ! @param[out] out_hval Receives positive 31-bit `JSON_VAL` handle.
    ! @return `FORTRAN_SERDE_OK` or error code.
    FUNCTION fortran_serde_json_new_i64(val, out_hval) BIND(C, NAME="fortran_serde_json_new_i64") RESULT(cdd_ret_)
      IMPORT :: C_INT64_T, C_INT32_T
      IMPLICIT NONE
      INTEGER(C_INT64_T), VALUE :: val
      INTEGER(C_INT32_T), INTENT(OUT) :: out_hval
      INTEGER(C_INT32_T) :: cdd_ret_
    END FUNCTION fortran_serde_json_new_i64

    ! @brief Constructs an exact unsigned 64-bit integer JSON number handle.
    ! @param[in] val Unsigned 64-bit integer.
    ! @param[out] out_hval Receives positive 31-bit `JSON_VAL` handle.
    ! @return `FORTRAN_SERDE_OK` or error code.
    FUNCTION fortran_serde_json_new_u64(val, out_hval) BIND(C, NAME="fortran_serde_json_new_u64") RESULT(cdd_ret_)
      IMPORT :: C_INT64_T, C_INT32_T
      IMPLICIT NONE
      INTEGER(C_INT64_T), VALUE :: val
      INTEGER(C_INT32_T), INTENT(OUT) :: out_hval
      INTEGER(C_INT32_T) :: cdd_ret_
    END FUNCTION fortran_serde_json_new_u64

    ! @brief Constructs an exact signed 128-bit integer JSON number handle.
    ! @param[in] val Pointer to 128-bit signed integer POD.
    ! @param[out] out_hval Receives positive 31-bit `JSON_VAL` handle.
    ! @return `FORTRAN_SERDE_OK` or error code.
    FUNCTION fortran_serde_json_new_i128(val, out_hval) BIND(C, NAME="fortran_serde_json_new_i128") RESULT(cdd_ret_)
      IMPORT :: fortran_serde_i128, C_INT32_T
      IMPLICIT NONE
      TYPE(fortran_serde_i128), INTENT(IN) :: val
      INTEGER(C_INT32_T), INTENT(OUT) :: out_hval
      INTEGER(C_INT32_T) :: cdd_ret_
    END FUNCTION fortran_serde_json_new_i128

    ! @brief Constructs an exact unsigned 128-bit integer JSON number handle.
    ! @param[in] val Pointer to 128-bit unsigned integer POD.
    ! @param[out] out_hval Receives positive 31-bit `JSON_VAL` handle.
    ! @return `FORTRAN_SERDE_OK` or error code.
    FUNCTION fortran_serde_json_new_u128(val, out_hval) BIND(C, NAME="fortran_serde_json_new_u128") RESULT(cdd_ret_)
      IMPORT :: fortran_serde_u128, C_INT32_T
      IMPLICIT NONE
      TYPE(fortran_serde_u128), INTENT(IN) :: val
      INTEGER(C_INT32_T), INTENT(OUT) :: out_hval
      INTEGER(C_INT32_T) :: cdd_ret_
    END FUNCTION fortran_serde_json_new_u128

    ! @brief Constructs an IEEE-754 single-precision JSON number handle.
    ! @param[in] val Single-precision value.
    ! @param[out] out_hval Receives positive 31-bit `JSON_VAL` handle.
    ! @return `FORTRAN_SERDE_OK` or error code.
    FUNCTION fortran_serde_json_new_f32(val, out_hval) BIND(C, NAME="fortran_serde_json_new_f32") RESULT(cdd_ret_)
      IMPORT :: C_FLOAT, C_INT32_T
      IMPLICIT NONE
      REAL(C_FLOAT), VALUE :: val
      INTEGER(C_INT32_T), INTENT(OUT) :: out_hval
      INTEGER(C_INT32_T) :: cdd_ret_
    END FUNCTION fortran_serde_json_new_f32

    ! @brief Constructs an IEEE-754 double-precision JSON number handle.
    ! @param[in] val Double-precision value.
    ! @param[out] out_hval Receives positive 31-bit `JSON_VAL` handle.
    ! @return `FORTRAN_SERDE_OK` or error code.
    FUNCTION fortran_serde_json_new_f64(val, out_hval) BIND(C, NAME="fortran_serde_json_new_f64") RESULT(cdd_ret_)
      IMPORT :: C_DOUBLE, C_INT32_T
      IMPLICIT NONE
      REAL(C_DOUBLE), VALUE :: val
      INTEGER(C_INT32_T), INTENT(OUT) :: out_hval
      INTEGER(C_INT32_T) :: cdd_ret_
    END FUNCTION fortran_serde_json_new_f64

    ! @brief Constructs a complex64 JSON value (`{"re":re,"im":im}` or `[re,im]`).
    ! @param[in] val Pointer to `fortran_serde_complex64_t`.
    ! @param[in] as_tuple `0` for `{"re","im"}` object, non-zero for `[re, im]`.
    ! @param[out] out_hval Receives positive 31-bit `JSON_VAL` handle.
    ! @return `FORTRAN_SERDE_OK` or error code.
    FUNCTION fortran_serde_json_new_complex64(val, as_tuple, out_hval) BIND(C,  &
      &NAME="fortran_serde_json_new_complex64") RESULT(cdd_ret_)
      IMPORT :: fortran_serde_complex64, C_INT32_T
      IMPLICIT NONE
      TYPE(fortran_serde_complex64), INTENT(IN) :: val
      INTEGER(C_INT32_T), VALUE :: as_tuple
      INTEGER(C_INT32_T), INTENT(OUT) :: out_hval
      INTEGER(C_INT32_T) :: cdd_ret_
    END FUNCTION fortran_serde_json_new_complex64

    ! @brief Constructs a complex128 JSON value (`{"re":re,"im":im}` when
    ! `as_tuple == 0`, or `[re, im]` when `as_tuple != 0`).
    ! @param[in] val Pointer to `fortran_serde_complex128_t`.
    ! @param[in] as_tuple `0` for `{"re","im"}` object, non-zero for `[re, im]`.
    ! @param[out] out_hval Receives positive 31-bit `JSON_VAL` handle.
    ! @return `FORTRAN_SERDE_OK` or error code.
    FUNCTION fortran_serde_json_new_complex128(val, as_tuple, out_hval) BIND(C,  &
      &NAME="fortran_serde_json_new_complex128") RESULT(cdd_ret_)
      IMPORT :: fortran_serde_complex128, C_INT32_T
      IMPLICIT NONE
      TYPE(fortran_serde_complex128), INTENT(IN) :: val
      INTEGER(C_INT32_T), VALUE :: as_tuple
      INTEGER(C_INT32_T), INTENT(OUT) :: out_hval
      INTEGER(C_INT32_T) :: cdd_ret_
    END FUNCTION fortran_serde_json_new_complex128

    ! @brief Constructs a JSON string handle (blank-trimmed when `asis == 0`, or
    ! exact `len` bytes including embedded `NUL`s/blanks when `asis != 0`).
    ! @param[in] str Source character/byte buffer.
    ! @param[in] len Byte length of `str`.
    ! @param[in] asis `0` to trim trailing spaces, non-zero to preserve exact
    ! `len`.
    ! @param[out] out_hval Receives positive 31-bit `JSON_VAL` handle.
    ! @return `FORTRAN_SERDE_OK` or error code.
    FUNCTION fortran_serde_json_new_str(str, len, asis, out_hval) BIND(C, NAME="fortran_serde_json_new_str") RESULT( &
      &cdd_ret_)
      IMPORT :: C_CHAR, C_INT32_T
      IMPLICIT NONE
      CHARACTER(KIND=C_CHAR), DIMENSION(*), INTENT(IN) :: str
      INTEGER(C_INT32_T), VALUE :: len
      INTEGER(C_INT32_T), VALUE :: asis
      INTEGER(C_INT32_T), INTENT(OUT) :: out_hval
      INTEGER(C_INT32_T) :: cdd_ret_
    END FUNCTION fortran_serde_json_new_str

    ! @brief Constructs an empty JSON object (`{}`) handle.
    ! @param[out] out_hval Receives positive 31-bit `JSON_VAL` handle.
    ! @return `FORTRAN_SERDE_OK` or error code.
    FUNCTION fortran_serde_json_new_object(out_hval) BIND(C, NAME="fortran_serde_json_new_object") RESULT(cdd_ret_)
      IMPORT :: C_INT32_T
      IMPLICIT NONE
      INTEGER(C_INT32_T), INTENT(OUT) :: out_hval
      INTEGER(C_INT32_T) :: cdd_ret_
    END FUNCTION fortran_serde_json_new_object

    ! @brief Constructs an empty JSON array (`[]`) handle.
    ! @param[out] out_hval Receives positive 31-bit `JSON_VAL` handle.
    ! @return `FORTRAN_SERDE_OK` or error code.
    FUNCTION fortran_serde_json_new_array(out_hval) BIND(C, NAME="fortran_serde_json_new_array") RESULT(cdd_ret_)
      IMPORT :: C_INT32_T
      IMPLICIT NONE
      INTEGER(C_INT32_T), INTENT(OUT) :: out_hval
      INTEGER(C_INT32_T) :: cdd_ret_
    END FUNCTION fortran_serde_json_new_array

    ! @brief Reads a boolean (`0` or `1`) from a `JSON_VAL` handle.
    ! @param[in] hval `JSON_VAL` handle.
    ! @param[out] out_bval Receives `1` (`true`) or `0` (`false`).
    ! @return `FORTRAN_SERDE_OK` or `FORTRAN_SERDE_ERROR_TYPE_MISMATCH` / error.
    FUNCTION fortran_serde_json_get_bool(hval, out_bval) BIND(C, NAME="fortran_serde_json_get_bool") RESULT(cdd_ret_)
      IMPORT :: C_INT32_T
      IMPLICIT NONE
      INTEGER(C_INT32_T), VALUE :: hval
      INTEGER(C_INT32_T), INTENT(OUT) :: out_bval
      INTEGER(C_INT32_T) :: cdd_ret_
    END FUNCTION fortran_serde_json_get_bool

    ! @brief Reads a range-checked signed 8-bit integer from a `JSON_VAL` handle.
    ! @param[in] hval `JSON_VAL` handle.
    ! @param[out] out_val Receives signed 8-bit integer (`-128..127`).
    ! @return `FORTRAN_SERDE_OK`, `FORTRAN_SERDE_ERROR_TYPE_MISMATCH`, or
    ! `FORTRAN_SERDE_ERROR_OVERFLOW`.
    FUNCTION fortran_serde_json_get_i8(hval, out_val) BIND(C, NAME="fortran_serde_json_get_i8") RESULT(cdd_ret_)
      IMPORT :: C_INT32_T, C_CHAR
      IMPLICIT NONE
      INTEGER(C_INT32_T), VALUE :: hval
      CHARACTER(KIND=C_CHAR), DIMENSION(*), INTENT(OUT) :: out_val
      INTEGER(C_INT32_T) :: cdd_ret_
    END FUNCTION fortran_serde_json_get_i8

    ! @brief Reads a range-checked signed 16-bit integer from a `JSON_VAL` handle.
    ! @param[in] hval `JSON_VAL` handle.
    ! @param[out] out_val Receives signed 16-bit integer (`-32768..32767`).
    ! @return `FORTRAN_SERDE_OK`, `FORTRAN_SERDE_ERROR_TYPE_MISMATCH`, or
    ! `FORTRAN_SERDE_ERROR_OVERFLOW`.
    FUNCTION fortran_serde_json_get_i16(hval, out_val) BIND(C, NAME="fortran_serde_json_get_i16") RESULT(cdd_ret_)
      IMPORT :: C_INT32_T, C_INT16_T
      IMPLICIT NONE
      INTEGER(C_INT32_T), VALUE :: hval
      INTEGER(C_INT16_T), INTENT(OUT) :: out_val
      INTEGER(C_INT32_T) :: cdd_ret_
    END FUNCTION fortran_serde_json_get_i16

    ! @brief Reads a range-checked signed 32-bit integer from a `JSON_VAL` handle.
    ! @param[in] hval `JSON_VAL` handle.
    ! @param[out] out_val Receives signed 32-bit integer.
    ! @return `FORTRAN_SERDE_OK`, `FORTRAN_SERDE_ERROR_TYPE_MISMATCH`, or
    ! `FORTRAN_SERDE_ERROR_OVERFLOW`.
    FUNCTION fortran_serde_json_get_i32(hval, out_val) BIND(C, NAME="fortran_serde_json_get_i32") RESULT(cdd_ret_)
      IMPORT :: C_INT32_T
      IMPLICIT NONE
      INTEGER(C_INT32_T), VALUE :: hval
      INTEGER(C_INT32_T), INTENT(OUT) :: out_val
      INTEGER(C_INT32_T) :: cdd_ret_
    END FUNCTION fortran_serde_json_get_i32

    ! @brief Reads an exact signed 64-bit integer from a `JSON_VAL` handle.
    ! @param[in] hval `JSON_VAL` handle.
    ! @param[out] out_val Receives signed 64-bit integer.
    ! @return `FORTRAN_SERDE_OK` or error code.
    FUNCTION fortran_serde_json_get_i64(hval, out_val) BIND(C, NAME="fortran_serde_json_get_i64") RESULT(cdd_ret_)
      IMPORT :: C_INT32_T, C_INT64_T
      IMPLICIT NONE
      INTEGER(C_INT32_T), VALUE :: hval
      INTEGER(C_INT64_T), INTENT(OUT) :: out_val
      INTEGER(C_INT32_T) :: cdd_ret_
    END FUNCTION fortran_serde_json_get_i64

    ! @brief Reads an exact unsigned 64-bit integer from a `JSON_VAL` handle.
    ! @param[in] hval `JSON_VAL` handle.
    ! @param[out] out_val Receives unsigned 64-bit integer.
    ! @return `FORTRAN_SERDE_OK` or error code.
    FUNCTION fortran_serde_json_get_u64(hval, out_val) BIND(C, NAME="fortran_serde_json_get_u64") RESULT(cdd_ret_)
      IMPORT :: C_INT32_T, C_INT64_T
      IMPLICIT NONE
      INTEGER(C_INT32_T), VALUE :: hval
      INTEGER(C_INT64_T), INTENT(OUT) :: out_val
      INTEGER(C_INT32_T) :: cdd_ret_
    END FUNCTION fortran_serde_json_get_u64

    ! @brief Reads an exact signed 128-bit integer from a `JSON_VAL` handle.
    ! @param[in] hval `JSON_VAL` handle.
    ! @param[out] out_val Receives signed 128-bit integer POD.
    ! @return `FORTRAN_SERDE_OK` or error code.
    FUNCTION fortran_serde_json_get_i128(hval, out_val) BIND(C, NAME="fortran_serde_json_get_i128") RESULT(cdd_ret_)
      IMPORT :: C_INT32_T, fortran_serde_i128
      IMPLICIT NONE
      INTEGER(C_INT32_T), VALUE :: hval
      TYPE(fortran_serde_i128), INTENT(OUT) :: out_val
      INTEGER(C_INT32_T) :: cdd_ret_
    END FUNCTION fortran_serde_json_get_i128

    ! @brief Reads an exact unsigned 128-bit integer from a `JSON_VAL` handle.
    ! @param[in] hval `JSON_VAL` handle.
    ! @param[out] out_val Receives unsigned 128-bit integer POD.
    ! @return `FORTRAN_SERDE_OK` or error code.
    FUNCTION fortran_serde_json_get_u128(hval, out_val) BIND(C, NAME="fortran_serde_json_get_u128") RESULT(cdd_ret_)
      IMPORT :: C_INT32_T, fortran_serde_u128
      IMPLICIT NONE
      INTEGER(C_INT32_T), VALUE :: hval
      TYPE(fortran_serde_u128), INTENT(OUT) :: out_val
      INTEGER(C_INT32_T) :: cdd_ret_
    END FUNCTION fortran_serde_json_get_u128

    ! @brief Reads a single-precision `float` from a `JSON_VAL` handle.
    ! @param[in] hval `JSON_VAL` handle.
    ! @param[out] out_val Receives `float` value.
    ! @return `FORTRAN_SERDE_OK` or error code.
    FUNCTION fortran_serde_json_get_f32(hval, out_val) BIND(C, NAME="fortran_serde_json_get_f32") RESULT(cdd_ret_)
      IMPORT :: C_INT32_T, C_FLOAT
      IMPLICIT NONE
      INTEGER(C_INT32_T), VALUE :: hval
      REAL(C_FLOAT), INTENT(OUT) :: out_val
      INTEGER(C_INT32_T) :: cdd_ret_
    END FUNCTION fortran_serde_json_get_f32

    ! @brief Reads a double-precision `double` from a `JSON_VAL` handle.
    ! @param[in] hval `JSON_VAL` handle.
    ! @param[out] out_val Receives `double` value.
    ! @return `FORTRAN_SERDE_OK` or error code.
    FUNCTION fortran_serde_json_get_f64(hval, out_val) BIND(C, NAME="fortran_serde_json_get_f64") RESULT(cdd_ret_)
      IMPORT :: C_INT32_T, C_DOUBLE
      IMPLICIT NONE
      INTEGER(C_INT32_T), VALUE :: hval
      REAL(C_DOUBLE), INTENT(OUT) :: out_val
      INTEGER(C_INT32_T) :: cdd_ret_
    END FUNCTION fortran_serde_json_get_f64

    ! @brief Reads the exact unparsed numeric lexeme of a `JSONNumber` node.
    ! @param[in] hval `JSON_VAL` handle of type `FORTRAN_SERDE_JSON_NUMBER`.
    ! @param[out] out_fstr Destination blank-padded Fortran buffer.
    ! @param[in] fcap Capacity of `out_fstr` in bytes.
    ! @param[out] out_len Optional pointer receiving lexeme length.
    ! @return `FORTRAN_SERDE_OK` or error code.
    FUNCTION fortran_serde_json_get_raw_num(hval, out_fstr, fcap, out_len) BIND(C,  &
      &NAME="fortran_serde_json_get_raw_num") RESULT(cdd_ret_)
      IMPORT :: C_INT32_T, C_CHAR
      IMPLICIT NONE
      INTEGER(C_INT32_T), VALUE :: hval
      CHARACTER(KIND=C_CHAR), DIMENSION(*), INTENT(OUT) :: out_fstr
      INTEGER(C_INT32_T), VALUE :: fcap
      INTEGER(C_INT32_T), INTENT(OUT) :: out_len
      INTEGER(C_INT32_T) :: cdd_ret_
    END FUNCTION fortran_serde_json_get_raw_num

    ! @brief Reads a complex64 value from either `{"re":..,"im":..}` or `[re,im]`.
    ! @param[in] hval `JSON_VAL` handle.
    ! @param[out] out_val Receives `fortran_serde_complex64_t`.
    ! @return `FORTRAN_SERDE_OK` or error code.
    FUNCTION fortran_serde_json_get_complex64(hval, out_val) BIND(C, NAME="fortran_serde_json_get_complex64") RESULT( &
      &cdd_ret_)
      IMPORT :: C_INT32_T, fortran_serde_complex64
      IMPLICIT NONE
      INTEGER(C_INT32_T), VALUE :: hval
      TYPE(fortran_serde_complex64), INTENT(OUT) :: out_val
      INTEGER(C_INT32_T) :: cdd_ret_
    END FUNCTION fortran_serde_json_get_complex64

    ! @brief Reads a complex128 value from either `{"re":..,"im":..}` or `[re,im]`.
    ! @param[in] hval `JSON_VAL` handle.
    ! @param[out] out_val Receives `fortran_serde_complex128_t`.
    ! @return `FORTRAN_SERDE_OK` or error code.
    FUNCTION fortran_serde_json_get_complex128(hval, out_val) BIND(C, NAME="fortran_serde_json_get_complex128")  &
      &RESULT(cdd_ret_)
      IMPORT :: C_INT32_T, fortran_serde_complex128
      IMPLICIT NONE
      INTEGER(C_INT32_T), VALUE :: hval
      TYPE(fortran_serde_complex128), INTENT(OUT) :: out_val
      INTEGER(C_INT32_T) :: cdd_ret_
    END FUNCTION fortran_serde_json_get_complex128

    ! @brief Queries the exact byte length (including embedded `NUL`s) of a
    ! `JSONString` node.
    ! @param[in] hval `JSON_VAL` handle of type `FORTRAN_SERDE_JSON_STRING`.
    ! @param[out] out_len Receives exact string byte length.
    ! @return `FORTRAN_SERDE_OK` or error code.
    FUNCTION fortran_serde_json_get_str_len(hval, out_len) BIND(C, NAME="fortran_serde_json_get_str_len") RESULT( &
      &cdd_ret_)
      IMPORT :: C_INT32_T
      IMPLICIT NONE
      INTEGER(C_INT32_T), VALUE :: hval
      INTEGER(C_INT32_T), INTENT(OUT) :: out_len
      INTEGER(C_INT32_T) :: cdd_ret_
    END FUNCTION fortran_serde_json_get_str_len

    ! @brief Copies a `JSONString` (preserving embedded `NUL` bytes) into a
    ! blank-padded Fortran `CHARACTER` buffer.
    ! @param[in] hval `JSON_VAL` handle of type `FORTRAN_SERDE_JSON_STRING`.
    ! @param[out] out_fstr Destination Fortran buffer.
    ! @param[in] fcap Capacity of `out_fstr` in bytes.
    ! @param[out] out_len Optional pointer receiving exact string byte length.
    ! @return `FORTRAN_SERDE_OK` or error code.
    FUNCTION fortran_serde_json_get_str(hval, out_fstr, fcap, out_len) BIND(C, NAME="fortran_serde_json_get_str")  &
      &RESULT(cdd_ret_)
      IMPORT :: C_INT32_T, C_CHAR
      IMPLICIT NONE
      INTEGER(C_INT32_T), VALUE :: hval
      CHARACTER(KIND=C_CHAR), DIMENSION(*), INTENT(OUT) :: out_fstr
      INTEGER(C_INT32_T), VALUE :: fcap
      INTEGER(C_INT32_T), INTENT(OUT) :: out_len
      INTEGER(C_INT32_T) :: cdd_ret_
    END FUNCTION fortran_serde_json_get_str

    ! @brief Returns a zero-copy borrowed pointer and byte length to the internal
    ! UTF-8 buffer of a `JSONString` node (for `C_F_STRPOINTER` / `C_F_POINTER`).
    ! @param[in] hval `JSON_VAL` handle of type `FORTRAN_SERDE_JSON_STRING`.
    ! @param[out] out_ptr Receives `const char *` pointer owned by `hval`.
    ! @param[out] out_len Receives exact byte length excluding trailing NUL.
    ! @return `FORTRAN_SERDE_OK` or error code.
    FUNCTION fortran_serde_json_get_str_ptr(hval, out_ptr, out_len) BIND(C, NAME="fortran_serde_json_get_str_ptr")  &
      &RESULT(cdd_ret_)
      IMPORT :: C_INT32_T, C_PTR
      IMPLICIT NONE
      INTEGER(C_INT32_T), VALUE :: hval
      TYPE(C_PTR), INTENT(OUT) :: out_ptr
      INTEGER(C_INT32_T), INTENT(OUT) :: out_len
      INTEGER(C_INT32_T) :: cdd_ret_
    END FUNCTION fortran_serde_json_get_str_ptr

    ! @brief Deep-clones a `JSON_VAL` tree into a new owned `JSON_VAL` handle.
    ! @param[in] hval Source `JSON_VAL` handle.
    ! @param[out] out_clone Receives newly allocated `JSON_VAL` handle.
    ! @return `FORTRAN_SERDE_OK` or error code.
    FUNCTION fortran_serde_json_deep_copy(hval, out_clone) BIND(C, NAME="fortran_serde_json_deep_copy") RESULT(cdd_ret_)
      IMPORT :: C_INT32_T
      IMPLICIT NONE
      INTEGER(C_INT32_T), VALUE :: hval
      INTEGER(C_INT32_T), INTENT(OUT) :: out_clone
      INTEGER(C_INT32_T) :: cdd_ret_
    END FUNCTION fortran_serde_json_deep_copy

    ! @brief Tests structural equality of two `JSON_VAL` handles.
    ! @param[in] ha First `JSON_VAL` handle.
    ! @param[in] hb Second `JSON_VAL` handle.
    ! @param[out] out_eq Receives `1` if structurally equal, `0` otherwise.
    ! @return `FORTRAN_SERDE_OK` or error code.
    FUNCTION fortran_serde_json_equals(ha, hb, out_eq) BIND(C, NAME="fortran_serde_json_equals") RESULT(cdd_ret_)
      IMPORT :: C_INT32_T
      IMPLICIT NONE
      INTEGER(C_INT32_T), VALUE :: ha
      INTEGER(C_INT32_T), VALUE :: hb
      INTEGER(C_INT32_T), INTENT(OUT) :: out_eq
      INTEGER(C_INT32_T) :: cdd_ret_
    END FUNCTION fortran_serde_json_equals

    ! @brief Queries the 1-based source line, column, and byte offset of a parsed
    ! `JSON_VAL` node.
    ! @param[in] hval `JSON_VAL` handle.
    ! @param[out] out_loc Receives source location POD.
    ! @return `FORTRAN_SERDE_OK` or error code.
    FUNCTION fortran_serde_json_location(hval, out_loc) BIND(C, NAME="fortran_serde_json_location") RESULT(cdd_ret_)
      IMPORT :: C_INT32_T, fortran_serde_json_parse_err
      IMPLICIT NONE
      INTEGER(C_INT32_T), VALUE :: hval
      TYPE(fortran_serde_json_parse_err), INTENT(OUT) :: out_loc
      INTEGER(C_INT32_T) :: cdd_ret_
    END FUNCTION fortran_serde_json_location

    ! @brief Returns the key-value entry count of a `JSONObject` handle.
    ! @param[in] hobj `JSON_VAL` handle of type `FORTRAN_SERDE_JSON_OBJECT`.
    ! @param[out] out_count Receives number of entries.
    ! @return `FORTRAN_SERDE_OK` or error code.
    FUNCTION fortran_serde_json_obj_count(hobj, out_count) BIND(C, NAME="fortran_serde_json_obj_count") RESULT(cdd_ret_)
      IMPORT :: C_INT32_T
      IMPLICIT NONE
      INTEGER(C_INT32_T), VALUE :: hobj
      INTEGER(C_INT32_T), INTENT(OUT) :: out_count
      INTEGER(C_INT32_T) :: cdd_ret_
    END FUNCTION fortran_serde_json_obj_count

    ! @brief Retrieves the key and borrowed child `JSON_VAL` handle at 1-based
    ! `entry_idx` inside a `JSONObject`.
    ! @param[in] hobj `JSON_VAL` object handle.
    ! @param[in] entry_idx 1-based entry index (`1..count`).
    ! @param[out] out_key Destination blank-padded Fortran key buffer.
    ! @param[in] key_cap Capacity of `out_key` in bytes.
    ! @param[out] out_key_len Optional pointer receiving key length.
    ! @param[out] out_child_hval Optional pointer receiving borrowed `JSON_VAL`.
    ! @return `FORTRAN_SERDE_OK` or error code.
    FUNCTION fortran_serde_json_obj_entry_at(hobj, entry_idx, out_key, key_cap, out_key_len, out_child_hval) BIND(C,  &
      &NAME="fortran_serde_json_obj_entry_at") RESULT(cdd_ret_)
      IMPORT :: C_INT32_T, C_CHAR
      IMPLICIT NONE
      INTEGER(C_INT32_T), VALUE :: hobj
      INTEGER(C_INT32_T), VALUE :: entry_idx
      CHARACTER(KIND=C_CHAR), DIMENSION(*), INTENT(OUT) :: out_key
      INTEGER(C_INT32_T), VALUE :: key_cap
      INTEGER(C_INT32_T), INTENT(OUT) :: out_key_len
      INTEGER(C_INT32_T), INTENT(OUT) :: out_child_hval
      INTEGER(C_INT32_T) :: cdd_ret_
    END FUNCTION fortran_serde_json_obj_entry_at

    ! @brief Checks whether `key` (or dot-path when `use_dot != 0`) exists in
    ! `hobj`.
    ! @param[in] hobj `JSON_VAL` object handle.
    ! @param[in] key Key or dot-separated path string.
    ! @param[in] key_len Byte length of `key`.
    ! @param[in] use_dot `0` for direct O(1) key, non-zero for dot-separated path.
    ! @param[out] out_has Receives `1` if present, `0` otherwise.
    ! @return `FORTRAN_SERDE_OK` or error code.
    FUNCTION fortran_serde_json_obj_has(hobj, key, key_len, use_dot, out_has) BIND(C,  &
      &NAME="fortran_serde_json_obj_has") RESULT(cdd_ret_)
      IMPORT :: C_INT32_T, C_CHAR
      IMPLICIT NONE
      INTEGER(C_INT32_T), VALUE :: hobj
      CHARACTER(KIND=C_CHAR), DIMENSION(*), INTENT(IN) :: key
      INTEGER(C_INT32_T), VALUE :: key_len
      INTEGER(C_INT32_T), VALUE :: use_dot
      INTEGER(C_INT32_T), INTENT(OUT) :: out_has
      INTEGER(C_INT32_T) :: cdd_ret_
    END FUNCTION fortran_serde_json_obj_has

    ! @brief Retrieves a borrowed child `JSON_VAL` handle by key or dot-path.
    ! @param[in] hobj `JSON_VAL` object handle.
    ! @param[in] key Key or dot-separated path string.
    ! @param[in] key_len Byte length of `key`.
    ! @param[in] use_dot `0` for direct key, non-zero for dot-separated path.
    ! @param[out] out_child_hval Receives borrowed `JSON_VAL` handle.
    ! @return `FORTRAN_SERDE_OK` or `FORTRAN_SERDE_ERROR_NOT_FOUND` / error code.
    FUNCTION fortran_serde_json_obj_get_val(hobj, key, key_len, use_dot, out_child_hval) BIND(C,  &
      &NAME="fortran_serde_json_obj_get_val") RESULT(cdd_ret_)
      IMPORT :: C_INT32_T, C_CHAR
      IMPLICIT NONE
      INTEGER(C_INT32_T), VALUE :: hobj
      CHARACTER(KIND=C_CHAR), DIMENSION(*), INTENT(IN) :: key
      INTEGER(C_INT32_T), VALUE :: key_len
      INTEGER(C_INT32_T), VALUE :: use_dot
      INTEGER(C_INT32_T), INTENT(OUT) :: out_child_hval
      INTEGER(C_INT32_T) :: cdd_ret_
    END FUNCTION fortran_serde_json_obj_get_val

    ! @brief Sets a deep copy of `hval` onto `hobj` by key or dot-path (`use_dot`).
    ! @param[in] hobj `JSON_VAL` object handle.
    ! @param[in] key Key or dot-separated path string.
    ! @param[in] key_len Byte length of `key`.
    ! @param[in] use_dot `0` for direct key, non-zero for dot-separated path.
    ! @param[in] hval Value handle to copy and attach.
    ! @return `FORTRAN_SERDE_OK` or error code.
    FUNCTION fortran_serde_json_obj_set_val(hobj, key, key_len, use_dot, hval) BIND(C,  &
      &NAME="fortran_serde_json_obj_set_val") RESULT(cdd_ret_)
      IMPORT :: C_INT32_T, C_CHAR
      IMPLICIT NONE
      INTEGER(C_INT32_T), VALUE :: hobj
      CHARACTER(KIND=C_CHAR), DIMENSION(*), INTENT(IN) :: key
      INTEGER(C_INT32_T), VALUE :: key_len
      INTEGER(C_INT32_T), VALUE :: use_dot
      INTEGER(C_INT32_T), VALUE :: hval
      INTEGER(C_INT32_T) :: cdd_ret_
    END FUNCTION fortran_serde_json_obj_set_val

    ! @brief Convenience setter storing a signed 64-bit integer on `hobj` by key or
    ! dot-path.
    ! @param[in] hobj `JSON_VAL` object handle.
    ! @param[in] key Key or dot-separated path string.
    ! @param[in] key_len Byte length of `key`.
    ! @param[in] use_dot `0` for direct key, non-zero for dot-separated path.
    ! @param[in] val Signed 64-bit integer value.
    ! @return `FORTRAN_SERDE_OK` or error code.
    FUNCTION fortran_serde_json_obj_set_i64(hobj, key, key_len, use_dot, val) BIND(C,  &
      &NAME="fortran_serde_json_obj_set_i64") RESULT(cdd_ret_)
      IMPORT :: C_INT32_T, C_CHAR, C_INT64_T
      IMPLICIT NONE
      INTEGER(C_INT32_T), VALUE :: hobj
      CHARACTER(KIND=C_CHAR), DIMENSION(*), INTENT(IN) :: key
      INTEGER(C_INT32_T), VALUE :: key_len
      INTEGER(C_INT32_T), VALUE :: use_dot
      INTEGER(C_INT64_T), VALUE :: val
      INTEGER(C_INT32_T) :: cdd_ret_
    END FUNCTION fortran_serde_json_obj_set_i64

    ! @brief Convenience setter storing a `double` on `hobj` by key or dot-path.
    ! @param[in] hobj `JSON_VAL` object handle.
    ! @param[in] key Key or dot-separated path string.
    ! @param[in] key_len Byte length of `key`.
    ! @param[in] use_dot `0` for direct key, non-zero for dot-separated path.
    ! @param[in] val Double-precision floating-point value.
    ! @return `FORTRAN_SERDE_OK` or error code.
    FUNCTION fortran_serde_json_obj_set_f64(hobj, key, key_len, use_dot, val) BIND(C,  &
      &NAME="fortran_serde_json_obj_set_f64") RESULT(cdd_ret_)
      IMPORT :: C_INT32_T, C_CHAR, C_DOUBLE
      IMPLICIT NONE
      INTEGER(C_INT32_T), VALUE :: hobj
      CHARACTER(KIND=C_CHAR), DIMENSION(*), INTENT(IN) :: key
      INTEGER(C_INT32_T), VALUE :: key_len
      INTEGER(C_INT32_T), VALUE :: use_dot
      REAL(C_DOUBLE), VALUE :: val
      INTEGER(C_INT32_T) :: cdd_ret_
    END FUNCTION fortran_serde_json_obj_set_f64

    ! @brief Convenience setter storing a string on `hobj` by key or dot-path.
    ! @param[in] hobj `JSON_VAL` object handle.
    ! @param[in] key Key or dot-separated path string.
    ! @param[in] key_len Byte length of `key`.
    ! @param[in] use_dot `0` for direct key, non-zero for dot-separated path.
    ! @param[in] val_str Fortran string value (trailing spaces trimmed).
    ! @param[in] val_len Byte length of `val_str`.
    ! @return `FORTRAN_SERDE_OK` or error code.
    FUNCTION fortran_serde_json_obj_set_str(hobj, key, key_len, use_dot, val_str, val_len) BIND(C,  &
      &NAME="fortran_serde_json_obj_set_str") RESULT(cdd_ret_)
      IMPORT :: C_INT32_T, C_CHAR
      IMPLICIT NONE
      INTEGER(C_INT32_T), VALUE :: hobj
      CHARACTER(KIND=C_CHAR), DIMENSION(*), INTENT(IN) :: key
      INTEGER(C_INT32_T), VALUE :: key_len
      INTEGER(C_INT32_T), VALUE :: use_dot
      CHARACTER(KIND=C_CHAR), DIMENSION(*), INTENT(IN) :: val_str
      INTEGER(C_INT32_T), VALUE :: val_len
      INTEGER(C_INT32_T) :: cdd_ret_
    END FUNCTION fortran_serde_json_obj_set_str

    ! @brief Removes a key or dot-path (`use_dot != 0`) from `hobj`, or clears all
    ! keys when `clear_all != 0`.
    ! @param[in] hobj `JSON_VAL` object handle.
    ! @param[in] key Key or dot-separated path (ignored when `clear_all != 0`).
    ! @param[in] key_len Byte length of `key`.
    ! @param[in] use_dot `0` for direct key, non-zero for dot-separated path.
    ! @param[in] clear_all Non-zero to clear every entry in `hobj`.
    ! @return `FORTRAN_SERDE_OK` or error code.
    FUNCTION fortran_serde_json_obj_remove(hobj, key, key_len, use_dot, clear_all) BIND(C,  &
      &NAME="fortran_serde_json_obj_remove") RESULT(cdd_ret_)
      IMPORT :: C_INT32_T, C_CHAR
      IMPLICIT NONE
      INTEGER(C_INT32_T), VALUE :: hobj
      CHARACTER(KIND=C_CHAR), DIMENSION(*), INTENT(IN) :: key
      INTEGER(C_INT32_T), VALUE :: key_len
      INTEGER(C_INT32_T), VALUE :: use_dot
      INTEGER(C_INT32_T), VALUE :: clear_all
      INTEGER(C_INT32_T) :: cdd_ret_
    END FUNCTION fortran_serde_json_obj_remove

    ! @brief Returns the element count of a `JSONArray` handle.
    ! @param[in] harr `JSON_VAL` handle of type `FORTRAN_SERDE_JSON_ARRAY`.
    ! @param[out] out_count Receives number of elements.
    ! @return `FORTRAN_SERDE_OK` or error code.
    FUNCTION fortran_serde_json_arr_count(harr, out_count) BIND(C, NAME="fortran_serde_json_arr_count") RESULT(cdd_ret_)
      IMPORT :: C_INT32_T
      IMPLICIT NONE
      INTEGER(C_INT32_T), VALUE :: harr
      INTEGER(C_INT32_T), INTENT(OUT) :: out_count
      INTEGER(C_INT32_T) :: cdd_ret_
    END FUNCTION fortran_serde_json_arr_count

    ! @brief Retrieves a borrowed element `JSON_VAL` handle at 1-based `elem_idx`.
    ! @param[in] harr `JSON_VAL` array handle.
    ! @param[in] elem_idx 1-based element index (`1..count`).
    ! @param[out] out_elem_hval Receives borrowed `JSON_VAL` handle.
    ! @return `FORTRAN_SERDE_OK` or `FORTRAN_SERDE_ERROR_OUT_OF_RANGE` / error.
    FUNCTION fortran_serde_json_arr_get_val(harr, elem_idx, out_elem_hval) BIND(C,  &
      &NAME="fortran_serde_json_arr_get_val") RESULT(cdd_ret_)
      IMPORT :: C_INT32_T
      IMPLICIT NONE
      INTEGER(C_INT32_T), VALUE :: harr
      INTEGER(C_INT32_T), VALUE :: elem_idx
      INTEGER(C_INT32_T), INTENT(OUT) :: out_elem_hval
      INTEGER(C_INT32_T) :: cdd_ret_
    END FUNCTION fortran_serde_json_arr_get_val

    ! @brief Appends a deep copy of `hval` to the end of `harr`.
    ! @param[in] harr `JSON_VAL` array handle.
    ! @param[in] hval Element `JSON_VAL` handle to clone and append.
    ! @return `FORTRAN_SERDE_OK` or error code.
    FUNCTION fortran_serde_json_arr_append_val(harr, hval) BIND(C, NAME="fortran_serde_json_arr_append_val") RESULT( &
      &cdd_ret_)
      IMPORT :: C_INT32_T
      IMPLICIT NONE
      INTEGER(C_INT32_T), VALUE :: harr
      INTEGER(C_INT32_T), VALUE :: hval
      INTEGER(C_INT32_T) :: cdd_ret_
    END FUNCTION fortran_serde_json_arr_append_val

    ! @brief Replaces (`insert_mode == 0`) or inserts (`insert_mode != 0`) a deep
    ! copy of `hval` at 1-based `elem_idx` in `harr`.
    ! @param[in] harr `JSON_VAL` array handle.
    ! @param[in] elem_idx 1-based index (`1..count`, or `1..count+1` on insert).
    ! @param[in] insert_mode `0` to replace in-place, non-zero to insert & shift.
    ! @param[in] hval Element `JSON_VAL` handle to clone.
    ! @return `FORTRAN_SERDE_OK` or error code.
    FUNCTION fortran_serde_json_arr_put_val(harr, elem_idx, insert_mode, hval) BIND(C,  &
      &NAME="fortran_serde_json_arr_put_val") RESULT(cdd_ret_)
      IMPORT :: C_INT32_T
      IMPLICIT NONE
      INTEGER(C_INT32_T), VALUE :: harr
      INTEGER(C_INT32_T), VALUE :: elem_idx
      INTEGER(C_INT32_T), VALUE :: insert_mode
      INTEGER(C_INT32_T), VALUE :: hval
      INTEGER(C_INT32_T) :: cdd_ret_
    END FUNCTION fortran_serde_json_arr_put_val

    ! @brief Removes 1-based `elem_idx` from `harr` (`clear_all == 0`) or clears
    ! the entire array (`clear_all != 0`).
    ! @param[in] harr `JSON_VAL` array handle.
    ! @param[in] elem_idx 1-based element index (`1..count`).
    ! @param[in] clear_all Non-zero to remove all elements.
    ! @return `FORTRAN_SERDE_OK` or error code.
    FUNCTION fortran_serde_json_arr_remove(harr, elem_idx, clear_all) BIND(C, NAME="fortran_serde_json_arr_remove")  &
      &RESULT(cdd_ret_)
      IMPORT :: C_INT32_T
      IMPLICIT NONE
      INTEGER(C_INT32_T), VALUE :: harr
      INTEGER(C_INT32_T), VALUE :: elem_idx
      INTEGER(C_INT32_T), VALUE :: clear_all
      INTEGER(C_INT32_T) :: cdd_ret_
    END FUNCTION fortran_serde_json_arr_remove

    ! @brief Adopts an external `JSON_Value *` (`void *`) as an owned 31-bit
    ! `JSON_VAL` handle.
    ! @param[in] raw_json_val Non-NULL `JSON_Value *` pointer to take ownership of.
    ! @param[out] out_hval Receives owned 31-bit `JSON_VAL` handle.
    ! @return `FORTRAN_SERDE_OK` or error code.
    FUNCTION fortran_serde_json_adopt_raw(raw_json_val, out_hval) BIND(C, NAME="fortran_serde_json_adopt_raw") RESULT( &
      &cdd_ret_)
      IMPORT :: C_PTR, C_INT32_T
      IMPLICIT NONE
      TYPE(C_PTR), VALUE :: raw_json_val
      INTEGER(C_INT32_T), INTENT(OUT) :: out_hval
      INTEGER(C_INT32_T) :: cdd_ret_
    END FUNCTION fortran_serde_json_adopt_raw

    ! @brief Wraps an external `JSON_Value *` (`void *`) as a borrowed non-owning
    ! 31-bit `JSON_VAL` handle.
    ! @param[in] raw_json_val Non-NULL borrowed `JSON_Value *` pointer.
    ! @param[out] out_hval Receives borrowed 31-bit `JSON_VAL` handle.
    ! @return `FORTRAN_SERDE_OK` or error code.
    FUNCTION fortran_serde_json_borrow_raw(raw_json_val, out_hval) BIND(C, NAME="fortran_serde_json_borrow_raw")  &
      &RESULT(cdd_ret_)
      IMPORT :: C_PTR, C_INT32_T
      IMPLICIT NONE
      TYPE(C_PTR), VALUE :: raw_json_val
      INTEGER(C_INT32_T), INTENT(OUT) :: out_hval
      INTEGER(C_INT32_T) :: cdd_ret_
    END FUNCTION fortran_serde_json_borrow_raw

    ! @brief Borrows the underlying `JSON_Value *` (`void **`) from `hval` without
    ! releasing or detaching `hval`.
    ! @param[in] hval Active `JSON_VAL` handle.
    ! @param[out] out_raw_json_val Receives `JSON_Value *` pointer.
    ! @return `FORTRAN_SERDE_OK` or error code.
    FUNCTION fortran_serde_json_to_raw(hval, out_raw_json_val) BIND(C, NAME="fortran_serde_json_to_raw") RESULT( &
      &cdd_ret_)
      IMPORT :: C_INT32_T, C_PTR
      IMPLICIT NONE
      INTEGER(C_INT32_T), VALUE :: hval
      TYPE(C_PTR), INTENT(OUT) :: out_raw_json_val
      INTEGER(C_INT32_T) :: cdd_ret_
    END FUNCTION fortran_serde_json_to_raw

    ! @brief Detaches the owned `JSON_Value *` (`void **`) from `hval` for
    ! zero-copy handoff to `c-rest-framework` (`c_rest_response_json_obj`).
    ! @param[in] hval Owned `JSON_VAL` handle (retired on success).
    ! @param[out] out_raw_json_val Receives detached `JSON_Value *` pointer.
    ! @return `FORTRAN_SERDE_OK` or `FORTRAN_SERDE_ERROR_OWNERSHIP_VIOLATION` /
    ! error code.
    FUNCTION fortran_serde_json_detach_raw(hval, out_raw_json_val) BIND(C, NAME="fortran_serde_json_detach_raw")  &
      &RESULT(cdd_ret_)
      IMPORT :: C_INT32_T, C_PTR
      IMPLICIT NONE
      INTEGER(C_INT32_T), VALUE :: hval
      TYPE(C_PTR), INTENT(OUT) :: out_raw_json_val
      INTEGER(C_INT32_T) :: cdd_ret_
    END FUNCTION fortran_serde_json_detach_raw

    ! @brief Computes the serialized byte length (excluding NUL) of `hval`.
    ! @param[in] hval `JSON_VAL` handle.
    ! @param[in] mode `0` = compact, `1` = pretty, `2` = RFC 8785 canonical JCS.
    ! @param[out] out_len Receives exact serialized byte length.
    ! @return `FORTRAN_SERDE_OK` or error code.
    FUNCTION fortran_serde_json_serialized_len(hval, mode, out_len) BIND(C, NAME="fortran_serde_json_serialized_len")  &
      &RESULT(cdd_ret_)
      IMPORT :: C_INT32_T
      IMPLICIT NONE
      INTEGER(C_INT32_T), VALUE :: hval
      INTEGER(C_INT32_T), VALUE :: mode
      INTEGER(C_INT32_T), INTENT(OUT) :: out_len
      INTEGER(C_INT32_T) :: cdd_ret_
    END FUNCTION fortran_serde_json_serialized_len

    ! @brief Serializes `hval` into a blank-padded Fortran `CHARACTER` buffer.
    ! @param[in] hval `JSON_VAL` handle.
    ! @param[in] mode `0` = compact, `1` = pretty, `2` = RFC 8785 canonical JCS.
    ! @param[out] out_fstr Destination Fortran buffer.
    ! @param[in] fcap Capacity of `out_fstr` in bytes.
    ! @param[out] out_len Optional pointer receiving exact JSON byte length.
    ! @return `FORTRAN_SERDE_OK` or `FORTRAN_SERDE_ERROR_TRUNCATION` / error code.
    FUNCTION fortran_serde_json_serialize(hval, mode, out_fstr, fcap, out_len) BIND(C,  &
      &NAME="fortran_serde_json_serialize") RESULT(cdd_ret_)
      IMPORT :: C_INT32_T, C_CHAR
      IMPLICIT NONE
      INTEGER(C_INT32_T), VALUE :: hval
      INTEGER(C_INT32_T), VALUE :: mode
      CHARACTER(KIND=C_CHAR), DIMENSION(*), INTENT(OUT) :: out_fstr
      INTEGER(C_INT32_T), VALUE :: fcap
      INTEGER(C_INT32_T), INTENT(OUT) :: out_len
      INTEGER(C_INT32_T) :: cdd_ret_
    END FUNCTION fortran_serde_json_serialize

    ! @brief Serializes `hval` to a heap-allocated NUL-terminated C string for
    ! zero-extra-copy F2003/F2023 consumption (`free` via
    ! `fortran_serde_json_free_cstr`).
    ! @param[in] hval `JSON_VAL` handle.
    ! @param[in] mode `0` = compact, `1` = pretty, `2` = RFC 8785 canonical JCS.
    ! @param[out] out_cstr Receives heap-allocated `char *`.
    ! @param[out] out_len Optional pointer receiving string byte length.
    ! @return `FORTRAN_SERDE_OK` or error code.
    FUNCTION fortran_serde_json_serialize_cstr(hval, mode, out_cstr, out_len) BIND(C,  &
      &NAME="fortran_serde_json_serialize_cstr") RESULT(cdd_ret_)
      IMPORT :: C_INT32_T, C_PTR
      IMPLICIT NONE
      INTEGER(C_INT32_T), VALUE :: hval
      INTEGER(C_INT32_T), VALUE :: mode
      TYPE(C_PTR), INTENT(OUT) :: out_cstr
      INTEGER(C_INT32_T), INTENT(OUT) :: out_len
      INTEGER(C_INT32_T) :: cdd_ret_
    END FUNCTION fortran_serde_json_serialize_cstr

    ! @brief Frees a C string allocated by `fortran_serde_json_serialize_cstr`.
    ! @param[in] cstr Heap string pointer (safe on NULL).
    ! @return `FORTRAN_SERDE_OK`.
    FUNCTION fortran_serde_json_free_cstr(cstr) BIND(C, NAME="fortran_serde_json_free_cstr") RESULT(cdd_ret_)
      IMPORT :: C_PTR, C_INT32_T
      IMPLICIT NONE
      TYPE(C_PTR), VALUE :: cstr
      INTEGER(C_INT32_T) :: cdd_ret_
    END FUNCTION fortran_serde_json_free_cstr

    ! @brief Serializes `hval` directly to a file on disk.
    ! @param[in] hval `JSON_VAL` handle.
    ! @param[in] path_str Destination file path (trailing blanks trimmed).
    ! @param[in] path_len Byte length of `path_str`.
    ! @param[in] pretty Non-zero for pretty-printed output, `0` for compact.
    ! @return `FORTRAN_SERDE_OK` or error code.
    FUNCTION fortran_serde_json_serialize_file(hval, path_str, path_len, pretty) BIND(C,  &
      &NAME="fortran_serde_json_serialize_file") RESULT(cdd_ret_)
      IMPORT :: C_INT32_T, C_CHAR
      IMPLICIT NONE
      INTEGER(C_INT32_T), VALUE :: hval
      CHARACTER(KIND=C_CHAR), DIMENSION(*), INTENT(IN) :: path_str
      INTEGER(C_INT32_T), VALUE :: path_len
      INTEGER(C_INT32_T), VALUE :: pretty
      INTEGER(C_INT32_T) :: cdd_ret_
    END FUNCTION fortran_serde_json_serialize_file

    ! @brief Escapes (`unescape == 0`) or unescapes (`unescape != 0`) a single
    ! RFC 6901 JSON Pointer reference token (`~` <-> `~0`, `/` <-> `~1`).
    ! @param[in] token_str Input token string.
    ! @param[in] token_len Byte length of `token_str`.
    ! @param[in] unescape `0` to escape, non-zero to unescape.
    ! @param[out] out_fstr Destination blank-padded Fortran buffer.
    ! @param[in] fcap Capacity of `out_fstr` in bytes.
    ! @param[out] out_len Optional pointer receiving output length.
    ! @return `FORTRAN_SERDE_OK` or error code.
    FUNCTION fortran_serde_json_pointer_codec(token_str, token_len, unescape, out_fstr, fcap, out_len) BIND(C,  &
      &NAME="fortran_serde_json_pointer_codec") RESULT(cdd_ret_)
      IMPORT :: C_CHAR, C_INT32_T
      IMPLICIT NONE
      CHARACTER(KIND=C_CHAR), DIMENSION(*), INTENT(IN) :: token_str
      INTEGER(C_INT32_T), VALUE :: token_len
      INTEGER(C_INT32_T), VALUE :: unescape
      CHARACTER(KIND=C_CHAR), DIMENSION(*), INTENT(OUT) :: out_fstr
      INTEGER(C_INT32_T), VALUE :: fcap
      INTEGER(C_INT32_T), INTENT(OUT) :: out_len
      INTEGER(C_INT32_T) :: cdd_ret_
    END FUNCTION fortran_serde_json_pointer_codec

    ! @brief Evaluates an RFC 6901 JSON Pointer (`"/a/b/0"`) against `hroot` and
    ! returns a borrowed `JSON_VAL` handle.
    ! @param[in] hroot Root `JSON_VAL` handle.
    ! @param[in] ptr_str RFC 6901 JSON Pointer string.
    ! @param[in] ptr_len Byte length of `ptr_str`.
    ! @param[out] out_hval Receives borrowed `JSON_VAL` handle.
    ! @return `FORTRAN_SERDE_OK` or `FORTRAN_SERDE_ERROR_NOT_FOUND` / error code.
    FUNCTION fortran_serde_json_pointer_get(hroot, ptr_str, ptr_len, out_hval) BIND(C,  &
      &NAME="fortran_serde_json_pointer_get") RESULT(cdd_ret_)
      IMPORT :: C_INT32_T, C_CHAR
      IMPLICIT NONE
      INTEGER(C_INT32_T), VALUE :: hroot
      CHARACTER(KIND=C_CHAR), DIMENSION(*), INTENT(IN) :: ptr_str
      INTEGER(C_INT32_T), VALUE :: ptr_len
      INTEGER(C_INT32_T), INTENT(OUT) :: out_hval
      INTEGER(C_INT32_T) :: cdd_ret_
    END FUNCTION fortran_serde_json_pointer_get

    ! @brief Sets (`remove_mode == 0`) or removes (`remove_mode != 0`) a node at an
    ! RFC 6901 JSON Pointer path within `hroot`.
    ! @param[in] hroot Mutable root `JSON_VAL` container handle.
    ! @param[in] ptr_str Non-empty RFC 6901 JSON Pointer string.
    ! @param[in] ptr_len Byte length of `ptr_str`.
    ! @param[in] remove_mode `0` to set deep copy of `hval`, non-zero to remove.
    ! @param[in] hval Value handle to set when `remove_mode == 0`.
    ! @return `FORTRAN_SERDE_OK` or error code.
    FUNCTION fortran_serde_json_pointer_mutate(hroot, ptr_str, ptr_len, remove_mode, hval) BIND(C,  &
      &NAME="fortran_serde_json_pointer_mutate") RESULT(cdd_ret_)
      IMPORT :: C_INT32_T, C_CHAR
      IMPLICIT NONE
      INTEGER(C_INT32_T), VALUE :: hroot
      CHARACTER(KIND=C_CHAR), DIMENSION(*), INTENT(IN) :: ptr_str
      INTEGER(C_INT32_T), VALUE :: ptr_len
      INTEGER(C_INT32_T), VALUE :: remove_mode
      INTEGER(C_INT32_T), VALUE :: hval
      INTEGER(C_INT32_T) :: cdd_ret_
    END FUNCTION fortran_serde_json_pointer_mutate

    ! @brief Evaluates an RFC 9535 JSONPath (`"$.store.book[0].title"`) returning
    ! either the first matched node (`query_all == 0`, borrowed) or a newly
    ! allocated `JSONArray` of all matched nodes (`query_all != 0`, owned).
    ! @param[in] hroot Root `JSON_VAL` handle.
    ! @param[in] path_str JSONPath query starting with `$`.
    ! @param[in] path_len Byte length of `path_str`.
    ! @param[in] query_all `0` for single-node `get`, non-zero for `query` array.
    ! @param[out] out_hval Receives matched `JSON_VAL` handle.
    ! @return `FORTRAN_SERDE_OK` or error code.
    FUNCTION fortran_serde_jsonpath_eval(hroot, path_str, path_len, query_all, out_hval) BIND(C,  &
      &NAME="fortran_serde_jsonpath_eval") RESULT(cdd_ret_)
      IMPORT :: C_INT32_T, C_CHAR
      IMPLICIT NONE
      INTEGER(C_INT32_T), VALUE :: hroot
      CHARACTER(KIND=C_CHAR), DIMENSION(*), INTENT(IN) :: path_str
      INTEGER(C_INT32_T), VALUE :: path_len
      INTEGER(C_INT32_T), VALUE :: query_all
      INTEGER(C_INT32_T), INTENT(OUT) :: out_hval
      INTEGER(C_INT32_T) :: cdd_ret_
    END FUNCTION fortran_serde_jsonpath_eval

    ! @brief Applies an RFC 7396 JSON Merge Patch to `htarget`, returning a newly
    ! allocated patched `JSON_VAL` handle.
    ! @param[in] htarget Original `JSON_VAL` handle.
    ! @param[in] hpatch Merge patch `JSON_VAL` handle.
    ! @param[out] out_hpatched Receives newly allocated patched `JSON_VAL` handle.
    ! @return `FORTRAN_SERDE_OK` or error code.
    FUNCTION fortran_serde_json_merge_patch(htarget, hpatch, out_hpatched) BIND(C,  &
      &NAME="fortran_serde_json_merge_patch") RESULT(cdd_ret_)
      IMPORT :: C_INT32_T
      IMPLICIT NONE
      INTEGER(C_INT32_T), VALUE :: htarget
      INTEGER(C_INT32_T), VALUE :: hpatch
      INTEGER(C_INT32_T), INTENT(OUT) :: out_hpatched
      INTEGER(C_INT32_T) :: cdd_ret_
    END FUNCTION fortran_serde_json_merge_patch

    ! @brief Applies an RFC 6902 JSON Patch (`add`/`remove`/`replace`/`move`/
    ! `copy`/`test`) array to `hdoc`, returning
    ! `FORTRAN_SERDE_ERROR_PATCH_TEST_FAILED` when a `test` assertion fails.
    ! @param[in] hdoc Source document `JSON_VAL` handle.
    ! @param[in] hpatch_arr Patch operations `JSON_VAL` array handle.
    ! @param[out] out_hpatched Receives newly allocated patched `JSON_VAL` handle.
    ! @return `FORTRAN_SERDE_OK`, `FORTRAN_SERDE_ERROR_PATCH_TEST_FAILED`, or
    ! error code.
    FUNCTION fortran_serde_json_patch_apply(hdoc, hpatch_arr, out_hpatched) BIND(C,  &
      &NAME="fortran_serde_json_patch_apply") RESULT(cdd_ret_)
      IMPORT :: C_INT32_T
      IMPLICIT NONE
      INTEGER(C_INT32_T), VALUE :: hdoc
      INTEGER(C_INT32_T), VALUE :: hpatch_arr
      INTEGER(C_INT32_T), INTENT(OUT) :: out_hpatched
      INTEGER(C_INT32_T) :: cdd_ret_
    END FUNCTION fortran_serde_json_patch_apply

    ! @brief Computes an RFC 6902 JSON Patch diff transforming `hsrc` into `hdst`.
    ! @param[in] hsrc Source `JSON_VAL` handle.
    ! @param[in] hdst Destination `JSON_VAL` handle.
    ! @param[out] out_hpatch_arr Receives owned `JSON_VAL` array of patch ops.
    ! @return `FORTRAN_SERDE_OK` or error code.
    FUNCTION fortran_serde_json_patch_diff(hsrc, hdst, out_hpatch_arr) BIND(C, NAME="fortran_serde_json_patch_diff")  &
      &RESULT(cdd_ret_)
      IMPORT :: C_INT32_T
      IMPLICIT NONE
      INTEGER(C_INT32_T), VALUE :: hsrc
      INTEGER(C_INT32_T), VALUE :: hdst
      INTEGER(C_INT32_T), INTENT(OUT) :: out_hpatch_arr
      INTEGER(C_INT32_T) :: cdd_ret_
    END FUNCTION fortran_serde_json_patch_diff

    ! @brief Validates `hinstance` against a JSON Schema Draft 2020-12 / OpenAPI
    ! 3.2 `hschema` DOM handle.
    ! @param[in] hschema Schema `JSON_VAL` handle (`JSONObject` or `JSONBoolean`).
    ! @param[in] hinstance Instance `JSON_VAL` handle to validate.
    ! @return `FORTRAN_SERDE_OK`, `FORTRAN_SERDE_ERROR_SCHEMA_INVALID`, or handle
    ! error code.
    FUNCTION fortran_serde_json_schema_validate(hschema, hinstance) BIND(C,  &
      &NAME="fortran_serde_json_schema_validate") RESULT(cdd_ret_)
      IMPORT :: C_INT32_T
      IMPLICIT NONE
      INTEGER(C_INT32_T), VALUE :: hschema
      INTEGER(C_INT32_T), VALUE :: hinstance
      INTEGER(C_INT32_T) :: cdd_ret_
    END FUNCTION fortran_serde_json_schema_validate

    ! @brief Serializes a contiguous 1D `DOUBLE PRECISION` vector into a
    ! `JSONArray` handle.
    ! @param[in] vec Contiguous `double` array (`NULL` allowed when `count == 0`).
    ! @param[in] count Number of elements (`>= 0`).
    ! @param[out] out_harr Receives owned `JSON_VAL` array handle.
    ! @return `FORTRAN_SERDE_OK` or error code.
    FUNCTION fortran_serde_json_from_vec_f64(vec, count, out_harr) BIND(C, NAME="fortran_serde_json_from_vec_f64")  &
      &RESULT(cdd_ret_)
      IMPORT :: C_PTR, C_INT32_T
      IMPLICIT NONE
      TYPE(C_PTR), VALUE :: vec
      INTEGER(C_INT32_T), VALUE :: count
      INTEGER(C_INT32_T), INTENT(OUT) :: out_harr
      INTEGER(C_INT32_T) :: cdd_ret_
    END FUNCTION fortran_serde_json_from_vec_f64

    ! @brief Deserializes a `JSONArray` handle into a Fortran `DOUBLE PRECISION`
    ! vector buffer.
    ! @param[in] harr `JSON_VAL` array handle.
    ! @param[out] out_vec Destination `double` buffer.
    ! @param[in] cap Element capacity of `out_vec`.
    ! @param[out] out_count Receives number of elements hydrated.
    ! @return `FORTRAN_SERDE_OK`, `FORTRAN_SERDE_ERROR_BUFFER_TOO_SMALL`,
    ! `FORTRAN_SERDE_ERROR_TYPE_MISMATCH`, or error code.
    FUNCTION fortran_serde_json_to_vec_f64(harr, out_vec, cap, out_count) BIND(C,  &
      &NAME="fortran_serde_json_to_vec_f64") RESULT(cdd_ret_)
      IMPORT :: C_INT32_T, C_PTR
      IMPLICIT NONE
      INTEGER(C_INT32_T), VALUE :: harr
      TYPE(C_PTR), VALUE :: out_vec
      INTEGER(C_INT32_T), VALUE :: cap
      INTEGER(C_INT32_T), INTENT(OUT) :: out_count
      INTEGER(C_INT32_T) :: cdd_ret_
    END FUNCTION fortran_serde_json_to_vec_f64

    ! @brief Serializes a Fortran column-major 2D `DOUBLE PRECISION` submatrix
    ! `A(ld_rows, n_cols)` (`ld_rows >= n_rows`) into a nested 2D `JSONArray`
    ! handle in `COL_MAJOR` or `ROW_MAJOR` wire order.
    ! @param[in] mat Column-major `double` buffer `A(ld_rows, n_cols)`.
    ! @param[in] ld_rows Leading column stride in elements (`>= n_rows`).
    ! @param[in] n_rows Active row count (`>= 0`).
    ! @param[in] n_cols Active column count (`>= 0`).
    ! @param[in] order `FORTRAN_SERDE_ORDER_COL_MAJOR` or `ROW_MAJOR`.
    ! @param[out] out_hmat Receives owned 2D `JSON_VAL` array handle.
    ! @return `FORTRAN_SERDE_OK` or error code.
    FUNCTION fortran_serde_json_from_matrix_f64(mat, ld_rows, n_rows, n_cols, order, out_hmat) BIND(C,  &
      &NAME="fortran_serde_json_from_matrix_f64") RESULT(cdd_ret_)
      IMPORT :: C_PTR, C_INT32_T
      IMPLICIT NONE
      TYPE(C_PTR), VALUE :: mat
      INTEGER(C_INT32_T), VALUE :: ld_rows
      INTEGER(C_INT32_T), VALUE :: n_rows
      INTEGER(C_INT32_T), VALUE :: n_cols
      INTEGER(C_INT32_T), VALUE :: order
      INTEGER(C_INT32_T), INTENT(OUT) :: out_hmat
      INTEGER(C_INT32_T) :: cdd_ret_
    END FUNCTION fortran_serde_json_from_matrix_f64

    ! @brief Deserializes a nested 2D `JSONArray` handle into a Fortran
    ! column-major 2D `DOUBLE PRECISION` buffer `A(ld_rows, max_cols)`.
    ! @param[in] hmat Nested 2D `JSON_VAL` array handle.
    ! @param[in] order Wire layout (`COL_MAJOR` or `ROW_MAJOR`).
    ! @param[out] out_mat Destination column-major `double` buffer.
    ! @param[in] ld_rows Leading column stride of `out_mat` (`>= n_rows`).
    ! @param[in] max_rows Maximum rows supported (`<= ld_rows`).
    ! @param[in] max_cols Maximum columns supported.
    ! @param[out] out_rows Receives hydrated row count.
    ! @param[out] out_cols Receives hydrated column count.
    ! @return `FORTRAN_SERDE_OK` or error code.
    FUNCTION fortran_serde_json_to_matrix_f64(hmat, order, out_mat, ld_rows, max_rows, max_cols, out_rows, out_cols)  &
      &BIND(C, NAME="fortran_serde_json_to_matrix_f64") RESULT(cdd_ret_)
      IMPORT :: C_INT32_T, C_PTR
      IMPLICIT NONE
      INTEGER(C_INT32_T), VALUE :: hmat
      INTEGER(C_INT32_T), VALUE :: order
      TYPE(C_PTR), VALUE :: out_mat
      INTEGER(C_INT32_T), VALUE :: ld_rows
      INTEGER(C_INT32_T), VALUE :: max_rows
      INTEGER(C_INT32_T), VALUE :: max_cols
      INTEGER(C_INT32_T), INTENT(OUT) :: out_rows
      INTEGER(C_INT32_T), INTENT(OUT) :: out_cols
      INTEGER(C_INT32_T) :: cdd_ret_
    END FUNCTION fortran_serde_json_to_matrix_f64

    ! @brief Serializes an N-D Fortran column-major `DOUBLE PRECISION` tensor into
    ! `{"shape":[...],"order":"F","data":[...]}`.
    ! @param[in] data Contiguous column-major `double` tensor elements.
    ! @param[in] shape Array of `rank` dimension extents (`>= 0`).
    ! @param[in] rank Tensor rank (`1..15`).
    ! @param[out] out_htensor Receives owned `JSON_VAL` object handle.
    ! @return `FORTRAN_SERDE_OK` or error code.
    FUNCTION fortran_serde_json_from_tensor_f64(data_, shape, rank, out_htensor) BIND(C,  &
      &NAME="fortran_serde_json_from_tensor_f64") RESULT(cdd_ret_)
      IMPORT :: C_PTR, C_INT32_T
      IMPLICIT NONE
      TYPE(C_PTR), VALUE :: data_
      TYPE(C_PTR), VALUE :: shape
      INTEGER(C_INT32_T), VALUE :: rank
      INTEGER(C_INT32_T), INTENT(OUT) :: out_htensor
      INTEGER(C_INT32_T) :: cdd_ret_
    END FUNCTION fortran_serde_json_from_tensor_f64

    ! @brief Deserializes a `{"shape":[...],"order":"F"|"C","data":[...]}` tensor
    ! object into a contiguous Fortran column-major `DOUBLE PRECISION` buffer.
    ! @param[in] htensor Tensor `JSON_VAL` object handle.
    ! @param[out] out_data Destination column-major `double` buffer.
    ! @param[in] data_cap Element capacity of `out_data`.
    ! @param[out] out_shape Destination shape array.
    ! @param[in] max_rank Element capacity of `out_shape` (`1..15`).
    ! @param[out] out_rank Receives tensor rank.
    ! @param[out] out_total Receives total element count.
    ! @return `FORTRAN_SERDE_OK` or error code.
    FUNCTION fortran_serde_json_to_tensor_f64(htensor, out_data, data_cap, out_shape, max_rank, out_rank, out_total)  &
      &BIND(C, NAME="fortran_serde_json_to_tensor_f64") RESULT(cdd_ret_)
      IMPORT :: C_INT32_T, C_PTR
      IMPLICIT NONE
      INTEGER(C_INT32_T), VALUE :: htensor
      TYPE(C_PTR), VALUE :: out_data
      INTEGER(C_INT32_T), VALUE :: data_cap
      TYPE(C_PTR), VALUE :: out_shape
      INTEGER(C_INT32_T), VALUE :: max_rank
      INTEGER(C_INT32_T), INTENT(OUT) :: out_rank
      INTEGER(C_INT32_T), INTENT(OUT) :: out_total
      INTEGER(C_INT32_T) :: cdd_ret_
    END FUNCTION fortran_serde_json_to_tensor_f64

    ! @brief Creates a runtime enum reflection descriptor (`HTAG_ENUM_META`).
    ! @param[in] name Fortran enum type name buffer.
    ! @param[in] name_len Byte length of `name`.
    ! @param[in] rename_all_rule Container-level `fortran_serde_case_rule_t`.
    ! @param[in] case_insensitive Non-zero to permit ASCII case-insensitive
    ! deserialization fallback.
    ! @param[out] out_henum Receives positive 31-bit `ENUM_META` handle.
    ! @return `FORTRAN_SERDE_OK` or error code.
    FUNCTION fortran_serde_enum_create(name, name_len, rename_all_rule, case_insensitive, out_henum) BIND(C,  &
      &NAME="fortran_serde_enum_create") RESULT(cdd_ret_)
      IMPORT :: C_CHAR, C_INT32_T
      IMPLICIT NONE
      CHARACTER(KIND=C_CHAR), DIMENSION(*), INTENT(IN) :: name
      INTEGER(C_INT32_T), VALUE :: name_len
      INTEGER(C_INT32_T), VALUE :: rename_all_rule
      INTEGER(C_INT32_T), VALUE :: case_insensitive
      INTEGER(C_INT32_T), INTENT(OUT) :: out_henum
      INTEGER(C_INT32_T) :: cdd_ret_
    END FUNCTION fortran_serde_enum_create

    ! @brief Releases an `ENUM_META` handle.
    ! @param[in] henum `ENUM_META` handle.
    ! @return `FORTRAN_SERDE_OK` or handle error code.
    FUNCTION fortran_serde_enum_free(henum) BIND(C, NAME="fortran_serde_enum_free") RESULT(cdd_ret_)
      IMPORT :: C_INT32_T
      IMPLICIT NONE
      INTEGER(C_INT32_T), VALUE :: henum
      INTEGER(C_INT32_T) :: cdd_ret_
    END FUNCTION fortran_serde_enum_free

    ! @brief Appends a variant to `henum` and returns its 1-based variant index.
    ! @param[in] henum Active `ENUM_META` handle.
    ! @param[in] ident Variant source identifier (e.g. `"STATUS_ACTIVE"`).
    ! @param[in] ident_len Byte length of `ident`.
    ! @param[in] int_val Integer enumerator value (`INTEGER` / `ENUM, BIND(C)`).
    ! @param[in] explicit_wire Optional explicit wire name (`NULL` or `wire_len==0`
    ! to derive automatically via `rename_all_rule`).
    ! @param[in] wire_len Byte length of `explicit_wire`.
    ! @param[in] skip_flag Non-zero to omit this variant from
    ! serialization/parsing.
    ! @param[out] out_variant_idx Optional pointer receiving 1-based variant index.
    ! @return `FORTRAN_SERDE_OK` or error code.
    FUNCTION fortran_serde_enum_add_variant(henum, ident, ident_len, int_val, explicit_wire, wire_len, skip_flag,  &
      &out_variant_idx) BIND(C, NAME="fortran_serde_enum_add_variant") RESULT(cdd_ret_)
      IMPORT :: C_INT32_T, C_CHAR
      IMPLICIT NONE
      INTEGER(C_INT32_T), VALUE :: henum
      CHARACTER(KIND=C_CHAR), DIMENSION(*), INTENT(IN) :: ident
      INTEGER(C_INT32_T), VALUE :: ident_len
      INTEGER(C_INT32_T), VALUE :: int_val
      CHARACTER(KIND=C_CHAR), DIMENSION(*), INTENT(IN) :: explicit_wire
      INTEGER(C_INT32_T), VALUE :: wire_len
      INTEGER(C_INT32_T), VALUE :: skip_flag
      INTEGER(C_INT32_T), INTENT(OUT) :: out_variant_idx
      INTEGER(C_INT32_T) :: cdd_ret_
    END FUNCTION fortran_serde_enum_add_variant

    ! @brief Appends an alternative deserialization alias to 1-based `variant_idx`.
    ! @param[in] henum Active `ENUM_META` handle.
    ! @param[in] variant_idx 1-based variant index returned by `add_variant`.
    ! @param[in] alias_str Alternative wire string accepted by `enum_from_str`.
    ! @param[in] alias_len Byte length of `alias_str`.
    ! @return `FORTRAN_SERDE_OK` or error code.
    FUNCTION fortran_serde_enum_add_alias(henum, variant_idx, alias_str, alias_len) BIND(C,  &
      &NAME="fortran_serde_enum_add_alias") RESULT(cdd_ret_)
      IMPORT :: C_INT32_T, C_CHAR
      IMPLICIT NONE
      INTEGER(C_INT32_T), VALUE :: henum
      INTEGER(C_INT32_T), VALUE :: variant_idx
      CHARACTER(KIND=C_CHAR), DIMENSION(*), INTENT(IN) :: alias_str
      INTEGER(C_INT32_T), VALUE :: alias_len
      INTEGER(C_INT32_T) :: cdd_ret_
    END FUNCTION fortran_serde_enum_add_alias

    ! @brief Marks 1-based `variant_idx` as the `@serde(other)` catch-all fallback
    ! variant (`0` clears fallback).
    ! @param[in] henum Active `ENUM_META` handle.
    ! @param[in] variant_idx 1-based variant index, or `0` to disable fallback.
    ! @return `FORTRAN_SERDE_OK` or error code.
    FUNCTION fortran_serde_enum_set_other_fallback(henum, variant_idx) BIND(C,  &
      &NAME="fortran_serde_enum_set_other_fallback") RESULT(cdd_ret_)
      IMPORT :: C_INT32_T
      IMPLICIT NONE
      INTEGER(C_INT32_T), VALUE :: henum
      INTEGER(C_INT32_T), VALUE :: variant_idx
      INTEGER(C_INT32_T) :: cdd_ret_
    END FUNCTION fortran_serde_enum_set_other_fallback

    ! @brief Registers `henum` in the global runtime enum registry (and `cdd-c`'s
    ! `cdd_reflect_register_enum` table) so struct/SQL codecs can look it up by
    ! name.
    ! @param[in] henum Active `ENUM_META` handle.
    ! @return `FORTRAN_SERDE_OK` or error code.
    FUNCTION fortran_serde_enum_register(henum) BIND(C, NAME="fortran_serde_enum_register") RESULT(cdd_ret_)
      IMPORT :: C_INT32_T
      IMPLICIT NONE
      INTEGER(C_INT32_T), VALUE :: henum
      INTEGER(C_INT32_T) :: cdd_ret_
    END FUNCTION fortran_serde_enum_register

    ! @brief Looks up a registered enum descriptor by name and returns a borrowed
    ! 31-bit `ENUM_META` handle.
    ! @param[in] name Enum name buffer.
    ! @param[in] name_len Byte length of `name`.
    ! @param[out] out_henum Receives borrowed 31-bit `ENUM_META` handle.
    ! @return `FORTRAN_SERDE_OK` or `FORTRAN_SERDE_ERROR_NOT_FOUND` / error code.
    FUNCTION fortran_serde_enum_find_by_name(name, name_len, out_henum) BIND(C,  &
      &NAME="fortran_serde_enum_find_by_name") RESULT(cdd_ret_)
      IMPORT :: C_CHAR, C_INT32_T
      IMPLICIT NONE
      CHARACTER(KIND=C_CHAR), DIMENSION(*), INTENT(IN) :: name
      INTEGER(C_INT32_T), VALUE :: name_len
      INTEGER(C_INT32_T), INTENT(OUT) :: out_henum
      INTEGER(C_INT32_T) :: cdd_ret_
    END FUNCTION fortran_serde_enum_find_by_name

    ! @brief Clears the global runtime enum registry.
    ! @return `FORTRAN_SERDE_OK`.
    FUNCTION fortran_serde_enum_registry_clear() BIND(C, NAME="fortran_serde_enum_registry_clear") RESULT(cdd_ret_)
      IMPORT :: C_INT32_T
      IMPLICIT NONE
      INTEGER(C_INT32_T) :: cdd_ret_
    END FUNCTION fortran_serde_enum_registry_clear

    ! @brief Queries variant count (`variant_idx_1b == 0`) or 1-based variant
    ! metadata (`int_val`, `wire_ptr`, `wire_len`, `skipped`) on `henum`.
    ! @param[in] henum Active `ENUM_META` handle.
    ! @param[in] variant_idx_1b `0` for count-only, or `1..count` for variant info.
    ! @param[out] out_count Optional pointer receiving total variant count.
    ! @param[out] out_int_val Optional pointer receiving variant integer value.
    ! @param[out] out_wire_ptr Optional pointer receiving borrowed wire C string.
    ! @param[out] out_wire_len Optional pointer receiving wire string byte length.
    ! @param[out] out_skipped Optional pointer receiving `1` if skipped, `0` else.
    ! @return `FORTRAN_SERDE_OK` or `FORTRAN_SERDE_ERROR_OUT_OF_RANGE`.
    FUNCTION fortran_serde_enum_variant_info(henum, variant_idx_1b, out_count, out_int_val, out_wire_ptr,  &
      &out_wire_len, out_skipped) BIND(C, NAME="fortran_serde_enum_variant_info") RESULT(cdd_ret_)
      IMPORT :: C_INT32_T, C_PTR
      IMPLICIT NONE
      INTEGER(C_INT32_T), VALUE :: henum
      INTEGER(C_INT32_T), VALUE :: variant_idx_1b
      INTEGER(C_INT32_T), INTENT(OUT) :: out_count
      INTEGER(C_INT32_T), INTENT(OUT) :: out_int_val
      TYPE(C_PTR), INTENT(OUT) :: out_wire_ptr
      INTEGER(C_INT32_T), INTENT(OUT) :: out_wire_len
      INTEGER(C_INT32_T), INTENT(OUT) :: out_skipped
      INTEGER(C_INT32_T) :: cdd_ret_
    END FUNCTION fortran_serde_enum_variant_info

    ! @brief Returns a zero-copy `const char *` pointer and length to the resolved
    ! wire name of `int_val` (owned by `henum`, valid until `henum` is freed).
    ! @param[in] henum Active `ENUM_META` handle.
    ! @param[in] int_val Enumerator integer value.
    ! @param[out] out_ptr Receives `const char *` wire string pointer.
    ! @param[out] out_len Receives exact byte length excluding NUL.
    ! @return `FORTRAN_SERDE_OK` or `FORTRAN_SERDE_ERROR_UNKNOWN_ENUM_VARIANT`.
    FUNCTION fortran_serde_enum_to_str_ptr(henum, int_val, out_ptr, out_len) BIND(C,  &
      &NAME="fortran_serde_enum_to_str_ptr") RESULT(cdd_ret_)
      IMPORT :: C_INT32_T, C_PTR
      IMPLICIT NONE
      INTEGER(C_INT32_T), VALUE :: henum
      INTEGER(C_INT32_T), VALUE :: int_val
      TYPE(C_PTR), INTENT(OUT) :: out_ptr
      INTEGER(C_INT32_T), INTENT(OUT) :: out_len
      INTEGER(C_INT32_T) :: cdd_ret_
    END FUNCTION fortran_serde_enum_to_str_ptr

    ! @brief Converts an enum integer code into its blank-padded Fortran wire
    ! string.
    ! @param[in] henum Active `ENUM_META` handle.
    ! @param[in] int_val Enumerator integer value.
    ! @param[out] out_fstr Destination Fortran character buffer.
    ! @param[in] fcap Capacity of `out_fstr` in bytes.
    ! @param[out] out_len Optional pointer receiving wire string byte length.
    ! @return `FORTRAN_SERDE_OK`, `FORTRAN_SERDE_ERROR_UNKNOWN_ENUM_VARIANT`, or
    ! `FORTRAN_SERDE_ERROR_TRUNCATION`.
    FUNCTION fortran_serde_enum_to_str(henum, int_val, out_fstr, fcap, out_len) BIND(C,  &
      &NAME="fortran_serde_enum_to_str") RESULT(cdd_ret_)
      IMPORT :: C_INT32_T, C_CHAR
      IMPLICIT NONE
      INTEGER(C_INT32_T), VALUE :: henum
      INTEGER(C_INT32_T), VALUE :: int_val
      CHARACTER(KIND=C_CHAR), DIMENSION(*), INTENT(OUT) :: out_fstr
      INTEGER(C_INT32_T), VALUE :: fcap
      INTEGER(C_INT32_T), INTENT(OUT) :: out_len
      INTEGER(C_INT32_T) :: cdd_ret_
    END FUNCTION fortran_serde_enum_to_str

    ! @brief Parses a Fortran wire string into its enum integer value (`exact wire`
    ! -> `exact alias` -> `case-insensitive` -> `@serde(other)` ->
    ! `UNKNOWN_ENUM_VARIANT`).
    ! @param[in] henum Active `ENUM_META` handle.
    ! @param[in] str Input Fortran string (trailing spaces trimmed).
    ! @param[in] str_len Byte length of `str`.
    ! @param[out] out_int_val Receives matched enumerator integer value.
    ! @return `FORTRAN_SERDE_OK` or `FORTRAN_SERDE_ERROR_UNKNOWN_ENUM_VARIANT`.
    FUNCTION fortran_serde_enum_from_str(henum, str, str_len, out_int_val) BIND(C,  &
      &NAME="fortran_serde_enum_from_str") RESULT(cdd_ret_)
      IMPORT :: C_INT32_T, C_CHAR
      IMPLICIT NONE
      INTEGER(C_INT32_T), VALUE :: henum
      CHARACTER(KIND=C_CHAR), DIMENSION(*), INTENT(IN) :: str
      INTEGER(C_INT32_T), VALUE :: str_len
      INTEGER(C_INT32_T), INTENT(OUT) :: out_int_val
      INTEGER(C_INT32_T) :: cdd_ret_
    END FUNCTION fortran_serde_enum_from_str

    ! @brief Converts an enum integer value into an unpacked `A1` `INTEGER*4`
    ! ASCII array (`FORTRAN I & II`).
    ! @param[in] henum Active `ENUM_META` handle.
    ! @param[in] int_val Enumerator integer value.
    ! @param[out] out_a1 Destination `A1` `INTEGER*4` array.
    ! @param[in] cap Element capacity of `out_a1`.
    ! @param[out] out_len Optional pointer receiving wire length.
    ! @return `FORTRAN_SERDE_OK` or error code.
    FUNCTION fortran_serde_enum_to_a1(henum, int_val, out_a1, cap, out_len) BIND(C, NAME="fortran_serde_enum_to_a1")  &
      &RESULT(cdd_ret_)
      IMPORT :: C_INT32_T, C_PTR
      IMPLICIT NONE
      INTEGER(C_INT32_T), VALUE :: henum
      INTEGER(C_INT32_T), VALUE :: int_val
      TYPE(C_PTR), VALUE :: out_a1
      INTEGER(C_INT32_T), VALUE :: cap
      INTEGER(C_INT32_T), INTENT(OUT) :: out_len
      INTEGER(C_INT32_T) :: cdd_ret_
    END FUNCTION fortran_serde_enum_to_a1

    ! @brief Parses an unpacked `A1` `INTEGER*4` ASCII array into an enum integer
    ! value (`FORTRAN I & II`).
    ! @param[in] henum Active `ENUM_META` handle.
    ! @param[in] a1_codes Source `A1` `INTEGER*4` array.
    ! @param[in] count Element count in `a1_codes`.
    ! @param[out] out_int_val Receives matched enumerator integer value.
    ! @return `FORTRAN_SERDE_OK` or error code.
    FUNCTION fortran_serde_enum_from_a1(henum, a1_codes, count, out_int_val) BIND(C,  &
      &NAME="fortran_serde_enum_from_a1") RESULT(cdd_ret_)
      IMPORT :: C_INT32_T, C_PTR
      IMPLICIT NONE
      INTEGER(C_INT32_T), VALUE :: henum
      TYPE(C_PTR), VALUE :: a1_codes
      INTEGER(C_INT32_T), VALUE :: count
      INTEGER(C_INT32_T), INTENT(OUT) :: out_int_val
      INTEGER(C_INT32_T) :: cdd_ret_
    END FUNCTION fortran_serde_enum_from_a1

    ! @brief Converts an enum integer value into a packed `A4` Hollerith
    ! `INTEGER*4` buffer (`FORTRAN III–66`).
    ! @param[in] henum Active `ENUM_META` handle.
    ! @param[in] int_val Enumerator integer value.
    ! @param[out] out_words Destination packed `A4` `INTEGER*4` word buffer.
    ! @param[in] byte_cap Capacity of `out_words` in bytes (`words * 4`).
    ! @param[out] out_len Optional pointer receiving wire length.
    ! @return `FORTRAN_SERDE_OK` or error code.
    FUNCTION fortran_serde_enum_to_a4(henum, int_val, out_words, byte_cap, out_len) BIND(C,  &
      &NAME="fortran_serde_enum_to_a4") RESULT(cdd_ret_)
      IMPORT :: C_INT32_T, C_PTR
      IMPLICIT NONE
      INTEGER(C_INT32_T), VALUE :: henum
      INTEGER(C_INT32_T), VALUE :: int_val
      TYPE(C_PTR), VALUE :: out_words
      INTEGER(C_INT32_T), VALUE :: byte_cap
      INTEGER(C_INT32_T), INTENT(OUT) :: out_len
      INTEGER(C_INT32_T) :: cdd_ret_
    END FUNCTION fortran_serde_enum_to_a4

    ! @brief Parses a packed `A4` Hollerith `INTEGER*4` buffer into an enum integer
    ! value (`FORTRAN III–66`).
    ! @param[in] henum Active `ENUM_META` handle.
    ! @param[in] a4_words Source packed `A4` `INTEGER*4` word buffer.
    ! @param[in] byte_len Active byte count in `a4_words`.
    ! @param[out] out_int_val Receives matched enumerator integer value.
    ! @return `FORTRAN_SERDE_OK` or error code.
    FUNCTION fortran_serde_enum_from_a4(henum, a4_words, byte_len, out_int_val) BIND(C,  &
      &NAME="fortran_serde_enum_from_a4") RESULT(cdd_ret_)
      IMPORT :: C_INT32_T, C_PTR
      IMPLICIT NONE
      INTEGER(C_INT32_T), VALUE :: henum
      TYPE(C_PTR), VALUE :: a4_words
      INTEGER(C_INT32_T), VALUE :: byte_len
      INTEGER(C_INT32_T), INTENT(OUT) :: out_int_val
      INTEGER(C_INT32_T) :: cdd_ret_
    END FUNCTION fortran_serde_enum_from_a4

    ! @brief Vectorized batch conversion from a 1D Fortran enum `INTEGER*4` array
    ! into a contiguous column-major Fortran `CHARACTER(LEN=elem_stride)` array.
    ! @param[in] henum Active `ENUM_META` handle.
    ! @param[in] int_vals Source `INTEGER*4` enum array of length `count`.
    ! @param[in] count Number of elements (`>= 0`).
    ! @param[out] out_str_arr Contiguous character array (`count * elem_stride`).
    ! @param[in] elem_stride Fixed character byte stride per element (`>= 1`).
    ! @return `FORTRAN_SERDE_OK`, `FORTRAN_SERDE_ERROR_UNKNOWN_ENUM_VARIANT`, or
    ! `FORTRAN_SERDE_ERROR_TRUNCATION`.
    FUNCTION fortran_serde_enum_vec_to_str_arr(henum, int_vals, count, out_str_arr, elem_stride) BIND(C,  &
      &NAME="fortran_serde_enum_vec_to_str_arr") RESULT(cdd_ret_)
      IMPORT :: C_INT32_T, C_PTR, C_CHAR
      IMPLICIT NONE
      INTEGER(C_INT32_T), VALUE :: henum
      TYPE(C_PTR), VALUE :: int_vals
      INTEGER(C_INT32_T), VALUE :: count
      CHARACTER(KIND=C_CHAR), DIMENSION(*), INTENT(OUT) :: out_str_arr
      INTEGER(C_INT32_T), VALUE :: elem_stride
      INTEGER(C_INT32_T) :: cdd_ret_
    END FUNCTION fortran_serde_enum_vec_to_str_arr

    ! @brief Vectorized batch conversion from a contiguous Fortran
    ! `CHARACTER(LEN=elem_stride)` array into a 1D Fortran enum `INTEGER*4` array.
    ! @param[in] henum Active `ENUM_META` handle.
    ! @param[in] str_arr Source character array (`count * elem_stride` bytes).
    ! @param[in] elem_stride Fixed character byte stride per element (`>= 1`).
    ! @param[in] count Number of elements (`>= 0`).
    ! @param[out] out_int_vals Destination `INTEGER*4` array of length `count`.
    ! @return `FORTRAN_SERDE_OK` or `FORTRAN_SERDE_ERROR_UNKNOWN_ENUM_VARIANT`.
    FUNCTION fortran_serde_enum_vec_from_str_arr(henum, str_arr, elem_stride, count, out_int_vals) BIND(C,  &
      &NAME="fortran_serde_enum_vec_from_str_arr") RESULT(cdd_ret_)
      IMPORT :: C_INT32_T, C_CHAR, C_PTR
      IMPLICIT NONE
      INTEGER(C_INT32_T), VALUE :: henum
      CHARACTER(KIND=C_CHAR), DIMENSION(*), INTENT(IN) :: str_arr
      INTEGER(C_INT32_T), VALUE :: elem_stride
      INTEGER(C_INT32_T), VALUE :: count
      TYPE(C_PTR), VALUE :: out_int_vals
      INTEGER(C_INT32_T) :: cdd_ret_
    END FUNCTION fortran_serde_enum_vec_from_str_arr

    ! @brief Serializes an enum value into a `JSON_VAL` handle (`JSONString` wire
    ! name when `as_int == 0`, or `JSONNumber` integer when `as_int != 0`).
    ! @param[in] henum Active `ENUM_META` handle.
    ! @param[in] int_val Enumerator integer value.
    ! @param[in] as_int `0` for JSON string wire name, non-zero for JSON integer.
    ! @param[out] out_hval Receives owned `JSON_VAL` handle.
    ! @return `FORTRAN_SERDE_OK` or error code.
    FUNCTION fortran_serde_enum_to_json_val(henum, int_val, as_int, out_hval) BIND(C,  &
      &NAME="fortran_serde_enum_to_json_val") RESULT(cdd_ret_)
      IMPORT :: C_INT32_T
      IMPLICIT NONE
      INTEGER(C_INT32_T), VALUE :: henum
      INTEGER(C_INT32_T), VALUE :: int_val
      INTEGER(C_INT32_T), VALUE :: as_int
      INTEGER(C_INT32_T), INTENT(OUT) :: out_hval
      INTEGER(C_INT32_T) :: cdd_ret_
    END FUNCTION fortran_serde_enum_to_json_val

    ! @brief Deserializes a `JSON_VAL` handle (`JSONString` or `JSONNumber` when
    ! `allow_int != 0`) into an enum integer value.
    ! @param[in] henum Active `ENUM_META` handle.
    ! @param[in] hval Source `JSON_VAL` handle.
    ! @param[in] allow_int Non-zero to also accept `JSONNumber` integer codes.
    ! @param[out] out_int_val Receives matched enumerator integer value.
    ! @return `FORTRAN_SERDE_OK`, `FORTRAN_SERDE_ERROR_TYPE_MISMATCH`, or
    ! `FORTRAN_SERDE_ERROR_UNKNOWN_ENUM_VARIANT`.
    FUNCTION fortran_serde_enum_from_json_val(henum, hval, allow_int, out_int_val) BIND(C,  &
      &NAME="fortran_serde_enum_from_json_val") RESULT(cdd_ret_)
      IMPORT :: C_INT32_T
      IMPLICIT NONE
      INTEGER(C_INT32_T), VALUE :: henum
      INTEGER(C_INT32_T), VALUE :: hval
      INTEGER(C_INT32_T), VALUE :: allow_int
      INTEGER(C_INT32_T), INTENT(OUT) :: out_int_val
      INTEGER(C_INT32_T) :: cdd_ret_
    END FUNCTION fortran_serde_enum_from_json_val

    ! @brief Generates a Draft 2020-12 / OpenAPI 3.2 JSON Schema object
    ! (`{"type":"string"|"integer","enum":[...]}`) for `henum`.
    ! @param[in] henum Active `ENUM_META` handle.
    ! @param[in] as_int Non-zero for integer `enum` array, `0` for wire strings.
    ! @param[out] out_hschema Receives owned `JSON_VAL` schema object handle.
    ! @return `FORTRAN_SERDE_OK` or error code.
    FUNCTION fortran_serde_enum_to_json_schema(henum, as_int, out_hschema) BIND(C,  &
      &NAME="fortran_serde_enum_to_json_schema") RESULT(cdd_ret_)
      IMPORT :: C_INT32_T
      IMPLICIT NONE
      INTEGER(C_INT32_T), VALUE :: henum
      INTEGER(C_INT32_T), VALUE :: as_int
      INTEGER(C_INT32_T), INTENT(OUT) :: out_hschema
      INTEGER(C_INT32_T) :: cdd_ret_
    END FUNCTION fortran_serde_enum_to_json_schema

    ! @brief Creates a runtime struct/record reflection descriptor.
    ! @param[in] name Struct/table/type identifier.
    ! @param[in] name_len Byte length of `name`.
    ! @param[in] byte_size Total `sizeof(struct)` for offset-based `BIND(C)` types
    ! (`0` allowed for pure slot-bound legacy records).
    ! @param[in] rename_all Container-level `fortran_serde_case_rule_t`.
    ! @param[in] deny_unknown Non-zero to reject unknown JSON/SQL fields.
    ! @param[out] out_hmeta Receives positive 31-bit `STRUCT_META` handle.
    ! @return `FORTRAN_SERDE_OK` or error code.
    FUNCTION fortran_serde_struct_create(name, name_len, byte_size, rename_all, deny_unknown, out_hmeta) BIND(C,  &
      &NAME="fortran_serde_struct_create") RESULT(cdd_ret_)
      IMPORT :: C_CHAR, C_INT32_T
      IMPLICIT NONE
      CHARACTER(KIND=C_CHAR), DIMENSION(*), INTENT(IN) :: name
      INTEGER(C_INT32_T), VALUE :: name_len
      INTEGER(C_INT32_T), VALUE :: byte_size
      INTEGER(C_INT32_T), VALUE :: rename_all
      INTEGER(C_INT32_T), VALUE :: deny_unknown
      INTEGER(C_INT32_T), INTENT(OUT) :: out_hmeta
      INTEGER(C_INT32_T) :: cdd_ret_
    END FUNCTION fortran_serde_struct_create

    ! @brief Releases a `STRUCT_META` handle.
    ! @param[in] hmeta `STRUCT_META` handle.
    ! @return `FORTRAN_SERDE_OK` or handle error code.
    FUNCTION fortran_serde_struct_free(hmeta) BIND(C, NAME="fortran_serde_struct_free") RESULT(cdd_ret_)
      IMPORT :: C_INT32_T
      IMPLICIT NONE
      INTEGER(C_INT32_T), VALUE :: hmeta
      INTEGER(C_INT32_T) :: cdd_ret_
    END FUNCTION fortran_serde_struct_free

    ! @brief Configures extended container-level `@serde` rules (`rename_all_ser`,
    ! `rename_all_de`, `prefix`, `suffix`, and union `tag` field).
    ! @param[in] hmeta Active `STRUCT_META` handle.
    ! @param[in] rename_all_ser Serialization case rule (`-1` inherits container).
    ! @param[in] rename_all_de Deserialization case rule (`-1` inherits container).
    ! @param[in] prefix Optional identifier prefix added before case rewrite.
    ! @param[in] prefix_len Byte length of `prefix`.
    ! @param[in] suffix Optional identifier suffix added before case rewrite.
    ! @param[in] suffix_len Byte length of `suffix`.
    ! @param[in] tag_field Optional tagged-union discriminator key.
    ! @param[in] tag_len Byte length of `tag_field`.
    ! @return `FORTRAN_SERDE_OK` or error code.
    FUNCTION fortran_serde_struct_set_container_opts(hmeta, rename_all_ser, rename_all_de, prefix, prefix_len, suffix, &
      &suffix_len, tag_field, tag_len) BIND(C, NAME="fortran_serde_struct_set_container_opts") RESULT(cdd_ret_)
      IMPORT :: C_INT32_T, C_CHAR
      IMPLICIT NONE
      INTEGER(C_INT32_T), VALUE :: hmeta
      INTEGER(C_INT32_T), VALUE :: rename_all_ser
      INTEGER(C_INT32_T), VALUE :: rename_all_de
      CHARACTER(KIND=C_CHAR), DIMENSION(*), INTENT(IN) :: prefix
      INTEGER(C_INT32_T), VALUE :: prefix_len
      CHARACTER(KIND=C_CHAR), DIMENSION(*), INTENT(IN) :: suffix
      INTEGER(C_INT32_T), VALUE :: suffix_len
      CHARACTER(KIND=C_CHAR), DIMENSION(*), INTENT(IN) :: tag_field
      INTEGER(C_INT32_T), VALUE :: tag_len
      INTEGER(C_INT32_T) :: cdd_ret_
    END FUNCTION fortran_serde_struct_set_container_opts

    ! @brief Appends a reflected field to `hmeta` and returns its 1-based index.
    ! @param[in] hmeta Active `STRUCT_META` handle.
    ! @param[in] name Fortran component / variable name.
    ! @param[in] name_len Byte length of `name`.
    ! @param[in] kind `fortran_serde_field_kind_t` discriminator.
    ! @param[in] byte_offset Field byte offset inside `TYPE, BIND(C)` (`0` if
    ! slot-bound).
    ! @param[in] byte_size Field storage size in bytes (`LEN` for `FSTR`, byte cap
    ! for `A4`).
    ! @param[in] required Non-zero if field is required during deserialization.
    ! @param[out] out_field_idx Optional pointer receiving 1-based field index.
    ! @return `FORTRAN_SERDE_OK` or error code.
    FUNCTION fortran_serde_struct_add_field(hmeta, name, name_len, kind, byte_offset, byte_size, required,  &
      &out_field_idx) BIND(C, NAME="fortran_serde_struct_add_field") RESULT(cdd_ret_)
      IMPORT :: C_INT32_T, C_CHAR
      IMPLICIT NONE
      INTEGER(C_INT32_T), VALUE :: hmeta
      CHARACTER(KIND=C_CHAR), DIMENSION(*), INTENT(IN) :: name
      INTEGER(C_INT32_T), VALUE :: name_len
      INTEGER(C_INT32_T), VALUE :: kind
      INTEGER(C_INT32_T), VALUE :: byte_offset
      INTEGER(C_INT32_T), VALUE :: byte_size
      INTEGER(C_INT32_T), VALUE :: required
      INTEGER(C_INT32_T), INTENT(OUT) :: out_field_idx
      INTEGER(C_INT32_T) :: cdd_ret_
    END FUNCTION fortran_serde_struct_add_field

    ! @brief Configures per-field `@serde` wire names, skip rules, `flatten`,
    ! companion `is_null` offset, and default JSON literal.
    ! @param[in] hmeta Active `STRUCT_META` handle.
    ! @param[in] field_idx 1-based field index.
    ! @param[in] ser_rename Optional explicit serialization wire name.
    ! @param[in] ser_len Byte length of `ser_rename`.
    ! @param[in] de_rename Optional explicit deserialization wire name.
    ! @param[in] de_len Byte length of `de_rename`.
    ! @param[in] skip_ser Non-zero to omit during serialization.
    ! @param[in] skip_de Non-zero to ignore during deserialization.
    ! @param[in] skip_if `fortran_serde_skip_if_t` conditional skip rule.
    ! @param[in] flatten Non-zero to inline nested `FKIND_STRUCT` keys into parent.
    ! @param[in] is_nullable Non-zero if JSON/SQL `null` is permitted.
    ! @param[in] null_flag_offset Byte offset of `INTEGER*4` `is_null` flag inside
    ! struct (`< 0` if none).
    ! @param[in] default_json Optional JSON literal applied when field is absent.
    ! @param[in] def_len Byte length of `default_json`.
    ! @return `FORTRAN_SERDE_OK` or error code.
    FUNCTION fortran_serde_struct_field_set_serde(hmeta, field_idx, ser_rename, ser_len, de_rename, de_len, skip_ser,  &
      &skip_de, skip_if, flatten, is_nullable, null_flag_offset, default_json, def_len) BIND(C,  &
      &NAME="fortran_serde_struct_field_set_serde") RESULT(cdd_ret_)
      IMPORT :: C_INT32_T, C_CHAR
      IMPLICIT NONE
      INTEGER(C_INT32_T), VALUE :: hmeta
      INTEGER(C_INT32_T), VALUE :: field_idx
      CHARACTER(KIND=C_CHAR), DIMENSION(*), INTENT(IN) :: ser_rename
      INTEGER(C_INT32_T), VALUE :: ser_len
      CHARACTER(KIND=C_CHAR), DIMENSION(*), INTENT(IN) :: de_rename
      INTEGER(C_INT32_T), VALUE :: de_len
      INTEGER(C_INT32_T), VALUE :: skip_ser
      INTEGER(C_INT32_T), VALUE :: skip_de
      INTEGER(C_INT32_T), VALUE :: skip_if
      INTEGER(C_INT32_T), VALUE :: flatten
      INTEGER(C_INT32_T), VALUE :: is_nullable
      INTEGER(C_INT32_T), VALUE :: null_flag_offset
      CHARACTER(KIND=C_CHAR), DIMENSION(*), INTENT(IN) :: default_json
      INTEGER(C_INT32_T), VALUE :: def_len
      INTEGER(C_INT32_T) :: cdd_ret_
    END FUNCTION fortran_serde_struct_field_set_serde

    ! @brief Appends a deserialization / SQL column alias to 1-based `field_idx`.
    ! @param[in] hmeta Active `STRUCT_META` handle.
    ! @param[in] field_idx 1-based field index.
    ! @param[in] alias_str Alternative field/column name.
    ! @param[in] alias_len Byte length of `alias_str`.
    ! @return `FORTRAN_SERDE_OK` or error code.
    FUNCTION fortran_serde_struct_field_add_alias(hmeta, field_idx, alias_str, alias_len) BIND(C,  &
      &NAME="fortran_serde_struct_field_add_alias") RESULT(cdd_ret_)
      IMPORT :: C_INT32_T, C_CHAR
      IMPLICIT NONE
      INTEGER(C_INT32_T), VALUE :: hmeta
      INTEGER(C_INT32_T), VALUE :: field_idx
      CHARACTER(KIND=C_CHAR), DIMENSION(*), INTENT(IN) :: alias_str
      INTEGER(C_INT32_T), VALUE :: alias_len
      INTEGER(C_INT32_T) :: cdd_ret_
    END FUNCTION fortran_serde_struct_field_add_alias

    ! @brief Links an `ENUM_META` or nested `STRUCT_META` handle and array bounds
    ! onto 1-based `field_idx`.
    ! @param[in] hmeta Active `STRUCT_META` handle.
    ! @param[in] field_idx 1-based field index.
    ! @param[in] ref_handle `ENUM_META` (`FKIND_ENUM`) or child `STRUCT_META`
    ! (`FKIND_STRUCT`) handle (`0` if none).
    ! @param[in] enum_as_int Non-zero to serialize/bind `FKIND_ENUM` as integer.
    ! @param[in] fixed_count Element capacity for `A1`, `VEC_I32`, or `VEC_F64`.
    ! @param[in] count_offset Byte offset of `INTEGER*4` active count inside struct
    ! (`< 0` uses `fixed_count`).
    ! @return `FORTRAN_SERDE_OK` or error code.
    FUNCTION fortran_serde_struct_field_set_ref(hmeta, field_idx, ref_handle, enum_as_int, fixed_count, count_offset)  &
      &BIND(C, NAME="fortran_serde_struct_field_set_ref") RESULT(cdd_ret_)
      IMPORT :: C_INT32_T
      IMPLICIT NONE
      INTEGER(C_INT32_T), VALUE :: hmeta
      INTEGER(C_INT32_T), VALUE :: field_idx
      INTEGER(C_INT32_T), VALUE :: ref_handle
      INTEGER(C_INT32_T), VALUE :: enum_as_int
      INTEGER(C_INT32_T), VALUE :: fixed_count
      INTEGER(C_INT32_T), VALUE :: count_offset
      INTEGER(C_INT32_T) :: cdd_ret_
    END FUNCTION fortran_serde_struct_field_set_ref

    ! @brief Configures numeric, length, uniqueness, and regex validation bounds
    ! on 1-based `field_idx`.
    ! @param[in] hmeta Active `STRUCT_META` handle.
    ! @param[in] field_idx 1-based field index.
    ! @param[in] has_min Non-zero to enforce `min_val`.
    ! @param[in] min_val Minimum numeric bound.
    ! @param[in] excl_min Non-zero for strict `>` (`exclusiveMinimum`).
    ! @param[in] has_max Non-zero to enforce `max_val`.
    ! @param[in] max_val Maximum numeric bound.
    ! @param[in] excl_max Non-zero for strict `<` (`exclusiveMaximum`).
    ! @param[in] has_min_len Non-zero to enforce `min_len`.
    ! @param[in] min_len Minimum string/array length.
    ! @param[in] has_max_len Non-zero to enforce `max_len`.
    ! @param[in] max_len Maximum string/array length.
    ! @param[in] unique_items Non-zero to require unique array elements.
    ! @param[in] pattern Optional substring/regex pattern (`NULL` or `0` if none).
    ! @param[in] pat_len Byte length of `pattern`.
    ! @return `FORTRAN_SERDE_OK` or error code.
    FUNCTION fortran_serde_struct_field_set_constraints(hmeta, field_idx, has_min, min_val, excl_min, has_max,  &
      &max_val, excl_max, has_min_len, min_len, has_max_len, max_len, unique_items, pattern, pat_len) BIND(C,  &
      &NAME="fortran_serde_struct_field_set_constraints") RESULT(cdd_ret_)
      IMPORT :: C_INT32_T, C_DOUBLE, C_CHAR
      IMPLICIT NONE
      INTEGER(C_INT32_T), VALUE :: hmeta
      INTEGER(C_INT32_T), VALUE :: field_idx
      INTEGER(C_INT32_T), VALUE :: has_min
      REAL(C_DOUBLE), VALUE :: min_val
      INTEGER(C_INT32_T), VALUE :: excl_min
      INTEGER(C_INT32_T), VALUE :: has_max
      REAL(C_DOUBLE), VALUE :: max_val
      INTEGER(C_INT32_T), VALUE :: excl_max
      INTEGER(C_INT32_T), VALUE :: has_min_len
      INTEGER(C_INT32_T), VALUE :: min_len
      INTEGER(C_INT32_T), VALUE :: has_max_len
      INTEGER(C_INT32_T), VALUE :: max_len
      INTEGER(C_INT32_T), VALUE :: unique_items
      CHARACTER(KIND=C_CHAR), DIMENSION(*), INTENT(IN) :: pattern
      INTEGER(C_INT32_T), VALUE :: pat_len
      INTEGER(C_INT32_T) :: cdd_ret_
    END FUNCTION fortran_serde_struct_field_set_constraints

    ! @brief Configures SQL primary-key, uniqueness, and foreign-key metadata on
    ! 1-based `field_idx` for Pillar 4 DDL/DML generation.
    ! @param[in] hmeta Active `STRUCT_META` handle.
    ! @param[in] field_idx 1-based field index.
    ! @param[in] is_pk Non-zero if column is `PRIMARY KEY`.
    ! @param[in] is_unique Non-zero if column has `UNIQUE` constraint.
    ! @param[in] fk_table Optional referenced parent table name.
    ! @param[in] fk_tbl_len Byte length of `fk_table`.
    ! @param[in] fk_col Optional referenced parent column name.
    ! @param[in] fk_col_len Byte length of `fk_col`.
    ! @return `FORTRAN_SERDE_OK` or error code.
    FUNCTION fortran_serde_struct_field_set_sql(hmeta, field_idx, is_pk, is_unique, fk_table, fk_tbl_len, fk_col,  &
      &fk_col_len) BIND(C, NAME="fortran_serde_struct_field_set_sql") RESULT(cdd_ret_)
      IMPORT :: C_INT32_T, C_CHAR
      IMPLICIT NONE
      INTEGER(C_INT32_T), VALUE :: hmeta
      INTEGER(C_INT32_T), VALUE :: field_idx
      INTEGER(C_INT32_T), VALUE :: is_pk
      INTEGER(C_INT32_T), VALUE :: is_unique
      CHARACTER(KIND=C_CHAR), DIMENSION(*), INTENT(IN) :: fk_table
      INTEGER(C_INT32_T), VALUE :: fk_tbl_len
      CHARACTER(KIND=C_CHAR), DIMENSION(*), INTENT(IN) :: fk_col
      INTEGER(C_INT32_T), VALUE :: fk_col_len
      INTEGER(C_INT32_T) :: cdd_ret_
    END FUNCTION fortran_serde_struct_field_set_sql

    ! @brief Registers `hmeta` in the global named struct registry.
    ! @param[in] hmeta Active `STRUCT_META` handle.
    ! @return `FORTRAN_SERDE_OK` or error code.
    FUNCTION fortran_serde_struct_register(hmeta) BIND(C, NAME="fortran_serde_struct_register") RESULT(cdd_ret_)
      IMPORT :: C_INT32_T
      IMPLICIT NONE
      INTEGER(C_INT32_T), VALUE :: hmeta
      INTEGER(C_INT32_T) :: cdd_ret_
    END FUNCTION fortran_serde_struct_register

    ! @brief Looks up a registered `STRUCT_META` handle by struct/table name.
    ! @param[in] name Struct/table name.
    ! @param[in] name_len Byte length of `name`.
    ! @param[out] out_hmeta Receives borrowed `STRUCT_META` handle.
    ! @return `FORTRAN_SERDE_OK` or `FORTRAN_SERDE_ERROR_NOT_FOUND` / error code.
    FUNCTION fortran_serde_struct_find_by_name(name, name_len, out_hmeta) BIND(C,  &
      &NAME="fortran_serde_struct_find_by_name") RESULT(cdd_ret_)
      IMPORT :: C_CHAR, C_INT32_T
      IMPLICIT NONE
      CHARACTER(KIND=C_CHAR), DIMENSION(*), INTENT(IN) :: name
      INTEGER(C_INT32_T), VALUE :: name_len
      INTEGER(C_INT32_T), INTENT(OUT) :: out_hmeta
      INTEGER(C_INT32_T) :: cdd_ret_
    END FUNCTION fortran_serde_struct_find_by_name

    ! @brief Clears the global named struct registry.
    ! @return `FORTRAN_SERDE_OK`.
    FUNCTION fortran_serde_struct_registry_clear() BIND(C, NAME="fortran_serde_struct_registry_clear") RESULT(cdd_ret_)
      IMPORT :: C_INT32_T
      IMPLICIT NONE
      INTEGER(C_INT32_T) :: cdd_ret_
    END FUNCTION fortran_serde_struct_registry_clear

    ! @brief Creates a slot-bound record handle (`RECORD_BINDING`) associated with
    ! `hmeta` so pre-`ISO_C_BINDING` `COMMON`, `EQUIVALENCE`, local variables, or
    ! SOA parallel column arrays participate in full Struct<->JSON and Struct<->SQL
    ! serde.
    ! @param[in] hmeta Associated `STRUCT_META` handle.
    ! @param[out] out_hrec Receives positive 31-bit `RECORD_BINDING` handle.
    ! @return `FORTRAN_SERDE_OK` or error code.
    FUNCTION fortran_serde_record_create(hmeta, out_hrec) BIND(C, NAME="fortran_serde_record_create") RESULT(cdd_ret_)
      IMPORT :: C_INT32_T
      IMPLICIT NONE
      INTEGER(C_INT32_T), VALUE :: hmeta
      INTEGER(C_INT32_T), INTENT(OUT) :: out_hrec
      INTEGER(C_INT32_T) :: cdd_ret_
    END FUNCTION fortran_serde_record_create

    ! @brief Releases a `RECORD_BINDING` handle.
    ! @param[in] hrec `RECORD_BINDING` handle.
    ! @return `FORTRAN_SERDE_OK` or handle error code.
    FUNCTION fortran_serde_record_free(hrec) BIND(C, NAME="fortran_serde_record_free") RESULT(cdd_ret_)
      IMPORT :: C_INT32_T
      IMPLICIT NONE
      INTEGER(C_INT32_T), VALUE :: hrec
      INTEGER(C_INT32_T) :: cdd_ret_
    END FUNCTION fortran_serde_record_free

    ! @brief Binds a single-record variable/slot (or SOA column buffer when
    ! `soa_elem_stride > 0`) onto 1-based `field_idx` of `hrec`.
    ! @param[in] hrec Active `RECORD_BINDING` handle.
    ! @param[in] field_idx 1-based field index in `hrec`'s `STRUCT_META`.
    ! @param[in,out] data_ptr Address of Fortran variable, `COMMON` member,
    ! `EQUIVALENCE` slot, or SOA column array base.
    ! @param[in] cap_or_len Character byte length (`FSTR`/`A4`) or element capacity
    ! (`A1`/`VEC_*`; `0` inherits field `byte_size`/`fixed_count`).
    ! @param[in] soa_elem_stride Byte stride between consecutive rows when `hrec`
    ! binds a Structure-of-Arrays (SOA) column (`0` for scalar single-record slot).
    ! @param[in,out] null_flag_ptr Optional `INTEGER*4` `is_null` flag (or SOA
    ! `is_null(1:N)` array).
    ! @param[in,out] count_ptr Optional `INTEGER*4` active array length slot for
    ! `VEC_I32`/`VEC_F64`.
    ! @return `FORTRAN_SERDE_OK` or error code.
    FUNCTION fortran_serde_record_bind_slot(hrec, field_idx, data_ptr, cap_or_len, soa_elem_stride, null_flag_ptr,  &
      &count_ptr) BIND(C, NAME="fortran_serde_record_bind_slot") RESULT(cdd_ret_)
      IMPORT :: C_INT32_T, C_PTR
      IMPLICIT NONE
      INTEGER(C_INT32_T), VALUE :: hrec
      INTEGER(C_INT32_T), VALUE :: field_idx
      TYPE(C_PTR), VALUE :: data_ptr
      INTEGER(C_INT32_T), VALUE :: cap_or_len
      INTEGER(C_INT32_T), VALUE :: soa_elem_stride
      TYPE(C_PTR), VALUE :: null_flag_ptr
      TYPE(C_PTR), VALUE :: count_ptr
      INTEGER(C_INT32_T) :: cdd_ret_
    END FUNCTION fortran_serde_record_bind_slot

    ! @brief Serializes a single struct (`base_ptr != NULL`) or slot-bound record
    ! (`hrec > 0`) into an owned `JSON_VAL` (`JSONObject`) handle.
    ! @param[in] hmeta `STRUCT_META` handle.
    ! @param[in] base_ptr Pointer to `TYPE, BIND(C)` / `RECORD` instance (or NULL
    ! when `hrec > 0`).
    ! @param[in] hrec `RECORD_BINDING` handle (`0` when using `base_ptr`).
    ! @param[out] out_hval Receives owned `JSON_VAL` object handle.
    ! @return `FORTRAN_SERDE_OK` or error code.
    FUNCTION fortran_serde_struct_to_json_val(hmeta, base_ptr, hrec, out_hval) BIND(C,  &
      &NAME="fortran_serde_struct_to_json_val") RESULT(cdd_ret_)
      IMPORT :: C_INT32_T, C_PTR
      IMPLICIT NONE
      INTEGER(C_INT32_T), VALUE :: hmeta
      TYPE(C_PTR), VALUE :: base_ptr
      INTEGER(C_INT32_T), VALUE :: hrec
      INTEGER(C_INT32_T), INTENT(OUT) :: out_hval
      INTEGER(C_INT32_T) :: cdd_ret_
    END FUNCTION fortran_serde_struct_to_json_val

    ! @brief Serializes a single struct or slot-bound record directly into a
    ! blank-padded Fortran JSON string (`mode`: `0` compact, `1` pretty, `2` JCS).
    ! @param[in] hmeta `STRUCT_META` handle.
    ! @param[in] base_ptr Pointer to `TYPE, BIND(C)` instance (or NULL if
    ! `hrec>0`).
    ! @param[in] hrec `RECORD_BINDING` handle (`0` when using `base_ptr`).
    ! @param[in] mode `0` compact, `1` pretty, `2` canonical RFC 8785 JCS.
    ! @param[out] out_fstr Destination Fortran buffer.
    ! @param[in] fcap Capacity of `out_fstr` in bytes.
    ! @param[out] out_len Optional pointer receiving JSON byte length.
    ! @return `FORTRAN_SERDE_OK` or error code.
    FUNCTION fortran_serde_struct_to_json_str(hmeta, base_ptr, hrec, mode, out_fstr, fcap, out_len) BIND(C,  &
      &NAME="fortran_serde_struct_to_json_str") RESULT(cdd_ret_)
      IMPORT :: C_INT32_T, C_PTR, C_CHAR
      IMPLICIT NONE
      INTEGER(C_INT32_T), VALUE :: hmeta
      TYPE(C_PTR), VALUE :: base_ptr
      INTEGER(C_INT32_T), VALUE :: hrec
      INTEGER(C_INT32_T), VALUE :: mode
      CHARACTER(KIND=C_CHAR), DIMENSION(*), INTENT(OUT) :: out_fstr
      INTEGER(C_INT32_T), VALUE :: fcap
      INTEGER(C_INT32_T), INTENT(OUT) :: out_len
      INTEGER(C_INT32_T) :: cdd_ret_
    END FUNCTION fortran_serde_struct_to_json_str

    ! @brief Deserializes and validates a `JSON_VAL` (`JSONObject`) handle into a
    ! struct (`out_base != NULL`) or slot-bound record (`hrec > 0`).
    ! @param[in] hmeta `STRUCT_META` handle.
    ! @param[in] hval Source `JSON_VAL` object handle.
    ! @param[in,out] out_base Target `TYPE, BIND(C)` pointer (or NULL if `hrec>0`).
    ! @param[in] hrec Target `RECORD_BINDING` handle (`0` when using `out_base`).
    ! @return `FORTRAN_SERDE_OK` or error code.
    FUNCTION fortran_serde_struct_from_json_val(hmeta, hval, out_base, hrec) BIND(C,  &
      &NAME="fortran_serde_struct_from_json_val") RESULT(cdd_ret_)
      IMPORT :: C_INT32_T, C_PTR
      IMPLICIT NONE
      INTEGER(C_INT32_T), VALUE :: hmeta
      INTEGER(C_INT32_T), VALUE :: hval
      TYPE(C_PTR), VALUE :: out_base
      INTEGER(C_INT32_T), VALUE :: hrec
      INTEGER(C_INT32_T) :: cdd_ret_
    END FUNCTION fortran_serde_struct_from_json_val

    ! @brief Parses JSON text and deserializes into a struct or slot-bound record.
    ! @param[in] hmeta `STRUCT_META` handle.
    ! @param[in] json_str Fortran JSON text buffer.
    ! @param[in] json_len Byte length of `json_str`.
    ! @param[in,out] out_base Target `TYPE, BIND(C)` pointer (or NULL if `hrec>0`).
    ! @param[in] hrec Target `RECORD_BINDING` handle (`0` when using `out_base`).
    ! @return `FORTRAN_SERDE_OK` or error code.
    FUNCTION fortran_serde_struct_from_json_str(hmeta, json_str, json_len, out_base, hrec) BIND(C,  &
      &NAME="fortran_serde_struct_from_json_str") RESULT(cdd_ret_)
      IMPORT :: C_INT32_T, C_CHAR, C_PTR
      IMPLICIT NONE
      INTEGER(C_INT32_T), VALUE :: hmeta
      CHARACTER(KIND=C_CHAR), DIMENSION(*), INTENT(IN) :: json_str
      INTEGER(C_INT32_T), VALUE :: json_len
      TYPE(C_PTR), VALUE :: out_base
      INTEGER(C_INT32_T), VALUE :: hrec
      INTEGER(C_INT32_T) :: cdd_ret_
    END FUNCTION fortran_serde_struct_from_json_str

    ! @brief Serializes an AOS struct array (`aos_base` + `elem_stride`) OR an SOA
    ! column record (`hrec_soa`) into a `JSONArray` handle.
    ! @param[in] hmeta `STRUCT_META` handle.
    ! @param[in] aos_base Contiguous AOS struct array base (or NULL for SOA).
    ! @param[in] elem_stride Byte stride per AOS struct (`0` uses `meta.size`).
    ! @param[in] hrec_soa SOA `RECORD_BINDING` handle (`0` for AOS).
    ! @param[in] count Number of records (`>= 0`).
    ! @param[out] out_harr Receives owned `JSON_VAL` array handle.
    ! @return `FORTRAN_SERDE_OK` or error code.
    FUNCTION fortran_serde_struct_array_to_json(hmeta, aos_base, elem_stride, hrec_soa, count, out_harr) BIND(C,  &
      &NAME="fortran_serde_struct_array_to_json") RESULT(cdd_ret_)
      IMPORT :: C_INT32_T, C_PTR
      IMPLICIT NONE
      INTEGER(C_INT32_T), VALUE :: hmeta
      TYPE(C_PTR), VALUE :: aos_base
      INTEGER(C_INT32_T), VALUE :: elem_stride
      INTEGER(C_INT32_T), VALUE :: hrec_soa
      INTEGER(C_INT32_T), VALUE :: count
      INTEGER(C_INT32_T), INTENT(OUT) :: out_harr
      INTEGER(C_INT32_T) :: cdd_ret_
    END FUNCTION fortran_serde_struct_array_to_json

    ! @brief Deserializes a `JSONArray` handle into an AOS struct array or SOA
    ! parallel column record binding.
    ! @param[in] hmeta `STRUCT_META` handle.
    ! @param[in] harr Source `JSON_VAL` array handle.
    ! @param[out] out_aos_base Target AOS struct array base (or NULL for SOA).
    ! @param[in] elem_stride Byte stride per AOS struct (`0` uses `meta.size`).
    ! @param[in] hrec_soa Target SOA `RECORD_BINDING` handle (`0` for AOS).
    ! @param[in] max_elems Maximum element capacity.
    ! @param[out] out_count Receives number of records deserialized.
    ! @return `FORTRAN_SERDE_OK`, `FORTRAN_SERDE_ERROR_ROW_COUNT_EXCEEDED`, or
    ! error code.
    FUNCTION fortran_serde_struct_array_from_json(hmeta, harr, out_aos_base, elem_stride, hrec_soa, max_elems,  &
      &out_count) BIND(C, NAME="fortran_serde_struct_array_from_json") RESULT(cdd_ret_)
      IMPORT :: C_INT32_T, C_PTR
      IMPLICIT NONE
      INTEGER(C_INT32_T), VALUE :: hmeta
      INTEGER(C_INT32_T), VALUE :: harr
      TYPE(C_PTR), VALUE :: out_aos_base
      INTEGER(C_INT32_T), VALUE :: elem_stride
      INTEGER(C_INT32_T), VALUE :: hrec_soa
      INTEGER(C_INT32_T), VALUE :: max_elems
      INTEGER(C_INT32_T), INTENT(OUT) :: out_count
      INTEGER(C_INT32_T) :: cdd_ret_
    END FUNCTION fortran_serde_struct_array_from_json

    ! @brief Validates all non-skipped field constraints on a struct or record.
    ! @param[in] hmeta `STRUCT_META` handle.
    ! @param[in] base_ptr Struct pointer (or NULL when `hrec > 0`).
    ! @param[in] hrec `RECORD_BINDING` handle (`0` when using `base_ptr`).
    ! @return `FORTRAN_SERDE_OK` or `FORTRAN_SERDE_ERROR_VALIDATION_FAILED`.
    FUNCTION fortran_serde_struct_validate(hmeta, base_ptr, hrec) BIND(C, NAME="fortran_serde_struct_validate")  &
      &RESULT(cdd_ret_)
      IMPORT :: C_INT32_T, C_PTR
      IMPLICIT NONE
      INTEGER(C_INT32_T), VALUE :: hmeta
      TYPE(C_PTR), VALUE :: base_ptr
      INTEGER(C_INT32_T), VALUE :: hrec
      INTEGER(C_INT32_T) :: cdd_ret_
    END FUNCTION fortran_serde_struct_validate

    ! @brief Computes an RFC 7396 JSON Merge Patch transforming record `A` into
    ! record `B`.
    ! @param[in] hmeta `STRUCT_META` handle.
    ! @param[in] base_a Source struct pointer `A` (or NULL when `hrec_a > 0`).
    ! @param[in] hrec_a Source `RECORD_BINDING` `A` (`0` when using `base_a`).
    ! @param[in] base_b Target struct pointer `B` (or NULL when `hrec_b > 0`).
    ! @param[in] hrec_b Target `RECORD_BINDING` `B` (`0` when using `base_b`).
    ! @param[out] out_hpatch Receives owned `JSON_VAL` merge-patch object handle.
    ! @return `FORTRAN_SERDE_OK` or error code.
    FUNCTION fortran_serde_struct_diff_merge_patch(hmeta, base_a, hrec_a, base_b, hrec_b, out_hpatch) BIND(C,  &
      &NAME="fortran_serde_struct_diff_merge_patch") RESULT(cdd_ret_)
      IMPORT :: C_INT32_T, C_PTR
      IMPLICIT NONE
      INTEGER(C_INT32_T), VALUE :: hmeta
      TYPE(C_PTR), VALUE :: base_a
      INTEGER(C_INT32_T), VALUE :: hrec_a
      TYPE(C_PTR), VALUE :: base_b
      INTEGER(C_INT32_T), VALUE :: hrec_b
      INTEGER(C_INT32_T), INTENT(OUT) :: out_hpatch
      INTEGER(C_INT32_T) :: cdd_ret_
    END FUNCTION fortran_serde_struct_diff_merge_patch

    ! @brief Applies an RFC 7396 Merge Patch (`is_rfc6902 == 0`) or RFC 6902 JSON
    ! Patch array (`is_rfc6902 != 0`) directly onto a live Fortran struct/record.
    ! @param[in] hmeta `STRUCT_META` handle.
    ! @param[in,out] io_base Mutable struct pointer (or NULL when `hrec > 0`).
    ! @param[in] hrec Mutable `RECORD_BINDING` handle (`0` when using `io_base`).
    ! @param[in] hpatch Merge-patch object or RFC 6902 patch-op array `JSON_VAL`.
    ! @param[in] is_rfc6902 `0` for RFC 7396 Merge Patch, non-zero for RFC 6902.
    ! @return `FORTRAN_SERDE_OK` or error code.
    FUNCTION fortran_serde_struct_apply_patch(hmeta, io_base, hrec, hpatch, is_rfc6902) BIND(C,  &
      &NAME="fortran_serde_struct_apply_patch") RESULT(cdd_ret_)
      IMPORT :: C_INT32_T, C_PTR
      IMPLICIT NONE
      INTEGER(C_INT32_T), VALUE :: hmeta
      TYPE(C_PTR), VALUE :: io_base
      INTEGER(C_INT32_T), VALUE :: hrec
      INTEGER(C_INT32_T), VALUE :: hpatch
      INTEGER(C_INT32_T), VALUE :: is_rfc6902
      INTEGER(C_INT32_T) :: cdd_ret_
    END FUNCTION fortran_serde_struct_apply_patch

    ! @brief Generates a Draft 2020-12 / OpenAPI 3.2 `JSONObject` schema from
    ! `hmeta`.
    ! @param[in] hmeta `STRUCT_META` handle.
    ! @param[out] out_hschema Receives owned `JSON_VAL` schema object handle.
    ! @return `FORTRAN_SERDE_OK` or error code.
    FUNCTION fortran_serde_struct_to_json_schema(hmeta, out_hschema) BIND(C,  &
      &NAME="fortran_serde_struct_to_json_schema") RESULT(cdd_ret_)
      IMPORT :: C_INT32_T
      IMPLICIT NONE
      INTEGER(C_INT32_T), VALUE :: hmeta
      INTEGER(C_INT32_T), INTENT(OUT) :: out_hschema
      INTEGER(C_INT32_T) :: cdd_ret_
    END FUNCTION fortran_serde_struct_to_json_schema

    ! @brief Serializes a flat/scalar struct or record into an RFC 3986
    ! `application/x-www-form-urlencoded` string (`key1=val1&key2=val2`).
    ! @param[in] hmeta `STRUCT_META` handle.
    ! @param[in] base_ptr Struct pointer (or NULL when `hrec > 0`).
    ! @param[in] hrec `RECORD_BINDING` handle (`0` when using `base_ptr`).
    ! @param[out] out_fstr Destination Fortran buffer.
    ! @param[in] fcap Capacity of `out_fstr` in bytes.
    ! @param[out] out_len Optional pointer receiving encoded string length.
    ! @return `FORTRAN_SERDE_OK` or error code.
    FUNCTION fortran_serde_struct_to_form_urlencoded(hmeta, base_ptr, hrec, out_fstr, fcap, out_len) BIND(C,  &
      &NAME="fortran_serde_struct_to_form_urlencoded") RESULT(cdd_ret_)
      IMPORT :: C_INT32_T, C_PTR, C_CHAR
      IMPLICIT NONE
      INTEGER(C_INT32_T), VALUE :: hmeta
      TYPE(C_PTR), VALUE :: base_ptr
      INTEGER(C_INT32_T), VALUE :: hrec
      CHARACTER(KIND=C_CHAR), DIMENSION(*), INTENT(OUT) :: out_fstr
      INTEGER(C_INT32_T), VALUE :: fcap
      INTEGER(C_INT32_T), INTENT(OUT) :: out_len
      INTEGER(C_INT32_T) :: cdd_ret_
    END FUNCTION fortran_serde_struct_to_form_urlencoded

    ! @brief Deserializes an `application/x-www-form-urlencoded` query/body string
    ! into a Fortran struct or slot-bound record.
    ! @param[in] hmeta `STRUCT_META` handle.
    ! @param[in] form_str URL-encoded query/form string.
    ! @param[in] form_len Byte length of `form_str`.
    ! @param[in,out] out_base Target struct pointer (or NULL when `hrec > 0`).
    ! @param[in] hrec Target `RECORD_BINDING` handle (`0` when using `out_base`).
    ! @return `FORTRAN_SERDE_OK` or error code.
    FUNCTION fortran_serde_struct_from_form_urlencoded(hmeta, form_str, form_len, out_base, hrec) BIND(C,  &
      &NAME="fortran_serde_struct_from_form_urlencoded") RESULT(cdd_ret_)
      IMPORT :: C_INT32_T, C_CHAR, C_PTR
      IMPLICIT NONE
      INTEGER(C_INT32_T), VALUE :: hmeta
      CHARACTER(KIND=C_CHAR), DIMENSION(*), INTENT(IN) :: form_str
      INTEGER(C_INT32_T), VALUE :: form_len
      TYPE(C_PTR), VALUE :: out_base
      INTEGER(C_INT32_T), VALUE :: hrec
      INTEGER(C_INT32_T) :: cdd_ret_
    END FUNCTION fortran_serde_struct_from_form_urlencoded

    ! @brief Creates a dynamic key-value `ABSTRACT_STRUCT` handle (`is_array == 0`)
    ! or `ABSTRACT_ARRAY` row collection handle (`is_array != 0`).
    ! @param[in] is_array `0` for `cdd_c_abstract_struct_t`, non-zero for array.
    ! @param[out] out_habst Receives positive 31-bit handle.
    ! @return `FORTRAN_SERDE_OK` or error code.
    FUNCTION fortran_serde_abstract_create(is_array, out_habst) BIND(C, NAME="fortran_serde_abstract_create") RESULT( &
      &cdd_ret_)
      IMPORT :: C_INT32_T
      IMPLICIT NONE
      INTEGER(C_INT32_T), VALUE :: is_array
      INTEGER(C_INT32_T), INTENT(OUT) :: out_habst
      INTEGER(C_INT32_T) :: cdd_ret_
    END FUNCTION fortran_serde_abstract_create

    ! @brief Releases an `ABSTRACT_STRUCT` or `ABSTRACT_ARRAY` handle.
    ! @param[in] habst Handle to release.
    ! @return `FORTRAN_SERDE_OK` or handle error code.
    FUNCTION fortran_serde_abstract_free(habst) BIND(C, NAME="fortran_serde_abstract_free") RESULT(cdd_ret_)
      IMPORT :: C_INT32_T
      IMPLICIT NONE
      INTEGER(C_INT32_T), VALUE :: habst
      INTEGER(C_INT32_T) :: cdd_ret_
    END FUNCTION fortran_serde_abstract_free

    ! @brief Sets (`is_set != 0`) or gets (`is_set == 0`) a typed property on an
    ! `ABSTRACT_STRUCT` handle (`vtype`: `0` NULL, `1` i64, `2` f64, `3` string).
    ! @param[in] habst Active `ABSTRACT_STRUCT` handle.
    ! @param[in] is_set Non-zero to set, `0` to get.
    ! @param[in] key Property name.
    ! @param[in] key_len Byte length of `key`.
    ! @param[in,out] io_vtype Input variant kind when setting; receives actual
    ! variant kind (`0..3`) when getting.
    ! @param[in,out] io_i64 Input/output 64-bit integer value.
    ! @param[in,out] io_f64 Input/output double value.
    ! @param[in,out] io_str Input/output Fortran string buffer.
    ! @param[in] str_cap_or_len Byte length (`is_set != 0`) or capacity (`0`).
    ! @param[out] out_str_len Optional pointer receiving string length on get.
    ! @return `FORTRAN_SERDE_OK` or error code.
    FUNCTION fortran_serde_abstract_kv(habst, is_set, key, key_len, io_vtype, io_i64, io_f64, io_str, str_cap_or_len,  &
      &out_str_len) BIND(C, NAME="fortran_serde_abstract_kv") RESULT(cdd_ret_)
      IMPORT :: C_INT32_T, C_CHAR, C_INT64_T, C_DOUBLE
      IMPLICIT NONE
      INTEGER(C_INT32_T), VALUE :: habst
      INTEGER(C_INT32_T), VALUE :: is_set
      CHARACTER(KIND=C_CHAR), DIMENSION(*), INTENT(IN) :: key
      INTEGER(C_INT32_T), VALUE :: key_len
      INTEGER(C_INT32_T), INTENT(INOUT) :: io_vtype
      INTEGER(C_INT64_T), INTENT(INOUT) :: io_i64
      REAL(C_DOUBLE), INTENT(INOUT) :: io_f64
      CHARACTER(KIND=C_CHAR), DIMENSION(*), INTENT(INOUT) :: io_str
      INTEGER(C_INT32_T), VALUE :: str_cap_or_len
      INTEGER(C_INT32_T), INTENT(OUT) :: out_str_len
      INTEGER(C_INT32_T) :: cdd_ret_
    END FUNCTION fortran_serde_abstract_kv

    ! @brief Appends a deep copy of `habst_item` to `habst_arr` (`mode == 0`),
    ! queries row count (`mode == 1`), or borrows 1-based row `idx_1b` (`mode==2`).
    ! @param[in] habst_arr Active `ABSTRACT_ARRAY` handle.
    ! @param[in] mode `0` append, `1` count, `2` borrow row at `idx_1b`.
    ! @param[in] idx_or_item `habst_item` (`mode==0`) or 1-based row (`mode==2`).
    ! @param[out] out_val Receives row count (`mode==1`) or borrowed handle (`2`).
    ! @return `FORTRAN_SERDE_OK` or error code.
    FUNCTION fortran_serde_abstract_array_op(habst_arr, mode, idx_or_item, out_val) BIND(C,  &
      &NAME="fortran_serde_abstract_array_op") RESULT(cdd_ret_)
      IMPORT :: C_INT32_T
      IMPLICIT NONE
      INTEGER(C_INT32_T), VALUE :: habst_arr
      INTEGER(C_INT32_T), VALUE :: mode
      INTEGER(C_INT32_T), VALUE :: idx_or_item
      INTEGER(C_INT32_T), INTENT(OUT) :: out_val
      INTEGER(C_INT32_T) :: cdd_ret_
    END FUNCTION fortran_serde_abstract_array_op

    ! @brief Serializes an `ABSTRACT_STRUCT` or `ABSTRACT_ARRAY` handle to JSON
    ! (`to_json != 0`) or parses JSON into a new `ABSTRACT_STRUCT` (`to_json==0`).
    ! @param[in,out] io_habst Input handle (`to_json!=0`) or output handle (`0`).
    ! @param[in] to_json Non-zero to serialize to `io_json`, `0` to parse.
    ! @param[in,out] io_json Input JSON buffer (`0`) or output buffer (`!=0`).
    ! @param[in] json_cap_or_len Capacity (`!=0`) or input length (`0`).
    ! @param[out] out_len Optional pointer receiving serialized JSON length.
    ! @return `FORTRAN_SERDE_OK` or error code.
    FUNCTION fortran_serde_abstract_json(io_habst, to_json, io_json, json_cap_or_len, out_len) BIND(C,  &
      &NAME="fortran_serde_abstract_json") RESULT(cdd_ret_)
      IMPORT :: C_INT32_T, C_CHAR
      IMPLICIT NONE
      INTEGER(C_INT32_T), INTENT(INOUT) :: io_habst
      INTEGER(C_INT32_T), VALUE :: to_json
      CHARACTER(KIND=C_CHAR), DIMENSION(*), INTENT(INOUT) :: io_json
      INTEGER(C_INT32_T), VALUE :: json_cap_or_len
      INTEGER(C_INT32_T), INTENT(OUT) :: out_len
      INTEGER(C_INT32_T) :: cdd_ret_
    END FUNCTION fortran_serde_abstract_json

    ! @brief Opens a live `c-orm` SQLite or in-memory database (`":memory:"`,
    ! `"sqlite://..."`, `"memory://..."`, or file path) returning `c_orm_db_t *`.
    ! @param[in] url Connection URL or SQLite path.
    ! @param[in] url_len Byte length of `url`.
    ! @param[out] out_db_ptr Receives `c_orm_db_t *` (`void *`).
    ! @return `FORTRAN_SERDE_OK` or error code.
    FUNCTION fortran_serde_sql_db_open(url, url_len, out_db_ptr) BIND(C, NAME="fortran_serde_sql_db_open") RESULT( &
      &cdd_ret_)
      IMPORT :: C_CHAR, C_INT32_T, C_PTR
      IMPLICIT NONE
      CHARACTER(KIND=C_CHAR), DIMENSION(*), INTENT(IN) :: url
      INTEGER(C_INT32_T), VALUE :: url_len
      TYPE(C_PTR), INTENT(OUT) :: out_db_ptr
      INTEGER(C_INT32_T) :: cdd_ret_
    END FUNCTION fortran_serde_sql_db_open

    ! @brief Disconnects a `c_orm_db_t *` opened via `fortran_serde_sql_db_open`.
    ! @param[in] db_ptr Active `c_orm_db_t *` connection pointer.
    ! @return `FORTRAN_SERDE_OK` or error code.
    FUNCTION fortran_serde_sql_db_close(db_ptr) BIND(C, NAME="fortran_serde_sql_db_close") RESULT(cdd_ret_)
      IMPORT :: C_PTR, C_INT32_T
      IMPLICIT NONE
      TYPE(C_PTR), VALUE :: db_ptr
      INTEGER(C_INT32_T) :: cdd_ret_
    END FUNCTION fortran_serde_sql_db_close

    ! @brief Zero-copy unwraps a `fortran_orm_db_t *` (or passes through a direct
    ! `c_orm_db_t *`) into its underlying `c_orm_db_t *` pointer.
    ! @param[in] fortran_orm_db_ptr Borrowed `fortran_orm_db_t *` or `c_orm_db_t
    ! `.
    ! @param[out] out_c_orm_db_ptr Receives underlying `c_orm_db_t *`.
    ! @return `FORTRAN_SERDE_OK` or error code.
    FUNCTION fortran_serde_sql_unwrap_fortran_orm_db(fortran_orm_db_ptr, out_c_orm_db_ptr) BIND(C,  &
      &NAME="fortran_serde_sql_unwrap_fortran_orm_db") RESULT(cdd_ret_)
      IMPORT :: C_PTR, C_INT32_T
      IMPLICIT NONE
      TYPE(C_PTR), VALUE :: fortran_orm_db_ptr
      TYPE(C_PTR), INTENT(OUT) :: out_c_orm_db_ptr
      INTEGER(C_INT32_T) :: cdd_ret_
    END FUNCTION fortran_serde_sql_unwrap_fortran_orm_db

    ! @brief Executes DDL or unparameterized SQL text on `db_ptr`.
    ! @param[in] db_ptr Active `c_orm_db_t *` connection pointer.
    ! @param[in] sql_str SQL statement buffer.
    ! @param[in] sql_len Byte length of `sql_str`.
    ! @return `FORTRAN_SERDE_OK` or error code.
    FUNCTION fortran_serde_sql_exec(db_ptr, sql_str, sql_len) BIND(C, NAME="fortran_serde_sql_exec") RESULT(cdd_ret_)
      IMPORT :: C_PTR, C_CHAR, C_INT32_T
      IMPLICIT NONE
      TYPE(C_PTR), VALUE :: db_ptr
      CHARACTER(KIND=C_CHAR), DIMENSION(*), INTENT(IN) :: sql_str
      INTEGER(C_INT32_T), VALUE :: sql_len
      INTEGER(C_INT32_T) :: cdd_ret_
    END FUNCTION fortran_serde_sql_exec

    ! @brief Creates an empty bound SQL parameter list handle (`SQL_BATCH_BIND`).
    ! @param[out] out_hparams Receives positive 31-bit `SQL_BATCH_BIND` handle.
    ! @return `FORTRAN_SERDE_OK` or error code.
    FUNCTION fortran_serde_sql_params_create(out_hparams) BIND(C, NAME="fortran_serde_sql_params_create") RESULT( &
      &cdd_ret_)
      IMPORT :: C_INT32_T
      IMPLICIT NONE
      INTEGER(C_INT32_T), INTENT(OUT) :: out_hparams
      INTEGER(C_INT32_T) :: cdd_ret_
    END FUNCTION fortran_serde_sql_params_create

    ! @brief Releases a `SQL_BATCH_BIND` handle.
    ! @param[in] hparams `SQL_BATCH_BIND` handle.
    ! @return `FORTRAN_SERDE_OK` or handle error code.
    FUNCTION fortran_serde_sql_params_free(hparams) BIND(C, NAME="fortran_serde_sql_params_free") RESULT(cdd_ret_)
      IMPORT :: C_INT32_T
      IMPLICIT NONE
      INTEGER(C_INT32_T), VALUE :: hparams
      INTEGER(C_INT32_T) :: cdd_ret_
    END FUNCTION fortran_serde_sql_params_free

    ! @brief Queries the bound parameter count of `hparams`.
    ! @param[in] hparams Active `SQL_BATCH_BIND` handle.
    ! @param[out] out_count Receives parameter count.
    ! @return `FORTRAN_SERDE_OK` or error code.
    FUNCTION fortran_serde_sql_params_count(hparams, out_count) BIND(C, NAME="fortran_serde_sql_params_count") RESULT( &
      &cdd_ret_)
      IMPORT :: C_INT32_T
      IMPLICIT NONE
      INTEGER(C_INT32_T), VALUE :: hparams
      INTEGER(C_INT32_T), INTENT(OUT) :: out_count
      INTEGER(C_INT32_T) :: cdd_ret_
    END FUNCTION fortran_serde_sql_params_count

    ! @brief Inspects 1-based bound parameter `param_idx` inside `hparams`.
    ! @param[in] hparams Active `SQL_BATCH_BIND` handle.
    ! @param[in] param_idx 1-based parameter ordinal (`1..count`).
    ! @param[out] out_is_null Receives `1` if SQL `NULL`, else `0`.
    ! @param[out] out_i64 Optional pointer receiving integer value.
    ! @param[out] out_f64 Optional pointer receiving double value.
    ! @param[out] out_fstr Optional Fortran buffer receiving string value.
    ! @param[in] fcap Capacity of `out_fstr` in bytes.
    ! @param[out] out_str_len Optional pointer receiving string length.
    ! @return `FORTRAN_SERDE_OK` or error code.
    FUNCTION fortran_serde_sql_params_get(hparams, param_idx, out_is_null, out_i64, out_f64, out_fstr, fcap,  &
      &out_str_len) BIND(C, NAME="fortran_serde_sql_params_get") RESULT(cdd_ret_)
      IMPORT :: C_INT32_T, C_INT64_T, C_DOUBLE, C_CHAR
      IMPLICIT NONE
      INTEGER(C_INT32_T), VALUE :: hparams
      INTEGER(C_INT32_T), VALUE :: param_idx
      INTEGER(C_INT32_T), INTENT(OUT) :: out_is_null
      INTEGER(C_INT64_T), INTENT(OUT) :: out_i64
      REAL(C_DOUBLE), INTENT(OUT) :: out_f64
      CHARACTER(KIND=C_CHAR), DIMENSION(*), INTENT(OUT) :: out_fstr
      INTEGER(C_INT32_T), VALUE :: fcap
      INTEGER(C_INT32_T), INTENT(OUT) :: out_str_len
      INTEGER(C_INT32_T) :: cdd_ret_
    END FUNCTION fortran_serde_sql_params_get

    ! @brief Parses a SQL `SELECT` (`is_returning == 0`) or `RETURNING`
    ! (`is_returning != 0`) clause via `../c-orm`'s `sql_lex` + `sql_parse_select`
    ! / `sql_parse_returning` into a `SQL_PROJECTION` handle.
    ! @param[in] sql_str SQL `SELECT` or `RETURNING` clause text.
    ! @param[in] sql_len Byte length of `sql_str`.
    ! @param[in] is_returning `0` for `SELECT`, non-zero for `RETURNING`.
    ! @param[out] out_hproj Receives positive 31-bit `SQL_PROJECTION` handle.
    ! @param[out] out_col_count Optional pointer receiving projected field count.
    ! @return `FORTRAN_SERDE_OK` or error code.
    FUNCTION fortran_serde_sql_parse_projection(sql_str, sql_len, is_returning, out_hproj, out_col_count) BIND(C,  &
      &NAME="fortran_serde_sql_parse_projection") RESULT(cdd_ret_)
      IMPORT :: C_CHAR, C_INT32_T
      IMPLICIT NONE
      CHARACTER(KIND=C_CHAR), DIMENSION(*), INTENT(IN) :: sql_str
      INTEGER(C_INT32_T), VALUE :: sql_len
      INTEGER(C_INT32_T), VALUE :: is_returning
      INTEGER(C_INT32_T), INTENT(OUT) :: out_hproj
      INTEGER(C_INT32_T), INTENT(OUT) :: out_col_count
      INTEGER(C_INT32_T) :: cdd_ret_
    END FUNCTION fortran_serde_sql_parse_projection

    ! @brief Releases a `SQL_PROJECTION` handle.
    ! @param[in] hproj `SQL_PROJECTION` handle.
    ! @return `FORTRAN_SERDE_OK` or handle error code.
    FUNCTION fortran_serde_sql_projection_free(hproj) BIND(C, NAME="fortran_serde_sql_projection_free") RESULT(cdd_ret_)
      IMPORT :: C_INT32_T
      IMPLICIT NONE
      INTEGER(C_INT32_T), VALUE :: hproj
      INTEGER(C_INT32_T) :: cdd_ret_
    END FUNCTION fortran_serde_sql_projection_free

    ! @brief Creates (`op==0`), registers a query-hash route (`op==1`), dispatches
    ! an `ABSTRACT_STRUCT` row (`op==2`), or frees (`op==3`) a `HYDRATE_ROUTER`
    ! handle.
    ! @param[in] op `0` create, `1` register route, `2` dispatch row, `3` free.
    ! @param[in,out] io_hrouter Receives handle (`op==0`) or active router handle.
    ! @param[in] query_hash 64-bit SQL query signature hash (`op==1` or `2`).
    ! @param[in] hmeta_or_habst `STRUCT_META` (`op==1`) or `ABSTRACT_STRUCT` (`2`).
    ! @param[in,out] out_base Target `TYPE, BIND(C)` struct pointer (`op==2`).
    ! @param[in] hrec Target `RECORD_BINDING` handle (`op==2`, `0` if `out_base`).
    ! @return `FORTRAN_SERDE_OK` or error code.
    FUNCTION fortran_serde_sql_hydrate_router_op(op, io_hrouter, query_hash, hmeta_or_habst, out_base, hrec) BIND(C,  &
      &NAME="fortran_serde_sql_hydrate_router_op") RESULT(cdd_ret_)
      IMPORT :: C_INT32_T, C_INT64_T, C_PTR
      IMPLICIT NONE
      INTEGER(C_INT32_T), VALUE :: op
      INTEGER(C_INT32_T), INTENT(INOUT) :: io_hrouter
      INTEGER(C_INT64_T), VALUE :: query_hash
      INTEGER(C_INT32_T), VALUE :: hmeta_or_habst
      TYPE(C_PTR), VALUE :: out_base
      INTEGER(C_INT32_T), VALUE :: hrec
      INTEGER(C_INT32_T) :: cdd_ret_
    END FUNCTION fortran_serde_sql_hydrate_router_op

    ! @brief Formats a Fortran scalar (`I8..ENUM`) as a dialect-escaped SQL literal
    ! into `out_literal` (when `out_literal != NULL && lit_cap > 0`) AND/OR appends
    ! a typed bound parameter to `hparams` (when `hparams > 0`).
    ! @param[in] dialect Target `fortran_serde_sql_dialect_t`.
    ! @param[in] kind Scalar `fortran_serde_field_kind_t` (`I8..ENUM`).
    ! @param[in] val_ptr Pointer to Fortran scalar value (`NULL` allowed if null).
    ! @param[in] byte_or_elem_size String/Hollerith/logical byte/element width.
    ! @param[in] ref_henum `ENUM_META` handle when `kind == FKIND_ENUM` (`0` else).
    ! @param[in] enum_as_int Non-zero to bind/format `FKIND_ENUM` as integer.
    ! @param[in] is_null Non-zero to bind/format SQL `NULL`.
    ! @param[in] hparams Optional `SQL_BATCH_BIND` handle (`0` for literal-only).
    ! @param[out] out_literal Optional Fortran buffer receiving SQL literal text.
    ! @param[in] lit_cap Capacity of `out_literal` in bytes (`0` skips copy).
    ! @param[out] out_lit_len Optional pointer receiving literal byte length.
    ! @return `FORTRAN_SERDE_OK` or error code.
    FUNCTION fortran_serde_sql_scalar_to_sql(dialect, kind, val_ptr, byte_or_elem_size, ref_henum, enum_as_int,  &
      &is_null, hparams, out_literal, lit_cap, out_lit_len) BIND(C, NAME="fortran_serde_sql_scalar_to_sql") RESULT( &
      &cdd_ret_)
      IMPORT :: C_INT32_T, C_PTR, C_CHAR
      IMPLICIT NONE
      INTEGER(C_INT32_T), VALUE :: dialect
      INTEGER(C_INT32_T), VALUE :: kind
      TYPE(C_PTR), VALUE :: val_ptr
      INTEGER(C_INT32_T), VALUE :: byte_or_elem_size
      INTEGER(C_INT32_T), VALUE :: ref_henum
      INTEGER(C_INT32_T), VALUE :: enum_as_int
      INTEGER(C_INT32_T), VALUE :: is_null
      INTEGER(C_INT32_T), VALUE :: hparams
      CHARACTER(KIND=C_CHAR), DIMENSION(*), INTENT(OUT) :: out_literal
      INTEGER(C_INT32_T), VALUE :: lit_cap
      INTEGER(C_INT32_T), INTENT(OUT) :: out_lit_len
      INTEGER(C_INT32_T) :: cdd_ret_
    END FUNCTION fortran_serde_sql_scalar_to_sql

    ! @brief Executes `sql_str` (with optional `hparams`) on `db_ptr` and hydrates
    ! 1-based column `col_idx` of the first result row into `out_val_ptr` with
    ! strict narrowing overflow and type checks (`NOT_FOUND` on 0 rows).
    ! @param[in] db_ptr Active `c_orm_db_t *`.
    ! @param[in] sql_str SQL query text.
    ! @param[in] sql_len Byte length of `sql_str`.
    ! @param[in] hparams Optional `SQL_BATCH_BIND` handle (`0` if none).
    ! @param[in] col_idx 1-based result column index (`>= 1`).
    ! @param[in] kind Target `fortran_serde_field_kind_t`.
    ! @param[out] out_val_ptr Destination Fortran scalar slot.
    ! @param[in] byte_or_elem_size Capacity/width for `FSTR`/`CSTR`/`A1`/`A4`.
    ! @param[in] ref_henum `ENUM_META` handle when `kind == FKIND_ENUM`.
    ! @param[out] out_is_null Optional pointer receiving `1` if SQL `NULL`, else 0.
    ! @return `FORTRAN_SERDE_OK`, `FORTRAN_SERDE_ERROR_NOT_FOUND`,
    ! `FORTRAN_SERDE_ERROR_OVERFLOW`, `FORTRAN_SERDE_ERROR_TYPE_MISMATCH`, or err.
    FUNCTION fortran_serde_sql_query_scalar(db_ptr, sql_str, sql_len, hparams, col_idx, kind, out_val_ptr,  &
      &byte_or_elem_size, ref_henum, out_is_null) BIND(C, NAME="fortran_serde_sql_query_scalar") RESULT(cdd_ret_)
      IMPORT :: C_PTR, C_CHAR, C_INT32_T
      IMPLICIT NONE
      TYPE(C_PTR), VALUE :: db_ptr
      CHARACTER(KIND=C_CHAR), DIMENSION(*), INTENT(IN) :: sql_str
      INTEGER(C_INT32_T), VALUE :: sql_len
      INTEGER(C_INT32_T), VALUE :: hparams
      INTEGER(C_INT32_T), VALUE :: col_idx
      INTEGER(C_INT32_T), VALUE :: kind
      TYPE(C_PTR), VALUE :: out_val_ptr
      INTEGER(C_INT32_T), VALUE :: byte_or_elem_size
      INTEGER(C_INT32_T), VALUE :: ref_henum
      INTEGER(C_INT32_T), INTENT(OUT) :: out_is_null
      INTEGER(C_INT32_T) :: cdd_ret_
    END FUNCTION fortran_serde_sql_query_scalar

    ! @brief Transcodes fixed-length Fortran `CHARACTER` buffers to/from IBM Db2
    ! z/OS EBCDIC (`CCSID` 37, 500, 1047, 1140) via `../c-orm/c_orm_ebcdic.h`.
    ! @param[in] to_ebcdic Non-zero for `CHARACTER -> EBCDIC`, `0` for reverse.
    ! @param[in] ccsid IBM CCSID (`37`, `500`, `1047`, `1140`, `367`, `1208`).
    ! @param[in,out] io_fstr Blank-padded Fortran ASCII/UTF-8 `CHARACTER` buffer.
    ! @param[in] fstr_len Fixed byte length of `io_fstr`.
    ! @param[in,out] io_ebcdic Fixed-width EBCDIC (`0x40`-padded) byte buffer.
    ! @param[in] ebcdic_len Fixed byte width of `io_ebcdic`.
    ! @return `FORTRAN_SERDE_OK` or error code.
    FUNCTION fortran_serde_sql_ebcdic_fstr_codec(to_ebcdic, ccsid, io_fstr, fstr_len, io_ebcdic, ebcdic_len) BIND(C,  &
      &NAME="fortran_serde_sql_ebcdic_fstr_codec") RESULT(cdd_ret_)
      IMPORT :: C_INT32_T, C_INT16_T, C_CHAR, C_PTR
      IMPLICIT NONE
      INTEGER(C_INT32_T), VALUE :: to_ebcdic
      INTEGER(C_INT16_T), VALUE :: ccsid
      CHARACTER(KIND=C_CHAR), DIMENSION(*), INTENT(INOUT) :: io_fstr
      INTEGER(C_INT32_T), VALUE :: fstr_len
      TYPE(C_PTR), VALUE :: io_ebcdic
      INTEGER(C_INT32_T), VALUE :: ebcdic_len
      INTEGER(C_INT32_T) :: cdd_ret_
    END FUNCTION fortran_serde_sql_ebcdic_fstr_codec

    ! @brief Executes transactional multi-row single-column batch `INSERT` from a
    ! 1D Fortran scalar/string/enum vector (`+` optional `null_flags`) into
    ! `table_name(col_name)` on `db_ptr`.
    ! @param[in] db_ptr Active `c_orm_db_t *`.
    ! @param[in] table_name Target SQL table name.
    ! @param[in] tbl_len Byte length of `table_name`.
    ! @param[in] col_name Target SQL column name.
    ! @param[in] col_len Byte length of `col_name`.
    ! @param[in] kind Element `fortran_serde_field_kind_t`.
    ! @param[in] vec_ptr Contiguous 1D Fortran vector buffer.
    ! @param[in] elem_stride Byte stride per element (`LEN` for `FSTR`, `4` `I32`).
    ! @param[in] count Number of elements (`>= 0`).
    ! @param[in] ref_henum `ENUM_META` handle when `kind == FKIND_ENUM`.
    ! @param[in] enum_as_int Non-zero to store `FKIND_ENUM` as integer.
    ! @param[in] null_flags Optional `INTEGER*4` array (`!=0` -> SQL `NULL`).
    ! @return `FORTRAN_SERDE_OK` or error code.
    FUNCTION fortran_serde_sql_insert_vec(db_ptr, table_name, tbl_len, col_name, col_len, kind, vec_ptr, elem_stride,  &
      &count, ref_henum, enum_as_int, null_flags) BIND(C, NAME="fortran_serde_sql_insert_vec") RESULT(cdd_ret_)
      IMPORT :: C_PTR, C_CHAR, C_INT32_T
      IMPLICIT NONE
      TYPE(C_PTR), VALUE :: db_ptr
      CHARACTER(KIND=C_CHAR), DIMENSION(*), INTENT(IN) :: table_name
      INTEGER(C_INT32_T), VALUE :: tbl_len
      CHARACTER(KIND=C_CHAR), DIMENSION(*), INTENT(IN) :: col_name
      INTEGER(C_INT32_T), VALUE :: col_len
      INTEGER(C_INT32_T), VALUE :: kind
      TYPE(C_PTR), VALUE :: vec_ptr
      INTEGER(C_INT32_T), VALUE :: elem_stride
      INTEGER(C_INT32_T), VALUE :: count
      INTEGER(C_INT32_T), VALUE :: ref_henum
      INTEGER(C_INT32_T), VALUE :: enum_as_int
      TYPE(C_PTR), VALUE :: null_flags
      INTEGER(C_INT32_T) :: cdd_ret_
    END FUNCTION fortran_serde_sql_insert_vec

    ! @brief Hydrates a single-column multi-row SQL query (`SELECT val FROM ...`)
    ! directly into a 1D Fortran scalar/string/enum vector + optional `out_nulls`.
    ! @param[in] db_ptr Active `c_orm_db_t *`.
    ! @param[in] sql_str SQL query text.
    ! @param[in] sql_len Byte length of `sql_str`.
    ! @param[in] hparams Optional `SQL_BATCH_BIND` handle (`0` if none).
    ! @param[in] kind Element `fortran_serde_field_kind_t`.
    ! @param[out] out_vec Destination Fortran vector buffer.
    ! @param[in] elem_stride Byte stride per element (`LEN` for `FSTR`).
    ! @param[in] cap Element capacity of `out_vec`.
    ! @param[in] ref_henum `ENUM_META` handle when `kind == FKIND_ENUM`.
    ! @param[out] out_nulls Optional `INTEGER*4` null mask (`cap` elements).
    ! @param[out] out_count Receives hydrated row count.
    ! @return `FORTRAN_SERDE_OK`, `FORTRAN_SERDE_ERROR_ROW_COUNT_EXCEEDED`, or
    ! error code.
    FUNCTION fortran_serde_sql_query_vec(db_ptr, sql_str, sql_len, hparams, kind, out_vec, elem_stride, cap,  &
      &ref_henum, out_nulls, out_count) BIND(C, NAME="fortran_serde_sql_query_vec") RESULT(cdd_ret_)
      IMPORT :: C_PTR, C_CHAR, C_INT32_T
      IMPLICIT NONE
      TYPE(C_PTR), VALUE :: db_ptr
      CHARACTER(KIND=C_CHAR), DIMENSION(*), INTENT(IN) :: sql_str
      INTEGER(C_INT32_T), VALUE :: sql_len
      INTEGER(C_INT32_T), VALUE :: hparams
      INTEGER(C_INT32_T), VALUE :: kind
      TYPE(C_PTR), VALUE :: out_vec
      INTEGER(C_INT32_T), VALUE :: elem_stride
      INTEGER(C_INT32_T), VALUE :: cap
      INTEGER(C_INT32_T), VALUE :: ref_henum
      TYPE(C_PTR), VALUE :: out_nulls
      INTEGER(C_INT32_T), INTENT(OUT) :: out_count
      INTEGER(C_INT32_T) :: cdd_ret_
    END FUNCTION fortran_serde_sql_query_vec

    ! @brief Renders parameterized `col IN (?, ?, ...)` (SQLite/MySQL/Db2/ODBC) or
    ! PostgreSQL `col = ANY($1)` (`pg_any != 0`) and populates `hparams` from a 1D
    ! Fortran scalar/enum/string array.
    ! @param[in] dialect Target `fortran_serde_sql_dialect_t`.
    ! @param[in] pg_any Non-zero to emit `"col" = ANY($N)` when `POSTGRES`.
    ! @param[in] col_expr Column identifier.
    ! @param[in] col_len Byte length of `col_expr`.
    ! @param[in] kind Element `fortran_serde_field_kind_t`.
    ! @param[in] vec_ptr Contiguous 1D Fortran array buffer.
    ! @param[in] elem_stride Byte stride per element.
    ! @param[in] count Element count (`>= 1`).
    ! @param[in] ref_henum `ENUM_META` handle when `kind == FKIND_ENUM`.
    ! @param[in] enum_as_int Non-zero to bind `FKIND_ENUM` as integer.
    ! @param[in] hparams Optional `SQL_BATCH_BIND` handle (`0` skips binding).
    ! @param[out] out_sql Destination Fortran SQL predicate buffer.
    ! @param[in] sql_cap Capacity of `out_sql` in bytes.
    ! @param[out] out_sql_len Optional pointer receiving predicate length.
    ! @return `FORTRAN_SERDE_OK` or error code.
    FUNCTION fortran_serde_sql_render_in_list(dialect, pg_any, col_expr, col_len, kind, vec_ptr, elem_stride, count,  &
      &ref_henum, enum_as_int, hparams, out_sql, sql_cap, out_sql_len) BIND(C,  &
      &NAME="fortran_serde_sql_render_in_list") RESULT(cdd_ret_)
      IMPORT :: C_INT32_T, C_CHAR, C_PTR
      IMPLICIT NONE
      INTEGER(C_INT32_T), VALUE :: dialect
      INTEGER(C_INT32_T), VALUE :: pg_any
      CHARACTER(KIND=C_CHAR), DIMENSION(*), INTENT(IN) :: col_expr
      INTEGER(C_INT32_T), VALUE :: col_len
      INTEGER(C_INT32_T), VALUE :: kind
      TYPE(C_PTR), VALUE :: vec_ptr
      INTEGER(C_INT32_T), VALUE :: elem_stride
      INTEGER(C_INT32_T), VALUE :: count
      INTEGER(C_INT32_T), VALUE :: ref_henum
      INTEGER(C_INT32_T), VALUE :: enum_as_int
      INTEGER(C_INT32_T), VALUE :: hparams
      CHARACTER(KIND=C_CHAR), DIMENSION(*), INTENT(OUT) :: out_sql
      INTEGER(C_INT32_T), VALUE :: sql_cap
      INTEGER(C_INT32_T), INTENT(OUT) :: out_sql_len
      INTEGER(C_INT32_T) :: cdd_ret_
    END FUNCTION fortran_serde_sql_render_in_list

    ! @brief Encodes (`to_col != 0`) or decodes (`to_col == 0`) a 1D `DOUBLE
    ! PRECISION` vector into/from a single SQL column representation (`JSON`,
    ! `PG_ARRAY`, or `BLOB_HEX`).
    ! @param[in] mode `fortran_serde_sql_vec_col_mode_t` format.
    ! @param[in] to_col Non-zero for `vec -> col_str`, `0` for `col_str -> vec`.
    ! @param[in,out] io_vec Source (`to_col!=0`) or destination (`0`) `double` vec.
    ! @param[in] count_or_cap Active count (`to_col!=0`) or capacity (`0`).
    ! @param[out] out_count Receives decoded element count when `to_col == 0`.
    ! @param[in,out] io_col_str Output (`to_col!=0`) or input (`0`) Fortran buffer.
    ! @param[in] str_cap_or_len Capacity (`to_col!=0`) or length (`0`) in bytes.
    ! @param[out] out_str_len Optional pointer receiving encoded string length.
    ! @return `FORTRAN_SERDE_OK` or error code.
    FUNCTION fortran_serde_sql_vec_f64_column_codec(mode, to_col, io_vec, count_or_cap, out_count, io_col_str,  &
      &str_cap_or_len, out_str_len) BIND(C, NAME="fortran_serde_sql_vec_f64_column_codec") RESULT(cdd_ret_)
      IMPORT :: C_INT32_T, C_PTR, C_CHAR
      IMPLICIT NONE
      INTEGER(C_INT32_T), VALUE :: mode
      INTEGER(C_INT32_T), VALUE :: to_col
      TYPE(C_PTR), VALUE :: io_vec
      INTEGER(C_INT32_T), VALUE :: count_or_cap
      INTEGER(C_INT32_T), INTENT(OUT) :: out_count
      CHARACTER(KIND=C_CHAR), DIMENSION(*), INTENT(INOUT) :: io_col_str
      INTEGER(C_INT32_T), VALUE :: str_cap_or_len
      INTEGER(C_INT32_T), INTENT(OUT) :: out_str_len
      INTEGER(C_INT32_T) :: cdd_ret_
    END FUNCTION fortran_serde_sql_vec_f64_column_codec

    ! @brief Persists (`is_insert != 0`) or hydrates (`is_insert == 0`) a Fortran
    ! 2D column-major `DOUBLE PRECISION` matrix `A(ld_rows, n_cols)` (`ld_rows >=
    ! n_rows`, zero transpose overhead!) against a multi-column numeric SQL query.
    ! @param[in] db_ptr Active `c_orm_db_t *`.
    ! @param[in] is_insert Non-zero to batch-insert `n_rows x n_cols`, `0` query.
    ! @param[in] sql_str Parameterized `INSERT` (`!=0`) or `SELECT` (`0`) SQL.
    ! @param[in] sql_len Byte length of `sql_str`.
    ! @param[in,out] io_mat Column-major `double` buffer `A(ld_rows, n_cols)`.
    ! @param[in] ld_rows Leading column stride (`>= n_rows_or_max`).
    ! @param[in] n_rows_or_max Active rows (`!=0`) or max row capacity (`0`).
    ! @param[in] n_cols Number of matrix columns (`>= 1`).
    ! @param[out] out_rows Optional pointer receiving hydrated row count.
    ! @return `FORTRAN_SERDE_OK` or error code.
    FUNCTION fortran_serde_sql_matrix_f64(db_ptr, is_insert, sql_str, sql_len, io_mat, ld_rows, n_rows_or_max, n_cols, &
      &out_rows) BIND(C, NAME="fortran_serde_sql_matrix_f64") RESULT(cdd_ret_)
      IMPORT :: C_PTR, C_INT32_T, C_CHAR
      IMPLICIT NONE
      TYPE(C_PTR), VALUE :: db_ptr
      INTEGER(C_INT32_T), VALUE :: is_insert
      CHARACTER(KIND=C_CHAR), DIMENSION(*), INTENT(IN) :: sql_str
      INTEGER(C_INT32_T), VALUE :: sql_len
      TYPE(C_PTR), VALUE :: io_mat
      INTEGER(C_INT32_T), VALUE :: ld_rows
      INTEGER(C_INT32_T), VALUE :: n_rows_or_max
      INTEGER(C_INT32_T), VALUE :: n_cols
      INTEGER(C_INT32_T), INTENT(OUT) :: out_rows
      INTEGER(C_INT32_T) :: cdd_ret_
    END FUNCTION fortran_serde_sql_matrix_f64

    ! @brief Generates dialect-specific `CREATE TABLE` DDL from `hmeta` (mapping
    ! PKs, `NOT NULL`, `UNIQUE`, `DEFAULT`, enum `CHECK (col IN (...))`, numeric
    ! `CHECK` bounds, and `REFERENCES` foreign keys).
    ! @param[in] dialect Target `fortran_serde_sql_dialect_t`.
    ! @param[in] hmeta `STRUCT_META` handle.
    ! @param[out] out_ddl Destination blank-padded Fortran DDL buffer.
    ! @param[in] ddl_cap Capacity of `out_ddl` in bytes.
    ! @param[out] out_len Optional pointer receiving DDL byte length.
    ! @return `FORTRAN_SERDE_OK` or error code.
    FUNCTION fortran_serde_sql_struct_to_ddl(dialect, hmeta, out_ddl, ddl_cap, out_len) BIND(C,  &
      &NAME="fortran_serde_sql_struct_to_ddl") RESULT(cdd_ret_)
      IMPORT :: C_INT32_T, C_CHAR
      IMPLICIT NONE
      INTEGER(C_INT32_T), VALUE :: dialect
      INTEGER(C_INT32_T), VALUE :: hmeta
      CHARACTER(KIND=C_CHAR), DIMENSION(*), INTENT(OUT) :: out_ddl
      INTEGER(C_INT32_T), VALUE :: ddl_cap
      INTEGER(C_INT32_T), INTENT(OUT) :: out_len
      INTEGER(C_INT32_T) :: cdd_ret_
    END FUNCTION fortran_serde_sql_struct_to_ddl

    ! @brief Reverse-parses a SQL `CREATE TABLE` DDL statement via `../c-orm`'s
    ! `sql_lex` + `sql_parse_table` (`sql_table_t`) into a new `STRUCT_META`
    ! handle.
    ! @param[in] ddl_str SQL `CREATE TABLE` DDL text.
    ! @param[in] ddl_len Byte length of `ddl_str`.
    ! @param[out] out_hmeta Receives positive 31-bit `STRUCT_META` handle.
    ! @return `FORTRAN_SERDE_OK` or `FORTRAN_SERDE_ERROR_PARSE` / error code.
    FUNCTION fortran_serde_sql_ddl_to_struct(ddl_str, ddl_len, out_hmeta) BIND(C,  &
      &NAME="fortran_serde_sql_ddl_to_struct") RESULT(cdd_ret_)
      IMPORT :: C_CHAR, C_INT32_T
      IMPLICIT NONE
      CHARACTER(KIND=C_CHAR), DIMENSION(*), INTENT(IN) :: ddl_str
      INTEGER(C_INT32_T), VALUE :: ddl_len
      INTEGER(C_INT32_T), INTENT(OUT) :: out_hmeta
      INTEGER(C_INT32_T) :: cdd_ret_
    END FUNCTION fortran_serde_sql_ddl_to_struct

    ! @brief Renders parameterized dialect DML (`INSERT`, `UPSERT`, `UPDATE`,
    ! `DELETE`, `SELECT_PK`, `SELECT_ALL`) and appends bound parameters to
    ! `hparams` (`> 0`) from a single Fortran struct (`base_ptr`) or slot-bound
    ! record (`hrec`).
    ! @param[in] dialect Target `fortran_serde_sql_dialect_t`.
    ! @param[in] op `fortran_serde_sql_dml_op_t` operation.
    ! @param[in] hmeta `STRUCT_META` handle.
    ! @param[in] base_ptr Struct pointer (or NULL when `hrec > 0` or `SELECT_ALL`).
    ! @param[in] hrec `RECORD_BINDING` handle (`0` when using `base_ptr`).
    ! @param[in] hparams Optional `SQL_BATCH_BIND` handle (`0` skips binding).
    ! @param[out] out_sql Destination Fortran SQL buffer.
    ! @param[in] sql_cap Capacity of `out_sql` in bytes.
    ! @param[out] out_sql_len Optional pointer receiving SQL byte length.
    ! @return `FORTRAN_SERDE_OK` or error code.
    FUNCTION fortran_serde_sql_struct_render_dml(dialect, op, hmeta, base_ptr, hrec, hparams, out_sql, sql_cap,  &
      &out_sql_len) BIND(C, NAME="fortran_serde_sql_struct_render_dml") RESULT(cdd_ret_)
      IMPORT :: C_INT32_T, C_PTR, C_CHAR
      IMPLICIT NONE
      INTEGER(C_INT32_T), VALUE :: dialect
      INTEGER(C_INT32_T), VALUE :: op
      INTEGER(C_INT32_T), VALUE :: hmeta
      TYPE(C_PTR), VALUE :: base_ptr
      INTEGER(C_INT32_T), VALUE :: hrec
      INTEGER(C_INT32_T), VALUE :: hparams
      CHARACTER(KIND=C_CHAR), DIMENSION(*), INTENT(OUT) :: out_sql
      INTEGER(C_INT32_T), VALUE :: sql_cap
      INTEGER(C_INT32_T), INTENT(OUT) :: out_sql_len
      INTEGER(C_INT32_T) :: cdd_ret_
    END FUNCTION fortran_serde_sql_struct_render_dml

    ! @brief Renders, binds, and executes `INSERT`, `UPSERT`, `UPDATE`, or `DELETE`
    ! for a single Fortran struct (`base_ptr`) or slot-bound record (`hrec`) on
    ! `db_ptr`.
    ! @param[in] db_ptr Active `c_orm_db_t *`.
    ! @param[in] dialect Target `fortran_serde_sql_dialect_t`.
    ! @param[in] op `INSERT`, `UPSERT`, `UPDATE`, or `DELETE`.
    ! @param[in] hmeta `STRUCT_META` handle.
    ! @param[in] base_ptr Struct pointer (or NULL when `hrec > 0`).
    ! @param[in] hrec `RECORD_BINDING` handle (`0` when using `base_ptr`).
    ! @return `FORTRAN_SERDE_OK` or error code.
    FUNCTION fortran_serde_sql_struct_exec_dml(db_ptr, dialect, op, hmeta, base_ptr, hrec) BIND(C,  &
      &NAME="fortran_serde_sql_struct_exec_dml") RESULT(cdd_ret_)
      IMPORT :: C_PTR, C_INT32_T
      IMPLICIT NONE
      TYPE(C_PTR), VALUE :: db_ptr
      INTEGER(C_INT32_T), VALUE :: dialect
      INTEGER(C_INT32_T), VALUE :: op
      INTEGER(C_INT32_T), VALUE :: hmeta
      TYPE(C_PTR), VALUE :: base_ptr
      INTEGER(C_INT32_T), VALUE :: hrec
      INTEGER(C_INT32_T) :: cdd_ret_
    END FUNCTION fortran_serde_sql_struct_exec_dml

    ! @brief Executes `sql_str` (with optional `SQL_BATCH_BIND` `hparams_or_habst`)
    ! on `db_ptr` — OR hydrates directly from an `ABSTRACT_STRUCT` handle when
    ! `db_ptr == NULL` — mapping columns by wire name, Fortran name, or `@serde`
    ! alias into `out_base` or `hrec` (`NOT_FOUND` on 0 rows).
    ! @param[in] db_ptr Active `c_orm_db_t *` (or NULL when hydrating `habst`).
    ! @param[in] sql_str SQL `SELECT` / `RETURNING` query (ignored if `db_ptr==0`).
    ! @param[in] sql_len Byte length of `sql_str`.
    ! @param[in] hparams_or_habst `SQL_BATCH_BIND` (`0` if none) or
    ! `ABSTRACT_STRUCT` handle when `db_ptr == NULL`.
    ! @param[in] hmeta Target `STRUCT_META` handle.
    ! @param[in,out] out_base Target `TYPE, BIND(C)` struct pointer (or NULL).
    ! @param[in] hrec Target `RECORD_BINDING` handle (`0` when using `out_base`).
    ! @return `FORTRAN_SERDE_OK`, `FORTRAN_SERDE_ERROR_NOT_FOUND`, or error code.
    FUNCTION fortran_serde_sql_query_struct(db_ptr, sql_str, sql_len, hparams_or_habst, hmeta, out_base, hrec) BIND(C, &
      &NAME="fortran_serde_sql_query_struct") RESULT(cdd_ret_)
      IMPORT :: C_PTR, C_CHAR, C_INT32_T
      IMPLICIT NONE
      TYPE(C_PTR), VALUE :: db_ptr
      CHARACTER(KIND=C_CHAR), DIMENSION(*), INTENT(IN) :: sql_str
      INTEGER(C_INT32_T), VALUE :: sql_len
      INTEGER(C_INT32_T), VALUE :: hparams_or_habst
      INTEGER(C_INT32_T), VALUE :: hmeta
      TYPE(C_PTR), VALUE :: out_base
      INTEGER(C_INT32_T), VALUE :: hrec
      INTEGER(C_INT32_T) :: cdd_ret_
    END FUNCTION fortran_serde_sql_query_struct

    ! @brief Renders a multi-row bulk `INSERT INTO tbl (...) VALUES (...), ...` or
    ! dialect-aware bulk `UPSERT` (`is_upsert != 0`) for slice `[start_row0 ..
    ! start_row0 + row_count - 1]` of an AOS struct array (`aos_base` +
    ! `elem_stride`), SOA record (`hrec_soa`), or `ABSTRACT_ARRAY` (`hrec_soa`),
    ! appending all bound parameters onto `hparams` (`> 0`).
    ! @param[in] dialect Target `fortran_serde_sql_dialect_t`.
    ! @param[in] is_upsert Non-zero for dialect `UPSERT`, `0` for `INSERT`.
    ! @param[in] hmeta `STRUCT_META` handle.
    ! @param[in] aos_base Contiguous AOS struct array base (or NULL for SOA/abst).
    ! @param[in] elem_stride AOS element byte stride (`0` uses `meta.byte_size`).
    ! @param[in] hrec_soa SOA `RECORD_BINDING` or `ABSTRACT_ARRAY` handle
    ! (`0`=AOS).
    ! @param[in] start_row0 0-based starting row index (`>= 0`).
    ! @param[in] row_count Number of rows in this batch (`>= 1`).
    ! @param[in] hparams Optional `SQL_BATCH_BIND` handle (`0` skips binding).
    ! @param[out] out_sql Destination Fortran SQL buffer.
    ! @param[in] sql_cap Capacity of `out_sql` in bytes.
    ! @param[out] out_sql_len Optional pointer receiving SQL byte length.
    ! @return `FORTRAN_SERDE_OK` or error code.
    FUNCTION fortran_serde_sql_struct_array_render_bulk(dialect, is_upsert, hmeta, aos_base, elem_stride, hrec_soa,  &
      &start_row0, row_count, hparams, out_sql, sql_cap, out_sql_len) BIND(C,  &
      &NAME="fortran_serde_sql_struct_array_render_bulk") RESULT(cdd_ret_)
      IMPORT :: C_INT32_T, C_PTR, C_CHAR
      IMPLICIT NONE
      INTEGER(C_INT32_T), VALUE :: dialect
      INTEGER(C_INT32_T), VALUE :: is_upsert
      INTEGER(C_INT32_T), VALUE :: hmeta
      TYPE(C_PTR), VALUE :: aos_base
      INTEGER(C_INT32_T), VALUE :: elem_stride
      INTEGER(C_INT32_T), VALUE :: hrec_soa
      INTEGER(C_INT32_T), VALUE :: start_row0
      INTEGER(C_INT32_T), VALUE :: row_count
      INTEGER(C_INT32_T), VALUE :: hparams
      CHARACTER(KIND=C_CHAR), DIMENSION(*), INTENT(OUT) :: out_sql
      INTEGER(C_INT32_T), VALUE :: sql_cap
      INTEGER(C_INT32_T), INTENT(OUT) :: out_sql_len
      INTEGER(C_INT32_T) :: cdd_ret_
    END FUNCTION fortran_serde_sql_struct_array_render_bulk

    ! @brief Executes transactional chunked multi-row bulk `INSERT` or `UPSERT`
    ! (`chunk_size` rows per statement) on `db_ptr` from an AOS struct array, SOA
    ! parallel column record, or `ABSTRACT_ARRAY` collection.
    ! @param[in] db_ptr Active `c_orm_db_t *`.
    ! @param[in] dialect Target `fortran_serde_sql_dialect_t`.
    ! @param[in] is_upsert Non-zero for dialect `UPSERT`, `0` for `INSERT`.
    ! @param[in] chunk_size Max rows per statement (`<= 0` defaults to `100`).
    ! @param[in] hmeta `STRUCT_META` handle.
    ! @param[in] aos_base Contiguous AOS struct array base (or NULL for SOA/abst).
    ! @param[in] elem_stride AOS element byte stride (`0` uses `meta.byte_size`).
    ! @param[in] hrec_soa SOA `RECORD_BINDING` or `ABSTRACT_ARRAY` handle.
    ! @param[in] count Total number of rows to persist (`>= 0`).
    ! @return `FORTRAN_SERDE_OK` or error code.
    FUNCTION fortran_serde_sql_struct_array_exec_bulk(db_ptr, dialect, is_upsert, chunk_size, hmeta, aos_base,  &
      &elem_stride, hrec_soa, count) BIND(C, NAME="fortran_serde_sql_struct_array_exec_bulk") RESULT(cdd_ret_)
      IMPORT :: C_PTR, C_INT32_T
      IMPLICIT NONE
      TYPE(C_PTR), VALUE :: db_ptr
      INTEGER(C_INT32_T), VALUE :: dialect
      INTEGER(C_INT32_T), VALUE :: is_upsert
      INTEGER(C_INT32_T), VALUE :: chunk_size
      INTEGER(C_INT32_T), VALUE :: hmeta
      TYPE(C_PTR), VALUE :: aos_base
      INTEGER(C_INT32_T), VALUE :: elem_stride
      INTEGER(C_INT32_T), VALUE :: hrec_soa
      INTEGER(C_INT32_T), VALUE :: count
      INTEGER(C_INT32_T) :: cdd_ret_
    END FUNCTION fortran_serde_sql_struct_array_exec_bulk

    ! @brief Executes a multi-row `SELECT` or `RETURNING` query on `db_ptr` and
    ! hydrates `0..N` rows into a fixed-capacity AOS struct array (`out_aos_base`),
    ! SOA column binding (`hrec_soa`), or `ABSTRACT_ARRAY` handle (`hrec_soa`).
    ! When `out_aos_base == NULL && hrec_soa == 0 && max_elems == 0 &&
    ! strict_cap == 0`, performs a count-only scan into `*out_count` so
    ! `Fortran 90–2023` callers can `ALLOCATE` exact arrays before hydrating!
    ! @param[in] db_ptr Active `c_orm_db_t *`.
    ! @param[in] sql_str SQL `SELECT` / `RETURNING` query text.
    ! @param[in] sql_len Byte length of `sql_str`.
    ! @param[in] hparams Optional `SQL_BATCH_BIND` handle (`0` if none).
    ! @param[in] hmeta `STRUCT_META` handle (`0` allowed when hydrating into
    ! `ABSTRACT_ARRAY` `hrec_soa`).
    ! @param[out] out_aos_base Target AOS struct array base (or NULL).
    ! @param[in] elem_stride AOS element byte stride (`0` uses `meta.byte_size`).
    ! @param[in] hrec_soa Target SOA `RECORD_BINDING` or `ABSTRACT_ARRAY` handle.
    ! @param[in] max_elems Maximum row capacity of `out_aos_base` / `hrec_soa`.
    ! @param[in] strict_cap Non-zero to return `ROW_COUNT_EXCEEDED` if result rows
    ! exceed `max_elems`; `0` truncates cleanly (or counts all rows when
    ! `max_elems == 0 && out_aos_base == NULL && hrec_soa == 0`).
    ! @param[out] out_count Receives hydrated row count (or total rows).
    ! @return `FORTRAN_SERDE_OK`, `FORTRAN_SERDE_ERROR_ROW_COUNT_EXCEEDED`, or
    ! error code.
    FUNCTION fortran_serde_sql_query_struct_array(db_ptr, sql_str, sql_len, hparams, hmeta, out_aos_base, elem_stride, &
      &hrec_soa, max_elems, strict_cap, out_count) BIND(C, NAME="fortran_serde_sql_query_struct_array") RESULT(cdd_ret_)
      IMPORT :: C_PTR, C_CHAR, C_INT32_T
      IMPLICIT NONE
      TYPE(C_PTR), VALUE :: db_ptr
      CHARACTER(KIND=C_CHAR), DIMENSION(*), INTENT(IN) :: sql_str
      INTEGER(C_INT32_T), VALUE :: sql_len
      INTEGER(C_INT32_T), VALUE :: hparams
      INTEGER(C_INT32_T), VALUE :: hmeta
      TYPE(C_PTR), VALUE :: out_aos_base
      INTEGER(C_INT32_T), VALUE :: elem_stride
      INTEGER(C_INT32_T), VALUE :: hrec_soa
      INTEGER(C_INT32_T), VALUE :: max_elems
      INTEGER(C_INT32_T), VALUE :: strict_cap
      INTEGER(C_INT32_T), INTENT(OUT) :: out_count
      INTEGER(C_INT32_T) :: cdd_ret_
    END FUNCTION fortran_serde_sql_query_struct_array

    ! @brief Parses JSON directly from a Fortran 2018/2023 `CHARACTER(LEN=*)`
    ! `CFI_cdesc_t` descriptor.
    ! @param[in] json_desc Rank-0 `CHARACTER(LEN=*)` descriptor.
    ! @param[out] out_hval Receives positive 31-bit `JSON_VAL` handle.
    ! @return `FORTRAN_SERDE_OK` or error code.
    FUNCTION fortran_serde_cfi_json_parse(json_desc, out_hval) BIND(C, NAME="fortran_serde_cfi_json_parse") RESULT( &
      &cdd_ret_)
      IMPORT :: C_PTR, C_INT32_T
      IMPLICIT NONE
      TYPE(C_PTR), VALUE :: json_desc
      INTEGER(C_INT32_T), INTENT(OUT) :: out_hval
      INTEGER(C_INT32_T) :: cdd_ret_
    END FUNCTION fortran_serde_cfi_json_parse

    ! @brief Serializes `hval` directly into a caller `CHARACTER(LEN=*)`
    ! `CFI_cdesc_t` descriptor (`mode`: `0` compact, `1` pretty, `2` JCS).
    ! @param[in] hval `JSON_VAL` handle.
    ! @param[in] mode Serialization mode (`0..2`).
    ! @param[out] out_desc Rank-0 `CHARACTER(LEN=*)` descriptor.
    ! @param[out] out_len Optional pointer receiving exact JSON byte length.
    ! @return `FORTRAN_SERDE_OK` or error code.
    FUNCTION fortran_serde_cfi_json_serialize(hval, mode, out_desc, out_len) BIND(C,  &
      &NAME="fortran_serde_cfi_json_serialize") RESULT(cdd_ret_)
      IMPORT :: C_INT32_T, C_PTR
      IMPLICIT NONE
      INTEGER(C_INT32_T), VALUE :: hval
      INTEGER(C_INT32_T), VALUE :: mode
      TYPE(C_PTR), VALUE :: out_desc
      INTEGER(C_INT32_T), INTENT(OUT) :: out_len
      INTEGER(C_INT32_T) :: cdd_ret_
    END FUNCTION fortran_serde_cfi_json_serialize

    ! @brief Serializes an assumed-rank `DIMENSION(..)` numeric (`REAL64` or
    ! `INT32`) `CFI_cdesc_t` descriptor—including non-contiguous strided slices
    ! `A(1:N:2, :)`—into a `JSON_VAL` handle (1D `JSONArray`, 2D nested
    ! `JSONArray`, or N-D `{"shape","order":"F","data"}` tensor).
    ! @param[in] arr_desc Assumed-rank (`1..15`) numeric CFI descriptor.
    ! @param[out] out_hval Receives owned `JSON_VAL` handle.
    ! @return `FORTRAN_SERDE_OK` or error code.
    FUNCTION fortran_serde_cfi_array_to_json(arr_desc, out_hval) BIND(C, NAME="fortran_serde_cfi_array_to_json")  &
      &RESULT(cdd_ret_)
      IMPORT :: C_PTR, C_INT32_T
      IMPLICIT NONE
      TYPE(C_PTR), VALUE :: arr_desc
      INTEGER(C_INT32_T), INTENT(OUT) :: out_hval
      INTEGER(C_INT32_T) :: cdd_ret_
    END FUNCTION fortran_serde_cfi_array_to_json

    ! @brief Hydrates a 1D or 2D `REAL64` / `INT32` `CFI_cdesc_t` descriptor
    ! (including strided slices, OR unallocated `ALLOCATABLE` rank-1 descriptors
    ! allocated automatically via `CFI_allocate`!) from `hval`.
    ! @param[in] hval Source `JSON_VAL` array handle.
    ! @param[in,out] io_arr_desc Target CFI array descriptor.
    ! @return `FORTRAN_SERDE_OK` or error code.
    FUNCTION fortran_serde_cfi_array_from_json(hval, io_arr_desc) BIND(C, NAME="fortran_serde_cfi_array_from_json")  &
      &RESULT(cdd_ret_)
      IMPORT :: C_INT32_T, C_PTR
      IMPLICIT NONE
      INTEGER(C_INT32_T), VALUE :: hval
      TYPE(C_PTR), VALUE :: io_arr_desc
      INTEGER(C_INT32_T) :: cdd_ret_
    END FUNCTION fortran_serde_cfi_array_from_json

    ! @brief Persists an assumed-rank (`rank == 1` or `rank == 2`) strided `REAL64`
    ! or `INT32` `CFI_cdesc_t` slice (`A(1:10:2, :)`) into `db_ptr`.
    ! @param[in] db_ptr Active `c_orm_db_t *` connection.
    ! @param[in] sql_desc Rank-0 `CHARACTER(LEN=*)` `INSERT` SQL descriptor.
    ! @param[in] arr_desc Rank-1 or Rank-2 numeric CFI descriptor.
    ! @return `FORTRAN_SERDE_OK` or error code.
    FUNCTION fortran_serde_cfi_sql_insert_numeric(db_ptr, sql_desc, arr_desc) BIND(C,  &
      &NAME="fortran_serde_cfi_sql_insert_numeric") RESULT(cdd_ret_)
      IMPORT :: C_PTR, C_INT32_T
      IMPLICIT NONE
      TYPE(C_PTR), VALUE :: db_ptr
      TYPE(C_PTR), VALUE :: sql_desc
      TYPE(C_PTR), VALUE :: arr_desc
      INTEGER(C_INT32_T) :: cdd_ret_
    END FUNCTION fortran_serde_cfi_sql_insert_numeric

    ! @brief Executes a single-column SQL query and allocates/hydrates a 1D
    ! `ALLOCATABLE` `REAL64` or `INT32` `CFI_cdesc_t` descriptor directly from C
    ! via `CFI_allocate`!
    ! @param[in] db_ptr Active `c_orm_db_t *` connection.
    ! @param[in] sql_desc Rank-0 `CHARACTER(LEN=*)` `SELECT` SQL descriptor.
    ! @param[in,out] out_alloc_desc Rank-1 `ALLOCATABLE` CFI descriptor.
    ! @param[out] out_count Optional pointer receiving hydrated element count.
    ! @return `FORTRAN_SERDE_OK` or error code.
    FUNCTION fortran_serde_cfi_sql_query_vec_alloc(db_ptr, sql_desc, out_alloc_desc, out_count) BIND(C,  &
      &NAME="fortran_serde_cfi_sql_query_vec_alloc") RESULT(cdd_ret_)
      IMPORT :: C_PTR, C_INT32_T
      IMPLICIT NONE
      TYPE(C_PTR), VALUE :: db_ptr
      TYPE(C_PTR), VALUE :: sql_desc
      TYPE(C_PTR), VALUE :: out_alloc_desc
      INTEGER(C_INT32_T), INTENT(OUT) :: out_count
      INTEGER(C_INT32_T) :: cdd_ret_
    END FUNCTION fortran_serde_cfi_sql_query_vec_alloc

    ! @brief Bulk-persists a contiguous or strided rank-1 `CFI_cdesc_t` array slice
    ! of derived-type structs (`structs(1:N:2)`) into `db_ptr`.
    ! @param[in] db_ptr Active `c_orm_db_t *` connection.
    ! @param[in] dialect Target `fortran_serde_sql_dialect_t`.
    ! @param[in] is_upsert Non-zero for dialect `UPSERT`, `0` for `INSERT`.
    ! @param[in] hmeta `STRUCT_META` handle.
    ! @param[in] arr_desc Rank-1 derived-type CFI descriptor.
    ! @return `FORTRAN_SERDE_OK` or error code.
    FUNCTION fortran_serde_cfi_sql_insert_structs(db_ptr, dialect, is_upsert, hmeta, arr_desc) BIND(C,  &
      &NAME="fortran_serde_cfi_sql_insert_structs") RESULT(cdd_ret_)
      IMPORT :: C_PTR, C_INT32_T
      IMPLICIT NONE
      TYPE(C_PTR), VALUE :: db_ptr
      INTEGER(C_INT32_T), VALUE :: dialect
      INTEGER(C_INT32_T), VALUE :: is_upsert
      INTEGER(C_INT32_T), VALUE :: hmeta
      TYPE(C_PTR), VALUE :: arr_desc
      INTEGER(C_INT32_T) :: cdd_ret_
    END FUNCTION fortran_serde_cfi_sql_insert_structs

    ! @brief Hydrates a rank-1 `ALLOCATABLE` derived-type struct array descriptor
    ! directly from a SQL `SELECT` query (`db_ptr != NULL`) OR from a `JSONArray`
    ! handle (`db_ptr == NULL`, `harr_if_json > 0`) via `CFI_allocate`!
    ! @param[in] db_ptr Active `c_orm_db_t *` (or `NULL` when hydrating from JSON).
    ! @param[in] sql_desc Rank-0 `CHARACTER(LEN=*)` SQL query (`NULL` if JSON).
    ! @param[in] harr_if_json `JSON_VAL` array handle when `db_ptr == NULL`.
    ! @param[in] hmeta `STRUCT_META` handle.
    ! @param[in,out] out_alloc_desc Rank-1 `ALLOCATABLE` derived-type CFI
    ! descriptor.
    ! @param[out] out_count Optional pointer receiving allocated element count.
    ! @return `FORTRAN_SERDE_OK` or error code.
    FUNCTION fortran_serde_cfi_hydrate_structs_alloc(db_ptr, sql_desc, harr_if_json, hmeta, out_alloc_desc,  &
      &out_count) BIND(C, NAME="fortran_serde_cfi_hydrate_structs_alloc") RESULT(cdd_ret_)
      IMPORT :: C_PTR, C_INT32_T
      IMPLICIT NONE
      TYPE(C_PTR), VALUE :: db_ptr
      TYPE(C_PTR), VALUE :: sql_desc
      INTEGER(C_INT32_T), VALUE :: harr_if_json
      INTEGER(C_INT32_T), VALUE :: hmeta
      TYPE(C_PTR), VALUE :: out_alloc_desc
      INTEGER(C_INT32_T), INTENT(OUT) :: out_count
      INTEGER(C_INT32_T) :: cdd_ret_
    END FUNCTION fortran_serde_cfi_hydrate_structs_alloc

  END INTERFACE

CONTAINS

  !> @brief Fortran CHARACTER convenience wrapper for fortran_serde_error_format.
  !> @param[in] err Argument 1.
  !> @param[in] detail Argument 2.
  !> @param[out] out_buf Argument 3.
  !> @param[in] buf_cap Argument 4.
  !> @param[out] out_len Argument 5.
  !> @return Wrapped C call result.
  FUNCTION fortran_serde_error_format_str(err, detail, out_buf, buf_cap, out_len) RESULT(cdd_ret_)
    INTEGER(C_INT32_T), VALUE :: err
    CHARACTER(LEN=*), INTENT(IN) :: detail
    CHARACTER(KIND=C_CHAR), DIMENSION(*), INTENT(OUT) :: out_buf
    INTEGER(C_INT32_T), VALUE :: buf_cap
    INTEGER(C_INT32_T), INTENT(OUT) :: out_len
    INTEGER(C_INT32_T) :: cdd_ret_
    cdd_ret_ = fortran_serde_error_format(err, TRIM(detail) // C_NULL_CHAR, out_buf, buf_cap, out_len)
  END FUNCTION fortran_serde_error_format_str
  !> @brief Fortran CHARACTER convenience wrapper for fortran_serde_strdup.
  !> @param[in] src Argument 1.
  !> @param[out] out_str Argument 2.
  !> @return Wrapped C call result.
  FUNCTION fortran_serde_strdup_str(src, out_str) RESULT(cdd_ret_)
    CHARACTER(LEN=*), INTENT(IN) :: src
    TYPE(C_PTR), INTENT(OUT) :: out_str
    INTEGER(C_INT32_T) :: cdd_ret_
    cdd_ret_ = fortran_serde_strdup(TRIM(src) // C_NULL_CHAR, out_str)
  END FUNCTION fortran_serde_strdup_str
  !> @brief Fortran CHARACTER convenience wrapper for fortran_serde_strndup.
  !> @param[in] src Argument 1.
  !> @param[in] len Argument 2.
  !> @param[out] out_str Argument 3.
  !> @return Wrapped C call result.
  FUNCTION fortran_serde_strndup_str(src, len, out_str) RESULT(cdd_ret_)
    CHARACTER(LEN=*), INTENT(IN) :: src
    INTEGER(C_INT64_T), VALUE :: len
    TYPE(C_PTR), INTENT(OUT) :: out_str
    INTEGER(C_INT32_T) :: cdd_ret_
    cdd_ret_ = fortran_serde_strndup(TRIM(src) // C_NULL_CHAR, len, out_str)
  END FUNCTION fortran_serde_strndup_str
  !> @brief Fortran CHARACTER convenience wrapper for fortran_serde_fstr_to_cstr.
  !> @param[in] fstr Argument 1.
  !> @param[in] flen Argument 2.
  !> @param[out] out_cstr Argument 3.
  !> @return Wrapped C call result.
  FUNCTION fortran_serde_fstr_to_cstr_str(fstr, flen, out_cstr) RESULT(cdd_ret_)
    CHARACTER(LEN=*), INTENT(IN) :: fstr
    INTEGER(C_INT32_T), VALUE :: flen
    TYPE(C_PTR), INTENT(OUT) :: out_cstr
    INTEGER(C_INT32_T) :: cdd_ret_
    cdd_ret_ = fortran_serde_fstr_to_cstr(TRIM(fstr) // C_NULL_CHAR, flen, out_cstr)
  END FUNCTION fortran_serde_fstr_to_cstr_str
  !> @brief Fortran CHARACTER convenience wrapper for fortran_serde_fstr_to_cstr_asis.
  !> @param[in] fstr Argument 1.
  !> @param[in] flen Argument 2.
  !> @param[out] out_cstr Argument 3.
  !> @return Wrapped C call result.
  FUNCTION fortran_serde_fstr_to_cstr_asis_str(fstr, flen, out_cstr) RESULT(cdd_ret_)
    CHARACTER(LEN=*), INTENT(IN) :: fstr
    INTEGER(C_INT32_T), VALUE :: flen
    TYPE(C_PTR), INTENT(OUT) :: out_cstr
    INTEGER(C_INT32_T) :: cdd_ret_
    cdd_ret_ = fortran_serde_fstr_to_cstr_asis(TRIM(fstr) // C_NULL_CHAR, flen, out_cstr)
  END FUNCTION fortran_serde_fstr_to_cstr_asis_str
  !> @brief Fortran CHARACTER convenience wrapper for fortran_serde_bytes_to_fstr.
  !> @param[in] src Argument 1.
  !> @param[in] src_len Argument 2.
  !> @param[out] out_fstr Argument 3.
  !> @param[in] fcap Argument 4.
  !> @param[out] out_len Argument 5.
  !> @return Wrapped C call result.
  FUNCTION fortran_serde_bytes_to_fstr_str(src, src_len, out_fstr, fcap, out_len) RESULT(cdd_ret_)
    CHARACTER(LEN=*), INTENT(IN) :: src
    INTEGER(C_INT32_T), VALUE :: src_len
    CHARACTER(KIND=C_CHAR), DIMENSION(*), INTENT(OUT) :: out_fstr
    INTEGER(C_INT32_T), VALUE :: fcap
    INTEGER(C_INT32_T), INTENT(OUT) :: out_len
    INTEGER(C_INT32_T) :: cdd_ret_
    cdd_ret_ = fortran_serde_bytes_to_fstr(TRIM(src) // C_NULL_CHAR, src_len, out_fstr, fcap, out_len)
  END FUNCTION fortran_serde_bytes_to_fstr_str
  !> @brief Fortran CHARACTER convenience wrapper for fortran_serde_cstr_to_fstr.
  !> @param[in] cstr Argument 1.
  !> @param[out] out_fstr Argument 2.
  !> @param[in] fcap Argument 3.
  !> @param[out] out_len Argument 4.
  !> @return Wrapped C call result.
  FUNCTION fortran_serde_cstr_to_fstr_str(cstr, out_fstr, fcap, out_len) RESULT(cdd_ret_)
    CHARACTER(LEN=*), INTENT(IN) :: cstr
    CHARACTER(KIND=C_CHAR), DIMENSION(*), INTENT(OUT) :: out_fstr
    INTEGER(C_INT32_T), VALUE :: fcap
    INTEGER(C_INT32_T), INTENT(OUT) :: out_len
    INTEGER(C_INT32_T) :: cdd_ret_
    cdd_ret_ = fortran_serde_cstr_to_fstr(TRIM(cstr) // C_NULL_CHAR, out_fstr, fcap, out_len)
  END FUNCTION fortran_serde_cstr_to_fstr_str
  !> @brief Fortran CHARACTER convenience wrapper for fortran_serde_cstr_to_a1.
  !> @param[in] cstr Argument 1.
  !> @param[in] out_a1 Argument 2.
  !> @param[in] cap Argument 3.
  !> @param[out] out_len Argument 4.
  !> @return Wrapped C call result.
  FUNCTION fortran_serde_cstr_to_a1_str(cstr, out_a1, cap, out_len) RESULT(cdd_ret_)
    CHARACTER(LEN=*), INTENT(IN) :: cstr
    TYPE(C_PTR), VALUE :: out_a1
    INTEGER(C_INT32_T), VALUE :: cap
    INTEGER(C_INT32_T), INTENT(OUT) :: out_len
    INTEGER(C_INT32_T) :: cdd_ret_
    cdd_ret_ = fortran_serde_cstr_to_a1(TRIM(cstr) // C_NULL_CHAR, out_a1, cap, out_len)
  END FUNCTION fortran_serde_cstr_to_a1_str
  !> @brief Fortran CHARACTER convenience wrapper for fortran_serde_cstr_to_a4.
  !> @param[in] cstr Argument 1.
  !> @param[in] out_words Argument 2.
  !> @param[in] byte_cap Argument 3.
  !> @param[out] out_len Argument 4.
  !> @return Wrapped C call result.
  FUNCTION fortran_serde_cstr_to_a4_str(cstr, out_words, byte_cap, out_len) RESULT(cdd_ret_)
    CHARACTER(LEN=*), INTENT(IN) :: cstr
    TYPE(C_PTR), VALUE :: out_words
    INTEGER(C_INT32_T), VALUE :: byte_cap
    INTEGER(C_INT32_T), INTENT(OUT) :: out_len
    INTEGER(C_INT32_T) :: cdd_ret_
    cdd_ret_ = fortran_serde_cstr_to_a4(TRIM(cstr) // C_NULL_CHAR, out_words, byte_cap, out_len)
  END FUNCTION fortran_serde_cstr_to_a4_str
  !> @brief Fortran CHARACTER convenience wrapper for fortran_serde_parse_case_rule.
  !> @param[in] rule_str Argument 1.
  !> @param[in] rule_len Argument 2.
  !> @param[out] out_rule Argument 3.
  !> @return Wrapped C call result.
  FUNCTION fortran_serde_parse_case_rule_str(rule_str, rule_len, out_rule) RESULT(cdd_ret_)
    CHARACTER(LEN=*), INTENT(IN) :: rule_str
    INTEGER(C_INT32_T), VALUE :: rule_len
    INTEGER(C_INT32_T), INTENT(OUT) :: out_rule
    INTEGER(C_INT32_T) :: cdd_ret_
    cdd_ret_ = fortran_serde_parse_case_rule(TRIM(rule_str) // C_NULL_CHAR, rule_len, out_rule)
  END FUNCTION fortran_serde_parse_case_rule_str
  !> @brief Fortran CHARACTER convenience wrapper for fortran_serde_transform_case.
  !> @param[in] input Argument 1.
  !> @param[in] input_len Argument 2.
  !> @param[in] rule Argument 3.
  !> @param[out] out_fstr Argument 4.
  !> @param[in] fcap Argument 5.
  !> @param[out] out_len Argument 6.
  !> @return Wrapped C call result.
  FUNCTION fortran_serde_transform_case_str(input, input_len, rule, out_fstr, fcap, out_len) RESULT(cdd_ret_)
    CHARACTER(LEN=*), INTENT(IN) :: input
    INTEGER(C_INT32_T), VALUE :: input_len
    INTEGER(C_INT32_T), VALUE :: rule
    CHARACTER(KIND=C_CHAR), DIMENSION(*), INTENT(OUT) :: out_fstr
    INTEGER(C_INT32_T), VALUE :: fcap
    INTEGER(C_INT32_T), INTENT(OUT) :: out_len
    INTEGER(C_INT32_T) :: cdd_ret_
    cdd_ret_ = fortran_serde_transform_case(TRIM(input) // C_NULL_CHAR, input_len, rule, out_fstr, fcap, out_len)
  END FUNCTION fortran_serde_transform_case_str
  !> @brief Fortran CHARACTER convenience wrapper for fortran_serde_replace_str.
  !> @param[in] input Argument 1.
  !> @param[in] input_len Argument 2.
  !> @param[in] from_pat Argument 3.
  !> @param[in] from_len Argument 4.
  !> @param[in] to_pat Argument 5.
  !> @param[in] to_len Argument 6.
  !> @param[out] out_fstr Argument 7.
  !> @param[in] fcap Argument 8.
  !> @param[out] out_len Argument 9.
  !> @return Wrapped C call result.
  FUNCTION fortran_serde_replace_str_str(input, input_len, from_pat, from_len, to_pat, to_len, out_fstr, fcap,  &
      &out_len) RESULT(cdd_ret_)
    CHARACTER(LEN=*), INTENT(IN) :: input
    INTEGER(C_INT32_T), VALUE :: input_len
    CHARACTER(LEN=*), INTENT(IN) :: from_pat
    INTEGER(C_INT32_T), VALUE :: from_len
    CHARACTER(LEN=*), INTENT(IN) :: to_pat
    INTEGER(C_INT32_T), VALUE :: to_len
    CHARACTER(KIND=C_CHAR), DIMENSION(*), INTENT(OUT) :: out_fstr
    INTEGER(C_INT32_T), VALUE :: fcap
    INTEGER(C_INT32_T), INTENT(OUT) :: out_len
    INTEGER(C_INT32_T) :: cdd_ret_
    cdd_ret_ = fortran_serde_replace_str(TRIM(input) // C_NULL_CHAR, input_len, TRIM(from_pat) // C_NULL_CHAR,  &
      &from_len, TRIM(to_pat) // C_NULL_CHAR, to_len, out_fstr, fcap, out_len)
  END FUNCTION fortran_serde_replace_str_str
  !> @brief Fortran CHARACTER convenience wrapper for fortran_serde_json_parse_str.
  !> @param[in] json_str Argument 1.
  !> @param[in] json_len Argument 2.
  !> @param[out] out_hval Argument 3.
  !> @return Wrapped C call result.
  FUNCTION fortran_serde_json_parse_str_str(json_str, json_len, out_hval) RESULT(cdd_ret_)
    CHARACTER(LEN=*), INTENT(IN) :: json_str
    INTEGER(C_INT32_T), VALUE :: json_len
    INTEGER(C_INT32_T), INTENT(OUT) :: out_hval
    INTEGER(C_INT32_T) :: cdd_ret_
    cdd_ret_ = fortran_serde_json_parse_str(TRIM(json_str) // C_NULL_CHAR, json_len, out_hval)
  END FUNCTION fortran_serde_json_parse_str_str
  !> @brief Fortran CHARACTER convenience wrapper for fortran_serde_json_parse_buf.
  !> @param[in] buf Argument 1.
  !> @param[in] len Argument 2.
  !> @param[out] out_hval Argument 3.
  !> @return Wrapped C call result.
  FUNCTION fortran_serde_json_parse_buf_str(buf, len, out_hval) RESULT(cdd_ret_)
    CHARACTER(LEN=*), INTENT(IN) :: buf
    INTEGER(C_INT32_T), VALUE :: len
    INTEGER(C_INT32_T), INTENT(OUT) :: out_hval
    INTEGER(C_INT32_T) :: cdd_ret_
    cdd_ret_ = fortran_serde_json_parse_buf(TRIM(buf) // C_NULL_CHAR, len, out_hval)
  END FUNCTION fortran_serde_json_parse_buf_str
  !> @brief Fortran CHARACTER convenience wrapper for fortran_serde_json_parse_ex.
  !> @param[in] json_str Argument 1.
  !> @param[in] json_len Argument 2.
  !> @param[out] out_hval Argument 3.
  !> @param[out] out_err Argument 4.
  !> @return Wrapped C call result.
  FUNCTION fortran_serde_json_parse_ex_str(json_str, json_len, out_hval, out_err) RESULT(cdd_ret_)
    CHARACTER(LEN=*), INTENT(IN) :: json_str
    INTEGER(C_INT32_T), VALUE :: json_len
    INTEGER(C_INT32_T), INTENT(OUT) :: out_hval
    TYPE(fortran_serde_json_parse_err), INTENT(OUT) :: out_err
    INTEGER(C_INT32_T) :: cdd_ret_
    cdd_ret_ = fortran_serde_json_parse_ex(TRIM(json_str) // C_NULL_CHAR, json_len, out_hval, out_err)
  END FUNCTION fortran_serde_json_parse_ex_str
  !> @brief Fortran CHARACTER convenience wrapper for fortran_serde_json_parse_with_comments.
  !> @param[in] json_str Argument 1.
  !> @param[in] json_len Argument 2.
  !> @param[out] out_hval Argument 3.
  !> @return Wrapped C call result.
  FUNCTION fortran_serde_json_parse_with_comments_str(json_str, json_len, out_hval) RESULT(cdd_ret_)
    CHARACTER(LEN=*), INTENT(IN) :: json_str
    INTEGER(C_INT32_T), VALUE :: json_len
    INTEGER(C_INT32_T), INTENT(OUT) :: out_hval
    INTEGER(C_INT32_T) :: cdd_ret_
    cdd_ret_ = fortran_serde_json_parse_with_comments(TRIM(json_str) // C_NULL_CHAR, json_len, out_hval)
  END FUNCTION fortran_serde_json_parse_with_comments_str
  !> @brief Fortran CHARACTER convenience wrapper for fortran_serde_json_parse_with_opts.
  !> @param[in] json_str Argument 1.
  !> @param[in] json_len Argument 2.
  !> @param[in] opts Argument 3.
  !> @param[out] out_hval Argument 4.
  !> @return Wrapped C call result.
  FUNCTION fortran_serde_json_parse_with_opts_str(json_str, json_len, opts, out_hval) RESULT(cdd_ret_)
    CHARACTER(LEN=*), INTENT(IN) :: json_str
    INTEGER(C_INT32_T), VALUE :: json_len
    TYPE(fortran_serde_json_parse_opts), INTENT(IN) :: opts
    INTEGER(C_INT32_T), INTENT(OUT) :: out_hval
    INTEGER(C_INT32_T) :: cdd_ret_
    cdd_ret_ = fortran_serde_json_parse_with_opts(TRIM(json_str) // C_NULL_CHAR, json_len, opts, out_hval)
  END FUNCTION fortran_serde_json_parse_with_opts_str
  !> @brief Fortran CHARACTER convenience wrapper for fortran_serde_json_parse_file.
  !> @param[in] path_str Argument 1.
  !> @param[in] path_len Argument 2.
  !> @param[out] out_hval Argument 3.
  !> @return Wrapped C call result.
  FUNCTION fortran_serde_json_parse_file_str(path_str, path_len, out_hval) RESULT(cdd_ret_)
    CHARACTER(LEN=*), INTENT(IN) :: path_str
    INTEGER(C_INT32_T), VALUE :: path_len
    INTEGER(C_INT32_T), INTENT(OUT) :: out_hval
    INTEGER(C_INT32_T) :: cdd_ret_
    cdd_ret_ = fortran_serde_json_parse_file(TRIM(path_str) // C_NULL_CHAR, path_len, out_hval)
  END FUNCTION fortran_serde_json_parse_file_str
  !> @brief Fortran CHARACTER convenience wrapper for fortran_serde_json_push_feed.
  !> @param[in] hpush Argument 1.
  !> @param[in] chunk Argument 2.
  !> @param[in] chunk_len Argument 3.
  !> @return Wrapped C call result.
  FUNCTION fortran_serde_json_push_feed_str(hpush, chunk, chunk_len) RESULT(cdd_ret_)
    INTEGER(C_INT32_T), VALUE :: hpush
    CHARACTER(LEN=*), INTENT(IN) :: chunk
    INTEGER(C_INT32_T), VALUE :: chunk_len
    INTEGER(C_INT32_T) :: cdd_ret_
    cdd_ret_ = fortran_serde_json_push_feed(hpush, TRIM(chunk) // C_NULL_CHAR, chunk_len)
  END FUNCTION fortran_serde_json_push_feed_str
  !> @brief Fortran CHARACTER convenience wrapper for fortran_serde_ndjson_parse_line.
  !> @param[in] line_str Argument 1.
  !> @param[in] line_len Argument 2.
  !> @param[out] out_hval Argument 3.
  !> @return Wrapped C call result.
  FUNCTION fortran_serde_ndjson_parse_line_str(line_str, line_len, out_hval) RESULT(cdd_ret_)
    CHARACTER(LEN=*), INTENT(IN) :: line_str
    INTEGER(C_INT32_T), VALUE :: line_len
    INTEGER(C_INT32_T), INTENT(OUT) :: out_hval
    INTEGER(C_INT32_T) :: cdd_ret_
    cdd_ret_ = fortran_serde_ndjson_parse_line(TRIM(line_str) // C_NULL_CHAR, line_len, out_hval)
  END FUNCTION fortran_serde_ndjson_parse_line_str
  !> @brief Fortran CHARACTER convenience wrapper for fortran_serde_ndjson_parse_str.
  !> @param[in] ndjson_str Argument 1.
  !> @param[in] ndjson_len Argument 2.
  !> @param[out] out_harr_val Argument 3.
  !> @return Wrapped C call result.
  FUNCTION fortran_serde_ndjson_parse_str_str(ndjson_str, ndjson_len, out_harr_val) RESULT(cdd_ret_)
    CHARACTER(LEN=*), INTENT(IN) :: ndjson_str
    INTEGER(C_INT32_T), VALUE :: ndjson_len
    INTEGER(C_INT32_T), INTENT(OUT) :: out_harr_val
    INTEGER(C_INT32_T) :: cdd_ret_
    cdd_ret_ = fortran_serde_ndjson_parse_str(TRIM(ndjson_str) // C_NULL_CHAR, ndjson_len, out_harr_val)
  END FUNCTION fortran_serde_ndjson_parse_str_str
  !> @brief Fortran CHARACTER convenience wrapper for fortran_serde_json_new_str.
  !> @param[in] str Argument 1.
  !> @param[in] len Argument 2.
  !> @param[in] asis Argument 3.
  !> @param[out] out_hval Argument 4.
  !> @return Wrapped C call result.
  FUNCTION fortran_serde_json_new_str_str(str, len, asis, out_hval) RESULT(cdd_ret_)
    CHARACTER(LEN=*), INTENT(IN) :: str
    INTEGER(C_INT32_T), VALUE :: len
    INTEGER(C_INT32_T), VALUE :: asis
    INTEGER(C_INT32_T), INTENT(OUT) :: out_hval
    INTEGER(C_INT32_T) :: cdd_ret_
    cdd_ret_ = fortran_serde_json_new_str(TRIM(str) // C_NULL_CHAR, len, asis, out_hval)
  END FUNCTION fortran_serde_json_new_str_str
  !> @brief Fortran CHARACTER convenience wrapper for fortran_serde_json_obj_has.
  !> @param[in] hobj Argument 1.
  !> @param[in] key Argument 2.
  !> @param[in] key_len Argument 3.
  !> @param[in] use_dot Argument 4.
  !> @param[out] out_has Argument 5.
  !> @return Wrapped C call result.
  FUNCTION fortran_serde_json_obj_has_str(hobj, key, key_len, use_dot, out_has) RESULT(cdd_ret_)
    INTEGER(C_INT32_T), VALUE :: hobj
    CHARACTER(LEN=*), INTENT(IN) :: key
    INTEGER(C_INT32_T), VALUE :: key_len
    INTEGER(C_INT32_T), VALUE :: use_dot
    INTEGER(C_INT32_T), INTENT(OUT) :: out_has
    INTEGER(C_INT32_T) :: cdd_ret_
    cdd_ret_ = fortran_serde_json_obj_has(hobj, TRIM(key) // C_NULL_CHAR, key_len, use_dot, out_has)
  END FUNCTION fortran_serde_json_obj_has_str
  !> @brief Fortran CHARACTER convenience wrapper for fortran_serde_json_obj_get_val.
  !> @param[in] hobj Argument 1.
  !> @param[in] key Argument 2.
  !> @param[in] key_len Argument 3.
  !> @param[in] use_dot Argument 4.
  !> @param[out] out_child_hval Argument 5.
  !> @return Wrapped C call result.
  FUNCTION fortran_serde_json_obj_get_val_str(hobj, key, key_len, use_dot, out_child_hval) RESULT(cdd_ret_)
    INTEGER(C_INT32_T), VALUE :: hobj
    CHARACTER(LEN=*), INTENT(IN) :: key
    INTEGER(C_INT32_T), VALUE :: key_len
    INTEGER(C_INT32_T), VALUE :: use_dot
    INTEGER(C_INT32_T), INTENT(OUT) :: out_child_hval
    INTEGER(C_INT32_T) :: cdd_ret_
    cdd_ret_ = fortran_serde_json_obj_get_val(hobj, TRIM(key) // C_NULL_CHAR, key_len, use_dot, out_child_hval)
  END FUNCTION fortran_serde_json_obj_get_val_str
  !> @brief Fortran CHARACTER convenience wrapper for fortran_serde_json_obj_set_val.
  !> @param[in] hobj Argument 1.
  !> @param[in] key Argument 2.
  !> @param[in] key_len Argument 3.
  !> @param[in] use_dot Argument 4.
  !> @param[in] hval Argument 5.
  !> @return Wrapped C call result.
  FUNCTION fortran_serde_json_obj_set_val_str(hobj, key, key_len, use_dot, hval) RESULT(cdd_ret_)
    INTEGER(C_INT32_T), VALUE :: hobj
    CHARACTER(LEN=*), INTENT(IN) :: key
    INTEGER(C_INT32_T), VALUE :: key_len
    INTEGER(C_INT32_T), VALUE :: use_dot
    INTEGER(C_INT32_T), VALUE :: hval
    INTEGER(C_INT32_T) :: cdd_ret_
    cdd_ret_ = fortran_serde_json_obj_set_val(hobj, TRIM(key) // C_NULL_CHAR, key_len, use_dot, hval)
  END FUNCTION fortran_serde_json_obj_set_val_str
  !> @brief Fortran CHARACTER convenience wrapper for fortran_serde_json_obj_set_i64.
  !> @param[in] hobj Argument 1.
  !> @param[in] key Argument 2.
  !> @param[in] key_len Argument 3.
  !> @param[in] use_dot Argument 4.
  !> @param[in] val Argument 5.
  !> @return Wrapped C call result.
  FUNCTION fortran_serde_json_obj_set_i64_str(hobj, key, key_len, use_dot, val) RESULT(cdd_ret_)
    INTEGER(C_INT32_T), VALUE :: hobj
    CHARACTER(LEN=*), INTENT(IN) :: key
    INTEGER(C_INT32_T), VALUE :: key_len
    INTEGER(C_INT32_T), VALUE :: use_dot
    INTEGER(C_INT64_T), VALUE :: val
    INTEGER(C_INT32_T) :: cdd_ret_
    cdd_ret_ = fortran_serde_json_obj_set_i64(hobj, TRIM(key) // C_NULL_CHAR, key_len, use_dot, val)
  END FUNCTION fortran_serde_json_obj_set_i64_str
  !> @brief Fortran CHARACTER convenience wrapper for fortran_serde_json_obj_set_f64.
  !> @param[in] hobj Argument 1.
  !> @param[in] key Argument 2.
  !> @param[in] key_len Argument 3.
  !> @param[in] use_dot Argument 4.
  !> @param[in] val Argument 5.
  !> @return Wrapped C call result.
  FUNCTION fortran_serde_json_obj_set_f64_str(hobj, key, key_len, use_dot, val) RESULT(cdd_ret_)
    INTEGER(C_INT32_T), VALUE :: hobj
    CHARACTER(LEN=*), INTENT(IN) :: key
    INTEGER(C_INT32_T), VALUE :: key_len
    INTEGER(C_INT32_T), VALUE :: use_dot
    REAL(C_DOUBLE), VALUE :: val
    INTEGER(C_INT32_T) :: cdd_ret_
    cdd_ret_ = fortran_serde_json_obj_set_f64(hobj, TRIM(key) // C_NULL_CHAR, key_len, use_dot, val)
  END FUNCTION fortran_serde_json_obj_set_f64_str
  !> @brief Fortran CHARACTER convenience wrapper for fortran_serde_json_obj_set_str.
  !> @param[in] hobj Argument 1.
  !> @param[in] key Argument 2.
  !> @param[in] key_len Argument 3.
  !> @param[in] use_dot Argument 4.
  !> @param[in] val_str Argument 5.
  !> @param[in] val_len Argument 6.
  !> @return Wrapped C call result.
  FUNCTION fortran_serde_json_obj_set_str_str(hobj, key, key_len, use_dot, val_str, val_len) RESULT(cdd_ret_)
    INTEGER(C_INT32_T), VALUE :: hobj
    CHARACTER(LEN=*), INTENT(IN) :: key
    INTEGER(C_INT32_T), VALUE :: key_len
    INTEGER(C_INT32_T), VALUE :: use_dot
    CHARACTER(LEN=*), INTENT(IN) :: val_str
    INTEGER(C_INT32_T), VALUE :: val_len
    INTEGER(C_INT32_T) :: cdd_ret_
    cdd_ret_ = fortran_serde_json_obj_set_str(hobj, TRIM(key) // C_NULL_CHAR, key_len, use_dot, TRIM(val_str) //  &
      &C_NULL_CHAR, val_len)
  END FUNCTION fortran_serde_json_obj_set_str_str
  !> @brief Fortran CHARACTER convenience wrapper for fortran_serde_json_obj_remove.
  !> @param[in] hobj Argument 1.
  !> @param[in] key Argument 2.
  !> @param[in] key_len Argument 3.
  !> @param[in] use_dot Argument 4.
  !> @param[in] clear_all Argument 5.
  !> @return Wrapped C call result.
  FUNCTION fortran_serde_json_obj_remove_str(hobj, key, key_len, use_dot, clear_all) RESULT(cdd_ret_)
    INTEGER(C_INT32_T), VALUE :: hobj
    CHARACTER(LEN=*), INTENT(IN) :: key
    INTEGER(C_INT32_T), VALUE :: key_len
    INTEGER(C_INT32_T), VALUE :: use_dot
    INTEGER(C_INT32_T), VALUE :: clear_all
    INTEGER(C_INT32_T) :: cdd_ret_
    cdd_ret_ = fortran_serde_json_obj_remove(hobj, TRIM(key) // C_NULL_CHAR, key_len, use_dot, clear_all)
  END FUNCTION fortran_serde_json_obj_remove_str
  !> @brief Fortran CHARACTER convenience wrapper for fortran_serde_json_serialize_file.
  !> @param[in] hval Argument 1.
  !> @param[in] path_str Argument 2.
  !> @param[in] path_len Argument 3.
  !> @param[in] pretty Argument 4.
  !> @return Wrapped C call result.
  FUNCTION fortran_serde_json_serialize_file_str(hval, path_str, path_len, pretty) RESULT(cdd_ret_)
    INTEGER(C_INT32_T), VALUE :: hval
    CHARACTER(LEN=*), INTENT(IN) :: path_str
    INTEGER(C_INT32_T), VALUE :: path_len
    INTEGER(C_INT32_T), VALUE :: pretty
    INTEGER(C_INT32_T) :: cdd_ret_
    cdd_ret_ = fortran_serde_json_serialize_file(hval, TRIM(path_str) // C_NULL_CHAR, path_len, pretty)
  END FUNCTION fortran_serde_json_serialize_file_str
  !> @brief Fortran CHARACTER convenience wrapper for fortran_serde_json_pointer_codec.
  !> @param[in] token_str Argument 1.
  !> @param[in] token_len Argument 2.
  !> @param[in] unescape Argument 3.
  !> @param[out] out_fstr Argument 4.
  !> @param[in] fcap Argument 5.
  !> @param[out] out_len Argument 6.
  !> @return Wrapped C call result.
  FUNCTION fortran_serde_json_pointer_codec_str(token_str, token_len, unescape, out_fstr, fcap, out_len) RESULT( &
      &cdd_ret_)
    CHARACTER(LEN=*), INTENT(IN) :: token_str
    INTEGER(C_INT32_T), VALUE :: token_len
    INTEGER(C_INT32_T), VALUE :: unescape
    CHARACTER(KIND=C_CHAR), DIMENSION(*), INTENT(OUT) :: out_fstr
    INTEGER(C_INT32_T), VALUE :: fcap
    INTEGER(C_INT32_T), INTENT(OUT) :: out_len
    INTEGER(C_INT32_T) :: cdd_ret_
    cdd_ret_ = fortran_serde_json_pointer_codec(TRIM(token_str) // C_NULL_CHAR, token_len, unescape, out_fstr, fcap,  &
      &out_len)
  END FUNCTION fortran_serde_json_pointer_codec_str
  !> @brief Fortran CHARACTER convenience wrapper for fortran_serde_json_pointer_get.
  !> @param[in] hroot Argument 1.
  !> @param[in] ptr_str Argument 2.
  !> @param[in] ptr_len Argument 3.
  !> @param[out] out_hval Argument 4.
  !> @return Wrapped C call result.
  FUNCTION fortran_serde_json_pointer_get_str(hroot, ptr_str, ptr_len, out_hval) RESULT(cdd_ret_)
    INTEGER(C_INT32_T), VALUE :: hroot
    CHARACTER(LEN=*), INTENT(IN) :: ptr_str
    INTEGER(C_INT32_T), VALUE :: ptr_len
    INTEGER(C_INT32_T), INTENT(OUT) :: out_hval
    INTEGER(C_INT32_T) :: cdd_ret_
    cdd_ret_ = fortran_serde_json_pointer_get(hroot, TRIM(ptr_str) // C_NULL_CHAR, ptr_len, out_hval)
  END FUNCTION fortran_serde_json_pointer_get_str
  !> @brief Fortran CHARACTER convenience wrapper for fortran_serde_json_pointer_mutate.
  !> @param[in] hroot Argument 1.
  !> @param[in] ptr_str Argument 2.
  !> @param[in] ptr_len Argument 3.
  !> @param[in] remove_mode Argument 4.
  !> @param[in] hval Argument 5.
  !> @return Wrapped C call result.
  FUNCTION fortran_serde_json_pointer_mutate_str(hroot, ptr_str, ptr_len, remove_mode, hval) RESULT(cdd_ret_)
    INTEGER(C_INT32_T), VALUE :: hroot
    CHARACTER(LEN=*), INTENT(IN) :: ptr_str
    INTEGER(C_INT32_T), VALUE :: ptr_len
    INTEGER(C_INT32_T), VALUE :: remove_mode
    INTEGER(C_INT32_T), VALUE :: hval
    INTEGER(C_INT32_T) :: cdd_ret_
    cdd_ret_ = fortran_serde_json_pointer_mutate(hroot, TRIM(ptr_str) // C_NULL_CHAR, ptr_len, remove_mode, hval)
  END FUNCTION fortran_serde_json_pointer_mutate_str
  !> @brief Fortran CHARACTER convenience wrapper for fortran_serde_jsonpath_eval.
  !> @param[in] hroot Argument 1.
  !> @param[in] path_str Argument 2.
  !> @param[in] path_len Argument 3.
  !> @param[in] query_all Argument 4.
  !> @param[out] out_hval Argument 5.
  !> @return Wrapped C call result.
  FUNCTION fortran_serde_jsonpath_eval_str(hroot, path_str, path_len, query_all, out_hval) RESULT(cdd_ret_)
    INTEGER(C_INT32_T), VALUE :: hroot
    CHARACTER(LEN=*), INTENT(IN) :: path_str
    INTEGER(C_INT32_T), VALUE :: path_len
    INTEGER(C_INT32_T), VALUE :: query_all
    INTEGER(C_INT32_T), INTENT(OUT) :: out_hval
    INTEGER(C_INT32_T) :: cdd_ret_
    cdd_ret_ = fortran_serde_jsonpath_eval(hroot, TRIM(path_str) // C_NULL_CHAR, path_len, query_all, out_hval)
  END FUNCTION fortran_serde_jsonpath_eval_str
  !> @brief Fortran CHARACTER convenience wrapper for fortran_serde_enum_create.
  !> @param[in] name Argument 1.
  !> @param[in] name_len Argument 2.
  !> @param[in] rename_all_rule Argument 3.
  !> @param[in] case_insensitive Argument 4.
  !> @param[out] out_henum Argument 5.
  !> @return Wrapped C call result.
  FUNCTION fortran_serde_enum_create_str(name, name_len, rename_all_rule, case_insensitive, out_henum) RESULT(cdd_ret_)
    CHARACTER(LEN=*), INTENT(IN) :: name
    INTEGER(C_INT32_T), VALUE :: name_len
    INTEGER(C_INT32_T), VALUE :: rename_all_rule
    INTEGER(C_INT32_T), VALUE :: case_insensitive
    INTEGER(C_INT32_T), INTENT(OUT) :: out_henum
    INTEGER(C_INT32_T) :: cdd_ret_
    cdd_ret_ = fortran_serde_enum_create(TRIM(name) // C_NULL_CHAR, name_len, rename_all_rule, case_insensitive,  &
      &out_henum)
  END FUNCTION fortran_serde_enum_create_str
  !> @brief Fortran CHARACTER convenience wrapper for fortran_serde_enum_add_variant.
  !> @param[in] henum Argument 1.
  !> @param[in] ident Argument 2.
  !> @param[in] ident_len Argument 3.
  !> @param[in] int_val Argument 4.
  !> @param[in] explicit_wire Argument 5.
  !> @param[in] wire_len Argument 6.
  !> @param[in] skip_flag Argument 7.
  !> @param[out] out_variant_idx Argument 8.
  !> @return Wrapped C call result.
  FUNCTION fortran_serde_enum_add_variant_str(henum, ident, ident_len, int_val, explicit_wire, wire_len, skip_flag,  &
      &out_variant_idx) RESULT(cdd_ret_)
    INTEGER(C_INT32_T), VALUE :: henum
    CHARACTER(LEN=*), INTENT(IN) :: ident
    INTEGER(C_INT32_T), VALUE :: ident_len
    INTEGER(C_INT32_T), VALUE :: int_val
    CHARACTER(LEN=*), INTENT(IN) :: explicit_wire
    INTEGER(C_INT32_T), VALUE :: wire_len
    INTEGER(C_INT32_T), VALUE :: skip_flag
    INTEGER(C_INT32_T), INTENT(OUT) :: out_variant_idx
    INTEGER(C_INT32_T) :: cdd_ret_
    cdd_ret_ = fortran_serde_enum_add_variant(henum, TRIM(ident) // C_NULL_CHAR, ident_len, int_val, TRIM( &
      &explicit_wire) // C_NULL_CHAR, wire_len, skip_flag, out_variant_idx)
  END FUNCTION fortran_serde_enum_add_variant_str
  !> @brief Fortran CHARACTER convenience wrapper for fortran_serde_enum_add_alias.
  !> @param[in] henum Argument 1.
  !> @param[in] variant_idx Argument 2.
  !> @param[in] alias_str Argument 3.
  !> @param[in] alias_len Argument 4.
  !> @return Wrapped C call result.
  FUNCTION fortran_serde_enum_add_alias_str(henum, variant_idx, alias_str, alias_len) RESULT(cdd_ret_)
    INTEGER(C_INT32_T), VALUE :: henum
    INTEGER(C_INT32_T), VALUE :: variant_idx
    CHARACTER(LEN=*), INTENT(IN) :: alias_str
    INTEGER(C_INT32_T), VALUE :: alias_len
    INTEGER(C_INT32_T) :: cdd_ret_
    cdd_ret_ = fortran_serde_enum_add_alias(henum, variant_idx, TRIM(alias_str) // C_NULL_CHAR, alias_len)
  END FUNCTION fortran_serde_enum_add_alias_str
  !> @brief Fortran CHARACTER convenience wrapper for fortran_serde_enum_find_by_name.
  !> @param[in] name Argument 1.
  !> @param[in] name_len Argument 2.
  !> @param[out] out_henum Argument 3.
  !> @return Wrapped C call result.
  FUNCTION fortran_serde_enum_find_by_name_str(name, name_len, out_henum) RESULT(cdd_ret_)
    CHARACTER(LEN=*), INTENT(IN) :: name
    INTEGER(C_INT32_T), VALUE :: name_len
    INTEGER(C_INT32_T), INTENT(OUT) :: out_henum
    INTEGER(C_INT32_T) :: cdd_ret_
    cdd_ret_ = fortran_serde_enum_find_by_name(TRIM(name) // C_NULL_CHAR, name_len, out_henum)
  END FUNCTION fortran_serde_enum_find_by_name_str
  !> @brief Fortran CHARACTER convenience wrapper for fortran_serde_enum_from_str.
  !> @param[in] henum Argument 1.
  !> @param[in] str Argument 2.
  !> @param[in] str_len Argument 3.
  !> @param[out] out_int_val Argument 4.
  !> @return Wrapped C call result.
  FUNCTION fortran_serde_enum_from_str_str(henum, str, str_len, out_int_val) RESULT(cdd_ret_)
    INTEGER(C_INT32_T), VALUE :: henum
    CHARACTER(LEN=*), INTENT(IN) :: str
    INTEGER(C_INT32_T), VALUE :: str_len
    INTEGER(C_INT32_T), INTENT(OUT) :: out_int_val
    INTEGER(C_INT32_T) :: cdd_ret_
    cdd_ret_ = fortran_serde_enum_from_str(henum, TRIM(str) // C_NULL_CHAR, str_len, out_int_val)
  END FUNCTION fortran_serde_enum_from_str_str
  !> @brief Fortran CHARACTER convenience wrapper for fortran_serde_enum_vec_from_str_arr.
  !> @param[in] henum Argument 1.
  !> @param[in] str_arr Argument 2.
  !> @param[in] elem_stride Argument 3.
  !> @param[in] count Argument 4.
  !> @param[in] out_int_vals Argument 5.
  !> @return Wrapped C call result.
  FUNCTION fortran_serde_enum_vec_from_str_arr_str(henum, str_arr, elem_stride, count, out_int_vals) RESULT(cdd_ret_)
    INTEGER(C_INT32_T), VALUE :: henum
    CHARACTER(LEN=*), INTENT(IN) :: str_arr
    INTEGER(C_INT32_T), VALUE :: elem_stride
    INTEGER(C_INT32_T), VALUE :: count
    TYPE(C_PTR), VALUE :: out_int_vals
    INTEGER(C_INT32_T) :: cdd_ret_
    cdd_ret_ = fortran_serde_enum_vec_from_str_arr(henum, TRIM(str_arr) // C_NULL_CHAR, elem_stride, count,  &
      &out_int_vals)
  END FUNCTION fortran_serde_enum_vec_from_str_arr_str
  !> @brief Fortran CHARACTER convenience wrapper for fortran_serde_struct_create.
  !> @param[in] name Argument 1.
  !> @param[in] name_len Argument 2.
  !> @param[in] byte_size Argument 3.
  !> @param[in] rename_all Argument 4.
  !> @param[in] deny_unknown Argument 5.
  !> @param[out] out_hmeta Argument 6.
  !> @return Wrapped C call result.
  FUNCTION fortran_serde_struct_create_str(name, name_len, byte_size, rename_all, deny_unknown, out_hmeta) RESULT( &
      &cdd_ret_)
    CHARACTER(LEN=*), INTENT(IN) :: name
    INTEGER(C_INT32_T), VALUE :: name_len
    INTEGER(C_INT32_T), VALUE :: byte_size
    INTEGER(C_INT32_T), VALUE :: rename_all
    INTEGER(C_INT32_T), VALUE :: deny_unknown
    INTEGER(C_INT32_T), INTENT(OUT) :: out_hmeta
    INTEGER(C_INT32_T) :: cdd_ret_
    cdd_ret_ = fortran_serde_struct_create(TRIM(name) // C_NULL_CHAR, name_len, byte_size, rename_all, deny_unknown,  &
      &out_hmeta)
  END FUNCTION fortran_serde_struct_create_str
  !> @brief Fortran CHARACTER convenience wrapper for fortran_serde_struct_set_container_opts.
  !> @param[in] hmeta Argument 1.
  !> @param[in] rename_all_ser Argument 2.
  !> @param[in] rename_all_de Argument 3.
  !> @param[in] prefix Argument 4.
  !> @param[in] prefix_len Argument 5.
  !> @param[in] suffix Argument 6.
  !> @param[in] suffix_len Argument 7.
  !> @param[in] tag_field Argument 8.
  !> @param[in] tag_len Argument 9.
  !> @return Wrapped C call result.
  FUNCTION fortran_serde_struct_set_container_opts_str(hmeta, rename_all_ser, rename_all_de, prefix, prefix_len,  &
      &suffix, suffix_len, tag_field, tag_len) RESULT(cdd_ret_)
    INTEGER(C_INT32_T), VALUE :: hmeta
    INTEGER(C_INT32_T), VALUE :: rename_all_ser
    INTEGER(C_INT32_T), VALUE :: rename_all_de
    CHARACTER(LEN=*), INTENT(IN) :: prefix
    INTEGER(C_INT32_T), VALUE :: prefix_len
    CHARACTER(LEN=*), INTENT(IN) :: suffix
    INTEGER(C_INT32_T), VALUE :: suffix_len
    CHARACTER(LEN=*), INTENT(IN) :: tag_field
    INTEGER(C_INT32_T), VALUE :: tag_len
    INTEGER(C_INT32_T) :: cdd_ret_
    cdd_ret_ = fortran_serde_struct_set_container_opts(hmeta, rename_all_ser, rename_all_de, TRIM(prefix) //  &
      &C_NULL_CHAR, prefix_len, TRIM(suffix) // C_NULL_CHAR, suffix_len, TRIM(tag_field) // C_NULL_CHAR, tag_len)
  END FUNCTION fortran_serde_struct_set_container_opts_str
  !> @brief Fortran CHARACTER convenience wrapper for fortran_serde_struct_add_field.
  !> @param[in] hmeta Argument 1.
  !> @param[in] name Argument 2.
  !> @param[in] name_len Argument 3.
  !> @param[in] kind Argument 4.
  !> @param[in] byte_offset Argument 5.
  !> @param[in] byte_size Argument 6.
  !> @param[in] required Argument 7.
  !> @param[out] out_field_idx Argument 8.
  !> @return Wrapped C call result.
  FUNCTION fortran_serde_struct_add_field_str(hmeta, name, name_len, kind, byte_offset, byte_size, required,  &
      &out_field_idx) RESULT(cdd_ret_)
    INTEGER(C_INT32_T), VALUE :: hmeta
    CHARACTER(LEN=*), INTENT(IN) :: name
    INTEGER(C_INT32_T), VALUE :: name_len
    INTEGER(C_INT32_T), VALUE :: kind
    INTEGER(C_INT32_T), VALUE :: byte_offset
    INTEGER(C_INT32_T), VALUE :: byte_size
    INTEGER(C_INT32_T), VALUE :: required
    INTEGER(C_INT32_T), INTENT(OUT) :: out_field_idx
    INTEGER(C_INT32_T) :: cdd_ret_
    cdd_ret_ = fortran_serde_struct_add_field(hmeta, TRIM(name) // C_NULL_CHAR, name_len, kind, byte_offset,  &
      &byte_size, required, out_field_idx)
  END FUNCTION fortran_serde_struct_add_field_str
  !> @brief Fortran CHARACTER convenience wrapper for fortran_serde_struct_field_set_serde.
  !> @param[in] hmeta Argument 1.
  !> @param[in] field_idx Argument 2.
  !> @param[in] ser_rename Argument 3.
  !> @param[in] ser_len Argument 4.
  !> @param[in] de_rename Argument 5.
  !> @param[in] de_len Argument 6.
  !> @param[in] skip_ser Argument 7.
  !> @param[in] skip_de Argument 8.
  !> @param[in] skip_if Argument 9.
  !> @param[in] flatten Argument 10.
  !> @param[in] is_nullable Argument 11.
  !> @param[in] null_flag_offset Argument 12.
  !> @param[in] default_json Argument 13.
  !> @param[in] def_len Argument 14.
  !> @return Wrapped C call result.
  FUNCTION fortran_serde_struct_field_set_serde_str(hmeta, field_idx, ser_rename, ser_len, de_rename, de_len,  &
      &skip_ser, skip_de, skip_if, flatten, is_nullable, null_flag_offset, default_json, def_len) RESULT(cdd_ret_)
    INTEGER(C_INT32_T), VALUE :: hmeta
    INTEGER(C_INT32_T), VALUE :: field_idx
    CHARACTER(LEN=*), INTENT(IN) :: ser_rename
    INTEGER(C_INT32_T), VALUE :: ser_len
    CHARACTER(LEN=*), INTENT(IN) :: de_rename
    INTEGER(C_INT32_T), VALUE :: de_len
    INTEGER(C_INT32_T), VALUE :: skip_ser
    INTEGER(C_INT32_T), VALUE :: skip_de
    INTEGER(C_INT32_T), VALUE :: skip_if
    INTEGER(C_INT32_T), VALUE :: flatten
    INTEGER(C_INT32_T), VALUE :: is_nullable
    INTEGER(C_INT32_T), VALUE :: null_flag_offset
    CHARACTER(LEN=*), INTENT(IN) :: default_json
    INTEGER(C_INT32_T), VALUE :: def_len
    INTEGER(C_INT32_T) :: cdd_ret_
    cdd_ret_ = fortran_serde_struct_field_set_serde(hmeta, field_idx, TRIM(ser_rename) // C_NULL_CHAR, ser_len, TRIM( &
      &de_rename) // C_NULL_CHAR, de_len, skip_ser, skip_de, skip_if, flatten, is_nullable, null_flag_offset, TRIM( &
      &default_json) // C_NULL_CHAR, def_len)
  END FUNCTION fortran_serde_struct_field_set_serde_str
  !> @brief Fortran CHARACTER convenience wrapper for fortran_serde_struct_field_add_alias.
  !> @param[in] hmeta Argument 1.
  !> @param[in] field_idx Argument 2.
  !> @param[in] alias_str Argument 3.
  !> @param[in] alias_len Argument 4.
  !> @return Wrapped C call result.
  FUNCTION fortran_serde_struct_field_add_alias_str(hmeta, field_idx, alias_str, alias_len) RESULT(cdd_ret_)
    INTEGER(C_INT32_T), VALUE :: hmeta
    INTEGER(C_INT32_T), VALUE :: field_idx
    CHARACTER(LEN=*), INTENT(IN) :: alias_str
    INTEGER(C_INT32_T), VALUE :: alias_len
    INTEGER(C_INT32_T) :: cdd_ret_
    cdd_ret_ = fortran_serde_struct_field_add_alias(hmeta, field_idx, TRIM(alias_str) // C_NULL_CHAR, alias_len)
  END FUNCTION fortran_serde_struct_field_add_alias_str
  !> @brief Fortran CHARACTER convenience wrapper for fortran_serde_struct_field_set_constraints.
  !> @param[in] hmeta Argument 1.
  !> @param[in] field_idx Argument 2.
  !> @param[in] has_min Argument 3.
  !> @param[in] min_val Argument 4.
  !> @param[in] excl_min Argument 5.
  !> @param[in] has_max Argument 6.
  !> @param[in] max_val Argument 7.
  !> @param[in] excl_max Argument 8.
  !> @param[in] has_min_len Argument 9.
  !> @param[in] min_len Argument 10.
  !> @param[in] has_max_len Argument 11.
  !> @param[in] max_len Argument 12.
  !> @param[in] unique_items Argument 13.
  !> @param[in] pattern Argument 14.
  !> @param[in] pat_len Argument 15.
  !> @return Wrapped C call result.
  FUNCTION fortran_serde_struct_field_set_constraints_str(hmeta, field_idx, has_min, min_val, excl_min, has_max,  &
      &max_val, excl_max, has_min_len, min_len, has_max_len, max_len, unique_items, pattern, pat_len) RESULT(cdd_ret_)
    INTEGER(C_INT32_T), VALUE :: hmeta
    INTEGER(C_INT32_T), VALUE :: field_idx
    INTEGER(C_INT32_T), VALUE :: has_min
    REAL(C_DOUBLE), VALUE :: min_val
    INTEGER(C_INT32_T), VALUE :: excl_min
    INTEGER(C_INT32_T), VALUE :: has_max
    REAL(C_DOUBLE), VALUE :: max_val
    INTEGER(C_INT32_T), VALUE :: excl_max
    INTEGER(C_INT32_T), VALUE :: has_min_len
    INTEGER(C_INT32_T), VALUE :: min_len
    INTEGER(C_INT32_T), VALUE :: has_max_len
    INTEGER(C_INT32_T), VALUE :: max_len
    INTEGER(C_INT32_T), VALUE :: unique_items
    CHARACTER(LEN=*), INTENT(IN) :: pattern
    INTEGER(C_INT32_T), VALUE :: pat_len
    INTEGER(C_INT32_T) :: cdd_ret_
    cdd_ret_ = fortran_serde_struct_field_set_constraints(hmeta, field_idx, has_min, min_val, excl_min, has_max,  &
      &max_val, excl_max, has_min_len, min_len, has_max_len, max_len, unique_items, TRIM(pattern) // C_NULL_CHAR,  &
      &pat_len)
  END FUNCTION fortran_serde_struct_field_set_constraints_str
  !> @brief Fortran CHARACTER convenience wrapper for fortran_serde_struct_field_set_sql.
  !> @param[in] hmeta Argument 1.
  !> @param[in] field_idx Argument 2.
  !> @param[in] is_pk Argument 3.
  !> @param[in] is_unique Argument 4.
  !> @param[in] fk_table Argument 5.
  !> @param[in] fk_tbl_len Argument 6.
  !> @param[in] fk_col Argument 7.
  !> @param[in] fk_col_len Argument 8.
  !> @return Wrapped C call result.
  FUNCTION fortran_serde_struct_field_set_sql_str(hmeta, field_idx, is_pk, is_unique, fk_table, fk_tbl_len, fk_col,  &
      &fk_col_len) RESULT(cdd_ret_)
    INTEGER(C_INT32_T), VALUE :: hmeta
    INTEGER(C_INT32_T), VALUE :: field_idx
    INTEGER(C_INT32_T), VALUE :: is_pk
    INTEGER(C_INT32_T), VALUE :: is_unique
    CHARACTER(LEN=*), INTENT(IN) :: fk_table
    INTEGER(C_INT32_T), VALUE :: fk_tbl_len
    CHARACTER(LEN=*), INTENT(IN) :: fk_col
    INTEGER(C_INT32_T), VALUE :: fk_col_len
    INTEGER(C_INT32_T) :: cdd_ret_
    cdd_ret_ = fortran_serde_struct_field_set_sql(hmeta, field_idx, is_pk, is_unique, TRIM(fk_table) // C_NULL_CHAR,  &
      &fk_tbl_len, TRIM(fk_col) // C_NULL_CHAR, fk_col_len)
  END FUNCTION fortran_serde_struct_field_set_sql_str
  !> @brief Fortran CHARACTER convenience wrapper for fortran_serde_struct_find_by_name.
  !> @param[in] name Argument 1.
  !> @param[in] name_len Argument 2.
  !> @param[out] out_hmeta Argument 3.
  !> @return Wrapped C call result.
  FUNCTION fortran_serde_struct_find_by_name_str(name, name_len, out_hmeta) RESULT(cdd_ret_)
    CHARACTER(LEN=*), INTENT(IN) :: name
    INTEGER(C_INT32_T), VALUE :: name_len
    INTEGER(C_INT32_T), INTENT(OUT) :: out_hmeta
    INTEGER(C_INT32_T) :: cdd_ret_
    cdd_ret_ = fortran_serde_struct_find_by_name(TRIM(name) // C_NULL_CHAR, name_len, out_hmeta)
  END FUNCTION fortran_serde_struct_find_by_name_str
  !> @brief Fortran CHARACTER convenience wrapper for fortran_serde_struct_from_json_str.
  !> @param[in] hmeta Argument 1.
  !> @param[in] json_str Argument 2.
  !> @param[in] json_len Argument 3.
  !> @param[inout] out_base Argument 4.
  !> @param[in] hrec Argument 5.
  !> @return Wrapped C call result.
  FUNCTION fortran_serde_struct_from_json_str_str(hmeta, json_str, json_len, out_base, hrec) RESULT(cdd_ret_)
    INTEGER(C_INT32_T), VALUE :: hmeta
    CHARACTER(LEN=*), INTENT(IN) :: json_str
    INTEGER(C_INT32_T), VALUE :: json_len
    TYPE(C_PTR), VALUE :: out_base
    INTEGER(C_INT32_T), VALUE :: hrec
    INTEGER(C_INT32_T) :: cdd_ret_
    cdd_ret_ = fortran_serde_struct_from_json_str(hmeta, TRIM(json_str) // C_NULL_CHAR, json_len, out_base, hrec)
  END FUNCTION fortran_serde_struct_from_json_str_str
  !> @brief Fortran CHARACTER convenience wrapper for fortran_serde_struct_from_form_urlencoded.
  !> @param[in] hmeta Argument 1.
  !> @param[in] form_str Argument 2.
  !> @param[in] form_len Argument 3.
  !> @param[inout] out_base Argument 4.
  !> @param[in] hrec Argument 5.
  !> @return Wrapped C call result.
  FUNCTION fortran_serde_struct_from_form_urlencoded_str(hmeta, form_str, form_len, out_base, hrec) RESULT(cdd_ret_)
    INTEGER(C_INT32_T), VALUE :: hmeta
    CHARACTER(LEN=*), INTENT(IN) :: form_str
    INTEGER(C_INT32_T), VALUE :: form_len
    TYPE(C_PTR), VALUE :: out_base
    INTEGER(C_INT32_T), VALUE :: hrec
    INTEGER(C_INT32_T) :: cdd_ret_
    cdd_ret_ = fortran_serde_struct_from_form_urlencoded(hmeta, TRIM(form_str) // C_NULL_CHAR, form_len, out_base, hrec)
  END FUNCTION fortran_serde_struct_from_form_urlencoded_str
  !> @brief Fortran CHARACTER convenience wrapper for fortran_serde_abstract_kv.
  !> @param[in] habst Argument 1.
  !> @param[in] is_set Argument 2.
  !> @param[in] key Argument 3.
  !> @param[in] key_len Argument 4.
  !> @param[inout] io_vtype Argument 5.
  !> @param[inout] io_i64 Argument 6.
  !> @param[inout] io_f64 Argument 7.
  !> @param[inout] io_str Argument 8.
  !> @param[in] str_cap_or_len Argument 9.
  !> @param[out] out_str_len Argument 10.
  !> @return Wrapped C call result.
  FUNCTION fortran_serde_abstract_kv_str(habst, is_set, key, key_len, io_vtype, io_i64, io_f64, io_str,  &
      &str_cap_or_len, out_str_len) RESULT(cdd_ret_)
    INTEGER(C_INT32_T), VALUE :: habst
    INTEGER(C_INT32_T), VALUE :: is_set
    CHARACTER(LEN=*), INTENT(IN) :: key
    INTEGER(C_INT32_T), VALUE :: key_len
    INTEGER(C_INT32_T), INTENT(INOUT) :: io_vtype
    INTEGER(C_INT64_T), INTENT(INOUT) :: io_i64
    REAL(C_DOUBLE), INTENT(INOUT) :: io_f64
    CHARACTER(KIND=C_CHAR), DIMENSION(*), INTENT(INOUT) :: io_str
    INTEGER(C_INT32_T), VALUE :: str_cap_or_len
    INTEGER(C_INT32_T), INTENT(OUT) :: out_str_len
    INTEGER(C_INT32_T) :: cdd_ret_
    cdd_ret_ = fortran_serde_abstract_kv(habst, is_set, TRIM(key) // C_NULL_CHAR, key_len, io_vtype, io_i64, io_f64,  &
      &io_str, str_cap_or_len, out_str_len)
  END FUNCTION fortran_serde_abstract_kv_str
  !> @brief Fortran CHARACTER convenience wrapper for fortran_serde_sql_db_open.
  !> @param[in] url Argument 1.
  !> @param[in] url_len Argument 2.
  !> @param[out] out_db_ptr Argument 3.
  !> @return Wrapped C call result.
  FUNCTION fortran_serde_sql_db_open_str(url, url_len, out_db_ptr) RESULT(cdd_ret_)
    CHARACTER(LEN=*), INTENT(IN) :: url
    INTEGER(C_INT32_T), VALUE :: url_len
    TYPE(C_PTR), INTENT(OUT) :: out_db_ptr
    INTEGER(C_INT32_T) :: cdd_ret_
    cdd_ret_ = fortran_serde_sql_db_open(TRIM(url) // C_NULL_CHAR, url_len, out_db_ptr)
  END FUNCTION fortran_serde_sql_db_open_str
  !> @brief Fortran CHARACTER convenience wrapper for fortran_serde_sql_exec.
  !> @param[in] db_ptr Argument 1.
  !> @param[in] sql_str Argument 2.
  !> @param[in] sql_len Argument 3.
  !> @return Wrapped C call result.
  FUNCTION fortran_serde_sql_exec_str(db_ptr, sql_str, sql_len) RESULT(cdd_ret_)
    TYPE(C_PTR), VALUE :: db_ptr
    CHARACTER(LEN=*), INTENT(IN) :: sql_str
    INTEGER(C_INT32_T), VALUE :: sql_len
    INTEGER(C_INT32_T) :: cdd_ret_
    cdd_ret_ = fortran_serde_sql_exec(db_ptr, TRIM(sql_str) // C_NULL_CHAR, sql_len)
  END FUNCTION fortran_serde_sql_exec_str
  !> @brief Fortran CHARACTER convenience wrapper for fortran_serde_sql_parse_projection.
  !> @param[in] sql_str Argument 1.
  !> @param[in] sql_len Argument 2.
  !> @param[in] is_returning Argument 3.
  !> @param[out] out_hproj Argument 4.
  !> @param[out] out_col_count Argument 5.
  !> @return Wrapped C call result.
  FUNCTION fortran_serde_sql_parse_projection_str(sql_str, sql_len, is_returning, out_hproj, out_col_count) RESULT( &
      &cdd_ret_)
    CHARACTER(LEN=*), INTENT(IN) :: sql_str
    INTEGER(C_INT32_T), VALUE :: sql_len
    INTEGER(C_INT32_T), VALUE :: is_returning
    INTEGER(C_INT32_T), INTENT(OUT) :: out_hproj
    INTEGER(C_INT32_T), INTENT(OUT) :: out_col_count
    INTEGER(C_INT32_T) :: cdd_ret_
    cdd_ret_ = fortran_serde_sql_parse_projection(TRIM(sql_str) // C_NULL_CHAR, sql_len, is_returning, out_hproj,  &
      &out_col_count)
  END FUNCTION fortran_serde_sql_parse_projection_str
  !> @brief Fortran CHARACTER convenience wrapper for fortran_serde_sql_query_scalar.
  !> @param[in] db_ptr Argument 1.
  !> @param[in] sql_str Argument 2.
  !> @param[in] sql_len Argument 3.
  !> @param[in] hparams Argument 4.
  !> @param[in] col_idx Argument 5.
  !> @param[in] kind Argument 6.
  !> @param[out] out_val_ptr Argument 7.
  !> @param[in] byte_or_elem_size Argument 8.
  !> @param[in] ref_henum Argument 9.
  !> @param[out] out_is_null Argument 10.
  !> @return Wrapped C call result.
  FUNCTION fortran_serde_sql_query_scalar_str(db_ptr, sql_str, sql_len, hparams, col_idx, kind, out_val_ptr,  &
      &byte_or_elem_size, ref_henum, out_is_null) RESULT(cdd_ret_)
    TYPE(C_PTR), VALUE :: db_ptr
    CHARACTER(LEN=*), INTENT(IN) :: sql_str
    INTEGER(C_INT32_T), VALUE :: sql_len
    INTEGER(C_INT32_T), VALUE :: hparams
    INTEGER(C_INT32_T), VALUE :: col_idx
    INTEGER(C_INT32_T), VALUE :: kind
    TYPE(C_PTR), VALUE :: out_val_ptr
    INTEGER(C_INT32_T), VALUE :: byte_or_elem_size
    INTEGER(C_INT32_T), VALUE :: ref_henum
    INTEGER(C_INT32_T), INTENT(OUT) :: out_is_null
    INTEGER(C_INT32_T) :: cdd_ret_
    cdd_ret_ = fortran_serde_sql_query_scalar(db_ptr, TRIM(sql_str) // C_NULL_CHAR, sql_len, hparams, col_idx, kind,  &
      &out_val_ptr, byte_or_elem_size, ref_henum, out_is_null)
  END FUNCTION fortran_serde_sql_query_scalar_str
  !> @brief Fortran CHARACTER convenience wrapper for fortran_serde_sql_insert_vec.
  !> @param[in] db_ptr Argument 1.
  !> @param[in] table_name Argument 2.
  !> @param[in] tbl_len Argument 3.
  !> @param[in] col_name Argument 4.
  !> @param[in] col_len Argument 5.
  !> @param[in] kind Argument 6.
  !> @param[in] vec_ptr Argument 7.
  !> @param[in] elem_stride Argument 8.
  !> @param[in] count Argument 9.
  !> @param[in] ref_henum Argument 10.
  !> @param[in] enum_as_int Argument 11.
  !> @param[in] null_flags Argument 12.
  !> @return Wrapped C call result.
  FUNCTION fortran_serde_sql_insert_vec_str(db_ptr, table_name, tbl_len, col_name, col_len, kind, vec_ptr,  &
      &elem_stride, count, ref_henum, enum_as_int, null_flags) RESULT(cdd_ret_)
    TYPE(C_PTR), VALUE :: db_ptr
    CHARACTER(LEN=*), INTENT(IN) :: table_name
    INTEGER(C_INT32_T), VALUE :: tbl_len
    CHARACTER(LEN=*), INTENT(IN) :: col_name
    INTEGER(C_INT32_T), VALUE :: col_len
    INTEGER(C_INT32_T), VALUE :: kind
    TYPE(C_PTR), VALUE :: vec_ptr
    INTEGER(C_INT32_T), VALUE :: elem_stride
    INTEGER(C_INT32_T), VALUE :: count
    INTEGER(C_INT32_T), VALUE :: ref_henum
    INTEGER(C_INT32_T), VALUE :: enum_as_int
    TYPE(C_PTR), VALUE :: null_flags
    INTEGER(C_INT32_T) :: cdd_ret_
    cdd_ret_ = fortran_serde_sql_insert_vec(db_ptr, TRIM(table_name) // C_NULL_CHAR, tbl_len, TRIM(col_name) //  &
      &C_NULL_CHAR, col_len, kind, vec_ptr, elem_stride, count, ref_henum, enum_as_int, null_flags)
  END FUNCTION fortran_serde_sql_insert_vec_str
  !> @brief Fortran CHARACTER convenience wrapper for fortran_serde_sql_query_vec.
  !> @param[in] db_ptr Argument 1.
  !> @param[in] sql_str Argument 2.
  !> @param[in] sql_len Argument 3.
  !> @param[in] hparams Argument 4.
  !> @param[in] kind Argument 5.
  !> @param[out] out_vec Argument 6.
  !> @param[in] elem_stride Argument 7.
  !> @param[in] cap Argument 8.
  !> @param[in] ref_henum Argument 9.
  !> @param[in] out_nulls Argument 10.
  !> @param[out] out_count Argument 11.
  !> @return Wrapped C call result.
  FUNCTION fortran_serde_sql_query_vec_str(db_ptr, sql_str, sql_len, hparams, kind, out_vec, elem_stride, cap,  &
      &ref_henum, out_nulls, out_count) RESULT(cdd_ret_)
    TYPE(C_PTR), VALUE :: db_ptr
    CHARACTER(LEN=*), INTENT(IN) :: sql_str
    INTEGER(C_INT32_T), VALUE :: sql_len
    INTEGER(C_INT32_T), VALUE :: hparams
    INTEGER(C_INT32_T), VALUE :: kind
    TYPE(C_PTR), VALUE :: out_vec
    INTEGER(C_INT32_T), VALUE :: elem_stride
    INTEGER(C_INT32_T), VALUE :: cap
    INTEGER(C_INT32_T), VALUE :: ref_henum
    TYPE(C_PTR), VALUE :: out_nulls
    INTEGER(C_INT32_T), INTENT(OUT) :: out_count
    INTEGER(C_INT32_T) :: cdd_ret_
    cdd_ret_ = fortran_serde_sql_query_vec(db_ptr, TRIM(sql_str) // C_NULL_CHAR, sql_len, hparams, kind, out_vec,  &
      &elem_stride, cap, ref_henum, out_nulls, out_count)
  END FUNCTION fortran_serde_sql_query_vec_str
  !> @brief Fortran CHARACTER convenience wrapper for fortran_serde_sql_render_in_list.
  !> @param[in] dialect Argument 1.
  !> @param[in] pg_any Argument 2.
  !> @param[in] col_expr Argument 3.
  !> @param[in] col_len Argument 4.
  !> @param[in] kind Argument 5.
  !> @param[in] vec_ptr Argument 6.
  !> @param[in] elem_stride Argument 7.
  !> @param[in] count Argument 8.
  !> @param[in] ref_henum Argument 9.
  !> @param[in] enum_as_int Argument 10.
  !> @param[in] hparams Argument 11.
  !> @param[out] out_sql Argument 12.
  !> @param[in] sql_cap Argument 13.
  !> @param[out] out_sql_len Argument 14.
  !> @return Wrapped C call result.
  FUNCTION fortran_serde_sql_render_in_list_str(dialect, pg_any, col_expr, col_len, kind, vec_ptr, elem_stride, count, &
      &ref_henum, enum_as_int, hparams, out_sql, sql_cap, out_sql_len) RESULT(cdd_ret_)
    INTEGER(C_INT32_T), VALUE :: dialect
    INTEGER(C_INT32_T), VALUE :: pg_any
    CHARACTER(LEN=*), INTENT(IN) :: col_expr
    INTEGER(C_INT32_T), VALUE :: col_len
    INTEGER(C_INT32_T), VALUE :: kind
    TYPE(C_PTR), VALUE :: vec_ptr
    INTEGER(C_INT32_T), VALUE :: elem_stride
    INTEGER(C_INT32_T), VALUE :: count
    INTEGER(C_INT32_T), VALUE :: ref_henum
    INTEGER(C_INT32_T), VALUE :: enum_as_int
    INTEGER(C_INT32_T), VALUE :: hparams
    CHARACTER(KIND=C_CHAR), DIMENSION(*), INTENT(OUT) :: out_sql
    INTEGER(C_INT32_T), VALUE :: sql_cap
    INTEGER(C_INT32_T), INTENT(OUT) :: out_sql_len
    INTEGER(C_INT32_T) :: cdd_ret_
    cdd_ret_ = fortran_serde_sql_render_in_list(dialect, pg_any, TRIM(col_expr) // C_NULL_CHAR, col_len, kind,  &
      &vec_ptr, elem_stride, count, ref_henum, enum_as_int, hparams, out_sql, sql_cap, out_sql_len)
  END FUNCTION fortran_serde_sql_render_in_list_str
  !> @brief Fortran CHARACTER convenience wrapper for fortran_serde_sql_matrix_f64.
  !> @param[in] db_ptr Argument 1.
  !> @param[in] is_insert Argument 2.
  !> @param[in] sql_str Argument 3.
  !> @param[in] sql_len Argument 4.
  !> @param[in] io_mat Argument 5.
  !> @param[in] ld_rows Argument 6.
  !> @param[in] n_rows_or_max Argument 7.
  !> @param[in] n_cols Argument 8.
  !> @param[out] out_rows Argument 9.
  !> @return Wrapped C call result.
  FUNCTION fortran_serde_sql_matrix_f64_str(db_ptr, is_insert, sql_str, sql_len, io_mat, ld_rows, n_rows_or_max,  &
      &n_cols, out_rows) RESULT(cdd_ret_)
    TYPE(C_PTR), VALUE :: db_ptr
    INTEGER(C_INT32_T), VALUE :: is_insert
    CHARACTER(LEN=*), INTENT(IN) :: sql_str
    INTEGER(C_INT32_T), VALUE :: sql_len
    TYPE(C_PTR), VALUE :: io_mat
    INTEGER(C_INT32_T), VALUE :: ld_rows
    INTEGER(C_INT32_T), VALUE :: n_rows_or_max
    INTEGER(C_INT32_T), VALUE :: n_cols
    INTEGER(C_INT32_T), INTENT(OUT) :: out_rows
    INTEGER(C_INT32_T) :: cdd_ret_
    cdd_ret_ = fortran_serde_sql_matrix_f64(db_ptr, is_insert, TRIM(sql_str) // C_NULL_CHAR, sql_len, io_mat, ld_rows, &
      &n_rows_or_max, n_cols, out_rows)
  END FUNCTION fortran_serde_sql_matrix_f64_str
  !> @brief Fortran CHARACTER convenience wrapper for fortran_serde_sql_ddl_to_struct.
  !> @param[in] ddl_str Argument 1.
  !> @param[in] ddl_len Argument 2.
  !> @param[out] out_hmeta Argument 3.
  !> @return Wrapped C call result.
  FUNCTION fortran_serde_sql_ddl_to_struct_str(ddl_str, ddl_len, out_hmeta) RESULT(cdd_ret_)
    CHARACTER(LEN=*), INTENT(IN) :: ddl_str
    INTEGER(C_INT32_T), VALUE :: ddl_len
    INTEGER(C_INT32_T), INTENT(OUT) :: out_hmeta
    INTEGER(C_INT32_T) :: cdd_ret_
    cdd_ret_ = fortran_serde_sql_ddl_to_struct(TRIM(ddl_str) // C_NULL_CHAR, ddl_len, out_hmeta)
  END FUNCTION fortran_serde_sql_ddl_to_struct_str
  !> @brief Fortran CHARACTER convenience wrapper for fortran_serde_sql_query_struct.
  !> @param[in] db_ptr Argument 1.
  !> @param[in] sql_str Argument 2.
  !> @param[in] sql_len Argument 3.
  !> @param[in] hparams_or_habst Argument 4.
  !> @param[in] hmeta Argument 5.
  !> @param[inout] out_base Argument 6.
  !> @param[in] hrec Argument 7.
  !> @return Wrapped C call result.
  FUNCTION fortran_serde_sql_query_struct_str(db_ptr, sql_str, sql_len, hparams_or_habst, hmeta, out_base, hrec)  &
      &RESULT(cdd_ret_)
    TYPE(C_PTR), VALUE :: db_ptr
    CHARACTER(LEN=*), INTENT(IN) :: sql_str
    INTEGER(C_INT32_T), VALUE :: sql_len
    INTEGER(C_INT32_T), VALUE :: hparams_or_habst
    INTEGER(C_INT32_T), VALUE :: hmeta
    TYPE(C_PTR), VALUE :: out_base
    INTEGER(C_INT32_T), VALUE :: hrec
    INTEGER(C_INT32_T) :: cdd_ret_
    cdd_ret_ = fortran_serde_sql_query_struct(db_ptr, TRIM(sql_str) // C_NULL_CHAR, sql_len, hparams_or_habst, hmeta,  &
      &out_base, hrec)
  END FUNCTION fortran_serde_sql_query_struct_str
  !> @brief Fortran CHARACTER convenience wrapper for fortran_serde_sql_query_struct_array.
  !> @param[in] db_ptr Argument 1.
  !> @param[in] sql_str Argument 2.
  !> @param[in] sql_len Argument 3.
  !> @param[in] hparams Argument 4.
  !> @param[in] hmeta Argument 5.
  !> @param[out] out_aos_base Argument 6.
  !> @param[in] elem_stride Argument 7.
  !> @param[in] hrec_soa Argument 8.
  !> @param[in] max_elems Argument 9.
  !> @param[in] strict_cap Argument 10.
  !> @param[out] out_count Argument 11.
  !> @return Wrapped C call result.
  FUNCTION fortran_serde_sql_query_struct_array_str(db_ptr, sql_str, sql_len, hparams, hmeta, out_aos_base,  &
      &elem_stride, hrec_soa, max_elems, strict_cap, out_count) RESULT(cdd_ret_)
    TYPE(C_PTR), VALUE :: db_ptr
    CHARACTER(LEN=*), INTENT(IN) :: sql_str
    INTEGER(C_INT32_T), VALUE :: sql_len
    INTEGER(C_INT32_T), VALUE :: hparams
    INTEGER(C_INT32_T), VALUE :: hmeta
    TYPE(C_PTR), VALUE :: out_aos_base
    INTEGER(C_INT32_T), VALUE :: elem_stride
    INTEGER(C_INT32_T), VALUE :: hrec_soa
    INTEGER(C_INT32_T), VALUE :: max_elems
    INTEGER(C_INT32_T), VALUE :: strict_cap
    INTEGER(C_INT32_T), INTENT(OUT) :: out_count
    INTEGER(C_INT32_T) :: cdd_ret_
    cdd_ret_ = fortran_serde_sql_query_struct_array(db_ptr, TRIM(sql_str) // C_NULL_CHAR, sql_len, hparams, hmeta,  &
      &out_aos_base, elem_stride, hrec_soa, max_elems, strict_cap, out_count)
  END FUNCTION fortran_serde_sql_query_struct_array_str
END MODULE fortran_serde_c
