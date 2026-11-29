/**
 * @file fortran_serde_enum.c
 * @brief Pillar 3 — To/Fro Enum & Str implementation wrapping `../cdd-c`'s
 * `EnumMembers`, `cdd_serde_resolve_enum_member_name`, and `cdd_enum_info`.
 */

/* clang-format off */
#include "fortran_serde_internal.h"
#include "fortran_serde_enum.h"
#include "c_cdd/memory.h"
#include <ctype.h>
#include <string.h>
/* clang-format on */

/** @brief Maximum globally registered enum descriptors. */
#define FS_MAX_ENUM_REGISTRY 64

/**
 * @brief Concrete runtime enum reflection descriptor (`ENUM_META`).
 */
struct fs_enum_meta {
  /** @brief Heap-allocated enum type name. */
  char *name;
  /** @brief `../cdd-c` enum member + alias + case-rule container. */
  struct EnumMembers em;
  /** @brief Parallel array of integer enumerator values (`em.size` length). */
  fortran_serde_i32_t *values;
  /** @brief Parallel array of cached resolved wire names (`em.size` length). */
  char **wire_cache;
  /** @brief Capacity of `values` and `wire_cache`. */
  size_t val_cap;
  /** @brief Non-zero for ASCII case-insensitive deserialization matching. */
  int case_insensitive;
  /** @brief Synchronized `cdd_enum_variant_info` array for `cdd_reflect`. */
  struct cdd_enum_variant_info *rtti_vars;
  /** @brief Synchronized `cdd_enum_info` descriptor for `cdd_reflect`. */
  struct cdd_enum_info rtti_info;
};

/** @brief Global registry of named enum descriptors. */
static struct fs_enum_meta *g_enum_reg[FS_MAX_ENUM_REGISTRY];
/** @brief Count of entries in `g_enum_reg`. */
static size_t g_enum_reg_count = 0u;

/**
 * @brief Case-insensitive ASCII string equality helper.
 *
 * @param[in] a First NUL-terminated string.
 * @param[in] b Second NUL-terminated string.
 * @return `FORTRAN_SERDE_OK` if equal ignoring ASCII case, else
 * `FORTRAN_SERDE_ERROR_NOT_FOUND`.
 */
static FORTRAN_SERDE_NO_DISCARD fortran_serde_error_t
fs_ascii_ieq(const char *a, const char *b) {
  while (*a && *b) {
    if (tolower((unsigned char)*a) != tolower((unsigned char)*b)) {
      return FORTRAN_SERDE_ERROR_NOT_FOUND;
    }
    a++;
    b++;
  }
  return (*a == '\0' && *b == '\0') ? FORTRAN_SERDE_OK
                                    : FORTRAN_SERDE_ERROR_NOT_FOUND;
}

/**
 * @brief Destructor freeing a `struct fs_enum_meta *`.
 *
 * @param[in] ptr Enum descriptor pointer.
 * @return `FORTRAN_SERDE_OK`.
 */
static FORTRAN_SERDE_NO_DISCARD fortran_serde_error_t fs_enum_dtor(void *ptr) {
  struct fs_enum_meta *m = (struct fs_enum_meta *)ptr;
  size_t i;
  size_t j;
  cdd_c_error_t em_rc;
  fortran_serde_error_t rc = FORTRAN_SERDE_OK;
  for (i = 0u; i < g_enum_reg_count; i++) {
    if (g_enum_reg[i] == m) {
      g_enum_reg[i] = g_enum_reg[g_enum_reg_count - 1u];
      g_enum_reg[g_enum_reg_count - 1u] = NULL;
      g_enum_reg_count--;
      em_rc = cdd_reflect_clear_registry();
      rc = fortran_serde_error_keep(
          rc, fortran_serde_error_from_cdd((fortran_serde_i32_t)em_rc));
      for (j = 0u; j < g_enum_reg_count; j++) {
        em_rc = cdd_reflect_register_enum(&g_enum_reg[j]->rtti_info);
        rc = fortran_serde_error_keep(
            rc, fortran_serde_error_from_cdd((fortran_serde_i32_t)em_rc));
      }
      break;
    }
  }
  if (m->wire_cache) {
    for (i = 0u; i < m->em.size; i++) {
      rc = fortran_serde_error_keep(rc, fortran_serde_free(m->wire_cache[i]));
    }
  }
  rc = fortran_serde_error_keep(rc, fortran_serde_free(m->wire_cache));
  rc = fortran_serde_error_keep(rc, fortran_serde_free(m->values));
  rc = fortran_serde_error_keep(rc, fortran_serde_free(m->rtti_vars));
  rc = fortran_serde_error_keep(rc, fortran_serde_free(m->name));
  em_rc = enum_members_free(&m->em);
  rc = fortran_serde_error_keep(
      rc, fortran_serde_error_from_cdd((fortran_serde_i32_t)em_rc));
  return fortran_serde_error_keep(rc, fortran_serde_free(m));
}

