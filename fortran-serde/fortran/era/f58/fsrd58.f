C @file fsrd58.f
C @module fsrd58
C @brief IBM FORTRAN II (1958) SUBROUTINE SDK + COMMON /FSR2CM/
C covering JSON, COMMON/EQUIVALENCE record<->JSON, enum<->A1 string,
C and SQL<->{scalar, vector, record, SOA record array} using CALL,
C RETURN, COMMON, unpacked A1 arrays, and 3-way arithmetic IF.
C
C @brief Initializes FORTRAN II serde state and /FSR2CM/ status block.
C @class FSR2CM Shared FORTRAN II status and active handle COMMON block
C (`I2LAST`, `I2DBSL`, `I2JSHD`, `I2METD`, `I2RECD`, `I2ENMD`).
C @param IERR Receives 0 on success or positive error code.
      SUBROUTINE FS2INI(IERR)
      COMMON /FSR2CM/ I2LAST, I2DBSL, I2JSHD, I2METD, I2RECD, I2ENMD
      CALL FSRINI(IERR)
      I2LAST = IERR
      I2DBSL = 0
      I2JSHD = 0
      I2METD = 0
      I2RECD = 0
      I2ENMD = 0
      RETURN
      END
C
C @brief Releases all active handles and resets /FSR2CM/.
C @param IERR Receives 0 on success or positive error code.
      SUBROUTINE FS2CLN(IERR)
      COMMON /FSR2CM/ I2LAST, I2DBSL, I2JSHD, I2METD, I2RECD, I2ENMD
      CALL FSRCLN(IERR)
      I2LAST = IERR
      I2DBSL = 0
      I2JSHD = 0
      I2METD = 0
      I2RECD = 0
      I2ENMD = 0
      RETURN
      END
C
C @brief Parses an unpacked A1 JSON buffer into IHND and /FSR2CM/.
C @param IA1 Unpacked A1 JSON buffer.
C @param ILEN Active character length in IA1.
C @param IHND Receives positive 31-bit JSON handle.
C @param IERR Receives 0 on success or positive error code.
      SUBROUTINE FS2JPR(IA1, ILEN, IHND, IERR)
      COMMON /FSR2CM/ I2LAST, I2DBSL, I2JSHD, I2METD, I2RECD, I2ENMD
      DIMENSION IA1(1)
      IHOL = 0
      NLEN = ILEN
      CALL FSRJPR(IHOL, IA1, NLEN, IHND, IERR)
      I2LAST = IERR
      IF (IERR) 10, 20, 10
   10 RETURN
   20 I2JSHD = IHND
      RETURN
      END
C
C @brief Serializes JSON handle IHND into unpacked A1 buffer IA1.
C @param IHND Active JSON handle.
C @param IA1 Destination unpacked A1 buffer.
C @param ICAP Element capacity of IA1.
C @param LOUT Receives serialized character length.
C @param IERR Receives 0 on success or positive error code.
      SUBROUTINE FS2JSR(IHND, IA1, ICAP, LOUT, IERR)
      COMMON /FSR2CM/ I2LAST, I2DBSL, I2JSHD, I2METD, I2RECD, I2ENMD
      DIMENSION IA1(1)
      IHOL = 0
      IMOD = 0
      CALL FSRJSR(IHND, IHOL, IMOD, IA1, ICAP, LOUT, IERR)
      I2LAST = IERR
      RETURN
      END
C
C @brief Reads an INTEGER scalar key from JSON object IHND.
C @param IHND Active JSON object handle.
C @param IKEY Unpacked A1 key buffer.
C @param KLEN Length of IKEY.
C @param IVAL Receives extracted INTEGER value.
C @param IERR Receives 0 on success or positive error code.
      SUBROUTINE FS2JGI(IHND, IKEY, KLEN, IVAL, IERR)
      COMMON /FSR2CM/ I2LAST, I2DBSL, I2JSHD, I2METD, I2RECD, I2ENMD
      DIMENSION IKEY(1), IDV(2)
      IHOL = 0
      ITYP = 1
      IDV(1) = 0
      IDV(2) = 0
      CALL FSRJGT(IHND, IHOL, IKEY, KLEN, ITYP, IVAL, IDV, IERR)
      I2LAST = IERR
      RETURN
      END
