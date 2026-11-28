!> @file fortran_serde_f2018.f90
!> @module fortran_serde_f2018
!> @brief ISO/IEC 1539-1:2018 Fortran 2018 TS-29113 `CFI_cdesc_t` SDK featuring
!> `IMPLICIT NONE (TYPE, EXTERNAL)`, direct `CHARACTER(KIND=C_CHAR, LEN=*)`
!> descriptor interop, assumed-rank `DIMENSION(..)` strided array slices
!> (`A(1:N:2, :)`), and automatic `CFI_allocate` C-side allocation/hydration of
!> `ALLOCATABLE` scalar and `TYPE, BIND(C)` struct arrays from SQL and JSON.
MODULE fortran_serde_f2018
  USE, INTRINSIC :: ISO_C_BINDING
  USE fortran_serde_f2008
  IMPLICIT NONE (TYPE, EXTERNAL)
  PRIVATE

  PUBLIC :: INT8, INT16, INT32, INT64, REAL32, REAL64
  PUBLIC :: fortran_serde_ok, fortran_serde_error_not_found
  PUBLIC :: fortran_serde_error_validation_failed
  PUBLIC :: fortran_serde_error_unknown_enum_variant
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

  !> @type fserde2018_kv_row_t
  !> @brief Built-in `TYPE, BIND(C)` record demonstrating automatic C-side
  !> `CFI_allocate` hydration of `ALLOCATABLE` struct arrays from SQL and JSON.
  TYPE, BIND(C), PUBLIC :: fserde2018_kv_row_t
    !> @brief Primary-key row identifier.
    INTEGER(C_INT32_T) :: id
    !> @brief Enum status code.
    INTEGER(C_INT32_T) :: status
    !> @brief Double-precision metric value.
    REAL(C_DOUBLE) :: metric
  END TYPE fserde2018_kv_row_t

  INTERFACE
    !> @brief C89 CFI entry point parsing `CHARACTER(LEN=*)` JSON via `CFI_cdesc_t`.
    !> @param json_desc Rank-0 `CHARACTER(LEN=*)` descriptor.
    !> @param out_hval Receives positive 31-bit `JSON_VAL` handle.
    !> @return `fortran_serde_ok` or error code.
    FUNCTION cfi_json_parse(json_desc, out_hval) &
        BIND(C, NAME="fortran_serde_cfi_json_parse") RESULT(rc)
      IMPORT :: C_CHAR, C_INT, C_INT32_T
      IMPLICIT NONE (TYPE, EXTERNAL)
      CHARACTER(KIND=C_CHAR, LEN=*), INTENT(IN) :: json_desc
      INTEGER(C_INT32_T), INTENT(OUT) :: out_hval
      INTEGER(C_INT) :: rc
    END FUNCTION cfi_json_parse

    !> @brief C89 CFI entry point serializing JSON directly into `CHARACTER(LEN=*)`.
    !> @param hval `JSON_VAL` handle.
    !> @param mode `0` compact, `1` pretty, `2` canonical JCS.
    !> @param out_desc Destination `CHARACTER(LEN=*)` descriptor.
    !> @param out_len Receives serialized JSON byte length.
    !> @return `fortran_serde_ok` or error code.
    FUNCTION cfi_json_serialize(hval, mode, out_desc, out_len) &
        BIND(C, NAME="fortran_serde_cfi_json_serialize") RESULT(rc)
      IMPORT :: C_CHAR, C_INT, C_INT32_T
      IMPLICIT NONE (TYPE, EXTERNAL)
      INTEGER(C_INT32_T), VALUE :: hval
      INTEGER(C_INT32_T), VALUE :: mode
      CHARACTER(KIND=C_CHAR, LEN=*), INTENT(OUT) :: out_desc
      INTEGER(C_INT32_T), INTENT(OUT) :: out_len
      INTEGER(C_INT) :: rc
    END FUNCTION cfi_json_serialize

    !> @brief C89 CFI entry point serializing assumed-rank strided arrays to JSON.
    !> @param arr_desc Assumed-rank (`DIMENSION(..)`) numeric descriptor.
    !> @param out_hval Receives `JSON_VAL` handle.
    !> @return `fortran_serde_ok` or error code.
    FUNCTION cfi_array_to_json(arr_desc, out_hval) &
        BIND(C, NAME="fortran_serde_cfi_array_to_json") RESULT(rc)
      IMPORT :: C_INT, C_INT32_T
      IMPLICIT NONE (TYPE, EXTERNAL)
      TYPE(*), DIMENSION(..), INTENT(IN) :: arr_desc
      INTEGER(C_INT32_T), INTENT(OUT) :: out_hval
      INTEGER(C_INT) :: rc
    END FUNCTION cfi_array_to_json

    !> @brief C89 CFI entry point hydrating strided assumed-rank slices from JSON.
    !> @param hval Source `JSON_VAL` array handle.
    !> @param io_arr_desc Target assumed-rank numeric descriptor.
    !> @return `fortran_serde_ok` or error code.
    FUNCTION cfi_array_from_json_slice(hval, io_arr_desc) &
        BIND(C, NAME="fortran_serde_cfi_array_from_json") RESULT(rc)
      IMPORT :: C_INT, C_INT32_T
      IMPLICIT NONE (TYPE, EXTERNAL)
      INTEGER(C_INT32_T), VALUE :: hval
      TYPE(*), DIMENSION(..), INTENT(INOUT) :: io_arr_desc
      INTEGER(C_INT) :: rc
    END FUNCTION cfi_array_from_json_slice

    !> @brief C89 CFI entry point allocating & hydrating `REAL64(:), ALLOCATABLE`
    !> from JSON via `CFI_allocate`.
    !> @param hval Source `JSON_VAL` array handle.
    !> @param out_alloc Unallocated/allocated `REAL(C_DOUBLE)` allocatable array.
    !> @return `fortran_serde_ok` or error code.
    FUNCTION cfi_vec_f64_from_json_alloc(hval, out_alloc) &
        BIND(C, NAME="fortran_serde_cfi_array_from_json") RESULT(rc)
      IMPORT :: C_DOUBLE, C_INT, C_INT32_T
      IMPLICIT NONE (TYPE, EXTERNAL)
      INTEGER(C_INT32_T), VALUE :: hval
      REAL(C_DOUBLE), DIMENSION(:), ALLOCATABLE, INTENT(INOUT) :: out_alloc
      INTEGER(C_INT) :: rc
    END FUNCTION cfi_vec_f64_from_json_alloc

    !> @brief C89 CFI entry point persisting strided 1D/2D numeric slices to SQL.
    !> @param db_ptr Active `c_orm_db_t *`.
    !> @param sql_desc `CHARACTER(LEN=*)` `INSERT` SQL.
    !> @param arr_desc Assumed-rank strided numeric slice.
    !> @return `fortran_serde_ok` or error code.
    FUNCTION cfi_sql_insert_numeric(db_ptr, sql_desc, arr_desc) &
        BIND(C, NAME="fortran_serde_cfi_sql_insert_numeric") RESULT(rc)
      IMPORT :: C_CHAR, C_INT, C_PTR
      IMPLICIT NONE (TYPE, EXTERNAL)
      TYPE(C_PTR), VALUE :: db_ptr
      CHARACTER(KIND=C_CHAR, LEN=*), INTENT(IN) :: sql_desc
      TYPE(*), DIMENSION(..), INTENT(IN) :: arr_desc
      INTEGER(C_INT) :: rc
    END FUNCTION cfi_sql_insert_numeric

    !> @brief C89 CFI entry point allocating & hydrating `REAL64(:), ALLOCATABLE`
    !> directly from SQL via `CFI_allocate`.
    !> @param db_ptr Active `c_orm_db_t *`.
    !> @param sql_desc `CHARACTER(LEN=*)` `SELECT` SQL.
    !> @param out_alloc Target `REAL(C_DOUBLE), ALLOCATABLE` 1D array.
    !> @param out_count Receives hydrated element count.
    !> @return `fortran_serde_ok` or error code.
    FUNCTION cfi_sql_query_vec_f64_alloc(db_ptr, sql_desc, out_alloc, &
        out_count) BIND(C, NAME="fortran_serde_cfi_sql_query_vec_alloc") &
        RESULT(rc)
      IMPORT :: C_CHAR, C_DOUBLE, C_INT, C_INT32_T, C_PTR
      IMPLICIT NONE (TYPE, EXTERNAL)
      TYPE(C_PTR), VALUE :: db_ptr
      CHARACTER(KIND=C_CHAR, LEN=*), INTENT(IN) :: sql_desc
      REAL(C_DOUBLE), DIMENSION(:), ALLOCATABLE, INTENT(INOUT) :: out_alloc
      INTEGER(C_INT32_T), INTENT(OUT) :: out_count
      INTEGER(C_INT) :: rc
    END FUNCTION cfi_sql_query_vec_f64_alloc

    !> @brief C89 CFI entry point allocating & hydrating `INT32(:), ALLOCATABLE`
    !> directly from SQL via `CFI_allocate`.
    !> @param db_ptr Active `c_orm_db_t *`.
    !> @param sql_desc `CHARACTER(LEN=*)` `SELECT` SQL.
    !> @param out_alloc Target `INTEGER(C_INT32_T), ALLOCATABLE` 1D array.
    !> @param out_count Receives hydrated element count.
    !> @return `fortran_serde_ok` or error code.
    FUNCTION cfi_sql_query_vec_i32_alloc(db_ptr, sql_desc, out_alloc, &
        out_count) BIND(C, NAME="fortran_serde_cfi_sql_query_vec_alloc") &
        RESULT(rc)
      IMPORT :: C_CHAR, C_INT, C_INT32_T, C_PTR
      IMPLICIT NONE (TYPE, EXTERNAL)
      TYPE(C_PTR), VALUE :: db_ptr
      CHARACTER(KIND=C_CHAR, LEN=*), INTENT(IN) :: sql_desc
      INTEGER(C_INT32_T), DIMENSION(:), ALLOCATABLE, INTENT(INOUT) :: out_alloc
      INTEGER(C_INT32_T), INTENT(OUT) :: out_count
      INTEGER(C_INT) :: rc
    END FUNCTION cfi_sql_query_vec_i32_alloc

    !> @brief C89 CFI entry point bulk-persisting contiguous or strided struct
    !> array slices (`dtos(1:N:2)`) into SQL!
    !> @param db_ptr Active `c_orm_db_t *`.
    !> @param dialect Target SQL dialect.
    !> @param is_upsert Non-zero for `UPSERT`, `0` for `INSERT`.
    !> @param hmeta `STRUCT_META` handle.
    !> @param arr_desc Assumed-type rank-1/assumed-rank struct array slice.
    !> @return `fortran_serde_ok` or error code.
    FUNCTION cfi_sql_insert_structs(db_ptr, dialect, is_upsert, hmeta, &
        arr_desc) BIND(C, NAME="fortran_serde_cfi_sql_insert_structs") &
        RESULT(rc)
      IMPORT :: C_INT, C_INT32_T, C_PTR
      IMPLICIT NONE (TYPE, EXTERNAL)
      TYPE(C_PTR), VALUE :: db_ptr
      INTEGER(C_INT), VALUE :: dialect
      INTEGER(C_INT32_T), VALUE :: is_upsert
      INTEGER(C_INT32_T), VALUE :: hmeta
      TYPE(*), DIMENSION(..), INTENT(IN) :: arr_desc
      INTEGER(C_INT) :: rc
    END FUNCTION cfi_sql_insert_structs

    !> @brief C89 CFI entry point allocating & hydrating
    !> `TYPE(fserde2018_kv_row_t), ALLOCATABLE(:)` from SQL or JSON via
    !> `CFI_allocate`!
    !> @param db_ptr Active `c_orm_db_t *` (`C_NULL_PTR` when hydrating JSON).
    !> @param sql_desc `CHARACTER(LEN=*)` SQL query.
    !> @param harr_if_json `JSON_VAL` array handle when `db_ptr == C_NULL_PTR`.
    !> @param hmeta `STRUCT_META` handle.
    !> @param out_alloc Target `ALLOCATABLE` struct array.
    !> @param out_count Receives hydrated element count.
    !> @return `fortran_serde_ok` or error code.
    FUNCTION cfi_hydrate_kv_rows_alloc(db_ptr, sql_desc, harr_if_json, hmeta, &
        out_alloc, out_count) &
        BIND(C, NAME="fortran_serde_cfi_hydrate_structs_alloc") RESULT(rc)
      IMPORT :: C_CHAR, C_INT, C_INT32_T, C_PTR, fserde2018_kv_row_t
      IMPLICIT NONE (TYPE, EXTERNAL)
      TYPE(C_PTR), VALUE :: db_ptr
      CHARACTER(KIND=C_CHAR, LEN=*), INTENT(IN) :: sql_desc
      INTEGER(C_INT32_T), VALUE :: harr_if_json
      INTEGER(C_INT32_T), VALUE :: hmeta
      TYPE(fserde2018_kv_row_t), DIMENSION(:), ALLOCATABLE, INTENT(INOUT) :: &
          out_alloc
      INTEGER(C_INT32_T), INTENT(OUT) :: out_count
      INTEGER(C_INT) :: rc
    END FUNCTION cfi_hydrate_kv_rows_alloc
  END INTERFACE

  PUBLIC :: fserde2018_json_parse, fserde2018_json_serialize
  PUBLIC :: fserde2018_array_to_json, fserde2018_array_from_json_slice
  PUBLIC :: fserde2018_vec_from_json_alloc
  PUBLIC :: fserde2018_sql_insert_slice
  PUBLIC :: fserde2018_sql_query_vec_f64_alloc
  PUBLIC :: fserde2018_sql_query_vec_i32_alloc
  PUBLIC :: fserde2018_sql_insert_structs
  PUBLIC :: fserde2018_kv_row_meta_init
  PUBLIC :: fserde2018_hydrate_kv_rows_sql, fserde2018_hydrate_kv_rows_json

