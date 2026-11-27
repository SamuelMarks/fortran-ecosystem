/**
 * @file fortran_serde_sql_core.c
 * @brief Pillar 4 — Dialect SQL string builder, bound-parameter list
 * (`SQL_BATCH_BIND`), `SELECT`/`RETURNING` projection AST parser, live
 * `c_orm_db_t *` / `fortran_orm_db_t *` connection bridge, and query-hash
 * hydration router (`HYDRATE_ROUTER`).
 */

/* clang-format off */
#include "fortran_serde_sql_internal.h"
#include "c_orm_memory.h"
#include "c_orm_sqlite.h"
#include <stdio.h>
#include <string.h>
/* clang-format on */

/** @brief Magic tag on `fortran_orm_db_t` (`0x464F4442u`, `"FODB"`). */
#define FS_FORTRAN_ORM_DB_MAGIC 0x464F4442u

/**
 * @brief Prefix layout of `struct fortran_orm_db` for zero-copy unwrap.
 */
struct fs_fortran_orm_db_prefix {
  /** @brief Magic tag (`0x464F4442u`). */
  fortran_serde_u32_t magic;
  /** @brief Underlying `c_orm_db_t *` connection pointer. */
  c_orm_db_t *db;
};

/**
 * @brief Internal entry inside a `fortran-serde` hydration router.
 */
struct fs_router_entry {
  /** @brief 64-bit SQL query signature hash. */
  fortran_serde_u64_t query_hash;
  /** @brief Registered `STRUCT_META` 31-bit handle. */
  fortran_serde_i32_t hmeta;
};

/**
 * @brief Wrapper combining `cdd_c_hydrate_router_t` with Fortran `STRUCT_META`
 * bindings (`HTAG_HYDRATE_ROUTER`).
 */
struct fs_hydrate_router {
  /** @brief Upstream `c-orm` router instance. */
  cdd_c_hydrate_router_t inner;
  /** @brief Array of Fortran `STRUCT_META` route entries. */
  struct fs_router_entry *entries;
  /** @brief Number of registered routes. */
  size_t count;
  /** @brief Allocated capacity of `entries`. */
  size_t cap;
};

FORTRAN_SERDE_NO_DISCARD fortran_serde_error_t fs_sb_puts(struct fs_sql_buf *sb,
                                                          const char *s) {
  size_t slen = strlen(s);
  if (sb->len + slen + 1u > sb->cap) {
    size_t ncap = (sb->cap == 0u) ? 128u : sb->cap;
    void *nb = NULL;
    fortran_serde_error_t rc;
    while (ncap < sb->len + slen + 1u) {
      ncap *= 2u;
    }
    rc = fortran_serde_realloc(sb->data, ncap, &nb);
    if (rc != FORTRAN_SERDE_OK) {
      return rc;
    }
    sb->data = (char *)nb;
    sb->cap = ncap;
  }
  memcpy(sb->data + sb->len, s, slen);
  sb->len += slen;
  sb->data[sb->len] = '\0';
  return FORTRAN_SERDE_OK;
}

FORTRAN_SERDE_NO_DISCARD fortran_serde_error_t
fs_sb_put_ident(struct fs_sql_buf *sb, fortran_serde_sql_dialect_t dialect,
                const char *ident) {
  char q = (dialect == FORTRAN_SERDE_DIALECT_MYSQL) ? '`' : '"';
  char qs[2];
  fortran_serde_error_t rc;
  qs[0] = q;
  qs[1] = '\0';
  rc = fs_sb_puts(sb, qs);
  while (*ident) {
    char ch[3];
    if (*ident == q) {
      ch[0] = q;
      ch[1] = q;
      ch[2] = '\0';
    } else {
      ch[0] = *ident;
      ch[1] = '\0';
    }
    rc = fortran_serde_error_keep(rc, fs_sb_puts(sb, ch));
    ident++;
  }
  return fortran_serde_error_keep(rc, fs_sb_puts(sb, qs));
}

