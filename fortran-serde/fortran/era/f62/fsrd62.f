C @file fsrd62.f
C @module fsrd62
C @brief IBM 7090/360 FORTRAN IV (1962) SDK + BLOCK DATA FSR4BD with
C explicit INTEGER, REAL, DOUBLE PRECISION, LOGICAL, DATA Hollerith
C constants, logical IF, named COMMON record<->JSON/SQL, and 2D
C column-major DOUBLE PRECISION matrix SQL/JSON serde.
C
C @brief Initializes /FSR4CM/ default dialect and Hollerith constants.
C @class FSR4CM Shared FORTRAN IV dialect, status, `:memory:` Hollerith
C URL (`I4MEMU`), and initialization flag (`L4INIT`) COMMON block.
      BLOCK DATA FSR4BD
      INTEGER I4DIAL, I4LAST, I4MEMU
      LOGICAL L4INIT
      COMMON /FSR4CM/ I4DIAL, I4LAST, I4MEMU(2), L4INIT
      DATA I4DIAL /0/
      DATA I4LAST /0/
      DATA I4MEMU /4H:mem, 4Hory:/
      DATA L4INIT /.FALSE./
      END
C
C @brief Initializes FORTRAN IV serde state and /FSR4CM/.
C @param IERR Receives 0 on success or positive error code.
      SUBROUTINE FS4INI(IERR)
      INTEGER IERR, I4DIAL, I4LAST, I4MEMU
      LOGICAL L4INIT
      COMMON /FSR4CM/ I4DIAL, I4LAST, I4MEMU(2), L4INIT
      CALL FSRINI(IERR)
      I4LAST = IERR
      L4INIT = (IERR .EQ. 0)
      RETURN
      END
C
C @brief Cleans up all active handles and resets /FSR4CM/.
C @param IERR Receives 0 on success or positive error code.
      SUBROUTINE FS4CLN(IERR)
      INTEGER IERR, I4DIAL, I4LAST, I4MEMU
      LOGICAL L4INIT
      COMMON /FSR4CM/ I4DIAL, I4LAST, I4MEMU(2), L4INIT
      CALL FSRCLN(IERR)
      I4LAST = IERR
      L4INIT = .FALSE.
      RETURN
      END
C
C @brief Parses packed A4 Hollerith JSON into IHND.
C @param IH4 Packed A4 JSON words.
C @param NBYT Active byte length in IH4.
C @param IHND Receives positive 31-bit JSON handle.
C @param IERR Receives 0 on success or positive error code.
      SUBROUTINE FS4JPR(IH4, NBYT, IHND, IERR)
      INTEGER IH4(1), NBYT, IHND, IERR, IHOL, NL
      INTEGER I4DIAL, I4LAST, I4MEMU
      LOGICAL L4INIT
      COMMON /FSR4CM/ I4DIAL, I4LAST, I4MEMU(2), L4INIT
      IHOL = 1
      NL = NBYT
      CALL FSRJPR(IHOL, IH4, NL, IHND, IERR)
      I4LAST = IERR
      RETURN
      END
C
C @brief Serializes JSON handle IHND into packed A4 Hollerith words.
C @param IHND Active JSON handle.
C @param IMOD 0=compact, 1=pretty, 2=canonical JCS.
C @param IH4 Destination A4 Hollerith buffer.
C @param NCAP Byte capacity of IH4.
C @param LOUT Receives JSON byte length.
C @param IERR Receives 0 on success or positive error code.
      SUBROUTINE FS4JSR(IHND, IMOD, IH4, NCAP, LOUT, IERR)
      INTEGER IHND, IMOD, IH4(1), NCAP, LOUT, IERR, IHOL
      INTEGER I4DIAL, I4LAST, I4MEMU
      LOGICAL L4INIT
      COMMON /FSR4CM/ I4DIAL, I4LAST, I4MEMU(2), L4INIT
      IHOL = 1
      CALL FSRJSR(IHND, IHOL, IMOD, IH4, NCAP, LOUT, IERR)
      I4LAST = IERR
      RETURN
      END
