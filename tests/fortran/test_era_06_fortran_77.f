C @file test_era_06_fortran_77.f
C @brief End-to-end ANSI X3.9-1978 FORTRAN 77 verification of all 4
C pillars via INCLUDE 'fortran_serde_f77.inc', CHARACTER*(*) JSON,
C PARAMETER enum<->str, COMMON & DEC STRUCTURE/RECORD <-> JSON & SQL
C (single + SOA/AOS arrays), 2D matrix SQL, and error branches.
      PROGRAM TS7706
      IMPLICIT NONE
      INCLUDE 'fortran_serde_f77.inc'
      INTEGER IERR, IHJS, IHOB, IHCH, IHSC, LOUT, IVAL, IENM, IMET
      INTEGER IREC, IMTS, IRCS, IDB, NOUT, IDUM, IOFF
      INTEGER CID, CSTS, SID(3), SSTS(3)
      DOUBLE PRECISION DVAL, CSCR, DVEC(4, 2), DOUT(4, 2)
      LOGICAL LVAL, LNULL, CLOG
      CHARACTER*16 CNAM, SNAM(3), SWIR
      CHARACTER*64 SOUT, SQLO
      CHARACTER*256 JOUT
      COMMON /CM77DT/ CSCR, CID, CSTS, CLOG, CNAM
      COMMON /CM77SO/ SID, SSTS
      COMMON /CM77SN/ SNAM
#ifdef FORTRAN_SERDE_HAS_DEC_STRUCTURE
C @brief DEC STRUCTURE DTO for FORTRAN 77 byte-offset reflection tests.
      STRUCTURE /S77DTO/
        INTEGER DID
        INTEGER DSTS
        UNION
          MAP
            DOUBLE PRECISION DSCR
          END MAP
          MAP
            INTEGER IDSC(2)
          END MAP
        END UNION
      END STRUCTURE
      RECORD /S77DTO/ DREC, DARR(2)
      INTEGER IMTD, OFF1, OFF2, OFF3
#endif
      CALL FS77IN(IERR)
      IF (IERR .NE. FSRDOK) STOP 1
C     Verify all PARAMETER constants from fortran_serde_f77.inc
      IVAL = FSRDOK + FSERRM + FSERRA + FSERIO + FSERSY + FSERNF
     1     + FSERPR + FSERSQ + FSERBD + FSERST + FSERCN + FSERTX
     2     + FSERDC + FSEREB + FSERNS + FSERTM + FSEROR + FSEROV
     3     + FSERUE + FSERMR + FSERVL + FSERSC + FSERPT + FSERCM
     4     + FSERRC + FSERBS + FSERTR + FSERNP + FSERIH + FSERSH
     5     + FSERBT + FSERHF + FSERHD + FSERDR + FSERDT + FSEROW
      IF (IVAL .NE. 630) STOP 1
      IVAL = FSCSNO + FSCSLO + FSCSUP + FSCSPA + FSCSCA + FSCSSN
     1     + FSCSCN + FSCSKB + FSCSCK + FSCSTR
      IF (IVAL .NE. 45) STOP 1
      IVAL = FSKDI1 + FSKDI2 + FSKDI4 + FSKDI8 + FSKDR4 + FSKDR8
     1     + FSKDLG + FSKDCH + FSKDA1 + FSKDA4 + FSKDDC + FSKDEN
      IF (IVAL .NE. 92) STOP 1
      IVAL = FSDLSL + FSDLPG + FSDLMY + FSDLDB + FSDLOD
     1     + FSJSNL + FSJSST + FSJSNM + FSJSOB + FSJSAR + FSJSBL
      IF (IVAL .NE. 31) STOP 1
