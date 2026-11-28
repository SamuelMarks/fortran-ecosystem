# `fortran-serde` — Comprehensive Architecture & Implementation Plan (`TODO_PLAN.md`)

> [!IMPORTANT]
> **Non-Negotiable Quality & Architectural Invariants (`user_global`)**
> - **100% Documentation Coverage (`arg`, `function`, `class`, `file`, `module`)**:
>   - **ISO C89 (`include/`, `src/`, `generated/*.h`, `generated/*.c`)**: 100.0% Doxygen coverage (`@file`, `@brief`, `@struct`/`@enum` class/type docs, field/enumerator docs, `@param[in|out|in,out]` for every argument, and `@return` for every function) enforced via `doxygen` (`WARN_IF_UNDOCUMENTED=YES`, `WARN_NO_PARAMDOC=YES`, `EXTRACT_PRIVATE=YES`, `EXTRACT_STATIC=YES`, `WARN_AS_ERROR=YES`) and `scripts/generate_undercovered.py --doc`.
>   - **Fortran (`fortran/era/`, `include/fortran/`, `generated/*.f90`)**: 100.0% AST/lexical documentation audit (`scripts/check_fortran_docs.py`) across all **12 standards** covering every **file** (`C> @file` / `!> @file`), **module & submodule** (`!> @module` / `!> @brief`), **class / derived type / `STRUCTURE` / `COMMON` block / `ENUM` / `ENUMERATION TYPE` & field** (`!> @class` / `!> @type` / field doc), **function / subroutine / generic `INTERFACE` / type-bound procedure**, and **dummy argument (`arg`)** (`C> @param` / `!> @param[in|out|inout]`, `C> @return` / `!> @return`).
> - **100% Test Coverage (`function`, `line`, `branch`)**:
>   - **100.0% function, 100.0% line, and 100.0% branch coverage** across all C89 FFI sources (`src/`) and all 12 Fortran standard library layers (`fortran/era/` & `generated/`), enforced via `gcovr --fail-under-function 100 --fail-under-line 100 --fail-under-branch 100` (and `lcov --rc branch_coverage=1`) paired with deterministic step-countdown OOM fault-injection sweeps.
> - **All 12 FORTRAN / Fortran Standards Supported (1957–2023)**:
>   - `FORTRAN (I)` · `FORTRAN II` · `FORTRAN III` · `FORTRAN IV` · `FORTRAN 66` · `FORTRAN 77` · `Fortran 90` · `Fortran 95` · `Fortran 2003` · `Fortran 2008` · `Fortran 2018` · `Fortran 2023`.
> - **Single Unified Error Enum & Zero `unwrap` / `anyhow`**:
>   - One canonical strongly-typed error enum (`fortran_serde_error_t` annotated with `FORTRAN_SERDE_NO_DISCARD` in C89; `ENUM, BIND(C)`, `PARAMETER` constants, and `fserde_error_t` in Fortran) mapping every `cdd_c_error_t` and `c_orm_error_t` variant plus Fortran FFI / serde domain codes. Zero `(void)` return discards, zero untyped error bags (`anyhow`-style), and zero `STOP`, `ERROR STOP`, `PAUSE`, `CALL ABORT`, `CALL EXIT`, or `assert()` in library code (and `derive_more` single error enum if any Rust auxiliary tool is ever introduced).
> - **Strongest Lint Levels & CMake Subdirectory Best Practices**:
>   - Strict ISO C89 (`-std=c89 -pedantic -Wall -Wextra -Werror -Wstrict-prototypes -Wmissing-prototypes -Wold-style-definition -Wdeclaration-after-statement -Wconversion -Wsign-conversion -Wshadow -Wcast-qual -Wwrite-strings -Wformat=2 -Wundef`), `cppcheck`, `libclang` AST no-discard/enum-return checks, ASan + UBSan, strictest `gfortran` flags per standard, and `scripts/check_fortran_era_compliance.py`.
>   - Root `CMakeLists.txt` + `src/CMakeLists.txt` + `fortran/CMakeLists.txt` + `tests/CMakeLists.txt`.
> - **Git Policy**: **NEVER run `git push`.**

---

## Core Mission: The Four Pillars of `fortran-serde`

`fortran-serde` is the universal, zero-`parson` multi-era serialization, deserialization, reflection, and data-hydration library for the Fortran ecosystem—bridging `../cdd-c` (`c_cdd/json_dom.h`, `c_cdd/reflect.h`, `cdd_serde.h`, `enum.h`) and `../c-orm` / `../fortran-orm` (`c_orm_sql.h`, `c_orm_ast.h`, `abstract_struct.h`, `hydrate_router.h`) for direct consumption by `../fortran-rest-framework`:

1. **Pillar 1 — To/Fro JSON**:
   - Full RFC 8259 JSON DOM, exact `int64`/`uint64`/`int128`/`double`/complex numerics, `NUL`-safe strings, incremental streaming push parser, NDJSON, RFC 6901 JSON Pointer, RFC 9535 JSONPath, RFC 7396 Merge Patch, RFC 6902 JSON Patch & Diff, RFC 8785 Canonical JCS, Draft 2020-12 / OpenAPI 3.2 Schema validation, and zero-copy `JSON_Value *` pointer/handle handoff with `../c-rest-framework`.
2. **Pillar 2 — To/Fro Struct / Class / Record & JSON**:
   - Bidirectional serialization & deserialization between JSON (text, `JSON_Value *`, JSON Schema, Merge/JSON Patch, and `x-www-form-urlencoded`) and every Fortran aggregate construct across 66 years of standards: `DIMENSION`+`EQUIVALENCE` blocks (`FORTRAN I`), `COMMON` / argument bundles (`FORTRAN II–66`), DEC `STRUCTURE` / `RECORD` (`FORTRAN IV–77`), `MODULE` derived `TYPE` (`Fortran 90–95`), OOP `TYPE, EXTENDS(...)` `CLASS`es & `TYPE, BIND(C)` runtime RTTI reflection (`Fortran 2003–2023`), and schema-less `abstract_struct` dictionaries—complete with `@serde` case rules (`camelCase`, `snake_case`, `PascalCase`, `kebab-case`, `SCREAMING_SNAKE_CASE`, `Train-Case`), `rename`, `alias`, `skip`, `skip_serializing_if`, `flatten`, `default`, and field constraint validation.
3. **Pillar 3 — To/Fro Enum & Str**:
   - Bidirectional conversion between Fortran enumerations (`INTEGER` codes in `FORTRAN I–66`, `PARAMETER` constants in `FORTRAN 77`, `MODULE` enum types in `Fortran 90–95`, `ENUM, BIND(C)` in `Fortran 2003–2018`, and native `ENUMERATION TYPE` in `Fortran 2023`) and strings (`A1`/`A4` Hollerith, `CHARACTER*(*)`, `CHARACTER(LEN=:), ALLOCATABLE`, zero-copy `C_F_STRPOINTER` views)—supporting `rename_all` case transforms, explicit per-variant wire names, multi-alias deserialization, case-insensitive matching, `skip`, `@serde(other)` fallback variants, JSON string/int codecs, OpenAPI `enum` schema generation, and SQL `VARCHAR`/`CHECK`/`INT` binding.
4. **Pillar 4 — To/Fro SQL & `{Struct/Class/Record | Array of Struct/Class/Record | Array of Scalar | Scalar}`**:
   - Bidirectional SQL DDL/DML generation, safe parameter binding, and result-set/row hydration across all 5 SQL dialects (`SQLite`, `PostgreSQL`, `MySQL`, `IBM Db2`, `ODBC 3.52`)—operating both on pure SQL strings + bound parameter buffers **and** directly against live `../fortran-orm` / `../c-orm` connections, statements, and result sets—for all four shape categories:
     - **Scalar $\longleftrightarrow$ SQL** (`SELECT COUNT(*)`, `RETURNING id`, single-column/single-param scalar serde, 38-digit `DECIMAL`, `ENUM`, `COMPLEX`)
     - **Array of Scalar $\longleftrightarrow$ SQL** (1D contiguous vectors, 2D column-major matrices `A(ld_rows, n_cols)`, `CFI_cdesc_t` strided slices, SQL `IN (?, ...)` / `ANY($1)` lists, single/multi-column bulk vector/matrix insert & query hydration)
     - **Struct / Class / Record $\longleftrightarrow$ SQL** (`CREATE TABLE` DDL <-> struct metadata, single-row `INSERT` / `UPSERT` / `UPDATE` / `SELECT` / `RETURNING` <-> `COMMON` / `RECORD` / `TYPE` / `CLASS` / `TYPE, BIND(C)` / `abstract_struct`)
     - **Array of Struct / Class / Record $\longleftrightarrow$ SQL** (multi-row `SELECT` hydration & chunked multi-row bulk `INSERT` / `UPSERT` for modern AOS `TYPE(:)` arrays, `ALLOCATABLE` arrays, `CFI_cdesc_t` descriptors, and legacy `FORTRAN I–77` SOA parallel column `DIMENSION` arrays)

