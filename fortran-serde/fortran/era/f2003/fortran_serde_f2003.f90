!> @file fortran_serde_f2003.f90
!> @module fortran_serde_f2003
!> @brief Fortran 2003 (ISO/IEC 1539-1:2004) Idiomatic OOP & ISO_C_BINDING SDK
!> built directly over `generated/fortran_serde_c.f90` (`../cdd-c`), providing
!> RAII classes (`fserde_json`, `fserde_struct_meta`, `fserde_enum_meta`,
!> `fserde_sql_session`) with `FINAL` destructors, deferred-length
!> `CHARACTER(LEN=:), ALLOCATABLE` outputs, `ENUM, BIND(C)` <-> string,
!> `C_LOC`-based `TYPE, BIND(C)` single & array JSON/SQL serde, and zero-copy
!> `TYPE(C_PTR)` handoff for `fortran-rest-framework` & `fortran-orm`.
MODULE fortran_serde_f2003
  USE, INTRINSIC :: ISO_C_BINDING
  USE fortran_serde_c
  IMPLICIT NONE
  PRIVATE

  PUBLIC :: C_PTR, C_NULL_PTR, C_LOC, C_ASSOCIATED, C_INT32_T, C_INT64_T, &
      C_DOUBLE, C_CHAR
  PUBLIC :: fortran_serde_ok, fortran_serde_error_not_found, &
      fortran_serde_error_unknown_enum_variant, &
      fortran_serde_error_validation_failed, &
      fortran_serde_error_schema_invalid, &
      fortran_serde_error_row_count_exceeded, &
      fortran_serde_error_truncation, &
      fortran_serde_error_ownership_violation
  PUBLIC :: fortran_serde_case_none, fortran_serde_case_camelcase, &
      fortran_serde_case_snakecase, fortran_serde_case_kebabcase, &
      fortran_serde_case_screaming_snakecase, fortran_serde_case_pascalcase
  PUBLIC :: fortran_serde_fkind_i32, fortran_serde_fkind_i64, &
      fortran_serde_fkind_f64, fortran_serde_fkind_bool, &
      fortran_serde_fkind_fstr, fortran_serde_fkind_cstr, &
      fortran_serde_fkind_enum, fortran_serde_fkind_struct
  PUBLIC :: fortran_serde_dialect_sqlite, fortran_serde_dialect_postgres, &
      fortran_serde_dialect_mysql, fortran_serde_dialect_db2, &
      fortran_serde_dialect_odbc
  PUBLIC :: fortran_serde_sql_dml_insert, fortran_serde_sql_dml_upsert, &
      fortran_serde_sql_dml_update, fortran_serde_sql_dml_delete, &
      fortran_serde_sql_dml_select_pk, fortran_serde_sql_dml_select_all
  PUBLIC :: fortran_serde_order_col_major, fortran_serde_order_row_major, &
      fortran_serde_error_keep, fortran_serde_error_invalid_argument, &
      fortran_serde_json_new_str, fortran_serde_json_get_str_ptr, &
      fortran_serde_enum_to_str_ptr, fortran_serde_json_from_matrix_f64, &
      fortran_serde_json_to_matrix_f64, fortran_serde_sql_matrix_f64, &
      fortran_serde_json_from_vec_f64, fortran_serde_json_to_vec_f64, &
      fortran_serde_enum_vec_to_str_arr, fortran_serde_enum_vec_from_str_arr

  !> @type fserde_json
  !> @brief RAII OOP wrapper around a 31-bit `JSON_VAL` handle with `FINAL`.
  TYPE, PUBLIC :: fserde_json
    !> @brief Positive 31-bit `JSON_VAL` handle (`0` when unallocated).
    INTEGER(C_INT32_T) :: handle = 0_C_INT32_T
  CONTAINS
    !> @brief Parses a JSON text buffer into `self`.
    PROCEDURE :: parse => f2003_json_parse
    !> @brief Serializes `self` into an allocatable JSON string.
    PROCEDURE :: serialize => f2003_json_serialize
    !> @brief Evaluates an RFC 6901 JSON Pointer into a borrowed view.
    PROCEDURE :: pointer_get => f2003_json_pointer_get
    !> @brief Evaluates an RFC 9535 JSONPath query on `self`.
    PROCEDURE :: jsonpath => f2003_json_jsonpath
    !> @brief Adopts ownership of a raw `JSON_Value *` (`TYPE(C_PTR)`).
    PROCEDURE :: adopt_raw => f2003_json_adopt_raw
    !> @brief Wraps a borrowed `JSON_Value *` (`TYPE(C_PTR)`) without owning it.
    PROCEDURE :: borrow_raw => f2003_json_borrow_raw
    !> @brief Borrows the underlying `JSON_Value *` (`TYPE(C_PTR)`).
    PROCEDURE :: to_raw => f2003_json_to_raw
    !> @brief Detaches the owned `JSON_Value *` (`TYPE(C_PTR)`) zero-copy.
    PROCEDURE :: detach_raw => f2003_json_detach_raw
    !> @brief Releases `self%handle` if active.
    PROCEDURE :: release => f2003_json_release
    !> @brief Automatic RAII destructor for `fserde_json`.
    FINAL :: f2003_json_final
  END TYPE fserde_json

  !> @type fserde_enum_meta
  !> @brief RAII OOP wrapper around a 31-bit `ENUM_META` descriptor with `FINAL`.
  TYPE, PUBLIC :: fserde_enum_meta
    !> @brief Positive 31-bit `ENUM_META` handle (`0` when unallocated).
    INTEGER(C_INT32_T) :: handle = 0_C_INT32_T
  CONTAINS
    !> @brief Initializes a new enum reflection descriptor.
    PROCEDURE :: create => f2003_enum_create
    !> @brief Registers a `BIND(C)` enumerator variant.
    PROCEDURE :: add_variant => f2003_enum_add_variant
    !> @brief Appends an alternative deserialization wire alias.
    PROCEDURE :: add_alias => f2003_enum_add_alias
    !> @brief Designates a variant as `@serde(other)` fallback.
    PROCEDURE :: set_other => f2003_enum_set_other
    !> @brief Formats an enumerator code into its allocatable wire string.
    PROCEDURE :: to_str => f2003_enum_to_str
    !> @brief Parses a wire string into its enumerator integer code.
    PROCEDURE :: from_str => f2003_enum_from_str
    !> @brief Emits an OpenAPI 3.2 `enum` JSON Schema object.
    PROCEDURE :: to_schema => f2003_enum_to_schema
    !> @brief Releases `self%handle` if active.
    PROCEDURE :: release => f2003_enum_release
    !> @brief Automatic RAII destructor for `fserde_enum_meta`.
    FINAL :: f2003_enum_final
  END TYPE fserde_enum_meta

  !> @type fserde_struct_meta
  !> @brief RAII OOP wrapper around a 31-bit `STRUCT_META` descriptor for
  !> `TYPE, BIND(C)` single structs & struct arrays with `FINAL`.
  TYPE, PUBLIC :: fserde_struct_meta
    !> @brief Positive 31-bit `STRUCT_META` handle (`0` when unallocated).
    INTEGER(C_INT32_T) :: handle = 0_C_INT32_T
  CONTAINS
    !> @brief Initializes a new struct/table reflection descriptor.
    PROCEDURE :: create => f2003_struct_create
    !> @brief Appends an offset-based component field descriptor.
    PROCEDURE :: add_field => f2003_struct_add_field
    !> @brief Marks a 1-based field index as SQL `PRIMARY KEY`.
    PROCEDURE :: set_pk => f2003_struct_set_pk
    !> @brief Links an `fserde_enum_meta` descriptor onto an enum field.
    PROCEDURE :: set_enum_ref => f2003_struct_set_enum_ref
    !> @brief Appends an alternative JSON/SQL field alias.
    PROCEDURE :: add_alias => f2003_struct_add_alias
    !> @brief Serializes a `TYPE, BIND(C)` struct into a `fserde_json` DOM node.
    PROCEDURE :: to_json_val => f2003_struct_to_json_val
    !> @brief Serializes a `TYPE, BIND(C)` struct into an allocatable JSON string.
    PROCEDURE :: to_json_str => f2003_struct_to_json_str
    !> @brief Deserializes JSON text into a `TYPE, BIND(C)` struct.
    PROCEDURE :: from_json_str => f2003_struct_from_json_str
    !> @brief Serializes a contiguous `TYPE, BIND(C)` array into a `JSONArray`.
    PROCEDURE :: array_to_json => f2003_struct_array_to_json
    !> @brief Hydrates a contiguous `TYPE, BIND(C)` array from a `JSONArray`.
    PROCEDURE :: array_from_json => f2003_struct_array_from_json
    !> @brief Emits an OpenAPI 3.2 / Draft 2020-12 JSON Schema object.
    PROCEDURE :: to_schema => f2003_struct_to_schema
    !> @brief Generates dialect `CREATE TABLE` SQL DDL.
    PROCEDURE :: to_ddl => f2003_struct_to_ddl
    !> @brief Renders parameterized dialect DML (`INSERT`/`UPSERT`/`UPDATE`/etc.).
    PROCEDURE :: render_dml => f2003_struct_render_dml
    !> @brief Releases `self%handle` if active.
    PROCEDURE :: release => f2003_struct_release
    !> @brief Automatic RAII destructor for `fserde_struct_meta`.
    FINAL :: f2003_struct_final
  END TYPE fserde_struct_meta

  !> @type fserde_sql_session
  !> @brief RAII OOP wrapper around a `c_orm_db_t *` (owned or borrowed from
  !> `fortran-orm`) with `FINAL`.
  TYPE, PUBLIC :: fserde_sql_session
    !> @brief Underlying `c_orm_db_t *` database handle (`C_NULL_PTR` when closed).
    TYPE(C_PTR) :: db_ptr = C_NULL_PTR
    !> @brief `.TRUE.` when `FINAL`/`close` must close `db_ptr`.
    LOGICAL :: owns_db = .FALSE.
    !> @brief Active SQL dialect (`fortran_serde_dialect_*`).
    INTEGER(C_INT32_T) :: dialect = fortran_serde_dialect_sqlite
  CONTAINS
    !> @brief Opens an owned database connection from a URL.
    PROCEDURE :: open => f2003_sql_open
    !> @brief Zero-copy borrows an active `fortran-orm` / `c-orm` DB handle.
    PROCEDURE :: borrow_orm_db => f2003_sql_borrow_orm
    !> @brief Executes raw SQL DDL/DML text.
    PROCEDURE :: exec => f2003_sql_exec
    !> @brief Generates and executes `CREATE TABLE` DDL for `meta`.
    PROCEDURE :: exec_ddl => f2003_sql_exec_ddl
    !> @brief Executes parameterized `INSERT`/`UPSERT`/`UPDATE`/`DELETE` for a struct.
    PROCEDURE :: exec_struct => f2003_sql_exec_struct
    !> @brief Hydrates a single `TYPE, BIND(C)` struct from a SQL query.
    PROCEDURE :: query_struct => f2003_sql_query_struct
    !> @brief Chunked bulk-persists a contiguous `TYPE, BIND(C)` struct array.
    PROCEDURE :: bulk_structs => f2003_sql_bulk_structs
    !> @brief Hydrates (or pre-counts) a contiguous `TYPE, BIND(C)` struct array.
    PROCEDURE :: query_structs => f2003_sql_query_structs
    !> @brief Hydrates a 64-bit integer scalar + `is_null` flag from SQL.
    PROCEDURE :: query_scalar_i64 => f2003_sql_query_i64
    !> @brief Closes `self%db_ptr` if owned.
    PROCEDURE :: close => f2003_sql_close
    !> @brief Automatic RAII destructor for `fserde_sql_session`.
    FINAL :: f2003_sql_final
  END TYPE fserde_sql_session

  PUBLIC :: fserde_byte_offset

