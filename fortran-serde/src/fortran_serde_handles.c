/**
 * @file fortran_serde_handles.c
 * @brief Positive 31-bit tagged generation-counted handle registry
 * implementation.
 *
 * Bit layout inside a 32-bit signed two's complement integer (`0..0x7FFFFFFF`):
 * - Bits `0..15`  (`16` bits): 1-based slot index
 * (`1..FORTRAN_SERDE_HANDLE_CAP`)
 * - Bits `16..20` (`5` bits) : `fortran_serde_handle_tag_t` (`1..13`)
 * - Bits `21..29` (`9` bits) : generation counter (`1..511`, wraps `511 -> 1`)
 * - Bit  `30`     (`1` bit)  : `owns_ptr` (`1` owned root, `0` borrowed view)
 * - Bit  `31`     (`1` bit)  : `0` (sign bit is always zero => `handle > 0`)
 */

/* clang-format off */
#include "fortran_serde_handles.h"
#include <stddef.h>
/* clang-format on */

/**
 * @brief Const-safe pointer union avoiding `-Wcast-qual` on borrowed views.
 */
union fs_slot_ptr {
  /** @brief Mutable owned or borrowed pointer. */
  void *mut_p;
  /** @brief Read-only borrowed pointer. */
  const void *const_p;
};

/**
 * @brief Internal slot entry in the 31-bit tagged handle table.
 */
struct fs_handle_slot {
  /** @brief Stored C pointer (`NULL` when slot is inactive). */
  union fs_slot_ptr u;
  /** @brief Optional destructor callback for owned pointers. */
  fortran_serde_handle_dtor_fn dtor;
  /** @brief Active resource tag (`1..13`). */
  fortran_serde_handle_tag_t tag;
  /** @brief 9-bit generation counter (`1..511`; `0` before first init). */
  fortran_serde_u32_t gen;
  /** @brief `1` if `dtor` owns `u.mut_p`, `0` if borrowed view. */
  int owns_ptr;
  /** @brief `1` when slot holds a live handle, `0` when free. */
  int active;
};

/** @brief Global handle slot table. */
static struct fs_handle_slot g_slots[FORTRAN_SERDE_HANDLE_CAP];

/**
 * @brief Decodes and validates a 31-bit handle into its live slot pointer.
 *
 * @param[in] handle Encoded 31-bit handle.
 * @param[in] expected_tag Expected tag or `FORTRAN_SERDE_HTAG_ANY`.
 * @param[out] out_slot Receives validated slot entry pointer.
 * @return `FORTRAN_SERDE_OK`, `FORTRAN_SERDE_ERROR_INVALID_HANDLE`,
 * `FORTRAN_SERDE_ERROR_STALE_HANDLE`, or `FORTRAN_SERDE_ERROR_BAD_HANDLE_TAG`.
 */
static FORTRAN_SERDE_NO_DISCARD fortran_serde_error_t fs_lookup_slot(
    fortran_serde_i32_t handle, fortran_serde_handle_tag_t expected_tag,
    struct fs_handle_slot **out_slot) {
  fortran_serde_u32_t u;
  fortran_serde_u32_t slot_1b;
  fortran_serde_u32_t h_tag;
  fortran_serde_u32_t h_gen;
  int h_owns;
  struct fs_handle_slot *s;

  if (handle <= 0) {
    return FORTRAN_SERDE_ERROR_INVALID_HANDLE;
  }
  u = (fortran_serde_u32_t)handle;
  slot_1b = u & 0xFFFFu;
  h_tag = (u >> 16) & 0x1Fu;
  h_gen = (u >> 21) & 0x1FFu;
  h_owns = (int)((u >> 30) & 0x1u);

  if (slot_1b < 1u || slot_1b > (fortran_serde_u32_t)FORTRAN_SERDE_HANDLE_CAP ||
      h_gen == 0u || h_tag < (fortran_serde_u32_t)FORTRAN_SERDE_HTAG_JSON_VAL ||
      h_tag > (fortran_serde_u32_t)FORTRAN_SERDE_HTAG_HYDRATE_ROUTER) {
    return FORTRAN_SERDE_ERROR_INVALID_HANDLE;
  }
  s = &g_slots[slot_1b - 1u];
  if (!s->active || s->gen != h_gen) {
    return FORTRAN_SERDE_ERROR_STALE_HANDLE;
  }
  if ((fortran_serde_u32_t)s->tag != h_tag || s->owns_ptr != h_owns) {
    return FORTRAN_SERDE_ERROR_BAD_HANDLE_TAG;
  }
  if (expected_tag != FORTRAN_SERDE_HTAG_ANY && s->tag != expected_tag) {
    return FORTRAN_SERDE_ERROR_BAD_HANDLE_TAG;
  }
  *out_slot = s;
  return FORTRAN_SERDE_OK;
}

