C @file fsrd77.f
C @module fsrd77
C @brief ANSI X3.9-1978 FORTRAN 77 CHARACTER*(*) SDK covering JSON
C DOM/Pointer/Path/Patch/Schema, COMMON & DEC STRUCTURE/RECORD <->
C JSON, PARAMETER enum <-> CHARACTER*(*), and SQL <-> {scalar,
C 1D/2D matrix, single record, SOA/AOS record arrays}.
C
C @brief Initializes FORTRAN 77 serde allocators.
C @param IERR Receives FSRDOK (0) or positive error code.
      SUBROUTINE FS77IN(IERR)
      INTEGER IERR
      CALL FS7INI(IERR)
      RETURN
      END
C
C @brief Releases all active handles, registries, and F77 DB slots.
C @param IERR Receives FSRDOK (0) or positive error code.
      SUBROUTINE FS77CL(IERR)
      INTEGER IERR
      CALL FS7CLN(IERR)
      RETURN
      END
C
C @brief Computes exact byte offset of FIELD inside DEC RECORD BASE.
C @param BASE Parent DEC RECORD or COMMON variable.
C @param FIELD Member variable inside BASE.
C @param IOFF Receives non-negative byte offset.
C @param IERR Receives FSRDOK (0) or positive error code.
      SUBROUTINE FS77OF(BASE, FIELD, IOFF, IERR)
      INTEGER BASE, FIELD, IOFF, IERR
      CALL FS7OFF(BASE, FIELD, IOFF, IERR)
      RETURN
      END
C
C @brief Parses CHARACTER*(*) JSON (IMOD: 0=strict, 1=comments,
C 2=multi-line NDJSON).
C @param IMOD Parse mode (0..2).
C @param JSTR Input CHARACTER*(*) JSON text.
C @param IHND Receives positive 31-bit JSON handle.
C @param IERR Receives FSRDOK (0) or positive error code.
      SUBROUTINE FS77JP(IMOD, JSTR, IHND, IERR)
      INTEGER IMOD, IHND, IERR
      CHARACTER*(*) JSTR
      CALL FS7JPR(IMOD, JSTR, IHND, IERR)
      RETURN
      END
C
C @brief Serializes JSON handle IHND into CHARACTER*(*) JOUT (IMOD:
C 0=compact, 1=pretty, 2=JCS, 3=NDJSON array).
C @param IHND Active JSON handle.
C @param IMOD Serialization mode (0..3).
C @param JOUT Destination CHARACTER*(*) buffer.
C @param LOUT Receives logical JSON byte length.
C @param IERR Receives FSRDOK (0) or positive error code.
      SUBROUTINE FS77JS(IHND, IMOD, JOUT, LOUT, IERR)
      INTEGER IHND, IMOD, LOUT, IERR
      CHARACTER*(*) JOUT
      CALL FS7JSR(IHND, IMOD, JOUT, LOUT, IERR)
      RETURN
      END
C
C @brief Reads a key or dot-path scalar from JSON object IHND (ITYP:
C 1=INTEGER, 2=DOUBLE PRECISION, 3=LOGICAL, 4=CHARACTER*(*)).
C @param IHND Active JSON object handle.
C @param KEY Key or dot-separated path.
C @param ITYP Target scalar kind (1..4).
C @param IVAL Receives INTEGER when ITYP=1.
C @param DVAL Receives DOUBLE PRECISION when ITYP=2.
C @param LVAL Receives LOGICAL when ITYP=3.
C @param SOUT Receives CHARACTER*(*) when ITYP=4.
C @param LOUT Receives string length when ITYP=4.
C @param IERR Receives FSRDOK (0) or positive error code.
      SUBROUTINE FS77JG(IHND,KEY,ITYP,IVAL,DVAL,LVAL,SOUT,LOUT,IERR)
      INTEGER IHND, ITYP, IVAL, LOUT, IERR, IB
      DOUBLE PRECISION DVAL
      LOGICAL LVAL
      CHARACTER*(*) KEY, SOUT
      IB = 0
      IF (ITYP .EQ. 3) THEN
        CALL FS7JGT(IHND, KEY, ITYP, IB, DVAL, SOUT, LOUT, IERR)
        LVAL = (IB .NE. 0)
      ELSE
        CALL FS7JGT(IHND, KEY, ITYP, IVAL, DVAL, SOUT, LOUT, IERR)
      ENDIF
      RETURN
      END
