C @file f77_weather_soa_sql_json.f
C @brief ANSI X3.9-1978 FORTRAN 77 runnable example demonstrating
C CHARACTER*(*), PARAMETER enum, and SOA weather-station arrays <->
C multi-row SQLite persistence, hydration, and JSON serialization.
      PROGRAM EX77WX
      IMPLICIT NONE
      INCLUDE 'fortran_serde_f77.inc'
      INTEGER WXCLER, WXGALE
      PARAMETER (WXCLER = 1, WXGALE = 2)
      INTEGER IERR, IENM, IMET, IREC, IDB, NOUT, LOUT, IDUM
      INTEGER SID(3), SSTS(3), HID(3), HSTS(3), IMTH, IRCH
      CHARACTER*16 SNAM(3), HNAM(3), SWIR
      CHARACTER*256 JOUT
      COMMON /WX77IN/ SID, SSTS, HID, HSTS
      COMMON /WX77CH/ SNAM, HNAM
      CALL FS77IN(IERR)
      IF (IERR .NE. FSRDOK) STOP 1
C     Register WeatherCond enum (snake_case)
      CALL FS77EC('WeatherCond', FSCSSN, .TRUE., IENM, IERR)
      CALL FS77EV(IENM, 'ClearSky', ' ', WXCLER, 0, IERR)
      CALL FS77EV(IENM, 'GaleWarn', ' ', WXGALE, 0, IERR)
      CALL FS77ES(IENM, WXGALE, SWIR, LOUT, IERR)
      IF (IERR .NE. FSRDOK .OR. SWIR(1:LOUT) .NE. 'gale_warn') STOP 2
C     Bind 3-station SOA columns for SQLite bulk upsert
      CALL FS77RC('wx_stations', 0, FSCSSN, IMET, IREC, IERR)
      CALL FS77RF(IMET, IREC, 'id', FSKDI4, -1, 4, 4, -1, SID(1), IERR)
      CALL FS77RF(IMET, IREC, 'cond', FSKDEN, -1, 4, 4, IENM, SSTS(1),
     1 IERR)
      CALL FS77RH(IMET, IREC, 'station', -1, 16, SNAM(1), IERR)
      SID(1) = 101
      SID(2) = 102
      SID(3) = 103
      SSTS(1) = WXCLER
      SSTS(2) = WXGALE
      SSTS(3) = WXCLER
      SNAM(1) = 'AUCKLAND'
      SNAM(2) = 'WELLINGTON'
      SNAM(3) = 'CHRISTCHURCH'
      IDUM = 0
      CALL FS77R2(IMET, IREC, IDUM, 0, JOUT, LOUT, IERR)
      IF (IERR .NE. FSRDOK .OR. LOUT .LE. 10) STOP 3
      CALL FS77QO(1, IDB, ':memory:', IERR)
      CALL FS77QR(IDB, FSDLSL, 0, IMET, IREC, IDUM, JOUT, LOUT, IERR)
      CALL FS77QA(IDB, FSDLSL, .TRUE., IMET, IREC, IDUM, 0, 3, IERR)
      IF (IERR .NE. FSRDOK) STOP 4
C     Hydrate into separate SOA arrays HID, HSTS, HNAM
      CALL FS77RC('wx_stations', 0, FSCSSN, IMTH, IRCH, IERR)
      CALL FS77RF(IMTH, IRCH, 'id', FSKDI4, -1, 4, 4, -1, HID(1), IERR)
      CALL FS77RF(IMTH, IRCH, 'cond', FSKDEN, -1, 4, 4, IENM, HSTS(1),
     1 IERR)
      CALL FS77RH(IMTH, IRCH, 'station', -1, 16, HNAM(1), IERR)
      CALL FS77QH(IDB, IMTH, IRCH, IDUM, 0,
     1 'SELECT id, cond, station FROM wx_stations ORDER BY id', 3,
     2 NOUT, IERR)
      IF (IERR .NE. FSRDOK .OR. NOUT .NE. 3 .OR. HSTS(2) .NE. WXGALE)
     1 STOP 5
      CALL FS77QO(2, IDB, ' ', IERR)
      CALL FS77CL(IERR)
      IF (IERR .NE. FSRDOK) STOP 6
      STOP
      END
