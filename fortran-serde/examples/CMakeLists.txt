# @file examples/CMakeLists.txt
# @brief Builds and registers all 6 runnable multi-era Fortran examples
# (1957 FORTRAN I, FORTRAN 66, FORTRAN 77, Fortran 2003, Fortran 2018, and
# Fortran 2023) under CTest.

function(fortran_serde_add_example ex_name src_file link_lib flags_list)
  set(_emod_dir "${CMAKE_BINARY_DIR}/mod/ex_${ex_name}")
  file(MAKE_DIRECTORY "${_emod_dir}")
  add_executable(${ex_name} "${src_file}")
  set_target_properties(${ex_name} PROPERTIES
    Fortran_MODULE_DIRECTORY "${_emod_dir}"
  )
  if(flags_list)
    target_compile_options(${ex_name} PRIVATE ${flags_list})
  endif()
  target_link_libraries(${ex_name}
    PRIVATE ${link_lib} fortran_serde_instrumentation
  )
  if(BUILD_TESTING)
    add_test(NAME ${ex_name} COMMAND ${ex_name})
  endif()
endfunction()

fortran_serde_add_example(
  example_f57_reactor
  f57_1957_reactor_serde.f
  fortran_serde_f57
  "${FORTRAN_SERDE_FIXED_FLAGS}"
)

fortran_serde_add_example(
  example_f66_steam_catalog
  f66_steam_catalog_serde.f
  fortran_serde_f66
  "${FORTRAN_SERDE_FIXED_FLAGS}"
)

fortran_serde_add_example(
  example_f77_weather_soa
  f77_weather_soa_sql_json.f
  fortran_serde_f77
  "${FORTRAN_SERDE_FIXED_FLAGS}"
)

fortran_serde_add_example(
  example_f2003_rest_dto
  f2003_rest_dto_enum_sql.f90
  fortran_serde_f2003
  "${FORTRAN_SERDE_F2003_FLAGS}"
)

fortran_serde_add_example(
  example_f2018_cfi_bulk
  f2018_cfi_bulk_struct_and_matrix.f90
  fortran_serde_f2018
  "${FORTRAN_SERDE_F2018_FLAGS}"
)

fortran_serde_add_example(
  example_f2023_openapi_pipeline
  f2023_enumeration_openapi_pipeline.f90
  fortran-serde
  "${FORTRAN_SERDE_F2023_FLAGS}"
)
