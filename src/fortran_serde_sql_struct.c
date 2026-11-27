/**
 * @file fortran_serde_sql_struct.c
 * @brief Pillar 4.3 — Struct / Class / Record <-> SQL DDL (`CREATE TABLE`
 * generation across 5 dialects + `sql_table_t` reverse AST parsing) and
 * parameterized dialect DML / single-row query hydration.
 */

/* clang-format off */
#include "fortran_serde_sql_internal.h"
#include "c_orm_memory.h"
#include <stdio.h>
#include <string.h>
/* clang-format on */

/**
 * @brief Appends dialect SQL column type for field `f` onto `sb`.
 *
 * @param[in,out] sb Growable SQL buffer.
 * @param[in] dialect Target SQL dialect.
 * @param[in] f Field descriptor.
 * @return `FORTRAN_SERDE_OK` or `FORTRAN_SERDE_ERROR_MEMORY`.
 */
static FORTRAN_SERDE_NO_DISCARD fortran_serde_error_t
fs_sb_put_col_type(struct fs_sql_buf *sb, fortran_serde_sql_dialect_t dialect,
                   const struct fs_field_meta *f) {
  char tbuf[64];
  switch (f->kind) {
  case FORTRAN_SERDE_FKIND_I8:
  case FORTRAN_SERDE_FKIND_I16:
    return fs_sb_puts(sb, "SMALLINT");
  case FORTRAN_SERDE_FKIND_I32:
    return fs_sb_puts(sb, "INTEGER");
  case FORTRAN_SERDE_FKIND_I64:
    return fs_sb_puts(sb, (dialect == FORTRAN_SERDE_DIALECT_SQLITE) ? "INTEGER"
                                                                    : "BIGINT");
  case FORTRAN_SERDE_FKIND_I128:
    return fs_sb_puts(sb, (dialect == FORTRAN_SERDE_DIALECT_DB2)
                              ? "DECFLOAT(34)"
                              : "DECIMAL(38, 0)");
  case FORTRAN_SERDE_FKIND_F32:
    return fs_sb_puts(sb, "REAL");
  case FORTRAN_SERDE_FKIND_F64:
    return fs_sb_puts(sb, (dialect == FORTRAN_SERDE_DIALECT_MYSQL)
                              ? "DOUBLE"
                              : "DOUBLE PRECISION");
  case FORTRAN_SERDE_FKIND_BOOL:
    return fs_sb_puts(sb, (dialect == FORTRAN_SERDE_DIALECT_POSTGRES)
                              ? "BOOLEAN"
                              : ((dialect == FORTRAN_SERDE_DIALECT_MYSQL)
                                     ? "TINYINT(1)"
                                     : "SMALLINT"));
  case FORTRAN_SERDE_FKIND_FSTR:
  case FORTRAN_SERDE_FKIND_CSTR:
  case FORTRAN_SERDE_FKIND_A1:
  case FORTRAN_SERDE_FKIND_A4: {
    size_t w = (f->kind == FORTRAN_SERDE_FKIND_A1 && f->fixed_count > 0)
                   ? (size_t)f->fixed_count
                   : f->byte_size;
    if (w == 0u || dialect == FORTRAN_SERDE_DIALECT_SQLITE) {
      return fs_sb_puts(sb, "TEXT");
    }
    c89stringutils_snprintf(tbuf, sizeof(tbuf), "VARCHAR(%lu)",
                            (unsigned long)w);
    return fs_sb_puts(sb, tbuf);
  }
  case FORTRAN_SERDE_FKIND_DECIMAL:
    return fs_sb_puts(sb, (dialect == FORTRAN_SERDE_DIALECT_DB2)
                              ? "DECIMAL(31, 6)"
                              : "DECIMAL(38, 6)");
  case FORTRAN_SERDE_FKIND_ENUM:
    return fs_sb_puts(sb, f->enum_as_int
                              ? "INTEGER"
                              : ((dialect == FORTRAN_SERDE_DIALECT_SQLITE)
                                     ? "TEXT"
                                     : "VARCHAR(64)"));
  default:
    return fs_sb_puts(sb, (dialect == FORTRAN_SERDE_DIALECT_POSTGRES) ? "JSONB"
                                                                      : "TEXT");
  }
}

