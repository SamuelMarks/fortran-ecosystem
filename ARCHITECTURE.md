# Architecture of `fortran-ecosystem`

This document presents the unified systems architecture of the **`fortran-ecosystem`** monorepo—a cohesive suite of four production-grade Fortran SDKs, code generators, and strict ISO C89 FFI bridges that bring **bidirectional JSON/OpenAPI schema codegen & trivia-preserving CST sync**, **universal 4-pillar JSON/Struct/Enum/SQL serialization**, **multi-protocol HTTP/1.1–3, OAuth 2.0, WebSocket, SSE & concurrency modalities**, and **6-backend relational ORM & column-major scientific array persistence** to **all 12 historical and ISO specifications of FORTRAN / Fortran (`1957 IBM 704 FORTRAN I` through `ISO/IEC 1539-1:2023 Fortran 2023`)**.

For an executive overview, compatibility matrix, and quickstart, see [README.md](README.md). For complete build/link flags, CLI reference, multi-era recipes, and troubleshooting, see [USAGE.md](USAGE.md).

---

## Table of Contents

1. [Architectural Vision & Shared Invariants](#1-architectural-vision--shared-invariants)
2. [Ecosystem Dependency DAG & Component Architecture Matrix](#2-ecosystem-dependency-dag--component-architecture-matrix)
3. [Subproject Architectures](#3-subproject-architectures)
   - [3.1 `cdd-fortran`: Pure Self-Hosted Fortran 2018/2023 UDT, Codec & CST Sync Engine](#31-cdd-fortran-pure-self-hosted-fortran-20182023-udt-codec--cst-sync-engine)
   - [3.2 `fortran-serde`: Universal 4-Pillar Serialization, Dual Reflection & 5-Dialect SQL Engine](#32-fortran-serde-universal-4-pillar-serialization-dual-reflection--5-dialect-sql-engine)
   - [3.3 `fortran-abstract-http`: Multi-Protocol HTTP/1.1–3, OAuth 2.0, WS, SSE & Concurrency Modalities](#33-fortran-abstract-http-multi-protocol-http113-oauth-20-ws-sse--concurrency-modalities)
   - [3.4 `fortran-orm`: 6-Backend Relational ORM, Column-Major Scientific Arrays & Runtime CRUD](#34-fortran-orm-6-backend-relational-orm-column-major-scientific-arrays--runtime-crud)
4. [Reproducible `cdd-c` FFI Generation vs. `cdd-fortran` Domain Sync](#4-reproducible-cdd-c-ffi-generation-vs-cdd-fortran-domain-sync)
5. [Cross-Project Interoperability & End-to-End Runtime Data Flow](#5-cross-project-interoperability--end-to-end-runtime-data-flow)
6. [66-Year Five-Tier Fortran ABI Architecture (`1957`–`2023`)](#6-66-year-five-tier-fortran-abi-architecture-19572023)
7. [Memory Safety, 31-Bit Generational Handles, Magic Structs & Unified Errors](#7-memory-safety-31-bit-generational-handles-magic-structs--unified-errors)
8. [Verification, Static Analysis & 100% Quality-Gate Pipeline](#8-verification-static-analysis--100-quality-gate-pipeline)
9. [Monorepo Structural Layout](#9-monorepo-structural-layout)

---

## 1. Architectural Vision & Shared Invariants

Scientific, numerical, aerospace, financial, and mainframe Fortran codebases span **66 years of active standards**—from 72-column punch-card `FORTRAN (I)` without `SUBROUTINE` statements to modern `Fortran 2023` OOP modules with TS 29113 `CFI_cdesc_t` assumed-rank descriptors and `F_C_STRING`. Rather than forcing legacy scientific solvers to rewrite numerical kernels or forcing modern Fortran services to maintain fragile ad-hoc C glue, `fortran-ecosystem` enforces **five non-negotiable architectural invariants** across all four subprojects:

1. **Complete 12-Standard Continuum (`1957`–`2023`)**: Every subproject builds, lints, and executes dedicated verification suites across **all 12 historical and ISO Fortran standards** (`FORTRAN I`, `FORTRAN II`, `FORTRAN III`, `FORTRAN IV`, `FORTRAN 66`, `FORTRAN 77`, `Fortran 90`, `Fortran 95`, `Fortran 2003`, `Fortran 2008`, `Fortran 2018`, `Fortran 2023`), isolating per-era `.mod`/`.smod` directories and auditing punch-card margins, identifier length limits (`6`/`31`/`63`), and era-specific syntax rules.
2. **Zero-Panic Strong Typing & Single Unified Error Enum**: Library code never invokes `STOP`, `ERROR STOP`, `PAUSE`, `CALL ABORT`, `CALL EXIT`, `assert()`, `abort()`, `exit()`, or `unwrap`-style error escapes. Every C89 function returns a single project-wide error enum annotated with `NO_DISCARD` (verified via `libclang` AST inspection with zero `(void)` discards), and every Fortran SDK procedure returns or outputs a typed error code or structured diagnostic envelope.
3. **Strict ISO C89 FFI Facades (`-std=c89`/`-std=c90 -pedantic -Werror`) + Strict Modern Fortran (`-Werror`)**: Every C FFI bridge compiles cleanly as strict ISO C89/C90—including pure-C89 mirrors of Fortran 2018 TS 29113 `CFI_cdesc_t` descriptors verified byte-for-byte against the host compiler's `<ISO_Fortran_binding.h>`—while all modern Fortran sources enforce `IMPLICIT NONE` (`IMPLICIT NONE (TYPE, EXTERNAL)` in F2018/2023), explicit `ONLY` imports, and `-Werror`.
4. **Deterministic Code Generation & Zero-Drift Verification**: Modern `Fortran 2003–2023` `ISO_C_BINDING` modules and ABI size-parity tests in `fortran-orm`, `fortran-serde`, and `fortran-abstract-http` are reproducibly emitted via `cdd-c` (`cdd-c bind -l fortran`) and enforced byte-for-byte in CI, while `cdd-fortran` operates purely in self-hosted Fortran to generate and surgically synchronize domain UDTs and zero-dependency JSON codecs.
5. **100.0% Documentation & 100.0% Function/Line/Branch Test Coverage**: Enforced continuously across C89 (`Doxygen WARN_AS_ERROR=YES`, `gcovr`, coordinated countdown OOM fault injection, ASan + UBSan), Fortran (`doc_coverage_audit`, `check_fortran_docs.py`, `fah_doc_check.py`, `lcov`/`gcovr`, `-fcheck=all`), and Python helper tooling (`ruff`, `py_compile`, unit tests).

---

## 2. Ecosystem Dependency DAG & Component Architecture Matrix

The monorepo cleanly partitions **self-hosted compile-time/design-time UDT & codec synthesis** (`cdd-fortran`), **universal 4-pillar serialization & SQL hydration** (`fortran-serde`), **multi-protocol HTTP/WS/SSE networking & concurrency** (`fortran-abstract-http`), and **6-backend relational ORM & scientific array persistence** (`fortran-orm`). All three FFI subprojects automatically resolve local sibling checkouts of upstream C89 engines when present and fall back cleanly to CMake `FetchContent`.

```mermaid
flowchart TB
    subgraph DESIGN["Design-Time & Pure Self-Hosted Fortran Layer"]
        CDD_F["cdd-fortran\n(Pure Fortran 2018/2023 SDK + CLI)\njson2fortran | fortran2json | gen-codec | sync\nZero external C dependencies"]
    end

    subgraph UPSTREAM["Upstream ISO C89 Core Engines (Local Checkout or FetchContent)"]
        CDD_C["cdd-c (Target: c_cdd)\njson_dom.h, reflect.h, cdd_serde.h\n+ cdd-c bind -l fortran CLI"]
        C_HTTP["c-abstract-http\nHTTP/1.1-3, OAuth2 (9 flows), WS, SSE\nEventLoop, Threads, Coros, Actors, IPC"]
        C_ORM["c-orm\nSQLite, Postgres, MySQL, Db2, ODBC, Mock\nArena AST, Pool, TX, Migrations, Decimal/EBCDIC"]
    end

    subgraph ECOSYSTEM["fortran-ecosystem FFI & 12-Era Fortran SDKs (1957 .. 2023)"]
        SERDE["fortran-serde\n4 Pillars: JSON, Struct/Class/Record,\nEnum <-> Str & 5-Dialect SQL Hydration\n(fortran_serde_c + f57..f2023 + fortran-serde)"]
        HTTP["fortran-abstract-http\nHTTP/1.1-3, Multipart, OAuth2, WS, SSE\n& 6 Concurrency Modalities\n(fah_c_bridge + fah_f57..fah_f2023)"]
        ORM["fortran-orm\n6-Backend ORM, Column-Major Arrays,\nCFI Strided Slices & BIND(C) CRUD\n(fortran_orm_c + f2..f2023 + fortran_orm_mod)"]
    end

    subgraph APPS["Downstream Applications & Frameworks"]
        REST["fortran-rest-framework\n(REST Controllers, OpenAPI 3.2 DTOs,\nZero-Copy JSON_Value* & ORM Borrowing)"]
        SCI["Scientific, Mainframe, HPC & Enterprise Fortran\n(1957 IBM 704 Decks .. ISO Fortran 2023)"]
    end

    CDD_C --> SERDE
    CDD_C -. "cdd-c bind -l fortran\n(FFI codegen)" .-> ORM
    CDD_C -. "cdd-c bind -l fortran\n(FFI codegen)" .-> HTTP
    C_HTTP --> HTTP
    C_ORM --> ORM
    C_ORM --> SERDE

    ORM -. "Zero-copy borrow_orm_db\n(fortran_orm_db_t* -> c_orm_db_t*)" .-> SERDE
    SERDE --> REST
    HTTP --> REST
    ORM --> REST

    CDD_F -. "Emits & surgically syncs\n12-era UDTs & zero-dep codecs" .-> SCI
    CDD_F -. "Generates OpenAPI DTOs" .-> REST
    SERDE --> SCI
    HTTP --> SCI
    ORM --> SCI
    REST --> SCI
```

### Component Architecture Matrix

| Subproject | Primary Role | Core Stack | Upstream C Engine | Build & Packaging | Unified Error Type | Handle & Safety Model | Pre-2003 ABI Transport |
| :--- | :--- | :--- | :--- | :--- | :--- | :--- | :--- |
| **[`cdd-fortran/`](cdd-fortran/)** | Bidirectional JSON/Schema <-> Fortran UDT codegen, zero-dep codecs, & lossless CST surgical sync | Pure Fortran 2018/2023 (`-std=f2023 -Werror`) | None (100% self-hosted Fortran) | CMake + `fpm` (`libcdd_fortran_lib.a`, `cdd-fortran` CLI) | `cdd_error_t` (15 codes: `CDD_OK=0`..`14`, 1-based line/col/span + hint) | Pure value buffers (`cdd_buffer_t`, `cdd_string_t`), mockable `cdd_fs_t`, zero pointers | Emits, parses, generates codecs & patches all 12 standards (`f57`..`f2023`) natively |
| **[`fortran-serde/`](fortran-serde/)** | 4-pillar JSON DOM/RFCs/tensors, Offset & SOA Struct/Form serde, Enum <-> Str, & 5-dialect SQL AST + live hydration | 20 ISO C89 TUs + 12 Fortran era libs + umbrella `fortran-serde` | `cdd-c` (`c_cdd`) + `c-orm` (optional `fortran-orm` integration) | CMake + `Makefile` + `fpm` (`fortran-serde-config.cmake`, `fortran-serde.pc`) | `fortran_serde_error_t` (36 codes: `0..35`, `NO_DISCARD`, `error_keep`) | Positive 31-bit handle (`0 \| OW \| 9b gen \| 5b tag [1..13] \| 16b slot`), 256 active slots, RAII `FINAL` | `IFSRDF`/`IFSRDB`/`FSR*` (`A1`/`A4` + SOA), `FS7*` (`CHARACTER*(*)` + DEC `FS7OFF`), `fserde_f90_*` |
| **[`fortran-abstract-http/`](fortran-abstract-http/)** | HTTP/1.1–3, Multipart, Cookies, Basic/Bearer & 9 OAuth 2.0 flows, WebSockets, SSE, Futures & 6 concurrency modalities | 10 ISO C89 TUs + 12 Fortran era libs + `fortran-abstract-http` | `c-abstract-http` (+ `cdd-c` bindings) | CMake + `Makefile` + `fpm` (`fah_c_bridge`, `fah_f57..fah_f2023`) | `fah_error_code_t` (28 codes: `0`, `-1..-6`, `-1001..-1005`, `errno`, `-2001..-2009`, 9 categories) | Positive 31-bit handle (`0 \| 5b tag [1..21] \| 9b gen \| 17b slot`), 4096-slot mutex-safe registry, RAII `FINAL` | `IH1*` (`A1`), `FH2*` (`COMMON /FAH2CM/`), `FH3*` (`A4` + `FahPollQueue`), `FH4*`/`FH6*` (`EXTERNAL`), `FH7*`/`FHS*` |
| **[`fortran-orm/`](fortran-orm/)** | 6-backend ORM, column-major 1D/2D/strided `CFI_cdesc_t` persistence, `BIND(C)` CRUD, 5-dialect AST, pools, migrations, Decimal/EBCDIC | 12 ISO C89 TUs + 12 Fortran era libs + `fortran_orm_mod` | `c-orm` (+ `cdd-c` bindings) | CMake (`fortran-orm-targets`, `fortran-orm.pc`) | `fortran_orm_error_t` (39 codes: `0..31` 1:1 `c_orm_error_t`, `32..38` FFI/CFI) | 8 magic-tagged opaque C89 structs (`0x464F4442`..`0x464F5348`) + 64-slot legacy integer handle table (`1..64`), RAII `FINAL` | `ICORMF`/`ICORMB`/`CORM66`/`CORMMD` (`A1`/`A4`), `CF77*`/`F7*` (`CHARACTER*(*)`), `corm_f90_*`/`corm_f95_*` |

---

## 3. Subproject Architectures

### 3.1 `cdd-fortran`: Pure Self-Hosted Fortran 2018/2023 UDT, Codec & CST Sync Engine

`cdd-fortran` is written 100% in strict modern Fortran (`-std=f2023 -frecursive -Wall -Wextra -Wpedantic -Werror -Wuse-without-only -fimplicit-none`) with **zero C library dependencies**. Every core transformation (`json_to_fortran_udt`, `fortran_udt_to_json`, `generate_json_codecs`, `update_fortran_from_json`) is a **`PURE` subroutine** operating strictly on in-memory strings and `cdd_buffer_t` values, wrapped by thin filesystem/stream adapters (`*_file`) that accept a mockable `cdd_fs_t` handle (`fs_init_os` or `fs_init_mock`) so even I/O error paths are deterministically unit-tested at 100% branch coverage.

```mermaid
flowchart LR
    subgraph ENTRY["Entry Points (app/ & src/cli/ & src/cdd_fortran.f90)"]
        CLI["cdd-fortran CLI\napp/main.f90 -> cdd_cli_args -> cdd_cli_runner\njson2fortran | fortran2json | gen-codec | sync"]
        SDK["Pure & File SDK Facade (module cdd_fortran)\njson_to_fortran_udt | fortran_udt_to_json\ngenerate_json_codecs | update_fortran_from_json"]
        FS["cdd_fs (fs_init_os / fs_init_mock)\nFile & '-' stdin/stdout I/O"]
    end

    subgraph JSON["Self-Hosted JSON & Schema Engine (src/json/)"]
        JLEX["cdd_json_lexer\n+ cdd_json_tokens"] --> JPAR["cdd_json_parser\n-> cdd_json_dom"]
        JPAR --> JSCH["cdd_json_schema\nDraft 2020-12 / OpenAPI 3.x"]
        JPAR --> JINF["cdd_json_infer\nRaw Sample JSON Inference"]
        JWRI["cdd_json_writer\nDeterministic Formatter"]
    end

    subgraph IR["Canonical IR & 12-Era Capabilities (src/ir/ & src/core/)"]
        IRMOD["cdd_ir_types\ncdd_ir_schema_bundle_t"]
        NMAP["cdd_ir_namemap\n6 / 31 / 63-Char Collision-Free\nIdentifier Shortening"]
        STD["cdd_standard\n12-Era Dialect Matrix\n(f57 .. f2023, DEC, SUBMODULE)"]
    end

    subgraph CST_GEN["Lossless CST & Codegen (src/cst/ & src/codegen/)"]
        CLEX["cdd_cst_lexer\n+ cdd_cst_tokens & cdd_cst_trivia"] --> CPAR["cdd_cst_parser\n-> cdd_cst_nodes"]
        CPAR --> CPRN["cdd_cst_printer\nByte-Exact Trivia Roundtrip"]
        EMIT["cdd_emit_udt\nOp 0: 12-Era UDT Emitter"]
        EXTR["cdd_extract_udt\nOp 1: 12-Era UDT Extractor"]
        CODC["cdd_emit_codec\nOp 2: Zero-Dep JSON Codecs"]
        PATC["cdd_patch_udt\nOp 3: Surgical Trivia-Preserving Sync"]
    end

    CLI --> SDK
    FS --> SDK
    SDK --> JPAR
    SDK --> EXTR
    SDK --> PATC

    JSCH --> IRMOD
    JINF --> IRMOD
    NMAP -.-> IRMOD
    STD -.-> EMIT
    STD -.-> CODC
    STD -.-> PATC

    IRMOD --> EMIT
    IRMOD --> CODC
    IRMOD --> JSCH
    IRMOD --> JINF
    JSCH --> JWRI
    JINF --> JWRI

    CLEX --> EXTR
    CPAR --> EXTR
    EXTR --> IRMOD
    CPAR --> PATC
    IRMOD --> PATC
    PATC --> CPRN
```

#### Key Subsystems in `cdd-fortran`
- **12-Era Capability Registry (`cdd_standard.f90`)**: Models every standard's exact constraints in `cdd_dialect_caps_t`: source form (`FORM_FIXED` 72-col vs `FORM_FREE` 132-col / F2023 10,000-col), max continuation lines (`9` in `f57`, `19` in `f58..f77`, `39` in `f90..f95`, `255` in `f2003..f2023`), identifier length (`6`, `31`, `63`), underscore allowance, implicit `I-N` typing, blank/named `COMMON`, `LOGICAL`, `CHARACTER`, DEC `STRUCTURE`/`RECORD` (`--dec-structure`), OOP `TYPE, EXTENDS` + type-bound procedures, `SUBMODULE` codec splits (`--submodules`), `IMPLICIT NONE (TYPE, EXTERNAL)`, and Fortran 2023 `ENUMERATION TYPE`.
- **Lossless Concrete Syntax Tree (`src/cst/`)**: Retains leading/trailing whitespace, fixed-form punch-card columns 1–6 / 73–80, `C`/`*`/`!` comments, continuation markers, and original line endings (`cdd_cst_trivia`) so `cdd_patch_udt` adds, updates, or removes UDT fields and codec statements surgically without perturbing unrelated comments or procedures.
- **Self-Hosted AST Documentation Auditor (`test/doc_coverage_audit.f90`)**: Compiled and executed automatically as a post-build step of the `docs` CMake target alongside `Doxygen` (`WARN_AS_ERROR=YES`, `HAVE_DOT=NO`) to guarantee 100% `!>` / `!<` documentation coverage across every module, derived type, field, function, and subroutine.

---

### 3.2 `fortran-serde`: Universal 4-Pillar Serialization, Dual Reflection & 5-Dialect SQL Engine

`fortran-serde` (detailed in [`fortran-serde/ARCHITECTURE.md`](fortran-serde/ARCHITECTURE.md)) unites `cdd-c` and `c-orm` / `fortran-orm` behind a strict 20-TU ISO C89 core (`libfortran_serde_c`) and five Fortran ABI tiers spanning `1957–2023`. Its signature architectural feature is a **single reflection descriptor (`fs_struct_meta`) supporting two zero-copy memory addressing modes** across all four serialization pillars:

1. **Byte-Offset Addressing (`TYPE, BIND(C)` / DEC `STRUCTURE` / `RECORD`)**: Resolves contiguous AOS array elements at `(char *)base_ptr + row_idx * elem_stride + field->byte_offset` with companion `null_flag_offset` and `count_offset`.
2. **Slot & Structure-of-Arrays (SOA) Addressing (`FORTRAN I–95` `DIMENSION`+`EQUIVALENCE` & `COMMON`)**: Binds parallel Fortran column arrays directly (`ID(1)`, `SCORE(1)`, `NAME(1)`) with per-column byte strides (`4`, `8`, `LEN(NAME)`), reading/writing row `i` at `(char *)slot.data_ptr + row_idx * slot.soa_elem_stride` with zero intermediate transpose.

```mermaid
flowchart TD
    subgraph SDK["12 Idiomatic Fortran Standard SDK Layers (fortran/)"]
        T1["Tier 1 (1957-1966): fortran_serde_f57 .. f66\nIS1* | FS2* | FS3* | FS4* | FS6*\nEQUIVALENCE, COMMON, A1/A4 Hollerith, SOA"]
        T2["Tier 2 (1978): fortran_serde_f77\nFS77* + fortran_serde_f77.inc\nCHARACTER*(*), SOA & DEC STRUCTURE (FS77OF)"]
        T3["Tier 3 (1991-1997): fortran_serde_f90 & f95\nMODULE Generic Overloads, OPTIONAL,\nPURE/ELEMENTAL N-D Enum Serde, FORALL"]
        T4["Tier 4 (2004-2010): fortran_serde_f2003 & f2008\ngenerated/fortran_serde_c.f90 (cdd-c)\nOOP CLASS + FINAL RAII, CONTIGUOUS SUBMODULE"]
        T5["Tier 5 (2018-2023): fortran_serde_f2018, f2023 & fortran-serde\nCFI_cdesc_t DIMENSION(..), CFI_allocate,\nF_C_STRING, C_F_STRPOINTER, ENUMERATION TYPE"]
    end

    subgraph C89["20 Strict ISO C89 Translation Units (src/)"]
        BRG["Multi-Era ABI Bridges\nfortran_serde_{legacy,f77_bridge,cfi,cfi_c89}.c"]
        HND["31-Bit Signed-Positive Handle Registry\nfortran_serde_handles.c (13 Tags, 9-Bit Gen, OW Bit)"]
        ALC["Coordinated 3-Layer OOM Allocator\nfortran_serde_alloc.c (serde + cdd-c + c-orm)"]
        P1["Pillar 1: JSON Engine\nparse, push, NDJSON, DOM, Pointer, Path,\nPatch/Diff, JCS, Schema, 1D/2D/N-D Tensors"]
        P2["Pillar 2: Struct / Class / Record Engine\nDual Offset+SOA, 10 Case Rules, Aliases, Flatten,\nValidation, Live RFC 6902/7396 Patch, Form"]
        P3["Pillar 3: Enum <-> Str Engine\n10 Case Rules, CI Match, Aliases,\n@serde(other), Vector Codecs, Zero-Copy Views"]
        P4["Pillar 4: 5-Dialect SQL Engine\nSQLite, Postgres, MySQL, Db2, ODBC\nPure AST DDL/DML + Live Execution & Hydration"]
    end

    subgraph UP["Upstream ISO C89 Foundations"]
        CDDC["cdd-c (c_cdd)\nJSON DOM, Push, RFCs, Schema, Case Rules"]
        CORM["c-orm / fortran-orm\nSQL Drivers, Projection Parser, Hydrate Router"]
    end

    T1 & T2 & T3 & T4 & T5 --> BRG
    BRG --> HND & P1 & P2 & P3 & P4
    HND --> ALC
    P1 --> CDDC
    P2 --> CDDC
    P2 --> P3
    P3 --> CDDC
    P4 --> CORM
    P4 --> P2
    CDDC --> ALC
    CORM --> ALC
```

#### Unified Reflection Metadata Model (`src/fortran_serde_struct_internal.h`)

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

    fs_struct_meta "1" *-- "0..*" fs_field_meta : "declares fields"
    fs_record_binding "1" *-- "0..*" fs_slot_entry : "binds legacy scalars / SOA columns"
    fs_record_binding --> fs_struct_meta : "references hmeta"
    fs_field_meta --> fs_enum_meta : "FKIND_ENUM ref_handle"
    fs_field_meta --> fs_struct_meta : "FKIND_STRUCT ref_handle"
    fs_struct_meta ..> fs_sql_params : "emits 5-dialect bind parameters"
```

---

### 3.3 `fortran-abstract-http`: Multi-Protocol HTTP/1.1–3, OAuth 2.0, WS, SSE & Concurrency Modalities

`fortran-abstract-http` (detailed in [`fortran-abstract-http/ARCHITECTURE.md`](fortran-abstract-http/ARCHITECTURE.md)) wraps `c-abstract-http` through a three-layer architecture delivering synchronous/async HTTP (`GET`..`CONNECT`), RFC 6265 cookies, RFC 7578 multipart uploads, Basic/Bearer and all **9 OAuth 2.0 flows**, RFC 6455 WebSockets, W3C Server-Sent Events, concurrent `HttpMultiRequest`/`HttpFuture` batches, and **six concurrency modalities** (`ModalityEventLoop`, `ThreadPool`+`Mutex`/`Cond`/`TLS`, stackful `Coroutine`, `Actor`+`MessageBus`, OS `Process`+`IPC` pipes, and `c-multiplatform` `CMP`) across all 12 Fortran eras.

```mermaid
flowchart TB
    subgraph L3["Layer 3: 12 Idiomatic Fortran Standard Layers (src/)"]
        TA["Tier A (1957-1962): fah_f57..fah_f62\nIH1* (A1), FH2* (/FAH2CM/), FH3* (A4 + FahPollQueue),\nFH4* (BLOCK DATA FAH4BD + EXTERNAL callbacks)"]
        TB["Tier B (1966-1978): fah_f66 & fah_f77\nFH6* (ANSI 66 Hollerith), FH7*/FHS* + fah77.inc\n(CHARACTER*(*), Multipart, OAuth2, Multi, Modalities)"]
        TC["Tier C (1991-1997): fah_f90_mod & fah_f95_mod\nPrivate Handle TYPEs, OPTIONAL, OPERATOR(==),\nPURE Observers & ELEMENTAL Status Predicates"]
        TD["Tier D (2004-2023): fah_f2003..fah_f2023 + fortran_abstract_http\nOOP CLASS + FINAL RAII, F2008 SUBMODULE + CONTIGUOUS INT8(:),\nF2018 TYPE(*) DIMENSION(..), F2023 F_C_STRING & LEN=: Pointer Views"]
    end

    subgraph L2["Layer 2: Strict ISO C89 FFI Runtime (src/ffi/, 9 TUs + ABI Shim)"]
        REG["fah_handle_registry.c\nThread-Safe 4096-Slot Registry\n(21 Tags, 9-Bit Gen, Positive 31-Bit IDs)"]
        STR["fah_hollerith.c & fah_f77_strings.c\nA1/A4 Endian-Neutral Codecs &\nConfigurable fah_charlen_t (size_t / int)"]
        CFI["fah_cfi_c89.c\nPure ISO C89 CFI_cdesc_t Shim\n(Verified vs ISO_Fortran_binding.h)"]
        CB["fah_callbacks.c\nFahPollQueue (FORTRAN I-III FIFO) &\nRe-Entrant EXTERNAL / BIND(C) Trampolines"]
        BRG["fah_c_bridge.c & fah_fortran_entries.c\nHTTP, OAuth2, WS, SSE, Multi & Modalities\n+ fah_alloc.c (FAH_TEST_OOM) & fah_error.c"]
    end

    subgraph L1["Layer 1: Deterministic cdd-c Raw Bindings (generated/)"]
        RAW["c_abstract_http_bind_mod.f90 (ISO_C_BINDING)\nc_abstract_http_f77.inc (F77 PARAMETERs)\nc_abstract_http_fortran_shim.{h,c} (sizeof Parity)"]
    end

    subgraph UP["Upstream c-abstract-http ISO C89 Engine"]
        CAH["Pluggable Transports & TLS\nNSURLSession | libcurl | WinHTTP | Raw Sockets\nlibuv | libevent | libsoup3 | QUIC/HTTP3\nOpenSSL | mbedTLS | CommonCrypto | Schannel"]
    end

    TA & TB & TC --> BRG
    TD --> RAW
    TD --> BRG
    BRG --> REG & STR & CFI & CB
    RAW --> CAH
    BRG --> CAH
    CB --> CAH
```

#### Two-Mode Streaming & Event Delivery (`fah_callbacks.c`)
Because procedure arguments (`EXTERNAL`) did not exist until 1962 `FORTRAN IV`:
1. **`FahPollQueue` FIFO Pull Mode (`FORTRAN I–III`)**: C streaming callbacks (`HTTP` body chunks, WebSocket frames, SSE events) enqueue binary event nodes into a bounded C FIFO queue (`FAH_TAG_POLL_QUEUE = 21`), and fixed-form loops drain them safely via `IHPQPP` / `FH3POL` using 3-way arithmetic `IF`.
2. **Re-Entrant `EXTERNAL` / `BIND(C)` Callback Trampolines (`FORTRAN IV–2023`)**: Invoke Fortran procedure pointers with an integer user-context ID (`IUID`), translating non-zero Fortran return codes into cooperative `FAH_ERR_CANCELED` termination without unwinding across FFI frames.

---

### 3.4 `fortran-orm`: 6-Backend Relational ORM, Column-Major Scientific Arrays & Runtime CRUD

`fortran-orm` (detailed in [`fortran-orm/ARCHITECTURE.md`](fortran-orm/ARCHITECTURE.md)) bridges `c-orm` to all 12 Fortran eras, emphasizing **zero-transpose column-major scientific array persistence**, **1-based Fortran indexing everywhere**, and **blank-padded `CHARACTER` semantics**.

```mermaid
flowchart TB
    subgraph FMODS["12 Idiomatic Fortran Standard Layers + Umbrella (fortran/)"]
        ORM_T1["Tier 1 (1957-1966): fortran_orm_c / f2 / f3 / f4 / f66\nICORMF (F-I), F2* /CORMCM/ (F-II), ICORMB/F3* (F-III),\nF4* BLOCK DATA (F-IV), C6*/CORM66 (F66)"]
        ORM_T2["Tier 2 (1978): fortran_orm_f77\nF7* / CF77* + fortran_orm_f77.inc\nSavepoints, AST, Matrices, KV Store"]
        ORM_T3["Tier 3 (1991-1997): fortran_orm_f90 & f95\nGeneric corm_f90_bind/col, corm_query_f90_t,\ncorm_grid2d_f95, PURE/ELEMENTAL/FORALL"]
        ORM_T4["Tier 4 (2004-2010): fortran_orm_f2003 & f2008\ngenerated/fortran_orm_c.f90 (cdd-c)\nRAII orm_db_t/schema_t/pool_t/ast_t/tx_guard_t,\nSUBMODULEs & CONTIGUOUS Zero-Copy C_LOC"]
        ORM_T5["Tier 5 (2018-2023): fortran_orm_f2018, f2023 & fortran_orm_mod\nCFI_cdesc_t Strided DIMENSION(..) Slices & Tensors,\nF_C_STRING, orm_dataframe_f2023_t, orm_session_f2023_t"]
    end

    subgraph C89["12 Strict ISO C89 Translation Units (src/)"]
        CORE["DB, Pool, TX/Savepoints & Prepared Stmts\nfortran_orm_{db,pool,tx,stmt,str}.c"]
        SCI["Column-Major Vectors/Matrices & CFI Slices\nfortran_orm_{matrix,cfi}.c"]
        CRUD["Runtime BIND(C) CRUD, 5-Dialect AST & Ext\nfortran_orm_{crud,query,ext}.c\n(Migrations, Shards, Decimal-38, EBCDIC, UUIDv4, OAuth2)"]
        LEG["Legacy & Pre-2003 Bridges\nfortran_orm_{legacy,f77_bridge}.c\n(64-Slot Integer Handles, name_/name/NAME)"]
    end

    subgraph UP["Upstream c-orm ISO C89 Engine"]
        DRVS["6 Backends: SQLite (LINKED), Mock,\nPostgreSQL & MySQL (DYNAMIC), ODBC 3.52, IBM Db2 CLI"]
        ENG["Arena SQL AST, Pool, Statement Cache,\n38-Digit Decimal, EBCDIC (037/500/1047/1140), UTF-16 GRAPHIC"]
    end

    ORM_T1 --> LEG
    ORM_T2 & ORM_T3 --> LEG
    ORM_T4 --> CORE & SCI & CRUD
    ORM_T5 --> CORE & SCI & CRUD
    LEG --> CORE & SCI & CRUD
    CORE & SCI & CRUD --> DRVS & ENG
```

#### Scientific Array & Indexing Contracts in `fortran-orm`
- **1-Based Fortran Indexing Everywhere**: Every `param_idx`, `col_idx`, `row_idx`, and `shard_idx` across all 12 eras is **1-based**, bounds-checked in C89 (`FORTRAN_ORM_ERROR_INVALID_INDEX = 35`), and translated internally to `c-orm`'s 0-based vtables.
- **Zero-Transpose Column-Major Matrices & Strided Slices**: 2D matrices `A(ld_rows, n_cols)` pass `ld_rows` explicitly so padded workspaces persist directly without copying; in `Fortran 2018/2023`, `fortran_orm_cfi.c` inspects `CFI_cdesc_t` byte strides (`dim[k].sm`) directly to persist and hydrate arbitrary non-contiguous slices such as `mesh(1:6:2, :)` or 3D tensors (`SELECT RANK`).
- **Blank-Padded `CHARACTER` Marshaling**: Input strings automatically trim trailing ASCII spaces (`0x20`) unless `*_raw` or `F_C_STRING(..., ASIS=.TRUE.)` is invoked; output strings blank-pad past `out_len` without injecting C `NUL` terminators into Fortran fixed-length variables.

---

## 4. Reproducible `cdd-c` FFI Generation vs. `cdd-fortran` Domain Sync

`cdd-c` and `cdd-fortran` serve orthogonal, complementary directions of code generation across the ecosystem:

- **`cdd-c` (C89 Header -> Fortran `ISO_C_BINDING` Generator)**: Consumes C89 FFI headers (`include/fortran_*_ffi.h` or `c-abstract-http/include/`) and deterministically generates raw `ISO_C_BINDING` Fortran modules (`generated/*_c.f90`, `generated/c_abstract_http_bind_mod.f90`), `TRANSFER`/`C_SIZEOF` ABI layout tests, and `fpm.toml` manifests for `fortran-orm`, `fortran-serde`, and `fortran-abstract-http`.
- **`cdd-fortran` (JSON / OpenAPI Schema <-> Fortran Application UDT & Surgical Sync Tool)**: Runs purely in self-hosted Fortran to generate, extract, and trivia-preservingly synchronize domain UDTs (`COMMON`/`EQUIVALENCE`, DEC `STRUCTURE`, `TYPE`, `SUBMODULE`, `ENUMERATION TYPE`) and zero-dependency JSON codecs across all 12 Fortran standards.

```mermaid
flowchart LR
    subgraph PIPE_IR["Libclang IR FFI Pipeline (fortran-orm & fortran-serde)"]
        H1["include/fortran_{orm,serde}_ffi.h"] --> EXT["scripts/header_to_cdd_ir.py\n(libclang -std=c90 AST Extractor)"]
        EXT --> IRJ["ffi/fortran_{orm,serde}_ffi.json"]
        IRJ --> BIN1["cdd-c bind -l fortran\n--generate-tests"]
        BIN1 --> GEN1["generated/fortran_{orm,serde}_c.f90\ngenerated/fortran_{orm,serde}_c_test.f90\ngenerated/fpm.toml"]
        GEN1 --> CHK1["scripts/generate_bindings.sh --check\n(Byte-for-byte diff -ru CI Gate)"]
    end

    subgraph PIPE_REC["Direct Directory Header FFI Pipeline (fortran-abstract-http)"]
        H2["c-abstract-http/include/c_abstract_http/"] --> BIN2["cdd-c bind -l fortran\n--generate-tests"]
        BIN2 --> GEN2["generated/c_abstract_http_bind_mod.f90\ngenerated/c_abstract_http_bind_mod_test.f90\ngenerated/c_abstract_http_f77.inc\ngenerated/c_abstract_http_fortran_shim.{h,c}"]
        GEN2 --> CHK2["scripts/regen-ffi.sh +\ngit diff --exit-code generated/"]
    end

    subgraph PIPE_DOM["Application Domain Sync Pipeline (cdd-fortran)"]
        SCH["OpenAPI 3.x / JSON Schema\n+ Existing Fortran (.f / .f90)"] --> CDDF["cdd-fortran sync\n(cdd_cst_lexer -> cdd_cst_parser -> cdd_patch_udt -> cdd_cst_printer)"]
        CDDF --> OUTF["Surgically Patched Fortran UDT & Codecs\n(100% Comments, Columns & Trivia Preserved)"]
    end
```

---

## 5. Cross-Project Interoperability & End-to-End Runtime Data Flow

All four subprojects are architected to compose seamlessly in one Fortran application—from scientific telemetry pipelines to modern `fortran-rest-framework` microservices—with **zero redundant JSON re-parsing** and **zero duplicate database connections**.

```mermaid
sequenceDiagram
    autonumber
    participant Dev as "Design / Build Step (cdd-fortran)"
    participant App as "Fortran 2023 Application / Service"
    participant Http as "fortran-abstract-http (fah_*)"
    participant Serde as "fortran-serde (fserde_*)"
    participant Orm as "fortran-orm (orm_db_t)"

    Dev->>App: "cdd-fortran sync -s f2023 -t models.f90 -i sensor.schema.json --in-place"
    Note over App: "TYPE, BIND(C) :: sensor_dto_t updated losslessly (100% comments preserved)"

    App->>Http: "fah03_global_init -> cli%open -> fah23_get(cli, url, res)"
    Http-->>App: "HTTP 200 + zero-copy CHARACTER(LEN=:), POINTER body_view (FAH_OK)"

    App->>Serde: "jdoc%parse(body_view) -> fserde2023_schema_validate(openapi_schema, jdoc)"
    Serde-->>App: "Validated JSON DOM handle (FORTRAN_SERDE_OK)"

    App->>Serde: "smeta%from_json_val(jdoc, C_LOC(dto))"
    Serde-->>App: "Hydrated TYPE, BIND(C) DTO + enum & constraint rules verified"

    App->>Orm: "corm_f2023_open(db, url) -> db%tx_begin()"
    App->>Serde: "sql_sess%borrow_orm_db(db%ptr)"
    Note over Serde,Orm: "Zero-copy borrow: unwraps fortran_orm_db_t* -> c_orm_db_t* (owns_db = .FALSE.)"
    App->>Serde: "fserde2018_sql_insert_structs(sql_sess, smeta, batch(1:n:2), upsert=.TRUE.)"
    App->>Serde: "fserde2018_hydrate_kv_rows_sql(sql_sess, query, smeta, rows, n_rows)"
    Serde-->>App: "Single-call C-side CFI_allocate ALLOCATABLE struct array"
    App->>Orm: "db%tx_commit() -> db%close()"

    App->>Serde: "fserde2023_canonical_jcs(jresp, audit_json) -> jresp%detach_raw(raw_ptr)"
    App->>Http: "fah23_post(cli, audit_url, 'application/json', audit_json, audit_res)"
    Note over App: "RAII FINAL destructors release remaining handles deterministically on scope exit"
```

### Explicit Cross-Repository Interop Contracts

| Boundary | Shared Mechanism / Entry Points | Ownership & Coupling Guarantee |
| :--- | :--- | :--- |
| **`fortran-serde` <-> `fortran-orm`** | `fserde_sql_session%borrow_orm_db(fortran_orm_db_ptr)` / `fortran_serde_sql_unwrap_fortran_orm_db` ([`fortran-serde/src/fortran_serde_sql_core.c`](fortran-serde/src/fortran_serde_sql_core.c)) | Unwraps either a `fortran_orm_db_t *` wrapper or a raw `c_orm_db_t *` with `owns_db = 0`; closing or finalizing the borrowed `fserde_sql_session` never closes the caller's live `fortran-orm` connection or active transaction. |
| **`fortran-serde` <-> `fortran-rest-framework`** | `jdoc%borrow_raw(raw_json_ptr)` / `jdoc%detach_raw(out_raw_ptr)` / `fortran_serde_handle_detach` ([`fortran-serde/src/fortran_serde_handles.c`](fortran-serde/src/fortran_serde_handles.c)) | Zero-copy `cdd-c` `JSON_Value *` handoff; bit 30 (`OW`) distinguishes owned roots (`1`) from borrowed views (`0`). Calling `detach_raw` on a borrowed view deterministically returns `FORTRAN_SERDE_ERROR_OWNERSHIP_VIOLATION (35)`. |
| **`fortran-abstract-http` <-> `fortran-serde`** | `fah23_response_strpointer(res, body_view)` / `fah08_response_body_view(res, bytes)` -> `jdoc%parse(body_view)` | Zero-copy deferred-length `CHARACTER(LEN=:), POINTER` and `CONTIGUOUS INT8(:)` views feed directly into `fortran-serde` JSON parsing and schema validation without extra buffer copies. |
| **`cdd-fortran` <-> All Runtime Libraries** | Standards-compliant Fortran UDT source files (`.f`, `.f90`) | `cdd-fortran` emits and surgically synchronizes pure standard Fortran UDTs and standalone JSON codecs with zero coupling to any C runtime library. |
| **Shared CMake Superbuild** | `if(NOT TARGET c-orm)`, `if(NOT TARGET c_cdd)`, `if(NOT TARGET c-abstract-http)` guards + target-scoped `INTERFACE` instrumentation | Multiple ecosystem subprojects build in a single CMake superbuild without duplicate `c-orm` or `c_cdd` targets or leaking coverage/ASan flags into third-party dependencies. |

---

## 6. 66-Year Five-Tier Fortran ABI Architecture (`1957`–`2023`)

Fortran's calling conventions, character representations, and aggregate memory layouts evolved across **five distinct ABI eras**. Each FFI subproject exposes all five ABI tiers over the exact same ISO C89 core so legacy 1957 decks and modern Fortran 2023 modules share identical semantics, error handling, and OOM safety.

```mermaid
flowchart TB
    subgraph T1["Tier 1: Pre-CHARACTER Fixed-72 Punch-Card (1957-1966)\nFORTRAN (I) · FORTRAN II · FORTRAN III · FORTRAN IV · FORTRAN 66"]
        T1_FEAT["Fixed columns 1-72 | <= 6-char UPPERCASE symbols (no '_') | Triple mangling: name_ / name / NAME\nFORTRAN I: external INTEGER functions + 3-way arithmetic IF (no SUBROUTINE)\nFORTRAN II-IV: SUBROUTINE, COMMON, BLOCK DATA, LOGICAL, DOUBLE PRECISION, EXTERNAL\nStrings: Unpacked A1 INTEGER arrays (0..255) & endian-neutral packed A4 Hollerith words\nHandles: Positive 31-bit INTEGER*4 (> 0) or 1..64 integer slot IDs"]
    end

    subgraph T2["Tier 2: Classical CHARACTER & DEC Extensions (1978)\nFORTRAN 77 (ANSI X3.9-1978)"]
        T2_FEAT["Fixed columns 1-72 | <= 6-char symbols (CF77*/F7*, FS77*, FH7*/FHS*) + .inc PARAMETER headers\nStrings: Native CHARACTER*(*) with hidden trailing charlen_t (size_t on gfortran>=8/flang, int on f2c)\nAggregates: COMMON SOA parallel columns + optional DEC STRUCTURE / RECORD byte-offset reflection\nCross-verified with f2c -A where installed"]
    end

    subgraph T3["Tier 3: Modular Free-Form Pre-ISO_C_BINDING (1991-1997)\nFortran 90 (ISO/IEC 1539:1991) · Fortran 95 (ISO/IEC 1539-1:1997)"]
        T3_FEAT["Free-form <= 132 cols | <= 31-char identifiers | MODULE encapsulation & explicit INTERFACE blocks\nGeneric overloaded procedures, OPTIONAL arguments, OPERATOR(==)/(/=), ALLOCATABLE arrays\nFortran 95: default component initialization (= 0), PURE observers, ELEMENTAL N-D array ops, FORALL"]
    end

    subgraph T4["Tier 4: ISO_C_BINDING, OOP RAII & SUBMODULEs (2004-2010)\nFortran 2003 (ISO/IEC 1539-1:2004) · Fortran 2008 (ISO/IEC 1539-1:2010)"]
        T4_FEAT["Free-form | <= 63-char identifiers | Reproducible cdd-c generated BIND(C, NAME=...) modules\nOOP TYPE/CLASS wrappers with FINAL RAII destructors, deferred CHARACTER(LEN=:), ALLOCATABLE\nTYPE, BIND(C) & ENUM, BIND(C) direct C_LOC reflection\nFortran 2008: SUBMODULE implementation splits, CONTIGUOUS zero-copy C_LOC / INT8(:) pointer views"]
    end

    subgraph T5["Tier 5: TS 29113 CFI_cdesc_t & Modern ISO Fortran (2018-2023)\nFortran 2018 (ISO/IEC 1539-1:2018) · Fortran 2023 (ISO/IEC 1539-1:2023)"]
        T5_FEAT["IMPLICIT NONE (TYPE, EXTERNAL) | TYPE(*), DIMENSION(..) assumed-rank strided slices (A(1:N:2,:))\nC-side CFI_allocate directly populating Fortran ALLOCATABLE vectors, byte arrays & struct arrays\nPure ISO C89 CFI_cdesc_t shims verified byte-for-byte against compiler <ISO_Fortran_binding.h>\nFortran 2023: F_C_STRING (with ASIS= & automatic polyfill), C_F_STRPOINTER views, ENUMERATION TYPE, SIMPLE"]
    end

    T1 --> T2 --> T3 --> T4 --> T5
```

### Multi-Era Calling Convention & String Marshaling Matrix

| ABI Tier | Standards | Symbol Export Convention | Character / Binary Transport | Aggregate & Array Transport | Callback / Streaming Mechanism |
| :-: | :--- | :--- | :--- | :--- | :--- |
| **1** | `F57`..`F66` | Simultaneous `name_`, `name`, `NAME` C89 aliases (`<= 6` chars) | Unpacked `A1` `INTEGER` codes (`0..255`) + packed 4-byte `A4` Hollerith | `DIMENSION`+`EQUIVALENCE` & `COMMON` SOA arrays, padded 2D matrices | `FahPollQueue` FIFO (`F57`–`F60`); `EXTERNAL` callbacks (`F62`–`F66`) |
| **2** | `F77` | `name_`, `name`, `NAME` + hidden trailing `charlen_t` (`size_t`/`int`) | Blank-trimmed input / blank-padded output `CHARACTER*(*)` | `COMMON` SOA + DEC `STRUCTURE`/`RECORD` (`FS77OF`) | `EXTERNAL` callbacks + context `IUID` |
| **3** | `F90`..`F95` | `MODULE` `INTERFACE` -> `name_`, `name`, `NAME` (`<= 31` chars) | `CHARACTER(LEN=*)` with `OPTIONAL` flags | `ALLOCATABLE` arrays, `ELEMENTAL` N-D arrays, `FORALL` | `EXTERNAL` + `PURE`/`ELEMENTAL` local evaluators |
| **4** | `F2003`..`F2008` | Direct `BIND(C, NAME="...")` generated by `cdd-c` | `CHARACTER(LEN=:), ALLOCATABLE` & `CONTIGUOUS` `C_LOC` | `TYPE, BIND(C)` byte-offset reflection & `SUBMODULE` submatrices | `BIND(C)` `TYPE(C_FUNPTR)` trampolines |
| **5** | `F2018`..`F2023` | `BIND(C)` + `<ISO_Fortran_binding.h>` / pure-C89 `CFI_cdesc_t` | Native `CHARACTER(KIND=C_CHAR, LEN=*)`, `F_C_STRING`, `LEN=:` ptr views | Strided `DIMENSION(..)` slices, `SELECT RANK` tensors, `CFI_allocate` | `BIND(C)` trampolines + zero-copy views |

---

## 7. Memory Safety, 31-Bit Generational Handles, Magic Structs & Unified Errors

Pre-2003 Fortran lacks `TYPE(C_PTR)` and unsigned integer types, and 1957 `FORTRAN (I)` branches exclusively via 3-way arithmetic `IF (EXPR) neg, zero, pos`. Truncating 64-bit C pointers into 32-bit `INTEGER`s is strictly forbidden across the entire ecosystem. Instead, all three FFI libraries guarantee type-safe, generation-checked, use-after-free-immune handle management:

### Positive 31-Bit Signed Generational Handle Bit Layouts (`handle > 0` Always!)

#### `fortran-serde` (`include/fortran_serde_handles.h`, 13 Tags, 256 Active Slots)
```text
 31   30   29          21 20       16 15                0
+---+----+---------------+-----------+-------------------+
| 0 | OW |  9-bit Gen    | 5-bit Tag | 16-bit 1-Based ID |
+---+----+---------------+-----------+-------------------+
  ^   ^         ^              ^               ^
  |   |         |              |               +-- Slot index (1..256)
  |   |         |              +------------------ Resource tag (1..13: JSON_VAL .. HYDRATE_ROUTER)
  |   |         +--------------------------------- Generation counter (1..511, wraps 511 -> 1)
  |   +------------------------------------------- Ownership bit (1 = owned root, 0 = borrowed view)
  +----------------------------------------------- Sign bit ALWAYS 0 => handle > 0 in signed INT32!
```

#### `fortran-abstract-http` (`include/fah_handle_registry.h`, 21 Tags, 4096 Active Slots)
```text
 31   30       26 25          17 16                    0
+---+------------+--------------+-----------------------+
| 0 | 5-bit Tag  |  9-bit Gen   |   17-bit 1-Based ID   |
+---+------------+--------------+-----------------------+
  ^        ^             ^                  ^
  |        |             |                  +-- Slot index (1..4096, mutex-guarded static table)
  |        |             +--------------------- Non-zero generation counter (1..511)
  |        +----------------------------------- fah_handle_tag_t (1..21: CLIENT .. POLL_QUEUE)
  +-------------------------------------------- Sign bit ALWAYS 0 => handle > 0 in signed INT32!
```

### Universal Handle Lifecycle State Machine

```mermaid
stateDiagram-v2
    [*] --> FreeSlot : "Slot initialized (gen = 0) / Opaque ptr = NULL"
    FreeSlot --> OwnedActive : "Constructor succeeds\n(stamp magic or encode 0|OW=1|gen|tag|slot)"
    FreeSlot --> BorrowedView : "borrow_raw / borrow_orm_db\n(encode OW=0, owns_ptr = 0)"
    FreeSlot --> FreeSlot : "Constructor fails or OOM\n(out handle remains 0 / NULL)"

    OwnedActive --> OwnedActive : "Validated FFI call\n(check >0, magic/tag match, exact gen)"
    BorrowedView --> BorrowedView : "Validated FFI call\n(read/use borrowed C object safely)"

    BorrowedView --> RejectedOwnership : "detach_raw() on borrowed view\n-> OWNERSHIP_VIOLATION (35)"
    OwnedActive --> Detached : "detach_raw() / unregister\n(returns raw C ptr without dtor, advances gen)"

    OwnedActive --> Released : "close / free / FINAL / reset_all\n(runs dtor, scrubs magic -> 0, advances gen)"
    BorrowedView --> Released : "close / free / FINAL / reset_all\n(skips dtor, preserves caller resource, advances gen)"

    Detached --> FreeSlot : "Slot available for reuse (with gen + 1)"
    Released --> FreeSlot : "Slot available for reuse (with gen + 1)"

    FreeSlot --> RejectedNull : "0 or <=0 handle passed\n-> NULL_HANDLE / INVALID_HANDLE"
    OwnedActive --> RejectedBadTag : "Wrong handle kind passed\n-> BAD_HANDLE_TAG / INVALID_HANDLE"
    Released --> RejectedStale : "Use-after-free or double-free\n-> STALE_HANDLE / INVALID_HANDLE"
```

### Opaque Handle & Envelope Taxonomy Across All Four Subprojects

```mermaid
classDiagram
    class cdd_fortran_Values {
        <<Pure Value Buffers - Zero Pointers>>
        +cdd_options_t
        +cdd_standard_t [STD_FORTRAN_I..2023]
        +cdd_buffer_t / cdd_string_t
        +cdd_ir_schema_bundle_t
        +cdd_fs_t [OS or Mock]
        +cdd_error_t [15 codes + line/col/span/hint]
    }

    class fortran_serde_Handles {
        <<31-Bit Positive Handle: 13 Tags, 256 Slots>>
        +JSON_VAL=1 / JSON_OBJ=2 / JSON_ARR=3
        +PUSH_PARSER=4
        +STRUCT_META=5 / RECORD_BINDING=6
        +ENUM_META=7
        +ABSTRACT_STRUCT=8 / ABSTRACT_ARRAY=9
        +SQL_TABLE_AST=10 / SQL_PROJECTION=11
        +SQL_BATCH_BIND=12 / HYDRATE_ROUTER=13
    }

    class fortran_abstract_http_Handles {
        <<31-Bit Positive Handle: 21 Tags, 4096 Slots>>
        +CLIENT=1 / CONFIG=2 / REQUEST=3 / RESPONSE=4
        +HEADERS=5 / COOKIE_JAR=6 / PARTS=7
        +MULTI_REQ=8 / FUTURE=9
        +EVENT_LOOP=10 / THREAD_POOL=11
        +MUTEX=12 / COND=13 / TLS_KEY=14
        +COROUTINE=15 / MSG_BUS=16 / ACTOR=17
        +PROCESS=18 / IPC_PIPE=19 / CMP_BINDING=20
        +POLL_QUEUE=21
    }

    class fortran_orm_Handles {
        <<8 Magic Structs + 64-Slot Legacy Table>>
        +fortran_orm_db_t = 0x464F4442
        +fortran_orm_stmt_t = 0x464F5354
        +fortran_orm_pool_t = 0x464F504C
        +fortran_orm_ast_t = 0x464F4153
        +fortran_orm_rs_t = 0x464F5253
        +fortran_orm_mig_t = 0x464F4D47
        +fortran_orm_schema_t = 0x464F5343
        +fortran_orm_shard_t = 0x464F5348
    }

    fortran_orm_Handles ..> fortran_serde_Handles : "borrow_orm_db (zero-copy c_orm_db_t*)"
    fortran_abstract_http_Handles ..> fortran_serde_Handles : "zero-copy body_view -> JSON DOM"
    cdd_fortran_Values ..> fortran_serde_Handles : "emits 12-era UDTs reflected by STRUCT_META"
    cdd_fortran_Values ..> fortran_orm_Handles : "emits BIND(C) models persisted by orm_schema_t"
```

### Unified Error Enum & Truncation-Recovery Comparison

| Subproject | Canonical Error Type | Variant Count & Ranges | Introspection & Formatting API | Truncation / Capacity Recovery |
| :--- | :--- | :--- | :--- | :--- |
| **`cdd-fortran`** | `type(cdd_error_t)` (`cdd_errors.f90`) | **15 codes**: `CDD_OK = 0`, `1..14` (`INVALID_OPTION`, `IO_READ/WRITE`, `JSON_*`, `FORTRAN_*`, `UDT_NOT_FOUND`, `DIALECT_CONSTRAINT`, `IDENTIFIER_COLLISION`, `CLI_USAGE`, `BUFFER_OVERFLOW`) | `cdd_has_error`, `cdd_error_code_name`, `cdd_error_format` (includes 1-based line, col, byte span, & hint) | `CDD_ERR_BUFFER_OVERFLOW (14)` with bounded copy clamping |
| **`fortran-serde`** | `fortran_serde_error_t` (`fortran_serde_error.h`) | **36 codes**: `FORTRAN_SERDE_OK = 0`, `1..35` (`MEMORY`..`OWNERSHIP_VIOLATION`; plus `-1` signed ABI sentinel) | `fortran_serde_error_keep`, `error_from_cdd`, `error_from_c_orm`, `error_name`, `error_category`, `error_format` (`[CATEGORY] NAME: detail`) | `FORTRAN_SERDE_ERROR_BUFFER_TOO_SMALL (25)` / `TRUNCATION (26)` + `out_len` required length |
| **`fortran-abstract-http`** | `fah_error_code_t` + `fah_error_category_t` (`fah_error.h`) | **28 codes**: `FAH_OK = 0`, `-1..-6` core, `-1001..-1005` WS/SSE, 7 `errno` codes, `-2001..-2009` FFI/handles/CFI/Hollerith | `fah_error_from_c`, `fah_error_category_of` (`0..8`), `fah_error_is_retryable`, `fah_error_name`, `fah_error_message`, `fah_error_format` (`[SYMBOL] op: message`) | `FAH_ERR_BUF_TOO_SMALL (-2005)` + `*out_len` full required length |
| **`fortran-orm`** | `fortran_orm_error_t` (`fortran_orm_error.h`) | **39 codes**: `FORTRAN_ORM_OK = 0`, `1..31` 1:1 `c_orm_error_t`, `32..38` FFI (`INVALID_HANDLE`, `HANDLE_TABLE_FULL`, `BUFFER_TOO_SMALL`, `INVALID_INDEX`, `INVALID_OPCODE`, `DESCRIPTOR_RANK/TYPE`) | `fortran_orm_error_name` (blank-padded Fortran output buffer) | `FORTRAN_ORM_ERROR_TRUNCATION (26)` / `BUFFER_TOO_SMALL (34)` + `*out_len` / `*out_rows` |

### Coordinated Deterministic OOM Fault-Injection Architecture
- **`fortran-serde`** (`src/fortran_serde_alloc.c`) installs a single countdown hook across **three layers simultaneously**: `fortran-serde` allocations, `cdd-c` (`cdd_json_set_allocation_functions`), and `c-orm` (`c_orm_set_allocators` with `C_ORM_TEST_ALLOCATOR=1`), sweeping every `k = 1..N` allocation failure point under ASan/UBSan.
- **`fortran-orm`** activates `C_ORM_TEST_ALLOCATOR=1` in test builds (`tests/c/test_legacy_f77_cfi_oom.h`) to deterministically exercise every OOM unwind branch across `fortran-orm` and `c-orm`.
- **`fortran-abstract-http`** exposes `FAH_TEST_OOM=1` (`src/ffi/fah_alloc.c`) to verify zero leaks and clean handle teardown on every C89 bridge allocation failure.
- **`cdd-fortran`** uses strictly bounded, leak-free Fortran derived-type value buffers with zero raw C pointers.

---

## 8. Verification, Static Analysis & 100% Quality-Gate Pipeline

Every subproject enforces automated, reproducible verification pipelines spanning formatting, dialect compliance, static analysis, zero-drift FFI codegen, 100% documentation coverage, and 100% function/line/branch test coverage across Linux, macOS, and Windows (where supported).

```mermaid
flowchart LR
    subgraph G1["1. Formatting & Hygiene"]
        F1["clang-format --dry-run --Werror\n(ISO C89 LLVM style)"]
        F2["EditorConfig, UTF-8, LF,\nLine-Length (72/132/140),\nVersion Sync, shellcheck, ruff"]
    end

    subgraph G2["2. Dialect, AST & Static Analysis"]
        A1["12-Era Dialect Auditors\ncheck_fortran_era_compliance.py\nfah_dialect_lint.py + fah_f3_preproc.py"]
        A2["C89 & Zero-Panic Audits\ncppcheck --std=c89\ncheck_enum_returns_clang.py\ncheck_no_panics.py / fah_lint.py"]
        A3["cdd-c Zero-Drift Gate\ngenerate_bindings.sh --check\nregen-ffi.sh + git diff --exit-code"]
    end

    subgraph G3["3. 100.0% Documentation Gate"]
        D1["Doxygen (WARN_AS_ERROR=YES)\nC89 Headers, Sources & Fortran"]
        D2["Fortran & Python Doc Auditors\ndoc_coverage_audit (self-hosted Fortran)\ncheck_fortran_docs.py | fah_doc_check.py\ngenerate_undercovered.py --doc"]
    end

    subgraph G4["4. Execution, Sanitizers & 100% Coverage"]
        T1["Multi-OS CMake/CTest & fpm Matrices\n12-Era Suites + 58 Runnable Examples\n+ ABI Layout & Loopback HTTP Tests"]
        T2["Sanitizers & OOM Sweeps\nASan + UBSan (C89)\n-fcheck=all -fbacktrace (Fortran)"]
        T3["100.0% Fn / Line / Branch Coverage\ngcovr / lcov across C89 & All 12 Eras\n(0 Undercovered Gaps)"]
    end

    G1 --> G2 --> G3 --> G4
```

### Verification & Quality-Tooling Matrix Across Subprojects

| Verification Dimension | `cdd-fortran` | `fortran-serde` | `fortran-abstract-http` | `fortran-orm` |
| :--- | :--- | :--- | :--- | :--- |
| **Strict Compiler Flags** | `-std=f2023 -frecursive -Wall -Wextra -Wpedantic -Werror -Wuse-without-only -fimplicit-none` | C89 `-std=c90 -pedantic -Werror -Wshadow -Wconversion` + per-era Fortran flags | C89 `-std=c89 -pedantic -Werror -Wshadow -Wconversion` + per-era Fortran flags | C89 `-std=c90 -pedantic -Werror` + per-era Fortran flags (+ optional `f2c -A`) |
| **100% Doc Coverage Gate** | `Doxygen` (`HAVE_DOT=NO`) + self-hosted Fortran `doc_coverage_audit` | `Doxygen` + `check_fortran_docs.py` + `generate_undercovered.py --doc` | `Doxygen` + `tools/fah_doc_check.py --check-all` | `Doxygen` + `check_fortran_docs.py` + `generate_undercovered.py --doc` |
| **Dialect & Panic Auditors** | Built-in `cdd_standard` + CI `STOP`/`ERROR STOP` ban + `ruff` + `shellcheck` + `actionlint` | `check_fortran_era_compliance.py` + `check_no_panics.py` + `check_enum_returns_clang.py` + `cppcheck` | `fah_dialect_lint.py` + `fah_f3_preproc.py` + `fah_lint.py` | `check_fortran_era_compliance.py` + `check_enum_returns_clang.py` + `cppcheck` |
| **FFI Zero-Drift Gate** | N/A (100% self-hosted Fortran) | `scripts/generate_bindings.sh --check` | `scripts/regen-ffi.sh && git diff --exit-code generated/` | `scripts/generate_bindings.sh --check` |
| **Sanitizers & Bounds Checks** | `-DENABLE_BOUNDS_CHECK=ON` (`-fcheck=all -fbacktrace`) | `-DFORTRAN_SERDE_ENABLE_ASAN=ON` + 3-layer OOM sweep | `-DFAH_USE_ASAN=ON` (ASan + UBSan) + `FAH_TEST_OOM=1` | `-DFORTRAN_ORM_ENABLE_ASAN=ON` (ASan + UBSan) + `C_ORM_TEST_ALLOCATOR=1` |
| **100% Test Coverage Gate** | `cmake --build build --target coverage` (`lcov` + `scripts/check_coverage.py`) | `bash scripts/run_coverage.sh` (`gcovr`: C89 `604/604` fn, `8509/8509` ln, `5244/5244` br; Fortran `268/268` fn, `1116/1116` ln, `319/319` br) | `sh scripts/run-coverage.sh build-coverage` (unified C89 + 12-era Fortran `gcov`) | `generate_undercovered.py --check --cov-dir build-cov` (`gcovr` 100% fn/ln/br) |
| **Registered CTest Suites** | **13** (12 Fortran + 1 Python) + `fpm test` | **26** (7 C89 + 1 `cdd-c` ABI + 12 Fortran eras + 6 examples) | **14** (2 C89/ABI + 12 Fortran eras vs loopback server) | **67–68** (1 C89/OOM + 1 ABI + 13 Fortran era + 52 examples + optional `f2c`) |

---

## 9. Monorepo Structural Layout

```text
fortran-ecosystem/
├── ARCHITECTURE.md                       # This document — unified ecosystem architecture & 12 Mermaid diagrams
├── README.md                             # Flagship monorepo overview, 12-standard matrix & quickstart
├── USAGE.md                              # Comprehensive build, link, CLI, multi-era & interop handbook
│
├── cdd-fortran/                          # Pure self-hosted Fortran 2018/2023 JSON <-> UDT SDK, CLI & CST sync
│   ├── CMakeLists.txt & fpm.toml         # CMake + Fortran Package Manager manifests
│   ├── Doxyfile                          # Strict Doxygen Fortran doc gate (WARN_AS_ERROR)
│   ├── app/main.f90                      # Standalone cdd-fortran CLI entrypoint
│   ├── src/
│   │   ├── cdd_fortran.f90               # Public SDK facade (Ops 0..3 pure & *_file wrappers)
│   │   ├── core/                         # cdd_{kinds,errors,string,standard,fs}.f90
│   │   ├── json/                         # cdd_json_{tokens,lexer,dom,parser,writer,schema,infer}.f90
│   │   ├── ir/                           # cdd_ir_{types,namemap}.f90
│   │   ├── cst/                          # cdd_cst_{tokens,trivia,lexer,nodes,parser,printer}.f90
│   │   ├── codegen/                      # cdd_{emit_udt,extract_udt,emit_codec,patch_udt}.f90
│   │   └── cli/                          # cdd_cli_{args,runner}.f90
│   ├── test/                             # 12 Fortran suites (incl. doc_coverage_audit.f90) + test_precommit_hooks.py
│   └── scripts/                          # check_coverage.py, format_code.py, precommit_tasks.py, update_coverage_shields.py
│
├── fortran-serde/                        # Universal 4-pillar JSON, Struct/Record, Enum & 5-Dialect SQL Serde
│   ├── CMakeLists.txt, Makefile, fpm.toml, Doxyfile
│   ├── include/                          # 11 C89 headers (fortran_serde_{export,error,alloc,handles,strings,cfi_c89,json,enum,struct,sql,ffi}.h) + fortran/fortran_serde_f77.inc
│   ├── src/                              # 20 strict ISO C89 TUs (100% fn/line/branch covered)
│   ├── ffi/fortran_serde_ffi.json        # Normalized libclang FFI IR
│   ├── generated/                        # Reproducible cdd-c fortran_serde_c.f90, test & fpm.toml
│   ├── fortran/                          # Umbrella fortran_serde.f90 + era/{f57..f2023}/
│   ├── tests/                            # 7 C89 greatest.h suites + 12 Fortran era suites
│   ├── examples/                         # 6 runnable multi-era examples (1957 FORTRAN I .. Fortran 2023)
│   ├── scripts/                          # AST, dialect, doc, panic, FFI-regen, coverage & shield gates
│   └── docs/                             # API_REFERENCE, ENUM_AND_STRUCT_SERDE, ERRORS, MEMORY, SQL_SERDE, STANDARDS_MATRIX
│
├── fortran-abstract-http/                # HTTP/1.1-3, Multipart, OAuth 2.0, WebSockets, SSE & 6 Modalities
│   ├── CMakeLists.txt, Makefile, fpm.toml, Doxyfile
│   ├── include/                          # 9 C89 headers (fah_*.h) + fah77.inc
│   ├── src/
│   │   ├── ffi/                          # 9 ISO C89 bridge TUs (alloc, error, handle_registry, hollerith, f77_strings, cfi_c89, callbacks, c_bridge, fortran_entries)
│   │   ├── legacy/                       # fah_f57.f .. fah_f77.f & fah_f77_strict.f
│   │   ├── f90/, f95/, f2003/, f2008/, f2018/, f2023/
│   │   └── fortran_abstract_http.f90     # Umbrella module
│   ├── generated/                        # Reproducible cdd-c bind_mod, F77 .inc & ABI sizeof shim
│   ├── cmake/fah_f2023_fcstr_polyfill.f90
│   ├── tests/                            # C89 loopback server, bridge & ABI layout suites + 12 dialect suites
│   ├── tools/                            # fah_dialect_lint.py, fah_doc_check.py, fah_f3_preproc.py, fah_lint.py
│   └── scripts/                          # regen-ffi.sh, run-coverage.sh
│
└── fortran-orm/                          # 6-Backend ORM, Scientific Arrays, BIND(C) CRUD & 5-Dialect AST
    ├── CMakeLists.txt, Doxyfile, cmake/FortranStandardsProbe.cmake
    ├── include/                          # fortran_orm_{export,error,types,ffi}.h + fortran/fortran_orm_f77.inc
    ├── src/                              # 12 ISO C89 TUs (db, pool, tx, stmt, matrix, crud, query, ext, str, legacy, f77_bridge, cfi)
    ├── ffi/fortran_orm_ffi.json          # Normalized libclang FFI IR
    ├── generated/                        # Reproducible cdd-c fortran_orm_c.f90, test & fpm.toml
    ├── fortran/                          # Umbrella fortran_orm.f90 + era/{fortran_i..fortran2023}/
    ├── tests/                            # C89 unit/OOM suite + 12 Fortran era suites
    ├── examples/                         # 52 runnable scientific & enterprise examples across all 12 eras
    ├── scripts/                          # header_to_cdd_ir.py, generate_bindings.sh, doc/enum/era/coverage auditors
    └── docs/                             # API_REFERENCE, ERRORS, MEMORY, SCIENTIFIC_ARRAYS, STANDARDS_MATRIX
```

---

## Subproject Architecture References

- [`fortran-serde/ARCHITECTURE.md`](fortran-serde/ARCHITECTURE.md) — 31-bit generational handle layout, dual Offset+SOA reflection internals, `fortran-rest-framework` zero-copy request sequence, and 3-layer OOM fault injection.
- [`fortran-abstract-http/ARCHITECTURE.md`](fortran-abstract-http/ARCHITECTURE.md) — 4096-slot handle registry, pure-C89 `CFI_cdesc_t` shim, `FahPollQueue` vs. `EXTERNAL` callback trampolines, and unified `fah_error_code_t`.
- [`fortran-orm/ARCHITECTURE.md`](fortran-orm/ARCHITECTURE.md) — 5-tier ABI design, `cdd-c` IR pipeline, 1-based indexing guarantees, and blank-padded `CHARACTER` marshaling.
- [`cdd-fortran/README.md`](cdd-fortran/README.md) — Self-hosted Fortran 2023 SDK & CLI overview, 12-standard dialect matrix, CMake/`fpm` builds, and pre-commit quality gates.
