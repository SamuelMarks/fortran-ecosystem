/**
 * @file fortran_serde_struct_patch_form.c
 * @brief Pillar 2 — RFC 7396 Merge Patch diff/apply, RFC 6902 JSON Patch apply,
 * Draft 2020-12 / OpenAPI 3.2 Schema generation, `x-www-form-urlencoded`
 * codecs, and `cdd_c_abstract_struct_t` dynamic dictionary fallback.
 */

/* clang-format off */
#include "fortran_serde_struct_internal.h"
#include "abstract_struct.h"
#include <stdio.h>
#include <string.h>
/* clang-format on */

/**
 * @brief Destructor freeing an owned `cdd_c_abstract_struct_t *`.
 *
 * @param[in] ptr `cdd_c_abstract_struct_t *` pointer.
 * @return `FORTRAN_SERDE_OK` or error code.
 */
static FORTRAN_SERDE_NO_DISCARD fortran_serde_error_t
fs_abst_struct_dtor(void *ptr) {
  cdd_c_abstract_struct_t *as = (cdd_c_abstract_struct_t *)ptr;
  c_orm_error_t orc = cdd_c_abstract_struct_free(as);
  fortran_serde_error_t f_rc = fortran_serde_free(as);
  return fortran_serde_error_keep(
      fortran_serde_error_from_c_orm((fortran_serde_i32_t)orc), f_rc);
}

/**
 * @brief Destructor freeing an owned `cdd_c_abstract_struct_array_t *`.
 *
 * @param[in] ptr `cdd_c_abstract_struct_array_t *` pointer.
 * @return `FORTRAN_SERDE_OK` or error code.
 */
static FORTRAN_SERDE_NO_DISCARD fortran_serde_error_t
fs_abst_array_dtor(void *ptr) {
  cdd_c_abstract_struct_array_t *arr = (cdd_c_abstract_struct_array_t *)ptr;
  c_orm_error_t orc = cdd_c_abstract_struct_array_free(arr);
  fortran_serde_error_t f_rc = fortran_serde_free(arr);
  return fortran_serde_error_keep(
      fortran_serde_error_from_c_orm((fortran_serde_i32_t)orc), f_rc);
}

FORTRAN_SERDE_EXPORT FORTRAN_SERDE_NO_DISCARD fortran_serde_error_t
fortran_serde_struct_diff_merge_patch(fortran_serde_i32_t hmeta,
                                      const void *base_a,
                                      fortran_serde_i32_t hrec_a,
                                      const void *base_b,
                                      fortran_serde_i32_t hrec_b,
                                      fortran_serde_i32_t *out_hpatch) {
  fortran_serde_i32_t ha = 0;
  fortran_serde_i32_t hb = 0;
  JSON_Value *va = NULL;
  JSON_Value *vb = NULL;
  JSON_Object *oa = NULL;
  JSON_Object *ob = NULL;
  JSON_Value *patch_root = NULL;
  JSON_Object *pobj = NULL;
  size_t na = 0u;
  size_t nb = 0u;
  size_t i;
  fortran_serde_error_t rc;
  fortran_serde_error_t r1;
  fortran_serde_error_t r2;

  if (!out_hpatch) {
    return FORTRAN_SERDE_ERROR_NULL_POINTER;
  }
  *out_hpatch = 0;
  rc = fortran_serde_struct_to_json_val(hmeta, base_a, hrec_a, &ha);
  if (rc == FORTRAN_SERDE_OK) {
    rc = fortran_serde_struct_to_json_val(hmeta, base_b, hrec_b, &hb);
  }
  if (rc == FORTRAN_SERDE_OK) {
    rc = fs_get_json_val(ha, &va);
    rc = fortran_serde_error_keep(rc, fs_get_json_val(hb, &vb));
    oa = va->object_val;
    ob = vb->object_val;
    na = oa->count;
    nb = ob->count;
    if (cdd_json_value_init_object(&patch_root) != CDD_C_SUCCESS) {
      rc = FORTRAN_SERDE_ERROR_MEMORY;
    } else {
      pobj = patch_root->object_val;
    }
  }
  for (i = 0u; i < nb && rc == FORTRAN_SERDE_OK; i++) {
    const char *k = ob->names[i];
    JSON_Value *vb_f = ob->values[i];
    JSON_Value *va_f = NULL;
    if (cdd_json_object_get_value(oa, k, &va_f) != CDD_C_SUCCESS ||
        json_value_equals(va_f, vb_f) != CDD_JSON_TRUE) {
      JSON_Value *cloned = NULL;
      if (cdd_json_value_deep_copy(vb_f, &cloned) != CDD_C_SUCCESS ||
          cdd_json_object_set_value(pobj, k, cloned) != CDD_C_SUCCESS) {
        rc = fortran_serde_error_keep(FORTRAN_SERDE_ERROR_MEMORY,
                                      fs_json_val_dtor(cloned));
      }
    }
  }
  for (i = 0u; i < na && rc == FORTRAN_SERDE_OK; i++) {
    const char *k = oa->names[i];
    if (json_object_has_value(ob, k) != CDD_JSON_TRUE) {
      if (cdd_json_object_set_null(pobj, k) != CDD_C_SUCCESS) {
        rc = FORTRAN_SERDE_ERROR_MEMORY;
      }
    }
  }
  if (rc == FORTRAN_SERDE_OK) {
    rc = fs_wrap_owned_json(patch_root, out_hpatch);
  } else {
    rc = fortran_serde_error_keep(rc, fs_json_val_dtor(patch_root));
  }
  r1 = (ha > 0) ? fortran_serde_json_free(ha) : FORTRAN_SERDE_OK;
  r2 = (hb > 0) ? fortran_serde_json_free(hb) : FORTRAN_SERDE_OK;
  return fortran_serde_error_keep(rc, fortran_serde_error_keep(r1, r2));
}

