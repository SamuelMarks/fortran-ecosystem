/**
 * @file test_oom_fault_injection.c
 * @brief Phase 9.1 deterministic OOM fault-injection suite sweeping allocation
 * failure steps across JSON, Struct, Enum, SQLite, Legacy/F77 bridges, and CFI
 * descriptor pipelines, verifying graceful error propagation and zero leaks.
 */

/* clang-format off */
#include "fortran_serde_bridges.h"
#if defined(FORTRAN_SERDE_HAS_CFI_HEADER)
#include <ISO_Fortran_binding.h>
#endif
#include "greatest.h"
#include <stddef.h>
#include <string.h>
/* clang-format on */

/**
 * @brief Plain-old-data struct used by the 4-pillar OOM sweep pipeline.
 */
typedef struct oom_pod {
  /** @brief Primary-key row identifier. */
  fortran_serde_i32_t id;
  /** @brief Reflected enum status code. */
  fortran_serde_i32_t status;
  /** @brief Floating-point score value. */
  double score;
  /** @brief Fixed-width blank-padded Fortran string. */
  char name[12];
} oom_pod_t;

/**
 * @brief Executes an end-to-end 4-pillar pipeline under a single OOM step
 * countdown, cleaning up any handles allocated prior to the injected fault.
 *
 * @param[in] db Active in-memory SQLite connection handle.
 * @return `FORTRAN_SERDE_OK` or `FORTRAN_SERDE_ERROR_MEMORY`.
 */
static fortran_serde_error_t run_pipeline_once(void *db) {
  fortran_serde_i32_t henum = 0, hmeta = 0, hj = 0;
  fortran_serde_i32_t fidx = 0, cnt = 0;
  oom_pod_t rec_in, rec_out;
  char jbuf[256];
  fortran_serde_u32_t jlen = 0u;
  fortran_serde_error_t rc;
  fortran_serde_error_t c1, c2, c3;

  memset(&rec_in, 0, sizeof(rec_in));
  rec_in.id = 1;
  rec_in.status = 10;
  rec_in.score = 42.5;
  memset(rec_in.name, ' ', sizeof(rec_in.name));
  memcpy(rec_in.name, "OOM_OK", 6u);

  rc = fortran_serde_enum_create("OomState", 8u, FORTRAN_SERDE_CASE_LOWERCASE,
                                 1, &henum);
  if (rc == FORTRAN_SERDE_OK) {
    rc = fortran_serde_enum_add_variant(henum, "READY", 5u, 10, NULL, 0u, 0,
                                        NULL);
  }
  if (rc == FORTRAN_SERDE_OK) {
    rc = fortran_serde_struct_create("oom_items", 9u,
                                     (fortran_serde_u32_t)sizeof(oom_pod_t),
                                     FORTRAN_SERDE_CASE_SNAKECASE, 0, &hmeta);
  }
  if (rc == FORTRAN_SERDE_OK) {
    rc = fortran_serde_struct_add_field(
        hmeta, "id", 2u, FORTRAN_SERDE_FKIND_I32,
        (fortran_serde_u32_t)offsetof(oom_pod_t, id), 4u, 1, &fidx);
    if (rc == FORTRAN_SERDE_OK) {
      rc = fortran_serde_struct_field_set_sql(hmeta, fidx, 1, 0, NULL, 0u, NULL,
                                              0u);
    }
  }
  if (rc == FORTRAN_SERDE_OK) {
    rc = fortran_serde_struct_add_field(
        hmeta, "status", 6u, FORTRAN_SERDE_FKIND_ENUM,
        (fortran_serde_u32_t)offsetof(oom_pod_t, status), 4u, 1, &fidx);
    if (rc == FORTRAN_SERDE_OK) {
      rc = fortran_serde_struct_field_set_ref(hmeta, fidx, henum, 0, 0, -1);
    }
  }
  if (rc == FORTRAN_SERDE_OK) {
    rc = fortran_serde_struct_add_field(
        hmeta, "score", 5u, FORTRAN_SERDE_FKIND_F64,
        (fortran_serde_u32_t)offsetof(oom_pod_t, score), 8u, 1, NULL);
  }
  if (rc == FORTRAN_SERDE_OK) {
    rc = fortran_serde_struct_add_field(
        hmeta, "name", 4u, FORTRAN_SERDE_FKIND_FSTR,
        (fortran_serde_u32_t)offsetof(oom_pod_t, name), 12u, 1, NULL);
  }
  if (rc == FORTRAN_SERDE_OK) {
    rc = fortran_serde_struct_to_json_str(hmeta, &rec_in, 0, 0, jbuf,
                                          sizeof(jbuf), &jlen);
  }
  if (rc == FORTRAN_SERDE_OK) {
    rc = fortran_serde_json_parse_str(jbuf, jlen, &hj);
  }
  if (rc == FORTRAN_SERDE_OK) {
    memset(&rec_out, 0, sizeof(rec_out));
    rc = fortran_serde_struct_from_json_val(hmeta, hj, &rec_out, 0);
  }
  if (rc == FORTRAN_SERDE_OK) {
    rc = fortran_serde_sql_struct_exec_dml(db, FORTRAN_SERDE_DIALECT_SQLITE,
                                           FORTRAN_SERDE_SQL_DML_UPSERT, hmeta,
                                           &rec_in, 0);
  }
  if (rc == FORTRAN_SERDE_OK) {
    rc = fortran_serde_sql_query_struct_array(
        db, "SELECT * FROM oom_items", 23u, 0, hmeta, &rec_out,
        (fortran_serde_u32_t)sizeof(oom_pod_t), 0, 1, 1, &cnt);
  }

  c1 = (hj > 0) ? fortran_serde_json_free(hj) : FORTRAN_SERDE_OK;
  c2 = (hmeta > 0) ? fortran_serde_struct_free(hmeta) : FORTRAN_SERDE_OK;
  c3 = (henum > 0) ? fortran_serde_enum_free(henum) : FORTRAN_SERDE_OK;
  return fortran_serde_error_keep(
      rc, fortran_serde_error_keep(c1, fortran_serde_error_keep(c2, c3)));
}

