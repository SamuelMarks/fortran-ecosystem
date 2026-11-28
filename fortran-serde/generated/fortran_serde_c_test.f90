!> @file fortran_serde_c_test.f90
!> @brief Auto-generated Fortran ISO_C_BINDING C_SIZEOF ABI tests for fortran_serde_c.
PROGRAM fortran_serde_c_test_f90
  USE, INTRINSIC :: ISO_C_BINDING
  USE fortran_serde_c
  IMPLICIT NONE
  TYPE(fortran_serde_i128) :: v_4
  TYPE(fortran_serde_u128) :: v_5
  TYPE(fortran_serde_complex64) :: v_6
  TYPE(fortran_serde_complex128) :: v_7
  TYPE(fortran_serde_decimal) :: v_8
  TYPE(fortran_serde_json_parse_err) :: v_14
  TYPE(fortran_serde_json_parse_opts) :: v_15
  IF (SIZE(TRANSFER(v_4, (/ 0_C_INT8_T /)), KIND=C_SIZE_T) <= 0_C_SIZE_T) STOP 1
  IF (SIZE(TRANSFER(v_5, (/ 0_C_INT8_T /)), KIND=C_SIZE_T) <= 0_C_SIZE_T) STOP 1
  IF (SIZE(TRANSFER(v_6, (/ 0_C_INT8_T /)), KIND=C_SIZE_T) <= 0_C_SIZE_T) STOP 1
  IF (SIZE(TRANSFER(v_7, (/ 0_C_INT8_T /)), KIND=C_SIZE_T) <= 0_C_SIZE_T) STOP 1
  IF (SIZE(TRANSFER(v_8, (/ 0_C_INT8_T /)), KIND=C_SIZE_T) <= 0_C_SIZE_T) STOP 1
  IF (SIZE(TRANSFER(v_14, (/ 0_C_INT8_T /)), KIND=C_SIZE_T) <= 0_C_SIZE_T) STOP 1
  IF (SIZE(TRANSFER(v_15, (/ 0_C_INT8_T /)), KIND=C_SIZE_T) <= 0_C_SIZE_T) STOP 1
END PROGRAM fortran_serde_c_test_f90