/**
 * @brief Resolves `henum` into `struct fs_enum_meta *`.
 *
 * @param[in] henum `ENUM_META` handle.
 * @param[out] out_meta Receives `struct fs_enum_meta *`.
 * @return `FORTRAN_SERDE_OK` or handle error code.
 */
static FORTRAN_SERDE_NO_DISCARD fortran_serde_error_t
fs_get_enum(fortran_serde_i32_t henum, struct fs_enum_meta **out_meta) {
  void *raw = NULL;
  fortran_serde_error_t rc =
      fortran_serde_handle_resolve(henum, FORTRAN_SERDE_HTAG_ENUM_META, &raw);
  if (rc != FORTRAN_SERDE_OK) {
    return rc;
  }
  *out_meta = (struct fs_enum_meta *)raw;
  return FORTRAN_SERDE_OK;
}

FORTRAN_SERDE_EXPORT FORTRAN_SERDE_NO_DISCARD fortran_serde_error_t
fortran_serde_enum_create(const char *name, fortran_serde_u32_t name_len,
                          fortran_serde_case_rule_t rename_all_rule,
                          fortran_serde_i32_t case_insensitive,
                          fortran_serde_i32_t *out_henum) {
  void *raw = NULL;
  struct fs_enum_meta *m = NULL;
  fortran_serde_error_t rc;
  cdd_c_error_t cdd_rc;

  if (!out_henum || (name_len > 0u && !name)) {
    return FORTRAN_SERDE_ERROR_NULL_POINTER;
  }
  if ((int)rename_all_rule < (int)FORTRAN_SERDE_CASE_NONE ||
      (int)rename_all_rule > (int)FORTRAN_SERDE_CASE_TRAINCASE) {
    return FORTRAN_SERDE_ERROR_INVALID_ARGUMENT;
  }
  rc = fortran_serde_calloc(1u, sizeof(*m), &raw);
  if (rc != FORTRAN_SERDE_OK) {
    return rc;
  }
  m = (struct fs_enum_meta *)raw;
  cdd_rc = enum_members_init(&m->em);
  if (cdd_rc != CDD_C_SUCCESS) {
    fortran_serde_error_t f_rc = fortran_serde_free(m);
    return fortran_serde_error_keep(
        fortran_serde_error_from_cdd((fortran_serde_i32_t)cdd_rc), f_rc);
  }
  rc = fortran_serde_fstr_to_cstr(name, name_len, &m->name);
  if (rc != FORTRAN_SERDE_OK || m->name[0] == '\0') {
    fortran_serde_error_t d_rc = fs_enum_dtor(m);
    return fortran_serde_error_keep(
        (rc != FORTRAN_SERDE_OK) ? rc : FORTRAN_SERDE_ERROR_INVALID_ARGUMENT,
        d_rc);
  }
  m->em.serde_rename_all = (enum CddSerdeCaseRule)rename_all_rule;
  m->em.serde_other_idx = -1;
  m->case_insensitive = (case_insensitive != 0) ? 1 : 0;
  rc = fortran_serde_handle_register(m, FORTRAN_SERDE_HTAG_ENUM_META, 1,
                                     fs_enum_dtor, out_henum);
  if (rc != FORTRAN_SERDE_OK) {
    fortran_serde_error_t d_rc = fs_enum_dtor(m);
    return fortran_serde_error_keep(rc, d_rc);
  }
  return FORTRAN_SERDE_OK;
}

FORTRAN_SERDE_EXPORT FORTRAN_SERDE_NO_DISCARD fortran_serde_error_t
fortran_serde_enum_free(fortran_serde_i32_t henum) {
  struct fs_enum_meta *m = NULL;
  fortran_serde_error_t rc = fs_get_enum(henum, &m);
  if (rc != FORTRAN_SERDE_OK) {
    return rc;
  }
  return fortran_serde_handle_release(henum);
}

