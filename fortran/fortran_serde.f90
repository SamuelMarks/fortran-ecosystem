!> @file fortran_serde.f90
!> @module fortran_serde
!> @brief Top-level umbrella module re-exporting `fortran_serde_f2023`,
!> `fortran_serde_f2018`, `fortran_serde_f2008`, `fortran_serde_f2003`, and
!> `fortran_serde_c` for downstream applications such as
!> `../fortran-rest-framework`.
MODULE fortran_serde
  USE fortran_serde_f2023
  IMPLICIT NONE (TYPE, EXTERNAL)
  PUBLIC
END MODULE fortran_serde
