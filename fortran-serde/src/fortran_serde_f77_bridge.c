/**
 * @file fortran_serde_f77_bridge.c
 * @brief Tier-2 (`FORTRAN 77` 6-character `FS7*` `CHARACTER*(*)` subroutines
 * with portable trailing `fortran_charlen_t` hidden lengths + DEC `RECORD`
 * byte-offset helper) and Tier-3 (`Fortran 90` & `Fortran 95` 31-character
 * `fserde_f90_*` explicit-interface subroutines), exported simultaneously in
 * `name_`, `name`, and `NAME` symbol forms.
 */

/* clang-format off */
#include "fortran_serde_sql_internal.h"
#include "fortran_serde_bridges.h"
#include <string.h>
/* clang-format on */

/** @brief Maximum active Tier-2/3 DB connection slots (`1..32`). */
#define FS_F77_DB_CAP 32

/** @brief Active `c_orm_db_t *` table for F77/F90/F95 callers (`1..32`). */
static void *g_f77_dbs[FS_F77_DB_CAP];

/**
 * @brief Stores `rc` into `*ierr` (if non-NULL) and returns `rc`.
 *
 * @param[in] rc Computed `fortran_serde_error_t` status.
 * @param[out] ierr Fortran `INTEGER*4` status output pointer.
 * @return `rc` (or `FORTRAN_SERDE_ERROR_NULL_POINTER` if `ierr == NULL`).
 */
static FORTRAN_SERDE_NO_DISCARD fortran_serde_error_t
fs7_ret(fortran_serde_error_t rc, fortran_serde_i32_t *ierr) {
  if (!ierr) {
    return FORTRAN_SERDE_ERROR_NULL_POINTER;
  }
  *ierr = (fortran_serde_i32_t)rc;
  return rc;
}

/**
 * @brief Opens a 1-based F77/F90 DB slot (`1..FS_F77_DB_CAP`).
 *
 * @param[in] url Fortran URL string.
 * @param[in] url_len Hidden length of `url`.
 * @param[out] out_slot Receives 1-based DB slot index.
 * @return `FORTRAN_SERDE_OK` or error code.
 */
static FORTRAN_SERDE_NO_DISCARD fortran_serde_error_t fs7_db_open(
    const char *url, fortran_charlen_t url_len, fortran_serde_i32_t *out_slot) {
  int i;
  for (i = 0; i < FS_F77_DB_CAP; i++) {
    if (!g_f77_dbs[i]) {
      void *db = NULL;
      fortran_serde_error_t rc =
          fortran_serde_sql_db_open(url, (fortran_serde_u32_t)url_len, &db);
      if (rc != FORTRAN_SERDE_OK) {
        return rc;
      }
      g_f77_dbs[i] = db;
      *out_slot = (fortran_serde_i32_t)(i + 1);
      return FORTRAN_SERDE_OK;
    }
  }
  return FORTRAN_SERDE_ERROR_HANDLE_TABLE_FULL;
}

/**
 * @brief Resolves a 1-based F77/F90 DB slot to `c_orm_db_t *`.
 *
 * @param[in] slot 1-based DB slot index.
 * @param[out] out_db Receives `c_orm_db_t *`.
 * @return `FORTRAN_SERDE_OK` or `FORTRAN_SERDE_ERROR_INVALID_HANDLE`.
 */
static FORTRAN_SERDE_NO_DISCARD fortran_serde_error_t
fs7_db_get(fortran_serde_i32_t slot, void **out_db) {
  if (slot < 1 || slot > FS_F77_DB_CAP || !g_f77_dbs[slot - 1]) {
    return FORTRAN_SERDE_ERROR_INVALID_HANDLE;
  }
  *out_db = g_f77_dbs[slot - 1];
  return FORTRAN_SERDE_OK;
}

/**
 * @brief Closes a 1-based F77/F90 DB slot.
 *
 * @param[in] slot 1-based DB slot index.
 * @return `FORTRAN_SERDE_OK` or error code.
 */
static FORTRAN_SERDE_NO_DISCARD fortran_serde_error_t
fs7_db_close(fortran_serde_i32_t slot) {
  void *db = NULL;
  fortran_serde_error_t rc = fs7_db_get(slot, &db);
  if (rc != FORTRAN_SERDE_OK) {
    return rc;
  }
  g_f77_dbs[slot - 1] = NULL;
  return fortran_serde_sql_db_close(db);
}

/**
 * @brief `FS7INI(IERR)` / `fserde_f90_init(ierr)` — initializes allocators.
 *
 * @param[out] ierr Status output pointer.
 * @return `fortran_serde_error_t` status.
 */
static FORTRAN_SERDE_NO_DISCARD fortran_serde_error_t
fs7ini_impl(fortran_serde_i32_t *ierr) {
  return fs7_ret(fortran_serde_alloc_init(), ierr);
}

/**
 * @brief `FS7CLN(IERR)` / `fserde_f90_cleanup(ierr)` — releases all handles,
 * registries, and F77/F90 DB slots.
 *
 * @param[out] ierr Status output pointer.
 * @return `fortran_serde_error_t` status.
 */
static FORTRAN_SERDE_NO_DISCARD fortran_serde_error_t
fs7cln_impl(fortran_serde_i32_t *ierr) {
  int i;
  fortran_serde_error_t rc = fortran_serde_handles_reset_all();
  for (i = 0; i < FS_F77_DB_CAP; i++) {
    if (g_f77_dbs[i]) {
      void *db = g_f77_dbs[i];
      g_f77_dbs[i] = NULL;
      rc = fortran_serde_error_keep(rc, fortran_serde_sql_db_close(db));
    }
  }
  rc = fortran_serde_error_keep(rc, fortran_serde_enum_registry_clear());
  rc = fortran_serde_error_keep(rc, fortran_serde_struct_registry_clear());
  return fs7_ret(rc, ierr);
}

/**
 * @brief `FS7OFF(BASE, FIELD, IOFF, IERR)` — computes exact non-negative byte
 * offset `(const char *)field - (const char *)base` for DEC `STRUCTURE` /
 * `RECORD` and derived-type components.
 *
 * @param[in] base Base address of parent record instance.
 * @param[in] field Address of member field within `base`.
 * @param[out] ioff Receives non-negative byte offset.
 * @param[out] ierr Status output pointer.
 * @return `fortran_serde_error_t` status.
 */
static FORTRAN_SERDE_NO_DISCARD fortran_serde_error_t
fs7off_impl(const void *base, const void *field, fortran_serde_i32_t *ioff,
            fortran_serde_i32_t *ierr) {
  ptrdiff_t diff;
  if (!base || !field || !ioff) {
    return fs7_ret(FORTRAN_SERDE_ERROR_NULL_POINTER, ierr);
  }
  diff = (const char *)field - (const char *)base;
  if ((size_t)diff > (size_t)0x7FFFFFFFu) {
    return fs7_ret(FORTRAN_SERDE_ERROR_OUT_OF_RANGE, ierr);
  }
  *ioff = (fortran_serde_i32_t)diff;
  return fs7_ret(FORTRAN_SERDE_OK, ierr);
}

/**
 * @brief `FS7JPR(IMOD, JSTR, IHND, IERR)` — parses `CHARACTER*(*)` JSON
 * (`IMOD`: `0` strict, `1` comments allowed, `2` multi-line NDJSON ->
 * `JSONArray`).
 *
 * @param[in] imod Parse mode (`0..2`).
 * @param[in] jstr Fortran JSON text buffer.
 * @param[out] ihnd Receives positive 31-bit `JSON_VAL` handle.
 * @param[out] ierr Status output pointer.
 * @param[in] jstr_len Hidden length of `jstr`.
 * @return `fortran_serde_error_t` status.
 */
static FORTRAN_SERDE_NO_DISCARD fortran_serde_error_t
fs7jpr_impl(const fortran_serde_i32_t *imod, const char *jstr,
            fortran_serde_i32_t *ihnd, fortran_serde_i32_t *ierr,
            fortran_charlen_t jstr_len) {
  fortran_serde_error_t rc;
  if (!imod || !jstr || !ihnd) {
    return fs7_ret(FORTRAN_SERDE_ERROR_NULL_POINTER, ierr);
  }
  if (*imod == 1) {
    rc = fortran_serde_json_parse_with_comments(
        jstr, (fortran_serde_u32_t)jstr_len, ihnd);
  } else if (*imod == 2) {
    rc = fortran_serde_ndjson_parse_str(jstr, (fortran_serde_u32_t)jstr_len,
                                        ihnd);
  } else {
    rc =
        fortran_serde_json_parse_str(jstr, (fortran_serde_u32_t)jstr_len, ihnd);
  }
  return fs7_ret(rc, ierr);
}

/**
 * @brief `FS7JSR(IHND, IMOD, JOUT, OLEN, IERR)` — serializes JSON (`IMOD`: `0`
 * compact, `1` pretty, `2` canonical JCS, `3` NDJSON array).
 *
 * @param[in] ihnd `JSON_VAL` handle.
 * @param[in] imod Serialization mode (`0..3`).
 * @param[out] jout Destination `CHARACTER*(*)` buffer.
 * @param[out] olen Receives logical serialized byte length.
 * @param[out] ierr Status output pointer.
 * @param[in] jout_len Hidden length of `jout`.
 * @return `fortran_serde_error_t` status.
 */
static FORTRAN_SERDE_NO_DISCARD fortran_serde_error_t
fs7jsr_impl(const fortran_serde_i32_t *ihnd, const fortran_serde_i32_t *imod,
            char *jout, fortran_serde_i32_t *olen, fortran_serde_i32_t *ierr,
            fortran_charlen_t jout_len) {
  fortran_serde_u32_t ul = 0u;
  fortran_serde_error_t rc;
  if (!ihnd || !imod || !jout || !olen) {
    return fs7_ret(FORTRAN_SERDE_ERROR_NULL_POINTER, ierr);
  }
  if (*imod == 3) {
    rc = fortran_serde_ndjson_serialize_arr(*ihnd, jout,
                                            (fortran_serde_u32_t)jout_len, &ul);
  } else {
    rc = fortran_serde_json_serialize(*ihnd, *imod, jout,
                                      (fortran_serde_u32_t)jout_len, &ul);
  }
  *olen = (fortran_serde_i32_t)ul;
  return fs7_ret(rc, ierr);
}

/**
 * @brief `FS7JGT(IHND, KEY, ITYP, IVAL, DVAL, SOUT, OLEN, IERR)` — gets JSON
 * key/dot-path scalar (`ITYP`: `1` i32, `2` f64, `3` bool, `4` string).
 *
 * @param[in] ihnd `JSON_VAL` object handle.
 * @param[in] key Key or dot-separated path.
 * @param[in] ityp Target type (`1..4`).
 * @param[out] ival Receives integer/bool value.
 * @param[out] dval Receives double value.
 * @param[out] sout Receives string value (`ITYP == 4`).
 * @param[out] olen Receives string length (`ITYP == 4`).
 * @param[out] ierr Status output pointer.
 * @param[in] key_len Hidden length of `key`.
 * @param[in] sout_len Hidden length of `sout`.
 * @return `fortran_serde_error_t` status.
 */
