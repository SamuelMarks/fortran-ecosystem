!> @file fortran_serde_f95.f95
!> @module fortran_serde_f95
!> @brief Fortran 95 (ISO/IEC 1539-1:1997) Idiomatic Module SDK compiled under
!> strict `-std=f95`, featuring default derived-type component initialization
!> (`handle = 0`), `PURE` & `ELEMENTAL` enum<->string and status/JSON-type
!> predicates across arbitrary-rank arrays, and `FORALL` batch matrix/SOA
!> helpers.
MODULE fortran_serde_f95
  USE fortran_serde_f90
  IMPLICIT NONE
  PRIVATE

  INTEGER, PARAMETER, PUBLIC :: fserde95_max_variants = 16
  INTEGER, PARAMETER, PUBLIC :: fserde95_wire_len = 24

  !> @type fserde95_handle_t
  !> @brief Fortran 95 handle wrapper with default component initialization.
  TYPE, PUBLIC :: fserde95_handle_t
    !> @brief Default-initialized 31-bit handle (`0` when inactive).
    INTEGER :: handle = 0
    !> @brief Last operation status code (`0` on success).
    INTEGER :: last_err = 0
  END TYPE fserde95_handle_t

  !> @type fserde95_enum_table_t
  !> @brief Pure in-memory enum wire table with default component initialization
  !> enabling `PURE` and `ELEMENTAL` enum<->string conversion across N-D arrays!
  TYPE, PUBLIC :: fserde95_enum_table_t
    !> @brief Count of registered variants (`0..fserde95_max_variants`).
    INTEGER :: n_variants = 0
    !> @brief Fallback `@serde(other)` integer code when `has_other` is `.TRUE.`.
    INTEGER :: other_code = -999999
    !> @brief `.TRUE.` when an `@serde(other)` fallback variant is active.
    LOGICAL :: has_other = .FALSE.
    !> @brief Registered enumerator integer codes.
    INTEGER, DIMENSION(fserde95_max_variants) :: codes = 0
    !> @brief Registered fixed-width wire strings corresponding to `codes`.
    CHARACTER(LEN=fserde95_wire_len), DIMENSION(fserde95_max_variants) :: &
        wires = ''
  END TYPE fserde95_enum_table_t

  PUBLIC :: fserde95_is_ok, fserde95_is_json_container
  PUBLIC :: fserde95_pure_enum_add, fserde95_pure_enum_to_str
  PUBLIC :: fserde95_pure_enum_from_str
  PUBLIC :: fserde95_forall_scale_matrix, fserde95_roundtrip_soa_sql_json

