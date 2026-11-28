# 12-Standard FORTRAN / Fortran Dialect Matrix (`1957–2023`)

`fortran-serde` provides native, era-authentic SDK modules for all **12 historical and ISO Fortran standards**, continuously audited by [`check_fortran_era_compliance.py`](../scripts/check_fortran_era_compliance.py) and compiled under strict `-Werror` flags.

| # | Standard | Year | SDK File(s) | ABI Tier | Card / Form | String Representation | Struct / Record Representation | Enum Representation |
| :-: | :--- | :-: | :--- | :-: | :--- | :--- | :--- | :--- |
| 1 | **FORTRAN (I)** | 1957 | `fortran/era/f57/fsrd57.f` | Tier 1 (`IFSRDF`) | Fixed 72-col | Unpacked `A1` `INTEGER` ASCII codes | `DIMENSION` + `EQUIVALENCE` + SOA | `INTEGER` literals + 3-way arithmetic `IF` |
| 2 | **FORTRAN II** | 1958 | `fortran/era/f58/fsrd58.f` | Tier 1 (`FSR*`) | Fixed 72-col | Unpacked `A1` `INTEGER` arrays | Blank/named `COMMON /FSR2CM/` + SOA | `SUBROUTINE` `INTEGER` codes |
| 3 | **FORTRAN III** | 1958–61 | `fortran/era/f60/fsrd60.f` | Tier 1 (`FSR*` + `IFSRDB`) | Fixed 72-col | 4-char `A4` Hollerith words | `COMMON` + `IFSRDB` boolean bitmasks | `INTEGER` <-> `A4` Hollerith |
| 4 | **FORTRAN IV** | 1962 | `fortran/era/f62/fsrd62.f` | Tier 1 (`FSR*`) | Fixed 72-col | `DATA` `nH` `A4` Hollerith | `BLOCK DATA FSR4BD` + `LOGICAL` + `DOUBLE PRECISION` `COMMON` | `DATA`-initialized `INTEGER` constants |
| 5 | **FORTRAN 66** | 1966 | `fortran/era/f66/fsrd66.f` | Tier 1 (`FSR*`) | Fixed 72-col (ANSI X3.9-1966) | Strict `nH` `A1`/`A4` Hollerith | ANSI `COMMON` + 1-trip-safe `DO` SOA | ANSI `INTEGER` constants <-> `A4` |
| 6 | **FORTRAN 77** | 1978 | `fortran/era/f77/fsrd77.f`, `include/fortran/fortran_serde_f77.inc` | Tier 2 (`FS7*`) | Fixed 72-col (ANSI X3.9-1978) | Native `CHARACTER*(*)` (hidden length) | `COMMON` SOA + DEC `STRUCTURE`/`RECORD`/`UNION` | `INTEGER PARAMETER` constants |
| 7 | **Fortran 90** | 1991 | `fortran/era/f90/fortran_serde_f90.f90` | Tier 3 (`fserde_f90_*`) | Free-form | `CHARACTER(LEN=*)` + `TRIM` | Encapsulated `TYPE` handles + `ALLOCATABLE` SOA | Overloaded `INTERFACE` generics |
| 8 | **Fortran 95** | 1997 | `fortran/era/f95/fortran_serde_f95.f95` | Tier 3 (`-std=f95`) | Free-form | `PURE`/`ELEMENTAL` `CHARACTER` arrays | Default-initialized `TYPE` (`= 0`) + `FORALL` | `PURE ELEMENTAL` N-D array enum tables |
| 9 | **Fortran 2003** | 2004 | `fortran/era/f2003/fortran_serde_f2003.f90` | Tier 4 (`BIND(C)`) | Free-form (`-std=f2003`) | `CHARACTER(LEN=:), ALLOCATABLE` | OOP `CLASS` (`FINAL` RAII) + `TYPE, BIND(C)` `C_LOC` | `ENUM, BIND(C)` |
| 10 | **Fortran 2008** | 2010 | `fortran/era/f2008/fortran_serde_f2008.f90` + `_smod.f90` | Tier 4 (`-std=f2008`) | Free-form (`MODULE` + `SUBMODULE`) | `CHARACTER(LEN=*)` `CONTIGUOUS` arrays | `CONTIGUOUS` zero-copy struct arrays & 2D submatrices | Vectorized `CONTIGUOUS` enum arrays |
| 11 | **Fortran 2018** | 2018 | `fortran/era/f2018/fortran_serde_f2018.f90` | Tier 5 (`CFI_cdesc_t`) | Free-form (`-std=f2018`) | Direct `CHARACTER(KIND=C_CHAR, LEN=*)` descriptor | `DIMENSION(..)` strided slices + `CFI_allocate` `ALLOCATABLE` structs | `CFI_cdesc_t` enum & struct descriptors |
| 12 | **Fortran 2023** | 2023 | `fortran/era/f2023/fortran_serde_f2023.f90`, `fortran/fortran_serde.f90` | Tier 5 (`-std=f2023`) | Free-form (`-std=f2023`) | `F_C_STRING(..., ASIS=)` + zero-copy `C_F_STRPOINTER` views | `TYPE, BIND(C)` + RFC 6902 live struct patching | Strongly-typed `ENUMERATION TYPE` + `SIMPLE` |

---

## Automated Dialect Compliance Rules (`scripts/check_fortran_era_compliance.py`)

- **Eras 1–6 (`FORTRAN I` .. `FORTRAN 77`)**:
  - Strict 72-column punch-card width (`<= 72` chars), zero tab characters, numeric-only columns `1–5` statement labels, maximum 6-character identifiers, and zero underscores (`_`).
  - **FORTRAN (I)** additionally forbids `SUBROUTINE`, `CALL`, `COMMON`, `BLOCK`, `DATA`, `LOGICAL`, `CHARACTER`, `PARAMETER`, `IMPLICIT`, `MODULE`, `THEN`, `ENDIF`.
  - **FORTRAN II / III** forbid `LOGICAL`, `CHARACTER`, `PARAMETER`, `IMPLICIT`, `MODULE`, `THEN`, `ENDIF` (`FORTRAN II` also forbids `DATA`).
  - **FORTRAN IV / 66** forbid `CHARACTER`, `PARAMETER`, `IMPLICIT`, `MODULE`, `THEN`, `ENDIF` (`FORTRAN 66` also forbids `SAVE` and `INCLUDE`).
  - **FORTRAN 77** forbids `MODULE`, `CONTAINS`, `ALLOCATABLE`, `POINTER`, `INTENT`, `INTERFACE`, `USE`.
- **Eras 7–8 (`Fortran 90` & `Fortran 95`)**:
  - Maximum 31-character identifiers; `Fortran 90` forbids `PURE`, `ELEMENTAL`, `FORALL`, `ISO_C_BINDING`, `CLASS`, `SUBMODULE`; `Fortran 95` forbids `ISO_C_BINDING`, `CLASS`, `FINAL`, `SUBMODULE`, `CONTIGUOUS`.