FORTRAN_SERDE_NO_DISCARD fortran_serde_error_t fs_sb_put_placeholder(
    struct fs_sql_buf *sb, fortran_serde_sql_dialect_t dialect,
    size_t param_idx_1b) {
  if (dialect == FORTRAN_SERDE_DIALECT_POSTGRES) {
    char pbuf[32];
    c89stringutils_snprintf(pbuf, sizeof(pbuf), "$%lu",
                            (unsigned long)param_idx_1b);
    return fs_sb_puts(sb, pbuf);
  }
  return fs_sb_puts(sb, "?");
}

FORTRAN_SERDE_NO_DISCARD fortran_serde_error_t
fs_sb_free(struct fs_sql_buf *sb) {
  fortran_serde_error_t rc = fortran_serde_free(sb->data);
  sb->data = NULL;
  sb->len = 0u;
  sb->cap = 0u;
  return rc;
}

/**
 * @brief Destructor freeing `struct fs_sql_params *`.
 *
 * @param[in] ptr `struct fs_sql_params *` pointer.
 * @return `FORTRAN_SERDE_OK` or error code.
 */
static FORTRAN_SERDE_NO_DISCARD fortran_serde_error_t
fs_sql_params_dtor(void *ptr) {
  struct fs_sql_params *p = (struct fs_sql_params *)ptr;
  size_t i;
  fortran_serde_error_t rc = FORTRAN_SERDE_OK;
  for (i = 0u; i < p->count; i++) {
    rc = fortran_serde_error_keep(rc, fortran_serde_free(p->items[i].s_val));
  }
  rc = fortran_serde_error_keep(rc, fortran_serde_free(p->items));
  return fortran_serde_error_keep(rc, fortran_serde_free(p));
}

/**
 * @brief Destructor freeing `cdd_c_query_projection_t *`.
 *
 * @param[in] ptr `cdd_c_query_projection_t *` pointer.
 * @return `FORTRAN_SERDE_OK` or error code.
 */
static FORTRAN_SERDE_NO_DISCARD fortran_serde_error_t
fs_sql_proj_dtor(void *ptr) {
  cdd_c_query_projection_t *proj = (cdd_c_query_projection_t *)ptr;
  c_orm_error_t orc = cdd_c_query_projection_free(proj);
  c_orm_error_t frc = c_orm_free(proj);
  return fortran_serde_error_keep(
      fortran_serde_error_from_c_orm((fortran_serde_i32_t)orc),
      fortran_serde_error_from_c_orm((fortran_serde_i32_t)frc));
}

/**
 * @brief Destructor freeing `struct fs_hydrate_router *`.
 *
 * @param[in] ptr `struct fs_hydrate_router *` pointer.
 * @return `FORTRAN_SERDE_OK` or error code.
 */
static FORTRAN_SERDE_NO_DISCARD fortran_serde_error_t
fs_router_dtor(void *ptr) {
  struct fs_hydrate_router *rt = (struct fs_hydrate_router *)ptr;
  c_orm_error_t orc = cdd_c_hydrate_router_free(&rt->inner);
  fortran_serde_error_t r1 = fortran_serde_free(rt->entries);
  fortran_serde_error_t r2 = fortran_serde_free(rt);
  return fortran_serde_error_keep(
      fortran_serde_error_from_c_orm((fortran_serde_i32_t)orc),
      fortran_serde_error_keep(r1, r2));
}

FORTRAN_SERDE_NO_DISCARD fortran_serde_error_t
fs_get_sql_params(fortran_serde_i32_t hparams, struct fs_sql_params **out_p) {
  void *raw = NULL;
  fortran_serde_error_t rc = fortran_serde_handle_resolve(
      hparams, FORTRAN_SERDE_HTAG_SQL_BATCH_BIND, &raw);
  if (rc != FORTRAN_SERDE_OK) {
    return rc;
  }
  *out_p = (struct fs_sql_params *)raw;
  return FORTRAN_SERDE_OK;
}