CONTAINS

  !> @brief `PURE ELEMENTAL` predicate returning `.TRUE.` when status code == 0.
  !> @param err_code Status integer (scalar or any-rank array).
  !> @return `.TRUE.` if `err_code == 0`, `.FALSE.` otherwise.
  PURE ELEMENTAL FUNCTION fserde95_is_ok(err_code) RESULT(ok)
    INTEGER, INTENT(IN) :: err_code
    LOGICAL :: ok
    ok = (err_code == 0)
  END FUNCTION fserde95_is_ok

  !> @brief `PURE ELEMENTAL` predicate testing if a JSON node kind is an Object
  !> (`4`) or Array (`5`).
  !> @param json_type JSON type discriminator (scalar or any-rank array).
  !> @return `.TRUE.` for JSONObject/JSONArray, `.FALSE.` otherwise.
  PURE ELEMENTAL FUNCTION fserde95_is_json_container(json_type) RESULT(is_c)
    INTEGER, INTENT(IN) :: json_type
    LOGICAL :: is_c
    is_c = (json_type == 4 .OR. json_type == 5)
  END FUNCTION fserde95_is_json_container

  !> @brief `PURE` mutator registering a `(code, wire)` pair in `tbl`.
  !> @param tbl Pure enum table (default-initialized to `n_variants = 0`).
  !> @param code Enumerator integer value.
  !> @param wire Wire string representation.
  !> @param is_other Optional `.TRUE.` to designate fallback code.
  !> @param out_err Receives `0` or `25` (`BUFFER_TOO_SMALL`).
  PURE SUBROUTINE fserde95_pure_enum_add(tbl, code, wire, out_err, is_other)
    TYPE(fserde95_enum_table_t), INTENT(INOUT) :: tbl
    INTEGER, INTENT(IN) :: code
    CHARACTER(LEN=*), INTENT(IN) :: wire
    INTEGER, INTENT(OUT) :: out_err
    LOGICAL, INTENT(IN), OPTIONAL :: is_other
    IF (tbl%n_variants >= fserde95_max_variants) THEN
      out_err = 25
      RETURN
    END IF
    tbl%n_variants = tbl%n_variants + 1
    tbl%codes(tbl%n_variants) = code
    tbl%wires(tbl%n_variants) = wire
    IF (PRESENT(is_other)) THEN
      IF (is_other) THEN
        tbl%has_other = .TRUE.
        tbl%other_code = code
      END IF
    END IF
    out_err = 0
  END SUBROUTINE fserde95_pure_enum_add

  !> @brief `PURE ELEMENTAL` enum -> wire string converter usable across 1D/2D/3D
  !> Fortran 95 arrays and `WHERE` / `FORALL` constructs!
  !> @param tbl Pure enum lookup table.
  !> @param code Enumerator integer code (scalar or any-rank array).
  !> @return Blank-padded wire string (`'<INVALID>'` if unrecognized).
  PURE ELEMENTAL FUNCTION fserde95_pure_enum_to_str(tbl, code) RESULT(wire)
    TYPE(fserde95_enum_table_t), INTENT(IN) :: tbl
    INTEGER, INTENT(IN) :: code
    CHARACTER(LEN=fserde95_wire_len) :: wire
    INTEGER :: i
    wire = '<INVALID>'
    DO i = 1, tbl%n_variants
      IF (tbl%codes(i) == code) THEN
        wire = tbl%wires(i)
        RETURN
      END IF
    END DO
  END FUNCTION fserde95_pure_enum_to_str

  !> @brief `PURE ELEMENTAL` wire string -> enum code parser usable across
  !> arbitrary-rank `CHARACTER` arrays!
  !> @param tbl Pure enum lookup table.
  !> @param wire Input wire string (scalar or any-rank array).
  !> @return Matched enumerator integer (or `other_code` / `-1` on unknown).
  PURE ELEMENTAL FUNCTION fserde95_pure_enum_from_str(tbl, wire) RESULT(code)
    TYPE(fserde95_enum_table_t), INTENT(IN) :: tbl
    CHARACTER(LEN=*), INTENT(IN) :: wire
    INTEGER :: code
    INTEGER :: i
    DO i = 1, tbl%n_variants
      IF (TRIM(tbl%wires(i)) == TRIM(wire)) THEN
        code = tbl%codes(i)
        RETURN
      END IF
    END DO
    IF (tbl%has_other) THEN
      code = tbl%other_code
    ELSE
      code = -1
    END IF
  END FUNCTION fserde95_pure_enum_from_str

  !> @brief `PURE` Fortran 95 `FORALL` 2D matrix affine transform helper prior
  !> to SQL/JSON matrix persistence.
  !> @param src Source 2D DOUBLE PRECISION matrix.
  !> @param scale Multiplicative factor.
  !> @param bias Additive offset.
  !> @param dst Transformed 2D DOUBLE PRECISION matrix.
  PURE SUBROUTINE fserde95_forall_scale_matrix(src, scale, bias, dst)
    DOUBLE PRECISION, DIMENSION(:, :), INTENT(IN) :: src
    DOUBLE PRECISION, INTENT(IN) :: scale
    DOUBLE PRECISION, INTENT(IN) :: bias
    DOUBLE PRECISION, DIMENSION(:, :), INTENT(OUT) :: dst
    INTEGER :: r, c
    FORALL (r = 1:SIZE(src, 1), c = 1:SIZE(src, 2))
      dst(r, c) = src(r, c) * scale + bias
    END FORALL
  END SUBROUTINE fserde95_forall_scale_matrix

  !> @brief End-to-end Fortran 95 helper persisting SOA parallel columns
  !> `(ids, enums, names)` to SQLite and serializing hydrated rows to JSON.
  !> @param ids SOA integer ID column.
  !> @param enums SOA enum status column.
  !> @param names SOA fixed-length character column.
  !> @param enm Registered `fserde90_enum_t` descriptor.
  !> @param out_json Destination JSON array text buffer.
  !> @param out_len Receives JSON byte length.
  !> @param out_status Receives `fserde95_handle_t` with `last_err`.
  !> @param table_name Optional SQL table name (defaults to `'f95_items'`).
  SUBROUTINE fserde95_roundtrip_soa_sql_json(ids, enums, names, enm, &
      out_json, out_len, out_status, table_name)
    INTEGER, DIMENSION(:), TARGET, INTENT(INOUT) :: ids
    INTEGER, DIMENSION(:), TARGET, INTENT(INOUT) :: enums
    CHARACTER(LEN=*), DIMENSION(:), TARGET, INTENT(INOUT) :: names
    TYPE(fserde90_enum_t), INTENT(IN) :: enm
    CHARACTER(LEN=*), INTENT(OUT) :: out_json
    INTEGER, INTENT(OUT) :: out_len
    TYPE(fserde95_handle_t), INTENT(OUT) :: out_status
    CHARACTER(LEN=*), INTENT(IN), OPTIONAL :: table_name
    TYPE(fserde90_record_t) :: rec
    TYPE(fserde90_sql_t) :: sess
    TYPE(fserde90_json_t) :: jarr
    TYPE(fserde90_err_t) :: err, cerr
    CHARACTER(LEN=64) :: tname
    INTEGER :: nrows, hyd_rows

    nrows = SIZE(ids)
    out_len = 0
    tname = 'f95_items'
    IF (PRESENT(table_name)) tname = table_name
    CALL fserde90_rec_new(TRIM(tname), rec, err)
    IF (.NOT. fserde95_is_ok(err%code)) THEN
      out_status%last_err = err%code
      RETURN
    END IF
    CALL fserde90_rec_add_i32(rec, 'id', ids, err, is_pk=.TRUE., is_soa=.TRUE.)
    CALL fserde90_rec_add_i32(rec, 'status', enums, err, enum_meta=enm, &
        is_soa=.TRUE.)
    CALL fserde90_rec_add_char(rec, 'name', names(1), err, is_soa=.TRUE.)
    CALL fserde90_sql_open(':memory:', sess, err)
    IF (.NOT. fserde95_is_ok(err%code)) THEN
      out_status%last_err = err%code
      RETURN
    END IF
    CALL fserde90_to_sql(sess, rec, 0, err)
    IF (fserde95_is_ok(err%code)) THEN
      CALL fserde90_to_sql(sess, rec, nrows, .TRUE., err)
    END IF
    IF (fserde95_is_ok(err%code)) THEN
      FORALL (hyd_rows = 1:nrows)
        ids(hyd_rows) = 0
      END FORALL
      CALL fserde90_from_sql(sess, 'SELECT id, status, name FROM ' &
          // TRIM(tname) // ' ORDER BY id', rec, nrows, hyd_rows, err)
    END IF
    IF (fserde95_is_ok(err%code)) THEN
      CALL fserde90_to_json(rec, hyd_rows, jarr, err)
      IF (fserde95_is_ok(err%code)) THEN
        out_status%handle = jarr%handle
        CALL fserde90_to_json(jarr, out_json, out_len, err)
        CALL fserde90_free_json(jarr, cerr)
        out_status%handle = 0
      END IF
    END IF
    CALL fserde90_sql_close(sess, cerr)
    out_status%last_err = err%code
  END SUBROUTINE fserde95_roundtrip_soa_sql_json

END MODULE fortran_serde_f95