---

## Architecture Overview

```text
+-----------------------------------------------------------------------------------+
|          ../cdd-c & ../c-orm (Native ISO C89 Serde, Reflection & SQL Core)        |
|  - c_cdd/json_dom.h: JSON DOM, Push Parser, NDJSON, Pointer, JSONPath, Patch, JCS |
|  - c_cdd/reflect.h + cdd_serde.h + enum.h: Struct/Enum RTTI, Case Rules, Aliases  |
|  - c_orm_sql.h + c_orm_ast.h + abstract_struct.h + hydrate_router.h:              |
|    5-Dialect SQL DDL/DML AST, Query Projections, Row Hydration & Bulk Persistence |
+-----------------------------------------+-----------------------------------------+
                                          |
                                          v
+-----------------------------------------------------------------------------------+
|         fortran-serde Strongly-Typed ISO C89 FFI Facade & Multi-Era Bridge        |
|  include/fortran_serde_ffi.h + src/fortran_serde_*.c (100% ISO C89, NO_DISCARD)   |
|  1. JSON Engine (`parse`, `serialize`, `dom`, `rfc`, zero-copy `JSON_Value *`)    |
|  2. Struct/Class/Record <-> JSON (`reflect`, field descriptors, SOA/AOS codecs)   |
|  3. Enum <-> Str (`enum_meta`, case rules, aliases, `other` fallback, CI match)   |
|  4. SQL <-> {Scalar | Scalar[] | Struct | Struct[]} (DDL/DML AST + `c-orm` exec)  |
|  - Positive 31-bit tagged generation-counted handle registry (`FORTRAN I–95`)     |
|  - Tier 1 (`IFSRDF` / `FSRD*`), Tier 2/3 (`FS7*` / `fserde_f90_*`), Tier 5 (`CFI`)|
+-----------------------------------------+-----------------------------------------+
                                          |
                                          v
+-----------------------------------------------------------------------------------+
|                  ../cdd-c (`cdd-c bind -l fortran,ir_json`)                       |
|  C89 Header Extractor -> Normalized FFI IR -> ABI Layout Calculator               |
|  -> Emits: generated/fortran_serde_c.f90 + fpm.toml + fortran_serde_c_test.f90    |
+-----------------------------------------+-----------------------------------------+
                                          |
        +---------------------+-----------+-----------+---------------------+
        |                     |                       |                     |
        v                     v                       v                     v
+---------------+   +-------------------+   +-------------------+   +---------------+
| Tier 1: Fixed |   | Tier 2: Fixed-72  |   | Tier 3: Free-Form |   | Tier 4 & 5:   |
| 72-Col Legacy |   | CHARACTER*(*)     |   | Pre-ISO_C_BINDING |   | ISO_C_BINDING |
| - FORTRAN (I) |   | - FORTRAN 77      |   | - Fortran 90      |   | - Fortran 2003|
| - FORTRAN II  |   |   (ANSI X3.9-1978)|   | - Fortran 95      |   | - Fortran 2008|
| - FORTRAN III |   | + DEC STRUCTURE / |   |   (-std=f95)      |   | - Fortran 2018|
| - FORTRAN IV  |   |   RECORD support  |   |                   |   | - Fortran 2023|
| - FORTRAN 66  |   |                   |   |                   |   |   + Umbrella  |
+-------+-------+   +---------+---------+   +---------+---------+   +-------+-------+
        |                     |                       |                     |
        +---------------------+-----------+-----------+---------------------+
                                          |
                                          v
+-----------------------------------------------------------------------------------+
|                  Downstream Consumers (`../fortran-rest-framework`)               |
|  Unified Request/Response JSON, Path/Query/Header Enum<->Str, & ORM SQL Hydration |
|  interoperating zero-copy with `../fortran-abstract-http` and `../fortran-orm`    |
+-----------------------------------------------------------------------------------+
```

---

## 12-Standard FORTRAN / Fortran Compatibility Matrix

| # | Standard | Year | Source Form | Max Ident | Record / Enum / String Idiom | SDK Layer & Entry Prefix | Compiler & Dialect Gate |
| :- | :--- | :---: | :--- | :---: | :--- | :--- | :--- |
| 1 | **FORTRAN (I)** | 1957 | Fixed 72-col (`C` col 1) | 6 (`A–Z0–9`) | `DIMENSION`+`EQUIVALENCE` records, `INTEGER` enums, unpacked `A1` ASCII arrays | `fortran/era/f57/fsrd57.f` (`IFSRDF` / `IS1*`) | `gfortran -std=legacy -ffixed-form` + `era=f57` AST check |
| 2 | **FORTRAN II** | 1958 | Fixed 72-col (`C` col 1) | 6 | `COMMON /FSR2CM/` + SOA arrays, `INTEGER` enums, unpacked `A1` ASCII arrays | `fortran/era/f58/fsrd58.f` (`FS2*`) | `gfortran -std=legacy -ffixed-form` + `era=f58` AST check |
| 3 | **FORTRAN III** | 1958–61 | Fixed 72-col (`C` col 1) | 6 | `COMMON` + boolean masks (`IFSRDB`), 4-char Hollerith words | `fortran/era/f60/fsrd60.f` (`FS3*`) | `gfortran -std=legacy -ffixed-form` + `era=f60` AST check |
| 4 | **FORTRAN IV** | 1962 | Fixed 72-col (`C` col 1) | 6 | Named `COMMON`, `BLOCK DATA`, `LOGICAL`, `DOUBLE PRECISION`, `DATA` `4H` | `fortran/era/f62/fsrd62.f` (`FS4*`) | `gfortran -std=legacy -ffixed-form` + `era=f62` AST check |
| 5 | **FORTRAN 66** | 1966 | Fixed 72-col (ANSI X3.9-1966) | 6 | Strict ANSI named `COMMON`, `INTEGER` enums, `nH` Hollerith `A1`/`A4` arrays | `fortran/era/f66/fsrd66.f` (`FS6*`) | `gfortran -std=legacy -ffixed-form` + strict X3.9-1966 linter |
| 6 | **FORTRAN 77** | 1978 | Fixed 72-col (ANSI X3.9-1978) | 6 | `CHARACTER*(*)`, `PARAMETER` enums, `COMMON` + opt DEC `STRUCTURE`/`RECORD` | `fortran/era/f77/fsrd77.f` (`FS7*`) | `gfortran -std=legacy -ffixed-form -Wpedantic` + X3.9-1978 linter |
| 7 | **Fortran 90** | 1991 | Free-form `.f90` (132-col) | 31 | `MODULE`, `SEQUENCE`/derived `TYPE`s, `POINTER` arrays, generic `INTERFACE`s | `fortran/era/f90/fortran_serde_f90.f90` (`fserde90_*`) | `gfortran -std=f95 -ffree-form -Wpedantic -Werror` + no-F95 check |
| 8 | **Fortran 95** | 1997 | Free-form `.f95` (132-col) | 31 | Default component init, `PURE` & `ELEMENTAL` enum/scalar serde, `FORALL` | `fortran/era/f95/fortran_serde_f95.f95` (`fserde95_*`) | `gfortran -std=f95 -ffree-form -Wpedantic -Werror` |
| 9 | **Fortran 2003** | 2004 | Free-form `.f90` (132-col) | 63 | `ISO_C_BINDING`, OOP `CLASS`, `TYPE, BIND(C)` reflection, `ENUM, BIND(C)`, `FINAL` | `fortran/era/f2003/fortran_serde_f2003.f90` (`fserde03_*`) | `gfortran -std=f2003 -ffree-form -Wpedantic -Werror` |
| 10 | **Fortran 2008** | 2010 | Free-form `.f90` (132-col) | 63 | `MODULE` + `SUBMODULE`, `CONTIGUOUS` zero-copy arrays, `INT64`/`REAL64` | `fortran/era/f2008/fortran_serde_f2008.f90` (`fserde08_*`) | `gfortran -std=f2008 -ffree-form -Wpedantic -Werror` |
| 11 | **Fortran 2018** | 2018 | Free-form `.f90` (132-col) | 63 | `IMPLICIT NONE (TYPE, EXTERNAL)`, `CFI_cdesc_t` `DIMENSION(..)` & `LEN=*` | `fortran/era/f2018/fortran_serde_f2018.f90` (`fserde18_*`) | `gfortran -std=f2018 -ffree-form -Wpedantic -Werror` |
| 12 | **Fortran 2023** | 2023 | Free-form `.f90` (10k-col) | 63 | `F_C_STRING`, `C_F_STRPOINTER` zero-copy views, native `ENUMERATION TYPE`, umbrella `fortran_serde` | `fortran/era/f2023/fortran_serde_f2023.f90` (`fserde23_*`) | `gfortran -std=f2023 -ffree-form -Wpedantic -Werror` |

