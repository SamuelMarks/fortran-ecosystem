C @file test_era_01_fortran_i.f
C @brief End-to-end 1957 IBM 704 FORTRAN (I) test suite exercising all
C 4 pillars (JSON DOM, EQUIVALENCE record<->JSON, INTEGER enum<->A1
C string, and SQLite scalar/1D-vector/record/SOA-record-array serde)
C plus negative branches using ONLY IS1* functions and arithmetic IF.
      DIMENSION JTXT(16), JOUT(32), KEYK(4), INME(4), IVAR(4), IWIR(16)
      DIMENSION INMR(4), NFN1(2), NFN2(2), IURL(8), IQSL(24)
      DIMENSION IVEC(3), JVEC(3), JIDP(1), JSTA(1), IDSO(2), ISTO(2)
      EQUIVALENCE (JIDP(1), IDPK), (JSTA(1), ISTA)
C
C     1. JSON parse, key get, serialize, release + invalid op branch
      JTXT(1) = 123
      JTXT(2) = 34
      JTXT(3) = 107
      JTXT(4) = 34
      JTXT(5) = 58
      JTXT(6) = 55
      JTXT(7) = 125
      KEYK(1) = 107
      ILEN = 7
      IVAL = 0
      JHND = IS1JSN(1, 0, JTXT, ILEN, IVAL)
      IF (JHND) 900, 900, 10
   10 KLEN = 1
      IRES = IS1JSN(3, JHND, KEYK, KLEN, IVAL)
      IF (IRES) 900, 12, 900
   12 IF (IVAL - 7) 900, 14, 900
   14 ICAP = 32
      IRES = IS1JSN(2, JHND, JOUT, LENO, ICAP)
      IF (IRES) 900, 16, 900
   16 IRES = IS1JSN(4, JHND, JTXT, ILEN, IVAL)
      IF (IRES) 900, 18, 900
   18 IBAD = IS1JSN(99, 0, JTXT, ILEN, IVAL)
      IF (IBAD) 20, 900, 900
C
C     2. Pillar 3: INTEGER enum <-> unpacked A1 string
   20 INME(1) = 83
      INME(2) = 84
      NL2 = 2
      IRUL = 1
      IENM = IS1ENM(20, 0, IRUL, INME, NL2, IVAL)
      IF (IENM) 900, 900, 22
   22 IVAR(1) = 79
      IVAR(2) = 75
      IRES = IS1ENM(21, IENM, 10, IVAR, NL2, IVAL)
      IF (IRES) 900, 24, 900
   24 ICAP = 16
      IRES = IS1ENM(22, IENM, 10, IWIR, LENE, ICAP)
      IF (IRES) 900, 26, 900
   26 IRES = IS1ENM(23, IENM, 0, IWIR, LENE, IPRS)
      IF (IRES) 900, 28, 900
   28 IF (IPRS - 10) 900, 29, 900
   29 IBAD = IS1ENM(19, IENM, 0, IWIR, LENE, IPRS)
      IF (IBAD) 30, 900, 900
   30 IBAD = IS1ENM(99, IENM, 0, IWIR, LENE, IPRS)
      IF (IBAD) 32, 900, 900
C
C     3. Pillar 2: DIMENSION + EQUIVALENCE record <-> JSON
   32 INMR(1) = 114
      INMR(2) = 99
      IMET = IS1REC(10, 0, 0, INMR, NL2, IVAL)
      IF (IMET) 900, 900, 34
   34 NFN1(1) = 105
      NFN1(2) = 100
      IFX1 = 4
      IRES = IS1REC(11, IMET, 3, NFN1, NL2, IFX1)
      IF (IRES) 900, 36, 900
   36 NFN2(1) = 115
      NFN2(2) = 116
      IFX2 = IENM
      IRES = IS1REC(11, IMET, 15, NFN2, NL2, IFX2)
      IF (IRES) 900, 38, 900
   38 IHRC = IS1REC(12, IMET, 0, JIDP, NL2, IVAL)
      IF (IHRC) 900, 900, 40
   40 ISTR = 1
      IC4 = 4
      IDPK = 42
      ISTA = 10
      IRES = IS1REC(13, IHRC, 1, JIDP, IC4, ISTR)
      IF (IRES) 900, 42, 900
   42 IRES = IS1REC(13, IHRC, 2, JSTA, IC4, ISTR)
      IF (IRES) 900, 44, 900
   44 ICAP = 32
      IRES = IS1REC(14, IMET, IHRC, JOUT, LENR, ICAP)
      IF (IRES) 900, 46, 900
   46 IDPK = 0
      ISTA = 0
      IRES = IS1REC(15, IMET, IHRC, JOUT, LENR, IVAL)
      IF (IRES) 900, 47, 900
   47 IRES = IS1REC(13, IHRC, 1, JIDP, IC4, ISTR)
      IF (IRES) 900, 48, 900
   48 IF (IDPK - 42) 900, 49, 900
   49 IBAD = IS1REC(9, IMET, IHRC, JOUT, LENR, IVAL)
      IF (IBAD) 50, 900, 900
   50 IBAD = IS1REC(99, IMET, IHRC, JOUT, LENR, IVAL)
      IF (IBAD) 60, 900, 900
