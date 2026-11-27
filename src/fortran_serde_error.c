/**
 * @file fortran_serde_error.c
 * @brief Implementation of unified error mapping, categorization, and
 * blank-padded Fortran diagnostic formatting.
 */

/* clang-format off */
#include "fortran_serde_error.h"
#include "fortran_serde_strings.h"
#include "cdd_c_error.h"
#include "c_orm_meta.h"
#include "c89stringutils_string_extras.h"
#include <stdio.h>
#include <string.h>
/* clang-format on */

/**
 * @brief Static descriptor entry for table-driven error introspection.
 */
struct fs_err_desc {
  /** @brief Canonical enumerator name. */
  const char *name;
  /** @brief Domain category string. */
  const char *category;
};

/** @brief Lookup table indexed by `0..FORTRAN_SERDE_ERROR_OWNERSHIP_VIOLATION`.
 */
static const struct fs_err_desc g_err_table[] = {
    {"FORTRAN_SERDE_OK", "ok"},
    {"FORTRAN_SERDE_ERROR_MEMORY", "system"},
    {"FORTRAN_SERDE_ERROR_INVALID_ARGUMENT", "ffi"},
    {"FORTRAN_SERDE_ERROR_IO", "system"},
    {"FORTRAN_SERDE_ERROR_SYSTEM", "system"},
    {"FORTRAN_SERDE_ERROR_NOT_FOUND", "serde"},
    {"FORTRAN_SERDE_ERROR_PARSE", "parse"},
    {"FORTRAN_SERDE_ERROR_SQL", "sql"},
    {"FORTRAN_SERDE_ERROR_BIND", "sql"},
    {"FORTRAN_SERDE_ERROR_STEP", "sql"},
    {"FORTRAN_SERDE_ERROR_CONSTRAINT", "sql"},
    {"FORTRAN_SERDE_ERROR_TRANSACTION", "sql"},
    {"FORTRAN_SERDE_ERROR_DECIMAL_OVERFLOW", "sql"},
    {"FORTRAN_SERDE_ERROR_EBCDIC", "sql"},
    {"FORTRAN_SERDE_ERROR_NOT_SUPPORTED", "serde"},
    {"FORTRAN_SERDE_ERROR_TYPE_MISMATCH", "serde"},
    {"FORTRAN_SERDE_ERROR_OUT_OF_RANGE", "serde"},
    {"FORTRAN_SERDE_ERROR_OVERFLOW", "serde"},
    {"FORTRAN_SERDE_ERROR_UNKNOWN_ENUM_VARIANT", "serde"},
    {"FORTRAN_SERDE_ERROR_MISSING_REQUIRED_FIELD", "serde"},
    {"FORTRAN_SERDE_ERROR_VALIDATION_FAILED", "serde"},
    {"FORTRAN_SERDE_ERROR_SCHEMA_INVALID", "serde"},
    {"FORTRAN_SERDE_ERROR_PATCH_TEST_FAILED", "serde"},
    {"FORTRAN_SERDE_ERROR_COLUMN_MISMATCH", "sql"},
    {"FORTRAN_SERDE_ERROR_ROW_COUNT_EXCEEDED", "sql"},
    {"FORTRAN_SERDE_ERROR_BUFFER_TOO_SMALL", "ffi"},
    {"FORTRAN_SERDE_ERROR_TRUNCATION", "ffi"},
    {"FORTRAN_SERDE_ERROR_NULL_POINTER", "ffi"},
    {"FORTRAN_SERDE_ERROR_INVALID_HANDLE", "ffi"},
    {"FORTRAN_SERDE_ERROR_STALE_HANDLE", "ffi"},
    {"FORTRAN_SERDE_ERROR_BAD_HANDLE_TAG", "ffi"},
    {"FORTRAN_SERDE_ERROR_HANDLE_TABLE_FULL", "ffi"},
    {"FORTRAN_SERDE_ERROR_HOLLERITH_DECODE", "ffi"},
    {"FORTRAN_SERDE_ERROR_DESCRIPTOR_RANK", "ffi"},
    {"FORTRAN_SERDE_ERROR_DESCRIPTOR_TYPE", "ffi"},
    {"FORTRAN_SERDE_ERROR_OWNERSHIP_VIOLATION", "ffi"}};

/** @brief Number of valid entries in `g_err_table`. */
#define FS_ERR_COUNT ((int)(sizeof(g_err_table) / sizeof(g_err_table[0])))

/** @brief Lookup table mapping `CDD_C_SUCCESS..CDD_C_ERROR_UNKNOWN` (`0..7`).
 */