---

## Phase 0: Repository Bootstrap, Licensing & Toolchain Discovery

- [x] Initialize local Git repository in `/Users/samuel/repos/fortran-serde` (`git init`; **never** run `git push`)
- [x] Add dual license files matching `../cdd-c`, `../fortran-abstract-http`, and `../fortran-orm`:
  - [x] `LICENSE-APACHE` (Apache License, Version 2.0)
  - [x] `LICENSE-MIT` (MIT License)
- [x] Create repository hygiene, formatting, and static-analysis configuration files:
  - [x] `.gitignore` (`build*/`, `*.o`, `*.mod`, `*.smod`, `*.a`, `*.so`, `*.dylib`, `*.dll`, `*.gcda`, `*.gcno`, `*.gcov`, `compile_commands.json`, `docs/html/`, temporary SQLite/JSON test artifacts)
  - [x] `.gitattributes` (LF line endings enforced across `.c`, `.h`, `.f`, `.for`, `.f77`, `.f90`, `.f95`, `.inc`, `.cmake`, `.sh`, `.py`, `.md`, `.json`, `.sql`, `.yml`)
  - [x] `.editorconfig` (2-space indent for C89 and free-form Fortran, strict 72-column bounds for `.f`/`.for`/`.f77`/`.inc`, UTF-8, LF)
  - [x] `.clang-format` (`BasedOnStyle: LLVM`, matching `../cdd-c` and `../fortran-orm`)
  - [x] `.cppcheck` (zero-suppression C89 static analysis configuration)
- [x] Create `cmake/FortranStandardsProbe.cmake` to detect host compiler & platform capabilities cleanly:
  - [x] Probe `gfortran` / `flang` flags across `-std=legacy`, `-fdec-structure` (optional legacy `STRUCTURE`/`RECORD` test gate), `-std=f95`, `-std=f2003`, `-std=f2008`, `-std=f2018`, `-std=f2023`, `-ffixed-form`, `-ffree-form`, `-ffixed-line-length-72`, and `--coverage`
  - [x] Probe hidden character-length ABI (`fortran_charlen_t`: `size_t` on `gfortran >= 8` / `flang` vs `int` under legacy/`f2c` ABIs via `FORTRAN_SERDE_LEGACY_INT_CHARLEN`)
  - [x] Probe `<ISO_Fortran_binding.h>` availability and byte layout for TS 29113 `CFI_cdesc_t` verification
  - [x] Probe Fortran 2023 `ISO_C_BINDING` intrinsics (`F_C_STRING`, `C_F_STRPOINTER`), `ENUMERATION TYPE`, and `SIMPLE` procedure support for feature-gated native vs standard-compliant polyfill paths
  - [x] Verify out-of-tree consumption of `../cdd-c` (`c_cdd`) and `../c-orm` / `../fortran-orm` (`c-orm` SQL AST, hydration, and DB vtables) with `FetchContent` fallback from GitHub

---

## Phase 1: Core C89 Error Enum, Handle Registry & Multi-Era String/Descriptor Shims (`include/` & `src/`)

### 1.1 Visibility, Unified Error Enum & Allocator Fault-Injection Seam
- [x] `include/fortran_serde_export.h` — shared/static symbol visibility (`FORTRAN_SERDE_EXPORT`) and `FORTRAN_SERDE_NO_DISCARD` (`__attribute__((warn_unused_result))` / `_Check_return_`)
- [x] `include/fortran_serde_error.h` & `src/fortran_serde_error.c` — single canonical error enum `fortran_serde_error_t`:
  - [x] Unified mapping of all `cdd_c_error_t` and `c_orm_error_t` codes (`FORTRAN_SERDE_OK = 0`, `ERROR_MEMORY`, `ERROR_INVALID_ARGUMENT`, `ERROR_IO`, `ERROR_SYSTEM`, `ERROR_NOT_FOUND`, `ERROR_PARSE`, `ERROR_SQL`, `ERROR_BIND`, `ERROR_STEP`, `ERROR_CONSTRAINT`, `ERROR_TRANSACTION`, `ERROR_DECIMAL_OVERFLOW`, `ERROR_EBCDIC`, `ERROR_NOT_SUPPORTED`)
  - [x] Specific serde & Fortran FFI codes (`ERROR_TYPE_MISMATCH`, `ERROR_OUT_OF_RANGE`, `ERROR_OVERFLOW`, `ERROR_UNKNOWN_ENUM_VARIANT`, `ERROR_MISSING_REQUIRED_FIELD`, `ERROR_VALIDATION_FAILED`, `ERROR_SCHEMA_INVALID`, `ERROR_PATCH_TEST_FAILED`, `ERROR_COLUMN_MISMATCH`, `ERROR_ROW_COUNT_EXCEEDED`, `ERROR_BUFFER_TOO_SMALL`, `ERROR_TRUNCATION`, `ERROR_NULL_POINTER`, `ERROR_INVALID_HANDLE`, `ERROR_STALE_HANDLE`, `ERROR_BAD_HANDLE_TAG`, `ERROR_HANDLE_TABLE_FULL`, `ERROR_HOLLERITH_DECODE`, `ERROR_DESCRIPTOR_RANK`, `ERROR_DESCRIPTOR_TYPE`, `ERROR_OWNERSHIP_VIOLATION`)
  - [x] Error introspection & translation: `fortran_serde_error_from_cdd`, `fortran_serde_error_from_c_orm`, `fortran_serde_error_name`, `fortran_serde_error_category`, and `fortran_serde_error_format`
- [x] `include/fortran_serde_alloc.h` & `src/fortran_serde_alloc.c` — OOM-injectable allocator bridge:
  - [x] Coordinate `cdd_json_set_allocation_functions`, `c_orm_set_allocators`, and internal `fortran_serde_*` heap allocations under a single deterministic step-countdown fault injector (`fortran_serde_fault_inject_after(int steps)`) for 100% OOM branch coverage

### 1.2 Positive 31-Bit Tagged Generation-Counted Handle Registry (`FORTRAN I`–`Fortran 95` & Interop)
- [x] `include/fortran_serde_handles.h` & `src/fortran_serde_handles.c`:
  - [x] Encode handles as positive 31-bit signed integers (`handle > 0`) so 1957 `FORTRAN (I)` 3-way arithmetic `IF (IHND) neg, zero, pos` always takes the positive branch on valid handles
  - [x] Tag discriminators (`fortran_serde_handle_tag_t`): `JSON_VAL`, `JSON_OBJ`, `JSON_ARR`, `PUSH_PARSER`, `STRUCT_META`, `RECORD_BINDING`, `ENUM_META`, `ABSTRACT_STRUCT`, `ABSTRACT_ARRAY`, `SQL_TABLE_AST`, `SQL_PROJECTION`, `SQL_BATCH_BIND`, `HYDRATE_ROUTER`
  - [x] Generation counter (9 bits, `1..511`) catching use-after-free & double-free (`FORTRAN_SERDE_ERROR_STALE_HANDLE`), plus `owns_ptr` bit distinguishing owned roots from borrowed views (e.g., `JSON_Value *` borrowed from `c-rest-framework` or `c_orm_db_t *` borrowed from `fortran-orm`)

### 1.3 Multi-Era String, Case-Rule, Hollerith & Strict C89 `CFI_cdesc_t` Shims
- [x] `include/fortran_serde_strings.h` & `src/fortran_serde_strings.c`:
  - [x] Blank-trimmed `CHARACTER` input (`fortran_serde_fstr_to_cstr`), raw un-trimmed binary-safe input (`fortran_serde_fstr_to_cstr_asis`), and blank-padded `CHARACTER` output (`fortran_serde_cstr_to_fstr`) returning exact logical `out_len` and `FORTRAN_SERDE_ERROR_TRUNCATION` on overflow
  - [x] Unpacked `A1` `INTEGER` ASCII array codecs (`0..255` checked) for `FORTRAN I` & `II` and endian-neutral packed 4-char `A4` Hollerith codecs for `FORTRAN III`, `IV` & `66`
  - [x] Expose `../cdd-c`'s `CddSerdeCaseRule` identifier rewriter (`lowercase`, `UPPERCASE`, `PascalCase`, `camelCase`, `snake_case`, `SCREAMING_SNAKE_CASE`, `kebab-case`, `SCREAMING-KEBAB-CASE`, `Train-Case`, prefix/suffix, and substring replace) to all 12 Fortran eras