FORTRAN_SERDE_NO_DISCARD fortran_serde_error_t
fs_sql_params_push(struct fs_sql_params *p, fs_sql_param_kind_t pkind,
                   fortran_serde_i64_t iv, double fv, const char *sv) {
  char *scopy = NULL;
  fortran_serde_error_t rc;
  if (pkind == FS_SQLP_STR) {
    rc = fortran_serde_strdup(sv, &scopy);
    if (rc != FORTRAN_SERDE_OK) {
      return rc;
    }
  }
  if (p->count >= p->cap) {
    size_t ncap = (p->cap == 0u) ? 8u : (p->cap * 2u);
    void *ni = NULL;
    rc = fortran_serde_realloc(p->items,
                               ncap * sizeof(struct fs_sql_param_item), &ni);
    if (rc != FORTRAN_SERDE_OK) {
      fortran_serde_error_t f_rc = fortran_serde_free(scopy);
      return fortran_serde_error_keep(rc, f_rc);
    }
    p->items = (struct fs_sql_param_item *)ni;
    p->cap = ncap;
  }
  p->items[p->count].pkind = pkind;
  p->items[p->count].i_val = iv;
  p->items[p->count].f_val = fv;
  p->items[p->count].s_val = scopy;
  p->count++;
  return FORTRAN_SERDE_OK;
}

FORTRAN_SERDE_NO_DISCARD fortran_serde_error_t fs_sql_bind_all_params(
    c_orm_db_t *db, c_orm_query_t *q, fortran_serde_i32_t hparams) {
  struct fs_sql_params *p = NULL;
  size_t i;
  fortran_serde_error_t rc;
  if (hparams <= 0) {
    return FORTRAN_SERDE_OK;
  }
  rc = fs_get_sql_params(hparams, &p);
  if (rc != FORTRAN_SERDE_OK) {
    return rc;
  }
  for (i = 0u; i < p->count; i++) {
    int idx1 = (int)(i + 1u);
    c_orm_error_t orc = C_ORM_OK;
    if (p->items[i].pkind == FS_SQLP_NULL) {
      orc = db->vtable->bind_null(q, idx1);
    } else if (p->items[i].pkind == FS_SQLP_I64) {
      orc = db->vtable->bind_int64(q, idx1, (int64_t)p->items[i].i_val);
    } else if (p->items[i].pkind == FS_SQLP_F64) {
      orc = db->vtable->bind_double(q, idx1, p->items[i].f_val);
    } else {
      orc = db->vtable->bind_string(q, idx1, p->items[i].s_val);
    }
    if (orc != C_ORM_OK) {
      return fortran_serde_error_from_c_orm((fortran_serde_i32_t)orc);
    }
  }
  return FORTRAN_SERDE_OK;
}

FORTRAN_SERDE_NO_DISCARD fortran_serde_error_t
fs_sql_exec_cstr(c_orm_db_t *db, const char *csql) {
  c_orm_query_t *q = NULL;
  int has_row = 0;
  c_orm_error_t orc;
  c_orm_error_t frc;
  orc = db->vtable->prepare(db, csql, &q);
  if (orc != C_ORM_OK) {
    return fortran_serde_error_from_c_orm((fortran_serde_i32_t)orc);
  }
  orc = db->vtable->step(q, &has_row);
  frc = db->vtable->finalize(q);
  return fortran_serde_error_keep(
      fortran_serde_error_from_c_orm((fortran_serde_i32_t)orc),
      fortran_serde_error_from_c_orm((fortran_serde_i32_t)frc));
}

