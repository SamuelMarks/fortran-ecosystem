# Enum & Struct Reflection Guide

`fortran-serde` shares a single metadata registry across **JSON**, **OpenAPI 3.2 / Draft 2020-12 Schema**, **`application/x-www-form-urlencoded`**, and **5-dialect SQL**.

---

## Pillar 3: Enum `<->` String (`include/fortran_serde_enum.h`)

1. **Create Descriptor**: `fortran_serde_enum_create(name, name_len, rename_all, case_insensitive, &henum)`
   - Supports all `CddSerdeCaseRule` rules (`NONE`, `LOWERCASE`, `UPPERCASE`, `PASCALCASE`, `CAMELCASE`, `SNAKECASE`, `SCREAMING_SNAKECASE`, `KEBABCASE`, `SCREAMING_KEBABCASE`, `TRAINCASE`).
2. **Register Variants & Attributes**:
   - `fortran_serde_enum_add_variant`: source identifier, `INTEGER` value, optional explicit `@serde(rename = "...")`, and `@serde(skip)`.
   - `fortran_serde_enum_add_alias`: up to 8 deserialization aliases per variant.
   - `fortran_serde_enum_set_other_fallback`: `@serde(other)` catch-all variant for forward-compatible REST clients.
3. **Convert**:
   - `fortran_serde_enum_to_str` / `fortran_serde_enum_from_str` (`CHARACTER`)
   - `fortran_serde_enum_to_str_ptr` (zero-copy `const char *` for `C_F_STRPOINTER`)
   - `fortran_serde_enum_vec_to_str_arr` / `fortran_serde_enum_vec_from_str_arr` (batch 1D array codecs)
   - `fortran_serde_enum_to_json_schema` (OpenAPI 3.2 `{"type":"string","enum":[...]}`)

---

## Pillar 2: Struct / Class / Record Reflection (`include/fortran_serde_struct.h`)

### Offset-Based `TYPE, BIND(C)` & DEC `RECORD` (`Fortran 77–2023`)
Compute exact field offsets via `fserde_byte_offset(C_LOC(proto), C_LOC(proto%field))` (or `FS7OFF(DREC, DREC.FIELD, IOFF, IERR)` in DEC FORTRAN 77) and register fields with `fortran_serde_struct_add_field`.

### Slot & SOA Binding (`FORTRAN I–Fortran 95`)
Pass `byte_offset = -1` when registering fields on `STRUCT_META`, create a `RECORD_BINDING` via `fortran_serde_record_create(hmeta, &hrec)`, and bind `COMMON`, `EQUIVALENCE`, or parallel `DIMENSION` column arrays with `fortran_serde_record_bind_slot(hrec, field_idx, data_ptr, byte_cap, elem_stride)`.

### Supported Field Attributes (`@serde` Parity)
- `fortran_serde_struct_field_set_serde`: explicit wire rename, `skip`, `skip_serializing`, `skip_deserializing`, `skip_if_zero_or_empty`, `flatten`, `nullable`, and JSON scalar default value.
- `fortran_serde_struct_field_add_alias`: alternative JSON keys / SQL column names.
- `fortran_serde_struct_field_set_ref`: link `ENUM_META` (string or integer wire mode) or nested child `STRUCT_META`.
- `fortran_serde_struct_field_set_sql`: `PRIMARY KEY`, `AUTOINCREMENT`, explicit column name, and custom SQL type override.
