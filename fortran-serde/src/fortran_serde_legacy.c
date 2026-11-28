/**
 * @file fortran_serde_legacy.c
 * @brief Tier-1 C89 legacy symbol and integer-handle bridge for FORTRAN (I)
 * (1957), FORTRAN II (1958), FORTRAN III (1958–61), FORTRAN IV (1962), and
 * ANSI FORTRAN 66 (X3.9-1966).
 *
 * Exports `IFSRDF` (1957 FORTRAN I external `FUNCTION`), `IFSRDB` (FORTRAN III
 * boolean word bitmask helper), and all 24 6-character collision-free
 * `SUBROUTINE` entry points simultaneously in `name_`, `name`, and `NAME` ABI
 * symbol forms.
 */

/* clang-format off */
#include "fortran_serde_sql_internal.h"
#include "fortran_serde_bridges.h"
#include <string.h>
/* clang-format on */

/** @brief Maximum active legacy DB connection slots (`1..32`). */
#define FS_LEG_DB_CAP 32

/** @brief Fixed table of legacy `c_orm_db_t *` connections (`1..32`). */
static void *g_leg_dbs[FS_LEG_DB_CAP];

/**
 * @brief Encodes an integer buffer (`IBUF`, `ILEN`) according to `ihol`:
 * `ihol <= 0` => unpacked `A1` (`ILEN` integer codes), `ihol > 0` => packed
 * `A4` Hollerith (`ILEN` bytes).
 *
 * @param[in] ihol Hollerith mode (`0` = `A1`, `1` = `A4`).
 * @param[in] ibuf Source `INTEGER*4` array.
 * @param[in] ilen Element count (`A1`) or byte length (`A4`).
 * @param[out] out_cstr Receives heap-allocated C string.
 * @return `FORTRAN_SERDE_OK` or error code.
 */
static FORTRAN_SERDE_NO_DISCARD fortran_serde_error_t
fs_leg_to_cstr(fortran_serde_i32_t ihol, const fortran_serde_i32_t *ibuf,
               fortran_serde_i32_t ilen, char **out_cstr) {
  if (ilen < 0) {
    return FORTRAN_SERDE_ERROR_INVALID_ARGUMENT;
  }
  if (ihol > 0) {
    return fortran_serde_a4_to_cstr(ibuf, (fortran_serde_u32_t)ilen, out_cstr);
  }
  return fortran_serde_a1_to_cstr(ibuf, (fortran_serde_u32_t)ilen, out_cstr);
}

/**
 * @brief Writes a NUL-terminated C string into an `A1` or `A4` legacy integer
 * buffer.
 *
 * @param[in] ihol Hollerith mode (`0` = `A1`, `1` = `A4`).
 * @param[in] cstr Source C string.
 * @param[out] out_ibuf Destination `INTEGER*4` buffer.
 * @param[in] icap Capacity (`A1` elements or `A4` bytes).
 * @param[out] out_len Receives logical string length.
 * @return `FORTRAN_SERDE_OK` or error code.
 */
static FORTRAN_SERDE_NO_DISCARD fortran_serde_error_t fs_leg_from_cstr(
    fortran_serde_i32_t ihol, const char *cstr, fortran_serde_i32_t *out_ibuf,
    fortran_serde_i32_t icap, fortran_serde_i32_t *out_len) {
  fortran_serde_u32_t ulen = 0u;
  fortran_serde_error_t rc;
  if (icap < 0) {
    return FORTRAN_SERDE_ERROR_INVALID_ARGUMENT;
  }
  rc = (ihol > 0) ? fortran_serde_cstr_to_a4(cstr, out_ibuf,
                                             (fortran_serde_u32_t)icap, &ulen)
                  : fortran_serde_cstr_to_a1(cstr, out_ibuf,
                                             (fortran_serde_u32_t)icap, &ulen);
  *out_len = (fortran_serde_i32_t)ulen;
  return rc;
}

/**
 * @brief Opens a legacy DB slot (`1..FS_LEG_DB_CAP`).
 *
 * @param[in] url Connection URL C string.
 * @param[out] out_slot Receives 1-based DB slot index.
 * @return `FORTRAN_SERDE_OK` or error code.
 */
static FORTRAN_SERDE_NO_DISCARD fortran_serde_error_t
fs_leg_db_open(const char *url, fortran_serde_i32_t *out_slot) {
  int i;
  for (i = 0; i < FS_LEG_DB_CAP; i++) {
    if (!g_leg_dbs[i]) {
      void *db = NULL;
      fortran_serde_error_t rc =
          fortran_serde_sql_db_open(url, (fortran_serde_u32_t)strlen(url), &db);
      if (rc != FORTRAN_SERDE_OK) {
        return rc;
      }
      g_leg_dbs[i] = db;
      *out_slot = (fortran_serde_i32_t)(i + 1);
      return FORTRAN_SERDE_OK;
    }
  }
  return FORTRAN_SERDE_ERROR_HANDLE_TABLE_FULL;
}

/**
 * @brief Resolves a 1-based legacy DB slot into `c_orm_db_t *`.
 *
 * @param[in] slot 1-based DB slot index.
 * @param[out] out_db Receives `void *` (`c_orm_db_t *`).
 * @return `FORTRAN_SERDE_OK` or `FORTRAN_SERDE_ERROR_INVALID_HANDLE`.
 */
static FORTRAN_SERDE_NO_DISCARD fortran_serde_error_t
fs_leg_db_get(fortran_serde_i32_t slot, void **out_db) {
  if (slot < 1 || slot > FS_LEG_DB_CAP || !g_leg_dbs[slot - 1]) {
    return FORTRAN_SERDE_ERROR_INVALID_HANDLE;
  }
  *out_db = g_leg_dbs[slot - 1];
  return FORTRAN_SERDE_OK;
}

/**
 * @brief Closes a 1-based legacy DB slot.
 *
 * @param[in] slot 1-based DB slot index.
 * @return `FORTRAN_SERDE_OK` or error code.
 */
static FORTRAN_SERDE_NO_DISCARD fortran_serde_error_t
fs_leg_db_close(fortran_serde_i32_t slot) {
  void *db = NULL;
  fortran_serde_error_t rc = fs_leg_db_get(slot, &db);
  if (rc != FORTRAN_SERDE_OK) {
    return rc;
  }
  g_leg_dbs[slot - 1] = NULL;
  return fortran_serde_sql_db_close(db);
}

/**
 * @brief Shared implementation of 1957 `FORTRAN (I)` gateway
 * `IFSRDF(IOP, IHND, IARG, IVAL, DVAL, IBUF, ILEN)`.
 *
 * Return convention for 3-way arithmetic `IF (IRES) neg, zero, pos`:
 * - Handle-creating ops (`1`, `10`, `12`, `20`, `30`, `40`) return `+handle`
 *   (`> 0`) on success, or `-error_code` (`< 0`) on failure.
 * - Action/query ops return `0` (`FORTRAN_SERDE_OK`) on success, or
 *   `-error_code` (`< 0`) on failure.
 *
 * Operation codes (`*iop`):
 * - `1` : Parse JSON (`IARG`: `0`=A1/`1`=A4, `IBUF`, `ILEN`) -> `+hjson`
 * - `2` : Serialize JSON (`IHND`, `IARG`=`0` A1/`1` A4, `IBUF`, cap `*IVAL`,
 *         out len `*ILEN`) -> `0`
 * - `3` : JSON object get int/f64 (`IHND`, key `IBUF`/`ILEN`, mode `IARG`:
 *         `0`=`A1`+i32->`IVAL`, `1`=`A1`+f64->`DVAL`, `2`=`A4`+i32,
 * `3`=`A4`+f64)
 * - `4` : Release any 31-bit handle (`IHND`) -> `0`
 * - `10`: Create struct meta (`IARG`=`0` A1/`1` A4, `IBUF`, `ILEN`) -> `+hmeta`
 * - `11`: Add struct field (`IHND`=hmeta, `IARG`=kind, `IBUF`/`ILEN` A1 name,
 *         `IVAL` in=size/cap, out=1-based field_idx) -> `0`
 * - `12`: Create record binding (`IHND`=hmeta) -> `+hrec`
 * - `13`: Bind scalar/A1/SOA slot (`IHND`=hrec, `IARG`=field_idx, `IBUF` or
 *         `DVAL` (`IVAL < 0` binds `DVAL`), `ILEN`=cap, abs(`IVAL`)-1 = SOA
 *         stride) -> `0`
 * - `14`: Record -> JSON (`IHND`=hmeta, `IARG`=hrec, `IBUF` A1 out, cap
 * `*IVAL`, out len `*ILEN`) -> `0`
 * - `15`: JSON -> Record (`IHND`=hmeta, `IARG`=hrec, `IBUF` A1 in, `ILEN`)
 * ->`0`
 * - `20`: Create enum meta (`IARG`=case_rule, `IBUF` A1 name, `ILEN`)
 * ->`+henum`
 * - `21`: Add enum variant (`IHND`=henum, `IARG`=int_val, `IBUF` A1 ident,
 *         `ILEN`) -> `0`
 * - `22`: Enum -> A1 (`IHND`=henum, `IARG`=int_val, `IBUF` out, cap `*IVAL`,
 *         out len `*ILEN`) -> `0`
 * - `23`: A1 -> Enum (`IHND`=henum, `IBUF` in, `ILEN`, out `*IVAL`) -> `0`
 * - `30`: Open SQLite DB (`IBUF` A1 url, `ILEN`) -> `+db_slot`
 * - `31`: Close SQLite DB (`IHND`=db_slot) -> `0`
 * - `32`: Exec raw SQL (`IHND`=db_slot, `IARG`=`0` A1/`1` A4, `IBUF`, `ILEN`)
 * - `33`: Query scalar (`IHND`=db_slot, `IARG`=`1` i32->`IVAL` / `2`
 * f64->`DVAL`, `IBUF` A1 sql, `ILEN`) -> `0`
 * - `34`: Insert 1D vector (`IHND`=db_slot, `IARG`=count, `IBUF`=`INT32` vec)
 *         into table `"v_i32"("v")` (or `DVAL` when `ILEN == 2` into `"v_f64"`)
 * - `35`: Query 1D vector (`IHND`=db_slot, `IARG`=cap, `IBUF` out `INT32`,
 *         out count `*IVAL`) from `"SELECT v FROM v_i32"` -> `0`
 * - `36`: Exec struct/SOA SQL (`IHND`=db_slot, `IARG`=hmeta, `IVAL`=hrec,
 *         `ILEN`=count (`0`=>DDL, `1`=>single INSERT, `>1`=>SOA bulk INSERT))
 * - `37`: Hydrate struct/SOA SQL (`IHND`=db_slot, `IARG`=hmeta, `IVAL`=hrec,
 *         `IBUF` A1 sql, `ILEN`=sql_len, `*DVAL` in=max_elems, out `*IVAL`=cnt)
 * - `40`: Create push parser -> `+hpush`
 *
 * @param[in] iop Operation code pointer.
 * @param[in] ihnd Handle or DB slot pointer.
 * @param[in] iarg Secondary integer argument pointer.
 * @param[in,out] ival Integer input/output slot pointer.
 * @param[in,out] dval Double-precision input/output slot pointer.
 * @param[in,out] ibuf Integer/A1/A4 array buffer pointer.
 * @param[in,out] ilen Buffer length input/output pointer.
 * @return Signed status/handle cast to `fortran_serde_error_t`.
 */
