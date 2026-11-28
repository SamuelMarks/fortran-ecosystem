/**
 * @file fortran_serde_struct_meta.c
 * @brief Pillar 2 & Pillar 4 shared runtime struct/record reflection descriptor
 * (`STRUCT_META`), slot-bound legacy/SOA record binding (`RECORD_BINDING`), and
 * field address/null/count resolution engine.
 */

/* clang-format off */
#include "fortran_serde_struct_internal.h"
#include <string.h>
/* clang-format on */

/** @brief Maximum globally registered struct descriptors. */
#define FS_STRUCT_REG_CAP 64

/** @brief Global named struct registry table. */
static struct fs_struct_meta *g_struct_registry[FS_STRUCT_REG_CAP];
/** @brief Active count in `g_struct_registry`. */
static size_t g_struct_reg_count = 0u;

/**
 * @brief Computes effective `ser_wire` and `de_wire` names for field `f` in
 * `smeta` using `../cdd-c`'s `cdd_serde_transform_case`.
 *
 * @param[in] smeta Enclosing struct descriptor.
 * @param[in,out] f Field descriptor to update.
 * @return `FORTRAN_SERDE_OK` or error code.
 */
static FORTRAN_SERDE_NO_DISCARD fortran_serde_error_t fs_recompute_field_wires(
    const struct fs_struct_meta *smeta, struct fs_field_meta *f) {
  char base_ident[256];
  char ser_tmp[256];
  char de_tmp[256];
  const char *pre = smeta->prefix ? smeta->prefix : "";
  const char *suf = smeta->suffix ? smeta->suffix : "";
  enum CddSerdeCaseRule ser_rule =
      (smeta->rename_all_ser >= 0)
          ? (enum CddSerdeCaseRule)smeta->rename_all_ser
          : (enum CddSerdeCaseRule)smeta->rename_all;
  enum CddSerdeCaseRule de_rule =
      (smeta->rename_all_de >= 0) ? (enum CddSerdeCaseRule)smeta->rename_all_de
                                  : (enum CddSerdeCaseRule)smeta->rename_all;
  fortran_serde_error_t rc;
  fortran_serde_error_t f1;
  fortran_serde_error_t f2;

  if (strlen(pre) + strlen(f->name) + strlen(suf) >= sizeof(base_ident)) {
    return FORTRAN_SERDE_ERROR_OVERFLOW;
  }
  strcpy(base_ident, pre);
  strcat(base_ident, f->name);
  strcat(base_ident, suf);

  if (f->explicit_ser) {
    strncpy(ser_tmp, f->explicit_ser, sizeof(ser_tmp) - 1u);
    ser_tmp[sizeof(ser_tmp) - 1u] = '\0';
    rc = FORTRAN_SERDE_OK;
  } else {
    rc = fortran_serde_error_from_cdd(
        (fortran_serde_i32_t)cdd_serde_transform_case(
            base_ident, ser_rule, ser_tmp, sizeof(ser_tmp)));
  }
  if (f->explicit_de) {
    strncpy(de_tmp, f->explicit_de, sizeof(de_tmp) - 1u);
    de_tmp[sizeof(de_tmp) - 1u] = '\0';
  } else if (f->explicit_ser && smeta->rename_all_de < 0) {
    strncpy(de_tmp, f->explicit_ser, sizeof(de_tmp) - 1u);
    de_tmp[sizeof(de_tmp) - 1u] = '\0';
  } else {
    rc = fortran_serde_error_keep(
        rc, fortran_serde_error_from_cdd(
                (fortran_serde_i32_t)cdd_serde_transform_case(
                    base_ident, de_rule, de_tmp, sizeof(de_tmp))));
  }

  f1 = fortran_serde_free(f->ser_wire);
  f2 = fortran_serde_free(f->de_wire);
  f->ser_wire = NULL;
  f->de_wire = NULL;
  rc =
      fortran_serde_error_keep(rc, fortran_serde_strdup(ser_tmp, &f->ser_wire));
  if (rc == FORTRAN_SERDE_OK) {
    rc = fortran_serde_strdup(de_tmp, &f->de_wire);
  }
  return fortran_serde_error_keep(rc, fortran_serde_error_keep(f1, f2));
}

/**
 * @brief Frees all heap allocations inside a single `struct fs_field_meta`.
 *
 * @param[in,out] f Field metadata entry.
 * @return `FORTRAN_SERDE_OK` or error code.
 */