C
C @brief Creates paired STRUCT_META + RECORD_BINDING handles from A1.
C @param INAM Unpacked A1 struct/table name.
C @param NLEN Length of INAM.
C @param IRUL Case rule (0..9).
C @param IMET Receives STRUCT_META handle.
C @param IREC Receives RECORD_BINDING handle.
C @param IERR Receives 0 on success or positive error code.
      SUBROUTINE FS2RCR(INAM, NLEN, IRUL, IMET, IREC, IERR)
      COMMON /FSR2CM/ I2LAST, I2DBSL, I2JSHD, I2METD, I2RECD, I2ENMD
      DIMENSION INAM(1)
      IHOL = 0
      CALL FSRRCR(IHOL, INAM, NLEN, IRUL, IMET, IREC, IERR)
      I2LAST = IERR
      IF (IERR) 10, 20, 10
   10 RETURN
   20 I2METD = IMET
      I2RECD = IREC
      RETURN
      END
C
C @brief Binds a COMMON/EQUIVALENCE/SOA variable onto (IMET, IREC).
C @param IMET STRUCT_META handle.
C @param IREC RECORD_BINDING handle.
C @param INAM Unpacked A1 field name.
C @param NLEN Length of INAM.
C @param IKND Field kind (3=I32, 6=F32, 11=A1, 15=ENUM).
C @param IDAT Target variable or SOA column array.
C @param ICAP Byte/element capacity.
C @param ISTR SOA byte stride (0 for scalar).
C @param IREF <0 marks PK, >0 links enum handle, 0 none.
C @param IERR Receives 0 on success or positive error code.
      SUBROUTINE FS2RBD(IMET,IREC,INAM,NLEN,IKND,IDAT,ICAP,ISTR,
     1 IREF,IERR)
      COMMON /FSR2CM/ I2LAST, I2DBSL, I2JSHD, I2METD, I2RECD, I2ENMD
      DIMENSION INAM(1), IDAT(1)
      IHOL = 0
      CALL FSRRBD(IMET, IREC, IHOL, INAM, NLEN, IKND, IDAT, ICAP,
     1 ISTR, IREF, IERR)
      I2LAST = IERR
      RETURN
      END
C
C @brief Serializes bound record (IMET, IREC) to unpacked A1 JSON.
C @param IMET STRUCT_META handle.
C @param IREC RECORD_BINDING handle.
C @param IA1 Output A1 JSON buffer.
C @param ICAP Capacity of IA1.
C @param LOUT Receives JSON character length.
C @param IERR Receives 0 on success or positive error code.
      SUBROUTINE FS2R2J(IMET, IREC, IA1, ICAP, LOUT, IERR)
      COMMON /FSR2CM/ I2LAST, I2DBSL, I2JSHD, I2METD, I2RECD, I2ENMD
      DIMENSION IA1(1)
      IHOL = 0
      CALL FSRR2J(IMET, IREC, IHOL, IA1, ICAP, LOUT, IERR)
      I2LAST = IERR
      RETURN
      END
C
C @brief Deserializes unpacked A1 JSON into bound record (IMET, IREC).
C @param IMET STRUCT_META handle.
C @param IREC RECORD_BINDING handle.
C @param IA1 Input A1 JSON buffer.
C @param ILEN Active length of IA1.
C @param IERR Receives 0 on success or positive error code.
      SUBROUTINE FS2J2R(IMET, IREC, IA1, ILEN, IERR)
      COMMON /FSR2CM/ I2LAST, I2DBSL, I2JSHD, I2METD, I2RECD, I2ENMD
      DIMENSION IA1(1)
      IHOL = 0
      CALL FSRJ2R(IMET, IREC, IHOL, IA1, ILEN, IERR)
      I2LAST = IERR
      RETURN
      END
