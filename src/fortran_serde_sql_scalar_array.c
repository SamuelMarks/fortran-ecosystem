/**
 * @file fortran_serde_sql_scalar_array.c
 * @brief Pillar 4.2 — Bidirectional 1D Scalar Array & 2D Column-Major Matrix
 * <-> SQL operations (transactional batch vector `INSERT`, single-column
 * `SELECT` hydration, `WHERE col IN (...)` / PostgreSQL `= ANY($1)`, single-col
 * PG-array/JSON/BLOB-hex codecs, and submatrix-aware 2D `A(ld_rows, n_cols)`).
 */

/* clang-format off */
#include "fortran_serde_sql_internal.h"
#include <stdio.h>
#include <string.h>
/* clang-format on */

/**
 * @brief Parses an ASCII hex character into `0..15`.
 *
 * @param[in] c Candidate hex character.
 * @param[out] out_nib Receives decoded nibble (`0..15`).
 * @return `FORTRAN_SERDE_OK` or `FORTRAN_SERDE_ERROR_PARSE`.
 */
static FORTRAN_SERDE_NO_DISCARD fortran_serde_error_t
fs_from_hex(char c, unsigned int *out_nib) {
  if (c >= '0' && c <= '9') {
    *out_nib = (unsigned int)(c - '0');
    return FORTRAN_SERDE_OK;
  }
  if (c >= 'A' && c <= 'F') {
    *out_nib = 10u + (unsigned int)(c - 'A');
    return FORTRAN_SERDE_OK;
  }
  if (c >= 'a' && c <= 'f') {
    *out_nib = 10u + (unsigned int)(c - 'a');
    return FORTRAN_SERDE_OK;
  }
  return FORTRAN_SERDE_ERROR_PARSE;
}

