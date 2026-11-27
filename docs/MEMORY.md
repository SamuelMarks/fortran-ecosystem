# Memory Ownership, Handles & OOM Safety

## 1. Unified Allocator & Deterministic OOM Injection (`src/fortran_serde_alloc.c`)

`fortran_serde_alloc_init()` installs custom allocation hooks into **both** `cdd-c` (`cdd_json_set_allocation_functions`) and `c-orm` (`c_orm_set_allocators`), routing every heap allocation across `fortran-serde`, JSON parsing/DOM construction, and SQL statement preparation through one unified allocator.

- **Overflow-Safe Allocation**: `fortran_serde_calloc(count, size, &ptr)` checks `count > (~(size_t)0) / size` before calling `calloc`.
- **Deterministic Fault Injection**: `fortran_serde_fault_inject_after(k)` causes the `k`-th allocation across `fortran-serde` + `cdd-c` + `c-orm` to fail with `FORTRAN_SERDE_ERROR_MEMORY`. `tests/c/test_oom_fault_injection.c` sweeps `k = 1..N` across JSON, Struct, Enum, and SQL workflows under AddressSanitizer to prove zero leaks and zero partial-state corruption.

---

## 2. 31-Bit Generational Handle Lifecycle (`src/fortran_serde_handles.c`)

Every handle (`JSON_VAL`, `JSON_PUSH`, `STRUCT_META`, `RECORD_BINDING`, `ENUM_META`) is encoded as:

```text
Bit 31:    0 (always positive in signed INTEGER*4!)
Bits 28-30: 3-bit Resource Kind Tag (1..5)
Bits 13-27: 15-bit Monotonic Generation Counter (1..32767)
Bits 0-12:  13-bit Slot Index (0..4095)
```

- **Owned vs. Borrowed Handles**:
  - `fortran_serde_handle_register_owned` attaches a destructor (`fortran_serde_handle_dtor_fn`) invoked automatically by `fortran_serde_handle_release` or `fortran_serde_handles_reset_all`.
  - `fortran_serde_handle_register_borrowed` (used by `fortran_serde_json_pointer_get` and `fortran_serde_json_borrow_raw`) wraps a child or external `JSON_Value *` without double-freeing on release and forbids `detach_raw` (`FORTRAN_SERDE_ERROR_OWNERSHIP_VIOLATION`).
- **Fortran 2003+ RAII**:
  - `fserde_json`, `fserde_enum_meta`, `fserde_struct_meta`, and `fserde_sql_session` define `FINAL` subroutines so leaving a `SUBROUTINE`/`BLOCK` scope releases handles and owned `c_orm_db_t *` connections automatically.
- **Fortran 2018+ `CFI_allocate` Arrays**:
  - `ALLOCATABLE` arrays hydrated via `fortran_serde_cfi_sql_query_vec_alloc`, `fortran_serde_cfi_array_from_json`, or `fortran_serde_cfi_hydrate_structs_alloc` are allocated using the Fortran compiler's native TS 29113 `CFI_allocate` runtime routine, so normal Fortran scope exit or `DEALLOCATE(arr)` frees them seamlessly.
