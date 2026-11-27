C @file fsrd60.f
C @module fsrd60
C @brief IBM FORTRAN III (1958-1961) SUBROUTINE & FUNCTION SDK using
C packed 4-character A4 Hollerith buffers, IFSRDB boolean word masks,
C streaming push JSON chunks, enum<->Hollerith, and SOA SQL hydration.
C
C @brief Evaluates a portable 31-bit boolean bitmask operation (IOP:
C 1=set, 2=clear, 3=test 0/1, 4=toggle).
C @param IMASK Input bitmask word.
C @param IBIT 0-based bit index (0..30).
C @param IOP Bit operation (1..4).
C @return Updated mask, tested bit (0/1), or negative error (<0).
      FUNCTION IFS3BM(IMASK, IBIT, IOP)
      IFS3BM = IFSRDB(IMASK, IBIT, IOP)
      RETURN
      END
C
C @brief Creates a streaming push JSON parser handle.
C @param IDUMMY Unused dummy argument for 1958 FORTRAN III FUNCTION.
C @return Positive 31-bit PUSH_PARSER handle (>0) or negative err (<0).
      FUNCTION IFS3PC(IDUMMY)
      DIMENSION IDUM(1), IDV(2)
      IOP = 40
      IH = 0
      IA = 0
      IV = IDUMMY
      IDV(1) = 0
      IDV(2) = 0
      IDUM(1) = 0
      NL = 0
      IFS3PC = IFSRDF(IOP, IH, IA, IV, IDV, IDUM, NL)
      RETURN
      END
C
C @brief Feeds a packed A4 Hollerith JSON chunk (IMOD=2) or finalizes
C a push parser into OHND (IMOD=3).
C @param IMOD 2 to feed chunk, 3 to finish into OHND.
C @param IPSH Active PUSH_PARSER handle.
C @param IH4 Packed A4 Hollerith chunk words.
C @param NBYT Byte count in IH4 (when IMOD=2).
C @param OHND Receives finalized JSON_VAL handle (when IMOD=3).
C @param IERR Receives 0 on success or positive error code.
      SUBROUTINE FS3PSH(IMOD, IPSH, IH4, NBYT, OHND, IERR)
      DIMENSION IH4(1)
      INTEGER OHND
      IH = IPSH
      IF (IMOD - 3) 10, 20, 10
   10 NL = NBYT
      CALL FSRJPR(IMOD, IH4, NL, IH, IERR)
      RETURN
   20 NL = 0
      CALL FSRJPR(IMOD, IH4, NL, IH, IERR)
      OHND = NL
      RETURN
      END
C
C @brief Parses a packed A4 Hollerith JSON buffer into IHND.
C @param IH4 Packed A4 Hollerith JSON words.
C @param NBYT Active byte length in IH4.
C @param IHND Receives positive 31-bit JSON handle.
C @param IERR Receives 0 on success or positive error code.
      SUBROUTINE FS3JPR(IH4, NBYT, IHND, IERR)
      DIMENSION IH4(1)
      IHOL = 1
      NL = NBYT
      CALL FSRJPR(IHOL, IH4, NL, IHND, IERR)
      RETURN
      END
C
C @brief Serializes JSON handle IHND into packed A4 Hollerith words.
C @param IHND Active JSON handle.
C @param IH4 Destination A4 Hollerith word array.
C @param NCAP Capacity of IH4 in bytes (words * 4).
C @param LOUT Receives logical JSON byte length.
C @param IERR Receives 0 on success or positive error code.
      SUBROUTINE FS3JSR(IHND, IH4, NCAP, LOUT, IERR)
      DIMENSION IH4(1)
      IHOL = 1
      IMOD = 0
      CALL FSRJSR(IHND, IHOL, IMOD, IH4, NCAP, LOUT, IERR)
      RETURN
      END
C
C @brief Evaluates an A4 Hollerith RFC 6901 JSON Pointer on IHND.
C @param IHND Root JSON handle.
C @param IPTR Packed A4 JSON Pointer path.
C @param PLEN Active byte length of IPTR.
C @param OHND Receives borrowed matched JSON handle.
C @param IERR Receives 0 on success or positive error code.
      SUBROUTINE FS3PTR(IHND, IPTR, PLEN, OHND, IERR)
      DIMENSION IPTR(1)
      INTEGER PLEN, OHND
      IHOL = 1
      CALL FSRPTR(IHND, IHOL, IPTR, PLEN, OHND, IERR)
      RETURN
      END
