C @file f66_steam_catalog_serde.f
C @brief Strict ANSI X3.9-1966 FORTRAN 66 runnable example demonstrating
C steam-table A4 Hollerith phase enum <-> wire text, record <-> JSON,
C and parameterized SQLite persistence & scalar enthalpy hydration.
      PROGRAM EX66ST
      INTEGER IERR, HENM, HMET, HREC, IDB, ILEN, IVAL, INUL, IDUM
      INTEGER ISTI, ISPH, HNAM(2), HV1(2), HV2(2), HWIR(4), HRNM(2)
      INTEGER HFID(2), HFPH(2), HFEN(2), HOUT(16), HMEM(2), HQSC(9)
      DOUBLE PRECISION DENT, DQEN
      COMMON /EX66CM/ DENT, ISTI, ISPH
      DATA HNAM /4HPHAS, 4H    /
      DATA HV1  /4HLIQD, 4H    /
      DATA HV2  /4HVAPR, 4H    /
      DATA HRNM /4HST66, 4H    /
      DATA HFID /4HID  , 4H    /
      DATA HFPH /4HPHAS, 4H    /
      DATA HFEN /4HENTH, 4H    /
      DATA HMEM /4H:mem, 4Hory:/
      DATA HQSC /4HSELE, 4HCT E, 4HNTH , 4HFROM, 4H ST6,
     1           4H6 WH, 4HERE , 4HID=1, 4H    /
      CALL FS6INI(IERR)
      IF (IERR .NE. 0) STOP 1
C     Register steam phase enum (1=LIQD, 2=VAPR)
      CALL FS6ENM(1, HENM, 1, 1, HNAM, 4, IERR)
      CALL FS6ENM(2, HENM, 1, 0, HV1, 4, IERR)
      CALL FS6ENM(2, HENM, 2, 0, HV2, 4, IERR)
      CALL FS6BLK(HWIR, 4)
      CALL FS6ENM(3, HENM, 2, 16, HWIR, ILEN, IERR)
      IF (IERR .NE. 0 .OR. ILEN .NE. 4) STOP 2
C     Register ST66 record (ID, PHAS, ENTH) <-> JSON & SQLite
      CALL FS6SRD(1, 5, HMET, HREC, HRNM, 4, IDUM, 0, IDUM, 0, IERR)
      ISTI = 1
      ISPH = 2
      DENT = 2675.5D0
      CALL FS6SRD(2, 4, HMET, HREC, HFID, 2, ISTI, 3, 0, -1, IERR)
      CALL FS6SRD(2, 4, HMET, HREC, HFPH, 4, ISPH, 15, 0, HENM, IERR)
      CALL FSRRBF(HMET, HREC, 1, HFEN, 4, 7, DENT, 8, 0, 0, IERR)
      CALL FS6BLK(HOUT, 16)
      CALL FS6SRD(3, 0, HMET, HREC, HOUT, 64, IDUM, 0, ILEN, 0, IERR)
      IF (IERR .NE. 0 .OR. ILEN .LT. 10) STOP 3
      IDB = 1
      CALL FS6SRD(5, IDB, HMET, HREC, HMEM, 8, IDUM, 0, IDUM, 0, IERR)
      CALL FS6SRD(6, IDB, HMET, HREC, HMEM, 0, IDUM, 0, IDUM, 0, IERR)
      CALL FS6SRD(7, IDB, HMET, HREC, HMEM, 0, IDUM, 0, IDUM, 0, IERR)
      DQEN = 0.0D0
      CALL FS6QSC(IDB, HQSC, 32, 2, IVAL, DQEN, INUL, IERR)
      IF (IERR .NE. 0 .OR. DABS(DQEN - 2675.5D0) .GT. 1.0D-6) STOP 4
      CALL FS6SRD(10, IDB, HMET, HREC, HMEM, 0, IDUM, 0, IDUM, 0, IERR)
      CALL FS6CLN(IERR)
      IF (IERR .NE. 0) STOP 5
      STOP
      END