FORTRAN_SERDE_EXPORT FORTRAN_SERDE_NO_DISCARD fortran_serde_error_t
fortran_serde_enum_add_variant(fortran_serde_i32_t henum, const char *ident,
                               fortran_serde_u32_t ident_len,
                               fortran_serde_i32_t int_val,
                               const char *explicit_wire,
                               fortran_serde_u32_t wire_len,
                               fortran_serde_i32_t skip_flag,
                               fortran_serde_i32_t *out_variant_idx) {
  struct fs_enum_meta *m = NULL;
  char *c_ident = NULL;
  char *c_wire = NULL;
  char resolved[256];
  char *cached = NULL;
  size_t idx;
  fortran_serde_error_t rc = fs_get_enum(henum, &m);
  fortran_serde_error_t f1;
  fortran_serde_error_t f2;
  cdd_c_error_t cdd_rc;

  if (rc != FORTRAN_SERDE_OK) {
    return rc;
  }
  rc = fortran_serde_fstr_to_cstr(ident, ident_len, &c_ident);
  if (rc != FORTRAN_SERDE_OK) {
    return rc;
  }
  if (c_ident[0] == '\0') {
    f1 = fortran_serde_free(c_ident);
    return fortran_serde_error_keep(FORTRAN_SERDE_ERROR_INVALID_ARGUMENT, f1);
  }
  if (wire_len > 0u && explicit_wire) {
    rc = fortran_serde_fstr_to_cstr(explicit_wire, wire_len, &c_wire);
    if (rc != FORTRAN_SERDE_OK) {
      f1 = fortran_serde_free(c_ident);
      return fortran_serde_error_keep(rc, f1);
    }
  }
  idx = m->em.size;
  if (idx >= m->val_cap) {
    size_t ncap = (m->val_cap == 0u) ? 8u : (m->val_cap * 2u);
    void *nv = NULL;
    void *nw = NULL;
    rc = fortran_serde_realloc(m->values, ncap * sizeof(*m->values), &nv);
    if (rc == FORTRAN_SERDE_OK) {
      m->values = (fortran_serde_i32_t *)nv;
      rc = fortran_serde_realloc(m->wire_cache, ncap * sizeof(*m->wire_cache),
                                 &nw);
      if (rc == FORTRAN_SERDE_OK) {
        m->wire_cache = (char **)nw;
        m->val_cap = ncap;
      }
    }
    if (rc != FORTRAN_SERDE_OK) {
      f1 = fortran_serde_free(c_wire);
      f2 = fortran_serde_free(c_ident);
      return fortran_serde_error_keep(rc, fortran_serde_error_keep(f1, f2));
    }
  }
  cdd_rc = enum_members_add_ex(&m->em, c_ident,
                               (c_wire && c_wire[0] != '\0') ? c_wire : NULL,
                               skip_flag != 0 ? 1 : 0);
  f1 = fortran_serde_free(c_wire);
  f2 = fortran_serde_free(c_ident);
  if (cdd_rc != CDD_C_SUCCESS) {
    return fortran_serde_error_keep(
        fortran_serde_error_from_cdd((fortran_serde_i32_t)cdd_rc),
        fortran_serde_error_keep(f1, f2));
  }
  cdd_rc = cdd_serde_resolve_enum_member_name(&m->em, idx, resolved,
                                              sizeof(resolved));
  rc = fortran_serde_error_keep(
      fortran_serde_error_from_cdd((fortran_serde_i32_t)cdd_rc),
      fortran_serde_strdup(resolved, &cached));
  if (rc != FORTRAN_SERDE_OK) {
    cdd_c_error_t cf1 = c_cdd_do_free(m->em.members[idx]);
    cdd_c_error_t cf2 = c_cdd_do_free(m->em.serde_names[idx]);
    m->em.members[idx] = NULL;
    m->em.serde_names[idx] = NULL;
    m->em.serde_skip[idx] = 0;
    m->em.size--;
    return fortran_serde_error_keep(
        rc, fortran_serde_error_from_cdd(
                (fortran_serde_i32_t)cdd_c_keep_err(cf1, cf2)));
  }
  m->values[idx] = int_val;
  m->wire_cache[idx] = cached;
  if (out_variant_idx) {
    *out_variant_idx = (fortran_serde_i32_t)(idx + 1u);
  }
  return fortran_serde_error_keep(f1, f2);
}

FORTRAN_SERDE_EXPORT FORTRAN_SERDE_NO_DISCARD fortran_serde_error_t
fortran_serde_enum_add_alias(fortran_serde_i32_t henum,
                             fortran_serde_i32_t variant_idx,
                             const char *alias_str,
                             fortran_serde_u32_t alias_len) {
  struct fs_enum_meta *m = NULL;
  char *calias = NULL;
  fortran_serde_error_t rc = fs_get_enum(henum, &m);
  fortran_serde_error_t f_rc;
  cdd_c_error_t cdd_rc;
  if (rc != FORTRAN_SERDE_OK) {
    return rc;
  }
  if (variant_idx < 1 || (size_t)variant_idx > m->em.size) {
    return FORTRAN_SERDE_ERROR_OUT_OF_RANGE;
  }
  rc = fortran_serde_fstr_to_cstr(alias_str, alias_len, &calias);
  if (rc != FORTRAN_SERDE_OK) {
    return rc;
  }
  if (calias[0] == '\0') {
    f_rc = fortran_serde_free(calias);
    return fortran_serde_error_keep(FORTRAN_SERDE_ERROR_INVALID_ARGUMENT, f_rc);
  }
  cdd_rc = enum_member_add_alias(&m->em, (size_t)(variant_idx - 1), calias);
  f_rc = fortran_serde_free(calias);
  return fortran_serde_error_keep(
      fortran_serde_error_from_cdd((fortran_serde_i32_t)cdd_rc), f_rc);
}