static FORTRAN_SERDE_NO_DISCARD fortran_serde_error_t ifsrdf_impl(
    const fortran_serde_i32_t *iop, const fortran_serde_i32_t *ihnd,
    const fortran_serde_i32_t *iarg, fortran_serde_i32_t *ival, double *dval,
    fortran_serde_i32_t *ibuf, fortran_serde_i32_t *ilen) {
  fortran_serde_i32_t op;
  fortran_serde_i32_t h_out = 0;
  char *cstr = NULL;
  fortran_serde_error_t rc = FORTRAN_SERDE_OK;
  fortran_serde_error_t f_rc = FORTRAN_SERDE_OK;

  if (!iop || !ihnd || !iarg || !ival || !dval || !ibuf || !ilen) {
    return (fortran_serde_error_t)(-(int)FORTRAN_SERDE_ERROR_NULL_POINTER);
  }
  op = *iop;
  switch (op) {
  case 1:
    rc = fs_leg_to_cstr(*iarg, ibuf, *ilen, &cstr);
    if (rc == FORTRAN_SERDE_OK) {
      rc = fortran_serde_json_parse_str(cstr, (fortran_serde_u32_t)strlen(cstr),
                                        &h_out);
    }
    f_rc = fortran_serde_free(cstr);
    rc = fortran_serde_error_keep(rc, f_rc);
    return (fortran_serde_error_t)((rc == FORTRAN_SERDE_OK) ? h_out : -(int)rc);
  case 2: {
    char *jser = NULL;
    rc = fortran_serde_json_serialize_cstr(*ihnd, 0, &jser, NULL);
    if (rc == FORTRAN_SERDE_OK) {
      rc = fs_leg_from_cstr(*iarg, jser, ibuf, *ival, ilen);
    }
    f_rc = fortran_serde_json_free_cstr(jser);
    rc = fortran_serde_error_keep(rc, f_rc);
    return (fortran_serde_error_t)(rc == FORTRAN_SERDE_OK ? 0 : -(int)rc);
  }
  case 3: {
    fortran_serde_i32_t hch = 0;
    int hol = (*iarg >= 2) ? 1 : 0;
    int want_f64 = ((*iarg % 2) != 0) ? 1 : 0;
    rc = fs_leg_to_cstr(hol, ibuf, *ilen, &cstr);
    if (rc == FORTRAN_SERDE_OK) {
      rc = fortran_serde_json_obj_get_val(
          *ihnd, cstr, (fortran_serde_u32_t)strlen(cstr), 1, &hch);
    }
    if (rc == FORTRAN_SERDE_OK) {
      fortran_serde_error_t rel_rc;
      rc = want_f64 ? fortran_serde_json_get_f64(hch, dval)
                    : fortran_serde_json_get_i32(hch, ival);
      rel_rc = fortran_serde_json_free(hch);
      rc = fortran_serde_error_keep(rc, rel_rc);
    }
    f_rc = fortran_serde_free(cstr);
    rc = fortran_serde_error_keep(rc, f_rc);
    return (fortran_serde_error_t)(rc == FORTRAN_SERDE_OK ? 0 : -(int)rc);
  }
  case 4:
    rc = fortran_serde_handle_release(*ihnd);
    return (fortran_serde_error_t)(rc == FORTRAN_SERDE_OK ? 0 : -(int)rc);
  case 10:
    rc = fs_leg_to_cstr(*iarg, ibuf, *ilen, &cstr);
    if (rc == FORTRAN_SERDE_OK) {
      rc = fortran_serde_struct_create(cstr, (fortran_serde_u32_t)strlen(cstr),
                                       0u, FORTRAN_SERDE_CASE_SNAKECASE, 0,
                                       &h_out);
    }
    f_rc = fortran_serde_free(cstr);
    rc = fortran_serde_error_keep(rc, f_rc);
    return (fortran_serde_error_t)((rc == FORTRAN_SERDE_OK) ? h_out : -(int)rc);
  case 11: {
    fortran_serde_i32_t cap_in = *ival;
    fortran_serde_i32_t pos_cap = (cap_in > 0) ? cap_in : 0;
    fortran_serde_i32_t fidx = 0;
    rc = fs_leg_to_cstr(0, ibuf, *ilen, &cstr);
    if (rc == FORTRAN_SERDE_OK) {
      rc = fortran_serde_struct_add_field(
          *ihnd, cstr, (fortran_serde_u32_t)strlen(cstr),
          (fortran_serde_field_kind_t)(*iarg), 0u,
          (fortran_serde_u32_t)(pos_cap > 0 ? pos_cap : 4), 1, &fidx);
      if (rc == FORTRAN_SERDE_OK) {
        if (*iarg == (fortran_serde_i32_t)FORTRAN_SERDE_FKIND_A1 ||
            *iarg == (fortran_serde_i32_t)FORTRAN_SERDE_FKIND_ENUM) {
          rc = fortran_serde_struct_field_set_ref(*ihnd, fidx, pos_cap, 0,
                                                  pos_cap, -1);
        }
        if (fidx == 1) {
          rc = fortran_serde_error_keep(
              rc, fortran_serde_struct_field_set_sql(*ihnd, 1, 1, 0, NULL, 0u,
                                                     NULL, 0u));
        }
      }
      *ival = fidx;
    }
    f_rc = fortran_serde_free(cstr);
    rc = fortran_serde_error_keep(rc, f_rc);
    return (fortran_serde_error_t)(rc == FORTRAN_SERDE_OK ? 0 : -(int)rc);
  }
  case 12:
    rc = fortran_serde_record_create(*ihnd, &h_out);
    return (fortran_serde_error_t)((rc == FORTRAN_SERDE_OK) ? h_out : -(int)rc);
  case 13: {
    int use_dval = (*ival < 0) ? 1 : 0;
    fortran_serde_i32_t mag = use_dval ? (-(*ival)) : (*ival);
    fortran_serde_u32_t stride =
        (mag > 1) ? (fortran_serde_u32_t)(mag - 1) : 0u;
    void *target = use_dval ? (void *)dval : (void *)ibuf;
    rc = fortran_serde_record_bind_slot(
        *ihnd, *iarg, target, (fortran_serde_u32_t)(*ilen > 0 ? *ilen : 0),
        stride, NULL, NULL);
    return (fortran_serde_error_t)(rc == FORTRAN_SERDE_OK ? 0 : -(int)rc);
  }
  case 14: {
    fortran_serde_i32_t hj = 0;
    char *jser = NULL;
    rc = fortran_serde_struct_to_json_val(*ihnd, NULL, *iarg, &hj);
    if (rc == FORTRAN_SERDE_OK) {
      fortran_serde_error_t rel_rc;
      rc = fortran_serde_json_serialize_cstr(hj, 0, &jser, NULL);
      rel_rc = fortran_serde_json_free(hj);
      rc = fortran_serde_error_keep(rc, rel_rc);
    }
    if (rc == FORTRAN_SERDE_OK) {
      rc = fs_leg_from_cstr(0, jser, ibuf, *ival, ilen);
    }
    f_rc = fortran_serde_json_free_cstr(jser);
    rc = fortran_serde_error_keep(rc, f_rc);
    return (fortran_serde_error_t)(rc == FORTRAN_SERDE_OK ? 0 : -(int)rc);
  }
  case 15:
    rc = fs_leg_to_cstr(0, ibuf, *ilen, &cstr);
    if (rc == FORTRAN_SERDE_OK) {
      rc = fortran_serde_struct_from_json_str(
          *ihnd, cstr, (fortran_serde_u32_t)strlen(cstr), NULL, *iarg);
    }
    f_rc = fortran_serde_free(cstr);
    rc = fortran_serde_error_keep(rc, f_rc);
    return (fortran_serde_error_t)(rc == FORTRAN_SERDE_OK ? 0 : -(int)rc);
  case 20:
    rc = fs_leg_to_cstr(0, ibuf, *ilen, &cstr);
    if (rc == FORTRAN_SERDE_OK) {
      rc = fortran_serde_enum_create(cstr, (fortran_serde_u32_t)strlen(cstr),
                                     (fortran_serde_case_rule_t)(*iarg), 1,
                                     &h_out);
    }
    f_rc = fortran_serde_free(cstr);
    rc = fortran_serde_error_keep(rc, f_rc);
    return (fortran_serde_error_t)((rc == FORTRAN_SERDE_OK) ? h_out : -(int)rc);
  case 21:
    rc = fs_leg_to_cstr(0, ibuf, *ilen, &cstr);
    if (rc == FORTRAN_SERDE_OK) {
      rc = fortran_serde_enum_add_variant(*ihnd, cstr,
                                          (fortran_serde_u32_t)strlen(cstr),
                                          *iarg, NULL, 0u, 0, ival);
    }
    f_rc = fortran_serde_free(cstr);
    rc = fortran_serde_error_keep(rc, f_rc);
    return (fortran_serde_error_t)(rc == FORTRAN_SERDE_OK ? 0 : -(int)rc);
  case 22: {
    fortran_serde_u32_t olen = 0u;
    rc = fortran_serde_enum_to_a1(*ihnd, *iarg, ibuf,
                                  (fortran_serde_u32_t)(*ival > 0 ? *ival : 0),
                                  &olen);
    *ilen = (fortran_serde_i32_t)olen;
    return (fortran_serde_error_t)(rc == FORTRAN_SERDE_OK ? 0 : -(int)rc);
  }
  case 23:
    rc = fortran_serde_enum_from_a1(
        *ihnd, ibuf, (fortran_serde_u32_t)(*ilen > 0 ? *ilen : 0), ival);
    return (fortran_serde_error_t)(rc == FORTRAN_SERDE_OK ? 0 : -(int)rc);
  case 30:
    rc = fs_leg_to_cstr(0, ibuf, *ilen, &cstr);
    if (rc == FORTRAN_SERDE_OK) {
      rc = fs_leg_db_open(cstr, &h_out);
    }
    f_rc = fortran_serde_free(cstr);
    rc = fortran_serde_error_keep(rc, f_rc);
    return (fortran_serde_error_t)((rc == FORTRAN_SERDE_OK) ? h_out : -(int)rc);
  case 31:
    rc = fs_leg_db_close(*ihnd);
    return (fortran_serde_error_t)(rc == FORTRAN_SERDE_OK ? 0 : -(int)rc);
  case 32: {
    void *db = NULL;
    rc = fs_leg_db_get(*ihnd, &db);
    if (rc == FORTRAN_SERDE_OK) {
      rc = fs_leg_to_cstr(*iarg, ibuf, *ilen, &cstr);
    }
    if (rc == FORTRAN_SERDE_OK) {
      rc = fortran_serde_sql_exec(db, cstr, (fortran_serde_u32_t)strlen(cstr));
    }
    f_rc = fortran_serde_free(cstr);
    rc = fortran_serde_error_keep(rc, f_rc);
    return (fortran_serde_error_t)(rc == FORTRAN_SERDE_OK ? 0 : -(int)rc);
  }
  case 33: {
    void *db = NULL;
    rc = fs_leg_db_get(*ihnd, &db);
    if (rc == FORTRAN_SERDE_OK) {
      rc = fs_leg_to_cstr(0, ibuf, *ilen, &cstr);
    }
    if (rc == FORTRAN_SERDE_OK) {
      if (*iarg == 2) {
        rc = fortran_serde_sql_query_scalar(
            db, cstr, (fortran_serde_u32_t)strlen(cstr), 0, 1,
            FORTRAN_SERDE_FKIND_F64, dval, 8u, 0, NULL);
      } else {
        rc = fortran_serde_sql_query_scalar(
            db, cstr, (fortran_serde_u32_t)strlen(cstr), 0, 1,
            FORTRAN_SERDE_FKIND_I32, ival, 4u, 0, NULL);
      }
    }
    f_rc = fortran_serde_free(cstr);
    rc = fortran_serde_error_keep(rc, f_rc);
    return (fortran_serde_error_t)(rc == FORTRAN_SERDE_OK ? 0 : -(int)rc);
  }
  case 34: {
    void *db = NULL;
    rc = fs_leg_db_get(*ihnd, &db);
    if (rc == FORTRAN_SERDE_OK) {
      rc = fortran_serde_sql_exec(
          db, "CREATE TABLE IF NOT EXISTS v_i32 (v INTEGER)", 44u);
    }
    if (rc == FORTRAN_SERDE_OK) {
      rc = fortran_serde_sql_insert_vec(db, "v_i32", 5u, "v", 1u,
                                        FORTRAN_SERDE_FKIND_I32, ibuf, 4u,
                                        *iarg, 0, 0, NULL);
    }
    return (fortran_serde_error_t)(rc == FORTRAN_SERDE_OK ? 0 : -(int)rc);
  }
  case 35: {
    void *db = NULL;
    rc = fs_leg_db_get(*ihnd, &db);
    if (rc == FORTRAN_SERDE_OK) {
      rc = fortran_serde_sql_query_vec(db, "SELECT v FROM v_i32", 19u, 0,
                                       FORTRAN_SERDE_FKIND_I32, ibuf, 4u, *iarg,
                                       0, NULL, ival);
    }
    return (fortran_serde_error_t)(rc == FORTRAN_SERDE_OK ? 0 : -(int)rc);
  }
  case 36: {
    void *db = NULL;
    rc = fs_leg_db_get(*ihnd, &db);
    if (rc == FORTRAN_SERDE_OK) {
      if (*ilen == 0) {
        char ddl[2048];
        fortran_serde_u32_t dlen = 0u;
        rc = fortran_serde_sql_struct_to_ddl(FORTRAN_SERDE_DIALECT_SQLITE,
                                             *iarg, ddl, sizeof(ddl), &dlen);
        if (rc == FORTRAN_SERDE_OK) {
          rc = fortran_serde_sql_exec(db, ddl, dlen);
        }
      } else if (*ilen == 1) {
        rc = fortran_serde_sql_struct_exec_dml(db, FORTRAN_SERDE_DIALECT_SQLITE,
                                               FORTRAN_SERDE_SQL_DML_UPSERT,
                                               *iarg, NULL, *ival);
      } else {
        rc = fortran_serde_sql_struct_array_exec_bulk(
            db, FORTRAN_SERDE_DIALECT_SQLITE, 1, 32, *iarg, NULL, 0u, *ival,
            *ilen);
      }
    }
    return (fortran_serde_error_t)(rc == FORTRAN_SERDE_OK ? 0 : -(int)rc);
  }
  case 37: {
    void *db = NULL;
    fortran_serde_i32_t raw_len = *ilen;
    fortran_serde_i32_t sql_l = (raw_len >= 1024) ? (raw_len % 1024) : raw_len;
    fortran_serde_i32_t max_e =
        (raw_len >= 1024) ? (raw_len / 1024)
                          : (fortran_serde_i32_t)(*dval >= 1.0 ? *dval : 16);
    fortran_serde_i32_t out_c = 0;
    rc = fs_leg_db_get(*ihnd, &db);
    if (rc == FORTRAN_SERDE_OK) {
      rc = fs_leg_to_cstr(0, ibuf, sql_l, &cstr);
    }
    if (rc == FORTRAN_SERDE_OK) {
      rc = fortran_serde_sql_query_struct_array(
          db, cstr, (fortran_serde_u32_t)strlen(cstr), 0, *iarg, NULL, 0u,
          *ival, max_e, 1, &out_c);
      *ival = out_c;
    }
    f_rc = fortran_serde_free(cstr);
    rc = fortran_serde_error_keep(rc, f_rc);
    return (fortran_serde_error_t)(rc == FORTRAN_SERDE_OK ? 0 : -(int)rc);
  }
  case 40:
    rc = fortran_serde_json_push_create(&h_out);
    return (fortran_serde_error_t)((rc == FORTRAN_SERDE_OK) ? h_out : -(int)rc);
  default:
    return (fortran_serde_error_t)(-(int)FORTRAN_SERDE_ERROR_INVALID_ARGUMENT);
  }
}