/**
 * @brief Retires a validated slot and advances its 9-bit generation (`1..511`).
 *
 * @param[in,out] s Active handle slot to retire.
 * @return `FORTRAN_SERDE_OK`.
 */
static FORTRAN_SERDE_NO_DISCARD fortran_serde_error_t
fs_retire_slot(struct fs_handle_slot *s) {
  s->u.mut_p = NULL;
  s->dtor = NULL;
  s->active = 0;
  s->owns_ptr = 0;
  s->gen = (s->gen >= 511u) ? 1u : (s->gen + 1u);
  return FORTRAN_SERDE_OK;
}

/**
 * @brief Shared internal slot registration helper.
 *
 * @param[in] p Union-wrapped pointer.
 * @param[in] tag Resource tag (`1..13`).
 * @param[in] owns_ptr Non-zero if owned.
 * @param[in] dtor Optional destructor.
 * @param[out] out_handle Receives positive 31-bit handle.
 * @return `FORTRAN_SERDE_OK` or error code.
 */
static FORTRAN_SERDE_NO_DISCARD fortran_serde_error_t fs_register_union(
    union fs_slot_ptr p, fortran_serde_handle_tag_t tag, int owns_ptr,
    fortran_serde_handle_dtor_fn dtor, fortran_serde_i32_t *out_handle) {
  fortran_serde_u32_t i;
  if (!p.const_p || !out_handle) {
    return FORTRAN_SERDE_ERROR_NULL_POINTER;
  }
  if ((int)tag < (int)FORTRAN_SERDE_HTAG_JSON_VAL ||
      (int)tag > (int)FORTRAN_SERDE_HTAG_HYDRATE_ROUTER) {
    *out_handle = 0;
    return FORTRAN_SERDE_ERROR_INVALID_ARGUMENT;
  }
  for (i = 0u; i < (fortran_serde_u32_t)FORTRAN_SERDE_HANDLE_CAP; i++) {
    if (!g_slots[i].active) {
      struct fs_handle_slot *s = &g_slots[i];
      fortran_serde_u32_t owns_bit = (owns_ptr != 0) ? 1u : 0u;
      fortran_serde_u32_t encoded;
      if (s->gen == 0u) {
        s->gen = 1u;
      }
      s->u = p;
      s->dtor = dtor;
      s->tag = tag;
      s->owns_ptr = (int)owns_bit;
      s->active = 1;
      encoded = (owns_bit << 30) | ((s->gen & 0x1FFu) << 21) |
                (((fortran_serde_u32_t)tag & 0x1Fu) << 16) | (i + 1u);
      *out_handle = (fortran_serde_i32_t)encoded;
      return FORTRAN_SERDE_OK;
    }
  }
  *out_handle = 0;
  return FORTRAN_SERDE_ERROR_HANDLE_TABLE_FULL;
}

FORTRAN_SERDE_EXPORT FORTRAN_SERDE_NO_DISCARD fortran_serde_error_t
fortran_serde_handle_register(void *ptr, fortran_serde_handle_tag_t tag,
                              int owns_ptr, fortran_serde_handle_dtor_fn dtor,
                              fortran_serde_i32_t *out_handle) {
  union fs_slot_ptr p;
  p.mut_p = ptr;
  return fs_register_union(p, tag, owns_ptr, dtor, out_handle);
}

FORTRAN_SERDE_EXPORT FORTRAN_SERDE_NO_DISCARD fortran_serde_error_t
fortran_serde_handle_register_const(const void *ptr,
                                    fortran_serde_handle_tag_t tag,
                                    fortran_serde_i32_t *out_handle) {
  union fs_slot_ptr p;
  p.const_p = ptr;
  return fs_register_union(p, tag, 0, NULL, out_handle);
}

FORTRAN_SERDE_EXPORT FORTRAN_SERDE_NO_DISCARD fortran_serde_error_t
fortran_serde_handle_resolve(fortran_serde_i32_t handle,
                             fortran_serde_handle_tag_t expected_tag,
                             void **out_ptr) {
  struct fs_handle_slot *s = NULL;
  fortran_serde_error_t rc;
  if (!out_ptr) {
    return FORTRAN_SERDE_ERROR_NULL_POINTER;
  }
  rc = fs_lookup_slot(handle, expected_tag, &s);
  if (rc != FORTRAN_SERDE_OK) {
    *out_ptr = NULL;
    return rc;
  }
  *out_ptr = s->u.mut_p;
  return FORTRAN_SERDE_OK;
}

