/**
 * @file test_pillar4_sql_serde.c
 * @brief Phase 9.1 ISO C89 unit suite for Pillar 4 (To/Fro SQL &
 * `{Scalar | Scalar[] | Struct/Class/Record | Struct/Class/Record[]}`) across
 * all 5 SQL dialects (`SQLite`, `PostgreSQL`, `MySQL`, `IBM Db2`, `ODBC 3.52`)
 * plus live SQLite `:memory:` execution, EBCDIC transcoding, DDL reverse
 * parsing, projection ASTs, `hydrate_router` dispatch, mock driver failure
 * paths, and deterministic OOM fault injection.
 */

/* clang-format off */
#include "fortran_serde_ffi.h"
#include "fortran_serde_sql_internal.h"
#include "c_orm_db.h"
#include "abstract_struct.h"
#include "greatest.h"
#include <math.h>
#include <stddef.h>
#include <stdlib.h>
#include <string.h>
/* clang-format on */

/**
 * @brief Sensor POD struct used across 5-dialect DDL, DML, and array tests.
 */
typedef struct sensor_pod {
  /** @brief Primary key identifier. */
  fortran_serde_i32_t id;
  /** @brief Enumerated sensor state. */
  fortran_serde_i32_t state;
  /** @brief Floating-point reading. */
  double reading;
  /** @brief Blank-padded fixed-width label. */
  char label[12];
} sensor_pod_t;

/**
 * @brief Nested child POD struct used for JSON-in-SQL struct columns.
 */
typedef struct child_pod {
  /** @brief Child integer payload. */
  fortran_serde_i32_t x;
} child_pod_t;

/**
 * @brief Composite POD struct exercising all scalar, string, Hollerith,
 * complex, decimal, enum, nested struct, vector, null-flag, and skip fields.
 */
typedef struct complex_row_pod {
  /** @brief Primary key identifier. */
  fortran_serde_i32_t id;
  /** @brief 8-bit integer field. */
  fortran_serde_i8_t i8v;
  /** @brief 16-bit integer field. */
  fortran_serde_i16_t i16v;
  /** @brief 64-bit integer field. */
  fortran_serde_i64_t i64v;
  /** @brief 128-bit integer field. */
  fortran_serde_i128_t i128v;
  /** @brief 32-bit float field. */
  float f32v;
  /** @brief 64-bit double field. */
  double f64v;
  /** @brief 32-bit logical boolean field. */
  fortran_serde_i32_t boolv;
  /** @brief Blank-padded Fortran string field. */
  char fstrv[8];
  /** @brief NUL-terminated C string field. */
  char cstrv[8];
  /** @brief Unpacked A1 character array field. */
  fortran_serde_i32_t a1v[4];
  /** @brief Packed A4 Hollerith array field. */
  fortran_serde_i32_t a4v[2];
  /** @brief 128-bit complex field. */
  fortran_serde_complex128_t z128v;
  /** @brief 38-digit fixed-point decimal field. */
  fortran_serde_decimal_t decv;
  /** @brief Enumerated field. */
  fortran_serde_i32_t enumv;
  /** @brief Nested child struct field. */
  child_pod_t nested;
  /** @brief Fixed-capacity integer vector field. */
  fortran_serde_i32_t vi32[4];
  /** @brief Active count for `vi32`. */
  fortran_serde_i32_t vi32_cnt;
  /** @brief Null indicator for `vi32`. */
  fortran_serde_i32_t vi32_null;
  /** @brief Fixed-capacity double vector field. */
  double vf64[4];
  /** @brief Active count for `vf64`. */
  fortran_serde_i32_t vf64_cnt;
  /** @brief Null indicator for `vf64`. */
  fortran_serde_i32_t vf64_null;
  /** @brief Null indicator for `nested`. */
  fortran_serde_i32_t nested_null;
  /** @brief Null indicator for required `f64v`. */
  fortran_serde_i32_t req_null;
  /** @brief Field skipped in both serialization and deserialization. */
  fortran_serde_i32_t skip_both;
  /** @brief Field skipped in serialization only. */
  fortran_serde_i32_t skip_s;
  /** @brief Field skipped in deserialization only. */
  fortran_serde_i32_t skip_d;
} complex_row_pod_t;

/**
 * @brief Configurable behavior state for the mock `c_orm_driver_vtable_t`.
 */
typedef struct mock_db_cfg {
  /** @brief Return status for `disconnect`. */
  c_orm_error_t disconnect_rc;
  /** @brief Default return status for `prepare`. */
  c_orm_error_t prepare_rc;
  /** @brief Number of `prepare` invocations observed. */
  int prepare_calls;
  /** @brief 1-based `prepare` call index that should fail (`0` = disabled). */
  int prepare_fail_at;
  /** @brief Return status for `bind_*` callbacks. */
  c_orm_error_t bind_rc;
  /** @brief Default return status for `step`. */
  c_orm_error_t step_rc;
  /** @brief Number of `step` invocations observed. */
  int step_calls;
  /** @brief 1-based `step` call index that should fail (`0` = disabled). */
  int step_fail_at;
  /** @brief Remaining rows to emit before end-of-cursor. */
  int rows_avail;
  /** @brief Return status for `reset`. */
  c_orm_error_t reset_rc;
  /** @brief Return status for `finalize`. */
  c_orm_error_t finalize_rc;
  /** @brief Return status for `is_null`. */
  c_orm_error_t is_null_rc;
  /** @brief Null indicator output when `is_null_rc == C_ORM_OK`. */
  int is_null_val;
  /** @brief Return status for `get_column_count`. */
  c_orm_error_t col_cnt_rc;
  /** @brief Column count output when `col_cnt_rc == C_ORM_OK`. */
  int col_cnt_val;
  /** @brief Return status for `get_column_name`. */
  c_orm_error_t col_name_rc;
  /** @brief Column name table returned by `get_column_name`. */
  const char *col_names[4];
  /** @brief Return status for `get_string`. */
  c_orm_error_t get_str_rc;
  /** @brief String pointer returned by `get_string`. */
  const char *get_str_val;
  /** @brief Return status for `get_int64`. */
  c_orm_error_t get_i64_rc;
  /** @brief Integer value returned by `get_int64`. */
  int64_t get_i64_val;
  /** @brief Return status for `get_double`. */
  c_orm_error_t get_f64_rc;
  /** @brief Double value returned by `get_double`. */
  double get_f64_val;
} mock_db_cfg_t;

/** @brief Active mock driver configuration. */
static mock_db_cfg_t g_mcfg;

/** @brief Sentinel address used for mock `c_orm_query_t *` and handle slots. */
static int g_dummy_stmt;

/**
 * @brief Mock `disconnect` driver callback.
 *
 * @param[in] db Mock database connection.
 * @return Configured `g_mcfg.disconnect_rc`.
 */
static c_orm_error_t mock_disconnect(c_orm_db_t *db) {
  (void)db;
  return g_mcfg.disconnect_rc;
}

/**
 * @brief Mock `prepare` driver callback.
 *
 * @param[in] db Mock database connection.
 * @param[in] sql SQL statement string.
 * @param[out] out_q Receives dummy query handle on success.
 * @return `C_ORM_OK` or configured failure status.
 */
static c_orm_error_t mock_prepare(c_orm_db_t *db, const char *sql,
                                  c_orm_query_t **out_q) {
  (void)db;
  (void)sql;
  g_mcfg.prepare_calls++;
  if (g_mcfg.prepare_fail_at > 0 &&
      g_mcfg.prepare_calls == g_mcfg.prepare_fail_at) {
    *out_q = NULL;
    return C_ORM_ERROR_SQL;
  }
  if (g_mcfg.prepare_rc != C_ORM_OK) {
    *out_q = NULL;
    return g_mcfg.prepare_rc;
  }
  *out_q = (c_orm_query_t *)(void *)&g_dummy_stmt;
  return C_ORM_OK;
}

/**
 * @brief Mock `bind_int64` driver callback.
 *
 * @param[in] q Prepared query handle.
 * @param[in] idx 1-based parameter ordinal.
 * @param[in] v Bound 64-bit integer value.
 * @return Configured `g_mcfg.bind_rc`.
 */
static c_orm_error_t mock_bind_i64(c_orm_query_t *q, int idx, int64_t v) {
  (void)q;
  (void)idx;
  (void)v;
  return g_mcfg.bind_rc;
}

/**
 * @brief Mock `bind_double` driver callback.
 *
 * @param[in] q Prepared query handle.
 * @param[in] idx 1-based parameter ordinal.
 * @param[in] v Bound double value.
 * @return Configured `g_mcfg.bind_rc`.
 */
static c_orm_error_t mock_bind_f64(c_orm_query_t *q, int idx, double v) {
  (void)q;
  (void)idx;
  (void)v;
  return g_mcfg.bind_rc;
}

/**
 * @brief Mock `bind_string` driver callback.
 *
 * @param[in] q Prepared query handle.
 * @param[in] idx 1-based parameter ordinal.
 * @param[in] v Bound NUL-terminated string value.
 * @return Configured `g_mcfg.bind_rc`.
 */
static c_orm_error_t mock_bind_str(c_orm_query_t *q, int idx, const char *v) {
  (void)q;
  (void)idx;
  (void)v;
  return g_mcfg.bind_rc;
}

/**
 * @brief Mock `bind_null` driver callback.
 *
 * @param[in] q Prepared query handle.
 * @param[in] idx 1-based parameter ordinal.
 * @return Configured `g_mcfg.bind_rc`.
 */
static c_orm_error_t mock_bind_null(c_orm_query_t *q, int idx) {
  (void)q;
  (void)idx;
  return g_mcfg.bind_rc;
}

/**
 * @brief Mock `step` driver callback.
 *
 * @param[in] q Prepared query handle.
 * @param[out] out_has_row Receives `1` when a row is available, else `0`.
 * @return `C_ORM_OK` or configured failure status.
 */
static c_orm_error_t mock_step(c_orm_query_t *q, int *out_has_row) {
  (void)q;
  g_mcfg.step_calls++;
  if (g_mcfg.step_fail_at > 0 && g_mcfg.step_calls == g_mcfg.step_fail_at) {
    return C_ORM_ERROR_STEP;
  }
  if (g_mcfg.step_rc != C_ORM_OK) {
    return g_mcfg.step_rc;
  }
  if (g_mcfg.rows_avail > 0) {
    g_mcfg.rows_avail--;
    *out_has_row = 1;
  } else {
    *out_has_row = 0;
  }
  return C_ORM_OK;
}

/**
 * @brief Mock `is_null` driver callback.
 *
 * @param[in] q Prepared query handle.
 * @param[in] idx 0-based column index.
 * @param[out] out_n Receives `g_mcfg.is_null_val`.
 * @return `C_ORM_OK` or configured `g_mcfg.is_null_rc`.
 */
static c_orm_error_t mock_is_null(c_orm_query_t *q, int idx, int *out_n) {
  (void)q;
  (void)idx;
  if (g_mcfg.is_null_rc != C_ORM_OK) {
    return g_mcfg.is_null_rc;
  }
  *out_n = g_mcfg.is_null_val;
  return C_ORM_OK;
}

/**
 * @brief Mock `get_string` driver callback.
 *
 * @param[in] q Prepared query handle.
 * @param[in] idx 0-based column index.
 * @param[out] out_s Receives `g_mcfg.get_str_val`.
 * @return `C_ORM_OK` or configured `g_mcfg.get_str_rc`.
 */
static c_orm_error_t mock_get_str(c_orm_query_t *q, int idx,
                                  const char **out_s) {
  (void)q;
  (void)idx;
  if (g_mcfg.get_str_rc != C_ORM_OK) {
    return g_mcfg.get_str_rc;
  }
  *out_s = g_mcfg.get_str_val;
  return C_ORM_OK;
}

/**
 * @brief Mock `get_int64` driver callback.
 *
 * @param[in] q Prepared query handle.
 * @param[in] idx 0-based column index.
 * @param[out] out_v Receives `g_mcfg.get_i64_val`.
 * @return `C_ORM_OK` or configured `g_mcfg.get_i64_rc`.
 */
static c_orm_error_t mock_get_i64(c_orm_query_t *q, int idx, int64_t *out_v) {
  (void)q;
  (void)idx;
  if (g_mcfg.get_i64_rc != C_ORM_OK) {
    return g_mcfg.get_i64_rc;
  }
  *out_v = g_mcfg.get_i64_val;
  return C_ORM_OK;
}

/**
 * @brief Mock `get_double` driver callback.
 *
 * @param[in] q Prepared query handle.
 * @param[in] idx 0-based column index.
 * @param[out] out_v Receives `g_mcfg.get_f64_val`.
 * @return `C_ORM_OK` or configured `g_mcfg.get_f64_rc`.
 */
static c_orm_error_t mock_get_f64(c_orm_query_t *q, int idx, double *out_v) {
  (void)q;
  (void)idx;
  if (g_mcfg.get_f64_rc != C_ORM_OK) {
    return g_mcfg.get_f64_rc;
  }
  *out_v = g_mcfg.get_f64_val;
  return C_ORM_OK;
}

/**
 * @brief Mock `finalize` driver callback.
 *
 * @param[in] q Prepared query handle.
 * @return Configured `g_mcfg.finalize_rc`.
 */
static c_orm_error_t mock_finalize(c_orm_query_t *q) {
  (void)q;
  return g_mcfg.finalize_rc;
}

/**
 * @brief Mock `reset` driver callback.
 *
 * @param[in] q Prepared query handle.
 * @return Configured `g_mcfg.reset_rc`.
 */
static c_orm_error_t mock_reset(c_orm_query_t *q) {
  (void)q;
  return g_mcfg.reset_rc;
}

/**
 * @brief Mock `get_column_count` driver callback.
 *
 * @param[in] q Prepared query handle.
 * @param[out] out_c Receives `g_mcfg.col_cnt_val`.
 * @return `C_ORM_OK` or configured `g_mcfg.col_cnt_rc`.
 */
static c_orm_error_t mock_col_cnt(c_orm_query_t *q, int *out_c) {
  (void)q;
  if (g_mcfg.col_cnt_rc != C_ORM_OK) {
    return g_mcfg.col_cnt_rc;
  }
  *out_c = g_mcfg.col_cnt_val;
  return C_ORM_OK;
}

/**
 * @brief Mock `get_column_name` driver callback.
 *
 * @param[in] q Prepared query handle.
 * @param[in] idx 0-based column index.
 * @param[out] out_n Receives `g_mcfg.col_names[idx]`.
 * @return `C_ORM_OK` or configured `g_mcfg.col_name_rc`.
 */
static c_orm_error_t mock_col_name(c_orm_query_t *q, int idx,
                                   const char **out_n) {
  (void)q;
  if (g_mcfg.col_name_rc != C_ORM_OK) {
    return g_mcfg.col_name_rc;
  }
  *out_n = (idx >= 0 && idx < 4) ? g_mcfg.col_names[idx] : NULL;
  return C_ORM_OK;
}

/**
 * @brief Resets `g_mcfg` and wires `db` to the mock driver `vt`.
 *
 * @param[out] db Mock `c_orm_db_t` instance to initialize.
 * @param[out] vt Mock `c_orm_driver_vtable_t` table to populate.
 */
static void mock_db_init(c_orm_db_t *db, c_orm_driver_vtable_t *vt) {
  memset(&g_mcfg, 0, sizeof(g_mcfg));
  memset(db, 0, sizeof(*db));
  memset(vt, 0, sizeof(*vt));
  vt->disconnect = mock_disconnect;
  vt->prepare = mock_prepare;
  vt->bind_int64 = mock_bind_i64;
  vt->bind_double = mock_bind_f64;
  vt->bind_string = mock_bind_str;
  vt->bind_null = mock_bind_null;
  vt->step = mock_step;
  vt->is_null = mock_is_null;
  vt->get_string = mock_get_str;
  vt->get_int64 = mock_get_i64;
  vt->get_double = mock_get_f64;
  vt->finalize = mock_finalize;
  vt->reset = mock_reset;
  vt->get_column_count = mock_col_cnt;
  vt->get_column_name = mock_col_name;
  db->vtable = vt;
}

/**
 * @brief Exhausts all free slots in the global 31-bit handle table.
 *
 * @param[out] handles Array storing registered borrowed handles.
 * @param[in] max_cap Capacity of `handles`.
 * @return Count of handles registered prior to table exhaustion.
 */
static int fill_handle_table(fortran_serde_i32_t *handles, int max_cap) {
  int n = 0;
  while (n < max_cap) {
    fortran_serde_i32_t h = 0;
    fortran_serde_error_t rc = fortran_serde_handle_register_const(
        &g_dummy_stmt, FORTRAN_SERDE_HTAG_JSON_VAL, &h);
    if (rc != FORTRAN_SERDE_OK) {
      break;
    }
    handles[n++] = h;
  }
  return n;
}

/**
 * @brief Releases all borrowed handles previously acquired by
 * `fill_handle_table`.
 *
 * @param[in] handles Array of handle IDs.
 * @param[in] n Number of handles to release.
 * @return `FORTRAN_SERDE_OK` or first release error.
 */
static fortran_serde_error_t
drain_handle_table(const fortran_serde_i32_t *handles, int n) {
  int i;
  fortran_serde_error_t rc = FORTRAN_SERDE_OK;
  for (i = 0; i < n; i++) {
    rc = fortran_serde_error_keep(rc, fortran_serde_handle_release(handles[i]));
  }
  return rc;
}

/**
 * @brief Verifies baseline scalar SQL formatting/hydration, EBCDIC CCSID 37
 * transcoding, 1D scalar vectors, `IN` / `= ANY($1)` predicates, single-column
 * vector codecs, and 2D column-major submatrices.
 *
 * @return Greatest test status.
 */
TEST test_sql_scalar_ebcdic_and_scalar_arrays(void) {
  void *db = NULL, *unwrapped = NULL;
  fortran_serde_i32_t hp = 0, pcnt = 0, is_n = 0, v32 = 0, hproj = 0, pcols = 0;
  fortran_serde_i8_t v8 = 0;
  fortran_serde_i64_t v64 = 0;
  double vf = 0.0;
  fortran_serde_decimal_t dec_in, dec_out;
  char lit[128], sbuf[64];
  unsigned char ebcdic[12];
  fortran_serde_u32_t olen = 0u;
  fortran_serde_i32_t vec_in[4] = {10, 20, 30, 40};
  fortran_serde_i32_t nulls_in[4] = {0, 1, 0, 0};
  fortran_serde_i32_t vec_out[4] = {0, 0, 0, 0};
  fortran_serde_i32_t nulls_out[4] = {0, 0, 0, 0};
  double dvec[3] = {1.25, -2.5, 8.0}, dvec_out[3];
  /* Submatrix ld_rows=3, active 2x2 */
  double mat_in[6] = {11.0, 22.0, 999.0, 33.0, 44.0, 888.0};
  double mat_out[6] = {0.0, 0.0, 0.0, 0.0, 0.0, 0.0};
  fortran_serde_i32_t cnt = 0;
  int m;

  ASSERT_EQ(FORTRAN_SERDE_OK, fortran_serde_alloc_init());
  ASSERT_EQ(FORTRAN_SERDE_OK, fortran_serde_sql_db_open(":memory:", 8u, &db));
  ASSERT_EQ(FORTRAN_SERDE_OK,
            fortran_serde_sql_unwrap_fortran_orm_db(db, &unwrapped));
  ASSERT_EQ(db, unwrapped);

  /* Projection AST parser */
  ASSERT_EQ(FORTRAN_SERDE_OK,
            fortran_serde_sql_parse_projection("SELECT id, name FROM t", 22u, 0,
                                               &hproj, &pcols));
  ASSERT(pcols >= 2);
  ASSERT_EQ(FORTRAN_SERDE_OK, fortran_serde_sql_projection_free(hproj));

  /* 4.1 Scalar <-> SQL literal + bound params + live query + overflow */
  ASSERT_EQ(FORTRAN_SERDE_OK, fortran_serde_sql_params_create(&hp));
  v32 = 42;
  ASSERT_EQ(FORTRAN_SERDE_OK,
            fortran_serde_sql_scalar_to_sql(
                FORTRAN_SERDE_DIALECT_POSTGRES, FORTRAN_SERDE_FKIND_I32, &v32,
                4u, 0, 0, 0, 0, lit, sizeof(lit), &olen));
  ASSERT_EQ(0, memcmp(lit, "42", 2u));
  ASSERT_EQ(FORTRAN_SERDE_OK,
            fortran_serde_sql_scalar_to_sql(
                FORTRAN_SERDE_DIALECT_SQLITE, FORTRAN_SERDE_FKIND_FSTR,
                "O'Reilly  ", 10u, 0, 0, 0, 0, lit, sizeof(lit), &olen));
  ASSERT_EQ(0, memcmp(lit, "'O''Reilly'", 11u));
  ASSERT_EQ(FORTRAN_SERDE_OK,
            fortran_serde_sql_scalar_to_sql(
                FORTRAN_SERDE_DIALECT_POSTGRES, FORTRAN_SERDE_FKIND_I32, &v32,
                4u, 0, 0, 0, hp, lit, sizeof(lit), &olen));
  ASSERT_EQ(0, memcmp(lit, "42", 2u));
  ASSERT_EQ(FORTRAN_SERDE_OK,
            fortran_serde_sql_scalar_to_sql(
                FORTRAN_SERDE_DIALECT_SQLITE, FORTRAN_SERDE_FKIND_FSTR,
                "O'Reilly  ", 10u, 0, 0, 0, hp, lit, sizeof(lit), &olen));
  ASSERT_EQ(0, memcmp(lit, "'O''Reilly'", 11u));
  ASSERT_EQ(FORTRAN_SERDE_OK, fortran_serde_sql_params_count(hp, &pcnt));
  ASSERT_EQ(2, pcnt);
  ASSERT_EQ(FORTRAN_SERDE_OK,
            fortran_serde_sql_params_get(hp, 1, &is_n, &v64, &vf, sbuf,
                                         sizeof(sbuf), &olen));
  ASSERT_EQ(42, (int)v64);
  ASSERT_EQ(FORTRAN_SERDE_OK, fortran_serde_sql_params_free(hp));

  /* Exact 38-digit decimal roundtrip via SQLite */
  memset(&dec_in, 0, sizeof(dec_in));
  dec_in.sign = 1u;
  dec_in.precision = 5u;
  dec_in.scale = 2u;
  dec_in.digits[0] = 5u;
  dec_in.digits[1] = 2u;
  dec_in.digits[2] = 3u;
  dec_in.digits[3] = 2u;
  dec_in.digits[4] = 1u; /* -123.25 */
  ASSERT_EQ(FORTRAN_SERDE_OK,
            fortran_serde_sql_scalar_to_sql(
                FORTRAN_SERDE_DIALECT_SQLITE, FORTRAN_SERDE_FKIND_DECIMAL,
                &dec_in, (fortran_serde_u32_t)sizeof(dec_in), 0, 0, 0, 0, lit,
                sizeof(lit), &olen));
  ASSERT_EQ(0, memcmp(lit, "'-123.25'", 9u));
  ASSERT_EQ(FORTRAN_SERDE_OK,
            fortran_serde_sql_query_scalar(
                db, "SELECT '-123.25'", 16u, 0, 1, FORTRAN_SERDE_FKIND_DECIMAL,
                &dec_out, (fortran_serde_u32_t)sizeof(dec_out), 0, &is_n));
  ASSERT_EQ(1u, (unsigned)dec_out.sign);
  ASSERT_EQ(2u, (unsigned)dec_out.scale);

  /* Narrowing overflow check (SELECT 1000 into INT8 -> ERROR_OVERFLOW) */
  ASSERT_EQ(FORTRAN_SERDE_ERROR_OVERFLOW,
            fortran_serde_sql_query_scalar(db, "SELECT 1000", 11u, 0, 1,
                                           FORTRAN_SERDE_FKIND_I8, &v8, 1u, 0,
                                           &is_n));

  /* Mainframe EBCDIC CCSID 37 roundtrip */
  memcpy(sbuf, "DB2 MAINFRM ", 12u);
  ASSERT_EQ(FORTRAN_SERDE_OK, fortran_serde_sql_ebcdic_fstr_codec(
                                  1, 37u, sbuf, 12u, ebcdic, 12u));
  memset(sbuf, 0, 12u);
  ASSERT_EQ(FORTRAN_SERDE_OK, fortran_serde_sql_ebcdic_fstr_codec(
                                  0, 37u, sbuf, 12u, ebcdic, 12u));
  ASSERT_EQ(0, memcmp(sbuf, "DB2 MAINFRM ", 12u));

  /* 4.2 Scalar[] <-> SQL: 1D vector with NULL mask, IN / ANY($1), 2D matrix */
  ASSERT_EQ(FORTRAN_SERDE_OK,
            fortran_serde_sql_exec(db, "CREATE TABLE nums (v INTEGER)", 29u));
  ASSERT_EQ(FORTRAN_SERDE_OK,
            fortran_serde_sql_insert_vec(db, "nums", 4u, "v", 1u,
                                         FORTRAN_SERDE_FKIND_I32, vec_in, 4u, 4,
                                         0, 0, nulls_in));
  ASSERT_EQ(FORTRAN_SERDE_OK,
            fortran_serde_sql_query_vec(db, "SELECT v FROM nums", 18u, 0,
                                        FORTRAN_SERDE_FKIND_I32, vec_out, 4u, 4,
                                        0, nulls_out, &cnt));
  ASSERT_EQ(4, cnt);
  ASSERT_EQ(10, vec_out[0]);
  ASSERT_EQ(1, nulls_out[1]);
  ASSERT_EQ(40, vec_out[3]);

  /* IN (?, ?, ...) & Postgres = ANY($1) */
  ASSERT_EQ(FORTRAN_SERDE_OK, fortran_serde_sql_render_in_list(
                                  FORTRAN_SERDE_DIALECT_SQLITE, 0, "id", 2u,
                                  FORTRAN_SERDE_FKIND_I32, vec_in, 4u, 3, 0, 0,
                                  0, lit, sizeof(lit), &olen));
  ASSERT_EQ(0, memcmp(lit, "\"id\" IN (?, ?, ?)", 17u));
  ASSERT_EQ(FORTRAN_SERDE_OK, fortran_serde_sql_render_in_list(
                                  FORTRAN_SERDE_DIALECT_POSTGRES, 1, "id", 2u,
                                  FORTRAN_SERDE_FKIND_I32, vec_in, 4u, 3, 0, 0,
                                  0, lit, sizeof(lit), &olen));
  ASSERT_EQ(0, memcmp(lit, "\"id\" = ANY($1)", 14u));

  /* Single-column vector formats: JSON, PG_ARRAY, BLOB_HEX */
  for (m = 0; m <= 2; m++) {
    ASSERT_EQ(FORTRAN_SERDE_OK, fortran_serde_sql_vec_f64_column_codec(
                                    (fortran_serde_sql_vec_col_mode_t)m, 1,
                                    dvec, 3, NULL, lit, sizeof(lit), &olen));
    ASSERT_EQ(FORTRAN_SERDE_OK, fortran_serde_sql_vec_f64_column_codec(
                                    (fortran_serde_sql_vec_col_mode_t)m, 0,
                                    dvec_out, 3, &cnt, lit, olen, NULL));
    ASSERT_EQ(3, cnt);
    ASSERT_EQ(8.0, dvec_out[2]);
  }

  /* 2D column-major matrix with ld_rows=3 > n_rows=2 */
  ASSERT_EQ(
      FORTRAN_SERDE_OK,
      fortran_serde_sql_exec(db, "CREATE TABLE mat2 (c1 REAL, c2 REAL)", 36u));
  ASSERT_EQ(FORTRAN_SERDE_OK, fortran_serde_sql_matrix_f64(
                                  db, 1, "INSERT INTO mat2 VALUES (?, ?)", 30u,
                                  mat_in, 3, 2, 2, NULL));
  ASSERT_EQ(FORTRAN_SERDE_OK,
            fortran_serde_sql_matrix_f64(db, 0, "SELECT c1, c2 FROM mat2", 23u,
                                         mat_out, 3, 2, 2, &cnt));
  ASSERT_EQ(2, cnt);
  ASSERT_EQ(11.0, mat_out[0]);
  ASSERT_EQ(22.0, mat_out[1]);
  ASSERT_EQ(33.0, mat_out[3]);
  ASSERT_EQ(44.0, mat_out[4]);

  ASSERT_EQ(FORTRAN_SERDE_OK, fortran_serde_sql_db_close(db));
  PASS();
}

