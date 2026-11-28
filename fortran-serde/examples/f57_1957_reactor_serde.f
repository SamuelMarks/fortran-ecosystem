C @file f57_1957_reactor_serde.f
C @brief Runnable 1957 IBM 704 FORTRAN (I) example demonstrating
C reactor telemetry EQUIVALENCE record <-> JSON, status enum <-> A1
C wire text, and SQLite SOA batch persistence using ONLY IS1* and
C 3-way arithmetic IF.
      DIMENSION INME(2), IVN1(2), IVN2(2), IWIR(16), INMR(2)
      DIMENSION NFN1(2), NFN2(2), JIDP(1), JSTA(1), JOUT(32)
      DIMENSION IURL(8), IDSO(2), ISTO(2), IQSL(16)
      EQUIVALENCE (JIDP(1), IDPK), (JSTA(1), ISTA)
C     Register reactor status enum: 10="ok", 20="hi"
      INME(1) = 82
      INME(2) = 88
      NL2 = 2
      IVAL = 0
      IENM = IS1ENM(20, 0, 1, INME, NL2, IVAL)
      IF (IENM) 900, 900, 10
   10 IVN1(1) = 79
      IVN1(2) = 75
      IRES = IS1ENM(21, IENM, 10, IVN1, NL2, IVAL)
      IF (IRES) 900, 12, 900
   12 IVN2(1) = 72
      IVN2(2) = 73
      IRES = IS1ENM(21, IENM, 20, IVN2, NL2, IVAL)
      IF (IRES) 900, 14, 900
   14 ICAP = 16
      IRES = IS1ENM(22, IENM, 10, IWIR, LENE, ICAP)
      IF (IRES) 900, 16, 900
   16 IRES = IS1ENM(23, IENM, 0, IWIR, LENE, IPRS)
      IF (IPRS - 10) 900, 20, 900
C     Register EQUIVALENCE telemetry record "rx" (id, st) <-> JSON
   20 INMR(1) = 114
      INMR(2) = 120
      IMET = IS1REC(10, 0, 0, INMR, NL2, IVAL)
      IF (IMET) 900, 900, 22
   22 NFN1(1) = 105
      NFN1(2) = 100
      IFX1 = 4
      IRES = IS1REC(11, IMET, 3, NFN1, NL2, IFX1)
      NFN2(1) = 115
      NFN2(2) = 116
      IFX2 = IENM
      IRES = IS1REC(11, IMET, 15, NFN2, NL2, IFX2)
      IHRC = IS1REC(12, IMET, 0, JIDP, NL2, IVAL)
      IC4 = 4
      ISTR = 1
      IDPK = 7
      ISTA = 20
      IRES = IS1REC(13, IHRC, 1, JIDP, IC4, ISTR)
      IRES = IS1REC(13, IHRC, 2, JSTA, IC4, ISTR)
      ICAP = 32
      IRES = IS1REC(14, IMET, IHRC, JOUT, LENR, ICAP)
      IF (IRES) 900, 24, 900
   24 IDPK = 0
      IRES = IS1REC(15, IMET, IHRC, JOUT, LENR, IVAL)
      IRES = IS1REC(13, IHRC, 1, JIDP, IC4, ISTR)
      IF (IDPK - 7) 900, 30, 900
C     Persist 2 SOA reactor rows to SQLite :memory: and hydrate back
   30 IURL(1) = 58
      IURL(2) = 109
      IURL(3) = 101
      IURL(4) = 109
      IURL(5) = 111
      IURL(6) = 114
      IURL(7) = 121
      IURL(8) = 58
      NL8 = 8
      IDBS = IS1SQL(30, 0, 0, IURL, NL8, IVAL)
      IF (IDBS) 900, 900, 32
   32 NL0 = 0
      IRES = IS1SQL(36, IDBS, IMET, IURL, NL0, IHRC)
      IF (IRES) 900, 34, 900
   34 IDSO(1) = 101
      IDSO(2) = 102
      ISTO(1) = 10
      ISTO(2) = 20
      ISRC = IS1REC(12, IMET, 0, IDSO, NL2, IVAL)
      ISTR = 5
      IRES = IS1REC(13, ISRC, 1, IDSO, IC4, ISTR)
      IRES = IS1REC(13, ISRC, 2, ISTO, IC4, ISTR)
      IRES = IS1SQL(36, IDBS, IMET, IDSO, NL2, ISRC)
      IF (IRES) 900, 36, 900
   36 IDSO(1) = 0
      IDSO(2) = 0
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
      IQSL(16) = 120
      LPK = 2064
      IH2 = ISRC
      IRES = IS1SQL(37, IDBS, IMET, IQSL, LPK, IH2)
      IF (IRES) 900, 38, 900
   38 IRES = IS1REC(13, ISRC, 1, IDSO, IC4, ISTR)
      IF (IDSO(2) - 102) 900, 40, 900
   40 IRES = IS1SQL(31, IDBS, 0, IURL, NL8, IVAL)
      IRES = IS1JSN(4, ISRC, JOUT, LENR, IVAL)
      IRES = IS1JSN(4, IHRC, JOUT, LENR, IVAL)
      IRES = IS1JSN(4, IMET, JOUT, LENR, IVAL)
      IRES = IS1JSN(4, IENM, JOUT, LENR, IVAL)
      GO TO 999
  900 STOP 1
  999 END