C
C @brief Reads or writes a DOUBLE PRECISION or LOGICAL key on JSON IHND.
C @param LSET .TRUE. to set key, .FALSE. to get key.
C @param IHND Active JSON object handle.
C @param IKEY Packed A4 key/dot-path buffer.
C @param KLEN Byte length of IKEY.
C @param LBOOL .TRUE. to read/write LOGICAL LVAL, .FALSE. for DVAL.
C @param DVAL Input/output DOUBLE PRECISION scalar.
C @param LVAL Input/output LOGICAL scalar.
C @param IERR Receives 0 on success or positive error code.
      SUBROUTINE FS4JKV(LSET,IHND,IKEY,KLEN,LBOOL,DVAL,LVAL,IERR)
      LOGICAL LSET, LBOOL, LVAL, L4INIT
      INTEGER IHND, IKEY(1), KLEN, IERR, IHOL, ITYP, IV
      INTEGER I4DIAL, I4LAST, I4MEMU
      DOUBLE PRECISION DVAL
      COMMON /FSR4CM/ I4DIAL, I4LAST, I4MEMU(2), L4INIT
      IHOL = 1
      ITYP = 2
      IV = 0
      IF (LBOOL) ITYP = 3
      IF (LBOOL .AND. LVAL) IV = 1
      IF (LSET) CALL FSRJST(IHND,IHOL,IKEY,KLEN,ITYP,IV,DVAL,IERR)
      IF (.NOT. LSET) CALL FSRJGT(IHND,IHOL,IKEY,KLEN,ITYP,IV,DVAL,
     1 IERR)
      IF ((.NOT. LSET) .AND. LBOOL) LVAL = (IV .NE. 0)
      I4LAST = IERR
      RETURN
      END
C
C @brief Creates STRUCT_META + RECORD_BINDING from A4 name.
C @param INAM Packed A4 struct/table name.
C @param NBYT Byte length of INAM.
C @param IRUL Case rule (0..9).
C @param IMET Receives STRUCT_META handle.
C @param IREC Receives RECORD_BINDING handle.
C @param IERR Receives 0 on success or positive error code.
      SUBROUTINE FS4RCR(INAM, NBYT, IRUL, IMET, IREC, IERR)
      INTEGER INAM(1), NBYT, IRUL, IMET, IREC, IERR, IHOL
      IHOL = 1
      CALL FSRRCR(IHOL, INAM, NBYT, IRUL, IMET, IREC, IERR)
      RETURN
      END
C
C @brief Binds an INTEGER/A4/LOGICAL/ENUM slot onto (IMET, IREC).
C @param IMET STRUCT_META handle.
C @param IREC RECORD_BINDING handle.
C @param INAM Packed A4 field name.
C @param NBYT Byte length of INAM.
C @param IKND Field kind (3=I32, 8=BOOL, 12=A4, 15=ENUM).
C @param IDAT Target variable or SOA column array.
C @param ICAP Byte capacity (4 for INTEGER/LOGICAL).
C @param ISTR SOA byte stride (0 for scalar).
C @param IREF <0 marks PK, >0 links enum handle, 0 none.
C @param IERR Receives 0 on success or positive error code.
      SUBROUTINE FS4RBI(IMET,IREC,INAM,NBYT,IKND,IDAT,ICAP,ISTR,
     1 IREF,IERR)
      INTEGER IMET, IREC, INAM(1), NBYT, IKND, IDAT(1), ICAP
      INTEGER ISTR, IREF, IERR, IHOL
      IHOL = 1
      CALL FSRRBD(IMET, IREC, IHOL, INAM, NBYT, IKND, IDAT, ICAP,
     1 ISTR, IREF, IERR)
      RETURN
      END
C
C @brief Binds a DOUBLE PRECISION scalar or SOA column onto (IMET,IREC).
C @param IMET STRUCT_META handle.
C @param IREC RECORD_BINDING handle.
C @param INAM Packed A4 field name.
C @param NBYT Byte length of INAM.
C @param DDAT Target DOUBLE PRECISION variable or SOA array.
C @param ISTR SOA byte stride (0 for scalar, 8 for contiguous array).
C @param IERR Receives 0 on success or positive error code.
      SUBROUTINE FS4RBD(IMET, IREC, INAM, NBYT, DDAT, ISTR, IERR)
      INTEGER IMET, IREC, INAM(1), NBYT, ISTR, IERR
      INTEGER IHOL, IKND, ICAP, IREF
      DOUBLE PRECISION DDAT(1)
      IHOL = 1
      IKND = 7
      ICAP = 8
      IREF = 0
      CALL FSRRBF(IMET, IREC, IHOL, INAM, NBYT, IKND, DDAT, ICAP,
     1 ISTR, IREF, IERR)
      RETURN
      END