static FORTRAN_SERDE_NO_DISCARD fortran_serde_error_t fs7jgt_impl(
    const fortran_serde_i32_t *ihnd, const char *key,
    const fortran_serde_i32_t *ityp, fortran_serde_i32_t *ival, double *dval,
    char *sout, fortran_serde_i32_t *olen, fortran_serde_i32_t *ierr,
    fortran_charlen_t key_len, fortran_charlen_t sout_len) {
  fortran_serde_i32_t hch = 0;
  fortran_serde_u32_t ul = 0u;
  fortran_serde_error_t rc;
  fortran_serde_error_t rel_rc;
  if (!ihnd || !key || !ityp || !ival || !dval || !sout || !olen) {
    return fs7_ret(FORTRAN_SERDE_ERROR_NULL_POINTER, ierr);
  }
  rc = fortran_serde_json_obj_get_val(*ihnd, key, (fortran_serde_u32_t)key_len,
                                      1, &hch);
  if (rc != FORTRAN_SERDE_OK) {
    return fs7_ret(rc, ierr);
  }
  if (*ityp == 1) {
    rc = fortran_serde_json_get_i32(hch, ival);
  } else if (*ityp == 2) {
    rc = fortran_serde_json_get_f64(hch, dval);
  } else if (*ityp == 3) {
    rc = fortran_serde_json_get_bool(hch, ival);
  } else {
    rc = fortran_serde_json_get_str(hch, sout, (fortran_serde_u32_t)sout_len,
                                    &ul);
    *olen = (fortran_serde_i32_t)ul;
  }
  rel_rc = fortran_serde_json_free(hch);
  return fs7_ret(fortran_serde_error_keep(rc, rel_rc), ierr);
}

/**
 * @brief `FS7JST(IHND, KEY, ITYP, IVAL, DVAL, SIN, IERR)` — sets JSON object
 * key/dot-path scalar (`ITYP`: `1` i32, `2` f64, `3` bool, `4` string).
 *
 * @param[in] ihnd `JSON_VAL` object handle (`0` allocates a new object!).
 * @param[in] key Key or dot-separated path.
 * @param[in] ityp Scalar type (`1..4`).
 * @param[in] ival Integer/bool input.
 * @param[in] dval Double input.
 * @param[in] sin String input (`ITYP == 4`).
 * @param[out] ierr Status output pointer.
 * @param[in] key_len Hidden length of `key`.
 * @param[in] sin_len Hidden length of `sin`.
 * @return `fortran_serde_error_t` status.
 */
static FORTRAN_SERDE_NO_DISCARD fortran_serde_error_t
fs7jst_impl(fortran_serde_i32_t *ihnd, const char *key,
            const fortran_serde_i32_t *ityp, const fortran_serde_i32_t *ival,
            const double *dval, const char *sin, fortran_serde_i32_t *ierr,
            fortran_charlen_t key_len, fortran_charlen_t sin_len) {
  fortran_serde_i32_t hv = 0;
  fortran_serde_error_t rc = FORTRAN_SERDE_OK;
  fortran_serde_error_t rel_rc;
  if (!ihnd || !key || !ityp || !ival || !dval || !sin) {
    return fs7_ret(FORTRAN_SERDE_ERROR_NULL_POINTER, ierr);
  }
  if (*ihnd == 0) {
    rc = fortran_serde_json_new_object(ihnd);
    if (rc != FORTRAN_SERDE_OK) {
      return fs7_ret(rc, ierr);
    }
  }
  if (*ityp == 1) {
    rc = fortran_serde_json_new_i32(*ival, &hv);
  } else if (*ityp == 2) {
    rc = fortran_serde_json_new_f64(*dval, &hv);
  } else if (*ityp == 3) {
    rc = fortran_serde_json_new_bool(*ival, &hv);
  } else {
    rc = fortran_serde_json_new_str(sin, (fortran_serde_u32_t)sin_len, 0, &hv);
  }
  if (rc == FORTRAN_SERDE_OK) {
    rc = fortran_serde_json_obj_set_val(*ihnd, key,
                                        (fortran_serde_u32_t)key_len, 1, hv);
    rel_rc = fortran_serde_json_free(hv);
    rc = fortran_serde_error_keep(rc, rel_rc);
  }
  return fs7_ret(rc, ierr);
}

/**
 * @brief `FS7PTR(IMOD, IHND, PATH, OHND, IERR)` — JSON Pointer (`0`), JSONPath
 * get (`1`), JSONPath query_all (`2`), Merge Patch (`3`), Schema validate
 * (`4`).
 *
 * @param[in] imod Operation selector (`0..4`).
 * @param[in] ihnd Root/target/schema `JSON_VAL` handle.
 * @param[in] path Pointer or JSONPath string (`0..2`).
 * @param[in,out] ohnd Output handle (`0..2`), patch->patched (`3`), or instance
 * (`4`).
 * @param[out] ierr Status output pointer.
 * @param[in] path_len Hidden length of `path`.
 * @return `fortran_serde_error_t` status.
 */
static FORTRAN_SERDE_NO_DISCARD fortran_serde_error_t
fs7ptr_impl(const fortran_serde_i32_t *imod, const fortran_serde_i32_t *ihnd,
            const char *path, fortran_serde_i32_t *ohnd,
            fortran_serde_i32_t *ierr, fortran_charlen_t path_len) {
  fortran_serde_error_t rc;
  if (!imod || !ihnd || !path || !ohnd) {
    return fs7_ret(FORTRAN_SERDE_ERROR_NULL_POINTER, ierr);
  }
  if (*imod == 0) {
    rc = fortran_serde_json_pointer_get(*ihnd, path,
                                        (fortran_serde_u32_t)path_len, ohnd);
  } else if (*imod == 1 || *imod == 2) {
    rc = fortran_serde_jsonpath_eval(*ihnd, path, (fortran_serde_u32_t)path_len,
                                     (*imod == 2) ? 1 : 0, ohnd);
  } else if (*imod == 3) {
    fortran_serde_i32_t patched = 0;
    rc = fortran_serde_json_merge_patch(*ihnd, *ohnd, &patched);
    if (rc == FORTRAN_SERDE_OK) {
      *ohnd = patched;
    }
  } else if (*imod == 4) {
    rc = fortran_serde_json_schema_validate(*ihnd, *ohnd);
  } else {
    rc = FORTRAN_SERDE_ERROR_INVALID_ARGUMENT;
  }
  return fs7_ret(rc, ierr);
}

/**
 * @brief `fserde_f90_vec_to_json(vec, cnt, harr, ierr)` — 1D `DOUBLE PRECISION`
 * vector to `JSONArray`.
 *
 * @param[in] vec Source `double` array.
 * @param[in] cnt Element count.
 * @param[out] harr Receives `JSONArray` handle.
 * @param[out] ierr Status output pointer.
 * @return `fortran_serde_error_t` status.
 */
static FORTRAN_SERDE_NO_DISCARD fortran_serde_error_t
fs90_v2j_impl(const double *vec, const fortran_serde_i32_t *cnt,
              fortran_serde_i32_t *harr, fortran_serde_i32_t *ierr) {
  if (!cnt || !harr) {
    return fs7_ret(FORTRAN_SERDE_ERROR_NULL_POINTER, ierr);
  }
  return fs7_ret(fortran_serde_json_from_vec_f64(vec, *cnt, harr), ierr);
}

/**
 * @brief `fserde_f90_vec_from_json(harr, vec, cap, ocnt, ierr)` — `JSONArray`
 * to 1D `DOUBLE PRECISION` vector (`cap == 0` queries count into `ocnt`!).
 *
 * @param[in] harr `JSONArray` handle.
 * @param[out] vec Destination `double` array.
 * @param[in] cap Element capacity (`0` for count-only query).
 * @param[out] ocnt Receives element count.
 * @param[out] ierr Status output pointer.
 * @return `fortran_serde_error_t` status.
 */
static FORTRAN_SERDE_NO_DISCARD fortran_serde_error_t
fs90_j2v_impl(const fortran_serde_i32_t *harr, double *vec,
              const fortran_serde_i32_t *cap, fortran_serde_i32_t *ocnt,
              fortran_serde_i32_t *ierr) {
  if (!harr || !cap || !ocnt) {
    return fs7_ret(FORTRAN_SERDE_ERROR_NULL_POINTER, ierr);
  }
  if (*cap == 0) {
    return fs7_ret(fortran_serde_json_arr_count(*harr, ocnt), ierr);
  }
  return fs7_ret(fortran_serde_json_to_vec_f64(*harr, vec, *cap, ocnt), ierr);
}

/**
 * @brief `FS7RCR(NAME, ISZ, IRUL, HMET, HREC, IERR)` — creates `STRUCT_META`
 * and companion `RECORD_BINDING` (`*ISZ == 0` for slot-bound mode, `> 0` for
 * offset-based DEC `RECORD` / derived type).
 *
 * @param[in] name Struct/table name.
 * @param[in] isz Struct byte size (`0` for slot-bound mode).
 * @param[in] irul Case rule (`0..9`).
 * @param[out] hmet Receives `STRUCT_META` handle.
 * @param[out] hrec Receives `RECORD_BINDING` handle.
 * @param[out] ierr Status output pointer.
 * @param[in] name_len Hidden length of `name`.
 * @return `fortran_serde_error_t` status.
 */
static FORTRAN_SERDE_NO_DISCARD fortran_serde_error_t
fs7rcr_impl(const char *name, const fortran_serde_i32_t *isz,
            const fortran_serde_i32_t *irul, fortran_serde_i32_t *hmet,
            fortran_serde_i32_t *hrec, fortran_serde_i32_t *ierr,
            fortran_charlen_t name_len) {
  fortran_serde_error_t rc;
  if (!name || !isz || !irul || !hmet || !hrec) {
    return fs7_ret(FORTRAN_SERDE_ERROR_NULL_POINTER, ierr);
  }
  if (*isz < 0) {
    return fs7_ret(FORTRAN_SERDE_ERROR_INVALID_ARGUMENT, ierr);
  }
  rc = fortran_serde_struct_create(name, (fortran_serde_u32_t)name_len,
                                   (fortran_serde_u32_t)(*isz),
                                   (fortran_serde_case_rule_t)(*irul), 0, hmet);
  if (rc == FORTRAN_SERDE_OK) {
    rc = fortran_serde_record_create(*hmet, hrec);
  }
  return fs7_ret(rc, ierr);
}

/**
 * @brief `FS7RFD(HMET, HREC, FNAM, IKND, IOFF, ISZ, ISTR, IREF, DATA, IERR)` —
 * adds a non-character field to `HMET` (and binds `DATA` onto `HREC` when
 * `*IOFF < 0`). `*IREF < 0` marks SQL `PRIMARY KEY`; `*IREF > 0` links enum or
 * child struct handle.
 *
 * @param[in] hmet `STRUCT_META` handle.
 * @param[in] hrec `RECORD_BINDING` handle (`0` if offset-only).
 * @param[in] fnam Field name.
 * @param[in] iknd `fortran_serde_field_kind_t`.
 * @param[in] ioff Byte offset (`>= 0` for DEC `RECORD`, `< 0` for slot-bound).
 * @param[in] isz Byte width (`4` for `INTEGER*4`, `8` for `DOUBLE PRECISION`).
 * @param[in] istr SOA byte stride (`0` for scalar slot).
 * @param[in] iref `< 0` for PK (or `-(henum)`? `-1` PK, `> 0` ref handle).
 * @param[in,out] data Bound variable/SOA array address when `*IOFF < 0`.
 * @param[out] ierr Status output pointer.
 * @param[in] fnam_len Hidden length of `fnam`.
 * @return `fortran_serde_error_t` status.
 */