- [x] `include/fortran_serde_cfi_c89.h` & `src/fortran_serde_cfi_c89.c`:
  - [x] Strict ISO C89 `CFI_cdesc_t` descriptor layout shim (`fortran_serde_cfi_cdesc_t`) supporting scalar `CHARACTER(LEN=*)`, assumed-rank `DIMENSION(..)` contiguous arrays, non-contiguous strided slices (`A(1:N:2, :)`), and arrays of derived types (`elem_len` + byte stride walking), verified byte-for-byte against `<ISO_Fortran_binding.h>`

---

## Phase 2: Pillar 1 — To/Fro JSON FFI Module (`src/fortran_serde_json_*.c`)

- [x] **JSON Parsing, Streaming Push Parser & NDJSON (`src/fortran_serde_json_parse.c`)**:
  - [x] `fortran_serde_json_parse_str`, `parse_buf`, `parse_ex` (with 1-based `line`, `column`, `byte_offset` diagnostics), `parse_with_comments`, `parse_with_opts` (`allow_comments`, `allow_trailing_commas`, `reject_duplicate_keys`, `max_depth`), and `parse_file`
  - [x] Incremental push parser (`push_create`, `push_feed`, `push_finish`, `push_destroy`) for chunked HTTP / SSE / legacy poll-queue streaming
  - [x] NDJSON / JSON Lines (`ndjson_parse_line`, `ndjson_parse_str`, `ndjson_serialize_arr`)
- [x] **JSON DOM Values, Containers, Dot-Paths & Exact Numerics (`src/fortran_serde_json_dom.c`)**:
  - [x] Value constructors & getters: `null`, `bool`, `i8`, `i16`, `i32` (range-checked), `i64`, `u64`, `i128` (`fortran_serde_i128_t`), `u128` (`fortran_serde_u128_t`), `f32`, `f64`, raw number lexeme, `complex64`/`complex128` (`{"re":..., "im":...}` or `[re, im]`), `str` / `str_len` (embedded-`NUL` safe), zero-copy `str_ptr`, `object`, `array`, `deep_copy`, `equals`, `location`, `free`
  - [x] `JSON_Object` (1-based `entry_idx` iteration + O(1) key lookup + dot-separated paths `dotget_*` / `dothas` / `dotset_*` / `dotremove`) and `JSON_Array` (1-based `elem_idx` get/append/replace/insert/remove/clear)
  - [x] Zero-copy `JSON_Value *` handoff (`fortran_serde_json_adopt_raw`, `borrow_raw`, `to_raw`, `detach_raw`) for `../c-rest-framework` (`c_rest_request_parse_json`, `c_rest_response_json_obj`)
- [x] **JSON Serialization, RFC Standards & Scientific Array JSON Codecs (`src/fortran_serde_json_rfc.c`)**:
  - [x] Compact, pretty, canonical RFC 8785 JCS, pre-sized buffer, heap-allocated zero-extra-copy C string, and file serializers
  - [x] RFC 6901 JSON Pointer (`escape`, `unescape`, `get`, `set`, `remove`), RFC 9535 JSONPath (`get`, `query`), RFC 7396 Merge Patch, RFC 6902 JSON Patch (`add`/`remove`/`replace`/`move`/`copy`/`test`) & Diff, and Draft 2020-12 / OpenAPI 3.2 Schema validation
  - [x] Column-major 1D vector, 2D matrix `A(ld_rows, n_cols)` (`COL_MAJOR` vs `ROW_MAJOR` wire layout), and N-D scientific tensor (`{"shape":[...],"order":"F","data":[...]}`) <-> JSON codecs

---

## Phase 3: Pillar 2 — To/Fro Struct / Class / Record & JSON (`src/fortran_serde_struct_json.c`)

- [x] **Runtime Struct / Class / Record Reflection Descriptor API (`fortran_serde_struct_meta_t`)**:
  - [x] Wrap and extend `../cdd-c`'s `struct cdd_type_info` & `struct cdd_field_info` (`c_cdd/reflect.h` + `cdd_serde.h`) so Fortran callers across **all 12 eras** can describe any aggregate record:
    - [x] **Offset-based mode (`Fortran 2003–2023` `TYPE, BIND(C)` & OOP `CLASS` descriptors, `FORTRAN 77` DEC `RECORD`)**: base pointer (`C_LOC`) + per-field byte `offset`, `size`, `kind` (`INT8`/`16`/`32`/`64`/`128`, `REAL32`/`64`, `BOOL`/`LOGICAL`, fixed blank-padded `CHARACTER(LEN=N)` vs `C_CHAR` vs `ALLOCATABLE` string bridge, `COMPLEX`, `ENUM`, nested `STRUCT`, fixed/dynamic `ARRAY` + `n_<field>` count offset)
    - [x] **Slot-pointer / `COMMON` / `EQUIVALENCE` binding mode (`FORTRAN I–95` non-`BIND(C)` records!)**: bind individual Fortran field variables, `COMMON` members, or `EQUIVALENCE` slots (`fortran_serde_record_bind_i32`, `bind_i64`, `bind_f32`, `bind_f64`, `bind_logical`, `bind_a1`, `bind_a4`, `bind_f77_str`, `bind_enum`, `bind_vec_*`, `bind_nested`) into a reusable `fortran_serde_record_t` handle—enabling full struct<->JSON and struct<->SQL serde even in 1957 `FORTRAN (I)` without `ISO_C_BINDING`!
  - [x] Full `@serde` metadata support per container & field:
    - [x] Container `rename_all` (`camelCase`, `snake_case`, `PascalCase`, `kebab-case`, `SCREAMING_SNAKE_CASE`, `Train-Case`), separate `rename_all_ser` / `rename_all_de`, prefix/suffix, `deny_unknown_fields`, and tagged/untagged union discriminators
    - [x] Field explicit `rename` (`wire_name` / `de_wire_name`), multiple deserialization `aliases`, `required` vs `nullable` (`is_null` companion flag for Fortran scalars!), `default_val`, `skip`, `skip_serializing`, `skip_deserializing`, `skip_serializing_if` (`NONE`, `NULL`, `EMPTY`, `ZERO`), `flatten`, and validation constraints (`min`/`max`, `exclusive_min`/`max`, `min_len`/`max_len`, `pattern` I-Regexp, `unique_items`)
- [x] **Bidirectional Struct / Class / Record <-> JSON Operations**:
  - [x] `fortran_serde_struct_to_json_str` & `fortran_serde_struct_to_json_val` (compact, pretty, and canonical JCS)
  - [x] `fortran_serde_struct_from_json_str` & `fortran_serde_struct_from_json_val` (with path-aware validation & unknown-field policy)
  - [x] Array of Struct / Class / Record <-> JSON Array (`fortran_serde_struct_array_to_json`, `fortran_serde_struct_array_from_json` supporting both contiguous AOS `TYPE, BIND(C)` stride arrays and legacy SOA parallel column arrays!)
  - [x] Structural diff & patch on records: `fortran_serde_struct_diff_merge_patch` (RFC 7396), `fortran_serde_struct_apply_merge_patch`, `fortran_serde_struct_apply_json_patch` (RFC 6902), `fortran_serde_struct_validate`, and `fortran_serde_struct_to_json_schema` (Draft 2020-12 / OpenAPI 3.2)
  - [x] Web query/form companion codecs: `fortran_serde_struct_to_form_urlencoded` & `fortran_serde_struct_from_form_urlencoded` (for `fortran-rest-framework` query/form binding!)
  - [x] Schema-less dynamic record fallback: wrap `cdd_c_abstract_struct_t` & `cdd_c_abstract_struct_array_t` (`abstract_struct_to_json`, `abstract_struct_from_json`)

---

## Phase 4: Pillar 3 — To/Fro Enum & Str (`src/fortran_serde_enum.c`)

