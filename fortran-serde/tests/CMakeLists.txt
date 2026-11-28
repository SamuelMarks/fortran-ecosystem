# @file tests/CMakeLists.txt
# @brief Builds and registers all C89 (`greatest.h`) unit/OOM suites and all
# 12 FORTRAN / Fortran standard end-to-end test executables under CTest.

function(fortran_serde_add_c_test test_name src_file)
  add_executable(${test_name} "${src_file}")
  target_include_directories(${test_name}
    PRIVATE
      "${PROJECT_SOURCE_DIR}/include"
      "${PROJECT_SOURCE_DIR}/src"
  )
  target_include_directories(${test_name} SYSTEM PRIVATE
    "${FORTRAN_SERDE_CDD_SRC_ROOT}/include"
    "${FORTRAN_SERDE_CDD_SRC_ROOT}/src"
    $<TARGET_PROPERTY:c_cdd,INTERFACE_INCLUDE_DIRECTORIES>
    $<TARGET_PROPERTY:c-orm,INTERFACE_INCLUDE_DIRECTORIES>
    "${FORTRAN_SERDE_GREATEST_INCLUDE_DIR}"
  )
  if(FORTRAN_SERDE_HAS_CFI_HEADER AND FORTRAN_SERDE_CFI_INCLUDE_DIR)
    target_compile_definitions(${test_name} PRIVATE FORTRAN_SERDE_HAS_CFI_HEADER=1)
    target_include_directories(${test_name} SYSTEM PRIVATE "${CMAKE_BINARY_DIR}/cfi_include")
    if(CMAKE_Fortran_IMPLICIT_LINK_DIRECTORIES)
      target_link_directories(${test_name} PRIVATE ${CMAKE_Fortran_IMPLICIT_LINK_DIRECTORIES})
    endif()
    if(CMAKE_Fortran_IMPLICIT_LINK_LIBRARIES)
      target_link_libraries(${test_name} PRIVATE ${CMAKE_Fortran_IMPLICIT_LINK_LIBRARIES})
    endif()
  endif()
  target_compile_options(${test_name} PRIVATE ${FORTRAN_SERDE_C_STRICT_OPTIONS})
  target_link_libraries(${test_name}
    PRIVATE fortran_serde_c fortran_serde_instrumentation
  )
  if(FORTRAN_SERDE_HAS_CFI_HEADER AND NOT FORTRAN_SERDE_CFI_INCLUDE_DIR AND CMAKE_Fortran_IMPLICIT_LINK_LIBRARIES)
    if(CMAKE_Fortran_IMPLICIT_LINK_DIRECTORIES)
      target_link_directories(${test_name} PRIVATE ${CMAKE_Fortran_IMPLICIT_LINK_DIRECTORIES})
    endif()
    target_link_libraries(${test_name} PRIVATE ${CMAKE_Fortran_IMPLICIT_LINK_LIBRARIES})
  endif()
  add_test(NAME ${test_name} COMMAND ${test_name})
endfunction()

function(fortran_serde_add_fortran_test test_name src_file link_lib flags_list)
  set(_tmod_dir "${CMAKE_BINARY_DIR}/mod/tests_${test_name}")
  file(MAKE_DIRECTORY "${_tmod_dir}")
  add_executable(${test_name} "${src_file}")
  set_target_properties(${test_name} PROPERTIES
    Fortran_MODULE_DIRECTORY "${_tmod_dir}"
  )
  if(flags_list)
    target_compile_options(${test_name} PRIVATE ${flags_list})
  endif()
  target_link_libraries(${test_name}
    PRIVATE ${link_lib} fortran_serde_instrumentation
  )
  add_test(NAME ${test_name} COMMAND ${test_name})
endfunction()

# 9.1 C89 Unit, ABI Layout & Deterministic OOM Suites
fortran_serde_add_c_test(test_abi_errors_handles_strings c/test_abi_errors_handles_strings.c)
fortran_serde_add_c_test(test_pillar1_json               c/test_pillar1_json.c)
fortran_serde_add_c_test(test_pillar2_struct_json        c/test_pillar2_struct_json.c)
fortran_serde_add_c_test(test_pillar3_enum_str           c/test_pillar3_enum_str.c)
fortran_serde_add_c_test(test_pillar4_sql_serde          c/test_pillar4_sql_serde.c)
fortran_serde_add_c_test(test_legacy_f77_cfi_entries     c/test_legacy_f77_cfi_entries.c)
fortran_serde_add_c_test(test_oom_fault_injection        c/test_oom_fault_injection.c)

