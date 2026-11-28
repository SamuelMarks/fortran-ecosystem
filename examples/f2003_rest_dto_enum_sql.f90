!> @file f2003_rest_dto_enum_sql.f90
!> @brief Fortran 2003 runnable example demonstrating OOP `TYPE, BIND(C)` REST
!> DTOs + `ENUM, BIND(C)` (`camelCase` wire names + aliases) hydrated from
!> SQLite and handed off zero-copy as `JSON_Value *` (`TYPE(C_PTR)`) ready for
!> `fortran-rest-framework`.

!> @module ex_f2003_dto_mod
!> @brief Defines `BIND(C)` account tier enum and REST DTO layout.
MODULE ex_f2003_dto_mod
  USE, INTRINSIC :: ISO_C_BINDING
  IMPLICIT NONE

  !> @enum account_tier_e
  !> @brief `BIND(C)` customer tier enum for REST DTO serialization.
  ENUM, BIND(C)
    !> @brief Free account tier (`0`).
    ENUMERATOR :: TIER_FREE = 0
    !> @brief Pro plan account tier (`1`).
    ENUMERATOR :: TIER_PRO_PLAN = 1
    !> @brief Enterprise account tier (`2`).
    ENUMERATOR :: TIER_ENTERPRISE = 2
  END ENUM

  !> @type account_dto_t
  !> @brief `TYPE, BIND(C)` REST DTO persisted in SQLite and returned as JSON.
  TYPE, BIND(C) :: account_dto_t
    !> @brief Primary key account identifier.
    INTEGER(C_INT32_T) :: account_id
    !> @brief Account tier enum code (`account_tier_e`).
    INTEGER(C_INT32_T) :: tier_code
    !> @brief Provisioned storage quota in GiB.
    REAL(C_DOUBLE) :: quota_gb
  END TYPE account_dto_t
END MODULE ex_f2003_dto_mod

PROGRAM f2003_rest_dto_enum_sql
  USE, INTRINSIC :: ISO_C_BINDING
  USE fortran_serde_f2003
  USE ex_f2003_dto_mod
  IMPLICIT NONE

  TYPE(fserde_enum_meta) :: tier_meta
  TYPE(fserde_struct_meta) :: acc_meta
  TYPE(fserde_sql_session) :: db
  TYPE(fserde_json) :: jarr, jadopted
  TYPE(account_dto_t), DIMENSION(2), TARGET :: seed_dtos, db_dtos
  TYPE(C_PTR) :: raw_json_val
  CHARACTER(LEN=:), ALLOCATABLE :: payload
  INTEGER(C_INT32_T) :: rc, v_pro, f_id, f_tr, f_qt, n_rows

  rc = tier_meta%create('AccountTier', fortran_serde_case_camelcase, .TRUE.)
  IF (rc /= fortran_serde_ok) STOP 1
  rc = tier_meta%add_variant('FREE', TIER_FREE)
  rc = tier_meta%add_variant('PRO_PLAN', TIER_PRO_PLAN, out_idx=v_pro)
  rc = tier_meta%add_alias(v_pro, 'pro')
  rc = tier_meta%add_variant('ENTERPRISE', TIER_ENTERPRISE)
  IF (rc /= fortran_serde_ok) STOP 2

  rc = acc_meta%create('accounts', 16_C_INT32_T, fortran_serde_case_camelcase)
  rc = acc_meta%add_field('account_id', fortran_serde_fkind_i32, &
      fserde_byte_offset(C_LOC(seed_dtos(1)), C_LOC(seed_dtos(1)%account_id)), &
      4_C_INT32_T, .TRUE., f_id)
  rc = acc_meta%set_pk(f_id)
  rc = acc_meta%add_field('tier_code', fortran_serde_fkind_enum, &
      fserde_byte_offset(C_LOC(seed_dtos(1)), C_LOC(seed_dtos(1)%tier_code)), &
      4_C_INT32_T, .TRUE., f_tr)
  rc = acc_meta%set_enum_ref(f_tr, tier_meta)
  rc = acc_meta%add_field('quota_gb', fortran_serde_fkind_f64, &
      fserde_byte_offset(C_LOC(seed_dtos(1)), C_LOC(seed_dtos(1)%quota_gb)), &
      8_C_INT32_T, .TRUE., f_qt)
  IF (rc /= fortran_serde_ok) STOP 3

  seed_dtos(1) = account_dto_t(10_C_INT32_T, TIER_PRO_PLAN, 250.0_C_DOUBLE)
  seed_dtos(2) = account_dto_t(20_C_INT32_T, TIER_ENTERPRISE, 1000.0_C_DOUBLE)

  rc = db%open(':memory:')
  rc = db%exec_ddl(acc_meta)
  rc = db%bulk_structs(.TRUE., acc_meta, C_LOC(seed_dtos(1)), 16_C_INT32_T, &
      2_C_INT32_T)
  IF (rc /= fortran_serde_ok) STOP 4

  rc = db%query_structs('SELECT * FROM accounts ORDER BY "accountId"', &
      acc_meta, C_LOC(db_dtos(1)), 16_C_INT32_T, 2_C_INT32_T, n_rows)
  IF (rc /= fortran_serde_ok .OR. n_rows /= 2) STOP 5

  rc = acc_meta%array_to_json(C_LOC(db_dtos(1)), 16_C_INT32_T, n_rows, jarr)
  rc = jarr%detach_raw(raw_json_val)
  IF (rc /= fortran_serde_ok .OR. (.NOT. C_ASSOCIATED(raw_json_val))) STOP 6

  ! Downstream middleware adopts the raw JSON_Value* without copying!
  rc = jadopted%adopt_raw(raw_json_val)
  rc = jadopted%serialize(payload)
  IF (rc /= fortran_serde_ok .OR. INDEX(payload, 'proPlan') == 0) STOP 7

  rc = jadopted%release()
  rc = db%close()
  IF (rc /= fortran_serde_ok) STOP 8
END PROGRAM f2003_rest_dto_enum_sql