static const fortran_serde_error_t g_cdd_map[] = {
    FORTRAN_SERDE_OK,                     /* 0: CDD_C_SUCCESS */
    FORTRAN_SERDE_ERROR_MEMORY,           /* 1: CDD_C_ERROR_MEMORY */
    FORTRAN_SERDE_ERROR_INVALID_ARGUMENT, /* 2: CDD_C_ERROR_INVALID_ARGUMENT */
    FORTRAN_SERDE_ERROR_IO,               /* 3: CDD_C_ERROR_IO */
    FORTRAN_SERDE_ERROR_SYSTEM,           /* 4: CDD_C_ERROR_SYSTEM */
    FORTRAN_SERDE_ERROR_NOT_FOUND,        /* 5: CDD_C_ERROR_NOT_FOUND */
    FORTRAN_SERDE_ERROR_PARSE,            /* 6: CDD_C_ERROR_PARSE */
    FORTRAN_SERDE_ERROR_NOT_SUPPORTED     /* 7: CDD_C_ERROR_UNKNOWN / NOT_SUP */
};

/** @brief Number of entries in `g_cdd_map`. */
#define FS_CDD_COUNT ((int)(sizeof(g_cdd_map) / sizeof(g_cdd_map[0])))

/** @brief Lookup table mapping `C_ORM_OK..C_ORM_ERROR_COPYBOOK_SYNTAX`. */
static const fortran_serde_error_t g_corm_map[] = {
    FORTRAN_SERDE_OK,                      /* 0: C_ORM_OK */
    FORTRAN_SERDE_ERROR_MEMORY,            /* 1: C_ORM_ERROR_MEMORY */
    FORTRAN_SERDE_ERROR_IO,                /* 2: C_ORM_ERROR_CONNECTION */
    FORTRAN_SERDE_ERROR_SQL,               /* 3: C_ORM_ERROR_SQL */
    FORTRAN_SERDE_ERROR_BIND,              /* 4: C_ORM_ERROR_BIND */
    FORTRAN_SERDE_ERROR_STEP,              /* 5: C_ORM_ERROR_STEP */
    FORTRAN_SERDE_ERROR_TYPE_MISMATCH,     /* 6: C_ORM_ERROR_TYPE_MISMATCH */
    FORTRAN_SERDE_ERROR_NOT_FOUND,         /* 7: C_ORM_ERROR_NOT_FOUND */
    FORTRAN_SERDE_ERROR_NOT_SUPPORTED,     /* 8: C_ORM_ERROR_NOT_IMPLEMENTED */
    FORTRAN_SERDE_ERROR_SYSTEM,            /* 9: C_ORM_ERROR_UNKNOWN */
    FORTRAN_SERDE_ERROR_STALE_HANDLE,      /* 10: C_ORM_ERROR_EXPIRED */
    FORTRAN_SERDE_ERROR_VALIDATION_FAILED, /* 11: C_ORM_ERROR_VALIDATION */
    FORTRAN_SERDE_ERROR_OVERFLOW,          /* 12: C_ORM_ERROR_RECURSION */
    FORTRAN_SERDE_ERROR_OWNERSHIP_VIOLATION, /* 13: C_ORM_ERROR_READ_ONLY */
    FORTRAN_SERDE_ERROR_NULL_POINTER,        /* 14: C_ORM_ERROR_NULL_POINTER */
    FORTRAN_SERDE_ERROR_IO,                  /* 15: C_ORM_ERROR_IO */
    FORTRAN_SERDE_ERROR_PARSE,               /* 16: C_ORM_ERROR_PARSE */
    FORTRAN_SERDE_ERROR_OVERFLOW,            /* 17: C_ORM_ERROR_OVERFLOW */
    FORTRAN_SERDE_ERROR_VALIDATION_FAILED,   /* 18: C_ORM_ERROR_CYCLE */
    FORTRAN_SERDE_ERROR_TRANSACTION,         /* 19: C_ORM_ERROR_BUSY */
    FORTRAN_SERDE_ERROR_SYSTEM,              /* 20: C_ORM_ERROR_CRYPTO */
    FORTRAN_SERDE_ERROR_CONSTRAINT,          /* 21: C_ORM_ERROR_CONSTRAINT */
    FORTRAN_SERDE_ERROR_SYSTEM,              /* 22: C_ORM_ERROR_DRIVER_LOAD */
    FORTRAN_SERDE_ERROR_SQL,                 /* 23: C_ORM_ERROR_ODBC_DIAG */
    FORTRAN_SERDE_ERROR_TRANSACTION,         /* 24: C_ORM_ERROR_TIMEOUT */
    FORTRAN_SERDE_ERROR_TRANSACTION,         /* 25: C_ORM_ERROR_DEADLOCK */
    FORTRAN_SERDE_ERROR_TRUNCATION,          /* 26: C_ORM_ERROR_TRUNCATION */
    FORTRAN_SERDE_ERROR_DECIMAL_OVERFLOW, /* 27: C_ORM_ERROR_DECIMAL_SYNTAX */
    FORTRAN_SERDE_ERROR_DECIMAL_OVERFLOW, /* 28: C_ORM_ERROR_DECIMAL_OVERFLOW*/
    FORTRAN_SERDE_ERROR_DECIMAL_OVERFLOW, /* 29: C_ORM_ERROR_DECIMAL_INEXACT */
    FORTRAN_SERDE_ERROR_EBCDIC,           /* 30: C_ORM_ERROR_CODEPAGE */
    FORTRAN_SERDE_ERROR_PARSE             /* 31: C_ORM_ERROR_COPYBOOK_SYNTAX */
};