FORTRAN_SERDE_EXPORT FORTRAN_SERDE_NO_DISCARD fortran_serde_error_t
fortran_serde_enum_set_other_fallback(fortran_serde_i32_t henum,
                                      fortran_serde_i32_t variant_idx) {
  struct fs_enum_meta *m = NULL;
  fortran_serde_error_t rc = fs_get_enum(henum, &m);
  if (rc != FORTRAN_SERDE_OK) {
    return rc;
  }
  if (variant_idx == 0) {
    m->em.serde_other_idx = -1;
    return FORTRAN_SERDE_OK;
  }
  if (variant_idx < 1 || (size_t)variant_idx > m->em.size) {
    return FORTRAN_SERDE_ERROR_OUT_OF_RANGE;
  }
  m->em.serde_other_idx = (int)(variant_idx - 1);
  return FORTRAN_SERDE_OK;
}

FORTRAN_SERDE_EXPORT FORTRAN_SERDE_NO_DISCARD fortran_serde_error_t
fortran_serde_enum_register(fortran_serde_i32_t henum) {
  struct fs_enum_meta *m = NULL;
  void *rv = NULL;
  size_t i;
  size_t slot;
  fortran_serde_error_t rc = fs_get_enum(henum, &m);
  cdd_c_error_t cdd_rc;
  if (rc != FORTRAN_SERDE_OK) {
    return rc;
  }
  slot = g_enum_reg_count;
  for (i = 0u; i < g_enum_reg_count; i++) {
    if (strcmp(g_enum_reg[i]->name, m->name) == 0) {
      slot = i;
      break;
    }
  }
  if (slot >= (size_t)FS_MAX_ENUM_REGISTRY) {
    return FORTRAN_SERDE_ERROR_HANDLE_TABLE_FULL;
  }
  rc = fortran_serde_free(m->rtti_vars);
  m->rtti_vars = NULL;
  if (m->em.size > 0u) {
    rc = fortran_serde_error_keep(
        rc, fortran_serde_calloc(m->em.size, sizeof(*m->rtti_vars), &rv));
    if (rc != FORTRAN_SERDE_OK) {
      return rc;
    }
    m->rtti_vars = (struct cdd_enum_variant_info *)rv;
    for (i = 0u; i < m->em.size; i++) {
      m->rtti_vars[i].name = m->em.members[i];
      m->rtti_vars[i].wire_name = m->wire_cache[i];
      m->rtti_vars[i].value = (int)m->values[i];
      m->rtti_vars[i].skip = m->em.serde_skip[i];
      m->rtti_vars[i].is_other = ((int)i == m->em.serde_other_idx) ? 1 : 0;
      m->rtti_vars[i].aliases =
          m->em.serde_aliases ? (const char *const *)m->em.serde_aliases[i]
                              : NULL;
      m->rtti_vars[i].n_aliases =
          m->em.n_serde_aliases ? m->em.n_serde_aliases[i] : 0u;
    }
  }
  m->rtti_info.name = m->name;
  m->rtti_info.variants = m->rtti_vars;
  m->rtti_info.n_variants = m->em.size;
  m->rtti_info.other_idx = m->em.serde_other_idx;
  cdd_rc = cdd_reflect_register_enum(&m->rtti_info);
  if (cdd_rc != CDD_C_SUCCESS) {
    return fortran_serde_error_from_cdd((fortran_serde_i32_t)cdd_rc);
  }
  g_enum_reg[slot] = m;
  if (slot == g_enum_reg_count) {
    g_enum_reg_count++;
  }
  return FORTRAN_SERDE_OK;
}

FORTRAN_SERDE_EXPORT FORTRAN_SERDE_NO_DISCARD fortran_serde_error_t
fortran_serde_enum_find_by_name(const char *name, fortran_serde_u32_t name_len,
                                fortran_serde_i32_t *out_henum) {
  char *cname = NULL;
  size_t i;
  fortran_serde_error_t rc;
  fortran_serde_error_t f_rc;
  if (!out_henum) {
    return FORTRAN_SERDE_ERROR_NULL_POINTER;
  }
  rc = fortran_serde_fstr_to_cstr(name, name_len, &cname);
  if (rc != FORTRAN_SERDE_OK) {
    return rc;
  }
  for (i = 0u; i < g_enum_reg_count; i++) {
    if (strcmp(g_enum_reg[i]->name, cname) == 0) {
      f_rc = fortran_serde_free(cname);
      rc = fortran_serde_handle_register(
          g_enum_reg[i], FORTRAN_SERDE_HTAG_ENUM_META, 0, NULL, out_henum);
      return fortran_serde_error_keep(rc, f_rc);
    }
  }
  f_rc = fortran_serde_free(cname);
  return fortran_serde_error_keep(FORTRAN_SERDE_ERROR_NOT_FOUND, f_rc);
}

