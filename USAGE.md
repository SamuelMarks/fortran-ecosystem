# `fortran-ecosystem` Usage Handbook

This handbook is the complete practical reference for setting up, building, linking, running, composing, and verifying all four subprojects in **`fortran-ecosystem`**—spanning **Modern ISO Fortran (`Fortran 2003`–`Fortran 2023`)**, **Modular Free-Form (`Fortran 90`–`Fortran 95`)**, **Classical Fixed-Form (`FORTRAN 66`–`FORTRAN 77` + DEC `STRUCTURE`)**, **Punch-Card Legacy (`1957 FORTRAN I`–`1962 FORTRAN IV`)**, and direct **ISO C89** embedding.

For architectural deep-dives and 12 Mermaid diagrams, see [ARCHITECTURE.md](ARCHITECTURE.md). For an executive overview and quickstart, see [README.md](README.md).

---

## Table of Contents

1. [Prerequisites & Toolchain Setup](#1-prerequisites--toolchain-setup)
2. [Monorepo Dependency Resolution (Upstream C89 Engines & `cdd-c`)](#2-monorepo-dependency-resolution-upstream-c89-engines--cdd-c)
3. [Building, Configuring, Testing & Installing Each Subproject](#3-building-configuring-testing--installing-each-subproject)
   - [3.1 `cdd-fortran`](#31-cdd-fortran)
   - [3.2 `fortran-serde`](#32-fortran-serde)
   - [3.3 `fortran-abstract-http`](#33-fortran-abstract-http)
   - [3.4 `fortran-orm`](#34-fortran-orm)
4. [Linking Targets, `fpm`, `pkg-config` & CMake Superbuild Composition](#4-linking-targets-fpm-pkg-config--cmake-superbuild-composition)
5. [Using `cdd-fortran`: CLI Reference & Pure Fortran 2023 SDK](#5-using-cdd-fortran-cli-reference--pure-fortran-2023-sdk)
6. [Using `fortran-serde`: 4-Pillar Serialization Recipes](#6-using-fortran-serde-4-pillar-serialization-recipes)
7. [Using `fortran-abstract-http`: HTTP/1.1–3, OAuth 2.0, WS, SSE & Modalities](#7-using-fortran-abstract-http-http113-oauth-20-ws-sse--modalities)
8. [Using `fortran-orm`: 6-Backend ORM, Scientific Arrays & `BIND(C)` CRUD](#8-using-fortran-orm-6-backend-orm-scientific-arrays--bindc-crud)
9. [End-to-End Multi-Project & Multi-Era Recipes](#9-end-to-end-multi-project--multi-era-recipes)
   - [9.1 Full-Stack Fortran 2023 Pipeline (`cdd-fortran` + `http` + `serde` + `orm`)](#91-full-stack-fortran-2023-pipeline-cdd-fortran--http--serde--orm)
   - [9.2 Historical Fixed-Form Decks (`1957 FORTRAN I` through `1978 FORTRAN 77`)](#92-historical-fixed-form-decks-1957-fortran-i-through-1978-fortran-77)
   - [9.3 Modular Free-Form `Fortran 90` & `Fortran 95` (`PURE` / `ELEMENTAL` / `FORALL`)](#93-modular-free-form-fortran-90--fortran-95-pure--elemental--forall)
   - [9.4 ISO C89 Host & `fortran-rest-framework` Zero-Copy Interop](#94-iso-c89-host--fortran-rest-framework-zero-copy-interop)
10. [Quality Gates, FFI Zero-Drift Checks & Pre-Commit Matrix](#10-quality-gates-ffi-zero-drift-checks--pre-commit-matrix)
11. [Troubleshooting](#11-troubleshooting)

---

## 1. Prerequisites & Toolchain Setup

### Required & Optional Tools

| Tool | Minimum Version | Needed By | Purpose |
| :--- | :--- | :--- | :--- |
| **Fortran Compiler (`gfortran` or `flang`)** | `gfortran >= 10` (`14+` recommended) | All 4 subprojects | Compiles all 12 Fortran eras (`-std=legacy`, `-std=f95`, `-std=f2003..f2023`) and TS 29113 `CFI_cdesc_t` |
| **ISO C89 Compiler (`gcc`, `clang`, AppleClang, or MSVC)** | Strict C89/C90 pedantic | `fortran-serde`, `fortran-abstract-http`, `fortran-orm` | Compiles C89 FFI bridges, ABI shims & unit/OOM tests |
| **CMake + Ninja / GNU Make** | `CMake >= 3.20` | All 4 subprojects | Multi-era build, CTest execution, install packages & `pkg-config` |
| **Fortran Package Manager (`fpm`)** | Current | `cdd-fortran`, `fortran-serde`, `fortran-abstract-http` | Alternative pure-Fortran package build & test driver |
| **Python 3 + `libclang`, `ruff`, `pre-commit`** | `3.9+` | Quality gates & FFI binding scripts | `libclang` IR extraction, enum-return AST audit, doc/dialect checks |
| **Doxygen, `gcovr`, `lcov`, `cppcheck`, `clang-format`, `shellcheck`** | Current | Full `check-all` & CI gates | 100% doc coverage, C89 static analysis, 100% fn/line/branch coverage |
| **Optional `f2c`** | Current | `fortran-orm` | Optional ANSI FORTRAN 77 syntax cross-verification test (`f2c -A`) |

### Platform Quick Install

```sh
# macOS (Homebrew)
brew install gcc cmake ninja pkg-config doxygen gcovr lcov cppcheck clang-format shellcheck python3 pre-commit
python3 -m pip install libclang ruff

# Ubuntu / Debian (24.04+)
sudo apt-get update && sudo apt-get install -y \
  build-essential gcc-14 gfortran-14 clang cmake ninja-build pkg-config \
  libcurl4-openssl-dev doxygen gcovr lcov cppcheck clang-format shellcheck \
  python3 python3-venv python3-clang

# Windows (MSYS2 UCRT64 / MinGW64)
pacman -S --needed \
  mingw-w64-ucrt-x86_64-gcc mingw-w64-ucrt-x86_64-gcc-fortran \
  mingw-w64-ucrt-x86_64-cmake mingw-w64-ucrt-x86_64-ninja mingw-w64-ucrt-x86_64-python
```

---

## 2. Monorepo Dependency Resolution (Upstream C89 Engines & `cdd-c`)

Because `fortran-ecosystem` houses all four Fortran repositories as subdirectories under one root, sibling C repositories stored alongside `fortran-ecosystem/` (such as `../c-orm`, `../cdd-c`, `../c-abstract-http`) live at **`../../<repo>`** relative to each subproject directory (while `../fortran-orm` inside `fortran-serde` resolves directly to `fortran-ecosystem/fortran-orm`!).

All three FFI subprojects automatically fall back to GitHub `FetchContent` if local checkouts are not passed, or accept explicit local paths:

| Subproject | Upstream C Dependency | Default Local Probe | Monorepo CMake Override (Sibling Checkout) | Automatic `FetchContent` Fallback? |
| :--- | :--- | :--- | :--- | :---: |
| **`cdd-fortran`** | None | 100% standalone | Not needed | N/A |
| **`fortran-orm`** | `c-orm` (+ `greatest` for tests) | `../c-orm` | `-DFORTRAN_ORM_C_ORM_DIR=/abs/path/to/c-orm` | Yes (`SamuelMarks/c-orm.git`) |
| **`fortran-serde`** | `cdd-c` (`c_cdd`), `c-orm`, `greatest` (+ `../fortran-orm`) | `../cdd-c`, `../c-orm`, `../fortran-orm` | `-DFORTRAN_SERDE_CDD_C_DIR=/abs/path/to/cdd-c -DFORTRAN_SERDE_C_ORM_DIR=/abs/path/to/c-orm` | Yes (`cdd-c.git`, `c-orm.git`, `greatest.git`) |
| **`fortran-abstract-http`** | `c-abstract-http` | `../c-abstract-http` | `-DC_ABSTRACT_HTTP_SOURCE_DIR=/abs/path/to/c-abstract-http` | Yes (`SamuelMarks/c-abstract-http.git`) |

### Binding Regeneration (`cdd-c` CLI Binary & Header Overrides)

When regenerating or drift-checking `ISO_C_BINDING` modules (`generate_bindings.sh` / `regen-ffi.sh`), point each subproject to your compiled `cdd-c` binary and `c-abstract-http` headers if they are not on `PATH` or at `../`:

```sh
export FORTRAN_ORM_CDD_C_BIN=/abs/path/to/cdd-c/bin/cdd-c    # fortran-orm
export FORTRAN_SERDE_CDD_C_BIN=/abs/path/to/cdd-c/bin/cdd-c  # fortran-serde
export CDD_C_BIN=/abs/path/to/cdd-c/bin/cdd-c                # fortran-abstract-http
export C_ABSTRACT_HTTP_DIR=/abs/path/to/c-abstract-http      # fortran-abstract-http
```

---

## 3. Building, Configuring, Testing & Installing Each Subproject

### 3.1 `cdd-fortran`

#### CMake + CTest + Docs + 100% Coverage
```sh
cd cdd-fortran

# Release build & all 13 CTest suites
cmake -S . -B build -G Ninja -DCMAKE_BUILD_TYPE=Release
cmake --build build --parallel
ctest --test-dir build --output-on-failure --parallel 4

# Runtime bounds & pointer sanitizer build (-fcheck=all -fbacktrace)
cmake -S . -B build-bounds -G Ninja -DCMAKE_BUILD_TYPE=Debug -DENABLE_BOUNDS_CHECK=ON
cmake --build build-bounds --parallel
ctest --test-dir build-bounds --output-on-failure

# Strict Doxygen + self-hosted Fortran AST 100% doc audit
cmake --build build --target docs

# Instrumented 100.0% function, line & branch coverage gate
cmake -S . -B build-cov -G Ninja -DENABLE_COVERAGE=ON
cmake --build build-cov --parallel
cmake --build build-cov --target coverage
```

#### Fortran Package Manager (`fpm`)
```sh
cd cdd-fortran
fpm build --profile release
fpm install --profile release --prefix ./build --bindir .
fpm test --profile release       # or --profile debug / --profile coverage
```

### 3.2 `fortran-serde`

```sh
cd fortran-serde

# Standard build: ISO C89 + all 12 Fortran SDKs + 20 test suites + 6 runnable examples
cmake -S . -B build -G Ninja \
  -DCMAKE_BUILD_TYPE=Release \
  -DFORTRAN_SERDE_BUILD_TESTS=ON \
  -DFORTRAN_SERDE_BUILD_EXAMPLES=ON
cmake --build build --parallel
ctest --test-dir build --output-on-failure -j4

# Install C89 headers, Fortran .mod/.smod, CMake config & pkg-config metadata
cmake --install build --prefix /usr/local

# Developer Makefile targets
make lint           # clang-format + 12-era dialect + no-panics + enum-return + FFI drift + cppcheck
make doc-check      # Doxygen WARN_AS_ERROR + Fortran + Python 100% doc coverage
make coverage       # 100.0% fn/line/branch gcovr gate + ASan/UBSan
make shields        # Regenerate README.md coverage badges
make check-all      # Run doc-check, lint, test, and coverage end-to-end
```

#### Key `fortran-serde` CMake Options
- `FORTRAN_SERDE_CDD_C_DIR` / `FORTRAN_SERDE_C_ORM_DIR` / `FORTRAN_SERDE_FORTRAN_ORM_DIR`: Local checkout overrides (default sibling discovery, falling back to `FetchContent`).
- `FORTRAN_SERDE_BUILD_TESTS` / `FORTRAN_SERDE_BUILD_EXAMPLES` (default `ON`): Build 20 test suites and 6 multi-era examples.
- `FORTRAN_SERDE_ENABLE_COVERAGE` / `FORTRAN_SERDE_ENABLE_FORTRAN_COVERAGE` / `FORTRAN_SERDE_ENABLE_ASAN` (default `OFF`): Target-scoped coverage or ASan+UBSan instrumentation.
- `C_ORM_SQLITE` (`LINKED` default), `C_ORM_POSTGRESQL` / `C_ORM_MYSQL` (`DYNAMIC` default), `C_ORM_ENABLE_ODBC` / `C_ORM_ENABLE_DB2` (`ON` default).

### 3.3 `fortran-abstract-http`

```sh
cd fortran-abstract-http

# Standard build (platform-native transport: NSURLSession on macOS, libcurl on Linux)
cmake -S . -B build \
  -DCMAKE_BUILD_TYPE=RelWithDebInfo \
  -DBUILD_TESTING=ON -DFAH_BUILD_TESTING=ON
cmake --build build -j
ctest --test-dir build --output-on-failure

# Zero-dependency Raw BSD/Winsock Sockets + ASan/UBSan build
cmake -S . -B build-asan \
  -DCMAKE_BUILD_TYPE=Debug \
  -DBUILD_TESTING=ON -DFAH_BUILD_TESTING=ON \
  -DFAH_USE_ASAN=ON \
  -DC_ABSTRACT_HTTP_USE_RAW_SOCKETS=ON
cmake --build build-asan -j
ctest --test-dir build-asan --output-on-failure

# Developer Makefile targets
make regen-ffi      # Deterministically regenerate cdd-c bindings & F77 .inc
make lint           # clang-format + 12-era dialect + Doxygen + 100% doc + panic/enum lint
make coverage       # Unified gcov 100% C89 & Fortran line/function/branch gate
make check-all      # lint + test + coverage + regen-ffi zero-drift check
```

#### Key `fortran-abstract-http` CMake Options
- `C_ABSTRACT_HTTP_SOURCE_DIR`: Local `c-abstract-http` path (defaults to `../c-abstract-http`, falls back to `FetchContent`).
- `FAH_BUILD_TESTING` / `FAH_ENABLE_COVERAGE` / `FAH_USE_ASAN`: Test, coverage, and sanitizer toggles.
- `FAH_LEGACY_INT_CHARLEN` (default `OFF`): Switch hidden `CHARACTER*(*)` trailing length from `size_t` (GFortran >= 8 / Flang) to 32-bit `int` (`f2c` / GCC <= 7 ABI).
- `C_ABSTRACT_HTTP_ENABLE_WEBSOCKETS` / `C_ABSTRACT_HTTP_ENABLE_SSE` (default `ON`) and backend selectors such as `-DC_ABSTRACT_HTTP_USE_RAW_SOCKETS=ON`.

### 3.4 `fortran-orm`

```sh
cd fortran-orm

# Standard build: C89 core + 12 Fortran eras + 15 test suites + 52 runnable examples
cmake -S . -B build -G Ninja -DCMAKE_EXPORT_COMPILE_COMMANDS=ON
cmake --build build --parallel
ctest --test-dir build --output-on-failure -j4

# 100% coverage verification build (reusing fetched c-orm from build/_deps)
cmake -S . -B build-cov -G Ninja \
  -DFORTRAN_ORM_ENABLE_COVERAGE=ON \
  -DFORTRAN_ORM_BUILD_EXAMPLES=OFF \
  -DFORTRAN_ORM_C_ORM_DIR="$PWD/build/_deps/c_orm-src"
cmake --build build-cov --target test_fortran_orm_c --parallel
./build-cov/test_fortran_orm_c
python3 scripts/generate_undercovered.py --check --cov-dir build-cov

# ASan + UBSan build
cmake -S . -B build-asan -G Ninja \
  -DFORTRAN_ORM_ENABLE_ASAN=ON \
  -DFORTRAN_ORM_BUILD_EXAMPLES=OFF \
  -DFORTRAN_ORM_C_ORM_DIR="$PWD/build/_deps/c_orm-src"
cmake --build build-asan --target test_fortran_orm_c --parallel
./build-asan/test_fortran_orm_c

# Install libraries, C headers, .mod/.smod files & fortran-orm.pc
cmake --install build --prefix /usr/local
```

#### Key `fortran-orm` CMake Options
- `FORTRAN_ORM_C_ORM_DIR`: Optional local path to `c-orm` (falls back to `FetchContent`).
- `FORTRAN_ORM_BUILD_TESTS` / `FORTRAN_ORM_BUILD_EXAMPLES` (default `ON`): Controls test executables and 52 runnable examples.
- `FORTRAN_ORM_ENABLE_COVERAGE` / `FORTRAN_ORM_ENABLE_ASAN` (default `OFF`): Coverage and sanitizer instrumentation.
- `C_ORM_SQLITE` (`LINKED` | `DYNAMIC` | `OFF`), `C_ORM_POSTGRESQL` / `C_ORM_MYSQL` (`DYNAMIC` | `LINKED` | `OFF`), `C_ORM_ENABLE_ODBC` / `C_ORM_ENABLE_DB2` (`ON` default), `C_ORM_THREADING` (`ON` default).

---

## 4. Linking Targets, `fpm`, `pkg-config` & CMake Superbuild Composition

### CMake Target Reference Across All Four Subprojects

| Era / Role | `cdd-fortran` | `fortran-serde` | `fortran-abstract-http` | `fortran-orm` |
| :--- | :--- | :--- | :--- | :--- |
| **Umbrella (`F2023..F2003`)** | `cdd_fortran_lib` (`USE cdd_fortran`) | `fortran-serde::fortran-serde` (`USE fortran_serde`) | `fortran-abstract-http::fortran-abstract-http` (`USE fortran_abstract_http`) | `fortran_orm_mod` (`USE fortran_orm`) |
| **Fortran 2023** | `cdd_fortran_lib` | `fortran_serde_f2023` | `fah_f2023` | `fortran_orm_f2023` |
| **Fortran 2018** | `cdd_fortran_lib` | `fortran_serde_f2018` | `fah_f2018` | `fortran_orm_f2018` |
| **Fortran 2008** | — | `fortran_serde_f2008` | `fah_f2008` | `fortran_orm_f2008` |
| **Fortran 2003** | — | `fortran_serde_f2003` | `fah_f2003` | `fortran_orm_f2003` |
| **Raw `cdd-c` `BIND(C)`** | — | `fortran_serde_cdd_bind` (`USE fortran_serde_c`) | `fah_bind_raw` (`USE c_abstract_http_bind_mod`) | `fortran_orm_gen` (`USE fortran_orm_c`) |
| **Fortran 95 / 90** | — | `fortran_serde_f95` / `fortran_serde_f90` | `fah_f95` / `fah_f90` | `fortran_orm_f95` / `fortran_orm_f90` |
| **FORTRAN 77** | — | `fortran_serde_f77` (`INCLUDE 'fortran_serde_f77.inc'`) | `fah_f77` (`INCLUDE 'fah77.inc'`) | `fortran_orm_f77` (`INCLUDE 'fortran_orm_f77.inc'`) |
| **FORTRAN 66 .. I** | — | `fortran_serde_f66` .. `fortran_serde_f57` | `fah_f66` .. `fah_f57` | `fortran_orm_f66`, `f4`, `f3`, `f2`, `fortran_orm_c` |
| **Pure ISO C89 Core** | — | `fortran-serde::fortran_serde_c` (`<fortran_serde_ffi.h>`) | `fah_c_bridge` (`<fah_c_bridge.h>`) | `fortran_orm_c` (`<fortran_orm_ffi.h>`) |

### Unified CMake Superbuild Composition

Because `fortran-serde`, `fortran-orm`, and `fortran-abstract-http` guard upstream targets (`if(NOT TARGET c-orm)`, `if(NOT TARGET c_cdd)`, `if(NOT TARGET c-abstract-http)`), downstream CMake applications can link all four ecosystem libraries in one build graph:

```cmake
cmake_minimum_required(VERSION 3.20)
project(my_fortran_service LANGUAGES C Fortran)

# Optional: disable subproject test/example targets when embedding
set(FORTRAN_ORM_BUILD_TESTS OFF CACHE BOOL "" FORCE)
set(FORTRAN_ORM_BUILD_EXAMPLES OFF CACHE BOOL "" FORCE)
set(FORTRAN_SERDE_BUILD_TESTS OFF CACHE BOOL "" FORCE)
set(FORTRAN_SERDE_BUILD_EXAMPLES OFF CACHE BOOL "" FORCE)
set(FAH_BUILD_TESTING OFF CACHE BOOL "" FORCE)

add_subdirectory(fortran-orm)
add_subdirectory(fortran-serde)
add_subdirectory(fortran-abstract-http)
add_subdirectory(cdd-fortran)

add_executable(my_service src/main.f90)
target_link_libraries(my_service PRIVATE
  fortran_orm_mod
  fortran-serde::fortran-serde
  fortran-abstract-http::fortran-abstract-http
  cdd_fortran_lib
)
```

### Consuming Installed Packages via `find_package` or `pkg-config`

```cmake
find_package(fortran-serde REQUIRED)
target_link_libraries(my_app PRIVATE fortran-serde::fortran-serde)
```

```sh
# Direct gfortran link using pkg-config
gfortran -std=f2023 main.f90 $(pkg-config --cflags --libs fortran-serde fortran-orm) -o my_app
```

---

## 5. Using `cdd-fortran`: CLI Reference & Pure Fortran 2023 SDK

### 5.1 Complete CLI Subcommand & Flag Reference

`cdd-fortran` supports four subcommands (`json2fortran`/`from-json`, `fortran2json`/`to-json`, `gen-codec`, `sync`/`update`) plus `-h`/`--help` and `-V`/`--version`. Use `"-"` for `stdin` or `stdout`.

| Option | Applicable Subcommands | Values & Behavior |
| :--- | :--- | :--- |
| `-i`, `--input <file\|->` | All | Input JSON or Fortran file path (`"-"` = `stdin`, default) |
| `-o`, `--output <file\|->` | All | Output file path (`"-"` = `stdout`, default; ignored by `--in-place`) |
| `-t`, `--target <file>` | `sync` (`update`) | Existing Fortran source file to surgically patch (required for `sync`) |
| `-s`, `--std <standard>` | All | `f57`, `f58`, `f58-iii`, `f62`, `f66`, `f77`, `f90`, `f95`, `f2003`, `f2008`, `f2018`, `f2023` (default `f2023`; also accepts `fortran1`..`fortran2023`, `f03`, `f08`, `f18`, `f23`) |
| `--form <mode>` | All | `auto` (default), `fixed` (72-col punch-card), `free` (F90+) |
| `--json-mode <mode>` | `json2fortran`, `fortran2json`, `gen-codec`, `sync` | `auto` (default), `schema` (Draft 2020-12 JSON Schema), `sample` (raw sample JSON) |
| `--type-name <name>` | All | Explicit root/target Fortran UDT name |
| `--with-codecs` | `json2fortran` | Emit companion zero-dependency JSON serializer/parser routines alongside UDT |
| `--dec-structure` | All (`f62`/`f77`) | Emit/parse DEC `STRUCTURE` / `RECORD` blocks in legacy fixed-form |
| `--submodules` | `json2fortran`, `gen-codec`, `sync` (`f2008+`) | Split codec procedure implementations into a separate Fortran 2008+ `SUBMODULE` |
| `--in-place` | `sync` | Overwrite `--target` directly with surgically updated source |
| `--check` | `sync` | Dry-run drift check (exits non-zero if target file is out of sync, writes nothing) |

### 5.2 Common CLI Workflows

```sh
# 1. Generate a Fortran 2023 derived type + type-bound JSON codecs from OpenAPI / JSON Schema
./cdd-fortran/build/cdd-fortran json2fortran \
  -s f2023 --with-codecs --type-name sensor_packet_t \
  -i sensor.schema.json -o sensor_packet_mod.f90

# 2. Generate a Fortran 2008 MODULE + SUBMODULE split
./cdd-fortran/build/cdd-fortran json2fortran \
  -s f2008 --with-codecs --submodules \
  -i sensor.schema.json -o sensor_f2008.f90

# 3. Extract Draft 2020-12 JSON Schema from legacy FORTRAN 77 with DEC STRUCTURE
./cdd-fortran/build/cdd-fortran fortran2json \
  -s f77 --dec-structure --json-mode schema \
  -i telemetry_dec.f -o telemetry.schema.json

# 4. CI dry-run check & in-place trivia-preserving sync
./cdd-fortran/build/cdd-fortran sync -s f2023 -t sensor_packet_mod.f90 -i sensor_v2.schema.json --check
./cdd-fortran/build/cdd-fortran sync -s f2023 -t sensor_packet_mod.f90 -i sensor_v2.schema.json --in-place
```

### 5.3 Pure Fortran 2023 SDK Usage (`module cdd_fortran`)

```fortran
program cdd_sdk_demo
  use cdd_fortran, only: cdd_options_t, cdd_buffer_t, cdd_error_t, cdd_default_options, &
    parse_standard_name, json_to_fortran_udt, update_fortran_from_json, &
    cdd_has_error, cdd_error_format
  implicit none (type, external)

  type(cdd_options_t) :: opts
  type(cdd_buffer_t) :: udt_buf, patched_buf
  type(cdd_error_t) :: err
  character(len=512) :: diag
  integer :: diag_len

  call cdd_default_options(opts)
  call parse_standard_name("f2023", opts%standard, err)

  ! Pure in-memory Operation 0: JSON Schema -> Fortran 2023 UDT
  call json_to_fortran_udt( &
    '{"title":"Measurement","type":"object","properties":{"id":{"type":"integer"},"temp":{"type":"number"}}}', &
    opts, udt_buf, err)

  if (cdd_has_error(err)) then
    call cdd_error_format(err, diag, diag_len)
    write (*, '(A)') diag(1:diag_len)
    error stop 1
  end if

  ! Pure in-memory Operation 3: Surgically add field while preserving all comments/trivia
  call update_fortran_from_json( &
    udt_buf%raw(1:udt_buf%len), &
    '{"title":"Measurement","type":"object","properties":{"id":{"type":"integer"},"temp":{"type":"number"},"ok":{"type":"boolean"}}}', &
    opts, patched_buf, err)

  if (.not. cdd_has_error(err)) then
    write (*, '(A)') patched_buf%raw(1:patched_buf%len)
  end if
end program cdd_sdk_demo
```

For filesystem or mock-filesystem workflows, pass `type(cdd_fs_t)` (initialized with `fs_init_os` or `fs_init_mock`) into `json_to_fortran_udt_file`, `fortran_udt_to_json_file`, `generate_json_codecs_file`, or `update_fortran_from_json_file`.

---

## 6. Using `fortran-serde`: 4-Pillar Serialization Recipes

### 6.1 Pillar 1 — JSON DOM, Pointer, JSONPath, Canonical JCS, Schema & Scientific Arrays

```fortran
program serde_pillar1_demo
  use fortran_serde
  implicit none (type, external)

  type(fserde_json) :: jdoc, jprice, jmatches, jschema, jsub, jstride, jvec
  real(real64), dimension(8, 4), target :: workspace
  real(real64), dimension(:), allocatable :: alloc_vec
  character(len=:), allocatable :: jcs_out
  integer(int32) :: rc, out_r, out_c

  rc = jdoc%parse('{"z":2,"items":[{"sku":"A1","price":19.5},{"sku":"B2","price":42.0}]}')
  rc = fserde2023_canonical_jcs(jdoc, jcs_out)                    ! RFC 8785 Canonical JCS
  rc = jdoc%pointer_get('/items/1/price', jprice)                 ! RFC 6901 Pointer (0-based)
  rc = jdoc%jsonpath('$.items[*].price', .true., jmatches)        ! RFC 9535 JSONPath
  rc = jschema%parse('{"type":"object","required":["z","items"]}')
  rc = fserde2023_schema_validate(jschema, jdoc)                  ! Draft 2020-12 / OpenAPI 3.2

  ! Fortran 2008: Padded 3x2 submatrix inside 8x4 column-major workspace (ld_rows = 8)
  workspace = 1.0_real64
  rc = fserde2008_mat_to_json(workspace, 3_int32, 2_int32, fortran_serde_order_col_major, jsub)
  rc = fserde2008_mat_from_json(jsub, fortran_serde_order_col_major, workspace, out_r, out_c)

  ! Fortran 2018: Non-contiguous strided slice + C-side CFI_allocate vector hydration
  rc = fserde2018_array_to_json(workspace(1:8:2, 1:3), jstride)
  rc = jvec%parse('[1.25, 2.5, 3.75, 5.0]')
  rc = fserde2018_vec_from_json_alloc(jvec, alloc_vec)
end program serde_pillar1_demo
```

### 6.2 Pillars 2 & 3 — `TYPE, BIND(C)` Reflection, Enums, RFC 6902 Patching & Form Codecs

```fortran
program serde_pillar2_3_demo
  use, intrinsic :: iso_c_binding
  use fortran_serde
  implicit none (type, external)

  type, bind(c) :: account_dto_t
    integer(c_int32_t) :: account_id
    integer(c_int32_t) :: tier_code
    real(c_double)     :: balance_usd
  end type account_dto_t

  type(account_dto_t), target :: acc, acc_next
  type(fserde_enum_meta) :: tier_meta
  type(fserde_struct_meta) :: acc_meta
  type(fserde_json) :: j_a, j_b, j_patch, j_schema
  character(len=:), allocatable :: json_out
  character(kind=c_char), dimension(:), pointer :: zview
  integer(int32) :: rc, f_id, f_tr, f_bl, idx_oth, vlen

  ! Pillar 3: Enum with SCREAMING_SNAKE_CASE, case-insensitive match & @serde(other) fallback
  rc = tier_meta%create('Tier', fortran_serde_case_screaming_snakecase, .true.)
  rc = tier_meta%add_variant('free', 0_int32)
  rc = tier_meta%add_variant('enterprise', 1_int32)
  rc = tier_meta%add_variant('unknown_tier', 99_int32, out_idx=idx_oth)
  rc = tier_meta%set_other(idx_oth)
  rc = fserde2023_enum_str_view(tier_meta, 1_int32, zview, vlen) ! Zero-copy C wire string view

  ! Pillar 2: Struct reflection with camelCase, PK, alias & deny_unknown_fields
  rc = acc_meta%create('accounts', 16_int32, fortran_serde_case_camelcase, deny_unknown=.true.)
  rc = acc_meta%add_field('account_id', fortran_serde_fkind_i32, &
      fserde_byte_offset(c_loc(acc), c_loc(acc%account_id)), 4_int32, .true., f_id)
  rc = acc_meta%set_pk(f_id)
  rc = acc_meta%add_alias(f_id, 'id')
  rc = acc_meta%add_field('tier_code', fortran_serde_fkind_enum, &
      fserde_byte_offset(c_loc(acc), c_loc(acc%tier_code)), 4_int32, .true., f_tr)
  rc = acc_meta%set_enum_ref(f_tr, tier_meta)
  rc = acc_meta%add_field('balance_usd', fortran_serde_fkind_f64, &
      fserde_byte_offset(c_loc(acc), c_loc(acc%balance_usd)), 8_int32, .true., f_bl)

  ! Deserialize using alias "id" -> serialize as camelCase -> RFC 6902 diff & live patch
  rc = acc_meta%from_json_str('{"id":42,"tierCode":"enterprise","balanceUsd":1250.5}', c_loc(acc))
  rc = acc_meta%to_json_str(c_loc(acc), json_out)
  acc_next = account_dto_t(42, 1, 2500.0_c_double)
  rc = acc_meta%to_json_val(c_loc(acc), j_a)
  rc = acc_meta%to_json_val(c_loc(acc_next), j_b)
  rc = fserde2023_json_diff_rfc6902(j_a, j_b, j_patch)
  rc = fserde2023_struct_apply_rfc6902(acc_meta, c_loc(acc), j_patch)
  rc = acc_meta%to_schema(j_schema)
end program serde_pillar2_3_demo
```

For HTML forms and URL query strings (`accountId=42&tierCode=ENTERPRISE`), use `fortran_serde_struct_to_form_urlencoded` and `fortran_serde_struct_from_form_urlencoded` from `fortran_serde_c`.

### 6.3 Pillar 4 — 5-Dialect SQL Serde (`SQLite`, `PostgreSQL`, `MySQL`, `IBM Db2`, `ODBC 3.52`)

```fortran
program serde_pillar4_sql_demo
  use, intrinsic :: iso_c_binding
  use fortran_serde
  implicit none (type, external)

  type(fserde_struct_meta) :: smeta
  type(fserde_sql_session) :: db
  type(fserde2018_kv_row_t), dimension(4), target :: batch
  type(fserde2018_kv_row_t), dimension(:), allocatable :: hydrated
  real(real64), dimension(:), allocatable :: metrics
  character(len=:), allocatable :: ddl_pg, upsert_db2
  integer(int32) :: rc, n_hyd
  integer(int64) :: row_cnt
  logical :: is_null

  rc = fserde2018_kv_row_meta_init('measurements', smeta)

  ! Pure dialect DDL/DML rendering (no database connection required)
  rc = smeta%to_ddl(fortran_serde_dialect_postgres, ddl_pg)
  batch(1) = fserde2018_kv_row_t(1, 10, 1.5_c_double)
  batch(2) = fserde2018_kv_row_t(2, 20, 2.5_c_double)
  batch(3) = fserde2018_kv_row_t(3, 10, 3.5_c_double)
  batch(4) = fserde2018_kv_row_t(4, 20, 4.5_c_double)
  rc = fserde2023_render_sql_dml(fortran_serde_dialect_db2, &
      fortran_serde_sql_dml_upsert, smeta, c_loc(batch(1)), upsert_db2)

  ! Live SQLite execution: strided slice UPSERT + single-call CFI_allocate hydration
  rc = db%open(':memory:')
  rc = db%exec_ddl(smeta)
  rc = fserde2018_sql_insert_structs(db, smeta, batch(1:4:2), upsert=.true.)
  rc = db%query_scalar_i64('SELECT COUNT(*) FROM measurements', row_cnt, is_null)
  rc = fserde2018_sql_query_vec_f64_alloc(db, 'SELECT metric FROM measurements ORDER BY id', metrics, n_hyd)
  rc = fserde2018_hydrate_kv_rows_sql(db, 'SELECT * FROM measurements ORDER BY id', smeta, hydrated, n_hyd)
  rc = db%close()
end program serde_pillar4_sql_demo
```

---

## 7. Using `fortran-abstract-http`: HTTP/1.1–3, OAuth 2.0, WS, SSE & Modalities

### 7.1 Modern Fortran 2003–2023 OOP, Zero-Copy Views & Assumed-Rank Payloads

```fortran
program http_modern_demo
  use, intrinsic :: iso_c_binding
  use, intrinsic :: iso_fortran_env, only: int8
  use fortran_abstract_http
  implicit none (type, external)

  type(fah_client) :: cli
  type(fah_request) :: req
  type(fah_response) :: res
  type(fah_error) :: err
  character(len=:), pointer :: str_view
  integer(int8), pointer, contiguous :: byte_view(:)
  integer(c_int8_t) :: matrix(4, 4)
  integer(c_int8_t), allocatable :: resp_bytes(:)

  err = fah03_global_init()
  err = cli%open()

  ! Fortran 2023: F_C_STRING POST + zero-copy CHARACTER(LEN=:), POINTER body view
  err = fah23_post(cli, 'http://example.com/echo', 'text/plain', 'Hello Fortran 2023', res)
  if (err%is_ok()) then
    err = fah23_response_strpointer(res, str_view)
  end if

  ! Fortran 2008: Zero-copy CONTIGUOUS INT8(:) byte view
  err = fah08_response_body_view(res, byte_view)

  ! Fortran 2018: Send non-contiguous strided slice via TYPE(*), DIMENSION(..) & CFI_allocate reply
  matrix = 65_c_int8_t
  err = req%init()
  err = req%set_target(1, 'http://example.com/upload')
  err = fah18_req_set_body_any(req, matrix(1:4:2, 1:4:2))
  err = cli%send(req, res)
  err = fah18_res_body_bytes(res, resp_bytes)

  err = fah03_global_cleanup()
end program http_modern_demo
```

### 7.2 OAuth 2.0, WebSockets, SSE, Multi-Requests & 6 Concurrency Modalities

All advanced `c-abstract-http` facilities are exposed consistently across the C89 FFI (`fah_c_bridge.h`), FORTRAN 77 (`FH7*` + `fah77.inc`), Fortran 90/95 (`fah_f90_mod`/`fah_f95_mod`), and Fortran 2003–2023 (`fah_f2003_mod`..`fortran_abstract_http`):

- **Multipart & Cookies**: `FH7RPT` (F77) / `FAH_TAG_PARTS` & `FAH_TAG_COOKIE_JAR` handles for binary-safe RFC 7578 `multipart/form-data` and RFC 6265 cookie persistence.
- **Auth & 9 OAuth 2.0 Flows**: Basic, Bearer, Password, Refresh Token, Authorization Code + PKCE + localhost redirect capture, Client Credentials, RFC 7523 JWT Bearer, RFC 8628 Device Flow & Poll, RFC 7009 Revocation, and RFC 7662 Introspection (`FH7OA2` in F77; `fah_*` in F2003+).
- **WebSockets & SSE**: Blocking loops, async event-loop registration, `EXTERNAL` callbacks (`FH4WSS` / `FH4SSE` in F-IV+), and callback-free `FahPollQueue` FIFO pull loops (`FH3POL` / `IHPQPP` in F-I..F-III).
- **Concurrent Futures & Modalities**: `HttpMultiRequest` + `HttpFuture` (`FH7MUL` / `fah90_send_multi_two` / `fah_*`), `ModalityEventLoop`, `ThreadPool` + `Mutex`/`Cond`/`TLS`, stackful `Coroutine`, `Actor` + `MessageBus`, OS `Process` + `IPC` pipes, and `CMP` (`FH7MOD` / `fah_*`).

---

## 8. Using `fortran-orm`: 6-Backend ORM, Scientific Arrays & `BIND(C)` CRUD

### 8.1 Supported Database Connection URLs
- SQLite: `":memory:"` or `"/path/to/data.sqlite"` (linked by default)
- PostgreSQL: `"postgres://user:pass@host:5432/dbname"` (`C_ORM_POSTGRESQL=DYNAMIC|LINKED`)
- MySQL / MariaDB: `"mysql://user:pass@host:3306/dbname"` (`C_ORM_MYSQL=DYNAMIC|LINKED`)
- Generic ODBC 3.52: `"odbc://DSN=SCIENTIFIC_DSN;UID=user;PWD=pass"`
- IBM Db2 CLI (`z/OS` & LUW): `"db2://DATABASE=CORE;HOSTNAME=zos.corp;PORT=50000;UID=user;PWD=pass"`

### 8.2 Fortran 2018/2023 Strided Scientific Slices & 2003 OOP `BIND(C)` CRUD

```fortran
program orm_modern_demo
  use, intrinsic :: iso_c_binding
  use fortran_orm
  implicit none (type, external)

  type, bind(c) :: particle_t
    integer(c_int32_t) :: id
    integer(c_int32_t) :: pad
    real(c_double)     :: mass
    character(kind=c_char) :: symbol(8)
  end type particle_t

  type(orm_db_t) :: db
  type(orm_schema_t) :: schema
  type(particle_t), target :: p_in, p_out
  real(real64), dimension(6, 2) :: mesh, out_mesh
  integer(int32) :: rc, nrows

  ! 1. Open SQLite :memory: & persist odd-row strided slice via CFI_cdesc_t
  rc = corm_f2023_open(db, ":memory:")
  rc = corm_f2023_exec(db, "CREATE TABLE mesh(x REAL, y REAL)")
  mesh(:, 1) = [1d0, 2d0, 3d0, 4d0, 5d0, 6d0]
  mesh(:, 2) = [10d0, 20d0, 30d0, 40d0, 50d0, 60d0]
  rc = corm_f2018_insert_any_rank(db, "INSERT INTO mesh VALUES(?,?)", mesh(1:6:2, :))
  rc = corm_f2018_query_any_rank(db, "SELECT x, y FROM mesh", out_mesh(1:3, :), nrows)

  ! 2. Runtime BIND(C) derived-type CRUD (insert, upsert, find_i32, optimistic update, delete)
  rc = schema%create("particles", 24_c_int32_t)
  rc = schema%add_col("id", FORTRAN_ORM_COL_INT32, 0_c_int32_t, 0_c_int32_t, .true., .false.)
  rc = schema%add_col("mass", FORTRAN_ORM_COL_FLOAT64, 8_c_int32_t, 0_c_int32_t, .false., .false.)
  rc = schema%add_col("symbol", FORTRAN_ORM_COL_CHAR_FIXED, 16_c_int32_t, 8_c_int32_t, .false., .false.)
  rc = schema%create_table(db)

  p_in = particle_t(1_c_int32_t, 0_c_int32_t, 938.272_c_double, ["P","R","O","T","O","N"," "," "])
  rc = schema%insert_ptr(db, c_loc(p_in))
  rc = schema%find_i32_ptr(db, 1_c_int32_t, c_loc(p_out))
  ! RAII FINAL destructors clean up schema & db automatically on scope exit
end program orm_modern_demo
```

### 8.3 Enterprise & Mainframe Extensions in `fortran-orm`
- **Connection Pooling, Sharding & Savepoints**: `orm_pool_t`, `orm_shard_router_t`, `orm_tx_guard_t` (see [`fortran2003_pool_and_ast.f90`](fortran-orm/examples/fortran2003_pool_and_ast.f90), [`fortran2003_clinical_pharmacokinetics.f90`](fortran-orm/examples/fortran2003_clinical_pharmacokinetics.f90)).
- **5-Dialect Arena SQL AST & `-- UP` / `-- DOWN` Migrations**: `orm_ast_t`, `fortran_orm_mig_t`.
- **Exact 38-Digit Decimal, Mainframe EBCDIC, UTF-16 `GRAPHIC`, UUID v4 & OAuth2 Token Store**: `orm_decimal_t`, `orm_oauth2_store_t` (see [`fortran2023_mainframe_ebcdic_decimal.f90`](fortran-orm/examples/fortran2023_mainframe_ebcdic_decimal.f90), [`fortran2023_isotope_decay_ledger.f90`](fortran-orm/examples/fortran2023_isotope_decay_ledger.f90)).
- **High-Level F2023 Scientific Abstractions**: `orm_dataframe_f2023_t` and `orm_session_f2023_t` Unit-of-Work (see [`fortran2023_exoplanet_transit_dataframe.f90`](fortran-orm/examples/fortran2023_exoplanet_transit_dataframe.f90), [`fortran2023_carbon_flux_unit_of_work.f90`](fortran-orm/examples/fortran2023_carbon_flux_unit_of_work.f90)).

---

## 9. End-to-End Multi-Project & Multi-Era Recipes

### 9.1 Full-Stack Fortran 2023 Pipeline (`cdd-fortran` + `http` + `serde` + `orm`)

1. **Generate or surgically sync your domain UDT from OpenAPI / JSON Schema** via `cdd-fortran`:
   ```sh
   ./cdd-fortran/build/cdd-fortran sync \
     -s f2023 -t src/sensor_model.f90 -i schemas/sensor.schema.json --in-place
   ```
2. **Compose `fortran-abstract-http`, `fortran-serde`, and `fortran-orm` at runtime with zero-copy borrowing**:

```fortran
program fortran_ecosystem_pipeline
  use, intrinsic :: iso_c_binding
  use, intrinsic :: iso_fortran_env, only: int32
  use fortran_abstract_http
  use fortran_serde
  use fortran_orm
  implicit none (type, external)

  type(fah_client) :: http_cli
  type(fah_response) :: http_res, audit_res
  type(fah_error) :: herr
  type(fserde_json) :: jdoc, jschema
  type(fserde_struct_meta) :: smeta
  type(fserde_sql_session) :: borrowed_sql
  type(orm_db_t) :: orm_db
  type(fserde2018_kv_row_t), dimension(:), allocatable :: hydrated_rows
  character(len=:), pointer :: body_view
  character(len=:), allocatable :: canonical_audit
  integer(int32) :: rc, n_rows

  ! 1. Fetch upstream JSON payload via fortran-abstract-http (zero-copy F2023 view)
  herr = fah03_global_init()
  herr = http_cli%open()
  herr = fah23_get(http_cli, 'http://127.0.0.1:8080/api/v1/sensors', http_res)
  if (.not. herr%is_ok()) error stop 1
  herr = fah23_response_strpointer(http_res, body_view)

  ! 2. Parse & validate against OpenAPI 3.2 / Draft 2020-12 Schema via fortran-serde
  rc = jdoc%parse(body_view)
  rc = jschema%parse('{"type":"object","required":["id","status","metric"]}')
  rc = fserde2023_schema_validate(jschema, jdoc)
  if (rc /= fortran_serde_ok) error stop 2

  ! 3. Open live fortran-orm database and borrow its handle zero-copy inside fortran-serde
  rc = corm_f2023_open(orm_db, ":memory:")
  rc = orm_db%tx_begin()
  rc = fserde2018_kv_row_meta_init('sensors', smeta)
  rc = borrowed_sql%borrow_orm_db(orm_db%ptr)
  rc = borrowed_sql%exec_ddl(smeta)
  rc = borrowed_sql%exec("INSERT INTO sensors(id, status, metric) VALUES (1, 1, 23.75)")

  ! 4. Single-call C-side CFI_allocate hydration of ALLOCATABLE struct array
  rc = fserde2018_hydrate_kv_rows_sql(borrowed_sql, "SELECT * FROM sensors", &
      smeta, hydrated_rows, n_rows)
  rc = orm_db%tx_commit()

  ! 5. Emit RFC 8785 Canonical JCS audit payload and POST via fortran-abstract-http
  rc = fserde2023_canonical_jcs(jdoc, canonical_audit)
  herr = fah23_post(http_cli, 'http://127.0.0.1:8080/api/v1/audit', &
      'application/json', canonical_audit, audit_res)

  rc = orm_db%close()
  herr = fah03_global_cleanup()
end program fortran_ecosystem_pipeline
```

### 9.2 Historical Fixed-Form Decks (`1957 FORTRAN I` through `1978 FORTRAN 77`)

Every FFI library provides authentic, strict 72-column fixed-form APIs matching each historical era:

#### 1957 IBM 704 `FORTRAN (I)` — 3-Way Arithmetic `IF` & Unpacked `A1` ASCII Arrays
```fortran
C     1957 FORTRAN (I): NO SUBROUTINE/CALL, IMPLICIT I-N TYPING
      DIMENSION IURL(8), DDUM(2), JTXT(7), KEYX(1)
      DDUM(1) = 0.0
      DDUM(2) = 0.0
C     ':memory:' AS UNPACKED A1 ASCII CODES
      IURL(1) = 58
      IURL(2) = 109
      IURL(3) = 101
      IURL(4) = 109
      IURL(5) = 111
      IURL(6) = 114
      IURL(7) = 121
      IURL(8) = 58
C     1. fortran-orm: ICORMF RETURNS 0 ON SUCCESS -> MIDDLE BRANCH
      IDB = 0
      IF (ICORMF(1, IDB, 0, 0, DDUM, IURL, 8)) 900, 10, 900
C     2. fortran-serde: IS1JSN RETURNS POSITIVE 31-BIT HANDLE -> RIGHT BRANCH
   10 JTXT(1) = 123
      JTXT(2) = 34
      JTXT(3) = 120
      JTXT(4) = 34
      JTXT(5) = 58
      JTXT(6) = 57
      JTXT(7) = 125
      KEYX(1) = 120
      JHND = IS1JSN(1, 0, JTXT, 7, IDUM)
      IF (JHND) 900, 900, 20
   20 IRES = IS1JSN(3, JHND, KEYX, 1, IVAL)
      IRES = IS1JSN(4, JHND, JTXT, 7, IDUM)
      IF (ICORMF(3, IDB, 0, 0, DDUM, IURL, 0)) 900, 30, 900
   30 STOP
  900 STOP 1
      END
```

#### 1978 ANSI `FORTRAN 77` — Native `CHARACTER*(*)` & `INCLUDE` Constants
```fortran
      PROGRAM DEMO77
      IMPLICIT NONE
      INCLUDE 'fortran_orm_f77.inc'
      INCLUDE 'fortran_serde_f77.inc'
      INCLUDE 'fah77.inc'
      INTEGER IDB, IST, IERR, IHND, IVAL, LOUT, ICLI, ISTS, NLEN
      DOUBLE PRECISION DVAL
      LOGICAL LROW, LVAL
      CHARACTER*256 OUTB, SOUT

C     1. HTTP GET via fortran-abstract-http
      CALL FH7INI(IERR)
      CALL FH7CLC(0, 1, ICLI, IERR)
      CALL FHSGET(ICLI, 'http://example.com/', OUTB, ISTS, NLEN, IERR)
      CALL FH7CLF(ICLI, IERR)
      CALL FH7CLN(IERR)

C     2. Parse JSON via fortran-serde
      CALL FS77IN(IERR)
      CALL FS77JP(0, '{"station":"AKL","temp":21.5}', IHND, IERR)
      CALL FS77JG(IHND, 'station', 4, IVAL, DVAL, LVAL, SOUT, LOUT,
     1 IERR)
      CALL FS77FR(IHND, IERR)
      CALL FS77CL(IERR)

C     3. Persist via fortran-orm
      CALL F7OPEN(':memory:', IDB, IERR)
      CALL F7EXEC(IDB, 'CREATE TABLE T(V INT)', IERR)
      CALL F7EXEC(IDB, 'INSERT INTO T VALUES(77)', IERR)
      CALL F7PREP(IDB, 'SELECT V FROM T', IST, IERR)
      CALL F7STEP(IST, LROW, IERR)
      CALL F7COLI(IST, 1, IVAL, IERR)
      CALL F7FINL(IST, IERR)
      CALL F7CLOS(IDB, IERR)
      END
```

### 9.3 Modular Free-Form `Fortran 90` & `Fortran 95` (`PURE` / `ELEMENTAL` / `FORALL`)

```fortran
program f95_elemental_demo
  use fortran_serde_f95
  use fah_f95_mod
  implicit none

  type(fserde95_enum_table_t) :: tbl
  integer, dimension(2, 2) :: grid_codes
  character(len=fserde95_wire_len), dimension(2, 2) :: grid_wires
  logical :: http_ok(3)
  integer :: rc

  ! PURE + ELEMENTAL 2D enum <-> string array mapping (Fortran 95)
  call fserde95_pure_enum_add(tbl, 1, 'idle', rc)
  call fserde95_pure_enum_add(tbl, 2, 'active', rc)
  grid_codes = reshape((/ 1, 2, 2, 1 /), (/ 2, 2 /))
  grid_wires = fserde95_pure_enum_to_str(tbl, grid_codes)

  ! ELEMENTAL HTTP status predicate across array of response codes
  http_ok = fah95_status_is_2xx((/ 200, 204, 503 /))
end program f95_elemental_demo
```

### 9.4 ISO C89 Host & `fortran-rest-framework` Zero-Copy Interop

When embedding Fortran handlers inside a C89 server (`fortran-rest-framework` / `c-rest-framework`) or writing C89 host glue with strict `NO_DISCARD` error discipline:

```c
#include "fortran_serde_ffi.h"

fortran_serde_error_t c89_host_pipeline(void) {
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

  /* Always preserve primary error while never discarding cleanup status */
  rel_rc = (hj > 0) ? fortran_serde_json_free(hj) : FORTRAN_SERDE_OK;
  return fortran_serde_error_keep(rc, rel_rc);
}
```

In Fortran 2003–2023 handlers called by `fortran-rest-framework`, wrap incoming `JSON_Value *` via `jreq%borrow_raw(req_json_ptr)` (zero-copy, `OW = 0`), build the response DOM `jresp`, and hand ownership back via `jresp%detach_raw(resp_json_ptr)` (retiring the handle slot without freeing the `JSON_Value *`).

---

## 10. Quality Gates, FFI Zero-Drift Checks & Pre-Commit Matrix

Install and run the monorepo-wide PyPI `pre-commit` hooks (covering monorepo hygiene, Build, Lint, and Test across all four subprojects):

```sh
pip install pre-commit
pre-commit install
pre-commit run --all-files
```

On normal commits, per-subproject `build-*`, `lint-*`, and `test-*` hooks trigger automatically only for subprojects with modified files, while monorepo hygiene, lint, and runner tests always execute. You can also run quality checks inside each subproject directory before committing:

| Verification Goal | `cdd-fortran` | `fortran-serde` | `fortran-abstract-http` | `fortran-orm` |
| :--- | :--- | :--- | :--- | :--- |
| **Auto-format** | `python3 scripts/format_code.py` | `make fmt` | `make fmt` | `clang-format -i include/*.h src/*.h src/*.c tests/c/*.c tests/c/*.h` |
| **Format Check** | `python3 scripts/format_code.py --check` | `make fmt-check` | `make fmt-check` | `clang-format --dry-run --Werror ...` |
| **FFI Zero-Drift Check** | N/A (self-hosted Fortran) | `bash scripts/generate_bindings.sh --check` | `sh scripts/regen-ffi.sh && git diff --exit-code generated/` | `bash scripts/generate_bindings.sh --check` |
| **12-Era Dialect & Panic Lint** | `pre-commit run --all-files` | `make lint` | `make lint` | `cppcheck ...` + `check_enum_returns_clang.py` + `check_fortran_era_compliance.py` |
| **100% Doc Coverage** | `cmake --build build --target docs` | `make doc-check` | `make doc-check` | `python3 scripts/generate_undercovered.py --doc` |
| **Sanitizers / Bounds** | `-DENABLE_BOUNDS_CHECK=ON` | `-DFORTRAN_SERDE_ENABLE_ASAN=ON` | `-DFAH_USE_ASAN=ON` | `-DFORTRAN_ORM_ENABLE_ASAN=ON` |
| **100% Test Coverage** | `cmake --build build-cov --target coverage` | `make coverage` | `make coverage` | `generate_undercovered.py --check --cov-dir build-cov` |
| **Full Gate Pipeline** | `pre-commit run --all-files` + `docs` + `coverage` | `make check-all` | `make check-all` | `pre-commit run --all-files` + CTest + `gcovr` + ASan |

---

## 11. Troubleshooting

| Symptom / Error Code | Affected Subproject(s) | Root Cause | Resolution |
| :--- | :--- | :--- | :--- |
| `cdd-c binary not found` during binding regen | `fortran-orm`, `fortran-serde`, `fortran-abstract-http` | Monorepo subdirectory shifts `../cdd-c` to `../../cdd-c` | Export `FORTRAN_ORM_CDD_C_BIN`, `FORTRAN_SERDE_CDD_C_BIN`, or `CDD_C_BIN` (or pass `C_ABSTRACT_HTTP_DIR`) |
| `FetchContent` tries to access network offline | `fortran-orm`, `fortran-serde`, `fortran-abstract-http` | Local sibling repos are two directories up (`../../`) | Pass `-DFORTRAN_ORM_C_ORM_DIR=...`, `-DFORTRAN_SERDE_CDD_C_DIR=...`, `-DFORTRAN_SERDE_C_ORM_DIR=...`, or `-DC_ABSTRACT_HTTP_SOURCE_DIR=...` |
| Older `gfortran` lacks intrinsic `F_C_STRING` or `-std=f2023` | All 4 subprojects | Compiler predates GCC 14 Fortran 2023 support | Handled automatically: CMake probes `-std=f2023` (falling back to `-std=f2018`) and `fortran-abstract-http` swaps in `cmake/fah_f2023_fcstr_polyfill.f90` |
| Stack overflow in deep recursive CST/JSON tests on macOS or Windows | `cdd-fortran` | Default OS thread stack limit is too small for large fixed buffers | `CMakeLists.txt` and `fpm.toml` pass `-Wl,-stack_size,0x4000000` (macOS) / `-Wl,--stack,67108864` (Windows); on Linux run `ulimit -s unlimited` |
| Mixed AppleClang (C) + Homebrew GFortran coverage linking error | `fortran-serde` | Different compiler runtimes (`libclang_rt.profile_osx.a` vs `libgcov.a`) | Use `fortran-serde`'s CMake target-scoped `fortran_serde_instrumentation` (links both runtimes automatically) or `bash scripts/run_coverage.sh` |
| `FORTRAN_ORM_ERROR_INVALID_INDEX (35)` or off-by-one column/param error | `fortran-orm`, `fortran-serde` | Passed 0-based C index instead of 1-based Fortran index (or vice versa in RFC 6901 JSON Pointer) | Use **1-based** indices for all Fortran SQL parameter, column, row, and shard arguments; use **0-based** array indices in RFC 6901 JSON Pointer strings (`/items/0`) |
| `FORTRAN_SERDE_ERROR_STALE_HANDLE (29)` / `FAH_ERR_STALE_HANDLE (-2003)` | `fortran-serde`, `fortran-abstract-http` | Handle reused after free/close or double-freed | Inspect `rc` after constructors; never reuse a handle after release or `FINAL` destruction |
| `FORTRAN_SERDE_ERROR_OWNERSHIP_VIOLATION (35)` | `fortran-serde` | Called `detach_raw` on a borrowed (`OW = 0`) handle | Only detach handles created as owned roots (`parse`, `to_json_val`); release borrowed handles normally |
| `FORTRAN_SERDE_ERROR_TRUNCATION (26)` / `FORTRAN_ORM_ERROR_TRUNCATION (26)` / `FAH_ERR_BUF_TOO_SMALL (-2005)` | `fortran-serde`, `fortran-orm`, `fortran-abstract-http` | Fixed-length Fortran `CHARACTER` output buffer is smaller than serialized output | Inspect `out_len` for the exact required byte length, allocate/enlarge the buffer, and retry (or use deferred `CHARACTER(LEN=:), ALLOCATABLE` wrappers in F2003+) |
| `f2c` / GCC <= 7 `CHARACTER*(*)` length mismatch crash | `fortran-abstract-http`, `fortran-serde` | Legacy compiler passes 32-bit `int` hidden lengths instead of `size_t` | Configure with `-DFAH_LEGACY_INT_CHARLEN=ON` (or `-DFORTRAN_SERDE_LEGACY_INT_CHARLEN=ON`) |
| `libclang` `__CLANG_STDINT_H` `include_next` collision in AST scripts | `fortran-orm`, `fortran-serde` | System `clang` resource include path mismatch on Python 3.14+ / macOS | Resolved automatically inside `scripts/header_to_cdd_ir.py` and `scripts/check_enum_returns_clang.py`; ensure `libclang` Python package matches installed Clang |
| `FORTRAN_SERDE_ERROR_HANDLE_TABLE_FULL (31)` / `FAH_ERR_HANDLE_TABLE_FULL (-2004)` / `FORTRAN_ORM_ERROR_HANDLE_TABLE_FULL (33)` | `fortran-serde`, `fortran-abstract-http`, `fortran-orm` | Legacy handle registry slots exhausted (`256` / `4096` / `64`) | Free completed handles promptly or call the era cleanup/reset routine (`FS77CL` / `FH7CLN` / `fortran_serde_handles_reset_all`) |