- [x] **Runtime Enum Descriptor & Registry (`fortran_serde_enum_meta_t`)**:
  - [x] Wrap `../cdd-c`'s `struct cdd_enum_info`, `struct cdd_enum_variant_info`, `struct EnumMembers`, and `cdd_serde_resolve_enum_member_name` (`c_cdd/reflect.h`, `enum.h`, `cdd_serde.h`):
    - [x] `fortran_serde_enum_create(name, rename_all_rule, case_insensitive, out_enum_meta)`
    - [x] `fortran_serde_enum_add_variant(enum_meta, identifier, int_value, explicit_wire_name, skip_flag)`
    - [x] `fortran_serde_enum_add_alias(enum_meta, variant_idx, alias_str)`
    - [x] `fortran_serde_enum_set_other_fallback(enum_meta, variant_idx)` (`@serde(other)` catch-all for forward-compatible API evolution)
    - [x] `fortran_serde_enum_register` / `fortran_serde_enum_find_by_name` / `fortran_serde_enum_free`
- [x] **Bidirectional Enum <-> Str, JSON & Array Operations Across All 12 Eras**:
  - [x] `fortran_serde_enum_to_str(enum_meta, int_val, out_buf, buf_cap, out_len)` (plus Hollerith `A1`/`A4` and zero-copy static `const char *` view for `F2003–F2023`!)
  - [x] `fortran_serde_enum_from_str(enum_meta, str, str_len, out_int_val)` — exact wire match -> alias match -> optional ASCII case-insensitive match -> `@serde(other)` fallback -> `FORTRAN_SERDE_ERROR_UNKNOWN_ENUM_VARIANT`
  - [x] Vectorized batch enum <-> string array conversion (`fortran_serde_enum_vec_to_str_arr`, `fortran_serde_enum_vec_from_str_arr`) for column-major Fortran enum arrays and `ELEMENTAL` F95–F2023 wrappers
  - [x] Enum <-> `JSON_Value *` (`JSONString` wire name or `JSONNumber` integer representation toggle) and Enum -> JSON Schema (`{"type":"string","enum":[...]}`)
  - [x] Native interoperability with `FORTRAN I–66` `INTEGER` codes, `FORTRAN 77` `PARAMETER` constants, `Fortran 2003` `ENUM, BIND(C)`, and `Fortran 2023` `ENUMERATION TYPE` (via `INT(...)` / typed wrapper generics)

---

## Phase 5: Pillar 4 — To/Fro SQL & `{Struct/Class/Record | Struct[] | Scalar[] | Scalar}` (`src/fortran_serde_sql_*.c`)

- [x] **Dialect-Aware SQL Serde Core & Dual Execution Model (`src/fortran_serde_sql_core.c`)**:
  - [x] Support all **5 SQL dialects** (`SQLITE` `?`, `POSTGRES` `$1..$N`, `MYSQL` `?`/`` `id` ``, `DB2` `?`/`FETCH FIRST`/`WITH UR`, `ODBC` `?`)
  - [x] **Mode 1 — Pure SQL + Bound-Parameter Serde (Zero Live DB Required)**:
    - [x] Render parameterized SQL (`CREATE TABLE`, `INSERT`, dialect `UPSERT`, `UPDATE`, `SELECT`, `DELETE`, `IN (...)`) + typed `fortran_serde_sql_params_t` bind list (and optional escaped inline SQL literal mode for legacy batch scripts)
    - [x] Parse SQL `CREATE TABLE` DDL (`sql_lex` + `sql_parse_table` / `parse_sql_ddl` from `../c-orm/include/c_orm_sql.h`) and `SELECT` / `RETURNING` projections (`sql_parse_select` -> `cdd_c_query_projection_t`) directly into `fortran_serde_struct_meta_t`!
  - [x] **Mode 2 — Live Database / Statement / Result-Set Serde (Zero-Copy Bridge to `../fortran-orm` & `../c-orm`)**:
    - [x] Accept borrowed `c_orm_db_t *` / `fortran_orm_db_t *`, `c_orm_query_t *` / `fortran_orm_stmt_t *`, `fortran_orm_rs_t *`, or `cdd_c_abstract_struct_t` handles directly so `fortran-rest-framework` and `fortran-orm` applications execute & hydrate in one call!

- [x] **4.1 Scalar $\longleftrightarrow$ SQL (`src/fortran_serde_sql_scalar.c`)**:
  - [x] **Scalar -> SQL**: bind or format any Fortran scalar (`INT8`, `INT16`, `INT32`, `INT64`, `INT128`, `REAL32`, `REAL64`, `LOGICAL`, `CHARACTER` / Hollerith `A1`/`A4`, `COMPLEX` as 2-col `(re, im)` or JSON/BLOB, `ENUM` as `VARCHAR` wire string or `INT` code, 38-digit `DECIMAL`, EBCDIC string, `BLOB`, and SQL `NULL` via optional `is_null` flag) into a prepared statement parameter slot (1-based `param_idx`) or dialect-escaped SQL literal
  - [x] **SQL -> Scalar**: hydrate a single scalar (`SELECT COUNT(*)`, `SELECT MAX(temp)`, `INSERT ... RETURNING id`, or `(row_idx, col_idx)` cell) directly into a Fortran scalar + `out_is_null` flag with strict type & overflow checking (`FORTRAN_SERDE_ERROR_TYPE_MISMATCH` / `ERROR_OVERFLOW`)

- [x] **4.2 Array of Scalar $\longleftrightarrow$ SQL (`src/fortran_serde_sql_scalar_array.c`)**:
  - [x] **1D Scalar Array -> SQL**:
    - [x] Batch multi-row single-column transactional `INSERT` / `UPSERT` from contiguous Fortran vectors (`INT32(:)`, `INT64(:)`, `REAL32(:)`, `REAL64(:)`, `LOGICAL(:)`, `CHARACTER(:)`, `ENUM(:)`, plus optional `logical :: mask(:)` / `is_null(:)`)
    - [x] Render & bind parameterized SQL `WHERE col IN (?, ?, ...)` (SQLite/MySQL/Db2/ODBC) or `WHERE col = ANY($1)` (PostgreSQL) from a Fortran 1D scalar/enum/string array
    - [x] Serialize 1D array into a single SQL column (PostgreSQL native array literal `'{1,2,3}'`, JSON array column, or packed binary IEEE-754 `BLOB`)
  - [x] **SQL -> 1D Scalar Array**:
    - [x] Hydrate a single-column SQL query (`SELECT val FROM measurements`) directly into a pre-allocated Fortran array `(out_vec, cap, out_count)` or `ALLOCATABLE` / `CFI_cdesc_t` strided slice (plus optional `out_nulls(:)` mask)
  - [x] **2D Column-Major Matrix $\longleftrightarrow$ SQL**:
    - [x] Persist & hydrate Fortran 2D column-major matrices `A(ld_rows, n_cols)` (`ld_rows >= n_rows` submatrix slice aware, zero transpose overhead!) <-> multi-column numeric SQL tables/queries, plus `CFI_cdesc_t` strided 2D slices (`M(1:10:2, :)`)

- [x] **4.3 Struct / Class / Record $\longleftrightarrow$ SQL (`src/fortran_serde_sql_struct.c`)**:
  - [x] **Struct Metadata <-> SQL DDL**: generate dialect-specific `CREATE TABLE` DDL from `fortran_serde_struct_meta_t` (mapping `@serde` constraints, PKs, `NOT NULL`, `UNIQUE`, `DEFAULT`, `CHECK (col IN (...))` for enums, and foreign keys) AND reverse-parse SQL `CREATE TABLE` DDL (`sql_table_t`) into `fortran_serde_struct_meta_t`
  - [x] **Struct / Class / Record -> SQL**:
    - [x] Generate & bind parameterized `INSERT INTO ...`, dialect-aware `UPSERT` (`ON CONFLICT DO UPDATE` / `ON DUPLICATE KEY UPDATE` / Db2 `MERGE`), `UPDATE ... WHERE pk = ?`, and `DELETE` from a single Fortran `TYPE, BIND(C)` struct, OOP `CLASS`, `FORTRAN 77` `RECORD`, or `FORTRAN I–95` bound `COMMON`/`EQUIVALENCE` record (`fortran_serde_record_t`)
    - [x] Automatically translate enum fields (to wire string or integer per field config), `LOGICAL` fields, blank-padded `CHARACTER` fields, nested JSON fields, and nullable fields
  - [x] **SQL -> Struct / Class / Record**:
    - [x] Hydrate a single SQL statement step, `fortran_orm_rs_t` row, `cdd_c_abstract_struct_t` row, or `cdd_c_hydrate_router_t` route by column name / alias (respecting `@serde` `rename`, `aliases`, and `snake_case` column mapping) directly into a Fortran struct/class/record instance (`FORTRAN_SERDE_ERROR_NOT_FOUND` on 0 rows)