/**
 * @brief Shared implementation of `FORTRAN III` boolean bitmask helper
 * `IFSRDB(IMASK, IBIT, IOP)` (`IOP`: `1`=set, `2`=clear, `3`=test `0`/`1`,
 * `4`=toggle `0`-based bit `0..30`).
 *
 * @param[in] imask Input bitmask word pointer.
 * @param[in] ibit 0-based bit position (`0..30`).
 * @param[in] iop Bit operation (`1..4`).
 * @return Updated bitmask or tested bit (`0`/`1`), or `-err` on invalid args.
 */
static FORTRAN_SERDE_NO_DISCARD fortran_serde_error_t
ifsrdb_impl(const fortran_serde_i32_t *imask, const fortran_serde_i32_t *ibit,
            const fortran_serde_i32_t *iop) {
  fortran_serde_u32_t m;
  fortran_serde_u32_t bit;
  if (!imask || !ibit || !iop) {
    return (fortran_serde_error_t)(-(int)FORTRAN_SERDE_ERROR_NULL_POINTER);
  }
  if (*ibit < 0 || *ibit > 30) {
    return (fortran_serde_error_t)(-(int)FORTRAN_SERDE_ERROR_OUT_OF_RANGE);
  }
  m = (fortran_serde_u32_t)(*imask) & 0x7FFFFFFFu;
  bit = 1u << (fortran_serde_u32_t)(*ibit);
  if (*iop == 1) {
    return (fortran_serde_error_t)(fortran_serde_i32_t)(m | bit);
  }
  if (*iop == 2) {
    return (fortran_serde_error_t)(fortran_serde_i32_t)(m & ~bit);
  }
  if (*iop == 3) {
    return (fortran_serde_error_t)((m & bit) ? 1 : 0);
  }
  if (*iop == 4) {
    return (fortran_serde_error_t)(fortran_serde_i32_t)(m ^ bit);
  }
  return (fortran_serde_error_t)(-(int)FORTRAN_SERDE_ERROR_INVALID_ARGUMENT);
}

/**
 * @brief Helper storing `rc` into `*ierr` (when non-NULL) and returning `rc`.
 *
 * @param[in] rc Computed status code.
 * @param[out] ierr Fortran `INTEGER*4` status output pointer.
 * @return `rc` (or `FORTRAN_SERDE_ERROR_NULL_POINTER` if `ierr` is NULL).
 */
static FORTRAN_SERDE_NO_DISCARD fortran_serde_error_t
fs_leg_ret(fortran_serde_error_t rc, fortran_serde_i32_t *ierr) {
  if (!ierr) {
    return FORTRAN_SERDE_ERROR_NULL_POINTER;
  }
  *ierr = (fortran_serde_i32_t)rc;
  return rc;
}

/** @brief `FSRINI(IERR)` — initializes allocator & handle state.
 * @param[out] ierr Status output. @return `fortran_serde_error_t`. */
static FORTRAN_SERDE_NO_DISCARD fortran_serde_error_t
fsrini_impl(fortran_serde_i32_t *ierr) {
  return fs_leg_ret(fortran_serde_alloc_init(), ierr);
}

/** @brief `FSRCLN(IERR)` — resets all active handles & legacy DB slots.
 * @param[out] ierr Status output. @return `fortran_serde_error_t`. */
static FORTRAN_SERDE_NO_DISCARD fortran_serde_error_t
fsrcln_impl(fortran_serde_i32_t *ierr) {
  int i;
  fortran_serde_error_t rc = fortran_serde_handles_reset_all();
  for (i = 0; i < FS_LEG_DB_CAP; i++) {
    if (g_leg_dbs[i]) {
      void *db = g_leg_dbs[i];
      g_leg_dbs[i] = NULL;
      rc = fortran_serde_error_keep(rc, fortran_serde_sql_db_close(db));
    }
  }
  rc = fortran_serde_error_keep(rc, fortran_serde_enum_registry_clear());
  rc = fortran_serde_error_keep(rc, fortran_serde_struct_registry_clear());
  return fs_leg_ret(rc, ierr);
}

/** @brief `FSRJPR(IHOL, IBUF, ILEN, IHND, IERR)` — parses A1/A4 JSON or feeds
 * push parser (`IHOL == 2` feeds `*IHND`, `IHOL == 3` finishes `*IHND` ->
 * `*ILEN`).
 * @param[in] ihol Mode (`0`=A1, `1`=A4, `2`=push feed A4, `3`=push finish).
 * @param[in] ibuf A1/A4 JSON buffer.
 * @param[in,out] ilen Length (or output `JSON_VAL` handle when `IHOL == 3`).
 * @param[in,out] ihnd Output `JSON_VAL` handle (or input `PUSH_PARSER` handle).
 * @param[out] ierr Status output. @return `fortran_serde_error_t`. */