FORTRAN_SERDE_EXPORT FORTRAN_SERDE_NO_DISCARD fortran_serde_error_t
fortran_serde_sql_struct_to_ddl(fortran_serde_sql_dialect_t dialect,
                                fortran_serde_i32_t hmeta, char *out_ddl,
                                fortran_serde_u32_t ddl_cap,
                                fortran_serde_u32_t *out_len) {
  struct fs_struct_meta *smeta = NULL;
  struct fs_sql_buf sb;
  size_t i;
  size_t emitted = 0u;
  fortran_serde_error_t rc;
  fortran_serde_error_t f_rc;

  if ((int)dialect < 0 || (int)dialect > (int)FORTRAN_SERDE_DIALECT_ODBC) {
    return FORTRAN_SERDE_ERROR_INVALID_ARGUMENT;
  }
  rc = fs_get_struct_meta(hmeta, &smeta);
  if (rc != FORTRAN_SERDE_OK) {
    return rc;
  }
  if (smeta->n_fields == 0u) {
    return FORTRAN_SERDE_ERROR_INVALID_ARGUMENT;
  }
  memset(&sb, 0, sizeof(sb));
  rc = fs_sb_puts(&sb, "CREATE TABLE ");
  rc = fortran_serde_error_keep(rc, fs_sb_put_ident(&sb, dialect, smeta->name));
  rc = fortran_serde_error_keep(rc, fs_sb_puts(&sb, " ("));
  for (i = 0u; i < smeta->n_fields; i++) {
    const struct fs_field_meta *f = &smeta->fields[i];
    if (f->skip_ser && f->skip_de) {
      continue;
    }
    if (emitted > 0u) {
      rc = fortran_serde_error_keep(rc, fs_sb_puts(&sb, ", "));
    }
    emitted++;
    rc = fortran_serde_error_keep(rc,
                                  fs_sb_put_ident(&sb, dialect, f->ser_wire));
    rc = fortran_serde_error_keep(rc, fs_sb_puts(&sb, " "));
    rc = fortran_serde_error_keep(rc, fs_sb_put_col_type(&sb, dialect, f));
    if (f->is_pk) {
      rc = fortran_serde_error_keep(rc, fs_sb_puts(&sb, " PRIMARY KEY"));
    }
    if (!f->is_nullable && !f->is_pk) {
      rc = fortran_serde_error_keep(rc, fs_sb_puts(&sb, " NOT NULL"));
    }
    if (f->is_unique && !f->is_pk) {
      rc = fortran_serde_error_keep(rc, fs_sb_puts(&sb, " UNIQUE"));
    }
    if (f->default_json) {
      JSON_Value *dj = NULL;
      rc = fortran_serde_error_keep(rc, fs_sb_puts(&sb, " DEFAULT "));
      if (cdd_json_parse_string(f->default_json, &dj) == CDD_C_SUCCESS) {
        if (dj->type == JSONString) {
          rc = fortran_serde_error_keep(rc,
                                        fs_sb_put_sql_str(&sb, dj->string_val));
        } else if (dj->type == JSONBoolean) {
          rc = fortran_serde_error_keep(
              rc, fs_sb_puts(&sb, (dialect == FORTRAN_SERDE_DIALECT_POSTGRES)
                                      ? (dj->boolean_val ? "TRUE" : "FALSE")
                                      : (dj->boolean_val ? "1" : "0")));
        } else {
          rc = fortran_serde_error_keep(rc, fs_sb_puts(&sb, f->default_json));
        }
        rc = fortran_serde_error_keep(rc, fs_json_val_dtor(dj));
      } else {
        rc = fortran_serde_error_keep(rc, fs_sb_puts(&sb, f->default_json));
      }
    }
    if (f->kind == FORTRAN_SERDE_FKIND_ENUM && f->ref_handle > 0) {
      fortran_serde_i32_t vcnt = 0;
      if (fortran_serde_enum_variant_info(f->ref_handle, 0, &vcnt, NULL, NULL,
                                          NULL, NULL) == FORTRAN_SERDE_OK &&
          vcnt > 0) {
        fortran_serde_i32_t v;
        int chk_n = 0;
        rc = fortran_serde_error_keep(rc, fs_sb_puts(&sb, " CHECK ("));
        rc = fortran_serde_error_keep(
            rc, fs_sb_put_ident(&sb, dialect, f->ser_wire));
        rc = fortran_serde_error_keep(rc, fs_sb_puts(&sb, " IN ("));
        for (v = 1; v <= vcnt; v++) {
          fortran_serde_i32_t iv = 0;
          fortran_serde_i32_t sk = 0;
          const char *wp = NULL;
          rc = fortran_serde_error_keep(
              rc, fortran_serde_enum_variant_info(f->ref_handle, v, NULL, &iv,
                                                  &wp, NULL, &sk));
          if (!sk) {
            if (chk_n > 0) {
              rc = fortran_serde_error_keep(rc, fs_sb_puts(&sb, ", "));
            }
            if (f->enum_as_int) {
              char ib[32];
              c89stringutils_snprintf(ib, sizeof(ib), "%ld", (long)iv);
              rc = fortran_serde_error_keep(rc, fs_sb_puts(&sb, ib));
            } else {
              rc = fortran_serde_error_keep(rc, fs_sb_put_sql_str(&sb, wp));
            }
            chk_n++;
          }
        }
        rc = fortran_serde_error_keep(rc, fs_sb_puts(&sb, "))"));
      }
    }
    if (f->fk_table && f->fk_col) {
      rc = fortran_serde_error_keep(rc, fs_sb_puts(&sb, " REFERENCES "));
      rc = fortran_serde_error_keep(rc,
                                    fs_sb_put_ident(&sb, dialect, f->fk_table));
      rc = fortran_serde_error_keep(rc, fs_sb_puts(&sb, "("));
      rc = fortran_serde_error_keep(rc,
                                    fs_sb_put_ident(&sb, dialect, f->fk_col));
      rc = fortran_serde_error_keep(rc, fs_sb_puts(&sb, ")"));
    }
  }
  rc = fortran_serde_error_keep(rc, fs_sb_puts(&sb, ")"));
  if (rc == FORTRAN_SERDE_OK) {
    rc = fortran_serde_cstr_to_fstr(sb.data, out_ddl, ddl_cap, out_len);
  }
  f_rc = fs_sb_free(&sb);
  return fortran_serde_error_keep(rc, f_rc);
}