C
C @brief Creates an ENUM_META handle from an unpacked A1 name.
C @param INAM Unpacked A1 enum name.
C @param NLEN Length of INAM.
C @param IRUL Case rule (0..9).
C @param IENM Receives ENUM_META handle.
C @param IERR Receives 0 on success or positive error code.
      SUBROUTINE FS2ECR(INAM, NLEN, IRUL, IENM, IERR)
      COMMON /FSR2CM/ I2LAST, I2DBSL, I2JSHD, I2METD, I2RECD, I2ENMD
      DIMENSION INAM(1)
      IHOL = 0
      ICI = 1
      CALL FSRECR(IHOL, INAM, NLEN, IRUL, ICI, IENM, IERR)
      I2LAST = IERR
      IF (IERR) 10, 20, 10
   10 RETURN
   20 I2ENMD = IENM
      RETURN
      END
C
C @brief Adds a variant to ENUM_META handle IENM.
C @param IENM ENUM_META handle.
C @param IDNT Unpacked A1 variant identifier.
C @param ILEN Length of IDNT.
C @param IVAL Integer enumerator code.
C @param IOTH Non-zero to mark @serde(other) fallback.
C @param IERR Receives 0 on success or positive error code.
      SUBROUTINE FS2EVR(IENM, IDNT, ILEN, IVAL, IOTH, IERR)
      COMMON /FSR2CM/ I2LAST, I2DBSL, I2JSHD, I2METD, I2RECD, I2ENMD
      DIMENSION IDNT(1)
      IHOL = 0
      CALL FSREVR(IENM, IHOL, IDNT, ILEN, IVAL, IOTH, IERR)
      I2LAST = IERR
      RETURN
      END
C
C @brief Converts enum code IVAL to unpacked A1 wire string.
C @param IENM ENUM_META handle.
C @param IVAL Enumerator integer code.
C @param IA1 Destination A1 array.
C @param ICAP Element capacity of IA1.
C @param LOUT Receives wire string length.
C @param IERR Receives 0 on success or positive error code.
      SUBROUTINE FS2E2S(IENM, IVAL, IA1, ICAP, LOUT, IERR)
      COMMON /FSR2CM/ I2LAST, I2DBSL, I2JSHD, I2METD, I2RECD, I2ENMD
      DIMENSION IA1(1)
      IHOL = 0
      CALL FSRE2S(IENM, IVAL, IHOL, IA1, ICAP, LOUT, IERR)
      I2LAST = IERR
      RETURN
      END
C
C @brief Parses unpacked A1 wire string into enum code IOUT.
C @param IENM ENUM_META handle.
C @param IA1 Input A1 wire string.
C @param ILEN Length of IA1.
C @param IOUT Receives matched enumerator integer code.
C @param IERR Receives 0 on success or positive error code.
      SUBROUTINE FS2S2E(IENM, IA1, ILEN, IOUT, IERR)
      COMMON /FSR2CM/ I2LAST, I2DBSL, I2JSHD, I2METD, I2RECD, I2ENMD
      DIMENSION IA1(1)
      IHOL = 0
      CALL FSRS2E(IENM, IHOL, IA1, ILEN, IOUT, IERR)
      I2LAST = IERR
      RETURN
      END
C
C @brief Opens (IOP=1), closes (IOP=2), or executes SQL (IOP=3).
C @param IOP Operation (1..3).
C @param IDB 1-based DB slot (output when IOP=1).
C @param ISQL Unpacked A1 URL or SQL statement.
C @param NLEN Length of ISQL.
C @param IERR Receives 0 on success or positive error code.
      SUBROUTINE FS2QEX(IOP, IDB, ISQL, NLEN, IERR)
      COMMON /FSR2CM/ I2LAST, I2DBSL, I2JSHD, I2METD, I2RECD, I2ENMD
      DIMENSION ISQL(1)
      IHOL = 0
      CALL FSRQEX(IOP, IDB, IHOL, ISQL, NLEN, IERR)
      I2LAST = IERR
      IF (IERR) 10, 20, 10
   10 RETURN
   20 IF (IOP - 1) 10, 30, 10
   30 I2DBSL = IDB
      RETURN
      END