FORTRAN_SERDE_EXPORT FORTRAN_SERDE_NO_DISCARD fortran_serde_error_t
fortran_serde_sql_insert_vec(
    void *db_ptr, const char *table_name, fortran_serde_u32_t tbl_len,
    const char *col_name, fortran_serde_u32_t col_len,
    fortran_serde_field_kind_t kind, const void *vec_ptr,
    fortran_serde_u32_t elem_stride, fortran_serde_i32_t count,
    fortran_serde_i32_t ref_henum, fortran_serde_i32_t enum_as_int,
    const fortran_serde_i32_t *null_flags) {
  c_orm_db_t *db = (c_orm_db_t *)db_ptr;
  char *ctbl = NULL;
  char *ccol = NULL;
  struct fs_sql_buf sb;
  c_orm_query_t *q = NULL;
  fortran_serde_i32_t i;
  fortran_serde_error_t rc;
  fortran_serde_error_t f1;
  fortran_serde_error_t f2;
  fortran_serde_error_t f3;

  if (!db || !db->vtable || (count > 0 && !vec_ptr)) {
    return FORTRAN_SERDE_ERROR_NULL_POINTER;
  }
  if (count < 0 || elem_stride == 0u) {
    return FORTRAN_SERDE_ERROR_INVALID_ARGUMENT;
  }
  if (count == 0) {
    return FORTRAN_SERDE_OK;
  }
  memset(&sb, 0, sizeof(sb));
  rc = fortran_serde_fstr_to_cstr(table_name, tbl_len, &ctbl);
  if (rc == FORTRAN_SERDE_OK) {
    rc = fortran_serde_fstr_to_cstr(col_name, col_len, &ccol);
  }
  if (rc == FORTRAN_SERDE_OK && (ctbl[0] == '\0' || ccol[0] == '\0')) {
    rc = FORTRAN_SERDE_ERROR_INVALID_ARGUMENT;
  }
  if (rc == FORTRAN_SERDE_OK) {
    rc = fs_sb_puts(&sb, "INSERT INTO ");
    rc = fortran_serde_error_keep(
        rc, fs_sb_put_ident(&sb, FORTRAN_SERDE_DIALECT_SQLITE, ctbl));
    rc = fortran_serde_error_keep(rc, fs_sb_puts(&sb, " ("));
    rc = fortran_serde_error_keep(
        rc, fs_sb_put_ident(&sb, FORTRAN_SERDE_DIALECT_SQLITE, ccol));
    rc = fortran_serde_error_keep(rc, fs_sb_puts(&sb, ") VALUES (?)"));
  }
  if (rc == FORTRAN_SERDE_OK) {
    rc = fs_sql_exec_cstr(db, "BEGIN TRANSACTION");
    if (rc == FORTRAN_SERDE_OK) {
      c_orm_error_t orc = db->vtable->prepare(db, sb.data, &q);
      if (orc != C_ORM_OK) {
        rc = fortran_serde_error_from_c_orm((fortran_serde_i32_t)orc);
      }
      for (i = 0; i < count && rc == FORTRAN_SERDE_OK; i++) {
        fortran_serde_i32_t hp = 0;
        int has_row = 0;
        const void *elem_ptr = (const void *)((const char *)vec_ptr +
                                              (size_t)i * (size_t)elem_stride);
        fortran_serde_i32_t is_n = null_flags ? null_flags[i] : 0;

        rc = fortran_serde_sql_params_create(&hp);
        if (rc == FORTRAN_SERDE_OK) {
          rc = fortran_serde_sql_scalar_to_sql(
              FORTRAN_SERDE_DIALECT_SQLITE, kind, elem_ptr, elem_stride,
              ref_henum, enum_as_int, is_n, hp, NULL, 0u, NULL);
          if (rc == FORTRAN_SERDE_OK) {
            rc = fs_sql_bind_all_params(db, q, hp);
          }
          if (rc == FORTRAN_SERDE_OK) {
            orc = db->vtable->step(q, &has_row);
            if (orc != C_ORM_OK) {
              rc = fortran_serde_error_from_c_orm((fortran_serde_i32_t)orc);
            }
          }
          if (rc == FORTRAN_SERDE_OK) {
            orc = db->vtable->reset(q);
            if (orc != C_ORM_OK) {
              rc = fortran_serde_error_from_c_orm((fortran_serde_i32_t)orc);
            }
          }
          f1 = fortran_serde_sql_params_free(hp);
          rc = fortran_serde_error_keep(rc, f1);
        }
      }
      if (q) {
        c_orm_error_t qf = db->vtable->finalize(q);
        rc = fortran_serde_error_keep(
            rc, fortran_serde_error_from_c_orm((fortran_serde_i32_t)qf));
      }
      f1 = fs_sql_exec_cstr(db,
                            (rc == FORTRAN_SERDE_OK) ? "COMMIT" : "ROLLBACK");
      rc = fortran_serde_error_keep(rc, f1);
    }
  }
  f1 = fs_sb_free(&sb);
  f2 = fortran_serde_free(ccol);
  f3 = fortran_serde_free(ctbl);
  return fortran_serde_error_keep(
      rc, fortran_serde_error_keep(f1, fortran_serde_error_keep(f2, f3)));
}