FORTRAN_SERDE_EXPORT FORTRAN_SERDE_NO_DISCARD fortran_serde_error_t
fortran_serde_sql_ddl_to_struct(const char *ddl_str,
                                fortran_serde_u32_t ddl_len,
                                fortran_serde_i32_t *out_hmeta) {
  char *cddl = NULL;
  struct sql_token_list_t *toks = NULL;
  struct sql_table_t *tbl = NULL;
  struct sql_parse_error_t perr;
  fortran_serde_i32_t hm = 0;
  size_t c;
  c_orm_error_t orc;
  c_orm_error_t tf_rc;
  fortran_serde_error_t rc;
  fortran_serde_error_t f_rc;

  if (!out_hmeta) {
    return FORTRAN_SERDE_ERROR_NULL_POINTER;
  }
  *out_hmeta = 0;
  rc = fortran_serde_fstr_to_cstr(ddl_str, ddl_len, &cddl);
  if (rc != FORTRAN_SERDE_OK) {
    return rc;
  }
  memset(&perr, 0, sizeof(perr));
  orc = sql_lex(az_span_create_from_str(cddl), &toks);
  if (orc == C_ORM_OK) {
    orc = sql_parse_table(toks, &tbl, &perr);
  }
  tf_rc = sql_token_list_free(toks);
  f_rc = fortran_serde_free(cddl);
  if (orc != C_ORM_OK) {
    fortran_serde_error_t mapped = (orc == C_ORM_ERROR_MEMORY)
                                       ? FORTRAN_SERDE_ERROR_MEMORY
                                       : FORTRAN_SERDE_ERROR_PARSE;
    return fortran_serde_error_keep(
        mapped,
        fortran_serde_error_keep(
            fortran_serde_error_from_c_orm((fortran_serde_i32_t)tf_rc), f_rc));
  }
  rc = fortran_serde_struct_create(tbl->name,
                                   (fortran_serde_u32_t)strlen(tbl->name), 0u,
                                   FORTRAN_SERDE_CASE_NONE, 0, &hm);
  for (c = 0u; c < tbl->n_columns && rc == FORTRAN_SERDE_OK; c++) {
    const struct sql_column_t *col = &tbl->columns[c];
    fortran_serde_field_kind_t fk = FORTRAN_SERDE_FKIND_FSTR;
    fortran_serde_u32_t bsz = 64u;
    int is_pk = 0;
    int is_uniq = 0;
    int not_null = 0;
    const char *def_v = NULL;
    const char *fk_tbl = NULL;
    const char *fk_col = NULL;
    fortran_serde_i32_t fidx = 0;
    size_t k;

    switch (col->type) {
    case SQL_TYPE_SMALLINT:
      fk = FORTRAN_SERDE_FKIND_I16;
      bsz = 2u;
      break;
    case SQL_TYPE_INT:
      fk = FORTRAN_SERDE_FKIND_I32;
      bsz = 4u;
      break;
    case SQL_TYPE_BIGINT:
      fk = FORTRAN_SERDE_FKIND_I64;
      bsz = 8u;
      break;
    case SQL_TYPE_FLOAT:
      fk = FORTRAN_SERDE_FKIND_F32;
      bsz = 4u;
      break;
    case SQL_TYPE_DOUBLE:
      fk = FORTRAN_SERDE_FKIND_F64;
      bsz = 8u;
      break;
    case SQL_TYPE_BOOLEAN:
      fk = FORTRAN_SERDE_FKIND_BOOL;
      bsz = 4u;
      break;
    case SQL_TYPE_DECIMAL:
    case SQL_TYPE_NUMERIC:
    case SQL_TYPE_DECFLOAT:
      fk = FORTRAN_SERDE_FKIND_DECIMAL;
      bsz = (fortran_serde_u32_t)sizeof(fortran_serde_decimal_t);
      break;
    default:
      fk = FORTRAN_SERDE_FKIND_FSTR;
      bsz = (col->length > 0) ? (fortran_serde_u32_t)col->length : 64u;
      break;
    }
    for (k = 0u; k < col->n_constraints; k++) {
      const struct sql_constraint_t *cs = &col->constraints[k];
      if (cs->type == SQL_CONSTRAINT_PRIMARY_KEY) {
        is_pk = 1;
        not_null = 1;
      } else if (cs->type == SQL_CONSTRAINT_UNIQUE) {
        is_uniq = 1;
      } else if (cs->type == SQL_CONSTRAINT_NOT_NULL) {
        not_null = 1;
      } else if (cs->type == SQL_CONSTRAINT_DEFAULT) {
        def_v = cs->default_value;
      } else {
        fk_tbl = cs->reference_table;
        fk_col = cs->reference_column;
      }
    }
    rc = fortran_serde_struct_add_field(hm, col->name,
                                        (fortran_serde_u32_t)strlen(col->name),
                                        fk, 0u, bsz, not_null ? 1 : 0, &fidx);
    if (rc == FORTRAN_SERDE_OK) {
      rc = fortran_serde_struct_field_set_serde(
          hm, fidx, NULL, 0u, NULL, 0u, 0, 0, FORTRAN_SERDE_SKIP_IF_NONE, 0,
          not_null ? 0 : 1, -1, def_v,
          def_v ? (fortran_serde_u32_t)strlen(def_v) : 0u);
    }
    if (rc == FORTRAN_SERDE_OK && (is_pk || is_uniq || fk_tbl)) {
      rc = fortran_serde_struct_field_set_sql(
          hm, fidx, is_pk, is_uniq, fk_tbl,
          fk_tbl ? (fortran_serde_u32_t)strlen(fk_tbl) : 0u, fk_col,
          fk_col ? (fortran_serde_u32_t)strlen(fk_col) : 0u);
    }
  }
  {
    c_orm_error_t t1 = sql_table_free(tbl);
    c_orm_error_t t2 = c_orm_free(tbl);
    rc = fortran_serde_error_keep(
        rc, fortran_serde_error_keep(
                fortran_serde_error_from_c_orm((fortran_serde_i32_t)t1),
                fortran_serde_error_from_c_orm((fortran_serde_i32_t)t2)));
  }
  if (rc != FORTRAN_SERDE_OK && hm > 0) {
    fortran_serde_error_t rel = fortran_serde_struct_free(hm);
    return fortran_serde_error_keep(rc, fortran_serde_error_keep(rel, f_rc));
  }
  *out_hmeta = hm;
  return fortran_serde_error_keep(
      rc,
      fortran_serde_error_keep(
          fortran_serde_error_from_c_orm((fortran_serde_i32_t)tf_rc), f_rc));
}