CONTAINS

  !> @brief Computes byte offset `field_ptr - base_ptr` using `C_LOC` addresses.
  !> @param base_ptr `C_LOC` of parent `TYPE, BIND(C)` struct.
  !> @param field_ptr `C_LOC` of member component inside `base_ptr`.
  !> @return Non-negative byte offset as `INTEGER(C_INT32_T)`.
  FUNCTION fserde_byte_offset(base_ptr, field_ptr) RESULT(off)
    TYPE(C_PTR), INTENT(IN) :: base_ptr
    TYPE(C_PTR), INTENT(IN) :: field_ptr
    INTEGER(C_INT32_T) :: off
    INTEGER(C_INTPTR_T) :: b_addr, f_addr
    b_addr = TRANSFER(base_ptr, b_addr)
    f_addr = TRANSFER(field_ptr, f_addr)
    off = INT(f_addr - b_addr, KIND=C_INT32_T)
  END FUNCTION fserde_byte_offset

  !> @brief Releases a `fserde_json` handle if active.
  !> @param self Target `fserde_json` instance.
  !> @return `fortran_serde_ok` or handle error code.
  FUNCTION f2003_json_release(self) RESULT(rc)
    CLASS(fserde_json), INTENT(INOUT) :: self
    INTEGER(C_INT32_T) :: rc
    rc = fortran_serde_ok
    IF (self%handle > 0_C_INT32_T) THEN
      rc = fortran_serde_json_free(self%handle)
      self%handle = 0_C_INT32_T
    END IF
  END FUNCTION f2003_json_release

  !> @brief `FINAL` destructor automatically releasing owned/borrowed JSON.
  !> @param self Finalized `fserde_json` object.
  SUBROUTINE f2003_json_final(self)
    TYPE(fserde_json), INTENT(INOUT) :: self
    INTEGER(C_INT32_T) :: rc
    IF (self%handle > 0_C_INT32_T) THEN
      rc = fortran_serde_json_free(self%handle)
      self%handle = 0_C_INT32_T
    END IF
  END SUBROUTINE f2003_json_final

  !> @brief Parses a Fortran `CHARACTER` JSON string into `self`.
  !> @param self Target `fserde_json`.
  !> @param json_text Input JSON text.
  !> @return `fortran_serde_ok` or error code.
  FUNCTION f2003_json_parse(self, json_text) RESULT(rc)
    CLASS(fserde_json), INTENT(INOUT) :: self
    CHARACTER(LEN=*), INTENT(IN) :: json_text
    INTEGER(C_INT32_T) :: rc, ign
    ign = self%release()
    rc = fortran_serde_json_parse_str(json_text, &
        INT(LEN(json_text), C_INT32_T), self%handle)
  END FUNCTION f2003_json_parse

  !> @brief Serializes `self` into an exact-length `CHARACTER(LEN=:), ALLOCATABLE`.
  !> @param self Source `fserde_json`.
  !> @param out_str Allocated exact-length JSON string.
  !> @param mode Optional mode (`0` compact, `1` pretty, `2` canonical JCS).
  !> @return `fortran_serde_ok` or error code.
  FUNCTION f2003_json_serialize(self, out_str, mode) RESULT(rc)
    CLASS(fserde_json), INTENT(IN) :: self
    CHARACTER(LEN=:), ALLOCATABLE, INTENT(OUT) :: out_str
    INTEGER(C_INT32_T), INTENT(IN), OPTIONAL :: mode
    INTEGER(C_INT32_T) :: rc, imod, slen, olen
    imod = 0_C_INT32_T
    IF (PRESENT(mode)) imod = mode
    rc = fortran_serde_json_serialized_len(self%handle, imod, slen)
    IF (rc /= fortran_serde_ok) THEN
      ALLOCATE(CHARACTER(LEN=0) :: out_str)
      RETURN
    END IF
    ALLOCATE(CHARACTER(LEN=slen) :: out_str)
    rc = fortran_serde_json_serialize(self%handle, imod, out_str, slen, olen)
  END FUNCTION f2003_json_serialize

  !> @brief Evaluates an RFC 6901 JSON Pointer on `self` into borrowed `out_view`.
  !> @param self Root `fserde_json`.
  !> @param ptr_path RFC 6901 pointer (`"/a/0"`).
  !> @param out_view Receives borrowed `fserde_json` view.
  !> @return `fortran_serde_ok` or error code.
  FUNCTION f2003_json_pointer_get(self, ptr_path, out_view) RESULT(rc)
    CLASS(fserde_json), INTENT(IN) :: self
    CHARACTER(LEN=*), INTENT(IN) :: ptr_path
    TYPE(fserde_json), INTENT(INOUT) :: out_view
    INTEGER(C_INT32_T) :: rc, rel_rc
    rel_rc = out_view%release()
    rc = fortran_serde_json_pointer_get(self%handle, ptr_path, &
        INT(LEN(ptr_path), C_INT32_T), out_view%handle)
    rc = fortran_serde_error_keep(rc, rel_rc)
  END FUNCTION f2003_json_pointer_get

  !> @brief Evaluates an RFC 9535 JSONPath on `self` into `out_res`.
  !> @param self Root `fserde_json`.
  !> @param path_expr JSONPath starting with `$`.
  !> @param query_all `.TRUE.` for array of all matches, `.FALSE.` for first.
  !> @param out_res Receives matched `fserde_json`.
  !> @return `fortran_serde_ok` or error code.
  FUNCTION f2003_json_jsonpath(self, path_expr, query_all, out_res) RESULT(rc)
    CLASS(fserde_json), INTENT(IN) :: self
    CHARACTER(LEN=*), INTENT(IN) :: path_expr
    LOGICAL, INTENT(IN) :: query_all
    TYPE(fserde_json), INTENT(INOUT) :: out_res
    INTEGER(C_INT32_T) :: rc, iq, rel_rc
    iq = 0_C_INT32_T
    IF (query_all) iq = 1_C_INT32_T
    rel_rc = out_res%release()
    rc = fortran_serde_jsonpath_eval(self%handle, path_expr, &
        INT(LEN(path_expr), C_INT32_T), iq, out_res%handle)
    rc = fortran_serde_error_keep(rc, rel_rc)
  END FUNCTION f2003_json_jsonpath

  !> @brief Takes ownership of a raw `JSON_Value *` (`TYPE(C_PTR)`).
  !> @param self Target `fserde_json`.
  !> @param raw_ptr Non-null `JSON_Value *`.
  !> @return `fortran_serde_ok` or error code.
  FUNCTION f2003_json_adopt_raw(self, raw_ptr) RESULT(rc)
    CLASS(fserde_json), INTENT(INOUT) :: self
    TYPE(C_PTR), INTENT(IN) :: raw_ptr
    INTEGER(C_INT32_T) :: rc, ign
    ign = self%release()
    rc = fortran_serde_json_adopt_raw(raw_ptr, self%handle)
  END FUNCTION f2003_json_adopt_raw

  !> @brief Wraps a borrowed `JSON_Value *` (`TYPE(C_PTR)`) without taking ownership.
  !> @param self Target `fserde_json`.
  !> @param raw_ptr Borrowed `JSON_Value *`.
  !> @return `fortran_serde_ok` or error code.
  FUNCTION f2003_json_borrow_raw(self, raw_ptr) RESULT(rc)
    CLASS(fserde_json), INTENT(INOUT) :: self
    TYPE(C_PTR), INTENT(IN) :: raw_ptr
    INTEGER(C_INT32_T) :: rc, ign
    ign = self%release()
    rc = fortran_serde_json_borrow_raw(raw_ptr, self%handle)
  END FUNCTION f2003_json_borrow_raw

  !> @brief Borrows the underlying `JSON_Value *` (`TYPE(C_PTR)`) without detaching.
  !> @param self Active `fserde_json`.
  !> @param out_raw Receives `JSON_Value *`.
  !> @return `fortran_serde_ok` or error code.
  FUNCTION f2003_json_to_raw(self, out_raw) RESULT(rc)
    CLASS(fserde_json), INTENT(IN) :: self
    TYPE(C_PTR), INTENT(OUT) :: out_raw
    INTEGER(C_INT32_T) :: rc
    rc = fortran_serde_json_to_raw(self%handle, out_raw)
  END FUNCTION f2003_json_to_raw

  !> @brief Detaches the owned `JSON_Value *` (`TYPE(C_PTR)`) for zero-copy handoff
  !> to `fortran-rest-framework`.
  !> @param self Owned `fserde_json` (handle cleared to `0` on success).
  !> @param out_raw Receives detached `JSON_Value *`.
  !> @return `fortran_serde_ok` or `fortran_serde_error_ownership_violation`.
  FUNCTION f2003_json_detach_raw(self, out_raw) RESULT(rc)
    CLASS(fserde_json), INTENT(INOUT) :: self
    TYPE(C_PTR), INTENT(OUT) :: out_raw
    INTEGER(C_INT32_T) :: rc
    rc = fortran_serde_json_detach_raw(self%handle, out_raw)
    IF (rc == fortran_serde_ok) self%handle = 0_C_INT32_T
  END FUNCTION f2003_json_detach_raw

  !> @brief Releases a `fserde_enum_meta` handle.
  !> @param self Target `fserde_enum_meta`.
  !> @return `fortran_serde_ok` or error code.
  FUNCTION f2003_enum_release(self) RESULT(rc)
    CLASS(fserde_enum_meta), INTENT(INOUT) :: self
    INTEGER(C_INT32_T) :: rc
    rc = fortran_serde_ok
    IF (self%handle > 0_C_INT32_T) THEN
      rc = fortran_serde_enum_free(self%handle)
      self%handle = 0_C_INT32_T
    END IF
  END FUNCTION f2003_enum_release

  !> @brief `FINAL` destructor for `fserde_enum_meta`.
  !> @param self Finalized `fserde_enum_meta`.
  SUBROUTINE f2003_enum_final(self)
    TYPE(fserde_enum_meta), INTENT(INOUT) :: self
    INTEGER(C_INT32_T) :: rc
    IF (self%handle > 0_C_INT32_T) THEN
      rc = fortran_serde_enum_free(self%handle)
      self%handle = 0_C_INT32_T
    END IF
  END SUBROUTINE f2003_enum_final

  !> @brief Creates an `ENUM, BIND(C)` reflection descriptor.
  !> @param self Target `fserde_enum_meta`.
  !> @param name Enum name.
  !> @param rename_all Case rule (`fortran_serde_case_*`).
  !> @param case_insensitive `.TRUE.` to enable CI deserialization fallback.
  !> @return `fortran_serde_ok` or error code.
  FUNCTION f2003_enum_create(self, name, rename_all, case_insensitive) &
      RESULT(rc)
    CLASS(fserde_enum_meta), INTENT(INOUT) :: self
    CHARACTER(LEN=*), INTENT(IN) :: name
    INTEGER(C_INT32_T), INTENT(IN) :: rename_all
    LOGICAL, INTENT(IN) :: case_insensitive
    INTEGER(C_INT32_T) :: rc, ign, ici
    ign = self%release()
    ici = 0_C_INT32_T
    IF (case_insensitive) ici = 1_C_INT32_T
    rc = fortran_serde_enum_create(name, INT(LEN(name), C_INT32_T), &
        rename_all, ici, self%handle)
  END FUNCTION f2003_enum_create

  !> @brief Adds a `BIND(C)` enumerator variant to `self`.
  !> @param self Active `fserde_enum_meta`.
  !> @param ident Variant source identifier.
  !> @param int_val Enumerator `INTEGER(C_INT32_T)` value.
  !> @param out_idx Optional 1-based variant index.
  !> @param explicit_wire Optional explicit wire name override.
  !> @param skip Optional `.TRUE.` to skip this variant.
  !> @return `fortran_serde_ok` or error code.
  FUNCTION f2003_enum_add_variant(self, ident, int_val, out_idx, &
      explicit_wire, skip) RESULT(rc)
    CLASS(fserde_enum_meta), INTENT(IN) :: self
    CHARACTER(LEN=*), INTENT(IN) :: ident
    INTEGER(C_INT32_T), INTENT(IN) :: int_val
    INTEGER(C_INT32_T), INTENT(OUT), OPTIONAL :: out_idx
    CHARACTER(LEN=*), INTENT(IN), OPTIONAL :: explicit_wire
    LOGICAL, INTENT(IN), OPTIONAL :: skip
    INTEGER(C_INT32_T) :: rc, vidx, iskip
    iskip = 0_C_INT32_T
    IF (PRESENT(skip)) THEN
      IF (skip) iskip = 1_C_INT32_T
    END IF
    IF (PRESENT(explicit_wire)) THEN
      rc = fortran_serde_enum_add_variant(self%handle, ident, &
          INT(LEN(ident), C_INT32_T), int_val, explicit_wire, &
          INT(LEN(explicit_wire), C_INT32_T), iskip, vidx)
    ELSE
      rc = fortran_serde_enum_add_variant(self%handle, ident, &
          INT(LEN(ident), C_INT32_T), int_val, ' ', 0_C_INT32_T, iskip, vidx)
    END IF
    IF (PRESENT(out_idx)) out_idx = vidx
  END FUNCTION f2003_enum_add_variant

  !> @brief Appends a deserialization alias to 1-based `variant_idx`.
  !> @param self Active `fserde_enum_meta`.
  !> @param variant_idx 1-based variant index.
  !> @param alias_str Alternative wire string.
  !> @return `fortran_serde_ok` or error code.
  FUNCTION f2003_enum_add_alias(self, variant_idx, alias_str) RESULT(rc)
    CLASS(fserde_enum_meta), INTENT(IN) :: self
    INTEGER(C_INT32_T), INTENT(IN) :: variant_idx
    CHARACTER(LEN=*), INTENT(IN) :: alias_str
    INTEGER(C_INT32_T) :: rc
    rc = fortran_serde_enum_add_alias(self%handle, variant_idx, alias_str, &
        INT(LEN(alias_str), C_INT32_T))
  END FUNCTION f2003_enum_add_alias

  !> @brief Marks 1-based `variant_idx` as `@serde(other)` fallback.
  !> @param self Active `fserde_enum_meta`.
  !> @param variant_idx 1-based variant index.
  !> @return `fortran_serde_ok` or error code.
  FUNCTION f2003_enum_set_other(self, variant_idx) RESULT(rc)
    CLASS(fserde_enum_meta), INTENT(IN) :: self
    INTEGER(C_INT32_T), INTENT(IN) :: variant_idx
    INTEGER(C_INT32_T) :: rc
    rc = fortran_serde_enum_set_other_fallback(self%handle, variant_idx)
  END FUNCTION f2003_enum_set_other

  !> @brief Converts an `ENUM, BIND(C)` integer into an exact-length
  !> `CHARACTER(LEN=:), ALLOCATABLE` wire string.
  !> @param self Active `fserde_enum_meta`.
  !> @param int_val Enumerator integer value.
  !> @param out_str Allocated exact-length wire string.
  !> @return `fortran_serde_ok` or `fortran_serde_error_unknown_enum_variant`.
  FUNCTION f2003_enum_to_str(self, int_val, out_str) RESULT(rc)
    CLASS(fserde_enum_meta), INTENT(IN) :: self
    INTEGER(C_INT32_T), INTENT(IN) :: int_val
    CHARACTER(LEN=:), ALLOCATABLE, INTENT(OUT) :: out_str
    CHARACTER(LEN=256) :: buf
    INTEGER(C_INT32_T) :: rc, olen
    rc = fortran_serde_enum_to_str(self%handle, int_val, buf, 256_C_INT32_T, &
        olen)
    IF (rc == fortran_serde_ok) THEN
      out_str = buf(1:olen)
    ELSE
      ALLOCATE(CHARACTER(LEN=0) :: out_str)
    END IF
  END FUNCTION f2003_enum_to_str

  !> @brief Parses a Fortran wire string into an `ENUM, BIND(C)` integer.
  !> @param self Active `fserde_enum_meta`.
  !> @param wire_str Input wire string.
  !> @param out_val Receives matched enumerator integer.
  !> @return `fortran_serde_ok` or `fortran_serde_error_unknown_enum_variant`.
  FUNCTION f2003_enum_from_str(self, wire_str, out_val) RESULT(rc)
    CLASS(fserde_enum_meta), INTENT(IN) :: self
    CHARACTER(LEN=*), INTENT(IN) :: wire_str
    INTEGER(C_INT32_T), INTENT(OUT) :: out_val
    INTEGER(C_INT32_T) :: rc
    rc = fortran_serde_enum_from_str(self%handle, wire_str, &
        INT(LEN(wire_str), C_INT32_T), out_val)
  END FUNCTION f2003_enum_from_str

  !> @brief Generates an OpenAPI 3.2 `enum` JSON Schema into `out_schema`.
  !> @param self Active `fserde_enum_meta`.
  !> @param out_schema Receives `fserde_json` schema object.
  !> @return `fortran_serde_ok` or error code.
  FUNCTION f2003_enum_to_schema(self, out_schema) RESULT(rc)
    CLASS(fserde_enum_meta), INTENT(IN) :: self
    TYPE(fserde_json), INTENT(INOUT) :: out_schema
    INTEGER(C_INT32_T) :: rc, rel_rc
    rel_rc = out_schema%release()
    rc = fortran_serde_enum_to_json_schema(self%handle, 0_C_INT32_T, &
        out_schema%handle)
    rc = fortran_serde_error_keep(rc, rel_rc)
  END FUNCTION f2003_enum_to_schema

  !> @brief Releases a `fserde_struct_meta` handle.
  !> @param self Target `fserde_struct_meta`.
  !> @return `fortran_serde_ok` or error code.
  FUNCTION f2003_struct_release(self) RESULT(rc)
    CLASS(fserde_struct_meta), INTENT(INOUT) :: self
    INTEGER(C_INT32_T) :: rc
    rc = fortran_serde_ok
    IF (self%handle > 0_C_INT32_T) THEN
      rc = fortran_serde_struct_free(self%handle)
      self%handle = 0_C_INT32_T
    END IF
  END FUNCTION f2003_struct_release

  !> @brief `FINAL` destructor for `fserde_struct_meta`.
  !> @param self Finalized `fserde_struct_meta`.
  SUBROUTINE f2003_struct_final(self)
    TYPE(fserde_struct_meta), INTENT(INOUT) :: self
    INTEGER(C_INT32_T) :: rc
    IF (self%handle > 0_C_INT32_T) THEN
      rc = fortran_serde_struct_free(self%handle)
      self%handle = 0_C_INT32_T
    END IF
  END SUBROUTINE f2003_struct_final

  !> @brief Creates a `TYPE, BIND(C)` reflection descriptor.
  !> @param self Target `fserde_struct_meta`.
  !> @param name Struct/table name.
  !> @param byte_size Total `sizeof` of the `TYPE, BIND(C)` struct.
  !> @param rename_all Container `fortran_serde_case_*` rule.
  !> @param deny_unknown Optional `.TRUE.` to reject unknown JSON fields.
  !> @return `fortran_serde_ok` or error code.
  FUNCTION f2003_struct_create(self, name, byte_size, rename_all, &
      deny_unknown) RESULT(rc)
    CLASS(fserde_struct_meta), INTENT(INOUT) :: self
    CHARACTER(LEN=*), INTENT(IN) :: name
    INTEGER(C_INT32_T), INTENT(IN) :: byte_size
    INTEGER(C_INT32_T), INTENT(IN) :: rename_all
    LOGICAL, INTENT(IN), OPTIONAL :: deny_unknown
    INTEGER(C_INT32_T) :: rc, ign, ideny
    ign = self%release()
    ideny = 0_C_INT32_T
    IF (PRESENT(deny_unknown)) THEN
      IF (deny_unknown) ideny = 1_C_INT32_T
    END IF
    rc = fortran_serde_struct_create(name, INT(LEN(name), C_INT32_T), &
        byte_size, rename_all, ideny, self%handle)
  END FUNCTION f2003_struct_create

  !> @brief Appends an offset-based field to `self`.
  !> @param self Active `fserde_struct_meta`.
  !> @param name Component name.
  !> @param kind `fortran_serde_fkind_*` discriminator.
  !> @param byte_offset Field offset from `fserde_byte_offset`.
  !> @param byte_size Field storage size in bytes.
  !> @param required `.TRUE.` when required during deserialization.
  !> @param out_field_idx Optional 1-based field index.
  !> @return `fortran_serde_ok` or error code.
  FUNCTION f2003_struct_add_field(self, name, kind, byte_offset, byte_size, &
      required, out_field_idx) RESULT(rc)
    CLASS(fserde_struct_meta), INTENT(IN) :: self
    CHARACTER(LEN=*), INTENT(IN) :: name
    INTEGER(C_INT32_T), INTENT(IN) :: kind
    INTEGER(C_INT32_T), INTENT(IN) :: byte_offset
    INTEGER(C_INT32_T), INTENT(IN) :: byte_size
    LOGICAL, INTENT(IN) :: required
    INTEGER(C_INT32_T), INTENT(OUT), OPTIONAL :: out_field_idx
    INTEGER(C_INT32_T) :: rc, ireq, fidx
    ireq = 0_C_INT32_T
    IF (required) ireq = 1_C_INT32_T
    rc = fortran_serde_struct_add_field(self%handle, name, &
        INT(LEN(name), C_INT32_T), kind, byte_offset, byte_size, ireq, fidx)
    IF (PRESENT(out_field_idx)) out_field_idx = fidx
  END FUNCTION f2003_struct_add_field

  !> @brief Marks 1-based `field_idx` as SQL `PRIMARY KEY`.
  !> @param self Active `fserde_struct_meta`.
  !> @param field_idx 1-based field index.
  !> @return `fortran_serde_ok` or error code.
  FUNCTION f2003_struct_set_pk(self, field_idx) RESULT(rc)
    CLASS(fserde_struct_meta), INTENT(IN) :: self
    INTEGER(C_INT32_T), INTENT(IN) :: field_idx
    INTEGER(C_INT32_T) :: rc
    rc = fortran_serde_struct_field_set_sql(self%handle, field_idx, &
        1_C_INT32_T, 0_C_INT32_T, ' ', 0_C_INT32_T, ' ', 0_C_INT32_T)
  END FUNCTION f2003_struct_set_pk

  !> @brief Links an `fserde_enum_meta` onto 1-based `field_idx`.
  !> @param self Active `fserde_struct_meta`.
  !> @param field_idx 1-based field index.
  !> @param enm Associated `fserde_enum_meta`.
  !> @param as_int Optional `.TRUE.` to serialize/bind enum as integer.
  !> @return `fortran_serde_ok` or error code.
  FUNCTION f2003_struct_set_enum_ref(self, field_idx, enm, as_int) RESULT(rc)
    CLASS(fserde_struct_meta), INTENT(IN) :: self
    INTEGER(C_INT32_T), INTENT(IN) :: field_idx
    TYPE(fserde_enum_meta), INTENT(IN) :: enm
    LOGICAL, INTENT(IN), OPTIONAL :: as_int
    INTEGER(C_INT32_T) :: rc, iint
    iint = 0_C_INT32_T
    IF (PRESENT(as_int)) THEN
      IF (as_int) iint = 1_C_INT32_T
    END IF
    rc = fortran_serde_struct_field_set_ref(self%handle, field_idx, &
        enm%handle, iint, 0_C_INT32_T, -1_C_INT32_T)
  END FUNCTION f2003_struct_set_enum_ref

  !> @brief Appends a deserialization/SQL alias onto 1-based `field_idx`.
  !> @param self Active `fserde_struct_meta`.
  !> @param field_idx 1-based field index.
  !> @param alias_str Alternative key/column name.
  !> @return `fortran_serde_ok` or error code.
  FUNCTION f2003_struct_add_alias(self, field_idx, alias_str) RESULT(rc)
    CLASS(fserde_struct_meta), INTENT(IN) :: self
    INTEGER(C_INT32_T), INTENT(IN) :: field_idx
    CHARACTER(LEN=*), INTENT(IN) :: alias_str
    INTEGER(C_INT32_T) :: rc
    rc = fortran_serde_struct_field_add_alias(self%handle, field_idx, &
        alias_str, INT(LEN(alias_str), C_INT32_T))
  END FUNCTION f2003_struct_add_alias

  !> @brief Serializes a `TYPE, BIND(C)` struct (`C_LOC`) into `out_json` DOM.
  !> @param self Active `fserde_struct_meta`.
  !> @param struct_ptr `C_LOC(instance)` pointer.
  !> @param out_json Receives owned `fserde_json` object.
  !> @return `fortran_serde_ok` or error code.
  FUNCTION f2003_struct_to_json_val(self, struct_ptr, out_json) RESULT(rc)
    CLASS(fserde_struct_meta), INTENT(IN) :: self
    TYPE(C_PTR), INTENT(IN) :: struct_ptr
    TYPE(fserde_json), INTENT(INOUT) :: out_json
    INTEGER(C_INT32_T) :: rc, rel_rc
    rel_rc = out_json%release()
    rc = fortran_serde_struct_to_json_val(self%handle, struct_ptr, &
        0_C_INT32_T, out_json%handle)
    rc = fortran_serde_error_keep(rc, rel_rc)
  END FUNCTION f2003_struct_to_json_val

  !> @brief Serializes a `TYPE, BIND(C)` struct (`C_LOC`) into an allocatable
  !> JSON string.
  !> @param self Active `fserde_struct_meta`.
  !> @param struct_ptr `C_LOC(instance)` pointer.
  !> @param out_str Allocated exact-length JSON string.
  !> @param mode Optional mode (`0` compact, `1` pretty, `2` JCS).
  !> @return `fortran_serde_ok` or error code.
  FUNCTION f2003_struct_to_json_str(self, struct_ptr, out_str, mode) RESULT(rc)
    CLASS(fserde_struct_meta), INTENT(IN) :: self
    TYPE(C_PTR), INTENT(IN) :: struct_ptr
    CHARACTER(LEN=:), ALLOCATABLE, INTENT(OUT) :: out_str
    INTEGER(C_INT32_T), INTENT(IN), OPTIONAL :: mode
    INTEGER(C_INT32_T) :: rc, f_rc, hj, imod, slen, olen
    imod = 0_C_INT32_T
    IF (PRESENT(mode)) imod = mode
    hj = 0_C_INT32_T
    rc = fortran_serde_struct_to_json_val(self%handle, struct_ptr, &
        0_C_INT32_T, hj)
    IF (rc /= fortran_serde_ok) THEN
      ALLOCATE(CHARACTER(LEN=0) :: out_str)
      RETURN
    END IF
    rc = fortran_serde_json_serialized_len(hj, imod, slen)
    IF (rc == fortran_serde_ok) THEN
      ALLOCATE(CHARACTER(LEN=slen) :: out_str)
      rc = fortran_serde_json_serialize(hj, imod, out_str, slen, olen)
    ELSE
      ALLOCATE(CHARACTER(LEN=0) :: out_str)
    END IF
    f_rc = fortran_serde_json_free(hj)
    rc = fortran_serde_error_keep(rc, f_rc)
  END FUNCTION f2003_struct_to_json_str

  !> @brief Deserializes JSON text into a `TYPE, BIND(C)` struct (`C_LOC`).
  !> @param self Active `fserde_struct_meta`.
  !> @param json_text Input JSON text.
  !> @param struct_ptr `C_LOC(instance)` target pointer.
  !> @return `fortran_serde_ok` or error code.
  FUNCTION f2003_struct_from_json_str(self, json_text, struct_ptr) RESULT(rc)
    CLASS(fserde_struct_meta), INTENT(IN) :: self
    CHARACTER(LEN=*), INTENT(IN) :: json_text
    TYPE(C_PTR), INTENT(IN) :: struct_ptr
    INTEGER(C_INT32_T) :: rc
    rc = fortran_serde_struct_from_json_str(self%handle, json_text, &
        INT(LEN(json_text), C_INT32_T), struct_ptr, 0_C_INT32_T)
  END FUNCTION f2003_struct_from_json_str

  !> @brief Serializes a contiguous array of `TYPE, BIND(C)` structs to `out_arr`.
  !> @param self Active `fserde_struct_meta`.
  !> @param base_ptr `C_LOC(arr(1))` base pointer.
  !> @param elem_stride Byte size per element (`0` uses `meta.byte_size`).
  !> @param count Number of elements.
  !> @param out_arr Receives owned `fserde_json` array.
  !> @return `fortran_serde_ok` or error code.
  FUNCTION f2003_struct_array_to_json(self, base_ptr, elem_stride, count, &
      out_arr) RESULT(rc)
    CLASS(fserde_struct_meta), INTENT(IN) :: self
    TYPE(C_PTR), INTENT(IN) :: base_ptr
    INTEGER(C_INT32_T), INTENT(IN) :: elem_stride
    INTEGER(C_INT32_T), INTENT(IN) :: count
    TYPE(fserde_json), INTENT(INOUT) :: out_arr
    INTEGER(C_INT32_T) :: rc, rel_rc
    rel_rc = out_arr%release()
    rc = fortran_serde_struct_array_to_json(self%handle, base_ptr, &
        elem_stride, 0_C_INT32_T, count, out_arr%handle)
    rc = fortran_serde_error_keep(rc, rel_rc)
  END FUNCTION f2003_struct_array_to_json

  !> @brief Deserializes `jarr` into a contiguous `TYPE, BIND(C)` struct array.
  !> @param self Active `fserde_struct_meta`.
  !> @param jarr Source `fserde_json` array.
  !> @param base_ptr `C_LOC(arr(1))` target pointer.
  !> @param elem_stride Byte size per element.
  !> @param max_elems Array capacity.
  !> @param out_count Receives hydrated element count.
  !> @return `fortran_serde_ok` or error code.
  FUNCTION f2003_struct_array_from_json(self, jarr, base_ptr, elem_stride, &
      max_elems, out_count) RESULT(rc)
    CLASS(fserde_struct_meta), INTENT(IN) :: self
    TYPE(fserde_json), INTENT(IN) :: jarr
    TYPE(C_PTR), INTENT(IN) :: base_ptr
    INTEGER(C_INT32_T), INTENT(IN) :: elem_stride
    INTEGER(C_INT32_T), INTENT(IN) :: max_elems
    INTEGER(C_INT32_T), INTENT(OUT) :: out_count
    INTEGER(C_INT32_T) :: rc
    rc = fortran_serde_struct_array_from_json(self%handle, jarr%handle, &
        base_ptr, elem_stride, 0_C_INT32_T, max_elems, out_count)
  END FUNCTION f2003_struct_array_from_json

  !> @brief Generates an OpenAPI 3.2 / Draft 2020-12 JSON Schema for `self`.
  !> @param self Active `fserde_struct_meta`.
  !> @param out_schema Receives owned `fserde_json` schema object.
  !> @return `fortran_serde_ok` or error code.
  FUNCTION f2003_struct_to_schema(self, out_schema) RESULT(rc)
    CLASS(fserde_struct_meta), INTENT(IN) :: self
    TYPE(fserde_json), INTENT(INOUT) :: out_schema
    INTEGER(C_INT32_T) :: rc, rel_rc
    rel_rc = out_schema%release()
    rc = fortran_serde_struct_to_json_schema(self%handle, out_schema%handle)
    rc = fortran_serde_error_keep(rc, rel_rc)
  END FUNCTION f2003_struct_to_schema

  !> @brief Generates dialect `CREATE TABLE` DDL into allocatable `out_ddl`.
  !> @param self Active `fserde_struct_meta`.
  !> @param dialect Target `fortran_serde_dialect_*`.
  !> @param out_ddl Allocated exact-length SQL DDL string.
  !> @return `fortran_serde_ok` or error code.
  FUNCTION f2003_struct_to_ddl(self, dialect, out_ddl) RESULT(rc)
    CLASS(fserde_struct_meta), INTENT(IN) :: self
    INTEGER(C_INT32_T), INTENT(IN) :: dialect
    CHARACTER(LEN=:), ALLOCATABLE, INTENT(OUT) :: out_ddl
    CHARACTER(LEN=4096) :: buf
    INTEGER(C_INT32_T) :: rc, olen
    rc = fortran_serde_sql_struct_to_ddl(dialect, self%handle, buf, &
        4096_C_INT32_T, olen)
    IF (rc == fortran_serde_ok) THEN
      out_ddl = buf(1:olen)
    ELSE
      ALLOCATE(CHARACTER(LEN=0) :: out_ddl)
    END IF
  END FUNCTION f2003_struct_to_ddl

  !> @brief Renders dialect DML (`INSERT`, `UPSERT`, `UPDATE`, `DELETE`,
  !> `SELECT_PK`, `SELECT_ALL`) into allocatable `out_sql`.
  !> @param self Active `fserde_struct_meta`.
  !> @param dialect Target `fortran_serde_dialect_*`.
  !> @param dml_op `fortran_serde_sql_dml_*` operation.
  !> @param struct_ptr `C_LOC(instance)` (or `C_NULL_PTR` for `SELECT_ALL`).
  !> @param out_sql Allocated exact-length parameterized SQL string.
  !> @return `fortran_serde_ok` or error code.
  FUNCTION f2003_struct_render_dml(self, dialect, dml_op, struct_ptr, &
      out_sql) RESULT(rc)
    CLASS(fserde_struct_meta), INTENT(IN) :: self
    INTEGER(C_INT32_T), INTENT(IN) :: dialect
    INTEGER(C_INT32_T), INTENT(IN) :: dml_op
    TYPE(C_PTR), INTENT(IN) :: struct_ptr
    CHARACTER(LEN=:), ALLOCATABLE, INTENT(OUT) :: out_sql
    CHARACTER(LEN=4096) :: buf
    INTEGER(C_INT32_T) :: rc, olen
    rc = fortran_serde_sql_struct_render_dml(dialect, dml_op, self%handle, &
        struct_ptr, 0_C_INT32_T, 0_C_INT32_T, buf, 4096_C_INT32_T, olen)
    IF (rc == fortran_serde_ok) THEN
      out_sql = buf(1:olen)
    ELSE
      ALLOCATE(CHARACTER(LEN=0) :: out_sql)
    END IF
  END FUNCTION f2003_struct_render_dml

  !> @brief Closes `self` if owned.
  !> @param self Target `fserde_sql_session`.
  !> @return `fortran_serde_ok` or error code.
  FUNCTION f2003_sql_close(self) RESULT(rc)
    CLASS(fserde_sql_session), INTENT(INOUT) :: self
    INTEGER(C_INT32_T) :: rc
    rc = fortran_serde_ok
    IF (C_ASSOCIATED(self%db_ptr)) THEN
      IF (self%owns_db) THEN
        rc = fortran_serde_sql_db_close(self%db_ptr)
      END IF
      self%db_ptr = C_NULL_PTR
      self%owns_db = .FALSE.
    END IF
  END FUNCTION f2003_sql_close

  !> @brief `FINAL` destructor for `fserde_sql_session`.
  !> @param self Finalized `fserde_sql_session`.
  SUBROUTINE f2003_sql_final(self)
    TYPE(fserde_sql_session), INTENT(INOUT) :: self
    INTEGER(C_INT32_T) :: rc
    IF (C_ASSOCIATED(self%db_ptr) .AND. self%owns_db) THEN
      rc = fortran_serde_sql_db_close(self%db_ptr)
    END IF
    self%db_ptr = C_NULL_PTR
    self%owns_db = .FALSE.
  END SUBROUTINE f2003_sql_final

  !> @brief Opens an owned `c-orm` database connection.
  !> @param self Target `fserde_sql_session`.
  !> @param url Connection URL (`":memory:"`, `"sqlite://..."`).
  !> @param dialect Optional SQL dialect.
  !> @return `fortran_serde_ok` or error code.
  FUNCTION f2003_sql_open(self, url, dialect) RESULT(rc)
    CLASS(fserde_sql_session), INTENT(INOUT) :: self
    CHARACTER(LEN=*), INTENT(IN) :: url
    INTEGER(C_INT32_T), INTENT(IN), OPTIONAL :: dialect
    INTEGER(C_INT32_T) :: rc, ign
    ign = self%close()
    IF (PRESENT(dialect)) self%dialect = dialect
    rc = fortran_serde_sql_db_open(url, INT(LEN(url), C_INT32_T), self%db_ptr)
    IF (rc == fortran_serde_ok) self%owns_db = .TRUE.
  END FUNCTION f2003_sql_open

  !> @brief Zero-copy borrows a `fortran_orm_db_t *` or `c_orm_db_t *` handle.
  !> @param self Target `fserde_sql_session`.
  !> @param orm_db_ptr Borrowed `fortran-orm` / `c-orm` connection pointer.
  !> @param dialect Optional SQL dialect.
  !> @return `fortran_serde_ok` or error code.
  FUNCTION f2003_sql_borrow_orm(self, orm_db_ptr, dialect) RESULT(rc)
    CLASS(fserde_sql_session), INTENT(INOUT) :: self
    TYPE(C_PTR), INTENT(IN) :: orm_db_ptr
    INTEGER(C_INT32_T), INTENT(IN), OPTIONAL :: dialect
    INTEGER(C_INT32_T) :: rc, ign
    ign = self%close()
    IF (PRESENT(dialect)) self%dialect = dialect
    rc = fortran_serde_sql_unwrap_fortran_orm_db(orm_db_ptr, self%db_ptr)
    self%owns_db = .FALSE.
  END FUNCTION f2003_sql_borrow_orm

  !> @brief Executes raw SQL text on `self`.
  !> @param self Active `fserde_sql_session`.
  !> @param sql_text SQL DDL/DML statement.
  !> @return `fortran_serde_ok` or error code.
  FUNCTION f2003_sql_exec(self, sql_text) RESULT(rc)
    CLASS(fserde_sql_session), INTENT(IN) :: self
    CHARACTER(LEN=*), INTENT(IN) :: sql_text
    INTEGER(C_INT32_T) :: rc
    rc = fortran_serde_sql_exec(self%db_ptr, sql_text, &
        INT(LEN(sql_text), C_INT32_T))
  END FUNCTION f2003_sql_exec

  !> @brief Generates and executes `CREATE TABLE` DDL for `meta` on `self`.
  !> @param self Active `fserde_sql_session`.
  !> @param meta Struct metadata.
  !> @return `fortran_serde_ok` or error code.
  FUNCTION f2003_sql_exec_ddl(self, meta) RESULT(rc)
    CLASS(fserde_sql_session), INTENT(IN) :: self
    TYPE(fserde_struct_meta), INTENT(IN) :: meta
    CHARACTER(LEN=:), ALLOCATABLE :: ddl
    INTEGER(C_INT32_T) :: rc
    rc = meta%to_ddl(self%dialect, ddl)
    IF (rc == fortran_serde_ok) rc = self%exec(ddl)
  END FUNCTION f2003_sql_exec_ddl

  !> @brief Executes `INSERT`, `UPSERT`, `UPDATE`, or `DELETE` for a single
  !> `TYPE, BIND(C)` struct (`C_LOC`) on `self`.
  !> @param self Active `fserde_sql_session`.
  !> @param dml_op `fortran_serde_sql_dml_*` (`0..3`).
  !> @param meta Struct metadata.
  !> @param struct_ptr `C_LOC(instance)` pointer.
  !> @return `fortran_serde_ok` or error code.
  FUNCTION f2003_sql_exec_struct(self, dml_op, meta, struct_ptr) RESULT(rc)
    CLASS(fserde_sql_session), INTENT(IN) :: self
    INTEGER(C_INT32_T), INTENT(IN) :: dml_op
    TYPE(fserde_struct_meta), INTENT(IN) :: meta
    TYPE(C_PTR), INTENT(IN) :: struct_ptr
    INTEGER(C_INT32_T) :: rc
    rc = fortran_serde_sql_struct_exec_dml(self%db_ptr, self%dialect, dml_op, &
        meta%handle, struct_ptr, 0_C_INT32_T)
  END FUNCTION f2003_sql_exec_struct

  !> @brief Hydrates a single `TYPE, BIND(C)` struct (`C_LOC`) from `sql_query`.
  !> @param self Active `fserde_sql_session`.
  !> @param sql_query SQL `SELECT` / `RETURNING` query.
  !> @param meta Struct metadata.
  !> @param struct_ptr `C_LOC(instance)` target pointer.
  !> @return `fortran_serde_ok`, `fortran_serde_error_not_found`, or error.
  FUNCTION f2003_sql_query_struct(self, sql_query, meta, struct_ptr) RESULT(rc)
    CLASS(fserde_sql_session), INTENT(IN) :: self
    CHARACTER(LEN=*), INTENT(IN) :: sql_query
    TYPE(fserde_struct_meta), INTENT(IN) :: meta
    TYPE(C_PTR), INTENT(IN) :: struct_ptr
    INTEGER(C_INT32_T) :: rc
    rc = fortran_serde_sql_query_struct(self%db_ptr, sql_query, &
        INT(LEN(sql_query), C_INT32_T), 0_C_INT32_T, meta%handle, struct_ptr, &
        0_C_INT32_T)
  END FUNCTION f2003_sql_query_struct

  !> @brief Bulk-persists a contiguous `TYPE, BIND(C)` struct array on `self`.
  !> @param self Active `fserde_sql_session`.
  !> @param is_upsert `.TRUE.` for dialect `UPSERT`, `.FALSE.` for `INSERT`.
  !> @param meta Struct metadata.
  !> @param base_ptr `C_LOC(arr(1))` pointer.
  !> @param elem_stride Byte stride per struct (`0` uses `meta.byte_size`).
  !> @param count Row count.
  !> @return `fortran_serde_ok` or error code.
  FUNCTION f2003_sql_bulk_structs(self, is_upsert, meta, base_ptr, &
      elem_stride, count) RESULT(rc)
    CLASS(fserde_sql_session), INTENT(IN) :: self
    LOGICAL, INTENT(IN) :: is_upsert
    TYPE(fserde_struct_meta), INTENT(IN) :: meta
    TYPE(C_PTR), INTENT(IN) :: base_ptr
    INTEGER(C_INT32_T), INTENT(IN) :: elem_stride
    INTEGER(C_INT32_T), INTENT(IN) :: count
    INTEGER(C_INT32_T) :: rc, iups
    iups = 0_C_INT32_T
    IF (is_upsert) iups = 1_C_INT32_T
    rc = fortran_serde_sql_struct_array_exec_bulk(self%db_ptr, self%dialect, &
        iups, 64_C_INT32_T, meta%handle, base_ptr, elem_stride, 0_C_INT32_T, &
        count)
  END FUNCTION f2003_sql_bulk_structs

  !> @brief Hydrates a `TYPE, BIND(C)` struct array (or counts rows when
  !> `C_ASSOCIATED(base_ptr)` is `.FALSE.` and `max_elems == 0`) from `sql_query`.
  !> @param self Active `fserde_sql_session`.
  !> @param sql_query SQL `SELECT` query.
  !> @param meta Struct metadata.
  !> @param base_ptr `C_LOC(arr(1))` or `C_NULL_PTR` for count-only pre-scan.
  !> @param elem_stride Byte stride per struct.
  !> @param max_elems Array capacity (`0` for count-only pre-scan).
  !> @param out_count Receives hydrated or total row count.
  !> @return `fortran_serde_ok` or error code.
  FUNCTION f2003_sql_query_structs(self, sql_query, meta, base_ptr, &
      elem_stride, max_elems, out_count) RESULT(rc)
    CLASS(fserde_sql_session), INTENT(IN) :: self
    CHARACTER(LEN=*), INTENT(IN) :: sql_query
    TYPE(fserde_struct_meta), INTENT(IN) :: meta
    TYPE(C_PTR), INTENT(IN) :: base_ptr
    INTEGER(C_INT32_T), INTENT(IN) :: elem_stride
    INTEGER(C_INT32_T), INTENT(IN) :: max_elems
    INTEGER(C_INT32_T), INTENT(OUT) :: out_count
    INTEGER(C_INT32_T) :: rc, istrict
    istrict = 1_C_INT32_T
    IF (.NOT. C_ASSOCIATED(base_ptr) .AND. max_elems == 0_C_INT32_T) THEN
      istrict = 0_C_INT32_T
    END IF
    rc = fortran_serde_sql_query_struct_array(self%db_ptr, sql_query, &
        INT(LEN(sql_query), C_INT32_T), 0_C_INT32_T, meta%handle, base_ptr, &
        elem_stride, 0_C_INT32_T, max_elems, istrict, out_count)
  END FUNCTION f2003_sql_query_structs

  !> @brief Hydrates a 64-bit integer scalar + `out_is_null` from `sql_query`.
  !> @param self Active `fserde_sql_session`.
  !> @param sql_query SQL `SELECT` query.
  !> @param out_val Receives hydrated `INTEGER(C_INT64_T)`.
  !> @param out_is_null Receives `.TRUE.` if SQL `NULL`, else `.FALSE.`.
  !> @return `fortran_serde_ok` or error code.
  FUNCTION f2003_sql_query_i64(self, sql_query, out_val, out_is_null) RESULT(rc)
    CLASS(fserde_sql_session), INTENT(IN) :: self
    CHARACTER(LEN=*), INTENT(IN) :: sql_query
    INTEGER(C_INT64_T), TARGET, INTENT(OUT) :: out_val
    LOGICAL, INTENT(OUT) :: out_is_null
    INTEGER(C_INT32_T) :: rc, inul
    inul = 0_C_INT32_T
    rc = fortran_serde_sql_query_scalar(self%db_ptr, sql_query, &
        INT(LEN(sql_query), C_INT32_T), 0_C_INT32_T, 1_C_INT32_T, &
        fortran_serde_fkind_i64, C_LOC(out_val), 8_C_INT32_T, 0_C_INT32_T, &
        inul)
    out_is_null = (inul /= 0_C_INT32_T)
  END FUNCTION f2003_sql_query_i64

END MODULE fortran_serde_f2003