FORTRAN_SERDE_EXPORT FORTRAN_SERDE_NO_DISCARD fortran_serde_error_t
fortran_serde_struct_apply_patch(fortran_serde_i32_t hmeta, void *io_base,
                                 fortran_serde_i32_t hrec,
                                 fortran_serde_i32_t hpatch,
                                 fortran_serde_i32_t is_rfc6902) {
  fortran_serde_i32_t hcur = 0;
  fortran_serde_i32_t hpatched = 0;
  fortran_serde_error_t rc =
      fortran_serde_struct_to_json_val(hmeta, io_base, hrec, &hcur);
  fortran_serde_error_t r1;
  fortran_serde_error_t r2;

  if (rc != FORTRAN_SERDE_OK) {
    return rc;
  }
  rc = is_rfc6902 ? fortran_serde_json_patch_apply(hcur, hpatch, &hpatched)
                  : fortran_serde_json_merge_patch(hcur, hpatch, &hpatched);
  if (rc == FORTRAN_SERDE_OK) {
    rc = fortran_serde_struct_from_json_val(hmeta, hpatched, io_base, hrec);
  }
  r1 = (hpatched > 0) ? fortran_serde_json_free(hpatched) : FORTRAN_SERDE_OK;
  r2 = fortran_serde_json_free(hcur);
  return fortran_serde_error_keep(rc, fortran_serde_error_keep(r1, r2));
}

/**
 * @brief Builds a Draft 2020-12 property schema `JSON_Value *` for field `f`.
 *
 * @param[in] f Field descriptor.
 * @param[out] out_prop Receives newly allocated `JSON_Value *` schema object.
 * @return `FORTRAN_SERDE_OK` or error code.
 */
static FORTRAN_SERDE_NO_DISCARD fortran_serde_error_t
fs_field_to_schema(const struct fs_field_meta *f, JSON_Value **out_prop) {
  JSON_Value *pv = NULL;
  JSON_Object *po = NULL;
  cdd_c_error_t crc;
  fortran_serde_error_t rc = FORTRAN_SERDE_OK;

  if (f->kind == FORTRAN_SERDE_FKIND_ENUM) {
    fortran_serde_i32_t hs = 0;
    rc = fortran_serde_enum_to_json_schema(f->ref_handle, f->enum_as_int, &hs);
    if (rc != FORTRAN_SERDE_OK) {
      return rc;
    }
    return fortran_serde_json_detach_raw(hs, (void **)out_prop);
  }
  if (f->kind == FORTRAN_SERDE_FKIND_STRUCT) {
    fortran_serde_i32_t hs = 0;
    rc = fortran_serde_struct_to_json_schema(f->ref_handle, &hs);
    if (rc != FORTRAN_SERDE_OK) {
      return rc;
    }
    return fortran_serde_json_detach_raw(hs, (void **)out_prop);
  }

  crc = cdd_json_value_init_object(&pv);
  if (crc == CDD_C_SUCCESS) {
    const char *tname = "string";
    po = pv->object_val;
    if (f->kind <= FORTRAN_SERDE_FKIND_I128) {
      tname = "integer";
    } else if (f->kind == FORTRAN_SERDE_FKIND_F32 ||
               f->kind == FORTRAN_SERDE_FKIND_F64) {
      tname = "number";
    } else if (f->kind == FORTRAN_SERDE_FKIND_BOOL) {
      tname = "boolean";
    } else if (f->kind == FORTRAN_SERDE_FKIND_COMPLEX128) {
      tname = "object";
    } else if (f->kind == FORTRAN_SERDE_FKIND_VEC_I32 ||
               f->kind == FORTRAN_SERDE_FKIND_VEC_F64) {
      tname = "array";
    }
    crc = cdd_json_object_set_string(po, "type", tname);
  }
  if (crc == CDD_C_SUCCESS && f->has_min) {
    crc = cdd_json_object_set_number(
        po, f->excl_min ? "exclusiveMinimum" : "minimum", f->min_val);
  }
  if (crc == CDD_C_SUCCESS && f->has_max) {
    crc = cdd_json_object_set_number(
        po, f->excl_max ? "exclusiveMaximum" : "maximum", f->max_val);
  }
  if (crc == CDD_C_SUCCESS && f->has_min_len) {
    const char *k =
        (f->kind >= FORTRAN_SERDE_FKIND_VEC_I32) ? "minItems" : "minLength";
    crc = cdd_json_object_set_int64(po, k, (int64_t)f->min_len);
  }
  if (crc == CDD_C_SUCCESS && f->has_max_len) {
    const char *k =
        (f->kind >= FORTRAN_SERDE_FKIND_VEC_I32) ? "maxItems" : "maxLength";
    crc = cdd_json_object_set_int64(po, k, (int64_t)f->max_len);
  }
  if (crc == CDD_C_SUCCESS && f->unique_items) {
    crc = cdd_json_object_set_boolean(po, "uniqueItems", 1);
  }
  if (crc == CDD_C_SUCCESS && f->pattern) {
    crc = cdd_json_object_set_string(po, "pattern", f->pattern);
  }
  if (crc != CDD_C_SUCCESS) {
    fortran_serde_error_t d_rc = fs_json_val_dtor(pv);
    return fortran_serde_error_keep(
        fortran_serde_error_from_cdd((fortran_serde_i32_t)crc), d_rc);
  }
  *out_prop = pv;
  return FORTRAN_SERDE_OK;
}

