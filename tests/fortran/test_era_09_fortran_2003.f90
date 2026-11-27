!> @file test_era_09_fortran_2003.f90
!> @brief End-to-end Fortran 2003 (ISO/IEC 1539-1:2004) OOP & ISO_C_BINDING test
!> suite exercising `fserde_json`, `fserde_enum_meta`, `fserde_struct_meta`,
!> `fserde_sql_session`, `TYPE, BIND(C)` single & array <-> JSON & SQL,
!> `ENUM, BIND(C)` <-> str, `FINAL` RAII destructors, zero-copy `C_PTR` handoff,
!> OpenAPI schemas, DDL/DML rendering, `borrow_orm_db`, and negative branches.
MODULE test_f2003_helpers
  USE, INTRINSIC :: ISO_C_BINDING
  USE fortran_serde_f2003
  IMPLICIT NONE

  !> @enum order_state_e
  !> @brief `BIND(C)` order status enumerator for Fortran 2003 tests.
  ENUM, BIND(C)
    !> @brief Pending order state.
    ENUMERATOR :: STATE_PENDING = 0
    !> @brief Paid order state.
    ENUMERATOR :: STATE_PAID = 1
    !> @brief Shipped order state.
    ENUMERATOR :: STATE_SHIPPED = 2
    !> @brief Internal skipped state.
    ENUMERATOR :: STATE_SKIP = 3
    !> @brief Fallback `@serde(other)` state.
    ENUMERATOR :: STATE_OTHER = 9
  END ENUM

  !> @type order_dto_t
  !> @brief `TYPE, BIND(C)` DTO for single and array JSON/SQL roundtrips.
  TYPE, BIND(C) :: order_dto_t
    !> @brief Primary key order ID.
    INTEGER(C_INT32_T) :: order_id
    !> @brief Enum status code.
    INTEGER(C_INT32_T) :: state_code
    !> @brief Order total amount.
    REAL(C_DOUBLE) :: total_amt
    !> @brief Paid flag (`0` or `1`).
    INTEGER(C_INT32_T) :: is_priority
    !> @brief Optional tag code.
    INTEGER(C_INT32_T) :: opt_tag
  END TYPE order_dto_t

CONTAINS

  !> @brief Exercises OOP `CLASS` polymorphism across RAII wrapper types.
  !> @param j_live Polymorphic `fserde_json` instance.
  !> @param e_live Polymorphic `fserde_enum_meta` instance.
  !> @param s_live Polymorphic `fserde_struct_meta` instance.
  !> @param db_live Polymorphic `fserde_sql_session` instance.
  !> @param out_rc Receives `0` on success.
  SUBROUTINE exercise_raii_finalizers(j_live, e_live, s_live, db_live, out_rc)
    CLASS(fserde_json), INTENT(INOUT) :: j_live
    CLASS(fserde_enum_meta), INTENT(INOUT) :: e_live
    CLASS(fserde_struct_meta), INTENT(INOUT) :: s_live
    CLASS(fserde_sql_session), INTENT(INOUT) :: db_live
    INTEGER(C_INT32_T), INTENT(OUT) :: out_rc

    out_rc = j_live%parse('{"raii":true}')
    IF (out_rc /= fortran_serde_ok) RETURN
    out_rc = e_live%create('RaiiEnum', fortran_serde_case_none, .FALSE.)
    IF (out_rc /= fortran_serde_ok) RETURN
    out_rc = s_live%create('RaiiStruct', 8_C_INT32_T, fortran_serde_case_none)
    IF (out_rc /= fortran_serde_ok) RETURN
    out_rc = db_live%open(':memory:')
    IF (out_rc /= fortran_serde_ok) RETURN
    out_rc = db_live%close()
  END SUBROUTINE exercise_raii_finalizers

END MODULE test_f2003_helpers