static FORTRAN_SERDE_NO_DISCARD fortran_serde_error_t
fs7rfd_impl(const fortran_serde_i32_t *hmet, const fortran_serde_i32_t *hrec,
            const char *fnam, const fortran_serde_i32_t *iknd,
            const fortran_serde_i32_t *ioff, const fortran_serde_i32_t *isz,
            const fortran_serde_i32_t *istr, const fortran_serde_i32_t *iref,
            void *data, fortran_serde_i32_t *ierr, fortran_charlen_t fnam_len) {
  fortran_serde_i32_t fidx = 0;
  fortran_serde_u32_t boff;
  fortran_serde_u32_t fsz;
  fortran_serde_error_t rc;
  if (!hmet || !hrec || !fnam || !iknd || !ioff || !isz || !istr || !iref) {
    return fs7_ret(FORTRAN_SERDE_ERROR_NULL_POINTER, ierr);
  }
  boff = (*ioff >= 0) ? (fortran_serde_u32_t)(*ioff) : 0u;
  fsz = (fortran_serde_u32_t)(*isz > 0 ? *isz : 4);
  rc = fortran_serde_struct_add_field(
      *hmet, fnam, (fortran_serde_u32_t)fnam_len,
      (fortran_serde_field_kind_t)(*iknd), boff, fsz, 1, &fidx);
  if (rc == FORTRAN_SERDE_OK) {
    if (*iref < 0) {
      rc = fortran_serde_struct_field_set_sql(*hmet, fidx, 1, 0, NULL, 0u, NULL,
                                              0u);
    } else if (*iref > 0) {
      rc = fortran_serde_struct_field_set_ref(*hmet, fidx, *iref, 0,
                                              (*isz > 0) ? *isz : 0, -1);
    }
    if (*ioff < 0 && *hrec > 0) {
      rc = fortran_serde_error_keep(
          rc, fortran_serde_record_bind_slot(
                  *hrec, fidx, data, fsz,
                  (fortran_serde_u32_t)(*istr > 0 ? *istr : 0), NULL, NULL));
    }
  }
  return fs7_ret(rc, ierr);
}

/**
 * @brief `FS7RCH(HMET, HREC, FNAM, IOFF, ISTR, CHVAR, IERR)` — adds a
 * `CHARACTER*(*)` (`FKIND_FSTR`) field to `HMET` using `chvar_len` as fixed
 * width, and binds `CHVAR` onto `HREC` when `*IOFF < 0`!
 *
 * @param[in] hmet `STRUCT_META` handle.
 * @param[in] hrec `RECORD_BINDING` handle.
 * @param[in] fnam Field name.
 * @param[in] ioff Byte offset (`>= 0` for DEC `RECORD`, `< 0` for slot-bound).
 * @param[in] istr SOA byte stride (`0` scalar, or `chvar_len` for `CHAR`
 * array).
 * @param[in,out] chvar Fortran `CHARACTER*(*)` variable or array element `(1)`.
 * @param[out] ierr Status output pointer.
 * @param[in] fnam_len Hidden length of `fnam`.
 * @param[in] chvar_len Hidden length of `chvar`.
 * @return `fortran_serde_error_t` status.
 */
static FORTRAN_SERDE_NO_DISCARD fortran_serde_error_t fs7rch_impl(
    const fortran_serde_i32_t *hmet, const fortran_serde_i32_t *hrec,
    const char *fnam, const fortran_serde_i32_t *ioff,
    const fortran_serde_i32_t *istr, char *chvar, fortran_serde_i32_t *ierr,
    fortran_charlen_t fnam_len, fortran_charlen_t chvar_len) {
  fortran_serde_i32_t fidx = 0;
  fortran_serde_u32_t boff;
  fortran_serde_error_t rc;
  if (!hmet || !hrec || !fnam || !ioff || !istr || !chvar) {
    return fs7_ret(FORTRAN_SERDE_ERROR_NULL_POINTER, ierr);
  }
  boff = (*ioff >= 0) ? (fortran_serde_u32_t)(*ioff) : 0u;
  rc = fortran_serde_struct_add_field(
      *hmet, fnam, (fortran_serde_u32_t)fnam_len, FORTRAN_SERDE_FKIND_FSTR,
      boff, (fortran_serde_u32_t)chvar_len, 1, &fidx);
  if (rc == FORTRAN_SERDE_OK && *ioff < 0 && *hrec > 0) {
    rc = fortran_serde_record_bind_slot(
        *hrec, fidx, chvar, (fortran_serde_u32_t)chvar_len,
        (fortran_serde_u32_t)(*istr > 0 ? *istr : 0), NULL, NULL);
  }
  return fs7_ret(rc, ierr);
}

/**
 * @brief `FS7R2J(HMET, HREC, BASE, IMOD, JOUT, OLEN, IERR)` — serializes bound
 * record (`*HREC > 0`) or offset-based DEC `RECORD` (`*HREC == 0`, `BASE`) to
 * `CHARACTER*(*)` JSON.
 *
 * @param[in] hmet `STRUCT_META` handle.
 * @param[in] hrec `RECORD_BINDING` handle (`0` uses `BASE`).
 * @param[in] base Base address when `*HREC == 0`.
 * @param[in] imod `0` compact, `1` pretty, `2` canonical JCS.
 * @param[out] jout Destination `CHARACTER*(*)` JSON buffer.
 * @param[out] olen Receives JSON byte length.
 * @param[out] ierr Status output pointer.
 * @param[in] jout_len Hidden length of `jout`.
 * @return `fortran_serde_error_t` status.
 */
static FORTRAN_SERDE_NO_DISCARD fortran_serde_error_t
fs7r2j_impl(const fortran_serde_i32_t *hmet, const fortran_serde_i32_t *hrec,
            const void *base, const fortran_serde_i32_t *imod, char *jout,
            fortran_serde_i32_t *olen, fortran_serde_i32_t *ierr,
            fortran_charlen_t jout_len) {
  fortran_serde_u32_t ul = 0u;
  const void *bptr;
  fortran_serde_error_t rc;
  if (!hmet || !hrec || !imod || !jout || !olen) {
    return fs7_ret(FORTRAN_SERDE_ERROR_NULL_POINTER, ierr);
  }
  bptr = (*hrec > 0) ? NULL : base;
  rc = fortran_serde_struct_to_json_str(*hmet, bptr, *hrec, *imod, jout,
                                        (fortran_serde_u32_t)jout_len, &ul);
  *olen = (fortran_serde_i32_t)ul;
  return fs7_ret(rc, ierr);
}

/**
 * @brief `FS7J2R(HMET, HREC, BASE, JSTR, IERR)` — deserializes `CHARACTER*(*)`
 * JSON into bound record (`*HREC > 0`) or DEC `RECORD` (`*HREC == 0`, `BASE`).
 *
 * @param[in] hmet `STRUCT_META` handle.
 * @param[in] hrec `RECORD_BINDING` handle (`0` uses `BASE`).
 * @param[in,out] base Target struct base when `*HREC == 0`.
 * @param[in] jstr Source `CHARACTER*(*)` JSON string.
 * @param[out] ierr Status output pointer.
 * @param[in] jstr_len Hidden length of `jstr`.
 * @return `fortran_serde_error_t` status.
 */
static FORTRAN_SERDE_NO_DISCARD fortran_serde_error_t
fs7j2r_impl(const fortran_serde_i32_t *hmet, const fortran_serde_i32_t *hrec,
            void *base, const char *jstr, fortran_serde_i32_t *ierr,
            fortran_charlen_t jstr_len) {
  void *bptr;
  if (!hmet || !hrec || !jstr) {
    return fs7_ret(FORTRAN_SERDE_ERROR_NULL_POINTER, ierr);
  }
  bptr = (*hrec > 0) ? NULL : base;
  return fs7_ret(fortran_serde_struct_from_json_str(
                     *hmet, jstr, (fortran_serde_u32_t)jstr_len, bptr, *hrec),
                 ierr);
}

/**
 * @brief `fserde_f90_rec_arr_to_json(hmet, hrec, cnt, harr, ierr)` — SOA record
 * array to `JSONArray` handle.
 *
 * @param[in] hmet `STRUCT_META` handle.
 * @param[in] hrec SOA `RECORD_BINDING` handle.
 * @param[in] cnt Row count.
 * @param[out] harr Receives `JSONArray` handle.
 * @param[out] ierr Status output pointer.
 * @return `fortran_serde_error_t` status.
 */
static FORTRAN_SERDE_NO_DISCARD fortran_serde_error_t
fs90_ra2j_impl(const fortran_serde_i32_t *hmet, const fortran_serde_i32_t *hrec,
               const fortran_serde_i32_t *cnt, fortran_serde_i32_t *harr,
               fortran_serde_i32_t *ierr) {
  if (!hmet || !hrec || !cnt || !harr) {
    return fs7_ret(FORTRAN_SERDE_ERROR_NULL_POINTER, ierr);
  }
  return fs7_ret(
      fortran_serde_struct_array_to_json(*hmet, NULL, 0u, *hrec, *cnt, harr),
      ierr);
}

/**
 * @brief `fserde_f90_rec_arr_from_json(hmet, harr, hrec, max_e, ocnt, ierr)` —
 * `JSONArray` handle to SOA record array (`*max_e == 0` queries array count!).
 *
 * @param[in] hmet `STRUCT_META` handle.
 * @param[in] harr `JSONArray` handle.
 * @param[in] hrec SOA `RECORD_BINDING` handle.
 * @param[in] max_e Max elements (`0` for count-only query).
 * @param[out] ocnt Receives hydrated or total element count.
 * @param[out] ierr Status output pointer.
 * @return `fortran_serde_error_t` status.
 */
static FORTRAN_SERDE_NO_DISCARD fortran_serde_error_t fs90_j2ra_impl(
    const fortran_serde_i32_t *hmet, const fortran_serde_i32_t *harr,
    const fortran_serde_i32_t *hrec, const fortran_serde_i32_t *max_e,
    fortran_serde_i32_t *ocnt, fortran_serde_i32_t *ierr) {
  if (!hmet || !harr || !hrec || !max_e || !ocnt) {
    return fs7_ret(FORTRAN_SERDE_ERROR_NULL_POINTER, ierr);
  }
  if (*max_e == 0) {
    return fs7_ret(fortran_serde_json_arr_count(*harr, ocnt), ierr);
  }
  return fs7_ret(fortran_serde_struct_array_from_json(*hmet, *harr, NULL, 0u,
                                                      *hrec, *max_e, ocnt),
                 ierr);
}

/**
 * @brief `FS7ECR(ENAM, IRUL, ICI, HENM, IERR)` — creates an `ENUM_META` handle.
 *
 * @param[in] enam Enum type name.
 * @param[in] irul `fortran_serde_case_rule_t` (`0..9`).
 * @param[in] ici Non-zero for ASCII case-insensitive deserialization.
 * @param[out] henm Receives `ENUM_META` handle.
 * @param[out] ierr Status output pointer.
 * @param[in] enam_len Hidden length of `enam`.
 * @return `fortran_serde_error_t` status.
 */
