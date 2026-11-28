/**
 * @file fortran_serde_bridges.h
 * @brief Internal ISO C89 prototypes for Tier-1 (`IFSRDF`, `IFSRDB`, `FSR*`),
 * Tier-2 (`FS7*`), and Tier-3 (`fserde_f90_*`) multi-compiler (`name_`, `name`,
 * `NAME`) Fortran ABI entry points.
 */

#ifndef FORTRAN_SERDE_BRIDGES_H
/** @brief Header guard for fortran_serde_bridges.h. */
#define FORTRAN_SERDE_BRIDGES_H

/* clang-format off */
#include "fortran_serde_ffi.h"
/* clang-format on */

#ifdef __cplusplus
extern "C" {
#endif /* __cplusplus */

/**
 * @brief Declares `name_`, `name`, and `NAME` prototypes for a bridge symbol.
 *
 * @param s_und Trailing-underscore symbol (`name_`).
 * @param s_low Lowercase symbol (`name`).
 * @param s_up Uppercase symbol (`NAME`).
 * @param args Parenthesized ISO C89 parameter list.
 */
#define FS_DECL_BRIDGE3(s_und, s_low, s_up, args)                              \
  FORTRAN_SERDE_EXPORT FORTRAN_SERDE_NO_DISCARD fortran_serde_error_t s_und    \
      args;                                                                    \
  FORTRAN_SERDE_EXPORT FORTRAN_SERDE_NO_DISCARD fortran_serde_error_t s_low    \
      args;                                                                    \
  FORTRAN_SERDE_EXPORT FORTRAN_SERDE_NO_DISCARD fortran_serde_error_t s_up args

/** @cond INTERNAL_BRIDGE_SYMBOLS */

/* --- Tier 1: FORTRAN I–66 Legacy Entry Points (`IFSRDF`, `IFSRDB`, `FSR*`) ---
 */

FS_DECL_BRIDGE3(ifsrdf_, ifsrdf, IFSRDF,
                (const fortran_serde_i32_t *iop,
                 const fortran_serde_i32_t *ihnd,
                 const fortran_serde_i32_t *iarg, fortran_serde_i32_t *ival,
                 double *dval, fortran_serde_i32_t *ibuf,
                 fortran_serde_i32_t *ilen));

FS_DECL_BRIDGE3(ifsrdb_, ifsrdb, IFSRDB,
                (const fortran_serde_i32_t *imask,
                 const fortran_serde_i32_t *ibit,
                 const fortran_serde_i32_t *iop));

FS_DECL_BRIDGE3(fsrini_, fsrini, FSRINI, (fortran_serde_i32_t * ierr));
FS_DECL_BRIDGE3(fsrcln_, fsrcln, FSRCLN, (fortran_serde_i32_t * ierr));
FS_DECL_BRIDGE3(fsrjpr_, fsrjpr, FSRJPR,
                (const fortran_serde_i32_t *ihol,
                 const fortran_serde_i32_t *ibuf, fortran_serde_i32_t *ilen,
                 fortran_serde_i32_t *ihnd, fortran_serde_i32_t *ierr));
FS_DECL_BRIDGE3(fsrjsr_, fsrjsr, FSRJSR,
                (const fortran_serde_i32_t *ihnd,
                 const fortran_serde_i32_t *ihol,
                 const fortran_serde_i32_t *imod, fortran_serde_i32_t *ibuf,
                 const fortran_serde_i32_t *icap, fortran_serde_i32_t *olen,
                 fortran_serde_i32_t *ierr));
FS_DECL_BRIDGE3(fsrjgt_, fsrjgt, FSRJGT,
                (const fortran_serde_i32_t *ihnd,
                 const fortran_serde_i32_t *ihol,
                 const fortran_serde_i32_t *ikey,
                 const fortran_serde_i32_t *klen,
                 const fortran_serde_i32_t *ityp, fortran_serde_i32_t *ival,
                 double *dval, fortran_serde_i32_t *ierr));
FS_DECL_BRIDGE3(
    fsrjst_, fsrjst, FSRJST,
    (const fortran_serde_i32_t *ihnd, const fortran_serde_i32_t *ihol,
     const fortran_serde_i32_t *ikey, const fortran_serde_i32_t *klen,
     const fortran_serde_i32_t *ityp, const fortran_serde_i32_t *ival,
     const double *dval, fortran_serde_i32_t *ierr));
FS_DECL_BRIDGE3(fsrptr_, fsrptr, FSRPTR,
                (const fortran_serde_i32_t *ihnd,
                 const fortran_serde_i32_t *ihol,
                 const fortran_serde_i32_t *iptr,
                 const fortran_serde_i32_t *plen, fortran_serde_i32_t *ohnd,
                 fortran_serde_i32_t *ierr));
FS_DECL_BRIDGE3(fsrsch_, fsrsch, FSRSCH,
                (const fortran_serde_i32_t *isch,
                 const fortran_serde_i32_t *iins, fortran_serde_i32_t *ierr));
FS_DECL_BRIDGE3(fsrrcr_, fsrrcr, FSRRCR,
                (const fortran_serde_i32_t *ihol,
                 const fortran_serde_i32_t *inam,
                 const fortran_serde_i32_t *nlen,
                 const fortran_serde_i32_t *irul, fortran_serde_i32_t *hmet,
                 fortran_serde_i32_t *hrec, fortran_serde_i32_t *ierr));
FS_DECL_BRIDGE3(
    fsrrbd_, fsrrbd, FSRRBD,
    (const fortran_serde_i32_t *hmet, const fortran_serde_i32_t *hrec,
     const fortran_serde_i32_t *ihol, const fortran_serde_i32_t *inam,
     const fortran_serde_i32_t *nlen, const fortran_serde_i32_t *iknd,
     void *data, const fortran_serde_i32_t *icap,
     const fortran_serde_i32_t *istr, const fortran_serde_i32_t *iref,
     fortran_serde_i32_t *ierr));
FS_DECL_BRIDGE3(
    fsrrbf_, fsrrbf, FSRRBF,
    (const fortran_serde_i32_t *hmet, const fortran_serde_i32_t *hrec,
     const fortran_serde_i32_t *ihol, const fortran_serde_i32_t *inam,
     const fortran_serde_i32_t *nlen, const fortran_serde_i32_t *iknd,
     double *data, const fortran_serde_i32_t *icap,
     const fortran_serde_i32_t *istr, const fortran_serde_i32_t *iref,
     fortran_serde_i32_t *ierr));
FS_DECL_BRIDGE3(fsrr2j_, fsrr2j, FSRR2J,
                (const fortran_serde_i32_t *hmet,
                 const fortran_serde_i32_t *hrec,
                 const fortran_serde_i32_t *ihol, fortran_serde_i32_t *ibuf,
                 const fortran_serde_i32_t *icap, fortran_serde_i32_t *olen,
                 fortran_serde_i32_t *ierr));
FS_DECL_BRIDGE3(fsrj2r_, fsrj2r, FSRJ2R,
                (const fortran_serde_i32_t *hmet,
                 const fortran_serde_i32_t *hrec,
                 const fortran_serde_i32_t *ihol,
                 const fortran_serde_i32_t *ibuf,
                 const fortran_serde_i32_t *ilen, fortran_serde_i32_t *ierr));
FS_DECL_BRIDGE3(fsrecr_, fsrecr, FSRECR,
                (const fortran_serde_i32_t *ihol,
                 const fortran_serde_i32_t *inam,
                 const fortran_serde_i32_t *nlen,
                 const fortran_serde_i32_t *irul,
                 const fortran_serde_i32_t *ici, fortran_serde_i32_t *henm,
                 fortran_serde_i32_t *ierr));
FS_DECL_BRIDGE3(fsrevr_, fsrevr, FSREVR,
                (const fortran_serde_i32_t *henm,
                 const fortran_serde_i32_t *ihol,
                 const fortran_serde_i32_t *idnt,
                 const fortran_serde_i32_t *ilen,
                 const fortran_serde_i32_t *ival,
                 const fortran_serde_i32_t *ioth, fortran_serde_i32_t *ierr));
FS_DECL_BRIDGE3(fsre2s_, fsre2s, FSRE2S,
                (const fortran_serde_i32_t *henm,
                 const fortran_serde_i32_t *ival,
                 const fortran_serde_i32_t *ihol, fortran_serde_i32_t *ibuf,
                 const fortran_serde_i32_t *icap, fortran_serde_i32_t *olen,
                 fortran_serde_i32_t *ierr));
FS_DECL_BRIDGE3(fsrs2e_, fsrs2e, FSRS2E,
                (const fortran_serde_i32_t *henm,
                 const fortran_serde_i32_t *ihol,
                 const fortran_serde_i32_t *ibuf,
                 const fortran_serde_i32_t *ilen, fortran_serde_i32_t *oval,
                 fortran_serde_i32_t *ierr));
FS_DECL_BRIDGE3(fsrqex_, fsrqex, FSRQEX,
                (const fortran_serde_i32_t *iop, fortran_serde_i32_t *idb,
                 const fortran_serde_i32_t *ihol,
                 const fortran_serde_i32_t *isql,
                 const fortran_serde_i32_t *slen, fortran_serde_i32_t *ierr));
FS_DECL_BRIDGE3(
    fsrqsc_, fsrqsc, FSRQSC,
    (const fortran_serde_i32_t *idb, const fortran_serde_i32_t *ihol,
     const fortran_serde_i32_t *isql, const fortran_serde_i32_t *slen,
     const fortran_serde_i32_t *ityp, fortran_serde_i32_t *ival, double *dval,
     fortran_serde_i32_t *inul, fortran_serde_i32_t *ierr));
FS_DECL_BRIDGE3(
    fsrqvc_, fsrqvc, FSRQVC,
    (const fortran_serde_i32_t *idb, const fortran_serde_i32_t *imod,
     const fortran_serde_i32_t *ihol, const fortran_serde_i32_t *isql,
     const fortran_serde_i32_t *slen, double *dvec,
     const fortran_serde_i32_t *ldr, const fortran_serde_i32_t *nrow,
     const fortran_serde_i32_t *ncol, fortran_serde_i32_t *nout,
     fortran_serde_i32_t *ierr));
FS_DECL_BRIDGE3(fsrqrc_, fsrqrc, FSRQRC,
                (const fortran_serde_i32_t *idb, const fortran_serde_i32_t *iop,
                 const fortran_serde_i32_t *hmet,
                 const fortran_serde_i32_t *hrec, fortran_serde_i32_t *ierr));
FS_DECL_BRIDGE3(fsrqra_, fsrqra, FSRQRA,
                (const fortran_serde_i32_t *idb,
                 const fortran_serde_i32_t *hmet,
                 const fortran_serde_i32_t *hrec,
                 const fortran_serde_i32_t *nrow,
                 const fortran_serde_i32_t *iups, fortran_serde_i32_t *ierr));
FS_DECL_BRIDGE3(
    fsrqhy_, fsrqhy, FSRQHY,
    (const fortran_serde_i32_t *idb, const fortran_serde_i32_t *hmet,
     const fortran_serde_i32_t *hrec, const fortran_serde_i32_t *ihol,
     const fortran_serde_i32_t *isql, const fortran_serde_i32_t *slen,
     const fortran_serde_i32_t *maxr, fortran_serde_i32_t *nout,
     fortran_serde_i32_t *ierr));
FS_DECL_BRIDGE3(fsrfre_, fsrfre, FSRFRE,
                (const fortran_serde_i32_t *ihnd, fortran_serde_i32_t *ierr));
FS_DECL_BRIDGE3(fsrerr_, fsrerr, FSRERR,
                (const fortran_serde_i32_t *icod,
                 const fortran_serde_i32_t *ihol, fortran_serde_i32_t *ibuf,
                 const fortran_serde_i32_t *icap, fortran_serde_i32_t *olen,
                 fortran_serde_i32_t *ierr));

/* --- Tier 2: FORTRAN 77 Entry Points (`FS7*`) --- */

FS_DECL_BRIDGE3(fs7ini_, fs7ini, FS7INI, (fortran_serde_i32_t * ierr));
FS_DECL_BRIDGE3(fs7cln_, fs7cln, FS7CLN, (fortran_serde_i32_t * ierr));
FS_DECL_BRIDGE3(fs7off_, fs7off, FS7OFF,
                (const void *base, const void *field, fortran_serde_i32_t *ioff,
                 fortran_serde_i32_t *ierr));
FS_DECL_BRIDGE3(fs7jpr_, fs7jpr, FS7JPR,
                (const fortran_serde_i32_t *imod, const char *jstr,
                 fortran_serde_i32_t *ihnd, fortran_serde_i32_t *ierr,
                 fortran_charlen_t jstr_len));
FS_DECL_BRIDGE3(fs7jsr_, fs7jsr, FS7JSR,
                (const fortran_serde_i32_t *ihnd,
                 const fortran_serde_i32_t *imod, char *jout,
                 fortran_serde_i32_t *olen, fortran_serde_i32_t *ierr,
                 fortran_charlen_t jout_len));
FS_DECL_BRIDGE3(fs7jgt_, fs7jgt, FS7JGT,
                (const fortran_serde_i32_t *ihnd, const char *key,
                 const fortran_serde_i32_t *ityp, fortran_serde_i32_t *ival,
                 double *dval, char *sout, fortran_serde_i32_t *olen,
                 fortran_serde_i32_t *ierr, fortran_charlen_t key_len,
                 fortran_charlen_t sout_len));
FS_DECL_BRIDGE3(fs7jst_, fs7jst, FS7JST,
                (fortran_serde_i32_t * ihnd, const char *key,
                 const fortran_serde_i32_t *ityp,
                 const fortran_serde_i32_t *ival, const double *dval,
                 const char *sin, fortran_serde_i32_t *ierr,
                 fortran_charlen_t key_len, fortran_charlen_t sin_len));
FS_DECL_BRIDGE3(fs7ptr_, fs7ptr, FS7PTR,
                (const fortran_serde_i32_t *imod,
                 const fortran_serde_i32_t *ihnd, const char *path,
                 fortran_serde_i32_t *ohnd, fortran_serde_i32_t *ierr,
                 fortran_charlen_t path_len));
FS_DECL_BRIDGE3(fs7rcr_, fs7rcr, FS7RCR,
                (const char *name, const fortran_serde_i32_t *isz,
                 const fortran_serde_i32_t *irul, fortran_serde_i32_t *hmet,
                 fortran_serde_i32_t *hrec, fortran_serde_i32_t *ierr,
                 fortran_charlen_t name_len));
FS_DECL_BRIDGE3(
    fs7rfd_, fs7rfd, FS7RFD,
    (const fortran_serde_i32_t *hmet, const fortran_serde_i32_t *hrec,
     const char *fnam, const fortran_serde_i32_t *iknd,
     const fortran_serde_i32_t *ioff, const fortran_serde_i32_t *isz,
     const fortran_serde_i32_t *istr, const fortran_serde_i32_t *iref,
     void *data, fortran_serde_i32_t *ierr, fortran_charlen_t fnam_len));
FS_DECL_BRIDGE3(fs7rch_, fs7rch, FS7RCH,
                (const fortran_serde_i32_t *hmet,
                 const fortran_serde_i32_t *hrec, const char *fnam,
                 const fortran_serde_i32_t *ioff,
                 const fortran_serde_i32_t *istr, char *chvar,
                 fortran_serde_i32_t *ierr, fortran_charlen_t fnam_len,
                 fortran_charlen_t chvar_len));
FS_DECL_BRIDGE3(fs7r2j_, fs7r2j, FS7R2J,
                (const fortran_serde_i32_t *hmet,
                 const fortran_serde_i32_t *hrec, const void *base,
                 const fortran_serde_i32_t *imod, char *jout,
                 fortran_serde_i32_t *olen, fortran_serde_i32_t *ierr,
                 fortran_charlen_t jout_len));
FS_DECL_BRIDGE3(fs7j2r_, fs7j2r, FS7J2R,
                (const fortran_serde_i32_t *hmet,
                 const fortran_serde_i32_t *hrec, void *base, const char *jstr,
                 fortran_serde_i32_t *ierr, fortran_charlen_t jstr_len));
FS_DECL_BRIDGE3(fs7ecr_, fs7ecr, FS7ECR,
                (const char *enam, const fortran_serde_i32_t *irul,
                 const fortran_serde_i32_t *ici, fortran_serde_i32_t *henm,
                 fortran_serde_i32_t *ierr, fortran_charlen_t enam_len));
FS_DECL_BRIDGE3(fs7evr_, fs7evr, FS7EVR,
                (const fortran_serde_i32_t *henm, const char *idnt,
                 const char *wire, const fortran_serde_i32_t *ival,
                 const fortran_serde_i32_t *ioth, fortran_serde_i32_t *ierr,
                 fortran_charlen_t idnt_len, fortran_charlen_t wire_len));
FS_DECL_BRIDGE3(fs7e2s_, fs7e2s, FS7E2S,
                (const fortran_serde_i32_t *henm,
                 const fortran_serde_i32_t *ival, char *sout,
                 fortran_serde_i32_t *olen, fortran_serde_i32_t *ierr,
                 fortran_charlen_t sout_len));
FS_DECL_BRIDGE3(fs7s2e_, fs7s2e, FS7S2E,
                (const fortran_serde_i32_t *henm, const char *sin,
                 fortran_serde_i32_t *oval, fortran_serde_i32_t *ierr,
                 fortran_charlen_t sin_len));
FS_DECL_BRIDGE3(fs7qop_, fs7qop, FS7QOP,
                (const fortran_serde_i32_t *iop, fortran_serde_i32_t *idb,
                 const char *sql, fortran_serde_i32_t *ierr,
                 fortran_charlen_t sql_len));
FS_DECL_BRIDGE3(fs7qsc_, fs7qsc, FS7QSC,
                (const fortran_serde_i32_t *idb, const char *sql,
                 const fortran_serde_i32_t *iknd,
                 const fortran_serde_i32_t *henm, fortran_serde_i32_t *ival,
                 double *dval, char *sout, fortran_serde_i32_t *inul,
                 fortran_serde_i32_t *ierr, fortran_charlen_t sql_len,
                 fortran_charlen_t sout_len));
FS_DECL_BRIDGE3(fs7qvc_, fs7qvc, FS7QVC,
                (const fortran_serde_i32_t *idb,
                 const fortran_serde_i32_t *imod, char *sql, double *dvec,
                 const fortran_serde_i32_t *ldr,
                 const fortran_serde_i32_t *nrow,
                 const fortran_serde_i32_t *ncol, fortran_serde_i32_t *nout,
                 fortran_serde_i32_t *ierr, fortran_charlen_t sql_len));
FS_DECL_BRIDGE3(fs7qrc_, fs7qrc, FS7QRC,
                (const fortran_serde_i32_t *idb,
                 const fortran_serde_i32_t *idia,
                 const fortran_serde_i32_t *iop,
                 const fortran_serde_i32_t *hmet,
                 const fortran_serde_i32_t *hrec, const void *base, char *sqlo,
                 fortran_serde_i32_t *olen, fortran_serde_i32_t *ierr,
                 fortran_charlen_t sqlo_len));
FS_DECL_BRIDGE3(fs7qra_, fs7qra, FS7QRA,
                (const fortran_serde_i32_t *idb,
                 const fortran_serde_i32_t *idia,
                 const fortran_serde_i32_t *iups,
                 const fortran_serde_i32_t *hmet,
                 const fortran_serde_i32_t *hrec, const void *base,
                 const fortran_serde_i32_t *istr,
                 const fortran_serde_i32_t *nrow, fortran_serde_i32_t *ierr));
FS_DECL_BRIDGE3(fs7qhy_, fs7qhy, FS7QHY,
                (const fortran_serde_i32_t *idb,
                 const fortran_serde_i32_t *hmet,
                 const fortran_serde_i32_t *hrec, void *base,
                 const fortran_serde_i32_t *istr, const char *sql,
                 const fortran_serde_i32_t *maxr, fortran_serde_i32_t *nout,
                 fortran_serde_i32_t *ierr, fortran_charlen_t sql_len));
FS_DECL_BRIDGE3(fs7fre_, fs7fre, FS7FRE,
                (const fortran_serde_i32_t *ihnd, fortran_serde_i32_t *ierr));
FS_DECL_BRIDGE3(fs7err_, fs7err, FS7ERR,
                (const fortran_serde_i32_t *icod, char *sout,
                 fortran_serde_i32_t *olen, fortran_serde_i32_t *ierr,
                 fortran_charlen_t sout_len));

/* --- Tier 3: Fortran 90 & Fortran 95 Entry Points (`fserde_f90_*`) --- */

FS_DECL_BRIDGE3(fserde_f90_init_, fserde_f90_init, FSERDE_F90_INIT,
                (fortran_serde_i32_t * ierr));
FS_DECL_BRIDGE3(fserde_f90_cleanup_, fserde_f90_cleanup, FSERDE_F90_CLEANUP,
                (fortran_serde_i32_t * ierr));
FS_DECL_BRIDGE3(fserde_f90_free_, fserde_f90_free, FSERDE_F90_FREE,
                (const fortran_serde_i32_t *ihnd, fortran_serde_i32_t *ierr));
FS_DECL_BRIDGE3(fserde_f90_error_, fserde_f90_error, FSERDE_F90_ERROR,
                (const fortran_serde_i32_t *icod, char *sout,
                 fortran_serde_i32_t *olen, fortran_serde_i32_t *ierr,
                 fortran_charlen_t sout_len));
FS_DECL_BRIDGE3(fserde_f90_json_parse_, fserde_f90_json_parse,
                FSERDE_F90_JSON_PARSE,
                (const fortran_serde_i32_t *imod, const char *jstr,
                 fortran_serde_i32_t *ihnd, fortran_serde_i32_t *ierr,
                 fortran_charlen_t jstr_len));
FS_DECL_BRIDGE3(fserde_f90_json_ser_, fserde_f90_json_ser, FSERDE_F90_JSON_SER,
                (const fortran_serde_i32_t *ihnd,
                 const fortran_serde_i32_t *imod, char *jout,
                 fortran_serde_i32_t *olen, fortran_serde_i32_t *ierr,
                 fortran_charlen_t jout_len));
FS_DECL_BRIDGE3(fserde_f90_json_get_, fserde_f90_json_get, FSERDE_F90_JSON_GET,
                (const fortran_serde_i32_t *ihnd, const char *key,
                 const fortran_serde_i32_t *ityp, fortran_serde_i32_t *ival,
                 double *dval, char *sout, fortran_serde_i32_t *olen,
                 fortran_serde_i32_t *ierr, fortran_charlen_t key_len,
                 fortran_charlen_t sout_len));
FS_DECL_BRIDGE3(fserde_f90_json_set_, fserde_f90_json_set, FSERDE_F90_JSON_SET,
                (fortran_serde_i32_t * ihnd, const char *key,
                 const fortran_serde_i32_t *ityp,
                 const fortran_serde_i32_t *ival, const double *dval,
                 const char *sin, fortran_serde_i32_t *ierr,
                 fortran_charlen_t key_len, fortran_charlen_t sin_len));
FS_DECL_BRIDGE3(fserde_f90_json_ptr_, fserde_f90_json_ptr, FSERDE_F90_JSON_PTR,
                (const fortran_serde_i32_t *imod,
                 const fortran_serde_i32_t *ihnd, const char *path,
                 fortran_serde_i32_t *ohnd, fortran_serde_i32_t *ierr,
                 fortran_charlen_t path_len));
FS_DECL_BRIDGE3(fserde_f90_vec_to_json_, fserde_f90_vec_to_json,
                FSERDE_F90_VEC_TO_JSON,
                (const double *vec, const fortran_serde_i32_t *cnt,
                 fortran_serde_i32_t *harr, fortran_serde_i32_t *ierr));
FS_DECL_BRIDGE3(fserde_f90_vec_from_json_, fserde_f90_vec_from_json,
                FSERDE_F90_VEC_FROM_JSON,
                (const fortran_serde_i32_t *harr, double *vec,
                 const fortran_serde_i32_t *cap, fortran_serde_i32_t *ocnt,
                 fortran_serde_i32_t *ierr));
FS_DECL_BRIDGE3(fserde_f90_rec_create_, fserde_f90_rec_create,
                FSERDE_F90_REC_CREATE,
                (const char *name, const fortran_serde_i32_t *isz,
                 const fortran_serde_i32_t *irul, fortran_serde_i32_t *hmet,
                 fortran_serde_i32_t *hrec, fortran_serde_i32_t *ierr,
                 fortran_charlen_t name_len));
FS_DECL_BRIDGE3(
    fserde_f90_rec_field_, fserde_f90_rec_field, FSERDE_F90_REC_FIELD,
    (const fortran_serde_i32_t *hmet, const fortran_serde_i32_t *hrec,
     const char *fnam, const fortran_serde_i32_t *iknd,
     const fortran_serde_i32_t *ioff, const fortran_serde_i32_t *isz,
     const fortran_serde_i32_t *istr, const fortran_serde_i32_t *iref,
     void *data, fortran_serde_i32_t *ierr, fortran_charlen_t fnam_len));
FS_DECL_BRIDGE3(
    fserde_f90_rec_field_d_, fserde_f90_rec_field_d, FSERDE_F90_REC_FIELD_D,
    (const fortran_serde_i32_t *hmet, const fortran_serde_i32_t *hrec,
     const char *fnam, const fortran_serde_i32_t *iknd,
     const fortran_serde_i32_t *ioff, const fortran_serde_i32_t *isz,
     const fortran_serde_i32_t *istr, const fortran_serde_i32_t *iref,
     void *data, fortran_serde_i32_t *ierr, fortran_charlen_t fnam_len));
FS_DECL_BRIDGE3(fserde_f90_rec_char_, fserde_f90_rec_char, FSERDE_F90_REC_CHAR,
                (const fortran_serde_i32_t *hmet,
                 const fortran_serde_i32_t *hrec, const char *fnam,
                 const fortran_serde_i32_t *ioff,
                 const fortran_serde_i32_t *istr, char *chvar,
                 fortran_serde_i32_t *ierr, fortran_charlen_t fnam_len,
                 fortran_charlen_t chvar_len));
FS_DECL_BRIDGE3(fserde_f90_rec_to_json_, fserde_f90_rec_to_json,
                FSERDE_F90_REC_TO_JSON,
                (const fortran_serde_i32_t *hmet,
                 const fortran_serde_i32_t *hrec, const void *base,
                 const fortran_serde_i32_t *imod, char *jout,
                 fortran_serde_i32_t *olen, fortran_serde_i32_t *ierr,
                 fortran_charlen_t jout_len));
FS_DECL_BRIDGE3(fserde_f90_rec_from_json_, fserde_f90_rec_from_json,
                FSERDE_F90_REC_FROM_JSON,
                (const fortran_serde_i32_t *hmet,
                 const fortran_serde_i32_t *hrec, void *base, const char *jstr,
                 fortran_serde_i32_t *ierr, fortran_charlen_t jstr_len));
FS_DECL_BRIDGE3(fserde_f90_rec_arr2j_, fserde_f90_rec_arr2j,
                FSERDE_F90_REC_ARR2J,
                (const fortran_serde_i32_t *hmet,
                 const fortran_serde_i32_t *hrec,
                 const fortran_serde_i32_t *cnt, fortran_serde_i32_t *harr,
                 fortran_serde_i32_t *ierr));
FS_DECL_BRIDGE3(
    fserde_f90_rec_j2arr_, fserde_f90_rec_j2arr, FSERDE_F90_REC_J2ARR,
    (const fortran_serde_i32_t *hmet, const fortran_serde_i32_t *harr,
     const fortran_serde_i32_t *hrec, const fortran_serde_i32_t *max_e,
     fortran_serde_i32_t *ocnt, fortran_serde_i32_t *ierr));
FS_DECL_BRIDGE3(fserde_f90_enum_create_, fserde_f90_enum_create,
                FSERDE_F90_ENUM_CREATE,
                (const char *enam, const fortran_serde_i32_t *irul,
                 const fortran_serde_i32_t *ici, fortran_serde_i32_t *henm,
                 fortran_serde_i32_t *ierr, fortran_charlen_t enam_len));
FS_DECL_BRIDGE3(fserde_f90_enum_var_, fserde_f90_enum_var, FSERDE_F90_ENUM_VAR,
                (const fortran_serde_i32_t *henm, const char *idnt,
                 const char *wire, const fortran_serde_i32_t *ival,
                 const fortran_serde_i32_t *ioth, fortran_serde_i32_t *ierr,
                 fortran_charlen_t idnt_len, fortran_charlen_t wire_len));
FS_DECL_BRIDGE3(fserde_f90_enum_to_str_, fserde_f90_enum_to_str,
                FSERDE_F90_ENUM_TO_STR,
                (const fortran_serde_i32_t *henm,
                 const fortran_serde_i32_t *ival, char *sout,
                 fortran_serde_i32_t *olen, fortran_serde_i32_t *ierr,
                 fortran_charlen_t sout_len));
FS_DECL_BRIDGE3(fserde_f90_enum_from_str_, fserde_f90_enum_from_str,
                FSERDE_F90_ENUM_FROM_STR,
                (const fortran_serde_i32_t *henm, const char *sin,
                 fortran_serde_i32_t *oval, fortran_serde_i32_t *ierr,
                 fortran_charlen_t sin_len));
FS_DECL_BRIDGE3(fserde_f90_enum_vec2s_, fserde_f90_enum_vec2s,
                FSERDE_F90_ENUM_VEC2S,
                (const fortran_serde_i32_t *henm,
                 const fortran_serde_i32_t *ivals,
                 const fortran_serde_i32_t *cnt, char *sarr,
                 fortran_serde_i32_t *ierr, fortran_charlen_t sarr_len));
FS_DECL_BRIDGE3(fserde_f90_enum_s2vec_, fserde_f90_enum_s2vec,
                FSERDE_F90_ENUM_S2VEC,
                (const fortran_serde_i32_t *henm, const char *sarr,
                 const fortran_serde_i32_t *cnt, fortran_serde_i32_t *ovals,
                 fortran_serde_i32_t *ierr, fortran_charlen_t sarr_len));
FS_DECL_BRIDGE3(fserde_f90_sql_op_, fserde_f90_sql_op, FSERDE_F90_SQL_OP,
                (const fortran_serde_i32_t *iop, fortran_serde_i32_t *idb,
                 const char *sql, fortran_serde_i32_t *ierr,
                 fortran_charlen_t sql_len));
FS_DECL_BRIDGE3(
    fserde_f90_sql_sfmt_, fserde_f90_sql_sfmt, FSERDE_F90_SQL_SFMT,
    (const fortran_serde_i32_t *idia, const fortran_serde_i32_t *iknd,
     const fortran_serde_i32_t *henm, const fortran_serde_i32_t *inul,
     const fortran_serde_i32_t *ival, const double *dval, const char *sin,
     char *sout, fortran_serde_i32_t *olen, fortran_serde_i32_t *ierr,
     fortran_charlen_t sin_len, fortran_charlen_t sout_len));
FS_DECL_BRIDGE3(fserde_f90_sql_qsc_, fserde_f90_sql_qsc, FSERDE_F90_SQL_QSC,
                (const fortran_serde_i32_t *idb, const char *sql,
                 const fortran_serde_i32_t *iknd,
                 const fortran_serde_i32_t *henm, fortran_serde_i32_t *ival,
                 double *dval, char *sout, fortran_serde_i32_t *inul,
                 fortran_serde_i32_t *ierr, fortran_charlen_t sql_len,
                 fortran_charlen_t sout_len));
FS_DECL_BRIDGE3(fserde_f90_sql_mat_, fserde_f90_sql_mat, FSERDE_F90_SQL_MAT,
                (const fortran_serde_i32_t *idb,
                 const fortran_serde_i32_t *imod, char *sql, double *dvec,
                 const fortran_serde_i32_t *ldr,
                 const fortran_serde_i32_t *nrow,
                 const fortran_serde_i32_t *ncol, fortran_serde_i32_t *nout,
                 fortran_serde_i32_t *ierr, fortran_charlen_t sql_len));
FS_DECL_BRIDGE3(fserde_f90_sql_rec_, fserde_f90_sql_rec, FSERDE_F90_SQL_REC,
                (const fortran_serde_i32_t *idb,
                 const fortran_serde_i32_t *idia,
                 const fortran_serde_i32_t *iop,
                 const fortran_serde_i32_t *hmet,
                 const fortran_serde_i32_t *hrec, const void *base, char *sqlo,
                 fortran_serde_i32_t *olen, fortran_serde_i32_t *ierr,
                 fortran_charlen_t sqlo_len));
FS_DECL_BRIDGE3(fserde_f90_sql_bulk_, fserde_f90_sql_bulk, FSERDE_F90_SQL_BULK,
                (const fortran_serde_i32_t *idb,
                 const fortran_serde_i32_t *idia,
                 const fortran_serde_i32_t *iups,
                 const fortran_serde_i32_t *hmet,
                 const fortran_serde_i32_t *hrec, const void *base,
                 const fortran_serde_i32_t *istr,
                 const fortran_serde_i32_t *nrow, fortran_serde_i32_t *ierr));
FS_DECL_BRIDGE3(fserde_f90_sql_hyd_, fserde_f90_sql_hyd, FSERDE_F90_SQL_HYD,
                (const fortran_serde_i32_t *idb,
                 const fortran_serde_i32_t *hmet,
                 const fortran_serde_i32_t *hrec, void *base,
                 const fortran_serde_i32_t *istr, const char *sql,
                 const fortran_serde_i32_t *maxr, fortran_serde_i32_t *nout,
                 fortran_serde_i32_t *ierr, fortran_charlen_t sql_len));
/** @endcond */

#ifdef __cplusplus
}
#endif /* __cplusplus */

#endif /* FORTRAN_SERDE_BRIDGES_H */
