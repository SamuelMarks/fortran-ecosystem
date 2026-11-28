# Undercovered Code Ledger

Generated automatically by `scripts/generate_undercovered.py` via `gcovr` (`--fail-under-function 100 --fail-under-line 100 --fail-under-branch 100` across both ISO C89 and all 12 Fortran eras), Doxygen XML (`WARN_AS_ERROR=YES`), `scripts/check_fortran_docs.py`, and 12-era CTest execution.

## Summary

| Layer | Functions | Lines | Branches | Status |
| :--- | ---: | ---: | ---: | :--- |
| **C89 Core, 4 Pillars & Legacy/CFI Bridges (`src/*.c`)** | **100.0%** (`604 / 604`) | **100.0%** (`8509 / 8509`) | **100.0%** (`5244 / 5244`) | **PASS (0 gaps)** |
| **Fortran Standard Matrix (`FORTRAN I` .. `Fortran 2023` + `generated/`)** | **100.0%** (`268 / 268`) | **100.0%** (`1116 / 1116`) | **100.0%** (`319 / 319`) | **PASS (0 gaps)** |
| **Documentation Coverage (C89 `include/`+`src/`, Fortran & Python)** | **100.0%** | **100.0%** | **100.0%** | **PASS (0 gaps)** |

## Undercovered Files (< 100% Test Coverage)

*(None. All 20 ISO C89 translation units and all 12 FORTRAN / Fortran standard era modules + `cdd-c` generated bindings achieve 100.0% coverage.)*

## Fully Covered Files (100.0% Function, Line & Branch Coverage)