static FORTRAN_SERDE_NO_DISCARD fortran_serde_error_t
fsrjpr_impl(const fortran_serde_i32_t *ihol, const fortran_serde_i32_t *ibuf,
            fortran_serde_i32_t *ilen, fortran_serde_i32_t *ihnd,
            fortran_serde_i32_t *ierr) {
  char *s = NULL;
  fortran_serde_error_t rc;
  fortran_serde_error_t f_rc;
  if (!ihol || !ibuf || !ilen || !ihnd) {
    return fs_leg_ret(FORTRAN_SERDE_ERROR_NULL_POINTER, ierr);
  }
  if (*ihol == 2) {
    rc = fs_leg_to_cstr(1, ibuf, *ilen, &s);
    if (rc == FORTRAN_SERDE_OK) {
      rc = fortran_serde_json_push_feed(*ihnd, s,
                                        (fortran_serde_u32_t)strlen(s));
    }
    f_rc = fortran_serde_free(s);
    return fs_leg_ret(fortran_serde_error_keep(rc, f_rc), ierr);
  }
  if (*ihol == 3) {
    return fs_leg_ret(fortran_serde_json_push_finish(*ihnd, ilen), ierr);
  }
  rc = fs_leg_to_cstr(*ihol, ibuf, *ilen, &s);
  if (rc == FORTRAN_SERDE_OK) {
    rc = fortran_serde_json_parse_str(s, (fortran_serde_u32_t)strlen(s), ihnd);
  }
  f_rc = fortran_serde_free(s);
  return fs_leg_ret(fortran_serde_error_keep(rc, f_rc), ierr);
}

/** @brief `FSRJSR(IHND, IHOL, IMOD, IBUF, ICAP, OLEN, IERR)` — serializes JSON.
 * @param[in] ihnd JSON handle. @param[in] ihol `0`=A1, `1`=A4.
 * @param[in] imod `0`=compact, `1`=pretty, `2`=JCS.
 * @param[out] ibuf Output buffer. @param[in] icap Buffer capacity.
 * @param[out] olen Logical length. @param[out] ierr Status output.
 * @return `fortran_serde_error_t`. */
static FORTRAN_SERDE_NO_DISCARD fortran_serde_error_t
fsrjsr_impl(const fortran_serde_i32_t *ihnd, const fortran_serde_i32_t *ihol,
            const fortran_serde_i32_t *imod, fortran_serde_i32_t *ibuf,
            const fortran_serde_i32_t *icap, fortran_serde_i32_t *olen,
            fortran_serde_i32_t *ierr) {
  char *s = NULL;
  fortran_serde_error_t rc;
  fortran_serde_error_t f_rc;
  if (!ihnd || !ihol || !imod || !ibuf || !icap || !olen) {
    return fs_leg_ret(FORTRAN_SERDE_ERROR_NULL_POINTER, ierr);
  }
  rc = fortran_serde_json_serialize_cstr(*ihnd, *imod, &s, NULL);
  if (rc == FORTRAN_SERDE_OK) {
    rc = fs_leg_from_cstr(*ihol, s, ibuf, *icap, olen);
  }
  f_rc = fortran_serde_json_free_cstr(s);
  return fs_leg_ret(fortran_serde_error_keep(rc, f_rc), ierr);
}

/** @brief `FSRJGT(IHND, IHOL, IKEY, KLEN, ITYP, IVAL, DVAL, IERR)` — gets JSON
 * object key/dot-path scalar (`ITYP`: `1`=i32, `2`=f64, `3`=bool).
 * @param[in] ihnd Object handle. @param[in] ihol `0`=A1, `1`=A4.
 * @param[in] ikey Key buffer. @param[in] klen Key length.
 * @param[in] ityp Scalar type (`1..3`). @param[out] ival Int/bool output.
 * @param[out] dval Double output. @param[out] ierr Status output.
 * @return `fortran_serde_error_t`. */
static FORTRAN_SERDE_NO_DISCARD fortran_serde_error_t
fsrjgt_impl(const fortran_serde_i32_t *ihnd, const fortran_serde_i32_t *ihol,
            const fortran_serde_i32_t *ikey, const fortran_serde_i32_t *klen,
            const fortran_serde_i32_t *ityp, fortran_serde_i32_t *ival,
            double *dval, fortran_serde_i32_t *ierr) {
  char *k = NULL;
  fortran_serde_i32_t hch = 0;
  fortran_serde_error_t rc;
  fortran_serde_error_t f_rc;
  if (!ihnd || !ihol || !ikey || !klen || !ityp || !ival || !dval) {
    return fs_leg_ret(FORTRAN_SERDE_ERROR_NULL_POINTER, ierr);
  }
  rc = fs_leg_to_cstr(*ihol, ikey, *klen, &k);
  if (rc == FORTRAN_SERDE_OK) {
    rc = fortran_serde_json_obj_get_val(
        *ihnd, k, (fortran_serde_u32_t)strlen(k), 1, &hch);
  }
  if (rc == FORTRAN_SERDE_OK) {
    fortran_serde_error_t rel_rc;
    if (*ityp == 1) {
      rc = fortran_serde_json_get_i32(hch, ival);
    } else if (*ityp == 2) {
      rc = fortran_serde_json_get_f64(hch, dval);
    } else {
      rc = fortran_serde_json_get_bool(hch, ival);
    }
    rel_rc = fortran_serde_json_free(hch);
    rc = fortran_serde_error_keep(rc, rel_rc);
  }
  f_rc = fortran_serde_free(k);
  return fs_leg_ret(fortran_serde_error_keep(rc, f_rc), ierr);
}

/** @brief `FSRJST(IHND, IHOL, IKEY, KLEN, ITYP, IVAL, DVAL, IERR)` — sets JSON
 * object key/dot-path scalar (`ITYP`: `1`=i32, `2`=f64, `3`=bool).
 * @param[in] ihnd Object handle. @param[in] ihol `0`=A1, `1`=A4.
 * @param[in] ikey Key buffer. @param[in] klen Key length.
 * @param[in] ityp Scalar type (`1..3`). @param[in] ival Int/bool input.
 * @param[in] dval Double input. @param[out] ierr Status output.
 * @return `fortran_serde_error_t`. */
static FORTRAN_SERDE_NO_DISCARD fortran_serde_error_t
fsrjst_impl(const fortran_serde_i32_t *ihnd, const fortran_serde_i32_t *ihol,
            const fortran_serde_i32_t *ikey, const fortran_serde_i32_t *klen,
            const fortran_serde_i32_t *ityp, const fortran_serde_i32_t *ival,
            const double *dval, fortran_serde_i32_t *ierr) {
  char *k = NULL;
  fortran_serde_i32_t hv = 0;
  fortran_serde_error_t rc;
  fortran_serde_error_t f_rc;
  if (!ihnd || !ihol || !ikey || !klen || !ityp || !ival || !dval) {
    return fs_leg_ret(FORTRAN_SERDE_ERROR_NULL_POINTER, ierr);
  }
  rc = fs_leg_to_cstr(*ihol, ikey, *klen, &k);
  if (rc == FORTRAN_SERDE_OK) {
    if (*ityp == 1) {
      rc = fortran_serde_json_new_i32(*ival, &hv);
    } else if (*ityp == 2) {
      rc = fortran_serde_json_new_f64(*dval, &hv);
    } else {
      rc = fortran_serde_json_new_bool(*ival, &hv);
    }
  }
  if (rc == FORTRAN_SERDE_OK) {
    fortran_serde_error_t rel_rc;
    rc = fortran_serde_json_obj_set_val(*ihnd, k,
                                        (fortran_serde_u32_t)strlen(k), 1, hv);
    rel_rc = fortran_serde_json_free(hv);
    rc = fortran_serde_error_keep(rc, rel_rc);
  }
  f_rc = fortran_serde_free(k);
  return fs_leg_ret(fortran_serde_error_keep(rc, f_rc), ierr);
}

/** @brief `FSRPTR(IHND, IHOL, IPTR, PLEN, OHND, IERR)` — RFC 6901 JSON Pointer
 * lookup.
 * @param[in] ihnd Root JSON handle. @param[in] ihol `0`=A1, `1`=A4.
 * @param[in] iptr Pointer path buffer. @param[in] plen Path length.
 * @param[out] ohnd Borrowed matched handle. @param[out] ierr Status output.
 * @return `fortran_serde_error_t`. */
static FORTRAN_SERDE_NO_DISCARD fortran_serde_error_t
fsrptr_impl(const fortran_serde_i32_t *ihnd, const fortran_serde_i32_t *ihol,
            const fortran_serde_i32_t *iptr, const fortran_serde_i32_t *plen,
            fortran_serde_i32_t *ohnd, fortran_serde_i32_t *ierr) {
  char *p = NULL;
  fortran_serde_error_t rc;
  fortran_serde_error_t f_rc;
  if (!ihnd || !ihol || !iptr || !plen || !ohnd) {
    return fs_leg_ret(FORTRAN_SERDE_ERROR_NULL_POINTER, ierr);
  }
  rc = fs_leg_to_cstr(*ihol, iptr, *plen, &p);
  if (rc == FORTRAN_SERDE_OK) {
    rc = fortran_serde_json_pointer_get(*ihnd, p,
                                        (fortran_serde_u32_t)strlen(p), ohnd);
  }
  f_rc = fortran_serde_free(p);
  return fs_leg_ret(fortran_serde_error_keep(rc, f_rc), ierr);
}

/** @brief `FSRSCH(ISCH, IINS, IERR)` — validates JSON instance against schema.
 * @param[in] isch Schema JSON handle. @param[in] iins Instance JSON handle.
 * @param[out] ierr Status output. @return `fortran_serde_error_t`. */
static FORTRAN_SERDE_NO_DISCARD fortran_serde_error_t
fsrsch_impl(const fortran_serde_i32_t *isch, const fortran_serde_i32_t *iins,
            fortran_serde_i32_t *ierr) {
  if (!isch || !iins) {
    return fs_leg_ret(FORTRAN_SERDE_ERROR_NULL_POINTER, ierr);
  }
  return fs_leg_ret(fortran_serde_json_schema_validate(*isch, *iins), ierr);
}

/** @brief `FSRRCR(IHOL, INAM, NLEN, IRUL, HMET, HREC, IERR)` — creates paired
 * `STRUCT_META` + `RECORD_BINDING` handles.
 * @param[in] ihol `0`=A1, `1`=A4. @param[in] inam Struct name buffer.
 * @param[in] nlen Name length. @param[in] irul Case rule (`0..9`).
 * @param[out] hmet Struct meta handle. @param[out] hrec Record binding handle.
 * @param[out] ierr Status output. @return `fortran_serde_error_t`. */