FORTRAN_SERDE_EXPORT FORTRAN_SERDE_NO_DISCARD fortran_serde_error_t
fortran_serde_struct_to_json_schema(fortran_serde_i32_t hmeta,
                                    fortran_serde_i32_t *out_hschema) {
  struct fs_struct_meta *smeta = NULL;
  JSON_Value *root = NULL;
  JSON_Object *robj = NULL;
  JSON_Value *props_val = NULL;
  JSON_Object *pobj = NULL;
  JSON_Value *req_val = NULL;
  JSON_Array *rarr = NULL;
  size_t i;
  cdd_c_error_t crc;
  fortran_serde_error_t rc;

  if (!out_hschema) {
    return FORTRAN_SERDE_ERROR_NULL_POINTER;
  }
  *out_hschema = 0;
  rc = fs_get_struct_meta(hmeta, &smeta);
  if (rc != FORTRAN_SERDE_OK) {
    return rc;
  }
  crc = cdd_json_value_init_object(&root);
  if (crc == CDD_C_SUCCESS) {
    robj = root->object_val;
    crc = cdd_json_object_set_string(robj, "title", smeta->name);
  }
  if (crc == CDD_C_SUCCESS) {
    crc = cdd_json_object_set_string(robj, "type", "object");
  }
  if (crc == CDD_C_SUCCESS) {
    crc = cdd_json_object_set_boolean(robj, "additionalProperties",
                                      smeta->deny_unknown ? 0 : 1);
  }
  if (crc == CDD_C_SUCCESS) {
    crc = cdd_json_value_init_object(&props_val);
  }
  if (crc == CDD_C_SUCCESS) {
    pobj = props_val->object_val;
    crc = cdd_json_value_init_array(&req_val);
  }
  if (crc == CDD_C_SUCCESS) {
    rarr = req_val->array_val;
  }
  if (crc != CDD_C_SUCCESS) {
    rc = fortran_serde_error_from_cdd((fortran_serde_i32_t)crc);
  }
  for (i = 0u; i < smeta->n_fields && rc == FORTRAN_SERDE_OK; i++) {
    const struct fs_field_meta *f = &smeta->fields[i];
    JSON_Value *fprop = NULL;
    if (f->skip_ser && f->skip_de) {
      continue;
    }
    rc = fs_field_to_schema(f, &fprop);
    if (rc == FORTRAN_SERDE_OK) {
      if (cdd_json_object_set_value(pobj, f->ser_wire, fprop) !=
          CDD_C_SUCCESS) {
        rc = fortran_serde_error_keep(FORTRAN_SERDE_ERROR_MEMORY,
                                      fs_json_val_dtor(fprop));
      } else if (f->required && !f->is_nullable && !f->default_json) {
        if (cdd_json_array_append_string(rarr, f->ser_wire) != CDD_C_SUCCESS) {
          rc = FORTRAN_SERDE_ERROR_MEMORY;
        }
      }
    }
  }
  if (rc == FORTRAN_SERDE_OK) {
    if (cdd_json_object_set_value(robj, "properties", props_val) ==
        CDD_C_SUCCESS) {
      props_val = NULL;
    } else {
      rc = FORTRAN_SERDE_ERROR_MEMORY;
    }
  }
  if (rc == FORTRAN_SERDE_OK) {
    if (cdd_json_object_set_value(robj, "required", req_val) == CDD_C_SUCCESS) {
      req_val = NULL;
    } else {
      rc = FORTRAN_SERDE_ERROR_MEMORY;
    }
  }
  if (rc != FORTRAN_SERDE_OK) {
    fortran_serde_error_t r1 = fs_json_val_dtor(props_val);
    fortran_serde_error_t r2 = fs_json_val_dtor(req_val);
    fortran_serde_error_t r3 = fs_json_val_dtor(root);
    return fortran_serde_error_keep(
        rc, fortran_serde_error_keep(r1, fortran_serde_error_keep(r2, r3)));
  }
  return fs_wrap_owned_json(root, out_hschema);
}