CONTAINS

  !> @brief Parses `CHARACTER(LEN=*)` JSON directly via `CFI_cdesc_t`.
  !> @param json_text Input `CHARACTER(LEN=*)` JSON text.
  !> @param out_jdoc Receives owned `fserde_json`.
  !> @return `fortran_serde_ok` or error code.
  FUNCTION fserde2018_json_parse(json_text, out_jdoc) RESULT(rc)
    CHARACTER(KIND=C_CHAR, LEN=*), INTENT(IN) :: json_text
    TYPE(fserde_json), INTENT(OUT) :: out_jdoc
    INTEGER(C_INT) :: rc
    rc = cfi_json_parse(json_text, out_jdoc%handle)
  END FUNCTION fserde2018_json_parse

  !> @brief Serializes `jdoc` directly into a `CHARACTER(LEN=*)` `CFI_cdesc_t`.
  !> @param jdoc Source `fserde_json`.
  !> @param out_buf Destination `CHARACTER(LEN=*)` buffer.
  !> @param out_len Receives serialized JSON byte length.
  !> @param mode Optional `0` compact, `1` pretty, `2` canonical JCS.
  !> @return `fortran_serde_ok` or error code.
  FUNCTION fserde2018_json_serialize(jdoc, out_buf, out_len, mode) RESULT(rc)
    TYPE(fserde_json), INTENT(IN) :: jdoc
    CHARACTER(KIND=C_CHAR, LEN=*), INTENT(OUT) :: out_buf
    INTEGER(C_INT32_T), INTENT(OUT) :: out_len
    INTEGER(C_INT32_T), INTENT(IN), OPTIONAL :: mode
    INTEGER(C_INT) :: rc
    INTEGER(C_INT32_T) :: m
    m = 0_C_INT32_T
    IF (PRESENT(mode)) m = mode
    rc = cfi_json_serialize(jdoc%handle, m, out_buf, out_len)
  END FUNCTION fserde2018_json_serialize

  !> @brief Serializes an assumed-rank (`1D`, `2D`, or `N-D`) contiguous or
  !> non-contiguous strided slice (`A(1:N:2, :)`) into `out_jval`.
  !> @param arr Assumed-rank `REAL64` or `INT32` array/slice.
  !> @param out_jval Receives owned `fserde_json`.
  !> @return `fortran_serde_ok` or error code.
  FUNCTION fserde2018_array_to_json(arr, out_jval) RESULT(rc)
    TYPE(*), DIMENSION(..), INTENT(IN) :: arr
    TYPE(fserde_json), INTENT(OUT) :: out_jval
    INTEGER(C_INT) :: rc
    rc = cfi_array_to_json(arr, out_jval%handle)
  END FUNCTION fserde2018_array_to_json

  !> @brief Hydrates a 1D/2D strided slice (`A(1:N:2, :)`) from `jval`.
  !> @param jval Source `fserde_json` array.
  !> @param io_slice Target strided numeric array/slice.
  !> @return `fortran_serde_ok` or error code.
  FUNCTION fserde2018_array_from_json_slice(jval, io_slice) RESULT(rc)
    TYPE(fserde_json), INTENT(IN) :: jval
    TYPE(*), DIMENSION(..), INTENT(INOUT) :: io_slice
    INTEGER(C_INT) :: rc
    rc = cfi_array_from_json_slice(jval%handle, io_slice)
  END FUNCTION fserde2018_array_from_json_slice

  !> @brief Allocates (via C `CFI_allocate`!) and hydrates `out_vec(:)` from `jarr`.
  !> @param jarr Source `fserde_json` array.
  !> @param out_vec Unallocated/allocated `REAL(C_DOUBLE), ALLOCATABLE(:)`.
  !> @return `fortran_serde_ok` or error code.
  FUNCTION fserde2018_vec_from_json_alloc(jarr, out_vec) RESULT(rc)
    TYPE(fserde_json), INTENT(IN) :: jarr
    REAL(C_DOUBLE), DIMENSION(:), ALLOCATABLE, INTENT(INOUT) :: out_vec
    INTEGER(C_INT) :: rc
    IF (ALLOCATED(out_vec)) DEALLOCATE(out_vec)
    rc = cfi_vec_f64_from_json_alloc(jarr%handle, out_vec)
  END FUNCTION fserde2018_vec_from_json_alloc

  !> @brief Persists an assumed-rank 1D/2D strided numeric slice (`A(1:10:2,:)`)
  !> into `sess`.
  !> @param sess Active `fserde_sql_session`.
  !> @param sql_ins Parameterized `INSERT` SQL.
  !> @param arr_slice 1D or 2D strided `REAL64`/`INT32` slice.
  !> @return `fortran_serde_ok` or error code.
  FUNCTION fserde2018_sql_insert_slice(sess, sql_ins, arr_slice) RESULT(rc)
    TYPE(fserde_sql_session), INTENT(IN) :: sess
    CHARACTER(KIND=C_CHAR, LEN=*), INTENT(IN) :: sql_ins
    TYPE(*), DIMENSION(..), INTENT(IN) :: arr_slice
    INTEGER(C_INT) :: rc
    rc = cfi_sql_insert_numeric(sess%db_ptr, sql_ins, arr_slice)
  END FUNCTION fserde2018_sql_insert_slice

  !> @brief Allocates and hydrates a `REAL(C_DOUBLE), ALLOCATABLE(:)` vector
  !> directly from a SQL `SELECT` query via C `CFI_allocate`.
  !> @param sess Active `fserde_sql_session`.
  !> @param sql_sel Single-column `SELECT` SQL.
  !> @param out_vec Target `ALLOCATABLE` `REAL(C_DOUBLE)` vector.
  !> @param out_count Optional hydrated count.
  !> @return `fortran_serde_ok` or error code.
  FUNCTION fserde2018_sql_query_vec_f64_alloc(sess, sql_sel, out_vec, &
      out_count) RESULT(rc)
    TYPE(fserde_sql_session), INTENT(IN) :: sess
    CHARACTER(KIND=C_CHAR, LEN=*), INTENT(IN) :: sql_sel
    REAL(C_DOUBLE), DIMENSION(:), ALLOCATABLE, INTENT(INOUT) :: out_vec
    INTEGER(C_INT32_T), INTENT(OUT), OPTIONAL :: out_count
    INTEGER(C_INT) :: rc
    INTEGER(C_INT32_T) :: cnt
    rc = cfi_sql_query_vec_f64_alloc(sess%db_ptr, sql_sel, out_vec, cnt)
    IF (PRESENT(out_count)) out_count = cnt
  END FUNCTION fserde2018_sql_query_vec_f64_alloc

  !> @brief Allocates and hydrates an `INTEGER(C_INT32_T), ALLOCATABLE(:)`
  !> vector directly from a SQL `SELECT` query via C `CFI_allocate`.
  !> @param sess Active `fserde_sql_session`.
  !> @param sql_sel Single-column `SELECT` SQL.
  !> @param out_vec Target `ALLOCATABLE` `INTEGER(C_INT32_T)` vector.
  !> @param out_count Optional hydrated count.
  !> @return `fortran_serde_ok` or error code.
  FUNCTION fserde2018_sql_query_vec_i32_alloc(sess, sql_sel, out_vec, &
      out_count) RESULT(rc)
    TYPE(fserde_sql_session), INTENT(IN) :: sess
    CHARACTER(KIND=C_CHAR, LEN=*), INTENT(IN) :: sql_sel
    INTEGER(C_INT32_T), DIMENSION(:), ALLOCATABLE, INTENT(INOUT) :: out_vec
    INTEGER(C_INT32_T), INTENT(OUT), OPTIONAL :: out_count
    INTEGER(C_INT) :: rc
    INTEGER(C_INT32_T) :: cnt
    rc = cfi_sql_query_vec_i32_alloc(sess%db_ptr, sql_sel, out_vec, cnt)
    IF (PRESENT(out_count)) out_count = cnt
  END FUNCTION fserde2018_sql_query_vec_i32_alloc

  !> @brief Bulk-persists any contiguous or strided `TYPE, BIND(C)` struct array
  !> slice (`dtos(1:N:2)`) into `sess`!
  !> @param sess Active `fserde_sql_session`.
  !> @param smeta Struct reflection descriptor.
  !> @param struct_slice Contiguous or strided rank-1 struct array slice.
  !> @param upsert Optional `.TRUE.` for dialect `UPSERT` (default `.TRUE.`).
  !> @return `fortran_serde_ok` or error code.
  FUNCTION fserde2018_sql_insert_structs(sess, smeta, struct_slice, upsert) &
      RESULT(rc)
    TYPE(fserde_sql_session), INTENT(IN) :: sess
    TYPE(fserde_struct_meta), INTENT(IN) :: smeta
    TYPE(*), DIMENSION(..), INTENT(IN) :: struct_slice
    LOGICAL, INTENT(IN), OPTIONAL :: upsert
    INTEGER(C_INT) :: rc
    INTEGER(C_INT32_T) :: ups
    ups = 1_C_INT32_T
    IF (PRESENT(upsert)) THEN
      IF (.NOT. upsert) ups = 0_C_INT32_T
    END IF
    rc = cfi_sql_insert_structs(sess%db_ptr, sess%dialect, ups, smeta%handle, &
        struct_slice)
  END FUNCTION fserde2018_sql_insert_structs

  !> @brief Builds reflection metadata for `fserde2018_kv_row_t` (with optional
  !> `enum_meta` attached to `status`).
  !> @param table_name SQL table / struct identifier.
  !> @param out_smeta Receives configured `fserde_struct_meta`.
  !> @param enum_meta Optional `fserde_enum_meta` for `status`.
  !> @return `fortran_serde_ok` or error code.
  FUNCTION fserde2018_kv_row_meta_init(table_name, out_smeta, enum_meta) &
      RESULT(rc)
    CHARACTER(LEN=*), INTENT(IN) :: table_name
    TYPE(fserde_struct_meta), INTENT(INOUT) :: out_smeta
    TYPE(fserde_enum_meta), INTENT(IN), OPTIONAL :: enum_meta
    TYPE(fserde2018_kv_row_t), TARGET :: proto
    INTEGER(C_INT) :: rc
    INTEGER(C_INT32_T) :: f_id, f_st, f_mt
    rc = out_smeta%create(table_name, 16_C_INT32_T, fortran_serde_case_snakecase)
    IF (rc /= fortran_serde_ok) RETURN
    rc = out_smeta%add_field('id', fortran_serde_fkind_i32, &
        fserde_byte_offset(C_LOC(proto), C_LOC(proto%id)), 4_C_INT32_T, &
        .TRUE., f_id)
    IF (rc == fortran_serde_ok) rc = out_smeta%set_pk(f_id)
    IF (rc == fortran_serde_ok) THEN
      IF (PRESENT(enum_meta)) THEN
        rc = out_smeta%add_field('status', fortran_serde_fkind_enum, &
            fserde_byte_offset(C_LOC(proto), C_LOC(proto%status)), &
            4_C_INT32_T, .TRUE., f_st)
        IF (rc == fortran_serde_ok) rc = out_smeta%set_enum_ref(f_st, enum_meta)
      ELSE
        rc = out_smeta%add_field('status', fortran_serde_fkind_i32, &
            fserde_byte_offset(C_LOC(proto), C_LOC(proto%status)), &
            4_C_INT32_T, .TRUE., f_st)
      END IF
    END IF
    IF (rc == fortran_serde_ok) THEN
      rc = out_smeta%add_field('metric', fortran_serde_fkind_f64, &
          fserde_byte_offset(C_LOC(proto), C_LOC(proto%metric)), &
          8_C_INT32_T, .TRUE., f_mt)
    END IF
  END FUNCTION fserde2018_kv_row_meta_init

  !> @brief Allocates and hydrates `TYPE(fserde2018_kv_row_t), ALLOCATABLE(:)`
  !> directly from a SQL `SELECT` query via C `CFI_allocate`!
  !> @param sess Active `fserde_sql_session`.
  !> @param sql_sel SQL `SELECT` query.
  !> @param smeta `fserde_struct_meta` for `fserde2018_kv_row_t`.
  !> @param out_rows Target `ALLOCATABLE` struct array.
  !> @param out_count Optional hydrated count.
  !> @return `fortran_serde_ok` or error code.
  FUNCTION fserde2018_hydrate_kv_rows_sql(sess, sql_sel, smeta, out_rows, &
      out_count) RESULT(rc)
    TYPE(fserde_sql_session), INTENT(IN) :: sess
    CHARACTER(KIND=C_CHAR, LEN=*), INTENT(IN) :: sql_sel
    TYPE(fserde_struct_meta), INTENT(IN) :: smeta
    TYPE(fserde2018_kv_row_t), DIMENSION(:), ALLOCATABLE, INTENT(INOUT) :: &
        out_rows
    INTEGER(C_INT32_T), INTENT(OUT), OPTIONAL :: out_count
    INTEGER(C_INT) :: rc
    INTEGER(C_INT32_T) :: cnt
    rc = cfi_hydrate_kv_rows_alloc(sess%db_ptr, sql_sel, 0_C_INT32_T, &
        smeta%handle, out_rows, cnt)
    IF (PRESENT(out_count)) out_count = cnt
  END FUNCTION fserde2018_hydrate_kv_rows_sql

  !> @brief Allocates and hydrates `TYPE(fserde2018_kv_row_t), ALLOCATABLE(:)`
  !> directly from a `JSONArray` (`jarr`) via C `CFI_allocate`!
  !> @param jarr Source `fserde_json` (`JSONArray`).
  !> @param smeta `fserde_struct_meta` for `fserde2018_kv_row_t`.
  !> @param out_rows Target `ALLOCATABLE` struct array.
  !> @param out_count Optional hydrated count.
  !> @return `fortran_serde_ok` or error code.
  FUNCTION fserde2018_hydrate_kv_rows_json(jarr, smeta, out_rows, out_count) &
      RESULT(rc)
    TYPE(fserde_json), INTENT(IN) :: jarr
    TYPE(fserde_struct_meta), INTENT(IN) :: smeta
    TYPE(fserde2018_kv_row_t), DIMENSION(:), ALLOCATABLE, INTENT(INOUT) :: &
        out_rows
    INTEGER(C_INT32_T), INTENT(OUT), OPTIONAL :: out_count
    INTEGER(C_INT) :: rc
    INTEGER(C_INT32_T) :: cnt
    rc = cfi_hydrate_kv_rows_alloc(C_NULL_PTR, '', jarr%handle, smeta%handle, &
        out_rows, cnt)
    IF (PRESENT(out_count)) out_count = cnt
  END FUNCTION fserde2018_hydrate_kv_rows_json

END MODULE fortran_serde_f2018