FORTRAN_SERDE_EXPORT FORTRAN_SERDE_NO_DISCARD fortran_serde_error_t
fortran_serde_enum_registry_clear(void) {
  size_t i;
  cdd_c_error_t cdd_rc = cdd_reflect_clear_registry();
  for (i = 0u; i < g_enum_reg_count; i++) {
    g_enum_reg[i] = NULL;
  }
  g_enum_reg_count = 0u;
  return fortran_serde_error_from_cdd((fortran_serde_i32_t)cdd_rc);
}

FORTRAN_SERDE_EXPORT FORTRAN_SERDE_NO_DISCARD fortran_serde_error_t
fortran_serde_enum_variant_info(fortran_serde_i32_t henum,
                                fortran_serde_i32_t variant_idx_1b,
                                fortran_serde_i32_t *out_count,
                                fortran_serde_i32_t *out_int_val,
                                const char **out_wire_ptr,
                                fortran_serde_u32_t *out_wire_len,
                                fortran_serde_i32_t *out_skipped) {
  struct fs_enum_meta *m = NULL;
  fortran_serde_error_t rc = fs_get_enum(henum, &m);
  if (rc != FORTRAN_SERDE_OK) {
    return rc;
  }
  if (out_count) {
    *out_count = (fortran_serde_i32_t)m->em.size;
  }
  if (variant_idx_1b == 0) {
    return FORTRAN_SERDE_OK;
  }
  if (variant_idx_1b < 1 || (size_t)variant_idx_1b > m->em.size) {
    return FORTRAN_SERDE_ERROR_OUT_OF_RANGE;
  }
  if (out_int_val) {
    *out_int_val = m->values[variant_idx_1b - 1];
  }
  if (out_wire_ptr) {
    *out_wire_ptr = m->wire_cache[variant_idx_1b - 1];
  }
  if (out_wire_len) {
    *out_wire_len =
        (fortran_serde_u32_t)strlen(m->wire_cache[variant_idx_1b - 1]);
  }
  if (out_skipped) {
    *out_skipped = (fortran_serde_i32_t)m->em.serde_skip[variant_idx_1b - 1];
  }
  return FORTRAN_SERDE_OK;
}

FORTRAN_SERDE_EXPORT FORTRAN_SERDE_NO_DISCARD fortran_serde_error_t
fortran_serde_enum_to_str_ptr(fortran_serde_i32_t henum,
                              fortran_serde_i32_t int_val, const char **out_ptr,
                              fortran_serde_u32_t *out_len) {
  struct fs_enum_meta *m = NULL;
  size_t i;
  fortran_serde_error_t rc;
  if (!out_ptr || !out_len) {
    return FORTRAN_SERDE_ERROR_NULL_POINTER;
  }
  rc = fs_get_enum(henum, &m);
  if (rc != FORTRAN_SERDE_OK) {
    return rc;
  }
  for (i = 0u; i < m->em.size; i++) {
    if (!m->em.serde_skip[i] && m->values[i] == int_val) {
      *out_ptr = m->wire_cache[i];
      *out_len = (fortran_serde_u32_t)strlen(m->wire_cache[i]);
      return FORTRAN_SERDE_OK;
    }
  }
  return FORTRAN_SERDE_ERROR_UNKNOWN_ENUM_VARIANT;
}

FORTRAN_SERDE_EXPORT FORTRAN_SERDE_NO_DISCARD fortran_serde_error_t
fortran_serde_enum_to_str(fortran_serde_i32_t henum,
                          fortran_serde_i32_t int_val, char *out_fstr,
                          fortran_serde_u32_t fcap,
                          fortran_serde_u32_t *out_len) {
  const char *wptr = NULL;
  fortran_serde_u32_t wlen = 0u;
  fortran_serde_error_t rc =
      fortran_serde_enum_to_str_ptr(henum, int_val, &wptr, &wlen);
  if (rc != FORTRAN_SERDE_OK) {
    return rc;
  }
  return fortran_serde_bytes_to_fstr(wptr, wlen, out_fstr, fcap, out_len);
}

/**
 * @brief Resolves a C wire string against `m` (exact wire -> alias -> optional
 * CI -> `other` fallback).
 *
 * @param[in] m Enum descriptor.
 * @param[in] cstr NUL-terminated candidate wire string.
 * @param[out] out_int_val Receives matched integer value.
 * @return `FORTRAN_SERDE_OK` or `FORTRAN_SERDE_ERROR_UNKNOWN_ENUM_VARIANT`.
 */