C
C     4. Pillar 4: SQLite :memory: scalar, 1D vec, record & SOA array
   60 IURL(1) = 58
      IURL(2) = 109
      IURL(3) = 101
      IURL(4) = 109
      IURL(5) = 111
      IURL(6) = 114
      IURL(7) = 121
      IURL(8) = 58
      NL8 = 8
      IDBS = IS1SQL(30, 0, 0, IURL, NL8, IVAL)
      IF (IDBS) 900, 900, 62
   62 IVEC(1) = 11
      IVEC(2) = 22
      IVEC(3) = 33
      NL3 = 3
      IRES = IS1SQL(34, IDBS, 3, IVEC, NL3, IVAL)
      IF (IRES) 900, 64, 900
   64 IRES = IS1SQL(35, IDBS, 3, JVEC, NL3, ICNT)
      IF (IRES) 900, 66, 900
   66 IF (JVEC(3) - 33) 900, 68, 900
C     DDL + SOA bulk insert (2 rows) + SOA query hydration
   68 NL0 = 0
      IRES = IS1SQL(36, IDBS, IMET, IURL, NL0, IHRC)
      IF (IRES) 900, 70, 900
   70 IDSO(1) = 1
      IDSO(2) = 2
      ISTO(1) = 10
      ISTO(2) = 10
      ISRC = IS1REC(12, IMET, 0, IDSO, NL2, IVAL)
      ISTR = 5
      IRES = IS1REC(13, ISRC, 1, IDSO, IC4, ISTR)
      IRES = IS1REC(13, ISRC, 2, ISTO, IC4, ISTR)
      IRES = IS1SQL(36, IDBS, IMET, IDSO, NL2, ISRC)
      IF (IRES) 900, 72, 900
   72 IDSO(1) = 0
      IDSO(2) = 0
C     "SELECT * FROM rc" (16 chars) + MAXR=2 -> 2*1024 + 16 = 2064
      IQSL(1) = 83
      IQSL(2) = 69
      IQSL(3) = 76
      IQSL(4) = 69
      IQSL(5) = 67
      IQSL(6) = 84
      IQSL(7) = 32
      IQSL(8) = 42
      IQSL(9) = 32
      IQSL(10) = 70
      IQSL(11) = 82
      IQSL(12) = 79
      IQSL(13) = 77
      IQSL(14) = 32
      IQSL(15) = 114
      IQSL(16) = 99
      LPK = 2064
      IH2 = ISRC
      IRES = IS1SQL(37, IDBS, IMET, IQSL, LPK, IH2)
      IF (IRES) 900, 74, 900
   74 IF (IH2 - 2) 900, 75, 900
   75 IRES = IS1REC(13, ISRC, 1, IDSO, IC4, ISTR)
      IF (IRES) 900, 76, 900
   76 IF (IDSO(2) - 2) 900, 77, 900
   77 IBAD = IS1SQL(29, IDBS, 0, IQSL, NL2, IVAL)
      IF (IBAD) 78, 900, 900
   78 IBAD = IS1SQL(99, IDBS, 0, IQSL, NL2, IVAL)
      IF (IBAD) 80, 900, 900
   80 IRES = IS1SQL(31, IDBS, 0, IURL, NL8, IVAL)
      IF (IRES) 900, 82, 900
   82 IRES = IS1JSN(4, ISRC, JTXT, ILEN, IVAL)
      IRES = IS1JSN(4, IHRC, JTXT, ILEN, IVAL)
      IRES = IS1JSN(4, IMET, JTXT, ILEN, IVAL)
      IRES = IS1JSN(4, IENM, JTXT, ILEN, IVAL)
      GO TO 999
  900 STOP 1
  999 END