C
C @brief Serializes (LTOJS=.TRUE.) or deserializes (LTOJS=.FALSE.) a
C COMMON/bound record (IMET, IREC) <-> packed A4 JSON.
C @param LTOJS .TRUE. for Record->JSON, .FALSE. for JSON->Record.
C @param IMET STRUCT_META handle.
C @param IREC RECORD_BINDING handle.
C @param IH4 Input/output A4 JSON buffer.
C @param NLEN Capacity (LTOJS) or input byte length (.NOT. LTOJS).
C @param LOUT Receives JSON byte length when LTOJS is .TRUE.
C @param IERR Receives 0 on success or positive error code.
      SUBROUTINE FS4RJS(LTOJS, IMET, IREC, IH4, NLEN, LOUT, IERR)
      LOGICAL LTOJS
      INTEGER IMET, IREC, IH4(1), NLEN, LOUT, IERR, IHOL
      IHOL = 1
      IF (LTOJS) CALL FSRR2J(IMET,IREC,IHOL,IH4,NLEN,LOUT,IERR)
      IF (.NOT. LTOJS) CALL FSRJ2R(IMET,IREC,IHOL,IH4,NLEN,IERR)
      RETURN
      END
C
C @brief Creates ENUM_META (IOP=1), adds variant (IOP=2), converts
C enum->A4 (IOP=3), or parses A4->enum (IOP=4).
C @param IOP Operation (1..4).
C @param IENM Input/output ENUM_META handle.
C @param IVAL Rule (1), variant code (2,3), or output code (4).
C @param IH4 Packed A4 name/ident/wire buffer.
C @param NBYT Input byte length or capacity (IOP=3).
C @param LOUT Fallback flag (IOP=2) or output byte length (IOP=3).
C @param IERR Receives 0 on success or positive error code.
      SUBROUTINE FS4ENM(IOP, IENM, IVAL, IH4, NBYT, LOUT, IERR)
      INTEGER IOP, IENM, IVAL, IH4(1), NBYT, LOUT, IERR, IHOL, ICI
      IHOL = 1
      ICI = 1
      IF (IOP .EQ. 1) CALL FSRECR(IHOL,IH4,NBYT,IVAL,ICI,IENM,IERR)
      IF (IOP .EQ. 2) CALL FSREVR(IENM,IHOL,IH4,NBYT,IVAL,LOUT,IERR)
      IF (IOP .EQ. 3) CALL FSRE2S(IENM,IVAL,IHOL,IH4,NBYT,LOUT,IERR)
      IF (IOP .EQ. 4) CALL FSRS2E(IENM,IHOL,IH4,NBYT,IVAL,IERR)
      RETURN
      END
C
C @brief Opens in-memory SQLite DB using /FSR4CM/ I4MEMU (IOP=0) or
C executes A4 SQL (IOP=1..3).
C @param IOP 0=open :memory:, 1=open custom, 2=close, 3=exec SQL.
C @param IDB Input/output 1-based DB slot.
C @param ISQL Packed A4 URL or SQL statement.
C @param NBYT Byte length of ISQL.
C @param IERR Receives 0 on success or positive error code.
      SUBROUTINE FS4QEX(IOP, IDB, ISQL, NBYT, IERR)
      INTEGER IOP, IDB, ISQL(1), NBYT, IERR, IHOL, KOP, MLEN
      INTEGER I4DIAL, I4LAST, I4MEMU
      LOGICAL L4INIT
      COMMON /FSR4CM/ I4DIAL, I4LAST, I4MEMU(2), L4INIT
      IHOL = 1
      KOP = IOP
      MLEN = 8
      IF (IOP .EQ. 0) KOP = 1
      IF (IOP .EQ. 0) CALL FSRQEX(KOP,IDB,IHOL,I4MEMU,MLEN,IERR)
      IF (IOP .NE. 0) CALL FSRQEX(KOP,IDB,IHOL,ISQL,NBYT,IERR)
      I4LAST = IERR
      RETURN
      END