C     Pillar 1: JSON parse/get/set/pointer/path/patch/schema/serialize
      CALL FS77JP(1, '{"n":42,"r":3.5,"ok":true,"s":"hi","a":[7,8]}',
     1 IHJS, IERR)
      IF (IERR .NE. FSRDOK .OR. IHJS .LE. 0) STOP 2
      CALL FS77JG(IHJS, 'n', 1, IVAL, DVAL, LVAL, SOUT, LOUT, IERR)
      IF (IERR .NE. FSRDOK .OR. IVAL .NE. 42) STOP 3
      CALL FS77JG(IHJS, 'r', 2, IVAL, DVAL, LVAL, SOUT, LOUT, IERR)
      IF (IERR .NE. FSRDOK .OR. DABS(DVAL - 3.5D0) .GT. 1.0D-6) STOP 4
      CALL FS77JG(IHJS, 'ok', 3, IVAL, DVAL, LVAL, SOUT, LOUT, IERR)
      IF (IERR .NE. FSRDOK .OR. (.NOT. LVAL)) STOP 5
      CALL FS77JG(IHJS, 's', 4, IVAL, DVAL, LVAL, SOUT, LOUT, IERR)
      IF (IERR .NE. FSRDOK .OR. SOUT(1:LOUT) .NE. 'hi') STOP 6
      IHOB = 0
      CALL FS77JT(IHOB, 'x', 1, 99, 0.0D0, .FALSE., ' ', IERR)
      IF (IERR .NE. FSRDOK .OR. IHOB .LE. 0) STOP 7
      CALL FS77JT(IHOB, 'f', 3, 0, 0.0D0, .TRUE., ' ', IERR)
      IF (IERR .NE. FSRDOK) STOP 8
      CALL FS77JT(IHOB, 'f2', 3, 0, 0.0D0, .FALSE., ' ', IERR)
      IF (IERR .NE. FSRDOK) STOP 9
      CALL FS77PT(0, IHJS, '/a/1', IHCH, IERR)
      IF (IERR .NE. FSRDOK .OR. IHCH .LE. 0) STOP 10
      CALL FS77JP(0, '{"type":"object"}', IHSC, IERR)
      CALL FS77PT(4, IHSC, ' ', IHJS, IERR)
      IF (IERR .NE. FSRDOK) STOP 11
      CALL FS77JS(IHJS, 0, JOUT, LOUT, IERR)
      IF (IERR .NE. FSRDOK .OR. LOUT .LE. 10) STOP 12
      CALL FS77FR(IHOB, IERR)
      IF (IERR .NE. FSRDOK) STOP 13
C     Pillar 3: PARAMETER enum <-> CHARACTER*(*) (CI + non-CI + error)
      CALL FS77EC('Role', FSCSSN, .FALSE., IENM, IERR)
      IF (IERR .NE. FSRDOK) STOP 14
      CALL FS77FR(IENM, IERR)
      CALL FS77EC('Status', FSCSSN, .TRUE., IENM, IERR)
      IF (IERR .NE. FSRDOK) STOP 15
      CALL FS77EV(IENM, 'ActiveRun', ' ', 1, 0, IERR)
      CALL FS77EV(IENM, 'IdleWait', 'idle', 2, 0, IERR)
      CALL FS77EV(IENM, 'idle_alias', 'IDLE_NOW', 1, 2, IERR)
      CALL FS77ES(IENM, 1, SWIR, LOUT, IERR)
      IF (IERR .NE. FSRDOK .OR. SWIR(1:LOUT) .NE. 'active_run') STOP 16
      CALL FS77SE(IENM, 'ACTIVE_RUN', IVAL, IERR)
      IF (IERR .NE. FSRDOK .OR. IVAL .NE. 1) STOP 17
      CALL FS77SE(IENM, 'NO_SUCH', IVAL, IERR)
      IF (IERR .NE. FSERUE) STOP 18