static FORTRAN_SERDE_NO_DISCARD fortran_serde_error_t
fs7ecr_impl(const char *enam, const fortran_serde_i32_t *irul,
            const fortran_serde_i32_t *ici, fortran_serde_i32_t *henm,
            fortran_serde_i32_t *ierr, fortran_charlen_t enam_len) {
  if (!enam || !irul || !ici || !henm) {
    return fs7_ret(FORTRAN_SERDE_ERROR_NULL_POINTER, ierr);
  }
  return fs7_ret(fortran_serde_enum_create(enam, (fortran_serde_u32_t)enam_len,
                                           (fortran_serde_case_rule_t)(*irul),
                                           *ici, henm),
                 ierr);
}

/**
 * @brief `FS7EVR(HENM, IDNT, WIRE, IVAL, IOTH, IERR)` — adds variant (`*IOTH`:
 * `0` normal, `1` `@serde(other)` fallback, `2` append `WIRE` alias onto
 * 1-based variant index `*IVAL`, `3` skipped variant).
 *
 * @param[in] henm `ENUM_META` handle.
 * @param[in] idnt Variant identifier.
 * @param[in] wire Optional explicit wire string (blank => `rename_all`), or
 * alias string when `*IOTH == 2`.
 * @param[in] ival Enumerator integer value (or 1-based variant idx if `2`).
 * @param[in] ioth Mode (`0..3`).
 * @param[out] ierr Status output pointer.
 * @param[in] idnt_len Hidden length of `idnt`.
 * @param[in] wire_len Hidden length of `wire`.
 * @return `fortran_serde_error_t` status.
 */
static FORTRAN_SERDE_NO_DISCARD fortran_serde_error_t
fs7evr_impl(const fortran_serde_i32_t *henm, const char *idnt, const char *wire,
            const fortran_serde_i32_t *ival, const fortran_serde_i32_t *ioth,
            fortran_serde_i32_t *ierr, fortran_charlen_t idnt_len,
            fortran_charlen_t wire_len) {
  fortran_serde_i32_t vidx = 0;
  fortran_serde_error_t rc;
  if (!henm || !idnt || !wire || !ival || !ioth) {
    return fs7_ret(FORTRAN_SERDE_ERROR_NULL_POINTER, ierr);
  }
  if (*ioth == 2) {
    return fs7_ret(fortran_serde_enum_add_alias(*henm, *ival, wire,
                                                (fortran_serde_u32_t)wire_len),
                   ierr);
  }
  rc = fortran_serde_enum_add_variant(
      *henm, idnt, (fortran_serde_u32_t)idnt_len, *ival, wire,
      (fortran_serde_u32_t)wire_len, (*ioth == 3) ? 1 : 0, &vidx);
  if (rc == FORTRAN_SERDE_OK && *ioth == 1) {
    rc = fortran_serde_enum_set_other_fallback(*henm, vidx);
  }
  return fs7_ret(rc, ierr);
}

/**
 * @brief `FS7E2S(HENM, IVAL, SOUT, OLEN, IERR)` — enum `INTEGER` to
 * `CHARACTER*(*)` wire string.
 *
 * @param[in] henm `ENUM_META` handle.
 * @param[in] ival Enumerator integer code.
 * @param[out] sout Destination `CHARACTER*(*)` buffer.
 * @param[out] olen Receives logical wire string length.
 * @param[out] ierr Status output pointer.
 * @param[in] sout_len Hidden length of `sout`.
 * @return `fortran_serde_error_t` status.
 */
static FORTRAN_SERDE_NO_DISCARD fortran_serde_error_t
fs7e2s_impl(const fortran_serde_i32_t *henm, const fortran_serde_i32_t *ival,
            char *sout, fortran_serde_i32_t *olen, fortran_serde_i32_t *ierr,
            fortran_charlen_t sout_len) {
  fortran_serde_u32_t ul = 0u;
  fortran_serde_error_t rc;
  if (!henm || !ival || !sout || !olen) {
    return fs7_ret(FORTRAN_SERDE_ERROR_NULL_POINTER, ierr);
  }
  rc = fortran_serde_enum_to_str(*henm, *ival, sout,
                                 (fortran_serde_u32_t)sout_len, &ul);
  *olen = (fortran_serde_i32_t)ul;
  return fs7_ret(rc, ierr);
}

/**
 * @brief `FS7S2E(HENM, SIN, OVAL, IERR)` — `CHARACTER*(*)` wire string to enum
 * `INTEGER`.
 *
 * @param[in] henm `ENUM_META` handle.
 * @param[in] sin Source `CHARACTER*(*)` wire string.
 * @param[out] oval Receives matched integer enumerator code.
 * @param[out] ierr Status output pointer.
 * @param[in] sin_len Hidden length of `sin`.
 * @return `fortran_serde_error_t` status.
 */
static FORTRAN_SERDE_NO_DISCARD fortran_serde_error_t fs7s2e_impl(
    const fortran_serde_i32_t *henm, const char *sin, fortran_serde_i32_t *oval,
    fortran_serde_i32_t *ierr, fortran_charlen_t sin_len) {
  if (!henm || !sin || !oval) {
    return fs7_ret(FORTRAN_SERDE_ERROR_NULL_POINTER, ierr);
  }
  return fs7_ret(fortran_serde_enum_from_str(
                     *henm, sin, (fortran_serde_u32_t)sin_len, oval),
                 ierr);
}

/**
 * @brief `fserde_f90_enum_vec_to_str(henm, ivals, cnt, sarr, ierr, sarr_len)` —
 * vectorized enum `INTEGER(:)` -> `CHARACTER(LEN=*)(:)`.
 *
 * @param[in] henm `ENUM_META` handle.
 * @param[in] ivals Source `INTEGER*4` array.
 * @param[in] cnt Element count.
 * @param[out] sarr Contiguous `CHARACTER` array.
 * @param[out] ierr Status output pointer.
 * @param[in] sarr_len Hidden element character length.
 * @return `fortran_serde_error_t` status.
 */
static FORTRAN_SERDE_NO_DISCARD fortran_serde_error_t fs90_ev2s_impl(
    const fortran_serde_i32_t *henm, const fortran_serde_i32_t *ivals,
    const fortran_serde_i32_t *cnt, char *sarr, fortran_serde_i32_t *ierr,
    fortran_charlen_t sarr_len) {
  if (!henm || !ivals || !cnt || !sarr) {
    return fs7_ret(FORTRAN_SERDE_ERROR_NULL_POINTER, ierr);
  }
  return fs7_ret(fortran_serde_enum_vec_to_str_arr(
                     *henm, ivals, *cnt, sarr, (fortran_serde_u32_t)sarr_len),
                 ierr);
}

/**
 * @brief `fserde_f90_enum_vec_from_str(henm, sarr, cnt, ovals, ierr, sarr_len)`
 * — vectorized `CHARACTER(LEN=*)(:)` -> enum `INTEGER(:)`.
 *
 * @param[in] henm `ENUM_META` handle.
 * @param[in] sarr Contiguous `CHARACTER` array.
 * @param[in] cnt Element count.
 * @param[out] ovals Destination `INTEGER*4` array.
 * @param[out] ierr Status output pointer.
 * @param[in] sarr_len Hidden element character length.
 * @return `fortran_serde_error_t` status.
 */
static FORTRAN_SERDE_NO_DISCARD fortran_serde_error_t
fs90_es2v_impl(const fortran_serde_i32_t *henm, const char *sarr,
               const fortran_serde_i32_t *cnt, fortran_serde_i32_t *ovals,
               fortran_serde_i32_t *ierr, fortran_charlen_t sarr_len) {
  if (!henm || !sarr || !cnt || !ovals) {
    return fs7_ret(FORTRAN_SERDE_ERROR_NULL_POINTER, ierr);
  }
  return fs7_ret(fortran_serde_enum_vec_from_str_arr(
                     *henm, sarr, (fortran_serde_u32_t)sarr_len, *cnt, ovals),
                 ierr);
}

/**
 * @brief `FS7QOP(IOP, IDB, SQL, IERR)` — `IOP == 1` open DB (`SQL` URL ->
 * `*IDB`), `IOP == 2` close `*IDB`, `IOP == 3` execute raw SQL on `*IDB`.
 *
 * @param[in] iop Operation (`1..3`).
 * @param[in,out] idb 1-based DB slot index.
 * @param[in] sql URL (`1`) or SQL text (`3`).
 * @param[out] ierr Status output pointer.
 * @param[in] sql_len Hidden length of `sql`.
 * @return `fortran_serde_error_t` status.
 */
static FORTRAN_SERDE_NO_DISCARD fortran_serde_error_t fs7qop_impl(
    const fortran_serde_i32_t *iop, fortran_serde_i32_t *idb, const char *sql,
    fortran_serde_i32_t *ierr, fortran_charlen_t sql_len) {
  void *db = NULL;
  fortran_serde_error_t rc;
  if (!iop || !idb || !sql) {
    return fs7_ret(FORTRAN_SERDE_ERROR_NULL_POINTER, ierr);
  }
  if (*iop == 1) {
    rc = fs7_db_open(sql, sql_len, idb);
  } else if (*iop == 2) {
    rc = fs7_db_close(*idb);
  } else if (*iop == 3) {
    rc = fs7_db_get(*idb, &db);
    if (rc == FORTRAN_SERDE_OK) {
      rc = fortran_serde_sql_exec(db, sql, (fortran_serde_u32_t)sql_len);
    }
  } else {
    rc = FORTRAN_SERDE_ERROR_INVALID_ARGUMENT;
  }
  return fs7_ret(rc, ierr);
}

/**
 * @brief `fserde_f90_sql_scalar_fmt(idia, iknd, henm, inul, ival, dval, sin,
 * sout, olen, ierr)` — formats a Fortran scalar into a dialect-escaped SQL
 * literal.
 *
 * @param[in] idia `fortran_serde_sql_dialect_t`.
 * @param[in] iknd `fortran_serde_field_kind_t`.
 * @param[in] henm `ENUM_META` handle (`0` if not enum).
 * @param[in] inul Non-zero for SQL `NULL`.
 * @param[in] ival Integer/bool/enum input.
 * @param[in] dval Double input.
 * @param[in] sin String input (`FKIND_FSTR`).
 * @param[out] sout Destination SQL literal buffer.
 * @param[out] olen Receives SQL literal length.
 * @param[out] ierr Status output pointer.
 * @param[in] sin_len Hidden length of `sin`.
 * @param[in] sout_len Hidden length of `sout`.
 * @return `fortran_serde_error_t` status.
 */
static FORTRAN_SERDE_NO_DISCARD fortran_serde_error_t fs90_qsfmt_impl(
    const fortran_serde_i32_t *idia, const fortran_serde_i32_t *iknd,
    const fortran_serde_i32_t *henm, const fortran_serde_i32_t *inul,
    const fortran_serde_i32_t *ival, const double *dval, const char *sin,
    char *sout, fortran_serde_i32_t *olen, fortran_serde_i32_t *ierr,
    fortran_charlen_t sin_len, fortran_charlen_t sout_len) {
  const void *vptr;
  fortran_serde_u32_t vsz = 4u;
  fortran_serde_u32_t ul = 0u;
  fortran_serde_error_t rc;
  if (!idia || !iknd || !henm || !inul || !ival || !dval || !sin || !sout ||
      !olen) {
    return fs7_ret(FORTRAN_SERDE_ERROR_NULL_POINTER, ierr);
  }
  if (*iknd == (fortran_serde_i32_t)FORTRAN_SERDE_FKIND_F64) {
    vptr = dval;
    vsz = 8u;
  } else if (*iknd == (fortran_serde_i32_t)FORTRAN_SERDE_FKIND_FSTR) {
    vptr = sin;
    vsz = (fortran_serde_u32_t)sin_len;
  } else {
    vptr = ival;
    vsz = 4u;
  }
  rc = fortran_serde_sql_scalar_to_sql(
      (fortran_serde_sql_dialect_t)(*idia), (fortran_serde_field_kind_t)(*iknd),
      vptr, vsz, *henm, 0, *inul, 0, sout, (fortran_serde_u32_t)sout_len, &ul);
  *olen = (fortran_serde_i32_t)ul;
  return fs7_ret(rc, ierr);
}