static FORTRAN_SERDE_NO_DISCARD fortran_serde_error_t
fs_free_field_meta(struct fs_field_meta *f) {
  size_t i;
  fortran_serde_error_t rc = FORTRAN_SERDE_OK;
  for (i = 0u; i < f->n_aliases; i++) {
    rc = fortran_serde_error_keep(rc, fortran_serde_free(f->aliases[i]));
  }
  rc = fortran_serde_error_keep(rc, fortran_serde_free(f->aliases));
  rc = fortran_serde_error_keep(rc, fortran_serde_free(f->name));
  rc = fortran_serde_error_keep(rc, fortran_serde_free(f->explicit_ser));
  rc = fortran_serde_error_keep(rc, fortran_serde_free(f->explicit_de));
  rc = fortran_serde_error_keep(rc, fortran_serde_free(f->ser_wire));
  rc = fortran_serde_error_keep(rc, fortran_serde_free(f->de_wire));
  rc = fortran_serde_error_keep(rc, fortran_serde_free(f->default_json));
  rc = fortran_serde_error_keep(rc, fortran_serde_free(f->pattern));
  rc = fortran_serde_error_keep(rc, fortran_serde_free(f->fk_table));
  rc = fortran_serde_error_keep(rc, fortran_serde_free(f->fk_col));
  return rc;
}

/**
 * @brief Destroys a raw `struct fs_struct_meta *` allocation.
 *
 * @param[in] smeta Struct metadata pointer.
 * @return `FORTRAN_SERDE_OK` or error code.
 */
static FORTRAN_SERDE_NO_DISCARD fortran_serde_error_t
fs_struct_destroy_raw(struct fs_struct_meta *smeta) {
  size_t i;
  fortran_serde_error_t rc = FORTRAN_SERDE_OK;
  for (i = 0u; i < smeta->n_fields; i++) {
    rc = fortran_serde_error_keep(rc, fs_free_field_meta(&smeta->fields[i]));
  }
  rc = fortran_serde_error_keep(rc, fortran_serde_free(smeta->fields));
  rc = fortran_serde_error_keep(rc, fortran_serde_free(smeta->name));
  rc = fortran_serde_error_keep(rc, fortran_serde_free(smeta->prefix));
  rc = fortran_serde_error_keep(rc, fortran_serde_free(smeta->suffix));
  rc = fortran_serde_error_keep(rc, fortran_serde_free(smeta->tag_field));
  rc = fortran_serde_error_keep(rc, fortran_serde_free(smeta));
  return rc;
}

/**
 * @brief Handle destructor for `HTAG_STRUCT_META` (unregisters if present).
 *
 * @param[in] ptr `struct fs_struct_meta *` pointer.
 * @return `FORTRAN_SERDE_OK` or error code.
 */
static FORTRAN_SERDE_NO_DISCARD fortran_serde_error_t
fs_struct_handle_dtor(void *ptr) {
  struct fs_struct_meta *smeta = (struct fs_struct_meta *)ptr;
  size_t i;
  for (i = 0u; i < g_struct_reg_count; i++) {
    if (g_struct_registry[i] == smeta) {
      g_struct_registry[i] = g_struct_registry[g_struct_reg_count - 1u];
      g_struct_registry[g_struct_reg_count - 1u] = NULL;
      g_struct_reg_count--;
      break;
    }
  }
  smeta->is_registered = 0;
  return fs_struct_destroy_raw(smeta);
}

/**
 * @brief Handle destructor for `HTAG_RECORD_BINDING`.
 *
 * @param[in] ptr `struct fs_record_binding *` pointer.
 * @return `FORTRAN_SERDE_OK` or error code.
 */
static FORTRAN_SERDE_NO_DISCARD fortran_serde_error_t
fs_record_handle_dtor(void *ptr) {
  struct fs_record_binding *rec = (struct fs_record_binding *)ptr;
  fortran_serde_error_t r1 = fortran_serde_free(rec->slots);
  return fortran_serde_error_keep(r1, fortran_serde_free(rec));
}

FORTRAN_SERDE_NO_DISCARD fortran_serde_error_t fs_get_struct_meta(
    fortran_serde_i32_t hmeta, struct fs_struct_meta **out_meta) {
  void *raw = NULL;
  fortran_serde_error_t rc =
      fortran_serde_handle_resolve(hmeta, FORTRAN_SERDE_HTAG_STRUCT_META, &raw);
  if (rc != FORTRAN_SERDE_OK) {
    return rc;
  }
  *out_meta = (struct fs_struct_meta *)raw;
  return FORTRAN_SERDE_OK;
}

FORTRAN_SERDE_NO_DISCARD fortran_serde_error_t fs_get_record_binding(
    fortran_serde_i32_t hrec, struct fs_record_binding **out_rec) {
  void *raw = NULL;
  fortran_serde_error_t rc = fortran_serde_handle_resolve(
      hrec, FORTRAN_SERDE_HTAG_RECORD_BINDING, &raw);
  if (rc != FORTRAN_SERDE_OK) {
    return rc;
  }
  *out_rec = (struct fs_record_binding *)raw;
  return FORTRAN_SERDE_OK;
}