static FORTRAN_SERDE_NO_DISCARD fortran_serde_error_t
fsrrcr_impl(const fortran_serde_i32_t *ihol, const fortran_serde_i32_t *inam,
            const fortran_serde_i32_t *nlen, const fortran_serde_i32_t *irul,
            fortran_serde_i32_t *hmet, fortran_serde_i32_t *hrec,
            fortran_serde_i32_t *ierr) {
  char *nm = NULL;
  fortran_serde_error_t rc;
  fortran_serde_error_t f_rc;
  if (!ihol || !inam || !nlen || !irul || !hmet || !hrec) {
    return fs_leg_ret(FORTRAN_SERDE_ERROR_NULL_POINTER, ierr);
  }
  rc = fs_leg_to_cstr(*ihol, inam, *nlen, &nm);
  if (rc == FORTRAN_SERDE_OK) {
    rc = fortran_serde_struct_create(nm, (fortran_serde_u32_t)strlen(nm), 0u,
                                     (fortran_serde_case_rule_t)(*irul), 0,
                                     hmet);
  }
  if (rc == FORTRAN_SERDE_OK) {
    rc = fortran_serde_record_create(*hmet, hrec);
  }
  f_rc = fortran_serde_free(nm);
  return fs_leg_ret(fortran_serde_error_keep(rc, f_rc), ierr);
}

/** @brief `FSRRBD(HMET, HREC, IHOL, INAM, NLEN, IKND, DATA, ICAP, ISTR, IREF,
 * IERR)` — adds a field to `HMET` and binds `DATA` onto `HREC`.
 * @param[in] hmet Struct meta handle. @param[in] hrec Record binding handle.
 * @param[in] ihol `0`=A1, `1`=A4. @param[in] inam Field name buffer.
 * @param[in] nlen Name length. @param[in] iknd `fortran_serde_field_kind_t`.
 * @param[in,out] data Field/SOA variable pointer. @param[in] icap Size/cap.
 * @param[in] istr SOA byte stride (`0` for single record).
 * @param[in] iref Enum/child ref handle (`0` if none, `<0` marks PK!).
 * @param[out] ierr Status output. @return `fortran_serde_error_t`. */
static FORTRAN_SERDE_NO_DISCARD fortran_serde_error_t
fsrrbd_impl(const fortran_serde_i32_t *hmet, const fortran_serde_i32_t *hrec,
            const fortran_serde_i32_t *ihol, const fortran_serde_i32_t *inam,
            const fortran_serde_i32_t *nlen, const fortran_serde_i32_t *iknd,
            void *data, const fortran_serde_i32_t *icap,
            const fortran_serde_i32_t *istr, const fortran_serde_i32_t *iref,
            fortran_serde_i32_t *ierr) {
  char *nm = NULL;
  fortran_serde_i32_t fidx = 0;
  fortran_serde_error_t rc;
  fortran_serde_error_t f_rc;
  if (!hmet || !hrec || !ihol || !inam || !nlen || !iknd || !data || !icap ||
      !istr || !iref) {
    return fs_leg_ret(FORTRAN_SERDE_ERROR_NULL_POINTER, ierr);
  }
  rc = fs_leg_to_cstr(*ihol, inam, *nlen, &nm);
  if (rc == FORTRAN_SERDE_OK) {
    fortran_serde_i32_t pos_cap = (*icap > 0) ? *icap : 0;
    fortran_serde_i32_t pos_ref = (*iref > 0) ? *iref : 0;
    rc = fortran_serde_struct_add_field(
        *hmet, nm, (fortran_serde_u32_t)strlen(nm),
        (fortran_serde_field_kind_t)(*iknd), 0u,
        (fortran_serde_u32_t)(pos_cap > 0 ? pos_cap : 4), 1, &fidx);
    if (rc == FORTRAN_SERDE_OK) {
      if (*iref < 0) {
        rc = fortran_serde_struct_field_set_sql(*hmet, fidx, 1, 0, NULL, 0u,
                                                NULL, 0u);
      } else if (pos_ref > 0 || pos_cap > 0) {
        rc = fortran_serde_struct_field_set_ref(*hmet, fidx, pos_ref, 0,
                                                pos_cap, -1);
      }
      rc = fortran_serde_error_keep(
          rc, fortran_serde_record_bind_slot(
                  *hrec, fidx, data, (fortran_serde_u32_t)pos_cap,
                  (fortran_serde_u32_t)(*istr > 0 ? *istr : 0), NULL, NULL));
    }
  }
  f_rc = fortran_serde_free(nm);
  return fs_leg_ret(fortran_serde_error_keep(rc, f_rc), ierr);
}

/** @brief `FSRR2J(HMET, HREC, IHOL, IBUF, ICAP, OLEN, IERR)` — serializes bound
 * record to A1/A4 JSON.
 * @param[in] hmet Struct meta. @param[in] hrec Record binding.
 * @param[in] ihol `0`=A1, `1`=A4. @param[out] ibuf JSON output buffer.
 * @param[in] icap Capacity. @param[out] olen Length. @param[out] ierr Status.
 * @return `fortran_serde_error_t`. */
static FORTRAN_SERDE_NO_DISCARD fortran_serde_error_t
fsrr2j_impl(const fortran_serde_i32_t *hmet, const fortran_serde_i32_t *hrec,
            const fortran_serde_i32_t *ihol, fortran_serde_i32_t *ibuf,
            const fortran_serde_i32_t *icap, fortran_serde_i32_t *olen,
            fortran_serde_i32_t *ierr) {
  fortran_serde_i32_t hj = 0;
  fortran_serde_i32_t zero = 0;
  fortran_serde_error_t rc;
  fortran_serde_error_t rel_rc;
  if (!hmet || !hrec) {
    return fs_leg_ret(FORTRAN_SERDE_ERROR_NULL_POINTER, ierr);
  }
  rc = fortran_serde_struct_to_json_val(*hmet, NULL, *hrec, &hj);
  if (rc != FORTRAN_SERDE_OK) {
    return fs_leg_ret(rc, ierr);
  }
  rc = fsrjsr_impl(&hj, ihol, &zero, ibuf, icap, olen, ierr);
  rel_rc = fortran_serde_json_free(hj);
  return fs_leg_ret(fortran_serde_error_keep(rc, rel_rc), ierr);
}

/** @brief `FSRJ2R(HMET, HREC, IHOL, IBUF, ILEN, IERR)` — deserializes A1/A4
 * JSON into bound record.
 * @param[in] hmet Struct meta. @param[in] hrec Record binding.
 * @param[in] ihol `0`=A1, `1`=A4. @param[in] ibuf JSON buffer.
 * @param[in] ilen Length. @param[out] ierr Status.
 * @return `fortran_serde_error_t`. */
static FORTRAN_SERDE_NO_DISCARD fortran_serde_error_t
fsrj2r_impl(const fortran_serde_i32_t *hmet, const fortran_serde_i32_t *hrec,
            const fortran_serde_i32_t *ihol, const fortran_serde_i32_t *ibuf,
            const fortran_serde_i32_t *ilen, fortran_serde_i32_t *ierr) {
  char *s = NULL;
  fortran_serde_error_t rc;
  fortran_serde_error_t f_rc;
  if (!hmet || !hrec || !ihol || !ibuf || !ilen) {
    return fs_leg_ret(FORTRAN_SERDE_ERROR_NULL_POINTER, ierr);
  }
  rc = fs_leg_to_cstr(*ihol, ibuf, *ilen, &s);
  if (rc == FORTRAN_SERDE_OK) {
    rc = fortran_serde_struct_from_json_str(
        *hmet, s, (fortran_serde_u32_t)strlen(s), NULL, *hrec);
  }
  f_rc = fortran_serde_free(s);
  return fs_leg_ret(fortran_serde_error_keep(rc, f_rc), ierr);
}

/** @brief `FSRECR(IHOL, INAM, NLEN, IRUL, ICI, HENM, IERR)` — creates enum.
 * @param[in] ihol `0`=A1, `1`=A4. @param[in] inam Enum name.
 * @param[in] nlen Length. @param[in] irul Case rule. @param[in] ici CI flag.
 * @param[out] henm Enum handle. @param[out] ierr Status.
 * @return `fortran_serde_error_t`. */
static FORTRAN_SERDE_NO_DISCARD fortran_serde_error_t
fsrecr_impl(const fortran_serde_i32_t *ihol, const fortran_serde_i32_t *inam,
            const fortran_serde_i32_t *nlen, const fortran_serde_i32_t *irul,
            const fortran_serde_i32_t *ici, fortran_serde_i32_t *henm,
            fortran_serde_i32_t *ierr) {
  char *nm = NULL;
  fortran_serde_error_t rc;
  fortran_serde_error_t f_rc;
  if (!ihol || !inam || !nlen || !irul || !ici || !henm) {
    return fs_leg_ret(FORTRAN_SERDE_ERROR_NULL_POINTER, ierr);
  }
  rc = fs_leg_to_cstr(*ihol, inam, *nlen, &nm);
  if (rc == FORTRAN_SERDE_OK) {
    rc = fortran_serde_enum_create(nm, (fortran_serde_u32_t)strlen(nm),
                                   (fortran_serde_case_rule_t)(*irul), *ici,
                                   henm);
  }
  f_rc = fortran_serde_free(nm);
  return fs_leg_ret(fortran_serde_error_keep(rc, f_rc), ierr);
}

/** @brief `FSREVR(HENM, IHOL, IDNT, ILEN, IVAL, IOTH, IERR)` — adds variant
 * (and marks `@serde(other)` when `*IOTH != 0`).
 * @param[in] henm Enum handle. @param[in] ihol `0`=A1, `1`=A4.
 * @param[in] idnt Variant name. @param[in] ilen Name length.
 * @param[in] ival Integer code. @param[in] ioth Non-zero for `other` fallback.
 * @param[out] ierr Status. @return `fortran_serde_error_t`. */
static FORTRAN_SERDE_NO_DISCARD fortran_serde_error_t
fsrevr_impl(const fortran_serde_i32_t *henm, const fortran_serde_i32_t *ihol,
            const fortran_serde_i32_t *idnt, const fortran_serde_i32_t *ilen,
            const fortran_serde_i32_t *ival, const fortran_serde_i32_t *ioth,
            fortran_serde_i32_t *ierr) {
  char *id = NULL;
  fortran_serde_i32_t vidx = 0;
  fortran_serde_error_t rc;
  fortran_serde_error_t f_rc;
  if (!henm || !ihol || !idnt || !ilen || !ival || !ioth) {
    return fs_leg_ret(FORTRAN_SERDE_ERROR_NULL_POINTER, ierr);
  }
  rc = fs_leg_to_cstr(*ihol, idnt, *ilen, &id);
  if (rc == FORTRAN_SERDE_OK) {
    rc = fortran_serde_enum_add_variant(
        *henm, id, (fortran_serde_u32_t)strlen(id), *ival, NULL, 0u, 0, &vidx);
  }
  if (rc == FORTRAN_SERDE_OK && *ioth != 0) {
    rc = fortran_serde_enum_set_other_fallback(*henm, vidx);
  }
  f_rc = fortran_serde_free(id);
  return fs_leg_ret(fortran_serde_error_keep(rc, f_rc), ierr);
}