C
C @brief Sets a key or dot-path scalar on JSON object IHND (IHND=0
C allocates a fresh JSON object).
C @param IHND Input/output JSON object handle.
C @param KEY Key or dot-separated path.
C @param ITYP Scalar kind (1=INT, 2=DBLE, 3=LOGICAL, 4=CHAR).
C @param IVAL Input INTEGER when ITYP=1.
C @param DVAL Input DOUBLE PRECISION when ITYP=2.
C @param LVAL Input LOGICAL when ITYP=3.
C @param SIN Input CHARACTER*(*) when ITYP=4.
C @param IERR Receives FSRDOK (0) or positive error code.
      SUBROUTINE FS77JT(IHND,KEY,ITYP,IVAL,DVAL,LVAL,SIN,IERR)
      INTEGER IHND, ITYP, IVAL, IERR, IB
      DOUBLE PRECISION DVAL
      LOGICAL LVAL
      CHARACTER*(*) KEY, SIN
      IB = IVAL
      IF (ITYP .EQ. 3) THEN
        IB = 0
        IF (LVAL) IB = 1
      ENDIF
      CALL FS7JST(IHND, KEY, ITYP, IB, DVAL, SIN, IERR)
      RETURN
      END
C
C @brief Evaluates JSON Pointer (0), JSONPath get (1), JSONPath query
C (2), Merge Patch (3), or Schema validation (4).
C @param IMOD Operation mode (0..4).
C @param IHND Root/target/schema JSON handle.
C @param PATH Pointer or JSONPath string.
C @param OHND Output/patch/instance handle.
C @param IERR Receives FSRDOK (0) or positive error code.
      SUBROUTINE FS77PT(IMOD, IHND, PATH, OHND, IERR)
      INTEGER IMOD, IHND, OHND, IERR
      CHARACTER*(*) PATH
      CALL FS7PTR(IMOD, IHND, PATH, OHND, IERR)
      RETURN
      END
C
C @brief Creates STRUCT_META + RECORD_BINDING handles.
C @param NAME CHARACTER*(*) struct/table name.
C @param ISZ Struct byte size (0 for slot-bound COMMON/SOA).
C @param IRUL Case rule (0..9).
C @param IMET Receives STRUCT_META handle.
C @param IREC Receives RECORD_BINDING handle.
C @param IERR Receives FSRDOK (0) or positive error code.
      SUBROUTINE FS77RC(NAME, ISZ, IRUL, IMET, IREC, IERR)
      INTEGER ISZ, IRUL, IMET, IREC, IERR
      CHARACTER*(*) NAME
      CALL FS7RCR(NAME, ISZ, IRUL, IMET, IREC, IERR)
      RETURN
      END
C
C @brief Adds/binds a numeric, logical, or enum field on (IMET, IREC).
C @param IMET STRUCT_META handle.
C @param IREC RECORD_BINDING handle (0 if offset-only DEC RECORD).
C @param FNAM CHARACTER*(*) field name.
C @param IKND Field kind (FSKDI4, FSKDR8, FSKDLG, FSKDEN).
C @param IOFF Byte offset (>=0 DEC RECORD, <0 slot-bound).
C @param ISZ Storage byte width (4 or 8).
C @param ISTR SOA byte stride (0 for scalar).
C @param IREF <0 marks SQL PK, >0 links enum handle, 0 none.
C @param IDAT Bound variable or SOA array.
C @param IERR Receives FSRDOK (0) or positive error code.
      SUBROUTINE FS77RF(IMET,IREC,FNAM,IKND,IOFF,ISZ,ISTR,IREF,IDAT,
     1 IERR)
      INTEGER IMET, IREC, IKND, IOFF, ISZ, ISTR, IREF, IDAT, IERR
      CHARACTER*(*) FNAM
      CALL FS7RFD(IMET,IREC,FNAM,IKND,IOFF,ISZ,ISTR,IREF,IDAT,IERR)
      RETURN
      END