/**
 * @brief Appends a percent-encoded RFC 3986 form token onto a dynamic buffer.
 *
 * @param[in,out] buf_p Pointer to heap buffer.
 * @param[in,out] len_p Current byte length.
 * @param[in,out] cap_p Current byte capacity.
 * @param[in] s Raw string to percent-encode.
 * @return `FORTRAN_SERDE_OK` or `FORTRAN_SERDE_ERROR_MEMORY`.
 */
static FORTRAN_SERDE_NO_DISCARD fortran_serde_error_t
fs_url_append_enc(char **buf_p, size_t *len_p, size_t *cap_p, const char *s) {
  static const char hex[] = "0123456789ABCDEF";
  size_t need = *len_p + strlen(s) * 3u + 4u;
  if (need > *cap_p) {
    size_t ncap = (*cap_p == 0u) ? 128u : (*cap_p * 2u);
    void *nb = NULL;
    fortran_serde_error_t rc;
    while (ncap < need) {
      ncap *= 2u;
    }
    rc = fortran_serde_realloc(*buf_p, ncap, &nb);
    if (rc != FORTRAN_SERDE_OK) {
      return rc;
    }
    *buf_p = (char *)nb;
    *cap_p = ncap;
  }
  while (*s) {
    unsigned char ch = (unsigned char)*s++;
    if ((ch >= 'A' && ch <= 'Z') || (ch >= 'a' && ch <= 'z') ||
        (ch >= '0' && ch <= '9') || ch == '-' || ch == '_' || ch == '.' ||
        ch == '~') {
      (*buf_p)[(*len_p)++] = (char)ch;
    } else if (ch == ' ') {
      (*buf_p)[(*len_p)++] = '+';
    } else {
      (*buf_p)[(*len_p)++] = '%';
      (*buf_p)[(*len_p)++] = hex[(ch >> 4) & 0xFu];
      (*buf_p)[(*len_p)++] = hex[ch & 0xFu];
    }
  }
  (*buf_p)[*len_p] = '\0';
  return FORTRAN_SERDE_OK;
}

/**
 * @brief Decodes a percent-encoded substring `[s, s + len)` into a C string.
 *
 * @param[in] s Source encoded slice.
 * @param[in] len Slice length.
 * @param[out] out_dec Receives newly allocated decoded C string.
 * @return `FORTRAN_SERDE_OK`, `FORTRAN_SERDE_ERROR_PARSE`, or OOM.
 */
static FORTRAN_SERDE_NO_DISCARD fortran_serde_error_t
fs_url_decode_slice(const char *s, size_t len, char **out_dec) {
  void *raw = NULL;
  char *dst = NULL;
  size_t i = 0u;
  size_t o = 0u;
  fortran_serde_error_t rc = fortran_serde_malloc(len + 1u, &raw);
  if (rc != FORTRAN_SERDE_OK) {
    return rc;
  }
  dst = (char *)raw;
  while (i < len) {
    if (s[i] == '+') {
      dst[o++] = ' ';
      i++;
    } else if (s[i] == '%') {
      int hi = -1;
      int lo = -1;
      if (i + 2u >= len) {
        fortran_serde_error_t f_rc = fortran_serde_free(dst);
        return fortran_serde_error_keep(FORTRAN_SERDE_ERROR_PARSE, f_rc);
      }
      if (s[i + 1u] >= '0' && s[i + 1u] <= '9') {
        hi = s[i + 1u] - '0';
      } else if (s[i + 1u] >= 'A' && s[i + 1u] <= 'F') {
        hi = s[i + 1u] - 'A' + 10;
      } else if (s[i + 1u] >= 'a' && s[i + 1u] <= 'f') {
        hi = s[i + 1u] - 'a' + 10;
      }
      if (s[i + 2u] >= '0' && s[i + 2u] <= '9') {
        lo = s[i + 2u] - '0';
      } else if (s[i + 2u] >= 'A' && s[i + 2u] <= 'F') {
        lo = s[i + 2u] - 'A' + 10;
      } else if (s[i + 2u] >= 'a' && s[i + 2u] <= 'f') {
        lo = s[i + 2u] - 'a' + 10;
      }
      if (hi < 0 || lo < 0) {
        fortran_serde_error_t f_rc = fortran_serde_free(dst);
        return fortran_serde_error_keep(FORTRAN_SERDE_ERROR_PARSE, f_rc);
      }
      dst[o++] = (char)((hi << 4) | lo);
      i += 3u;
    } else {
      dst[o++] = s[i++];
    }
  }
  dst[o] = '\0';
  *out_dec = dst;
  return FORTRAN_SERDE_OK;
}