/**
 * @brief Verifies baseline struct DDL, DML, chunked bulk UPSERT, count-only
 * pre-scans, array hydration, and `hydrate_router` dispatch across all 5 SQL
 * dialects.
 *
 * @return Greatest test status.
 */
TEST test_sql_struct_and_struct_array_5_dialects(void) {
  void *db = NULL;
  fortran_serde_i32_t henum = 0, hmeta = 0, hddl_meta = 0, hrouter = 0, hab = 0;
  fortran_serde_i32_t fidx = 0, cnt = 0, vt = 0;
  fortran_serde_i64_t iv = 0;
  double fv = 0.0;
  sensor_pod_t s_in[3], s_out[3], single_out;
  char sql_buf[1024];
  fortran_serde_u32_t slen = 0u;
  int d;

  ASSERT_EQ(FORTRAN_SERDE_OK, fortran_serde_sql_db_open(":memory:", 8u, &db));

  ASSERT_EQ(FORTRAN_SERDE_OK,
            fortran_serde_enum_create("SensorState", 11u,
                                      FORTRAN_SERDE_CASE_LOWERCASE, 1, &henum));
  ASSERT_EQ(FORTRAN_SERDE_OK, fortran_serde_enum_add_variant(
                                  henum, "ONLINE", 6u, 1, NULL, 0u, 0, NULL));
  ASSERT_EQ(FORTRAN_SERDE_OK, fortran_serde_enum_add_variant(
                                  henum, "FAULT", 5u, 2, NULL, 0u, 0, NULL));

  ASSERT_EQ(FORTRAN_SERDE_OK,
            fortran_serde_struct_create(
                "sensors", 7u, (fortran_serde_u32_t)sizeof(sensor_pod_t),
                FORTRAN_SERDE_CASE_SNAKECASE, 0, &hmeta));
  ASSERT_EQ(FORTRAN_SERDE_OK,
            fortran_serde_struct_add_field(
                hmeta, "id", 2u, FORTRAN_SERDE_FKIND_I32,
                (fortran_serde_u32_t)offsetof(sensor_pod_t, id), 4u, 1, &fidx));
  ASSERT_EQ(FORTRAN_SERDE_OK, fortran_serde_struct_field_set_sql(
                                  hmeta, fidx, 1, 0, NULL, 0u, NULL, 0u));
  ASSERT_EQ(FORTRAN_SERDE_OK,
            fortran_serde_struct_add_field(
                hmeta, "state", 5u, FORTRAN_SERDE_FKIND_ENUM,
                (fortran_serde_u32_t)offsetof(sensor_pod_t, state), 4u, 1,
                &fidx));
  ASSERT_EQ(FORTRAN_SERDE_OK,
            fortran_serde_struct_field_set_ref(hmeta, fidx, henum, 0, 0, -1));
  ASSERT_EQ(FORTRAN_SERDE_OK,
            fortran_serde_struct_add_field(
                hmeta, "reading", 7u, FORTRAN_SERDE_FKIND_F64,
                (fortran_serde_u32_t)offsetof(sensor_pod_t, reading), 8u, 1,
                NULL));
  ASSERT_EQ(FORTRAN_SERDE_OK,
            fortran_serde_struct_add_field(
                hmeta, "label", 5u, FORTRAN_SERDE_FKIND_FSTR,
                (fortran_serde_u32_t)offsetof(sensor_pod_t, label), 12u, 1,
                NULL));

  for (d = 0; d < 3; d++) {
    memset(&s_in[d], 0, sizeof(sensor_pod_t));
    s_in[d].id = d + 1;
    s_in[d].state = (d == 1) ? 2 : 1;
    s_in[d].reading = 20.5 + (double)d;
    memset(s_in[d].label, ' ', sizeof(s_in[d].label));
    memcpy(s_in[d].label, "UNIT", 4u);
  }

  /* Render DDL + UPSERT + Bulk UPSERT across ALL 5 SQL dialects! */
  for (d = 0; d <= 4; d++) {
    ASSERT_EQ(FORTRAN_SERDE_OK, fortran_serde_sql_struct_to_ddl(
                                    (fortran_serde_sql_dialect_t)d, hmeta,
                                    sql_buf, sizeof(sql_buf), &slen));
    ASSERT(slen > 30u);
    ASSERT_EQ(FORTRAN_SERDE_OK,
              fortran_serde_sql_struct_render_dml(
                  (fortran_serde_sql_dialect_t)d, FORTRAN_SERDE_SQL_DML_UPSERT,
                  hmeta, &s_in[0], 0, 0, sql_buf, sizeof(sql_buf), &slen));
    ASSERT(slen > 30u);
    ASSERT_EQ(FORTRAN_SERDE_OK,
              fortran_serde_sql_struct_array_render_bulk(
                  (fortran_serde_sql_dialect_t)d, 1, hmeta, s_in,
                  (fortran_serde_u32_t)sizeof(sensor_pod_t), 0, 0, 2, 0,
                  sql_buf, sizeof(sql_buf), &slen));
    ASSERT(slen > 40u);
  }

  /* Reverse-parse SQL CREATE TABLE DDL -> STRUCT_META */
  ASSERT_EQ(FORTRAN_SERDE_OK,
            fortran_serde_sql_ddl_to_struct(
                "CREATE TABLE devices (id INT PRIMARY KEY, score REAL);", 54u,
                &hddl_meta));
  ASSERT_EQ(FORTRAN_SERDE_OK, fortran_serde_struct_free(hddl_meta));

  /* Execute SQLite DDL, chunked bulk UPSERT (chunk_size=2 for 3 rows!),
   * single UPDATE, count-only pre-scan, and multi-row hydration */
  ASSERT_EQ(FORTRAN_SERDE_OK,
            fortran_serde_sql_struct_to_ddl(FORTRAN_SERDE_DIALECT_SQLITE, hmeta,
                                            sql_buf, sizeof(sql_buf), &slen));
  ASSERT_EQ(FORTRAN_SERDE_OK, fortran_serde_sql_exec(db, sql_buf, slen));
  ASSERT_EQ(FORTRAN_SERDE_OK,
            fortran_serde_sql_struct_array_exec_bulk(
                db, FORTRAN_SERDE_DIALECT_SQLITE, 1, 2, hmeta, s_in,
                (fortran_serde_u32_t)sizeof(sensor_pod_t), 0, 3));

  s_in[0].reading = 99.75;
  ASSERT_EQ(FORTRAN_SERDE_OK,
            fortran_serde_sql_struct_exec_dml(db, FORTRAN_SERDE_DIALECT_SQLITE,
                                              FORTRAN_SERDE_SQL_DML_UPDATE,
                                              hmeta, &s_in[0], 0));

  /* Count-only pre-scan */
  ASSERT_EQ(FORTRAN_SERDE_OK, fortran_serde_sql_query_struct_array(
                                  db, "SELECT * FROM sensors ORDER BY id", 33u,
                                  0, hmeta, NULL, 0u, 0, 0, 0, &cnt));
  ASSERT_EQ(3, cnt);

  /* Strict capacity overflow check */
  ASSERT_EQ(FORTRAN_SERDE_ERROR_ROW_COUNT_EXCEEDED,
            fortran_serde_sql_query_struct_array(
                db, "SELECT * FROM sensors ORDER BY id", 33u, 0, hmeta, s_out,
                (fortran_serde_u32_t)sizeof(sensor_pod_t), 0, 2, 1, &cnt));

  /* Full hydration */
  ASSERT_EQ(FORTRAN_SERDE_OK,
            fortran_serde_sql_query_struct_array(
                db, "SELECT * FROM sensors ORDER BY id", 33u, 0, hmeta, s_out,
                (fortran_serde_u32_t)sizeof(sensor_pod_t), 0, 3, 1, &cnt));
  ASSERT_EQ(3, cnt);
  ASSERT_EQ(99.75, s_out[0].reading);
  ASSERT_EQ(2, s_out[1].state);

  /* Hydrate router dispatch from ABSTRACT_STRUCT */
  ASSERT_EQ(FORTRAN_SERDE_OK, fortran_serde_abstract_create(0, &hab));
  vt = 1;
  iv = 77;
  ASSERT_EQ(FORTRAN_SERDE_OK,
            fortran_serde_abstract_kv(hab, 1, "id", 2u, &vt, &iv, &fv, sql_buf,
                                      sizeof(sql_buf), NULL));
  vt = 3;
  strcpy(sql_buf, "online");
  ASSERT_EQ(FORTRAN_SERDE_OK,
            fortran_serde_abstract_kv(hab, 1, "state", 5u, &vt, &iv, &fv,
                                      sql_buf, 6u, NULL));
  vt = 2;
  fv = 12.5;
  ASSERT_EQ(FORTRAN_SERDE_OK,
            fortran_serde_abstract_kv(hab, 1, "reading", 7u, &vt, &iv, &fv,
                                      sql_buf, sizeof(sql_buf), NULL));
  vt = 3;
  strcpy(sql_buf, "RTR");
  ASSERT_EQ(FORTRAN_SERDE_OK,
            fortran_serde_abstract_kv(hab, 1, "label", 5u, &vt, &iv, &fv,
                                      sql_buf, 3u, NULL));

  ASSERT_EQ(FORTRAN_SERDE_OK,
            fortran_serde_sql_hydrate_router_op(0, &hrouter, 0u, 0, NULL, 0));
  ASSERT_EQ(FORTRAN_SERDE_OK,
            fortran_serde_sql_hydrate_router_op(
                1, &hrouter, (fortran_serde_u64_t)12345u, hmeta, NULL, 0));
  memset(&single_out, 0, sizeof(single_out));
  ASSERT_EQ(FORTRAN_SERDE_OK,
            fortran_serde_sql_hydrate_router_op(
                2, &hrouter, (fortran_serde_u64_t)12345u, hab, &single_out, 0));
  ASSERT_EQ(77, single_out.id);
  ASSERT_EQ(12.5, single_out.reading);
  ASSERT_EQ(FORTRAN_SERDE_OK,
            fortran_serde_sql_hydrate_router_op(3, &hrouter, 0u, 0, NULL, 0));

  ASSERT_EQ(FORTRAN_SERDE_OK, fortran_serde_abstract_free(hab));
  ASSERT_EQ(FORTRAN_SERDE_OK, fortran_serde_struct_free(hmeta));
  ASSERT_EQ(FORTRAN_SERDE_OK, fortran_serde_enum_free(henum));
  ASSERT_EQ(FORTRAN_SERDE_OK, fortran_serde_sql_db_close(db));
  PASS();
}

/**
 * @brief Exhaustively exercises `fortran_serde_sql_core.c` edge cases, handle
 * exhaustion paths, mock vtable failures, and deterministic OOM countdowns.
 *
 * @return Greatest test status.
 */
TEST test_sql_core_edges_and_oom(void) {
  struct fs_sql_buf sb;
  struct {
    fortran_serde_u32_t magic;
    void *db;
  } fodb;
  c_orm_db_t mdb, null_vt_db;
  c_orm_driver_vtable_t mvt;
  void *db = NULL, *out_ptr = NULL;
  fortran_serde_i32_t hp = 0, cnt = 0, is_n = 0, hproj = 0, hrt = 0;
  fortran_serde_i32_t hmeta = 0, hab = 0, fidx = 0;
  fortran_serde_i32_t fill_h[300];
  int filled_n = 0;
  fortran_serde_i64_t iv = 0;
  double fv = 0.0;
  char sbuf[300];
  fortran_serde_u32_t slen = 0u;
  struct fs_sql_params *plist = NULL;
  child_pod_t c_out;
  fortran_serde_error_t rc;
  int step, k;

  ASSERT_EQ(FORTRAN_SERDE_OK, fortran_serde_alloc_init());

  /* Internal buffer helpers: empty puts, >128 growth, quote escaping, OOM */
  memset(&sb, 0, sizeof(sb));
  ASSERT_EQ(FORTRAN_SERDE_OK, fs_sb_puts(&sb, ""));
  memset(sbuf, 'x', 260u);
  sbuf[260] = '\0';
  ASSERT_EQ(FORTRAN_SERDE_OK, fs_sb_puts(&sb, sbuf));
  ASSERT_EQ(FORTRAN_SERDE_OK, fs_sb_free(&sb));

  memset(&sb, 0, sizeof(sb));
  ASSERT_EQ(FORTRAN_SERDE_OK,
            fs_sb_put_ident(&sb, FORTRAN_SERDE_DIALECT_SQLITE, "a\"b"));
  ASSERT_EQ(0, strcmp(sb.data, "\"a\"\"b\""));
  ASSERT_EQ(FORTRAN_SERDE_OK, fs_sb_free(&sb));

  memset(&sb, 0, sizeof(sb));
  ASSERT_EQ(FORTRAN_SERDE_OK,
            fs_sb_put_ident(&sb, FORTRAN_SERDE_DIALECT_MYSQL, "a`b"));
  ASSERT_EQ(0, strcmp(sb.data, "`a``b`"));
  ASSERT_EQ(FORTRAN_SERDE_OK, fs_sb_free(&sb));

  memset(sbuf, 'z', 140u);
  sbuf[140] = '\0';
  for (step = 1; step <= 6; step++) {
    memset(&sb, 0, sizeof(sb));
    ASSERT_EQ(FORTRAN_SERDE_OK, fortran_serde_fault_inject_after(step));
    rc = fs_sb_put_ident(&sb, FORTRAN_SERDE_DIALECT_SQLITE, sbuf);
    ASSERT_EQ(FORTRAN_SERDE_OK, fortran_serde_alloc_reset());
    ASSERT(rc >= FORTRAN_SERDE_OK);
    ASSERT_EQ(FORTRAN_SERDE_OK, fs_sb_free(&sb));
  }
  /* OOM specifically on closing quote of fs_sb_put_ident */
  memset(sbuf, 'z', 126u);
  sbuf[126] = '\0';
  memset(&sb, 0, sizeof(sb));
  ASSERT_EQ(FORTRAN_SERDE_OK, fortran_serde_fault_inject_after(2));
  ASSERT_EQ(FORTRAN_SERDE_ERROR_MEMORY,
            fs_sb_put_ident(&sb, FORTRAN_SERDE_DIALECT_SQLITE, sbuf));
  ASSERT_EQ(FORTRAN_SERDE_OK, fortran_serde_alloc_reset());
  ASSERT_EQ(FORTRAN_SERDE_OK, fs_sb_free(&sb));

  /* db_open URL variants & error paths */
  ASSERT_EQ(FORTRAN_SERDE_ERROR_NULL_POINTER,
            fortran_serde_sql_db_open(":memory:", 8u, NULL));
  ASSERT_EQ(FORTRAN_SERDE_ERROR_NULL_POINTER,
            fortran_serde_sql_db_open(NULL, 5u, &db));
  ASSERT_EQ(FORTRAN_SERDE_OK, fortran_serde_sql_db_open("", 0u, &db));
  ASSERT_EQ(FORTRAN_SERDE_OK, fortran_serde_sql_db_close(db));
  ASSERT_EQ(FORTRAN_SERDE_OK,
            fortran_serde_sql_db_open("sqlite://:memory:", 17u, &db));
  ASSERT_EQ(FORTRAN_SERDE_OK, fortran_serde_sql_db_close(db));
  ASSERT_EQ(FORTRAN_SERDE_OK,
            fortran_serde_sql_db_open("memory://ephemeral", 18u, &db));
  ASSERT_EQ(FORTRAN_SERDE_OK, fortran_serde_sql_db_close(db));
  ASSERT(fortran_serde_sql_db_open("/nonexistent_dir_fs_p4_cov/sub/bad.db", 37u,
                                   &db) != FORTRAN_SERDE_OK);

  memset(&null_vt_db, 0, sizeof(null_vt_db));
  ASSERT_EQ(FORTRAN_SERDE_ERROR_NULL_POINTER, fortran_serde_sql_db_close(NULL));
  ASSERT_EQ(FORTRAN_SERDE_ERROR_NULL_POINTER,
            fortran_serde_sql_db_close(&null_vt_db));

  /* unwrap_fortran_orm_db */
  ASSERT_EQ(FORTRAN_SERDE_ERROR_NULL_POINTER,
            fortran_serde_sql_unwrap_fortran_orm_db(NULL, &out_ptr));
  ASSERT_EQ(FORTRAN_SERDE_ERROR_NULL_POINTER,
            fortran_serde_sql_unwrap_fortran_orm_db(&null_vt_db, NULL));
  fodb.magic = 0x464F4442u;
  fodb.db = NULL;
  ASSERT_EQ(FORTRAN_SERDE_ERROR_INVALID_HANDLE,
            fortran_serde_sql_unwrap_fortran_orm_db(&fodb, &out_ptr));
  fodb.db = &null_vt_db;
  ASSERT_EQ(FORTRAN_SERDE_OK,
            fortran_serde_sql_unwrap_fortran_orm_db(&fodb, &out_ptr));
  ASSERT_EQ(&null_vt_db, out_ptr);

  /* sql_exec & fs_sql_exec_cstr */
  mock_db_init(&mdb, &mvt);
  ASSERT_EQ(FORTRAN_SERDE_ERROR_NULL_POINTER,
            fortran_serde_sql_exec(NULL, "SELECT 1", 8u));
  ASSERT_EQ(FORTRAN_SERDE_ERROR_NULL_POINTER,
            fortran_serde_sql_exec(&null_vt_db, "SELECT 1", 8u));
  ASSERT_EQ(FORTRAN_SERDE_ERROR_NULL_POINTER,
            fortran_serde_sql_exec(&mdb, NULL, 5u));
  ASSERT_EQ(FORTRAN_SERDE_OK, fortran_serde_sql_db_open(":memory:", 8u, &db));
  ASSERT(fortran_serde_sql_exec(db, "INVALID SQL SYNTAX", 18u) !=
         FORTRAN_SERDE_OK);

  /* params_create / push / bind / get / count / free */
  ASSERT_EQ(FORTRAN_SERDE_ERROR_NULL_POINTER,
            fortran_serde_sql_params_create(NULL));
  ASSERT_EQ(FORTRAN_SERDE_OK, fortran_serde_fault_inject_after(1));
  ASSERT_EQ(FORTRAN_SERDE_ERROR_MEMORY, fortran_serde_sql_params_create(&hp));
  ASSERT_EQ(FORTRAN_SERDE_OK, fortran_serde_alloc_reset());
  ASSERT_EQ(FORTRAN_SERDE_ERROR_INVALID_HANDLE,
            fortran_serde_sql_params_free(9999));
  ASSERT_EQ(FORTRAN_SERDE_ERROR_NULL_POINTER,
            fortran_serde_sql_params_count(9999, NULL));
  ASSERT_EQ(FORTRAN_SERDE_ERROR_INVALID_HANDLE,
            fortran_serde_sql_params_count(9999, &cnt));
  ASSERT_EQ(
      FORTRAN_SERDE_ERROR_NULL_POINTER,
      fortran_serde_sql_params_get(9999, 1, NULL, NULL, NULL, NULL, 0u, NULL));
  ASSERT_EQ(
      FORTRAN_SERDE_ERROR_INVALID_HANDLE,
      fortran_serde_sql_params_get(9999, 1, &is_n, NULL, NULL, NULL, 0u, NULL));

  ASSERT_EQ(FORTRAN_SERDE_OK, fortran_serde_sql_params_create(&hp));
  /* Free empty params immediately once */
  ASSERT_EQ(FORTRAN_SERDE_OK, fortran_serde_sql_params_free(hp));

  ASSERT_EQ(FORTRAN_SERDE_OK, fortran_serde_sql_params_create(&hp));
  ASSERT_EQ(FORTRAN_SERDE_OK, fs_get_sql_params(hp, &plist));
  /* Push NULL, I64, F64, STR (with NULL sv and non-NULL sv), and >8 items */
  ASSERT_EQ(FORTRAN_SERDE_OK,
            fs_sql_params_push(plist, FS_SQLP_NULL, 0, 0.0, NULL));
  ASSERT_EQ(FORTRAN_SERDE_OK,
            fs_sql_params_push(plist, FS_SQLP_I64, 99, 0.0, NULL));
  ASSERT_EQ(FORTRAN_SERDE_OK,
            fs_sql_params_push(plist, FS_SQLP_F64, 0, 3.5, NULL));
  ASSERT_EQ(FORTRAN_SERDE_ERROR_NULL_POINTER,
            fs_sql_params_push(plist, FS_SQLP_STR, 0, 0.0, NULL));
  ASSERT_EQ(FORTRAN_SERDE_OK,
            fs_sql_params_push(plist, FS_SQLP_STR, 0, 0.0, ""));
  for (k = 0; k < 6; k++) {
    ASSERT_EQ(FORTRAN_SERDE_OK,
              fs_sql_params_push(plist, FS_SQLP_STR, 0, 0.0, "val"));
  }
  /* OOM on strdup and on realloc in fs_sql_params_push */
  plist->cap = plist->count;
  for (step = 1; step <= 2; step++) {
    ASSERT_EQ(FORTRAN_SERDE_OK, fortran_serde_fault_inject_after(step));
    ASSERT_EQ(FORTRAN_SERDE_ERROR_MEMORY,
              fs_sql_params_push(plist, FS_SQLP_STR, 0, 0.0, "oom"));
    ASSERT_EQ(FORTRAN_SERDE_OK, fortran_serde_alloc_reset());
  }

  ASSERT_EQ(
      FORTRAN_SERDE_ERROR_OUT_OF_RANGE,
      fortran_serde_sql_params_get(hp, 0, &is_n, NULL, NULL, NULL, 0u, NULL));
  ASSERT_EQ(
      FORTRAN_SERDE_ERROR_OUT_OF_RANGE,
      fortran_serde_sql_params_get(hp, 999, &is_n, NULL, NULL, NULL, 0u, NULL));
  /* Inspect each kind with NULL optional pointers and with non-NULL pointers */
  ASSERT_EQ(FORTRAN_SERDE_OK, fortran_serde_sql_params_get(
                                  hp, 1, &is_n, NULL, NULL, NULL, 8u, NULL));
  ASSERT_EQ(FORTRAN_SERDE_OK, fortran_serde_sql_params_get(
                                  hp, 1, &is_n, NULL, NULL, sbuf, 0u, NULL));
  ASSERT_EQ(1, is_n);
  ASSERT_EQ(FORTRAN_SERDE_OK,
            fortran_serde_sql_params_get(hp, 1, &is_n, &iv, &fv, sbuf,
                                         sizeof(sbuf), &slen));
  ASSERT_EQ(FORTRAN_SERDE_OK,
            fortran_serde_sql_params_get(hp, 2, &is_n, &iv, &fv, sbuf,
                                         sizeof(sbuf), &slen));
  ASSERT_EQ(99, (int)iv);
  ASSERT_EQ(FORTRAN_SERDE_OK,
            fortran_serde_sql_params_get(hp, 3, &is_n, &iv, &fv, sbuf,
                                         sizeof(sbuf), &slen));
  ASSERT_EQ(3.5, fv);
  ASSERT_EQ(FORTRAN_SERDE_OK,
            fortran_serde_sql_params_get(hp, 5, &is_n, &iv, &fv, sbuf,
                                         sizeof(sbuf), &slen));
  ASSERT_EQ(3u, slen);

  /* fs_sql_bind_all_params success & failure across all 4 param kinds */
  mock_db_init(&mdb, &mvt);
  ASSERT_EQ(FORTRAN_SERDE_OK, fs_sql_bind_all_params(&mdb, NULL, 0));
  ASSERT_EQ(FORTRAN_SERDE_ERROR_INVALID_HANDLE,
            fs_sql_bind_all_params(&mdb, NULL, 9999));
  ASSERT_EQ(FORTRAN_SERDE_OK, fs_sql_bind_all_params(&mdb, NULL, hp));
  g_mcfg.bind_rc = C_ORM_ERROR_BIND;
  ASSERT_EQ(FORTRAN_SERDE_ERROR_BIND, fs_sql_bind_all_params(&mdb, NULL, hp));
  ASSERT_EQ(FORTRAN_SERDE_OK, fortran_serde_sql_params_free(hp));

  /* Projection AST parser: RETURNING, NULL out_col_count, errors, OOM */
  ASSERT_EQ(FORTRAN_SERDE_ERROR_NULL_POINTER,
            fortran_serde_sql_parse_projection("SELECT 1", 8u, 0, NULL, NULL));
  ASSERT_EQ(FORTRAN_SERDE_ERROR_NULL_POINTER,
            fortran_serde_sql_parse_projection(NULL, 5u, 0, &hproj, NULL));
  ASSERT_EQ(FORTRAN_SERDE_OK, fortran_serde_sql_parse_projection(
                                  "RETURNING id, name", 18u, 1, &hproj, NULL));
  ASSERT_EQ(FORTRAN_SERDE_OK, fortran_serde_sql_projection_free(hproj));
  ASSERT_EQ(FORTRAN_SERDE_ERROR_PARSE, fortran_serde_sql_parse_projection(
                                           "SELECT ;", 8u, 0, &hproj, NULL));
  ASSERT_EQ(FORTRAN_SERDE_ERROR_PARSE,
            fortran_serde_sql_parse_projection("INSERT INTO t VALUES (1)", 24u,
                                               0, &hproj, NULL));
  ASSERT_EQ(FORTRAN_SERDE_ERROR_PARSE,
            fortran_serde_sql_parse_projection("SELECT FROM t", 13u, 0, &hproj,
                                               NULL));
  ASSERT_EQ(FORTRAN_SERDE_ERROR_INVALID_HANDLE,
            fortran_serde_sql_projection_free(9999));
  for (step = 1; step <= 20; step++) {
    hproj = 0;
    ASSERT_EQ(FORTRAN_SERDE_OK, fortran_serde_fault_inject_after(step));
    rc = fortran_serde_sql_parse_projection("SELECT id, name FROM t", 22u, 0,
                                            &hproj, &cnt);
    ASSERT_EQ(FORTRAN_SERDE_OK, fortran_serde_alloc_reset());
    if (rc == FORTRAN_SERDE_OK) {
      ASSERT_EQ(FORTRAN_SERDE_OK, fortran_serde_sql_projection_free(hproj));
      break;
    }
  }

  /* Hydrate router ops: NULL, invalid handles, >8 routes, update, not-found,
   * bad op, OOM */
  ASSERT_EQ(FORTRAN_SERDE_OK,
            fortran_serde_struct_create("child", 5u, sizeof(child_pod_t),
                                        FORTRAN_SERDE_CASE_NONE, 0, &hmeta));
  ASSERT_EQ(FORTRAN_SERDE_OK,
            fortran_serde_struct_add_field(
                hmeta, "x", 1u, FORTRAN_SERDE_FKIND_I32,
                (fortran_serde_u32_t)offsetof(child_pod_t, x), 4u, 1, &fidx));
  ASSERT_EQ(FORTRAN_SERDE_OK, fortran_serde_abstract_create(0, &hab));
  k = 1;
  iv = 55;
  ASSERT_EQ(FORTRAN_SERDE_OK,
            fortran_serde_abstract_kv(hab, 1, "x", 1u, &k, &iv, &fv, sbuf,
                                      sizeof(sbuf), NULL));

  ASSERT_EQ(FORTRAN_SERDE_ERROR_NULL_POINTER,
            fortran_serde_sql_hydrate_router_op(0, NULL, 0u, 0, NULL, 0));
  ASSERT_EQ(FORTRAN_SERDE_OK, fortran_serde_fault_inject_after(1));
  ASSERT_EQ(FORTRAN_SERDE_ERROR_MEMORY,
            fortran_serde_sql_hydrate_router_op(0, &hrt, 0u, 0, NULL, 0));
  ASSERT_EQ(FORTRAN_SERDE_OK, fortran_serde_alloc_reset());

  hrt = 9999;
  ASSERT_EQ(FORTRAN_SERDE_ERROR_INVALID_HANDLE,
            fortran_serde_sql_hydrate_router_op(1, &hrt, 1u, hmeta, NULL, 0));

  ASSERT_EQ(FORTRAN_SERDE_OK,
            fortran_serde_sql_hydrate_router_op(0, &hrt, 0u, 0, NULL, 0));
  ASSERT_EQ(FORTRAN_SERDE_ERROR_INVALID_HANDLE,
            fortran_serde_sql_hydrate_router_op(1, &hrt, 1u, 9999, NULL, 0));
  /* OOM on first route realloc */
  ASSERT_EQ(FORTRAN_SERDE_OK, fortran_serde_fault_inject_after(1));
  ASSERT_EQ(FORTRAN_SERDE_ERROR_MEMORY,
            fortran_serde_sql_hydrate_router_op(1, &hrt, 1u, hmeta, NULL, 0));
  ASSERT_EQ(FORTRAN_SERDE_OK, fortran_serde_alloc_reset());

  /* Register 10 routes (0 -> 8 -> 16) + duplicate hash update */
  for (k = 1; k <= 10; k++) {
    ASSERT_EQ(FORTRAN_SERDE_OK,
              fortran_serde_sql_hydrate_router_op(
                  1, &hrt, (fortran_serde_u64_t)k, hmeta, NULL, 0));
  }
  ASSERT_EQ(FORTRAN_SERDE_OK,
            fortran_serde_sql_hydrate_router_op(
                1, &hrt, (fortran_serde_u64_t)5u, hmeta, NULL, 0));

  /* Dispatch unmatched, invalid habst, OOM in to_json, 2nd route match, bad
   * op */
  ASSERT_EQ(FORTRAN_SERDE_ERROR_NOT_FOUND,
            fortran_serde_sql_hydrate_router_op(
                2, &hrt, (fortran_serde_u64_t)999u, hab, &c_out, 0));
  ASSERT_EQ(FORTRAN_SERDE_ERROR_INVALID_HANDLE,
            fortran_serde_sql_hydrate_router_op(
                2, &hrt, (fortran_serde_u64_t)2u, 9999, &c_out, 0));
  for (step = 1; step <= 10; step++) {
    memset(&c_out, 0, sizeof(c_out));
    ASSERT_EQ(FORTRAN_SERDE_OK, fortran_serde_fault_inject_after(step));
    rc = fortran_serde_sql_hydrate_router_op(2, &hrt, (fortran_serde_u64_t)2u,
                                             hab, &c_out, 0);
    ASSERT_EQ(FORTRAN_SERDE_OK, fortran_serde_alloc_reset());
    if (rc == FORTRAN_SERDE_OK) {
      ASSERT_EQ(55, c_out.x);
      break;
    }
  }
  ASSERT_EQ(FORTRAN_SERDE_ERROR_INVALID_ARGUMENT,
            fortran_serde_sql_hydrate_router_op(99, &hrt, 0u, 0, NULL, 0));
  ASSERT_EQ(FORTRAN_SERDE_OK,
            fortran_serde_sql_hydrate_router_op(3, &hrt, 0u, 0, NULL, 0));

  /* Handle-table-full cleanup paths on params_create, parse_projection,
   * router_op(0) */
  filled_n = fill_handle_table(fill_h, 300);
  ASSERT_EQ(FORTRAN_SERDE_ERROR_HANDLE_TABLE_FULL,
            fortran_serde_sql_params_create(&hp));
  ASSERT_EQ(FORTRAN_SERDE_ERROR_HANDLE_TABLE_FULL,
            fortran_serde_sql_parse_projection("SELECT id FROM t", 16u, 0,
                                               &hproj, NULL));
  ASSERT_EQ(FORTRAN_SERDE_ERROR_HANDLE_TABLE_FULL,
            fortran_serde_sql_hydrate_router_op(0, &hrt, 0u, 0, NULL, 0));
  ASSERT_EQ(FORTRAN_SERDE_OK, drain_handle_table(fill_h, filled_n));

  ASSERT_EQ(FORTRAN_SERDE_OK, fortran_serde_abstract_free(hab));
  ASSERT_EQ(FORTRAN_SERDE_OK, fortran_serde_struct_free(hmeta));
  ASSERT_EQ(FORTRAN_SERDE_OK, fortran_serde_sql_db_close(db));
  PASS();
}