C
C @brief Adds/binds a CHARACTER*(*) field on (IMET, IREC).
C @param IMET STRUCT_META handle.
C @param IREC RECORD_BINDING handle (0 if offset-only DEC RECORD).
C @param FNAM CHARACTER*(*) field name.
C @param IOFF Byte offset (>=0 DEC RECORD, <0 slot-bound).
C @param ISTR SOA byte stride (0 for scalar, LEN(CVAR) for array).
C @param CVAR Bound CHARACTER*(*) variable or array element (1).
C @param IERR Receives FSRDOK (0) or positive error code.
      SUBROUTINE FS77RH(IMET, IREC, FNAM, IOFF, ISTR, CVAR, IERR)
      INTEGER IMET, IREC, IOFF, ISTR, IERR
      CHARACTER*(*) FNAM, CVAR
      CALL FS7RCH(IMET, IREC, FNAM, IOFF, ISTR, CVAR, IERR)
      RETURN
      END
C
C @brief Serializes bound record (IREC>0) or DEC RECORD (IREC=0, BASE)
C to CHARACTER*(*) JSON.
C @param IMET STRUCT_META handle.
C @param IREC RECORD_BINDING handle (0 uses BASE).
C @param BASE DEC RECORD base variable when IREC=0.
C @param IMOD 0=compact, 1=pretty, 2=canonical JCS.
C @param JOUT Destination CHARACTER*(*) JSON buffer.
C @param LOUT Receives JSON byte length.
C @param IERR Receives FSRDOK (0) or positive error code.
      SUBROUTINE FS77R2(IMET, IREC, BASE, IMOD, JOUT, LOUT, IERR)
      INTEGER IMET, IREC, BASE, IMOD, LOUT, IERR
      CHARACTER*(*) JOUT
      CALL FS7R2J(IMET, IREC, BASE, IMOD, JOUT, LOUT, IERR)
      RETURN
      END
C
C @brief Deserializes CHARACTER*(*) JSON into bound record (IREC>0) or
C DEC RECORD (IREC=0, BASE).
C @param IMET STRUCT_META handle.
C @param IREC RECORD_BINDING handle (0 uses BASE).
C @param BASE DEC RECORD base variable when IREC=0.
C @param JSTR Source CHARACTER*(*) JSON text.
C @param IERR Receives FSRDOK (0) or positive error code.
      SUBROUTINE FS77J2(IMET, IREC, BASE, JSTR, IERR)
      INTEGER IMET, IREC, BASE, IERR
      CHARACTER*(*) JSTR
      CALL FS7J2R(IMET, IREC, BASE, JSTR, IERR)
      RETURN
      END
C
C @brief Creates an ENUM_META handle from CHARACTER*(*) ENAM.
C @param ENAM Enum type name.
C @param IRUL Case rule (0..9).
C @param LCI .TRUE. for ASCII case-insensitive matching.
C @param IENM Receives ENUM_META handle.
C @param IERR Receives FSRDOK (0) or positive error code.
      SUBROUTINE FS77EC(ENAM, IRUL, LCI, IENM, IERR)
      INTEGER IRUL, IENM, IERR, ICI
      LOGICAL LCI
      CHARACTER*(*) ENAM
      ICI = 0
      IF (LCI) ICI = 1
      CALL FS7ECR(ENAM, IRUL, ICI, IENM, IERR)
      RETURN
      END
C
C @brief Adds an enum variant (IOTH=0/1/3) or alias (IOTH=2) to IENM.
C @param IENM ENUM_META handle.
C @param IDNT Variant source identifier.
C @param WIRE Explicit wire name (blank => auto) or alias (IOTH=2).
C @param IVAL Enumerator INTEGER PARAMETER value (or 1-based idx).
C @param IOTH 0=normal, 1=@serde(other), 2=alias, 3=skip.
C @param IERR Receives FSRDOK (0) or positive error code.
      SUBROUTINE FS77EV(IENM, IDNT, WIRE, IVAL, IOTH, IERR)
      INTEGER IENM, IVAL, IOTH, IERR
      CHARACTER*(*) IDNT, WIRE
      CALL FS7EVR(IENM, IDNT, WIRE, IVAL, IOTH, IERR)
      RETURN
      END