FORTRAN_SERDE_EXPORT FORTRAN_SERDE_NO_DISCARD fortran_serde_error_t
fortran_serde_struct_to_form_urlencoded(
    fortran_serde_i32_t hmeta, const void *base_ptr, fortran_serde_i32_t hrec,
    char *out_fstr, fortran_serde_u32_t fcap, fortran_serde_u32_t *out_len) {
  fortran_serde_i32_t hv = 0;
  JSON_Value *jval = NULL;
  JSON_Object *jobj = NULL;
  size_t cnt = 0u;
  size_t i;
  char *buf = NULL;
  size_t blen = 0u;
  size_t bcap = 0u;
  int first = 1;
  fortran_serde_error_t rc =
      fortran_serde_struct_to_json_val(hmeta, base_ptr, hrec, &hv);
  fortran_serde_error_t r1;
  fortran_serde_error_t r2;

  if (rc != FORTRAN_SERDE_OK) {
    return rc;
  }
  rc = fs_get_json_val(hv, &jval);
  jobj = jval->object_val;
  cnt = jobj->count;
  for (i = 0u; i < cnt && rc == FORTRAN_SERDE_OK; i++) {
    const char *k = jobj->names[i];
    JSON_Value *cv = jobj->values[i];
    JSON_Value_Type jt = json_value_get_type(cv);
    char *ser_num = NULL;
    if (jt == JSONNull) {
      continue;
    }
    if (!first) {
      buf[blen++] = '&';
      buf[blen] = '\0';
    }
    first = 0;
    rc = fs_url_append_enc(&buf, &blen, &bcap, k);
    if (rc == FORTRAN_SERDE_OK) {
      buf[blen++] = '=';
      buf[blen] = '\0';
      if (jt == JSONString) {
        rc = fs_url_append_enc(&buf, &blen, &bcap, cv->string_val);
      } else if (cdd_json_serialize_to_string(cv, &ser_num) == CDD_C_SUCCESS) {
        rc = fs_url_append_enc(&buf, &blen, &bcap, ser_num);
        rc =
            fortran_serde_error_keep(rc, fortran_serde_json_free_cstr(ser_num));
      } else {
        rc = FORTRAN_SERDE_ERROR_MEMORY;
      }
    }
  }
  if (rc == FORTRAN_SERDE_OK) {
    rc = fortran_serde_cstr_to_fstr(buf ? buf : "", out_fstr, fcap, out_len);
  }
  r1 = fortran_serde_free(buf);
  r2 = fortran_serde_json_free(hv);
  return fortran_serde_error_keep(rc, fortran_serde_error_keep(r1, r2));
}

FORTRAN_SERDE_EXPORT FORTRAN_SERDE_NO_DISCARD fortran_serde_error_t
fortran_serde_struct_from_form_urlencoded(fortran_serde_i32_t hmeta,
                                          const char *form_str,
                                          fortran_serde_u32_t form_len,
                                          void *out_base,
                                          fortran_serde_i32_t hrec) {
  struct fs_struct_meta *smeta = NULL;
  char *cform = NULL;
  JSON_Value *root = NULL;
  JSON_Object *jobj = NULL;
  fortran_serde_i32_t hv = 0;
  const char *p = NULL;
  fortran_serde_error_t rc = fs_get_struct_meta(hmeta, &smeta);
  fortran_serde_error_t r1;
  fortran_serde_error_t r2;

  if (rc != FORTRAN_SERDE_OK) {
    return rc;
  }
  rc = fortran_serde_fstr_to_cstr(form_str, form_len, &cform);
  if (rc != FORTRAN_SERDE_OK) {
    return rc;
  }
  if (cdd_json_value_init_object(&root) != CDD_C_SUCCESS) {
    r2 = fortran_serde_free(cform);
    return fortran_serde_error_keep(FORTRAN_SERDE_ERROR_MEMORY, r2);
  }
  jobj = root->object_val;
  p = (cform[0] == '?') ? (cform + 1) : cform;
  while (*p && rc == FORTRAN_SERDE_OK) {
    const char *amp = strchr(p, '&');
    size_t pair_len = amp ? (size_t)(amp - p) : strlen(p);
    if (pair_len > 0u) {
      const char *eq = (const char *)memchr(p, '=', pair_len);
      char *dk = NULL;
      char *dv = NULL;
      size_t klen = eq ? (size_t)(eq - p) : pair_len;
      size_t vlen = eq ? (pair_len - klen - 1u) : 0u;
      rc = fs_url_decode_slice(p, klen, &dk);
      if (rc == FORTRAN_SERDE_OK) {
        rc = fs_url_decode_slice(eq ? (eq + 1) : "", vlen, &dv);
      }
      if (rc == FORTRAN_SERDE_OK) {
        size_t fidx = 0u;
        JSON_Value *parsed_v = NULL;
        int as_str = 1;
        if (fs_find_field_by_wire(smeta, dk, 0, &fidx) == FORTRAN_SERDE_OK) {
          fortran_serde_field_kind_t fk = smeta->fields[fidx].kind;
          if (fk <= FORTRAN_SERDE_FKIND_BOOL ||
              (fk == FORTRAN_SERDE_FKIND_ENUM &&
               smeta->fields[fidx].enum_as_int)) {
            as_str = 0;
          }
        }
        if (!as_str && cdd_json_parse_string(dv, &parsed_v) == CDD_C_SUCCESS) {
          if (cdd_json_object_set_value(jobj, dk, parsed_v) != CDD_C_SUCCESS) {
            rc = fortran_serde_error_keep(FORTRAN_SERDE_ERROR_MEMORY,
                                          fs_json_val_dtor(parsed_v));
          }
        } else {
          r1 = fs_json_val_dtor(parsed_v);
          if (!as_str) {
            rc = fortran_serde_error_keep(FORTRAN_SERDE_ERROR_PARSE, r1);
          } else if (cdd_json_object_set_string(jobj, dk, dv) !=
                     CDD_C_SUCCESS) {
            rc = FORTRAN_SERDE_ERROR_MEMORY;
          }
        }
      }
      r1 = fortran_serde_free(dv);
      r2 = fortran_serde_free(dk);
      rc = fortran_serde_error_keep(rc, fortran_serde_error_keep(r1, r2));
    }
    p = amp ? (amp + 1) : (p + pair_len);
  }
  if (rc == FORTRAN_SERDE_OK) {
    rc = fs_wrap_owned_json(root, &hv);
    root = NULL;
    if (rc == FORTRAN_SERDE_OK) {
      rc = fortran_serde_struct_from_json_val(hmeta, hv, out_base, hrec);
      r1 = fortran_serde_json_free(hv);
      rc = fortran_serde_error_keep(rc, r1);
    }
  } else {
    r1 = fs_json_val_dtor(root);
    rc = fortran_serde_error_keep(rc, r1);
  }
  r2 = fortran_serde_free(cform);
  return fortran_serde_error_keep(rc, r2);
}