FORTRAN_SERDE_NO_DISCARD fortran_serde_error_t fs_resolve_field_ptrs(
    const struct fs_struct_meta *smeta, size_t field_idx0, const void *base_ptr,
    const struct fs_record_binding *rec, size_t row_idx, void **out_data_ptr,
    size_t *out_cap, fortran_serde_i32_t **out_null_ptr,
    fortran_serde_i32_t **out_count_ptr) {
  const struct fs_field_meta *f = &smeta->fields[field_idx0];
  union {
    const void *cp;
    void *mp;
  } u;

  if (rec) {
    const struct fs_slot_entry *sl;
    if (field_idx0 >= rec->n_slots || !rec->slots[field_idx0].data_ptr) {
      return FORTRAN_SERDE_ERROR_NULL_POINTER;
    }
    sl = &rec->slots[field_idx0];
    *out_data_ptr =
        (void *)((char *)sl->data_ptr + (row_idx * sl->soa_elem_stride));
    *out_cap =
        (sl->cap_or_len > 0u)
            ? sl->cap_or_len
            : ((f->fixed_count > 0) ? (size_t)f->fixed_count : f->byte_size);
    *out_null_ptr =
        sl->null_flag_ptr
            ? (sl->null_flag_ptr + (sl->soa_elem_stride > 0u ? row_idx : 0u))
            : NULL;
    *out_count_ptr = sl->count_ptr;
    return FORTRAN_SERDE_OK;
  }
  if (!base_ptr) {
    return FORTRAN_SERDE_ERROR_NULL_POINTER;
  }
  u.cp = base_ptr;
  *out_data_ptr = (void *)((char *)u.mp + f->byte_offset);
  *out_cap = (f->fixed_count > 0) ? (size_t)f->fixed_count : f->byte_size;
  *out_null_ptr =
      (f->null_flag_offset >= 0)
          ? (fortran_serde_i32_t *)(void *)((char *)u.mp +
                                            (size_t)f->null_flag_offset)
          : NULL;
  *out_count_ptr =
      (f->count_offset >= 0)
          ? (fortran_serde_i32_t *)(void *)((char *)u.mp +
                                            (size_t)f->count_offset)
          : NULL;
  return FORTRAN_SERDE_OK;
}

FORTRAN_SERDE_NO_DISCARD fortran_serde_error_t fs_ci_equal(const char *a,
                                                           const char *b) {
  while (*a && *b) {
    unsigned char ca = (unsigned char)*a;
    unsigned char cb = (unsigned char)*b;
    if (ca >= 'A' && ca <= 'Z') {
      ca = (unsigned char)(ca + ('a' - 'A'));
    }
    if (cb >= 'A' && cb <= 'Z') {
      cb = (unsigned char)(cb + ('a' - 'A'));
    }
    if (ca != cb) {
      return FORTRAN_SERDE_ERROR_NOT_FOUND;
    }
    a++;
    b++;
  }
  return (*a == '\0' && *b == '\0') ? FORTRAN_SERDE_OK
                                    : FORTRAN_SERDE_ERROR_NOT_FOUND;
}

FORTRAN_SERDE_NO_DISCARD fortran_serde_error_t
fs_find_field_by_wire(const struct fs_struct_meta *smeta, const char *wire_key,
                      int case_insensitive, size_t *out_idx0) {
  size_t i;
  size_t a;
  for (i = 0u; i < smeta->n_fields; i++) {
    const struct fs_field_meta *f = &smeta->fields[i];
    if (strcmp(f->de_wire, wire_key) == 0 ||
        strcmp(f->ser_wire, wire_key) == 0 || strcmp(f->name, wire_key) == 0) {
      *out_idx0 = i;
      return FORTRAN_SERDE_OK;
    }
    for (a = 0u; a < f->n_aliases; a++) {
      if (strcmp(f->aliases[a], wire_key) == 0) {
        *out_idx0 = i;
        return FORTRAN_SERDE_OK;
      }
    }
  }
  if (case_insensitive) {
    for (i = 0u; i < smeta->n_fields; i++) {
      const struct fs_field_meta *f = &smeta->fields[i];
      if (fs_ci_equal(f->de_wire, wire_key) == FORTRAN_SERDE_OK ||
          fs_ci_equal(f->ser_wire, wire_key) == FORTRAN_SERDE_OK ||
          fs_ci_equal(f->name, wire_key) == FORTRAN_SERDE_OK) {
        *out_idx0 = i;
        return FORTRAN_SERDE_OK;
      }
      for (a = 0u; a < f->n_aliases; a++) {
        if (fs_ci_equal(f->aliases[a], wire_key) == FORTRAN_SERDE_OK) {
          *out_idx0 = i;
          return FORTRAN_SERDE_OK;
        }
      }
    }
  }
  return FORTRAN_SERDE_ERROR_NOT_FOUND;
}