FORTRAN_SERDE_EXPORT FORTRAN_SERDE_NO_DISCARD fortran_serde_error_t
fortran_serde_sql_query_vec(
    void *db_ptr, const char *sql_str, fortran_serde_u32_t sql_len,
    fortran_serde_i32_t hparams, fortran_serde_field_kind_t kind, void *out_vec,
    fortran_serde_u32_t elem_stride, fortran_serde_i32_t cap,
    fortran_serde_i32_t ref_henum, fortran_serde_i32_t *out_nulls,
    fortran_serde_i32_t *out_count) {
  c_orm_db_t *db = (c_orm_db_t *)db_ptr;
  char *csql = NULL;
  c_orm_query_t *q = NULL;
  fortran_serde_i32_t n = 0;
  fortran_serde_error_t rc;
  fortran_serde_error_t f_rc;
  c_orm_error_t orc;

  if (!db || !db->vtable || !out_count || (cap > 0 && !out_vec)) {
    return FORTRAN_SERDE_ERROR_NULL_POINTER;
  }
  if (cap < 0 || elem_stride == 0u) {
    return FORTRAN_SERDE_ERROR_INVALID_ARGUMENT;
  }
  *out_count = 0;
  rc = fortran_serde_fstr_to_cstr(sql_str, sql_len, &csql);
  if (rc != FORTRAN_SERDE_OK) {
    return rc;
  }
  orc = db->vtable->prepare(db, csql, &q);
  f_rc = fortran_serde_free(csql);
  if (orc != C_ORM_OK) {
    return fortran_serde_error_keep(
        fortran_serde_error_from_c_orm((fortran_serde_i32_t)orc), f_rc);
  }
  rc = fs_sql_bind_all_params(db, q, hparams);
  while (rc == FORTRAN_SERDE_OK) {
    int has_row = 0;
    orc = db->vtable->step(q, &has_row);
    if (orc != C_ORM_OK) {
      rc = fortran_serde_error_from_c_orm((fortran_serde_i32_t)orc);
      break;
    }
    if (!has_row) {
      break;
    }
    if (n >= cap) {
      n++;
      rc = FORTRAN_SERDE_ERROR_ROW_COUNT_EXCEEDED;
      break;
    }
    rc = fs_sql_read_col_into_slot(
        db, q, 0, kind, (void *)((char *)out_vec + (size_t)n * elem_stride),
        (size_t)elem_stride, ref_henum, out_nulls != NULL ? 1 : 0,
        out_nulls ? &out_nulls[n] : NULL);
    if (rc == FORTRAN_SERDE_OK) {
      n++;
    }
  }
  *out_count = n;
  orc = db->vtable->finalize(q);
  return fortran_serde_error_keep(
      rc, fortran_serde_error_keep(
              fortran_serde_error_from_c_orm((fortran_serde_i32_t)orc), f_rc));
}