PROGRAM test_era_09_fortran_2003
  USE, INTRINSIC :: ISO_C_BINDING
  USE fortran_serde_f2003
  USE test_f2003_helpers
  IMPLICIT NONE

  TYPE(fserde_json) :: jdoc, jview, jmatch, jadopted, jborrowed, jempty, jarr
  TYPE(fserde_json) :: jschema_e, jschema_s
  TYPE(fserde_enum_meta) :: emeta, ebad
  TYPE(fserde_struct_meta) :: smeta, sstrict, sint_enum, sbad
  TYPE(fserde_sql_session) :: sess, borrowed_sess, bad_sess
  TYPE(order_dto_t), TARGET :: dto_in, dto_out
  TYPE(order_dto_t), DIMENSION(3), TARGET :: arr_in, arr_out
  TYPE(C_PTR) :: raw_ptr, det_ptr
  CHARACTER(LEN=:), ALLOCATABLE :: jstr, estr, ddl_str, dml_str
  INTEGER(C_INT32_T) :: rc, v_paid, v_oth, f_id, f_st, f_tot, f_pr, parsed_e
  INTEGER(C_INT32_T) :: n_hyd, struct_sz
  INTEGER(C_INT64_T) :: sc_val
  LOGICAL :: is_null

  ! 1. OOP CLASS polymorphism & release on empty objects
  CALL exercise_raii_finalizers(jdoc, emeta, smeta, sess, rc)
  IF (rc /= fortran_serde_ok) STOP 1

  ! Release on already-empty objects
  IF (jempty%release() /= fortran_serde_ok) STOP 2
  IF (ebad%release() /= fortran_serde_ok) STOP 3
  IF (sbad%release() /= fortran_serde_ok) STOP 4
  IF (bad_sess%close() /= fortran_serde_ok) STOP 5

  ! 2. JSON parse, serialize (compact/pretty + error branch), Pointer, JSONPath
  IF (jempty%serialize(jstr) == fortran_serde_ok) STOP 6
  IF (LEN(jstr) /= 0) STOP 7

  rc = jdoc%parse('{"items":[{"price":12.5},{"price":30.0}],"tag":"v1"}')
  IF (rc /= fortran_serde_ok) STOP 8
  rc = jdoc%serialize(jstr)
  IF (rc /= fortran_serde_ok .OR. LEN(jstr) < 10) STOP 9
  rc = jdoc%serialize(jstr, 1_C_INT32_T)
  IF (rc /= fortran_serde_ok .OR. INDEX(jstr, 'items') == 0) STOP 10

  rc = jdoc%pointer_get('/items/1/price', jview)
  IF (rc /= fortran_serde_ok) STOP 11
  rc = jdoc%jsonpath('$.items[*].price', .TRUE., jmatch)
  IF (rc /= fortran_serde_ok) STOP 12
  rc = jdoc%jsonpath('$.tag', .FALSE., jmatch)
  IF (rc /= fortran_serde_ok) STOP 13

  ! Zero-copy C_PTR borrow / detach / adopt
  rc = jdoc%to_raw(raw_ptr)
  IF (rc /= fortran_serde_ok .OR. (.NOT. C_ASSOCIATED(raw_ptr))) STOP 14
  rc = jborrowed%borrow_raw(raw_ptr)
  IF (rc /= fortran_serde_ok) STOP 15
  IF (jborrowed%detach_raw(det_ptr) /= fortran_serde_error_ownership_violation) &
      STOP 16
  rc = jborrowed%release()
  IF (rc /= fortran_serde_ok) STOP 17

  rc = jdoc%detach_raw(det_ptr)
  IF (rc /= fortran_serde_ok .OR. jdoc%handle /= 0_C_INT32_T) STOP 18
  rc = jadopted%adopt_raw(det_ptr)
  IF (rc /= fortran_serde_ok) STOP 19
  rc = jadopted%release()
  IF (rc /= fortran_serde_ok) STOP 20

  ! 3. ENUM, BIND(C) <-> string, aliases, skip, other fallback & schema
  rc = emeta%create('OrderState', fortran_serde_case_camelcase, .TRUE.)
  IF (rc /= fortran_serde_ok) STOP 21
  rc = emeta%add_variant('STATE_PENDING', STATE_PENDING)
  IF (rc /= fortran_serde_ok) STOP 22
  rc = emeta%add_variant('STATE_PAID', STATE_PAID, out_idx=v_paid, &
      explicit_wire='paidInFull', skip=.FALSE.)
  IF (rc /= fortran_serde_ok) STOP 23
  rc = emeta%add_alias(v_paid, 'settled')
  IF (rc /= fortran_serde_ok) STOP 24
  rc = emeta%add_variant('STATE_SHIPPED', STATE_SHIPPED)
  IF (rc /= fortran_serde_ok) STOP 25
  rc = emeta%add_variant('STATE_SKIP', STATE_SKIP, skip=.TRUE.)
  IF (rc /= fortran_serde_ok) STOP 26
  rc = emeta%add_variant('STATE_OTHER', STATE_OTHER, out_idx=v_oth)
  IF (rc /= fortran_serde_ok) STOP 27
  rc = emeta%set_other(v_oth)
  IF (rc /= fortran_serde_ok) STOP 28

  rc = emeta%to_str(STATE_PAID, estr)
  IF (rc /= fortran_serde_ok .OR. estr /= 'paidInFull') STOP 29
  IF (emeta%to_str(999_C_INT32_T, estr) /= &
      fortran_serde_error_unknown_enum_variant) STOP 30
  rc = emeta%from_str('settled', parsed_e)
  IF (rc /= fortran_serde_ok .OR. parsed_e /= STATE_PAID) STOP 31
  rc = emeta%from_str('mystery_status', parsed_e)
  IF (rc /= fortran_serde_ok .OR. parsed_e /= STATE_OTHER) STOP 32
  rc = emeta%to_schema(jschema_e)
  IF (rc /= fortran_serde_ok) STOP 33

  ! 4. TYPE, BIND(C) Struct reflection, single & array <-> JSON, schema, DDL/DML
  struct_sz = 24_C_INT32_T
  rc = smeta%create('orders', struct_sz, fortran_serde_case_camelcase, &
      deny_unknown=.FALSE.)
  IF (rc /= fortran_serde_ok) STOP 34
  rc = smeta%add_field('order_id', fortran_serde_fkind_i32, &
      fserde_byte_offset(C_LOC(dto_in), C_LOC(dto_in%order_id)), &
      4_C_INT32_T, .TRUE., f_id)
  IF (rc /= fortran_serde_ok) STOP 35
  rc = smeta%set_pk(f_id)
  IF (rc /= fortran_serde_ok) STOP 36
  rc = smeta%add_alias(f_id, 'id')
  IF (rc /= fortran_serde_ok) STOP 37
  rc = smeta%add_field('state_code', fortran_serde_fkind_enum, &
      fserde_byte_offset(C_LOC(dto_in), C_LOC(dto_in%state_code)), &
      4_C_INT32_T, .TRUE., f_st)
  IF (rc /= fortran_serde_ok) STOP 38
  rc = smeta%set_enum_ref(f_st, emeta, as_int=.FALSE.)
  IF (rc /= fortran_serde_ok) STOP 39
  rc = smeta%add_field('total_amt', fortran_serde_fkind_f64, &
      fserde_byte_offset(C_LOC(dto_in), C_LOC(dto_in%total_amt)), &
      8_C_INT32_T, .TRUE., f_tot)
  IF (rc /= fortran_serde_ok) STOP 40
  rc = smeta%add_field('is_priority', fortran_serde_fkind_bool, &
      fserde_byte_offset(C_LOC(dto_in), C_LOC(dto_in%is_priority)), &
      4_C_INT32_T, .FALSE., f_pr)
  IF (rc /= fortran_serde_ok) STOP 41
  rc = smeta%add_field('opt_tag', fortran_serde_fkind_i32, &
      fserde_byte_offset(C_LOC(dto_in), C_LOC(dto_in%opt_tag)), &
      4_C_INT32_T, .FALSE.)
  IF (rc /= fortran_serde_ok) STOP 42

  ! Exercise deny_unknown=.TRUE. and set_enum_ref(as_int=.TRUE. and absent)
  rc = sstrict%create('strict_t', struct_sz, fortran_serde_case_none, &
      deny_unknown=.TRUE.)
  IF (rc /= fortran_serde_ok) STOP 43
  rc = sint_enum%create('int_enum_t', struct_sz, fortran_serde_case_none)
  IF (rc /= fortran_serde_ok) STOP 44
  rc = sint_enum%add_field('state_code', fortran_serde_fkind_enum, &
      fserde_byte_offset(C_LOC(dto_in), C_LOC(dto_in%state_code)), &
      4_C_INT32_T, .TRUE., f_st)
  IF (rc /= fortran_serde_ok) STOP 45
  rc = sint_enum%set_enum_ref(f_st, emeta)
  IF (rc /= fortran_serde_ok) STOP 46
  rc = sint_enum%set_enum_ref(f_st, emeta, as_int=.TRUE.)
  IF (rc /= fortran_serde_ok) STOP 47

  dto_in = order_dto_t(101_C_INT32_T, STATE_PAID, 99.5_C_DOUBLE, 1_C_INT32_T, &
      7_C_INT32_T)
  rc = smeta%to_json_val(C_LOC(dto_in), jdoc)
  IF (rc /= fortran_serde_ok) STOP 48
  rc = smeta%to_json_str(C_LOC(dto_in), jstr)
  IF (rc /= fortran_serde_ok .OR. INDEX(jstr, 'paidInFull') == 0) STOP 49
  rc = smeta%to_json_str(C_LOC(dto_in), jstr, 2_C_INT32_T)
  IF (rc /= fortran_serde_ok) STOP 50

  ! Negative branches in to_json_str, to_ddl, render_dml
  IF (sbad%to_json_str(C_LOC(dto_in), jstr) == fortran_serde_ok) STOP 51
  IF (smeta%to_json_str(C_LOC(dto_in), jstr, 99_C_INT32_T) == fortran_serde_ok) &
      STOP 52
  IF (sbad%to_ddl(fortran_serde_dialect_sqlite, ddl_str) == fortran_serde_ok) &
      STOP 53
  IF (sbad%render_dml(fortran_serde_dialect_sqlite, &
      fortran_serde_sql_dml_insert, C_LOC(dto_in), dml_str) == &
      fortran_serde_ok) STOP 54

  dto_out = order_dto_t(0, 0, 0.0_C_DOUBLE, 0, 0)
  rc = smeta%from_json_str( &
      '{"id":101,"stateCode":"settled","totalAmt":99.5,"isPriority":true}', &
      C_LOC(dto_out))
  IF (rc /= fortran_serde_ok) STOP 55
  IF (dto_out%order_id /= 101 .OR. dto_out%state_code /= STATE_PAID) STOP 56

  arr_in(1) = order_dto_t(1, STATE_PENDING, 10.0_C_DOUBLE, 0, 1)
  arr_in(2) = order_dto_t(2, STATE_PAID, 25.0_C_DOUBLE, 1, 2)
  arr_in(3) = order_dto_t(3, STATE_SHIPPED, 40.0_C_DOUBLE, 1, 3)
  rc = smeta%array_to_json(C_LOC(arr_in(1)), struct_sz, 3_C_INT32_T, jarr)
  IF (rc /= fortran_serde_ok) STOP 57
  rc = smeta%array_from_json(jarr, C_LOC(arr_out(1)), struct_sz, 3_C_INT32_T, &
      n_hyd)
  IF (rc /= fortran_serde_ok .OR. n_hyd /= 3 .OR. arr_out(3)%order_id /= 3) &
      STOP 58

  rc = smeta%to_schema(jschema_s)
  IF (rc /= fortran_serde_ok) STOP 59
  rc = smeta%to_ddl(fortran_serde_dialect_postgres, ddl_str)
  IF (rc /= fortran_serde_ok .OR. INDEX(ddl_str, 'CREATE TABLE') == 0) STOP 60
  rc = smeta%render_dml(fortran_serde_dialect_postgres, &
      fortran_serde_sql_dml_upsert, C_LOC(dto_in), dml_str)
  IF (rc /= fortran_serde_ok .OR. INDEX(dml_str, 'ON CONFLICT') == 0) STOP 61

  ! 5. SQLite session: open, DDL, single CRUD, bulk structs, query_structs, i64
  IF (bad_sess%open('invalid://scheme') == fortran_serde_ok) STOP 62
  IF (bad_sess%exec_ddl(sbad) == fortran_serde_ok) STOP 63

  rc = sess%open(':memory:', fortran_serde_dialect_sqlite)
  IF (rc /= fortran_serde_ok) STOP 64
  rc = sess%exec_ddl(smeta)
  IF (rc /= fortran_serde_ok) STOP 65

  rc = sess%exec_struct(fortran_serde_sql_dml_insert, smeta, C_LOC(dto_in))
  IF (rc /= fortran_serde_ok) STOP 66
  dto_out = order_dto_t(0, 0, 0.0_C_DOUBLE, 0, 0)
  rc = sess%query_struct('SELECT * FROM orders WHERE "orderId" = 101', smeta, &
      C_LOC(dto_out))
  IF (rc /= fortran_serde_ok .OR. ABS(dto_out%total_amt - 99.5_C_DOUBLE) > &
      1.0E-9_C_DOUBLE) STOP 67

  ! Borrowed session from `sess%db_ptr` (both optional dialect paths)
  rc = borrowed_sess%borrow_orm_db(sess%db_ptr)
  IF (rc /= fortran_serde_ok) STOP 68
  rc = borrowed_sess%borrow_orm_db(sess%db_ptr, fortran_serde_dialect_sqlite)
  IF (rc /= fortran_serde_ok) STOP 69

  ! Bulk insert (upsert=.FALSE.) & bulk upsert (upsert=.TRUE.)
  rc = borrowed_sess%exec('DELETE FROM orders')
  IF (rc /= fortran_serde_ok) STOP 70
  rc = borrowed_sess%bulk_structs(.FALSE., smeta, C_LOC(arr_in(1)), &
      struct_sz, 2_C_INT32_T)
  IF (rc /= fortran_serde_ok) STOP 71
  rc = borrowed_sess%bulk_structs(.TRUE., smeta, C_LOC(arr_in(1)), &
      struct_sz, 3_C_INT32_T)
  IF (rc /= fortran_serde_ok) STOP 72

  ! Count-only pre-scan (`C_NULL_PTR`, `max_elems = 0`) + full hydration
  rc = borrowed_sess%query_structs('SELECT * FROM orders ORDER BY "orderId"', &
      smeta, C_NULL_PTR, struct_sz, 0_C_INT32_T, n_hyd)
  IF (rc /= fortran_serde_ok .OR. n_hyd /= 3) STOP 73
  rc = borrowed_sess%query_structs('SELECT * FROM orders ORDER BY "orderId"', &
      smeta, C_LOC(arr_out(1)), struct_sz, 3_C_INT32_T, n_hyd)
  IF (rc /= fortran_serde_ok .OR. n_hyd /= 3 .OR. &
      arr_out(2)%state_code /= STATE_PAID) STOP 74

  ! Scalar i64 non-null and SQL NULL
  rc = borrowed_sess%query_scalar_i64('SELECT COUNT(*) FROM orders', sc_val, &
      is_null)
  IF (rc /= fortran_serde_ok .OR. is_null .OR. sc_val /= 3_C_INT64_T) STOP 75
  rc = borrowed_sess%query_scalar_i64('SELECT NULL', sc_val, is_null)
  IF (rc /= fortran_serde_ok .OR. (.NOT. is_null)) STOP 76

  ! Trigger Fortran 2003 FINAL destructors via intrinsic assignment (both live and idle)
  borrowed_sess = bad_sess
  sess = bad_sess
  jdoc = jempty
  jdoc = jempty
  emeta = ebad
  emeta = ebad
  smeta = sbad
  smeta = sbad
END PROGRAM test_era_09_fortran_2003