- [x] **4.4 Array of Struct / Class / Record $\longleftrightarrow$ SQL (`src/fortran_serde_sql_struct_array.c`)**:
  - [x] **Array of Struct / Class / Record -> SQL (Bulk Persistence)**:
    - [x] Chunked multi-row `INSERT INTO tbl (...) VALUES (...), (...), ...` and dialect-aware bulk `UPSERT` (configurable `chunk_size` respecting SQLite/Postgres/Db2 parameter limits!) from:
      - [x] Contiguous arrays of `TYPE, BIND(C)` structs `(base_ptr, elem_stride, count)` (`Fortran 2003–2023`)
      - [x] TS 29113 `CFI_cdesc_t` assumed-rank / strided derived-type array slices (`Fortran 2018–2023`)
      - [x] Structure-of-Arrays (SOA) parallel column buffers (`ID(1:N)`, `NAME(1:N)`, `SCORE(1:N)`, `STATUS_ENUM(1:N)`) for idiomatic `FORTRAN I` through `Fortran 95` (and high-performance HPC column-major workflows!)
      - [x] Schema-less `cdd_c_abstract_struct_array_t` row collections
  - [x] **SQL -> Array of Struct / Class / Record (Multi-Row Query Hydration)**:
    - [x] Execute/step any multi-row `SELECT` or `RETURNING` query and hydrate `1..N` rows directly into:
      - [x] Fixed-capacity Fortran struct arrays `(out_arr, max_elems, out_count)` (`FORTRAN_SERDE_ERROR_ROW_COUNT_EXCEEDED` if query exceeds capacity when strict, or paginated cursor mode)
      - [x] Dynamically allocated `ALLOCATABLE` derived-type arrays via two-pass / growable C buffer + Fortran allocation (`Fortran 90–2023`)
      - [x] `CFI_cdesc_t` `ALLOCATABLE` or pointer array descriptors allocated directly from C via `CFI_allocate` (`Fortran 2018–2023`)!
      - [x] SOA parallel `DIMENSION` column arrays (`FORTRAN I–95`)

---

## Phase 6: Multi-Era C89 ABI Bridges & Reproducible `../cdd-c` Binding Generation (`src/` & `generated/`)

- [x] **Tier 1 C89 Legacy Bridge (`src/fortran_serde_legacy.c` — `FORTRAN I`, `II`, `III`, `IV`, `66`)**:
  - [x] `IFSRDF(IOP, IHND, IARG, IVAL, DVAL, IBUF, ILEN)` (`ifsrdf_` / `ifsrdf` / `IFSRDF`) — 1957 `FORTRAN (I)` external `FUNCTION` gateway covering all 4 pillars (JSON DOM, `EQUIVALENCE` record<->JSON, `INTEGER` enum<->`A1` string, and SQL<->{scalar, vector, SOA record, SOA record array}) using ONLY `FORTRAN I` expressions and 3-way arithmetic `IF`
  - [x] `IFSRDB(IMASK, IBIT, IOP)` — `FORTRAN III` portable boolean word bitmask helper
  - [x] 6-char `SUBROUTINE` entry points (`FSRINI`, `FSRCLN`, `FSRJPR`, `FSRJSR`, `FSRJGT`, `FSRJST`, `FSRPTR`, `FSRSCH`, `FSRRCR`, `FSRRBD`, `FSRR2J`, `FSRJ2R`, `FSRECR`, `FSREVR`, `FSRE2S`, `FSRS2E`, `FSRQSC`, `FSRQvc`, `FSRQRC`, `FSRQRA`, `FSRQEX`, `FSRQHY`, `FSRFRE`, `FSRERR`) exported simultaneously in `name_`, `name`, and `NAME` C89 wrapper symbol forms (zero underscores in 6-char names)
- [x] **Tier 2 & 3 C89 Bridge (`src/fortran_serde_f77_bridge.c` — `FORTRAN 77`, `Fortran 90`, `Fortran 95`)**:
  - [x] 6-char `FS7*` subroutines accepting `CHARACTER*(*)` with portable `fortran_charlen_t` hidden trailing lengths for strict ANSI X3.9-1978 `FORTRAN 77` (plus DEC `STRUCTURE`/`RECORD` byte-offset helpers)
  - [x] 31-char `fserde_f90_*` entry points for `Fortran 90` & `Fortran 95` explicit `INTERFACE` blocks
- [x] **Tier 5 TS-29113 C89 Bridge (`src/fortran_serde_cfi.c` — `Fortran 2018` & `Fortran 2023`)**:
  - [x] `fortran_serde_cfi_*` entry points using `<ISO_Fortran_binding.h>` (`CFI_cdesc_t *` + `CFI_allocate`) for native `CHARACTER(LEN=*)`, assumed-rank `DIMENSION(..)` strided arrays, and direct `CFI_allocate` hydration of `ALLOCATABLE` scalar and struct arrays from SQL and JSON
- [x] **Reproducible `../cdd-c` Codegen Pipeline (`scripts/generate_bindings.sh`)**:
  - [x] Extract FFI IR (`ffi/fortran_serde_ffi.json`) from `include/fortran_serde_ffi.h` (`libclang` `-std=c89 -fparse-all-comments`)
  - [x] Invoke `../cdd-c/bin/cdd-c bind -i ffi/fortran_serde_ffi.json -o generated -l fortran,ir_json -n fortran_serde -m fortran_serde_c --generate-tests`
  - [x] Verify generated `generated/fortran_serde_c.f90`, `generated/fortran_serde_c_test.f90` (`-std=f2003..f2023` clean), and `generated/fpm.toml`
  - [x] Implement `scripts/generate_bindings.sh --check` (`diff -ru` zero-drift gate) and CMake `regen-ffi` target

---

## Phase 7: Idiomatic Fortran SDK Layers Across All 12 Standards (`fortran/era/` & `include/fortran/`)

- [x] **1. FORTRAN (I) (1957) — `fortran/era/f57/fsrd57.f`**:
  - [x] Fixed 72-column uppercase functions (`IS1*`) exercising JSON parse/serialize, `DIMENSION`+`EQUIVALENCE` record<->JSON, `INTEGER` enum<->`A1` string, and SQL<->{scalar, 1D `INTEGER`/`REAL` vector, single record, parallel `DIMENSION` record array} using ONLY 1957 IBM 704 constructs and arithmetic `IF`
- [x] **2. FORTRAN II (1958) — `fortran/era/f58/fsrd58.f`**:
  - [x] Fixed 72-column `SUBROUTINE` SDK (`FS2*`) + `COMMON /FSR2CM/` covering all 4 pillars with `CALL`/`RETURN`, arithmetic `IF`, and unpacked `A1` `INTEGER` strings
- [x] **3. FORTRAN III (1958–61) — `fortran/era/f60/fsrd60.f`**:
  - [x] Fixed 72-column `SUBROUTINE` & `FUNCTION` SDK (`FS3*`) using 4-char Hollerith words, `IFSRDB` boolean masks, streaming JSON push chunks, enum<->Hollerith, and SOA SQL hydration
- [x] **4. FORTRAN IV (1962) — `fortran/era/f62/fsrd62.f`**:
  - [x] Fixed 72-column SDK (`FS4*`) + `BLOCK DATA FSR4BD`, explicit `INTEGER`, `REAL`, `DOUBLE PRECISION`, `LOGICAL`, `DATA` Hollerith constants, logical `IF`, named `COMMON` record<->JSON/SQL, and 2D matrix SQL/JSON serde
- [x] **5. FORTRAN 66 (ANSI X3.9-1966) — `fortran/era/f66/fsrd66.f`**:
  - [x] Strict ANSI X3.9-1966 fixed 72-column SDK (`FS6*`) covering all 4 pillars with 1-trip-safe `DO` loops and pure `nH` Hollerith `A1`/`A4` buffers (zero `CHARACTER`/`PARAMETER`/`INCLUDE`/`THEN`)
- [x] **6. FORTRAN 77 (ANSI X3.9-1978) — `fortran/era/f77/fsrd77.f` + `include/fortran/fortran_serde_f77.inc`**:
  - [x] `fortran_serde_f77.inc`: documented 6-char `INTEGER PARAMETER` constants (`FSRDOK = 0`, all error codes, `CddSerdeCaseRule` rules, SQL dialect IDs, JSON value types)
  - [x] `fsrd77.f`: full fixed-72 `CHARACTER*(*)` subroutines for JSON DOM/Pointer/Path/Patch/Schema, `COMMON` & DEC `STRUCTURE`/`RECORD` <-> JSON, `PARAMETER` enum <-> `CHARACTER*(*)`, and SQL <-> {scalar, vector/2D matrix, record, SOA record arrays}