/**
 * @brief Exhaustively exercises `fortran_serde_sql_scalar.c` across all scalar
 * kinds, strict numeric lexing, narrowing bounds, EBCDIC errors, mock
 * fallbacks, and OOM sweeps.
 *
 * @return Greatest test status.
 */
TEST test_sql_scalar_edges_and_oom(void) {
  void *db = NULL;
  c_orm_db_t mdb, null_vt_db;
  c_orm_driver_vtable_t mvt;
  struct fs_sql_buf sb;
  fortran_serde_i32_t henum = 0, hp = 0, is_n = 0;
  fortran_serde_i8_t v8 = -7;
  fortran_serde_i16_t v16 = -300;
  fortran_serde_i32_t v32 = 1234, a1_in[3] = {65, 66, 32}, a1_bad[1] = {-5};
  fortran_serde_i32_t a4_buf[2] = {0, 0};
  fortran_serde_i64_t v64 = -((fortran_serde_i64_t)1000000000L * 9L);
  fortran_serde_i128_t v128;
  float f32 = 2.5f;
  double f64 = 4.5, nan_v, inf_v;
  unsigned char b1 = 1u, ebcdic[12];
  fortran_serde_complex128_t z128;
  fortran_serde_decimal_t bad_dec;
  char lit[256], cbuf[16];
  fortran_serde_u32_t olen = 0u;
  fortran_serde_error_t rc;
  int step;

  ASSERT_EQ(FORTRAN_SERDE_OK, fortran_serde_alloc_init());
  ASSERT_EQ(FORTRAN_SERDE_OK, fortran_serde_sql_db_open(":memory:", 8u, &db));
  ASSERT_EQ(FORTRAN_SERDE_OK,
            fortran_serde_enum_create("Mode", 4u, FORTRAN_SERDE_CASE_LOWERCASE,
                                      0, &henum));
  ASSERT_EQ(FORTRAN_SERDE_OK, fortran_serde_enum_add_variant(
                                  henum, "FAST", 4u, 1, NULL, 0u, 0, NULL));

  /* fs_sb_put_sql_str OOM at start, mid-loop, and closing quote */
  memset(lit, 'a', 140u);
  lit[140] = '\0';
  for (step = 1; step <= 4; step++) {
    memset(&sb, 0, sizeof(sb));
    ASSERT_EQ(FORTRAN_SERDE_OK, fortran_serde_fault_inject_after(step));
    rc = fs_sb_put_sql_str(&sb, lit);
    ASSERT_EQ(FORTRAN_SERDE_OK, fortran_serde_alloc_reset());
    ASSERT(rc >= FORTRAN_SERDE_OK);
    ASSERT_EQ(FORTRAN_SERDE_OK, fs_sb_free(&sb));
  }
  memset(lit, 'a', 126u);
  lit[126] = '\0';
  memset(&sb, 0, sizeof(sb));
  ASSERT_EQ(FORTRAN_SERDE_OK, fortran_serde_fault_inject_after(2));
  ASSERT_EQ(FORTRAN_SERDE_ERROR_MEMORY, fs_sb_put_sql_str(&sb, lit));
  ASSERT_EQ(FORTRAN_SERDE_OK, fortran_serde_alloc_reset());
  ASSERT_EQ(FORTRAN_SERDE_OK, fs_sb_free(&sb));

  /* scalar_to_sql validation & all kinds */
  ASSERT_EQ(FORTRAN_SERDE_ERROR_INVALID_ARGUMENT,
            fortran_serde_sql_scalar_to_sql(
                (fortran_serde_sql_dialect_t)(-1), FORTRAN_SERDE_FKIND_I32,
                &v32, 4u, 0, 0, 0, 0, lit, sizeof(lit), NULL));
  ASSERT_EQ(FORTRAN_SERDE_ERROR_INVALID_ARGUMENT,
            fortran_serde_sql_scalar_to_sql(
                (fortran_serde_sql_dialect_t)99, FORTRAN_SERDE_FKIND_I32, &v32,
                4u, 0, 0, 0, 0, lit, sizeof(lit), NULL));
  ASSERT_EQ(FORTRAN_SERDE_ERROR_INVALID_HANDLE,
            fortran_serde_sql_scalar_to_sql(
                FORTRAN_SERDE_DIALECT_SQLITE, FORTRAN_SERDE_FKIND_I32, &v32, 4u,
                0, 0, 0, 9999, lit, sizeof(lit), NULL));
  ASSERT_EQ(FORTRAN_SERDE_ERROR_NULL_POINTER,
            fortran_serde_sql_scalar_to_sql(
                FORTRAN_SERDE_DIALECT_SQLITE, FORTRAN_SERDE_FKIND_I32, NULL, 4u,
                0, 0, 0, 0, lit, sizeof(lit), NULL));

  ASSERT_EQ(FORTRAN_SERDE_OK, fortran_serde_sql_params_create(&hp));
  /* NULL scalar, NULL out_literal with/without out_lit_len, lit_cap=0 */
  ASSERT_EQ(FORTRAN_SERDE_OK,
            fortran_serde_sql_scalar_to_sql(FORTRAN_SERDE_DIALECT_SQLITE,
                                            FORTRAN_SERDE_FKIND_I32, NULL, 4u,
                                            0, 0, 1, hp, NULL, 0u, &olen));
  ASSERT_EQ(4u, olen);
  ASSERT_EQ(FORTRAN_SERDE_OK,
            fortran_serde_sql_scalar_to_sql(FORTRAN_SERDE_DIALECT_SQLITE,
                                            FORTRAN_SERDE_FKIND_I32, NULL, 4u,
                                            0, 0, 1, 0, lit, 0u, NULL));

  /* I8, I16, I64, I128 */
  ASSERT_EQ(FORTRAN_SERDE_OK,
            fortran_serde_sql_scalar_to_sql(FORTRAN_SERDE_DIALECT_SQLITE,
                                            FORTRAN_SERDE_FKIND_I8, &v8, 1u, 0,
                                            0, 0, hp, lit, sizeof(lit), NULL));
  ASSERT_EQ(FORTRAN_SERDE_OK,
            fortran_serde_sql_scalar_to_sql(
                FORTRAN_SERDE_DIALECT_SQLITE, FORTRAN_SERDE_FKIND_I16, &v16, 2u,
                0, 0, 0, hp, lit, sizeof(lit), NULL));
  ASSERT_EQ(FORTRAN_SERDE_OK,
            fortran_serde_sql_scalar_to_sql(
                FORTRAN_SERDE_DIALECT_SQLITE, FORTRAN_SERDE_FKIND_I64, &v64, 8u,
                0, 0, 0, hp, lit, sizeof(lit), NULL));
  v128.low = 42u;
  v128.high = 0;
  ASSERT_EQ(FORTRAN_SERDE_OK,
            fortran_serde_sql_scalar_to_sql(
                FORTRAN_SERDE_DIALECT_SQLITE, FORTRAN_SERDE_FKIND_I128, &v128,
                16u, 0, 0, 0, hp, lit, sizeof(lit), NULL));

  /* F32, F64, NaN, +Inf */
  ASSERT_EQ(FORTRAN_SERDE_OK,
            fortran_serde_sql_scalar_to_sql(
                FORTRAN_SERDE_DIALECT_SQLITE, FORTRAN_SERDE_FKIND_F32, &f32, 4u,
                0, 0, 0, hp, lit, sizeof(lit), NULL));
  ASSERT_EQ(FORTRAN_SERDE_OK,
            fortran_serde_sql_scalar_to_sql(
                FORTRAN_SERDE_DIALECT_SQLITE, FORTRAN_SERDE_FKIND_F64, &f64, 8u,
                0, 0, 0, hp, lit, sizeof(lit), NULL));
  nan_v = strtod("nan", NULL);
  inf_v = HUGE_VAL;
  ASSERT_EQ(FORTRAN_SERDE_ERROR_OVERFLOW,
            fortran_serde_sql_scalar_to_sql(
                FORTRAN_SERDE_DIALECT_SQLITE, FORTRAN_SERDE_FKIND_F64, &nan_v,
                8u, 0, 0, 0, 0, lit, sizeof(lit), NULL));
  ASSERT_EQ(FORTRAN_SERDE_ERROR_OVERFLOW,
            fortran_serde_sql_scalar_to_sql(
                FORTRAN_SERDE_DIALECT_SQLITE, FORTRAN_SERDE_FKIND_F64, &inf_v,
                8u, 0, 0, 0, 0, lit, sizeof(lit), NULL));

  /* BOOL: 1-byte and 4-byte, true and false, POSTGRES and SQLITE */
  b1 = 1u;
  ASSERT_EQ(FORTRAN_SERDE_OK,
            fortran_serde_sql_scalar_to_sql(
                FORTRAN_SERDE_DIALECT_POSTGRES, FORTRAN_SERDE_FKIND_BOOL, &b1,
                1u, 0, 0, 0, 0, lit, sizeof(lit), NULL));
  b1 = 0u;
  ASSERT_EQ(FORTRAN_SERDE_OK,
            fortran_serde_sql_scalar_to_sql(
                FORTRAN_SERDE_DIALECT_POSTGRES, FORTRAN_SERDE_FKIND_BOOL, &b1,
                1u, 0, 0, 0, 0, lit, sizeof(lit), NULL));
  v32 = 1;
  ASSERT_EQ(FORTRAN_SERDE_OK,
            fortran_serde_sql_scalar_to_sql(
                FORTRAN_SERDE_DIALECT_SQLITE, FORTRAN_SERDE_FKIND_BOOL, &v32,
                4u, 0, 0, 0, 0, lit, sizeof(lit), NULL));
  v32 = 0;
  ASSERT_EQ(FORTRAN_SERDE_OK,
            fortran_serde_sql_scalar_to_sql(
                FORTRAN_SERDE_DIALECT_SQLITE, FORTRAN_SERDE_FKIND_BOOL, &v32,
                4u, 0, 0, 0, 0, lit, sizeof(lit), NULL));

  /* CSTR (NUL-stopped and cap-stopped), A1 (ok + decode err), A4, COMPLEX128,
   * DECIMAL err, ENUM (int, str, err), invalid kind */
  ASSERT_EQ(FORTRAN_SERDE_OK,
            fortran_serde_sql_scalar_to_sql(
                FORTRAN_SERDE_DIALECT_SQLITE, FORTRAN_SERDE_FKIND_CSTR, "hi",
                8u, 0, 0, 0, 0, lit, sizeof(lit), NULL));
  ASSERT_EQ(FORTRAN_SERDE_OK,
            fortran_serde_sql_scalar_to_sql(
                FORTRAN_SERDE_DIALECT_SQLITE, FORTRAN_SERDE_FKIND_CSTR, "abcd",
                4u, 0, 0, 0, 0, lit, sizeof(lit), NULL));
  ASSERT_EQ(FORTRAN_SERDE_OK,
            fortran_serde_sql_scalar_to_sql(
                FORTRAN_SERDE_DIALECT_SQLITE, FORTRAN_SERDE_FKIND_A1, a1_in, 3u,
                0, 0, 0, 0, lit, sizeof(lit), NULL));
  ASSERT_EQ(FORTRAN_SERDE_ERROR_HOLLERITH_DECODE,
            fortran_serde_sql_scalar_to_sql(
                FORTRAN_SERDE_DIALECT_SQLITE, FORTRAN_SERDE_FKIND_A1, a1_bad,
                1u, 0, 0, 0, 0, lit, sizeof(lit), NULL));
  ASSERT_EQ(FORTRAN_SERDE_OK,
            fortran_serde_cstr_to_a4("WORD", a4_buf, 8u, NULL));
  ASSERT_EQ(FORTRAN_SERDE_OK,
            fortran_serde_sql_scalar_to_sql(
                FORTRAN_SERDE_DIALECT_SQLITE, FORTRAN_SERDE_FKIND_A4, a4_buf,
                8u, 0, 0, 0, 0, lit, sizeof(lit), NULL));
  z128.re = 1.0;
  z128.im = -2.0;
  ASSERT_EQ(FORTRAN_SERDE_OK,
            fortran_serde_sql_scalar_to_sql(
                FORTRAN_SERDE_DIALECT_SQLITE, FORTRAN_SERDE_FKIND_COMPLEX128,
                &z128, (fortran_serde_u32_t)sizeof(z128), 0, 0, 0, 0, lit,
                sizeof(lit), NULL));
  memset(&bad_dec, 0, sizeof(bad_dec));
  bad_dec.precision = 99u;
  ASSERT(fortran_serde_sql_scalar_to_sql(
             FORTRAN_SERDE_DIALECT_SQLITE, FORTRAN_SERDE_FKIND_DECIMAL,
             &bad_dec, (fortran_serde_u32_t)sizeof(bad_dec), 0, 0, 0, 0, lit,
             sizeof(lit), NULL) != FORTRAN_SERDE_OK);
  v32 = 1;
  ASSERT_EQ(FORTRAN_SERDE_OK,
            fortran_serde_sql_scalar_to_sql(
                FORTRAN_SERDE_DIALECT_SQLITE, FORTRAN_SERDE_FKIND_ENUM, &v32,
                4u, henum, 1, 0, 0, lit, sizeof(lit), NULL));
  ASSERT_EQ(FORTRAN_SERDE_OK,
            fortran_serde_sql_scalar_to_sql(
                FORTRAN_SERDE_DIALECT_SQLITE, FORTRAN_SERDE_FKIND_ENUM, &v32,
                4u, henum, 0, 0, 0, lit, sizeof(lit), NULL));
  v32 = 999;
  ASSERT_EQ(FORTRAN_SERDE_ERROR_UNKNOWN_ENUM_VARIANT,
            fortran_serde_sql_scalar_to_sql(
                FORTRAN_SERDE_DIALECT_SQLITE, FORTRAN_SERDE_FKIND_ENUM, &v32,
                4u, henum, 0, 0, 0, lit, sizeof(lit), NULL));
  ASSERT_EQ(FORTRAN_SERDE_ERROR_INVALID_ARGUMENT,
            fortran_serde_sql_scalar_to_sql(
                FORTRAN_SERDE_DIALECT_SQLITE, FORTRAN_SERDE_FKIND_STRUCT, &v32,
                4u, 0, 0, 0, 0, lit, sizeof(lit), NULL));

  /* OOM sweeps on scalar_to_sql across I32, I128, FSTR, CSTR, A1, A4 */
  v32 = 7;
  for (step = 1; step <= 8; step++) {
    ASSERT_EQ(FORTRAN_SERDE_OK, fortran_serde_fault_inject_after(step));
    rc = fortran_serde_sql_scalar_to_sql(FORTRAN_SERDE_DIALECT_SQLITE,
                                         FORTRAN_SERDE_FKIND_I32, &v32, 4u, 0,
                                         0, 0, hp, lit, sizeof(lit), NULL);
    ASSERT_EQ(FORTRAN_SERDE_OK, fortran_serde_alloc_reset());
    ASSERT(rc >= FORTRAN_SERDE_OK);
    ASSERT_EQ(FORTRAN_SERDE_OK, fortran_serde_fault_inject_after(step));
    rc = fortran_serde_sql_scalar_to_sql(FORTRAN_SERDE_DIALECT_SQLITE,
                                         FORTRAN_SERDE_FKIND_I128, &v128, 16u,
                                         0, 0, 0, hp, lit, sizeof(lit), NULL);
    ASSERT_EQ(FORTRAN_SERDE_OK, fortran_serde_alloc_reset());
    ASSERT(rc >= FORTRAN_SERDE_OK);
    ASSERT_EQ(FORTRAN_SERDE_OK, fortran_serde_fault_inject_after(step));
    rc = fortran_serde_sql_scalar_to_sql(FORTRAN_SERDE_DIALECT_SQLITE,
                                         FORTRAN_SERDE_FKIND_FSTR, "abc", 3u, 0,
                                         0, 0, hp, lit, sizeof(lit), NULL);
    ASSERT_EQ(FORTRAN_SERDE_OK, fortran_serde_alloc_reset());
    ASSERT(rc >= FORTRAN_SERDE_OK);
    ASSERT_EQ(FORTRAN_SERDE_OK, fortran_serde_fault_inject_after(step));
    rc = fortran_serde_sql_scalar_to_sql(FORTRAN_SERDE_DIALECT_SQLITE,
                                         FORTRAN_SERDE_FKIND_CSTR, "abc", 4u, 0,
                                         0, 0, hp, lit, sizeof(lit), NULL);
    ASSERT_EQ(FORTRAN_SERDE_OK, fortran_serde_alloc_reset());
    ASSERT(rc >= FORTRAN_SERDE_OK);
    ASSERT_EQ(FORTRAN_SERDE_OK, fortran_serde_fault_inject_after(step));
    rc = fortran_serde_sql_scalar_to_sql(FORTRAN_SERDE_DIALECT_SQLITE,
                                         FORTRAN_SERDE_FKIND_A1, a1_in, 3u, 0,
                                         0, 0, hp, lit, sizeof(lit), NULL);
    ASSERT_EQ(FORTRAN_SERDE_OK, fortran_serde_alloc_reset());
    ASSERT(rc >= FORTRAN_SERDE_OK);
    ASSERT_EQ(FORTRAN_SERDE_OK, fortran_serde_fault_inject_after(step));
    rc = fortran_serde_sql_scalar_to_sql(FORTRAN_SERDE_DIALECT_SQLITE,
                                         FORTRAN_SERDE_FKIND_A4, a4_buf, 8u, 0,
                                         0, 0, hp, lit, sizeof(lit), NULL);
    ASSERT_EQ(FORTRAN_SERDE_OK, fortran_serde_alloc_reset());
    ASSERT(rc >= FORTRAN_SERDE_OK);
  }
  ASSERT_EQ(FORTRAN_SERDE_OK, fortran_serde_sql_params_free(hp));

  /* fs_sql_read_col_into_slot & query_scalar edge cases */
  memset(&null_vt_db, 0, sizeof(null_vt_db));
  mock_db_init(&mdb, &mvt);
  g_mcfg.is_null_rc = C_ORM_ERROR_SQL;
  ASSERT_EQ(FORTRAN_SERDE_ERROR_SQL,
            fs_sql_read_col_into_slot(&mdb, (c_orm_query_t *)&g_dummy_stmt, 0,
                                      FORTRAN_SERDE_FKIND_I32, &v32, 4u, 0, 0,
                                      NULL));

  /* NULL handling in query_scalar */
  ASSERT_EQ(FORTRAN_SERDE_OK, fortran_serde_sql_query_scalar(
                                  db, "SELECT NULL", 11u, 0, 1,
                                  FORTRAN_SERDE_FKIND_I32, NULL, 4u, 0, &is_n));
  ASSERT_EQ(1, is_n);
  ASSERT_EQ(FORTRAN_SERDE_ERROR_TYPE_MISMATCH,
            fortran_serde_sql_query_scalar(db, "SELECT NULL", 11u, 0, 1,
                                           FORTRAN_SERDE_FKIND_I32, &v32, 4u, 0,
                                           NULL));
  ASSERT_EQ(FORTRAN_SERDE_ERROR_NULL_POINTER,
            fortran_serde_sql_query_scalar(db, "SELECT 42", 9u, 0, 1,
                                           FORTRAN_SERDE_FKIND_I32, NULL, 4u, 0,
                                           &is_n));

  /* fs_parse_strict_i64 full lexical branches via SELECT '<str>' */
  ASSERT_EQ(FORTRAN_SERDE_ERROR_TYPE_MISMATCH,
            fortran_serde_sql_query_scalar(db, "SELECT ''", 9u, 0, 1,
                                           FORTRAN_SERDE_FKIND_I64, &v64, 8u, 0,
                                           NULL));
  ASSERT_EQ(FORTRAN_SERDE_OK, fortran_serde_sql_query_scalar(
                                  db, "SELECT '  42  '", 15u, 0, 1,
                                  FORTRAN_SERDE_FKIND_I64, &v64, 8u, 0, NULL));
  ASSERT_EQ(42, (int)v64);
  ASSERT_EQ(FORTRAN_SERDE_OK, fortran_serde_sql_query_scalar(
                                  db, "SELECT '+42'", 12u, 0, 1,
                                  FORTRAN_SERDE_FKIND_I64, &v64, 8u, 0, NULL));
  ASSERT_EQ(FORTRAN_SERDE_OK, fortran_serde_sql_query_scalar(
                                  db, "SELECT '-42'", 12u, 0, 1,
                                  FORTRAN_SERDE_FKIND_I64, &v64, 8u, 0, NULL));
  ASSERT_EQ(FORTRAN_SERDE_ERROR_TYPE_MISMATCH,
            fortran_serde_sql_query_scalar(db, "SELECT '/'", 10u, 0, 1,
                                           FORTRAN_SERDE_FKIND_I64, &v64, 8u, 0,
                                           NULL));
  ASSERT_EQ(FORTRAN_SERDE_ERROR_TYPE_MISMATCH,
            fortran_serde_sql_query_scalar(db, "SELECT 'abc'", 12u, 0, 1,
                                           FORTRAN_SERDE_FKIND_I64, &v64, 8u, 0,
                                           NULL));
  ASSERT_EQ(FORTRAN_SERDE_ERROR_TYPE_MISMATCH,
            fortran_serde_sql_query_scalar(db, "SELECT '42x'", 12u, 0, 1,
                                           FORTRAN_SERDE_FKIND_I64, &v64, 8u, 0,
                                           NULL));
  ASSERT_EQ(FORTRAN_SERDE_OK, fortran_serde_sql_query_scalar(
                                  db, "SELECT ' +42'", 13u, 0, 1,
                                  FORTRAN_SERDE_FKIND_I64, &v64, 8u, 0, NULL));
  ASSERT_EQ(42, (int)v64);
  ASSERT_EQ(FORTRAN_SERDE_ERROR_TYPE_MISMATCH,
            fortran_serde_sql_query_scalar(db, "SELECT '00'", 11u, 0, 1,
                                           FORTRAN_SERDE_FKIND_I64, &v64, 8u, 0,
                                           NULL));
  ASSERT_EQ(FORTRAN_SERDE_ERROR_OVERFLOW,
            fortran_serde_sql_query_scalar(
                db, "SELECT '99999999999999999999999999999'", 38u, 0, 1,
                FORTRAN_SERDE_FKIND_I64, &v64, 8u, 0, NULL));

  /* Narrowing bounds for I8, I16, I32 */
  ASSERT_EQ(FORTRAN_SERDE_ERROR_OVERFLOW,
            fortran_serde_sql_query_scalar(db, "SELECT -200", 11u, 0, 1,
                                           FORTRAN_SERDE_FKIND_I8, &v8, 1u, 0,
                                           NULL));
  ASSERT_EQ(FORTRAN_SERDE_OK, fortran_serde_sql_query_scalar(
                                  db, "SELECT 100", 10u, 0, 1,
                                  FORTRAN_SERDE_FKIND_I8, &v8, 1u, 0, NULL));
  ASSERT_EQ(FORTRAN_SERDE_ERROR_OVERFLOW,
            fortran_serde_sql_query_scalar(db, "SELECT -40000", 13u, 0, 1,
                                           FORTRAN_SERDE_FKIND_I16, &v16, 2u, 0,
                                           NULL));
  ASSERT_EQ(FORTRAN_SERDE_ERROR_OVERFLOW,
            fortran_serde_sql_query_scalar(db, "SELECT 40000", 12u, 0, 1,
                                           FORTRAN_SERDE_FKIND_I16, &v16, 2u, 0,
                                           NULL));
  ASSERT_EQ(FORTRAN_SERDE_OK, fortran_serde_sql_query_scalar(
                                  db, "SELECT 1000", 11u, 0, 1,
                                  FORTRAN_SERDE_FKIND_I16, &v16, 2u, 0, NULL));
  ASSERT_EQ(FORTRAN_SERDE_ERROR_OVERFLOW,
            fortran_serde_sql_query_scalar(db, "SELECT -3000000000", 18u, 0, 1,
                                           FORTRAN_SERDE_FKIND_I32, &v32, 4u, 0,
                                           NULL));
  ASSERT_EQ(FORTRAN_SERDE_ERROR_OVERFLOW,
            fortran_serde_sql_query_scalar(db, "SELECT 3000000000", 17u, 0, 1,
                                           FORTRAN_SERDE_FKIND_I32, &v32, 4u, 0,
                                           NULL));

  /* I128 query_scalar */
  ASSERT_EQ(FORTRAN_SERDE_ERROR_TYPE_MISMATCH,
            fortran_serde_sql_query_scalar(db, "SELECT 123", 10u, 0, 1,
                                           FORTRAN_SERDE_FKIND_I128, &v128, 16u,
                                           0, NULL));
  ASSERT_EQ(FORTRAN_SERDE_ERROR_TYPE_MISMATCH,
            fortran_serde_sql_query_scalar(db, "SELECT 'bad'", 12u, 0, 1,
                                           FORTRAN_SERDE_FKIND_I128, &v128, 16u,
                                           0, NULL));
  ASSERT_EQ(FORTRAN_SERDE_ERROR_OVERFLOW,
            fortran_serde_sql_query_scalar(
                db, "SELECT '340282366920938463463374607431768211455'", 48u, 0,
                1, FORTRAN_SERDE_FKIND_I128, &v128, 16u, 0, NULL));
  ASSERT_EQ(FORTRAN_SERDE_OK,
            fortran_serde_sql_query_scalar(db, "SELECT '12345678901234567890'",
                                           29u, 0, 1, FORTRAN_SERDE_FKIND_I128,
                                           &v128, 16u, 0, NULL));

  /* fs_parse_strict_f64 & F32/F64 */
  ASSERT_EQ(FORTRAN_SERDE_ERROR_TYPE_MISMATCH,
            fortran_serde_sql_query_scalar(db, "SELECT ''", 9u, 0, 1,
                                           FORTRAN_SERDE_FKIND_F64, &f64, 8u, 0,
                                           NULL));
  ASSERT_EQ(FORTRAN_SERDE_ERROR_TYPE_MISMATCH,
            fortran_serde_sql_query_scalar(db, "SELECT 'abc'", 12u, 0, 1,
                                           FORTRAN_SERDE_FKIND_F64, &f64, 8u, 0,
                                           NULL));
  ASSERT_EQ(FORTRAN_SERDE_OK, fortran_serde_sql_query_scalar(
                                  db, "SELECT '1.5  '", 14u, 0, 1,
                                  FORTRAN_SERDE_FKIND_F32, &f32, 4u, 0, NULL));
  ASSERT_EQ(1.5f, f32);
  ASSERT_EQ(FORTRAN_SERDE_ERROR_TYPE_MISMATCH,
            fortran_serde_sql_query_scalar(db, "SELECT '1.5xyz'", 15u, 0, 1,
                                           FORTRAN_SERDE_FKIND_F64, &f64, 8u, 0,
                                           NULL));
  ASSERT_EQ(FORTRAN_SERDE_ERROR_OVERFLOW,
            fortran_serde_sql_query_scalar(db, "SELECT '1e9999'", 15u, 0, 1,
                                           FORTRAN_SERDE_FKIND_F64, &f64, 8u, 0,
                                           NULL));

  /* BOOL query_scalar: strings '1','true','t','0','false','f','bad' + ints */
  ASSERT_EQ(FORTRAN_SERDE_OK, fortran_serde_sql_query_scalar(
                                  db, "SELECT '1'", 10u, 0, 1,
                                  FORTRAN_SERDE_FKIND_BOOL, &b1, 1u, 0, NULL));
  ASSERT_EQ(FORTRAN_SERDE_OK, fortran_serde_sql_query_scalar(
                                  db, "SELECT 'true'", 13u, 0, 1,
                                  FORTRAN_SERDE_FKIND_BOOL, &v32, 4u, 0, NULL));
  ASSERT_EQ(FORTRAN_SERDE_OK, fortran_serde_sql_query_scalar(
                                  db, "SELECT 't'", 10u, 0, 1,
                                  FORTRAN_SERDE_FKIND_BOOL, &v32, 4u, 0, NULL));
  ASSERT_EQ(FORTRAN_SERDE_OK, fortran_serde_sql_query_scalar(
                                  db, "SELECT '0'", 10u, 0, 1,
                                  FORTRAN_SERDE_FKIND_BOOL, &v32, 4u, 0, NULL));
  ASSERT_EQ(FORTRAN_SERDE_OK, fortran_serde_sql_query_scalar(
                                  db, "SELECT 'false'", 14u, 0, 1,
                                  FORTRAN_SERDE_FKIND_BOOL, &v32, 4u, 0, NULL));
  ASSERT_EQ(FORTRAN_SERDE_OK, fortran_serde_sql_query_scalar(
                                  db, "SELECT 'f'", 10u, 0, 1,
                                  FORTRAN_SERDE_FKIND_BOOL, &v32, 4u, 0, NULL));
  ASSERT_EQ(FORTRAN_SERDE_ERROR_TYPE_MISMATCH,
            fortran_serde_sql_query_scalar(db, "SELECT 'maybe'", 14u, 0, 1,
                                           FORTRAN_SERDE_FKIND_BOOL, &v32, 4u,
                                           0, NULL));
  ASSERT_EQ(FORTRAN_SERDE_OK, fortran_serde_sql_query_scalar(
                                  db, "SELECT 1", 8u, 0, 1,
                                  FORTRAN_SERDE_FKIND_BOOL, &v32, 4u, 0, NULL));
  ASSERT_EQ(FORTRAN_SERDE_OK, fortran_serde_sql_query_scalar(
                                  db, "SELECT 0", 8u, 0, 1,
                                  FORTRAN_SERDE_FKIND_BOOL, &v32, 4u, 0, NULL));

  /* FSTR / CSTR / A1 / A4 / COMPLEX128 / DECIMAL / ENUM / default */
  ASSERT_EQ(FORTRAN_SERDE_ERROR_TYPE_MISMATCH,
            fortran_serde_sql_query_scalar(db, "SELECT 123", 10u, 0, 1,
                                           FORTRAN_SERDE_FKIND_FSTR, cbuf, 8u,
                                           0, NULL));
  ASSERT_EQ(FORTRAN_SERDE_ERROR_BUFFER_TOO_SMALL,
            fortran_serde_sql_query_scalar(db, "SELECT 'hello'", 14u, 0, 1,
                                           FORTRAN_SERDE_FKIND_CSTR, cbuf, 0u,
                                           0, NULL));
  ASSERT_EQ(FORTRAN_SERDE_ERROR_TRUNCATION,
            fortran_serde_sql_query_scalar(db, "SELECT 'hello'", 14u, 0, 1,
                                           FORTRAN_SERDE_FKIND_CSTR, cbuf, 3u,
                                           0, NULL));
  ASSERT_EQ(FORTRAN_SERDE_OK, fortran_serde_sql_query_scalar(
                                  db, "SELECT 'hello'", 14u, 0, 1,
                                  FORTRAN_SERDE_FKIND_CSTR, cbuf, 8u, 0, NULL));
  ASSERT_EQ(FORTRAN_SERDE_OK, fortran_serde_sql_query_scalar(
                                  db, "SELECT 'AB'", 11u, 0, 1,
                                  FORTRAN_SERDE_FKIND_A1, a1_in, 3u, 0, NULL));
  ASSERT_EQ(FORTRAN_SERDE_OK, fortran_serde_sql_query_scalar(
                                  db, "SELECT 'ABCD'", 13u, 0, 1,
                                  FORTRAN_SERDE_FKIND_A4, a4_buf, 8u, 0, NULL));
  ASSERT_EQ(FORTRAN_SERDE_ERROR_TYPE_MISMATCH,
            fortran_serde_sql_query_scalar(db, "SELECT 123", 10u, 0, 1,
                                           FORTRAN_SERDE_FKIND_COMPLEX128,
                                           &z128, 16u, 0, NULL));
  ASSERT_EQ(FORTRAN_SERDE_ERROR_PARSE,
            fortran_serde_sql_query_scalar(db, "SELECT '{bad'", 13u, 0, 1,
                                           FORTRAN_SERDE_FKIND_COMPLEX128,
                                           &z128, 16u, 0, NULL));
  ASSERT_EQ(FORTRAN_SERDE_OK,
            fortran_serde_sql_query_scalar(
                db, "SELECT '{\"re\":2.5,\"im\":-1.5}'", 29u, 0, 1,
                FORTRAN_SERDE_FKIND_COMPLEX128, &z128, 16u, 0, NULL));
  ASSERT_EQ(FORTRAN_SERDE_ERROR_TYPE_MISMATCH,
            fortran_serde_sql_query_scalar(db, "SELECT 123", 10u, 0, 1,
                                           FORTRAN_SERDE_FKIND_DECIMAL,
                                           &bad_dec, 44u, 0, NULL));
  ASSERT_EQ(FORTRAN_SERDE_OK,
            fortran_serde_sql_query_scalar(db, "SELECT 'fast'", 13u, 0, 1,
                                           FORTRAN_SERDE_FKIND_ENUM, &v32, 4u,
                                           henum, NULL));
  ASSERT_EQ(FORTRAN_SERDE_OK,
            fortran_serde_sql_query_scalar(db, "SELECT '1'", 10u, 0, 1,
                                           FORTRAN_SERDE_FKIND_ENUM, &v32, 4u,
                                           henum, NULL));
  ASSERT_EQ(FORTRAN_SERDE_ERROR_UNKNOWN_ENUM_VARIANT,
            fortran_serde_sql_query_scalar(db, "SELECT '99'", 11u, 0, 1,
                                           FORTRAN_SERDE_FKIND_ENUM, &v32, 4u,
                                           henum, NULL));
  ASSERT_EQ(FORTRAN_SERDE_ERROR_UNKNOWN_ENUM_VARIANT,
            fortran_serde_sql_query_scalar(db, "SELECT '-3000000000'", 20u, 0,
                                           1, FORTRAN_SERDE_FKIND_ENUM, &v32,
                                           4u, henum, NULL));
  ASSERT_EQ(FORTRAN_SERDE_ERROR_UNKNOWN_ENUM_VARIANT,
            fortran_serde_sql_query_scalar(db, "SELECT '3000000000'", 19u, 0, 1,
                                           FORTRAN_SERDE_FKIND_ENUM, &v32, 4u,
                                           henum, NULL));
  ASSERT_EQ(FORTRAN_SERDE_ERROR_UNKNOWN_ENUM_VARIANT,
            fortran_serde_sql_query_scalar(db, "SELECT 'nope'", 13u, 0, 1,
                                           FORTRAN_SERDE_FKIND_ENUM, &v32, 4u,
                                           henum, NULL));
  ASSERT_EQ(FORTRAN_SERDE_ERROR_TYPE_MISMATCH,
            fortran_serde_sql_query_scalar(db, "SELECT 1", 8u, 0, 1,
                                           FORTRAN_SERDE_FKIND_ENUM, &v32, 4u,
                                           henum, NULL));
  ASSERT_EQ(FORTRAN_SERDE_ERROR_INVALID_ARGUMENT,
            fortran_serde_sql_query_scalar(db, "SELECT 1", 8u, 0, 1,
                                           FORTRAN_SERDE_FKIND_STRUCT, &v32, 4u,
                                           0, NULL));

  /* Mock driver branches for sv==NULL and get_int64/get_double/step/col_cnt
   * failures */
  mock_db_init(&mdb, &mvt);
  g_mcfg.rows_avail = 20;
  g_mcfg.col_cnt_val = 2;
  g_mcfg.get_str_rc = C_ORM_OK;
  g_mcfg.get_str_val = NULL; /* sv == NULL */
  g_mcfg.get_i64_rc = C_ORM_ERROR_SQL;
  g_mcfg.get_f64_rc = C_ORM_ERROR_SQL;
  ASSERT_EQ(FORTRAN_SERDE_ERROR_SQL,
            fortran_serde_sql_query_scalar(&mdb, "SELECT 1", 8u, 0, 1,
                                           FORTRAN_SERDE_FKIND_I32, &v32, 4u, 0,
                                           NULL));
  ASSERT_EQ(FORTRAN_SERDE_ERROR_TYPE_MISMATCH,
            fortran_serde_sql_query_scalar(&mdb, "SELECT 1", 8u, 0, 1,
                                           FORTRAN_SERDE_FKIND_I128, &v128, 16u,
                                           0, NULL));
  ASSERT_EQ(FORTRAN_SERDE_ERROR_SQL,
            fortran_serde_sql_query_scalar(&mdb, "SELECT 1", 8u, 0, 1,
                                           FORTRAN_SERDE_FKIND_F64, &f64, 8u, 0,
                                           NULL));
  ASSERT_EQ(FORTRAN_SERDE_ERROR_SQL,
            fortran_serde_sql_query_scalar(&mdb, "SELECT 1", 8u, 0, 1,
                                           FORTRAN_SERDE_FKIND_BOOL, &v32, 4u,
                                           0, NULL));
  ASSERT_EQ(FORTRAN_SERDE_ERROR_TYPE_MISMATCH,
            fortran_serde_sql_query_scalar(&mdb, "SELECT 1", 8u, 0, 1,
                                           FORTRAN_SERDE_FKIND_FSTR, cbuf, 8u,
                                           0, NULL));
  ASSERT_EQ(FORTRAN_SERDE_ERROR_TYPE_MISMATCH,
            fortran_serde_sql_query_scalar(&mdb, "SELECT 1", 8u, 0, 1,
                                           FORTRAN_SERDE_FKIND_COMPLEX128,
                                           &z128, 16u, 0, NULL));
  ASSERT_EQ(FORTRAN_SERDE_ERROR_TYPE_MISMATCH,
            fortran_serde_sql_query_scalar(&mdb, "SELECT 1", 8u, 0, 1,
                                           FORTRAN_SERDE_FKIND_DECIMAL,
                                           &bad_dec, 44u, 0, NULL));
  ASSERT_EQ(FORTRAN_SERDE_ERROR_TYPE_MISMATCH,
            fortran_serde_sql_query_scalar(&mdb, "SELECT 1", 8u, 0, 1,
                                           FORTRAN_SERDE_FKIND_ENUM, &v32, 4u,
                                           henum, NULL));

  /* query_scalar outer checks */
  ASSERT_EQ(FORTRAN_SERDE_ERROR_NULL_POINTER,
            fortran_serde_sql_query_scalar(NULL, "SELECT 1", 8u, 0, 1,
                                           FORTRAN_SERDE_FKIND_I32, &v32, 4u, 0,
                                           NULL));
  ASSERT_EQ(FORTRAN_SERDE_ERROR_NULL_POINTER,
            fortran_serde_sql_query_scalar(&null_vt_db, "SELECT 1", 8u, 0, 1,
                                           FORTRAN_SERDE_FKIND_I32, &v32, 4u, 0,
                                           NULL));
  ASSERT_EQ(FORTRAN_SERDE_ERROR_NULL_POINTER,
            fortran_serde_sql_query_scalar(db, "SELECT 1", 8u, 0, 1,
                                           FORTRAN_SERDE_FKIND_I32, NULL, 4u, 0,
                                           NULL));
  ASSERT_EQ(FORTRAN_SERDE_ERROR_OUT_OF_RANGE,
            fortran_serde_sql_query_scalar(db, "SELECT 1", 8u, 0, 0,
                                           FORTRAN_SERDE_FKIND_I32, &v32, 4u, 0,
                                           NULL));
  ASSERT_EQ(FORTRAN_SERDE_ERROR_NULL_POINTER,
            fortran_serde_sql_query_scalar(db, NULL, 5u, 0, 1,
                                           FORTRAN_SERDE_FKIND_I32, &v32, 4u, 0,
                                           NULL));
  ASSERT(fortran_serde_sql_query_scalar(db, "BAD SQL", 7u, 0, 1,
                                        FORTRAN_SERDE_FKIND_I32, &v32, 4u, 0,
                                        NULL) != FORTRAN_SERDE_OK);
  ASSERT_EQ(FORTRAN_SERDE_ERROR_INVALID_HANDLE,
            fortran_serde_sql_query_scalar(db, "SELECT 1", 8u, 9999, 1,
                                           FORTRAN_SERDE_FKIND_I32, &v32, 4u, 0,
                                           NULL));
  ASSERT_EQ(FORTRAN_SERDE_ERROR_NOT_FOUND,
            fortran_serde_sql_query_scalar(db, "SELECT 1 WHERE 1=0", 18u, 0, 1,
                                           FORTRAN_SERDE_FKIND_I32, &v32, 4u, 0,
                                           NULL));
  ASSERT_EQ(FORTRAN_SERDE_ERROR_COLUMN_MISMATCH,
            fortran_serde_sql_query_scalar(db, "SELECT 1", 8u, 0, 2,
                                           FORTRAN_SERDE_FKIND_I32, &v32, 4u, 0,
                                           NULL));
  mock_db_init(&mdb, &mvt);
  g_mcfg.step_rc = C_ORM_ERROR_STEP;
  ASSERT_EQ(FORTRAN_SERDE_ERROR_STEP,
            fortran_serde_sql_query_scalar(&mdb, "SELECT 1", 8u, 0, 1,
                                           FORTRAN_SERDE_FKIND_I32, &v32, 4u, 0,
                                           NULL));
  mock_db_init(&mdb, &mvt);
  g_mcfg.rows_avail = 1;
  g_mcfg.col_cnt_rc = C_ORM_ERROR_SQL;
  g_mcfg.get_str_rc = C_ORM_ERROR_SQL;
  g_mcfg.get_i64_val = 77;
  ASSERT_EQ(FORTRAN_SERDE_OK, fortran_serde_sql_query_scalar(
                                  &mdb, "SELECT 77", 9u, 0, 1,
                                  FORTRAN_SERDE_FKIND_I32, &v32, 4u, 0, NULL));

  /* EBCDIC codec errors & OOM */
  ASSERT_EQ(FORTRAN_SERDE_ERROR_NULL_POINTER,
            fortran_serde_sql_ebcdic_fstr_codec(1, 37u, NULL, 4u, ebcdic, 4u));
  ASSERT_EQ(FORTRAN_SERDE_ERROR_NULL_POINTER,
            fortran_serde_sql_ebcdic_fstr_codec(1, 37u, cbuf, 4u, NULL, 4u));
  ASSERT_EQ(FORTRAN_SERDE_ERROR_INVALID_ARGUMENT,
            fortran_serde_sql_ebcdic_fstr_codec(1, 37u, cbuf, 0u, ebcdic, 4u));
  ASSERT_EQ(FORTRAN_SERDE_ERROR_INVALID_ARGUMENT,
            fortran_serde_sql_ebcdic_fstr_codec(1, 37u, cbuf, 4u, ebcdic, 0u));
  ASSERT_EQ(FORTRAN_SERDE_ERROR_EBCDIC, fortran_serde_sql_ebcdic_fstr_codec(
                                            1, 9999u, cbuf, 4u, ebcdic, 4u));
  memcpy(cbuf, "ABCD", 4u);
  ASSERT_EQ(FORTRAN_SERDE_OK, fortran_serde_fault_inject_after(1));
  ASSERT_EQ(FORTRAN_SERDE_ERROR_MEMORY,
            fortran_serde_sql_ebcdic_fstr_codec(1, 37u, cbuf, 4u, ebcdic, 4u));
  ASSERT_EQ(FORTRAN_SERDE_OK, fortran_serde_alloc_reset());
  ASSERT_EQ(FORTRAN_SERDE_OK, fortran_serde_fault_inject_after(1));
  ASSERT_EQ(FORTRAN_SERDE_ERROR_MEMORY,
            fortran_serde_sql_ebcdic_fstr_codec(0, 37u, cbuf, 4u, ebcdic, 4u));
  ASSERT_EQ(FORTRAN_SERDE_OK, fortran_serde_alloc_reset());
  memset(ebcdic, 0xFF, 4u);
  ASSERT_EQ(FORTRAN_SERDE_ERROR_EBCDIC, fortran_serde_sql_ebcdic_fstr_codec(
                                            0, 1208u, cbuf, 4u, ebcdic, 4u));

  ASSERT_EQ(FORTRAN_SERDE_OK, fortran_serde_enum_free(henum));
  ASSERT_EQ(FORTRAN_SERDE_OK, fortran_serde_sql_db_close(db));
  PASS();
}

