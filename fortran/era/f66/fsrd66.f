C @file fsrd66.f
C @module fsrd66
C @brief Strict ANSI X3.9-1966 FORTRAN 66 fixed 72-column SDK (`FS6*`)
C covering JSON DOM/Pointer/Schema, A4 Hollerith record<->JSON,
C INTEGER enum<->A4 Hollerith, and SQL<->{scalar, matrix, record, SOA}
C with 1-trip-safe DO loops and zero CHARACTER/PARAMETER/INCLUDE/THEN.
C
C @brief Initializes ANSI X3.9-1966 serde runtime.
C @param IERR Receives 0 on success or positive error code.
      SUBROUTINE FS6INI(IERR)
      INTEGER IERR
      CALL FSRINI(IERR)
      RETURN
      END
C
C @brief Releases all active handles and closes open DB connections.
C @param IERR Receives 0 on success or positive error code.
      SUBROUTINE FS6CLN(IERR)
      INTEGER IERR
      CALL FSRCLN(IERR)
      RETURN
      END
C
C @brief Blanks an A4 Hollerith integer buffer with 1-trip-safe guard.
C @param HBUF Target A4 Hollerith word array.
C @param NWDS Number of 4-byte words to fill with 4H    .
      SUBROUTINE FS6BLK(HBUF, NWDS)
      INTEGER NWDS, HBUF(1), I, IBLK
      DATA IBLK /4H    /
      IF (NWDS .LE. 0) RETURN
      DO 10 I = 1, NWDS
      HBUF(I) = IBLK
   10 CONTINUE
      RETURN
      END
C
C @brief Parses A4 Hollerith JSON, evaluates JSON Pointer, validates
C JSON Schema, or serializes JSON to A4 Hollerith.
C @param IOP 1=parse, 2=pointer get, 3=schema validate, 4=serialize.
C @param IHND Root/schema JSON handle (out on 1, in on 2..4).
C @param HBUF Packed A4 Hollerith JSON or Pointer buffer.
C @param IBYT Byte length (1..2) or byte capacity (4).
C @param OHND Output child handle (2), instance handle (3), or len (4).
C @param IERR Receives 0 on success or positive error code.
      SUBROUTINE FS6JSN(IOP, IHND, HBUF, IBYT, OHND, IERR)
      INTEGER IOP, IHND, HBUF(1), IBYT, OHND, IERR, KHOL, KMOD, KL
      KHOL = 1
      KL = IBYT
      IF (IOP .LT. 1 .OR. IOP .GT. 4) GO TO 80
      GO TO (10, 20, 30, 40), IOP
   10 CALL FSRJPR(KHOL, HBUF, KL, IHND, IERR)
      RETURN
   20 CALL FSRPTR(IHND, KHOL, HBUF, KL, OHND, IERR)
      RETURN
   30 CALL FSRSCH(IHND, OHND, IERR)
      RETURN
   40 KMOD = 0
      CALL FSRJSR(IHND, KHOL, KMOD, HBUF, KL, OHND, IERR)
      RETURN
   80 IERR = 2
      RETURN
      END
C
C @brief Bidirectional INTEGER enum <-> packed A4 Hollerith wire words.
C @param IOP 1=create, 2=add variant, 3=enum->A4, 4=A4->enum.
C @param HENM Enum handle (out on 1, in on 2..4).
C @param IVAL Case rule (1), enum code (2..3), or output code (4).
C @param IOTH CI/fallback flag (1..2) or byte capacity (3).
C @param HBUF Packed A4 Hollerith buffer.
C @param IBYT Byte length (1,2,4) or output wire length (3).
C @param IERR Receives 0 on success or positive error code.
      SUBROUTINE FS6ENM(IOP, HENM, IVAL, IOTH, HBUF, IBYT, IERR)
      INTEGER IOP, HENM, IVAL, IOTH, HBUF(1), IBYT, IERR, KHOL
      KHOL = 1
      IF (IOP .LT. 1 .OR. IOP .GT. 4) GO TO 80
      GO TO (10, 20, 30, 40), IOP
   10 CALL FSRECR(KHOL, HBUF, IBYT, IVAL, IOTH, HENM, IERR)
      RETURN
   20 CALL FSREVR(HENM, KHOL, HBUF, IBYT, IVAL, IOTH, IERR)
      RETURN
   30 CALL FSRE2S(HENM, IVAL, KHOL, HBUF, IOTH, IBYT, IERR)
      RETURN
   40 CALL FSRS2E(HENM, KHOL, HBUF, IBYT, IVAL, IERR)
      RETURN
   80 IERR = 2
      RETURN
      END