FORTRAN_SERDE_EXPORT FORTRAN_SERDE_NO_DISCARD fortran_serde_error_t
fortran_serde_sql_db_open(const char *url, fortran_serde_u32_t url_len,
                          void **out_db_ptr) {
  char *curl = NULL;
  c_orm_db_t *db = NULL;
  c_orm_error_t orc;
  fortran_serde_error_t rc;
  fortran_serde_error_t f_rc;
  if (!out_db_ptr) {
    return FORTRAN_SERDE_ERROR_NULL_POINTER;
  }
  *out_db_ptr = NULL;
  rc = fortran_serde_fstr_to_cstr(url, url_len, &curl);
  if (rc != FORTRAN_SERDE_OK) {
    return rc;
  }
  if (strcmp(curl, ":memory:") == 0 || strcmp(curl, "") == 0) {
    orc = c_orm_sqlite_connect(":memory:", &db);
  } else if (strncmp(curl, "sqlite://", 9u) == 0) {
    orc = c_orm_sqlite_connect(curl + 9u, &db);
  } else if (strncmp(curl, "memory://", 9u) == 0) {
    orc = c_orm_memory_connect(curl, &db);
  } else {
    orc = c_orm_sqlite_connect(curl, &db);
  }
  f_rc = fortran_serde_free(curl);
  if (orc != C_ORM_OK) {
    return fortran_serde_error_keep(
        fortran_serde_error_from_c_orm((fortran_serde_i32_t)orc), f_rc);
  }
  *out_db_ptr = db;
  return f_rc;
}

FORTRAN_SERDE_EXPORT FORTRAN_SERDE_NO_DISCARD fortran_serde_error_t
fortran_serde_sql_db_close(void *db_ptr) {
  c_orm_db_t *db = (c_orm_db_t *)db_ptr;
  c_orm_error_t orc;
  if (!db || !db->vtable) {
    return FORTRAN_SERDE_ERROR_NULL_POINTER;
  }
  orc = db->vtable->disconnect(db);
  return fortran_serde_error_from_c_orm((fortran_serde_i32_t)orc);
}

FORTRAN_SERDE_EXPORT FORTRAN_SERDE_NO_DISCARD fortran_serde_error_t
fortran_serde_sql_unwrap_fortran_orm_db(const void *fortran_orm_db_ptr,
                                        void **out_c_orm_db_ptr) {
  const struct fs_fortran_orm_db_prefix *p =
      (const struct fs_fortran_orm_db_prefix *)fortran_orm_db_ptr;
  union {
    const void *cp;
    void *mp;
  } u;
  if (!fortran_orm_db_ptr || !out_c_orm_db_ptr) {
    return FORTRAN_SERDE_ERROR_NULL_POINTER;
  }
  if (p->magic == FS_FORTRAN_ORM_DB_MAGIC) {
    if (!p->db) {
      return FORTRAN_SERDE_ERROR_INVALID_HANDLE;
    }
    *out_c_orm_db_ptr = p->db;
    return FORTRAN_SERDE_OK;
  }
  u.cp = fortran_orm_db_ptr;
  *out_c_orm_db_ptr = u.mp;
  return FORTRAN_SERDE_OK;
}

FORTRAN_SERDE_EXPORT FORTRAN_SERDE_NO_DISCARD fortran_serde_error_t
fortran_serde_sql_exec(void *db_ptr, const char *sql_str,
                       fortran_serde_u32_t sql_len) {
  c_orm_db_t *db = (c_orm_db_t *)db_ptr;
  char *csql = NULL;
  fortran_serde_error_t rc;
  fortran_serde_error_t f_rc;
  if (!db || !db->vtable) {
    return FORTRAN_SERDE_ERROR_NULL_POINTER;
  }
  rc = fortran_serde_fstr_to_cstr(sql_str, sql_len, &csql);
  if (rc != FORTRAN_SERDE_OK) {
    return rc;
  }
  rc = fs_sql_exec_cstr(db, csql);
  f_rc = fortran_serde_free(csql);
  return fortran_serde_error_keep(rc, f_rc);
}

