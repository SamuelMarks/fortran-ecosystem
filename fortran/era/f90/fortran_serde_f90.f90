!> @file fortran_serde_f90.f90
!> @module fortran_serde_f90
!> @brief Fortran 90 (ISO/IEC 1539:1991) Idiomatic Module SDK providing
!> encapsulated handle derived types, generic overloaded JSON/Record/Enum/SQL
!> procedures, dynamic array hydration, and OPTIONAL dialect/case arguments.
MODULE fortran_serde_f90
  IMPLICIT NONE
  PRIVATE

  INTEGER, PARAMETER, PUBLIC :: fserde90_ok = 0
  INTEGER, PARAMETER, PUBLIC :: fserde90_case_none = 0
  INTEGER, PARAMETER, PUBLIC :: fserde90_case_camel = 4
  INTEGER, PARAMETER, PUBLIC :: fserde90_case_snake = 5
  INTEGER, PARAMETER, PUBLIC :: fserde90_dialect_sqlite = 0
  INTEGER, PARAMETER, PUBLIC :: fserde90_dialect_postgres = 1
  INTEGER, PARAMETER, PUBLIC :: fserde90_dialect_mysql = 2
  INTEGER, PARAMETER, PUBLIC :: fserde90_dialect_db2 = 3
  INTEGER, PARAMETER, PUBLIC :: fserde90_dialect_odbc = 4
  INTEGER, PARAMETER, PUBLIC :: fserde90_fkind_i32 = 3
  INTEGER, PARAMETER, PUBLIC :: fserde90_fkind_f64 = 7
  INTEGER, PARAMETER, PUBLIC :: fserde90_fkind_bool = 8
  INTEGER, PARAMETER, PUBLIC :: fserde90_fkind_fstr = 9
  INTEGER, PARAMETER, PUBLIC :: fserde90_fkind_enum = 15

  !> @type fserde90_err_t
  !> @brief Encapsulated Fortran 90 status code wrapper.
  TYPE, PUBLIC :: fserde90_err_t
    !> @brief Canonical `fortran_serde_error_t` integer code (`0` = OK).
    INTEGER :: code
  END TYPE fserde90_err_t

  !> @type fserde90_json_t
  !> @brief Encapsulated 31-bit JSON DOM handle for Fortran 90.
  TYPE, PUBLIC :: fserde90_json_t
    !> @brief Positive 31-bit `JSON_VAL` handle (`0` when unallocated).
    INTEGER :: handle
  END TYPE fserde90_json_t

  !> @type fserde90_record_t
  !> @brief Encapsulated STRUCT_META + RECORD_BINDING handle pair.
  TYPE, PUBLIC :: fserde90_record_t
    !> @brief Positive 31-bit `STRUCT_META` reflection handle.
    INTEGER :: hmeta
    !> @brief Positive 31-bit `RECORD_BINDING` slot handle.
    INTEGER :: hrec
  END TYPE fserde90_record_t

  !> @type fserde90_enum_t
  !> @brief Encapsulated 31-bit ENUM_META handle for Fortran 90.
  TYPE, PUBLIC :: fserde90_enum_t
    !> @brief Positive 31-bit `ENUM_META` reflection handle.
    INTEGER :: handle
  END TYPE fserde90_enum_t

  !> @type fserde90_sql_t
  !> @brief Encapsulated 1-based SQL connection slot and default dialect.
  TYPE, PUBLIC :: fserde90_sql_t
    !> @brief 1-based C89 F90 database slot index.
    INTEGER :: db_slot
    !> @brief Target SQL dialect code (`0..4`).
    INTEGER :: dialect
  END TYPE fserde90_sql_t

  INTERFACE
    !> @brief Initializes C89 serde allocators.
    !> @param ierr Status output.
    SUBROUTINE fserde_f90_init(ierr)
      INTEGER, INTENT(OUT) :: ierr
    END SUBROUTINE fserde_f90_init

    !> @brief Releases all handles, registries, and F90 DB slots.
    !> @param ierr Status output.
    SUBROUTINE fserde_f90_cleanup(ierr)
      INTEGER, INTENT(OUT) :: ierr
    END SUBROUTINE fserde_f90_cleanup

    !> @brief Releases a 31-bit handle.
    !> @param ihnd Handle to release.
    !> @param ierr Status output.
    SUBROUTINE fserde_f90_free(ihnd, ierr)
      INTEGER, INTENT(IN) :: ihnd
      INTEGER, INTENT(OUT) :: ierr
    END SUBROUTINE fserde_f90_free

    !> @brief Formats a status code into `sout`.
    !> @param icod Error code.
    !> @param sout Output message buffer.
    !> @param olen Output message length.
    !> @param ierr Status output.
    SUBROUTINE fserde_f90_error(icod, sout, olen, ierr)
      INTEGER, INTENT(IN) :: icod
      CHARACTER(LEN=*), INTENT(OUT) :: sout
      INTEGER, INTENT(OUT) :: olen
      INTEGER, INTENT(OUT) :: ierr
    END SUBROUTINE fserde_f90_error

    !> @brief Parses JSON text into `ihnd`.
    !> @param imod Parse mode (0..2).
    !> @param jstr JSON string.
    !> @param ihnd Output handle.
    !> @param ierr Status output.
    SUBROUTINE fserde_f90_json_parse(imod, jstr, ihnd, ierr)
      INTEGER, INTENT(IN) :: imod
      CHARACTER(LEN=*), INTENT(IN) :: jstr
      INTEGER, INTENT(OUT) :: ihnd
      INTEGER, INTENT(OUT) :: ierr
    END SUBROUTINE fserde_f90_json_parse

    !> @brief Serializes JSON handle `ihnd` into `jout`.
    !> @param ihnd JSON handle.
    !> @param imod Serialization mode (0..3).
    !> @param jout Output buffer.
    !> @param olen Output length.
    !> @param ierr Status output.
    SUBROUTINE fserde_f90_json_ser(ihnd, imod, jout, olen, ierr)
      INTEGER, INTENT(IN) :: ihnd
      INTEGER, INTENT(IN) :: imod
      CHARACTER(LEN=*), INTENT(OUT) :: jout
      INTEGER, INTENT(OUT) :: olen
      INTEGER, INTENT(OUT) :: ierr
    END SUBROUTINE fserde_f90_json_ser

    !> @brief Reads a key/dot-path scalar from `ihnd`.
    !> @param ihnd JSON object handle.
    !> @param key Key or dot-path.
    !> @param ityp Type selector (1..4).
    !> @param ival Integer output.
    !> @param dval Double output.
    !> @param sout String output.
    !> @param olen String length output.
    !> @param ierr Status output.
    SUBROUTINE fserde_f90_json_get(ihnd, key, ityp, ival, dval, sout, olen, &
        ierr)
      INTEGER, INTENT(IN) :: ihnd
      CHARACTER(LEN=*), INTENT(IN) :: key
      INTEGER, INTENT(IN) :: ityp
      INTEGER, INTENT(OUT) :: ival
      DOUBLE PRECISION, INTENT(OUT) :: dval
      CHARACTER(LEN=*), INTENT(OUT) :: sout
      INTEGER, INTENT(OUT) :: olen
      INTEGER, INTENT(OUT) :: ierr
    END SUBROUTINE fserde_f90_json_get

    !> @brief Serializes 1D DOUBLE PRECISION vector to JSONArray.
    !> @param vec Input vector.
    !> @param cnt Element count.
    !> @param harr Output JSONArray handle.
    !> @param ierr Status output.
    SUBROUTINE fserde_f90_vec_to_json(vec, cnt, harr, ierr)
      DOUBLE PRECISION, DIMENSION(*), INTENT(IN) :: vec
      INTEGER, INTENT(IN) :: cnt
      INTEGER, INTENT(OUT) :: harr
      INTEGER, INTENT(OUT) :: ierr
    END SUBROUTINE fserde_f90_vec_to_json

    !> @brief Deserializes JSONArray into 1D DOUBLE PRECISION vector.
    !> @param harr JSONArray handle.
    !> @param vec Output vector.
    !> @param cap Capacity (0 queries count).
    !> @param ocnt Output count.
    !> @param ierr Status output.
    SUBROUTINE fserde_f90_vec_from_json(harr, vec, cap, ocnt, ierr)
      INTEGER, INTENT(IN) :: harr
      DOUBLE PRECISION, DIMENSION(*), INTENT(OUT) :: vec
      INTEGER, INTENT(IN) :: cap
      INTEGER, INTENT(OUT) :: ocnt
      INTEGER, INTENT(OUT) :: ierr
    END SUBROUTINE fserde_f90_vec_from_json

    !> @brief Creates `STRUCT_META` + `RECORD_BINDING`.
    !> @param name Struct/table name.
    !> @param isz Byte size (0 for slot-bound).
    !> @param irul Case rule.
    !> @param hmet Output meta handle.
    !> @param hrec Output record handle.
    !> @param ierr Status output.
    SUBROUTINE fserde_f90_rec_create(name, isz, irul, hmet, hrec, ierr)
      CHARACTER(LEN=*), INTENT(IN) :: name
      INTEGER, INTENT(IN) :: isz
      INTEGER, INTENT(IN) :: irul
      INTEGER, INTENT(OUT) :: hmet
      INTEGER, INTENT(OUT) :: hrec
      INTEGER, INTENT(OUT) :: ierr
    END SUBROUTINE fserde_f90_rec_create

    !> @brief Adds and binds an INTEGER/ENUM scalar or SOA slot.
    !> @param hmet Meta handle.
    !> @param hrec Record handle.
    !> @param fnam Field name.
    !> @param iknd Field kind.
    !> @param ioff Offset (-1 slot-bound).
    !> @param isz Byte width.
    !> @param istr SOA stride.
    !> @param iref PK (<0) or enum (>0) ref.
    !> @param data Target integer variable/array.
    !> @param ierr Status output.
    SUBROUTINE fserde_f90_rec_field(hmet, hrec, fnam, iknd, ioff, isz, istr, &
        iref, data, ierr)
      INTEGER, INTENT(IN) :: hmet
      INTEGER, INTENT(IN) :: hrec
      CHARACTER(LEN=*), INTENT(IN) :: fnam
      INTEGER, INTENT(IN) :: iknd
      INTEGER, INTENT(IN) :: ioff
      INTEGER, INTENT(IN) :: isz
      INTEGER, INTENT(IN) :: istr
      INTEGER, INTENT(IN) :: iref
      INTEGER, DIMENSION(*), INTENT(INOUT) :: data
      INTEGER, INTENT(OUT) :: ierr
    END SUBROUTINE fserde_f90_rec_field

    !> @brief Adds and binds a CHARACTER scalar or SOA slot.
    !> @param hmet Meta handle.
    !> @param hrec Record handle.
    !> @param fnam Field name.
    !> @param ioff Offset (-1 slot-bound).
    !> @param istr SOA byte stride.
    !> @param chvar Target character variable/array.
    !> @param ierr Status output.
    SUBROUTINE fserde_f90_rec_char(hmet, hrec, fnam, ioff, istr, chvar, ierr)
      INTEGER, INTENT(IN) :: hmet
      INTEGER, INTENT(IN) :: hrec
      CHARACTER(LEN=*), INTENT(IN) :: fnam
      INTEGER, INTENT(IN) :: ioff
      INTEGER, INTENT(IN) :: istr
      CHARACTER(LEN=*), INTENT(INOUT) :: chvar
      INTEGER, INTENT(OUT) :: ierr
    END SUBROUTINE fserde_f90_rec_char

    !> @brief Serializes bound record to JSON string.
    !> @param hmet Meta handle.
    !> @param hrec Record handle.
    !> @param base Dummy integer when hrec > 0.
    !> @param imod Mode (0..2).
    !> @param jout Output JSON buffer.
    !> @param olen Output length.
    !> @param ierr Status output.
    SUBROUTINE fserde_f90_rec_to_json(hmet, hrec, base, imod, jout, olen, ierr)
      INTEGER, INTENT(IN) :: hmet
      INTEGER, INTENT(IN) :: hrec
      INTEGER, INTENT(IN) :: base
      INTEGER, INTENT(IN) :: imod
      CHARACTER(LEN=*), INTENT(OUT) :: jout
      INTEGER, INTENT(OUT) :: olen
      INTEGER, INTENT(OUT) :: ierr
    END SUBROUTINE fserde_f90_rec_to_json

    !> @brief Deserializes JSON string into bound record.
    !> @param hmet Meta handle.
    !> @param hrec Record handle.
    !> @param base Dummy integer when hrec > 0.
    !> @param jstr Input JSON text.
    !> @param ierr Status output.
    SUBROUTINE fserde_f90_rec_from_json(hmet, hrec, base, jstr, ierr)
      INTEGER, INTENT(IN) :: hmet
      INTEGER, INTENT(IN) :: hrec
      INTEGER, INTENT(INOUT) :: base
      CHARACTER(LEN=*), INTENT(IN) :: jstr
      INTEGER, INTENT(OUT) :: ierr
    END SUBROUTINE fserde_f90_rec_from_json

    !> @brief Serializes SOA record array to JSONArray handle.
    !> @param hmet Meta handle.
    !> @param hrec SOA record handle.
    !> @param cnt Row count.
    !> @param harr Output JSONArray handle.
    !> @param ierr Status output.
    SUBROUTINE fserde_f90_rec_arr2j(hmet, hrec, cnt, harr, ierr)
      INTEGER, INTENT(IN) :: hmet
      INTEGER, INTENT(IN) :: hrec
      INTEGER, INTENT(IN) :: cnt
      INTEGER, INTENT(OUT) :: harr
      INTEGER, INTENT(OUT) :: ierr
    END SUBROUTINE fserde_f90_rec_arr2j

    !> @brief Deserializes JSONArray handle into SOA record array.
    !> @param hmet Meta handle.
    !> @param harr JSONArray handle.
    !> @param hrec SOA record handle.
    !> @param max_e Max elements (0 queries count).
    !> @param ocnt Output count.
    !> @param ierr Status output.
    SUBROUTINE fserde_f90_rec_j2arr(hmet, harr, hrec, max_e, ocnt, ierr)
      INTEGER, INTENT(IN) :: hmet
      INTEGER, INTENT(IN) :: harr
      INTEGER, INTENT(IN) :: hrec
      INTEGER, INTENT(IN) :: max_e
      INTEGER, INTENT(OUT) :: ocnt
      INTEGER, INTENT(OUT) :: ierr
    END SUBROUTINE fserde_f90_rec_j2arr

    !> @brief Creates `ENUM_META` handle.
    !> @param enam Enum name.
    !> @param irul Case rule.
    !> @param ici Case-insensitive flag.
    !> @param henm Output enum handle.
    !> @param ierr Status output.
    SUBROUTINE fserde_f90_enum_create(enam, irul, ici, henm, ierr)
      CHARACTER(LEN=*), INTENT(IN) :: enam
      INTEGER, INTENT(IN) :: irul
      INTEGER, INTENT(IN) :: ici
      INTEGER, INTENT(OUT) :: henm
      INTEGER, INTENT(OUT) :: ierr
    END SUBROUTINE fserde_f90_enum_create

    !> @brief Adds variant or alias to `henm`.
    !> @param henm Enum handle.
    !> @param idnt Variant identifier.
    !> @param wire Explicit wire or alias.
    !> @param ival Variant code or 1-based idx.
    !> @param ioth Mode (0..3).
    !> @param ierr Status output.
    SUBROUTINE fserde_f90_enum_var(henm, idnt, wire, ival, ioth, ierr)
      INTEGER, INTENT(IN) :: henm
      CHARACTER(LEN=*), INTENT(IN) :: idnt
      CHARACTER(LEN=*), INTENT(IN) :: wire
      INTEGER, INTENT(IN) :: ival
      INTEGER, INTENT(IN) :: ioth
      INTEGER, INTENT(OUT) :: ierr
    END SUBROUTINE fserde_f90_enum_var

    !> @brief Converts scalar enum integer to wire string.
    !> @param henm Enum handle.
    !> @param ival Enum code.
    !> @param sout Output wire string.
    !> @param olen Output length.
    !> @param ierr Status output.
    SUBROUTINE fserde_f90_enum_to_str(henm, ival, sout, olen, ierr)
      INTEGER, INTENT(IN) :: henm
      INTEGER, INTENT(IN) :: ival
      CHARACTER(LEN=*), INTENT(OUT) :: sout
      INTEGER, INTENT(OUT) :: olen
      INTEGER, INTENT(OUT) :: ierr
    END SUBROUTINE fserde_f90_enum_to_str

    !> @brief Parses wire string into scalar enum integer.
    !> @param henm Enum handle.
    !> @param sin Input wire string.
    !> @param oval Output enum code.
    !> @param ierr Status output.
    SUBROUTINE fserde_f90_enum_from_str(henm, sin, oval, ierr)
      INTEGER, INTENT(IN) :: henm
      CHARACTER(LEN=*), INTENT(IN) :: sin
      INTEGER, INTENT(OUT) :: oval
      INTEGER, INTENT(OUT) :: ierr
    END SUBROUTINE fserde_f90_enum_from_str

    !> @brief Batch converts 1D enum array -> 1D CHARACTER array.
    !> @param henm Enum handle.
    !> @param ivals Input integer array.
    !> @param cnt Element count.
    !> @param sarr Output character array.
    !> @param ierr Status output.
    SUBROUTINE fserde_f90_enum_vec2s(henm, ivals, cnt, sarr, ierr)
      INTEGER, INTENT(IN) :: henm
      INTEGER, DIMENSION(*), INTENT(IN) :: ivals
      INTEGER, INTENT(IN) :: cnt
      CHARACTER(LEN=*), DIMENSION(*), INTENT(OUT) :: sarr
      INTEGER, INTENT(OUT) :: ierr
    END SUBROUTINE fserde_f90_enum_vec2s

    !> @brief Batch parses 1D CHARACTER array -> 1D enum array.
    !> @param henm Enum handle.
    !> @param sarr Input character array.
    !> @param cnt Element count.
    !> @param ovals Output integer array.
    !> @param ierr Status output.
    SUBROUTINE fserde_f90_enum_s2vec(henm, sarr, cnt, ovals, ierr)
      INTEGER, INTENT(IN) :: henm
      CHARACTER(LEN=*), DIMENSION(*), INTENT(IN) :: sarr
      INTEGER, INTENT(IN) :: cnt
      INTEGER, DIMENSION(*), INTENT(OUT) :: ovals
      INTEGER, INTENT(OUT) :: ierr
    END SUBROUTINE fserde_f90_enum_s2vec

    !> @brief Opens (1), closes (2), or executes raw SQL (3).
    !> @param iop Operation (1..3).
    !> @param idb DB slot.
    !> @param sql URL or SQL text.
    !> @param ierr Status output.
    SUBROUTINE fserde_f90_sql_op(iop, idb, sql, ierr)
      INTEGER, INTENT(IN) :: iop
      INTEGER, INTENT(INOUT) :: idb
      CHARACTER(LEN=*), INTENT(IN) :: sql
      INTEGER, INTENT(OUT) :: ierr
    END SUBROUTINE fserde_f90_sql_op

    !> @brief Formats a scalar into a dialect SQL literal.
    !> @param idia Dialect ID.
    !> @param iknd Field kind.
    !> @param henm Enum handle.
    !> @param inul Null flag.
    !> @param ival Integer input.
    !> @param dval Double input.
    !> @param sin String input.
    !> @param sout Output SQL literal.
    !> @param olen Output length.
    !> @param ierr Status output.
    SUBROUTINE fserde_f90_sql_sfmt(idia, iknd, henm, inul, ival, dval, sin, &
        sout, olen, ierr)
      INTEGER, INTENT(IN) :: idia
      INTEGER, INTENT(IN) :: iknd
      INTEGER, INTENT(IN) :: henm
      INTEGER, INTENT(IN) :: inul
      INTEGER, INTENT(IN) :: ival
      DOUBLE PRECISION, INTENT(IN) :: dval
      CHARACTER(LEN=*), INTENT(IN) :: sin
      CHARACTER(LEN=*), INTENT(OUT) :: sout
      INTEGER, INTENT(OUT) :: olen
      INTEGER, INTENT(OUT) :: ierr
    END SUBROUTINE fserde_f90_sql_sfmt

    !> @brief Hydrates a scalar from SQL SELECT.
    !> @param idb DB slot.
    !> @param sql SELECT SQL.
    !> @param iknd Field kind.
    !> @param henm Enum handle.
    !> @param ival Integer output.
    !> @param dval Double output.
    !> @param sout String output.
    !> @param inul Null flag output.
    !> @param ierr Status output.
    SUBROUTINE fserde_f90_sql_qsc(idb, sql, iknd, henm, ival, dval, sout, &
        inul, ierr)
      INTEGER, INTENT(IN) :: idb
      CHARACTER(LEN=*), INTENT(IN) :: sql
      INTEGER, INTENT(IN) :: iknd
      INTEGER, INTENT(IN) :: henm
      INTEGER, INTENT(OUT) :: ival
      DOUBLE PRECISION, INTENT(OUT) :: dval
      CHARACTER(LEN=*), INTENT(OUT) :: sout
      INTEGER, INTENT(OUT) :: inul
      INTEGER, INTENT(OUT) :: ierr
    END SUBROUTINE fserde_f90_sql_qsc

    !> @brief Persists or queries 1D vector / 2D matrix <-> SQL.
    !> @param idb DB slot or dialect.
    !> @param imod 1=insert, 2=query, 3=IN list.
    !> @param sql SQL string.
    !> @param dvec Vector/matrix buffer.
    !> @param ldr Leading dimension.
    !> @param nrow Rows.
    !> @param ncol Columns.
    !> @param nout Output count/len.
    !> @param ierr Status output.
    SUBROUTINE fserde_f90_sql_mat(idb, imod, sql, dvec, ldr, nrow, ncol, &
        nout, ierr)
      INTEGER, INTENT(IN) :: idb
      INTEGER, INTENT(IN) :: imod
      CHARACTER(LEN=*), INTENT(INOUT) :: sql
      DOUBLE PRECISION, DIMENSION(*), INTENT(INOUT) :: dvec
      INTEGER, INTENT(IN) :: ldr
      INTEGER, INTENT(IN) :: nrow
      INTEGER, INTENT(IN) :: ncol
      INTEGER, INTENT(OUT) :: nout
      INTEGER, INTENT(OUT) :: ierr
    END SUBROUTINE fserde_f90_sql_mat

    !> @brief Executes or renders single-record DDL/DML.
    !> @param idb DB slot.
    !> @param idia Dialect.
    !> @param iop Operation (0..4 or 10..16).
    !> @param hmet Meta handle.
    !> @param hrec Record handle.
    !> @param base Dummy base.
    !> @param sqlo Output SQL buffer.
    !> @param olen Output length.
    !> @param ierr Status output.
    SUBROUTINE fserde_f90_sql_rec(idb, idia, iop, hmet, hrec, base, sqlo, &
        olen, ierr)
      INTEGER, INTENT(IN) :: idb
      INTEGER, INTENT(IN) :: idia
      INTEGER, INTENT(IN) :: iop
      INTEGER, INTENT(IN) :: hmet
      INTEGER, INTENT(IN) :: hrec
      INTEGER, INTENT(IN) :: base
      CHARACTER(LEN=*), INTENT(OUT) :: sqlo
      INTEGER, INTENT(OUT) :: olen
      INTEGER, INTENT(OUT) :: ierr
    END SUBROUTINE fserde_f90_sql_rec

    !> @brief Bulk-persists SOA record array to SQL.
    !> @param idb DB slot.
    !> @param idia Dialect.
    !> @param iups Upsert flag.
    !> @param hmet Meta handle.
    !> @param hrec SOA record handle.
    !> @param base Dummy base.
    !> @param istr Stride.
    !> @param nrow Row count.
    !> @param ierr Status output.
    SUBROUTINE fserde_f90_sql_bulk(idb, idia, iups, hmet, hrec, base, istr, &
        nrow, ierr)
      INTEGER, INTENT(IN) :: idb
      INTEGER, INTENT(IN) :: idia
      INTEGER, INTENT(IN) :: iups
      INTEGER, INTENT(IN) :: hmet
      INTEGER, INTENT(IN) :: hrec
      INTEGER, INTENT(IN) :: base
      INTEGER, INTENT(IN) :: istr
      INTEGER, INTENT(IN) :: nrow
      INTEGER, INTENT(OUT) :: ierr
    END SUBROUTINE fserde_f90_sql_bulk

    !> @brief Hydrates single record, SOA array, or row count (-1) from SQL.
    !> @param idb DB slot.
    !> @param hmet Meta handle.
    !> @param hrec Record handle.
    !> @param base Dummy base.
    !> @param istr Stride.
    !> @param sql SELECT SQL.
    !> @param maxr -1 count, 0 single, >=1 SOA max.
    !> @param nout Output row count.
    !> @param ierr Status output.
    SUBROUTINE fserde_f90_sql_hyd(idb, hmet, hrec, base, istr, sql, maxr, &
        nout, ierr)
      INTEGER, INTENT(IN) :: idb
      INTEGER, INTENT(IN) :: hmet
      INTEGER, INTENT(IN) :: hrec
      INTEGER, INTENT(INOUT) :: base
      INTEGER, INTENT(IN) :: istr
      CHARACTER(LEN=*), INTENT(IN) :: sql
      INTEGER, INTENT(IN) :: maxr
      INTEGER, INTENT(OUT) :: nout
      INTEGER, INTENT(OUT) :: ierr
    END SUBROUTINE fserde_f90_sql_hyd
  END INTERFACE

  !> @brief Generic overloaded serializer to JSON string/handle.
  INTERFACE fserde90_to_json
    MODULE PROCEDURE f90_json_dom_ser
    MODULE PROCEDURE f90_rec_ser
    MODULE PROCEDURE f90_vec_f64_to_json
    MODULE PROCEDURE f90_rec_soa_to_json
  END INTERFACE fserde90_to_json

  !> @brief Generic overloaded deserializer from JSON string/handle.
  INTERFACE fserde90_from_json
    MODULE PROCEDURE f90_json_dom_parse
    MODULE PROCEDURE f90_rec_de
    MODULE PROCEDURE f90_vec_f64_from_json
    MODULE PROCEDURE f90_rec_soa_from_json
  END INTERFACE fserde90_from_json

  !> @brief Generic overloaded enum -> string (scalar & 1D array).
  INTERFACE fserde90_enum_to_str
    MODULE PROCEDURE f90_enum_s2str
    MODULE PROCEDURE f90_enum_v2str
  END INTERFACE fserde90_enum_to_str

  !> @brief Generic overloaded string -> enum (scalar & 1D array).
  INTERFACE fserde90_enum_from_str
    MODULE PROCEDURE f90_enum_str2s
    MODULE PROCEDURE f90_enum_str2v
  END INTERFACE fserde90_enum_from_str

  !> @brief Generic overloaded SQL persistence / literal formatting.
  INTERFACE fserde90_to_sql
    MODULE PROCEDURE f90_sql_lit_i32
    MODULE PROCEDURE f90_sql_ins_mat
    MODULE PROCEDURE f90_sql_exec_rec
    MODULE PROCEDURE f90_sql_bulk_soa
  END INTERFACE fserde90_to_sql

  !> @brief Generic overloaded SQL hydration (scalar, matrix, record/SOA).
  INTERFACE fserde90_from_sql
    MODULE PROCEDURE f90_sql_qry_i32
    MODULE PROCEDURE f90_sql_qry_mat
    MODULE PROCEDURE f90_sql_hyd_rec
  END INTERFACE fserde90_from_sql

  PUBLIC :: fserde90_init, fserde90_cleanup, fserde90_free_json
  PUBLIC :: fserde90_error_msg, fserde90_json_get_i32
  PUBLIC :: fserde90_rec_new, fserde90_rec_add_i32, fserde90_rec_add_char
  PUBLIC :: fserde90_enum_new, fserde90_enum_add
  PUBLIC :: fserde90_sql_open, fserde90_sql_close, fserde90_sql_exec
  PUBLIC :: fserde90_sql_count_rows
  PUBLIC :: fserde90_to_json, fserde90_from_json
  PUBLIC :: fserde90_enum_to_str, fserde90_enum_from_str
  PUBLIC :: fserde90_to_sql, fserde90_from_sql