/**
 * @brief `FS7QSC(IDB, SQL, IKND, HENM, IVAL, DVAL, SOUT, INUL, IERR)` —
 * hydrates a single SQL scalar (`I32`, `F64`, `BOOL`, `FSTR`, `ENUM`) +
 * `*INUL`.
 *
 * @param[in] idb 1-based DB slot index.
 * @param[in] sql SQL `SELECT` query.
 * @param[in] iknd Target `fortran_serde_field_kind_t`.
 * @param[in] henm `ENUM_META` handle when `IKND == FKIND_ENUM`.
 * @param[out] ival Receives integer/bool/enum output.
 * @param[out] dval Receives double output.
 * @param[out] sout Receives string output (`FKIND_FSTR`).
 * @param[out] inul Receives `1` if SQL `NULL`, else `0`.
 * @param[out] ierr Status output pointer.
 * @param[in] sql_len Hidden length of `sql`.
 * @param[in] sout_len Hidden length of `sout`.
 * @return `fortran_serde_error_t` status.
 */
static FORTRAN_SERDE_NO_DISCARD fortran_serde_error_t
fs7qsc_impl(const fortran_serde_i32_t *idb, const char *sql,
            const fortran_serde_i32_t *iknd, const fortran_serde_i32_t *henm,
            fortran_serde_i32_t *ival, double *dval, char *sout,
            fortran_serde_i32_t *inul, fortran_serde_i32_t *ierr,
            fortran_charlen_t sql_len, fortran_charlen_t sout_len) {
  void *db = NULL;
  void *out_ptr;
  fortran_serde_u32_t out_sz = 4u;
  fortran_serde_error_t rc;
  if (!idb || !sql || !iknd || !henm || !ival || !dval || !sout || !inul) {
    return fs7_ret(FORTRAN_SERDE_ERROR_NULL_POINTER, ierr);
  }
  rc = fs7_db_get(*idb, &db);
  if (rc != FORTRAN_SERDE_OK) {
    return fs7_ret(rc, ierr);
  }
  if (*iknd == (fortran_serde_i32_t)FORTRAN_SERDE_FKIND_F64) {
    out_ptr = dval;
    out_sz = 8u;
  } else if (*iknd == (fortran_serde_i32_t)FORTRAN_SERDE_FKIND_FSTR) {
    out_ptr = sout;
    out_sz = (fortran_serde_u32_t)sout_len;
  } else {
    out_ptr = ival;
    out_sz = 4u;
  }
  rc = fortran_serde_sql_query_scalar(db, sql, (fortran_serde_u32_t)sql_len, 0,
                                      1, (fortran_serde_field_kind_t)(*iknd),
                                      out_ptr, out_sz, *henm, inul);
  return fs7_ret(rc, ierr);
}

/**
 * @brief `FS7QVC(IDB, IMOD, SQL, DVEC, LDR, NROW, NCOL, NOUT, IERR)` — 1D
 * vector / 2D column-major matrix SQL persistence (`IMOD == 1`), query
 * hydration (`IMOD == 2`), or `IN (...)` predicate rendering (`IMOD == 3`).
 *
 * @param[in] idb DB slot (`1..2`) or dialect ID (`3`).
 * @param[in] imod `1` insert, `2` query, `3` render `IN (...)` into `SQL`.
 * @param[in,out] sql `INSERT`/`SELECT` SQL (`1..2`), or output buffer (`3`).
 * @param[in,out] dvec `DOUBLE PRECISION` vector/matrix buffer.
 * @param[in] ldr Leading dimension (`>= nrow`).
 * @param[in] nrow Active rows (`1`/`3`) or max rows (`2`).
 * @param[in] ncol Columns (`>= 1`).
 * @param[out] nout Receives hydrated rows (`2`) or SQL length (`3`).
 * @param[out] ierr Status output pointer.
 * @param[in] sql_len Hidden length of `sql`.
 * @return `fortran_serde_error_t` status.
 */
static FORTRAN_SERDE_NO_DISCARD fortran_serde_error_t
fs7qvc_impl(const fortran_serde_i32_t *idb, const fortran_serde_i32_t *imod,
            char *sql, double *dvec, const fortran_serde_i32_t *ldr,
            const fortran_serde_i32_t *nrow, const fortran_serde_i32_t *ncol,
            fortran_serde_i32_t *nout, fortran_serde_i32_t *ierr,
            fortran_charlen_t sql_len) {
  void *db = NULL;
  fortran_serde_u32_t ul = 0u;
  fortran_serde_error_t rc;
  if (!idb || !imod || !sql || !dvec || !ldr || !nrow || !ncol || !nout) {
    return fs7_ret(FORTRAN_SERDE_ERROR_NULL_POINTER, ierr);
  }
  if (*imod == 3) {
    rc = fortran_serde_sql_render_in_list(
        (fortran_serde_sql_dialect_t)(*idb), 0, "v", 1u,
        FORTRAN_SERDE_FKIND_F64, dvec, sizeof(double), *nrow, 0, 0, 0, sql,
        (fortran_serde_u32_t)sql_len, &ul);
    *nout = (fortran_serde_i32_t)ul;
    return fs7_ret(rc, ierr);
  }
  rc = fs7_db_get(*idb, &db);
  if (rc == FORTRAN_SERDE_OK) {
    rc = fortran_serde_sql_matrix_f64(db, (*imod == 1) ? 1 : 0, sql,
                                      (fortran_serde_u32_t)sql_len, dvec, *ldr,
                                      *nrow, *ncol, nout);
  }
  return fs7_ret(rc, ierr);
}

/**
 * @brief `FS7QRC(IDB, IDIA, IOP, HMET, HREC, BASE, SQLO, OLEN, IERR)` —
 * single-record SQL DDL & DML execution (`IOP == 0` exec DDL, `1..4` exec
 * `INSERT`/`UPSERT`/`UPDATE`/`DELETE`) and pure SQL rendering (`IOP == 10`
 * render DDL into `SQLO`, `11..16` render `INSERT`..`SELECT_ALL` into `SQLO`).
 *
 * @param[in] idb 1-based DB slot (ignored for pure rendering `IOP >= 10`).
 * @param[in] idia `fortran_serde_sql_dialect_t` (`0..4`).
 * @param[in] iop Operation code (`0..4` or `10..16`).
 * @param[in] hmet `STRUCT_META` handle.
 * @param[in] hrec `RECORD_BINDING` handle (`0` uses `BASE`).
 * @param[in] base Offset-based record pointer when `*HREC == 0`.
 * @param[out] sqlo Destination `CHARACTER*(*)` SQL buffer.
 * @param[out] olen Receives rendered SQL byte length.
 * @param[out] ierr Status output pointer.
 * @param[in] sqlo_len Hidden length of `sqlo`.
 * @return `fortran_serde_error_t` status.
 */
static FORTRAN_SERDE_NO_DISCARD fortran_serde_error_t
fs7qrc_impl(const fortran_serde_i32_t *idb, const fortran_serde_i32_t *idia,
            const fortran_serde_i32_t *iop, const fortran_serde_i32_t *hmet,
            const fortran_serde_i32_t *hrec, const void *base, char *sqlo,
            fortran_serde_i32_t *olen, fortran_serde_i32_t *ierr,
            fortran_charlen_t sqlo_len) {
  void *db = NULL;
  const void *bptr;
  fortran_serde_u32_t ul = 0u;
  fortran_serde_error_t rc;
  if (!idb || !idia || !iop || !hmet || !hrec || !sqlo || !olen) {
    return fs7_ret(FORTRAN_SERDE_ERROR_NULL_POINTER, ierr);
  }
  bptr = (*hrec > 0) ? NULL : base;
  if (*iop == 10) {
    rc = fortran_serde_sql_struct_to_ddl((fortran_serde_sql_dialect_t)(*idia),
                                         *hmet, sqlo,
                                         (fortran_serde_u32_t)sqlo_len, &ul);
    *olen = (fortran_serde_i32_t)ul;
    return fs7_ret(rc, ierr);
  }
  if (*iop >= 11 && *iop <= 16) {
    rc = fortran_serde_sql_struct_render_dml(
        (fortran_serde_sql_dialect_t)(*idia),
        (fortran_serde_sql_dml_op_t)(*iop - 11), *hmet, bptr, *hrec, 0, sqlo,
        (fortran_serde_u32_t)sqlo_len, &ul);
    *olen = (fortran_serde_i32_t)ul;
    return fs7_ret(rc, ierr);
  }
  rc = fs7_db_get(*idb, &db);
  if (rc != FORTRAN_SERDE_OK) {
    return fs7_ret(rc, ierr);
  }
  if (*iop == 0) {
    char ddl[2048];
    rc = fortran_serde_sql_struct_to_ddl((fortran_serde_sql_dialect_t)(*idia),
                                         *hmet, ddl, sizeof(ddl), &ul);
    if (rc == FORTRAN_SERDE_OK) {
      rc = fortran_serde_sql_exec(db, ddl, ul);
    }
    *olen = (fortran_serde_i32_t)ul;
  } else if (*iop >= 1 && *iop <= 4) {
    rc = fortran_serde_sql_struct_exec_dml(
        db, (fortran_serde_sql_dialect_t)(*idia),
        (fortran_serde_sql_dml_op_t)(*iop - 1), *hmet, bptr, *hrec);
    *olen = 0;
  } else {
    rc = FORTRAN_SERDE_ERROR_INVALID_ARGUMENT;
  }
  return fs7_ret(rc, ierr);
}

/**
 * @brief `FS7QRA(IDB, IDIA, IUPS, HMET, HREC, BASE, ISTR, NROW, IERR)` — bulk
 * transactional `INSERT`/`UPSERT` of SOA (`*HREC > 0`) or AOS (`*HREC == 0`,
 * `BASE`, `*ISTR`) record arrays.
 *
 * @param[in] idb 1-based DB slot.
 * @param[in] idia `fortran_serde_sql_dialect_t`.
 * @param[in] iups Non-zero for dialect `UPSERT`, `0` for `INSERT`.
 * @param[in] hmet `STRUCT_META` handle.
 * @param[in] hrec SOA `RECORD_BINDING` handle (`0` uses `BASE`).
 * @param[in] base AOS struct array base when `*HREC == 0`.
 * @param[in] istr AOS element byte stride when `*HREC == 0`.
 * @param[in] nrow Number of rows to persist.
 * @param[out] ierr Status output pointer.
 * @return `fortran_serde_error_t` status.
 */
