C @file test_era_03_fortran_iii.f
C @brief End-to-end 1958-61 IBM FORTRAN III test suite exercising
C IFS3BM boolean bitmasks, IFS3PC/FS3PSH streaming push JSON, packed A4
C Hollerith enum/record/SQL serde, and negative branches.
      COMMON /TS3RCM/ IDSO, ISTO
      DIMENSION ICH1(2), ICH2(2), IPTR(2), JOUT(16), ENAM(1), EV1(2)
      DIMENSION EWIR(4), RNAM(1), FN1(1), FN2(1), URLM(2), QSC(3)
      DIMENSION QHY(4), IDSO(2), ISTO(2)
      DATA ICH1 /4H{"a", 4H:[10/
      DATA ICH2 /4H,20], 4H}   /
      DATA IPTR /4H/a/1, 4H    /
      DATA ENAM /4HMODE/
      DATA EV1  /4HFAST, 4H    /
      DATA RNAM /4Ht3  /
      DATA FN1  /4Hid  /
      DATA FN2  /4Hmd  /
      DATA URLM /4H:mem, 4Hory:/
      DATA QSC  /4HSELE, 4HCT 5, 4H    /
      DATA QHY  /4HSELE, 4HCT *, 4H FRO, 4HM t3/
C
C     Bitmask helper (set, test, toggle, clear, out-of-range)
      IMSK = IFS3BM(0, 3, 1)
      IBIT = IFS3BM(IMSK, 3, 3)
      IF (IBIT - 1) 900, 10, 900
   10 IMSK = IFS3BM(IMSK, 3, 4)
      IMSK = IFS3BM(IMSK, 3, 2)
      IBAD = IFS3BM(IMSK, 99, 1)
      IF (IBAD) 12, 900, 900
C
C     Pillar 1: Streaming push JSON + A4 Pointer + A4 parse/serialize
   12 IPSH = IFS3PC(0)
      IF (IPSH) 900, 900, 14
   14 CALL FS3PSH(2, IPSH, ICH1, 8, IHND, IERR)
      CALL FS3PSH(2, IPSH, ICH2, 5, IHND, IERR)
      CALL FS3PSH(3, IPSH, ICH2, 0, IHND, IERR)
      IF (IERR) 900, 16, 900
   16 CALL FS3PTR(IHND, IPTR, 4, IELM, IERR)
      IF (IERR) 900, 18, 900
   18 CALL FS3JSR(IHND, JOUT, 64, LOUT, IERR)
      CALL FS3JPR(JOUT, LOUT, IH2, IERR)
      IF (IERR) 900, 20, 900
C
C     Pillar 3: Enum <-> packed A4 Hollerith
   20 CALL FS3ECR(ENAM, 4, 1, IENM, IERR)
      CALL FS3EVR(IENM, EV1, 4, 3, 0, IERR)
      CALL FS3E2H(IENM, 3, EWIR, 16, LOUT, IERR)
      CALL FS3H2E(IENM, EWIR, LOUT, IOUT, IERR)
      IF (IOUT - 3) 900, 30, 900
C
C     Pillar 2 & 4: A4 Record <-> JSON & SOA SQLite hydration
   30 CALL FS3RCR(RNAM, 2, 5, IMET, IREC, IERR)
      IDSO(1) = 11
      IDSO(2) = 12
      ISTO(1) = 3
      ISTO(2) = 3
      CALL FS3RBD(IMET, IREC, FN1, 2, 3, IDSO, 4, 4, -1, IERR)
      CALL FS3RBD(IMET, IREC, FN2, 2, 15, ISTO, 4, 4, IENM, IERR)
      CALL FS3R2H(IMET, IREC, JOUT, 64, LOUT, IERR)
      IDSO(1) = 0
      CALL FS3H2R(IMET, IREC, JOUT, LOUT, IERR)
      IF (IDSO(1) - 11) 900, 32, 900
   32 CALL FS3QEX(1, IDB, URLM, 8, IERR)
      CALL FS3QSC(IDB, QSC, 8, ISCV, INUL, IERR)
      IF (ISCV - 5) 900, 34, 900
   34 CALL FS3QRC(IDB, 0, IMET, IREC, IERR)
      CALL FS3QRC(IDB, 1, IMET, IREC, IERR)
      CALL FS3QRC(IDB, 6, IMET, IREC, IERR)
      IDSO(2) = 0
      CALL FS3QHY(IDB, IMET, IREC, QHY, 16, 2, NOUT, IERR)
      IF (IDSO(2) - 12) 900, 36, 900
   36 CALL FS3QEX(2, IDB, URLM, 8, IERR)
      CALL FS3CLN(IERR)
      IF (IERR) 900, 999, 900
  900 STOP 1
  999 END