/**
 * @brief Executes a Legacy, F77, and CFI bridge pipeline under a single OOM
 * step countdown, releasing all handles and CFI allocations afterward.
 *
 * @param[in] db Active in-memory SQLite connection handle.
 * @return `FORTRAN_SERDE_OK` or `FORTRAN_SERDE_ERROR_MEMORY`.
 */
static fortran_serde_error_t run_bridge_cfi_once(void *db) {
  fortran_serde_i32_t ierr = 0, ihol = 0, imod = 0, ilen = 0, icap = 32;
  fortran_serde_i32_t olen = 0, hj = 0, harr = 0;
  fortran_serde_i32_t ibuf[32];
  double vec[2] = {1.5, 2.5};
  char sql_sel[32];
  fortran_serde_cfi_cdesc_t sdesc, adesc, alloc_desc;
  fortran_serde_error_t rc;
  fortran_serde_error_t c1, c2, c3;

  memset(&alloc_desc, 0, sizeof(alloc_desc));
  alloc_desc.elem_len = sizeof(double);
#if defined(FORTRAN_SERDE_HAS_CFI_HEADER)
  alloc_desc.version = CFI_VERSION;
  alloc_desc.type = CFI_type_double;
#endif
  alloc_desc.rank = 1;
  alloc_desc.attribute = FORTRAN_SERDE_CFI_ATTR_ALLOCATABLE;

  memset(&adesc, 0, sizeof(adesc));
  adesc.base_addr = vec;
  adesc.elem_len = sizeof(double);
  adesc.rank = 1;
  adesc.dim[0].extent = 2;
  adesc.dim[0].sm = (ptrdiff_t)sizeof(double);

  strcpy(sql_sel, "SELECT score FROM oom_items");
  memset(&sdesc, 0, sizeof(sdesc));
  sdesc.base_addr = sql_sel;
  sdesc.elem_len = strlen(sql_sel);
  sdesc.rank = 0;

  ibuf[0] = '{';
  ibuf[1] = '"';
  ibuf[2] = 'x';
  ibuf[3] = '"';
  ibuf[4] = ':';
  ibuf[5] = '1';
  ibuf[6] = '}';
  ilen = 7;

  rc = FSRJPR(&ihol, ibuf, &ilen, &hj, &ierr);
  if (rc == FORTRAN_SERDE_OK) {
    rc = FSRJSR(&hj, &ihol, &imod, ibuf, &icap, &olen, &ierr);
  }
  if (rc == FORTRAN_SERDE_OK) {
    rc = fortran_serde_cfi_array_to_json(&adesc, &harr);
  }
  if (rc == FORTRAN_SERDE_OK) {
    rc = fortran_serde_cfi_array_from_json(harr, &alloc_desc);
  }
  if (rc == FORTRAN_SERDE_OK) {
    rc = fortran_serde_cfi_sql_query_vec_alloc(db, &sdesc, &alloc_desc, &olen);
  }

  c3 = FORTRAN_SERDE_OK;
#if defined(FORTRAN_SERDE_HAS_CFI_HEADER)
  if (alloc_desc.base_addr) {
    int cfi_rc = CFI_deallocate((CFI_cdesc_t *)(void *)&alloc_desc);
    c3 =
        (cfi_rc == CFI_SUCCESS) ? FORTRAN_SERDE_OK : FORTRAN_SERDE_ERROR_MEMORY;
  }
#else
  if (alloc_desc.base_addr) {
    c3 = fortran_serde_free(alloc_desc.base_addr);
  }
#endif
  c1 = (hj > 0) ? fortran_serde_json_free(hj) : FORTRAN_SERDE_OK;
  c2 = (harr > 0) ? fortran_serde_json_free(harr) : FORTRAN_SERDE_OK;
  return fortran_serde_error_keep(
      rc, fortran_serde_error_keep(c1, fortran_serde_error_keep(c2, c3)));
}