static FORTRAN_SERDE_NO_DISCARD fortran_serde_error_t
fs7qra_impl(const fortran_serde_i32_t *idb, const fortran_serde_i32_t *idia,
            const fortran_serde_i32_t *iups, const fortran_serde_i32_t *hmet,
            const fortran_serde_i32_t *hrec, const void *base,
            const fortran_serde_i32_t *istr, const fortran_serde_i32_t *nrow,
            fortran_serde_i32_t *ierr) {
  void *db = NULL;
  const void *bptr;
  fortran_serde_error_t rc;
  if (!idb || !idia || !iups || !hmet || !hrec || !istr || !nrow) {
    return fs7_ret(FORTRAN_SERDE_ERROR_NULL_POINTER, ierr);
  }
  rc = fs7_db_get(*idb, &db);
  if (rc != FORTRAN_SERDE_OK) {
    return fs7_ret(rc, ierr);
  }
  bptr = (*hrec > 0) ? NULL : base;
  rc = fortran_serde_sql_struct_array_exec_bulk(
      db, (fortran_serde_sql_dialect_t)(*idia), *iups, 64, *hmet, bptr,
      (fortran_serde_u32_t)(*istr > 0 ? *istr : 0), *hrec, *nrow);
  return fs7_ret(rc, ierr);
}

/**
 * @brief `FS7QHY(IDB, HMET, HREC, BASE, ISTR, SQL, MAXR, NOUT, IERR)` —
 * hydrates single record (`*MAXR == 0`), count-only scan (`*MAXR == -1` for
 * `Fortran 90` `ALLOCATE`!), or record array (`*MAXR >= 1`, SOA or AOS) from
 * SQL `SELECT`.
 *
 * @param[in] idb 1-based DB slot.
 * @param[in] hmet `STRUCT_META` handle.
 * @param[in] hrec `RECORD_BINDING` handle (`0` uses `BASE`).
 * @param[in,out] base Target struct or AOS array base when `*HREC == 0`.
 * @param[in] istr AOS element byte stride when `*HREC == 0`.
 * @param[in] sql SQL `SELECT` query string.
 * @param[in] maxr `-1` count-only, `0` single row, `>= 1` max array rows.
 * @param[out] nout Receives hydrated or counted row total.
 * @param[out] ierr Status output pointer.
 * @param[in] sql_len Hidden length of `sql`.
 * @return `fortran_serde_error_t` status.
 */
static FORTRAN_SERDE_NO_DISCARD fortran_serde_error_t
fs7qhy_impl(const fortran_serde_i32_t *idb, const fortran_serde_i32_t *hmet,
            const fortran_serde_i32_t *hrec, void *base,
            const fortran_serde_i32_t *istr, const char *sql,
            const fortran_serde_i32_t *maxr, fortran_serde_i32_t *nout,
            fortran_serde_i32_t *ierr, fortran_charlen_t sql_len) {
  void *db = NULL;
  void *bptr;
  fortran_serde_error_t rc;
  if (!idb || !hmet || !hrec || !istr || !sql || !maxr || !nout) {
    return fs7_ret(FORTRAN_SERDE_ERROR_NULL_POINTER, ierr);
  }
  rc = fs7_db_get(*idb, &db);
  if (rc != FORTRAN_SERDE_OK) {
    return fs7_ret(rc, ierr);
  }
  bptr = (*hrec > 0) ? NULL : base;
  if (*maxr == -1) {
    rc = fortran_serde_sql_query_struct_array(db, sql,
                                              (fortran_serde_u32_t)sql_len, 0,
                                              *hmet, NULL, 0u, 0, 0, 0, nout);
  } else if (*maxr == 0) {
    rc = fortran_serde_sql_query_struct(db, sql, (fortran_serde_u32_t)sql_len,
                                        0, *hmet, bptr, *hrec);
    *nout = (rc == FORTRAN_SERDE_OK) ? 1 : 0;
  } else {
    rc = fortran_serde_sql_query_struct_array(
        db, sql, (fortran_serde_u32_t)sql_len, 0, *hmet, bptr,
        (fortran_serde_u32_t)(*istr > 0 ? *istr : 0), *hrec, *maxr, 1, nout);
  }
  return fs7_ret(rc, ierr);
}

/**
 * @brief `FS7FRE(IHND, IERR)` — releases any 31-bit tagged handle.
 *
 * @param[in] ihnd Handle pointer.
 * @param[out] ierr Status output pointer.
 * @return `fortran_serde_error_t` status.
 */
static FORTRAN_SERDE_NO_DISCARD fortran_serde_error_t
fs7fre_impl(const fortran_serde_i32_t *ihnd, fortran_serde_i32_t *ierr) {
  if (!ihnd) {
    return fs7_ret(FORTRAN_SERDE_ERROR_NULL_POINTER, ierr);
  }
  return fs7_ret(fortran_serde_handle_release(*ihnd), ierr);
}

/**
 * @brief `FS7ERR(ICOD, SOUT, OLEN, IERR)` — formats an error code into a
 * `CHARACTER*(*)` buffer.
 *
 * @param[in] icod Error code pointer.
 * @param[out] sout Destination `CHARACTER*(*)` buffer.
 * @param[out] olen Receives formatted message length.
 * @param[out] ierr Status output pointer.
 * @param[in] sout_len Hidden length of `sout`.
 * @return `fortran_serde_error_t` status.
 */
static FORTRAN_SERDE_NO_DISCARD fortran_serde_error_t fs7err_impl(
    const fortran_serde_i32_t *icod, char *sout, fortran_serde_i32_t *olen,
    fortran_serde_i32_t *ierr, fortran_charlen_t sout_len) {
  fortran_serde_u32_t ul = 0u;
  fortran_serde_error_t rc;
  if (!icod || !sout || !olen) {
    return fs7_ret(FORTRAN_SERDE_ERROR_NULL_POINTER, ierr);
  }
  rc = fortran_serde_error_format((fortran_serde_error_t)(*icod), NULL, sout,
                                  (fortran_serde_u32_t)sout_len, &ul);
  *olen = (fortran_serde_i32_t)ul;
  return fs7_ret(rc, ierr);
}

/**
 * @brief Emits `name_`, `name`, and `NAME` linker symbol aliases for Tier-2 and
 * Tier-3 Fortran entry points.
 *
 * @param impl_fn Static implementation function name.
 * @param s_und Trailing-underscore symbol (`name_`).
 * @param s_low Lowercase symbol (`name`).
 * @param s_up Uppercase symbol (`NAME`).
 * @param decl_args Parenthesized parameter declaration list.
 * @param call_args Parenthesized argument forwarding list.
 */
#define FS_EXPORT_F77_3(impl_fn, s_und, s_low, s_up, decl_args, call_args)     \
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

/* --- Tier 2: 6-Character ANSI FORTRAN 77 Exports (`FS7*`) --- */

FS_EXPORT_F77_3(fs7ini_impl, fs7ini_, fs7ini, FS7INI,
                (fortran_serde_i32_t * ierr), (ierr))

FS_EXPORT_F77_3(fs7cln_impl, fs7cln_, fs7cln, FS7CLN,
                (fortran_serde_i32_t * ierr), (ierr))

FS_EXPORT_F77_3(fs7off_impl, fs7off_, fs7off, FS7OFF,
                (const void *base, const void *field, fortran_serde_i32_t *ioff,
                 fortran_serde_i32_t *ierr),
                (base, field, ioff, ierr))

FS_EXPORT_F77_3(fs7jpr_impl, fs7jpr_, fs7jpr, FS7JPR,
                (const fortran_serde_i32_t *imod, const char *jstr,
                 fortran_serde_i32_t *ihnd, fortran_serde_i32_t *ierr,
                 fortran_charlen_t jstr_len),
                (imod, jstr, ihnd, ierr, jstr_len))

FS_EXPORT_F77_3(fs7jsr_impl, fs7jsr_, fs7jsr, FS7JSR,
                (const fortran_serde_i32_t *ihnd,
                 const fortran_serde_i32_t *imod, char *jout,
                 fortran_serde_i32_t *olen, fortran_serde_i32_t *ierr,
                 fortran_charlen_t jout_len),
                (ihnd, imod, jout, olen, ierr, jout_len))

FS_EXPORT_F77_3(fs7jgt_impl, fs7jgt_, fs7jgt, FS7JGT,
                (const fortran_serde_i32_t *ihnd, const char *key,
                 const fortran_serde_i32_t *ityp, fortran_serde_i32_t *ival,
                 double *dval, char *sout, fortran_serde_i32_t *olen,
                 fortran_serde_i32_t *ierr, fortran_charlen_t key_len,
                 fortran_charlen_t sout_len),
                (ihnd, key, ityp, ival, dval, sout, olen, ierr, key_len,
                 sout_len))

FS_EXPORT_F77_3(fs7jst_impl, fs7jst_, fs7jst, FS7JST,
                (fortran_serde_i32_t * ihnd, const char *key,
                 const fortran_serde_i32_t *ityp,
                 const fortran_serde_i32_t *ival, const double *dval,
                 const char *sin, fortran_serde_i32_t *ierr,
                 fortran_charlen_t key_len, fortran_charlen_t sin_len),
                (ihnd, key, ityp, ival, dval, sin, ierr, key_len, sin_len))

FS_EXPORT_F77_3(fs7ptr_impl, fs7ptr_, fs7ptr, FS7PTR,
                (const fortran_serde_i32_t *imod,
                 const fortran_serde_i32_t *ihnd, const char *path,
                 fortran_serde_i32_t *ohnd, fortran_serde_i32_t *ierr,
                 fortran_charlen_t path_len),
                (imod, ihnd, path, ohnd, ierr, path_len))

FS_EXPORT_F77_3(fs7rcr_impl, fs7rcr_, fs7rcr, FS7RCR,
                (const char *name, const fortran_serde_i32_t *isz,
                 const fortran_serde_i32_t *irul, fortran_serde_i32_t *hmet,
                 fortran_serde_i32_t *hrec, fortran_serde_i32_t *ierr,
                 fortran_charlen_t name_len),
                (name, isz, irul, hmet, hrec, ierr, name_len))

FS_EXPORT_F77_3(
    fs7rfd_impl, fs7rfd_, fs7rfd, FS7RFD,
    (const fortran_serde_i32_t *hmet, const fortran_serde_i32_t *hrec,
     const char *fnam, const fortran_serde_i32_t *iknd,
     const fortran_serde_i32_t *ioff, const fortran_serde_i32_t *isz,
     const fortran_serde_i32_t *istr, const fortran_serde_i32_t *iref,
     void *data, fortran_serde_i32_t *ierr, fortran_charlen_t fnam_len),
    (hmet, hrec, fnam, iknd, ioff, isz, istr, iref, data, ierr, fnam_len))

FS_EXPORT_F77_3(
    fs7rch_impl, fs7rch_, fs7rch, FS7RCH,
    (const fortran_serde_i32_t *hmet, const fortran_serde_i32_t *hrec,
     const char *fnam, const fortran_serde_i32_t *ioff,
     const fortran_serde_i32_t *istr, char *chvar, fortran_serde_i32_t *ierr,
     fortran_charlen_t fnam_len, fortran_charlen_t chvar_len),
    (hmet, hrec, fnam, ioff, istr, chvar, ierr, fnam_len, chvar_len))