FORTRAN_SERDE_EXPORT FORTRAN_SERDE_NO_DISCARD fortran_serde_error_t
fortran_serde_struct_create(const char *name, fortran_serde_u32_t name_len,
                            fortran_serde_u32_t byte_size,
                            fortran_serde_case_rule_t rename_all,
                            fortran_serde_i32_t deny_unknown,
                            fortran_serde_i32_t *out_hmeta) {
  void *raw = NULL;
  struct fs_struct_meta *smeta = NULL;
  fortran_serde_error_t rc;

  if (!out_hmeta || (name_len > 0u && !name)) {
    return FORTRAN_SERDE_ERROR_NULL_POINTER;
  }
  if ((int)rename_all < (int)FORTRAN_SERDE_CASE_NONE ||
      (int)rename_all > (int)FORTRAN_SERDE_CASE_TRAINCASE) {
    return FORTRAN_SERDE_ERROR_INVALID_ARGUMENT;
  }
  rc = fortran_serde_calloc(1u, sizeof(*smeta), &raw);
  if (rc != FORTRAN_SERDE_OK) {
    return rc;
  }
  smeta = (struct fs_struct_meta *)raw;
  rc = fortran_serde_fstr_to_cstr(name, name_len, &smeta->name);
  if (rc != FORTRAN_SERDE_OK || smeta->name[0] == '\0') {
    fortran_serde_error_t d_rc = fs_struct_destroy_raw(smeta);
    return fortran_serde_error_keep(
        (rc != FORTRAN_SERDE_OK) ? rc : FORTRAN_SERDE_ERROR_INVALID_ARGUMENT,
        d_rc);
  }
  smeta->byte_size = (size_t)byte_size;
  smeta->rename_all = rename_all;
  smeta->rename_all_ser = -1;
  smeta->rename_all_de = -1;
  smeta->deny_unknown = (deny_unknown != 0) ? 1 : 0;
  rc = fortran_serde_handle_register(smeta, FORTRAN_SERDE_HTAG_STRUCT_META, 1,
                                     fs_struct_handle_dtor, out_hmeta);
  if (rc != FORTRAN_SERDE_OK) {
    fortran_serde_error_t d_rc = fs_struct_destroy_raw(smeta);
    return fortran_serde_error_keep(rc, d_rc);
  }
  return FORTRAN_SERDE_OK;
}

FORTRAN_SERDE_EXPORT FORTRAN_SERDE_NO_DISCARD fortran_serde_error_t
fortran_serde_struct_free(fortran_serde_i32_t hmeta) {
  struct fs_struct_meta *smeta = NULL;
  fortran_serde_error_t rc = fs_get_struct_meta(hmeta, &smeta);
  if (rc != FORTRAN_SERDE_OK) {
    return rc;
  }
  return fortran_serde_handle_release(hmeta);
}

FORTRAN_SERDE_EXPORT FORTRAN_SERDE_NO_DISCARD fortran_serde_error_t
fortran_serde_struct_set_container_opts(
    fortran_serde_i32_t hmeta, fortran_serde_i32_t rename_all_ser,
    fortran_serde_i32_t rename_all_de, const char *prefix,
    fortran_serde_u32_t prefix_len, const char *suffix,
    fortran_serde_u32_t suffix_len, const char *tag_field,
    fortran_serde_u32_t tag_len) {
  struct fs_struct_meta *smeta = NULL;
  size_t i;
  fortran_serde_error_t rc = fs_get_struct_meta(hmeta, &smeta);
  fortran_serde_error_t f_rc;
  if (rc != FORTRAN_SERDE_OK) {
    return rc;
  }
  if (rename_all_ser < -1 ||
      rename_all_ser > (fortran_serde_i32_t)FORTRAN_SERDE_CASE_TRAINCASE ||
      rename_all_de < -1 ||
      rename_all_de > (fortran_serde_i32_t)FORTRAN_SERDE_CASE_TRAINCASE) {
    return FORTRAN_SERDE_ERROR_INVALID_ARGUMENT;
  }
  smeta->rename_all_ser = rename_all_ser;
  smeta->rename_all_de = rename_all_de;
  f_rc = fortran_serde_free(smeta->prefix);
  smeta->prefix = NULL;
  if (prefix && prefix_len > 0u) {
    rc = fortran_serde_error_keep(
        f_rc, fortran_serde_fstr_to_cstr(prefix, prefix_len, &smeta->prefix));
    if (rc != FORTRAN_SERDE_OK) {
      return rc;
    }
  }
  f_rc = fortran_serde_free(smeta->suffix);
  smeta->suffix = NULL;
  if (suffix && suffix_len > 0u) {
    rc = fortran_serde_error_keep(
        f_rc, fortran_serde_fstr_to_cstr(suffix, suffix_len, &smeta->suffix));
    if (rc != FORTRAN_SERDE_OK) {
      return rc;
    }
  }
  f_rc = fortran_serde_free(smeta->tag_field);
  smeta->tag_field = NULL;
  if (tag_field && tag_len > 0u) {
    rc = fortran_serde_error_keep(
        f_rc,
        fortran_serde_fstr_to_cstr(tag_field, tag_len, &smeta->tag_field));
    if (rc != FORTRAN_SERDE_OK) {
      return rc;
    }
  }
  for (i = 0u; i < smeta->n_fields; i++) {
    rc = fs_recompute_field_wires(smeta, &smeta->fields[i]);
    if (rc != FORTRAN_SERDE_OK) {
      return rc;
    }
  }
  return FORTRAN_SERDE_OK;
}