/** @brief `FSRE2S(HENM, IVAL, IHOL, IBUF, ICAP, OLEN, IERR)` — enum -> A1/A4.
 * @param[in] henm Enum handle. @param[in] ival Enum value.
 * @param[in] ihol `0`=A1, `1`=A4. @param[out] ibuf Output buffer.
 * @param[in] icap Capacity. @param[out] olen Length. @param[out] ierr Status.
 * @return `fortran_serde_error_t`. */
static FORTRAN_SERDE_NO_DISCARD fortran_serde_error_t
fsre2s_impl(const fortran_serde_i32_t *henm, const fortran_serde_i32_t *ival,
            const fortran_serde_i32_t *ihol, fortran_serde_i32_t *ibuf,
            const fortran_serde_i32_t *icap, fortran_serde_i32_t *olen,
            fortran_serde_i32_t *ierr) {
  fortran_serde_u32_t ul = 0u;
  fortran_serde_error_t rc;
  if (!henm || !ival || !ihol || !ibuf || !icap || !olen) {
    return fs_leg_ret(FORTRAN_SERDE_ERROR_NULL_POINTER, ierr);
  }
  if (*icap < 0) {
    return fs_leg_ret(FORTRAN_SERDE_ERROR_INVALID_ARGUMENT, ierr);
  }
  rc = (*ihol > 0) ? fortran_serde_enum_to_a4(*henm, *ival, ibuf,
                                              (fortran_serde_u32_t)(*icap), &ul)
                   : fortran_serde_enum_to_a1(
                         *henm, *ival, ibuf, (fortran_serde_u32_t)(*icap), &ul);
  *olen = (fortran_serde_i32_t)ul;
  return fs_leg_ret(rc, ierr);
}

/** @brief `FSRS2E(HENM, IHOL, IBUF, ILEN, OVAL, IERR)` — A1/A4 -> enum.
 * @param[in] henm Enum handle. @param[in] ihol `0`=A1, `1`=A4.
 * @param[in] ibuf Input buffer. @param[in] ilen Length.
 * @param[out] oval Enum code. @param[out] ierr Status.
 * @return `fortran_serde_error_t`. */
static FORTRAN_SERDE_NO_DISCARD fortran_serde_error_t
fsrs2e_impl(const fortran_serde_i32_t *henm, const fortran_serde_i32_t *ihol,
            const fortran_serde_i32_t *ibuf, const fortran_serde_i32_t *ilen,
            fortran_serde_i32_t *oval, fortran_serde_i32_t *ierr) {
  fortran_serde_error_t rc;
  if (!henm || !ihol || !ibuf || !ilen || !oval) {
    return fs_leg_ret(FORTRAN_SERDE_ERROR_NULL_POINTER, ierr);
  }
  if (*ilen < 0) {
    return fs_leg_ret(FORTRAN_SERDE_ERROR_INVALID_ARGUMENT, ierr);
  }
  rc = (*ihol > 0)
           ? fortran_serde_enum_from_a4(*henm, ibuf,
                                        (fortran_serde_u32_t)(*ilen), oval)
           : fortran_serde_enum_from_a1(*henm, ibuf,
                                        (fortran_serde_u32_t)(*ilen), oval);
  return fs_leg_ret(rc, ierr);
}

/** @brief `FSRQEX(IOP, IDB, IHOL, ISQL, SLEN, IERR)` — opens (`IOP==1`), closes
 * (`IOP==2`), or executes SQL (`IOP==3`) on a legacy DB slot.
 * @param[in] iop `1`=open (`*IDB` out), `2`=close, `3`=exec SQL.
 * @param[in,out] idb 1-based DB slot. @param[in] ihol `0`=A1, `1`=A4.
 * @param[in] isql URL or SQL buffer. @param[in] slen Length.
 * @param[out] ierr Status. @return `fortran_serde_error_t`. */
static FORTRAN_SERDE_NO_DISCARD fortran_serde_error_t
fsrqex_impl(const fortran_serde_i32_t *iop, fortran_serde_i32_t *idb,
            const fortran_serde_i32_t *ihol, const fortran_serde_i32_t *isql,
            const fortran_serde_i32_t *slen, fortran_serde_i32_t *ierr) {
  char *s = NULL;
  void *db = NULL;
  fortran_serde_error_t rc;
  fortran_serde_error_t f_rc = FORTRAN_SERDE_OK;
  if (!iop || !idb || !ihol || !isql || !slen) {
    return fs_leg_ret(FORTRAN_SERDE_ERROR_NULL_POINTER, ierr);
  }
  if (*iop == 2) {
    return fs_leg_ret(fs_leg_db_close(*idb), ierr);
  }
  rc = fs_leg_to_cstr(*ihol, isql, *slen, &s);
  if (rc == FORTRAN_SERDE_OK) {
    if (*iop == 1) {
      rc = fs_leg_db_open(s, idb);
    } else if (*iop == 3) {
      rc = fs_leg_db_get(*idb, &db);
      if (rc == FORTRAN_SERDE_OK) {
        rc = fortran_serde_sql_exec(db, s, (fortran_serde_u32_t)strlen(s));
      }
    } else {
      rc = FORTRAN_SERDE_ERROR_INVALID_ARGUMENT;
    }
  }
  f_rc = fortran_serde_free(s);
  return fs_leg_ret(fortran_serde_error_keep(rc, f_rc), ierr);
}

/** @brief `FSRQSC(IDB, IHOL, ISQL, SLEN, ITYP, IVAL, DVAL, INUL, IERR)` —
 * hydrates a single SQL scalar (`ITYP`: `1`=i32, `2`=f64).
 * @param[in] idb DB slot. @param[in] ihol `0`=A1, `1`=A4.
 * @param[in] isql SQL buffer. @param[in] slen Length. @param[in] ityp `1` or
 * `2`.
 * @param[out] ival Int output. @param[out] dval Double output.
 * @param[out] inul Null flag output. @param[out] ierr Status.
 * @return `fortran_serde_error_t`. */
static FORTRAN_SERDE_NO_DISCARD fortran_serde_error_t fsrqsc_impl(
    const fortran_serde_i32_t *idb, const fortran_serde_i32_t *ihol,
    const fortran_serde_i32_t *isql, const fortran_serde_i32_t *slen,
    const fortran_serde_i32_t *ityp, fortran_serde_i32_t *ival, double *dval,
    fortran_serde_i32_t *inul, fortran_serde_i32_t *ierr) {
  void *db = NULL;
  char *s = NULL;
  fortran_serde_error_t rc;
  fortran_serde_error_t f_rc;
  if (!idb || !ihol || !isql || !slen || !ityp || !ival || !dval || !inul) {
    return fs_leg_ret(FORTRAN_SERDE_ERROR_NULL_POINTER, ierr);
  }
  rc = fs_leg_db_get(*idb, &db);
  if (rc == FORTRAN_SERDE_OK) {
    rc = fs_leg_to_cstr(*ihol, isql, *slen, &s);
  }
  if (rc == FORTRAN_SERDE_OK) {
    rc = (*ityp == 2) ? fortran_serde_sql_query_scalar(
                            db, s, (fortran_serde_u32_t)strlen(s), 0, 1,
                            FORTRAN_SERDE_FKIND_F64, dval, 8u, 0, inul)
                      : fortran_serde_sql_query_scalar(
                            db, s, (fortran_serde_u32_t)strlen(s), 0, 1,
                            FORTRAN_SERDE_FKIND_I32, ival, 4u, 0, inul);
  }
  f_rc = fortran_serde_free(s);
  return fs_leg_ret(fortran_serde_error_keep(rc, f_rc), ierr);
}

/** @brief `FSRQVC(IDB, IMOD, IHOL, ISQL, SLEN, DVEC, LDR, NROW, NCOL, NOUT,
 * IERR)` — 1D vector (`NCOL==1`) or 2D column-major matrix (`NCOL>=1`) SQL
 * insert (`IMOD==1`) and query (`IMOD==2`).
 * @param[in] idb DB slot. @param[in] imod `1`=insert, `2`=query.
 * @param[in] ihol `0`=A1, `1`=A4. @param[in] isql SQL buffer.
 * @param[in] slen Length. @param[in,out] dvec `DOUBLE PRECISION` vec/matrix.
 * @param[in] ldr Leading dimension. @param[in] nrow Rows/max rows.
 * @param[in] ncol Columns. @param[out] nout Hydrated row count.
 * @param[out] ierr Status. @return `fortran_serde_error_t`. */
static FORTRAN_SERDE_NO_DISCARD fortran_serde_error_t
fsrqvc_impl(const fortran_serde_i32_t *idb, const fortran_serde_i32_t *imod,
            const fortran_serde_i32_t *ihol, const fortran_serde_i32_t *isql,
            const fortran_serde_i32_t *slen, double *dvec,
            const fortran_serde_i32_t *ldr, const fortran_serde_i32_t *nrow,
            const fortran_serde_i32_t *ncol, fortran_serde_i32_t *nout,
            fortran_serde_i32_t *ierr) {
  void *db = NULL;
  char *s = NULL;
  fortran_serde_error_t rc;
  fortran_serde_error_t f_rc;
  if (!idb || !imod || !ihol || !isql || !slen || !dvec || !ldr || !nrow ||
      !ncol || !nout) {
    return fs_leg_ret(FORTRAN_SERDE_ERROR_NULL_POINTER, ierr);
  }
  rc = fs_leg_db_get(*idb, &db);
  if (rc == FORTRAN_SERDE_OK) {
    rc = fs_leg_to_cstr(*ihol, isql, *slen, &s);
  }
  if (rc == FORTRAN_SERDE_OK) {
    rc = fortran_serde_sql_matrix_f64(db, (*imod == 1) ? 1 : 0, s,
                                      (fortran_serde_u32_t)strlen(s), dvec,
                                      *ldr, *nrow, *ncol, nout);
  }
  f_rc = fortran_serde_free(s);
  return fs_leg_ret(fortran_serde_error_keep(rc, f_rc), ierr);
}

/** @brief `FSRQRC(IDB, IOP, HMET, HREC, IERR)` — single-record SQL DDL
 * (`IOP==0`), `INSERT` (`IOP==1`), `UPSERT` (`IOP==2`), `UPDATE` (`IOP==3`), or
 * `DELETE` (`IOP==4`).
 * @param[in] idb DB slot. @param[in] iop Operation (`0..4`).
 * @param[in] hmet Struct meta. @param[in] hrec Record binding.
 * @param[out] ierr Status. @return `fortran_serde_error_t`. */