FS_EXPORT_F77_3(fs7r2j_impl, fs7r2j_, fs7r2j, FS7R2J,
                (const fortran_serde_i32_t *hmet,
                 const fortran_serde_i32_t *hrec, const void *base,
                 const fortran_serde_i32_t *imod, char *jout,
                 fortran_serde_i32_t *olen, fortran_serde_i32_t *ierr,
                 fortran_charlen_t jout_len),
                (hmet, hrec, base, imod, jout, olen, ierr, jout_len))

FS_EXPORT_F77_3(fs7j2r_impl, fs7j2r_, fs7j2r, FS7J2R,
                (const fortran_serde_i32_t *hmet,
                 const fortran_serde_i32_t *hrec, void *base, const char *jstr,
                 fortran_serde_i32_t *ierr, fortran_charlen_t jstr_len),
                (hmet, hrec, base, jstr, ierr, jstr_len))

FS_EXPORT_F77_3(fs7ecr_impl, fs7ecr_, fs7ecr, FS7ECR,
                (const char *enam, const fortran_serde_i32_t *irul,
                 const fortran_serde_i32_t *ici, fortran_serde_i32_t *henm,
                 fortran_serde_i32_t *ierr, fortran_charlen_t enam_len),
                (enam, irul, ici, henm, ierr, enam_len))

FS_EXPORT_F77_3(fs7evr_impl, fs7evr_, fs7evr, FS7EVR,
                (const fortran_serde_i32_t *henm, const char *idnt,
                 const char *wire, const fortran_serde_i32_t *ival,
                 const fortran_serde_i32_t *ioth, fortran_serde_i32_t *ierr,
                 fortran_charlen_t idnt_len, fortran_charlen_t wire_len),
                (henm, idnt, wire, ival, ioth, ierr, idnt_len, wire_len))

FS_EXPORT_F77_3(fs7e2s_impl, fs7e2s_, fs7e2s, FS7E2S,
                (const fortran_serde_i32_t *henm,
                 const fortran_serde_i32_t *ival, char *sout,
                 fortran_serde_i32_t *olen, fortran_serde_i32_t *ierr,
                 fortran_charlen_t sout_len),
                (henm, ival, sout, olen, ierr, sout_len))

FS_EXPORT_F77_3(fs7s2e_impl, fs7s2e_, fs7s2e, FS7S2E,
                (const fortran_serde_i32_t *henm, const char *sin,
                 fortran_serde_i32_t *oval, fortran_serde_i32_t *ierr,
                 fortran_charlen_t sin_len),
                (henm, sin, oval, ierr, sin_len))

FS_EXPORT_F77_3(fs7qop_impl, fs7qop_, fs7qop, FS7QOP,
                (const fortran_serde_i32_t *iop, fortran_serde_i32_t *idb,
                 const char *sql, fortran_serde_i32_t *ierr,
                 fortran_charlen_t sql_len),
                (iop, idb, sql, ierr, sql_len))

FS_EXPORT_F77_3(fs7qsc_impl, fs7qsc_, fs7qsc, FS7QSC,
                (const fortran_serde_i32_t *idb, const char *sql,
                 const fortran_serde_i32_t *iknd,
                 const fortran_serde_i32_t *henm, fortran_serde_i32_t *ival,
                 double *dval, char *sout, fortran_serde_i32_t *inul,
                 fortran_serde_i32_t *ierr, fortran_charlen_t sql_len,
                 fortran_charlen_t sout_len),
                (idb, sql, iknd, henm, ival, dval, sout, inul, ierr, sql_len,
                 sout_len))

FS_EXPORT_F77_3(fs7qvc_impl, fs7qvc_, fs7qvc, FS7QVC,
                (const fortran_serde_i32_t *idb,
                 const fortran_serde_i32_t *imod, char *sql, double *dvec,
                 const fortran_serde_i32_t *ldr,
                 const fortran_serde_i32_t *nrow,
                 const fortran_serde_i32_t *ncol, fortran_serde_i32_t *nout,
                 fortran_serde_i32_t *ierr, fortran_charlen_t sql_len),
                (idb, imod, sql, dvec, ldr, nrow, ncol, nout, ierr, sql_len))

FS_EXPORT_F77_3(fs7qrc_impl, fs7qrc_, fs7qrc, FS7QRC,
                (const fortran_serde_i32_t *idb,
                 const fortran_serde_i32_t *idia,
                 const fortran_serde_i32_t *iop,
                 const fortran_serde_i32_t *hmet,
                 const fortran_serde_i32_t *hrec, const void *base, char *sqlo,
                 fortran_serde_i32_t *olen, fortran_serde_i32_t *ierr,
                 fortran_charlen_t sqlo_len),
                (idb, idia, iop, hmet, hrec, base, sqlo, olen, ierr, sqlo_len))

FS_EXPORT_F77_3(fs7qra_impl, fs7qra_, fs7qra, FS7QRA,
                (const fortran_serde_i32_t *idb,
                 const fortran_serde_i32_t *idia,
                 const fortran_serde_i32_t *iups,
                 const fortran_serde_i32_t *hmet,
                 const fortran_serde_i32_t *hrec, const void *base,
                 const fortran_serde_i32_t *istr,
                 const fortran_serde_i32_t *nrow, fortran_serde_i32_t *ierr),
                (idb, idia, iups, hmet, hrec, base, istr, nrow, ierr))

FS_EXPORT_F77_3(fs7qhy_impl, fs7qhy_, fs7qhy, FS7QHY,
                (const fortran_serde_i32_t *idb,
                 const fortran_serde_i32_t *hmet,
                 const fortran_serde_i32_t *hrec, void *base,
                 const fortran_serde_i32_t *istr, const char *sql,
                 const fortran_serde_i32_t *maxr, fortran_serde_i32_t *nout,
                 fortran_serde_i32_t *ierr, fortran_charlen_t sql_len),
                (idb, hmet, hrec, base, istr, sql, maxr, nout, ierr, sql_len))

FS_EXPORT_F77_3(fs7fre_impl, fs7fre_, fs7fre, FS7FRE,
                (const fortran_serde_i32_t *ihnd, fortran_serde_i32_t *ierr),
                (ihnd, ierr))

FS_EXPORT_F77_3(fs7err_impl, fs7err_, fs7err, FS7ERR,
                (const fortran_serde_i32_t *icod, char *sout,
                 fortran_serde_i32_t *olen, fortran_serde_i32_t *ierr,
                 fortran_charlen_t sout_len),
                (icod, sout, olen, ierr, sout_len))

/* --- Tier 3: 31-Char Fortran 90 & Fortran 95 Exports (`fserde_f90_*`) --- */

FS_EXPORT_F77_3(fs7ini_impl, fserde_f90_init_, fserde_f90_init, FSERDE_F90_INIT,
                (fortran_serde_i32_t * ierr), (ierr))

FS_EXPORT_F77_3(fs7cln_impl, fserde_f90_cleanup_, fserde_f90_cleanup,
                FSERDE_F90_CLEANUP, (fortran_serde_i32_t * ierr), (ierr))

FS_EXPORT_F77_3(fs7fre_impl, fserde_f90_free_, fserde_f90_free, FSERDE_F90_FREE,
                (const fortran_serde_i32_t *ihnd, fortran_serde_i32_t *ierr),
                (ihnd, ierr))

FS_EXPORT_F77_3(fs7err_impl, fserde_f90_error_, fserde_f90_error,
                FSERDE_F90_ERROR,
                (const fortran_serde_i32_t *icod, char *sout,
                 fortran_serde_i32_t *olen, fortran_serde_i32_t *ierr,
                 fortran_charlen_t sout_len),
                (icod, sout, olen, ierr, sout_len))

FS_EXPORT_F77_3(fs7jpr_impl, fserde_f90_json_parse_, fserde_f90_json_parse,
                FSERDE_F90_JSON_PARSE,
                (const fortran_serde_i32_t *imod, const char *jstr,
                 fortran_serde_i32_t *ihnd, fortran_serde_i32_t *ierr,
                 fortran_charlen_t jstr_len),
                (imod, jstr, ihnd, ierr, jstr_len))

FS_EXPORT_F77_3(fs7jsr_impl, fserde_f90_json_ser_, fserde_f90_json_ser,
                FSERDE_F90_JSON_SER,
                (const fortran_serde_i32_t *ihnd,
                 const fortran_serde_i32_t *imod, char *jout,
                 fortran_serde_i32_t *olen, fortran_serde_i32_t *ierr,
                 fortran_charlen_t jout_len),
                (ihnd, imod, jout, olen, ierr, jout_len))

FS_EXPORT_F77_3(
    fs7jgt_impl, fserde_f90_json_get_, fserde_f90_json_get, FSERDE_F90_JSON_GET,
    (const fortran_serde_i32_t *ihnd, const char *key,
     const fortran_serde_i32_t *ityp, fortran_serde_i32_t *ival, double *dval,
     char *sout, fortran_serde_i32_t *olen, fortran_serde_i32_t *ierr,
     fortran_charlen_t key_len, fortran_charlen_t sout_len),
    (ihnd, key, ityp, ival, dval, sout, olen, ierr, key_len, sout_len))

FS_EXPORT_F77_3(fs7jst_impl, fserde_f90_json_set_, fserde_f90_json_set,
                FSERDE_F90_JSON_SET,
                (fortran_serde_i32_t * ihnd, const char *key,
                 const fortran_serde_i32_t *ityp,
                 const fortran_serde_i32_t *ival, const double *dval,
                 const char *sin, fortran_serde_i32_t *ierr,
                 fortran_charlen_t key_len, fortran_charlen_t sin_len),
                (ihnd, key, ityp, ival, dval, sin, ierr, key_len, sin_len))

FS_EXPORT_F77_3(fs7ptr_impl, fserde_f90_json_ptr_, fserde_f90_json_ptr,
                FSERDE_F90_JSON_PTR,
                (const fortran_serde_i32_t *imod,
                 const fortran_serde_i32_t *ihnd, const char *path,
                 fortran_serde_i32_t *ohnd, fortran_serde_i32_t *ierr,
                 fortran_charlen_t path_len),
                (imod, ihnd, path, ohnd, ierr, path_len))

FS_EXPORT_F77_3(fs90_v2j_impl, fserde_f90_vec_to_json_, fserde_f90_vec_to_json,
                FSERDE_F90_VEC_TO_JSON,
                (const double *vec, const fortran_serde_i32_t *cnt,
                 fortran_serde_i32_t *harr, fortran_serde_i32_t *ierr),
                (vec, cnt, harr, ierr))

FS_EXPORT_F77_3(fs90_j2v_impl, fserde_f90_vec_from_json_,
                fserde_f90_vec_from_json, FSERDE_F90_VEC_FROM_JSON,
                (const fortran_serde_i32_t *harr, double *vec,
                 const fortran_serde_i32_t *cap, fortran_serde_i32_t *ocnt,
                 fortran_serde_i32_t *ierr),
                (harr, vec, cap, ocnt, ierr))

FS_EXPORT_F77_3(fs7rcr_impl, fserde_f90_rec_create_, fserde_f90_rec_create,
                FSERDE_F90_REC_CREATE,
                (const char *name, const fortran_serde_i32_t *isz,
                 const fortran_serde_i32_t *irul, fortran_serde_i32_t *hmet,
                 fortran_serde_i32_t *hrec, fortran_serde_i32_t *ierr,
                 fortran_charlen_t name_len),
                (name, isz, irul, hmet, hrec, ierr, name_len))