FORTRAN_SERDE_EXPORT FORTRAN_SERDE_NO_DISCARD fortran_serde_error_t
fortran_serde_sql_params_create(fortran_serde_i32_t *out_hparams) {
  void *raw = NULL;
  fortran_serde_error_t rc;
  if (!out_hparams) {
    return FORTRAN_SERDE_ERROR_NULL_POINTER;
  }
  rc = fortran_serde_calloc(1u, sizeof(struct fs_sql_params), &raw);
  if (rc != FORTRAN_SERDE_OK) {
    return rc;
  }
  rc = fortran_serde_handle_register(raw, FORTRAN_SERDE_HTAG_SQL_BATCH_BIND, 1,
                                     fs_sql_params_dtor, out_hparams);
  if (rc != FORTRAN_SERDE_OK) {
    fortran_serde_error_t d_rc = fs_sql_params_dtor(raw);
    return fortran_serde_error_keep(rc, d_rc);
  }
  return FORTRAN_SERDE_OK;
}

FORTRAN_SERDE_EXPORT FORTRAN_SERDE_NO_DISCARD fortran_serde_error_t
fortran_serde_sql_params_free(fortran_serde_i32_t hparams) {
  struct fs_sql_params *p = NULL;
  fortran_serde_error_t rc = fs_get_sql_params(hparams, &p);
  if (rc != FORTRAN_SERDE_OK) {
    return rc;
  }
  return fortran_serde_handle_release(hparams);
}

FORTRAN_SERDE_EXPORT FORTRAN_SERDE_NO_DISCARD fortran_serde_error_t
fortran_serde_sql_params_count(fortran_serde_i32_t hparams,
                               fortran_serde_i32_t *out_count) {
  struct fs_sql_params *p = NULL;
  fortran_serde_error_t rc;
  if (!out_count) {
    return FORTRAN_SERDE_ERROR_NULL_POINTER;
  }
  rc = fs_get_sql_params(hparams, &p);
  if (rc != FORTRAN_SERDE_OK) {
    return rc;
  }
  *out_count = (fortran_serde_i32_t)p->count;
  return FORTRAN_SERDE_OK;
}

FORTRAN_SERDE_EXPORT FORTRAN_SERDE_NO_DISCARD fortran_serde_error_t
fortran_serde_sql_params_get(fortran_serde_i32_t hparams,
                             fortran_serde_i32_t param_idx,
                             fortran_serde_i32_t *out_is_null,
                             fortran_serde_i64_t *out_i64, double *out_f64,
                             char *out_fstr, fortran_serde_u32_t fcap,
                             fortran_serde_u32_t *out_str_len) {
  struct fs_sql_params *p = NULL;
  const struct fs_sql_param_item *it = NULL;
  fortran_serde_error_t rc;
  if (!out_is_null) {
    return FORTRAN_SERDE_ERROR_NULL_POINTER;
  }
  rc = fs_get_sql_params(hparams, &p);
  if (rc != FORTRAN_SERDE_OK) {
    return rc;
  }
  if (param_idx < 1 || (size_t)param_idx > p->count) {
    return FORTRAN_SERDE_ERROR_OUT_OF_RANGE;
  }
  it = &p->items[param_idx - 1];
  *out_is_null = (it->pkind == FS_SQLP_NULL) ? 1 : 0;
  if (out_i64) {
    *out_i64 = (it->pkind == FS_SQLP_I64) ? it->i_val : 0;
  }
  if (out_f64) {
    *out_f64 = (it->pkind == FS_SQLP_F64) ? it->f_val : 0.0;
  }
  if (out_fstr && fcap > 0u) {
    const char *s = (it->pkind == FS_SQLP_STR) ? it->s_val : "";
    return fortran_serde_cstr_to_fstr(s, out_fstr, fcap, out_str_len);
  }
  return FORTRAN_SERDE_OK;
}