- [x] **7. Fortran 90 (ISO/IEC 1539:1991) — `fortran/era/f90/fortran_serde_f90.f90`**:
  - [x] Free-form `MODULE fortran_serde_f90`, encapsulated handle types (`fserde90_json_t`, `fserde90_record_t`, `fserde90_enum_t`, `fserde90_sql_t`, `fserde90_err_t`), generic overloaded `fserde90_to_json` / `from_json` / `enum_to_str` / `enum_from_str` / `to_sql` / `from_sql`, `ALLOCATABLE` scalar & record array hydration, and `OPTIONAL` dialect/case flags
- [x] **8. Fortran 95 (ISO/IEC 1539-1:1997) — `fortran/era/f95/fortran_serde_f95.f95`**:
  - [x] Free-form `MODULE fortran_serde_f95` (`-std=f95`), default component initialization (`handle = 0`), `PURE` & `ELEMENTAL` enum<->string and error/type predicates across arrays, and `FORALL` batch record/matrix helpers
- [x] **9. Fortran 2003 (ISO/IEC 1539-1:2004) — `fortran/era/f2003/fortran_serde_f2003.f90`**:
  - [x] Free-form `MODULE fortran_serde_f2003` (`-std=f2003`, `USE fortran_serde_c`), OOP RAII classes (`fserde_json`, `fserde_struct_meta`, `fserde_enum_meta`, `fserde_sql_session`) with `FINAL` destructors, `CHARACTER(LEN=:), ALLOCATABLE` outputs, `ENUM, BIND(C)` <-> string generics, `C_LOC`-based `TYPE, BIND(C)` single-struct & struct-array <-> JSON and <-> SQL CRUD/hydration, and zero-copy `TYPE(C_PTR)` handoff for `fortran-rest-framework` & `fortran-orm`
- [x] **10. Fortran 2008 (ISO/IEC 1539-1:2010) — `fortran/era/f2008/fortran_serde_f2008.f90` + `fortran_serde_f2008_smod.f90`**:
  - [x] Compiled with `-std=f2008`; `MODULE` + `SUBMODULE` split, `ISO_FORTRAN_ENV` (`INT8`..`INT64`, `REAL32`/`REAL64`), `CONTIGUOUS` zero-copy `TYPE, BIND(C)` struct arrays & 2D `REAL64` submatrices (`ld_rows > n_rows`) <-> JSON & SQL, and `C_SIZEOF` field-offset registration helpers
- [x] **11. Fortran 2018 (ISO/IEC 1539-1:2018) — `fortran/era/f2018/fortran_serde_f2018.f90`**:
  - [x] Compiled with `-std=f2018`; `IMPLICIT NONE (TYPE, EXTERNAL)`, `CFI_cdesc_t` direct `CHARACTER(LEN=*)`, assumed-rank `DIMENSION(..)` strided array slices (`A(1:N:2, :)`), and automatic `CFI_allocate` hydration of `ALLOCATABLE` scalar arrays and `ALLOCATABLE` struct arrays directly from SQL queries and JSON arrays!
- [x] **12. Fortran 2023 (ISO/IEC 1539-1:2023) & Umbrella — `fortran/era/f2023/fortran_serde_f2023.f90` + `fortran/fortran_serde.f90`**:
  - [x] Compiled with `-std=f2023`; `F_C_STRING` (`ASIS`), zero-copy `CHARACTER(LEN=:), POINTER` views (`C_F_STRPOINTER`), native Fortran 2023 `ENUMERATION TYPE` <-> `CHARACTER` & JSON & SQL support, feature-probed `SIMPLE` procedures, and umbrella `MODULE fortran_serde`

---

## Phase 8: Modular Build System (`CMake` Subdirectories, `Makefile` & `fpm.toml`)

- [x] Author root `CMakeLists.txt` (`cmake_minimum_required(VERSION 3.20)`, `project(fortran-serde VERSION 0.1.0 LANGUAGES C Fortran)`):
  - [x] Resolve `../cdd-c` (`c_cdd`) and `../c-orm` (`c-orm`, with optional `../fortran-orm` integration tests) locally when present, falling back cleanly to `FetchContent` from GitHub with target-scoped compiler/coverage flags (`INTERFACE` targets, zero global flag pollution)
  - [x] Add subdirectories cleanly: `add_subdirectory(src)`, `add_subdirectory(fortran)`, `if(BUILD_TESTING) add_subdirectory(tests) endif()`, and `if(FORTRAN_SERDE_BUILD_EXAMPLES) add_subdirectory(examples) endif()`
- [x] Author `src/CMakeLists.txt`:
  - [x] Build `fortran_serde_c` (static/shared ISO C89 library) linking `PUBLIC c_cdd c-orm`, compiled under `-std=c89 -pedantic -Wall -Wextra -Werror ...`
- [x] Author `fortran/CMakeLists.txt`:
  - [x] Build per-era Fortran libraries (`fortran_serde_f57` .. `fortran_serde_f2023`, `fortran_serde_cdd_bind`, and umbrella `fortran-serde`) with isolated `.mod`/`.smod` directories (`${CMAKE_BINARY_DIR}/mod/<era>/`)
  - [x] Configure `GNUInstallDirs`, `install(...)` rules, `fortran-serde-config.cmake` (ready for `find_package(fortran-serde)` in `../fortran-rest-framework`), and `fortran-serde.pc`
- [x] Author `fpm.toml` manifest and top-level `Makefile` (`all`, `build`, `regen-ffi`, `fmt`, `fmt-check`, `dialect-check`, `doc-check`, `lint`, `test`, `coverage`, `shields`, `check-all`, `clean`)

---

## Phase 9: 100% Test Coverage (`function`, `line`, `branch`) & 100% Doc Coverage (`arg`, `function`, `class`, `file`, `module`)

### 9.1 C89 Unit, ABI Layout & Deterministic OOM Fault-Injection Suites (`tests/c/`, `greatest.h`)
- [x] `tests/c/test_abi_errors_handles_strings.c` — verify `sizeof`/`offsetof` of all `BIND(C)` POD structs and `fortran_serde_cfi_cdesc_t` against `<ISO_Fortran_binding.h>`, 100% of `fortran_serde_error_t` mappings, 31-bit handle registry (`> 0`, stale/tag/borrow/full branches), `CHARACTER` trim/asis/pad/truncation, `A1`/`A4` Hollerith, and all `CddSerdeCaseRule` rewrites
- [x] `tests/c/test_pillar1_json.c` — test strict/relaxed/push/NDJSON parsing, exact `i64`/`u64`/`i128`/complex/`NUL`-string DOM operations, dot-paths, Pointer, JSONPath, Merge Patch, JSON Patch/Diff, Canonical JCS, Draft 2020-12 Schema validation, scientific 1D/2D/tensor JSON codecs, and raw `JSON_Value *` adopt/borrow/detach
- [x] `tests/c/test_pillar2_struct_json.c` — test offset-based `TYPE, BIND(C)` reflection & slot-bound legacy `COMMON`/`EQUIVALENCE` records <-> JSON (single & AOS/SOA arrays), `rename_all`, `aliases`, `skip_serializing_if`, `flatten`, `nullable`, validation failures, Merge/JSON Patch on structs, form-urlencoded serde, and `abstract_struct` fallback
- [x] `tests/c/test_pillar3_enum_str.c` — test `enum_to_str` & `enum_from_str` across all case rules, explicit wire renames, multiple aliases, case-insensitive matching, `skip`, `@serde(other)` fallback, unknown-variant errors, batch vector conversion, JSON string/int modes, and OpenAPI `enum` schema output
- [x] `tests/c/test_pillar4_sql_serde.c` — test all 5 SQL dialects (`SQLITE`, `POSTGRES`, `MYSQL`, `DB2`, `ODBC`) + live SQLite `:memory:` execution across all 4 SQL target shapes:
  - [x] **Scalar <-> SQL** (all numeric widths, `DECIMAL`, `LOGICAL`, `CHARACTER`/Hollerith, `ENUM`, `NULL`, overflow/type-mismatch errors)
  - [x] **Array of Scalar <-> SQL** (1D vectors, `IN (...)` / `ANY($1)`, 2D column-major matrices with `ld_rows > n_rows`, strided `CFI_cdesc_t` slices, `NULL` masks)
  - [x] **Struct / Class / Record <-> SQL** (`CREATE TABLE` DDL generation & `sql_table_t` reverse parsing, `INSERT`, `UPSERT`, `UPDATE`, `SELECT`, `RETURNING`, `hydrate_router` dispatch)
  - [x] **Array of Struct / Class / Record <-> SQL** (chunked multi-row bulk `INSERT`/`UPSERT` and multi-row `SELECT` hydration for AOS stride arrays, `CFI_allocate` descriptors, SOA parallel arrays, and capacity-overflow error paths)