FORTRAN_SERDE_EXPORT FORTRAN_SERDE_NO_DISCARD fortran_serde_error_t
fortran_serde_sql_render_in_list(
    fortran_serde_sql_dialect_t dialect, fortran_serde_i32_t pg_any,
    const char *col_expr, fortran_serde_u32_t col_len,
    fortran_serde_field_kind_t kind, const void *vec_ptr,
    fortran_serde_u32_t elem_stride, fortran_serde_i32_t count,
    fortran_serde_i32_t ref_henum, fortran_serde_i32_t enum_as_int,
    fortran_serde_i32_t hparams, char *out_sql, fortran_serde_u32_t sql_cap,
    fortran_serde_u32_t *out_sql_len) {
  char *ccol = NULL;
  struct fs_sql_buf sb;
  struct fs_sql_params *plist = NULL;
  size_t base_ord = 1u;
  fortran_serde_i32_t i;
  fortran_serde_error_t rc;
  fortran_serde_error_t f1;
  fortran_serde_error_t f2;

  if (!vec_ptr) {
    return FORTRAN_SERDE_ERROR_NULL_POINTER;
  }
  if (count < 1 || elem_stride == 0u || (int)dialect < 0 ||
      (int)dialect > (int)FORTRAN_SERDE_DIALECT_ODBC) {
    return FORTRAN_SERDE_ERROR_INVALID_ARGUMENT;
  }
  if (hparams > 0) {
    rc = fs_get_sql_params(hparams, &plist);
    if (rc != FORTRAN_SERDE_OK) {
      return rc;
    }
    base_ord = plist->count + 1u;
  }
  memset(&sb, 0, sizeof(sb));
  rc = fortran_serde_fstr_to_cstr(col_expr, col_len, &ccol);
  if (rc == FORTRAN_SERDE_OK && ccol[0] == '\0') {
    rc = FORTRAN_SERDE_ERROR_INVALID_ARGUMENT;
  }
  if (rc == FORTRAN_SERDE_OK && dialect == FORTRAN_SERDE_DIALECT_POSTGRES &&
      pg_any != 0) {
    struct fs_sql_buf arr_sb;
    memset(&arr_sb, 0, sizeof(arr_sb));
    rc = fs_sb_put_ident(&sb, dialect, ccol);
    rc = fortran_serde_error_keep(rc, fs_sb_puts(&sb, " = ANY("));
    rc = fortran_serde_error_keep(
        rc, fs_sb_put_placeholder(&sb, dialect, base_ord));
    rc = fortran_serde_error_keep(rc, fs_sb_puts(&sb, ")"));
    if (rc == FORTRAN_SERDE_OK && plist) {
      rc = fs_sb_puts(&arr_sb, "{");
      for (i = 0; i < count && rc == FORTRAN_SERDE_OK; i++) {
        char lit[128];
        fortran_serde_u32_t llen = 0u;
        const void *ep =
            (const void *)((const char *)vec_ptr + (size_t)i * elem_stride);
        if (i > 0) {
          rc = fortran_serde_error_keep(rc, fs_sb_puts(&arr_sb, ","));
        }
        rc = fortran_serde_error_keep(
            rc, fortran_serde_sql_scalar_to_sql(
                    FORTRAN_SERDE_DIALECT_SQLITE, kind, ep, elem_stride,
                    ref_henum, enum_as_int, 0, 0, lit,
                    (fortran_serde_u32_t)(sizeof(lit) - 1u), &llen));
        if (rc == FORTRAN_SERDE_OK) {
          lit[llen] = '\0';
          rc = fs_sb_puts(&arr_sb, lit);
        }
      }
      rc = fortran_serde_error_keep(rc, fs_sb_puts(&arr_sb, "}"));
      if (rc == FORTRAN_SERDE_OK) {
        rc = fs_sql_params_push(plist, FS_SQLP_STR, 0, 0.0, arr_sb.data);
      }
    }
    f1 = fs_sb_free(&arr_sb);
    rc = fortran_serde_error_keep(rc, f1);
  } else if (rc == FORTRAN_SERDE_OK) {
    rc = fs_sb_put_ident(&sb, dialect, ccol);
    rc = fortran_serde_error_keep(rc, fs_sb_puts(&sb, " IN ("));
    for (i = 0; i < count && rc == FORTRAN_SERDE_OK; i++) {
      const void *ep =
          (const void *)((const char *)vec_ptr + (size_t)i * elem_stride);
      if (i > 0) {
        rc = fortran_serde_error_keep(rc, fs_sb_puts(&sb, ", "));
      }
      rc = fortran_serde_error_keep(
          rc, fs_sb_put_placeholder(&sb, dialect, base_ord + (size_t)i));
      if (rc == FORTRAN_SERDE_OK && hparams > 0) {
        rc = fortran_serde_sql_scalar_to_sql(dialect, kind, ep, elem_stride,
                                             ref_henum, enum_as_int, 0, hparams,
                                             NULL, 0u, NULL);
      }
    }
    rc = fortran_serde_error_keep(rc, fs_sb_puts(&sb, ")"));
  }
  if (rc == FORTRAN_SERDE_OK) {
    rc = fortran_serde_cstr_to_fstr(sb.data, out_sql, sql_cap, out_sql_len);
  }
  f1 = fs_sb_free(&sb);
  f2 = fortran_serde_free(ccol);
  return fortran_serde_error_keep(rc, fortran_serde_error_keep(f1, f2));
}

