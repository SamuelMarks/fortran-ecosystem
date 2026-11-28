C @file test_era_05_fortran_66.f
C @brief End-to-end ANSI X3.9-1966 FORTRAN 66 verification of all 4
C pillars (JSON DOM/Pointer/Schema, A4 Hollerith record<->JSON,
C INTEGER enum<->A4 Hollerith, and SQLite<->{scalar, record, SOA})
C plus negative branches using 1-trip-safe DO loops and pure Hollerith.
      PROGRAM TS6605
      INTEGER IERR, IHJS, IHCH, IHSC, ILEN, HENM, IVAL, HMET, HREC
      INTEGER HMTS, HRCS, IDB, INUL, JDUM, IDUM(1), I, IRID(1), IRST(1)
      INTEGER ISID(2), ISST(2), HJSN(8), HPTR(2), HSJS(10), HOUT(16)
      INTEGER HNAM(2), HV1(2), HV2(2), HWIR(4), HRNM(2), HFID(2)
      INTEGER HFST(2), HFVL(2), HMEM(2), HQSC(9), HQHY(11)
      DOUBLE PRECISION DRVL(1), DSVL(2), DQVL
      COMMON /TS6RCM/ DRVL, DSVL, IRID, IRST, ISID, ISST
      DATA HJSN /4H{"k", 4H:77,, 4H"a":, 4H[5,9, 4H]}  ,
     1           4H    , 4H    , 4H    /
      DATA HPTR /4H/a/1, 4H    /
      DATA HSJS /4H{"ty, 4Hpe":, 4H"obj, 4Hect", 4H}   ,
     1           4H    , 4H    , 4H    , 4H    , 4H    /
      DATA HNAM /4HMODE, 4H    /
      DATA HV1  /4HFAST, 4H    /
      DATA HV2  /4HSLOW, 4H    /
      DATA HRNM /4HF66R, 4H    /
      DATA HFID /4HID  , 4H    /
      DATA HFST /4HMODE, 4H    /
      DATA HFVL /4HVAL , 4H    /
      DATA HMEM /4H:mem, 4Hory:/
      DATA HQSC /4HSELE, 4HCT V, 4HAL F, 4HROM , 4HF66R,
     1           4H WHE, 4HRE I, 4HD=1 , 4H    /
      DATA HQHY /4HSELE, 4HCT I, 4HD, M, 4HODE , 4HFROM,
     1           4H F66, 4HR OR, 4HDER , 4HBY I, 4HD   , 4H    /
      CALL FS6INI(IERR)
      IF (IERR .NE. 0) STOP 1
      CALL FS6BLK(HOUT, 0)
      CALL FS6BLK(HOUT, 16)
C     Pillar 1: JSON parse, Pointer, Schema validate, Serialize + errors
      CALL FS6JSN(0, IHJS, HJSN, 18, JDUM, IERR)
      IF (IERR .EQ. 0) STOP 2
      CALL FS6JSN(5, IHJS, HJSN, 18, JDUM, IERR)
      IF (IERR .EQ. 0) STOP 3
      CALL FS6JSN(1, IHJS, HJSN, 18, JDUM, IERR)
      IF (IERR .NE. 0 .OR. IHJS .LE. 0) STOP 4
      CALL FS6JSN(2, IHJS, HPTR, 4, IHCH, IERR)
      IF (IERR .NE. 0 .OR. IHCH .LE. 0) STOP 5
      CALL FS6JSN(1, IHSC, HSJS, 17, JDUM, IERR)
      IF (IERR .NE. 0) STOP 6
      CALL FS6JSN(3, IHSC, HJSN, 0, IHJS, IERR)
      IF (IERR .NE. 0) STOP 7
      CALL FS6JSN(4, IHJS, HOUT, 64, ILEN, IERR)
      IF (IERR .NE. 0 .OR. ILEN .LT. 10) STOP 8
C     Pillar 3: Enum <-> A4 Hollerith + negative branches
      CALL FS6ENM(0, HENM, 1, 1, HNAM, 4, IERR)
      IF (IERR .EQ. 0) STOP 9
      CALL FS6ENM(1, HENM, 1, 1, HNAM, 4, IERR)
      IF (IERR .NE. 0 .OR. HENM .LE. 0) STOP 10
      CALL FS6ENM(2, HENM, 10, 0, HV1, 4, IERR)
      IF (IERR .NE. 0) STOP 11
      CALL FS6ENM(2, HENM, 20, 1, HV2, 4, IERR)
      IF (IERR .NE. 0) STOP 12
      CALL FS6BLK(HWIR, 4)
      CALL FS6ENM(3, HENM, 10, 16, HWIR, ILEN, IERR)
      IF (IERR .NE. 0 .OR. ILEN .NE. 4) STOP 13
      IVAL = 0
      CALL FS6ENM(4, HENM, IVAL, 0, HWIR, 4, IERR)
      IF (IERR .NE. 0 .OR. IVAL .NE. 10) STOP 14