FORTRAN_SERDE_EXPORT FORTRAN_SERDE_NO_DISCARD fortran_serde_error_t
fortran_serde_abstract_create(fortran_serde_i32_t is_array,
                              fortran_serde_i32_t *out_habst) {
  void *raw = NULL;
  fortran_serde_error_t rc;
  c_orm_error_t orc;
  if (!out_habst) {
    return FORTRAN_SERDE_ERROR_NULL_POINTER;
  }
  *out_habst = 0;
  if (is_array) {
    cdd_c_abstract_struct_array_t *arr = NULL;
    rc = fortran_serde_calloc(1u, sizeof(*arr), &raw);
    if (rc != FORTRAN_SERDE_OK) {
      return rc;
    }
    arr = (cdd_c_abstract_struct_array_t *)raw;
    orc = cdd_c_abstract_struct_array_init(arr, 4u);
    if (orc != C_ORM_OK) {
      fortran_serde_error_t f_rc = fortran_serde_free(arr);
      return fortran_serde_error_keep(
          fortran_serde_error_from_c_orm((fortran_serde_i32_t)orc), f_rc);
    }
    rc = fortran_serde_handle_register(arr, FORTRAN_SERDE_HTAG_ABSTRACT_ARRAY,
                                       1, fs_abst_array_dtor, out_habst);
    if (rc != FORTRAN_SERDE_OK) {
      return fortran_serde_error_keep(rc, fs_abst_array_dtor(arr));
    }
    return FORTRAN_SERDE_OK;
  }
  {
    cdd_c_abstract_struct_t *as = NULL;
    rc = fortran_serde_calloc(1u, sizeof(*as), &raw);
    if (rc != FORTRAN_SERDE_OK) {
      return rc;
    }
    as = (cdd_c_abstract_struct_t *)raw;
    orc = cdd_c_abstract_struct_init(as);
    rc = fortran_serde_error_keep(
        fortran_serde_error_from_c_orm((fortran_serde_i32_t)orc),
        fortran_serde_handle_register(as, FORTRAN_SERDE_HTAG_ABSTRACT_STRUCT, 1,
                                      fs_abst_struct_dtor, out_habst));
    if (rc != FORTRAN_SERDE_OK) {
      return fortran_serde_error_keep(rc, fs_abst_struct_dtor(as));
    }
    return FORTRAN_SERDE_OK;
  }
}

FORTRAN_SERDE_EXPORT FORTRAN_SERDE_NO_DISCARD fortran_serde_error_t
fortran_serde_abstract_free(fortran_serde_i32_t habst) {
  fortran_serde_handle_tag_t tag = FORTRAN_SERDE_HTAG_ANY;
  fortran_serde_error_t rc =
      fortran_serde_handle_inspect(habst, &tag, NULL, NULL);
  if (rc != FORTRAN_SERDE_OK) {
    return rc;
  }
  if (tag != FORTRAN_SERDE_HTAG_ABSTRACT_STRUCT &&
      tag != FORTRAN_SERDE_HTAG_ABSTRACT_ARRAY) {
    return FORTRAN_SERDE_ERROR_BAD_HANDLE_TAG;
  }
  return fortran_serde_handle_release(habst);
}