static FORTRAN_SERDE_NO_DISCARD fortran_serde_error_t
fs_enum_match_cstr(const struct fs_enum_meta *m, const char *cstr,
                   fortran_serde_i32_t *out_int_val) {
  size_t i;
  size_t a;
  for (i = 0u; i < m->em.size; i++) {
    if (!m->em.serde_skip[i] && strcmp(m->wire_cache[i], cstr) == 0) {
      *out_int_val = m->values[i];
      return FORTRAN_SERDE_OK;
    }
  }
  if (m->em.serde_aliases && m->em.n_serde_aliases) {
    for (i = 0u; i < m->em.size; i++) {
      if (!m->em.serde_skip[i] && m->em.serde_aliases[i]) {
        for (a = 0u; a < m->em.n_serde_aliases[i]; a++) {
          if (strcmp(m->em.serde_aliases[i][a], cstr) == 0) {
            *out_int_val = m->values[i];
            return FORTRAN_SERDE_OK;
          }
        }
      }
    }
  }
  if (m->case_insensitive) {
    for (i = 0u; i < m->em.size; i++) {
      if (!m->em.serde_skip[i]) {
        if (fs_ascii_ieq(m->wire_cache[i], cstr) == FORTRAN_SERDE_OK ||
            fs_ascii_ieq(m->em.members[i], cstr) == FORTRAN_SERDE_OK) {
          *out_int_val = m->values[i];
          return FORTRAN_SERDE_OK;
        }
        if (m->em.serde_aliases && m->em.serde_aliases[i]) {
          for (a = 0u; a < m->em.n_serde_aliases[i]; a++) {
            if (fs_ascii_ieq(m->em.serde_aliases[i][a], cstr) ==
                FORTRAN_SERDE_OK) {
              *out_int_val = m->values[i];
              return FORTRAN_SERDE_OK;
            }
          }
        }
      }
    }
  }
  if (m->em.serde_other_idx >= 0 && !m->em.serde_skip[m->em.serde_other_idx]) {
    *out_int_val = m->values[m->em.serde_other_idx];
    return FORTRAN_SERDE_OK;
  }
  return FORTRAN_SERDE_ERROR_UNKNOWN_ENUM_VARIANT;
}

FORTRAN_SERDE_EXPORT FORTRAN_SERDE_NO_DISCARD fortran_serde_error_t
fortran_serde_enum_from_str(fortran_serde_i32_t henum, const char *str,
                            fortran_serde_u32_t str_len,
                            fortran_serde_i32_t *out_int_val) {
  struct fs_enum_meta *m = NULL;
  char *cstr = NULL;
  fortran_serde_error_t rc;
  fortran_serde_error_t f_rc;
  if (!out_int_val) {
    return FORTRAN_SERDE_ERROR_NULL_POINTER;
  }
  rc = fs_get_enum(henum, &m);
  if (rc != FORTRAN_SERDE_OK) {
    return rc;
  }
  rc = fortran_serde_fstr_to_cstr(str, str_len, &cstr);
  if (rc != FORTRAN_SERDE_OK) {
    return rc;
  }
  rc = fs_enum_match_cstr(m, cstr, out_int_val);
  f_rc = fortran_serde_free(cstr);
  return fortran_serde_error_keep(rc, f_rc);
}

FORTRAN_SERDE_EXPORT FORTRAN_SERDE_NO_DISCARD fortran_serde_error_t
fortran_serde_enum_to_a1(fortran_serde_i32_t henum, fortran_serde_i32_t int_val,
                         fortran_serde_i32_t *out_a1, fortran_serde_u32_t cap,
                         fortran_serde_u32_t *out_len) {
  const char *wptr = NULL;
  fortran_serde_u32_t wlen = 0u;
  fortran_serde_error_t rc =
      fortran_serde_enum_to_str_ptr(henum, int_val, &wptr, &wlen);
  if (rc != FORTRAN_SERDE_OK) {
    return rc;
  }
  return fortran_serde_cstr_to_a1(wptr, out_a1, cap, out_len);
}

FORTRAN_SERDE_EXPORT FORTRAN_SERDE_NO_DISCARD fortran_serde_error_t
fortran_serde_enum_from_a1(fortran_serde_i32_t henum,
                           const fortran_serde_i32_t *a1_codes,
                           fortran_serde_u32_t count,
                           fortran_serde_i32_t *out_int_val) {
  struct fs_enum_meta *m = NULL;
  char *cstr = NULL;
  fortran_serde_error_t rc;
  fortran_serde_error_t f_rc;
  if (!out_int_val) {
    return FORTRAN_SERDE_ERROR_NULL_POINTER;
  }
  rc = fs_get_enum(henum, &m);
  if (rc != FORTRAN_SERDE_OK) {
    return rc;
  }
  rc = fortran_serde_a1_to_cstr(a1_codes, count, &cstr);
  if (rc != FORTRAN_SERDE_OK) {
    return rc;
  }
  rc = fs_enum_match_cstr(m, cstr, out_int_val);
  f_rc = fortran_serde_free(cstr);
  return fortran_serde_error_keep(rc, f_rc);
}