C     Pillar 2 & 4: Record & SOA <-> JSON and SQLite + scalar query
      CALL FS6SRD(0, 0, HMET, HREC, HRNM, 4, IDUM, 0, JDUM, 0, IERR)
      IF (IERR .EQ. 0) STOP 15
      CALL FS6SRD(11, 0, HMET, HREC, HRNM, 4, IDUM, 0, JDUM, 0, IERR)
      IF (IERR .EQ. 0) STOP 16
      CALL FS6SRD(1, 5, HMET, HREC, HRNM, 4, IDUM, 0, JDUM, 0, IERR)
      IF (IERR .NE. 0) STOP 17
      IRID(1) = 1
      IRST(1) = 10
      DRVL(1) = 12.5D0
      CALL FS6SRD(2, 4, HMET, HREC, HFID, 2, IRID, 3, 0, -1, IERR)
      IF (IERR .NE. 0) STOP 18
      CALL FS6SRD(2, 4, HMET, HREC, HFST, 4, IRST, 15, 0, HENM, IERR)
      IF (IERR .NE. 0) STOP 19
      CALL FSRRBF(HMET, HREC, 1, HFVL, 3, 7, DRVL, 8, 0, 0, IERR)
      IF (IERR .NE. 0) STOP 20
      CALL FS6BLK(HOUT, 16)
      CALL FS6SRD(3, 0, HMET, HREC, HOUT, 64, IDUM, 0, ILEN, 0, IERR)
      IF (IERR .NE. 0 .OR. ILEN .LT. 10) STOP 21
      IRID(1) = 0
      IRST(1) = 0
      DRVL(1) = 0.0D0
      CALL FS6SRD(4, 0, HMET, HREC, HOUT, ILEN, IDUM, 0, JDUM, 0, IERR)
      IF (IERR .NE. 0 .OR. IRID(1) .NE. 1 .OR. IRST(1) .NE. 10) STOP 22
      IDB = 1
      CALL FS6SRD(5, IDB, HMET, HREC, HMEM, 8, IDUM, 0, JDUM, 0, IERR)
      IF (IERR .NE. 0) STOP 23
      CALL FS6SRD(6, IDB, HMET, HREC, HMEM, 0, IDUM, 0, JDUM, 0, IERR)
      IF (IERR .NE. 0) STOP 24
      CALL FS6SRD(7, IDB, HMET, HREC, HMEM, 0, IDUM, 0, JDUM, 0, IERR)
      IF (IERR .NE. 0) STOP 25
      DQVL = 0.0D0
      CALL FS6QSC(IDB, HQSC, 31, 2, IVAL, DQVL, INUL, IERR)
      IF (IERR .NE. 0 .OR. INUL .NE. 0) STOP 26
      IF (DABS(DQVL - 12.5D0) .GT. 1.0D-6) STOP 27
C     SOA parallel columns bulk upsert + hydrate
      CALL FS6SRD(1, 5, HMTS, HRCS, HRNM, 4, IDUM, 0, JDUM, 0, IERR)
      IF (IERR .NE. 0) STOP 28
      DO 30 I = 1, 2
      ISID(I) = I
      ISST(I) = 10 * I
      DSVL(I) = 3.0D0 * DBLE(I)
   30 CONTINUE
      CALL FS6SRD(2, 4, HMTS, HRCS, HFID, 2, ISID, 3, 4, -1, IERR)
      CALL FS6SRD(2, 4, HMTS, HRCS, HFST, 4, ISST, 15, 4, HENM, IERR)
      CALL FSRRBF(HMTS, HRCS, 1, HFVL, 3, 7, DSVL, 8, 8, 0, IERR)
      IF (IERR .NE. 0) STOP 29
      CALL FS6SRD(8, IDB, HMTS, HRCS, HMEM, 0, IDUM, 2, JDUM, 0, IERR)
      IF (IERR .NE. 0) STOP 30
      ISID(1) = 0
      ISID(2) = 0
      CALL FS6SRD(9, IDB, HMTS, HRCS, HQHY, 40, IDUM, 2, ILEN, 0, IERR)
      IF (IERR .NE. 0 .OR. ILEN .NE. 2 .OR. ISID(1) .NE. 1) STOP 31
      CALL FS6SRD(10, IDB, HMTS, HRCS, HMEM, 0, IDUM, 0, JDUM, 0, IERR)
      IF (IERR .NE. 0) STOP 32
      CALL FS6CLN(IERR)
      IF (IERR .NE. 0) STOP 33
      STOP
      END
