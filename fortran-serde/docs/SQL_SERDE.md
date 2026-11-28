# SQL Serde & `c-orm` / `fortran-orm` Guide

Pillar 4 (`include/fortran_serde_sql.h`, `src/fortran_serde_sql_*.c`) provides bidirectional serialization and hydration between **SQL** and **all four Fortran data shapes** across **five SQL dialects**:

1. `FORTRAN_SERDE_DIALECT_SQLITE` (`0`) — `?1..`, `INSERT ... ON CONFLICT(pk) DO UPDATE SET ...`
2. `FORTRAN_SERDE_DIALECT_POSTGRES` (`1`) — `$1..`, `ANY($1)`, `ON CONFLICT(pk) DO UPDATE SET ...`
3. `FORTRAN_SERDE_DIALECT_MYSQL` (`2`) — `` `ident` ``, `?`, `ON DUPLICATE KEY UPDATE col = VALUES(col)`
4. `FORTRAN_SERDE_DIALECT_DB2` (`3`) — `MERGE INTO tbl USING (VALUES (...)) ...`
5. `FORTRAN_SERDE_DIALECT_ODBC` (`4`) — ANSI `?` positional parameters

---

## Four SQL Target Shapes

### 1. Scalar `<->` SQL
- **Pure SQL Rendering (`fortran_serde_sql_scalar_to_literal`)**: emits dialect-safe literals (`NULL`, exact integers, `%.17g` IEEE-754 floats, `TRUE`/`FALSE`/`1`/`0`, single-quote-escaped strings, and enum wire/int tokens).
- **Live Parameter Binding & Hydration (`fortran_serde_sql_bind_scalar`, `fortran_serde_sql_query_scalar`)**: binds or steps a single row/column into Fortran `INT8..INT64`, `REAL32`/`REAL64`, `DECIMAL`, `LOGICAL`, `CHARACTER`/`A1`/`A4`, or `ENUM` with `out_is_null` tracking and overflow checks.

### 2. Array of Scalar `<->` SQL
- **Predicates (`fortran_serde_sql_render_in_list`)**: emits parameterized `IN (?, ?, ...)` or PostgreSQL `= ANY($1)`.
- **1D Vectors & 2D Column-Major Submatrices (`fortran_serde_sql_matrix_f64`, `fortran_serde_cfi_sql_insert_numeric`)**: zero-copy persists and hydrates `REAL64(ld_rows, n_cols)` submatrices (`ld_rows >= n_rows`) and strided TS-29113 `DIMENSION(..)` slices.
- **Direct `CFI_allocate` Vector Hydration (`fortran_serde_cfi_sql_query_vec_alloc`)**: allocates and populates `ALLOCATABLE` `REAL64(:)` or `INT32(:)` Fortran vectors directly from C.

### 3. Single Struct / Class / Record `<->` SQL
- **DDL Generation & Reverse Parsing (`fortran_serde_sql_struct_to_ddl`, `fortran_serde_sql_ddl_to_struct`)**: generates dialect `CREATE TABLE` DDL from `STRUCT_META` and reverse-hydrates `STRUCT_META` from SQL DDL text.
- **CRUD Execution & Hydration (`fortran_serde_sql_struct_exec_dml`, `fortran_serde_sql_query_struct`)**: executes parameterized `INSERT`, `UPSERT`, `UPDATE`, `DELETE`, and `SELECT` on `TYPE, BIND(C)` structs or legacy `COMMON`/`EQUIVALENCE` slot bindings.

### 4. Array of Struct / Class / Record `<->` SQL
- **Chunked Multi-Row Bulk Persistence (`fortran_serde_sql_struct_array_exec_bulk`, `fortran_serde_cfi_sql_insert_structs`)**: batches `INSERT` / dialect `UPSERT` statements respecting parameter limits across contiguous AOS arrays, strided `CFI_cdesc_t` slices (`dtos(1:N:2)`), and parallel SOA column arrays (`FORTRAN I–95`).
- **Multi-Row Hydration (`fortran_serde_sql_query_struct_array`, `fortran_serde_cfi_hydrate_structs_alloc`)**: hydrates fixed-capacity buffers (with `ROW_COUNT_EXCEEDED` protection), two-pass count + `ALLOCATABLE` arrays (`Fortran 90+`), and single-call `CFI_allocate` `ALLOCATABLE` derived-type arrays (`Fortran 2018–2023`).
