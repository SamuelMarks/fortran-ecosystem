/**
 * @file fortran_serde_sql_struct_array.c
 * @brief Pillar 4.4 — Array of Struct / Class / Record <-> SQL: chunked
 * multi-row bulk `INSERT` / dialect `UPSERT` and multi-row `SELECT` /
 * `RETURNING` hydration for AOS `TYPE, BIND(C)` arrays, SOA column bindings,
 * count-only `ALLOCATABLE` pre-scans, and `abstract_struct_array` collections.
 */

/* clang-format off */
#include "fortran_serde_sql_internal.h"
#include "c_orm_memory.h"
#include <string.h>
/* clang-format on */

/**
 * @brief Binds a single `cdd_c_abstract_struct_t` row's fields in `smeta` order
 * onto `plist`.
 *
 * @param[in] smeta Struct metadata.
 * @param[in] arow Source `cdd_c_abstract_struct_t` row.
 * @param[in,out] plist Optional parameter list (`NULL` = no-op).
 * @return `FORTRAN_SERDE_OK` or error code.
 */
static FORTRAN_SERDE_NO_DISCARD fortran_serde_error_t fs_bind_abstract_row(
    const struct fs_struct_meta *smeta, const cdd_c_abstract_struct_t *arow,
    struct fs_sql_params *plist) {
  size_t i;
  fortran_serde_error_t rc = FORTRAN_SERDE_OK;
  if (!plist) {
    return FORTRAN_SERDE_OK;
  }
  for (i = 0u; i < smeta->n_fields && rc == FORTRAN_SERDE_OK; i++) {
    const struct fs_field_meta *f = &smeta->fields[i];
    cdd_c_variant_t *v = NULL;
    if (f->skip_ser) {
      continue;
    }
    if (cdd_c_abstract_get(arow, f->ser_wire, &v) != C_ORM_OK &&
        cdd_c_abstract_get(arow, f->name, &v) != C_ORM_OK) {
      rc = fs_sql_params_push(plist, FS_SQLP_NULL, 0, 0.0, NULL);
    } else if (v->type == CDD_C_VARIANT_TYPE_NULL) {
      rc = fs_sql_params_push(plist, FS_SQLP_NULL, 0, 0.0, NULL);
    } else if (v->type == CDD_C_VARIANT_TYPE_INT) {
      rc = fs_sql_params_push(plist, FS_SQLP_I64,
                              (fortran_serde_i64_t)v->value.i_val, 0.0, NULL);
    } else if (v->type == CDD_C_VARIANT_TYPE_FLOAT) {
      rc = fs_sql_params_push(plist, FS_SQLP_F64, 0, v->value.f_val, NULL);
    } else if (v->type == CDD_C_VARIANT_TYPE_STRING) {
      rc = fs_sql_params_push(plist, FS_SQLP_STR, 0, 0.0,
                              v->value.s_val ? v->value.s_val : "");
    } else {
      rc = fs_sql_params_push(plist, FS_SQLP_NULL, 0, 0.0, NULL);
    }
  }
  return rc;
}