- [x] `src/fortran_serde_alloc.c` — **Functions:** 16/16 (100.0%) | **Lines:** 126/126 (100.0%) | **Branches:** 56/56 (100.0%)
- [x] `src/fortran_serde_cfi.c` — **Functions:** 9/9 (100.0%) | **Lines:** 315/315 (100.0%) | **Branches:** 172/172 (100.0%)
- [x] `src/fortran_serde_cfi_c89.c` — **Functions:** 5/5 (100.0%) | **Lines:** 84/84 (100.0%) | **Branches:** 70/70 (100.0%)
- [x] `src/fortran_serde_enum.c` — **Functions:** 25/25 (100.0%) | **Lines:** 516/516 (100.0%) | **Branches:** 302/302 (100.0%)
- [x] `src/fortran_serde_error.c` — **Functions:** 7/7 (100.0%) | **Lines:** 49/49 (100.0%) | **Branches:** 30/30 (100.0%)
- [x] `src/fortran_serde_f77_bridge.c` — **Functions:** 207/207 (100.0%) | **Lines:** 528/528 (100.0%) | **Branches:** 452/452 (100.0%)
- [x] `src/fortran_serde_handles.c` — **Functions:** 11/11 (100.0%) | **Lines:** 147/147 (100.0%) | **Branches:** 78/78 (100.0%)
- [x] `src/fortran_serde_json_dom.c` — **Functions:** 55/55 (100.0%) | **Lines:** 696/696 (100.0%) | **Branches:** 338/338 (100.0%)
- [x] `src/fortran_serde_json_parse.c` — **Functions:** 17/17 (100.0%) | **Lines:** 245/245 (100.0%) | **Branches:** 92/92 (100.0%)
- [x] `src/fortran_serde_json_rfc.c` — **Functions:** 21/21 (100.0%) | **Lines:** 483/483 (100.0%) | **Branches:** 308/308 (100.0%)
- [x] `src/fortran_serde_legacy.c` — **Functions:** 113/113 (100.0%) | **Lines:** 695/695 (100.0%) | **Branches:** 570/570 (100.0%)
- [x] `src/fortran_serde_sql_core.c` — **Functions:** 22/22 (100.0%) | **Lines:** 369/369 (100.0%) | **Branches:** 168/168 (100.0%)
- [x] `src/fortran_serde_sql_scalar.c` — **Functions:** 7/7 (100.0%) | **Lines:** 451/451 (100.0%) | **Branches:** 287/287 (100.0%)
- [x] `src/fortran_serde_sql_scalar_array.c` — **Functions:** 6/6 (100.0%) | **Lines:** 416/416 (100.0%) | **Branches:** 264/264 (100.0%)
- [x] `src/fortran_serde_sql_struct.c` — **Functions:** 9/9 (100.0%) | **Lines:** 769/769 (100.0%) | **Branches:** 435/435 (100.0%)
- [x] `src/fortran_serde_sql_struct_array.c` — **Functions:** 4/4 (100.0%) | **Lines:** 437/437 (100.0%) | **Branches:** 292/292 (100.0%)
- [x] `src/fortran_serde_strings.c` — **Functions:** 12/12 (100.0%) | **Lines:** 190/190 (100.0%) | **Branches:** 120/120 (100.0%)
- [x] `src/fortran_serde_struct_json.c` — **Functions:** 18/18 (100.0%) | **Lines:** 799/799 (100.0%) | **Branches:** 544/544 (100.0%)
- [x] `src/fortran_serde_struct_meta.c` — **Functions:** 25/25 (100.0%) | **Lines:** 567/567 (100.0%) | **Branches:** 298/298 (100.0%)
- [x] `src/fortran_serde_struct_patch_form.c` — **Functions:** 15/15 (100.0%) | **Lines:** 627/627 (100.0%) | **Branches:** 368/368 (100.0%)
- [x] `fortran/era/f2003/fortran_serde_f2003.f90` — **Functions:** 46/46 (100.0%) | **Lines:** 198/198 (100.0%) | **Branches:** 64/64 (100.0%)
- [x] `fortran/era/f2008/fortran_serde_f2008_smod.f90` — **Functions:** 8/8 (100.0%) | **Lines:** 54/54 (100.0%) | **Branches:** 14/14 (100.0%)
- [x] `fortran/era/f2018/fortran_serde_f2018.f90` — **Functions:** 12/12 (100.0%) | **Lines:** 44/44 (100.0%) | **Branches:** 24/24 (100.0%)
- [x] `fortran/era/f2023/fortran_serde_f2023.f90` — **Functions:** 13/13 (100.0%) | **Lines:** 55/55 (100.0%) | **Branches:** 26/26 (100.0%)
- [x] `fortran/era/f57/fsrd57.f` — **Functions:** 4/4 (100.0%) | **Lines:** 39/39 (100.0%) | **Branches:** 26/26 (100.0%)
- [x] `fortran/era/f58/fsrd58.f` — **Functions:** 18/18 (100.0%) | **Lines:** 107/107 (100.0%) | **Branches:** 12/12 (100.0%)
- [x] `fortran/era/f60/fsrd60.f` — **Functions:** 19/19 (100.0%) | **Lines:** 78/78 (100.0%) | **Branches:** 4/4 (100.0%)
- [x] `fortran/era/f62/fsrd62.f` — **Functions:** 14/14 (100.0%) | **Lines:** 81/81 (100.0%) | **Branches:** 36/36 (100.0%)
- [x] `fortran/era/f66/fsrd66.f` — **Functions:** 7/7 (100.0%) | **Lines:** 67/67 (100.0%) | **Branches:** 25/25 (100.0%)
- [x] `fortran/era/f77/fsrd77.f` — **Functions:** 25/25 (100.0%) | **Lines:** 84/84 (100.0%) | **Branches:** 10/10 (100.0%)
- [x] `fortran/era/f90/fortran_serde_f90.f90` — **Functions:** 33/33 (100.0%) | **Lines:** 123/123 (100.0%) | **Branches:** 40/40 (100.0%)
- [x] `fortran/era/f95/fortran_serde_f95.f95` — **Functions:** 7/7 (100.0%) | **Lines:** 62/62 (100.0%) | **Branches:** 38/38 (100.0%)
- [x] `generated/fortran_serde_c.f90` — **Functions:** 62/62 (100.0%) | **Lines:** 124/124 (100.0%) | **Branches:** 0/0 (100.0%)