C
C @brief Queries a DOUBLE PRECISION scalar + LOGICAL LNULL from SQL.
C @param IDB 1-based DB slot.
C @param ISQL Packed A4 SELECT query.
C @param NBYT Byte length of ISQL.
C @param DVAL Receives hydrated DOUBLE PRECISION value.
C @param LNULL Receives .TRUE. if SQL NULL, else .FALSE.
C @param IERR Receives 0 on success or positive error code.
      SUBROUTINE FS4QSD(IDB, ISQL, NBYT, DVAL, LNULL, IERR)
      INTEGER IDB, ISQL(1), NBYT, IERR, IHOL, ITYP, IV, INUL
      DOUBLE PRECISION DVAL
      LOGICAL LNULL
      IHOL = 1
      ITYP = 2
      IV = 0
      INUL = 0
      CALL FSRQSC(IDB,IHOL,ISQL,NBYT,ITYP,IV,DVAL,INUL,IERR)
      LNULL = (INUL .NE. 0)
      RETURN
      END
C
C @brief Persists (LINS=.TRUE.) or hydrates (LINS=.FALSE.) a 2D
C column-major DOUBLE PRECISION matrix DMAT(LDR, NCOL) <-> SQL.
C @param LINS .TRUE. to batch-insert, .FALSE. to query.
C @param IDB 1-based DB slot.
C @param ISQL Packed A4 parameterized INSERT or SELECT SQL.
C @param NBYT Byte length of ISQL.
C @param DMAT Column-major DOUBLE PRECISION matrix.
C @param LDR Leading column dimension (>= NROW).
C @param NROW Active rows (LINS) or max row capacity (.NOT. LINS).
C @param NCOL Matrix column count (>= 1).
C @param NOUT Receives hydrated row count.
C @param IERR Receives 0 on success or positive error code.
      SUBROUTINE FS4QMX(LINS,IDB,ISQL,NBYT,DMAT,LDR,NROW,NCOL,NOUT,
     1 IERR)
      LOGICAL LINS
      INTEGER IDB, ISQL(1), NBYT, LDR, NROW, NCOL, NOUT, IERR
      INTEGER IHOL, IMOD
      DOUBLE PRECISION DMAT(LDR, 1)
      IHOL = 1
      IMOD = 2
      IF (LINS) IMOD = 1
      CALL FSRQVC(IDB,IMOD,IHOL,ISQL,NBYT,DMAT,LDR,NROW,NCOL,NOUT,
     1 IERR)
      RETURN
      END
C
C @brief Executes single-record DDL/DML (NROW<=1) or SOA bulk UPSERT
C (NROW>1), or hydrates when LHYD=.TRUE.
C @param LHYD .TRUE. to hydrate from ISQL, .FALSE. for DDL/DML/bulk.
C @param IDB 1-based DB slot.
C @param IOP DDL/DML op (0..4) when .NOT. LHYD, or MAXR when LHYD.
C @param IMET STRUCT_META handle.
C @param IREC RECORD_BINDING handle.
C @param NROW Row count (>1 triggers SOA bulk UPSERT when .NOT. LHYD).
C @param ISQL Packed A4 SELECT SQL (used when LHYD=.TRUE.).
C @param NBYT Byte length of ISQL.
C @param NOUT Receives hydrated row count when LHYD=.TRUE.
C @param IERR Receives 0 on success or positive error code.
      SUBROUTINE FS4QRC(LHYD,IDB,IOP,IMET,IREC,NROW,ISQL,NBYT,NOUT,
     1 IERR)
      LOGICAL LHYD
      INTEGER IDB, IOP, IMET, IREC, NROW, ISQL(1), NBYT, NOUT, IERR
      INTEGER IHOL, IUPS
      IHOL = 1
      IUPS = 1
      NOUT = 0
      IF (LHYD) CALL FSRQHY(IDB,IMET,IREC,IHOL,ISQL,NBYT,IOP,NOUT,
     1 IERR)
      IF ((.NOT. LHYD) .AND. (NROW .LE. 1)) CALL FSRQRC(IDB,IOP,IMET,
     1 IREC,IERR)
      IF ((.NOT. LHYD) .AND. (NROW .GT. 1)) CALL FSRQRA(IDB,IMET,
     1 IREC,NROW,IUPS,IERR)
      RETURN
      END