/**
 * @brief Sweeps allocation failure steps `k = 1..120` across the 4-pillar
 * pipeline, verifying deterministic OOM recovery and zero leaked handles.
 *
 * @return Greatest test result status.
 */
TEST test_deterministic_oom_sweep_zero_leaks(void) {
  void *db = NULL;
  fortran_serde_i32_t k, rem = 0;
  fortran_serde_u32_t active = 0u;
  int saw_oom = 0, saw_ok = 0;

  ASSERT_EQ(FORTRAN_SERDE_OK, fortran_serde_alloc_init());
  ASSERT_EQ(FORTRAN_SERDE_OK, fortran_serde_handles_reset_all());
  ASSERT_EQ(FORTRAN_SERDE_OK, fortran_serde_sql_db_open(":memory:", 8u, &db));
  ASSERT_EQ(FORTRAN_SERDE_OK,
            fortran_serde_sql_exec(db,
                                   "CREATE TABLE oom_items (id INTEGER PRIMARY "
                                   "KEY, status TEXT, score REAL, name TEXT)",
                                   83u));

  for (k = 1; k <= 120; k++) {
    fortran_serde_error_t rc;
    ASSERT_EQ(FORTRAN_SERDE_OK, fortran_serde_fault_inject_after(k));
    ASSERT_EQ(FORTRAN_SERDE_OK, fortran_serde_fault_remaining(&rem));
    ASSERT_EQ(k, rem);

    rc = run_pipeline_once(db);
    ASSERT_EQ(FORTRAN_SERDE_OK, fortran_serde_alloc_reset());
    ASSERT_EQ(FORTRAN_SERDE_OK, fortran_serde_handles_active_count(&active));
    ASSERT_EQ(0u, (unsigned)active);

    if (rc == FORTRAN_SERDE_OK) {
      saw_ok = 1;
      break;
    }
    ASSERT_EQ(FORTRAN_SERDE_ERROR_MEMORY, rc);
    saw_oom = 1;
  }

  ASSERT_EQ(1, saw_oom);
  ASSERT_EQ(1, saw_ok);

  /* Sweep Legacy + CFI bridge pipeline across OOM steps `k = 1..40` */
  saw_oom = 0;
  saw_ok = 0;
  for (k = 1; k <= 40; k++) {
    fortran_serde_error_t rc;
    ASSERT_EQ(FORTRAN_SERDE_OK, fortran_serde_fault_inject_after(k));
    rc = run_bridge_cfi_once(db);
    ASSERT_EQ(FORTRAN_SERDE_OK, fortran_serde_alloc_reset());
    ASSERT_EQ(FORTRAN_SERDE_OK, fortran_serde_handles_active_count(&active));
    ASSERT_EQ(0u, (unsigned)active);
    if (rc == FORTRAN_SERDE_OK) {
      saw_ok = 1;
      break;
    }
    ASSERT_EQ(FORTRAN_SERDE_ERROR_MEMORY, rc);
    saw_oom = 1;
  }
  ASSERT_EQ(1, saw_oom);
  ASSERT_EQ(1, saw_ok);

  ASSERT_EQ(FORTRAN_SERDE_OK, fortran_serde_sql_db_close(db));
  PASS();
}

/**
 * @brief Registers deterministic OOM fault-injection tests.
 */
SUITE(oom_fault_injection_suite) {
  RUN_TEST(test_deterministic_oom_sweep_zero_leaks);
}

/**
 * @brief Emits Greatest test runner global state definitions.
 */
GREATEST_MAIN_DEFS();

/**
 * @brief Entry point executing the OOM fault-injection test suite.
 *
 * @param[in] argc Command-line argument count.
 * @param[in] argv Command-line argument vector.
 * @return Process exit status (`0` on success).
 */
int main(int argc, char **argv) {
  GREATEST_MAIN_BEGIN();
  RUN_SUITE(oom_fault_injection_suite);
  GREATEST_MAIN_END();
}