FORTRAN_SERDE_EXPORT FORTRAN_SERDE_NO_DISCARD fortran_serde_error_t
fortran_serde_handle_inspect(fortran_serde_i32_t handle,
                             fortran_serde_handle_tag_t *out_tag,
                             fortran_serde_i32_t *out_gen,
                             fortran_serde_i32_t *out_owns) {
  struct fs_handle_slot *s = NULL;
  fortran_serde_error_t rc = fs_lookup_slot(handle, FORTRAN_SERDE_HTAG_ANY, &s);
  if (rc != FORTRAN_SERDE_OK) {
    return rc;
  }
  if (out_tag) {
    *out_tag = s->tag;
  }
  if (out_gen) {
    *out_gen = (fortran_serde_i32_t)s->gen;
  }
  if (out_owns) {
    *out_owns = (fortran_serde_i32_t)s->owns_ptr;
  }
  return FORTRAN_SERDE_OK;
}

FORTRAN_SERDE_EXPORT FORTRAN_SERDE_NO_DISCARD fortran_serde_error_t
fortran_serde_handle_detach(fortran_serde_i32_t handle,
                            fortran_serde_handle_tag_t expected_tag,
                            void **out_ptr) {
  struct fs_handle_slot *s = NULL;
  fortran_serde_error_t rc;
  if (!out_ptr) {
    return FORTRAN_SERDE_ERROR_NULL_POINTER;
  }
  rc = fs_lookup_slot(handle, expected_tag, &s);
  if (rc != FORTRAN_SERDE_OK) {
    *out_ptr = NULL;
    return rc;
  }
  if (!s->owns_ptr) {
    *out_ptr = NULL;
    return FORTRAN_SERDE_ERROR_OWNERSHIP_VIOLATION;
  }
  *out_ptr = s->u.mut_p;
  return fs_retire_slot(s);
}

FORTRAN_SERDE_EXPORT FORTRAN_SERDE_NO_DISCARD fortran_serde_error_t
fortran_serde_handle_release(fortran_serde_i32_t handle) {
  struct fs_handle_slot *s = NULL;
  void *ptr = NULL;
  fortran_serde_handle_dtor_fn dtor = NULL;
  int owns = 0;
  fortran_serde_error_t rc = fs_lookup_slot(handle, FORTRAN_SERDE_HTAG_ANY, &s);
  fortran_serde_error_t retire_rc;
  if (rc != FORTRAN_SERDE_OK) {
    return rc;
  }
  ptr = s->u.mut_p;
  dtor = s->dtor;
  owns = s->owns_ptr;
  retire_rc = fs_retire_slot(s);
  if (owns && dtor) {
    rc = dtor(ptr);
  }
  return fortran_serde_error_keep(rc, retire_rc);
}

FORTRAN_SERDE_EXPORT FORTRAN_SERDE_NO_DISCARD fortran_serde_error_t
fortran_serde_handles_reset_all(void) {
  fortran_serde_u32_t i;
  fortran_serde_error_t final_rc = FORTRAN_SERDE_OK;
  for (i = 0u; i < (fortran_serde_u32_t)FORTRAN_SERDE_HANDLE_CAP; i++) {
    if (g_slots[i].active) {
      struct fs_handle_slot *s = &g_slots[i];
      void *ptr = s->u.mut_p;
      fortran_serde_handle_dtor_fn dtor = s->dtor;
      int owns = s->owns_ptr;
      fortran_serde_error_t r1 = fs_retire_slot(s);
      fortran_serde_error_t r2 = (owns && dtor) ? dtor(ptr) : FORTRAN_SERDE_OK;
      final_rc =
          fortran_serde_error_keep(final_rc, fortran_serde_error_keep(r2, r1));
    }
  }
  return final_rc;
}

FORTRAN_SERDE_EXPORT FORTRAN_SERDE_NO_DISCARD fortran_serde_error_t
fortran_serde_handles_active_count(fortran_serde_u32_t *out_count) {
  fortran_serde_u32_t i;
  fortran_serde_u32_t cnt = 0u;
  if (!out_count) {
    return FORTRAN_SERDE_ERROR_NULL_POINTER;
  }
  for (i = 0u; i < (fortran_serde_u32_t)FORTRAN_SERDE_HANDLE_CAP; i++) {
    if (g_slots[i].active) {
      cnt++;
    }
  }
  *out_count = cnt;
  return FORTRAN_SERDE_OK;
}