FORTRAN_SERDE_EXPORT FORTRAN_SERDE_NO_DISCARD fortran_serde_error_t
fortran_serde_sql_parse_projection(const char *sql_str,
                                   fortran_serde_u32_t sql_len,
                                   fortran_serde_i32_t is_returning,
                                   fortran_serde_i32_t *out_hproj,
                                   fortran_serde_i32_t *out_col_count) {
  char *csql = NULL;
  struct sql_token_list_t *toks = NULL;
  struct CddCQueryProjection *proj = NULL;
  struct sql_parse_error_t perr;
  c_orm_error_t orc;
  c_orm_error_t tf_rc;
  fortran_serde_error_t rc;
  fortran_serde_error_t f_rc;

  if (!out_hproj) {
    return FORTRAN_SERDE_ERROR_NULL_POINTER;
  }
  *out_hproj = 0;
  rc = fortran_serde_fstr_to_cstr(sql_str, sql_len, &csql);
  if (rc != FORTRAN_SERDE_OK) {
    return rc;
  }
  memset(&perr, 0, sizeof(perr));
  orc = sql_lex(az_span_create_from_str(csql), &toks);
  if (orc == C_ORM_OK) {
    orc = is_returning ? sql_parse_returning(toks, &proj, &perr)
                       : sql_parse_select(toks, &proj, &perr);
  }
  tf_rc = sql_token_list_free(toks);
  f_rc = fortran_serde_free(csql);
  if (orc != C_ORM_OK || proj->n_fields == 0u) {
    fortran_serde_error_t mapped = (orc == C_ORM_ERROR_MEMORY)
                                       ? FORTRAN_SERDE_ERROR_MEMORY
                                       : FORTRAN_SERDE_ERROR_PARSE;
    fortran_serde_error_t p_rc =
        proj ? fs_sql_proj_dtor(proj) : FORTRAN_SERDE_OK;
    return fortran_serde_error_keep(
        mapped,
        fortran_serde_error_keep(
            p_rc, fortran_serde_error_keep(fortran_serde_error_from_c_orm(
                                               (fortran_serde_i32_t)tf_rc),
                                           f_rc)));
  }
  if (out_col_count) {
    *out_col_count = (fortran_serde_i32_t)proj->n_fields;
  }
  rc = fortran_serde_handle_register(proj, FORTRAN_SERDE_HTAG_SQL_PROJECTION, 1,
                                     fs_sql_proj_dtor, out_hproj);
  if (rc != FORTRAN_SERDE_OK) {
    fortran_serde_error_t d_rc = fs_sql_proj_dtor(proj);
    return fortran_serde_error_keep(rc, fortran_serde_error_keep(d_rc, f_rc));
  }
  return f_rc;
}

FORTRAN_SERDE_EXPORT FORTRAN_SERDE_NO_DISCARD fortran_serde_error_t
fortran_serde_sql_projection_free(fortran_serde_i32_t hproj) {
  void *raw = NULL;
  fortran_serde_error_t rc = fortran_serde_handle_resolve(
      hproj, FORTRAN_SERDE_HTAG_SQL_PROJECTION, &raw);
  if (rc != FORTRAN_SERDE_OK) {
    return rc;
  }
  return fortran_serde_handle_release(hproj);
}