/**
 * @brief Exhaustively exercises `fortran_serde_sql_scalar_array.c` across 1D
 * vector inserts/queries, `IN` / `= ANY` predicates, single-column codecs, 2D
 * submatrices, mock errors, and OOM sweeps.
 *
 * @return Greatest test status.
 */
TEST test_sql_scalar_array_edges_and_oom(void) {
  void *db = NULL;
  c_orm_db_t mdb, null_vt_db;
  c_orm_driver_vtable_t mvt;
  fortran_serde_i32_t vec[4] = {1, 2, 3, 4}, out_vec[4], cnt = 0, hp = 0;
  double dvec[20], dout[4];
  char long_ident[140], fstr_vec[24], out_sql[512];
  fortran_serde_u32_t olen = 0u;
  fortran_serde_error_t rc;
  int pad, step, i;

  ASSERT_EQ(FORTRAN_SERDE_OK, fortran_serde_alloc_init());
  ASSERT_EQ(FORTRAN_SERDE_OK, fortran_serde_sql_db_open(":memory:", 8u, &db));
  ASSERT_EQ(FORTRAN_SERDE_OK,
            fortran_serde_sql_exec(db, "CREATE TABLE sv (s TEXT)", 24u));
  memset(&null_vt_db, 0, sizeof(null_vt_db));
  for (i = 0; i < 20; i++) {
    dvec[i] = 1.125 * (double)(i + 1);
  }

  /* insert_vec edges, >8-char FSTR truncation ignore, bad kind, mock fails */
  ASSERT_EQ(FORTRAN_SERDE_ERROR_NULL_POINTER,
            fortran_serde_sql_insert_vec(NULL, "sv", 2u, "s", 1u,
                                         FORTRAN_SERDE_FKIND_I32, vec, 4u, 1, 0,
                                         0, NULL));
  ASSERT_EQ(FORTRAN_SERDE_ERROR_NULL_POINTER,
            fortran_serde_sql_insert_vec(&null_vt_db, "sv", 2u, "s", 1u,
                                         FORTRAN_SERDE_FKIND_I32, vec, 4u, 1, 0,
                                         0, NULL));
  ASSERT_EQ(FORTRAN_SERDE_ERROR_NULL_POINTER,
            fortran_serde_sql_insert_vec(db, "sv", 2u, "s", 1u,
                                         FORTRAN_SERDE_FKIND_I32, NULL, 4u, 1,
                                         0, 0, NULL));
  ASSERT_EQ(FORTRAN_SERDE_ERROR_INVALID_ARGUMENT,
            fortran_serde_sql_insert_vec(db, "sv", 2u, "s", 1u,
                                         FORTRAN_SERDE_FKIND_I32, vec, 4u, -1,
                                         0, 0, NULL));
  ASSERT_EQ(FORTRAN_SERDE_ERROR_INVALID_ARGUMENT,
            fortran_serde_sql_insert_vec(db, "sv", 2u, "s", 1u,
                                         FORTRAN_SERDE_FKIND_I32, vec, 0u, 1, 0,
                                         0, NULL));
  ASSERT_EQ(FORTRAN_SERDE_OK,
            fortran_serde_sql_insert_vec(db, "sv", 2u, "s", 1u,
                                         FORTRAN_SERDE_FKIND_I32, NULL, 4u, 0,
                                         0, 0, NULL));
  ASSERT_EQ(FORTRAN_SERDE_ERROR_INVALID_ARGUMENT,
            fortran_serde_sql_insert_vec(db, "   ", 3u, "s", 1u,
                                         FORTRAN_SERDE_FKIND_I32, vec, 4u, 1, 0,
                                         0, NULL));
  ASSERT_EQ(FORTRAN_SERDE_ERROR_INVALID_ARGUMENT,
            fortran_serde_sql_insert_vec(db, "sv", 2u, "  ", 2u,
                                         FORTRAN_SERDE_FKIND_I32, vec, 4u, 1, 0,
                                         0, NULL));
  /* >8-char FSTR triggers lit_unused truncation which is ignored */
  memset(fstr_vec, 'A', sizeof(fstr_vec));
  ASSERT_EQ(FORTRAN_SERDE_OK,
            fortran_serde_sql_insert_vec(db, "sv", 2u, "s", 1u,
                                         FORTRAN_SERDE_FKIND_FSTR, fstr_vec,
                                         12u, 2, 0, 0, NULL));
  /* Invalid kind triggers lrc != OK && lrc != TRUNCATION + ROLLBACK */
  ASSERT_EQ(FORTRAN_SERDE_ERROR_INVALID_ARGUMENT,
            fortran_serde_sql_insert_vec(db, "sv", 2u, "s", 1u,
                                         FORTRAN_SERDE_FKIND_STRUCT, vec, 4u, 1,
                                         0, 0, NULL));
  /* Nonexistent table triggers prepare fail (q == NULL) + ROLLBACK */
  ASSERT(fortran_serde_sql_insert_vec(db, "missing_tbl", 11u, "s", 1u,
                                      FORTRAN_SERDE_FKIND_I32, vec, 4u, 1, 0, 0,
                                      NULL) != FORTRAN_SERDE_OK);

  /* Mock BEGIN fail, bind fail, step fail, reset fail on insert_vec */
  mock_db_init(&mdb, &mvt);
  g_mcfg.prepare_rc = C_ORM_ERROR_SQL;
  ASSERT_EQ(FORTRAN_SERDE_ERROR_SQL,
            fortran_serde_sql_insert_vec(&mdb, "sv", 2u, "s", 1u,
                                         FORTRAN_SERDE_FKIND_I32, vec, 4u, 1, 0,
                                         0, NULL));
  mock_db_init(&mdb, &mvt);
  g_mcfg.bind_rc = C_ORM_ERROR_BIND;
  ASSERT_EQ(FORTRAN_SERDE_ERROR_BIND,
            fortran_serde_sql_insert_vec(&mdb, "sv", 2u, "s", 1u,
                                         FORTRAN_SERDE_FKIND_I32, vec, 4u, 1, 0,
                                         0, NULL));
  mock_db_init(&mdb, &mvt);
  g_mcfg.step_fail_at = 2; /* 1=BEGIN, 2=INSERT step */
  ASSERT_EQ(FORTRAN_SERDE_ERROR_STEP,
            fortran_serde_sql_insert_vec(&mdb, "sv", 2u, "s", 1u,
                                         FORTRAN_SERDE_FKIND_I32, vec, 4u, 1, 0,
                                         0, NULL));
  mock_db_init(&mdb, &mvt);
  g_mcfg.reset_rc = C_ORM_ERROR_SQL;
  ASSERT_EQ(FORTRAN_SERDE_ERROR_SQL,
            fortran_serde_sql_insert_vec(&mdb, "sv", 2u, "s", 1u,
                                         FORTRAN_SERDE_FKIND_I32, vec, 4u, 1, 0,
                                         0, NULL));

  /* Sliding-prefix OOM sweep across insert_vec */
  memset(long_ident, 't', sizeof(long_ident));
  for (pad = 95; pad <= 122; pad++) {
    for (step = 1; step <= 6; step++) {
      mock_db_init(&mdb, &mvt);
      ASSERT_EQ(FORTRAN_SERDE_OK, fortran_serde_fault_inject_after(step));
      rc = fortran_serde_sql_insert_vec(
          &mdb, long_ident, (fortran_serde_u32_t)pad, "col_x", 5u,
          FORTRAN_SERDE_FKIND_I32, vec, 4u, 1, 0, 0, NULL);
      ASSERT_EQ(FORTRAN_SERDE_OK, fortran_serde_alloc_reset());
      ASSERT(rc >= FORTRAN_SERDE_OK);
    }
  }

  /* query_vec edges */
  ASSERT_EQ(FORTRAN_SERDE_ERROR_NULL_POINTER,
            fortran_serde_sql_query_vec(NULL, "SELECT 1", 8u, 0,
                                        FORTRAN_SERDE_FKIND_I32, out_vec, 4u, 2,
                                        0, NULL, &cnt));
  ASSERT_EQ(FORTRAN_SERDE_ERROR_NULL_POINTER,
            fortran_serde_sql_query_vec(&null_vt_db, "SELECT 1", 8u, 0,
                                        FORTRAN_SERDE_FKIND_I32, out_vec, 4u, 2,
                                        0, NULL, &cnt));
  ASSERT_EQ(FORTRAN_SERDE_ERROR_NULL_POINTER,
            fortran_serde_sql_query_vec(db, "SELECT 1", 8u, 0,
                                        FORTRAN_SERDE_FKIND_I32, out_vec, 4u, 2,
                                        0, NULL, NULL));
  ASSERT_EQ(FORTRAN_SERDE_ERROR_NULL_POINTER,
            fortran_serde_sql_query_vec(db, "SELECT 1", 8u, 0,
                                        FORTRAN_SERDE_FKIND_I32, NULL, 4u, 2, 0,
                                        NULL, &cnt));
  ASSERT_EQ(FORTRAN_SERDE_ERROR_INVALID_ARGUMENT,
            fortran_serde_sql_query_vec(db, "SELECT 1", 8u, 0,
                                        FORTRAN_SERDE_FKIND_I32, out_vec, 4u,
                                        -1, 0, NULL, &cnt));
  ASSERT_EQ(FORTRAN_SERDE_ERROR_INVALID_ARGUMENT,
            fortran_serde_sql_query_vec(db, "SELECT 1", 8u, 0,
                                        FORTRAN_SERDE_FKIND_I32, out_vec, 0u, 2,
                                        0, NULL, &cnt));
  ASSERT_EQ(FORTRAN_SERDE_ERROR_NULL_POINTER,
            fortran_serde_sql_query_vec(db, NULL, 5u, 0,
                                        FORTRAN_SERDE_FKIND_I32, out_vec, 4u, 2,
                                        0, NULL, &cnt));
  ASSERT(fortran_serde_sql_query_vec(db, "BAD SQL", 7u, 0,
                                     FORTRAN_SERDE_FKIND_I32, out_vec, 4u, 2, 0,
                                     NULL, &cnt) != FORTRAN_SERDE_OK);
  ASSERT_EQ(FORTRAN_SERDE_ERROR_INVALID_HANDLE,
            fortran_serde_sql_query_vec(db, "SELECT 1", 8u, 9999,
                                        FORTRAN_SERDE_FKIND_I32, out_vec, 4u, 2,
                                        0, NULL, &cnt));
  ASSERT_EQ(FORTRAN_SERDE_ERROR_ROW_COUNT_EXCEEDED,
            fortran_serde_sql_query_vec(db, "SELECT s FROM sv", 16u, 0,
                                        FORTRAN_SERDE_FKIND_FSTR, fstr_vec, 12u,
                                        1, 0, NULL, &cnt));
  ASSERT_EQ(FORTRAN_SERDE_ERROR_TYPE_MISMATCH,
            fortran_serde_sql_query_vec(db, "SELECT NULL", 11u, 0,
                                        FORTRAN_SERDE_FKIND_I32, out_vec, 4u, 2,
                                        0, NULL, &cnt));
  mock_db_init(&mdb, &mvt);
  g_mcfg.step_rc = C_ORM_ERROR_STEP;
  ASSERT_EQ(FORTRAN_SERDE_ERROR_STEP,
            fortran_serde_sql_query_vec(&mdb, "SELECT 1", 8u, 0,
                                        FORTRAN_SERDE_FKIND_I32, out_vec, 4u, 2,
                                        0, NULL, &cnt));

  /* render_in_list edges, pg_any with hparams, IN (...) with hparams, OOM */
  ASSERT_EQ(FORTRAN_SERDE_ERROR_NULL_POINTER,
            fortran_serde_sql_render_in_list(FORTRAN_SERDE_DIALECT_SQLITE, 0,
                                             "id", 2u, FORTRAN_SERDE_FKIND_I32,
                                             NULL, 4u, 2, 0, 0, 0, out_sql,
                                             sizeof(out_sql), NULL));
  ASSERT_EQ(FORTRAN_SERDE_ERROR_INVALID_ARGUMENT,
            fortran_serde_sql_render_in_list(FORTRAN_SERDE_DIALECT_SQLITE, 0,
                                             "id", 2u, FORTRAN_SERDE_FKIND_I32,
                                             vec, 4u, 0, 0, 0, 0, out_sql,
                                             sizeof(out_sql), NULL));
  ASSERT_EQ(FORTRAN_SERDE_ERROR_INVALID_ARGUMENT,
            fortran_serde_sql_render_in_list(FORTRAN_SERDE_DIALECT_SQLITE, 0,
                                             "id", 2u, FORTRAN_SERDE_FKIND_I32,
                                             vec, 0u, 2, 0, 0, 0, out_sql,
                                             sizeof(out_sql), NULL));
  ASSERT_EQ(FORTRAN_SERDE_ERROR_INVALID_ARGUMENT,
            fortran_serde_sql_render_in_list(
                (fortran_serde_sql_dialect_t)(-1), 0, "id", 2u,
                FORTRAN_SERDE_FKIND_I32, vec, 4u, 2, 0, 0, 0, out_sql,
                sizeof(out_sql), NULL));
  ASSERT_EQ(FORTRAN_SERDE_ERROR_INVALID_ARGUMENT,
            fortran_serde_sql_render_in_list((fortran_serde_sql_dialect_t)99, 0,
                                             "id", 2u, FORTRAN_SERDE_FKIND_I32,
                                             vec, 4u, 2, 0, 0, 0, out_sql,
                                             sizeof(out_sql), NULL));
  ASSERT_EQ(FORTRAN_SERDE_ERROR_INVALID_HANDLE,
            fortran_serde_sql_render_in_list(FORTRAN_SERDE_DIALECT_SQLITE, 0,
                                             "id", 2u, FORTRAN_SERDE_FKIND_I32,
                                             vec, 4u, 2, 0, 0, 9999, out_sql,
                                             sizeof(out_sql), NULL));
  ASSERT_EQ(FORTRAN_SERDE_ERROR_INVALID_ARGUMENT,
            fortran_serde_sql_render_in_list(FORTRAN_SERDE_DIALECT_SQLITE, 0,
                                             "   ", 3u, FORTRAN_SERDE_FKIND_I32,
                                             vec, 4u, 2, 0, 0, 0, out_sql,
                                             sizeof(out_sql), NULL));

  ASSERT_EQ(FORTRAN_SERDE_OK, fortran_serde_sql_params_create(&hp));
  ASSERT_EQ(FORTRAN_SERDE_OK, fortran_serde_sql_render_in_list(
                                  FORTRAN_SERDE_DIALECT_POSTGRES, 0, "id", 2u,
                                  FORTRAN_SERDE_FKIND_I32, vec, 4u, 2, 0, 0, 0,
                                  out_sql, sizeof(out_sql), &olen));
  ASSERT_EQ(FORTRAN_SERDE_OK, fortran_serde_sql_render_in_list(
                                  FORTRAN_SERDE_DIALECT_POSTGRES, 1, "id", 2u,
                                  FORTRAN_SERDE_FKIND_I32, vec, 4u, 3, 0, 0, hp,
                                  out_sql, sizeof(out_sql), &olen));
  ASSERT_EQ(FORTRAN_SERDE_ERROR_INVALID_ARGUMENT,
            fortran_serde_sql_render_in_list(
                FORTRAN_SERDE_DIALECT_POSTGRES, 1, "id", 2u,
                FORTRAN_SERDE_FKIND_STRUCT, vec, 4u, 2, 0, 0, hp, out_sql,
                sizeof(out_sql), NULL));
  ASSERT_EQ(FORTRAN_SERDE_OK, fortran_serde_sql_render_in_list(
                                  FORTRAN_SERDE_DIALECT_SQLITE, 0, "s", 1u,
                                  FORTRAN_SERDE_FKIND_FSTR, fstr_vec, 12u, 2, 0,
                                  0, hp, out_sql, sizeof(out_sql), NULL));
  ASSERT_EQ(FORTRAN_SERDE_ERROR_INVALID_ARGUMENT,
            fortran_serde_sql_render_in_list(
                FORTRAN_SERDE_DIALECT_SQLITE, 0, "s", 1u,
                FORTRAN_SERDE_FKIND_STRUCT, vec, 4u, 2, 0, 0, hp, out_sql,
                sizeof(out_sql), NULL));

  /* Sliding-prefix OOM sweeps on render_in_list (pg_any=1 & pg_any=0) */
  for (pad = 95; pad <= 126; pad++) {
    for (step = 1; step <= 12; step++) {
      ASSERT_EQ(FORTRAN_SERDE_OK, fortran_serde_fault_inject_after(step));
      rc = fortran_serde_sql_render_in_list(
          FORTRAN_SERDE_DIALECT_POSTGRES, 1, long_ident,
          (fortran_serde_u32_t)pad, FORTRAN_SERDE_FKIND_F64, dvec,
          sizeof(double), 18, 0, 0, hp, out_sql, sizeof(out_sql), NULL);
      ASSERT_EQ(FORTRAN_SERDE_OK, fortran_serde_alloc_reset());
      ASSERT(rc >= FORTRAN_SERDE_OK);
      ASSERT_EQ(FORTRAN_SERDE_OK, fortran_serde_fault_inject_after(step));
      rc = fortran_serde_sql_render_in_list(
          FORTRAN_SERDE_DIALECT_SQLITE, 0, long_ident, (fortran_serde_u32_t)pad,
          FORTRAN_SERDE_FKIND_I32, vec, 4u, 4, 0, 0, 0, out_sql,
          sizeof(out_sql), NULL);
      ASSERT_EQ(FORTRAN_SERDE_OK, fortran_serde_alloc_reset());
      ASSERT(rc >= FORTRAN_SERDE_OK);
    }
  }
  ASSERT_EQ(FORTRAN_SERDE_OK, fortran_serde_sql_params_free(hp));

  /* vec_f64_column_codec edges & OOM */
  ASSERT_EQ(FORTRAN_SERDE_ERROR_INVALID_ARGUMENT,
            fortran_serde_sql_vec_f64_column_codec(FORTRAN_SERDE_VEC_COL_JSON,
                                                   1, dvec, -1, NULL, out_sql,
                                                   sizeof(out_sql), NULL));
  ASSERT_EQ(FORTRAN_SERDE_ERROR_NULL_POINTER,
            fortran_serde_sql_vec_f64_column_codec(FORTRAN_SERDE_VEC_COL_JSON,
                                                   1, NULL, 2, NULL, out_sql,
                                                   sizeof(out_sql), NULL));
  ASSERT_EQ(FORTRAN_SERDE_OK, fortran_serde_sql_vec_f64_column_codec(
                                  FORTRAN_SERDE_VEC_COL_JSON, 1, NULL, 0, NULL,
                                  out_sql, sizeof(out_sql), NULL));
  dout[0] = strtod("nan", NULL);
  ASSERT(fortran_serde_sql_vec_f64_column_codec(
             FORTRAN_SERDE_VEC_COL_JSON, 1, dout, 1, NULL, out_sql,
             sizeof(out_sql), NULL) != FORTRAN_SERDE_OK);
  ASSERT_EQ(FORTRAN_SERDE_ERROR_INVALID_ARGUMENT,
            fortran_serde_sql_vec_f64_column_codec(
                (fortran_serde_sql_vec_col_mode_t)99, 1, dvec, 1, NULL, out_sql,
                sizeof(out_sql), NULL));
  strcpy(out_sql, "[1.0]");
  ASSERT_EQ(FORTRAN_SERDE_ERROR_NULL_POINTER,
            fortran_serde_sql_vec_f64_column_codec(FORTRAN_SERDE_VEC_COL_JSON,
                                                   0, dout, 2, NULL, out_sql,
                                                   5u, NULL));
  strcpy(out_sql, "{bad");
  ASSERT_EQ(FORTRAN_SERDE_ERROR_PARSE, fortran_serde_sql_vec_f64_column_codec(
                                           FORTRAN_SERDE_VEC_COL_JSON, 0, dout,
                                           2, &cnt, out_sql, 4u, NULL));
  ASSERT_EQ(
      FORTRAN_SERDE_ERROR_NULL_POINTER,
      fortran_serde_sql_vec_f64_column_codec(FORTRAN_SERDE_VEC_COL_PG_ARRAY, 0,
                                             dout, 2, &cnt, NULL, 4u, NULL));
  strcpy(out_sql, "{");
  ASSERT_EQ(FORTRAN_SERDE_ERROR_PARSE, fortran_serde_sql_vec_f64_column_codec(
                                           FORTRAN_SERDE_VEC_COL_PG_ARRAY, 0,
                                           dout, 2, &cnt, out_sql, 1u, NULL));
  strcpy(out_sql, "[1.0]");
  ASSERT_EQ(FORTRAN_SERDE_ERROR_PARSE, fortran_serde_sql_vec_f64_column_codec(
                                           FORTRAN_SERDE_VEC_COL_PG_ARRAY, 0,
                                           dout, 2, &cnt, out_sql, 5u, NULL));
  strcpy(out_sql, "{1.0]");
  ASSERT_EQ(FORTRAN_SERDE_ERROR_PARSE, fortran_serde_sql_vec_f64_column_codec(
                                           FORTRAN_SERDE_VEC_COL_PG_ARRAY, 0,
                                           dout, 2, &cnt, out_sql, 5u, NULL));
  strcpy(out_sql, "{bad}");
  ASSERT_EQ(FORTRAN_SERDE_ERROR_PARSE, fortran_serde_sql_vec_f64_column_codec(
                                           FORTRAN_SERDE_VEC_COL_PG_ARRAY, 0,
                                           dout, 2, &cnt, out_sql, 5u, NULL));

  /* BLOB_HEX decode: NULL, bad length, buffer too small, lowercase a-f, bad
   * hex chars '/', ':', 'G', 'g' in hi and lo nibbles */
  ASSERT_EQ(
      FORTRAN_SERDE_ERROR_NULL_POINTER,
      fortran_serde_sql_vec_f64_column_codec(FORTRAN_SERDE_VEC_COL_BLOB_HEX, 0,
                                             dout, 2, &cnt, NULL, 4u, NULL));
  strcpy(out_sql, "0123");
  ASSERT_EQ(FORTRAN_SERDE_ERROR_PARSE, fortran_serde_sql_vec_f64_column_codec(
                                           FORTRAN_SERDE_VEC_COL_BLOB_HEX, 0,
                                           dout, 2, &cnt, out_sql, 4u, NULL));
  strcpy(out_sql, "000000000000F03F000000000000F03F");
  ASSERT_EQ(FORTRAN_SERDE_ERROR_BUFFER_TOO_SMALL,
            fortran_serde_sql_vec_f64_column_codec(
                FORTRAN_SERDE_VEC_COL_BLOB_HEX, 0, dout, 1, &cnt, out_sql, 32u,
                NULL));
  strcpy(out_sql, "000000000000f03f");
  ASSERT_EQ(FORTRAN_SERDE_OK, fortran_serde_sql_vec_f64_column_codec(
                                  FORTRAN_SERDE_VEC_COL_BLOB_HEX, 0, dout, 2,
                                  &cnt, out_sql, 16u, NULL));
  strcpy(out_sql, "/000000000000000");
  ASSERT_EQ(FORTRAN_SERDE_ERROR_PARSE, fortran_serde_sql_vec_f64_column_codec(
                                           FORTRAN_SERDE_VEC_COL_BLOB_HEX, 0,
                                           dout, 2, &cnt, out_sql, 16u, NULL));
  strcpy(out_sql, "0:00000000000000");
  ASSERT_EQ(FORTRAN_SERDE_ERROR_PARSE, fortran_serde_sql_vec_f64_column_codec(
                                           FORTRAN_SERDE_VEC_COL_BLOB_HEX, 0,
                                           dout, 2, &cnt, out_sql, 16u, NULL));
  strcpy(out_sql, "0G00000000000000");
  ASSERT_EQ(FORTRAN_SERDE_ERROR_PARSE, fortran_serde_sql_vec_f64_column_codec(
                                           FORTRAN_SERDE_VEC_COL_BLOB_HEX, 0,
                                           dout, 2, &cnt, out_sql, 16u, NULL));
  strcpy(out_sql, "0g00000000000000");
  ASSERT_EQ(FORTRAN_SERDE_ERROR_PARSE, fortran_serde_sql_vec_f64_column_codec(
                                           FORTRAN_SERDE_VEC_COL_BLOB_HEX, 0,
                                           dout, 2, &cnt, out_sql, 16u, NULL));
  strcpy(out_sql, "{}");
  ASSERT_EQ(FORTRAN_SERDE_ERROR_INVALID_ARGUMENT,
            fortran_serde_sql_vec_f64_column_codec(
                (fortran_serde_sql_vec_col_mode_t)99, 0, dout, 2, &cnt, out_sql,
                2u, NULL));

  for (i = 1; i <= 20; i++) {
    for (step = 1; step <= 6; step++) {
      ASSERT_EQ(FORTRAN_SERDE_OK, fortran_serde_fault_inject_after(step));
      rc = fortran_serde_sql_vec_f64_column_codec(
          FORTRAN_SERDE_VEC_COL_PG_ARRAY, 1, dvec, i, NULL, out_sql,
          sizeof(out_sql), NULL);
      ASSERT_EQ(FORTRAN_SERDE_OK, fortran_serde_alloc_reset());
      ASSERT(rc >= FORTRAN_SERDE_OK);
      ASSERT_EQ(FORTRAN_SERDE_OK, fortran_serde_fault_inject_after(step));
      rc = fortran_serde_sql_vec_f64_column_codec(
          FORTRAN_SERDE_VEC_COL_BLOB_HEX, 1, dvec, i, NULL, out_sql,
          sizeof(out_sql), NULL);
      ASSERT_EQ(FORTRAN_SERDE_OK, fortran_serde_alloc_reset());
      ASSERT(rc >= FORTRAN_SERDE_OK);
    }
  }

  /* matrix_f64 edges & mock driver errors */
  ASSERT_EQ(FORTRAN_SERDE_ERROR_NULL_POINTER,
            fortran_serde_sql_matrix_f64(NULL, 1, "SELECT 1", 8u, dvec, 2, 2, 1,
                                         NULL));
  ASSERT_EQ(FORTRAN_SERDE_ERROR_NULL_POINTER,
            fortran_serde_sql_matrix_f64(&null_vt_db, 1, "SELECT 1", 8u, dvec,
                                         2, 2, 1, NULL));
  ASSERT_EQ(
      FORTRAN_SERDE_ERROR_NULL_POINTER,
      fortran_serde_sql_matrix_f64(db, 1, "SELECT 1", 8u, NULL, 2, 2, 1, NULL));
  ASSERT_EQ(FORTRAN_SERDE_ERROR_INVALID_ARGUMENT,
            fortran_serde_sql_matrix_f64(db, 1, "SELECT 1", 8u, dvec, 2, -1, 1,
                                         NULL));
  ASSERT_EQ(
      FORTRAN_SERDE_ERROR_INVALID_ARGUMENT,
      fortran_serde_sql_matrix_f64(db, 1, "SELECT 1", 8u, dvec, 2, 2, 0, NULL));
  ASSERT_EQ(
      FORTRAN_SERDE_ERROR_INVALID_ARGUMENT,
      fortran_serde_sql_matrix_f64(db, 1, "SELECT 1", 8u, dvec, 1, 2, 1, NULL));
  ASSERT_EQ(FORTRAN_SERDE_ERROR_NULL_POINTER,
            fortran_serde_sql_matrix_f64(db, 1, NULL, 5u, dvec, 2, 2, 1, NULL));
  ASSERT_EQ(FORTRAN_SERDE_OK, fortran_serde_sql_matrix_f64(
                                  db, 1, "SELECT 1", 8u, NULL, 0, 0, 1, NULL));
  ASSERT(fortran_serde_sql_matrix_f64(db, 1, "INSERT INTO nope VALUES (?)", 27u,
                                      dvec, 1, 1, 1, NULL) != FORTRAN_SERDE_OK);
  mock_db_init(&mdb, &mvt);
  g_mcfg.prepare_rc = C_ORM_ERROR_SQL;
  ASSERT_EQ(FORTRAN_SERDE_ERROR_SQL,
            fortran_serde_sql_matrix_f64(&mdb, 1, "INSERT INTO m VALUES (?)",
                                         24u, dvec, 1, 1, 1, NULL));
  mock_db_init(&mdb, &mvt);
  g_mcfg.bind_rc = C_ORM_ERROR_BIND;
  ASSERT_EQ(FORTRAN_SERDE_ERROR_BIND,
            fortran_serde_sql_matrix_f64(&mdb, 1, "INSERT INTO m VALUES (?)",
                                         24u, dvec, 1, 1, 1, NULL));
  mock_db_init(&mdb, &mvt);
  g_mcfg.step_fail_at = 2;
  ASSERT_EQ(FORTRAN_SERDE_ERROR_STEP,
            fortran_serde_sql_matrix_f64(&mdb, 1, "INSERT INTO m VALUES (?)",
                                         24u, dvec, 1, 1, 1, NULL));
  mock_db_init(&mdb, &mvt);
  g_mcfg.reset_rc = C_ORM_ERROR_SQL;
  ASSERT_EQ(FORTRAN_SERDE_ERROR_SQL,
            fortran_serde_sql_matrix_f64(&mdb, 1, "INSERT INTO m VALUES (?)",
                                         24u, dvec, 1, 1, 1, NULL));

  /* matrix_f64 query errors */
  ASSERT(fortran_serde_sql_matrix_f64(db, 0, "BAD SQL", 7u, dout, 2, 2, 1,
                                      &cnt) != FORTRAN_SERDE_OK);
  ASSERT_EQ(FORTRAN_SERDE_ERROR_COLUMN_MISMATCH,
            fortran_serde_sql_matrix_f64(db, 0, "SELECT 1.0", 10u, dout, 2, 2,
                                         2, &cnt));
  ASSERT_EQ(FORTRAN_SERDE_ERROR_ROW_COUNT_EXCEEDED,
            fortran_serde_sql_matrix_f64(db, 0,
                                         "SELECT 1.0 UNION ALL SELECT 2.0", 31u,
                                         dout, 1, 1, 1, NULL));
  ASSERT_EQ(FORTRAN_SERDE_ERROR_TYPE_MISMATCH,
            fortran_serde_sql_matrix_f64(db, 0, "SELECT 'bad'", 12u, dout, 2, 2,
                                         1, &cnt));
  mock_db_init(&mdb, &mvt);
  g_mcfg.step_rc = C_ORM_ERROR_STEP;
  ASSERT_EQ(FORTRAN_SERDE_ERROR_STEP,
            fortran_serde_sql_matrix_f64(&mdb, 0, "SELECT 1.0", 10u, dout, 2, 2,
                                         1, &cnt));
  mock_db_init(&mdb, &mvt);
  g_mcfg.rows_avail = 1;
  g_mcfg.col_cnt_rc = C_ORM_ERROR_SQL;
  g_mcfg.get_str_rc = C_ORM_ERROR_SQL;
  g_mcfg.get_f64_val = 9.0;
  ASSERT_EQ(FORTRAN_SERDE_OK,
            fortran_serde_sql_matrix_f64(&mdb, 0, "SELECT 9.0", 10u, dout, 2, 2,
                                         1, NULL));

  ASSERT_EQ(FORTRAN_SERDE_OK, fortran_serde_sql_db_close(db));
  PASS();
}