FS_EXPORT_F77_3(
    fs7rfd_impl, fserde_f90_rec_field_, fserde_f90_rec_field,
    FSERDE_F90_REC_FIELD,
    (const fortran_serde_i32_t *hmet, const fortran_serde_i32_t *hrec,
     const char *fnam, const fortran_serde_i32_t *iknd,
     const fortran_serde_i32_t *ioff, const fortran_serde_i32_t *isz,
     const fortran_serde_i32_t *istr, const fortran_serde_i32_t *iref,
     void *data, fortran_serde_i32_t *ierr, fortran_charlen_t fnam_len),
    (hmet, hrec, fnam, iknd, ioff, isz, istr, iref, data, ierr, fnam_len))

FS_EXPORT_F77_3(
    fs7rfd_impl, fserde_f90_rec_field_d_, fserde_f90_rec_field_d,
    FSERDE_F90_REC_FIELD_D,
    (const fortran_serde_i32_t *hmet, const fortran_serde_i32_t *hrec,
     const char *fnam, const fortran_serde_i32_t *iknd,
     const fortran_serde_i32_t *ioff, const fortran_serde_i32_t *isz,
     const fortran_serde_i32_t *istr, const fortran_serde_i32_t *iref,
     void *data, fortran_serde_i32_t *ierr, fortran_charlen_t fnam_len),
    (hmet, hrec, fnam, iknd, ioff, isz, istr, iref, data, ierr, fnam_len))

FS_EXPORT_F77_3(
    fs7rch_impl, fserde_f90_rec_char_, fserde_f90_rec_char, FSERDE_F90_REC_CHAR,
    (const fortran_serde_i32_t *hmet, const fortran_serde_i32_t *hrec,
     const char *fnam, const fortran_serde_i32_t *ioff,
     const fortran_serde_i32_t *istr, char *chvar, fortran_serde_i32_t *ierr,
     fortran_charlen_t fnam_len, fortran_charlen_t chvar_len),
    (hmet, hrec, fnam, ioff, istr, chvar, ierr, fnam_len, chvar_len))

FS_EXPORT_F77_3(fs7r2j_impl, fserde_f90_rec_to_json_, fserde_f90_rec_to_json,
                FSERDE_F90_REC_TO_JSON,
                (const fortran_serde_i32_t *hmet,
                 const fortran_serde_i32_t *hrec, const void *base,
                 const fortran_serde_i32_t *imod, char *jout,
                 fortran_serde_i32_t *olen, fortran_serde_i32_t *ierr,
                 fortran_charlen_t jout_len),
                (hmet, hrec, base, imod, jout, olen, ierr, jout_len))

FS_EXPORT_F77_3(fs7j2r_impl, fserde_f90_rec_from_json_,
                fserde_f90_rec_from_json, FSERDE_F90_REC_FROM_JSON,
                (const fortran_serde_i32_t *hmet,
                 const fortran_serde_i32_t *hrec, void *base, const char *jstr,
                 fortran_serde_i32_t *ierr, fortran_charlen_t jstr_len),
                (hmet, hrec, base, jstr, ierr, jstr_len))

FS_EXPORT_F77_3(fs90_ra2j_impl, fserde_f90_rec_arr2j_, fserde_f90_rec_arr2j,
                FSERDE_F90_REC_ARR2J,
                (const fortran_serde_i32_t *hmet,
                 const fortran_serde_i32_t *hrec,
                 const fortran_serde_i32_t *cnt, fortran_serde_i32_t *harr,
                 fortran_serde_i32_t *ierr),
                (hmet, hrec, cnt, harr, ierr))

FS_EXPORT_F77_3(fs90_j2ra_impl, fserde_f90_rec_j2arr_, fserde_f90_rec_j2arr,
                FSERDE_F90_REC_J2ARR,
                (const fortran_serde_i32_t *hmet,
                 const fortran_serde_i32_t *harr,
                 const fortran_serde_i32_t *hrec,
                 const fortran_serde_i32_t *max_e, fortran_serde_i32_t *ocnt,
                 fortran_serde_i32_t *ierr),
                (hmet, harr, hrec, max_e, ocnt, ierr))

FS_EXPORT_F77_3(fs7ecr_impl, fserde_f90_enum_create_, fserde_f90_enum_create,
                FSERDE_F90_ENUM_CREATE,
                (const char *enam, const fortran_serde_i32_t *irul,
                 const fortran_serde_i32_t *ici, fortran_serde_i32_t *henm,
                 fortran_serde_i32_t *ierr, fortran_charlen_t enam_len),
                (enam, irul, ici, henm, ierr, enam_len))

FS_EXPORT_F77_3(fs7evr_impl, fserde_f90_enum_var_, fserde_f90_enum_var,
                FSERDE_F90_ENUM_VAR,
                (const fortran_serde_i32_t *henm, const char *idnt,
                 const char *wire, const fortran_serde_i32_t *ival,
                 const fortran_serde_i32_t *ioth, fortran_serde_i32_t *ierr,
                 fortran_charlen_t idnt_len, fortran_charlen_t wire_len),
                (henm, idnt, wire, ival, ioth, ierr, idnt_len, wire_len))

FS_EXPORT_F77_3(fs7e2s_impl, fserde_f90_enum_to_str_, fserde_f90_enum_to_str,
                FSERDE_F90_ENUM_TO_STR,
                (const fortran_serde_i32_t *henm,
                 const fortran_serde_i32_t *ival, char *sout,
                 fortran_serde_i32_t *olen, fortran_serde_i32_t *ierr,
                 fortran_charlen_t sout_len),
                (henm, ival, sout, olen, ierr, sout_len))

FS_EXPORT_F77_3(fs7s2e_impl, fserde_f90_enum_from_str_,
                fserde_f90_enum_from_str, FSERDE_F90_ENUM_FROM_STR,
                (const fortran_serde_i32_t *henm, const char *sin,
                 fortran_serde_i32_t *oval, fortran_serde_i32_t *ierr,
                 fortran_charlen_t sin_len),
                (henm, sin, oval, ierr, sin_len))

FS_EXPORT_F77_3(fs90_ev2s_impl, fserde_f90_enum_vec2s_, fserde_f90_enum_vec2s,
                FSERDE_F90_ENUM_VEC2S,
                (const fortran_serde_i32_t *henm,
                 const fortran_serde_i32_t *ivals,
                 const fortran_serde_i32_t *cnt, char *sarr,
                 fortran_serde_i32_t *ierr, fortran_charlen_t sarr_len),
                (henm, ivals, cnt, sarr, ierr, sarr_len))

FS_EXPORT_F77_3(fs90_es2v_impl, fserde_f90_enum_s2vec_, fserde_f90_enum_s2vec,
                FSERDE_F90_ENUM_S2VEC,
                (const fortran_serde_i32_t *henm, const char *sarr,
                 const fortran_serde_i32_t *cnt, fortran_serde_i32_t *ovals,
                 fortran_serde_i32_t *ierr, fortran_charlen_t sarr_len),
                (henm, sarr, cnt, ovals, ierr, sarr_len))

FS_EXPORT_F77_3(fs7qop_impl, fserde_f90_sql_op_, fserde_f90_sql_op,
                FSERDE_F90_SQL_OP,
                (const fortran_serde_i32_t *iop, fortran_serde_i32_t *idb,
                 const char *sql, fortran_serde_i32_t *ierr,
                 fortran_charlen_t sql_len),
                (iop, idb, sql, ierr, sql_len))

FS_EXPORT_F77_3(
    fs90_qsfmt_impl, fserde_f90_sql_sfmt_, fserde_f90_sql_sfmt,
    FSERDE_F90_SQL_SFMT,
    (const fortran_serde_i32_t *idia, const fortran_serde_i32_t *iknd,
     const fortran_serde_i32_t *henm, const fortran_serde_i32_t *inul,
     const fortran_serde_i32_t *ival, const double *dval, const char *sin,
     char *sout, fortran_serde_i32_t *olen, fortran_serde_i32_t *ierr,
     fortran_charlen_t sin_len, fortran_charlen_t sout_len),
    (idia, iknd, henm, inul, ival, dval, sin, sout, olen, ierr, sin_len,
     sout_len))

FS_EXPORT_F77_3(
    fs7qsc_impl, fserde_f90_sql_qsc_, fserde_f90_sql_qsc, FSERDE_F90_SQL_QSC,
    (const fortran_serde_i32_t *idb, const char *sql,
     const fortran_serde_i32_t *iknd, const fortran_serde_i32_t *henm,
     fortran_serde_i32_t *ival, double *dval, char *sout,
     fortran_serde_i32_t *inul, fortran_serde_i32_t *ierr,
     fortran_charlen_t sql_len, fortran_charlen_t sout_len),
    (idb, sql, iknd, henm, ival, dval, sout, inul, ierr, sql_len, sout_len))

FS_EXPORT_F77_3(fs7qvc_impl, fserde_f90_sql_mat_, fserde_f90_sql_mat,
                FSERDE_F90_SQL_MAT,
                (const fortran_serde_i32_t *idb,
                 const fortran_serde_i32_t *imod, char *sql, double *dvec,
                 const fortran_serde_i32_t *ldr,
                 const fortran_serde_i32_t *nrow,
                 const fortran_serde_i32_t *ncol, fortran_serde_i32_t *nout,
                 fortran_serde_i32_t *ierr, fortran_charlen_t sql_len),
                (idb, imod, sql, dvec, ldr, nrow, ncol, nout, ierr, sql_len))

FS_EXPORT_F77_3(
    fs7qrc_impl, fserde_f90_sql_rec_, fserde_f90_sql_rec, FSERDE_F90_SQL_REC,
    (const fortran_serde_i32_t *idb, const fortran_serde_i32_t *idia,
     const fortran_serde_i32_t *iop, const fortran_serde_i32_t *hmet,
     const fortran_serde_i32_t *hrec, const void *base, char *sqlo,
     fortran_serde_i32_t *olen, fortran_serde_i32_t *ierr,
     fortran_charlen_t sqlo_len),
    (idb, idia, iop, hmet, hrec, base, sqlo, olen, ierr, sqlo_len))

FS_EXPORT_F77_3(
    fs7qra_impl, fserde_f90_sql_bulk_, fserde_f90_sql_bulk, FSERDE_F90_SQL_BULK,
    (const fortran_serde_i32_t *idb, const fortran_serde_i32_t *idia,
     const fortran_serde_i32_t *iups, const fortran_serde_i32_t *hmet,
     const fortran_serde_i32_t *hrec, const void *base,
     const fortran_serde_i32_t *istr, const fortran_serde_i32_t *nrow,
     fortran_serde_i32_t *ierr),
    (idb, idia, iups, hmet, hrec, base, istr, nrow, ierr))

FS_EXPORT_F77_3(fs7qhy_impl, fserde_f90_sql_hyd_, fserde_f90_sql_hyd,
                FSERDE_F90_SQL_HYD,
                (const fortran_serde_i32_t *idb,
                 const fortran_serde_i32_t *hmet,
                 const fortran_serde_i32_t *hrec, void *base,
                 const fortran_serde_i32_t *istr, const char *sql,
                 const fortran_serde_i32_t *maxr, fortran_serde_i32_t *nout,
                 fortran_serde_i32_t *ierr, fortran_charlen_t sql_len),
                (idb, hmet, hrec, base, istr, sql, maxr, nout, ierr, sql_len))

/** @endcond */