C     Pillar 2 & 4: COMMON record & SOA arrays <-> JSON & SQLite + 2D
      CALL FS77RC('f77_obs', 0, FSCSSN, IMET, IREC, IERR)
      CALL FS77RF(IMET, IREC, 'id', FSKDI4, -1, 4, 0, -1, CID, IERR)
      CALL FS77RF(IMET, IREC, 'status', FSKDEN, -1, 4, 0, IENM, CSTS,
     1 IERR)
      CALL FS77RH(IMET, IREC, 'name', -1, 0, CNAM, IERR)
      CID = 10
      CSTS = 1
      CNAM = 'ALPHA'
      IDUM = 0
      CALL FS77R2(IMET, IREC, IDUM, 0, JOUT, LOUT, IERR)
      IF (IERR .NE. FSRDOK) STOP 19
      CID = 0
      CNAM = ' '
      CALL FS77J2(IMET, IREC, IDUM, JOUT(1:LOUT), IERR)
      IF (IERR .NE. FSRDOK .OR. CID .NE. 10) STOP 20
      IDB = 0
      CALL FS77QO(1, IDB, ':memory:', IERR)
      IF (IERR .NE. FSRDOK .OR. IDB .LE. 0) STOP 21
      CALL FS77QR(IDB, FSDLSL, 0, IMET, IREC, IDUM, SQLO, LOUT, IERR)
      IF (IERR .NE. FSRDOK) STOP 22
      CALL FS77QR(IDB, FSDLSL, 1, IMET, IREC, IDUM, SQLO, LOUT, IERR)
      IF (IERR .NE. FSRDOK) STOP 23
      CALL FS77QS(IDB, 'SELECT id FROM f77_obs WHERE id=10', FSKDI4, 0,
     1 IVAL, DVAL, SOUT, LNULL, IERR)
      IF (IERR .NE. FSRDOK .OR. LNULL .OR. IVAL .NE. 10) STOP 24
C     SOA parallel arrays insert & upsert & hydrate
      CALL FS77RC('f77_obs', 0, FSCSSN, IMTS, IRCS, IERR)
      CALL FS77RF(IMTS, IRCS, 'id', FSKDI4, -1, 4, 4, -1, SID(1), IERR)
      CALL FS77RF(IMTS, IRCS, 'status', FSKDEN, -1, 4, 4, IENM,
     1 SSTS(1), IERR)
      CALL FS77RH(IMTS, IRCS, 'name', -1, 16, SNAM(1), IERR)
      SID(1) = 11
      SID(2) = 12
      SSTS(1) = 1
      SSTS(2) = 2
      SNAM(1) = 'BETA'
      SNAM(2) = 'GAMMA'
      CALL FS77QA(IDB, FSDLSL, .FALSE., IMTS, IRCS, IDUM, 0, 2, IERR)
      IF (IERR .NE. FSRDOK) STOP 25
      CALL FS77QA(IDB, FSDLSL, .TRUE., IMTS, IRCS, IDUM, 0, 2, IERR)
      IF (IERR .NE. FSRDOK) STOP 26
      CALL FS77QH(IDB, IMTS, IRCS, IDUM, 0,
     1 'SELECT id, status, name FROM f77_obs ORDER BY id', 3, NOUT,
     2 IERR)
      IF (IERR .NE. FSRDOK .OR. NOUT .NE. 3 .OR. SID(1) .NE. 10) STOP 27
C     2D submatrix (LDR=4, NROW=2, NCOL=2) SQL roundtrip + IN-list
      CALL FS77QO(3, IDB, 'CREATE TABLE m77 (c1 REAL, c2 REAL)', IERR)
      DVEC(1, 1) = 1.5D0
      DVEC(2, 1) = 2.5D0
      DVEC(1, 2) = 3.5D0
      DVEC(2, 2) = 4.5D0
      CALL FS77QV(IDB, 1, 'INSERT INTO m77 VALUES (?, ?)', DVEC, 4, 2,
     1 2, NOUT, IERR)
      IF (IERR .NE. FSRDOK) STOP 28
      CALL FS77QV(IDB, 2, 'SELECT c1, c2 FROM m77', DOUT, 4, 2, 2,
     1 NOUT, IERR)
      IF (IERR .NE. FSRDOK .OR. NOUT .NE. 2) STOP 29
      CALL FS77QV(FSDLSL, 3, SQLO, DVEC, 4, 2, 1, LOUT, IERR)
      IF (IERR .NE. FSRDOK .OR. LOUT .LE. 3) STOP 30
      CALL FS77OF(SID(1), SID(2), IOFF, IERR)
      IF (IERR .NE. FSRDOK .OR. IOFF .NE. 4) STOP 31