C
C @brief Converts PARAMETER enum IVAL into CHARACTER*(*) SOUT.
C @param IENM ENUM_META handle.
C @param IVAL Enumerator INTEGER value.
C @param SOUT Destination CHARACTER*(*) wire string.
C @param LOUT Receives wire string byte length.
C @param IERR Receives FSRDOK (0) or positive error code.
      SUBROUTINE FS77ES(IENM, IVAL, SOUT, LOUT, IERR)
      INTEGER IENM, IVAL, LOUT, IERR
      CHARACTER*(*) SOUT
      CALL FS7E2S(IENM, IVAL, SOUT, LOUT, IERR)
      RETURN
      END
C
C @brief Parses CHARACTER*(*) SIN into PARAMETER enum OVAL.
C @param IENM ENUM_META handle.
C @param SIN Source CHARACTER*(*) wire string.
C @param OVAL Receives matched enumerator INTEGER value.
C @param IERR Receives FSRDOK (0) or positive error code.
      SUBROUTINE FS77SE(IENM, SIN, OVAL, IERR)
      INTEGER IENM, OVAL, IERR
      CHARACTER*(*) SIN
      CALL FS7S2E(IENM, SIN, OVAL, IERR)
      RETURN
      END
C
C @brief Opens DB (IOP=1), closes DB (IOP=2), or executes SQL (IOP=3).
C @param IOP Operation (1..3).
C @param IDB Input/output 1-based DB slot.
C @param SQL URL (IOP=1) or SQL text (IOP=3).
C @param IERR Receives FSRDOK (0) or positive error code.
      SUBROUTINE FS77QO(IOP, IDB, SQL, IERR)
      INTEGER IOP, IDB, IERR
      CHARACTER*(*) SQL
      CALL FS7QOP(IOP, IDB, SQL, IERR)
      RETURN
      END
C
C @brief Hydrates a scalar (INT, DBLE, LOGICAL, CHAR, ENUM) from SQL.
C @param IDB 1-based DB slot.
C @param SQL SQL SELECT query.
C @param IKND Field kind (FSKDI4, FSKDR8, FSKDLG, FSKDCH, FSKDEN).
C @param IENM ENUM_META handle when IKND=FSKDEN.
C @param IVAL Receives INTEGER or ENUM value.
C @param DVAL Receives DOUBLE PRECISION value.
C @param SOUT Receives CHARACTER*(*) value.
C @param LNULL Receives .TRUE. if SQL NULL, else .FALSE.
C @param IERR Receives FSRDOK (0) or positive error code.
      SUBROUTINE FS77QS(IDB,SQL,IKND,IENM,IVAL,DVAL,SOUT,LNULL,IERR)
      INTEGER IDB, IKND, IENM, IVAL, IERR, INUL
      DOUBLE PRECISION DVAL
      LOGICAL LNULL
      CHARACTER*(*) SQL, SOUT
      INUL = 0
      CALL FS7QSC(IDB,SQL,IKND,IENM,IVAL,DVAL,SOUT,INUL,IERR)
      LNULL = (INUL .NE. 0)
      RETURN
      END
C
C @brief Persists (IMOD=1), queries (IMOD=2), or renders IN-list (3)
C for 1D vectors and 2D column-major DOUBLE PRECISION matrices.
C @param IDB DB slot (1..2) or dialect ID (3).
C @param IMOD 1=insert, 2=query, 3=render IN (...).
C @param SQL SQL statement (1..2) or output predicate buffer (3).
C @param DVEC DOUBLE PRECISION vector/matrix buffer.
C @param LDR Leading column dimension (>= NROW).
C @param NROW Active rows (1/3) or max row capacity (2).
C @param NCOL Column count (>= 1).
C @param NOUT Receives hydrated rows (2) or SQL length (3).
C @param IERR Receives FSRDOK (0) or positive error code.
      SUBROUTINE FS77QV(IDB,IMOD,SQL,DVEC,LDR,NROW,NCOL,NOUT,IERR)
      INTEGER IDB, IMOD, LDR, NROW, NCOL, NOUT, IERR
      DOUBLE PRECISION DVEC(LDR, *)
      CHARACTER*(*) SQL
      CALL FS7QVC(IDB, IMOD, SQL, DVEC, LDR, NROW, NCOL, NOUT, IERR)
      RETURN
      END
