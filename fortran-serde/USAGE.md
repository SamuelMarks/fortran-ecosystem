# `fortran-serde` — Comprehensive Multi-Era Usage Cookbook

This cookbook provides complete, copy-pasteable patterns for all **four pillars** of `fortran-serde` across **all 12 FORTRAN / Fortran standards (`1957–2023`)**, direct ISO C89 FFI calls, and zero-copy integration with `fortran-rest-framework` and `fortran-orm`.

---

## Table of Contents

1. [Project Integration (CMake, pkg-config, fpm & Legacy Link Lines)](#1-project-integration-cmake-pkg-config-fpm--legacy-link-lines)
2. [Pillar 1 — JSON Parsing, DOM, Streaming, RFC Standards & Scientific Arrays](#2-pillar-1--json-parsing-dom-streaming-rfc-standards--scientific-arrays)
3. [Pillar 2 — Struct / Class / Record `<->` JSON, Patching, Validation & Form Codecs](#3-pillar-2--struct--class--record---json-patching-validation--form-codecs)
4. [Pillar 3 — Enum `<->` String, Case Rules, Aliases, `@serde(other)` & Views](#4-pillar-3--enum---string-case-rules-aliases-serdeother--views)
5. [Pillar 4 — 5-Dialect SQL Serde (`Scalar`, `Scalar[]`, `Struct`, `Struct[]`)](#5-pillar-4--5-dialect-sql-serde-scalar-scalar-struct-struct)
6. [Era-by-Era Recipes Across All 12 FORTRAN / Fortran Standards (`1957–2023`)](#6-era-by-era-recipes-across-all-12-fortran--fortran-standards-19572023)
7. [Zero-Copy Interop with `fortran-rest-framework` & `fortran-orm`](#7-zero-copy-interop-with-fortran-rest-framework--fortran-orm)
8. [Direct ISO C89 API, Error Handling & Deterministic OOM Testing](#8-direct-iso-c89-api-error-handling--deterministic-oom-testing)

---

## 1. Project Integration (CMake, pkg-config, fpm & Legacy Link Lines)

### CMake Umbrella Target (`Fortran 2003–2023`)

```cmake
cmake_minimum_required(VERSION 3.20)
project(my_fortran_app LANGUAGES C Fortran)

find_package(fortran-serde REQUIRED)

add_executable(my_app src/main.f90)
target_link_libraries(my_app PRIVATE fortran-serde::fortran-serde)
```

### Selecting an Era-Specific Target

| Target | Standard | Module / Include |
| :--- | :--- | :--- |
| `fortran-serde::fortran-serde` | Umbrella (`Fortran 2023`..`2003`) | `USE fortran_serde` |
| `fortran_serde_f2023` | ISO Fortran 2023 | `USE fortran_serde_f2023` |
| `fortran_serde_f2018` | ISO Fortran 2018 | `USE fortran_serde_f2018` |
| `fortran_serde_f2008` | ISO Fortran 2008 | `USE fortran_serde_f2008` |
| `fortran_serde_f2003` | ISO Fortran 2003 | `USE fortran_serde_f2003` |
| `fortran_serde_cdd_bind` | Raw `BIND(C)` FFI | `USE fortran_serde_c` |
| `fortran_serde_f95` | ISO Fortran 95 | `USE fortran_serde_f95` |
| `fortran_serde_f90` | ISO Fortran 90 | `USE fortran_serde_f90` |
| `fortran_serde_f77` | ANSI FORTRAN 77 | `INCLUDE 'fortran_serde_f77.inc'` |
| `fortran_serde_f66` .. `fortran_serde_f57` | Pre-77 Fixed-Form | External `IS1*` / `FS2*` / `FS3*` / `FS4*` / `FS6*` |
| `fortran-serde::fortran_serde_c` | Pure ISO C89 | `#include <fortran_serde_ffi.h>` |

### `pkg-config` & `fpm.toml`

```sh
gfortran -std=f2023 main.f90 $(pkg-config --cflags --libs fortran-serde) -o app
```

```toml
# fpm.toml
[dependencies]
fortran-serde = { git = "https://github.com/SamuelMarks/fortran-serde.git" }
```

---

## 2. Pillar 1 — JSON Parsing, DOM, Streaming, RFC Standards & Scientific Arrays

### Strict / Comment-Tolerant Parsing, Pointer, JSONPath, JCS & Schema (`Fortran 2003+`)

```fortran
PROGRAM pillar1_demo
  USE fortran_serde
  IMPLICIT NONE (TYPE, EXTERNAL)

  TYPE(fserde_json) :: jdoc, jprice, jmatches, jschema
  CHARACTER(LEN=:), ALLOCATABLE :: compact_out, pretty_out, jcs_out
  INTEGER(INT32) :: rc

  ! Parse JSON and serialize compact (0), pretty (1), and RFC 8785 Canonical JCS
  rc = jdoc%parse('{"z":2,"items":[{"sku":"A1","price":19.5},{"sku":"B2","price":42.0}]}')
  rc = jdoc%serialize(compact_out, 0_INT32)
  rc = jdoc%serialize(pretty_out, 1_INT32)
  rc = fserde2023_canonical_jcs(jdoc, jcs_out)

  ! RFC 6901 JSON Pointer (0-based array segments per RFC 6901)
  rc = jdoc%pointer_get('/items/1/price', jprice)

  ! RFC 9535 JSONPath (query_all=.TRUE. returns JSONArray of all matches)
  rc = jdoc%jsonpath('$.items[*].price', .TRUE., jmatches)

  ! Draft 2020-12 / OpenAPI 3.2 Schema validation
  rc = jschema%parse('{"type":"object","required":["z","items"]}')
  rc = fserde2023_schema_validate(jschema, jdoc)
END PROGRAM pillar1_demo
```

### Column-Major 2D Submatrices (`ld_rows >= n_rows`) & Strided Slices (`Fortran 2008 / 2018`)

```fortran
PROGRAM scientific_arrays_demo
  USE fortran_serde
  IMPLICIT NONE (TYPE, EXTERNAL)

  REAL(REAL64), DIMENSION(8, 4), TARGET :: big_workspace
  REAL(REAL64), DIMENSION(:), ALLOCATABLE :: alloc_vec
  TYPE(fserde_json) :: jsub, jstride, jvec
  INTEGER(INT32) :: rc, out_r, out_c

  big_workspace = 1.0_REAL64

  ! Fortran 2008: Serialize active 3x2 submatrix inside 8x4 workspace (ld_rows = 8)
  rc = fserde2008_mat_to_json(big_workspace, 3_INT32, 2_INT32, &
      fortran_serde_order_col_major, jsub)
  rc = fserde2008_mat_from_json(jsub, fortran_serde_order_col_major, &
      big_workspace, out_r, out_c)

  ! Fortran 2018: Serialize non-contiguous row stride big_workspace(1:8:2, 1:3)
  rc = fserde2018_array_to_json(big_workspace(1:8:2, 1:3), jstride)

  ! Fortran 2018: Allocate & hydrate REAL64(:), ALLOCATABLE directly from JSON via CFI_allocate!
  rc = jvec%parse('[1.25, 2.5, 3.75, 5.0]')
  rc = fserde2018_vec_from_json_alloc(jvec, alloc_vec)
END PROGRAM scientific_arrays_demo
```

---

## 3. Pillar 2 — Struct / Class / Record `<->` JSON, Patching, Validation & Form Codecs

### `TYPE, BIND(C)` Reflection, `camelCase`, Aliases, OpenAPI Schema & RFC 6902 Patching

```fortran
PROGRAM pillar2_struct_demo
  USE, INTRINSIC :: ISO_C_BINDING
  USE fortran_serde
  IMPLICIT NONE (TYPE, EXTERNAL)

  TYPE, BIND(C) :: account_dto_t
    INTEGER(C_INT32_T) :: account_id
    INTEGER(C_INT32_T) :: tier_code
    REAL(C_DOUBLE)     :: balance_usd
  END TYPE account_dto_t

  TYPE(account_dto_t), TARGET :: acc, acc_next
  TYPE(fserde_enum_meta) :: tier_meta
  TYPE(fserde_struct_meta) :: acc_meta
  TYPE(fserde_json) :: j_a, j_b, j_patch, j_schema
  CHARACTER(LEN=:), ALLOCATABLE :: json_out
  INTEGER(INT32) :: rc, f_id, f_tr, f_bl

  rc = tier_meta%create('Tier', fortran_serde_case_screaming_snakecase, .TRUE.)
  rc = tier_meta%add_variant('free', 0_INT32)
  rc = tier_meta%add_variant('enterprise', 1_INT32)

  rc = acc_meta%create('accounts', 16_INT32, fortran_serde_case_camelcase, &
      deny_unknown=.TRUE.)
  rc = acc_meta%add_field('account_id', fortran_serde_fkind_i32, &
      fserde_byte_offset(C_LOC(acc), C_LOC(acc%account_id)), 4_INT32, .TRUE., f_id)
  rc = acc_meta%set_pk(f_id)
  rc = acc_meta%add_alias(f_id, 'id')
  rc = acc_meta%add_field('tier_code', fortran_serde_fkind_enum, &
      fserde_byte_offset(C_LOC(acc), C_LOC(acc%tier_code)), 4_INT32, .TRUE., f_tr)
  rc = acc_meta%set_enum_ref(f_tr, tier_meta)
  rc = acc_meta%add_field('balance_usd', fortran_serde_fkind_f64, &
      fserde_byte_offset(C_LOC(acc), C_LOC(acc%balance_usd)), 8_INT32, .TRUE., f_bl)

  ! Deserialize using alias "id" + case-insensitive enum -> serialize as camelCase
  rc = acc_meta%from_json_str('{"id":42,"tierCode":"enterprise","balanceUsd":1250.5}', &
      C_LOC(acc))
  rc = acc_meta%to_json_str(C_LOC(acc), json_out)
  ! json_out => {"accountId":42,"tierCode":"ENTERPRISE","balanceUsd":1250.5}

  ! Compute RFC 6902 JSON Patch diff and apply directly onto a live struct!
  acc_next = account_dto_t(42, 1, 2500.0_C_DOUBLE)
  rc = acc_meta%to_json_val(C_LOC(acc), j_a)
  rc = acc_meta%to_json_val(C_LOC(acc_next), j_b)
  rc = fserde2023_json_diff_rfc6902(j_a, j_b, j_patch)
  rc = fserde2023_struct_apply_rfc6902(acc_meta, C_LOC(acc), j_patch)

  ! Generate Draft 2020-12 / OpenAPI 3.2 JSON Schema
  rc = acc_meta%to_schema(j_schema)
END PROGRAM pillar2_struct_demo
```

### `application/x-www-form-urlencoded` Query/Form Binding (`fortran_serde_c`)

`fortran_serde_struct_to_form_urlencoded` and `fortran_serde_struct_from_form_urlencoded` encode and decode URL query strings and HTML form bodies (`accountId=42&tierCode=ENTERPRISE&balanceUsd=2500`) with full `%XX` percent-encoding and `+`-space handling for `fortran-rest-framework` route handlers.

---

## 4. Pillar 3 — Enum `<->` String, Case Rules, Aliases, `@serde(other)` & Views

```fortran
PROGRAM pillar3_enum_demo
  USE, INTRINSIC :: ISO_C_BINDING
  USE fortran_serde
  IMPLICIT NONE (TYPE, EXTERNAL)

  TYPE(fserde_enum_meta) :: emeta
  CHARACTER(LEN=:), ALLOCATABLE :: wire
  CHARACTER(KIND=C_CHAR), DIMENSION(:), POINTER :: zview
  INTEGER(INT32), DIMENSION(3) :: codes_in, codes_out
  CHARACTER(LEN=16), DIMENSION(3) :: wires_arr
  INTEGER(INT32) :: rc, idx_del, idx_oth, parsed_code, vlen

  ! Create kebab-case enum with case-insensitive matching
  rc = emeta%create('JobAction', fortran_serde_case_kebabcase, .TRUE.)
  rc = emeta%add_variant(' DryRun ', 10_INT32) ! -> "dry-run"
  rc = emeta%add_variant('ForceDelete', 20_INT32, out_idx=idx_del)
  rc = emeta%add_alias(idx_del, 'rm')
  rc = emeta%add_variant('UnknownAction', 99_INT32, out_idx=idx_oth)
  rc = emeta%set_other(idx_oth)

  rc = emeta%to_str(20_INT32, wire)             ! "force-delete"
  rc = emeta%from_str('rm', parsed_code)        ! 20 (via alias)
  rc = emeta%from_str('FUTURE_OP', parsed_code) ! 99 (via @serde(other))

  ! Zero-copy pointer view over internal C wire string (no heap allocation!)
  rc = fserde2023_enum_str_view(emeta, 20_INT32, zview, vlen)

  ! Contiguous vectorized batch array conversion (Fortran 2008)
  codes_in = [10_INT32, 20_INT32, 99_INT32]
  rc = fserde2008_enum_vec_to_str(emeta, codes_in, wires_arr)
  rc = fserde2008_enum_vec_from_str(emeta, wires_arr, codes_out)
END PROGRAM pillar3_enum_demo
```

---

## 5. Pillar 4 — 5-Dialect SQL Serde (`Scalar`, `Scalar[]`, `Struct`, `Struct[]`)

###Supported Dialects

- `fortran_serde_dialect_sqlite` (`0`) — `"ident"`, `?`, `ON CONFLICT("pk") DO UPDATE SET ...`
- `fortran_serde_dialect_postgres` (`1`) — `"ident"`, `$1..$N`, `= ANY($1)`, `ON CONFLICT("pk") DO UPDATE SET ...`
- `fortran_serde_dialect_mysql` (`2`) — `` `ident` ``, `?`, `ON DUPLICATE KEY UPDATE ... = VALUES(...)`
- `fortran_serde_dialect_db2` (`3`) — `"ident"`, `?`, `MERGE INTO ... USING (VALUES (...)) ...`
- `fortran_serde_dialect_odbc` (`4`) — `"ident"`, `?` ANSI positional parameters

### Live SQLite Persistence + Automatic `CFI_allocate` Hydration (`Fortran 2018/2023`)

```fortran
PROGRAM pillar4_sql_demo
  USE, INTRINSIC :: ISO_C_BINDING
  USE fortran_serde
  IMPLICIT NONE (TYPE, EXTERNAL)

  TYPE(fserde_struct_meta) :: smeta
  TYPE(fserde_sql_session) :: db
  TYPE(fserde2018_kv_row_t), DIMENSION(4), TARGET :: batch
  TYPE(fserde2018_kv_row_t), DIMENSION(:), ALLOCATABLE :: hydrated
  REAL(REAL64), DIMENSION(:), ALLOCATABLE :: metrics_vec
  CHARACTER(LEN=:), ALLOCATABLE :: ddl_pg, upsert_db2
  INTEGER(INT32) :: rc, n_hyd
  INTEGER(INT64) :: row_cnt
  LOGICAL :: is_null

  rc = fserde2018_kv_row_meta_init('measurements', smeta)

  ! Mode 1: Pure dialect DDL/DML rendering (no live DB required!)
  rc = smeta%to_ddl(fortran_serde_dialect_postgres, ddl_pg)
  batch(1) = fserde2018_kv_row_t(1, 10, 1.5_C_DOUBLE)
  batch(2) = fserde2018_kv_row_t(2, 20, 2.5_C_DOUBLE)
  batch(3) = fserde2018_kv_row_t(3, 10, 3.5_C_DOUBLE)
  batch(4) = fserde2018_kv_row_t(4, 20, 4.5_C_DOUBLE)
  rc = fserde2023_render_sql_dml(fortran_serde_dialect_db2, &
      fortran_serde_sql_dml_upsert, smeta, C_LOC(batch(1)), upsert_db2)

  ! Mode 2: Live SQLite execution — strided slice bulk UPSERT + CFI_allocate hydration!
  rc = db%open(':memory:')
  rc = db%exec_ddl(smeta)

  ! Persist only odd-indexed elements batch(1:4:2) directly via TS-29113 CFI stride!
  rc = fserde2018_sql_insert_structs(db, smeta, batch(1:4:2), upsert=.TRUE.)

  ! Hydrate scalar COUNT(*)
  rc = db%query_scalar_i64('SELECT COUNT(*) FROM measurements', row_cnt, is_null)

  ! Hydrate 1D REAL64(:), ALLOCATABLE vector via CFI_allocate
  rc = fserde2018_sql_query_vec_f64_alloc(db, &
      'SELECT metric FROM measurements ORDER BY id', metrics_vec, n_hyd)

  ! Hydrate TYPE(fserde2018_kv_row_t)(:), ALLOCATABLE struct array via CFI_allocate
  rc = fserde2018_hydrate_kv_rows_sql(db, &
      'SELECT * FROM measurements ORDER BY id', smeta, hydrated, n_hyd)

  rc = db%close()
END PROGRAM pillar4_sql_demo
```

---

## 6. Era-by-Era Recipes Across All 12 FORTRAN / Fortran Standards (`1957–2023`)

### Era 1 — 1957 IBM 704 `FORTRAN (I)` (`fsrd57.f`)
Uses only `DIMENSION`, `EQUIVALENCE`, 3-way arithmetic `IF`, unpacked `A1` ASCII arrays, and `IS1JSN` / `IS1REC` / `IS1ENM` / `IS1SQL`:
```fortran
      DIMENSION NA1(3), ID(2), JBUF(64)
      NA1(1) = 84
      NA1(2) = 66
      NA1(3) = 76
      IMET = IS1REC(10, 0, 0, NA1, 3, 0)
      IF (IMET) 90, 90, 10
   10 IDB = IS1SQL(30, 0, 0, NA1, 0, IDUM)
      IRES = IS1SQL(31, IDB, 0, ID, 0, IDUM)
   90 END
```

### Era 2 — 1958 `FORTRAN II` (`fsrd58.f`)
Adds `SUBROUTINE`, `CALL`, `RETURN`, and shared status block `COMMON /FSR2CM/`:
```fortran
      COMMON /FSR2CM/ I2LAST, I2DBSL, I2JSHD, I2METD, I2RECD, I2ENMD
      CALL FS2INI(IERR)
      CALL FS2CLN(IERR)
      END
```

### Era 3 — 1958–61 `FORTRAN III` (`fsrd60.f`)
Adds packed 4-character `A4` Hollerith words, `IFS3BM` 31-bit boolean bitmasks, and incremental `IFS3PC` / `FS3PSH` streaming JSON push parsing:
```fortran
      DIMENSION JCHK(2)
      IPSH = IFS3PC(0)
      MASK = IFS3BM(0, 3, 1)
      CALL FS3CLN(IERR)
      END
```

### Era 4 — 1962 `FORTRAN IV` (`fsrd62.f`)
Adds `BLOCK DATA FSR4BD`, `LOGICAL`, `DOUBLE PRECISION`, `DATA` Hollerith initialization, and `FS4QMX` 2D column-major matrix `<->` SQL serde:
```fortran
      EXTERNAL FSR4BD
      INTEGER IDB, IERR
      DOUBLE PRECISION DMAT(4, 2)
      CALL FS4INI(IERR)
      CALL FS4QEX(0, IDB, DMAT, 0, IERR)
      CALL FS4QEX(2, IDB, DMAT, 0, IERR)
      CALL FS4CLN(IERR)
      END
```

### Era 5 — 1966 `ANSI FORTRAN 66` (`fsrd66.f`)
Strict ANSI X3.9-1966 (`FS6INI`, `FS6BLK`, `FS6JSN`, `FS6ENM`, `FS6SRD`, `FS6QSC`) with 1-trip-safe `DO` loops and pure `nH` Hollerith constants. See [`examples/f66_steam_catalog_serde.f`](examples/f66_steam_catalog_serde.f).

### Era 6 — 1978 `ANSI FORTRAN 77` (`fsrd77.f` + `fortran_serde_f77.inc`)
Native `CHARACTER*(*)`, `INTEGER PARAMETER` constants, SOA parallel columns, and optional DEC `STRUCTURE` / `RECORD` byte-offset reflection via `FS77OF`:
```fortran
      PROGRAM F77DEMO
      IMPLICIT NONE
      INCLUDE 'fortran_serde_f77.inc'
      INTEGER IERR, IHND, IVAL, LOUT
      DOUBLE PRECISION DVAL
      LOGICAL LVAL
      CHARACTER*64 JOUT, SOUT

      CALL FS77IN(IERR)
      CALL FS77JP(0, '{"temp":21.5,"ok":true,"station":"AKL"}', IHND,
     1 IERR)
      CALL FS77JG(IHND, 'station', 4, IVAL, DVAL, LVAL, SOUT, LOUT,
     1 IERR)
      CALL FS77JS(IHND, 2, JOUT, LOUT, IERR)
      CALL FS77FR(IHND, IERR)
      CALL FS77CL(IERR)
      END
```

### Era 7 — 1991 `Fortran 90` (`MODULE fortran_serde_f90`)
Overloaded generic interfaces (`fserde90_to_json`, `fserde90_from_json`, `fserde90_enum_to_str`, `fserde90_enum_from_str`, `fserde90_to_sql`, `fserde90_from_sql`) and `OPTIONAL` flags:
```fortran
PROGRAM f90_demo
  USE fortran_serde_f90
  IMPLICIT NONE
  TYPE(fserde90_json_t) :: jdoc
  TYPE(fserde90_err_t) :: err
  INTEGER :: port

  CALL fserde90_init(err)
  CALL fserde90_from_json('{"port":8080 /* http */}', jdoc, err, &
      allow_comments=.TRUE.)
  CALL fserde90_json_get_i32(jdoc, 'port', port, err)
  CALL fserde90_free_json(jdoc, err)
  CALL fserde90_cleanup(err)
END PROGRAM f90_demo
```

### Era 8 — 1997 `Fortran 95` (`MODULE fortran_serde_f95`)
`PURE` & `ELEMENTAL` enum `<->` string conversion across 1D/2D/3D arrays, `PURE ELEMENTAL` predicates (`fserde95_is_ok`, `fserde95_is_json_container`), and `FORALL` matrix transforms:
```fortran
PROGRAM f95_demo
  USE fortran_serde_f95
  IMPLICIT NONE
  TYPE(fserde95_enum_table_t) :: tbl
  INTEGER, DIMENSION(2, 2) :: grid_codes
  CHARACTER(LEN=fserde95_wire_len), DIMENSION(2, 2) :: grid_wires
  INTEGER :: rc

  CALL fserde95_pure_enum_add(tbl, 1, 'idle', rc)
  CALL fserde95_pure_enum_add(tbl, 2, 'active', rc)
  grid_codes = RESHAPE((/ 1, 2, 2, 1 /), (/ 2, 2 /))
  grid_wires = fserde95_pure_enum_to_str(tbl, grid_codes) ! ELEMENTAL 2D!
END PROGRAM f95_demo
```

### Eras 9..12 — `Fortran 2003`, `Fortran 2008`, `Fortran 2018`, `Fortran 2023`
Covered in Sections 2–5 above and in runnable programs [`examples/f2003_rest_dto_enum_sql.f90`](examples/f2003_rest_dto_enum_sql.f90), [`examples/f2018_cfi_bulk_struct_and_matrix.f90`](examples/f2018_cfi_bulk_struct_and_matrix.f90), and [`examples/f2023_enumeration_openapi_pipeline.f90`](examples/f2023_enumeration_openapi_pipeline.f90).

---

## 7. Zero-Copy Interop with `fortran-rest-framework` & `fortran-orm`

### Zero-Copy `JSON_Value *` Handoff (`fortran-rest-framework` / `c-rest-framework`)

```fortran
SUBROUTINE handle_rest_endpoint(req_json_ptr, resp_json_ptr, rc)
  USE, INTRINSIC :: ISO_C_BINDING
  USE fortran_serde
  IMPLICIT NONE (TYPE, EXTERNAL)

  TYPE(C_PTR), INTENT(IN)  :: req_json_ptr
  TYPE(C_PTR), INTENT(OUT) :: resp_json_ptr
  INTEGER(INT32), INTENT(OUT) :: rc
  TYPE(fserde_json) :: jreq, jresp

  ! Wrap incoming cdd-c JSON_Value* without copying or taking ownership
  rc = jreq%borrow_raw(req_json_ptr)
  IF (rc /= fortran_serde_ok) RETURN

  ! Build response JSON DOM and detach ownership directly to HTTP response
  rc = jresp%parse('{"status":"accepted"}')
  IF (rc == fortran_serde_ok) rc = jresp%detach_raw(resp_json_ptr)
END SUBROUTINE handle_rest_endpoint
```

### Zero-Copy `fortran-orm` / `c-orm` Database Handle Borrowing

```fortran
SUBROUTINE hydrate_in_existing_transaction(fortran_orm_db_handle, smeta, rows, rc)
  USE, INTRINSIC :: ISO_C_BINDING
  USE fortran_serde
  IMPLICIT NONE (TYPE, EXTERNAL)

  TYPE(C_PTR), INTENT(IN) :: fortran_orm_db_handle
  TYPE(fserde_struct_meta), INTENT(IN) :: smeta
  TYPE(fserde2018_kv_row_t), DIMENSION(:), ALLOCATABLE, INTENT(INOUT) :: rows
  INTEGER(INT32), INTENT(OUT) :: rc
  TYPE(fserde_sql_session) :: borrowed_db

  ! Unwraps either a fortran_orm_db_t* wrapper or raw c_orm_db_t* (owns_db=.FALSE.)
  rc = borrowed_db%borrow_orm_db(fortran_orm_db_handle)
  IF (rc == fortran_serde_ok) THEN
    rc = fserde2018_hydrate_kv_rows_sql(borrowed_db, &
        'SELECT * FROM kv_items', smeta, rows)
  END IF
  ! Closing or finalizing borrowed_db leaves the caller's transaction open!
END SUBROUTINE hydrate_in_existing_transaction
```

---

## 8. Direct ISO C89 API, Error Handling & Deterministic OOM Testing

```c
#include "fortran_serde_ffi.h"
#include <string.h>

fortran_serde_error_t c89_example(void) {
  fortran_serde_i32_t hj = 0;
  fortran_serde_i64_t count = 0;
  fortran_serde_error_t rc;
  fortran_serde_error_t rel_rc;

  rc = fortran_serde_alloc_init();
  if (rc != FORTRAN_SERDE_OK) {
    return rc;
  }

  rc = fortran_serde_json_parse_str("{\"count\":9007199254740993}", 26u, &hj);
  if (rc == FORTRAN_SERDE_OK) {
    rc = fortran_serde_json_obj_dotget_i64(hj, "count", 5u, &count);
  }

  rel_rc = (hj > 0) ? fortran_serde_json_free(hj) : FORTRAN_SERDE_OK;
  return fortran_serde_error_keep(rc, rel_rc);
}
```

### Inspecting Human-Readable Diagnostics

- `fortran_serde_error_name(rc, buf, cap, &len)` — returns canonical enumerator string (e.g. `"FORTRAN_SERDE_ERROR_SCHEMA_INVALID"`).
- `fortran_serde_error_category(rc, buf, cap, &len)` — returns domain category (`"ok"`, `"system"`, `"ffi"`, `"parse"`, `"serde"`, `"sql"`).
- `fortran_serde_error_format(rc, ctx, ctx_len, buf, cap, &len)` — formats `"<NAME> (<category>): <context>"` into blank-padded Fortran `CHARACTER` buffers.