FORTRAN_SERDE_EXPORT FORTRAN_SERDE_NO_DISCARD fortran_serde_error_t
fortran_serde_sql_struct_array_render_bulk(
    fortran_serde_sql_dialect_t dialect, fortran_serde_i32_t is_upsert,
    fortran_serde_i32_t hmeta, const void *aos_base,
    fortran_serde_u32_t elem_stride, fortran_serde_i32_t hrec_soa,
    fortran_serde_i32_t start_row0, fortran_serde_i32_t row_count,
    fortran_serde_i32_t hparams, char *out_sql, fortran_serde_u32_t sql_cap,
    fortran_serde_u32_t *out_sql_len) {
  struct fs_struct_meta *smeta = NULL;
  struct fs_record_binding *rec = NULL;
  const cdd_c_abstract_struct_array_t *ab_arr = NULL;
  struct fs_sql_params *plist = NULL;
  size_t base_ord = 1u;
  size_t stride;
  size_t pk_idx;
  size_t i;
  size_t emitted = 0u;
  size_t ord_n = 0u;
  fortran_serde_i32_t r;
  struct fs_sql_buf sb;
  fortran_serde_error_t rc;
  fortran_serde_error_t f_rc;

  if ((int)dialect < 0 || (int)dialect > (int)FORTRAN_SERDE_DIALECT_ODBC ||
      start_row0 < 0 || row_count < 1) {
    return FORTRAN_SERDE_ERROR_INVALID_ARGUMENT;
  }
  rc = fs_get_struct_meta(hmeta, &smeta);
  if (rc != FORTRAN_SERDE_OK) {
    return rc;
  }
  if (smeta->n_fields == 0u) {
    return FORTRAN_SERDE_ERROR_INVALID_ARGUMENT;
  }
  if (hparams > 0) {
    rc = fs_get_sql_params(hparams, &plist);
    if (rc != FORTRAN_SERDE_OK) {
      return rc;
    }
    base_ord = plist->count + 1u;
  }
  stride = (elem_stride > 0u) ? (size_t)elem_stride : smeta->byte_size;
  if (hrec_soa > 0) {
    void *raw = NULL;
    rc = fortran_serde_handle_resolve(hrec_soa,
                                      FORTRAN_SERDE_HTAG_RECORD_BINDING, &raw);
    if (rc == FORTRAN_SERDE_OK) {
      rec = (struct fs_record_binding *)raw;
    } else if (rc == FORTRAN_SERDE_ERROR_BAD_HANDLE_TAG) {
      rc = fortran_serde_handle_resolve(
          hrec_soa, FORTRAN_SERDE_HTAG_ABSTRACT_ARRAY, &raw);
      if (rc == FORTRAN_SERDE_OK) {
        ab_arr = (const cdd_c_abstract_struct_array_t *)raw;
        if ((size_t)(start_row0 + row_count) > ab_arr->count) {
          return FORTRAN_SERDE_ERROR_OUT_OF_RANGE;
        }
      }
    }
    if (rc != FORTRAN_SERDE_OK) {
      return rc;
    }
  } else if (!aos_base || stride == 0u) {
    return FORTRAN_SERDE_ERROR_NULL_POINTER;
  }

  pk_idx = 0u;
  f_rc = fs_sql_find_pk_idx(smeta, &pk_idx);
  memset(&sb, 0, sizeof(sb));

  if (is_upsert && dialect == FORTRAN_SERDE_DIALECT_DB2) {
    size_t upd_n = 0u;
    rc = fs_sb_puts(&sb, "MERGE INTO ");
    rc = fortran_serde_error_keep(rc,
                                  fs_sb_put_ident(&sb, dialect, smeta->name));
    rc = fortran_serde_error_keep(rc, fs_sb_puts(&sb, " AS t USING (VALUES "));
    for (r = 0; r < row_count && rc == FORTRAN_SERDE_OK; r++) {
      size_t row_idx = (size_t)(start_row0 + r);
      const void *elem_ptr =
          (rec || ab_arr)
              ? NULL
              : (const void *)((const char *)aos_base + row_idx * stride);
      size_t col_n = 0u;
      if (r > 0) {
        rc = fortran_serde_error_keep(rc, fs_sb_puts(&sb, ", "));
      }
      rc = fortran_serde_error_keep(rc, fs_sb_puts(&sb, "("));
      for (i = 0u; i < smeta->n_fields && rc == FORTRAN_SERDE_OK; i++) {
        if (smeta->fields[i].skip_ser) {
          continue;
        }
        if (col_n++ > 0u) {
          rc = fortran_serde_error_keep(rc, fs_sb_puts(&sb, ", "));
        }
        rc = fortran_serde_error_keep(
            rc, fs_sb_put_placeholder(&sb, dialect, base_ord + ord_n++));
        if (!ab_arr) {
          rc = fortran_serde_error_keep(
              rc, fs_sql_bind_struct_field(dialect, smeta, i, elem_ptr, rec,
                                           row_idx, hparams));
        }
      }
      if (rc == FORTRAN_SERDE_OK && ab_arr) {
        rc = fs_bind_abstract_row(smeta, &ab_arr->items[row_idx], plist);
      }
      rc = fortran_serde_error_keep(rc, fs_sb_puts(&sb, ")"));
    }
    rc = fortran_serde_error_keep(rc, fs_sb_puts(&sb, ") AS s ("));
    for (i = 0u; i < smeta->n_fields; i++) {
      if (smeta->fields[i].skip_ser) {
        continue;
      }
      if (emitted++ > 0u) {
        rc = fortran_serde_error_keep(rc, fs_sb_puts(&sb, ", "));
      }
      rc = fortran_serde_error_keep(
          rc, fs_sb_put_ident(&sb, dialect, smeta->fields[i].ser_wire));
    }
    rc = fortran_serde_error_keep(rc, fs_sb_puts(&sb, ") ON t."));
    rc = fortran_serde_error_keep(
        rc, fs_sb_put_ident(&sb, dialect, smeta->fields[pk_idx].ser_wire));
    rc = fortran_serde_error_keep(rc, fs_sb_puts(&sb, " = s."));
    rc = fortran_serde_error_keep(
        rc, fs_sb_put_ident(&sb, dialect, smeta->fields[pk_idx].ser_wire));
    rc = fortran_serde_error_keep(
        rc, fs_sb_puts(&sb, " WHEN MATCHED THEN UPDATE SET "));
    for (i = 0u; i < smeta->n_fields; i++) {
      if (smeta->fields[i].skip_ser || i == pk_idx) {
        continue;
      }
      if (upd_n++ > 0u) {
        rc = fortran_serde_error_keep(rc, fs_sb_puts(&sb, ", "));
      }
      rc = fortran_serde_error_keep(rc, fs_sb_puts(&sb, "t."));
      rc = fortran_serde_error_keep(
          rc, fs_sb_put_ident(&sb, dialect, smeta->fields[i].ser_wire));
      rc = fortran_serde_error_keep(rc, fs_sb_puts(&sb, " = s."));
      rc = fortran_serde_error_keep(
          rc, fs_sb_put_ident(&sb, dialect, smeta->fields[i].ser_wire));
    }
    rc = fortran_serde_error_keep(
        rc, fs_sb_puts(&sb, " WHEN NOT MATCHED THEN INSERT ("));
    emitted = 0u;
    for (i = 0u; i < smeta->n_fields; i++) {
      if (smeta->fields[i].skip_ser) {
        continue;
      }
      if (emitted++ > 0u) {
        rc = fortran_serde_error_keep(rc, fs_sb_puts(&sb, ", "));
      }
      rc = fortran_serde_error_keep(
          rc, fs_sb_put_ident(&sb, dialect, smeta->fields[i].ser_wire));
    }
    rc = fortran_serde_error_keep(rc, fs_sb_puts(&sb, ") VALUES ("));
    emitted = 0u;
    for (i = 0u; i < smeta->n_fields; i++) {
      if (smeta->fields[i].skip_ser) {
        continue;
      }
      if (emitted++ > 0u) {
        rc = fortran_serde_error_keep(rc, fs_sb_puts(&sb, ", "));
      }
      rc = fortran_serde_error_keep(rc, fs_sb_puts(&sb, "s."));
      rc = fortran_serde_error_keep(
          rc, fs_sb_put_ident(&sb, dialect, smeta->fields[i].ser_wire));
    }
    rc = fortran_serde_error_keep(rc, fs_sb_puts(&sb, ")"));
  } else {
    rc = fs_sb_puts(&sb, "INSERT INTO ");
    rc = fortran_serde_error_keep(rc,
                                  fs_sb_put_ident(&sb, dialect, smeta->name));
    rc = fortran_serde_error_keep(rc, fs_sb_puts(&sb, " ("));
    for (i = 0u; i < smeta->n_fields; i++) {
      if (smeta->fields[i].skip_ser) {
        continue;
      }
      if (emitted++ > 0u) {
        rc = fortran_serde_error_keep(rc, fs_sb_puts(&sb, ", "));
      }
      rc = fortran_serde_error_keep(
          rc, fs_sb_put_ident(&sb, dialect, smeta->fields[i].ser_wire));
    }
    rc = fortran_serde_error_keep(rc, fs_sb_puts(&sb, ") VALUES "));
    for (r = 0; r < row_count && rc == FORTRAN_SERDE_OK; r++) {
      size_t row_idx = (size_t)(start_row0 + r);
      const void *elem_ptr =
          (rec || ab_arr)
              ? NULL
              : (const void *)((const char *)aos_base + row_idx * stride);
      size_t col_n = 0u;
      if (r > 0) {
        rc = fortran_serde_error_keep(rc, fs_sb_puts(&sb, ", "));
      }
      rc = fortran_serde_error_keep(rc, fs_sb_puts(&sb, "("));
      for (i = 0u; i < smeta->n_fields && rc == FORTRAN_SERDE_OK; i++) {
        if (smeta->fields[i].skip_ser) {
          continue;
        }
        if (col_n++ > 0u) {
          rc = fortran_serde_error_keep(rc, fs_sb_puts(&sb, ", "));
        }
        rc = fortran_serde_error_keep(
            rc, fs_sb_put_placeholder(&sb, dialect, base_ord + ord_n++));
        if (!ab_arr) {
          rc = fortran_serde_error_keep(
              rc, fs_sql_bind_struct_field(dialect, smeta, i, elem_ptr, rec,
                                           row_idx, hparams));
        }
      }
      if (rc == FORTRAN_SERDE_OK && ab_arr) {
        rc = fs_bind_abstract_row(smeta, &ab_arr->items[row_idx], plist);
      }
      rc = fortran_serde_error_keep(rc, fs_sb_puts(&sb, ")"));
    }
    if (is_upsert) {
      size_t upd_n = 0u;
      if (dialect == FORTRAN_SERDE_DIALECT_MYSQL) {
        rc = fortran_serde_error_keep(
            rc, fs_sb_puts(&sb, " ON DUPLICATE KEY UPDATE "));
        for (i = 0u; i < smeta->n_fields; i++) {
          if (smeta->fields[i].skip_ser || i == pk_idx) {
            continue;
          }
          if (upd_n++ > 0u) {
            rc = fortran_serde_error_keep(rc, fs_sb_puts(&sb, ", "));
          }
          rc = fortran_serde_error_keep(
              rc, fs_sb_put_ident(&sb, dialect, smeta->fields[i].ser_wire));
          rc = fortran_serde_error_keep(rc, fs_sb_puts(&sb, " = VALUES("));
          rc = fortran_serde_error_keep(
              rc, fs_sb_put_ident(&sb, dialect, smeta->fields[i].ser_wire));
          rc = fortran_serde_error_keep(rc, fs_sb_puts(&sb, ")"));
        }
      } else {
        rc = fortran_serde_error_keep(rc, fs_sb_puts(&sb, " ON CONFLICT ("));
        rc = fortran_serde_error_keep(
            rc, fs_sb_put_ident(&sb, dialect, smeta->fields[pk_idx].ser_wire));
        rc = fortran_serde_error_keep(rc, fs_sb_puts(&sb, ") DO UPDATE SET "));
        for (i = 0u; i < smeta->n_fields; i++) {
          if (smeta->fields[i].skip_ser || i == pk_idx) {
            continue;
          }
          if (upd_n++ > 0u) {
            rc = fortran_serde_error_keep(rc, fs_sb_puts(&sb, ", "));
          }
          rc = fortran_serde_error_keep(
              rc, fs_sb_put_ident(&sb, dialect, smeta->fields[i].ser_wire));
          rc = fortran_serde_error_keep(rc, fs_sb_puts(&sb, " = EXCLUDED."));
          rc = fortran_serde_error_keep(
              rc, fs_sb_put_ident(&sb, dialect, smeta->fields[i].ser_wire));
        }
      }
    }
  }

  if (rc == FORTRAN_SERDE_OK && out_sql && sql_cap > 0u) {
    rc = fortran_serde_cstr_to_fstr(sb.data, out_sql, sql_cap, out_sql_len);
  } else if (rc == FORTRAN_SERDE_OK && out_sql_len) {
    *out_sql_len = (fortran_serde_u32_t)sb.len;
  }
  f_rc = fortran_serde_error_keep(f_rc, fs_sb_free(&sb));
  return fortran_serde_error_keep(rc, f_rc);
}