FORTRAN_SERDE_EXPORT FORTRAN_SERDE_NO_DISCARD fortran_serde_error_t
fortran_serde_sql_hydrate_router_op(fortran_serde_i32_t op,
                                    fortran_serde_i32_t *io_hrouter,
                                    fortran_serde_u64_t query_hash,
                                    fortran_serde_i32_t hmeta_or_habst,
                                    void *out_base, fortran_serde_i32_t hrec) {
  void *raw = NULL;
  struct fs_hydrate_router *rt = NULL;
  fortran_serde_error_t rc;
  if (!io_hrouter) {
    return FORTRAN_SERDE_ERROR_NULL_POINTER;
  }
  if (op == 0) {
    c_orm_error_t orc;
    *io_hrouter = 0;
    rc = fortran_serde_calloc(1u, sizeof(*rt), &raw);
    if (rc != FORTRAN_SERDE_OK) {
      return rc;
    }
    rt = (struct fs_hydrate_router *)raw;
    orc = cdd_c_hydrate_router_init(&rt->inner);
    rc = fortran_serde_handle_register(rt, FORTRAN_SERDE_HTAG_HYDRATE_ROUTER, 1,
                                       fs_router_dtor, io_hrouter);
    if (rc != FORTRAN_SERDE_OK) {
      fortran_serde_error_t d_rc = fs_router_dtor(rt);
      return fortran_serde_error_keep(rc, d_rc);
    }
    return fortran_serde_error_from_c_orm((fortran_serde_i32_t)orc);
  }
  rc = fortran_serde_handle_resolve(*io_hrouter,
                                    FORTRAN_SERDE_HTAG_HYDRATE_ROUTER, &raw);
  if (rc != FORTRAN_SERDE_OK) {
    return rc;
  }
  rt = (struct fs_hydrate_router *)raw;
  if (op == 1) {
    struct fs_struct_meta *sm = NULL;
    size_t i;
    rc = fs_get_struct_meta(hmeta_or_habst, &sm);
    if (rc != FORTRAN_SERDE_OK) {
      return rc;
    }
    for (i = 0u; i < rt->count; i++) {
      if (rt->entries[i].query_hash == query_hash) {
        rt->entries[i].hmeta = hmeta_or_habst;
        return FORTRAN_SERDE_OK;
      }
    }
    if (rt->count >= rt->cap) {
      size_t ncap = (rt->cap == 0u) ? 8u : (rt->cap * 2u);
      void *ne = NULL;
      rc = fortran_serde_realloc(rt->entries,
                                 ncap * sizeof(struct fs_router_entry), &ne);
      if (rc != FORTRAN_SERDE_OK) {
        return rc;
      }
      rt->entries = (struct fs_router_entry *)ne;
      rt->cap = ncap;
    }
    rt->entries[rt->count].query_hash = query_hash;
    rt->entries[rt->count].hmeta = hmeta_or_habst;
    rt->count++;
    return FORTRAN_SERDE_OK;
  }
  if (op == 2) {
    size_t i;
    fortran_serde_i32_t matched_meta = 0;
    char *jstr = NULL;
    void *araw = NULL;
    c_orm_error_t orc;
    c_orm_error_t frc;
    for (i = 0u; i < rt->count; i++) {
      if (rt->entries[i].query_hash == query_hash) {
        matched_meta = rt->entries[i].hmeta;
        break;
      }
    }
    if (matched_meta <= 0) {
      return FORTRAN_SERDE_ERROR_NOT_FOUND;
    }
    rc = fortran_serde_handle_resolve(
        hmeta_or_habst, FORTRAN_SERDE_HTAG_ABSTRACT_STRUCT, &araw);
    if (rc != FORTRAN_SERDE_OK) {
      return rc;
    }
    orc = cdd_c_abstract_struct_to_json((const cdd_c_abstract_struct_t *)araw,
                                        &jstr);
    if (orc != C_ORM_OK) {
      return fortran_serde_error_from_c_orm((fortran_serde_i32_t)orc);
    }
    rc = fortran_serde_struct_from_json_str(
        matched_meta, jstr, (fortran_serde_u32_t)strlen(jstr), out_base, hrec);
    frc = c_orm_free(jstr);
    return fortran_serde_error_keep(
        rc, fortran_serde_error_from_c_orm((fortran_serde_i32_t)frc));
  }
  if (op == 3) {
    return fortran_serde_handle_release(*io_hrouter);
  }
  return FORTRAN_SERDE_ERROR_INVALID_ARGUMENT;
}