FORTRAN_SERDE_EXPORT FORTRAN_SERDE_NO_DISCARD fortran_serde_error_t
fortran_serde_struct_add_field(fortran_serde_i32_t hmeta, const char *name,
                               fortran_serde_u32_t name_len,
                               fortran_serde_field_kind_t kind,
                               fortran_serde_u32_t byte_offset,
                               fortran_serde_u32_t byte_size,
                               fortran_serde_i32_t required,
                               fortran_serde_i32_t *out_field_idx) {
  struct fs_struct_meta *smeta = NULL;
  struct fs_field_meta *f = NULL;
  size_t idx;
  fortran_serde_error_t rc = fs_get_struct_meta(hmeta, &smeta);
  if (rc != FORTRAN_SERDE_OK) {
    return rc;
  }
  if ((int)kind < (int)FORTRAN_SERDE_FKIND_I8 ||
      (int)kind > (int)FORTRAN_SERDE_FKIND_VEC_F64) {
    return FORTRAN_SERDE_ERROR_INVALID_ARGUMENT;
  }
  idx = smeta->n_fields;
  if (idx >= smeta->field_cap) {
    size_t new_cap = (smeta->field_cap == 0u) ? 8u : (smeta->field_cap * 2u);
    void *nf = NULL;
    rc = fortran_serde_realloc(smeta->fields,
                               new_cap * sizeof(struct fs_field_meta), &nf);
    if (rc != FORTRAN_SERDE_OK) {
      return rc;
    }
    smeta->fields = (struct fs_field_meta *)nf;
    smeta->field_cap = new_cap;
  }
  f = &smeta->fields[idx];
  memset(f, 0, sizeof(*f));
  f->kind = kind;
  f->byte_offset = (size_t)byte_offset;
  f->byte_size = (size_t)byte_size;
  f->required = (required != 0) ? 1 : 0;
  f->null_flag_offset = -1;
  f->count_offset = -1;
  rc = fortran_serde_fstr_to_cstr(name, name_len, &f->name);
  if (rc != FORTRAN_SERDE_OK || f->name[0] == '\0') {
    fortran_serde_error_t f_rc = fs_free_field_meta(f);
    return fortran_serde_error_keep(
        (rc != FORTRAN_SERDE_OK) ? rc : FORTRAN_SERDE_ERROR_INVALID_ARGUMENT,
        f_rc);
  }
  rc = fs_recompute_field_wires(smeta, f);
  if (rc != FORTRAN_SERDE_OK) {
    fortran_serde_error_t f_rc = fs_free_field_meta(f);
    return fortran_serde_error_keep(rc, f_rc);
  }
  smeta->n_fields++;
  if (out_field_idx) {
    *out_field_idx = (fortran_serde_i32_t)(idx + 1u);
  }
  return FORTRAN_SERDE_OK;
}

FORTRAN_SERDE_EXPORT FORTRAN_SERDE_NO_DISCARD fortran_serde_error_t
fortran_serde_struct_field_set_serde(
    fortran_serde_i32_t hmeta, fortran_serde_i32_t field_idx,
    const char *ser_rename, fortran_serde_u32_t ser_len, const char *de_rename,
    fortran_serde_u32_t de_len, fortran_serde_i32_t skip_ser,
    fortran_serde_i32_t skip_de, fortran_serde_skip_if_t skip_if,
    fortran_serde_i32_t flatten, fortran_serde_i32_t is_nullable,
    fortran_serde_i32_t null_flag_offset, const char *default_json,
    fortran_serde_u32_t def_len) {
  struct fs_struct_meta *smeta = NULL;
  struct fs_field_meta *f = NULL;
  fortran_serde_error_t rc = fs_get_struct_meta(hmeta, &smeta);
  fortran_serde_error_t f_rc;
  if (rc != FORTRAN_SERDE_OK) {
    return rc;
  }
  if (field_idx < 1 || (size_t)field_idx > smeta->n_fields) {
    return FORTRAN_SERDE_ERROR_OUT_OF_RANGE;
  }
  if ((int)skip_if < 0 || (int)skip_if > (int)FORTRAN_SERDE_SKIP_IF_ZERO) {
    return FORTRAN_SERDE_ERROR_INVALID_ARGUMENT;
  }
  f = &smeta->fields[field_idx - 1];
  f_rc = fortran_serde_free(f->explicit_ser);
  f->explicit_ser = NULL;
  if (ser_rename && ser_len > 0u) {
    rc = fortran_serde_error_keep(
        f_rc,
        fortran_serde_fstr_to_cstr(ser_rename, ser_len, &f->explicit_ser));
    if (rc != FORTRAN_SERDE_OK) {
      return rc;
    }
  }
  f_rc = fortran_serde_free(f->explicit_de);
  f->explicit_de = NULL;
  if (de_rename && de_len > 0u) {
    rc = fortran_serde_error_keep(
        f_rc, fortran_serde_fstr_to_cstr(de_rename, de_len, &f->explicit_de));
    if (rc != FORTRAN_SERDE_OK) {
      return rc;
    }
  }
  f_rc = fortran_serde_free(f->default_json);
  f->default_json = NULL;
  if (default_json && def_len > 0u) {
    rc = fortran_serde_error_keep(
        f_rc,
        fortran_serde_fstr_to_cstr(default_json, def_len, &f->default_json));
    if (rc != FORTRAN_SERDE_OK) {
      return rc;
    }
  }
  f->skip_ser = (skip_ser != 0) ? 1 : 0;
  f->skip_de = (skip_de != 0) ? 1 : 0;
  f->skip_if = skip_if;
  f->flatten = (flatten != 0) ? 1 : 0;
  f->is_nullable = (is_nullable != 0) ? 1 : 0;
  f->null_flag_offset = null_flag_offset;
  return fs_recompute_field_wires(smeta, f);
}