FORTRAN_SERDE_EXPORT FORTRAN_SERDE_NO_DISCARD fortran_serde_error_t
fortran_serde_sql_struct_array_exec_bulk(
    void *db_ptr, fortran_serde_sql_dialect_t dialect,
    fortran_serde_i32_t is_upsert, fortran_serde_i32_t chunk_size,
    fortran_serde_i32_t hmeta, const void *aos_base,
    fortran_serde_u32_t elem_stride, fortran_serde_i32_t hrec_soa,
    fortran_serde_i32_t count) {
  c_orm_db_t *db = (c_orm_db_t *)db_ptr;
  fortran_serde_i32_t csz = (chunk_size <= 0) ? 100 : chunk_size;
  fortran_serde_i32_t off = 0;
  fortran_serde_error_t rc;
  fortran_serde_error_t tx_rc;

  if (!db || !db->vtable) {
    return FORTRAN_SERDE_ERROR_NULL_POINTER;
  }
  if (count < 0) {
    return FORTRAN_SERDE_ERROR_INVALID_ARGUMENT;
  }
  if (count == 0) {
    return FORTRAN_SERDE_OK;
  }
  rc = fs_sql_exec_cstr(db, "BEGIN TRANSACTION");
  if (rc != FORTRAN_SERDE_OK) {
    return rc;
  }
  while (off < count) {
    fortran_serde_i32_t n = (count - off > csz) ? csz : (count - off);
    fortran_serde_i32_t hp = 0;
    fortran_serde_u32_t slen = 0u;
    void *sraw = NULL;
    char *sbuf = NULL;
    c_orm_query_t *q = NULL;
    int has_row = 0;
    fortran_serde_error_t f1;
    fortran_serde_error_t f2;

    rc = fortran_serde_sql_params_create(&hp);
    if (rc == FORTRAN_SERDE_OK) {
      rc = fortran_serde_sql_struct_array_render_bulk(
          dialect, is_upsert, hmeta, aos_base, elem_stride, hrec_soa, off, n, 0,
          NULL, 0u, &slen);
      if (rc == FORTRAN_SERDE_OK) {
        rc = fortran_serde_malloc((size_t)slen + 16u, &sraw);
      }
      if (rc == FORTRAN_SERDE_OK) {
        c_orm_error_t orc;
        sbuf = (char *)sraw;
        rc = fortran_serde_sql_struct_array_render_bulk(
            dialect, is_upsert, hmeta, aos_base, elem_stride, hrec_soa, off, n,
            hp, sbuf, slen + 8u, &slen);
        if (rc == FORTRAN_SERDE_OK) {
          sbuf[slen] = '\0';
          orc = db->vtable->prepare(db, sbuf, &q);
          if (orc != C_ORM_OK) {
            rc = fortran_serde_error_from_c_orm((fortran_serde_i32_t)orc);
          } else {
            rc = fs_sql_bind_all_params(db, q, hp);
            if (rc == FORTRAN_SERDE_OK) {
              orc = db->vtable->step(q, &has_row);
              if (orc != C_ORM_OK) {
                rc = fortran_serde_error_from_c_orm((fortran_serde_i32_t)orc);
              }
            }
            orc = db->vtable->finalize(q);
            rc = fortran_serde_error_keep(
                rc, fortran_serde_error_from_c_orm((fortran_serde_i32_t)orc));
          }
        }
      }
      f1 = fortran_serde_free(sbuf);
      f2 = fortran_serde_sql_params_free(hp);
      rc = fortran_serde_error_keep(rc, fortran_serde_error_keep(f1, f2));
    }
    if (rc != FORTRAN_SERDE_OK) {
      break;
    }
    off += n;
  }
  tx_rc =
      fs_sql_exec_cstr(db, (rc == FORTRAN_SERDE_OK) ? "COMMIT" : "ROLLBACK");
  return fortran_serde_error_keep(rc, tx_rc);
}

