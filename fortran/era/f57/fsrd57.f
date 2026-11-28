C @file fsrd57.f
C @module fsrd57
C @brief FORTRAN (I) (1957 IBM 704) Idiomatic Function SDK (`IS1*`)
C covering JSON DOM, DIMENSION+EQUIVALENCE record<->JSON, INTEGER enum
C <->A1 string, and SQLite scalar/vector/record/SOA-record-array serde.
C
C Uses ONLY 1957 IBM 704 constructs: implicit I..N INTEGER / A..H,O..Z
C REAL typing, DIMENSION, EQUIVALENCE, 1-line statement functions (*F),
C 3-way arithmetic IF, DO loops, computed GO TO, and external IFSRDF.
C Zero SUBROUTINE, CALL, COMMON, DATA, LOGICAL, CHARACTER, or THEN.
C
C @brief Executes 1957 FORTRAN (I) JSON parse, serialize, key-int get,
C and handle release via 3-way arithmetic IF.
C @param IOP 1=parse A1->+handle, 2=serialize->A1, 3=get int key,
C 4=release handle.
C @param IHND JSON handle (ignored on IOP=1).
C @param IBUF Unpacked A1 JSON text or key array.
C @param ILEN Input length (1,3) or output serialized length (2).
C @param IVAL Capacity (IOP=2) or extracted INTEGER scalar (IOP=3).
C @return Positive handle (IOP=1), 0 on success (2..4), or -err (<0).
      FUNCTION IS1JSN(IOP, IHND, IBUF, ILEN, IVAL)
      DIMENSION IBUF(1), DDUM(2), JOVR(2)
      EQUIVALENCE (DDUM(1), JOVR(1))
      IPK0F(IDUM) = 0 * IDUM
      JOVR(1) = IPK0F(IOP)
      JOVR(2) = 0
      KARG = 0
      IF (IOP - 2) 10, 20, 30
   10 IS1JSN = IFSRDF(IOP, IHND, KARG, IVAL, DDUM, IBUF, ILEN)
      RETURN
   20 IS1JSN = IFSRDF(IOP, IHND, KARG, IVAL, DDUM, IBUF, ILEN)
      RETURN
   30 IF (IOP - 4) 35, 40, 50
   35 IS1JSN = IFSRDF(IOP, IHND, KARG, IVAL, DDUM, IBUF, ILEN)
      RETURN
   40 IS1JSN = IFSRDF(IOP, IHND, KARG, IVAL, DDUM, IBUF, ILEN)
      RETURN
   50 IS1JSN = -2
      RETURN
      END
C
C @brief Executes 1957 FORTRAN (I) DIMENSION+EQUIVALENCE record metadata
C creation, slot/SOA binding, and bidirectional A1 JSON serde.
C @param IOP 10=create meta (+hmeta), 11=add field, 12=create rec
C (+hrec), 13=bind slot/SOA, 14=rec->A1 JSON, 15=A1 JSON->rec.
C @param IHND Meta handle (11,12,14,15) or record handle (13).
C @param IARG Hollerith mode (10), field kind (11), field idx (13), or
C record handle (14,15).
C @param ISLOT Field/SOA data array (13) or A1 name/JSON buffer.
C @param ILEN Buffer length/cap (in/out on IOP=14).
C @param IVAL Cap/stride+1 (in) or 1-based field index (out on IOP=11).
C @return Positive handle (10,12), 0 on success, or -err (<0).
      FUNCTION IS1REC(IOP, IHND, IARG, ISLOT, ILEN, IVAL)
      DIMENSION ISLOT(1), DDUM(2), JOVR(2)
      EQUIVALENCE (DDUM(1), JOVR(1))
      JOVR(1) = 0
      JOVR(2) = 0
      IF (IOP - 10) 90, 10, 20
   20 IF (IOP - 15) 10, 10, 90
   10 IS1REC = IFSRDF(IOP, IHND, IARG, IVAL, DDUM, ISLOT, ILEN)
      RETURN
   90 IS1REC = -2
      RETURN
      END
C
C @brief Executes 1957 FORTRAN (I) INTEGER enum <-> unpacked A1 wire
C string creation, variant registration, and bidirectional conversion.
C @param IOP 20=create (+henum), 21=add variant, 22=enum->A1,
C 23=A1->enum.
C @param IHND Enum handle (21..23).
C @param IARG Case rule (20) or integer variant value (21..22).
C @param IBUF Unpacked A1 enum/variant/wire string array.
C @param ILEN Input length (20,21,23) or output wire length (22).
C @param IVAL Capacity (22) or parsed enum integer value (23).
C @return Positive enum handle (20), 0 on success, or -err (<0).
      FUNCTION IS1ENM(IOP, IHND, IARG, IBUF, ILEN, IVAL)
      DIMENSION IBUF(1), DDUM(2), JOVR(2)
      EQUIVALENCE (DDUM(1), JOVR(1))
      JOVR(1) = 0
      JOVR(2) = 0
      IF (IOP - 20) 90, 10, 20
   20 IF (IOP - 23) 10, 10, 90
   10 IS1ENM = IFSRDF(IOP, IHND, IARG, IVAL, DDUM, IBUF, ILEN)
      RETURN
   90 IS1ENM = -2
      RETURN
      END
C
C @brief Executes 1957 FORTRAN (I) SQLite persistence & hydration for
C scalars, 1D INTEGER vectors, single EQUIVALENCE records, and parallel
C DIMENSION (SOA) record arrays.
C @param IOP 30=open (+db), 31=close, 32=exec SQL, 33=query scalar i32,
C 34=insert 1D vec, 35=query 1D vec, 36=DDL/record/SOA upsert,
C 37=hydrate record/SOA array (ILEN = MAXR*1024 + SQLLEN).
C @param IDB 1-based DB slot (31..37).
C @param IARG Mode/count/cap/hmeta selector.
C @param IBUF Unpacked A1 URL/SQL or 1D INTEGER vector buffer.
C @param ILEN Length or row count (or MAXR*1024 + SQLLEN on IOP=37).
C @param IVAL Record handle (in on 36,37) or scalar/row count (out).
C @return Positive DB slot (30), 0 on success (31..37), or -err (<0).
      FUNCTION IS1SQL(IOP, IDB, IARG, IBUF, ILEN, IVAL)
      DIMENSION IBUF(1), DDUM(2), JOVR(2)
      EQUIVALENCE (DDUM(1), JOVR(1))
      JOVR(1) = 0
      JOVR(2) = 0
      IF (IOP - 30) 90, 10, 20
   20 IF (IOP - 37) 10, 10, 90
   10 IS1SQL = IFSRDF(IOP, IDB, IARG, IVAL, DDUM, IBUF, ILEN)
      RETURN
   90 IS1SQL = -2
      RETURN
      END