FORTRAN_SERDE_EXPORT FORTRAN_SERDE_NO_DISCARD fortran_serde_error_t
fortran_serde_struct_field_add_alias(fortran_serde_i32_t hmeta,
                                     fortran_serde_i32_t field_idx,
                                     const char *alias_str,
                                     fortran_serde_u32_t alias_len) {
  struct fs_struct_meta *smeta = NULL;
  struct fs_field_meta *f = NULL;
  char *calias = NULL;
  void *na = NULL;
  fortran_serde_error_t rc = fs_get_struct_meta(hmeta, &smeta);
  if (rc != FORTRAN_SERDE_OK) {
    return rc;
  }
  if (field_idx < 1 || (size_t)field_idx > smeta->n_fields) {
    return FORTRAN_SERDE_ERROR_OUT_OF_RANGE;
  }
  rc = fortran_serde_fstr_to_cstr(alias_str, alias_len, &calias);
  if (rc != FORTRAN_SERDE_OK || calias[0] == '\0') {
    fortran_serde_error_t f_rc = fortran_serde_free(calias);
    return fortran_serde_error_keep(
        (rc != FORTRAN_SERDE_OK) ? rc : FORTRAN_SERDE_ERROR_INVALID_ARGUMENT,
        f_rc);
  }
  f = &smeta->fields[field_idx - 1];
  rc = fortran_serde_realloc(f->aliases, (f->n_aliases + 1u) * sizeof(char *),
                             &na);
  if (rc != FORTRAN_SERDE_OK) {
    fortran_serde_error_t f_rc = fortran_serde_free(calias);
    return fortran_serde_error_keep(rc, f_rc);
  }
  f->aliases = (char **)na;
  f->aliases[f->n_aliases++] = calias;
  return FORTRAN_SERDE_OK;
}

FORTRAN_SERDE_EXPORT FORTRAN_SERDE_NO_DISCARD fortran_serde_error_t
fortran_serde_struct_field_set_ref(fortran_serde_i32_t hmeta,
                                   fortran_serde_i32_t field_idx,
                                   fortran_serde_i32_t ref_handle,
                                   fortran_serde_i32_t enum_as_int,
                                   fortran_serde_i32_t fixed_count,
                                   fortran_serde_i32_t count_offset) {
  struct fs_struct_meta *smeta = NULL;
  struct fs_field_meta *f = NULL;
  fortran_serde_error_t rc = fs_get_struct_meta(hmeta, &smeta);
  if (rc != FORTRAN_SERDE_OK) {
    return rc;
  }
  if (field_idx < 1 || (size_t)field_idx > smeta->n_fields) {
    return FORTRAN_SERDE_ERROR_OUT_OF_RANGE;
  }
  if (fixed_count < 0) {
    return FORTRAN_SERDE_ERROR_INVALID_ARGUMENT;
  }
  f = &smeta->fields[field_idx - 1];
  f->ref_handle = ref_handle;
  f->enum_as_int = (enum_as_int != 0) ? 1 : 0;
  f->fixed_count = fixed_count;
  f->count_offset = count_offset;
  return FORTRAN_SERDE_OK;
}

FORTRAN_SERDE_EXPORT FORTRAN_SERDE_NO_DISCARD fortran_serde_error_t
fortran_serde_struct_field_set_constraints(
    fortran_serde_i32_t hmeta, fortran_serde_i32_t field_idx,
    fortran_serde_i32_t has_min, double min_val, fortran_serde_i32_t excl_min,
    fortran_serde_i32_t has_max, double max_val, fortran_serde_i32_t excl_max,
    fortran_serde_i32_t has_min_len, fortran_serde_u32_t min_len,
    fortran_serde_i32_t has_max_len, fortran_serde_u32_t max_len,
    fortran_serde_i32_t unique_items, const char *pattern,
    fortran_serde_u32_t pat_len) {
  struct fs_struct_meta *smeta = NULL;
  struct fs_field_meta *f = NULL;
  fortran_serde_error_t rc = fs_get_struct_meta(hmeta, &smeta);
  fortran_serde_error_t f_rc;
  if (rc != FORTRAN_SERDE_OK) {
    return rc;
  }
  if (field_idx < 1 || (size_t)field_idx > smeta->n_fields) {
    return FORTRAN_SERDE_ERROR_OUT_OF_RANGE;
  }
  f = &smeta->fields[field_idx - 1];
  f->has_min = (has_min != 0) ? 1 : 0;
  f->min_val = min_val;
  f->excl_min = (excl_min != 0) ? 1 : 0;
  f->has_max = (has_max != 0) ? 1 : 0;
  f->max_val = max_val;
  f->excl_max = (excl_max != 0) ? 1 : 0;
  f->has_min_len = (has_min_len != 0) ? 1 : 0;
  f->min_len = (size_t)min_len;
  f->has_max_len = (has_max_len != 0) ? 1 : 0;
  f->max_len = (size_t)max_len;
  f->unique_items = (unique_items != 0) ? 1 : 0;
  f_rc = fortran_serde_free(f->pattern);
  f->pattern = NULL;
  if (pattern && pat_len > 0u) {
    return fortran_serde_error_keep(
        f_rc, fortran_serde_fstr_to_cstr(pattern, pat_len, &f->pattern));
  }
  return f_rc;
}