CONTAINS

  !> @brief Initializes Fortran 90 serde runtime.
  !> @param err Receives status wrapper.
  SUBROUTINE fserde90_init(err)
    TYPE(fserde90_err_t), INTENT(OUT) :: err
    CALL fserde_f90_init(err%code)
  END SUBROUTINE fserde90_init

  !> @brief Releases all handles, registries, and DB slots.
  !> @param err Receives status wrapper.
  SUBROUTINE fserde90_cleanup(err)
    TYPE(fserde90_err_t), INTENT(OUT) :: err
    CALL fserde_f90_cleanup(err%code)
  END SUBROUTINE fserde90_cleanup

  !> @brief Releases a `fserde90_json_t` handle.
  !> @param jval JSON handle wrapper.
  !> @param err Receives status wrapper.
  SUBROUTINE fserde90_free_json(jval, err)
    TYPE(fserde90_json_t), INTENT(INOUT) :: jval
    TYPE(fserde90_err_t), INTENT(OUT) :: err
    CALL fserde_f90_free(jval%handle, err%code)
    jval%handle = 0
  END SUBROUTINE fserde90_free_json

  !> @brief Formats `err` into `out_msg`.
  !> @param err Source status wrapper.
  !> @param out_msg Destination CHARACTER buffer.
  !> @param out_len Receives logical length.
  SUBROUTINE fserde90_error_msg(err, out_msg, out_len)
    TYPE(fserde90_err_t), INTENT(IN) :: err
    CHARACTER(LEN=*), INTENT(OUT) :: out_msg
    INTEGER, INTENT(OUT) :: out_len
    INTEGER :: tmp_rc
    CALL fserde_f90_error(err%code, out_msg, out_len, tmp_rc)
  END SUBROUTINE fserde90_error_msg

  !> @brief Parses JSON text into `jval`.
  !> @param json_str Input JSON string.
  !> @param jval Output `fserde90_json_t`.
  !> @param err Receives status wrapper.
  !> @param allow_comments Optional flag enabling comment-tolerant parsing.
  SUBROUTINE f90_json_dom_parse(json_str, jval, err, allow_comments)
    CHARACTER(LEN=*), INTENT(IN) :: json_str
    TYPE(fserde90_json_t), INTENT(OUT) :: jval
    TYPE(fserde90_err_t), INTENT(OUT) :: err
    LOGICAL, INTENT(IN), OPTIONAL :: allow_comments
    INTEGER :: imod
    imod = 0
    IF (PRESENT(allow_comments)) THEN
      IF (allow_comments) imod = 1
    END IF
    CALL fserde_f90_json_parse(imod, json_str, jval%handle, err%code)
  END SUBROUTINE f90_json_dom_parse

  !> @brief Serializes `jval` into `out_json`.
  !> @param jval Input `fserde90_json_t`.
  !> @param out_json Output JSON buffer.
  !> @param out_len Receives JSON byte length.
  !> @param err Receives status wrapper.
  !> @param mode Optional mode (0=compact, 1=pretty, 2=JCS).
  SUBROUTINE f90_json_dom_ser(jval, out_json, out_len, err, mode)
    TYPE(fserde90_json_t), INTENT(IN) :: jval
    CHARACTER(LEN=*), INTENT(OUT) :: out_json
    INTEGER, INTENT(OUT) :: out_len
    TYPE(fserde90_err_t), INTENT(OUT) :: err
    INTEGER, INTENT(IN), OPTIONAL :: mode
    INTEGER :: imod
    imod = 0
    IF (PRESENT(mode)) imod = mode
    CALL fserde_f90_json_ser(jval%handle, imod, out_json, out_len, err%code)
  END SUBROUTINE f90_json_dom_ser

  !> @brief Reads an INTEGER property from `jval` by key or dot-path.
  !> @param jval Object handle.
  !> @param key Key or dot-separated path.
  !> @param out_val Receives extracted INTEGER.
  !> @param err Receives status wrapper.
  SUBROUTINE fserde90_json_get_i32(jval, key, out_val, err)
    TYPE(fserde90_json_t), INTENT(IN) :: jval
    CHARACTER(LEN=*), INTENT(IN) :: key
    INTEGER, INTENT(OUT) :: out_val
    TYPE(fserde90_err_t), INTENT(OUT) :: err
    DOUBLE PRECISION :: ddum
    CHARACTER(LEN=4) :: sdum
    INTEGER :: ldum
    ddum = 0.0D0
    sdum = ' '
    CALL fserde_f90_json_get(jval%handle, key, 1, out_val, ddum, sdum, ldum, &
        err%code)
  END SUBROUTINE fserde90_json_get_i32

  !> @brief Serializes a 1D DOUBLE PRECISION vector into `jarr`.
  !> @param vec Input DOUBLE PRECISION vector.
  !> @param jarr Output JSONArray handle.
  !> @param err Receives status wrapper.
  SUBROUTINE f90_vec_f64_to_json(vec, jarr, err)
    DOUBLE PRECISION, DIMENSION(:), INTENT(IN) :: vec
    TYPE(fserde90_json_t), INTENT(OUT) :: jarr
    TYPE(fserde90_err_t), INTENT(OUT) :: err
    CALL fserde_f90_vec_to_json(vec, SIZE(vec), jarr%handle, err%code)
  END SUBROUTINE f90_vec_f64_to_json

  !> @brief Hydrates a 1D DOUBLE PRECISION vector (or queries size when
  !> `SIZE(out_vec) == 0`) from `jarr`.
  !> @param jarr Input JSONArray handle.
  !> @param out_vec Target DOUBLE PRECISION vector.
  !> @param out_count Receives hydrated or total element count.
  !> @param err Receives status wrapper.
  SUBROUTINE f90_vec_f64_from_json(jarr, out_vec, out_count, err)
    TYPE(fserde90_json_t), INTENT(IN) :: jarr
    DOUBLE PRECISION, DIMENSION(:), INTENT(OUT) :: out_vec
    INTEGER, INTENT(OUT) :: out_count
    TYPE(fserde90_err_t), INTENT(OUT) :: err
    DOUBLE PRECISION, DIMENSION(1) :: ddum
    INTEGER :: cap
    cap = SIZE(out_vec)
    IF (cap == 0) THEN
      ddum(1) = 0.0D0
      CALL fserde_f90_vec_from_json(jarr%handle, ddum, 0, out_count, err%code)
    ELSE
      CALL fserde_f90_vec_from_json(jarr%handle, out_vec, cap, out_count, &
          err%code)
    END IF
  END SUBROUTINE f90_vec_f64_from_json

  !> @brief Creates a slot-bound `fserde90_record_t`.
  !> @param name Struct/table name.
  !> @param rec Output record handle pair.
  !> @param err Receives status wrapper.
  !> @param case_rule Optional `rename_all` case rule (defaults to snake_case).
  SUBROUTINE fserde90_rec_new(name, rec, err, case_rule)
    CHARACTER(LEN=*), INTENT(IN) :: name
    TYPE(fserde90_record_t), INTENT(OUT) :: rec
    TYPE(fserde90_err_t), INTENT(OUT) :: err
    INTEGER, INTENT(IN), OPTIONAL :: case_rule
    INTEGER :: irul
    irul = fserde90_case_snake
    IF (PRESENT(case_rule)) irul = case_rule
    CALL fserde_f90_rec_create(name, 0, irul, rec%hmeta, rec%hrec, err%code)
  END SUBROUTINE fserde90_rec_new

  !> @brief Binds an INTEGER/ENUM scalar or SOA array column onto `rec`.
  !> @param rec Record handle pair.
  !> @param fname Field name.
  !> @param slot Target INTEGER variable or SOA array element `(1)`.
  !> @param err Receives status wrapper.
  !> @param is_pk Optional flag marking SQL PRIMARY KEY.
  !> @param enum_meta Optional `fserde90_enum_t` handle when field is an enum.
  !> @param is_soa Optional flag enabling 4-byte SOA stride.
  SUBROUTINE fserde90_rec_add_i32(rec, fname, slot, err, is_pk, enum_meta, &
      is_soa)
    TYPE(fserde90_record_t), INTENT(IN) :: rec
    CHARACTER(LEN=*), INTENT(IN) :: fname
    INTEGER, DIMENSION(*), INTENT(INOUT) :: slot
    TYPE(fserde90_err_t), INTENT(OUT) :: err
    LOGICAL, INTENT(IN), OPTIONAL :: is_pk
    TYPE(fserde90_enum_t), INTENT(IN), OPTIONAL :: enum_meta
    LOGICAL, INTENT(IN), OPTIONAL :: is_soa
    INTEGER :: iknd, iref, istr
    iknd = fserde90_fkind_i32
    iref = 0
    istr = 0
    IF (PRESENT(is_pk)) THEN
      IF (is_pk) iref = -1
    END IF
    IF (PRESENT(enum_meta)) THEN
      iknd = fserde90_fkind_enum
      iref = enum_meta%handle
    END IF
    IF (PRESENT(is_soa)) THEN
      IF (is_soa) istr = 4
    END IF
    CALL fserde_f90_rec_field(rec%hmeta, rec%hrec, fname, iknd, -1, 4, istr, &
        iref, slot, err%code)
  END SUBROUTINE fserde90_rec_add_i32

  !> @brief Binds a CHARACTER scalar or SOA column onto `rec`.
  !> @param rec Record handle pair.
  !> @param fname Field name.
  !> @param chvar Target CHARACTER variable or SOA array element `(1)`.
  !> @param err Receives status wrapper.
  !> @param is_soa Optional flag setting SOA stride to `LEN(chvar)`.
  SUBROUTINE fserde90_rec_add_char(rec, fname, chvar, err, is_soa)
    TYPE(fserde90_record_t), INTENT(IN) :: rec
    CHARACTER(LEN=*), INTENT(IN) :: fname
    CHARACTER(LEN=*), INTENT(INOUT) :: chvar
    TYPE(fserde90_err_t), INTENT(OUT) :: err
    LOGICAL, INTENT(IN), OPTIONAL :: is_soa
    INTEGER :: istr
    istr = 0
    IF (PRESENT(is_soa)) THEN
      IF (is_soa) istr = LEN(chvar)
    END IF
    CALL fserde_f90_rec_char(rec%hmeta, rec%hrec, fname, -1, istr, chvar, &
        err%code)
  END SUBROUTINE fserde90_rec_add_char

  !> @brief Serializes single bound `rec` into `out_json`.
  !> @param rec Bound record.
  !> @param out_json Output JSON buffer.
  !> @param out_len Receives JSON length.
  !> @param err Receives status wrapper.
  SUBROUTINE f90_rec_ser(rec, out_json, out_len, err)
    TYPE(fserde90_record_t), INTENT(IN) :: rec
    CHARACTER(LEN=*), INTENT(OUT) :: out_json
    INTEGER, INTENT(OUT) :: out_len
    TYPE(fserde90_err_t), INTENT(OUT) :: err
    INTEGER :: idum
    idum = 0
    CALL fserde_f90_rec_to_json(rec%hmeta, rec%hrec, idum, 0, out_json, &
        out_len, err%code)
  END SUBROUTINE f90_rec_ser

  !> @brief Deserializes `json_str` into bound `rec`.
  !> @param json_str Input JSON text.
  !> @param rec Target bound record.
  !> @param err Receives status wrapper.
  SUBROUTINE f90_rec_de(json_str, rec, err)
    CHARACTER(LEN=*), INTENT(IN) :: json_str
    TYPE(fserde90_record_t), INTENT(INOUT) :: rec
    TYPE(fserde90_err_t), INTENT(OUT) :: err
    INTEGER :: idum
    idum = 0
    CALL fserde_f90_rec_from_json(rec%hmeta, rec%hrec, idum, json_str, &
        err%code)
  END SUBROUTINE f90_rec_de

  !> @brief Serializes `count` rows of SOA `rec` into `jarr`.
  !> @param rec SOA record binding.
  !> @param count Active row count.
  !> @param jarr Output JSONArray handle.
  !> @param err Receives status wrapper.
  SUBROUTINE f90_rec_soa_to_json(rec, count, jarr, err)
    TYPE(fserde90_record_t), INTENT(IN) :: rec
    INTEGER, INTENT(IN) :: count
    TYPE(fserde90_json_t), INTENT(OUT) :: jarr
    TYPE(fserde90_err_t), INTENT(OUT) :: err
    CALL fserde_f90_rec_arr2j(rec%hmeta, rec%hrec, count, jarr%handle, &
        err%code)
  END SUBROUTINE f90_rec_soa_to_json

  !> @brief Hydrates SOA `rec` from `jarr` (`max_rows == 0` queries count).
  !> @param jarr Source JSONArray handle.
  !> @param rec Target SOA record binding.
  !> @param max_rows Max capacity (`0` for count-only).
  !> @param out_count Receives hydrated or total count.
  !> @param err Receives status wrapper.
  SUBROUTINE f90_rec_soa_from_json(jarr, rec, max_rows, out_count, err)
    TYPE(fserde90_json_t), INTENT(IN) :: jarr
    TYPE(fserde90_record_t), INTENT(INOUT) :: rec
    INTEGER, INTENT(IN) :: max_rows
    INTEGER, INTENT(OUT) :: out_count
    TYPE(fserde90_err_t), INTENT(OUT) :: err
    CALL fserde_f90_rec_j2arr(rec%hmeta, jarr%handle, rec%hrec, max_rows, &
        out_count, err%code)
  END SUBROUTINE f90_rec_soa_from_json

  !> @brief Creates an `fserde90_enum_t` descriptor.
  !> @param name Enum name.
  !> @param enm Output enum handle.
  !> @param err Receives status wrapper.
  !> @param case_rule Optional `rename_all` case rule.
  SUBROUTINE fserde90_enum_new(name, enm, err, case_rule)
    CHARACTER(LEN=*), INTENT(IN) :: name
    TYPE(fserde90_enum_t), INTENT(OUT) :: enm
    TYPE(fserde90_err_t), INTENT(OUT) :: err
    INTEGER, INTENT(IN), OPTIONAL :: case_rule
    INTEGER :: irul
    irul = fserde90_case_snake
    IF (PRESENT(case_rule)) irul = case_rule
    CALL fserde_f90_enum_create(name, irul, 1, enm%handle, err%code)
  END SUBROUTINE fserde90_enum_new

  !> @brief Registers a variant (or `@serde(other)` fallback) on `enm`.
  !> @param enm Enum handle.
  !> @param ident Variant source identifier.
  !> @param val Integer enumerator code.
  !> @param err Receives status wrapper.
  !> @param wire Optional explicit wire override.
  !> @param is_other Optional flag marking `@serde(other)` fallback.
  SUBROUTINE fserde90_enum_add(enm, ident, val, err, wire, is_other)
    TYPE(fserde90_enum_t), INTENT(IN) :: enm
    CHARACTER(LEN=*), INTENT(IN) :: ident
    INTEGER, INTENT(IN) :: val
    TYPE(fserde90_err_t), INTENT(OUT) :: err
    CHARACTER(LEN=*), INTENT(IN), OPTIONAL :: wire
    LOGICAL, INTENT(IN), OPTIONAL :: is_other
    INTEGER :: ioth
    ioth = 0
    IF (PRESENT(is_other)) THEN
      IF (is_other) ioth = 1
    END IF
    IF (PRESENT(wire)) THEN
      CALL fserde_f90_enum_var(enm%handle, ident, wire, val, ioth, err%code)
    ELSE
      CALL fserde_f90_enum_var(enm%handle, ident, ' ', val, ioth, err%code)
    END IF
  END SUBROUTINE fserde90_enum_add

  !> @brief Converts scalar enum integer to `out_str`.
  !> @param enm Enum handle.
  !> @param val Enum integer code.
  !> @param out_str Destination wire string.
  !> @param out_len Receives wire string length.
  !> @param err Receives status wrapper.
  SUBROUTINE f90_enum_s2str(enm, val, out_str, out_len, err)
    TYPE(fserde90_enum_t), INTENT(IN) :: enm
    INTEGER, INTENT(IN) :: val
    CHARACTER(LEN=*), INTENT(OUT) :: out_str
    INTEGER, INTENT(OUT) :: out_len
    TYPE(fserde90_err_t), INTENT(OUT) :: err
    CALL fserde_f90_enum_to_str(enm%handle, val, out_str, out_len, err%code)
  END SUBROUTINE f90_enum_s2str

  !> @brief Batch converts 1D enum array `vals` -> `out_strs`.
  !> @param enm Enum handle.
  !> @param vals Input 1D enum array.
  !> @param out_strs Output 1D CHARACTER array.
  !> @param err Receives status wrapper.
  SUBROUTINE f90_enum_v2str(enm, vals, out_strs, err)
    TYPE(fserde90_enum_t), INTENT(IN) :: enm
    INTEGER, DIMENSION(:), INTENT(IN) :: vals
    CHARACTER(LEN=*), DIMENSION(:), INTENT(OUT) :: out_strs
    TYPE(fserde90_err_t), INTENT(OUT) :: err
    CALL fserde_f90_enum_vec2s(enm%handle, vals, SIZE(vals), out_strs, &
        err%code)
  END SUBROUTINE f90_enum_v2str

  !> @brief Parses scalar wire string `str` -> `out_val`.
  !> @param enm Enum handle.
  !> @param str Input wire string.
  !> @param out_val Receives enum integer code.
  !> @param err Receives status wrapper.
  SUBROUTINE f90_enum_str2s(enm, str, out_val, err)
    TYPE(fserde90_enum_t), INTENT(IN) :: enm
    CHARACTER(LEN=*), INTENT(IN) :: str
    INTEGER, INTENT(OUT) :: out_val
    TYPE(fserde90_err_t), INTENT(OUT) :: err
    CALL fserde_f90_enum_from_str(enm%handle, str, out_val, err%code)
  END SUBROUTINE f90_enum_str2s

  !> @brief Batch parses 1D CHARACTER array `strs` -> `out_vals`.
  !> @param enm Enum handle.
  !> @param strs Input 1D CHARACTER array.
  !> @param out_vals Output 1D enum integer array.
  !> @param err Receives status wrapper.
  SUBROUTINE f90_enum_str2v(enm, strs, out_vals, err)
    TYPE(fserde90_enum_t), INTENT(IN) :: enm
    CHARACTER(LEN=*), DIMENSION(:), INTENT(IN) :: strs
    INTEGER, DIMENSION(:), INTENT(OUT) :: out_vals
    TYPE(fserde90_err_t), INTENT(OUT) :: err
    CALL fserde_f90_enum_s2vec(enm%handle, strs, SIZE(strs), out_vals, &
        err%code)
  END SUBROUTINE f90_enum_str2v

  !> @brief Opens a SQL connection into `sess`.
  !> @param url Database URL (`":memory:"`, `"sqlite://..."`).
  !> @param sess Output `fserde90_sql_t`.
  !> @param err Receives status wrapper.
  !> @param dialect Optional default SQL dialect.
  SUBROUTINE fserde90_sql_open(url, sess, err, dialect)
    CHARACTER(LEN=*), INTENT(IN) :: url
    TYPE(fserde90_sql_t), INTENT(OUT) :: sess
    TYPE(fserde90_err_t), INTENT(OUT) :: err
    INTEGER, INTENT(IN), OPTIONAL :: dialect
    sess%db_slot = 0
    sess%dialect = fserde90_dialect_sqlite
    IF (PRESENT(dialect)) sess%dialect = dialect
    CALL fserde_f90_sql_op(1, sess%db_slot, url, err%code)
  END SUBROUTINE fserde90_sql_open

  !> @brief Closes a SQL session `sess`.
  !> @param sess Active `fserde90_sql_t`.
  !> @param err Receives status wrapper.
  SUBROUTINE fserde90_sql_close(sess, err)
    TYPE(fserde90_sql_t), INTENT(INOUT) :: sess
    TYPE(fserde90_err_t), INTENT(OUT) :: err
    CALL fserde_f90_sql_op(2, sess%db_slot, ' ', err%code)
    sess%db_slot = 0
  END SUBROUTINE fserde90_sql_close

  !> @brief Executes raw SQL DDL/DML on `sess`.
  !> @param sess Active `fserde90_sql_t`.
  !> @param sql SQL statement.
  !> @param err Receives status wrapper.
  SUBROUTINE fserde90_sql_exec(sess, sql, err)
    TYPE(fserde90_sql_t), INTENT(IN) :: sess
    CHARACTER(LEN=*), INTENT(IN) :: sql
    TYPE(fserde90_err_t), INTENT(OUT) :: err
    INTEGER :: slot
    slot = sess%db_slot
    CALL fserde_f90_sql_op(3, slot, sql, err%code)
  END SUBROUTINE fserde90_sql_exec

  !> @brief Formats an INTEGER scalar into a dialect SQL literal.
  !> @param val Input integer scalar.
  !> @param out_lit Output SQL literal buffer.
  !> @param out_len Receives literal length.
  !> @param err Receives status wrapper.
  !> @param dialect Optional SQL dialect.
  !> @param is_null Optional SQL NULL flag.
  SUBROUTINE f90_sql_lit_i32(val, out_lit, out_len, err, dialect, is_null)
    INTEGER, INTENT(IN) :: val
    CHARACTER(LEN=*), INTENT(OUT) :: out_lit
    INTEGER, INTENT(OUT) :: out_len
    TYPE(fserde90_err_t), INTENT(OUT) :: err
    INTEGER, INTENT(IN), OPTIONAL :: dialect
    LOGICAL, INTENT(IN), OPTIONAL :: is_null
    INTEGER :: idia, inul
    DOUBLE PRECISION :: ddum
    idia = fserde90_dialect_sqlite
    inul = 0
    ddum = 0.0D0
    IF (PRESENT(dialect)) idia = dialect
    IF (PRESENT(is_null)) THEN
      IF (is_null) inul = 1
    END IF
    CALL fserde_f90_sql_sfmt(idia, fserde90_fkind_i32, 0, inul, val, ddum, &
        ' ', out_lit, out_len, err%code)
  END SUBROUTINE f90_sql_lit_i32

  !> @brief Hydrates an INTEGER scalar + `out_is_null` from SQL SELECT.
  !> @param sess Active `fserde90_sql_t`.
  !> @param sql SQL SELECT query.
  !> @param out_val Receives hydrated INTEGER.
  !> @param out_is_null Receives `.TRUE.` if SQL NULL.
  !> @param err Receives status wrapper.
  SUBROUTINE f90_sql_qry_i32(sess, sql, out_val, out_is_null, err)
    TYPE(fserde90_sql_t), INTENT(IN) :: sess
    CHARACTER(LEN=*), INTENT(IN) :: sql
    INTEGER, INTENT(OUT) :: out_val
    LOGICAL, INTENT(OUT) :: out_is_null
    TYPE(fserde90_err_t), INTENT(OUT) :: err
    DOUBLE PRECISION :: ddum
    CHARACTER(LEN=4) :: sdum
    INTEGER :: inul
    ddum = 0.0D0
    sdum = ' '
    CALL fserde_f90_sql_qsc(sess%db_slot, sql, fserde90_fkind_i32, 0, &
        out_val, ddum, sdum, inul, err%code)
    out_is_null = inul /= 0
  END SUBROUTINE f90_sql_qry_i32

  !> @brief Batch-inserts a 2D column-major DOUBLE PRECISION matrix into SQL.
  !> @param sess Active `fserde90_sql_t`.
  !> @param ins_sql Parameterized INSERT SQL.
  !> @param mat 2D DOUBLE PRECISION matrix.
  !> @param err Receives status wrapper.
  SUBROUTINE f90_sql_ins_mat(sess, ins_sql, mat, err)
    TYPE(fserde90_sql_t), INTENT(IN) :: sess
    CHARACTER(LEN=*), INTENT(IN) :: ins_sql
    DOUBLE PRECISION, DIMENSION(:, :), INTENT(INOUT) :: mat
    TYPE(fserde90_err_t), INTENT(OUT) :: err
    CHARACTER(LEN=512) :: sbuf
    INTEGER :: nout
    sbuf = ins_sql
    CALL fserde_f90_sql_mat(sess%db_slot, 1, sbuf, mat, SIZE(mat, 1), &
        SIZE(mat, 1), SIZE(mat, 2), nout, err%code)
  END SUBROUTINE f90_sql_ins_mat

  !> @brief Hydrates a 2D column-major DOUBLE PRECISION matrix from SQL SELECT.
  !> @param sess Active `fserde90_sql_t`.
  !> @param sel_sql SQL SELECT query.
  !> @param out_mat Destination 2D DOUBLE PRECISION matrix.
  !> @param out_rows Receives hydrated row count.
  !> @param err Receives status wrapper.
  SUBROUTINE f90_sql_qry_mat(sess, sel_sql, out_mat, out_rows, err)
    TYPE(fserde90_sql_t), INTENT(IN) :: sess
    CHARACTER(LEN=*), INTENT(IN) :: sel_sql
    DOUBLE PRECISION, DIMENSION(:, :), INTENT(INOUT) :: out_mat
    INTEGER, INTENT(OUT) :: out_rows
    TYPE(fserde90_err_t), INTENT(OUT) :: err
    CHARACTER(LEN=512) :: sbuf
    sbuf = sel_sql
    CALL fserde_f90_sql_mat(sess%db_slot, 2, sbuf, out_mat, &
        SIZE(out_mat, 1), SIZE(out_mat, 1), SIZE(out_mat, 2), out_rows, &
        err%code)
  END SUBROUTINE f90_sql_qry_mat

  !> @brief Executes DDL (`dml_op == 0`) or DML (`1..4`) for `rec` on `sess`.
  !> @param sess Active `fserde90_sql_t`.
  !> @param rec Bound record.
  !> @param dml_op `0` DDL, `1` INSERT, `2` UPSERT, `3` UPDATE, `4` DELETE.
  !> @param err Receives status wrapper.
  SUBROUTINE f90_sql_exec_rec(sess, rec, dml_op, err)
    TYPE(fserde90_sql_t), INTENT(IN) :: sess
    TYPE(fserde90_record_t), INTENT(IN) :: rec
    INTEGER, INTENT(IN) :: dml_op
    TYPE(fserde90_err_t), INTENT(OUT) :: err
    CHARACTER(LEN=8) :: sdum
    INTEGER :: idum, ldum
    idum = 0
    sdum = ' '
    CALL fserde_f90_sql_rec(sess%db_slot, sess%dialect, dml_op, rec%hmeta, &
        rec%hrec, idum, sdum, ldum, err%code)
  END SUBROUTINE f90_sql_exec_rec

  !> @brief Bulk-persists `row_count` rows of SOA `rec` on `sess`.
  !> @param sess Active `fserde90_sql_t`.
  !> @param rec SOA record binding.
  !> @param row_count Number of rows.
  !> @param is_upsert `.TRUE.` for dialect UPSERT, `.FALSE.` for INSERT.
  !> @param err Receives status wrapper.
  SUBROUTINE f90_sql_bulk_soa(sess, rec, row_count, is_upsert, err)
    TYPE(fserde90_sql_t), INTENT(IN) :: sess
    TYPE(fserde90_record_t), INTENT(IN) :: rec
    INTEGER, INTENT(IN) :: row_count
    LOGICAL, INTENT(IN) :: is_upsert
    TYPE(fserde90_err_t), INTENT(OUT) :: err
    INTEGER :: iups, idum
    iups = 0
    IF (is_upsert) iups = 1
    idum = 0
    CALL fserde_f90_sql_bulk(sess%db_slot, sess%dialect, iups, rec%hmeta, &
        rec%hrec, idum, 0, row_count, err%code)
  END SUBROUTINE f90_sql_bulk_soa

  !> @brief Pre-scans total result rows (`max_rows = -1`) so Fortran 90/95
  !> callers can `ALLOCATE` exact-sized SOA arrays before hydration!
  !> @param sess Active `fserde90_sql_t`.
  !> @param rec Record metadata handle wrapper.
  !> @param sel_sql SQL SELECT query.
  !> @param out_total Receives total row count.
  !> @param err Receives status wrapper.
  SUBROUTINE fserde90_sql_count_rows(sess, rec, sel_sql, out_total, err)
    TYPE(fserde90_sql_t), INTENT(IN) :: sess
    TYPE(fserde90_record_t), INTENT(IN) :: rec
    CHARACTER(LEN=*), INTENT(IN) :: sel_sql
    INTEGER, INTENT(OUT) :: out_total
    TYPE(fserde90_err_t), INTENT(OUT) :: err
    INTEGER :: idum
    idum = 0
    CALL fserde_f90_sql_hyd(sess%db_slot, rec%hmeta, rec%hrec, idum, 0, &
        sel_sql, -1, out_total, err%code)
  END SUBROUTINE fserde90_sql_count_rows

  !> @brief Hydrates single record (`max_rows == 0`) or SOA array (`>= 1`)
  !> from `sel_sql`.
  !> @param sess Active `fserde90_sql_t`.
  !> @param sel_sql SQL SELECT query.
  !> @param rec Target bound/SOA record.
  !> @param max_rows `0` for single record, `>= 1` for SOA array capacity.
  !> @param out_rows Receives hydrated row count.
  !> @param err Receives status wrapper.
  SUBROUTINE f90_sql_hyd_rec(sess, sel_sql, rec, max_rows, out_rows, err)
    TYPE(fserde90_sql_t), INTENT(IN) :: sess
    CHARACTER(LEN=*), INTENT(IN) :: sel_sql
    TYPE(fserde90_record_t), INTENT(INOUT) :: rec
    INTEGER, INTENT(IN) :: max_rows
    INTEGER, INTENT(OUT) :: out_rows
    TYPE(fserde90_err_t), INTENT(OUT) :: err
    INTEGER :: idum
    idum = 0
    CALL fserde_f90_sql_hyd(sess%db_slot, rec%hmeta, rec%hrec, idum, 0, &
        sel_sql, max_rows, out_rows, err%code)
  END SUBROUTINE f90_sql_hyd_rec

END MODULE fortran_serde_f90
