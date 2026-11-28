# `fortran-serde` — System Architecture & Internal Design

`fortran-serde` is a universal, zero-panic serialization, deserialization, runtime reflection, OpenAPI/JSON Schema validation, and 5-dialect relational SQL hydration library built on a **strict ISO C89 (`-std=c89 -pedantic`) core** (`libfortran_serde`) and **five zero-overhead Fortran ABI tiers** spanning **66 years of standards**—from **1957 IBM 704 FORTRAN (I)** through **ISO/IEC 1539-1:2023 (Fortran 2023)**.

---

## Table of Contents

1. [Architectural Goals & Non-Negotiable Invariants](#1-architectural-goals--non-negotiable-invariants)
2. [Layered System Topology](#2-layered-system-topology)
3. [Five-Tier Multi-Era Fortran ABI Architecture](#3-five-tier-multi-era-fortran-abi-architecture)
4. [31-Bit Signed-Positive Generational Handle Registry](#4-31-bit-signed-positive-generational-handle-registry)
5. [Dual Offset + Slot/SOA Reflection & Four-Pillar Engine](#5-dual-offset--slotsoa-reflection--four-pillar-engine)
6. [Reproducible `cdd-c` ISO_C_BINDING Code Generation](#6-reproducible-cdd-c-iso_c_binding-code-generation)
7. [Zero-Copy Request & ORM Lifecycle (`fortran-rest-framework` + `fortran-orm`)](#7-zero-copy-request--orm-lifecycle-fortran-rest-framework--fortran-orm)
8. [Unified Error Model & Deterministic OOM Fault-Injection Seam](#8-unified-error-model--deterministic-oom-fault-injection-seam)
9. [Source Tree & Module Map](#9-source-tree--module-map)
10. [Quality, Lint & Coverage Verification Gates](#10-quality-lint--coverage-verification-gates)

---

## 1. Architectural Goals & Non-Negotiable Invariants

| Invariant | Enforcement Mechanism |
| :--- | :--- |
| **Strict ISO C89 Core** | Compiled with `-std=c90 -pedantic -Wall -Wextra -Werror -Wdeclaration-after-statement -Wmissing-prototypes -Wstrict-prototypes -Wold-style-definition -Wwrite-strings -Wcast-qual` and audited with `cppcheck --std=c89 --error-exitcode=1`. |
| **All 12 FORTRAN / Fortran Standards (`1957–2023`)** | Dedicated per-era SDK libraries (`fortran_serde_f57` .. `fortran_serde_f2023` + umbrella `fortran-serde`) compiled with isolated `.mod`/`.smod` directories and verified by `scripts/check_fortran_era_compliance.py`. |
| **Single Canonical Error Enum (`fortran_serde_error_t`)** | Every public (`FORTRAN_SERDE_EXPORT`) and internal (`static`) C89 function carries `FORTRAN_SERDE_NO_DISCARD` and returns `fortran_serde_error_t`. Enforced by `libclang` AST inspection (`scripts/check_enum_returns_clang.py`) with zero `(void)` return discards. |
| **Zero Panics / Terminations** | Library sources contain zero `STOP`, `ERROR STOP`, `PAUSE`, `CALL ABORT`, `CALL EXIT`, `assert()`, `abort()`, `exit()`, or `_Exit()` calls (`scripts/check_no_panics.py`). |
| **100.0% Documentation Coverage** | Enforced across every file, module/submodule, struct/derived-type/`STRUCTURE`/`ENUM` & field, function/subroutine/`INTERFACE`, parameter, and return value via `doxygen Doxyfile` (`WARN_AS_ERROR=YES`), `scripts/check_fortran_docs.py`, and `scripts/generate_undercovered.py --doc`. |
| **100.0% Function, Line & Branch Test Coverage** | Enforced across all 20 ISO C89 translation units (`604/604` functions, `100.0%` lines, `100.0%` branches via `gcovr`) and all 12 Fortran eras, paired with AddressSanitizer + UndefinedBehaviorSanitizer and step-countdown OOM sweeps. |

---

## 2. Layered System Topology

`fortran-serde` sits directly atop [`cdd-c`](https://github.com/SamuelMarks/cdd-c) (RFC 8259 JSON DOM, streaming push parser, Pointer/JSONPath/Patch/JCS/Schema, `CddSerdeCaseRule`, and Fortran `ISO_C_BINDING` generator) and [`c-orm`](https://github.com/SamuelMarks/c-orm) / [`fortran-orm`](https://github.com/SamuelMarks/fortran-orm) (5-dialect SQL AST, DDL/projection parsers, and database driver vtables), exposing a uniform serialization and relational hydration surface to downstream frameworks such as [`fortran-rest-framework`](https://github.com/SamuelMarks/fortran-rest-framework).

```mermaid
flowchart TD
    subgraph Downstream["Downstream Applications & Frameworks"]
        FRF["fortran-rest-framework\n(HTTP DTOs, Query/Form Binding, OpenAPI 3.2)"]
        HPC["Scientific, Mainframe & HPC Simulations\n(1957 IBM 704 Decks through Modern Fortran 2023)"]
    end

    subgraph FortranSDK["12 Idiomatic Fortran Standard SDK Layers (fortran/)"]
        T1["Tier 1: Fixed-72 Pre-CHAR\nFORTRAN I (1957) · II (1958) · III (1960)\nFORTRAN IV (1962) · FORTRAN 66"]
        T2["Tier 2: Fixed-72 CHARACTER*(*)\nFORTRAN 77 (ANSI X3.9-1978)\n+ DEC STRUCTURE / RECORD"]
        T3["Tier 3: Free-Form Pre-BIND(C)\nFortran 90 · Fortran 95\n(MODULE Generics, PURE/ELEMENTAL, FORALL)"]
        T4["Tier 4: ISO_C_BINDING & OOP\nFortran 2003 · Fortran 2008\n(CLASS + FINAL RAII, CONTIGUOUS SUBMODULE)"]
        T5["Tier 5: TS 29113 CFI_cdesc_t\nFortran 2018 · Fortran 2023 + Umbrella\n(DIMENSION(..), CFI_allocate, F_C_STRING, ENUMERATION TYPE)"]
    end

    subgraph C89Facade["Strict ISO C89 Facade & Bridges (include/ & src/)"]
        BRG["Multi-Era ABI Bridges\n(IFSRDF / FSR* / FS7* / fserde_f90_* / BIND(C) / CFI)"]
        HND["31-Bit Signed-Positive Handle Registry\n(9-Bit Generation + 5-Bit Tag + Ownership Bit)"]
        ALC["Unified OOM-Injectable Allocator\n(fortran_serde_alloc + Fault Countdown)"]
        P1["Pillar 1: JSON Engine\n(Parse, Push, NDJSON, DOM, Pointer, Path, Patch, JCS, Schema, Tensors)"]
        P2["Pillar 2: Struct / Class / Record Serde\n(Byte-Offset BIND(C) + Slot/SOA, Form-Urlencoded, Abstract Struct)"]
        P3["Pillar 3: Enum <-> String Engine\n(10 Case Rules, Aliases, CI, @serde(other), Vector Codecs)"]
        P4["Pillar 4: 5-Dialect SQL Serde\n(SQLite, PostgreSQL, MySQL, Db2, ODBC — Pure AST & Live Execution)"]
    end

    subgraph Foundations["Upstream ISO C89 Foundations"]
        CDDC["cdd-c\n(c_cdd/json_dom.h, reflect.h, cdd_serde.h, cdd-c bind)"]
        CORM["c-orm & fortran-orm\n(c_orm_api.h, c_orm_sql.h, query_projection.h, hydrate_router.h)"]
    end

    FRF --> T5
    FRF --> T4
    HPC --> T1
    HPC --> T2
    HPC --> T3
    HPC --> T4
    HPC --> T5

    T1 --> BRG
    T2 --> BRG
    T3 --> BRG
    T4 --> BRG
    T5 --> BRG

    BRG --> HND
    BRG --> P1
    BRG --> P2
    BRG --> P3
    BRG --> P4

    HND --> ALC
    P1 --> CDDC
    P2 --> CDDC
    P3 --> CDDC
    P4 --> CORM
    P4 --> P2
    P2 --> P3
    CDDC --> ALC
    CORM --> ALC
```

---

## 3. Five-Tier Multi-Era Fortran ABI Architecture

Because Fortran calling conventions evolved dramatically across 66 years—from punch-card pass-by-reference `INTEGER` words without `SUBROUTINE` statements (`1957 FORTRAN I`), to hidden trailing character-length parameters (`1978 FORTRAN 77`), to `ISO_C_BINDING` (`Fortran 2003`) and TS 29113 `CFI_cdesc_t` descriptors (`Fortran 2018/2023`)—`fortran-serde` exposes five purpose-built C89 ABI tiers:

| Tier | Standards Covered | C89 Bridge TU | Symbol Mangling & Calling Convention | String & Aggregate Idiom |
| :-: | :--- | :--- | :--- | :--- |
| **Tier 1** | `FORTRAN (I)`, `II`, `III`, `IV`, `66` | `src/fortran_serde_legacy.c` | 6-char `IFSRDF`, `IFSRDB`, and `FSR*` exported simultaneously as `name_`, `name`, and `NAME` (zero underscores in Fortran source). | Unpacked `A1` ASCII `INTEGER` arrays (`0..255`) and endian-neutral packed 4-char `A4` Hollerith words; `EQUIVALENCE` & `COMMON` slot/SOA bindings. |
| **Tier 2** | `FORTRAN 77` (+ DEC `STRUCTURE`) | `src/fortran_serde_f77_bridge.c` | 6-char `FS7*` (`name_`, `name`, `NAME`) with trailing `fortran_charlen_t` (`size_t` on GFortran >= 8 / Flang; `int` under `FORTRAN_SERDE_LEGACY_INT_CHARLEN`). | Native `CHARACTER*(*)` blank-trimmed/blank-padded buffers; `COMMON` SOA + `FS7OFF` byte-offset reflection for DEC `STRUCTURE` / `RECORD`. |
| **Tier 3** | `Fortran 90`, `Fortran 95` | `src/fortran_serde_f77_bridge.c` | 31-char `fserde_f90_*` (`name_`, `name`, `NAME`) called through explicit `MODULE` `INTERFACE` blocks. | Encapsulated handle `TYPE`s, overloaded generic `INTERFACE`s, default component initialization (`= 0`), `PURE`/`ELEMENTAL` array enum tables, and `FORALL`. |
| **Tier 4** | `Fortran 2003`, `Fortran 2008` | `generated/fortran_serde_c.f90` | Direct `BIND(C, NAME="fortran_serde_*")` generated by `cdd-c` without name-mangling ambiguity. | OOP `CLASS` wrappers with `FINAL` RAII destructors, `CHARACTER(LEN=:), ALLOCATABLE`, `TYPE, BIND(C)` `C_LOC` offsets, and `CONTIGUOUS` `SUBMODULE` submatrices. |
| **Tier 5** | `Fortran 2018`, `Fortran 2023` | `src/fortran_serde_cfi.c` & `fortran_serde_cfi_c89.c` | TS 29113 `<ISO_Fortran_binding.h>` (`CFI_cdesc_t *` + `CFI_allocate`) verified byte-for-byte against `fortran_serde_cfi_cdesc_t`. | Direct `CHARACTER(KIND=C_CHAR, LEN=*)`, non-contiguous strided `DIMENSION(..)` slices (`A(1:N:2, :)`), C-allocated `ALLOCATABLE` arrays, `F_C_STRING`, zero-copy `C_F_POINTER` string views, and `ENUMERATION TYPE`. |

---

## 4. 31-Bit Signed-Positive Generational Handle Registry

Pre-2003 Fortran (`FORTRAN I` through `Fortran 95`) has neither `TYPE(C_PTR)` nor unsigned integers, and **1957 IBM 704 FORTRAN (I)** branches exclusively via 3-way arithmetic `IF (EXPR) neg_label, zero_label, pos_label`.

`src/fortran_serde_handles.c` maps every heap resource (`JSON_VAL`, `PUSH_PARSER`, `STRUCT_META`, `RECORD_BINDING`, `ENUM_META`, `ABSTRACT_STRUCT`, `ABSTRACT_ARRAY`, `SQL_BATCH_BIND`, `HYDRATE_ROUTER`, etc.) into a **positive 31-bit signed `INTEGER*4`** (`1 .. 2,147,483,647`):

```text
 31   30   29          21 20       16 15                0
+---+----+---------------+-----------+-------------------+
| 0 | OW |  9-bit Gen    | 5-bit Tag | 16-bit 1-Based ID |
+---+----+---------------+-----------+-------------------+
  ^   ^         ^              ^               ^
  |   |         |              |               +-- Slot index (1..FORTRAN_SERDE_HANDLE_CAP)
  |   |         |              +------------------ Resource tag (1..13, checked on resolve)
  |   |         +--------------------------------- Generation counter (1..511, wraps 511 -> 1)
  |   +------------------------------------------- Ownership bit (1 = owned root, 0 = borrowed view)
  +----------------------------------------------- Sign bit ALWAYS 0 => handle > 0 in signed INT32!
```

### Handle State Machine

```mermaid
stateDiagram-v2
    [*] --> FreeSlot : "Slot initialized (gen = 0)"
    FreeSlot --> OwnedActive : "register(owns_ptr = 1)\ngen = next_gen(1..511)"
    FreeSlot --> BorrowedView : "register_const / borrow_raw\n(owns_ptr = 0)"

    OwnedActive --> OwnedActive : "resolve(expected_tag)\nTag & Gen match -> OK"
    BorrowedView --> BorrowedView : "resolve(expected_tag)\nTag & Gen match -> OK"

    BorrowedView --> BorrowedView : "detach_raw()\nRejected -> ERROR_OWNERSHIP_VIOLATION"
    OwnedActive --> DetachedSlot : "detach_raw()\nReturns raw ptr without dtor\nAdvances gen"

    OwnedActive --> ReleasedSlot : "release() / reset_all() / FINAL\nInvokes dtor(ptr) & advances gen"
    BorrowedView --> ReleasedSlot : "release() / reset_all() / FINAL\nSkips dtor & advances gen"

    DetachedSlot --> FreeSlot : "Slot available for reuse"
    ReleasedSlot --> FreeSlot : "Slot available for reuse"

    ReleasedSlot --> StaleError : "Use old handle\nGen mismatch -> ERROR_STALE_HANDLE"
```

---

## 5. Dual Offset + Slot/SOA Reflection & Four-Pillar Engine

A single `STRUCT_META` reflection descriptor (`struct fs_struct_meta` in `src/fortran_serde_struct_internal.h`) drives **JSON serialization/deserialization**, **RFC 7396/6902 patching**, **`x-www-form-urlencoded` query/form codecs**, **Draft 2020-12 / OpenAPI 3.2 Schema generation**, and **5-dialect SQL DDL/DML & cursor hydration**.

```mermaid
classDiagram
    class fs_struct_meta {
        +char* name
        +char* prefix
        +char* suffix
        +char* tag_field
        +size_t byte_size
        +fortran_serde_case_rule_t rename_all
        +int32 rename_all_ser
        +int32 rename_all_de
        +int deny_unknown
        +size_t n_fields
        +fs_resolve_field_ptrs()
        +fs_find_field_by_wire()
    }

    class fs_field_meta {
        +char* name
        +char* ser_wire
        +char* de_wire
        +char** aliases
        +char* default_json
        +char* pattern
        +fortran_serde_field_kind_t kind
        +size_t byte_offset
        +size_t byte_size
        +int32 ref_handle
        +int enum_as_int
        +int32 fixed_count
        +int32 count_offset
        +fortran_serde_skip_if_t skip_if
        +int flatten
        +int is_nullable
        +int32 null_flag_offset
        +int is_pk
        +int is_unique
    }

    class fs_record_binding {
        +int32 hmeta
        +size_t n_slots
    }

    class fs_slot_entry {
        +void* data_ptr
        +size_t cap_or_len
        +size_t soa_elem_stride
        +int32* null_flag_ptr
        +int32* count_ptr
    }

    class fs_enum_meta {
        +char* name
        +fortran_serde_case_rule_t rename_all
        +int case_insensitive
        +int other_idx
        +EnumMembers variants
    }

    class fs_sql_params {
        +size_t count
        +size_t cap
        +fs_sql_param_item* items
    }

    fs_struct_meta "1" *-- "0..*" fs_field_meta : "contains fields"
    fs_record_binding "1" *-- "0..*" fs_slot_entry : "binds variables / SOA columns"
    fs_record_binding --> fs_struct_meta : "references hmeta"
    fs_field_meta --> fs_enum_meta : "FKIND_ENUM ref_handle"
    fs_field_meta --> fs_struct_meta : "FKIND_STRUCT ref_handle"
    fs_struct_meta ..> fs_sql_params : "emits dialect bind params"
```

### Two Unified Memory Addressing Modes (`fs_resolve_field_ptrs`)

1. **Offset-Based Addressing (`rec == NULL`, `base_ptr != NULL`)**:
   - Used by `Fortran 2003–2023` `TYPE, BIND(C)` structs/classes (with offsets computed portably via `fserde_byte_offset(C_LOC(proto), C_LOC(proto%field))`) and `FORTRAN 77` DEC `STRUCTURE` / `RECORD` layouts (`FS7OFF`).
   - Element `row_idx` of a contiguous AOS array resolves in $O(1)$ at `(char *)base_ptr + row_idx * elem_stride + field->byte_offset`, with companion `null_flag_offset` and `count_offset` resolved relative to the same element base.
2. **Slot & Structure-of-Arrays (SOA) Addressing (`rec != NULL`)**:
   - Used by `1957 FORTRAN (I)` `DIMENSION`+`EQUIVALENCE` blocks, `FORTRAN II–77` `COMMON` blocks, and `Fortran 90/95` non-`BIND(C)` arrays.
   - Each field binds its scalar address (`soa_elem_stride == 0`) or column-major array base (`ID(1)`, `SCORE(1)`, `NAME(1)`) with per-column byte stride (`4`, `8`, `LEN(NAME)`). Row `row_idx` resolves directly at `(char *)slot.data_ptr + row_idx * slot.soa_elem_stride` with zero intermediate transpose or struct copying!

---

## 6. Reproducible `cdd-c` ISO_C_BINDING Code Generation

Modern Fortran (`Fortran 2003–2023`) consumes `generated/fortran_serde_c.f90`, which is deterministically generated from `include/fortran_serde_ffi.h` using `cdd-c`:

```mermaid
flowchart LR
    HDR["include/fortran_serde_ffi.h\n(Umbrella C89 Public API)"]
    IRGEN["scripts/header_to_cdd_ir.py\n(libclang -std=c89 AST Extractor)"]
    JSONIR["ffi/fortran_serde_ffi.json\n(Normalized FFI Intermediate Representation)"]
    CDDBIND["cdd-c bind -l fortran,ir_json\n--generate-tests"]
    FMOD["generated/fortran_serde_c.f90\n(MODULE fortran_serde_c)"]
    FTST["generated/fortran_serde_c_test.f90\n(ABI Verification Suite)"]
    DRIFT["scripts/generate_bindings.sh --check\n(diff -ru Zero-Drift CI Gate)"]

    HDR --> IRGEN --> JSONIR --> CDDBIND
    CDDBIND --> FMOD
    CDDBIND --> FTST
    FMOD --> DRIFT
    FTST --> DRIFT
```

---

## 7. Zero-Copy Request & ORM Lifecycle (`fortran-rest-framework` + `fortran-orm`)

`fortran-serde` is designed so an HTTP request arriving in `fortran-rest-framework` can be validated against an OpenAPI 3.2 schema, deserialized into Fortran `TYPE, BIND(C)` DTOs, persisted or hydrated inside an active `fortran-orm` transaction, and returned as a `JSON_Value *` response with **zero redundant JSON re-parsing and zero extra DB connections**:

```mermaid
sequenceDiagram
    participant HTTP as "fortran-rest-framework"
    participant F23 as "fortran-serde (F2003-F2023)"
    participant CDD as "cdd-c (JSON_Value*)"
    participant ORM as "fortran-orm / c-orm"

    HTTP->>CDD: "Parse HTTP request body -> JSON_Value*"
    HTTP->>F23: "jreq%borrow_raw(raw_json_ptr)"
    F23->>CDD: "fserde2023_schema_validate(openapi_schema, jreq)"
    CDD-->>F23: "FORTRAN_SERDE_OK"
    F23->>F23: "fortran_serde_struct_from_json_val -> TYPE, BIND(C) DTO"

    HTTP->>F23: "sql_sess%borrow_orm_db(fortran_orm_db_ptr)"
    F23->>ORM: "fortran_serde_sql_unwrap_fortran_orm_db -> c_orm_db_t*"
    F23->>ORM: "fortran_serde_cfi_sql_insert_structs (Parameterized UPSERT)"
    F23->>ORM: "fortran_serde_cfi_hydrate_structs_alloc (SELECT -> CFI_allocate)"
    ORM-->>F23: "Allocated TYPE(dto_t)(:) array"

    F23->>CDD: "smeta%array_to_json -> JSON_Value* (JSONArray)"
    F23->>HTTP: "jresp%detach_raw(out_raw_json_ptr)"
    HTTP->>CDD: "Emit HTTP 200 application/json response"
```

---

## 8. Unified Error Model & Deterministic OOM Fault-Injection Seam

### Error Propagation Without `(void)` Discards

Every function in `include/` and `src/` returns `fortran_serde_error_t` (`0` = `FORTRAN_SERDE_OK`; `1..34` = domain-specific error codes). Cleanup paths use `fortran_serde_error_keep(primary_rc, cleanup_rc)` so the root-cause error is never masked by a subsequent destructor call AND destructor errors are never silently discarded.

### Coordinated Step-Countdown OOM Injector (`src/fortran_serde_alloc.c`)

`fortran_serde_alloc_init()` installs unified allocation hooks into:
1. `fortran-serde`'s own `malloc` / `calloc` / `realloc` / `strdup` helpers,
2. `cdd-c` via `cdd_json_set_allocation_functions`, and
3. `c-orm` via `c_orm_set_allocators` (`C_ORM_TEST_ALLOCATOR=1`).

Calling `fortran_serde_fault_inject_after(k)` causes the `k`-th allocation across **all three layers combined** to return `NULL`, allowing `tests/c/test_oom_fault_injection.c` and the per-pillar C89 test suites to deterministically sweep every single `k = 1..N` failure point under AddressSanitizer with **zero memory leaks and zero dangling handles**.

---

## 9. Source Tree & Module Map

```text
fortran-serde/
├── CMakeLists.txt                       # Root CMake (C89 + 12 Fortran probes, FetchContent, sanitizers/coverage)
├── Makefile                             # Developer & CI targets (build, lint, doc-check, test, coverage, check-all)
├── fpm.toml                             # Fortran Package Manager manifest
├── Doxyfile                             # Strict C89 Doxygen gate (WARN_AS_ERROR=YES, EXTRACT_STATIC=YES)
├── include/
│   ├── fortran_serde_export.h           # Symbol visibility, FORTRAN_SERDE_NO_DISCARD, C89 fixed-width PODs
│   ├── fortran_serde_error.h            # Canonical fortran_serde_error_t enum (0..34) & translators
│   ├── fortran_serde_alloc.h            # Unified allocator & step-countdown OOM fault injection
│   ├── fortran_serde_handles.h          # 31-bit signed-positive generational handle registry
│   ├── fortran_serde_strings.h          # CHARACTER blank-trim/pad, A1/A4 Hollerith & 10 case rules
│   ├── fortran_serde_cfi_c89.h          # Pure ISO C89 TS-29113 CFI_cdesc_t descriptor mirror
│   ├── fortran_serde_json.h             # Pillar 1: JSON parse/push/NDJSON/DOM/Pointer/Path/Patch/JCS/Schema/tensors
│   ├── fortran_serde_enum.h             # Pillar 3: Enum <-> Str metadata, case rules, aliases, @serde(other), vectors
│   ├── fortran_serde_struct.h           # Pillar 2: Offset & Slot/SOA struct reflection, JSON, Patch, Form, Schema
│   ├── fortran_serde_sql.h              # Pillar 4: 5-dialect SQL DDL/DML & live scalar/vector/matrix/struct hydration
│   ├── fortran_serde_ffi.h              # Umbrella FFI header + TS-29113 fortran_serde_cfi_* entry points
│   └── fortran/fortran_serde_f77.inc    # ANSI FORTRAN 77 PARAMETER constants
├── src/                                 # 20 strict ISO C89 translation units (100% fn/line/branch covered)
│   ├── CMakeLists.txt
│   ├── fortran_serde_{error,alloc,handles,strings,cfi_c89}.c
│   ├── fortran_serde_json_{parse,dom,rfc}.c
│   ├── fortran_serde_struct_{meta,json,patch_form}.c
│   ├── fortran_serde_enum.c
│   ├── fortran_serde_sql_{core,scalar,scalar_array,struct,struct_array}.c
│   └── fortran_serde_{legacy,f77_bridge,cfi}.c
├── generated/                           # Reproducible cdd-c ISO_C_BINDING module & ABI test
│   ├── fortran_serde_c.f90
│   ├── fortran_serde_c_test.f90
│   └── fpm.toml
├── fortran/                             # 12 standard-era Fortran SDKs + top-level umbrella module
│   ├── CMakeLists.txt
│   ├── fortran_serde.f90                # Umbrella MODULE fortran_serde
│   └── era/{f57,f58,f60,f62,f66,f77,f90,f95,f2003,f2008,f2018,f2023}/
├── tests/                               # 7 C89 greatest.h suites + cdd-c ABI test + 12 Fortran era suites
├── examples/                            # 6 runnable multi-era examples (1957 FORTRAN I .. Fortran 2023)
├── scripts/                             # AST, dialect, doc, FFI-regen, coverage & badge enforcement tools
└── docs/                                # Deep-dive reference guides
```

---

## 10. Quality, Lint & Coverage Verification Gates

```mermaid
flowchart LR
    FMT["clang-format --Werror\n(LLVM C89 Style)"]
    DOC["Doxygen + check_fortran_docs.py\n+ generate_undercovered.py --doc\n(100.0% Doc Coverage)"]
    ERA["check_fortran_era_compliance.py\n(72-Col & Keyword Gate:\nFORTRAN I .. Fortran 2023)"]
    AST["check_enum_returns_clang.py\n+ check_no_panics.py\n+ cppcheck --std=c89"]
    FFI["generate_bindings.sh --check\n(Zero cdd-c Binding Drift)"]
    COV["run_coverage.sh\n(26 CTest Suites + gcovr 100%/100%/100%\n+ ASan & UBSan)"]

    FMT --> DOC --> ERA --> AST --> FFI --> COV
```

Run the entire pipeline locally with a single command:

```sh
make check-all
```