FORTRAN_SERDE_EXPORT FORTRAN_SERDE_NO_DISCARD fortran_serde_error_t
fortran_serde_struct_field_set_sql(
    fortran_serde_i32_t hmeta, fortran_serde_i32_t field_idx,
    fortran_serde_i32_t is_pk, fortran_serde_i32_t is_unique,
    const char *fk_table, fortran_serde_u32_t fk_tbl_len, const char *fk_col,
    fortran_serde_u32_t fk_col_len) {
  struct fs_struct_meta *smeta = NULL;
  struct fs_field_meta *f = NULL;
  fortran_serde_error_t rc = fs_get_struct_meta(hmeta, &smeta);
  fortran_serde_error_t f1;
  if (rc != FORTRAN_SERDE_OK) {
    return rc;
  }
  if (field_idx < 1 || (size_t)field_idx > smeta->n_fields) {
    return FORTRAN_SERDE_ERROR_OUT_OF_RANGE;
  }
  f = &smeta->fields[field_idx - 1];
  f->is_pk = (is_pk != 0) ? 1 : 0;
  f->is_unique = (is_unique != 0) ? 1 : 0;
  f1 = fortran_serde_free(f->fk_table);
  f->fk_table = NULL;
  if (fk_table && fk_tbl_len > 0u) {
    rc = fortran_serde_error_keep(
        f1, fortran_serde_fstr_to_cstr(fk_table, fk_tbl_len, &f->fk_table));
    if (rc != FORTRAN_SERDE_OK) {
      return rc;
    }
  }
  f1 = fortran_serde_free(f->fk_col);
  f->fk_col = NULL;
  if (fk_col && fk_col_len > 0u) {
    rc = fortran_serde_error_keep(
        f1, fortran_serde_fstr_to_cstr(fk_col, fk_col_len, &f->fk_col));
    if (rc != FORTRAN_SERDE_OK) {
      return rc;
    }
  }
  return FORTRAN_SERDE_OK;
}

FORTRAN_SERDE_EXPORT FORTRAN_SERDE_NO_DISCARD fortran_serde_error_t
fortran_serde_struct_register(fortran_serde_i32_t hmeta) {
  struct fs_struct_meta *smeta = NULL;
  size_t i;
  fortran_serde_error_t rc = fs_get_struct_meta(hmeta, &smeta);
  if (rc != FORTRAN_SERDE_OK) {
    return rc;
  }
  for (i = 0u; i < g_struct_reg_count; i++) {
    if (g_struct_registry[i] == smeta) {
      return FORTRAN_SERDE_OK;
    }
    if (strcmp(g_struct_registry[i]->name, smeta->name) == 0) {
      g_struct_registry[i]->is_registered = 0;
      g_struct_registry[i] = smeta;
      smeta->is_registered = 1;
      return FORTRAN_SERDE_OK;
    }
  }
  if (g_struct_reg_count >= FS_STRUCT_REG_CAP) {
    return FORTRAN_SERDE_ERROR_HANDLE_TABLE_FULL;
  }
  smeta->is_registered = 1;
  g_struct_registry[g_struct_reg_count++] = smeta;
  return FORTRAN_SERDE_OK;
}

FORTRAN_SERDE_EXPORT FORTRAN_SERDE_NO_DISCARD fortran_serde_error_t
fortran_serde_struct_find_by_name(const char *name,
                                  fortran_serde_u32_t name_len,
                                  fortran_serde_i32_t *out_hmeta) {
  char *cname = NULL;
  size_t i;
  fortran_serde_error_t rc;
  fortran_serde_error_t f_rc;
  if (!out_hmeta) {
    return FORTRAN_SERDE_ERROR_NULL_POINTER;
  }
  rc = fortran_serde_fstr_to_cstr(name, name_len, &cname);
  if (rc != FORTRAN_SERDE_OK) {
    return rc;
  }
  for (i = 0u; i < g_struct_reg_count; i++) {
    if (strcmp(g_struct_registry[i]->name, cname) == 0) {
      f_rc = fortran_serde_free(cname);
      rc = fortran_serde_handle_register(g_struct_registry[i],
                                         FORTRAN_SERDE_HTAG_STRUCT_META, 0,
                                         NULL, out_hmeta);
      return fortran_serde_error_keep(rc, f_rc);
    }
  }
  f_rc = fortran_serde_free(cname);
  *out_hmeta = 0;
  return fortran_serde_error_keep(FORTRAN_SERDE_ERROR_NOT_FOUND, f_rc);
}