C
C @brief Queries a single INTEGER scalar from SQL into IVAL + INUL.
C @param IDB 1-based DB slot.
C @param ISQL Unpacked A1 SELECT query.
C @param NLEN Length of ISQL.
C @param IVAL Receives hydrated INTEGER scalar.
C @param INUL Receives 1 if SQL NULL, else 0.
C @param IERR Receives 0 on success or positive error code.
      SUBROUTINE FS2QSC(IDB, ISQL, NLEN, IVAL, INUL, IERR)
      COMMON /FSR2CM/ I2LAST, I2DBSL, I2JSHD, I2METD, I2RECD, I2ENMD
      DIMENSION ISQL(1), IDV(2)
      IHOL = 0
      ITYP = 1
      IDV(1) = 0
      IDV(2) = 0
      CALL FSRQSC(IDB, IHOL, ISQL, NLEN, ITYP, IVAL, IDV, INUL, IERR)
      I2LAST = IERR
      RETURN
      END
C
C @brief Executes single-record SQL DDL (IOP=0) or DML (IOP=1..4) or
C SOA bulk UPSERT (IOP>=5, where IOP-4 = row count!).
C @param IDB 1-based DB slot.
C @param IOP 0=DDL, 1=INSERT, 2=UPSERT, 3=UPDATE, 4=DELETE, >=5 SOA.
C @param IMET STRUCT_META handle.
C @param IREC RECORD_BINDING handle.
C @param IERR Receives 0 on success or positive error code.
      SUBROUTINE FS2QRC(IDB, IOP, IMET, IREC, IERR)
      COMMON /FSR2CM/ I2LAST, I2DBSL, I2JSHD, I2METD, I2RECD, I2ENMD
      IF (IOP - 4) 10, 10, 20
   10 CALL FSRQRC(IDB, IOP, IMET, IREC, IERR)
      I2LAST = IERR
      RETURN
   20 NROW = IOP - 4
      IUPS = 1
      CALL FSRQRA(IDB, IMET, IREC, NROW, IUPS, IERR)
      I2LAST = IERR
      RETURN
      END
C
C @brief Hydrates single record (MAXR=0) or SOA array (MAXR>=1) from
C unpacked A1 SQL SELECT query.
C @param IDB 1-based DB slot.
C @param IMET STRUCT_META handle.
C @param IREC RECORD_BINDING handle.
C @param ISQL Unpacked A1 SELECT query.
C @param NLEN Length of ISQL.
C @param MAXR 0 for single record, >=1 for SOA max rows.
C @param NOUT Receives hydrated row count.
C @param IERR Receives 0 on success or positive error code.
      SUBROUTINE FS2QHY(IDB,IMET,IREC,ISQL,NLEN,MAXR,NOUT,IERR)
      COMMON /FSR2CM/ I2LAST, I2DBSL, I2JSHD, I2METD, I2RECD, I2ENMD
      DIMENSION ISQL(1)
      IHOL = 0
      CALL FSRQHY(IDB, IMET, IREC, IHOL, ISQL, NLEN, MAXR, NOUT, IERR)
      I2LAST = IERR
      RETURN
      END
C
C @brief Releases a 31-bit tagged handle.
C @param IHND Handle to release.
C @param IERR Receives 0 on success or positive error code.
      SUBROUTINE FS2FRE(IHND, IERR)
      COMMON /FSR2CM/ I2LAST, I2DBSL, I2JSHD, I2METD, I2RECD, I2ENMD
      CALL FSRFRE(IHND, IERR)
      I2LAST = IERR
      RETURN
      END