FORTRAN_SERDE_NO_DISCARD fortran_serde_error_t fs_sql_bind_struct_field(
    fortran_serde_sql_dialect_t dialect, const struct fs_struct_meta *smeta,
    size_t field_idx0, const void *base_ptr,
    const struct fs_record_binding *rec, size_t row_idx,
    fortran_serde_i32_t hparams) {
  const struct fs_field_meta *f = &smeta->fields[field_idx0];
  void *dptr = NULL;
  size_t cap = 0u;
  fortran_serde_i32_t *null_ptr = NULL;
  fortran_serde_i32_t *cnt_ptr = NULL;
  fortran_serde_i32_t is_n = 0;
  fortran_serde_error_t rc;

  rc = fs_resolve_field_ptrs(smeta, field_idx0, base_ptr, rec, row_idx, &dptr,
                             &cap, &null_ptr, &cnt_ptr);
  if (rc != FORTRAN_SERDE_OK) {
    return rc;
  }
  is_n = (null_ptr && *null_ptr != 0) ? 1 : 0;
  if (is_n && !f->is_nullable) {
    return FORTRAN_SERDE_ERROR_VALIDATION_FAILED;
  }
  if (!is_n) {
    rc = fs_validate_single_field(smeta, field_idx0, base_ptr, rec, row_idx);
    if (rc != FORTRAN_SERDE_OK) {
      return rc;
    }
  }
  if (hparams <= 0) {
    return FORTRAN_SERDE_OK;
  }
  if (!is_n && (f->kind == FORTRAN_SERDE_FKIND_STRUCT ||
                f->kind == FORTRAN_SERDE_FKIND_VEC_I32 ||
                f->kind == FORTRAN_SERDE_FKIND_VEC_F64)) {
    struct fs_sql_params *plist = NULL;
    JSON_Value *jv = NULL;
    char *jstr = NULL;
    fortran_serde_error_t d_rc;
    rc = fs_get_sql_params(hparams, &plist);
    if (rc != FORTRAN_SERDE_OK) {
      return rc;
    }
    if (f->kind == FORTRAN_SERDE_FKIND_STRUCT) {
      struct fs_struct_meta *cm = NULL;
      rc = fs_get_struct_meta(f->ref_handle, &cm);
      if (rec) {
        struct fs_record_binding *cr = NULL;
        rc = fortran_serde_error_keep(
            rc, fs_get_record_binding(*(const fortran_serde_i32_t *)dptr, &cr));
        rc = fortran_serde_error_keep(
            rc, fs_struct_row_to_jval(cm, NULL, cr, 0u, &jv));
      } else {
        rc = fortran_serde_error_keep(
            rc, fs_struct_row_to_jval(cm, dptr, NULL, 0u, &jv));
      }
    } else {
      size_t n = cnt_ptr ? (size_t)(*cnt_ptr > 0 ? *cnt_ptr : 0) : cap;
      size_t k;
      if (cdd_json_value_init_array(&jv) != CDD_C_SUCCESS) {
        rc = FORTRAN_SERDE_ERROR_MEMORY;
      }
      for (k = 0u; k < n && rc == FORTRAN_SERDE_OK; k++) {
        cdd_c_error_t ac =
            (f->kind == FORTRAN_SERDE_FKIND_VEC_I32)
                ? cdd_json_array_append_int64(
                      jv->array_val,
                      (int64_t)((const fortran_serde_i32_t *)dptr)[k])
                : cdd_json_array_append_number(jv->array_val,
                                               ((const double *)dptr)[k]);
        if (ac != CDD_C_SUCCESS) {
          rc = FORTRAN_SERDE_ERROR_MEMORY;
        }
      }
    }
    if (rc == FORTRAN_SERDE_OK) {
      if (cdd_json_serialize_to_string(jv, &jstr) != CDD_C_SUCCESS) {
        rc = FORTRAN_SERDE_ERROR_MEMORY;
      } else {
        rc = fs_sql_params_push(plist, FS_SQLP_STR, 0, 0.0, jstr);
        rc = fortran_serde_error_keep(rc, fortran_serde_json_free_cstr(jstr));
      }
    }
    d_rc = fs_json_val_dtor(jv);
    return fortran_serde_error_keep(rc, d_rc);
  }
  return fortran_serde_sql_scalar_to_sql(
      dialect, f->kind, dptr, (fortran_serde_u32_t)cap, f->ref_handle,
      f->enum_as_int, is_n, hparams, NULL, 0u, NULL);
}