#ifdef FORTRAN_SERDE_HAS_DEC_STRUCTURE
      CALL TS7DEC(IENM, IMTD, DREC, DARR, OFF1, OFF2, OFF3, JOUT, LOUT,
     1 IERR)
      IF (IERR .NE. FSRDOK .OR. DARR(1).DID .NE. 77) STOP 33
#endif
      CALL FS77ER(FSERUE, SOUT, LOUT, IERR)
      IF (IERR .NE. FSRDOK .OR. LOUT .LE. 0) STOP 34
      CALL FS77QO(2, IDB, ' ', IERR)
      CALL FS77CL(IERR)
      IF (IERR .NE. FSRDOK) STOP 35
      STOP
      END
#ifdef FORTRAN_SERDE_HAS_DEC_STRUCTURE
C @brief Exercises DEC STRUCTURE/RECORD byte-offset reflection in F77.
C @param IENM Active enum handle.
C @param IMTD Receives DEC struct metadata handle.
C @param DREC Single DEC RECORD instance.
C @param DARR Two-element DEC RECORD array.
C @param OFF1 Receives DID byte offset.
C @param OFF2 Receives DSTS byte offset.
C @param OFF3 Receives DSCR byte offset.
C @param JOUT Scratch JSON buffer.
C @param LOUT Receives JSON byte length.
C @param IERR Receives status code.
      SUBROUTINE TS7DEC(IENM, IMTD, DREC, DARR, OFF1, OFF2, OFF3, JOUT,
     1 LOUT, IERR)
      IMPLICIT NONE
C @brief DEC STRUCTURE/RECORD DTO matching main program layout.
      STRUCTURE /S77DTO/
        INTEGER DID
        INTEGER DSTS
        UNION
          MAP
            DOUBLE PRECISION DSCR
          END MAP
          MAP
            INTEGER IDSC(2)
          END MAP
        END UNION
      END STRUCTURE
      INTEGER IENM, IMTD, OFF1, OFF2, OFF3, LOUT, IERR, IREC, IDUM
      RECORD /S77DTO/ DREC, DARR(2)
      CHARACTER*(*) JOUT
      IDUM = 0
      CALL FS77RC('dec_tbl', 16, 5, IMTD, IREC, IERR)
      CALL FS7OFF(DREC, DREC.DID, OFF1, IERR)
      CALL FS7OFF(DREC, DREC.DSTS, OFF2, IERR)
      CALL FS7OFF(DREC, DREC.IDSC(1), OFF3, IERR)
      CALL FS77RF(IMTD, 0, 'id', 3, OFF1, 4, 0, -1, IDUM, IERR)
      CALL FS77RF(IMTD, 0, 'status', 15, OFF2, 4, 0, IENM, IDUM,
     1 IERR)
      CALL FS77RF(IMTD, 0, 'score', 7, OFF3, 8, 0, 0, IDUM, IERR)
      DREC.DID = 77
      DREC.DSTS = 2
      DREC.DSCR = 9.25D0
      CALL FS7R2J(IMTD, 0, DREC, 0, JOUT, LOUT, IERR)
      IF (IERR .NE. 0) RETURN
      DARR(1).DID = 0
      CALL FS7J2R(IMTD, 0, DARR(1), JOUT(1:LOUT), IERR)
      RETURN
      END
#endif