C
C @brief Creates STRUCT_META + RECORD_BINDING from an A4 table name.
C @param INAM Packed A4 struct/table name.
C @param NBYT Active byte length of INAM.
C @param IRUL Case rule (0..9).
C @param IMET Receives STRUCT_META handle.
C @param IREC Receives RECORD_BINDING handle.
C @param IERR Receives 0 on success or positive error code.
      SUBROUTINE FS3RCR(INAM, NBYT, IRUL, IMET, IREC, IERR)
      DIMENSION INAM(1)
      IHOL = 1
      CALL FSRRCR(IHOL, INAM, NBYT, IRUL, IMET, IREC, IERR)
      RETURN
      END
C
C @brief Binds an A4/INTEGER/SOA variable onto (IMET, IREC).
C @param IMET STRUCT_META handle.
C @param IREC RECORD_BINDING handle.
C @param INAM Packed A4 field name.
C @param NBYT Byte length of INAM.
C @param IKND Field kind (3=I32, 12=A4, 15=ENUM).
C @param IDAT Target variable or SOA column array.
C @param ICAP Byte capacity.
C @param ISTR SOA byte stride (0 for scalar).
C @param IREF <0 marks PK, >0 links enum handle, 0 none.
C @param IERR Receives 0 on success or positive error code.
      SUBROUTINE FS3RBD(IMET,IREC,INAM,NBYT,IKND,IDAT,ICAP,ISTR,
     1 IREF,IERR)
      DIMENSION INAM(1), IDAT(1)
      IHOL = 1
      CALL FSRRBD(IMET, IREC, IHOL, INAM, NBYT, IKND, IDAT, ICAP,
     1 ISTR, IREF, IERR)
      RETURN
      END
C
C @brief Serializes bound record (IMET, IREC) to A4 Hollerith JSON.
C @param IMET STRUCT_META handle.
C @param IREC RECORD_BINDING handle.
C @param IH4 Output A4 Hollerith buffer.
C @param NCAP Byte capacity of IH4.
C @param LOUT Receives JSON byte length.
C @param IERR Receives 0 on success or positive error code.
      SUBROUTINE FS3R2H(IMET, IREC, IH4, NCAP, LOUT, IERR)
      DIMENSION IH4(1)
      IHOL = 1
      CALL FSRR2J(IMET, IREC, IHOL, IH4, NCAP, LOUT, IERR)
      RETURN
      END
C
C @brief Deserializes A4 Hollerith JSON into bound record (IMET, IREC).
C @param IMET STRUCT_META handle.
C @param IREC RECORD_BINDING handle.
C @param IH4 Input A4 Hollerith JSON buffer.
C @param NBYT Byte length of IH4.
C @param IERR Receives 0 on success or positive error code.
      SUBROUTINE FS3H2R(IMET, IREC, IH4, NBYT, IERR)
      DIMENSION IH4(1)
      IHOL = 1
      CALL FSRJ2R(IMET, IREC, IHOL, IH4, NBYT, IERR)
      RETURN
      END
C
C @brief Creates an ENUM_META handle from an A4 Hollerith name.
C @param INAM Packed A4 enum name.
C @param NBYT Byte length of INAM.
C @param IRUL Case rule (0..9).
C @param IENM Receives ENUM_META handle.
C @param IERR Receives 0 on success or positive error code.
      SUBROUTINE FS3ECR(INAM, NBYT, IRUL, IENM, IERR)
      DIMENSION INAM(1)
      IHOL = 1
      ICI = 1
      CALL FSRECR(IHOL, INAM, NBYT, IRUL, ICI, IENM, IERR)
      RETURN
      END
C
C @brief Adds an A4 Hollerith variant identifier to IENM.
C @param IENM ENUM_META handle.
C @param IDNT Packed A4 variant identifier.
C @param NBYT Byte length of IDNT.
C @param IVAL Enumerator integer code.
C @param IOTH Non-zero for @serde(other) fallback.
C @param IERR Receives 0 on success or positive error code.
      SUBROUTINE FS3EVR(IENM, IDNT, NBYT, IVAL, IOTH, IERR)
      DIMENSION IDNT(1)
      IHOL = 1
      CALL FSREVR(IENM, IHOL, IDNT, NBYT, IVAL, IOTH, IERR)
      RETURN
      END