- [x] `tests/c/test_legacy_f77_cfi_entries.c` & `tests/c/test_oom_fault_injection.c` — test every `name_`/`name`/`NAME` linker symbol alias, `FS7*` / `fserde_f90_*` / `CFI` guard branch, and deterministic `k = 1..N` OOM fault-injection sweeps with zero leaks

### 9.2 Dedicated End-to-End Suites Across All 12 FORTRAN / Fortran Standards (`tests/fortran/`)
- [x] `tests/fortran/test_cdd_generated` (`generated/fortran_serde_c_test.f90`) — `../cdd-c` auto-generated `BIND(C)` ABI verification across `-std=f2003..f2023`
- [x] `tests/fortran/test_era_01_fortran_i.f` — **FORTRAN (I) (1957)**: all 4 pillars (`JSON`, `EQUIVALENCE` record<->JSON, `INTEGER` enum<->`A1` str, SQLite `:memory:` scalar/vector/record/SOA-record-array) using ONLY `IFSRDF`/`IS1*` and arithmetic `IF`
- [x] `tests/fortran/test_era_02_fortran_ii.f` — **FORTRAN II (1958)**: all 4 pillars via `CALL FS2*` + `COMMON /FSR2CM/` + negative branches
- [x] `tests/fortran/test_era_03_fortran_iii.f` — **FORTRAN III (1958–61)**: all 4 pillars via `FS3*` + 4-char Hollerith + `IFSRDB` boolean masks + streaming JSON push
- [x] `tests/fortran/test_era_04_fortran_iv.f` — **FORTRAN IV (1962)**: all 4 pillars via `FS4*` + `BLOCK DATA` + `LOGICAL` + `DOUBLE PRECISION` 2D matrix & `COMMON` record SQL/JSON roundtrips
- [x] `tests/fortran/test_era_05_fortran_66.f` — **FORTRAN 66 (ANSI X3.9-1966)**: strict X3.9-1966 verification of all 4 pillars + negative branches
- [x] `tests/fortran/test_era_06_fortran_77.f` — **FORTRAN 77 (ANSI X3.9-1978)**: `INCLUDE 'fortran_serde_f77.inc'`, `CHARACTER*(*)` JSON, `PARAMETER` enum<->str, `COMMON` & DEC `STRUCTURE`/`RECORD` <-> JSON & SQL (single + SOA array) + truncation/error branches
- [x] `tests/fortran/test_era_07_fortran_90.f90` — **Fortran 90**: `USE fortran_serde_f90`, generic interfaces, derived-type record & `ALLOCATABLE` array <-> JSON & SQL, enum<->str, and negative branches
- [x] `tests/fortran/test_era_08_fortran_95.f95` — **Fortran 95**: `USE fortran_serde_f95`, `PURE`/`ELEMENTAL` enum<->str across arrays, `FORALL` matrix/record workflows, and negative branches
- [x] `tests/fortran/test_era_09_fortran_2003.f90` — **Fortran 2003**: `USE fortran_serde_f2003`, OOP `CLASS` + `TYPE, BIND(C)` single & array <-> JSON & SQL, `ENUM, BIND(C)` <-> str, `FINAL` RAII, zero-copy `C_PTR` interop, and negative branches
- [x] `tests/fortran/test_era_10_fortran_2008.f90` — **Fortran 2008**: `USE fortran_serde_f2008` (`SUBMODULE`), `CONTIGUOUS` zero-copy struct arrays & 2D submatrices <-> JSON & SQL, `INT64`, and negative branches
- [x] `tests/fortran/test_era_11_fortran_2018.f90` — **Fortran 2018**: `USE fortran_serde_f2018`, `IMPLICIT NONE (TYPE, EXTERNAL)`, `CFI_cdesc_t` strided scalar slices & `CFI_allocate` `ALLOCATABLE` struct-array hydration from SQL & JSON, and negative branches
- [x] `tests/fortran/test_era_12_fortran_2023.f90` — **Fortran 2023 & Umbrella**: `USE fortran_serde`, `F_C_STRING`, zero-copy `C_F_STRPOINTER` views, native `ENUMERATION TYPE` <-> str/JSON/SQL, Canonical JCS, OpenAPI 3.2 validation, and negative branches

### 9.3 Documentation, Dialect, Lint, Coverage & Pre-Commit Enforcement Gates
- [x] Configure `Doxyfile` (`WARN_AS_ERROR=YES`, `WARN_NO_PARAMDOC=YES`, `WARN_IF_UNDOCUMENTED=YES`, `HAVE_DOT=NO`) + `scripts/generate_undercovered.py --doc` enforcing **100.0% C89 doc coverage** (`file`, `class`/struct/enum, `function`, `arg`, `return`)
- [x] Create `scripts/check_fortran_docs.py` enforcing **100.0% Fortran doc coverage** across every **file**, **module/submodule**, **class/type/`STRUCTURE`/`COMMON`/`ENUM` & field**, **function/subroutine/`INTERFACE`/TBP**, and **dummy argument (`arg`)** across all 12 eras
- [x] Create `scripts/check_fortran_era_compliance.py` (strict 1957–2023 card-column & construct auditor), `scripts/check_no_panics.py` (zero `STOP`/`ERROR STOP`/`PAUSE`/`assert()`), and `scripts/check_enum_returns_clang.py` (`libclang` `fortran_serde_error_t` + `NO_DISCARD` verifier)
- [x] Create `scripts/run_coverage.sh` enforcing **100.0% function, 100.0% line, and 100.0% branch coverage** (`gcovr --fail-under-function 100 --fail-under-line 100 --fail-under-branch 100`) + ASan/UBSan clean pass
- [x] Author `.pre-commit-config.yaml`, `scripts/update_shields.py`, `README.md`, `ARCHITECTURE.md`, `USAGE.md`, `docs/STANDARDS_MATRIX.md`, `docs/SQL_SERDE.md`, `docs/ENUM_AND_STRUCT_SERDE.md`, `docs/API_REFERENCE.md`, `docs/ERRORS.md`, `docs/MEMORY.md`, and `UNDERCOVERED.md`

---

## Phase 10: Runnable Multi-Era Examples, CI Matrix & Readiness for `../fortran-rest-framework`

- [x] Create runnable example programs (`examples/`, compiled and executed under CTest):
  - [x] `examples/f57_1957_reactor_serde.f` — IBM 704 `FORTRAN (I)` telemetry `EQUIVALENCE` record <-> JSON, status enum <-> `A1` text, and SQLite batch persistence
  - [x] `examples/f66_steam_catalog_serde.f` — strict ANSI `FORTRAN 66` Hollerith enum/record <-> JSON & parameterized SQL hydration
  - [x] `examples/f77_weather_soa_sql_json.f` — `FORTRAN 77` `CHARACTER*(*)` + `PARAMETER` enum + SOA station arrays <-> multi-row SQL & NDJSON
  - [x] `examples/f2003_rest_dto_enum_sql.f90` — `Fortran 2003` OOP `TYPE, BIND(C)` DTOs + `ENUM, BIND(C)` (`camelCase` wire names + aliases) hydrated from SQLite and serialized zero-copy to `JSON_Value *` for `fortran-rest-framework`
  - [x] `examples/f2018_cfi_bulk_struct_and_matrix.f90` — `Fortran 2018` `CFI_cdesc_t` automatic `ALLOCATABLE` struct-array SQL hydration & strided 2D matrix <-> JSON/SQL roundtrip
  - [x] `examples/f2023_enumeration_openapi_pipeline.f90` — `Fortran 2023` native `ENUMERATION TYPE` <-> str, zero-copy string views, RFC 6902 JSON Patch on structs, and 5-dialect SQL rendering
- [x] Add `.github/workflows/ci.yml` covering Linux (GCC/GFortran + Clang + ASan/UBSan), macOS (AppleClang + GFortran), and Windows (MSVC + MinGW GFortran) enforcing 100% doc coverage, 100% function/line/branch test coverage, 12-standard dialect compliance, and zero `cdd-c` binding drift
- [x] Run final local clean-room verification (`make check-all` & `pre-commit run --all-files`; **never** run `git push`) so `../fortran-rest-framework` can immediately build atop `../fortran-abstract-http`, `../fortran-orm`, and `../fortran-serde`
