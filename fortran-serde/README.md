# `fortran-serde`

<!-- SHIELDS_START -->
[![Function Coverage](https://img.shields.io/badge/function_coverage-100.0%25-brightgreen)](UNDERCOVERED.md)
[![Line Coverage](https://img.shields.io/badge/line_coverage-100.0%25-brightgreen)](UNDERCOVERED.md)
[![Branch Coverage](https://img.shields.io/badge/branch_coverage-100.0%25-brightgreen)](UNDERCOVERED.md)
[![Doc Coverage](https://img.shields.io/badge/doc_coverage-100.0%25-brightgreen)](Doxyfile)
[![Fortran Standards](https://img.shields.io/badge/Fortran-1957_FORTRAN_I_--_Fortran_2023_(12%2F12)-blue)](docs/STANDARDS_MATRIX.md)
[![C Standard](https://img.shields.io/badge/C-ISO_C89_%2F_ANSI_C-informational)](CMakeLists.txt)
[![License](https://img.shields.io/badge/license-Apache--2.0%20OR%20MIT-brightgreen)](README.md)
<!-- SHIELDS_END -->
[![CI & Release](https://github.com/SamuelMarks/fortran-serde/actions/workflows/ci.yml/badge.svg)](https://github.com/SamuelMarks/fortran-serde/actions/workflows/ci.yml)

Universal, zero-panic **ISO C89 (`-std=c89 -pedantic`) + 12-Standard FORTRAN / Fortran (`1957 IBM 704 FORTRAN I` through `ISO Fortran 2023`)** serialization, deserialization, runtime reflection, OpenAPI 3.2 / JSON Schema validation, and 5-dialect relational SQL hydration library.

`fortran-serde` unites [`cdd-c`](https://github.com/SamuelMarks/cdd-c) (RFC 8259 JSON DOM, streaming push parser, Pointer/JSONPath/Patch/JCS/Schema, `CddSerdeCaseRule`, and Fortran `ISO_C_BINDING` codegen) with [`c-orm`](https://github.com/SamuelMarks/c-orm) / [`fortran-orm`](https://github.com/SamuelMarks/fortran-orm) (parameterized SQLite, PostgreSQL, MySQL, IBM Db2, and ODBC 3.52 persistence & hydration) so legacy scientific decks, column-major HPC solvers, and modern [`fortran-rest-framework`](https://github.com/SamuelMarks/fortran-rest-framework) microservices share one strongly-typed data layer.

---

## Ecosystem Position

```mermaid
flowchart LR
    CDDC["cdd-c\n(JSON, Schema, Reflection, FFI Gen)"] --> FS["fortran-serde\n(4 Pillars · 12 Fortran Eras · 5 SQL Dialects)"]
    CORM["c-orm & fortran-orm\n(SQLite · Postgres · MySQL · Db2 · ODBC)"] --> FS
    FAH["fortran-abstract-http\n(HTTP Transport)"] --> FRF["fortran-rest-framework\n(REST Controllers, OpenAPI & ORM)"]
    FS --> FRF
    CORM --> FRF
```

---

## The Four Pillars

| Pillar | Scope & Standards Supported |
| :--- | :--- |
| **1. To/Fro JSON** | Strict RFC 8259 & relaxed JSON5-lite (comments, trailing commas, duplicate-key rejection, depth limits), incremental **streaming push parser**, **NDJSON / JSON Lines**, exact `int8`/`int16`/`int32`/`int64`/`uint64`/`int128`/`uint128`, `REAL32`/`REAL64`, `COMPLEX64`/`COMPLEX128`, embedded-`NUL`-safe UTF-8 strings, zero-copy string views, **RFC 6901 JSON Pointer**, **RFC 9535 JSONPath**, **RFC 7396 Merge Patch**, **RFC 6902 JSON Patch & Diff**, **RFC 8785 Canonical JCS**, **Draft 2020-12 / OpenAPI 3.2 Schema validation**, 1D vectors, 2D column-major submatrices (`ld_rows >= n_rows`), N-D column-major scientific tensors, and zero-copy `JSON_Value *` handoff. |
| **2. To/Fro Struct / Class / Record & JSON** | Bidirectional reflection across **Byte-Offset `TYPE, BIND(C)` / OOP `CLASS` / DEC `STRUCTURE`+`RECORD`** (`FORTRAN 77` & `Fortran 2003–2023`) **and** **Slot / Parallel-Array SOA bindings** (`DIMENSION`+`EQUIVALENCE` & `COMMON` in `FORTRAN I–Fortran 95`). Full `@serde` parity: container `rename_all` (`camelCase`, `snake_case`, `PascalCase`, `kebab-case`, `SCREAMING_SNAKE_CASE`, `SCREAMING-KEBAB-CASE`, `Train-Case`, `lowercase`, `UPPERCASE`), separate `ser`/`de` case overrides, prefix/suffix, `deny_unknown_fields`, tag discriminators, explicit field `rename`, multiple `aliases`, `nullable` companion flags, `default_json`, `skip` / `skip_serializing_if` (`NULL`, `EMPTY`, `ZERO`), nested `flatten`, numeric/length/pattern/`unique_items` validation, live struct RFC 6902/7396 patching, **`application/x-www-form-urlencoded`** query/form codecs, and schema-less `abstract_struct` dictionaries. |
| **3. To/Fro Enum & Str** | Bidirectional conversion between Fortran enumerations (`1957 INTEGER` codes, `FORTRAN 77 PARAMETER` constants, `Fortran 90/95 MODULE` constants, `Fortran 2003 ENUM, BIND(C)`, and `Fortran 2023 ENUMERATION TYPE`) and strings (`A1` unpacked ASCII, `A4` packed Hollerith, fixed `CHARACTER*(*)`, `CHARACTER(LEN=:), ALLOCATABLE`, and zero-copy `C_F_POINTER` / `C_F_STRPOINTER` views)—complete with `rename_all` case transforms, explicit wire names, multi-alias matching, ASCII case-insensitive matching, `skip`, forward-compatible `@serde(other)` fallback, vectorized 1D array conversion, JSON string/int codecs, and OpenAPI `enum` schema generation. |
| **4. To/Fro SQL & `{Scalar, Scalar[], Struct, Struct[]}`** | Dual **Pure Parameterized SQL AST Rendering** (zero live DB required) **and** **Live `c-orm` / `fortran-orm` Execution & Hydration** across **5 SQL dialects** (`SQLite`, `PostgreSQL`, `MySQL`, `IBM Db2`, `ODBC 3.52`):<br>• **Scalar `<->` SQL**: all integer/float widths, 38-digit `DECIMAL`, `LOGICAL`, `CHARACTER`/`A1`/`A4`, `COMPLEX`, `ENUM`, and SQL `NULL` tracking.<br>• **Array of Scalar `<->` SQL**: transactional 1D vector `INSERT`/`UPSERT`, `WHERE col IN (?, ...)` / PostgreSQL `= ANY($1)`, PG array literals / JSON / IEEE-754 `BLOB`, `CFI_allocate` vector hydration, and zero-transpose 2D column-major submatrix `A(ld_rows, n_cols)` persistence & hydration.<br>• **Struct / Record `<->` SQL**: dialect `CREATE TABLE` DDL generation (PK, `UNIQUE`, `NOT NULL`, `CHECK` enum constraints, `REFERENCES` FKs), reverse SQL DDL & `SELECT` projection parsing into `STRUCT_META`, parameterized `INSERT` / dialect `UPSERT` / `UPDATE` / `DELETE` / `SELECT`, `abstract_struct`, and `hydrate_router`.<br>• **Array of Struct / Record `<->` SQL**: chunked multi-row bulk `INSERT`/`UPSERT` and multi-row `SELECT` hydration across contiguous AOS `TYPE, BIND(C)` arrays, strided TS-29113 `CFI_cdesc_t` slices, single-call `CFI_allocate` `ALLOCATABLE` struct arrays, and legacy `FORTRAN I–95` SOA parallel columns. |

---

## Complete 12-Standard FORTRAN / Fortran Compatibility Matrix (`1957–2023`)

| # | Standard | Year | Source Form | Max Ident | SDK Target | Source Path | Key Idioms |
| :-: | :--- | :-: | :--- | :-: | :--- | :--- | :--- |
| 1 | **FORTRAN (I)** | 1957 | Fixed 72-col | 6 (`A–Z0–9`) | `fortran_serde_f57` | [`fortran/era/f57/fsrd57.f`](fortran/era/f57/fsrd57.f) | `IS1*` functions, 3-way arithmetic `IF`, `EQUIVALENCE`, unpacked `A1` |
| 2 | **FORTRAN II** | 1958 | Fixed 72-col | 6 | `fortran_serde_f58` | [`fortran/era/f58/fsrd58.f`](fortran/era/f58/fsrd58.f) | `CALL FS2*` subroutines, `COMMON /FSR2CM/`, SOA `DIMENSION` |
| 3 | **FORTRAN III** | 1958–61 | Fixed 72-col | 6 | `fortran_serde_f60` | [`fortran/era/f60/fsrd60.f`](fortran/era/f60/fsrd60.f) | `FS3*`, 4-char `A4` Hollerith words, `IFSRDB` bitmasks, push JSON |
| 4 | **FORTRAN IV** | 1962 | Fixed 72-col | 6 | `fortran_serde_f62` | [`fortran/era/f62/fsrd62.f`](fortran/era/f62/fsrd62.f) | `BLOCK DATA FSR4BD`, `LOGICAL`, `DOUBLE PRECISION` 2D matrices |
| 5 | **FORTRAN 66** | 1966 | Fixed 72-col | 6 | `fortran_serde_f66` | [`fortran/era/f66/fsrd66.f`](fortran/era/f66/fsrd66.f) | Strict ANSI X3.9-1966, 1-trip-safe `DO`, pure `nH` Hollerith |
| 6 | **FORTRAN 77** | 1978 | Fixed 72-col | 6 | `fortran_serde_f77` | [`fortran/era/f77/fsrd77.f`](fortran/era/f77/fsrd77.f) | `CHARACTER*(*)`, `PARAMETER` (`fortran_serde_f77.inc`), DEC `RECORD` |
| 7 | **Fortran 90** | 1991 | Free-form | 31 | `fortran_serde_f90` | [`fortran/era/f90/fortran_serde_f90.f90`](fortran/era/f90/fortran_serde_f90.f90) | `MODULE` encapsulated handles, generic `INTERFACE`s, `ALLOCATABLE` |
| 8 | **Fortran 95** | 1997 | Free-form | 31 | `fortran_serde_f95` | [`fortran/era/f95/fortran_serde_f95.f95`](fortran/era/f95/fortran_serde_f95.f95) | `-std=f95`, default init, `PURE` & `ELEMENTAL` N-D enum serde, `FORALL` |
| 9 | **Fortran 2003** | 2004 | Free-form | 63 | `fortran_serde_f2003` | [`fortran/era/f2003/fortran_serde_f2003.f90`](fortran/era/f2003/fortran_serde_f2003.f90) | `ISO_C_BINDING`, OOP `CLASS` + `FINAL` RAII, `TYPE, BIND(C)`, `ENUM, BIND(C)` |
| 10 | **Fortran 2008** | 2010 | Free-form | 63 | `fortran_serde_f2008` | [`fortran/era/f2008/fortran_serde_f2008.f90`](fortran/era/f2008/fortran_serde_f2008.f90) | `MODULE` + `SUBMODULE`, `CONTIGUOUS` zero-copy submatrices, `INT64` |
| 11 | **Fortran 2018** | 2018 | Free-form | 63 | `fortran_serde_f2018` | [`fortran/era/f2018/fortran_serde_f2018.f90`](fortran/era/f2018/fortran_serde_f2018.f90) | `IMPLICIT NONE (TYPE, EXTERNAL)`, `CFI_cdesc_t` `DIMENSION(..)`, `CFI_allocate` |
| 12 | **Fortran 2023** | 2023 | Free-form | 63 | `fortran_serde_f2023` / `fortran-serde` | [`fortran/era/f2023/fortran_serde_f2023.f90`](fortran/era/f2023/fortran_serde_f2023.f90) | `F_C_STRING`, zero-copy string views, `ENUMERATION TYPE`, `SIMPLE`, JCS |

---

## Quick Taste Across 66 Years

### Modern Fortran 2023 (`MODULE fortran_serde`)

```fortran
PROGRAM quickstart_f2023
  USE, INTRINSIC :: ISO_C_BINDING
  USE fortran_serde
  IMPLICIT NONE (TYPE, EXTERNAL)

  TYPE(fserde_enum_meta) :: http_meta
  TYPE(fserde_struct_meta) :: row_meta
  TYPE(fserde_sql_session) :: db
  TYPE(fserde2018_kv_row_t), DIMENSION(:), ALLOCATABLE :: rows
  CHARACTER(LEN=:), ALLOCATABLE :: verb, pg_upsert
  INTEGER(INT32) :: rc, n_rows

  rc = fserde2023_http_enum_init(http_meta)
  rc = fserde2023_http_to_str(http_meta, FSERDE_HTTP_PATCH, verb) ! "PATCH"

  rc = fserde2018_kv_row_meta_init('sensors', row_meta)
  rc = db%open(':memory:')
  rc = db%exec_ddl(row_meta)
  rc = db%exec('INSERT INTO sensors(id, status, metric) VALUES (7, 1, 36.5)')

  ! Single-call C-side CFI_allocate hydration of ALLOCATABLE struct array!
  rc = fserde2018_hydrate_kv_rows_sql(db, 'SELECT * FROM sensors', &
      row_meta, rows, n_rows)

  ! Render PostgreSQL ON CONFLICT DO UPDATE for the hydrated struct
  rc = fserde2023_render_sql_dml(fortran_serde_dialect_postgres, &
      fortran_serde_sql_dml_upsert, row_meta, C_LOC(rows(1)), pg_upsert)
  rc = db%close()
END PROGRAM quickstart_f2023
```

### 1957 IBM 704 FORTRAN (I) (`IS1*` + 3-Way Arithmetic `IF`)

```fortran
      DIMENSION JTXT(8), KEYX(1)
      JTXT(1) = 123
      JTXT(2) = 34
      JTXT(3) = 120
      JTXT(4) = 34
      JTXT(5) = 58
      JTXT(6) = 57
      JTXT(7) = 125
      KEYX(1) = 120
      JHND = IS1JSN(1, 0, JTXT, 7, IDUM)
      IF (JHND) 900, 900, 10
   10 IRES = IS1JSN(3, JHND, KEYX, 1, IVAL)
      IRES = IS1JSN(4, JHND, JTXT, 7, IDUM)
  900 END
```

---

## Building, Installing & Consuming

### Prerequisites

- **C89 Compiler**: GCC, Clang / AppleClang, or MSVC
- **Fortran Compiler**: `gfortran` (`>= 10` recommended for TS 29113 & `-std=f2023`) or LLVM `flang`
- **Build Tooling**: CMake `>= 3.20` (with Ninja or Make) or Fortran Package Manager (`fpm`)
- **Optional Developer Gate Tools**: `doxygen`, `gcovr`, `cppcheck`, `clang-format`, Python 3 (`libclang` for FFI AST verification)

> **Automatic Dependency Resolution**: If sibling checkouts `../cdd-c` and `../c-orm` exist on disk, CMake consumes them directly; otherwise CMake fetches them automatically from GitHub via `FetchContent`.

### Standard Build & Verification Commands

```sh
# Configure, build C89 + all 12 Fortran SDKs + 26 CTest suites + 6 examples, and run tests
make test

# Run individual quality gates
make doc-check       # 100% Doxygen (WARN_AS_ERROR=YES) + Fortran + Python doc audit
make dialect-check   # 12-era punch-card/keyword audit, no-panics, enum-returns & zero cdd-c drift
make lint            # clang-format --Werror + dialect-check + cppcheck --std=c89
make coverage        # 100.0% function, line & branch gcovr gate + ASan & UBSan
make shields         # Regenerate dynamic coverage shields in README.md

# Execute every gate end-to-end
make check-all
```

### Consuming via CMake (`find_package` or `FetchContent`)

```cmake
# Option A: Installed package (fortran-serde-config.cmake)
find_package(fortran-serde REQUIRED)
target_link_libraries(my_service PRIVATE fortran-serde::fortran-serde)

# Option B: CMake FetchContent
include(FetchContent)
FetchContent_Declare(
  fortran_serde
  GIT_REPOSITORY https://github.com/SamuelMarks/fortran-serde.git
  GIT_TAG main
)
FetchContent_MakeAvailable(fortran_serde)
target_link_libraries(my_service PRIVATE fortran-serde::fortran-serde)
```

You can also link a specific historical standard target (`fortran_serde_f57`, `fortran_serde_f66`, `fortran_serde_f77`, `fortran_serde_f90`, `fortran_serde_f95`, `fortran_serde_f2003`, `fortran_serde_f2008`, `fortran_serde_f2018`, `fortran_serde_f2023`) or the pure ISO C89 library (`fortran-serde::fortran_serde_c`), or consume via `pkg-config --cflags --libs fortran-serde`.

---

## Runnable Multi-Era Examples (`examples/`)

| Target | Source File | Era | Highlights |
| :--- | :--- | :-: | :--- |
| `example_f57_reactor` | [`examples/f57_1957_reactor_serde.f`](examples/f57_1957_reactor_serde.f) | 1957 FORTRAN (I) | `EQUIVALENCE` reactor telemetry `<->` JSON, `INTEGER` enum `<->` `A1`, SQLite persistence |
| `example_f66_steam_catalog` | [`examples/f66_steam_catalog_serde.f`](examples/f66_steam_catalog_serde.f) | 1966 FORTRAN 66 | Strict X3.9-1966 `nH` Hollerith enum/record `<->` JSON & SQLite hydration |
| `example_f77_weather_soa` | [`examples/f77_weather_soa_sql_json.f`](examples/f77_weather_soa_sql_json.f) | 1978 FORTRAN 77 | `CHARACTER*(*)`, `PARAMETER` enums, SOA weather station arrays `<->` SQL & NDJSON |
| `example_f2003_rest_dto` | [`examples/f2003_rest_dto_enum_sql.f90`](examples/f2003_rest_dto_enum_sql.f90) | Fortran 2003 | OOP `TYPE, BIND(C)` DTOs + `ENUM, BIND(C)` hydrated from SQLite & detached as `JSON_Value *` |
| `example_f2018_cfi_bulk` | [`examples/f2018_cfi_bulk_struct_and_matrix.f90`](examples/f2018_cfi_bulk_struct_and_matrix.f90) | Fortran 2018 | `CFI_allocate` `ALLOCATABLE` struct-array SQL hydration & strided 2D matrix roundtrip |
| `example_f2023_openapi_pipeline` | [`examples/f2023_enumeration_openapi_pipeline.f90`](examples/f2023_enumeration_openapi_pipeline.f90) | Fortran 2023 | `ENUMERATION TYPE` `<->` str, zero-copy string views, RFC 6902 struct patching, 5-dialect SQL |

---

## Documentation

- [**System Architecture & Mermaid Diagrams (`ARCHITECTURE.md`)**](ARCHITECTURE.md)
- [**Comprehensive Multi-Era Usage Guide (`USAGE.md`)**](USAGE.md)
- [**12-Standard FORTRAN / Fortran Dialect Matrix (`docs/STANDARDS_MATRIX.md`)**](docs/STANDARDS_MATRIX.md)
- [**5-Dialect SQL Serde & `c-orm` / `fortran-orm` Guide (`docs/SQL_SERDE.md`)**](docs/SQL_SERDE.md)
- [**Enum & Struct Reflection Guide (`docs/ENUM_AND_STRUCT_SERDE.md`)**](docs/ENUM_AND_STRUCT_SERDE.md)
- [**Public C89 & Fortran API Reference (`docs/API_REFERENCE.md`)**](docs/API_REFERENCE.md)
- [**Unified Error Model (`docs/ERRORS.md`)**](docs/ERRORS.md)
- [**Memory Ownership, Handles & OOM Safety (`docs/MEMORY.md`)**](docs/MEMORY.md)
- [**Undercovered Code Ledger (`0` gaps — `UNDERCOVERED.md`)**](UNDERCOVERED.md)

---

## Releases

Tagged commits matching `v*` (e.g., `v0.1.0`) automatically run the full Linux, macOS, and Windows verification + 100% coverage + sanitizer matrix in [`.github/workflows/ci.yml`](.github/workflows/ci.yml) and publish prebuilt SDK archives (`linux-x86_64`, `macos-arm64`, `windows-x86_64-mingw`), a clean source tarball, and `SHA256SUMS.txt` to **GitHub Releases**.

---

## License

Dual-licensed under either of:

- **Apache License, Version 2.0** ([`LICENSE-APACHE`](LICENSE-APACHE))
- **MIT License** ([`LICENSE-MIT`](LICENSE-MIT))

at your option.