FORTRAN_SERDE_EXPORT FORTRAN_SERDE_NO_DISCARD fortran_serde_error_t
fortran_serde_abstract_kv(fortran_serde_i32_t habst, fortran_serde_i32_t is_set,
                          const char *key, fortran_serde_u32_t key_len,
                          fortran_serde_i32_t *io_vtype,
                          fortran_serde_i64_t *io_i64, double *io_f64,
                          char *io_str, fortran_serde_u32_t str_cap_or_len,
                          fortran_serde_u32_t *out_str_len) {
  void *raw = NULL;
  cdd_c_abstract_struct_t *as = NULL;
  char *ckey = NULL;
  fortran_serde_error_t rc;
  fortran_serde_error_t f_rc;

  if (!io_vtype) {
    return FORTRAN_SERDE_ERROR_NULL_POINTER;
  }
  rc = fortran_serde_handle_resolve(habst, FORTRAN_SERDE_HTAG_ABSTRACT_STRUCT,
                                    &raw);
  if (rc != FORTRAN_SERDE_OK) {
    return rc;
  }
  as = (cdd_c_abstract_struct_t *)raw;
  rc = fortran_serde_fstr_to_cstr(key, key_len, &ckey);
  if (rc != FORTRAN_SERDE_OK) {
    return rc;
  }
  if (is_set) {
    cdd_c_variant_t v;
    char *sval = NULL;
    c_orm_error_t orc;
    fortran_serde_error_t fs_s = FORTRAN_SERDE_OK;
    memset(&v, 0, sizeof(v));
    if (*io_vtype == 0) {
      v.type = CDD_C_VARIANT_TYPE_NULL;
    } else if (*io_vtype == 1) {
      if (!io_i64) {
        f_rc = fortran_serde_free(ckey);
        return fortran_serde_error_keep(FORTRAN_SERDE_ERROR_NULL_POINTER, f_rc);
      }
      v.type = CDD_C_VARIANT_TYPE_INT;
      v.value.i_val = (c_orm_int64_t)(*io_i64);
    } else if (*io_vtype == 2) {
      if (!io_f64) {
        f_rc = fortran_serde_free(ckey);
        return fortran_serde_error_keep(FORTRAN_SERDE_ERROR_NULL_POINTER, f_rc);
      }
      v.type = CDD_C_VARIANT_TYPE_FLOAT;
      v.value.f_val = *io_f64;
    } else if (*io_vtype == 3) {
      rc = fortran_serde_fstr_to_cstr(io_str, str_cap_or_len, &sval);
      if (rc != FORTRAN_SERDE_OK) {
        f_rc = fortran_serde_free(ckey);
        return fortran_serde_error_keep(rc, f_rc);
      }
      v.type = CDD_C_VARIANT_TYPE_STRING;
      v.value.s_val = sval;
    } else {
      f_rc = fortran_serde_free(ckey);
      return fortran_serde_error_keep(FORTRAN_SERDE_ERROR_INVALID_ARGUMENT,
                                      f_rc);
    }
    orc = cdd_c_abstract_set(as, ckey, &v);
    fs_s = fortran_serde_free(sval);
    f_rc = fortran_serde_free(ckey);
    return fortran_serde_error_keep(
        fortran_serde_error_from_c_orm((fortran_serde_i32_t)orc),
        fortran_serde_error_keep(fs_s, f_rc));
  }
  {
    cdd_c_variant_t *found = NULL;
    c_orm_error_t orc = cdd_c_abstract_get(as, ckey, &found);
    f_rc = fortran_serde_free(ckey);
    if (orc != C_ORM_OK) {
      return fortran_serde_error_keep(FORTRAN_SERDE_ERROR_NOT_FOUND, f_rc);
    }
    *io_vtype = (fortran_serde_i32_t)found->type;
    if (found->type == CDD_C_VARIANT_TYPE_INT && io_i64) {
      *io_i64 = (fortran_serde_i64_t)found->value.i_val;
    } else if (found->type == CDD_C_VARIANT_TYPE_FLOAT && io_f64) {
      *io_f64 = found->value.f_val;
    } else if (found->type == CDD_C_VARIANT_TYPE_STRING) {
      rc = fortran_serde_cstr_to_fstr(found->value.s_val, io_str,
                                      str_cap_or_len, out_str_len);
    }
    return fortran_serde_error_keep(rc, f_rc);
  }
}

FORTRAN_SERDE_EXPORT FORTRAN_SERDE_NO_DISCARD fortran_serde_error_t
fortran_serde_abstract_array_op(fortran_serde_i32_t habst_arr,
                                fortran_serde_i32_t mode,
                                fortran_serde_i32_t idx_or_item,
                                fortran_serde_i32_t *out_val) {
  void *raw_arr = NULL;
  cdd_c_abstract_struct_array_t *arr = NULL;
  fortran_serde_error_t rc = fortran_serde_handle_resolve(
      habst_arr, FORTRAN_SERDE_HTAG_ABSTRACT_ARRAY, &raw_arr);
  if (rc != FORTRAN_SERDE_OK) {
    return rc;
  }
  arr = (cdd_c_abstract_struct_array_t *)raw_arr;
  if (mode == 0) {
    void *raw_item = NULL;
    cdd_c_abstract_struct_t copy_s;
    c_orm_error_t orc;
    rc = fortran_serde_handle_resolve(
        idx_or_item, FORTRAN_SERDE_HTAG_ABSTRACT_STRUCT, &raw_item);
    if (rc != FORTRAN_SERDE_OK) {
      return rc;
    }
    memset(&copy_s, 0, sizeof(copy_s));
    orc = cdd_c_abstract_struct_deep_copy(
        &copy_s, (const cdd_c_abstract_struct_t *)raw_item);
    if (orc == C_ORM_OK) {
      orc = cdd_c_abstract_struct_array_append(arr, &copy_s);
      if (orc != C_ORM_OK) {
        c_orm_error_t ign = cdd_c_abstract_struct_free(&copy_s);
        return fortran_serde_error_keep(
            fortran_serde_error_from_c_orm((fortran_serde_i32_t)orc),
            fortran_serde_error_from_c_orm((fortran_serde_i32_t)ign));
      }
    }
    return fortran_serde_error_from_c_orm((fortran_serde_i32_t)orc);
  }
  if (!out_val) {
    return FORTRAN_SERDE_ERROR_NULL_POINTER;
  }
  if (mode == 1) {
    *out_val = (fortran_serde_i32_t)arr->count;
    return FORTRAN_SERDE_OK;
  }
  if (mode == 2) {
    if (idx_or_item < 1 || (size_t)idx_or_item > arr->count) {
      return FORTRAN_SERDE_ERROR_OUT_OF_RANGE;
    }
    return fortran_serde_handle_register(&arr->items[idx_or_item - 1],
                                         FORTRAN_SERDE_HTAG_ABSTRACT_STRUCT, 0,
                                         NULL, out_val);
  }
  return FORTRAN_SERDE_ERROR_INVALID_ARGUMENT;
}