C
C @brief Converts enum code IVAL into packed A4 Hollerith wire words.
C @param IENM ENUM_META handle.
C @param IVAL Enumerator integer code.
C @param IH4 Destination A4 Hollerith buffer.
C @param NCAP Byte capacity of IH4.
C @param LOUT Receives wire string byte length.
C @param IERR Receives 0 on success or positive error code.
      SUBROUTINE FS3E2H(IENM, IVAL, IH4, NCAP, LOUT, IERR)
      DIMENSION IH4(1)
      IHOL = 1
      CALL FSRE2S(IENM, IVAL, IHOL, IH4, NCAP, LOUT, IERR)
      RETURN
      END
C
C @brief Parses packed A4 Hollerith wire words into enum code IOUT.
C @param IENM ENUM_META handle.
C @param IH4 Source A4 Hollerith wire buffer.
C @param NBYT Byte length of IH4.
C @param IOUT Receives matched enumerator code.
C @param IERR Receives 0 on success or positive error code.
      SUBROUTINE FS3H2E(IENM, IH4, NBYT, IOUT, IERR)
      DIMENSION IH4(1)
      IHOL = 1
      CALL FSRS2E(IENM, IHOL, IH4, NBYT, IOUT, IERR)
      RETURN
      END
C
C @brief Opens (IOP=1), closes (IOP=2), or executes A4 SQL (IOP=3).
C @param IOP Operation (1..3).
C @param IDB 1-based DB slot.
C @param ISQL Packed A4 URL or SQL words.
C @param NBYT Byte length of ISQL.
C @param IERR Receives 0 on success or positive error code.
      SUBROUTINE FS3QEX(IOP, IDB, ISQL, NBYT, IERR)
      DIMENSION ISQL(1)
      IHOL = 1
      CALL FSRQEX(IOP, IDB, IHOL, ISQL, NBYT, IERR)
      RETURN
      END
C
C @brief Queries an INTEGER scalar from A4 SQL into IVAL + INUL.
C @param IDB 1-based DB slot.
C @param ISQL Packed A4 SELECT query.
C @param NBYT Byte length of ISQL.
C @param IVAL Receives hydrated INTEGER scalar.
C @param INUL Receives 1 if SQL NULL, else 0.
C @param IERR Receives 0 on success or positive error code.
      SUBROUTINE FS3QSC(IDB, ISQL, NBYT, IVAL, INUL, IERR)
      DIMENSION ISQL(1), IDV(2)
      IHOL = 1
      ITYP = 1
      IDV(1) = 0
      IDV(2) = 0
      CALL FSRQSC(IDB, IHOL, ISQL, NBYT, ITYP, IVAL, IDV, INUL, IERR)
      RETURN
      END
C
C @brief Executes record DDL (IOP=0), DML (1..4), or SOA bulk (>=5).
C @param IDB 1-based DB slot.
C @param IOP 0=DDL, 1..4=DML, >=5 SOA bulk UPSERT (IOP-4 rows).
C @param IMET STRUCT_META handle.
C @param IREC RECORD_BINDING handle.
C @param IERR Receives 0 on success or positive error code.
      SUBROUTINE FS3QRC(IDB, IOP, IMET, IREC, IERR)
      IF (IOP - 4) 10, 10, 20
   10 CALL FSRQRC(IDB, IOP, IMET, IREC, IERR)
      RETURN
   20 NROW = IOP - 4
      IUPS = 1
      CALL FSRQRA(IDB, IMET, IREC, NROW, IUPS, IERR)
      RETURN
      END
C
C @brief Hydrates single record (MAXR=0) or SOA array (MAXR>=1) from
C packed A4 SQL SELECT query.
C @param IDB 1-based DB slot.
C @param IMET STRUCT_META handle.
C @param IREC RECORD_BINDING handle.
C @param ISQL Packed A4 SELECT query.
C @param NBYT Byte length of ISQL.
C @param MAXR 0 for single record, >=1 for SOA max rows.
C @param NOUT Receives hydrated row count.
C @param IERR Receives 0 on success or positive error code.
      SUBROUTINE FS3QHY(IDB,IMET,IREC,ISQL,NBYT,MAXR,NOUT,IERR)
      DIMENSION ISQL(1)
      IHOL = 1
      CALL FSRQHY(IDB, IMET, IREC, IHOL, ISQL, NBYT, MAXR, NOUT, IERR)
      RETURN
      END
C
C @brief Releases all active handles and DB slots.
C @param IERR Receives 0 on success or positive error code.
      SUBROUTINE FS3CLN(IERR)
      CALL FSRCLN(IERR)
      RETURN
      END