/** @brief Number of entries in `g_corm_map`. */
#define FS_CORM_COUNT ((int)(sizeof(g_corm_map) / sizeof(g_corm_map[0])))

FORTRAN_SERDE_EXPORT FORTRAN_SERDE_NO_DISCARD fortran_serde_error_t
fortran_serde_error_keep(fortran_serde_error_t primary,
                         fortran_serde_error_t secondary) {
  return (primary != FORTRAN_SERDE_OK) ? primary : secondary;
}

FORTRAN_SERDE_EXPORT FORTRAN_SERDE_NO_DISCARD fortran_serde_error_t
fortran_serde_error_from_cdd(fortran_serde_i32_t cdd_err) {
  if (cdd_err >= 0 && cdd_err < FS_CDD_COUNT) {
    return g_cdd_map[cdd_err];
  }
  return FORTRAN_SERDE_ERROR_SYSTEM;
}

FORTRAN_SERDE_EXPORT FORTRAN_SERDE_NO_DISCARD fortran_serde_error_t
fortran_serde_error_from_c_orm(fortran_serde_i32_t corm_err) {
  if (corm_err >= 0 && corm_err < FS_CORM_COUNT) {
    return g_corm_map[corm_err];
  }
  return FORTRAN_SERDE_ERROR_SQL;
}

FORTRAN_SERDE_EXPORT FORTRAN_SERDE_NO_DISCARD fortran_serde_error_t
fortran_serde_error_name(fortran_serde_error_t err, const char **out_name) {
  int idx = (int)err;
  if (!out_name) {
    return FORTRAN_SERDE_ERROR_NULL_POINTER;
  }
  if (idx < 0 || idx >= FS_ERR_COUNT) {
    *out_name = "FORTRAN_SERDE_ERROR_UNKNOWN";
    return FORTRAN_SERDE_ERROR_INVALID_ARGUMENT;
  }
  *out_name = g_err_table[idx].name;
  return FORTRAN_SERDE_OK;
}

FORTRAN_SERDE_EXPORT FORTRAN_SERDE_NO_DISCARD fortran_serde_error_t
fortran_serde_error_category(fortran_serde_error_t err,
                             const char **out_category) {
  int idx = (int)err;
  if (!out_category) {
    return FORTRAN_SERDE_ERROR_NULL_POINTER;
  }
  if (idx < 0 || idx >= FS_ERR_COUNT) {
    *out_category = "unknown";
    return FORTRAN_SERDE_ERROR_INVALID_ARGUMENT;
  }
  *out_category = g_err_table[idx].category;
  return FORTRAN_SERDE_OK;
}

FORTRAN_SERDE_EXPORT FORTRAN_SERDE_NO_DISCARD fortran_serde_error_t
fortran_serde_error_format(fortran_serde_error_t err, const char *detail,
                           char *out_buf, fortran_serde_u32_t buf_cap,
                           fortran_serde_u32_t *out_len) {
  int idx = (int)err;
  const char *ename = "FORTRAN_SERDE_ERROR_UNKNOWN";
  const char *ecat = "unknown";
  char msg[512];

  if (idx >= 0 && idx < FS_ERR_COUNT) {
    ename = g_err_table[idx].name;
    ecat = g_err_table[idx].category;
  }
  if (detail && detail[0] != '\0') {
    c89stringutils_snprintf(msg, sizeof(msg), "[%s] %.96s: %.360s", ecat, ename,
                            detail);
  } else {
    c89stringutils_snprintf(msg, sizeof(msg), "[%s] %.96s", ecat, ename);
  }
  return fortran_serde_cstr_to_fstr(msg, out_buf, buf_cap, out_len);
}

FORTRAN_SERDE_EXPORT FORTRAN_SERDE_NO_DISCARD fortran_serde_error_t
fortran_serde_version(char *out_buf, fortran_serde_u32_t buf_cap,
                      fortran_serde_u32_t *out_len) {
  return fortran_serde_cstr_to_fstr(FORTRAN_SERDE_VERSION_STR, out_buf, buf_cap,
                                    out_len);
}
