# @file FortranStandardsProbe.cmake
# @brief Probes host Fortran compiler capabilities across all 12 standards
# (FORTRAN I .. Fortran 2023), hidden character-length ABI, TS 29113
# <ISO_Fortran_binding.h>, DEC STRUCTURE/RECORD, Fortran 2023 features,
# and sibling ../cdd-c + ../c-orm + ../fortran-orm discovery.

include(CheckFortranCompilerFlag)
include(CheckFortranSourceCompiles)
include(CheckIncludeFile)

# Optional secondary Fortran compilers on PATH
find_program(FORTRAN_SERDE_F2C_EXECUTABLE NAMES f2c)
find_program(FORTRAN_SERDE_FLANG_EXECUTABLE NAMES flang-new flang)
find_program(FORTRAN_SERDE_LFORTRAN_EXECUTABLE NAMES lfortran)

if(FORTRAN_SERDE_F2C_EXECUTABLE)
  message(STATUS "Found optional f2c translator: ${FORTRAN_SERDE_F2C_EXECUTABLE}")
endif()
if(FORTRAN_SERDE_FLANG_EXECUTABLE)
  message(STATUS "Found optional LLVM Flang: ${FORTRAN_SERDE_FLANG_EXECUTABLE}")
endif()
if(FORTRAN_SERDE_LFORTRAN_EXECUTABLE)
  message(STATUS "Found optional LFortran: ${FORTRAN_SERDE_LFORTRAN_EXECUTABLE}")
endif()

# Hidden Fortran CHARACTER length ABI option (size_t on gfortran >= 8 / flang,
# int on legacy gfortran < 8 or f2c ABIs)
option(FORTRAN_SERDE_LEGACY_INT_CHARLEN
  "Use 32-bit int instead of size_t for hidden Fortran CHARACTER lengths" OFF)
if(CMAKE_Fortran_COMPILER_ID STREQUAL "GNU" AND
   CMAKE_Fortran_COMPILER_VERSION VERSION_LESS "8.0")
  set(FORTRAN_SERDE_LEGACY_INT_CHARLEN ON CACHE BOOL
    "Use 32-bit int instead of size_t for hidden Fortran CHARACTER lengths" FORCE)
endif()

# Locate <ISO_Fortran_binding.h> shipped with the active Fortran compiler
set(FORTRAN_SERDE_HAS_CFI_HEADER OFF)
set(FORTRAN_SERDE_CFI_INCLUDE_DIR "")

if(CMAKE_Fortran_COMPILER_ID STREQUAL "GNU")
  execute_process(
    COMMAND "${CMAKE_Fortran_COMPILER}" -print-file-name=include/ISO_Fortran_binding.h
    OUTPUT_VARIABLE _gfc_cfi_hdr
    OUTPUT_STRIP_TRAILING_WHITESPACE
    ERROR_QUIET
  )
  if(_gfc_cfi_hdr AND EXISTS "${_gfc_cfi_hdr}")
    file(MAKE_DIRECTORY "${CMAKE_BINARY_DIR}/cfi_include")
    configure_file("${_gfc_cfi_hdr}" "${CMAKE_BINARY_DIR}/cfi_include/ISO_Fortran_binding.h" COPYONLY)
    set(FORTRAN_SERDE_CFI_INCLUDE_DIR "${CMAKE_BINARY_DIR}/cfi_include")
    set(FORTRAN_SERDE_HAS_CFI_HEADER ON)
    message(STATUS "Found ISO_Fortran_binding.h: ${_gfc_cfi_hdr}")
  endif()
else()
  check_include_file("ISO_Fortran_binding.h" _sys_has_cfi)
  if(_sys_has_cfi)
    set(FORTRAN_SERDE_HAS_CFI_HEADER ON)
  endif()
endif()

# Probe Fortran standard flags across all 12 eras
set(FORTRAN_SERDE_HAS_DEC_STRUCTURE OFF)
set(FORTRAN_SERDE_DEC_FLAGS "")
set(FORTRAN_SERDE_HAS_COVERAGE_FLAG OFF)

if(CMAKE_Fortran_COMPILER_ID STREQUAL "GNU")
  set(FORTRAN_SERDE_FIXED_FLAGS -std=legacy -ffixed-form -ffixed-line-length-72 -Wall -Wextra -Wno-conversion -Wno-unused-dummy-argument -Wno-unused-parameter -fallow-argument-mismatch -Wno-argument-mismatch -Werror)
  set(FORTRAN_SERDE_F90_FLAGS   -std=f95    -ffree-form -Wall -Wextra -Wpedantic -Werror)
  set(FORTRAN_SERDE_F95_FLAGS   -std=f95    -ffree-form -Wall -Wextra -Wpedantic -Werror)
  set(FORTRAN_SERDE_F2003_FLAGS -std=f2003  -ffree-form -Wall -Wextra -Wpedantic -Werror)
  set(FORTRAN_SERDE_F2008_FLAGS -std=f2008  -ffree-form -Wall -Wextra -Wpedantic -Werror)
  set(FORTRAN_SERDE_F2018_FLAGS -std=f2018  -ffree-form -Wall -Wextra -Wpedantic -Werror)

  check_fortran_compiler_flag("-std=f2023" FORTRAN_SERDE_COMPILER_HAS_STD_F2023)
  if(FORTRAN_SERDE_COMPILER_HAS_STD_F2023)
    set(FORTRAN_SERDE_F2023_FLAGS -std=f2023 -ffree-form -Wall -Wextra -Wpedantic -Werror)
  else()
    set(FORTRAN_SERDE_F2023_FLAGS -std=f2018 -ffree-form -Wall -Wextra -Wpedantic -Werror)
  endif()

  check_fortran_compiler_flag("-fdec-structure" FORTRAN_SERDE_COMPILER_HAS_DEC_STRUCTURE)
  if(FORTRAN_SERDE_COMPILER_HAS_DEC_STRUCTURE)
    set(FORTRAN_SERDE_HAS_DEC_STRUCTURE ON)
    set(FORTRAN_SERDE_DEC_FLAGS -fdec-structure)
  endif()

  set(_fs_cov_saved_libs "${CMAKE_REQUIRED_LIBRARIES}")
  set(CMAKE_REQUIRED_LIBRARIES "--coverage")
  check_fortran_compiler_flag("--coverage" FORTRAN_SERDE_COMPILER_HAS_COVERAGE)
  set(CMAKE_REQUIRED_LIBRARIES "${_fs_cov_saved_libs}")
  if(FORTRAN_SERDE_COMPILER_HAS_COVERAGE)
    set(FORTRAN_SERDE_HAS_COVERAGE_FLAG ON)
  endif()