C
C @brief Executes or renders single-record SQL DDL/DML (IOP 0..4 exec,
C 10..16 render into SQLO).
C @param IDB 1-based DB slot.
C @param IDIA SQL dialect (0..4).
C @param IOP Operation (0..4 or 10..16).
C @param IMET STRUCT_META handle.
C @param IREC RECORD_BINDING handle (0 uses BASE).
C @param BASE DEC RECORD base variable when IREC=0.
C @param SQLO Output SQL buffer (for IOP >= 10).
C @param LOUT Receives SQL byte length.
C @param IERR Receives FSRDOK (0) or positive error code.
      SUBROUTINE FS77QR(IDB,IDIA,IOP,IMET,IREC,BASE,SQLO,LOUT,IERR)
      INTEGER IDB, IDIA, IOP, IMET, IREC, BASE, LOUT, IERR
      CHARACTER*(*) SQLO
      CALL FS7QRC(IDB, IDIA, IOP, IMET, IREC, BASE, SQLO, LOUT, IERR)
      RETURN
      END
C
C @brief Bulk-persists SOA (IREC>0) or AOS (IREC=0, BASE, ISTR) record
C arrays to SQL.
C @param IDB 1-based DB slot.
C @param IDIA SQL dialect (0..4).
C @param LUPS .TRUE. for dialect UPSERT, .FALSE. for INSERT.
C @param IMET STRUCT_META handle.
C @param IREC SOA RECORD_BINDING handle (0 uses BASE).
C @param BASE AOS DEC RECORD array base when IREC=0.
C @param ISTR AOS element byte stride when IREC=0.
C @param NROW Number of rows to persist.
C @param IERR Receives FSRDOK (0) or positive error code.
      SUBROUTINE FS77QA(IDB,IDIA,LUPS,IMET,IREC,BASE,ISTR,NROW,IERR)
      INTEGER IDB, IDIA, IMET, IREC, BASE, ISTR, NROW, IERR, IUPS
      LOGICAL LUPS
      IUPS = 0
      IF (LUPS) IUPS = 1
      CALL FS7QRA(IDB, IDIA, IUPS, IMET, IREC, BASE, ISTR, NROW, IERR)
      RETURN
      END
C
C @brief Hydrates single record (MAXR=0) or SOA/AOS record array
C (MAXR>=1) from SQL SELECT.
C @param IDB 1-based DB slot.
C @param IMET STRUCT_META handle.
C @param IREC RECORD_BINDING handle (0 uses BASE).
C @param BASE Target DEC RECORD or AOS array when IREC=0.
C @param ISTR AOS element byte stride when IREC=0.
C @param SQL SQL SELECT query.
C @param MAXR 0 for single record, >=1 for max array rows.
C @param NOUT Receives hydrated row count.
C @param IERR Receives FSRDOK (0) or positive error code.
      SUBROUTINE FS77QH(IDB,IMET,IREC,BASE,ISTR,SQL,MAXR,NOUT,IERR)
      INTEGER IDB, IMET, IREC, BASE, ISTR, MAXR, NOUT, IERR
      CHARACTER*(*) SQL
      CALL FS7QHY(IDB,IMET,IREC,BASE,ISTR,SQL,MAXR,NOUT,IERR)
      RETURN
      END
C
C @brief Releases any 31-bit tagged handle.
C @param IHND Handle to release.
C @param IERR Receives FSRDOK (0) or positive error code.
      SUBROUTINE FS77FR(IHND, IERR)
      INTEGER IHND, IERR
      CALL FS7FRE(IHND, IERR)
      RETURN
      END
C
C @brief Formats an error code into CHARACTER*(*) SOUT.
C @param ICOD Error code to format.
C @param SOUT Destination CHARACTER*(*) buffer.
C @param LOUT Receives message byte length.
C @param IERR Receives FSRDOK (0) or positive error code.
      SUBROUTINE FS77ER(ICOD, SOUT, LOUT, IERR)
      INTEGER ICOD, LOUT, IERR
      CHARACTER*(*) SOUT
      CALL FS7ERR(ICOD, SOUT, LOUT, IERR)
      RETURN
      END