FORTRAN_SERDE_NO_DISCARD fortran_serde_error_t
fs_sql_find_pk_idx(const struct fs_struct_meta *smeta, size_t *out_pk_idx) {
  size_t i;
  for (i = 0u; i < smeta->n_fields; i++) {
    if (smeta->fields[i].is_pk) {
      *out_pk_idx = i;
      return FORTRAN_SERDE_OK;
    }
  }
  *out_pk_idx = 0u;
  return FORTRAN_SERDE_OK;
}

FORTRAN_SERDE_EXPORT FORTRAN_SERDE_NO_DISCARD fortran_serde_error_t
fortran_serde_sql_struct_render_dml(
    fortran_serde_sql_dialect_t dialect, fortran_serde_sql_dml_op_t op,
    fortran_serde_i32_t hmeta, const void *base_ptr, fortran_serde_i32_t hrec,
    fortran_serde_i32_t hparams, char *out_sql, fortran_serde_u32_t sql_cap,
    fortran_serde_u32_t *out_sql_len) {
  struct fs_struct_meta *smeta = NULL;
  struct fs_record_binding *rec = NULL;
  struct fs_sql_params *plist = NULL;
  size_t base_ord = 1u;
  size_t pk_idx;
  size_t i;
  size_t emitted = 0u;
  struct fs_sql_buf sb;
  fortran_serde_error_t rc;
  fortran_serde_error_t f_rc;

  if ((int)dialect < 0 || (int)dialect > (int)FORTRAN_SERDE_DIALECT_ODBC) {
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
  if (op != FORTRAN_SERDE_SQL_DML_SELECT_ALL) {
    if (hrec > 0) {
      rc = fs_get_record_binding(hrec, &rec);
      if (rc != FORTRAN_SERDE_OK) {
        return rc;
      }
    } else if (!base_ptr) {
      return FORTRAN_SERDE_ERROR_NULL_POINTER;
    }
  }
  pk_idx = 0u;
  f_rc = fs_sql_find_pk_idx(smeta, &pk_idx);
  memset(&sb, 0, sizeof(sb));

  if (op == FORTRAN_SERDE_SQL_DML_INSERT ||
      (op == FORTRAN_SERDE_SQL_DML_UPSERT &&
       dialect != FORTRAN_SERDE_DIALECT_DB2)) {
    rc = fs_sb_puts(&sb, "INSERT INTO ");
    rc = fortran_serde_error_keep(rc,
                                  fs_sb_put_ident(&sb, dialect, smeta->name));
    rc = fortran_serde_error_keep(rc, fs_sb_puts(&sb, " ("));
    for (i = 0u; i < smeta->n_fields; i++) {
      if (smeta->fields[i].skip_ser) {
        continue;
      }
      if (emitted > 0u) {
        rc = fortran_serde_error_keep(rc, fs_sb_puts(&sb, ", "));
      }
      rc = fortran_serde_error_keep(
          rc, fs_sb_put_ident(&sb, dialect, smeta->fields[i].ser_wire));
      emitted++;
    }
    rc = fortran_serde_error_keep(rc, fs_sb_puts(&sb, ") VALUES ("));
    emitted = 0u;
    for (i = 0u; i < smeta->n_fields && rc == FORTRAN_SERDE_OK; i++) {
      if (smeta->fields[i].skip_ser) {
        continue;
      }
      if (emitted > 0u) {
        rc = fortran_serde_error_keep(rc, fs_sb_puts(&sb, ", "));
      }
      rc = fortran_serde_error_keep(
          rc, fs_sb_put_placeholder(&sb, dialect, base_ord + emitted));
      rc = fortran_serde_error_keep(
          rc, fs_sql_bind_struct_field(dialect, smeta, i, base_ptr, rec, 0u,
                                       hparams));
      emitted++;
    }
    rc = fortran_serde_error_keep(rc, fs_sb_puts(&sb, ")"));
    if (op == FORTRAN_SERDE_SQL_DML_UPSERT) {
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
  } else if (op == FORTRAN_SERDE_SQL_DML_UPSERT) {
    size_t upd_n = 0u;
    rc = fs_sb_puts(&sb, "MERGE INTO ");
    rc = fortran_serde_error_keep(rc,
                                  fs_sb_put_ident(&sb, dialect, smeta->name));
    rc = fortran_serde_error_keep(rc, fs_sb_puts(&sb, " AS t USING (VALUES ("));
    for (i = 0u; i < smeta->n_fields && rc == FORTRAN_SERDE_OK; i++) {
      if (smeta->fields[i].skip_ser) {
        continue;
      }
      if (emitted > 0u) {
        rc = fortran_serde_error_keep(rc, fs_sb_puts(&sb, ", "));
      }
      rc = fortran_serde_error_keep(
          rc, fs_sb_put_placeholder(&sb, dialect, base_ord + emitted));
      rc = fortran_serde_error_keep(
          rc, fs_sql_bind_struct_field(dialect, smeta, i, base_ptr, rec, 0u,
                                       hparams));
      emitted++;
    }
    rc = fortran_serde_error_keep(rc, fs_sb_puts(&sb, ")) AS s ("));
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
  } else if (op == FORTRAN_SERDE_SQL_DML_UPDATE) {
    rc = fs_sb_puts(&sb, "UPDATE ");
    rc = fortran_serde_error_keep(rc,
                                  fs_sb_put_ident(&sb, dialect, smeta->name));
    rc = fortran_serde_error_keep(rc, fs_sb_puts(&sb, " SET "));
    for (i = 0u; i < smeta->n_fields && rc == FORTRAN_SERDE_OK; i++) {
      if (smeta->fields[i].skip_ser || i == pk_idx) {
        continue;
      }
      if (emitted > 0u) {
        rc = fortran_serde_error_keep(rc, fs_sb_puts(&sb, ", "));
      }
      rc = fortran_serde_error_keep(
          rc, fs_sb_put_ident(&sb, dialect, smeta->fields[i].ser_wire));
      rc = fortran_serde_error_keep(rc, fs_sb_puts(&sb, " = "));
      rc = fortran_serde_error_keep(
          rc, fs_sb_put_placeholder(&sb, dialect, base_ord + emitted));
      rc = fortran_serde_error_keep(
          rc, fs_sql_bind_struct_field(dialect, smeta, i, base_ptr, rec, 0u,
                                       hparams));
      emitted++;
    }
    rc = fortran_serde_error_keep(rc, fs_sb_puts(&sb, " WHERE "));
    rc = fortran_serde_error_keep(
        rc, fs_sb_put_ident(&sb, dialect, smeta->fields[pk_idx].ser_wire));
    rc = fortran_serde_error_keep(rc, fs_sb_puts(&sb, " = "));
    rc = fortran_serde_error_keep(
        rc, fs_sb_put_placeholder(&sb, dialect, base_ord + emitted));
    if (rc == FORTRAN_SERDE_OK) {
      rc = fs_sql_bind_struct_field(dialect, smeta, pk_idx, base_ptr, rec, 0u,
                                    hparams);
    }
  } else if (op == FORTRAN_SERDE_SQL_DML_DELETE) {
    rc = fs_sb_puts(&sb, "DELETE FROM ");
    rc = fortran_serde_error_keep(rc,
                                  fs_sb_put_ident(&sb, dialect, smeta->name));
    rc = fortran_serde_error_keep(rc, fs_sb_puts(&sb, " WHERE "));
    rc = fortran_serde_error_keep(
        rc, fs_sb_put_ident(&sb, dialect, smeta->fields[pk_idx].ser_wire));
    rc = fortran_serde_error_keep(rc, fs_sb_puts(&sb, " = "));
    rc = fortran_serde_error_keep(
        rc, fs_sb_put_placeholder(&sb, dialect, base_ord));
    if (rc == FORTRAN_SERDE_OK) {
      rc = fs_sql_bind_struct_field(dialect, smeta, pk_idx, base_ptr, rec, 0u,
                                    hparams);
    }
  } else if (op == FORTRAN_SERDE_SQL_DML_SELECT_PK ||
             op == FORTRAN_SERDE_SQL_DML_SELECT_ALL) {
    rc = fs_sb_puts(&sb, "SELECT ");
    for (i = 0u; i < smeta->n_fields; i++) {
      if (smeta->fields[i].skip_de) {
        continue;
      }
      if (emitted++ > 0u) {
        rc = fortran_serde_error_keep(rc, fs_sb_puts(&sb, ", "));
      }
      rc = fortran_serde_error_keep(
          rc, fs_sb_put_ident(&sb, dialect, smeta->fields[i].de_wire));
    }
    rc = fortran_serde_error_keep(rc, fs_sb_puts(&sb, " FROM "));
    rc = fortran_serde_error_keep(rc,
                                  fs_sb_put_ident(&sb, dialect, smeta->name));
    if (op == FORTRAN_SERDE_SQL_DML_SELECT_PK) {
      rc = fortran_serde_error_keep(rc, fs_sb_puts(&sb, " WHERE "));
      rc = fortran_serde_error_keep(
          rc, fs_sb_put_ident(&sb, dialect, smeta->fields[pk_idx].ser_wire));
      rc = fortran_serde_error_keep(rc, fs_sb_puts(&sb, " = "));
      rc = fortran_serde_error_keep(
          rc, fs_sb_put_placeholder(&sb, dialect, base_ord));
      if (rc == FORTRAN_SERDE_OK) {
        rc = fs_sql_bind_struct_field(dialect, smeta, pk_idx, base_ptr, rec, 0u,
                                      hparams);
      }
    }
  } else {
    rc = FORTRAN_SERDE_ERROR_INVALID_ARGUMENT;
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
fortran_serde_sql_struct_exec_dml(void *db_ptr,
                                  fortran_serde_sql_dialect_t dialect,
                                  fortran_serde_sql_dml_op_t op,
                                  fortran_serde_i32_t hmeta,
                                  const void *base_ptr,
                                  fortran_serde_i32_t hrec) {
  c_orm_db_t *db = (c_orm_db_t *)db_ptr;
  fortran_serde_i32_t hp = 0;
  fortran_serde_u32_t slen = 0u;
  void *sraw = NULL;
  char *sbuf = NULL;
  c_orm_query_t *q = NULL;
  int has_row = 0;
  fortran_serde_error_t rc;
  fortran_serde_error_t f1;
  fortran_serde_error_t f2;
  c_orm_error_t orc;

  if (!db || !db->vtable) {
    return FORTRAN_SERDE_ERROR_NULL_POINTER;
  }
  rc = fortran_serde_sql_params_create(&hp);
  if (rc != FORTRAN_SERDE_OK) {
    return rc;
  }
  rc = fortran_serde_sql_struct_render_dml(dialect, op, hmeta, base_ptr, hrec,
                                           0, NULL, 0u, &slen);
  if (rc == FORTRAN_SERDE_OK) {
    rc = fortran_serde_malloc((size_t)slen + 16u, &sraw);
  }
  if (rc == FORTRAN_SERDE_OK) {
    sbuf = (char *)sraw;
    rc = fortran_serde_sql_struct_render_dml(dialect, op, hmeta, base_ptr, hrec,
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
  return fortran_serde_error_keep(rc, fortran_serde_error_keep(f1, f2));
}

FORTRAN_SERDE_NO_DISCARD fortran_serde_error_t fs_sql_hydrate_row_to_struct(
    c_orm_db_t *db, c_orm_query_t *q, const struct fs_struct_meta *smeta,
    void *out_base, const struct fs_record_binding *rec, size_t row_idx) {
  int ncols = 0;
  int c;
  size_t fi;
  c_orm_error_t orc = db->vtable->get_column_count(q, &ncols);
  if (orc != C_ORM_OK) {
    return fortran_serde_error_from_c_orm((fortran_serde_i32_t)orc);
  }
  for (c = 0; c < ncols; c++) {
    const char *cname = NULL;
    size_t fidx = 0u;
    const struct fs_field_meta *f = NULL;
    void *dptr = NULL;
    size_t cap = 0u;
    fortran_serde_i32_t *null_ptr = NULL;
    fortran_serde_i32_t *cnt_ptr = NULL;
    fortran_serde_error_t rc;

    if (db->vtable->get_column_name(q, c, &cname) != C_ORM_OK || !cname) {
      continue;
    }
    if (fs_find_field_by_wire(smeta, cname, 1, &fidx) != FORTRAN_SERDE_OK) {
      if (smeta->deny_unknown) {
        return FORTRAN_SERDE_ERROR_MISSING_REQUIRED_FIELD;
      }
      continue;
    }
    f = &smeta->fields[fidx];
    if (f->skip_de) {
      continue;
    }
    rc = fs_resolve_field_ptrs(smeta, fidx, out_base, rec, row_idx, &dptr, &cap,
                               &null_ptr, &cnt_ptr);
    if (rc != FORTRAN_SERDE_OK) {
      return rc;
    }
    if (f->kind == FORTRAN_SERDE_FKIND_STRUCT ||
        f->kind == FORTRAN_SERDE_FKIND_VEC_I32 ||
        f->kind == FORTRAN_SERDE_FKIND_VEC_F64) {
      int is_n = 0;
      const char *sv = NULL;
      if (db->vtable->is_null(q, c, &is_n) == C_ORM_OK && is_n) {
        if (null_ptr) {
          *null_ptr = 1;
        }
        if (!f->is_nullable) {
          return FORTRAN_SERDE_ERROR_TYPE_MISMATCH;
        }
        continue;
      }
      if (null_ptr) {
        *null_ptr = 0;
      }
      if (db->vtable->get_string(q, c, &sv) != C_ORM_OK || !sv) {
        return FORTRAN_SERDE_ERROR_TYPE_MISMATCH;
      }
      if (f->kind == FORTRAN_SERDE_FKIND_STRUCT) {
        fortran_serde_i32_t child_rec =
            rec ? *(const fortran_serde_i32_t *)dptr : 0;
        rc = fortran_serde_struct_from_json_str(f->ref_handle, sv,
                                                (fortran_serde_u32_t)strlen(sv),
                                                rec ? NULL : dptr, child_rec);
      } else {
        fortran_serde_i32_t hv = 0;
        JSON_Value *jv = NULL;
        JSON_Array *ja = NULL;
        size_t n = 0u;
        size_t k;
        rc = fortran_serde_json_parse_str(sv, (fortran_serde_u32_t)strlen(sv),
                                          &hv);
        if (rc == FORTRAN_SERDE_OK) {
          rc = fs_get_json_val(hv, &jv);
          if (cdd_json_value_get_array(jv, &ja) != CDD_C_SUCCESS) {
            rc = FORTRAN_SERDE_ERROR_TYPE_MISMATCH;
          } else {
            n = ja->count;
            if (n > cap) {
              rc = FORTRAN_SERDE_ERROR_BUFFER_TOO_SMALL;
            } else {
              for (k = 0u; k < n && rc == FORTRAN_SERDE_OK; k++) {
                if (f->kind == FORTRAN_SERDE_FKIND_VEC_I32) {
                  int64_t iv = 0;
                  if (cdd_json_array_get_int64(ja, k, &iv) != CDD_C_SUCCESS) {
                    rc = FORTRAN_SERDE_ERROR_TYPE_MISMATCH;
                  } else {
                    ((fortran_serde_i32_t *)dptr)[k] = (fortran_serde_i32_t)iv;
                  }
                } else {
                  double dv = 0.0;
                  if (cdd_json_array_get_number(ja, k, &dv) != CDD_C_SUCCESS) {
                    rc = FORTRAN_SERDE_ERROR_TYPE_MISMATCH;
                  } else {
                    ((double *)dptr)[k] = dv;
                  }
                }
              }
              if (rc == FORTRAN_SERDE_OK && cnt_ptr) {
                *cnt_ptr = (fortran_serde_i32_t)n;
              }
            }
          }
          rc = fortran_serde_error_keep(rc, fortran_serde_json_free(hv));
        }
      }
      if (rc != FORTRAN_SERDE_OK) {
        return rc;
      }
    } else {
      rc = fs_sql_read_col_into_slot(db, q, c, f->kind, dptr, cap,
                                     f->ref_handle, f->is_nullable, null_ptr);
      if (rc != FORTRAN_SERDE_OK) {
        return rc;
      }
    }
  }
  for (fi = 0u; fi < smeta->n_fields; fi++) {
    if (!smeta->fields[fi].skip_de) {
      fortran_serde_error_t vrc =
          fs_validate_single_field(smeta, fi, out_base, rec, row_idx);
      if (vrc != FORTRAN_SERDE_OK) {
        return vrc;
      }
    }
  }
  return FORTRAN_SERDE_OK;
}

FORTRAN_SERDE_EXPORT FORTRAN_SERDE_NO_DISCARD fortran_serde_error_t
fortran_serde_sql_query_struct(void *db_ptr, const char *sql_str,
                               fortran_serde_u32_t sql_len,
                               fortran_serde_i32_t hparams_or_habst,
                               fortran_serde_i32_t hmeta, void *out_base,
                               fortran_serde_i32_t hrec) {
  struct fs_struct_meta *smeta = NULL;
  struct fs_record_binding *rec = NULL;
  fortran_serde_error_t rc;

  rc = fs_get_struct_meta(hmeta, &smeta);
  if (rc != FORTRAN_SERDE_OK) {
    return rc;
  }
  if (hrec > 0) {
    rc = fs_get_record_binding(hrec, &rec);
    if (rc != FORTRAN_SERDE_OK) {
      return rc;
    }
  } else if (!out_base) {
    return FORTRAN_SERDE_ERROR_NULL_POINTER;
  }
  if (!db_ptr) {
    void *araw = NULL;
    char *jstr = NULL;
    c_orm_error_t orc;
    c_orm_error_t frc;
    rc = fortran_serde_handle_resolve(
        hparams_or_habst, FORTRAN_SERDE_HTAG_ABSTRACT_STRUCT, &araw);
    if (rc != FORTRAN_SERDE_OK) {
      return rc;
    }
    orc = cdd_c_abstract_struct_to_json((const cdd_c_abstract_struct_t *)araw,
                                        &jstr);
    if (orc != C_ORM_OK) {
      return fortran_serde_error_from_c_orm((fortran_serde_i32_t)orc);
    }
    rc = fortran_serde_struct_from_json_str(
        hmeta, jstr, (fortran_serde_u32_t)strlen(jstr), out_base, hrec);
    frc = c_orm_free(jstr);
    return fortran_serde_error_keep(
        rc, fortran_serde_error_from_c_orm((fortran_serde_i32_t)frc));
  }
  {
    c_orm_db_t *db = (c_orm_db_t *)db_ptr;
    char *csql = NULL;
    c_orm_query_t *q = NULL;
    int has_row = 0;
    fortran_serde_error_t f_rc;
    c_orm_error_t orc;
    if (!db->vtable) {
      return FORTRAN_SERDE_ERROR_NULL_POINTER;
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
    rc = fs_sql_bind_all_params(db, q, hparams_or_habst);
    if (rc == FORTRAN_SERDE_OK) {
      orc = db->vtable->step(q, &has_row);
      if (orc != C_ORM_OK) {
        rc = fortran_serde_error_from_c_orm((fortran_serde_i32_t)orc);
      } else if (!has_row) {
        rc = FORTRAN_SERDE_ERROR_NOT_FOUND;
      } else {
        rc = fs_sql_hydrate_row_to_struct(db, q, smeta, out_base, rec, 0u);
      }
    }
    orc = db->vtable->finalize(q);
    return fortran_serde_error_keep(
        rc,
        fortran_serde_error_keep(
            fortran_serde_error_from_c_orm((fortran_serde_i32_t)orc), f_rc));
  }
}