FORTRAN_SERDE_EXPORT FORTRAN_SERDE_NO_DISCARD fortran_serde_error_t
fortran_serde_enum_to_a4(fortran_serde_i32_t henum, fortran_serde_i32_t int_val,
                         fortran_serde_i32_t *out_words,
                         fortran_serde_u32_t byte_cap,
                         fortran_serde_u32_t *out_len) {
  const char *wptr = NULL;
  fortran_serde_u32_t wlen = 0u;
  fortran_serde_error_t rc =
      fortran_serde_enum_to_str_ptr(henum, int_val, &wptr, &wlen);
  if (rc != FORTRAN_SERDE_OK) {
    return rc;
  }
  return fortran_serde_cstr_to_a4(wptr, out_words, byte_cap, out_len);
}

FORTRAN_SERDE_EXPORT FORTRAN_SERDE_NO_DISCARD fortran_serde_error_t
fortran_serde_enum_from_a4(fortran_serde_i32_t henum,
                           const fortran_serde_i32_t *a4_words,
                           fortran_serde_u32_t byte_len,
                           fortran_serde_i32_t *out_int_val) {
  struct fs_enum_meta *m = NULL;
  char *cstr = NULL;
  fortran_serde_error_t rc;
  fortran_serde_error_t f_rc;
  if (!out_int_val) {
    return FORTRAN_SERDE_ERROR_NULL_POINTER;
  }
  rc = fs_get_enum(henum, &m);
  if (rc != FORTRAN_SERDE_OK) {
    return rc;
  }
  rc = fortran_serde_a4_to_cstr(a4_words, byte_len, &cstr);
  if (rc != FORTRAN_SERDE_OK) {
    return rc;
  }
  rc = fs_enum_match_cstr(m, cstr, out_int_val);
  f_rc = fortran_serde_free(cstr);
  return fortran_serde_error_keep(rc, f_rc);
}

FORTRAN_SERDE_EXPORT FORTRAN_SERDE_NO_DISCARD fortran_serde_error_t
fortran_serde_enum_vec_to_str_arr(fortran_serde_i32_t henum,
                                  const fortran_serde_i32_t *int_vals,
                                  fortran_serde_i32_t count, char *out_str_arr,
                                  fortran_serde_u32_t elem_stride) {
  fortran_serde_i32_t i;
  if (count < 0 || elem_stride == 0u) {
    return FORTRAN_SERDE_ERROR_INVALID_ARGUMENT;
  }
  if (count > 0 && (!int_vals || !out_str_arr)) {
    return FORTRAN_SERDE_ERROR_NULL_POINTER;
  }
  for (i = 0; i < count; i++) {
    fortran_serde_error_t rc = fortran_serde_enum_to_str(
        henum, int_vals[i], out_str_arr + ((size_t)i * (size_t)elem_stride),
        elem_stride, NULL);
    if (rc != FORTRAN_SERDE_OK) {
      return rc;
    }
  }
  return FORTRAN_SERDE_OK;
}

FORTRAN_SERDE_EXPORT FORTRAN_SERDE_NO_DISCARD fortran_serde_error_t
fortran_serde_enum_vec_from_str_arr(fortran_serde_i32_t henum,
                                    const char *str_arr,
                                    fortran_serde_u32_t elem_stride,
                                    fortran_serde_i32_t count,
                                    fortran_serde_i32_t *out_int_vals) {
  fortran_serde_i32_t i;
  if (count < 0 || elem_stride == 0u) {
    return FORTRAN_SERDE_ERROR_INVALID_ARGUMENT;
  }
  if (count > 0 && (!str_arr || !out_int_vals)) {
    return FORTRAN_SERDE_ERROR_NULL_POINTER;
  }
  for (i = 0; i < count; i++) {
    fortran_serde_error_t rc = fortran_serde_enum_from_str(
        henum, str_arr + ((size_t)i * (size_t)elem_stride), elem_stride,
        &out_int_vals[i]);
    if (rc != FORTRAN_SERDE_OK) {
      return rc;
    }
  }
  return FORTRAN_SERDE_OK;
}