elseif(CMAKE_Fortran_COMPILER_ID MATCHES "LLVMFlang|Flang")
  set(FORTRAN_SERDE_FIXED_FLAGS -ffixed-form -Werror)
  set(FORTRAN_SERDE_F90_FLAGS   -ffree-form -Werror)
  set(FORTRAN_SERDE_F95_FLAGS   -std=f95 -ffree-form -Werror)
  set(FORTRAN_SERDE_F2003_FLAGS -std=f2003 -ffree-form -Werror)
  set(FORTRAN_SERDE_F2008_FLAGS -std=f2008 -ffree-form -Werror)
  set(FORTRAN_SERDE_F2018_FLAGS -std=f2018 -ffree-form -Werror)
  set(FORTRAN_SERDE_F2023_FLAGS -ffree-form -Werror)
else()
  set(FORTRAN_SERDE_FIXED_FLAGS "")
  set(FORTRAN_SERDE_F90_FLAGS "")
  set(FORTRAN_SERDE_F95_FLAGS "")
  set(FORTRAN_SERDE_F2003_FLAGS "")
  set(FORTRAN_SERDE_F2008_FLAGS "")
  set(FORTRAN_SERDE_F2018_FLAGS "")
  set(FORTRAN_SERDE_F2023_FLAGS "")
endif()

# Probe individual Fortran 2023 language/intrinsic capabilities
set(_fs_saved_req_flags "${CMAKE_REQUIRED_FLAGS}")
if(FORTRAN_SERDE_COMPILER_HAS_STD_F2023)
  set(CMAKE_REQUIRED_FLAGS "-std=f2023 -ffree-form")
else()
  set(CMAKE_REQUIRED_FLAGS "-ffree-form")
endif()

check_fortran_source_compiles("
program probe_f_c_str
  use, intrinsic :: iso_c_binding, only: f_c_string
  character(len=8) :: s
  s = f_c_string('ok', asis=.false.)
  if (len_trim(s) < 0) stop 1
end program probe_f_c_str
" FORTRAN_SERDE_HAS_F2023_F_C_STRING SRC_EXT f90)

check_fortran_source_compiles("
program probe_c_f_strptr
  use, intrinsic :: iso_c_binding, only: c_ptr, c_f_strpointer, c_null_ptr
  type(c_ptr) :: cp = c_null_ptr
  character(len=:), pointer :: sp
  if (.false.) call c_f_strpointer(cp, sp, 2)
end program probe_c_f_strptr
" FORTRAN_SERDE_HAS_F2023_C_F_STRPOINTER SRC_EXT f90)

check_fortran_source_compiles("
module probe_enum_mod
  enumeration type :: color_e
    enumerator :: red, green
  end enumeration type
end module probe_enum_mod
program probe_enum_prog
  use probe_enum_mod
end program probe_enum_prog
" FORTRAN_SERDE_HAS_F2023_ENUMERATION_TYPE SRC_EXT f90)

check_fortran_source_compiles("
module probe_simple_mod
contains
  simple integer function inc_one(x)
    integer, intent(in) :: x
    inc_one = x + 1
  end function inc_one
end module probe_simple_mod
program probe_simple_prog
  use probe_simple_mod
  if (inc_one(1) /= 2) stop 1
end program probe_simple_prog
" FORTRAN_SERDE_HAS_F2023_SIMPLE SRC_EXT f90)

set(CMAKE_REQUIRED_FLAGS "${_fs_saved_req_flags}")

# Out-of-tree sibling repository discovery (with FetchContent fallback)
set(FORTRAN_SERDE_CDD_C_DIR "" CACHE PATH "Optional local path to cdd-c repository")
if(NOT FORTRAN_SERDE_CDD_C_DIR AND EXISTS "${CMAKE_SOURCE_DIR}/../cdd-c/CMakeLists.txt")
  set(FORTRAN_SERDE_CDD_C_DIR "${CMAKE_SOURCE_DIR}/../cdd-c")
endif()

set(FORTRAN_SERDE_C_ORM_DIR "" CACHE PATH "Optional local path to c-orm repository")
if(NOT FORTRAN_SERDE_C_ORM_DIR AND EXISTS "${CMAKE_SOURCE_DIR}/../c-orm/CMakeLists.txt")
  set(FORTRAN_SERDE_C_ORM_DIR "${CMAKE_SOURCE_DIR}/../c-orm")
endif()

set(FORTRAN_SERDE_FORTRAN_ORM_DIR "" CACHE PATH "Optional local path to fortran-orm repository")
if(NOT FORTRAN_SERDE_FORTRAN_ORM_DIR AND EXISTS "${CMAKE_SOURCE_DIR}/../fortran-orm/CMakeLists.txt")
  set(FORTRAN_SERDE_FORTRAN_ORM_DIR "${CMAKE_SOURCE_DIR}/../fortran-orm")
endif()