FORTRAN_SERDE_EXPORT FORTRAN_SERDE_NO_DISCARD fortran_serde_error_t
fortran_serde_sql_query_struct_array(
    void *db_ptr, const char *sql_str, fortran_serde_u32_t sql_len,
    fortran_serde_i32_t hparams, fortran_serde_i32_t hmeta, void *out_aos_base,
    fortran_serde_u32_t elem_stride, fortran_serde_i32_t hrec_soa,
    fortran_serde_i32_t max_elems, fortran_serde_i32_t strict_cap,
    fortran_serde_i32_t *out_count) {
  c_orm_db_t *db = (c_orm_db_t *)db_ptr;
  struct fs_struct_meta *smeta = NULL;
  struct fs_record_binding *rec = NULL;
  cdd_c_abstract_struct_array_t *ab_arr = NULL;
  int count_only = 0;
  size_t stride = 0u;
  char *csql = NULL;
  c_orm_query_t *q = NULL;
  fortran_serde_i32_t n = 0;
  fortran_serde_error_t rc = FORTRAN_SERDE_OK;
  fortran_serde_error_t f_rc;
  c_orm_error_t orc;

  if (!db || !db->vtable || !out_count) {
    return FORTRAN_SERDE_ERROR_NULL_POINTER;
  }
  *out_count = 0;
  if (max_elems < 0) {
    return FORTRAN_SERDE_ERROR_INVALID_ARGUMENT;
  }
  if (!out_aos_base && hrec_soa == 0 && max_elems == 0 && strict_cap == 0) {
    count_only = 1;
  } else if (hrec_soa > 0) {
    void *raw = NULL;
    rc = fortran_serde_handle_resolve(hrec_soa,
                                      FORTRAN_SERDE_HTAG_RECORD_BINDING, &raw);
    if (rc == FORTRAN_SERDE_OK) {
      rec = (struct fs_record_binding *)raw;
      rc = fs_get_struct_meta(hmeta, &smeta);
    } else if (rc == FORTRAN_SERDE_ERROR_BAD_HANDLE_TAG) {
      rc = fortran_serde_handle_resolve(
          hrec_soa, FORTRAN_SERDE_HTAG_ABSTRACT_ARRAY, &raw);
      ab_arr = (cdd_c_abstract_struct_array_t *)raw;
    }
    if (rc != FORTRAN_SERDE_OK) {
      return rc;
    }
  } else {
    rc = fs_get_struct_meta(hmeta, &smeta);
    if (rc != FORTRAN_SERDE_OK) {
      return rc;
    }
    stride = (elem_stride > 0u) ? (size_t)elem_stride : smeta->byte_size;
    if (max_elems > 0 && (!out_aos_base || stride == 0u)) {
      return FORTRAN_SERDE_ERROR_NULL_POINTER;
    }
  }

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
    if (count_only) {
      n++;
      continue;
    }
    if (!ab_arr && n >= max_elems) {
      if (strict_cap) {
        n++;
        rc = FORTRAN_SERDE_ERROR_ROW_COUNT_EXCEEDED;
      }
      break;
    }
    if (ab_arr) {
      cdd_c_abstract_struct_t arow;
      int ncols = 0;
      int c;
      if (max_elems > 0 && n >= max_elems) {
        if (strict_cap) {
          n++;
          rc = FORTRAN_SERDE_ERROR_ROW_COUNT_EXCEEDED;
        }
        break;
      }
      rc = fortran_serde_error_from_c_orm(
          (fortran_serde_i32_t)cdd_c_abstract_struct_init(&arow));
      if (db->vtable->get_column_count(q, &ncols) == C_ORM_OK) {
        for (c = 0; c < ncols && rc == FORTRAN_SERDE_OK; c++) {
          const char *cname = NULL;
          int is_n = 0;
          const char *sv = NULL;
          cdd_c_variant_t var;
          memset(&var, 0, sizeof(var));
          if (db->vtable->get_column_name(q, c, &cname) != C_ORM_OK || !cname) {
            continue;
          }
          if (db->vtable->is_null(q, c, &is_n) == C_ORM_OK && is_n) {
            var.type = CDD_C_VARIANT_TYPE_NULL;
          } else if (db->vtable->get_string(q, c, &sv) == C_ORM_OK && sv) {
            var.type = CDD_C_VARIANT_TYPE_STRING;
            var.value.s_val = NULL;
            rc = fortran_serde_strdup(sv, &var.value.s_val);
          }
          if (rc == FORTRAN_SERDE_OK) {
            orc = cdd_c_abstract_set(&arow, cname, &var);
            if (orc != C_ORM_OK) {
              rc = fortran_serde_error_from_c_orm((fortran_serde_i32_t)orc);
            }
          }
          rc =
              fortran_serde_error_keep(rc, fortran_serde_free(var.value.s_val));
        }
      }
      if (rc == FORTRAN_SERDE_OK) {
        orc = cdd_c_abstract_struct_array_append(ab_arr, &arow);
        if (orc != C_ORM_OK) {
          c_orm_error_t af = cdd_c_abstract_struct_free(&arow);
          rc = fortran_serde_error_keep(
              fortran_serde_error_from_c_orm((fortran_serde_i32_t)orc),
              fortran_serde_error_from_c_orm((fortran_serde_i32_t)af));
        } else {
          n++;
        }
      } else {
        c_orm_error_t af = cdd_c_abstract_struct_free(&arow);
        rc = fortran_serde_error_keep(
            rc, fortran_serde_error_from_c_orm((fortran_serde_i32_t)af));
      }
    } else {
      void *elem_ptr =
          rec ? NULL : (void *)((char *)out_aos_base + (size_t)n * stride);
      rc = fs_sql_hydrate_row_to_struct(db, q, smeta, elem_ptr, rec, (size_t)n);
      if (rc == FORTRAN_SERDE_OK) {
        n++;
      }
    }
  }
  *out_count = n;
  orc = db->vtable->finalize(q);
  return fortran_serde_error_keep(
      rc, fortran_serde_error_keep(
              fortran_serde_error_from_c_orm((fortran_serde_i32_t)orc), f_rc));
}