FORTRAN_SERDE_EXPORT FORTRAN_SERDE_NO_DISCARD fortran_serde_error_t
fortran_serde_abstract_json(fortran_serde_i32_t *io_habst,
                            fortran_serde_i32_t to_json, char *io_json,
                            fortran_serde_u32_t json_cap_or_len,
                            fortran_serde_u32_t *out_len) {
  if (!io_habst) {
    return FORTRAN_SERDE_ERROR_NULL_POINTER;
  }
  if (to_json) {
    fortran_serde_handle_tag_t tag = FORTRAN_SERDE_HTAG_ANY;
    void *raw = NULL;
    char *jstr = NULL;
    c_orm_error_t orc;
    fortran_serde_error_t rc =
        fortran_serde_handle_inspect(*io_habst, &tag, NULL, NULL);
    fortran_serde_error_t f_rc;
    if (rc != FORTRAN_SERDE_OK) {
      return rc;
    }
    if (tag == FORTRAN_SERDE_HTAG_ABSTRACT_STRUCT) {
      rc = fortran_serde_handle_resolve(
          *io_habst, FORTRAN_SERDE_HTAG_ABSTRACT_STRUCT, &raw);
      orc = cdd_c_abstract_struct_to_json((const cdd_c_abstract_struct_t *)raw,
                                          &jstr);
    } else if (tag == FORTRAN_SERDE_HTAG_ABSTRACT_ARRAY) {
      rc = fortran_serde_handle_resolve(
          *io_habst, FORTRAN_SERDE_HTAG_ABSTRACT_ARRAY, &raw);
      orc = cdd_c_abstract_struct_array_to_json(
          (const cdd_c_abstract_struct_array_t *)raw, &jstr);
    } else {
      return FORTRAN_SERDE_ERROR_BAD_HANDLE_TAG;
    }
    if (orc != C_ORM_OK) {
      return fortran_serde_error_from_c_orm((fortran_serde_i32_t)orc);
    }
    rc = fortran_serde_cstr_to_fstr(jstr, io_json, json_cap_or_len, out_len);
    f_rc =
        fortran_serde_error_from_c_orm((fortran_serde_i32_t)c_orm_free(jstr));
    return fortran_serde_error_keep(rc, f_rc);
  }
  {
    char *cjson = NULL;
    void *raw = NULL;
    cdd_c_abstract_struct_t *as = NULL;
    fortran_serde_error_t rc;
    fortran_serde_error_t f_rc;
    c_orm_error_t orc;
    *io_habst = 0;
    rc = fortran_serde_fstr_to_cstr(io_json, json_cap_or_len, &cjson);
    if (rc != FORTRAN_SERDE_OK) {
      return rc;
    }
    rc = fortran_serde_calloc(1u, sizeof(*as), &raw);
    if (rc != FORTRAN_SERDE_OK) {
      f_rc = fortran_serde_free(cjson);
      return fortran_serde_error_keep(rc, f_rc);
    }
    as = (cdd_c_abstract_struct_t *)raw;
    orc = cdd_c_abstract_struct_from_json(cjson, as);
    f_rc = fortran_serde_free(cjson);
    if (orc != C_ORM_OK) {
      fortran_serde_error_t d_rc = fs_abst_struct_dtor(as);
      return fortran_serde_error_keep(FORTRAN_SERDE_ERROR_PARSE,
                                      fortran_serde_error_keep(f_rc, d_rc));
    }
    rc = fortran_serde_handle_register(as, FORTRAN_SERDE_HTAG_ABSTRACT_STRUCT,
                                       1, fs_abst_struct_dtor, io_habst);
    if (rc != FORTRAN_SERDE_OK) {
      return fortran_serde_error_keep(
          rc, fortran_serde_error_keep(f_rc, fs_abst_struct_dtor(as)));
    }
    return f_rc;
  }
}