FORTRAN_SERDE_EXPORT FORTRAN_SERDE_NO_DISCARD fortran_serde_error_t
fortran_serde_struct_registry_clear(void) {
  size_t i;
  for (i = 0u; i < g_struct_reg_count; i++) {
    g_struct_registry[i]->is_registered = 0;
    g_struct_registry[i] = NULL;
  }
  g_struct_reg_count = 0u;
  return FORTRAN_SERDE_OK;
}

FORTRAN_SERDE_EXPORT FORTRAN_SERDE_NO_DISCARD fortran_serde_error_t
fortran_serde_record_create(fortran_serde_i32_t hmeta,
                            fortran_serde_i32_t *out_hrec) {
  struct fs_struct_meta *smeta = NULL;
  void *raw = NULL;
  void *sraw = NULL;
  struct fs_record_binding *rec = NULL;
  fortran_serde_error_t rc;
  if (!out_hrec) {
    return FORTRAN_SERDE_ERROR_NULL_POINTER;
  }
  rc = fs_get_struct_meta(hmeta, &smeta);
  if (rc != FORTRAN_SERDE_OK) {
    return rc;
  }
  rc = fortran_serde_calloc(1u, sizeof(*rec), &raw);
  if (rc != FORTRAN_SERDE_OK) {
    return rc;
  }
  rec = (struct fs_record_binding *)raw;
  rec->hmeta = hmeta;
  rec->n_slots = smeta->n_fields;
  if (rec->n_slots > 0u) {
    rc =
        fortran_serde_calloc(rec->n_slots, sizeof(struct fs_slot_entry), &sraw);
    if (rc != FORTRAN_SERDE_OK) {
      fortran_serde_error_t f_rc = fortran_serde_free(rec);
      return fortran_serde_error_keep(rc, f_rc);
    }
    rec->slots = (struct fs_slot_entry *)sraw;
  }
  rc = fortran_serde_handle_register(rec, FORTRAN_SERDE_HTAG_RECORD_BINDING, 1,
                                     fs_record_handle_dtor, out_hrec);
  if (rc != FORTRAN_SERDE_OK) {
    fortran_serde_error_t d_rc = fs_record_handle_dtor(rec);
    return fortran_serde_error_keep(rc, d_rc);
  }
  return FORTRAN_SERDE_OK;
}

FORTRAN_SERDE_EXPORT FORTRAN_SERDE_NO_DISCARD fortran_serde_error_t
fortran_serde_record_free(fortran_serde_i32_t hrec) {
  struct fs_record_binding *rec = NULL;
  fortran_serde_error_t rc = fs_get_record_binding(hrec, &rec);
  if (rc != FORTRAN_SERDE_OK) {
    return rc;
  }
  return fortran_serde_handle_release(hrec);
}

FORTRAN_SERDE_EXPORT FORTRAN_SERDE_NO_DISCARD fortran_serde_error_t
fortran_serde_record_bind_slot(fortran_serde_i32_t hrec,
                               fortran_serde_i32_t field_idx, void *data_ptr,
                               fortran_serde_u32_t cap_or_len,
                               fortran_serde_u32_t soa_elem_stride,
                               fortran_serde_i32_t *null_flag_ptr,
                               fortran_serde_i32_t *count_ptr) {
  struct fs_record_binding *rec = NULL;
  struct fs_struct_meta *smeta = NULL;
  struct fs_slot_entry *sl = NULL;
  fortran_serde_error_t rc;
  if (!data_ptr) {
    return FORTRAN_SERDE_ERROR_NULL_POINTER;
  }
  rc = fs_get_record_binding(hrec, &rec);
  if (rc == FORTRAN_SERDE_OK) {
    rc = fs_get_struct_meta(rec->hmeta, &smeta);
  }
  if (rc != FORTRAN_SERDE_OK) {
    return rc;
  }
  if (field_idx < 1 || (size_t)field_idx > smeta->n_fields) {
    return FORTRAN_SERDE_ERROR_OUT_OF_RANGE;
  }
  if (smeta->n_fields > rec->n_slots) {
    void *ns = NULL;
    rc = fortran_serde_realloc(
        rec->slots, smeta->n_fields * sizeof(struct fs_slot_entry), &ns);
    if (rc != FORTRAN_SERDE_OK) {
      return rc;
    }
    rec->slots = (struct fs_slot_entry *)ns;
    memset(rec->slots + rec->n_slots, 0,
           (smeta->n_fields - rec->n_slots) * sizeof(struct fs_slot_entry));
    rec->n_slots = smeta->n_fields;
  }
  sl = &rec->slots[field_idx - 1];
  sl->data_ptr = data_ptr;
  sl->cap_or_len = (size_t)cap_or_len;
  sl->soa_elem_stride = (size_t)soa_elem_stride;
  sl->null_flag_ptr = null_flag_ptr;
  sl->count_ptr = count_ptr;
  return FORTRAN_SERDE_OK;
}