FORTRAN_SERDE_EXPORT FORTRAN_SERDE_NO_DISCARD fortran_serde_error_t
fortran_serde_sql_vec_f64_column_codec(
    fortran_serde_sql_vec_col_mode_t mode, fortran_serde_i32_t to_col,
    double *io_vec, fortran_serde_i32_t count_or_cap,
    fortran_serde_i32_t *out_count, char *io_col_str,
    fortran_serde_u32_t str_cap_or_len, fortran_serde_u32_t *out_str_len) {
  fortran_serde_error_t rc = FORTRAN_SERDE_OK;
  if (count_or_cap < 0) {
    return FORTRAN_SERDE_ERROR_INVALID_ARGUMENT;
  }
  if (count_or_cap > 0 && !io_vec) {
    return FORTRAN_SERDE_ERROR_NULL_POINTER;
  }
  if (to_col) {
    if (mode == FORTRAN_SERDE_VEC_COL_JSON) {
      fortran_serde_i32_t ha = 0;
      fortran_serde_error_t rel_rc;
      rc = fortran_serde_json_from_vec_f64(io_vec, count_or_cap, &ha);
      if (rc != FORTRAN_SERDE_OK) {
        return rc;
      }
      rc = fortran_serde_json_serialize(ha, 0, io_col_str, str_cap_or_len,
                                        out_str_len);
      rel_rc = fortran_serde_json_free(ha);
      return fortran_serde_error_keep(rc, rel_rc);
    }
    if (mode == FORTRAN_SERDE_VEC_COL_PG_ARRAY) {
      struct fs_sql_buf sb;
      fortran_serde_i32_t i;
      fortran_serde_error_t f_rc;
      memset(&sb, 0, sizeof(sb));
      rc = fs_sb_puts(&sb, "{");
      for (i = 0; i < count_or_cap; i++) {
        char nb[64];
        if (i > 0) {
          rc = fortran_serde_error_keep(rc, fs_sb_puts(&sb, ","));
        }
        c89stringutils_snprintf(nb, sizeof(nb), "%.15g", io_vec[i]);
        rc = fortran_serde_error_keep(rc, fs_sb_puts(&sb, nb));
      }
      rc = fortran_serde_error_keep(rc, fs_sb_puts(&sb, "}"));
      if (rc == FORTRAN_SERDE_OK) {
        rc = fortran_serde_cstr_to_fstr(sb.data, io_col_str, str_cap_or_len,
                                        out_str_len);
      }
      f_rc = fs_sb_free(&sb);
      return fortran_serde_error_keep(rc, f_rc);
    }
    if (mode == FORTRAN_SERDE_VEC_COL_BLOB_HEX) {
      static const char hex_tbl[] = "0123456789ABCDEF";
      size_t nbytes = (size_t)count_or_cap * sizeof(double);
      void *hraw = NULL;
      char *hbuf = NULL;
      const unsigned char *bytes = (const unsigned char *)io_vec;
      size_t b;
      fortran_serde_error_t f_rc;
      rc = fortran_serde_malloc(nbytes * 2u + 1u, &hraw);
      if (rc != FORTRAN_SERDE_OK) {
        return rc;
      }
      hbuf = (char *)hraw;
      for (b = 0u; b < nbytes; b++) {
        hbuf[b * 2u] = hex_tbl[(bytes[b] >> 4) & 0xFu];
        hbuf[b * 2u + 1u] = hex_tbl[bytes[b] & 0xFu];
      }
      hbuf[nbytes * 2u] = '\0';
      rc = fortran_serde_cstr_to_fstr(hbuf, io_col_str, str_cap_or_len,
                                      out_str_len);
      f_rc = fortran_serde_free(hbuf);
      return fortran_serde_error_keep(rc, f_rc);
    }
    return FORTRAN_SERDE_ERROR_INVALID_ARGUMENT;
  }
  if (!out_count) {
    return FORTRAN_SERDE_ERROR_NULL_POINTER;
  }
  if (mode == FORTRAN_SERDE_VEC_COL_JSON) {
    fortran_serde_i32_t ha = 0;
    fortran_serde_error_t rel_rc;
    rc = fortran_serde_json_parse_str(io_col_str, str_cap_or_len, &ha);
    if (rc != FORTRAN_SERDE_OK) {
      return rc;
    }
    rc = fortran_serde_json_to_vec_f64(ha, io_vec, count_or_cap, out_count);
    rel_rc = fortran_serde_json_free(ha);
    return fortran_serde_error_keep(rc, rel_rc);
  }
  if (mode == FORTRAN_SERDE_VEC_COL_PG_ARRAY) {
    char *cs = NULL;
    size_t slen;
    fortran_serde_i32_t ha = 0;
    fortran_serde_error_t f_rc;
    rc = fortran_serde_fstr_to_cstr(io_col_str, str_cap_or_len, &cs);
    if (rc != FORTRAN_SERDE_OK) {
      return rc;
    }
    slen = strlen(cs);
    if (slen < 2u || cs[0] != '{' || cs[slen - 1u] != '}') {
      f_rc = fortran_serde_free(cs);
      return fortran_serde_error_keep(FORTRAN_SERDE_ERROR_PARSE, f_rc);
    }
    cs[0] = '[';
    cs[slen - 1u] = ']';
    rc = fortran_serde_json_parse_str(cs, (fortran_serde_u32_t)slen, &ha);
    f_rc = fortran_serde_free(cs);
    if (rc != FORTRAN_SERDE_OK) {
      return fortran_serde_error_keep(rc, f_rc);
    }
    rc = fortran_serde_json_to_vec_f64(ha, io_vec, count_or_cap, out_count);
    return fortran_serde_error_keep(
        rc, fortran_serde_error_keep(fortran_serde_json_free(ha), f_rc));
  }
  if (mode == FORTRAN_SERDE_VEC_COL_BLOB_HEX) {
    char *cs = NULL;
    size_t slen;
    size_t nelems;
    size_t b;
    unsigned char *dst = (unsigned char *)io_vec;
    fortran_serde_error_t f_rc;
    rc = fortran_serde_fstr_to_cstr(io_col_str, str_cap_or_len, &cs);
    if (rc != FORTRAN_SERDE_OK) {
      return rc;
    }
    slen = strlen(cs);
    if ((slen % (sizeof(double) * 2u)) != 0u) {
      f_rc = fortran_serde_free(cs);
      return fortran_serde_error_keep(FORTRAN_SERDE_ERROR_PARSE, f_rc);
    }
    nelems = slen / (sizeof(double) * 2u);
    *out_count = (fortran_serde_i32_t)nelems;
    if (nelems > (size_t)count_or_cap) {
      f_rc = fortran_serde_free(cs);
      return fortran_serde_error_keep(FORTRAN_SERDE_ERROR_BUFFER_TOO_SMALL,
                                      f_rc);
    }
    for (b = 0u; b < nelems * sizeof(double); b++) {
      unsigned int hi = 0u;
      unsigned int lo = 0u;
      if (fs_from_hex(cs[b * 2u], &hi) != FORTRAN_SERDE_OK ||
          fs_from_hex(cs[b * 2u + 1u], &lo) != FORTRAN_SERDE_OK) {
        f_rc = fortran_serde_free(cs);
        return fortran_serde_error_keep(FORTRAN_SERDE_ERROR_PARSE, f_rc);
      }
      dst[b] = (unsigned char)((hi << 4) | lo);
    }
    return fortran_serde_free(cs);
  }
  return FORTRAN_SERDE_ERROR_INVALID_ARGUMENT;
}