/**
 * @brief Constructs a rich `STRUCT_META` descriptor covering all DDL column
 * types, default JSON variants, foreign keys, and enum CHECK edge cases.
 *
 * @param[in] tname Table identifier string.
 * @param[in] tlen Byte length of `tname`.
 * @param[in] henum_full Populated `ENUM_META` handle with skipped and active
 * variants.
 * @param[in] henum_empty Empty `ENUM_META` handle (`vcnt == 0`).
 * @param[in] hchild Child `STRUCT_META` handle.
 * @param[out] out_hm Receives constructed `STRUCT_META` handle.
 * @return `FORTRAN_SERDE_OK` or error code.
 */
static fortran_serde_error_t
build_rich_ddl_struct(const char *tname, fortran_serde_u32_t tlen,
                      fortran_serde_i32_t henum_full,
                      fortran_serde_i32_t henum_empty,
                      fortran_serde_i32_t hchild, fortran_serde_i32_t *out_hm) {
  fortran_serde_i32_t hm = 0, fi = 0;
  fortran_serde_error_t rc = FORTRAN_SERDE_OK;
  rc = fortran_serde_error_keep(
      rc, fortran_serde_struct_create(tname, tlen, sizeof(complex_row_pod_t),
                                      FORTRAN_SERDE_CASE_NONE, 0, &hm));
  rc = fortran_serde_error_keep(
      rc, fortran_serde_struct_add_field(
              hm, "skip_both", 9u, FORTRAN_SERDE_FKIND_I32, 0u, 4u, 0, &fi));
  rc = fortran_serde_error_keep(
      rc, fortran_serde_struct_field_set_serde(hm, fi, NULL, 0u, NULL, 0u, 1, 1,
                                               FORTRAN_SERDE_SKIP_IF_NONE, 0, 1,
                                               -1, NULL, 0u));
  rc = fortran_serde_error_keep(
      rc, fortran_serde_struct_add_field(hm, "id", 2u, FORTRAN_SERDE_FKIND_I32,
                                         0u, 4u, 1, &fi));
  rc = fortran_serde_error_keep(
      rc, fortran_serde_struct_field_set_sql(hm, fi, 1, 1, NULL, 0u, NULL, 0u));
  rc = fortran_serde_error_keep(
      rc, fortran_serde_struct_add_field(hm, "i8v", 3u, FORTRAN_SERDE_FKIND_I8,
                                         0u, 1u, 1, &fi));
  rc = fortran_serde_error_keep(
      rc, fortran_serde_struct_field_set_serde(hm, fi, NULL, 0u, NULL, 0u, 0, 0,
                                               FORTRAN_SERDE_SKIP_IF_NONE, 0, 0,
                                               -1, "0", 1u));
  rc = fortran_serde_error_keep(rc, fortran_serde_struct_field_set_sql(
                                        hm, fi, 0, 1, "parent", 6u, NULL, 0u));
  rc = fortran_serde_error_keep(
      rc, fortran_serde_struct_add_field(
              hm, "i16v", 4u, FORTRAN_SERDE_FKIND_I16, 0u, 2u, 0, &fi));
  rc = fortran_serde_error_keep(
      rc, fortran_serde_struct_field_set_serde(hm, fi, NULL, 0u, NULL, 0u, 1, 0,
                                               FORTRAN_SERDE_SKIP_IF_NONE, 0, 1,
                                               -1, "CURRENT_TIMESTAMP", 17u));
  rc = fortran_serde_error_keep(
      rc, fortran_serde_struct_add_field(
              hm, "i64v", 4u, FORTRAN_SERDE_FKIND_I64, 0u, 8u, 0, &fi));
  rc = fortran_serde_error_keep(rc, fortran_serde_struct_field_set_sql(
                                        hm, fi, 0, 0, "parent", 6u, "pid", 3u));
  rc = fortran_serde_error_keep(
      rc, fortran_serde_struct_add_field(
              hm, "i128v", 5u, FORTRAN_SERDE_FKIND_I128, 0u, 16u, 0, NULL));
  rc = fortran_serde_error_keep(
      rc, fortran_serde_struct_add_field(
              hm, "f32v", 4u, FORTRAN_SERDE_FKIND_F32, 0u, 4u, 0, NULL));
  rc = fortran_serde_error_keep(
      rc, fortran_serde_struct_add_field(
              hm, "f64v", 4u, FORTRAN_SERDE_FKIND_F64, 0u, 8u, 0, NULL));
  rc = fortran_serde_error_keep(
      rc, fortran_serde_struct_add_field(
              hm, "bool_t", 6u, FORTRAN_SERDE_FKIND_BOOL, 0u, 4u, 0, &fi));
  rc = fortran_serde_error_keep(
      rc, fortran_serde_struct_field_set_serde(hm, fi, NULL, 0u, NULL, 0u, 0, 0,
                                               FORTRAN_SERDE_SKIP_IF_NONE, 0, 1,
                                               -1, "true", 4u));
  rc = fortran_serde_error_keep(
      rc, fortran_serde_struct_add_field(
              hm, "bool_f", 6u, FORTRAN_SERDE_FKIND_BOOL, 0u, 4u, 0, &fi));
  rc = fortran_serde_error_keep(
      rc, fortran_serde_struct_field_set_serde(hm, fi, NULL, 0u, NULL, 0u, 0, 1,
                                               FORTRAN_SERDE_SKIP_IF_NONE, 0, 1,
                                               -1, "false", 5u));
  rc = fortran_serde_error_keep(
      rc, fortran_serde_struct_add_field(
              hm, "fstr0", 5u, FORTRAN_SERDE_FKIND_FSTR, 0u, 0u, 0, &fi));
  rc = fortran_serde_error_keep(
      rc, fortran_serde_struct_field_set_serde(hm, fi, NULL, 0u, NULL, 0u, 0, 0,
                                               FORTRAN_SERDE_SKIP_IF_NONE, 0, 1,
                                               -1, "\"hi\"", 4u));
  rc = fortran_serde_error_keep(
      rc, fortran_serde_struct_add_field(
              hm, "cstrv", 5u, FORTRAN_SERDE_FKIND_CSTR, 0u, 8u, 0, NULL));
  rc = fortran_serde_error_keep(
      rc, fortran_serde_struct_add_field(
              hm, "a1_fix", 6u, FORTRAN_SERDE_FKIND_A1, 0u, 16u, 0, &fi));
  rc = fortran_serde_error_keep(
      rc, fortran_serde_struct_field_set_ref(hm, fi, 0, 0, 4, -1));
  rc = fortran_serde_error_keep(
      rc, fortran_serde_struct_add_field(
              hm, "a1_raw", 6u, FORTRAN_SERDE_FKIND_A1, 0u, 8u, 0, NULL));
  rc = fortran_serde_error_keep(
      rc, fortran_serde_struct_add_field(hm, "a4v", 3u, FORTRAN_SERDE_FKIND_A4,
                                         0u, 8u, 0, NULL));
  rc = fortran_serde_error_keep(
      rc, fortran_serde_struct_add_field(
              hm, "decv", 4u, FORTRAN_SERDE_FKIND_DECIMAL, 0u, 44u, 0, NULL));
  rc = fortran_serde_error_keep(
      rc, fortran_serde_struct_add_field(
              hm, "e_noref", 7u, FORTRAN_SERDE_FKIND_ENUM, 0u, 4u, 0, NULL));
  rc = fortran_serde_error_keep(
      rc, fortran_serde_struct_add_field(
              hm, "e_badref", 8u, FORTRAN_SERDE_FKIND_ENUM, 0u, 4u, 0, &fi));
  rc = fortran_serde_error_keep(
      rc, fortran_serde_struct_field_set_ref(hm, fi, 9999, 0, 0, -1));
  rc = fortran_serde_error_keep(
      rc, fortran_serde_struct_add_field(
              hm, "e_empty", 7u, FORTRAN_SERDE_FKIND_ENUM, 0u, 4u, 0, &fi));
  rc = fortran_serde_error_keep(
      rc, fortran_serde_struct_field_set_ref(hm, fi, henum_empty, 0, 0, -1));
  rc = fortran_serde_error_keep(
      rc, fortran_serde_struct_add_field(
              hm, "e_str", 5u, FORTRAN_SERDE_FKIND_ENUM, 0u, 4u, 0, &fi));
  rc = fortran_serde_error_keep(
      rc, fortran_serde_struct_field_set_ref(hm, fi, henum_full, 0, 0, -1));
  rc = fortran_serde_error_keep(
      rc, fortran_serde_struct_add_field(
              hm, "e_int", 5u, FORTRAN_SERDE_FKIND_ENUM, 0u, 4u, 0, &fi));
  rc = fortran_serde_error_keep(
      rc, fortran_serde_struct_field_set_ref(hm, fi, henum_full, 1, 0, -1));
  rc = fortran_serde_error_keep(
      rc, fortran_serde_struct_add_field(
              hm, "nested", 6u, FORTRAN_SERDE_FKIND_STRUCT, 0u, 4u, 0, &fi));
  rc = fortran_serde_error_keep(
      rc, fortran_serde_struct_field_set_ref(hm, fi, hchild, 0, 0, -1));
  *out_hm = hm;
  return rc;
}