# 9.2 ../cdd-c Auto-Generated ABI Test + All 12 FORTRAN / Fortran Standard Suites
fortran_serde_add_fortran_test(
  test_cdd_generated
  "${PROJECT_SOURCE_DIR}/generated/fortran_serde_c_test.f90"
  fortran_serde_cdd_bind
  "${FORTRAN_SERDE_F2003_FLAGS}"
)

fortran_serde_add_fortran_test(
  test_era_01_fortran_i
  fortran/test_era_01_fortran_i.f
  fortran_serde_f57
  "${FORTRAN_SERDE_FIXED_FLAGS}"
)
fortran_serde_add_fortran_test(
  test_era_02_fortran_ii
  fortran/test_era_02_fortran_ii.f
  fortran_serde_f58
  "${FORTRAN_SERDE_FIXED_FLAGS}"
)
fortran_serde_add_fortran_test(
  test_era_03_fortran_iii
  fortran/test_era_03_fortran_iii.f
  fortran_serde_f60
  "${FORTRAN_SERDE_FIXED_FLAGS}"
)
fortran_serde_add_fortran_test(
  test_era_04_fortran_iv
  fortran/test_era_04_fortran_iv.f
  fortran_serde_f62
  "${FORTRAN_SERDE_FIXED_FLAGS}"
)
fortran_serde_add_fortran_test(
  test_era_05_fortran_66
  fortran/test_era_05_fortran_66.f
  fortran_serde_f66
  "${FORTRAN_SERDE_FIXED_FLAGS}"
)

set(_f77_test_flags ${FORTRAN_SERDE_FIXED_FLAGS})
if(FORTRAN_SERDE_HAS_DEC_STRUCTURE)
  list(APPEND _f77_test_flags ${FORTRAN_SERDE_DEC_FLAGS} -DFORTRAN_SERDE_HAS_DEC_STRUCTURE=1)
endif()
fortran_serde_add_fortran_test(
  test_era_06_fortran_77
  fortran/test_era_06_fortran_77.f
  fortran_serde_f77
  "${_f77_test_flags}"
)
set_target_properties(test_era_06_fortran_77 PROPERTIES Fortran_PREPROCESS ON)

fortran_serde_add_fortran_test(
  test_era_07_fortran_90
  fortran/test_era_07_fortran_90.f90
  fortran_serde_f90
  "${FORTRAN_SERDE_F90_FLAGS}"
)
fortran_serde_add_fortran_test(
  test_era_08_fortran_95
  fortran/test_era_08_fortran_95.f95
  fortran_serde_f95
  "${FORTRAN_SERDE_F95_FLAGS}"
)
fortran_serde_add_fortran_test(
  test_era_09_fortran_2003
  fortran/test_era_09_fortran_2003.f90
  fortran_serde_f2003
  "${FORTRAN_SERDE_F2003_FLAGS}"
)
fortran_serde_add_fortran_test(
  test_era_10_fortran_2008
  fortran/test_era_10_fortran_2008.f90
  fortran_serde_f2008
  "${FORTRAN_SERDE_F2008_FLAGS}"
)
fortran_serde_add_fortran_test(
  test_era_11_fortran_2018
  fortran/test_era_11_fortran_2018.f90
  fortran_serde_f2018
  "${FORTRAN_SERDE_F2018_FLAGS}"
)
fortran_serde_add_fortran_test(
  test_era_12_fortran_2023
  fortran/test_era_12_fortran_2023.f90
  fortran-serde
  "${FORTRAN_SERDE_F2023_FLAGS}"
)
target_link_libraries(test_era_12_fortran_2023 PRIVATE fortran_serde_f95)
foreach(_f23_cap
    FORTRAN_SERDE_HAS_F2023_F_C_STRING
    FORTRAN_SERDE_HAS_F2023_C_F_STRPOINTER
    FORTRAN_SERDE_HAS_F2023_ENUMERATION_TYPE
    FORTRAN_SERDE_HAS_F2023_SIMPLE)
  if(${_f23_cap})
    target_compile_definitions(test_era_12_fortran_2023 PRIVATE ${_f23_cap}=1)
  endif()
endforeach()