C
C @brief Record & SOA <-> JSON and SQLite operations in ANSI FORTRAN 66.
C @param IOP 1=create, 2=bind, 3=rec->JSON, 4=JSON->rec, 5=open DB,
C 6=exec DDL, 7=upsert single, 8=SOA bulk upsert, 9=hydrate, 10=close.
C @param IDB DB slot (5..10), case rule (1), or field width (2).
C @param HMET STRUCT_META handle.
C @param HREC RECORD_BINDING handle.
C @param HBUF A4 Hollerith name/JSON/SQL buffer.
C @param IBYT Byte length or capacity of HBUF.
C @param ISLOT Bound COMMON/DIMENSION variable (IOP=2).
C @param IKND Field kind (2), SOA row count (8), or max rows (9).
C @param ISTR SOA byte stride (2) or output length/count (3,9).
C @param IREF Enum/PK ref flag (IOP=2).
C @param IERR Receives 0 on success or positive error code.
      SUBROUTINE FS6SRD(IOP, IDB, HMET, HREC, HBUF, IBYT, ISLOT,
     1 IKND, ISTR, IREF, IERR)
      INTEGER IOP, IDB, HMET, HREC, HBUF(1), IBYT, ISLOT(1)
      INTEGER IKND, ISTR, IREF, IERR, KHOL, KDML
      KHOL = 1
      IF (IOP .LT. 1 .OR. IOP .GT. 10) GO TO 95
      GO TO (10, 20, 30, 40, 50, 60, 70, 80, 90, 92), IOP
   10 CALL FSRRCR(KHOL, HBUF, IBYT, IDB, HMET, HREC, IERR)
      RETURN
   20 CALL FSRRBD(HMET, HREC, KHOL, HBUF, IBYT, IKND, ISLOT,
     1 IDB, ISTR, IREF, IERR)
      RETURN
   30 CALL FSRR2J(HMET, HREC, KHOL, HBUF, IBYT, ISTR, IERR)
      RETURN
   40 CALL FSRJ2R(HMET, HREC, KHOL, HBUF, IBYT, IERR)
      RETURN
   50 KDML = 1
      CALL FSRQEX(KDML, IDB, KHOL, HBUF, IBYT, IERR)
      RETURN
   60 KDML = 0
      CALL FSRQRC(IDB, KDML, HMET, HREC, IERR)
      RETURN
   70 KDML = 2
      CALL FSRQRC(IDB, KDML, HMET, HREC, IERR)
      RETURN
   80 KDML = 1
      CALL FSRQRA(IDB, HMET, HREC, IKND, KDML, IERR)
      RETURN
   90 CALL FSRQHY(IDB, HMET, HREC, KHOL, HBUF, IBYT, IKND, ISTR, IERR)
      RETURN
   92 KDML = 2
      CALL FSRQEX(KDML, IDB, KHOL, HBUF, IBYT, IERR)
      RETURN
   95 IERR = 2
      RETURN
      END
C
C @brief Queries an INTEGER or DOUBLE PRECISION SQL scalar in FORTRAN 66.
C @param IDB 1-based DB slot.
C @param HSQL A4 Hollerith SELECT query.
C @param SLEN Byte length of HSQL.
C @param ITYP 1=INTEGER, 2=DOUBLE PRECISION.
C @param IVAL Receives INTEGER scalar.
C @param DVAL Receives DOUBLE PRECISION scalar.
C @param INUL Receives 1 if SQL NULL, else 0.
C @param IERR Receives 0 on success or positive error code.
      SUBROUTINE FS6QSC(IDB, HSQL, SLEN, ITYP, IVAL, DVAL, INUL, IERR)
      INTEGER IDB, HSQL(1), SLEN, ITYP, IVAL, INUL, IERR, KHOL
      DOUBLE PRECISION DVAL
      KHOL = 1
      CALL FSRQSC(IDB, KHOL, HSQL, SLEN, ITYP, IVAL, DVAL, INUL, IERR)
      RETURN
      END