/**
 * @brief Exhaustively exercises `fortran_serde_sql_struct.c` and
 * `fortran_serde_sql_struct_array.c` across DDL, DML, AOS, SOA,
 * `ABSTRACT_STRUCT`, `ABSTRACT_ARRAY`, mock vtable errors, and OOM sweeps.
 *
 * @return Greatest test status.
 */
TEST test_sql_struct_and_array_edges_and_oom(void) {
  static const char full_ddl[] = "CREATE TABLE full_tbl ("
                                 "c_small SMALLINT PRIMARY KEY, "
                                 "c_int INT UNIQUE, "
                                 "c_big BIGINT NOT NULL, "
                                 "c_flt FLOAT DEFAULT 1, "
                                 "c_dbl DOUBLE, "
                                 "c_bool BOOLEAN, "
                                 "c_dec DECIMAL(10, 2), "
                                 "c_num NUMERIC(10, 2), "
                                 "c_dflt DECFLOAT(34), "
                                 "c_vc VARCHAR(32) REFERENCES parent_tbl(pid), "
                                 "c_txt TEXT REFERENCES bare_parent);";
  void *db = NULL, *raw_ptr = NULL;
  c_orm_db_t mdb, null_vt_db;
  c_orm_driver_vtable_t mvt;
  fortran_serde_i32_t henum = 0, henum_empty = 0, hchild = 0, hempty_s = 0;
  fortran_serde_i32_t hrich = 0, hddl = 0, hdml = 0, hno_pk = 0, hzero_sz = 0;
  fortran_serde_i32_t hrec = 0, hchild_rec = 0, hp = 0, hab = 0, hab_arr = 0;
  fortran_serde_i32_t fi = 0, cnt = 0, vt = 0;
  fortran_serde_i64_t iv = 0;
  double fv = 0.0;
  complex_row_pod_t row_in[2], row_out[2];
  child_pod_t child_val;
  struct fs_struct_meta *smeta_ptr = NULL;
  cdd_c_abstract_struct_array_t *ab_raw = NULL;
  char sql_buf[2048], long_tbl[140];
  fortran_serde_u32_t slen = 0u;
  fortran_serde_error_t rc;
  int d, pad, step, op;

  ASSERT_EQ(FORTRAN_SERDE_OK, fortran_serde_alloc_init());
  ASSERT_EQ(FORTRAN_SERDE_OK, fortran_serde_sql_db_open(":memory:", 8u, &db));
  memset(&null_vt_db, 0, sizeof(null_vt_db));

  ASSERT_EQ(FORTRAN_SERDE_OK,
            fortran_serde_enum_create("EFull", 5u, FORTRAN_SERDE_CASE_LOWERCASE,
                                      0, &henum));
  ASSERT_EQ(FORTRAN_SERDE_OK, fortran_serde_enum_add_variant(
                                  henum, "SKIP_ME", 7u, 0, NULL, 0u, 1, NULL));
  ASSERT_EQ(FORTRAN_SERDE_OK, fortran_serde_enum_add_variant(
                                  henum, "ONE", 3u, 1, NULL, 0u, 0, NULL));
  ASSERT_EQ(FORTRAN_SERDE_OK, fortran_serde_enum_add_variant(
                                  henum, "TWO", 3u, 2, NULL, 0u, 0, NULL));
  ASSERT_EQ(FORTRAN_SERDE_OK,
            fortran_serde_enum_create(
                "EEmpty", 6u, FORTRAN_SERDE_CASE_LOWERCASE, 0, &henum_empty));
  ASSERT_EQ(FORTRAN_SERDE_OK,
            fortran_serde_struct_create("child", 5u, sizeof(child_pod_t),
                                        FORTRAN_SERDE_CASE_NONE, 0, &hchild));
  ASSERT_EQ(FORTRAN_SERDE_OK,
            fortran_serde_struct_add_field(
                hchild, "x", 1u, FORTRAN_SERDE_FKIND_I32,
                (fortran_serde_u32_t)offsetof(child_pod_t, x), 4u, 1, NULL));
  ASSERT_EQ(FORTRAN_SERDE_OK,
            fortran_serde_struct_create("empty_s", 7u, 4u,
                                        FORTRAN_SERDE_CASE_NONE, 0, &hempty_s));

  /* 1. struct_to_ddl across all 5 dialects + validation + sliding OOM */
  ASSERT_EQ(FORTRAN_SERDE_ERROR_INVALID_ARGUMENT,
            fortran_serde_sql_struct_to_ddl((fortran_serde_sql_dialect_t)(-1),
                                            hchild, sql_buf, sizeof(sql_buf),
                                            NULL));
  ASSERT_EQ(FORTRAN_SERDE_ERROR_INVALID_ARGUMENT,
            fortran_serde_sql_struct_to_ddl((fortran_serde_sql_dialect_t)99,
                                            hchild, sql_buf, sizeof(sql_buf),
                                            NULL));
  ASSERT_EQ(FORTRAN_SERDE_ERROR_INVALID_HANDLE,
            fortran_serde_sql_struct_to_ddl(FORTRAN_SERDE_DIALECT_SQLITE, 9999,
                                            sql_buf, sizeof(sql_buf), NULL));
  ASSERT_EQ(FORTRAN_SERDE_ERROR_INVALID_ARGUMENT,
            fortran_serde_sql_struct_to_ddl(FORTRAN_SERDE_DIALECT_SQLITE,
                                            hempty_s, sql_buf, sizeof(sql_buf),
                                            NULL));

  ASSERT_EQ(
      FORTRAN_SERDE_OK,
      build_rich_ddl_struct("rich_t", 6u, henum, henum_empty, hchild, &hrich));
  for (d = 0; d <= 4; d++) {
    ASSERT_EQ(FORTRAN_SERDE_OK, fortran_serde_sql_struct_to_ddl(
                                    (fortran_serde_sql_dialect_t)d, hrich,
                                    sql_buf, sizeof(sql_buf), &slen));
  }
  ASSERT_EQ(FORTRAN_SERDE_OK, fortran_serde_struct_free(hrich));

  /* Sliding table-name + OOM sweep on struct_to_ddl */
  memset(long_tbl, 'r', sizeof(long_tbl));
  for (pad = 1; pad <= 122; pad += 3) {
    ASSERT_EQ(FORTRAN_SERDE_OK,
              build_rich_ddl_struct(long_tbl, (fortran_serde_u32_t)pad, henum,
                                    henum_empty, hchild, &hrich));
    for (step = 1; step <= 8; step++) {
      ASSERT_EQ(FORTRAN_SERDE_OK, fortran_serde_fault_inject_after(step));
      rc =
          fortran_serde_sql_struct_to_ddl(FORTRAN_SERDE_DIALECT_POSTGRES, hrich,
                                          sql_buf, sizeof(sql_buf), NULL);
      ASSERT_EQ(FORTRAN_SERDE_OK, fortran_serde_alloc_reset());
      ASSERT(rc >= FORTRAN_SERDE_OK);
    }
    ASSERT_EQ(FORTRAN_SERDE_OK, fortran_serde_struct_free(hrich));
  }

  /* 2. ddl_to_struct full types & constraints + errors + OOM sweep */
  ASSERT_EQ(
      FORTRAN_SERDE_ERROR_NULL_POINTER,
      fortran_serde_sql_ddl_to_struct("CREATE TABLE t (id INT);", 24u, NULL));
  ASSERT_EQ(FORTRAN_SERDE_ERROR_NULL_POINTER,
            fortran_serde_sql_ddl_to_struct(NULL, 5u, &hddl));
  ASSERT_EQ(
      FORTRAN_SERDE_ERROR_PARSE,
      fortran_serde_sql_ddl_to_struct("CREATE TABLE broken (", 21u, &hddl));
  ASSERT_EQ(FORTRAN_SERDE_OK,
            fortran_serde_sql_ddl_to_struct(
                full_ddl, (fortran_serde_u32_t)strlen(full_ddl), &hddl));
  ASSERT_EQ(FORTRAN_SERDE_OK, fortran_serde_struct_free(hddl));
  for (step = 1; step <= 80; step++) {
    hddl = 0;
    ASSERT_EQ(FORTRAN_SERDE_OK, fortran_serde_fault_inject_after(step));
    rc = fortran_serde_sql_ddl_to_struct(
        full_ddl, (fortran_serde_u32_t)strlen(full_ddl), &hddl);
    ASSERT_EQ(FORTRAN_SERDE_OK, fortran_serde_alloc_reset());
    if (rc == FORTRAN_SERDE_OK) {
      ASSERT_EQ(FORTRAN_SERDE_OK, fortran_serde_struct_free(hddl));
      break;
    }
  }

  /* 3. Build DML/hydration struct with PK at index 2 (not 0!), skip_ser,
   * skip_de, nested STRUCT, VEC_I32, VEC_F64, null flags, min constraint */
  ASSERT_EQ(FORTRAN_SERDE_OK,
            fortran_serde_struct_create(
                "dml_tbl", 7u, (fortran_serde_u32_t)sizeof(complex_row_pod_t),
                FORTRAN_SERDE_CASE_NONE, 0, &hdml));
  /* field 1: skip_s (skip_ser=1) */
  ASSERT_EQ(FORTRAN_SERDE_OK,
            fortran_serde_struct_add_field(
                hdml, "skip_s", 6u, FORTRAN_SERDE_FKIND_I32,
                (fortran_serde_u32_t)offsetof(complex_row_pod_t, skip_s), 4u, 0,
                &fi));
  ASSERT_EQ(FORTRAN_SERDE_OK,
            fortran_serde_struct_field_set_serde(
                hdml, fi, NULL, 0u, NULL, 0u, 1, 0, FORTRAN_SERDE_SKIP_IF_NONE,
                0, 1, -1, NULL, 0u));
  /* field 2: f64v (min_val = 0.0, non-PK before PK so find_pk_idx loops!) */
  ASSERT_EQ(FORTRAN_SERDE_OK,
            fortran_serde_struct_add_field(
                hdml, "f64v", 4u, FORTRAN_SERDE_FKIND_F64,
                (fortran_serde_u32_t)offsetof(complex_row_pod_t, f64v), 8u, 1,
                &fi));
  ASSERT_EQ(FORTRAN_SERDE_OK,
            fortran_serde_struct_field_set_serde(
                hdml, fi, "f64_wire", 8u, "f64_wire", 8u, 0, 0,
                FORTRAN_SERDE_SKIP_IF_NONE, 0, 0,
                (fortran_serde_i32_t)offsetof(complex_row_pod_t, req_null),
                NULL, 0u));
  ASSERT_EQ(FORTRAN_SERDE_OK,
            fortran_serde_struct_field_set_constraints(
                hdml, fi, 1, 0.0, 0, 0, 0.0, 0, 0, 0u, 0, 0u, 0, NULL, 0u));
  /* field 3: id (PK!) */
  ASSERT_EQ(FORTRAN_SERDE_OK,
            fortran_serde_struct_add_field(
                hdml, "id", 2u, FORTRAN_SERDE_FKIND_I32,
                (fortran_serde_u32_t)offsetof(complex_row_pod_t, id), 4u, 1,
                &fi));
  ASSERT_EQ(FORTRAN_SERDE_OK, fortran_serde_struct_field_set_sql(
                                  hdml, fi, 1, 0, NULL, 0u, NULL, 0u));
  /* field 4: skip_d (skip_de=1) */
  ASSERT_EQ(FORTRAN_SERDE_OK,
            fortran_serde_struct_add_field(
                hdml, "skip_d", 6u, FORTRAN_SERDE_FKIND_I32,
                (fortran_serde_u32_t)offsetof(complex_row_pod_t, skip_d), 4u, 0,
                &fi));
  ASSERT_EQ(FORTRAN_SERDE_OK,
            fortran_serde_struct_field_set_serde(
                hdml, fi, NULL, 0u, NULL, 0u, 0, 1, FORTRAN_SERDE_SKIP_IF_NONE,
                0, 1, -1, NULL, 0u));
  /* field 5: fstrv (8 chars -> triggers dummy_lit truncation in bind_field) */
  ASSERT_EQ(FORTRAN_SERDE_OK,
            fortran_serde_struct_add_field(
                hdml, "fstrv", 5u, FORTRAN_SERDE_FKIND_FSTR,
                (fortran_serde_u32_t)offsetof(complex_row_pod_t, fstrv), 8u, 0,
                NULL));
  /* field 6: nested STRUCT */
  ASSERT_EQ(FORTRAN_SERDE_OK,
            fortran_serde_struct_add_field(
                hdml, "nested", 6u, FORTRAN_SERDE_FKIND_STRUCT,
                (fortran_serde_u32_t)offsetof(complex_row_pod_t, nested),
                (fortran_serde_u32_t)sizeof(child_pod_t), 0, &fi));
  ASSERT_EQ(FORTRAN_SERDE_OK,
            fortran_serde_struct_field_set_ref(hdml, fi, hchild, 0, 0, -1));
  ASSERT_EQ(FORTRAN_SERDE_OK,
            fortran_serde_struct_field_set_serde(
                hdml, fi, NULL, 0u, NULL, 0u, 0, 0, FORTRAN_SERDE_SKIP_IF_NONE,
                0, 1,
                (fortran_serde_i32_t)offsetof(complex_row_pod_t, nested_null),
                NULL, 0u));
  /* field 7: vi32 (count_offset >= 0) */
  ASSERT_EQ(FORTRAN_SERDE_OK,
            fortran_serde_struct_add_field(
                hdml, "vi32", 4u, FORTRAN_SERDE_FKIND_VEC_I32,
                (fortran_serde_u32_t)offsetof(complex_row_pod_t, vi32), 16u, 0,
                &fi));
  ASSERT_EQ(FORTRAN_SERDE_OK,
            fortran_serde_struct_field_set_ref(
                hdml, fi, 0, 0, 4,
                (fortran_serde_i32_t)offsetof(complex_row_pod_t, vi32_cnt)));
  ASSERT_EQ(FORTRAN_SERDE_OK,
            fortran_serde_struct_field_set_serde(
                hdml, fi, NULL, 0u, NULL, 0u, 0, 0, FORTRAN_SERDE_SKIP_IF_NONE,
                0, 1,
                (fortran_serde_i32_t)offsetof(complex_row_pod_t, vi32_null),
                NULL, 0u));
  /* field 8: vf64 (fixed_count = 2, count_offset = -1, non-nullable!) */
  ASSERT_EQ(FORTRAN_SERDE_OK,
            fortran_serde_struct_add_field(
                hdml, "vf64", 4u, FORTRAN_SERDE_FKIND_VEC_F64,
                (fortran_serde_u32_t)offsetof(complex_row_pod_t, vf64), 32u, 0,
                &fi));
  ASSERT_EQ(FORTRAN_SERDE_OK,
            fortran_serde_struct_field_set_ref(hdml, fi, 0, 0, 2, -1));
  /* field 9: i8v (for scalar narrowing failure test during hydration) */
  ASSERT_EQ(FORTRAN_SERDE_OK,
            fortran_serde_struct_add_field(
                hdml, "i8v", 3u, FORTRAN_SERDE_FKIND_I8,
                (fortran_serde_u32_t)offsetof(complex_row_pod_t, i8v), 1u, 0,
                NULL));

  for (d = 0; d < 2; d++) {
    memset(&row_in[d], 0, sizeof(complex_row_pod_t));
    row_in[d].id = d + 1;
    row_in[d].f64v = 10.5 + (double)d;
    memset(row_in[d].fstrv, 'Z', sizeof(row_in[d].fstrv));
    row_in[d].nested.x = 100 + d;
    row_in[d].vi32[0] = 7;
    row_in[d].vi32[1] = 8;
    row_in[d].vi32_cnt = 2;
    row_in[d].vf64[0] = 1.5;
    row_in[d].vf64[1] = 2.5;
    row_in[d].i8v = 5;
  }

  /* Struct without PK (tests fs_sql_find_pk_idx fallback to 0) */
  ASSERT_EQ(FORTRAN_SERDE_OK,
            fortran_serde_struct_create("nopk", 4u, sizeof(child_pod_t),
                                        FORTRAN_SERDE_CASE_NONE, 1, &hno_pk));
  ASSERT_EQ(FORTRAN_SERDE_OK,
            fortran_serde_struct_add_field(
                hno_pk, "x", 1u, FORTRAN_SERDE_FKIND_I32, 0u, 4u, 1, NULL));
  child_val.x = 9;
  ASSERT_EQ(FORTRAN_SERDE_OK,
            fortran_serde_sql_struct_render_dml(
                FORTRAN_SERDE_DIALECT_SQLITE, FORTRAN_SERDE_SQL_DML_SELECT_PK,
                hno_pk, &child_val, 0, 0, sql_buf, sizeof(sql_buf), &slen));

  /* render_dml all ops, all dialects, params, NULL out_sql, errors */
  ASSERT_EQ(FORTRAN_SERDE_ERROR_INVALID_ARGUMENT,
            fortran_serde_sql_struct_render_dml(
                (fortran_serde_sql_dialect_t)(-1), FORTRAN_SERDE_SQL_DML_INSERT,
                hdml, &row_in[0], 0, 0, sql_buf, sizeof(sql_buf), NULL));
  ASSERT_EQ(FORTRAN_SERDE_ERROR_INVALID_ARGUMENT,
            fortran_serde_sql_struct_render_dml(
                (fortran_serde_sql_dialect_t)99, FORTRAN_SERDE_SQL_DML_INSERT,
                hdml, &row_in[0], 0, 0, sql_buf, sizeof(sql_buf), NULL));
  ASSERT_EQ(FORTRAN_SERDE_ERROR_INVALID_HANDLE,
            fortran_serde_sql_struct_render_dml(
                FORTRAN_SERDE_DIALECT_SQLITE, FORTRAN_SERDE_SQL_DML_INSERT,
                9999, &row_in[0], 0, 0, sql_buf, sizeof(sql_buf), NULL));
  ASSERT_EQ(FORTRAN_SERDE_ERROR_INVALID_ARGUMENT,
            fortran_serde_sql_struct_render_dml(
                FORTRAN_SERDE_DIALECT_SQLITE, FORTRAN_SERDE_SQL_DML_INSERT,
                hempty_s, &row_in[0], 0, 0, sql_buf, sizeof(sql_buf), NULL));
  ASSERT_EQ(FORTRAN_SERDE_ERROR_INVALID_HANDLE,
            fortran_serde_sql_struct_render_dml(
                FORTRAN_SERDE_DIALECT_SQLITE, FORTRAN_SERDE_SQL_DML_INSERT,
                hdml, &row_in[0], 0, 9999, sql_buf, sizeof(sql_buf), NULL));
  ASSERT_EQ(FORTRAN_SERDE_ERROR_INVALID_HANDLE,
            fortran_serde_sql_struct_render_dml(
                FORTRAN_SERDE_DIALECT_SQLITE, FORTRAN_SERDE_SQL_DML_INSERT,
                hdml, NULL, 9999, 0, sql_buf, sizeof(sql_buf), NULL));
  ASSERT_EQ(FORTRAN_SERDE_ERROR_NULL_POINTER,
            fortran_serde_sql_struct_render_dml(
                FORTRAN_SERDE_DIALECT_SQLITE, FORTRAN_SERDE_SQL_DML_INSERT,
                hdml, NULL, 0, 0, sql_buf, sizeof(sql_buf), NULL));
  ASSERT_EQ(FORTRAN_SERDE_ERROR_INVALID_ARGUMENT,
            fortran_serde_sql_struct_render_dml(
                FORTRAN_SERDE_DIALECT_SQLITE, (fortran_serde_sql_dml_op_t)99,
                hdml, &row_in[0], 0, 0, sql_buf, sizeof(sql_buf), NULL));

  for (op = 0; op <= 5; op++) {
    for (d = 0; d <= 4; d++) {
      ASSERT_EQ(FORTRAN_SERDE_OK, fortran_serde_sql_params_create(&hp));
      ASSERT_EQ(
          FORTRAN_SERDE_OK,
          fortran_serde_sql_struct_render_dml(
              (fortran_serde_sql_dialect_t)d, (fortran_serde_sql_dml_op_t)op,
              hdml,
              (op == (int)FORTRAN_SERDE_SQL_DML_SELECT_ALL) ? NULL : &row_in[0],
              0, hp, sql_buf, sizeof(sql_buf), &slen));
      ASSERT_EQ(FORTRAN_SERDE_OK, fortran_serde_sql_params_free(hp));
    }
  }
  /* NULL out_sql with/without out_sql_len */
  ASSERT_EQ(FORTRAN_SERDE_OK,
            fortran_serde_sql_struct_render_dml(
                FORTRAN_SERDE_DIALECT_SQLITE, FORTRAN_SERDE_SQL_DML_DELETE,
                hdml, &row_in[0], 0, 0, NULL, 0u, &slen));
  ASSERT_EQ(FORTRAN_SERDE_OK,
            fortran_serde_sql_struct_render_dml(
                FORTRAN_SERDE_DIALECT_SQLITE, FORTRAN_SERDE_SQL_DML_DELETE,
                hdml, &row_in[0], 0, 0, sql_buf, 0u, NULL));

  /* fs_sql_bind_struct_field edge cases: vi32_cnt=0, null flags, constraint
   * fail, bad child meta, RECORD_BINDING child valid/invalid, OOM */
  row_in[0].vi32_cnt = 0;
  row_in[0].nested_null = 1;
  ASSERT_EQ(FORTRAN_SERDE_OK, fortran_serde_sql_params_create(&hp));
  ASSERT_EQ(FORTRAN_SERDE_OK,
            fortran_serde_sql_struct_render_dml(
                FORTRAN_SERDE_DIALECT_SQLITE, FORTRAN_SERDE_SQL_DML_INSERT,
                hdml, &row_in[0], 0, hp, sql_buf, sizeof(sql_buf), NULL));
  row_in[0].nested_null = 0;
  row_in[0].vi32_cnt = 2;
  /* Non-nullable field marked null -> VALIDATION_FAILED */
  row_in[0].req_null = 1;
  ASSERT_EQ(FORTRAN_SERDE_ERROR_VALIDATION_FAILED,
            fortran_serde_sql_struct_render_dml(
                FORTRAN_SERDE_DIALECT_SQLITE, FORTRAN_SERDE_SQL_DML_INSERT,
                hdml, &row_in[0], 0, hp, sql_buf, sizeof(sql_buf), NULL));
  row_in[0].req_null = 0;
  /* Constraint violation f64v < 0.0 -> VALIDATION_FAILED */
  row_in[0].f64v = -5.0;
  ASSERT_EQ(FORTRAN_SERDE_ERROR_VALIDATION_FAILED,
            fortran_serde_sql_struct_render_dml(
                FORTRAN_SERDE_DIALECT_SQLITE, FORTRAN_SERDE_SQL_DML_INSERT,
                hdml, &row_in[0], 0, hp, sql_buf, sizeof(sql_buf), NULL));
  row_in[0].f64v = 10.5;

  /* Direct internal call with invalid hparams on complex field */
  ASSERT_EQ(FORTRAN_SERDE_OK, fs_get_struct_meta(hdml, &smeta_ptr));
  ASSERT_EQ(FORTRAN_SERDE_ERROR_INVALID_HANDLE,
            fs_sql_bind_struct_field(FORTRAN_SERDE_DIALECT_SQLITE, smeta_ptr,
                                     5u, &row_in[0], NULL, 0u, 9999));
  /* Bad ref_handle on nested struct */
  smeta_ptr->fields[5].ref_handle = 9999;
  ASSERT_EQ(FORTRAN_SERDE_ERROR_INVALID_HANDLE,
            fs_sql_bind_struct_field(FORTRAN_SERDE_DIALECT_SQLITE, smeta_ptr,
                                     5u, &row_in[0], NULL, 0u, hp));
  smeta_ptr->fields[5].ref_handle = hchild;

  /* OOM sweeps on fs_sql_bind_struct_field (STRUCT, VEC_I32, VEC_F64) */
  for (step = 1; step <= 12; step++) {
    ASSERT_EQ(FORTRAN_SERDE_OK, fortran_serde_fault_inject_after(step));
    rc = fs_sql_bind_struct_field(FORTRAN_SERDE_DIALECT_SQLITE, smeta_ptr, 5u,
                                  &row_in[0], NULL, 0u, hp);
    ASSERT_EQ(FORTRAN_SERDE_OK, fortran_serde_alloc_reset());
    ASSERT(rc >= FORTRAN_SERDE_OK);
    ASSERT_EQ(FORTRAN_SERDE_OK, fortran_serde_fault_inject_after(step));
    rc = fs_sql_bind_struct_field(FORTRAN_SERDE_DIALECT_SQLITE, smeta_ptr, 6u,
                                  &row_in[0], NULL, 0u, hp);
    ASSERT_EQ(FORTRAN_SERDE_OK, fortran_serde_alloc_reset());
    ASSERT(rc >= FORTRAN_SERDE_OK);
    ASSERT_EQ(FORTRAN_SERDE_OK, fortran_serde_fault_inject_after(step));
    rc = fs_sql_bind_struct_field(FORTRAN_SERDE_DIALECT_SQLITE, smeta_ptr, 7u,
                                  &row_in[0], NULL, 0u, hp);
    ASSERT_EQ(FORTRAN_SERDE_OK, fortran_serde_alloc_reset());
    ASSERT(rc >= FORTRAN_SERDE_OK);
  }

  /* RECORD_BINDING (unbound slot error + bound child record valid/invalid) */
  ASSERT_EQ(FORTRAN_SERDE_OK, fortran_serde_record_create(hdml, &hrec));
  /* Unbound slot 1 fails fs_resolve_field_ptrs */
  ASSERT(fortran_serde_sql_struct_render_dml(
             FORTRAN_SERDE_DIALECT_SQLITE, FORTRAN_SERDE_SQL_DML_INSERT, hdml,
             NULL, hrec, hp, sql_buf, sizeof(sql_buf),
             NULL) != FORTRAN_SERDE_OK);
  ASSERT_EQ(FORTRAN_SERDE_OK, fortran_serde_record_create(hchild, &hchild_rec));
  ASSERT_EQ(FORTRAN_SERDE_OK,
            fortran_serde_record_bind_slot(hchild_rec, 1, &child_val.x, 4u, 0u,
                                           NULL, NULL));
  ASSERT_EQ(FORTRAN_SERDE_OK,
            fortran_serde_record_bind_slot(hrec, 1, &row_in[0].skip_s, 4u, 0u,
                                           NULL, NULL));
  ASSERT_EQ(FORTRAN_SERDE_OK,
            fortran_serde_record_bind_slot(hrec, 2, &row_in[0].f64v, 8u, 0u,
                                           &row_in[0].req_null, NULL));
  ASSERT_EQ(FORTRAN_SERDE_OK, fortran_serde_record_bind_slot(
                                  hrec, 3, &row_in[0].id, 4u, 0u, NULL, NULL));
  ASSERT_EQ(FORTRAN_SERDE_OK,
            fortran_serde_record_bind_slot(hrec, 4, &row_in[0].skip_d, 4u, 0u,
                                           NULL, NULL));
  ASSERT_EQ(FORTRAN_SERDE_OK,
            fortran_serde_record_bind_slot(hrec, 5, row_in[0].fstrv, 8u, 0u,
                                           NULL, NULL));
  fi = 9999; /* invalid child record handle */
  ASSERT_EQ(FORTRAN_SERDE_OK,
            fortran_serde_record_bind_slot(hrec, 6, &fi, 4u, 0u,
                                           &row_in[0].nested_null, NULL));
  ASSERT_EQ(FORTRAN_SERDE_OK, fortran_serde_record_bind_slot(
                                  hrec, 7, row_in[0].vi32, 4u, 0u,
                                  &row_in[0].vi32_null, &row_in[0].vi32_cnt));
  ASSERT_EQ(FORTRAN_SERDE_OK, fortran_serde_record_bind_slot(
                                  hrec, 8, row_in[0].vf64, 2u, 0u, NULL, NULL));
  ASSERT_EQ(FORTRAN_SERDE_OK, fortran_serde_record_bind_slot(
                                  hrec, 9, &row_in[0].i8v, 1u, 0u, NULL, NULL));
  ASSERT_EQ(FORTRAN_SERDE_ERROR_INVALID_HANDLE,
            fortran_serde_sql_struct_render_dml(
                FORTRAN_SERDE_DIALECT_SQLITE, FORTRAN_SERDE_SQL_DML_INSERT,
                hdml, NULL, hrec, hp, sql_buf, sizeof(sql_buf), NULL));
  fi = hchild_rec;
  ASSERT_EQ(FORTRAN_SERDE_OK,
            fortran_serde_sql_struct_render_dml(
                FORTRAN_SERDE_DIALECT_SQLITE, FORTRAN_SERDE_SQL_DML_INSERT,
                hdml, NULL, hrec, hp, sql_buf, sizeof(sql_buf), NULL));
  ASSERT_EQ(FORTRAN_SERDE_OK, fortran_serde_sql_params_free(hp));

  /* Sliding-prefix OOM sweeps on render_dml AND struct_array_render_bulk */
  for (pad = 1; pad <= 122; pad += 3) {
    char *old_name = smeta_ptr->name;
    long_tbl[pad] = '\0';
    smeta_ptr->name = long_tbl;
    for (step = 1; step <= 8; step++) {
      for (op = 0; op <= 5; op++) {
        fortran_serde_sql_dialect_t dl =
            (op == 1 && (step % 3 == 0))
                ? FORTRAN_SERDE_DIALECT_DB2
                : ((op == 1 && (step % 3 == 1))
                       ? FORTRAN_SERDE_DIALECT_MYSQL
                       : FORTRAN_SERDE_DIALECT_POSTGRES);
        ASSERT_EQ(FORTRAN_SERDE_OK, fortran_serde_fault_inject_after(step));
        rc = fortran_serde_sql_struct_render_dml(
            dl, (fortran_serde_sql_dml_op_t)op, hdml, &row_in[0], 0, 0, sql_buf,
            sizeof(sql_buf), NULL);
        ASSERT_EQ(FORTRAN_SERDE_OK, fortran_serde_alloc_reset());
        ASSERT(rc >= FORTRAN_SERDE_OK);
      }
      for (d = 1; d <= 3; d++) {
        ASSERT_EQ(FORTRAN_SERDE_OK, fortran_serde_fault_inject_after(step));
        rc = fortran_serde_sql_struct_array_render_bulk(
            (fortran_serde_sql_dialect_t)d, 1, hdml, row_in,
            (fortran_serde_u32_t)sizeof(complex_row_pod_t), 0, 0, 2, 0, sql_buf,
            sizeof(sql_buf), NULL);
        ASSERT_EQ(FORTRAN_SERDE_OK, fortran_serde_alloc_reset());
        ASSERT(rc >= FORTRAN_SERDE_OK);
      }
    }
    long_tbl[pad] = 'r';
    smeta_ptr->name = old_name;
  }

  /* 4. exec_dml & query_struct live roundtrip + error paths + OOM */
  ASSERT_EQ(FORTRAN_SERDE_ERROR_NULL_POINTER,
            fortran_serde_sql_struct_exec_dml(
                NULL, FORTRAN_SERDE_DIALECT_SQLITE,
                FORTRAN_SERDE_SQL_DML_INSERT, hdml, &row_in[0], 0));
  ASSERT_EQ(FORTRAN_SERDE_ERROR_NULL_POINTER,
            fortran_serde_sql_struct_exec_dml(
                &null_vt_db, FORTRAN_SERDE_DIALECT_SQLITE,
                FORTRAN_SERDE_SQL_DML_INSERT, hdml, &row_in[0], 0));
  /* Prepare fail before table exists */
  ASSERT(fortran_serde_sql_struct_exec_dml(db, FORTRAN_SERDE_DIALECT_SQLITE,
                                           FORTRAN_SERDE_SQL_DML_INSERT, hdml,
                                           &row_in[0], 0) != FORTRAN_SERDE_OK);
  mock_db_init(&mdb, &mvt);
  g_mcfg.bind_rc = C_ORM_ERROR_BIND;
  ASSERT_EQ(FORTRAN_SERDE_ERROR_BIND,
            fortran_serde_sql_struct_exec_dml(
                &mdb, FORTRAN_SERDE_DIALECT_SQLITE,
                FORTRAN_SERDE_SQL_DML_INSERT, hdml, &row_in[0], 0));

  ASSERT_EQ(FORTRAN_SERDE_OK,
            fortran_serde_sql_struct_to_ddl(FORTRAN_SERDE_DIALECT_SQLITE, hdml,
                                            sql_buf, sizeof(sql_buf), &slen));
  ASSERT_EQ(FORTRAN_SERDE_OK, fortran_serde_sql_exec(db, sql_buf, slen));
  for (step = 1; step <= 120; step++) {
    ASSERT_EQ(FORTRAN_SERDE_OK, fortran_serde_fault_inject_after(step));
    rc = fortran_serde_sql_struct_exec_dml(db, FORTRAN_SERDE_DIALECT_SQLITE,
                                           FORTRAN_SERDE_SQL_DML_INSERT, hdml,
                                           &row_in[0], 0);
    ASSERT_EQ(FORTRAN_SERDE_OK, fortran_serde_alloc_reset());
    if (rc == FORTRAN_SERDE_OK) {
      break;
    }
  }
  ASSERT_EQ(FORTRAN_SERDE_OK, rc);
  /* Duplicate PK INSERT -> step fails */
  ASSERT(fortran_serde_sql_struct_exec_dml(db, FORTRAN_SERDE_DIALECT_SQLITE,
                                           FORTRAN_SERDE_SQL_DML_INSERT, hdml,
                                           &row_in[0], 0) != FORTRAN_SERDE_OK);

  /* query_struct: AOS + RECORD_BINDING + db==NULL (ABSTRACT_STRUCT) + errors */
  memset(&row_out[0], 0, sizeof(complex_row_pod_t));
  ASSERT_EQ(FORTRAN_SERDE_OK,
            fortran_serde_sql_query_struct(
                db, "SELECT *, 99 AS extra_ignored FROM dml_tbl WHERE id = 1",
                55u, 0, hdml, &row_out[0], 0));
  ASSERT_EQ(100, row_out[0].nested.x);
  ASSERT_EQ(2, row_out[0].vi32_cnt);
  ASSERT_EQ(2.5, row_out[0].vf64[1]);

  /* Hydrate via RECORD_BINDING (including nested child RECORD_BINDING!) */
  child_val.x = 0;
  ASSERT_EQ(FORTRAN_SERDE_OK, fortran_serde_sql_query_struct(
                                  db, "SELECT * FROM dml_tbl WHERE id = 1", 34u,
                                  0, hdml, NULL, hrec));
  ASSERT_EQ(100, child_val.x);

  /* Hydrate with nullable nested=NULL and vi32=NULL */
  ASSERT_EQ(FORTRAN_SERDE_OK,
            fortran_serde_sql_query_struct(
                db,
                "SELECT 1 AS id, 5.0 AS f64_wire, NULL AS nested, "
                "NULL AS vi32, '[1.0,2.0]' AS vf64",
                82u, 0, hdml, &row_out[0], 0));
  ASSERT_EQ(1, row_out[0].nested_null);
  ASSERT_EQ(1, row_out[0].vi32_null);

  /* Hydration error paths on JSON/complex & scalar & deny_unknown & min_val */
  ASSERT_EQ(FORTRAN_SERDE_ERROR_TYPE_MISMATCH,
            fortran_serde_sql_query_struct(
                db, "SELECT 1 AS id, 5.0 AS f64_wire, NULL AS vf64", 45u, 0,
                hdml, &row_out[0], 0));
  ASSERT_EQ(FORTRAN_SERDE_ERROR_TYPE_MISMATCH,
            fortran_serde_sql_query_struct(
                db, "SELECT 1 AS id, 5.0 AS f64_wire, 123 AS vf64", 44u, 0,
                hdml, &row_out[0], 0));
  ASSERT_EQ(FORTRAN_SERDE_ERROR_PARSE,
            fortran_serde_sql_query_struct(
                db, "SELECT 1 AS id, 5.0 AS f64_wire, '{bad' AS vi32", 47u, 0,
                hdml, &row_out[0], 0));
  ASSERT_EQ(FORTRAN_SERDE_ERROR_TYPE_MISMATCH,
            fortran_serde_sql_query_struct(
                db, "SELECT 1 AS id, 5.0 AS f64_wire, '{\"a\":1}' AS vi32", 50u,
                0, hdml, &row_out[0], 0));
  ASSERT_EQ(FORTRAN_SERDE_ERROR_BUFFER_TOO_SMALL,
            fortran_serde_sql_query_struct(
                db, "SELECT 1 AS id, 5.0 AS f64_wire, '[1,2,3,4,5]' AS vi32",
                54u, 0, hdml, &row_out[0], 0));
  ASSERT_EQ(FORTRAN_SERDE_ERROR_TYPE_MISMATCH,
            fortran_serde_sql_query_struct(
                db, "SELECT 1 AS id, 5.0 AS f64_wire, '[\"x\"]' AS vi32", 49u,
                0, hdml, &row_out[0], 0));
  ASSERT_EQ(FORTRAN_SERDE_ERROR_TYPE_MISMATCH,
            fortran_serde_sql_query_struct(
                db, "SELECT 1 AS id, 5.0 AS f64_wire, '[\"x\"]' AS vf64", 49u,
                0, hdml, &row_out[0], 0));
  ASSERT_EQ(FORTRAN_SERDE_ERROR_OVERFLOW,
            fortran_serde_sql_query_struct(
                db, "SELECT 1 AS id, 5.0 AS f64_wire, 999 AS i8v", 43u, 0, hdml,
                &row_out[0], 0));
  ASSERT_EQ(FORTRAN_SERDE_ERROR_VALIDATION_FAILED,
            fortran_serde_sql_query_struct(db,
                                           "SELECT 1 AS id, -9.0 AS f64_wire",
                                           32u, 0, hdml, &row_out[0], 0));
  ASSERT_EQ(FORTRAN_SERDE_ERROR_MISSING_REQUIRED_FIELD,
            fortran_serde_sql_query_struct(db,
                                           "SELECT 1 AS x, 2 AS unknown_col",
                                           31u, 0, hno_pk, &child_val, 0));

  /* Mock get_column_count fail, get_column_name fail/NULL, sv==NULL, is_null
   * fail in hydrate_row_to_struct */
  mock_db_init(&mdb, &mvt);
  g_mcfg.rows_avail = 1;
  g_mcfg.col_cnt_rc = C_ORM_ERROR_SQL;
  ASSERT_EQ(FORTRAN_SERDE_ERROR_SQL,
            fortran_serde_sql_query_struct(&mdb, "SELECT 1", 8u, 0, hchild,
                                           &child_val, 0));
  mock_db_init(&mdb, &mvt);
  g_mcfg.rows_avail = 1;
  g_mcfg.col_cnt_val = 2;
  g_mcfg.col_names[0] = NULL;
  g_mcfg.col_names[1] = "x";
  g_mcfg.get_str_rc = C_ORM_ERROR_SQL;
  g_mcfg.get_i64_val = 42;
  ASSERT_EQ(FORTRAN_SERDE_OK,
            fortran_serde_sql_query_struct(&mdb, "SELECT 1", 8u, 0, hchild,
                                           &child_val, 0));
  mock_db_init(&mdb, &mvt);
  g_mcfg.rows_avail = 1;
  g_mcfg.col_cnt_val = 1;
  g_mcfg.col_name_rc = C_ORM_ERROR_SQL;
  ASSERT_EQ(FORTRAN_SERDE_OK,
            fortran_serde_sql_query_struct(&mdb, "SELECT 1", 8u, 0, hdml,
                                           &row_in[0], 0));
  mock_db_init(&mdb, &mvt);
  g_mcfg.rows_avail = 1;
  g_mcfg.col_cnt_val = 1;
  g_mcfg.col_names[0] = "vf64";
  g_mcfg.is_null_rc = C_ORM_ERROR_SQL;
  g_mcfg.get_str_rc = C_ORM_OK;
  g_mcfg.get_str_val = NULL;
  ASSERT_EQ(FORTRAN_SERDE_ERROR_TYPE_MISMATCH,
            fortran_serde_sql_query_struct(&mdb, "SELECT 1", 8u, 0, hdml,
                                           &row_in[0], 0));

  /* Unbound slot in hrec during hydrate_row_to_struct */
  {
    fortran_serde_i32_t hunbound = 0;
    ASSERT_EQ(FORTRAN_SERDE_OK, fortran_serde_record_create(hchild, &hunbound));
    ASSERT(fortran_serde_sql_query_struct(db, "SELECT 1 AS x", 13u, 0, hchild,
                                          NULL, hunbound) != FORTRAN_SERDE_OK);
    ASSERT_EQ(FORTRAN_SERDE_OK, fortran_serde_record_free(hunbound));
  }

  /* query_struct outer argument checks & db==NULL (ABSTRACT_STRUCT) */
  ASSERT_EQ(FORTRAN_SERDE_ERROR_INVALID_HANDLE,
            fortran_serde_sql_query_struct(db, "SELECT 1", 8u, 0, 9999,
                                           &child_val, 0));
  ASSERT_EQ(FORTRAN_SERDE_ERROR_INVALID_HANDLE,
            fortran_serde_sql_query_struct(db, "SELECT 1", 8u, 0, hchild, NULL,
                                           9999));
  ASSERT_EQ(
      FORTRAN_SERDE_ERROR_NULL_POINTER,
      fortran_serde_sql_query_struct(db, "SELECT 1", 8u, 0, hchild, NULL, 0));
  ASSERT_EQ(FORTRAN_SERDE_ERROR_NULL_POINTER,
            fortran_serde_sql_query_struct(&null_vt_db, "SELECT 1", 8u, 0,
                                           hchild, &child_val, 0));
  ASSERT_EQ(
      FORTRAN_SERDE_ERROR_NULL_POINTER,
      fortran_serde_sql_query_struct(db, NULL, 5u, 0, hchild, &child_val, 0));
  ASSERT(fortran_serde_sql_query_struct(db, "BAD SQL", 7u, 0, hchild,
                                        &child_val, 0) != FORTRAN_SERDE_OK);
  ASSERT_EQ(FORTRAN_SERDE_ERROR_INVALID_HANDLE,
            fortran_serde_sql_query_struct(db, "SELECT 1", 8u, 9999, hchild,
                                           &child_val, 0));
  ASSERT_EQ(FORTRAN_SERDE_ERROR_NOT_FOUND,
            fortran_serde_sql_query_struct(db, "SELECT 1 AS x WHERE 1=0", 23u,
                                           0, hchild, &child_val, 0));
  mock_db_init(&mdb, &mvt);
  g_mcfg.step_rc = C_ORM_ERROR_STEP;
  ASSERT_EQ(FORTRAN_SERDE_ERROR_STEP,
            fortran_serde_sql_query_struct(&mdb, "SELECT 1", 8u, 0, hchild,
                                           &child_val, 0));

  ASSERT_EQ(FORTRAN_SERDE_ERROR_INVALID_HANDLE,
            fortran_serde_sql_query_struct(NULL, NULL, 0u, 9999, hchild,
                                           &child_val, 0));
  ASSERT_EQ(FORTRAN_SERDE_OK, fortran_serde_abstract_create(0, &hab));
  vt = 1;
  iv = 321;
  ASSERT_EQ(FORTRAN_SERDE_OK,
            fortran_serde_abstract_kv(hab, 1, "x", 1u, &vt, &iv, &fv, sql_buf,
                                      sizeof(sql_buf), NULL));
  for (step = 1; step <= 10; step++) {
    ASSERT_EQ(FORTRAN_SERDE_OK, fortran_serde_fault_inject_after(step));
    rc = fortran_serde_sql_query_struct(NULL, NULL, 0u, hab, hchild, &child_val,
                                        0);
    ASSERT_EQ(FORTRAN_SERDE_OK, fortran_serde_alloc_reset());
    if (rc == FORTRAN_SERDE_OK) {
      ASSERT_EQ(321, child_val.x);
      break;
    }
  }

  /* 5. struct_array: render_bulk, exec_bulk, query_struct_array, SOA &
   * ABSTRACT_ARRAY */
  ASSERT_EQ(FORTRAN_SERDE_OK,
            fortran_serde_struct_create("zero_sz", 7u, 0u,
                                        FORTRAN_SERDE_CASE_NONE, 0, &hzero_sz));
  ASSERT_EQ(FORTRAN_SERDE_OK,
            fortran_serde_struct_add_field(
                hzero_sz, "x", 1u, FORTRAN_SERDE_FKIND_I32, 0u, 4u, 1, NULL));

  ASSERT_EQ(FORTRAN_SERDE_ERROR_INVALID_ARGUMENT,
            fortran_serde_sql_struct_array_render_bulk(
                (fortran_serde_sql_dialect_t)(-1), 0, hdml, row_in, 0u, 0, 0, 1,
                0, sql_buf, sizeof(sql_buf), NULL));
  ASSERT_EQ(FORTRAN_SERDE_ERROR_INVALID_ARGUMENT,
            fortran_serde_sql_struct_array_render_bulk(
                (fortran_serde_sql_dialect_t)99, 0, hdml, row_in, 0u, 0, 0, 1,
                0, sql_buf, sizeof(sql_buf), NULL));
  ASSERT_EQ(FORTRAN_SERDE_ERROR_INVALID_ARGUMENT,
            fortran_serde_sql_struct_array_render_bulk(
                FORTRAN_SERDE_DIALECT_SQLITE, 0, hdml, row_in, 0u, 0, -1, 1, 0,
                sql_buf, sizeof(sql_buf), NULL));
  ASSERT_EQ(FORTRAN_SERDE_ERROR_INVALID_ARGUMENT,
            fortran_serde_sql_struct_array_render_bulk(
                FORTRAN_SERDE_DIALECT_SQLITE, 0, hdml, row_in, 0u, 0, 0, 0, 0,
                sql_buf, sizeof(sql_buf), NULL));
  ASSERT_EQ(FORTRAN_SERDE_ERROR_INVALID_HANDLE,
            fortran_serde_sql_struct_array_render_bulk(
                FORTRAN_SERDE_DIALECT_SQLITE, 0, 9999, row_in, 0u, 0, 0, 1, 0,
                sql_buf, sizeof(sql_buf), NULL));
  ASSERT_EQ(FORTRAN_SERDE_ERROR_INVALID_ARGUMENT,
            fortran_serde_sql_struct_array_render_bulk(
                FORTRAN_SERDE_DIALECT_SQLITE, 0, hempty_s, row_in, 0u, 0, 0, 1,
                0, sql_buf, sizeof(sql_buf), NULL));
  ASSERT_EQ(FORTRAN_SERDE_ERROR_INVALID_HANDLE,
            fortran_serde_sql_struct_array_render_bulk(
                FORTRAN_SERDE_DIALECT_SQLITE, 0, hdml, row_in, 0u, 0, 0, 1,
                9999, sql_buf, sizeof(sql_buf), NULL));
  ASSERT_EQ(FORTRAN_SERDE_ERROR_INVALID_HANDLE,
            fortran_serde_sql_struct_array_render_bulk(
                FORTRAN_SERDE_DIALECT_SQLITE, 0, hdml, NULL, 0u, 9999, 0, 1, 0,
                sql_buf, sizeof(sql_buf), NULL));
  ASSERT_EQ(FORTRAN_SERDE_ERROR_BAD_HANDLE_TAG,
            fortran_serde_sql_struct_array_render_bulk(
                FORTRAN_SERDE_DIALECT_SQLITE, 0, hdml, NULL, 0u, henum, 0, 1, 0,
                sql_buf, sizeof(sql_buf), NULL));
  ASSERT_EQ(FORTRAN_SERDE_ERROR_NULL_POINTER,
            fortran_serde_sql_struct_array_render_bulk(
                FORTRAN_SERDE_DIALECT_SQLITE, 0, hdml, NULL, 0u, 0, 0, 1, 0,
                sql_buf, sizeof(sql_buf), NULL));
  ASSERT_EQ(FORTRAN_SERDE_ERROR_NULL_POINTER,
            fortran_serde_sql_struct_array_render_bulk(
                FORTRAN_SERDE_DIALECT_SQLITE, 0, hzero_sz, &child_val, 0u, 0, 0,
                1, 0, sql_buf, sizeof(sql_buf), NULL));

  /* elem_stride=0 uses smeta->byte_size; NULL/0 sql_cap outputs; SOA hrec */
  ASSERT_EQ(FORTRAN_SERDE_OK, fortran_serde_sql_struct_array_render_bulk(
                                  FORTRAN_SERDE_DIALECT_SQLITE, 0, hdml, row_in,
                                  0u, 0, 0, 1, 0, NULL, 0u, &slen));
  ASSERT_EQ(FORTRAN_SERDE_OK, fortran_serde_sql_struct_array_render_bulk(
                                  FORTRAN_SERDE_DIALECT_SQLITE, 0, hdml, row_in,
                                  0u, 0, 0, 1, 0, sql_buf, 0u, NULL));
  ASSERT_EQ(FORTRAN_SERDE_OK,
            fortran_serde_sql_struct_array_render_bulk(
                FORTRAN_SERDE_DIALECT_DB2, 1, hdml, NULL, 0u, hrec, 0, 1, 0,
                sql_buf, sizeof(sql_buf), &slen));
  ASSERT_EQ(FORTRAN_SERDE_OK,
            fortran_serde_sql_struct_array_render_bulk(
                FORTRAN_SERDE_DIALECT_SQLITE, 0, hdml, NULL, 0u, hrec, 0, 1, 0,
                sql_buf, sizeof(sql_buf), &slen));

  /* Bind error inside DB2 and SQLITE loops of render_bulk */
  row_in[0].f64v = -5.0;
  ASSERT_EQ(FORTRAN_SERDE_ERROR_VALIDATION_FAILED,
            fortran_serde_sql_struct_array_render_bulk(
                FORTRAN_SERDE_DIALECT_DB2, 1, hdml, row_in, 0u, 0, 0, 1, 0,
                sql_buf, sizeof(sql_buf), NULL));
  ASSERT_EQ(FORTRAN_SERDE_ERROR_VALIDATION_FAILED,
            fortran_serde_sql_struct_array_render_bulk(
                FORTRAN_SERDE_DIALECT_SQLITE, 0, hdml, row_in, 0u, 0, 0, 1, 0,
                sql_buf, sizeof(sql_buf), NULL));
  row_in[0].f64v = 10.5;

  /* ABSTRACT_ARRAY hydration + fs_bind_abstract_row all variant types */
  ASSERT_EQ(FORTRAN_SERDE_OK, fortran_serde_abstract_create(1, &hab_arr));
  ASSERT_EQ(FORTRAN_SERDE_OK,
            fortran_serde_sql_query_struct_array(
                db,
                "SELECT 1 AS id, 2.5 AS f64v, NULL AS skip_d, 'abc' AS fstrv, "
                "9 AS num_int",
                73u, 0, 0, NULL, 0u, hab_arr, 0, 0, &cnt));
  ASSERT_EQ(1, cnt);
  /* Mutate row variants in C to exercise INT, FLOAT, NULL, STRING(NULL & str),
   * BLOB, Fortran-name fallback, and missing-key fallback in
   * fs_bind_abstract_row! */
  ASSERT_EQ(FORTRAN_SERDE_OK,
            fortran_serde_handle_resolve(
                hab_arr, FORTRAN_SERDE_HTAG_ABSTRACT_ARRAY, &raw_ptr));
  ab_raw = (cdd_c_abstract_struct_array_t *)raw_ptr;
  {
    cdd_c_variant_t vv;
    memset(&vv, 0, sizeof(vv));
    vv.type = CDD_C_VARIANT_TYPE_INT;
    vv.value.i_val = 42;
    ASSERT_EQ(C_ORM_OK, cdd_c_abstract_set(&ab_raw->items[0], "id", &vv));
    vv.type = CDD_C_VARIANT_TYPE_FLOAT;
    vv.value.f_val = 3.25;
    /* Set under Fortran name "f64v" instead of ser_wire "f64_wire"! */
    ASSERT_EQ(C_ORM_OK, cdd_c_abstract_set(&ab_raw->items[0], "f64v", &vv));
    vv.type = CDD_C_VARIANT_TYPE_BLOB;
    ASSERT_EQ(C_ORM_OK, cdd_c_abstract_set(&ab_raw->items[0], "nested", &vv));
    vv.type = CDD_C_VARIANT_TYPE_STRING;
    vv.value.s_val = NULL;
    ASSERT_EQ(C_ORM_OK, cdd_c_abstract_set(&ab_raw->items[0], "vi32", &vv));
    for (d = 0; (size_t)d < ab_raw->items[0].count; d++) {
      if (strcmp(ab_raw->items[0].kvs[d].key, "vi32") == 0) {
        ASSERT_EQ(C_ORM_OK,
                  c_orm_free(ab_raw->items[0].kvs[d].value.value.s_val));
        ab_raw->items[0].kvs[d].value.value.s_val = NULL;
      }
    }
  }
  ASSERT_EQ(FORTRAN_SERDE_ERROR_OUT_OF_RANGE,
            fortran_serde_sql_struct_array_render_bulk(
                FORTRAN_SERDE_DIALECT_SQLITE, 0, hdml, NULL, 0u, hab_arr, 0, 5,
                0, sql_buf, sizeof(sql_buf), NULL));
  /* plist == NULL (hparams = 0) and plist != NULL (hparams > 0) on DB2 &
   * SQLITE + OOM */
  ASSERT_EQ(FORTRAN_SERDE_OK,
            fortran_serde_sql_struct_array_render_bulk(
                FORTRAN_SERDE_DIALECT_DB2, 1, hdml, NULL, 0u, hab_arr, 0, 1, 0,
                sql_buf, sizeof(sql_buf), &slen));
  ASSERT_EQ(FORTRAN_SERDE_OK, fortran_serde_sql_params_create(&hp));
  ASSERT_EQ(FORTRAN_SERDE_OK,
            fortran_serde_sql_struct_array_render_bulk(
                FORTRAN_SERDE_DIALECT_DB2, 1, hdml, NULL, 0u, hab_arr, 0, 1, hp,
                sql_buf, sizeof(sql_buf), &slen));
  ASSERT_EQ(FORTRAN_SERDE_OK,
            fortran_serde_sql_struct_array_render_bulk(
                FORTRAN_SERDE_DIALECT_SQLITE, 0, hdml, NULL, 0u, hab_arr, 0, 1,
                hp, sql_buf, sizeof(sql_buf), &slen));
  for (step = 1; step <= 12; step++) {
    ASSERT_EQ(FORTRAN_SERDE_OK, fortran_serde_fault_inject_after(step));
    rc = fortran_serde_sql_struct_array_render_bulk(
        FORTRAN_SERDE_DIALECT_SQLITE, 0, hdml, NULL, 0u, hab_arr, 0, 1, hp,
        sql_buf, sizeof(sql_buf), NULL);
    ASSERT_EQ(FORTRAN_SERDE_OK, fortran_serde_alloc_reset());
    ASSERT(rc >= FORTRAN_SERDE_OK);
    ASSERT_EQ(FORTRAN_SERDE_OK, fortran_serde_fault_inject_after(step));
    rc = fortran_serde_sql_struct_array_render_bulk(
        FORTRAN_SERDE_DIALECT_DB2, 1, hdml, NULL, 0u, hab_arr, 0, 1, hp,
        sql_buf, sizeof(sql_buf), NULL);
    ASSERT_EQ(FORTRAN_SERDE_OK, fortran_serde_alloc_reset());
    ASSERT(rc >= FORTRAN_SERDE_OK);
  }
  ASSERT_EQ(FORTRAN_SERDE_OK, fortran_serde_sql_params_free(hp));

  /* exec_bulk edge cases & OOM */
  ASSERT_EQ(
      FORTRAN_SERDE_ERROR_NULL_POINTER,
      fortran_serde_sql_struct_array_exec_bulk(
          NULL, FORTRAN_SERDE_DIALECT_SQLITE, 0, 0, hdml, row_in, 0u, 0, 1));
  ASSERT_EQ(FORTRAN_SERDE_ERROR_NULL_POINTER,
            fortran_serde_sql_struct_array_exec_bulk(
                &null_vt_db, FORTRAN_SERDE_DIALECT_SQLITE, 0, 0, hdml, row_in,
                0u, 0, 1));
  ASSERT_EQ(
      FORTRAN_SERDE_ERROR_INVALID_ARGUMENT,
      fortran_serde_sql_struct_array_exec_bulk(db, FORTRAN_SERDE_DIALECT_SQLITE,
                                               0, 0, hdml, row_in, 0u, 0, -1));
  ASSERT_EQ(FORTRAN_SERDE_OK,
            fortran_serde_sql_struct_array_exec_bulk(
                db, FORTRAN_SERDE_DIALECT_SQLITE, 0, 0, hdml, NULL, 0u, 0, 0));
  mock_db_init(&mdb, &mvt);
  g_mcfg.prepare_rc = C_ORM_ERROR_SQL;
  ASSERT_EQ(FORTRAN_SERDE_ERROR_SQL, fortran_serde_sql_struct_array_exec_bulk(
                                         &mdb, FORTRAN_SERDE_DIALECT_SQLITE, 0,
                                         0, hdml, row_in, 0u, 0, 1));
  mock_db_init(&mdb, &mvt);
  g_mcfg.prepare_fail_at = 2; /* 1=BEGIN, 2=INSERT */
  ASSERT_EQ(FORTRAN_SERDE_ERROR_SQL, fortran_serde_sql_struct_array_exec_bulk(
                                         &mdb, FORTRAN_SERDE_DIALECT_SQLITE, 0,
                                         0, hdml, row_in, 0u, 0, 1));
  mock_db_init(&mdb, &mvt);
  g_mcfg.bind_rc = C_ORM_ERROR_BIND;
  ASSERT_EQ(FORTRAN_SERDE_ERROR_BIND, fortran_serde_sql_struct_array_exec_bulk(
                                          &mdb, FORTRAN_SERDE_DIALECT_SQLITE, 0,
                                          0, hdml, row_in, 0u, 0, 1));
  /* Duplicate PK in exec_bulk (is_upsert=0) -> step fails + ROLLBACK */
  ASSERT(fortran_serde_sql_struct_array_exec_bulk(
             db, FORTRAN_SERDE_DIALECT_SQLITE, 0, 0, hdml, row_in, 0u, 0, 2) !=
         FORTRAN_SERDE_OK);
  for (step = 1; step <= 200; step++) {
    fortran_serde_error_t rb_rc;
    ASSERT_EQ(FORTRAN_SERDE_OK, fortran_serde_fault_inject_after(step));
    rc = fortran_serde_sql_struct_array_exec_bulk(
        db, FORTRAN_SERDE_DIALECT_SQLITE, 1, 0, hdml, row_in, 0u, 0, 2);
    ASSERT_EQ(FORTRAN_SERDE_OK, fortran_serde_alloc_reset());
    if (rc == FORTRAN_SERDE_OK) {
      break;
    }
    rb_rc = fortran_serde_sql_exec(db, "ROLLBACK", 8u);
    ASSERT(rb_rc >= FORTRAN_SERDE_OK);
  }
  ASSERT_EQ(FORTRAN_SERDE_OK, rc);

  /* query_struct_array edge cases, SOA, ABSTRACT_ARRAY caps/mock/OOM */
  ASSERT_EQ(FORTRAN_SERDE_ERROR_NULL_POINTER,
            fortran_serde_sql_query_struct_array(NULL, "SELECT 1", 8u, 0, hdml,
                                                 row_out, 0u, 0, 2, 0, &cnt));
  ASSERT_EQ(FORTRAN_SERDE_ERROR_NULL_POINTER,
            fortran_serde_sql_query_struct_array(&null_vt_db, "SELECT 1", 8u, 0,
                                                 hdml, row_out, 0u, 0, 2, 0,
                                                 &cnt));
  ASSERT_EQ(FORTRAN_SERDE_ERROR_NULL_POINTER,
            fortran_serde_sql_query_struct_array(db, "SELECT 1", 8u, 0, hdml,
                                                 row_out, 0u, 0, 2, 0, NULL));
  ASSERT_EQ(FORTRAN_SERDE_ERROR_INVALID_ARGUMENT,
            fortran_serde_sql_query_struct_array(db, "SELECT 1", 8u, 0, hdml,
                                                 row_out, 0u, 0, -1, 0, &cnt));
  ASSERT_EQ(FORTRAN_SERDE_ERROR_INVALID_HANDLE,
            fortran_serde_sql_query_struct_array(db, "SELECT 1", 8u, 0, 9999,
                                                 NULL, 0u, hrec, 2, 0, &cnt));
  ASSERT_EQ(FORTRAN_SERDE_ERROR_INVALID_HANDLE,
            fortran_serde_sql_query_struct_array(db, "SELECT 1", 8u, 0, hdml,
                                                 NULL, 0u, 9999, 2, 0, &cnt));
  ASSERT_EQ(FORTRAN_SERDE_ERROR_BAD_HANDLE_TAG,
            fortran_serde_sql_query_struct_array(db, "SELECT 1", 8u, 0, hdml,
                                                 NULL, 0u, henum, 2, 0, &cnt));
  ASSERT_EQ(FORTRAN_SERDE_ERROR_INVALID_HANDLE,
            fortran_serde_sql_query_struct_array(db, "SELECT 1", 8u, 0, 9999,
                                                 row_out, 0u, 0, 2, 0, &cnt));
  ASSERT_EQ(FORTRAN_SERDE_ERROR_NULL_POINTER,
            fortran_serde_sql_query_struct_array(db, "SELECT 1", 8u, 0, hdml,
                                                 NULL, 0u, 0, 2, 0, &cnt));
  ASSERT_EQ(FORTRAN_SERDE_ERROR_NULL_POINTER,
            fortran_serde_sql_query_struct_array(db, "SELECT 1", 8u, 0,
                                                 hzero_sz, &child_val, 0u, 0, 2,
                                                 0, &cnt));
  ASSERT_EQ(FORTRAN_SERDE_ERROR_NULL_POINTER,
            fortran_serde_sql_query_struct_array(db, NULL, 5u, 0, hdml, row_out,
                                                 0u, 0, 2, 0, &cnt));
  ASSERT(fortran_serde_sql_query_struct_array(db, "BAD SQL", 7u, 0, hdml,
                                              row_out, 0u, 0, 2, 0,
                                              &cnt) != FORTRAN_SERDE_OK);
  ASSERT_EQ(FORTRAN_SERDE_ERROR_INVALID_HANDLE,
            fortran_serde_sql_query_struct_array(db, "SELECT 1", 8u, 9999, hdml,
                                                 row_out, 0u, 0, 2, 0, &cnt));
  /* Truncation when strict_cap == 0 on AOS and on ABSTRACT_ARRAY, plus
   * max_elems == 0 && strict_cap == 1 with NULL out_aos_base */
  ASSERT_EQ(FORTRAN_SERDE_ERROR_ROW_COUNT_EXCEEDED,
            fortran_serde_sql_query_struct_array(db, "SELECT * FROM dml_tbl",
                                                 21u, 0, hdml, NULL, 0u, 0, 0,
                                                 1, &cnt));
  ASSERT_EQ(FORTRAN_SERDE_OK, fortran_serde_sql_query_struct_array(
                                  db, "SELECT * FROM dml_tbl", 21u, 0, hdml,
                                  row_out, 0u, 0, 1, 0, &cnt));
  ASSERT_EQ(1, cnt);
  ASSERT_EQ(FORTRAN_SERDE_OK, fortran_serde_sql_query_struct_array(
                                  db, "SELECT * FROM dml_tbl", 21u, 0, 0, NULL,
                                  0u, hab_arr, 1, 0, &cnt));
  ASSERT_EQ(1, cnt);
  ASSERT_EQ(FORTRAN_SERDE_ERROR_ROW_COUNT_EXCEEDED,
            fortran_serde_sql_query_struct_array(db, "SELECT * FROM dml_tbl",
                                                 21u, 0, 0, NULL, 0u, hab_arr,
                                                 1, 1, &cnt));
  /* SOA hydration via hrec + row hydration error in AOS */
  ASSERT_EQ(FORTRAN_SERDE_OK, fortran_serde_sql_query_struct_array(
                                  db, "SELECT * FROM dml_tbl WHERE id = 1", 34u,
                                  0, hdml, NULL, 0u, hrec, 2, 1, &cnt));
  ASSERT_EQ(FORTRAN_SERDE_ERROR_OVERFLOW,
            fortran_serde_sql_query_struct_array(
                db, "SELECT 1 AS id, 5.0 AS f64_wire, 999 AS i8v", 43u, 0, hdml,
                row_out, 0u, 0, 2, 1, &cnt));

  /* Mock step fail, get_column_count fail, col_name fail/NULL, is_null fail,
   * sv==NULL on query_struct_array ABSTRACT_ARRAY */
  mock_db_init(&mdb, &mvt);
  g_mcfg.step_rc = C_ORM_ERROR_STEP;
  ASSERT_EQ(FORTRAN_SERDE_ERROR_STEP,
            fortran_serde_sql_query_struct_array(
                &mdb, "SELECT 1", 8u, 0, 0, NULL, 0u, hab_arr, 0, 0, &cnt));
  mock_db_init(&mdb, &mvt);
  g_mcfg.rows_avail = 1;
  g_mcfg.col_cnt_rc = C_ORM_ERROR_SQL;
  ASSERT_EQ(FORTRAN_SERDE_OK,
            fortran_serde_sql_query_struct_array(
                &mdb, "SELECT 1", 8u, 0, 0, NULL, 0u, hab_arr, 0, 0, &cnt));
  mock_db_init(&mdb, &mvt);
  g_mcfg.rows_avail = 1;
  g_mcfg.col_cnt_val = 2;
  g_mcfg.col_names[0] = NULL;
  g_mcfg.col_names[1] = "col1";
  g_mcfg.is_null_rc = C_ORM_ERROR_SQL;
  g_mcfg.get_str_rc = C_ORM_OK;
  g_mcfg.get_str_val = NULL;
  ASSERT_EQ(FORTRAN_SERDE_OK,
            fortran_serde_sql_query_struct_array(
                &mdb, "SELECT 1", 8u, 0, 0, NULL, 0u, hab_arr, 0, 0, &cnt));
  mock_db_init(&mdb, &mvt);
  g_mcfg.rows_avail = 1;
  g_mcfg.col_cnt_val = 1;
  g_mcfg.col_name_rc = C_ORM_ERROR_SQL;
  ASSERT_EQ(FORTRAN_SERDE_OK,
            fortran_serde_sql_query_struct_array(
                &mdb, "SELECT 1", 8u, 0, 0, NULL, 0u, hab_arr, 0, 0, &cnt));

  /* OOM sweep on ABSTRACT_ARRAY hydration (18 rows triggers array realloc) */
  {
    static const char rec_sql[] =
        "WITH RECURSIVE r(x) AS (VALUES(1) UNION ALL SELECT x+1 FROM r WHERE "
        "x<18) SELECT 'a' AS c1, NULL AS c2 FROM r";
    for (step = 1; step <= 160; step++) {
      fortran_serde_i32_t htmp = 0;
      ASSERT_EQ(FORTRAN_SERDE_OK, fortran_serde_abstract_create(1, &htmp));
      ASSERT_EQ(FORTRAN_SERDE_OK, fortran_serde_fault_inject_after(step));
      rc = fortran_serde_sql_query_struct_array(
          db, rec_sql, (fortran_serde_u32_t)strlen(rec_sql), 0, 0, NULL, 0u,
          htmp, 0, 0, &cnt);
      ASSERT_EQ(FORTRAN_SERDE_OK, fortran_serde_alloc_reset());
      ASSERT_EQ(FORTRAN_SERDE_OK, fortran_serde_abstract_free(htmp));
      if (rc == FORTRAN_SERDE_OK) {
        break;
      }
    }
    ASSERT_EQ(FORTRAN_SERDE_OK, rc);
  }

  ASSERT_EQ(FORTRAN_SERDE_OK, fortran_serde_abstract_free(hab_arr));
  ASSERT_EQ(FORTRAN_SERDE_OK, fortran_serde_abstract_free(hab));
  ASSERT_EQ(FORTRAN_SERDE_OK, fortran_serde_record_free(hchild_rec));
  ASSERT_EQ(FORTRAN_SERDE_OK, fortran_serde_record_free(hrec));
  ASSERT_EQ(FORTRAN_SERDE_OK, fortran_serde_struct_free(hzero_sz));
  ASSERT_EQ(FORTRAN_SERDE_OK, fortran_serde_struct_free(hno_pk));
  ASSERT_EQ(FORTRAN_SERDE_OK, fortran_serde_struct_free(hdml));
  ASSERT_EQ(FORTRAN_SERDE_OK, fortran_serde_struct_free(hempty_s));
  ASSERT_EQ(FORTRAN_SERDE_OK, fortran_serde_struct_free(hchild));
  ASSERT_EQ(FORTRAN_SERDE_OK, fortran_serde_enum_free(henum_empty));
  ASSERT_EQ(FORTRAN_SERDE_OK, fortran_serde_enum_free(henum));
  ASSERT_EQ(FORTRAN_SERDE_OK, fortran_serde_sql_db_close(db));
  PASS();
}

/**
 * @brief Registers all Pillar 4 SQL unit, mock-driver, and OOM test cases.
 */
SUITE(pillar4_sql_serde_suite) {
  RUN_TEST(test_sql_scalar_ebcdic_and_scalar_arrays);
  RUN_TEST(test_sql_struct_and_struct_array_5_dialects);
  RUN_TEST(test_sql_core_edges_and_oom);
  RUN_TEST(test_sql_scalar_edges_and_oom);
  RUN_TEST(test_sql_scalar_array_edges_and_oom);
  RUN_TEST(test_sql_struct_and_array_edges_and_oom);
}

/** @cond INTERNAL */
GREATEST_MAIN_DEFS();
/** @endcond */

/**
 * @brief Entry point for `test_pillar4_sql_serde`.
 *
 * @param[in] argc Command-line argument count.
 * @param[in] argv Command-line argument vector.
 * @return Process exit code (`0` on success).
 */
int main(int argc, char **argv) {
  GREATEST_MAIN_BEGIN();
  RUN_SUITE(pillar4_sql_serde_suite);
  GREATEST_MAIN_END();
}
