# `fortran-ecosystem`

[![Fortran Standards](https://img.shields.io/badge/FORTRAN%20%2F%20Fortran-1957_I_.._2023_(12%2F12)-734f96)](#12-standard-fortran-compatibility-matrix)
[![Core Stack](https://img.shields.io/badge/Core-ISO_C89_%2B_Modern_Fortran_2023-00599C)](ARCHITECTURE.md)
[![Doc Coverage](https://img.shields.io/badge/doc_coverage-100.0%25-brightgreen)](#quality-gates--verification)
[![Test Coverage](https://img.shields.io/badge/test_coverage-100.0%25_(fn%2C_line%2C_branch)-brightgreen)](#quality-gates--verification)
[![CI & Release](https://github.com/SamuelMarks/fortran-ecosystem/actions/workflows/ci.yml/badge.svg)](https://github.com/SamuelMarks/fortran-ecosystem/actions/workflows/ci.yml)
[![License](https://img.shields.io/badge/license-Apache--2.0%20OR%20MIT-blue)](#license)

**`fortran-ecosystem`** is a unified monorepo of four production-grade, zero-panic, strongly-typed Fortran SDKs, code generators, and strict ISO C89 FFI bridges that bring **JSON/OpenAPI schema code generation & trivia-preserving CST sync**, **universal 4-pillar JSON/Struct/Enum/SQL serialization**, **HTTP/1.1–3, OAuth 2.0, WebSockets, SSE & async concurrency**, and **6-backend relational ORM & column-major scientific array persistence** to **all 12 historical and ISO specifications of FORTRAN / Fortran (`1957 IBM 704 FORTRAN I` through `ISO/IEC 1539-1:2023 Fortran 2023`)**.

---

## Table of Contents

- [Ecosystem Projects at a Glance](#ecosystem-projects-at-a-glance)
- [High-Level Architecture](#high-level-architecture)
- [Key Capabilities by Subproject](#key-capabilities-by-subproject)
  - [1. `cdd-fortran` — Self-Hosted Fortran UDT, Codec & Surgical CST Sync](#1-cdd-fortran--self-hosted-fortran-udt-codec--surgical-cst-sync)
  - [2. `fortran-serde` — Universal 4-Pillar JSON, Struct, Enum & 5-Dialect SQL Serde](#2-fortran-serde--universal-4-pillar-json-struct-enum--5-dialect-sql-serde)
  - [3. `fortran-abstract-http` — Multi-Protocol HTTP/1.1–3, OAuth 2.0, WS, SSE & Concurrency](#3-fortran-abstract-http--multi-protocol-http113-oauth-20-ws-sse--concurrency)
  - [4. `fortran-orm` — 6-Backend Relational ORM & Column-Major Scientific Persistence](#4-fortran-orm--6-backend-relational-orm--column-major-scientific-persistence)
- [12-Standard FORTRAN / Fortran Compatibility Matrix](#12-standard-fortran--fortran-compatibility-matrix)
- [Quickstart](#quickstart)
- [Runnable Examples Catalog (58 Programs)](#runnable-examples-catalog-58-programs)
- [Quality Gates & Verification](#quality-gates--verification)
- [Repository Layout](#repository-layout)
- [Documentation Index](#documentation-index)
- [License](#license)

---

## Ecosystem Projects at a Glance

| Subproject | Purpose | Core Stack | Upstream C Engine | Build & Primary Artifacts |
| :--- | :--- | :--- | :--- | :--- |
| **[`cdd-fortran/`](cdd-fortran/)** | Bidirectional JSON / OpenAPI Schema <-> Fortran UDT codegen, zero-dependency JSON codec emission, and trivia-preserving surgical CST sync (`json2fortran`, `fortran2json`, `gen-codec`, `sync`) | Pure Fortran 2018/2023 (`-std=f2023 -Werror`) | None (100% self-hosted Fortran) | CMake + `fpm` -> `libcdd_fortran_lib.a`, `cdd-fortran` CLI |
| **[`fortran-serde/`](fortran-serde/)** | Universal 4-pillar serialization: RFC 8259/JSON5/Push/NDJSON/Pointer/JSONPath/Patch/JCS/Schema + tensors, dual Offset & SOA Struct/Form reflection, Enum <-> Str codecs, and 5-dialect SQL AST + live hydration | 20 ISO C89 TUs + 12 Fortran era SDKs + umbrella `fortran-serde` | [`cdd-c`](https://github.com/SamuelMarks/cdd-c) (`c_cdd`) + [`c-orm`](https://github.com/SamuelMarks/c-orm) | CMake + `Makefile` + `fpm` -> `fortran-serde::fortran-serde`, `fortran_serde_f57..f2023`, `fortran-serde.pc` |
| **[`fortran-abstract-http/`](fortran-abstract-http/)** | HTTP/1.1–3 client (`GET`..`CONNECT`), Multipart, RFC 6265 Cookies, Basic/Bearer & all 9 OAuth 2.0 flows, RFC 6455 WebSockets, W3C SSE, Multi/Futures, EventLoop, ThreadPool, Coroutines, Actors, Process/IPC & `CMP` | 10 ISO C89 TUs + 12 Fortran era SDKs + umbrella `fortran_abstract_http` | [`c-abstract-http`](https://github.com/SamuelMarks/c-abstract-http) (+ `cdd-c`) | CMake + `Makefile` + `fpm` -> `fortran-abstract-http::fortran-abstract-http`, `fah_f57..fah_f2023` |
| **[`fortran-orm/`](fortran-orm/)** | Live 6-backend relational ORM (SQLite, PostgreSQL, MySQL, IBM Db2, ODBC 3.52, Mock), zero-transpose column-major 1D/2D/strided `CFI_cdesc_t` arrays, `BIND(C)` CRUD, 5-dialect AST, pools, shards, savepoints, migrations, 38-digit Decimal & EBCDIC | 12 ISO C89 TUs + 12 Fortran era SDKs + umbrella `fortran_orm_mod` | [`c-orm`](https://github.com/SamuelMarks/c-orm) (+ `cdd-c`) | CMake -> `fortran_orm_c`, `fortran_orm_f2..f2023`, `fortran_orm_mod`, `fortran-orm.pc` |

---

## High-Level Architecture

Each subproject enforces strict architectural boundaries: **`cdd-fortran`** runs purely in self-hosted Fortran with zero C dependencies; **`fortran-serde`** unifies JSON, reflection, enums, and 5-dialect SQL hydration over `cdd-c` and `c-orm` (borrowing live `fortran-orm` connections zero-copy); **`fortran-abstract-http`** owns network protocols and concurrency modalities; and **`fortran-orm`** owns relational drivers, scientific array persistence, pools, shards, and migrations.

```mermaid
flowchart TB
    CDD["cdd-fortran\n(Pure Self-Hosted Fortran 2023)\nJSON Schema <-> 12-Era UDTs,\nZero-Dep Codecs & Trivia-Preserving Sync"]

    subgraph FFI_STACK["Strict ISO C89 FFI + 12-Standard Fortran SDKs (1957 FORTRAN I .. Fortran 2023)"]
        SERDE["fortran-serde\nJSON DOM/RFCs/Tensors, Struct/SOA,\nEnum <-> Str & 5-Dialect SQL Hydration"]
        HTTP["fortran-abstract-http\nHTTP/1.1-3, 9 OAuth2 Flows, WS, SSE,\nEventLoop, Threads, Coros, Actors, IPC"]
        ORM["fortran-orm\n6 DB Backends, Column-Major & CFI Arrays,\nBIND(C) CRUD, AST, Pools, Shards & Migs"]
    end

    APP["Scientific Solvers, Mainframe Decks & fortran-rest-framework\n(Fixed-72 FORTRAN I..77 | Free-Form F90..F95 | ISO_C_BINDING & CFI F2003..F2023)"]

    CDD -. "Emits & surgically syncs\n12-era .f / .f90 UDTs" .-> APP
    ORM -. "Zero-copy borrow_orm_db\n(c_orm_db_t*)" .-> SERDE
    HTTP -. "Zero-copy body_view /\nINT8(:) payload" .-> SERDE
    SERDE --> APP
    HTTP --> APP
    ORM --> APP
```

See [ARCHITECTURE.md](ARCHITECTURE.md) for deep technical blueprints, 12 Mermaid diagrams, 31-bit generational handle layouts, 5-tier ABI contracts, and quality-gate pipelines.

---

## Key Capabilities by Subproject

### 1. `cdd-fortran` — Self-Hosted Fortran UDT, Codec & Surgical CST Sync
- **Four Orthogonal Operations (CLI & Pure Fortran SDK)**:
  - `json2fortran` (`from-json` / `json_to_fortran_udt`): Convert Draft 2020-12 JSON Schema, OpenAPI 3.x, or raw JSON samples into era-idiomatic Fortran UDTs (`DIMENSION`+`EQUIVALENCE`, `COMMON`, `BLOCK DATA`, DEC `STRUCTURE`/`RECORD`, `MODULE` `TYPE`, OOP `TYPE, EXTENDS`, `SUBMODULE`, Fortran 2023 `ENUMERATION TYPE`), optionally with `--with-codecs`.
  - `fortran2json` (`to-json` / `fortran_udt_to_json`): Extract Draft 2020-12 JSON Schema (`--json-mode schema`) or sample JSON (`--json-mode sample`) from existing fixed- or free-form Fortran sources across all 12 standards.
  - `gen-codec` (`generate_json_codecs`): Emit dialect-pure, zero-dependency JSON serializer/parser routines from either JSON or Fortran source input.
  - `sync` (`update` / `update_fortran_from_json`): Surgically add, modify, or remove UDT and codec fields in place (`--in-place`, or CI dry-run `--check`) while preserving **100% of surrounding comments, punch-card columns, whitespace, and trivia** via its lossless CST.
- **100% Standalone**: Compiles with `gfortran` via CMake or `fpm`, ships a mockable `cdd_fs_t` abstraction, and audits its own 100% doc coverage via `doc_coverage_audit.f90`.

### 2. `fortran-serde` — Universal 4-Pillar JSON, Struct, Enum & 5-Dialect SQL Serde
- **Pillar 1 — JSON & Scientific Tensors**: Strict RFC 8259 & JSON5-lite parsing, streaming push parser, NDJSON, exact `int8`..`int128`/`uint64`/`uint128`/`REAL32`/`REAL64`/`COMPLEX64`/`COMPLEX128`, embedded-`NUL`-safe UTF-8 strings, **RFC 6901 JSON Pointer**, **RFC 9535 JSONPath**, **RFC 7396 Merge Patch**, **RFC 6902 JSON Patch & Diff**, **RFC 8785 Canonical JCS**, **Draft 2020-12 / OpenAPI 3.2 Schema validation**, 1D vectors, padded 2D column-major submatrices (`ld_rows >= n_rows`), N-D tensors, `CFI_allocate` vector hydration, and zero-copy `JSON_Value *` handoff (`borrow_raw`/`detach_raw`).
- **Pillar 2 — Struct / Class / Record & Form Serde**: Dual **Byte-Offset** (`TYPE, BIND(C)` / DEC `STRUCTURE`) and **Slot/SOA** (`FORTRAN I–95` `EQUIVALENCE`/`COMMON`) reflection with `@serde` parity (`rename_all` across 10 case rules, `ser`/`de` overrides, prefix/suffix, `deny_unknown_fields`, tag discriminators, aliases, `nullable` flags, `default_json`, `skip`/`skip_serializing_if`, `flatten`, constraint validation, live RFC 6902/7396 struct patching, `application/x-www-form-urlencoded`, and `abstract_struct`).
- **Pillar 3 — Enum <-> String Codecs**: Supports `1957 INTEGER`, F77 `PARAMETER`, F90/95 `MODULE`, F2003 `ENUM, BIND(C)`, and F2023 `ENUMERATION TYPE` <-> `A1`/`A4`/`CHARACTER*(*)`/`LEN=:`/zero-copy `C_F_POINTER` views with case transforms, aliases, ASCII case-insensitive matching, `@serde(other)` fallbacks, vectorized arrays, and OpenAPI `enum` schema emission.
- **Pillar 4 — 5-Dialect SQL Serde (`Scalar`, `Scalar[]`, `Struct`, `Struct[]`)**: Dual pure parameterized SQL AST rendering and live `c-orm`/`fortran-orm` execution across **SQLite, PostgreSQL, MySQL, IBM Db2, and ODBC 3.52**—including single-call `CFI_allocate` hydration of `ALLOCATABLE` struct arrays and strided TS-29113 slices.

### 3. `fortran-abstract-http` — Multi-Protocol HTTP/1.1–3, OAuth 2.0, WS, SSE & Concurrency
- **HTTP, Multipart & Auth**: All 10 HTTP verbs (`GET`, `POST`, `PUT`, `DELETE`, `PATCH`, `HEAD`, `OPTIONS`, `TRACE`, `QUERY`, `CONNECT`), custom headers, RFC 6265 `HttpCookieJar`, RFC 7578 `multipart/form-data`, chunked streaming uploads/downloads, retries, redirects, Basic/Bearer, and **all 9 OAuth 2.0 flows** (Password, Refresh, Auth Code + PKCE, Client Credentials, RFC 7523 JWT Bearer, RFC 8628 Device Flow, RFC 7009 Revocation, RFC 7662 Introspection, Auth URL + localhost redirect capture).
- **Real-Time Streaming & Concurrent Futures**: RFC 6455 **WebSockets** and W3C **Server-Sent Events (SSE)** in blocking, event-loop, and `FahPollQueue` pull-queue modes (enabling streaming even in 1957 `FORTRAN I–III`), plus concurrent `HttpMultiRequest` and `HttpFuture` handles.
- **Six Concurrency Modalities**: `ModalityEventLoop`, `AbstractHttpThreadPool` + `Mutex`/`Cond`/`TLS`, stackful `AbstractHttpCoroutine`, `AbstractHttpActor`/`AbstractHttpMessageBus`, OS `Process` + `IPC` pipes with binary HTTP wire serialization, and `c-multiplatform` (`CMP`).

### 4. `fortran-orm` — 6-Backend Relational ORM & Column-Major Scientific Persistence
- **6 Database Backends**: Linked SQLite (`:memory:` & file), dynamic PostgreSQL & MySQL/MariaDB, IBM Db2 CLI (`z/OS` & LUW), Generic ANSI/ISO ODBC 3.52, and in-memory mock driver.
- **Zero-Transpose Scientific Arrays**: Direct column-major batch insert & SQL hydration of 1D contiguous vectors (`INT32`, `INT64`, `REAL64`), padded 2D matrices `A(ld_rows, n_cols)`, and Fortran 2018/2023 `CFI_cdesc_t` non-contiguous strided slices (`A(1:N:2, :)`) & 3D tensors.
- **Runtime `BIND(C)` CRUD & Enterprise Extensions**: `insert`, dialect `upsert`, `update`, `update_optimistic`, `find_i32`, `find_for_update_i32`, `exists_i32`, `delete_i32`, `find_all`, FK relation metadata, 5-dialect Arena SQL AST, schema-less result sets + JSON export, connection pools, horizontal shard routers, nested savepoints, `-- UP` / `-- DOWN` SQL migrations, exact 38-digit `DECIMAL`, mainframe `EBCDIC` (CCSID `037`/`500`/`1047`/`1140`) & UTF-16 `GRAPHIC`, RFC 4122 UUID v4, and OAuth2 token persistence.

---

## 12-Standard FORTRAN / Fortran Compatibility Matrix

All four subprojects verify compilation and execution across **every historical and ISO Fortran specification from 1957 to 2023**:

| # | Standard | Year | Source Form | Max ID | `cdd-fortran` Flag | `fortran-serde` | `fortran-abstract-http` | `fortran-orm` | Defining Idioms |
| :-: | :--- | :-: | :--- | :-: | :--- | :--- | :--- | :--- | :--- |
| 1 | **FORTRAN (I)** | 1957 | Fixed-72 | 6 | `-s f57` | `fortran_serde_f57` (`IS1*`) | `fah_f57` (`IH1*`) | `fortran_orm_c` (`ICORMF`) | No `SUBROUTINE`; external `INTEGER` functions, 3-way arithmetic `IF`, `DIMENSION`+`EQUIVALENCE`, `A1` ASCII |
| 2 | **FORTRAN II** | 1958 | Fixed-72 | 6 | `-s f58` | `fortran_serde_f58` (`FS2*`) | `fah_f58` (`FH2*`) | `fortran_orm_f2` (`F2*`) | `SUBROUTINE`/`CALL`/`RETURN`, blank & named `COMMON` (`/FSR2CM/`, `/FAH2CM/`, `/CORMCM/`) |
| 3 | **FORTRAN III** | 1958–61 | Fixed-72 | 6 | `-s f58-iii` | `fortran_serde_f60` (`FS3*`) | `fah_f60` (`FH3*`) | `fortran_orm_f3` (`ICORMB`, `F3*`) | Packed 4-char `A4` Hollerith words, 31-bit boolean status masks, `FahPollQueue` pull streaming |
| 4 | **FORTRAN IV** | 1962 | Fixed-72 | 6 | `-s f62` | `fortran_serde_f62` (`FS4*`) | `fah_f62` (`FH4*`) | `fortran_orm_f4` (`F4*`) | `LOGICAL`, `DOUBLE PRECISION`, `BLOCK DATA`, `EXTERNAL` callbacks, padded 2D matrices |
| 5 | **FORTRAN 66** | 1966 | Fixed-72 | 6 | `-s f66` | `fortran_serde_f66` (`FS6*`) | `fah_f66` (`FH6*`) | `fortran_orm_f66` (`C6*`, `CORM66`) | Strict ANSI X3.9-1966, 1-trip-safe `DO`, pure `nH` Hollerith constants |
| 6 | **FORTRAN 77** | 1978 | Fixed-72 | 6 | `-s f77` | `fortran_serde_f77` (`FS77*`) | `fah_f77` (`FH7*`, `FHS*`) | `fortran_orm_f77` (`F7*`, `CF77*`) | Native `CHARACTER*(*)`, `PARAMETER`, `INCLUDE '*.inc'`, DEC `STRUCTURE`/`RECORD` (`--dec-structure`) |
| 7 | **Fortran 90** | 1991 | Free-132 | 31 | `-s f90` | `fortran_serde_f90` | `fah_f90` (`fah_f90_mod`) | `fortran_orm_f90` | `MODULE` encapsulated handles, generic `INTERFACE` overloads, `OPTIONAL`, `ALLOCATABLE` |
| 8 | **Fortran 95** | 1997 | Free-132 | 31 | `-s f95` | `fortran_serde_f95` | `fah_f95` (`fah_f95_mod`) | `fortran_orm_f95` | `-std=f95`, default component init, `PURE` & `ELEMENTAL` N-D array ops, `FORALL` |
| 9 | **Fortran 2003** | 2004 | Free-132 | 63 | `-s f2003` | `fortran_serde_f2003` | `fah_f2003` (`fah_f2003_mod`) | `fortran_orm_f2003` | `ISO_C_BINDING` (`cdd-c`), OOP `CLASS` + `FINAL` RAII destructors, `TYPE, BIND(C)`, `ENUM, BIND(C)` |
| 10 | **Fortran 2008** | 2010 | Free-132 | 63 | `-s f2008` | `fortran_serde_f2008` | `fah_f2008` (`fah_f2008_mod`) | `fortran_orm_f2008` | `SUBMODULE` implementation splits (`--submodules`), `CONTIGUOUS` zero-copy arrays & `INT8(:)` views |
| 11 | **Fortran 2018** | 2018 | Free-132 | 63 | `-s f2018` | `fortran_serde_f2018` | `fah_f2018` (`fah_f2018_mod`) | `fortran_orm_f2018` | `IMPLICIT NONE (TYPE, EXTERNAL)`, TS 29113 `CFI_cdesc_t` `TYPE(*)`, `DIMENSION(..)`, `CFI_allocate` |
| 12 | **Fortran 2023** | 2023 | Free-10k | 63 | `-s f2023` | `fortran-serde` (`f2023`) | `fortran-abstract-http` (`f2023`) | `fortran_orm_mod` (`f2023`) | `F_C_STRING`, zero-copy `CHARACTER(LEN=:), POINTER` views, `ENUMERATION TYPE`, `SIMPLE` |

---

## Quickstart

### Prerequisites
- **Fortran Compiler**: `gfortran >= 10` (`gfortran-14` recommended for full `-std=f2023` & TS 29113) or LLVM `flang`
- **ISO C89 Compiler**: `gcc`, `clang` / AppleClang, or MSVC — required for `fortran-serde`, `fortran-abstract-http`, and `fortran-orm`
- **Build Tools**: `cmake >= 3.20`, `ninja` (or GNU `make`), and optionally `fpm` (Fortran Package Manager)
- **Developer Quality-Gate Tools**: `doxygen`, `gcovr`, `lcov`, `cppcheck`, `clang-format`, `shellcheck`, `python3` (`libclang`, `ruff`, `pre-commit`)
- **Upstream C89 Engines**:
  - `cdd-fortran` requires **zero** external repositories.
  - `fortran-serde`, `fortran-abstract-http`, and `fortran-orm` automatically fetch `cdd-c`, `c-orm`, `c-abstract-http`, and `greatest` from GitHub via CMake `FetchContent` if not provided locally, or accept local checkout paths (e.g., `-DFORTRAN_ORM_C_ORM_DIR=../../c-orm`, `-DFORTRAN_SERDE_CDD_C_DIR=../../cdd-c`, `-DC_ABSTRACT_HTTP_SOURCE_DIR=../../c-abstract-http`).

### Build & Test All Four Subprojects

```sh
# 1. cdd-fortran (100% standalone pure Fortran 2023 SDK + CLI)
cmake -S cdd-fortran -B cdd-fortran/build -G Ninja
cmake --build cdd-fortran/build --parallel
ctest --test-dir cdd-fortran/build --output-on-failure
# Or with fpm: (cd cdd-fortran && fpm test --profile release)

# 2. fortran-orm (6-backend ORM, 12 eras + 52 runnable scientific examples)
cmake -S fortran-orm -B fortran-orm/build -G Ninja -DCMAKE_EXPORT_COMPILE_COMMANDS=ON
cmake --build fortran-orm/build --parallel
ctest --test-dir fortran-orm/build --output-on-failure -j4

# 3. fortran-serde (4-pillar JSON, Struct, Enum & 5-dialect SQL + 6 examples)
cmake -S fortran-serde -B fortran-serde/build -G Ninja \
  -DFORTRAN_SERDE_BUILD_TESTS=ON -DFORTRAN_SERDE_BUILD_EXAMPLES=ON
cmake --build fortran-serde/build --parallel
ctest --test-dir fortran-serde/build --output-on-failure -j4

# 4. fortran-abstract-http (HTTP/1.1-3, OAuth2, WS, SSE & 6 modalities)
cmake -S fortran-abstract-http -B fortran-abstract-http/build \
  -DCMAKE_BUILD_TYPE=RelWithDebInfo -DBUILD_TESTING=ON -DFAH_BUILD_TESTING=ON
cmake --build fortran-abstract-http/build -j
ctest --test-dir fortran-abstract-http/build --output-on-failure
```

### Quick CLI Tour (`cdd-fortran`)

```sh
# Convert JSON Schema to a Fortran 2023 derived type + zero-dependency JSON codecs
./cdd-fortran/build/cdd-fortran json2fortran -s f2023 --with-codecs -i schema.json -o model.f90

# Extract Draft 2020-12 JSON Schema from legacy FORTRAN 77 fixed-form source
./cdd-fortran/build/cdd-fortran fortran2json -s f77 --json-mode schema -i legacy.f -o extracted.schema.json

# Generate standalone dialect-pure JSON codecs for FORTRAN 66 or Fortran 2008 SUBMODULEs
./cdd-fortran/build/cdd-fortran gen-codec -s f2008 --submodules -i schema.json -o codecs.f90

# Surgically sync an existing Fortran file in place (100% comments & card columns preserved)
./cdd-fortran/build/cdd-fortran sync -s f2023 -t model.f90 -i updated.schema.json --in-place
```

See [USAGE.md](USAGE.md) for complete CMake/`fpm`/`pkg-config` integration, all CLI options, multi-project Fortran 2023 pipelines, legacy 1957–1978 decks, and troubleshooting.

---

## Runnable Examples Catalog (58 Programs)

Both `fortran-orm` (**52 programs**) and `fortran-serde` (**6 programs**) ship runnable, CTest-verified scientific, mainframe, and microservice examples spanning all 12 Fortran standards (`1957`–`2023`):

### `fortran-orm` Scientific & Enterprise Examples (52 Targets in [`fortran-orm/examples/`](fortran-orm/examples/))
- **FORTRAN (I) (1957, 4 examples)**: Wind-tunnel Mach telemetry, municipal census tabulator, IBM 704 Type 733 magnetic-drum EOQ inventory, IGY balloon cosmic-ray Geiger hodoscope.
- **FORTRAN II (1958, 4 examples)**: Ballistic range recorder, hydroelectric spillway mass-balance ledger, NACA 2412 airfoil polar, VHF lunar ranging Doppler tracker.
- **FORTRAN III (1958–59, 4 examples)**: Reactor scram bitmask audit, SAGE radar track gate, Crossbar No. 5 Erlang-B relay switching matrix, synchrotron magnet coil quench interlock.
- **FORTRAN IV (1962, 4 examples)**: Orbital ephemeris, aerospace pin-jointed structural truss, Apollo translunar Tsiolkovsky burn planner, 5-bus AC power load-flow.
- **FORTRAN 66 (1966, 4 examples)**: ASME saturated steam tables, Arrhenius chemical kinetics, Clarke-1866 geodetic triangulation, ENDF U-235 neutron cross-section lookup.
- **FORTRAN 77 (1978, 5 examples)**: Savepoint financial ledger, seismic arrival catalog + 5-dialect AST, oceanographic CTD hydrography, WMO atmospheric radiosonde, McCabe-Thiele distillation column.
- **Fortran 90 (1991, 5 examples)**: 2D heat-equation mesh, synoptic weather stations, economic power-grid dispatch, Hermite FEM cantilever beam, RK4 SIR epidemic model.
- **Fortran 95 (1997, 4 examples)**: `FORALL` supersonic nozzle CFD, stellar Planck blackbody radiance, 2D shallow-water tsunami shoaling, BGK D2Q9 Lattice Boltzmann Poiseuille flow.
- **Fortran 2003 (2004, 5 examples)**: RAII `BIND(C)` OOP models, connection pool & AST, HITRAN spectroscopy CRUD, Velocity-Verlet Lennard-Jones MD, two-compartment clinical pharmacokinetics.
- **Fortran 2008 (2010, 4 examples)**: `CONTIGUOUS` zero-copy N-body phase space, `DO CONCURRENT` Kalman navigation, red-black SOR multigrid Poisson checkpointing, sparse CSR seismic tomography.
- **Fortran 2018 (2018, 4 examples)**: `CFI_cdesc_t` strided stencil, 2D acoustic FDTD wavefield decimation, 3D anisotropic heat tensor (`SELECT RANK`), ideal MHD shear Alfven wave.
- **Fortran 2023 (2023, 5 examples)**: `F_C_STRING` scientific ORM, z/OS EBCDIC & 38-digit decimal settlement, radioisotope decay ledger, exoplanet transit photometry dataframe, eddy-covariance carbon-flux Unit-of-Work.

### `fortran-serde` Multi-Era Examples (6 Targets in [`fortran-serde/examples/`](fortran-serde/examples/))
- **1957 FORTRAN (I)**: [`f57_1957_reactor_serde.f`](fortran-serde/examples/f57_1957_reactor_serde.f) — `EQUIVALENCE` reactor telemetry `<->` JSON, `A1` enum, SQLite persistence.
- **1966 FORTRAN 66**: [`f66_steam_catalog_serde.f`](fortran-serde/examples/f66_steam_catalog_serde.f) — Strict X3.9-1966 `nH` Hollerith enum/record `<->` JSON & SQLite.
- **1978 FORTRAN 77**: [`f77_weather_soa_sql_json.f`](fortran-serde/examples/f77_weather_soa_sql_json.f) — `CHARACTER*(*)`, `PARAMETER` enums, SOA weather station arrays `<->` SQL & NDJSON.
- **Fortran 2003**: [`f2003_rest_dto_enum_sql.f90`](fortran-serde/examples/f2003_rest_dto_enum_sql.f90) — OOP `TYPE, BIND(C)` DTOs + `ENUM, BIND(C)` + detached `JSON_Value *`.
- **Fortran 2018**: [`f2018_cfi_bulk_struct_and_matrix.f90`](fortran-serde/examples/f2018_cfi_bulk_struct_and_matrix.f90) — `CFI_allocate` `ALLOCATABLE` struct-array SQL hydration & strided 2D matrices.
- **Fortran 2023**: [`f2023_enumeration_openapi_pipeline.f90`](fortran-serde/examples/f2023_enumeration_openapi_pipeline.f90) — `ENUMERATION TYPE` `<->` str, zero-copy string views, RFC 6902 patching, 5-dialect SQL.

---

## Quality Gates & Verification

All four subprojects enforce **100.0% documentation coverage**, **100.0% function/line/branch test coverage**, strict `-Werror` compilation, zero panics, and zero FFI binding drift:

| Subproject | Doc Coverage | Test Coverage (Fn / Line / Branch) | Static Analysis, Sanitizers & Drift Gates | Verification Command |
| :--- | :---: | :--- | :--- | :--- |
| **`cdd-fortran`** | **100.0%** (`Doxygen` + self-hosted `doc_coverage_audit`) | **100.0%** Fortran (`lcov` + `scripts/check_coverage.py`, 13 CTest suites + `fpm`) | `-std=f2023 -Werror`, `-fcheck=all`, `ruff`, `shellcheck`, `actionlint`, version sync, zero `STOP` in `src/` | `(cd cdd-fortran && cmake -B build -DENABLE_COVERAGE=ON && cmake --build build --parallel && cmake --build build --target docs && cmake --build build --target coverage)` |
| **`fortran-serde`** | **100.0%** (`Doxygen` + `check_fortran_docs.py` + `generate_undercovered.py --doc`) | **100.0%** C89 (`604/604` fn, `8509/8509` ln, `5244/5244` br) & 12-era Fortran (`268/268` fn, `1116/1116` ln, `319/319` br), 26 CTest targets | `-std=c90 -pedantic -Werror`, `clang-format`, `cppcheck --std=c89`, `libclang` enum-return, `check_no_panics.py`, `check_fortran_era_compliance.py`, `generate_bindings.sh --check`, ASan/UBSan + 3-layer OOM | `(cd fortran-serde && make check-all)` |
| **`fortran-abstract-http`** | **100.0%** (`Doxygen` + `tools/fah_doc_check.py`) | **100.0%** unified C89 + 12-era Fortran (`scripts/run-coverage.sh`, 14 CTest suites) | `-std=c89 -pedantic -Werror`, `clang-format`, `fah_dialect_lint.py`, `fah_f3_preproc.py`, `fah_lint.py`, `regen-ffi.sh` + `git diff`, ASan/UBSan + `FAH_TEST_OOM=1` | `(cd fortran-abstract-http && make check-all)` |
| **`fortran-orm`** | **100.0%** (`Doxygen` + `check_fortran_docs.py` + `generate_undercovered.py --doc`) | **100.0%** C89 (`gcovr` fn/line/branch + OOM fault injection) + 12-era Fortran + 52 runnable examples (67–68 CTest targets) | `-std=c90 -pedantic -Werror`, `clang-format`, `cppcheck`, `check_enum_returns_clang.py`, `check_fortran_era_compliance.py`, `generate_bindings.sh --check`, ASan/UBSan, optional `f2c -A` | `(cd fortran-orm && pre-commit run --all-files)` + CTest + `generate_undercovered.py --check` |

### Monorepo PyPI `pre-commit` Hooks

Install and run the unified monorepo [pre-commit](https://pre-commit.com/) suite (Build, Test, Lint, 100% doc coverage, and FFI zero-drift across all four subprojects):

```sh
pip install pre-commit
pre-commit install
pre-commit run --all-files
```

---

## Repository Layout

```text
fortran-ecosystem/
├── .pre-commit-config.yaml    # Unified monorepo PyPI pre-commit hooks (Build, Lint & Test)
├── README.md                  # Ecosystem overview, 12-standard matrix & quickstart (this file)
├── ARCHITECTURE.md            # Unified systems architecture, 12 Mermaid diagrams, 5-tier ABI & safety model
├── USAGE.md                   # Complete build, link, CLI, multi-era & cross-project usage handbook
├── scripts/                   # Monorepo pre-commit automation runner (`precommit_tasks.py`)
├── tests/                     # Unit tests for monorepo pre-commit automation (`test_precommit_tasks.py`)
├── cdd-fortran/               # Pure self-hosted Fortran 2023 JSON/Schema <-> UDT SDK, CLI & CST sync
├── fortran-serde/             # Universal 4-pillar JSON, Struct/Record, Enum & 5-dialect SQL Serde SDK
├── fortran-abstract-http/     # Multi-protocol HTTP/1.1-3, OAuth 2.0, WS, SSE & 6 Concurrency Modalities SDK
└── fortran-orm/               # 6-backend Relational ORM, Scientific Arrays, BIND(C) CRUD & 5-Dialect AST SDK
```

---

## Documentation Index

### Monorepo Root Guides
- [ARCHITECTURE.md](ARCHITECTURE.md) — Dependency DAG, 12 Mermaid diagrams, subproject internals, `cdd-c` vs. `cdd-fortran` codegen, cross-project interop, 66-year 5-tier ABI, positive 31-bit generational handles, and 100% quality-gate pipelines.
- [USAGE.md](USAGE.md) — Toolchain setup, monorepo dependency resolution, CMake/`fpm`/`pkg-config` builds, full CLI & API cookbooks across all 4 subprojects, full-stack Fortran 2023 and legacy 1957–1978 recipes, and troubleshooting.

### Subproject Documentation
- **`cdd-fortran`**:
  - [`cdd-fortran/README.md`](cdd-fortran/README.md) — Capabilities, 12-standard dialect matrix, CMake & `fpm` builds, CLI quickstart, and pre-commit hooks.
- **`fortran-serde`**:
  - [`fortran-serde/README.md`](fortran-serde/README.md) | [`ARCHITECTURE.md`](fortran-serde/ARCHITECTURE.md) | [`USAGE.md`](fortran-serde/USAGE.md)
  - [`docs/API_REFERENCE.md`](fortran-serde/docs/API_REFERENCE.md) | [`docs/STANDARDS_MATRIX.md`](fortran-serde/docs/STANDARDS_MATRIX.md) | [`docs/ENUM_AND_STRUCT_SERDE.md`](fortran-serde/docs/ENUM_AND_STRUCT_SERDE.md) | [`docs/SQL_SERDE.md`](fortran-serde/docs/SQL_SERDE.md) | [`docs/ERRORS.md`](fortran-serde/docs/ERRORS.md) | [`docs/MEMORY.md`](fortran-serde/docs/MEMORY.md)
- **`fortran-abstract-http`**:
  - [`fortran-abstract-http/README.md`](fortran-abstract-http/README.md) | [`ARCHITECTURE.md`](fortran-abstract-http/ARCHITECTURE.md) | [`USAGE.md`](fortran-abstract-http/USAGE.md)
- **`fortran-orm`**:
  - [`fortran-orm/README.md`](fortran-orm/README.md) | [`ARCHITECTURE.md`](fortran-orm/ARCHITECTURE.md) | [`USAGE.md`](fortran-orm/USAGE.md)
  - [`docs/API_REFERENCE.md`](fortran-orm/docs/API_REFERENCE.md) | [`docs/STANDARDS_MATRIX.md`](fortran-orm/docs/STANDARDS_MATRIX.md) | [`docs/SCIENTIFIC_ARRAYS.md`](fortran-orm/docs/SCIENTIFIC_ARRAYS.md) | [`docs/ERRORS.md`](fortran-orm/docs/ERRORS.md) | [`docs/MEMORY.md`](fortran-orm/docs/MEMORY.md)

---

## License

All four subprojects in `fortran-ecosystem` are dual-licensed under either of:

- **Apache License, Version 2.0** ([`LICENSE-APACHE`](fortran-orm/LICENSE-APACHE) or <https://www.apache.org/licenses/Apache-2.0>)
- **MIT License** ([`LICENSE-MIT`](fortran-orm/LICENSE-MIT) or <https://opensource.org/licenses/MIT>)

at your option.

### Contribution

Unless you explicitly state otherwise, any contribution intentionally submitted for inclusion in this work, as defined in the Apache-2.0 license, shall be dual-licensed as above, without any additional terms or conditions.