FORTRAN_SERDE_EXPORT FORTRAN_SERDE_NO_DISCARD fortran_serde_error_t
fortran_serde_enum_to_json_val(fortran_serde_i32_t henum,
                               fortran_serde_i32_t int_val,
                               fortran_serde_i32_t as_int,
                               fortran_serde_i32_t *out_hval) {
  const char *wptr = NULL;
  fortran_serde_u32_t wlen = 0u;
  fortran_serde_error_t rc;
  if (!out_hval) {
    return FORTRAN_SERDE_ERROR_NULL_POINTER;
  }
  rc = fortran_serde_enum_to_str_ptr(henum, int_val, &wptr, &wlen);
  if (rc != FORTRAN_SERDE_OK) {
    return rc;
  }
  if (as_int != 0) {
    return fortran_serde_json_new_i32(int_val, out_hval);
  }
  return fortran_serde_json_new_str(wptr, wlen, 1, out_hval);
}

FORTRAN_SERDE_EXPORT FORTRAN_SERDE_NO_DISCARD fortran_serde_error_t
fortran_serde_enum_from_json_val(fortran_serde_i32_t henum,
                                 fortran_serde_i32_t hval,
                                 fortran_serde_i32_t allow_int,
                                 fortran_serde_i32_t *out_int_val) {
  struct fs_enum_meta *m = NULL;
  JSON_Value *jv = NULL;
  fortran_serde_error_t rc;
  if (!out_int_val) {
    return FORTRAN_SERDE_ERROR_NULL_POINTER;
  }
  rc = fs_get_enum(henum, &m);
  if (rc == FORTRAN_SERDE_OK) {
    rc = fs_get_json_val(hval, &jv);
  }
  if (rc != FORTRAN_SERDE_OK) {
    return rc;
  }
  if (jv->type == JSONString) {
    return fs_enum_match_cstr(m, jv->string_val, out_int_val);
  }
  if (allow_int != 0 && jv->type == JSONNumber) {
    fortran_serde_i32_t iv = 0;
    size_t i;
    rc = fortran_serde_json_get_i32(hval, &iv);
    if (rc != FORTRAN_SERDE_OK) {
      return rc;
    }
    for (i = 0u; i < m->em.size; i++) {
      if (!m->em.serde_skip[i] && m->values[i] == iv) {
        *out_int_val = iv;
        return FORTRAN_SERDE_OK;
      }
    }
    if (m->em.serde_other_idx >= 0 &&
        !m->em.serde_skip[m->em.serde_other_idx]) {
      *out_int_val = m->values[m->em.serde_other_idx];
      return FORTRAN_SERDE_OK;
    }
    return FORTRAN_SERDE_ERROR_UNKNOWN_ENUM_VARIANT;
  }
  return FORTRAN_SERDE_ERROR_TYPE_MISMATCH;
}

FORTRAN_SERDE_EXPORT FORTRAN_SERDE_NO_DISCARD fortran_serde_error_t
fortran_serde_enum_to_json_schema(fortran_serde_i32_t henum,
                                  fortran_serde_i32_t as_int,
                                  fortran_serde_i32_t *out_hschema) {
  struct fs_enum_meta *m = NULL;
  JSON_Value *root = NULL;
  JSON_Value *earr = NULL;
  size_t i;
  fortran_serde_error_t rc = fs_get_enum(henum, &m);
  cdd_c_error_t cdd_rc;
  if (!out_hschema) {
    return FORTRAN_SERDE_ERROR_NULL_POINTER;
  }
  if (rc != FORTRAN_SERDE_OK) {
    return rc;
  }
  cdd_rc = cdd_json_value_init_object(&root);
  if (cdd_rc == CDD_C_SUCCESS) {
    cdd_rc = cdd_json_object_set_string(root->object_val, "type",
                                        as_int ? "integer" : "string");
  }
  if (cdd_rc == CDD_C_SUCCESS) {
    cdd_rc = cdd_json_value_init_array(&earr);
  }
  for (i = 0u; i < m->em.size && cdd_rc == CDD_C_SUCCESS; i++) {
    if (!m->em.serde_skip[i]) {
      cdd_rc = as_int ? cdd_json_array_append_int64(earr->array_val,
                                                    (int64_t)m->values[i])
                      : cdd_json_array_append_string(earr->array_val,
                                                     m->wire_cache[i]);
    }
  }
  if (cdd_rc == CDD_C_SUCCESS) {
    cdd_rc = cdd_json_object_set_value(root->object_val, "enum", earr);
    if (cdd_rc == CDD_C_SUCCESS) {
      earr = NULL;
    }
  }
  if (cdd_rc != CDD_C_SUCCESS) {
    cdd_c_error_t f1 = cdd_json_value_free(earr);
    cdd_c_error_t f2 = cdd_json_value_free(root);
    return fortran_serde_error_keep(
        fortran_serde_error_from_cdd((fortran_serde_i32_t)cdd_rc),
        fortran_serde_error_from_cdd(
            (fortran_serde_i32_t)cdd_c_keep_err(f1, f2)));
  }
  return fs_wrap_owned_json(root, out_hschema);
}