static FORTRAN_SERDE_NO_DISCARD fortran_serde_error_t
fsrqrc_impl(const fortran_serde_i32_t *idb, const fortran_serde_i32_t *iop,
            const fortran_serde_i32_t *hmet, const fortran_serde_i32_t *hrec,
            fortran_serde_i32_t *ierr) {
  void *db = NULL;
  fortran_serde_error_t rc;
  if (!idb || !iop || !hmet || !hrec) {
    return fs_leg_ret(FORTRAN_SERDE_ERROR_NULL_POINTER, ierr);
  }
  rc = fs_leg_db_get(*idb, &db);
  if (rc == FORTRAN_SERDE_OK) {
    if (*iop == 0) {
      char ddl[2048];
      fortran_serde_u32_t dlen = 0u;
      rc = fortran_serde_sql_struct_to_ddl(FORTRAN_SERDE_DIALECT_SQLITE, *hmet,
                                           ddl, sizeof(ddl), &dlen);
      if (rc == FORTRAN_SERDE_OK) {
        rc = fortran_serde_sql_exec(db, ddl, dlen);
      }
    } else if (*iop >= 1 && *iop <= 4) {
      rc = fortran_serde_sql_struct_exec_dml(
          db, FORTRAN_SERDE_DIALECT_SQLITE,
          (fortran_serde_sql_dml_op_t)(*iop - 1), *hmet, NULL, *hrec);
    } else {
      rc = FORTRAN_SERDE_ERROR_INVALID_ARGUMENT;
    }
  }
  return fs_leg_ret(rc, ierr);
}

/** @brief `FSRQRA(IDB, HMET, HREC, NROW, IUPS, IERR)` — SOA record-array bulk
 * `INSERT` / `UPSERT`.
 * @param[in] idb DB slot. @param[in] hmet Struct meta. @param[in] hrec SOA rec.
 * @param[in] nrow Row count. @param[in] iups Non-zero for `UPSERT`.
 * @param[out] ierr Status. @return `fortran_serde_error_t`. */
static FORTRAN_SERDE_NO_DISCARD fortran_serde_error_t
fsrqra_impl(const fortran_serde_i32_t *idb, const fortran_serde_i32_t *hmet,
            const fortran_serde_i32_t *hrec, const fortran_serde_i32_t *nrow,
            const fortran_serde_i32_t *iups, fortran_serde_i32_t *ierr) {
  void *db = NULL;
  fortran_serde_error_t rc;
  if (!idb || !hmet || !hrec || !nrow || !iups) {
    return fs_leg_ret(FORTRAN_SERDE_ERROR_NULL_POINTER, ierr);
  }
  rc = fs_leg_db_get(*idb, &db);
  if (rc == FORTRAN_SERDE_OK) {
    rc = fortran_serde_sql_struct_array_exec_bulk(
        db, FORTRAN_SERDE_DIALECT_SQLITE, *iups, 32, *hmet, NULL, 0u, *hrec,
        *nrow);
  }
  return fs_leg_ret(rc, ierr);
}

/** @brief `FSRQHY(IDB, HMET, HREC, IHOL, ISQL, SLEN, MAXR, NOUT, IERR)` —
 * hydrates single record (`MAXR == 0`) or SOA record array (`MAXR >= 1`) from
 * SQL `SELECT`.
 * @param[in] idb DB slot. @param[in] hmet Struct meta. @param[in] hrec Record.
 * @param[in] ihol `0`=A1, `1`=A4. @param[in] isql SQL buffer.
 * @param[in] slen Length. @param[in] maxr `0` single row, `>=1` SOA max rows.
 * @param[out] nout Hydrated row count. @param[out] ierr Status.
 * @return `fortran_serde_error_t`. */
static FORTRAN_SERDE_NO_DISCARD fortran_serde_error_t
fsrqhy_impl(const fortran_serde_i32_t *idb, const fortran_serde_i32_t *hmet,
            const fortran_serde_i32_t *hrec, const fortran_serde_i32_t *ihol,
            const fortran_serde_i32_t *isql, const fortran_serde_i32_t *slen,
            const fortran_serde_i32_t *maxr, fortran_serde_i32_t *nout,
            fortran_serde_i32_t *ierr) {
  void *db = NULL;
  char *s = NULL;
  fortran_serde_error_t rc;
  fortran_serde_error_t f_rc;
  if (!idb || !hmet || !hrec || !ihol || !isql || !slen || !maxr || !nout) {
    return fs_leg_ret(FORTRAN_SERDE_ERROR_NULL_POINTER, ierr);
  }
  rc = fs_leg_db_get(*idb, &db);
  if (rc == FORTRAN_SERDE_OK) {
    rc = fs_leg_to_cstr(*ihol, isql, *slen, &s);
  }
  if (rc == FORTRAN_SERDE_OK) {
    if (*maxr == 0) {
      rc = fortran_serde_sql_query_struct(db, s, (fortran_serde_u32_t)strlen(s),
                                          0, *hmet, NULL, *hrec);
      *nout = (rc == FORTRAN_SERDE_OK) ? 1 : 0;
    } else {
      rc = fortran_serde_sql_query_struct_array(
          db, s, (fortran_serde_u32_t)strlen(s), 0, *hmet, NULL, 0u, *hrec,
          *maxr, 1, nout);
    }
  }
  f_rc = fortran_serde_free(s);
  return fs_leg_ret(fortran_serde_error_keep(rc, f_rc), ierr);
}

/** @brief `FSRFRE(IHND, IERR)` — releases any 31-bit tagged handle.
 * @param[in] ihnd Handle pointer. @param[out] ierr Status.
 * @return `fortran_serde_error_t`. */
static FORTRAN_SERDE_NO_DISCARD fortran_serde_error_t
fsrfre_impl(const fortran_serde_i32_t *ihnd, fortran_serde_i32_t *ierr) {
  if (!ihnd) {
    return fs_leg_ret(FORTRAN_SERDE_ERROR_NULL_POINTER, ierr);
  }
  return fs_leg_ret(fortran_serde_handle_release(*ihnd), ierr);
}

/** @brief `FSRERR(ICOD, IHOL, IBUF, ICAP, OLEN, IERR)` — formats an error code
 * into an A1 or A4 legacy integer buffer.
 * @param[in] icod Error code. @param[in] ihol `0`=A1, `1`=A4.
 * @param[out] ibuf Output buffer. @param[in] icap Capacity.
 * @param[out] olen Length. @param[out] ierr Status.
 * @return `fortran_serde_error_t`. */
static FORTRAN_SERDE_NO_DISCARD fortran_serde_error_t
fsrerr_impl(const fortran_serde_i32_t *icod, const fortran_serde_i32_t *ihol,
            fortran_serde_i32_t *ibuf, const fortran_serde_i32_t *icap,
            fortran_serde_i32_t *olen, fortran_serde_i32_t *ierr) {
  const char *nm = NULL;
  fortran_serde_error_t rc;
  if (!icod || !ihol || !ibuf || !icap || !olen) {
    return fs_leg_ret(FORTRAN_SERDE_ERROR_NULL_POINTER, ierr);
  }
  rc = fortran_serde_error_name((fortran_serde_error_t)(*icod), &nm);
  rc = fs_leg_from_cstr(
      *ihol, (rc == FORTRAN_SERDE_OK) ? nm : "FORTRAN_SERDE_ERROR_UNKNOWN",
      ibuf, *icap, olen);
  return fs_leg_ret(rc, ierr);
}

/* --- Multi-Compiler Symbol Exports (`name_`, `name`, `NAME`) --- */

/**
 * @brief Emits documented `name_`, `name`, and `NAME` linker aliases for a
 * legacy Tier-1 entry point.
 *
 * @param impl_fn Static implementation function name.
 * @param s_und Trailing-underscore symbol (`name_`).
 * @param s_low Lowercase symbol (`name`).
 * @param s_up Uppercase symbol (`NAME`).
 * @param decl_args Parenthesized parameter declaration list.
 * @param call_args Parenthesized argument forwarding list.
 */
#define FS_EXPORT_LEG3(impl_fn, s_und, s_low, s_up, decl_args, call_args)      \
  FORTRAN_SERDE_EXPORT FORTRAN_SERDE_NO_DISCARD fortran_serde_error_t s_und    \
      decl_args;                                                               \
  FORTRAN_SERDE_EXPORT FORTRAN_SERDE_NO_DISCARD fortran_serde_error_t s_und    \
      decl_args {                                                              \
    return impl_fn call_args;                                                  \
  }                                                                            \
  FORTRAN_SERDE_EXPORT FORTRAN_SERDE_NO_DISCARD fortran_serde_error_t s_low    \
      decl_args;                                                               \
  FORTRAN_SERDE_EXPORT FORTRAN_SERDE_NO_DISCARD fortran_serde_error_t s_low    \
      decl_args {                                                              \
    return impl_fn call_args;                                                  \
  }                                                                            \
  FORTRAN_SERDE_EXPORT FORTRAN_SERDE_NO_DISCARD fortran_serde_error_t s_up     \
      decl_args;                                                               \
  FORTRAN_SERDE_EXPORT FORTRAN_SERDE_NO_DISCARD fortran_serde_error_t s_up     \
      decl_args {                                                              \
    return impl_fn call_args;                                                  \
  }

/** @cond INTERNAL_BRIDGE_SYMBOLS */

FS_EXPORT_LEG3(ifsrdf_impl, ifsrdf_, ifsrdf, IFSRDF,
               (const fortran_serde_i32_t *iop, const fortran_serde_i32_t *ihnd,
                const fortran_serde_i32_t *iarg, fortran_serde_i32_t *ival,
                double *dval, fortran_serde_i32_t *ibuf,
                fortran_serde_i32_t *ilen),
               (iop, ihnd, iarg, ival, dval, ibuf, ilen))

FS_EXPORT_LEG3(ifsrdb_impl, ifsrdb_, ifsrdb, IFSRDB,
               (const fortran_serde_i32_t *imask,
                const fortran_serde_i32_t *ibit,
                const fortran_serde_i32_t *iop),
               (imask, ibit, iop))

FS_EXPORT_LEG3(fsrini_impl, fsrini_, fsrini, FSRINI,
               (fortran_serde_i32_t * ierr), (ierr))

FS_EXPORT_LEG3(fsrcln_impl, fsrcln_, fsrcln, FSRCLN,
               (fortran_serde_i32_t * ierr), (ierr))

FS_EXPORT_LEG3(fsrjpr_impl, fsrjpr_, fsrjpr, FSRJPR,
               (const fortran_serde_i32_t *ihol,
                const fortran_serde_i32_t *ibuf, fortran_serde_i32_t *ilen,
                fortran_serde_i32_t *ihnd, fortran_serde_i32_t *ierr),
               (ihol, ibuf, ilen, ihnd, ierr))

