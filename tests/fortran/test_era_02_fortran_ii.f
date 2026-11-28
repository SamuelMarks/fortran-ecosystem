C @file test_era_02_fortran_ii.f
C @brief End-to-end 1958 IBM FORTRAN II test suite exercising CALL FS2*,
C COMMON /FSR2CM/, unpacked A1 strings, all 4 serde pillars, and error
C branches using arithmetic IF.
      COMMON /FSR2CM/ I2LAST, I2DBSL, I2JSHD, I2METD, I2RECD, I2ENMD
      COMMON /TS2RCM/ IDSO, ISTO
      DIMENSION JTXT(16), JOUT(32), KEYK(4), INAM(4), IVAR(4), IWIR(16)
      DIMENSION IRNM(4), IF1N(2), IF2N(2), IURL(8), IQSC(16), IQHY(16)
      DIMENSION IDSO(2), ISTO(2)
      CALL FS2INI(IERR)
      IF (IERR) 900, 10, 900
C
C     Pillar 1: JSON parse, key get, serialize, release
   10 JTXT(1) = 123
      JTXT(2) = 34
      JTXT(3) = 110
      JTXT(4) = 34
      JTXT(5) = 58
      JTXT(6) = 57
      JTXT(7) = 125
      KEYK(1) = 110
      CALL FS2JPR(JTXT, 7, IHND, IERR)
      IF (IERR) 900, 12, 900
   12 CALL FS2JGI(IHND, KEYK, 1, IVAL, IERR)
      IF (IVAL - 9) 900, 14, 900
   14 CALL FS2JSR(IHND, JOUT, 32, LOUT, IERR)
      IF (IERR) 900, 16, 900
   16 CALL FS2FRE(IHND, IERR)
      IF (IERR) 900, 18, 900
   18 CALL FS2JPR(JTXT, 0, IHND, IERR)
      IF (IERR) 900, 900, 20
C
C     Pillar 3: Enum <-> A1 + negative branch
   20 INAM(1) = 69
      CALL FS2ECR(INAM, 1, 99, IENM, IERR)
      IF (IERR) 900, 900, 21
   21 INAM(1) = 69
      INAM(2) = 50
      CALL FS2ECR(INAM, 2, 1, IENM, IERR)
      IF (IERR) 900, 22, 900
   22 IVAR(1) = 71
      IVAR(2) = 79
      CALL FS2EVR(IENM, IVAR, 2, 5, 0, IERR)
      CALL FS2E2S(IENM, 5, IWIR, 16, LOUT, IERR)
      IF (IERR) 900, 24, 900
   24 CALL FS2S2E(IENM, IWIR, LOUT, IOUT, IERR)
      IF (IOUT - 5) 900, 26, 900
   26 CALL FS2E2S(IENM, 999, IWIR, 16, LOUT, IERR)
      IF (IERR) 900, 900, 30
C
C     Pillar 2: COMMON/SOA record <-> JSON
   30 CALL FS2RCR(IRNM, 0, 5, IMET, IREC, IERR)
      IF (IERR) 900, 900, 31
   31 IRNM(1) = 116
      IRNM(2) = 50
      CALL FS2RCR(IRNM, 2, 5, IMET, IREC, IERR)
      IF (IERR) 900, 32, 900
   32 IF1N(1) = 105
      IF1N(2) = 100
      IF2N(1) = 115
      IF2N(2) = 116
      IDSO(1) = 7
      IDSO(2) = 8
      ISTO(1) = 5
      ISTO(2) = 5
      CALL FS2RBD(IMET, IREC, IF1N, 2, 3, IDSO, 4, 4, -1, IERR)
      CALL FS2RBD(IMET, IREC, IF2N, 2, 15, ISTO, 4, 4, IENM, IERR)
      CALL FS2R2J(IMET, IREC, JOUT, 32, LOUT, IERR)
      IF (IERR) 900, 34, 900
   34 IDSO(1) = 0
      CALL FS2J2R(IMET, IREC, JOUT, LOUT, IERR)
      IF (IDSO(1) - 7) 900, 40, 900
C
C     Pillar 4: SQLite open, DDL, SOA bulk (IOP=6 => 2 rows), scalar &
C     SOA hydration
   40 IURL(1) = 58
      CALL FS2QEX(99, IDB, IURL, 1, IERR)
      IF (IERR) 900, 900, 41
   41 IURL(1) = 58
      IURL(2) = 109
      IURL(3) = 101
      IURL(4) = 109
      IURL(5) = 111
      IURL(6) = 114
      IURL(7) = 121
      IURL(8) = 58
      CALL FS2QEX(1, IDB, IURL, 8, IERR)
      IF (IERR) 900, 42, 900
   42 CALL FS2QRC(IDB, 0, IMET, IREC, IERR)
      IF (IERR) 900, 44, 900
   44 CALL FS2QRC(IDB, 6, IMET, IREC, IERR)
      IF (IERR) 900, 46, 900
C     "SELECT 77" (9 chars)
   46 IQSC(1) = 83
      IQSC(2) = 69
      IQSC(3) = 76
      IQSC(4) = 69
      IQSC(5) = 67
      IQSC(6) = 84
      IQSC(7) = 32
      IQSC(8) = 55
      IQSC(9) = 55
      CALL FS2QSC(IDB, IQSC, 9, ISCV, INUL, IERR)
      IF (ISCV - 77) 900, 48, 900
C     "SELECT * FROM t2" (16 chars)
   48 IQHY(1) = 83
      IQHY(2) = 69
      IQHY(3) = 76
      IQHY(4) = 69
      IQHY(5) = 67
      IQHY(6) = 84
      IQHY(7) = 32
      IQHY(8) = 42
      IQHY(9) = 32
      IQHY(10) = 70
      IQHY(11) = 82
      IQHY(12) = 79
      IQHY(13) = 77
      IQHY(14) = 32
      IQHY(15) = 116
      IQHY(16) = 50
      IDSO(2) = 0
      CALL FS2QHY(IDB, IMET, IREC, IQHY, 16, 2, NOUT, IERR)
      IF (IDSO(2) - 8) 900, 50, 900
   50 CALL FS2QEX(2, IDB, IURL, 8, IERR)
      CALL FS2CLN(IERR)
      IF (IERR) 900, 999, 900
  900 STOP 1
  999 END