FORTRAN_SERDE_EXPORT FORTRAN_SERDE_NO_DISCARD fortran_serde_error_t
fortran_serde_sql_matrix_f64(void *db_ptr, fortran_serde_i32_t is_insert,
                             const char *sql_str, fortran_serde_u32_t sql_len,
                             double *io_mat, fortran_serde_i32_t ld_rows,
                             fortran_serde_i32_t n_rows_or_max,
                             fortran_serde_i32_t n_cols,
                             fortran_serde_i32_t *out_rows) {
  c_orm_db_t *db = (c_orm_db_t *)db_ptr;
  char *csql = NULL;
  c_orm_query_t *q = NULL;
  fortran_serde_error_t rc;
  fortran_serde_error_t f_rc;
  c_orm_error_t orc;

  if (!db || !db->vtable || (n_rows_or_max > 0 && !io_mat)) {
    return FORTRAN_SERDE_ERROR_NULL_POINTER;
  }
  if (n_rows_or_max < 0 || n_cols < 1 || ld_rows < n_rows_or_max) {
    return FORTRAN_SERDE_ERROR_INVALID_ARGUMENT;
  }
  rc = fortran_serde_fstr_to_cstr(sql_str, sql_len, &csql);
  if (rc != FORTRAN_SERDE_OK) {
    return rc;
  }
  if (is_insert) {
    fortran_serde_i32_t r;
    fortran_serde_i32_t c;
    if (n_rows_or_max == 0) {
      return fortran_serde_free(csql);
    }
    rc = fs_sql_exec_cstr(db, "BEGIN TRANSACTION");
    if (rc == FORTRAN_SERDE_OK) {
      orc = db->vtable->prepare(db, csql, &q);
      if (orc != C_ORM_OK) {
        rc = fortran_serde_error_from_c_orm((fortran_serde_i32_t)orc);
      }
      for (r = 0; r < n_rows_or_max && rc == FORTRAN_SERDE_OK; r++) {
        int has_row = 0;
        for (c = 0; c < n_cols; c++) {
          double v = io_mat[(size_t)c * (size_t)ld_rows + (size_t)r];
          orc = db->vtable->bind_double(q, (int)(c + 1), v);
          if (orc != C_ORM_OK) {
            rc = fortran_serde_error_from_c_orm((fortran_serde_i32_t)orc);
            break;
          }
        }
        if (rc == FORTRAN_SERDE_OK) {
          orc = db->vtable->step(q, &has_row);
          if (orc == C_ORM_OK) {
            orc = db->vtable->reset(q);
          }
          if (orc != C_ORM_OK) {
            rc = fortran_serde_error_from_c_orm((fortran_serde_i32_t)orc);
          }
        }
      }
      if (q) {
        c_orm_error_t qf = db->vtable->finalize(q);
        rc = fortran_serde_error_keep(
            rc, fortran_serde_error_from_c_orm((fortran_serde_i32_t)qf));
      }
      f_rc = fs_sql_exec_cstr(db,
                              (rc == FORTRAN_SERDE_OK) ? "COMMIT" : "ROLLBACK");
      rc = fortran_serde_error_keep(rc, f_rc);
    }
    f_rc = fortran_serde_free(csql);
    return fortran_serde_error_keep(rc, f_rc);
  }
  {
    fortran_serde_i32_t row_cnt = 0;
    orc = db->vtable->prepare(db, csql, &q);
    f_rc = fortran_serde_free(csql);
    if (orc != C_ORM_OK) {
      return fortran_serde_error_keep(
          fortran_serde_error_from_c_orm((fortran_serde_i32_t)orc), f_rc);
    }
    while (rc == FORTRAN_SERDE_OK) {
      int has_row = 0;
      int qcols = 0;
      fortran_serde_i32_t c;
      orc = db->vtable->step(q, &has_row);
      if (orc != C_ORM_OK) {
        rc = fortran_serde_error_from_c_orm((fortran_serde_i32_t)orc);
        break;
      }
      if (!has_row) {
        break;
      }
      if (db->vtable->get_column_count(q, &qcols) == C_ORM_OK &&
          qcols < (int)n_cols) {
        rc = FORTRAN_SERDE_ERROR_COLUMN_MISMATCH;
        break;
      }
      if (row_cnt >= n_rows_or_max) {
        row_cnt++;
        rc = FORTRAN_SERDE_ERROR_ROW_COUNT_EXCEEDED;
        break;
      }
      for (c = 0; c < n_cols; c++) {
        rc = fs_sql_read_col_into_slot(
            db, q, (int)c, FORTRAN_SERDE_FKIND_F64,
            &io_mat[(size_t)c * (size_t)ld_rows + (size_t)row_cnt],
            sizeof(double), 0, 0, NULL);
        if (rc != FORTRAN_SERDE_OK) {
          break;
        }
      }
      if (rc == FORTRAN_SERDE_OK) {
        row_cnt++;
      }
    }
    if (out_rows) {
      *out_rows = row_cnt;
    }
    orc = db->vtable->finalize(q);
    return fortran_serde_error_keep(
        rc,
        fortran_serde_error_keep(
            fortran_serde_error_from_c_orm((fortran_serde_i32_t)orc), f_rc));
  }
}