FS_EXPORT_LEG3(fsrjsr_impl, fsrjsr_, fsrjsr, FSRJSR,
               (const fortran_serde_i32_t *ihnd,
                const fortran_serde_i32_t *ihol,
                const fortran_serde_i32_t *imod, fortran_serde_i32_t *ibuf,
                const fortran_serde_i32_t *icap, fortran_serde_i32_t *olen,
                fortran_serde_i32_t *ierr),
               (ihnd, ihol, imod, ibuf, icap, olen, ierr))

FS_EXPORT_LEG3(fsrjgt_impl, fsrjgt_, fsrjgt, FSRJGT,
               (const fortran_serde_i32_t *ihnd,
                const fortran_serde_i32_t *ihol,
                const fortran_serde_i32_t *ikey,
                const fortran_serde_i32_t *klen,
                const fortran_serde_i32_t *ityp, fortran_serde_i32_t *ival,
                double *dval, fortran_serde_i32_t *ierr),
               (ihnd, ihol, ikey, klen, ityp, ival, dval, ierr))

FS_EXPORT_LEG3(
    fsrjst_impl, fsrjst_, fsrjst, FSRJST,
    (const fortran_serde_i32_t *ihnd, const fortran_serde_i32_t *ihol,
     const fortran_serde_i32_t *ikey, const fortran_serde_i32_t *klen,
     const fortran_serde_i32_t *ityp, const fortran_serde_i32_t *ival,
     const double *dval, fortran_serde_i32_t *ierr),
    (ihnd, ihol, ikey, klen, ityp, ival, dval, ierr))

FS_EXPORT_LEG3(fsrptr_impl, fsrptr_, fsrptr, FSRPTR,
               (const fortran_serde_i32_t *ihnd,
                const fortran_serde_i32_t *ihol,
                const fortran_serde_i32_t *iptr,
                const fortran_serde_i32_t *plen, fortran_serde_i32_t *ohnd,
                fortran_serde_i32_t *ierr),
               (ihnd, ihol, iptr, plen, ohnd, ierr))

FS_EXPORT_LEG3(fsrsch_impl, fsrsch_, fsrsch, FSRSCH,
               (const fortran_serde_i32_t *isch,
                const fortran_serde_i32_t *iins, fortran_serde_i32_t *ierr),
               (isch, iins, ierr))

FS_EXPORT_LEG3(fsrrcr_impl, fsrrcr_, fsrrcr, FSRRCR,
               (const fortran_serde_i32_t *ihol,
                const fortran_serde_i32_t *inam,
                const fortran_serde_i32_t *nlen,
                const fortran_serde_i32_t *irul, fortran_serde_i32_t *hmet,
                fortran_serde_i32_t *hrec, fortran_serde_i32_t *ierr),
               (ihol, inam, nlen, irul, hmet, hrec, ierr))

FS_EXPORT_LEG3(
    fsrrbd_impl, fsrrbd_, fsrrbd, FSRRBD,
    (const fortran_serde_i32_t *hmet, const fortran_serde_i32_t *hrec,
     const fortran_serde_i32_t *ihol, const fortran_serde_i32_t *inam,
     const fortran_serde_i32_t *nlen, const fortran_serde_i32_t *iknd,
     void *data, const fortran_serde_i32_t *icap,
     const fortran_serde_i32_t *istr, const fortran_serde_i32_t *iref,
     fortran_serde_i32_t *ierr),
    (hmet, hrec, ihol, inam, nlen, iknd, data, icap, istr, iref, ierr))

FS_EXPORT_LEG3(
    fsrrbd_impl, fsrrbf_, fsrrbf, FSRRBF,
    (const fortran_serde_i32_t *hmet, const fortran_serde_i32_t *hrec,
     const fortran_serde_i32_t *ihol, const fortran_serde_i32_t *inam,
     const fortran_serde_i32_t *nlen, const fortran_serde_i32_t *iknd,
     double *data, const fortran_serde_i32_t *icap,
     const fortran_serde_i32_t *istr, const fortran_serde_i32_t *iref,
     fortran_serde_i32_t *ierr),
    (hmet, hrec, ihol, inam, nlen, iknd, data, icap, istr, iref, ierr))

FS_EXPORT_LEG3(fsrr2j_impl, fsrr2j_, fsrr2j, FSRR2J,
               (const fortran_serde_i32_t *hmet,
                const fortran_serde_i32_t *hrec,
                const fortran_serde_i32_t *ihol, fortran_serde_i32_t *ibuf,
                const fortran_serde_i32_t *icap, fortran_serde_i32_t *olen,
                fortran_serde_i32_t *ierr),
               (hmet, hrec, ihol, ibuf, icap, olen, ierr))

FS_EXPORT_LEG3(fsrj2r_impl, fsrj2r_, fsrj2r, FSRJ2R,
               (const fortran_serde_i32_t *hmet,
                const fortran_serde_i32_t *hrec,
                const fortran_serde_i32_t *ihol,
                const fortran_serde_i32_t *ibuf,
                const fortran_serde_i32_t *ilen, fortran_serde_i32_t *ierr),
               (hmet, hrec, ihol, ibuf, ilen, ierr))

FS_EXPORT_LEG3(fsrecr_impl, fsrecr_, fsrecr, FSRECR,
               (const fortran_serde_i32_t *ihol,
                const fortran_serde_i32_t *inam,
                const fortran_serde_i32_t *nlen,
                const fortran_serde_i32_t *irul, const fortran_serde_i32_t *ici,
                fortran_serde_i32_t *henm, fortran_serde_i32_t *ierr),
               (ihol, inam, nlen, irul, ici, henm, ierr))

FS_EXPORT_LEG3(fsrevr_impl, fsrevr_, fsrevr, FSREVR,
               (const fortran_serde_i32_t *henm,
                const fortran_serde_i32_t *ihol,
                const fortran_serde_i32_t *idnt,
                const fortran_serde_i32_t *ilen,
                const fortran_serde_i32_t *ival,
                const fortran_serde_i32_t *ioth, fortran_serde_i32_t *ierr),
               (henm, ihol, idnt, ilen, ival, ioth, ierr))

FS_EXPORT_LEG3(fsre2s_impl, fsre2s_, fsre2s, FSRE2S,
               (const fortran_serde_i32_t *henm,
                const fortran_serde_i32_t *ival,
                const fortran_serde_i32_t *ihol, fortran_serde_i32_t *ibuf,
                const fortran_serde_i32_t *icap, fortran_serde_i32_t *olen,
                fortran_serde_i32_t *ierr),
               (henm, ival, ihol, ibuf, icap, olen, ierr))

FS_EXPORT_LEG3(fsrs2e_impl, fsrs2e_, fsrs2e, FSRS2E,
               (const fortran_serde_i32_t *henm,
                const fortran_serde_i32_t *ihol,
                const fortran_serde_i32_t *ibuf,
                const fortran_serde_i32_t *ilen, fortran_serde_i32_t *oval,
                fortran_serde_i32_t *ierr),
               (henm, ihol, ibuf, ilen, oval, ierr))

FS_EXPORT_LEG3(fsrqex_impl, fsrqex_, fsrqex, FSRQEX,
               (const fortran_serde_i32_t *iop, fortran_serde_i32_t *idb,
                const fortran_serde_i32_t *ihol,
                const fortran_serde_i32_t *isql,
                const fortran_serde_i32_t *slen, fortran_serde_i32_t *ierr),
               (iop, idb, ihol, isql, slen, ierr))

FS_EXPORT_LEG3(fsrqsc_impl, fsrqsc_, fsrqsc, FSRQSC,
               (const fortran_serde_i32_t *idb, const fortran_serde_i32_t *ihol,
                const fortran_serde_i32_t *isql,
                const fortran_serde_i32_t *slen,
                const fortran_serde_i32_t *ityp, fortran_serde_i32_t *ival,
                double *dval, fortran_serde_i32_t *inul,
                fortran_serde_i32_t *ierr),
               (idb, ihol, isql, slen, ityp, ival, dval, inul, ierr))

FS_EXPORT_LEG3(fsrqvc_impl, fsrqvc_, fsrqvc, FSRQVC,
               (const fortran_serde_i32_t *idb, const fortran_serde_i32_t *imod,
                const fortran_serde_i32_t *ihol,
                const fortran_serde_i32_t *isql,
                const fortran_serde_i32_t *slen, double *dvec,
                const fortran_serde_i32_t *ldr, const fortran_serde_i32_t *nrow,
                const fortran_serde_i32_t *ncol, fortran_serde_i32_t *nout,
                fortran_serde_i32_t *ierr),
               (idb, imod, ihol, isql, slen, dvec, ldr, nrow, ncol, nout, ierr))

FS_EXPORT_LEG3(fsrqrc_impl, fsrqrc_, fsrqrc, FSRQRC,
               (const fortran_serde_i32_t *idb, const fortran_serde_i32_t *iop,
                const fortran_serde_i32_t *hmet,
                const fortran_serde_i32_t *hrec, fortran_serde_i32_t *ierr),
               (idb, iop, hmet, hrec, ierr))

FS_EXPORT_LEG3(fsrqra_impl, fsrqra_, fsrqra, FSRQRA,
               (const fortran_serde_i32_t *idb, const fortran_serde_i32_t *hmet,
                const fortran_serde_i32_t *hrec,
                const fortran_serde_i32_t *nrow,
                const fortran_serde_i32_t *iups, fortran_serde_i32_t *ierr),
               (idb, hmet, hrec, nrow, iups, ierr))

FS_EXPORT_LEG3(fsrqhy_impl, fsrqhy_, fsrqhy, FSRQHY,
               (const fortran_serde_i32_t *idb, const fortran_serde_i32_t *hmet,
                const fortran_serde_i32_t *hrec,
                const fortran_serde_i32_t *ihol,
                const fortran_serde_i32_t *isql,
                const fortran_serde_i32_t *slen,
                const fortran_serde_i32_t *maxr, fortran_serde_i32_t *nout,
                fortran_serde_i32_t *ierr),
               (idb, hmet, hrec, ihol, isql, slen, maxr, nout, ierr))

FS_EXPORT_LEG3(fsrfre_impl, fsrfre_, fsrfre, FSRFRE,
               (const fortran_serde_i32_t *ihnd, fortran_serde_i32_t *ierr),
               (ihnd, ierr))

FS_EXPORT_LEG3(fsrerr_impl, fsrerr_, fsrerr, FSRERR,
               (const fortran_serde_i32_t *icod,
                const fortran_serde_i32_t *ihol, fortran_serde_i32_t *ibuf,
                const fortran_serde_i32_t *icap, fortran_serde_i32_t *olen,
                fortran_serde_i32_t *ierr),
               (icod, ihol, ibuf, icap, olen, ierr))

/** @endcond */
